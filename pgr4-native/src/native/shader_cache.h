// Ucode -> DXBC cache of the native renderer. Shaders are keyed by the XXH3 hash of their
// guest (big-endian) ucode, the same ucode_data_hash the Xenos plugin uses in its dumps and in
// its shader storage (.xsh), and translations by (shader, modification).
// Threading: Translate from any thread (local change, 22/11/2026: the prewarm's own thread too),
// under translate_mutex_ (one translator; a shader's translations map). Load and Find take a lock: Load
// also runs on the guest thread (DrawRenderer::Prepare in render thread mode, and
// BoolSpecializer::Create) while the recording thread calls it from Prewarm, and Find serves
// DrawRenderer::ShaderDisassembly.
#pragma once

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <rex/string/buffer.h>

#include "shader_translate.h"

namespace pgr4::native {

struct ShaderCacheStats {
  uint64_t shaders = 0;       // distinct ucode loaded
  uint64_t translations = 0;  // distinct (ucode, modification) translated
  uint64_t failures = 0;      // translations that came out invalid
  double analyze_us = 0;      // total ucode analysis time
  double translate_us = 0;    // total translation time
  double max_translate_us = 0;
};

// Development (04/12/2026, Tazz: « sonde-le », the first race's loading after the launcher's
// precompile): Load's and Translate's time split, in microseconds summed over the threads calling
// them; counted only with g_pgr4_dev (draw.cpp: the capture dir set), never in a release. Load: the
// load lock's wait, the wait for another thread analyzing the same ucode, the analysis; Translate:
// the translate lock's wait, the wait for another thread translating the same shader, the
// translation. Calls and new ones (analyzed, translated).
struct ShaderCacheTimes {
  std::atomic<uint64_t> load_calls{0}, load_new{0}, load_lock_us{0}, load_other_us{0},
      analyze_us{0};
  // pgr4_native_shader_load_shared_lookup: the shaders found under the shared lock, its wait.
  std::atomic<uint64_t> load_shared_hits{0}, load_shared_us{0};
  // The load lock held (sum, longest), taken back after an analysis (its wait), shaders_rw_'s
  // exclusive wait (inside the load lock), AnalyzeUcode alone.
  std::atomic<uint64_t> load_hold_us{0}, load_hold_max_us{0}, load_holds{0}, load_relock_us{0},
      load_write_us{0};
  // The holds split (ns): on the CPU (the thread's cycles), the find, the new DxbcShader, the
  // loading mark, the mark's end and the wake-up (notify_all), the add; the wait's predicate
  // checks (those past one per Load: re-checks after a wake-up).
  std::atomic<uint64_t> hold_cpu_ns{0}, hold_find_ns{0}, hold_make_ns{0}, hold_insert_ns{0},
      hold_notify_ns{0}, hold_emplace_ns{0}, load_cv_checks{0};
  std::atomic<uint64_t> tr_calls{0}, tr_new{0}, tr_lock_us{0}, tr_other_us{0}, translate_us{0};
};
extern ShaderCacheTimes g_shader_cache_times;

class ShaderCache {
 public:
  ShaderCache();
  ~ShaderCache();

  const DxbcShaderTranslator& translator() const { return translator_; }

  // ucode: dword_count dwords as they are in guest memory (big-endian). Analyzes new ucode.
  DxbcShader* Load(rex::graphics::xenos::ShaderType type, const uint32_t* guest_ucode,
                   uint32_t dword_count);

  // Returns the translation for the modification, translating it on first use; nullptr if it is
  // invalid (counted in stats().failures and logged once). Local change (22/11/2026): with `own`,
  // that translator (one per thread: MakeTranslator), else the cache's; a shader translated by one
  // thread at a time (the first translation sets its bindings), the others wait for it.
  DxbcShader::Translation* Translate(DxbcShader& shader, uint64_t modification,
                                     DxbcShaderTranslator* own = nullptr);
  // Local change (22/11/2026): a translator made as the cache's (the same bytecode), for a thread.
  std::unique_ptr<DxbcShaderTranslator> MakeTranslator() const;

  // The loaded shader with ucode hash `hash`, or nullptr.
  const DxbcShader* Find(uint64_t hash);

  // Local change (04/12/2026, pgr4_native_prewarm_shaders_first, as the engine's own storage
  // loading does it, rexglue d3d12/pipeline_cache.cpp: one thread takes a whole shader, analyzes it
  // and makes every translation it needs with its own translator, no lock shared with the others):
  // a new shader analyzed by the caller alone (nullptr: already loaded), translated by it alone
  // (TranslateOwned: nobody else sees the shader yet), then added (Adopt, under both locks once
  // for many). A shader another caller loaded meanwhile wins: the caller's copy is dropped.
  struct OwnedTally {
    uint64_t translations = 0, failures = 0;
    double analyze_us = 0, translate_us = 0, max_translate_us = 0;
  };
  std::unique_ptr<DxbcShader> AnalyzeOwned(rex::graphics::xenos::ShaderType type,
                                           const uint32_t* guest_ucode, uint32_t dword_count,
                                           OwnedTally& tally);
  DxbcShader::Translation* TranslateOwned(DxbcShader& shader, uint64_t modification,
                                          DxbcShaderTranslator& own, OwnedTally& tally);
  // The shaders moved into the cache (cleared); their tally into stats(). Returns those dropped.
  size_t Adopt(std::vector<std::unique_ptr<DxbcShader>>& owned, const OwnedTally& tally);

  // A copy, under both locks (Load and Translate write their halves).
  ShaderCacheStats stats() const {
    std::lock_guard<std::mutex> load_lock(load_mutex_);
    std::lock_guard<std::mutex> translate_lock(translate_mutex_);
    return stats_;
  }

 private:
  DxbcShaderTranslator translator_;
  rex::string::StringBuffer disasm_buffer_;
  mutable std::mutex load_mutex_;  // shaders_, disasm_buffer_, loading_, the Load half of stats_
  // Local change (22/11/2026, pgr4_native_shader_analyze_unlocked): the ucode being analyzed
  // outside load_mutex_ (each with its own text buffer); another Load of it waits for it.
  std::condition_variable load_cv_;
  std::unordered_set<uint64_t> loading_;
  // Local change (22/11/2026): each shader's translations, busy_, the Translate half of stats_;
  // translator_ under its own lock (held while it translates, outside translate_mutex_).
  mutable std::mutex translate_mutex_;
  std::mutex own_translator_mutex_;
  std::condition_variable busy_cv_;
  std::unordered_set<const DxbcShader*> busy_;  // shaders being translated
  std::unordered_map<uint64_t, std::unique_ptr<DxbcShader>> shaders_;
  // Local change (04/12/2026, pgr4_native_shader_load_shared_lookup): shaders_ written under this
  // one too (exclusive, inside load_mutex_), so Load finds a loaded shader under it shared.
  mutable std::shared_mutex shaders_rw_;
  ShaderCacheStats stats_;
};

}  // namespace pgr4::native
