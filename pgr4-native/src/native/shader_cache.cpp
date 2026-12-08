#include "shader_cache.h"

#include "hang_probe.h"  // local change: the freeze probe
#include "clock.h"       // development: Ticks, TicksToNs (the load lock's holds split)

#include "d3d12_device.h"    // GpuVendorId
#include "render_targets.h"  // DrawResolutionScale

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <string>

#include <xxhash.h>

#include <rex/cvar.h>
#include <rex/logging.h>

// Local change (22/11/2026): a new shader's analysis outside the cache's lock.
REXCVAR_DEFINE_BOOL(pgr4_native_shader_analyze_unlocked, true, "PGR4 native",
                    "A new shader's ucode analyzed outside the shader cache's lock, several at once "
                    "(off: one at a time, under the lock)");
REXCVAR_DEFINE_STRING(pgr4_native_shader_dump_dir, "", "PGR4 native",
                      "Write every translation (DXBC) to <dir>/<ucode hash>_<modification>.<vs|ps>"
                      ".dxbc as it is made, and every shader's ucode disassembly to "
                      "<dir>/<ucode hash>.<vs|ps>.txt (empty = off)");

// Local change (04/12/2026, Tazz: « Oui, fais-le », after the race loading's probe of 20:50: over the
// 16.65 s a first race's loading waited for the prewarm, its 22 translating threads waited 133.8 s
// for the shader cache's lock, against 34.1 s of analysis and 5.8 s of translation; of 200 968
// Loads, 5 306 were new). A shader already loaded is found under a shared lock (shaders_rw_), many
// threads at once; a new one, and the wait for another thread analyzing the same ucode, as before
// under load_mutex_ (shaders_ written under both). Off: every Load under load_mutex_, as before.
// Read at each call (the writes take both locks either way).
REXCVAR_DEFINE_BOOL(pgr4_native_shader_load_shared_lookup, true, "PGR4 native",
                    "The shader cache finds an already loaded shader under a shared lock, several "
                    "threads at once (off: one at a time under the cache's lock)");

extern std::atomic<bool> g_pgr4_dev;  // draw.cpp: development (the capture dir set)

namespace pgr4::native {

ShaderCacheTimes g_shader_cache_times;  // development (see shader_cache.h)

namespace {
// Development (g_shader_cache_times): this thread's CPU cycles (the time-stamp counter's rate).
uint64_t ThreadCycles() {
  ULONG64 cycles = 0;
  QueryThreadCycleTime(GetCurrentThread(), &cycles);
  return cycles;
}
// Development: the ns since `from` (Ticks) added to `sum`.
void AddNs(std::atomic<uint64_t>& sum, uint64_t from) {
  sum.fetch_add(TicksToNs(Ticks() - from), std::memory_order_relaxed);
}
// Development (g_shader_cache_times): one hold of the load lock, from `since` (its CPU from
// `cycles`).
void AddLoadHold(std::chrono::steady_clock::time_point since, uint64_t cycles) {
  g_shader_cache_times.hold_cpu_ns.fetch_add(TicksToNs(ThreadCycles() - cycles),
                                             std::memory_order_relaxed);
  const uint64_t us = uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(
                                   std::chrono::steady_clock::now() - since).count());
  g_shader_cache_times.load_hold_us.fetch_add(us, std::memory_order_relaxed);
  g_shader_cache_times.load_holds.fetch_add(1, std::memory_order_relaxed);
  uint64_t max = g_shader_cache_times.load_hold_max_us.load(std::memory_order_relaxed);
  while (us > max && !g_shader_cache_times.load_hold_max_us.compare_exchange_weak(
                         max, us, std::memory_order_relaxed)) {
  }
}
}  // namespace

namespace {
double Us(std::chrono::steady_clock::time_point since) {
  return std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - since)
      .count();
}

const char* Stage(const DxbcShader& shader) {
  return shader.type() == rex::graphics::xenos::ShaderType::kVertex ? "vs" : "ps";
}

void DumpFile(const char* name, const void* data, size_t size) {
  const std::filesystem::path dir(REXCVAR_GET(pgr4_native_shader_dump_dir));
  std::error_code ec;
  std::filesystem::create_directories(dir, ec);
  if (std::FILE* out = _wfopen((dir / name).c_str(), L"wb")) {
    std::fwrite(data, 1, size, out);
    std::fclose(out);
  }
}
}  // namespace

// The Xenos plugin's settings on the RTX 3090 (bindless on, host render targets, gamma as
// unorm16, 2x MSAA supported, no resolution scale), so a translation here is byte-identical to
// the plugin's for the same modification. The vendor only changes code for Intel (no switch
// statements). Local change (pgr4 project): the device's own vendor (GpuVendorId), not NVIDIA's
// whatever the card.
// Local change (pgr4 project): built with the draw resolution scale, so pixel positions, and the
// unnormalized fetches, sizes and offsets of textures in textures_resolution_scaled, are in
// guest units (draw.cpp sets the mask).
ShaderCache::ShaderCache()
    : translator_(rex::ui::GraphicsProvider::GpuVendorID(GpuVendorId()), /*bindless=*/true,
                  /*edram_rov_used=*/false, /*gamma_render_target_as_unorm8=*/false,
                  /*msaa_2x_supported=*/true, DrawResolutionScale(), DrawResolutionScale()) {}

ShaderCache::~ShaderCache() = default;

DxbcShader* ShaderCache::Load(rex::graphics::xenos::ShaderType type, const uint32_t* guest_ucode,
                              uint32_t dword_count) {
  uint64_t hash = XXH3_64bits(guest_ucode, size_t(dword_count) * sizeof(uint32_t));
  // Development (g_shader_cache_times): the lock's wait, another's analysis, this one's.
  const bool timed = g_pgr4_dev.load(std::memory_order_relaxed);
  const auto us_from = [](std::chrono::steady_clock::time_point t) {
    return uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(
                        std::chrono::steady_clock::now() - t).count());
  };
  // pgr4_native_shader_load_shared_lookup: an analyzed shader (shaders_ gets it once analyzed).
  if (REXCVAR_GET(pgr4_native_shader_load_shared_lookup)) {
    const auto tr = std::chrono::steady_clock::now();
    std::shared_lock<std::shared_mutex> read(shaders_rw_);
    if (timed) g_shader_cache_times.load_shared_us.fetch_add(us_from(tr), std::memory_order_relaxed);
    auto found = shaders_.find(hash);
    if (found != shaders_.end()) {
      if (timed) g_shader_cache_times.load_shared_hits.fetch_add(1, std::memory_order_relaxed);
      return found->second.get();
    }
  }
  auto tw = std::chrono::steady_clock::now();
  std::unique_lock<std::mutex> lock(load_mutex_);
  if (timed) {
    g_shader_cache_times.load_lock_us.fetch_add(us_from(tw), std::memory_order_relaxed);
    g_shader_cache_times.load_calls.fetch_add(1, std::memory_order_relaxed);
    tw = std::chrono::steady_clock::now();
  }
  // Local change (22/11/2026, pgr4_native_shader_analyze_unlocked): AnalyzeUcode touches only the
  // shader and the text buffer given: outside the lock, a buffer of its own, one ucode by one
  // thread at a time (another Load of it waits).
  {
    HangMark hang_mark(HangWhat::kLoadWait, hash);  // local change: the freeze probe
    load_cv_.wait(lock, [&] {
      if (timed) g_shader_cache_times.load_cv_checks.fetch_add(1, std::memory_order_relaxed);
      return !loading_.count(hash);
    });
  }
  if (timed) g_shader_cache_times.load_other_us.fetch_add(us_from(tw), std::memory_order_relaxed);
  // Development: the load lock held from here (the wait above releases it).
  auto hold_from = std::chrono::steady_clock::now();
  uint64_t hold_cycles = timed ? ThreadCycles() : 0;
  uint64_t tk = Ticks();
  auto it = shaders_.find(hash);
  if (timed) AddNs(g_shader_cache_times.hold_find_ns, tk);
  if (it != shaders_.end()) {
    if (timed) AddLoadHold(hold_from, hold_cycles);
    return it->second.get();
  }
  auto t = std::chrono::steady_clock::now();
  tk = Ticks();
  auto shader = std::make_unique<DxbcShader>(type, hash, guest_ucode, dword_count);
  if (timed) AddNs(g_shader_cache_times.hold_make_ns, tk);
  uint64_t analyze_only_us = 0;  // development: AnalyzeUcode alone
  if (REXCVAR_GET(pgr4_native_shader_analyze_unlocked)) {
    tk = Ticks();
    loading_.insert(hash);
    if (timed) {
      AddNs(g_shader_cache_times.hold_insert_ns, tk);
      AddLoadHold(hold_from, hold_cycles);
    }
    lock.unlock();
    rex::string::StringBuffer buffer;
    {
      HangMark hang_mark(HangWhat::kAnalyzing, hash);
      const auto ta = std::chrono::steady_clock::now();
      shader->AnalyzeUcode(buffer);
      analyze_only_us = us_from(ta);
    }
    const auto tl = std::chrono::steady_clock::now();
    lock.lock();
    if (timed) g_shader_cache_times.load_relock_us.fetch_add(us_from(tl), std::memory_order_relaxed);
    hold_from = std::chrono::steady_clock::now();
    hold_cycles = timed ? ThreadCycles() : 0;
    tk = Ticks();
    loading_.erase(hash);
    load_cv_.notify_all();
    if (timed) AddNs(g_shader_cache_times.hold_notify_ns, tk);
  } else {
    const auto ta = std::chrono::steady_clock::now();
    shader->AnalyzeUcode(disasm_buffer_);
    analyze_only_us = us_from(ta);
  }
  stats_.analyze_us += Us(t);
  if (timed) {
    g_shader_cache_times.analyze_us.fetch_add(analyze_only_us, std::memory_order_relaxed);
    g_shader_cache_times.load_new.fetch_add(1, std::memory_order_relaxed);
  }
  if (!REXCVAR_GET(pgr4_native_shader_dump_dir).empty()) {
    char name[40];
    std::snprintf(name, sizeof(name), "%016llX.%s.txt", static_cast<unsigned long long>(hash),
                  Stage(*shader));
    const std::string& text = shader->ucode_disassembly();
    DumpFile(name, text.data(), text.size());
    // Local change (pgr4 project): the ucode itself too, as the guest has it (big-endian), to
    // match it against the game's files (tools/xpu_extract.py).
    std::snprintf(name, sizeof(name), "%016llX.%s.ucode", static_cast<unsigned long long>(hash),
                  Stage(*shader));
    DumpFile(name, guest_ucode, size_t(dword_count) * sizeof(uint32_t));
  }
  ++stats_.shaders;
  DxbcShader* result;
  {
    const auto tx = std::chrono::steady_clock::now();
    std::unique_lock<std::shared_mutex> write(shaders_rw_);  // pgr4_native_shader_load_shared_lookup
    if (timed) g_shader_cache_times.load_write_us.fetch_add(us_from(tx), std::memory_order_relaxed);
    tk = Ticks();
    result = shaders_.emplace(hash, std::move(shader)).first->second.get();
    if (timed) AddNs(g_shader_cache_times.hold_emplace_ns, tk);
  }
  if (timed) AddLoadHold(hold_from, hold_cycles);
  return result;
}

// Local change (04/12/2026, pgr4_native_prewarm_shaders_first): see shader_cache.h. The same
// analysis, translation, dumps and error line as Load and Translate, without their locks.
std::unique_ptr<DxbcShader> ShaderCache::AnalyzeOwned(rex::graphics::xenos::ShaderType type,
                                                      const uint32_t* guest_ucode,
                                                      uint32_t dword_count, OwnedTally& tally) {
  const uint64_t hash = XXH3_64bits(guest_ucode, size_t(dword_count) * sizeof(uint32_t));
  {
    std::shared_lock<std::shared_mutex> read(shaders_rw_);
    if (shaders_.count(hash)) return nullptr;
  }
  auto shader = std::make_unique<DxbcShader>(type, hash, guest_ucode, dword_count);
  rex::string::StringBuffer buffer;
  const auto t = std::chrono::steady_clock::now();
  {
    HangMark hang_mark(HangWhat::kAnalyzing, hash);
    shader->AnalyzeUcode(buffer);
  }
  tally.analyze_us += Us(t);
  if (!REXCVAR_GET(pgr4_native_shader_dump_dir).empty()) {
    char name[40];
    std::snprintf(name, sizeof(name), "%016llX.%s.txt", static_cast<unsigned long long>(hash),
                  Stage(*shader));
    const std::string& text = shader->ucode_disassembly();
    DumpFile(name, text.data(), text.size());
    std::snprintf(name, sizeof(name), "%016llX.%s.ucode", static_cast<unsigned long long>(hash),
                  Stage(*shader));
    DumpFile(name, guest_ucode, size_t(dword_count) * sizeof(uint32_t));
  }
  return shader;
}

DxbcShader::Translation* ShaderCache::TranslateOwned(DxbcShader& shader, uint64_t modification,
                                                     DxbcShaderTranslator& own,
                                                     OwnedTally& tally) {
  bool is_new = false;
  DxbcShader::Translation* translation = shader.GetOrCreateTranslation(modification, &is_new);
  if (is_new) {
    const auto t = std::chrono::steady_clock::now();
    {
      HangMark hang_mark(HangWhat::kTranslating, shader.ucode_data_hash());
      own.TranslateAnalyzedShader(*translation);
    }
    const double us = Us(t);
    tally.translate_us += us;
    tally.max_translate_us = std::max(tally.max_translate_us, us);
    ++tally.translations;
    if (!REXCVAR_GET(pgr4_native_shader_dump_dir).empty() && translation->is_valid()) {
      char name[64];
      std::snprintf(name, sizeof(name), "%016llX_%016llX.%s.dxbc",
                    static_cast<unsigned long long>(shader.ucode_data_hash()),
                    static_cast<unsigned long long>(modification), Stage(shader));
      const std::vector<uint8_t>& binary = translation->translated_binary();
      DumpFile(name, binary.data(), binary.size());
    }
    if (!translation->is_valid()) {
      ++tally.failures;
      REXLOG_ERROR("pgr4 native: {} shader {:016X} modification {:016X} failed to translate",
                   shader.type() == rex::graphics::xenos::ShaderType::kVertex ? "vertex" : "pixel",
                   shader.ucode_data_hash(), modification);
    }
  }
  return translation->is_valid() ? translation : nullptr;
}

size_t ShaderCache::Adopt(std::vector<std::unique_ptr<DxbcShader>>& owned,
                          const OwnedTally& tally) {
  size_t dropped = 0;
  {
    std::lock_guard<std::mutex> lock(load_mutex_);
    std::unique_lock<std::shared_mutex> write(shaders_rw_);
    for (std::unique_ptr<DxbcShader>& shader : owned) {
      const uint64_t hash = shader->ucode_data_hash();
      if (shaders_.count(hash)) {  // loaded meanwhile by another caller: that one stays
        ++dropped;
        continue;
      }
      shaders_.emplace(hash, std::move(shader));
      ++stats_.shaders;
    }
    stats_.analyze_us += tally.analyze_us;
  }
  {
    std::lock_guard<std::mutex> lock(translate_mutex_);
    stats_.translations += tally.translations;
    stats_.failures += tally.failures;
    stats_.translate_us += tally.translate_us;
    stats_.max_translate_us = std::max(stats_.max_translate_us, tally.max_translate_us);
  }
  owned.clear();  // the dropped ones (nobody else saw them) with their translations
  return dropped;
}

const DxbcShader* ShaderCache::Find(uint64_t hash) {
  std::lock_guard<std::mutex> lock(load_mutex_);
  auto it = shaders_.find(hash);
  return it != shaders_.end() ? it->second.get() : nullptr;
}

std::unique_ptr<DxbcShaderTranslator> ShaderCache::MakeTranslator() const {
  return std::make_unique<DxbcShaderTranslator>(
      rex::ui::GraphicsProvider::GpuVendorID(GpuVendorId()), /*bindless=*/true,
      /*edram_rov_used=*/false, /*gamma_render_target_as_unorm8=*/false,
      /*msaa_2x_supported=*/true, DrawResolutionScale(), DrawResolutionScale());
}

DxbcShader::Translation* ShaderCache::Translate(DxbcShader& shader, uint64_t modification,
                                                DxbcShaderTranslator* own) {
  // Local change (22/11/2026): the translation outside translate_mutex_, one shader by one thread
  // at a time (busy_): DxbcShaderTranslator::PostTranslation fills the shader's bindings at its
  // first translation, and they are read once Translate returns.
  // Development (g_shader_cache_times): the lock's wait, another's translation, this one's.
  const bool timed = g_pgr4_dev.load(std::memory_order_relaxed);
  const auto us_from = [](std::chrono::steady_clock::time_point t) {
    return uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(
                        std::chrono::steady_clock::now() - t).count());
  };
  auto tw = std::chrono::steady_clock::now();
  std::unique_lock<std::mutex> lock(translate_mutex_);
  if (timed) {
    g_shader_cache_times.tr_lock_us.fetch_add(us_from(tw), std::memory_order_relaxed);
    g_shader_cache_times.tr_calls.fetch_add(1, std::memory_order_relaxed);
    tw = std::chrono::steady_clock::now();
  }
  {
    HangMark hang_mark(HangWhat::kTranslateWait, shader.ucode_data_hash());  // the freeze probe
    busy_cv_.wait(lock, [&] { return !busy_.count(&shader); });
  }
  if (timed) g_shader_cache_times.tr_other_us.fetch_add(us_from(tw), std::memory_order_relaxed);
  bool is_new = false;
  DxbcShader::Translation* translation = shader.GetOrCreateTranslation(modification, &is_new);
  if (is_new) {
    busy_.insert(&shader);
    lock.unlock();
    auto t = std::chrono::steady_clock::now();
    if (own) {
      HangMark hang_mark(HangWhat::kTranslating, shader.ucode_data_hash());
      own->TranslateAnalyzedShader(*translation);
    } else {
      std::unique_lock<std::mutex> own_lock(own_translator_mutex_, std::defer_lock);
      {
        HangMark hang_wait(HangWhat::kTranslatorLock, shader.ucode_data_hash());
        own_lock.lock();
      }
      HangMark hang_mark(HangWhat::kTranslating, shader.ucode_data_hash());
      translator_.TranslateAnalyzedShader(*translation);
    }
    double us = Us(t);
    if (timed) {
      g_shader_cache_times.translate_us.fetch_add(uint64_t(us), std::memory_order_relaxed);
      g_shader_cache_times.tr_new.fetch_add(1, std::memory_order_relaxed);
    }
    if (!REXCVAR_GET(pgr4_native_shader_dump_dir).empty() && translation->is_valid()) {
      char name[64];
      std::snprintf(name, sizeof(name), "%016llX_%016llX.%s.dxbc",
                    static_cast<unsigned long long>(shader.ucode_data_hash()),
                    static_cast<unsigned long long>(modification), Stage(shader));
      const std::vector<uint8_t>& binary = translation->translated_binary();
      DumpFile(name, binary.data(), binary.size());
    }
    if (!translation->is_valid()) {
      REXLOG_ERROR("pgr4 native: {} shader {:016X} modification {:016X} failed to translate",
                   shader.type() == rex::graphics::xenos::ShaderType::kVertex ? "vertex" : "pixel",
                   shader.ucode_data_hash(), modification);
    }
    lock.lock();
    stats_.translate_us += us;
    stats_.max_translate_us = std::max(stats_.max_translate_us, us);
    ++stats_.translations;
    if (!translation->is_valid()) ++stats_.failures;
    busy_.erase(&shader);
    busy_cv_.notify_all();
  }
  return translation->is_valid() ? translation : nullptr;
}

}  // namespace pgr4::native
