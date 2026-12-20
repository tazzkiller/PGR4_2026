// The sound's stages probe (local change, pgr4 project, 20/12/2026, development only: needs
// pgr4_native_capture_dir). Tazz: the DTM Mercedes sounds saturated, and poorer than the waves on
// the disc; the output itself clips nothing. It only reads: every hooked function runs as it is.
//
// From the game's code (work/rea, work/audit_audio/code):
// - sub_82803D88 renders each instance, in blocks of 256 samples; what it hands the nodes is the
//   instance + 4: the frame at +4, the nodes' base at +0x14, the buffers' base at +0x18.
// - sub_82806450(voice, out, that) renders an XMA voice: 1 when it wrote a block (256 floats a
//   channel), 0 when it had none. It reads one half buffer of 1024 samples (voice +28) while the
//   decoder fills the other (+29, +32 samples so far); at its end, the other not full yet, it fills
//   the block up with silence and sets +115, and the next blocks wait (0, nothing written) until it
//   is. +114: the wave still has data to decode. So silence in the middle of a wave is a decoder
//   that came too late: the console's chip keeps ahead by itself.
// - sub_827E45A8(node, that, 1) runs a summing mixer's effects (up to 8: type +0x44 + 8 i, offset
//   +0x48 + 8 i) on its buffer (+8 a float index, +0x18 channels of 256 floats), unless the node was
//   rendered already (+0x10 the frame).
//
// What it gives:
// - a line every 10 s: the XMA voices' blocks, those cut or missing (FAULT);
// - the player's car and System.dat, block by block, in <capture dir>/audio/stages_0..3.bin, 40 s
//   each in turn (the last 120 to 160 s kept), while the player's car sounds. Little-endian record
//   headers (Record below), the game's own bytes (big-endian) after them.
#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/logging.h>
#include <rex/ppc/context.h>
#include <rex/ppc/func.h>

#include <fmt/format.h>

#include <algorithm>
#include <bit>
#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <cstring>
#include <deque>
#include <filesystem>
#include <fstream>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

REXCVAR_DECLARE(std::string, pgr4_native_capture_dir);
REXCVAR_DEFINE_BOOL(pgr4_audio_stages_probe, false, "PGR4",
                    "Development (with pgr4_native_capture_dir only): each stage of the player's car's sound "
                    "recorded, and the XMA voices' blocks missing, every 10 s");

REX_EXTERN(__imp__sub_827E45A8);

// The sound instance of a pad's vehicle (pgr4_haptics_csp.cpp), 0 for none.
uint32_t Pgr4PadSoundInstance(const uint8_t* base, int pad);

namespace {

const uint8_t* GP(const uint8_t* base, uint32_t a) { return base + a + (a >= 0xE0000000u ? 0x1000u : 0u); }
uint32_t U32(const uint8_t* base, uint32_t a) {
  const uint8_t* p = GP(base, a);
  return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3];
}
float F32(const uint8_t* base, uint32_t a) { return std::bit_cast<float>(U32(base, a)); }

bool Enabled() {
  return REXCVAR_GET(pgr4_audio_stages_probe) && !REXCVAR_GET(pgr4_native_capture_dir).empty();
}

// The writer: its own thread, so the game's audio thread only copies.
class Writer {
 public:
  void Put(const void* data, size_t bytes) {
    const auto* p = static_cast<const uint8_t*>(data);
    chunk_.insert(chunk_.end(), p, p + bytes);
  }
  // At the end of a block.
  void Commit() {
    if (chunk_.size() >= (1u << 20)) Send({});
  }
  void Open(const std::string& path) { Send(path); }
  size_t lost() const { return lost_; }

 private:
  struct Item {
    std::vector<uint8_t> data;
    std::string open;
  };
  void Send(const std::string& open) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!started_) {
      started_ = true;
      std::thread([this] { Run(); }).detach();
    }
    if (queued_ > (256u << 20)) {
      lost_ += chunk_.size();
      chunk_.clear();
    }
    queued_ += chunk_.size();
    items_.push_back({std::move(chunk_), open});
    chunk_ = {};
    chunk_.reserve((1u << 20) + (256u << 10));
    ready_.notify_one();
  }
  void Run() {
    std::ofstream file;
    for (;;) {
      Item item;
      {
        std::unique_lock<std::mutex> lock(mutex_);
        ready_.wait(lock, [&] { return !items_.empty(); });
        item = std::move(items_.front());
        items_.pop_front();
        queued_ -= item.data.size();
      }
      if (file.is_open())
        file.write(reinterpret_cast<const char*>(item.data.data()), std::streamsize(item.data.size()));
      if (!item.open.empty()) {
        if (file.is_open()) file.close();
        file.open(item.open, std::ios::binary | std::ios::trunc);
      } else if (file.is_open()) {
        file.flush();
      }
    }
  }
  std::vector<uint8_t> chunk_;
  std::mutex mutex_;
  std::condition_variable ready_;
  std::deque<Item> items_;
  size_t queued_ = 0, lost_ = 0;
  bool started_ = false;
};
Writer& Out() {
  static Writer* writer = new Writer;  // never destroyed: its thread outlives the statics
  return *writer;
}

// A record: this, then `bytes` bytes.
//  'G' a graph's components: for each, its index, class and address (u32 each, little-endian), its
//      name (64 bytes) and its first 256 bytes.
//  'V' an XMA voice's block: the voice's 320 bytes before and after, 64 bytes of its wave, the block
//      written (channels x 1024 bytes). `node` the voice's offset, `result` what it returned.
//  'M' a mixer's: the node's 512 bytes, the state (256 bytes) of each of its effects before them, the
//      samples before the effects, then after. `node` the node's offset, `result` its effects.
struct Record {
  uint32_t magic = 0x53475453;  // "STGS"
  uint32_t kind = 0, frame = 0, instance = 0, graph = 0, node = 0, channels = 0, result = 0, bytes = 0;
  float t = 0.0f;
};

// This block's choice (the game's audio thread only).
struct Block {
  uint32_t frame = ~0u;
  uint32_t car = 0;  // the player's car's instance
  bool recording = false;
  int file = -1;
  uint32_t blocks = 0;                        // in this file
  uint32_t voices = 0, last_voices = 0;       // the car's real voices in this block, the one before
  std::unordered_map<uint32_t, bool> system;  // a graph: System.dat's
  std::map<uint32_t, bool> described;         // graphs written in this file
} g_block;

struct VoiceState {
  uint32_t playback = 0;
  bool produced = false;
  uint32_t waiting = 0;
};
struct Stats {
  std::chrono::steady_clock::time_point since = std::chrono::steady_clock::now();
  uint64_t calls = 0, produced = 0, waits = 0, cut = 0, silent_samples = 0, car_waits = 0, car_cut = 0;
  uint32_t starts = 0, start_wait_max = 0, ends = 0;
  float ratio_max = 0.0f;
  uint64_t recorded = 0;
  std::string first;
} g_stats;
std::unordered_map<uint32_t, VoiceState> g_voices;

std::string Text(const uint8_t* base, uint32_t a, size_t most) {
  std::string s;
  if (a < 0x10000u) return s;
  for (size_t i = 0; i < most; ++i) {
    const char c = char(*GP(base, a + uint32_t(i)));
    if (c < 32 || c > 126) break;
    s += c;
  }
  return s;
}

void Describe(const uint8_t* base, uint32_t instance, uint32_t graph) {
  if (!g_block.described.try_emplace(graph, true).second) return;
  const uint32_t count = U32(base, graph + 0x34), list = U32(base, graph + 0x2C);
  if (count == 0 || count > 4096 || list < 0x10000u) return;
  Record r;
  r.kind = 'G';
  r.frame = g_block.frame;
  r.instance = instance;
  r.graph = graph;
  r.node = count;
  r.bytes = count * (12 + 64 + 256);
  Out().Put(&r, sizeof(r));
  for (uint32_t i = 0; i < count; ++i) {
    const uint32_t c = U32(base, list + 4 * i);
    const uint32_t head[3] = {i, U32(base, c), c};
    char name[64] = {};
    const std::string n = Text(base, U32(base, c + 4), 63);
    std::memcpy(name, n.data(), n.size());
    Out().Put(head, sizeof(head));
    Out().Put(name, sizeof(name));
    Out().Put(GP(base, c), 256);
  }
}

// At the first call of a block. `that`: the instance + 4.
void NewBlock(const uint8_t* base, uint32_t that) {
  const uint32_t frame = U32(base, that + 4);
  if (frame == g_block.frame) return;
  g_block.frame = frame;
  g_block.last_voices = g_block.voices;
  g_block.voices = 0;
  g_block.car = Pgr4PadSoundInstance(base, 0);
  g_block.recording = g_block.car != 0 && g_block.last_voices >= 2;
  if (g_block.recording) {
    if (g_block.file < 0 || ++g_block.blocks >= 40u * 48000u / 256u) {
      g_block.file = (g_block.file + 1) % 4;
      g_block.blocks = 0;
      g_block.described.clear();
      const std::string dir = REXCVAR_GET(pgr4_native_capture_dir) + "/audio";
      std::error_code ec;
      std::filesystem::create_directories(dir, ec);
      Out().Open(fmt::format("{}/stages_{}.bin", dir, g_block.file));
      REXLOG_INFO("PGR4 sound stages: recording stages_{}.bin, the car's instance {:08X}", g_block.file,
                  g_block.car);
    }
    ++g_stats.recorded;
  }
  Out().Commit();

  const auto now = std::chrono::steady_clock::now();
  if (now - g_stats.since < std::chrono::seconds(10)) return;
  const Stats& s = g_stats;
  if (s.calls)
    REXLOG_INFO("PGR4 sound stages over 10 s: XMA voices {} blocks asked, {} played; in the middle of a wave {} "
                "missing and {} cut short ({} silent samples), of which the player's car {} and {}; {} starts "
                "(at most {} blocks late), {} ends; highest speed x{:.3f}; {} blocks recorded, {} bytes lost{}{}",
                s.calls, s.produced, s.waits, s.cut, s.silent_samples, s.car_waits, s.car_cut, s.starts,
                s.start_wait_max, s.ends, s.ratio_max, s.recorded, Out().lost(),
                s.first.empty() ? "" : "; first: " + s.first,
                s.waits || s.cut ? " FAULT: the decoder came too late" : "");
  g_stats = {};
  if (g_voices.size() > 4096) g_voices.clear();
}

bool Wanted(const uint8_t* base, uint32_t instance, uint32_t graph) {
  if (!g_block.recording) return false;
  if (instance == g_block.car) return true;
  auto [it, added] = g_block.system.try_emplace(graph, false);
  if (added) it->second = Text(base, U32(base, graph + 4), 128).find("System") != std::string::npos;
  return it->second;
}

uint8_t g_voice_before[320];

}  // namespace

// Around sub_82806450 (its hook is in pgr4_hooks.cpp), on the game's audio thread.
bool Pgr4StageVoiceBefore(const uint8_t* base, uint32_t voice, uint32_t that) {
  if (!Enabled() || that == 0) return false;
  NewBlock(base, that);
  std::memcpy(g_voice_before, GP(base, voice), sizeof(g_voice_before));
  return true;
}
void Pgr4StageVoiceAfter(const uint8_t* base, uint32_t voice, uint32_t out, uint32_t that, uint32_t result) {
  const uint32_t instance = that - 4, graph = U32(base, instance + 0x24);
  const uint8_t* v = GP(base, voice);
  const uint32_t channels = std::clamp<uint32_t>(v[36], 1, 2);
  const bool car = instance == g_block.car, played = (result & 0xFF) != 0;
  const bool decoding = v[114] != 0;  // data still to come
  const float ratio = v[124] ? F32(base, voice + 108) : 1.0f;
  VoiceState& state = g_voices[voice];
  if (state.playback != U32(base, voice + 80)) state = {U32(base, voice + 80), false, 0};
  Stats& s = g_stats;
  ++s.calls;
  std::string what;
  if (played) {
    ++s.produced;
    s.ratio_max = std::max(s.ratio_max, ratio);
    if (car) ++g_block.voices;
    if (!state.produced) {
      ++s.starts;
      s.start_wait_max = std::max(s.start_wait_max, state.waiting);
    }
    state.produced = true;
    if (v[115] && !g_voice_before[115] && decoding) {
      uint32_t silent = 0;
      while (silent < 256 && U32(base, out + 4 * (255 - silent)) == 0) ++silent;
      if (silent) {  // else the half buffer ended with the block: nothing lost yet
        ++s.cut;
        s.silent_samples += silent;
        if (car) ++s.car_cut;
        what = fmt::format("cut, {} silent samples", silent);
      }
    }
    state.waiting = 0;
  } else if (decoding) {
    ++state.waiting;
    if (state.produced) {
      ++s.waits;
      s.silent_samples += 256;
      if (car) ++s.car_waits;
      what = "a block missing";
    }
  } else {
    ++s.ends;
    state.produced = false;
  }
  if (!what.empty() && s.first.empty())
    s.first = fmt::format("voice {:08X} ({} ch, x{:.3f}, half buffers read {} filled {} with {} samples){}: {}",
                          voice, channels, ratio, v[28], v[29], U32(base, voice + 32),
                          car ? " of the player's car" : "", what);

  if (!Wanted(base, instance, graph)) return;
  Describe(base, instance, graph);
  Record r;
  r.kind = 'V';
  r.frame = g_block.frame;
  r.instance = instance;
  r.graph = graph;
  r.node = voice - U32(base, that + 0x14);
  r.channels = channels;
  r.result = result & 0xFF;
  r.t = F32(base, that + 0xC);
  r.bytes = 320 + 320 + 64 + channels * 1024;
  Out().Put(&r, sizeof(r));
  Out().Put(g_voice_before, 320);
  Out().Put(v, 320);
  uint8_t wave[64] = {};
  if (const uint32_t data = U32(base, voice + 52); data >= 0x10000u) std::memcpy(wave, GP(base, data), 64);
  Out().Put(wave, 64);
  Out().Put(GP(base, out), channels * 1024);
}

// A summing mixer's effects.
REX_HOOK_RAW(sub_827E45A8) {
  const uint32_t node = ctx.r3.u32, that = ctx.r4.u32;
  if (!Enabled()) {
    __imp__sub_827E45A8(ctx, base);
    return;
  }
  NewBlock(base, that);
  const uint32_t instance = that - 4, graph = U32(base, instance + 0x24);
  const uint32_t channels = U32(base, node + 0x18);
  // Rendered already in this frame: the game runs no effect.
  if (!Wanted(base, instance, graph) || channels == 0 || channels > 6 ||
      U32(base, node + 0x10) == U32(base, that + 4)) {
    __imp__sub_827E45A8(ctx, base);
    return;
  }
  Describe(base, instance, graph);
  const uint32_t nodes = U32(base, that + 0x14);
  const uint32_t samples = U32(base, node + 8) * 4 + U32(base, that + 0x18);
  uint32_t effects[8], count = 0;
  for (uint32_t i = 0; i < 8; ++i)
    if (U32(base, node + 0x44 + 8 * i) != 0xFFFFFFFFu) effects[count++] = nodes + U32(base, node + 0x48 + 8 * i);
  Record r;
  r.kind = 'M';
  r.frame = g_block.frame;
  r.instance = instance;
  r.graph = graph;
  r.node = node - nodes;
  r.channels = channels;
  r.result = count;
  r.t = F32(base, that + 0xC);
  r.bytes = 512 + 256 * count + 2 * 1024 * channels;
  Out().Put(&r, sizeof(r));
  Out().Put(GP(base, node), 512);
  for (uint32_t i = 0; i < count; ++i) Out().Put(GP(base, effects[i]), 256);
  Out().Put(GP(base, samples), 1024 * channels);
  __imp__sub_827E45A8(ctx, base);
  Out().Put(GP(base, samples), 1024 * channels);
}
