// pgr4-native PGR4 native renderer: pipelines that survive runs.
//
// PipelineStore: the shaders (guest ucode) and pipeline keys DrawRenderer has created
// pipelines for, in <cache_root>\pgr4-native\pipelines.bin. Every pipeline record carries the
// session that last created or used it; a later session's use is a 16-byte touch record,
// appended and flushed once per frame (the game is usually killed, not shut down). At
// start-up the store counts its session up, drops the records no recent session used
// (kKeepSessions) and rewrites the file, so the store stays the size of what the player plays
// instead of everything they ever played, and DrawRenderer prewarms (translates and creates
// ahead of the first draw) only what the last kHotSessions sessions used, most recently used
// first. Threading: the renderer's thread (DrawRenderer's On* calls) only.
//
// PipelineLibrary: an ID3D12PipelineLibrary in <cache_root>\pgr4-native\pipelines.d3d12lib, so
// the driver's compiled pipelines are loaded instead of compiled again. Saved by a pipeline
// worker when they have been idle for a while. Threading: Open once, before any other call;
// Create from any thread; Save from any thread, one at a time (SetSaveWait).
#pragma once

#include <d3d12.h>
#include <wrl/client.h>

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <mutex>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace pgr4::native {

class PipelineStore {
 public:
  struct Shader {
    uint32_t type;                // xenos::ShaderType
    std::vector<uint32_t> ucode;  // as in guest memory (big-endian)
  };
  struct Pipeline {
    uint64_t vs_hash, vs_mod, ps_hash, ps_mod;  // ucode_data_hash and modification; ps_hash 0: none
    uint32_t last_session;                      // the session that last created or used it
    std::vector<uint8_t> key;                   // the pipeline key with its shader pointers zeroed
  };
  static constexpr uint32_t kNoEntry = ~0u;

  ~PipelineStore();

  // Reads <dir>\pipelines.bin (started over if its header does not match the format, key_size
  // and key_version, or cut at the last whole record), counts its session up, evicts what no
  // recent session used, rewrites the file and opens it for appending. Stays closed if
  // key_size is over kMaxKeySize.
  // base_list: a pipelines.bin of the same format whose records are imported as the other
  // scales' are (the list shipped with the game), or empty.
  void Open(const std::filesystem::path& dir, uint32_t key_size, uint32_t key_version,
            const std::filesystem::path& base_list = {});
  bool is_open() const { return file_ != nullptr; }

  // Records from earlier runs, most recently used first. The first hot_count() (the last
  // kHotSessions sessions', at most kPrewarmMax) are what a run prewarms; the rest compile on
  // demand if they come up.
  const std::vector<Pipeline>& loaded_pipelines() const { return loaded_pipelines_; }
  size_t hot_count() const { return hot_count_; }
  // Local change (29/12/2026, pgr4_native_prewarm): nothing made ahead this run.
  void NoPrewarm() { hot_count_ = 0; }
  const Shader* loaded_shader(uint64_t hash) const {
    auto it = loaded_shaders_.find(hash);
    return it == loaded_shaders_.end() ? nullptr : &it->second;
  }

  // Appends what is not in the file yet. host_ucode: Shader::ucode_dwords() (host order). key:
  // the key_size bytes given to Open. A recorded pipeline's last_session is this session.
  void RecordShader(uint32_t type, uint64_t hash, const uint32_t* host_ucode, size_t dwords);
  void RecordPipeline(uint64_t vs_hash, uint64_t vs_mod, uint64_t ps_hash, uint64_t ps_mod,
                      const void* key);
  // Marks a record used this session: the loaded pipeline with this key (nothing if there is
  // none; a pipeline recorded this session needs none), or the loaded_pipelines() index a
  // prewarmed pipeline carries in DrawRenderer's Pipeline::store_entry. One 16-byte record per
  // pipeline per session.
  void TouchRecord(uint64_t vs_hash, uint64_t vs_mod, uint64_t ps_hash, uint64_t ps_mod,
                   const void* key);
  void TouchEntry(uint32_t index);
  // Development (22/11/2026, the race probe in draw.cpp): whether this record was loaded at the
  // start (the base list, the other scales' and this scale's store), so the launcher's
  // precompile had it.
  bool HasLoadedRecord(uint64_t vs_hash, uint64_t vs_mod, uint64_t ps_hash, uint64_t ps_mod,
                       const void* key) const {
    return entry_by_hash_.count(RecordHash(vs_hash, vs_mod, ps_hash, ps_mod, key, key_size_)) != 0;
  }
  // Once per frame: makes the records appended since the last call durable.
  void Flush();

  static constexpr uint32_t kMaxKeySize = 256;
  // Sessions a record survives without a use, and how far back prewarm covers.
  // Local change (pgr4 project): 32 and 16 (pgr4-native: 8 and 3). Every launch and every
  // pipeline rebuild (the overlay's scale) is a session, and a collision's or a track's pipelines
  // left prewarm, then the store, before they were needed again: a freeze each time.
  // 1000 and 1000 (31/10/2026): every city and garage once driven stays and is prewarmed, for a
  // cache that covers the whole game (about 700 pipelines a city). Finite only so the pipelines
  // of shader versions no longer made (a tuning value tried once) leave in the end.
  static constexpr uint32_t kKeepSessions = 1000, kHotSessions = 1000;
  // Local change (18/11/2026, Tazz: mini-freezes switching to the cockpit view): 65536 (16384
  // before). The launcher's precompile puts every recorded pipeline in the library, but a run
  // prewarmed 16384 of 18040: the other 1656, the least used (a view seldom driven in, as the
  // cockpit of a car), were made at their first draw, dozens at once at a change of view. All of
  // them now, in the background as before: about a second more of prewarm and some 20 to 60 MB
  // of the driver's memory (the library: 213 MB for 17 700 pipelines). Still finite for a store
  // that would grow without end.
  static constexpr size_t kPrewarmMax = 65536;  // TEST (18/11): the flicker's cause, measured

 private:
  // The record's identity: over the hashes, modifications and key, not the session.
  static uint64_t RecordHash(uint64_t vs_hash, uint64_t vs_mod, uint64_t ps_hash, uint64_t ps_mod,
                             const void* key, uint32_t key_size);
  void AppendTouch(uint64_t record_hash);

  std::FILE* file_ = nullptr;
  uint32_t key_size_ = 0, session_ = 0;
  bool dirty_ = false;
  std::unordered_map<uint64_t, Shader> loaded_shaders_;
  std::vector<Pipeline> loaded_pipelines_;
  std::vector<uint64_t> record_hashes_;                   // per loaded pipeline
  std::unordered_map<uint64_t, uint32_t> entry_by_hash_;  // record hash -> loaded index
  size_t hot_count_ = 0;
  std::unordered_set<uint64_t> shaders_written_, pipelines_written_;
};

class PipelineLibrary {
 public:
  // root_signature_hash: CreateBindlessRootSignature's blob_hash. A pipeline stored with another
  // root signature does not load with this one, so it is part of every name.
  void Open(ID3D12Device* device, const std::filesystem::path& path, uint64_t root_signature_hash);
  // Local change (22/11/2026): the small library beside it (pipelines.delta.d3d12lib) for the
  // pipelines compiled while playing, the only one saved then (delta), and the precompile's fold
  // (fold): those found in the small one stored in the big one, the small one removed at its save.
  // Set before Open.
  void SetDelta(bool delta, bool fold) {
    delta_on_ = delta;
    fold_ = fold;
  }
  // Local change (05/12/2026, the precompile's serialized tail): Create's bypass (the same pipeline
  // already on another worker) compiles with busy_mutex_ released (on), or held through the whole
  // driver compile as before (off), which kept every other worker waiting behind it. Set before Open.
  void SetBypassUnlocked(bool unlocked) { bypass_unlocked_ = unlocked; }
  // Development (05/12/2026): Calls, the slowest driver calls and the driver's calls at once counted
  // (pgr4_native_precompile_probe); off, Create's calls are made bare. Set before Open.
  void SetProbe(bool probe) { probe_ = probe; }
  bool bypass_unlocked() const { return bypass_unlocked_; }
  // Local change (20/12/2026): Save first waits for the save another thread has in progress (on), or
  // runs beside it as before (off). The precompile's end called Save while its worker was writing
  // the big library: nothing left to save in its eyes, so it removed the small library and exited,
  // the worker's file cut (pipelines.d3d12lib.tmp left, the new pipelines lost). Set before Open.
  void SetSaveWait(bool wait) { save_wait_ = wait; }
  // The big library's unfinished file is there: a save cut, failed or still being written.
  bool unfinished_file() const;
  // Loads the pipeline from the library (local change: else from the small one), or creates it and
  // stores it there (the small one while playing). *loaded: whether it came from a library.
  HRESULT Create(const D3D12_GRAPHICS_PIPELINE_STATE_DESC& desc, ID3D12PipelineState** out,
                 bool* loaded);
  bool dirty() const {
    return dirty_.load(std::memory_order_relaxed) || delta_dirty_.load(std::memory_order_relaxed);
  }
  // Writes the library if a pipeline was stored since the last save (local change: the small one
  // alone while playing; with the fold, the big one, then the small one removed).
  void Save();
  // Development (22/11/2026, the race probe in draw.cpp): the saves done, their whole time
  // (serialize and write), and whether one is running now.
  uint32_t saves() const { return saves_.load(std::memory_order_relaxed); }
  uint64_t save_us() const { return save_us_.load(std::memory_order_relaxed); }
  bool saving() const { return saving_.load(std::memory_order_relaxed); }
  // Local change (22/11/2026, the precompile's new pipelines only): whether the library was read
  // from its file (else new, or the file not usable), and the pipelines compiled and stored in it
  // by this process.
  bool from_file() const { return !blob_.empty(); }
  uint32_t stored() const { return stored_.load(std::memory_order_relaxed); }
  // Local change (05/12/2026, the precompile's probe): pipelines created beside the library because
  // another worker had the same one in hand (Create: compiled twice, stored once by the other).
  uint32_t bypassed() const { return bypassed_.load(std::memory_order_relaxed); }
  // Development (05/12/2026, the precompile's timeline): Create's calls apart, each counted with its
  // wall and CPU time in microseconds: LoadGraphicsPipeline [0] found, [1] not found,
  // CreateGraphicsPipelineState (the driver) [2] on the library's path, [4] on the bypass (the same
  // pipeline in another worker's hands), [3] StorePipeline. Every driver call is also counted by
  // what else was in the driver with the same pipeline: [5] it came in while the same one was being
  // compiled there, [6] the same one came in while it was, [7] neither. The wait for busy_mutex_;
  // the driver calls at once (summed at each call's start, and its peak).
  static constexpr int kCallSlots = 8;
  struct CallTally {
    uint64_t calls[kCallSlots] = {}, wall_us[kCallSlots] = {}, cpu_us[kCallSlots] = {};
    uint64_t busy_wait_us = 0, bypassed = 0, driver_at_once_sum = 0, driver_at_once_max = 0;
  };
  // The slowest driver call (development): since the last TakeSlowest, and of the whole run.
  struct SlowCall {
    uint64_t wall_us = 0, cpu_us = 0, hash = 0;
    uint32_t vs_bytes = 0, ps_bytes = 0, at_once = 0;
    bool bypass = false, joined = false, was_joined = false;
  };
  SlowCall TakeSlowest() {
    std::lock_guard<std::mutex> lock(driver_mutex_);
    SlowCall s = slowest_window_;
    slowest_window_ = {};
    return s;
  }
  SlowCall SlowestOfRun() {
    std::lock_guard<std::mutex> lock(driver_mutex_);
    return slowest_run_;
  }
  CallTally Calls() const {
    CallTally t;
    t.driver_at_once_sum = driver_at_once_sum_.load(std::memory_order_relaxed);
    t.driver_at_once_max = driver_at_once_max_.load(std::memory_order_relaxed);
    for (int k = 0; k < kCallSlots; ++k) {
      t.calls[k] = calls_[k].load(std::memory_order_relaxed);
      t.wall_us[k] = call_wall_us_[k].load(std::memory_order_relaxed);
      t.cpu_us[k] = call_cpu_us_[k].load(std::memory_order_relaxed);
    }
    t.busy_wait_us = busy_wait_us_.load(std::memory_order_relaxed);
    t.bypassed = bypassed_.load(std::memory_order_relaxed);
    return t;
  }

 private:
  std::atomic<uint64_t> calls_[kCallSlots]{}, call_wall_us_[kCallSlots]{}, call_cpu_us_[kCallSlots]{};
  // Development (05/12/2026): the driver's calls by pipeline (Driver).
  HRESULT Driver(const D3D12_GRAPHICS_PIPELINE_STATE_DESC& desc, ID3D12PipelineState** out,
                 uint64_t h, bool bypass);
  struct InDriver {
    uint32_t now = 0;      // calls of this pipeline in the driver now
    uint64_t entered = 0;  // calls of it that came in, while any was there
  };
  std::mutex driver_mutex_;
  std::unordered_map<uint64_t, InDriver> in_driver_;
  std::atomic<uint64_t> driver_now_{0}, driver_at_once_sum_{0}, driver_at_once_max_{0};
  SlowCall slowest_window_, slowest_run_;
  std::atomic<uint64_t> busy_wait_us_{0};
  ID3D12Device* device_ = nullptr;
  std::vector<uint8_t> blob_;  // must outlive library_, so it is declared first
  Microsoft::WRL::ComPtr<ID3D12PipelineLibrary> library_;
  std::filesystem::path path_;
  uint64_t root_signature_hash_ = 0;
  std::atomic<bool> dirty_{false};
  std::atomic<uint32_t> loaded_{0}, stored_{0}, bypassed_{0};
  std::atomic<uint32_t> saves_{0};
  std::atomic<uint64_t> save_us_{0};
  std::atomic<bool> saving_{false};
  std::mutex save_mutex_;  // one save at a time (SetSaveWait)
  bool save_wait_ = true;  // SetSaveWait
  // Local change (22/11/2026): the small library (SetDelta).
  bool delta_on_ = false, fold_ = false;
  bool bypass_unlocked_ = true;  // SetBypassUnlocked
  bool probe_ = false;           // SetProbe
  std::vector<uint8_t> delta_blob_;  // must outlive delta_
  Microsoft::WRL::ComPtr<ID3D12PipelineLibrary> delta_;
  std::filesystem::path delta_path_;
  std::atomic<bool> delta_dirty_{false};
  bool delta_removed_ = false;  // the precompile removed its file (Save)
  std::atomic<uint32_t> delta_loaded_{0}, folded_{0};
  // Writes one library (serialized whole) to its file through a .tmp; false if it failed.
  bool Write(ID3D12PipelineLibrary* lib, const std::filesystem::path& path, const char* what);
  // Names being loaded or stored: the library does not synchronize two loads of one pipeline.
  std::mutex busy_mutex_;
  std::unordered_set<uint64_t> busy_;
};

}  // namespace pgr4::native
