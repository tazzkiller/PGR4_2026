// Local addition (23/12/2026), development: the copies' probe (Tazz: "tu peux trouver tous les éléments
// dans ce cas ?"). Never in the release: only with the capture directory (g_pgr4_dev) and
// pgr4_native_copy_probe, read at each frame.
//
// The two faults found with DLSS-G and the GPU saturated came from draws of one kind: the first after
// a copy of a target (a compute pass), drawn with values the driver had kept from before (the menus'
// sky; the lamps' halos, their blur's input from the race before). This probe follows every such draw
// and every copy, in values:
//   copy_probe.csv
//     copy: each resolve of each frame: its destination and what it holds (32 x 32 texels of it: the
//           mean color, the highest, a hash of their bits), how many draws made it, the first of them;
//     draw: the first draw after a pass that is no draw's, each time its textures or its pixel
//           constants are not those it had the frame before.
//   run.log, every ten seconds: the destinations whose content came back, bit for bit, to that of an
//   older frame after others between them, as the halos' frozen image did (58 frames of 1 100).
//
// The probe's pass follows the copy's own, before any draw: the next draw stays the first after a
// compute pass, as without it. Everything here runs on the render thread.
#pragma once

#include <d3d12.h>

#include <atomic>
#include <cstdint>

namespace pgr4::native {

class CopyProbe {
 public:
  // The first draw after a pass, as Draw prepared it.
  struct Draw {
    uint64_t vs = 0, ps = 0;
    const void* pso = nullptr;
    bool second = false;              // drawn with a second pipeline (pgr4_native_*_second_pipeline)
    const uint32_t* views = nullptr;  // the pixel shader's textures' views
    uint32_t n_views = 0;
    uint32_t texture = 0;             // tf0's address
    const uint64_t* used = nullptr;   // the pixel shader's constants, a bit each (256)
    const uint32_t* constants = nullptr;  // c0 of the 256
    uint32_t surface = 0;             // RB_SURFACE_INFO
  };

  static bool On() { return on_.load(std::memory_order_relaxed); }
  static void BeginFrame(ID3D12Device* device, uint64_t frame, uint64_t fence, uint64_t completed);
  // A pass that is no draw's was recorded.
  static void OnBreak() { after_pass_ = true; }
  // At each draw: whether it is the first after such a pass.
  static bool Count(const void* pso) {
    previous_pso_ = last_pso_;
    last_pso_ = pso;
    ++draws_;
    return after_pass_;
  }
  static void First(const Draw& d);
  // After a resolve into `image` (readable by the shaders; `view`: its format's).
  static void OnCopy(ID3D12GraphicsCommandList* list, uint32_t address, uint32_t guest_format,
                     ID3D12Resource* image, DXGI_FORMAT view);
  static void OnSwap(ID3D12GraphicsCommandList* list);

 private:
  static inline std::atomic<bool> on_{false};
  static inline bool after_pass_ = false;
  static inline const void* last_pso_ = nullptr;
  static inline const void* previous_pso_ = nullptr;
  static inline uint32_t draws_ = 0;  // since the last copy
};

}  // namespace pgr4::native
