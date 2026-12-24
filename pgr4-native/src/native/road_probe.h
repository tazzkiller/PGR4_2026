// Local addition (23/12/2026), development: the road probe (Tazz: with DLSS-G and the GPU saturated,
// parts of the road flicker now and then, those under lights most of all). Never in the release: only
// with the capture directory (g_pgr4_dev) and pgr4_native_road_probe, read at each frame.
//
// What it tells apart: the drawn frame wrong (a road draw's result not that of its inputs, as the sky
// in the cars' reflections was: pgr4_native_sky_second_pipeline), its inputs changing (the lamps' halo,
// a light map, our lamps), or only DLSS-G's generated frames wrong.
//
//   1. Each run of road draws, at its end (never between two of them: the sky's fault needed two draws
//      of one pipeline in a row): drawn again aside, once for each pixel's draw number, once with a
//      second pipeline of the same description, the first set just before it (never wrong for the
//      sky). A compute pass compares the scene's pixels with those, per draw.
//   2. At the Swap, a grid of 8 x 8 pixel cells: the shown image, the HUD-less copy DLSS-G gets, how
//      much of the cell differs between them, our lamps' light, the road and its draw.
//   3. What the screen shows, generated frames too: the desktop's duplication reduced to the same
//      grid, only while the game's window is in front (never another window's image).
//   4. Found alone: road draws unlike their second drawing, draws whose light jumps and comes back or
//      steps, road cells of the shown images outside the drawn frames around them, or flickering.
//
// Files in the capture directory: road_probe.csv, road_events.txt, road_event_<n>.bin (the grids around
// an event). The limits below only count; nothing drawn by the game changes.
//
// Threading: BeginFrame, TwinsFor, OnSwap on the render thread (A); Add, End on the thread that encodes
// the draws (draw.cpp's B, or A while B is idle); the screen, the grids and the pipelines have a thread
// each.
#pragma once

#include <windows.h>
#include <d3d12.h>
#include <wrl/client.h>

#include <atomic>
#include <cstdint>
#include <memory>
#include <vector>

namespace pgr4::native {

class RoadFlickerProbe {
 public:
  static constexpr uint32_t kFrameSlots = 6;   // frames waiting for the GPU at most
  static constexpr uint32_t kMaxDraws = 2040;  // of a frame (their numbers exact in R16_FLOAT)
  static constexpr uint32_t kMaxRuns = 32;     // of a frame, compared
  static constexpr uint32_t kRunViews = 4;     // the scene's color, the second drawing, numbers, output
  static constexpr uint32_t kSwapViews = 5;    // the image, the HUD-less copy, our lamps, numbers, output
  static constexpr uint32_t kViews = kFrameSlots * (kMaxRuns * kRunViews + kSwapViews);
  static constexpr uint32_t kRootSlots = 12;   // kBindlessRoot_Count
  static constexpr uint32_t kTargets = 5;      // the guest's four and the motion vectors'

  // A road pipeline's two others, made on the probe's thread.
  struct Twins {
    std::atomic<int> state{0};  // 0 being made, 1 ready, 2 failed
    Microsoft::WRL::ComPtr<ID3D12PipelineState> first, second, number;
    D3D12_GRAPHICS_PIPELINE_STATE_DESC desc{};
    std::vector<uint8_t> vs, ps, gs;
  };

  // The draws' root state, the same for all (draw.cpp Encode).
  struct Shared {
    ID3D12RootSignature* root = nullptr;
    ID3D12DescriptorHeap* views = nullptr;
    ID3D12DescriptorHeap* samplers = nullptr;
    uint32_t memory_index = 0, sampler_index = 0, view_index = 0;  // their root parameters
    D3D12_GPU_DESCRIPTOR_HANDLE memory{}, sampler{}, view{};
  };

  // A road draw as it was recorded: enough to record it again, and its values.
  struct Draw {
    const Twins* twins = nullptr;
    D3D12_GPU_VIRTUAL_ADDRESS cbv[kRootSlots] = {};  // by root parameter; 0 none
    D3D12_PRIMITIVE_TOPOLOGY topology = D3D_PRIMITIVE_TOPOLOGY_UNDEFINED;
    D3D12_VIEWPORT viewport{};
    D3D12_RECT scissor{};
    float blend[4] = {};
    uint32_t stencil_ref = 0;
    D3D12_CPU_DESCRIPTOR_HANDLE rtv[kTargets] = {};
    uint32_t rt_count = 0;
    bool motion = false;  // the last target is the motion vectors'
    D3D12_CPU_DESCRIPTOR_HANDLE dsv{};
    D3D12_INDEX_BUFFER_VIEW ibv{};
    bool has_ibv = false, indexed = false;
    uint32_t count = 0, first_index = 0;
    ID3D12Resource* color = nullptr;
    DXGI_FORMAT color_resource = DXGI_FORMAT_UNKNOWN, color_view = DXGI_FORMAT_UNKNOWN,
                color_srv = DXGI_FORMAT_UNKNOWN;
    // Values.
    uint32_t draw_index = 0;
    uint64_t ps = 0, vs = 0;
    uint32_t index_address = 0, guest_count = 0, vertices = 0;  // the mesh
    bool follows = false;  // the draw just before had the same pipeline
    uint32_t view = 0;     // split screen's
    float c5[4] = {}, c10[4] = {}, c11[4] = {}, c12[4] = {}, c15[4] = {}, c26[4] = {}, c32[4] = {},
          c33[4] = {}, c34[4] = {}, c35[4] = {}, c188[9][4] = {};
    uint32_t bools[8] = {};
    uint32_t light_map = 0, light_map_view = UINT32_MAX;  // tf14: its address, its view
    uint32_t halo = 0, halo_view = UINT32_MAX;            // tf13
    uint32_t views_hash = 0;                              // every texture's view
    uint32_t floats_hash = 0;                             // the pixel shader's constants, all
    float sys_time[4] = {}, sys_scene[4] = {};            // ours: pgr4_time, pgr4_scene
  };

  // The Swap's (renderer.cpp).
  struct Swap {
    ID3D12Resource* image = nullptr;    // PRESENT
    ID3D12Resource* hudless = nullptr;  // PRESENT, or null
    ID3D12Resource* lamps = nullptr;    // NON_PIXEL_SHADER_RESOURCE, or null
    uint32_t lamps_w = 0, lamps_h = 0;
    int32_t rect[4] = {};  // the scene's part of the image: left, top, width, height
    bool dlssg_chosen = false, dlssg_on = false, hdr = false;
    uint32_t generated = 0;
    double gpu_busy_ms = 0.0;
    uint32_t draws = 0;
    HWND window = nullptr;
  };

  // Null outside the development build or with the switch off.
  static RoadFlickerProbe* Active();
  // At each frame's start: the switches, the frames the GPU is done with.
  static void BeginFrame(ID3D12Device* device, uint64_t frame, uint64_t fence, uint64_t completed);

  bool HasViews(ID3D12DescriptorHeap* heap) const { return heap_ == heap; }
  void SetViews(ID3D12DescriptorHeap* heap, uint32_t base, uint32_t stride);
  bool twins_on() const { return twins_on_; }
  // The others of `first`, made from `desc`: null while they are not there.
  const Twins* TwinsFor(ID3D12PipelineState* first, const D3D12_GRAPHICS_PIPELINE_STATE_DESC& desc);
  // Why a road draw was not taken (counted).
  enum Miss { kMissTwins, kMissState, kMissFull, kMissRuns, kMissTarget, kMissCount };
  void Missed(Miss why) { missed_[why].fetch_add(1, std::memory_order_relaxed); }

  // A run of draws waits for its end; `color` null: whatever its target.
  bool open(ID3D12Resource* color = nullptr) const {
    return !run_.empty() && (!color || run_.front().color == color);
  }
  void Add(const Draw& d);
  // The run's draws again and their comparison; the list's state is the probe's afterwards.
  void End(ID3D12GraphicsCommandList* list, const Shared& s);
  // The run given up (its target is not bound any more).
  void Drop();

  void OnSwap(ID3D12GraphicsCommandList* list, const Swap& s);

 private:
  struct Slot;
  struct Impl;
  RoadFlickerProbe();
  bool Initialize(ID3D12Device* device);
  void Begin(ID3D12Device* device, uint64_t frame, uint64_t fence, uint64_t completed);
  bool EnsureTargets(const Draw& d);
  void Retire(Microsoft::WRL::ComPtr<ID3D12Resource>&& r);
  void ReadSlot(Slot& s);
  D3D12_CPU_DESCRIPTOR_HANDLE ViewCpu(uint32_t index) const;
  D3D12_GPU_DESCRIPTOR_HANDLE ViewGpu(uint32_t index) const;

  std::unique_ptr<Impl> impl_;
  ID3D12DescriptorHeap* heap_ = nullptr;
  uint32_t view_base_ = 0, view_stride_ = 0;
  bool twins_on_ = true;
  std::vector<Draw> run_;
  std::atomic<uint32_t> missed_[kMissCount] = {};
};

}  // namespace pgr4::native
