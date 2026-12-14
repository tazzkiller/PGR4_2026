// pgr4-native PGR4 native renderer: the app's own D3D12 queue, fence, frame command lists and
// swapchain, separate from ReXGlue's presenter and the Xenos plugin.
//
// Two window modes: the debug window (a top-level window of its own beside the game's), or, with
// --pgr4_native_primary, the game window itself (the SDK's). There the swapchain exists only
// between AttachSwapchain and DetachSwapchain, while the renderer owns the window; the rest of
// the time ReXGlue's presenter has its swapchain there (renderer.h, OwnGameWindow). The game
// window and not a child window over it: gamescope's WSI layer flips only the swapchain of a
// top-level window with no child window above it, and sends any other through Xwayland's copy,
// which has neither FIFO nor the frame limiter and drops all but the newest frame per refresh.
//
// D3D12 returns the same ID3D12Device for the same adapter within a process, so the device may
// be the one the Xenos plugin also uses; everything else here (queue, allocators, lists,
// fence, swapchain) is ours. A device removal caused by the native path would also take down
// the Xenos plugin. The D3D12 debug layer cannot be enabled here (the device usually exists
// already when the native path starts).
#pragma once

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3d12.h>
#include <d3dcompiler.h>
#include <dxgi1_6.h>
#include <wrl/client.h>
#undef DrawState  // winuser.h maps it to DrawStateA/W; d3d_state.h's struct has that name

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <memory>
#include <span>
#include <thread>
#include <vector>

#include "command_recorder.h"
#include "win_handle.h"

namespace pgr4::native {

using Microsoft::WRL::ComPtr;

// Local change (pgr4 project): the PCI vendor of the adapter the device was created on (NVIDIA
// 0x10DE until then), for the shader translator's vendor workarounds (shader_cache.cpp).
uint32_t GpuVendorId();

class GpuTimer;

class D3D12Device {
 public:
  static constexpr uint32_t kFramesInFlight = 2;
  static constexpr uint32_t kBackBuffers = 3;
  // Local addition (12/12/2026, branch xe): XeSS-FG's swapchain as Intel's frame generation sample
  // makes it (basic_sample.h: FrameCount = 4), pgr4_native_xess_fg_sample_swapchain.
  static constexpr uint32_t kXessFgBackBuffers = 4;
  static constexpr uint32_t kMaxBackBuffers = kXessFgBackBuffers;
  static constexpr DXGI_FORMAT kBackBufferFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
  // With HDR output (--pgr4_native_hdr): HDR10, BT.2020 primaries and the PQ curve.
  static constexpr DXGI_FORMAT kHdrBackBufferFormat = DXGI_FORMAT_R10G10B10A2_UNORM;

  ~D3D12Device();

  // Creates the device objects and opens the first frame's command list; without
  // `game_window`, also the debug window (on its own message thread) and its swapchain. With it,
  // the frames are presented there, at its client size, once AttachSwapchain created the
  // swapchain (width/height are ignored). Logs and returns false on failure.
  bool Initialize(uint32_t width, uint32_t height, const wchar_t* title,
                  HWND game_window = nullptr);

  // Present with sync interval 1 (vsync) instead of 0 (tearing when supported).
  void set_vsync(bool vsync) { vsync_ = vsync; }
  // Local change (pgr4 project): with vsync, the refreshes each frame is shown for (1-4).
  void set_present_interval(uint32_t refreshes) { present_interval_ = std::clamp(refreshes, 1u, 4u); }
  // Local change (pgr4 project): with a generated frame, the frame's own image is presented this
  // long after it (0: right after). A fixed frame rate limit (PC DISPLAY's) spaces the two by half
  // its interval: presented back to back, each on the next refresh, a limit that is not half the
  // refresh rate showed the generated frame for one refresh and the drawn one for the rest of
  // the interval, and the motion stuttered (120 on a 164 Hz screen: 6 ms, then 11 ms).
  void set_generated_spacing(uint64_t ns) { generated_spacing_ns_ = ns; }
  // Before Initialize: every swapchain gets a frame latency waitable object (frame_pacer.h).
  void set_frame_latency_waitable(bool on) { latency_waitable_ = on; }
  // Local addition (12/12/2026, branch xe): the current swapchain made with the frame latency
  // waitable (not XeSS-FG's made as Intel's sample: pgr4_native_xess_fg_sample_swapchain).
  bool swapchain_waitable() const {
    return (swapchain_flags_ & DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT) != 0;
  }
  // The current swapchain's frame latency waitable object, with room for `max_latency` presents
  // in flight; the caller owns it. Take it before the swapchain's first Present. nullptr without
  // set_frame_latency_waitable, or on failure (logged).
  HANDLE TakeFrameLatencyWaitable(uint32_t max_latency);

  // Game window mode, between frames (no back buffer use recorded in the open list):
  // AttachSwapchain creates the swapchain at the window's client size; no other swapchain may
  // exist on the window. Logs and returns false on failure. DetachSwapchain waits for the GPU
  // and releases it. Frames recorded without a swapchain are submitted but not presented.
  bool AttachSwapchain();
  void DetachSwapchain();
  bool has_swapchain() const { return swapchain_ != nullptr; }
  // Local addition (11/12/2026, branch xe): the next swapchain made (AttachSwapchain) XeSS-FG's proxy
  // (on the native factory and queue, Streamline's frame generation suspended) or not (Streamline's
  // when it is up, as before). The renderer sets it from the menu's choice (FollowXessFgSwapchain).
  void set_xess_fg(bool on) { xess_fg_ = on; }

  ID3D12Device* device() const { return device_.Get(); }
  // Local change (pgr4 project): the window presented into (the game's or the debug one).
  HWND window() const { return game_window_ ? game_window_ : hwnd_.load(); }
  ID3D12CommandQueue* command_queue() const { return queue_.Get(); }
  // The frame's list, with everything the draw path recorded before it in it (local change:
  // CommandRecorder drained).
  ID3D12GraphicsCommandList* command_list() const {
    if (recorder_) recorder_->Drain();
    return list_.Get();
  }
  // Local change (pgr4 project, 18/11/2026): the draw path's list, the recorder (command_recorder.h)
  // while --pgr4_native_record_list is on (read at each frame's start), else the frame's list.
  ID3D12GraphicsCommandList* recording_list() const {
    return recording_ ? static_cast<ID3D12GraphicsCommandList*>(recorder_.get()) : list_.Get();
  }
  bool recording() const { return recording_; }
  // The recorder's counts since the last call (the CSV's rec_* columns).
  CommandRecorder::Stats TakeRecorderStats() {
    return recorder_ ? recorder_->TakeStats() : CommandRecorder::Stats{};
  }

  // The swapchain's current back buffer (state PRESENT outside EndFrame) and its RTV, or the
  // frame's image (SetFrameImage).
  ID3D12Resource* back_buffer() const {
    return frame_image_ ? frame_image_ : back_buffers_[back_index_].Get();
  }
  D3D12_CPU_DESCRIPTOR_HANDLE back_buffer_rtv() const;
  // Frame generation (frame_generation.h), for the frame being recorded. SetFrameImage, before
  // the frame draws into the back buffer: until EndFrame, back_buffer() is `image` (the back
  // buffers' size and format, PRESENT state outside EndFrame), which EndFrame copies into the back
  // buffer. SetGeneratedFrame, before EndFrame: EndFrame presents `generated` (the same kind of
  // image) before the frame, so the frame takes two presents.
  void SetFrameImage(ID3D12Resource* image, D3D12_CPU_DESCRIPTOR_HANDLE rtv) {
    frame_image_ = image;
    frame_image_rtv_ = rtv;
  }
  void SetGeneratedFrame(ID3D12Resource* generated) { generated_frame_ = generated; }
  uint32_t width() const { return width_; }
  uint32_t height() const { return height_; }
  // The swapchain presents HDR10 (kHdrBackBufferFormat): --pgr4_native_hdr is on and the display
  // is in HDR mode (Windows' HDR setting; under Proton, gamescope with HDR on and DXVK_HDR=1, as
  // in Steam's Game Mode).
  bool hdr() const { return hdr_; }
  // With hdr(): the luminance, in nits, that the presented image peaks at (the HDR10 metadata).
  float hdr_peak_nits() const { return hdr_peak_nits_; }

  // Fence value EndFrame signals for the frame being recorded; last value the GPU reached.
  uint64_t frame_fence() const { return next_fence_; }
  uint64_t completed_fence() const { return fence_->GetCompletedValue(); }
  ID3D12Fence* fence() const { return fence_.Get(); }
  // The frame being recorded's slot in [0, kFramesInFlight): its previous frame has completed,
  // so per-frame upload memory indexed by it is free to write.
  uint32_t frame_slot() const { return slot_; }
  void WaitFence(uint64_t value);

  // Closes and submits the frame's command list (the caller recorded into the back buffer;
  // EndFrame adds no barriers but the frame image's copy), presents (unless `present` is false or
  // there is no swapchain: the window keeps the previous frame; after the generated frame, if
  // any), signals the frame fence, follows the game window's
  // client size, then waits for the slot kFramesInFlight frames back and opens the next frame's
  // list.
  // `first`: closed lists that run ahead of the frame's in the same ExecuteCommandLists, for
  // work that would otherwise split its render passes (TextureCache::CloseUploadLists); the
  // frame's fence covers them, GpuTimer passes do not.
  // Returns false once the device or swapchain failed (logged once); the caller stops.
  bool EndFrame(bool present = true, std::span<ID3D12CommandList* const> first = {});
  // Submits what the frame recorded so far (after `first`, as in EndFrame) and continues it in
  // the same list, reset on the frame's allocator, so the GPU starts on it while the rest of the
  // frame is recorded. The frame fence and slot stay the frame's (EndFrame signals once for all
  // of its submissions). Nothing bound on the list carries over. Returns false on failure
  // (logged).
  bool Submit(std::span<ID3D12CommandList* const> first = {});
  // Where the last EndFrame spent its time.
  struct EndFrameTimes {
    uint64_t submit_ns = 0;       // Close + ExecuteCommandLists
    uint64_t present_ns = 0;      // Present
    uint64_t fence_ns = 0;        // OpenList: waiting for the GPU to finish the slot's last frame
    bool presented = false;       // Present ran (a swapchain and a complete frame)
    uint32_t frame_presents = 0;  // the frame's Presents: 2 with a generated frame
    uint64_t presents = 0;        // Presents so far, the frame's included
  };
  const EndFrameTimes& end_frame_times() const { return end_frame_times_; }

  // Shows a frame counter in the debug window's title (a 500 ms timer on the window thread
  // reads it).
  void SetTitleFrame(uint64_t frame) { title_frame_.store(frame, std::memory_order_relaxed); }

  // Waits for the GPU to finish everything submitted so far, mid-frame Submits included; the
  // frame being recorded keeps its frame_fence.
  void WaitIdle();

  // The GPU's time on the last frame it completed (kFramesInFlight frames back): the time from
  // the start to the end of each of the frame's submissions, summed, so not the time it waited
  // for the CPU between them; in ns, 0 until one completed (or without timestamps).
  uint64_t gpu_busy_ns() const { return gpu_busy_ns_; }

  // Timestamps per pass in every frame from now on (gpu_timer.h), starting with the open list.
  // Logs and returns false on failure.
  bool EnableGpuTimer();
  // nullptr unless EnableGpuTimer succeeded.
  GpuTimer* gpu_timer() const { return gpu_timer_.get(); }

 private:
  bool CreateWindowThread(const wchar_t* title);
  bool CreateSwapchain(HWND hwnd);
  // Switches the new swapchain to HDR10 if wanted and supported, else to kBackBufferFormat.
  bool SetUpColorSpace();
  bool OpenList();
  // Local change: --pgr4_native_record_list applied, between frames (nothing recorded).
  void UpdateRecording();
  bool CloseAndExecute(std::span<ID3D12CommandList* const> first);
  // gpu_busy_ns: the timestamps around the frame's submissions. False (logged) on failure.
  bool CreateBusyTimer();
  void StampBusy();
  void ReadBusy();
  bool GetBackBuffers();
  bool FollowWindowSize();
  // Records the copy of `image` (PRESENT state) into the current back buffer.
  void CopyToBackBuffer(ID3D12Resource* image);
  // Presents the current back buffer; false (logged) on failure.
  bool Present();
  static LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);

  uint32_t width_ = 0, height_ = 0;
  ComPtr<IDXGIFactory6> factory_;
  // Local change (pgr4 project): Streamline's proxy of factory_ with --pgr4_native_dlss, which
  // creates the swapchain (streamline.h); null otherwise.
  IDXGIFactory6* sl_factory_ = nullptr;
  bool xess_fg_ = false;  // set_xess_fg (local addition, branch xe)
  ComPtr<ID3D12Device> device_;
  ComPtr<ID3D12CommandQueue> queue_;
  ComPtr<ID3D12Fence> fence_;
  UniqueHandle fence_event_;
  uint64_t next_fence_ = 1;
  ComPtr<ID3D12Fence> idle_fence_;  // WaitIdle's
  UniqueHandle idle_event_;
  uint64_t idle_fence_value_ = 0;
  ComPtr<ID3D12CommandAllocator> allocators_[kFramesInFlight];
  uint64_t slot_fence_[kFramesInFlight] = {};
  uint32_t slot_ = 0;
  ComPtr<ID3D12GraphicsCommandList> list_;
  // Local change: after list_, so it goes first (its replay thread ends before the list does).
  std::unique_ptr<CommandRecorder> recorder_;
  bool recording_ = false;
  bool submit_on_replay_ = false;  // pgr4_native_record_submit (Submit)
  std::vector<ID3D12CommandList*> submit_lists_;  // CloseAndExecute's
  EndFrameTimes end_frame_times_;

  ComPtr<IDXGISwapChain3> swapchain_;
  ComPtr<ID3D12Resource> back_buffers_[kMaxBackBuffers];
  uint32_t back_buffer_count_ = kBackBuffers;  // the current swapchain's (CreateSwapchain)
  ComPtr<ID3D12DescriptorHeap> rtv_heap_;
  uint32_t rtv_stride_ = 0;
  uint32_t back_index_ = 0;
  ID3D12Resource* frame_image_ = nullptr;  // SetFrameImage's, until EndFrame
  D3D12_CPU_DESCRIPTOR_HANDLE frame_image_rtv_ = {};
  ID3D12Resource* generated_frame_ = nullptr;  // SetGeneratedFrame's, until EndFrame
  UINT swapchain_flags_ = 0;  // DXGI_SWAP_CHAIN_FLAG_*: creation and every ResizeBuffers
  UINT base_swapchain_flags_ = 0;  // GetBackBuffers' (local addition, branch xe): swapchain_flags_
                                   // is the current swapchain's
  bool tearing_ = false;
  std::atomic<bool> vsync_{false};
  std::atomic<uint32_t> present_interval_{1};
  std::atomic<uint64_t> generated_spacing_ns_{0};
  uint64_t last_image_present_ns_ = 0;
  HANDLE spacing_timer_ = nullptr;  // EndFrame's wait between a generated frame and its frame
  bool hdr_ = false;
  float hdr_peak_nits_ = 0.0f;
  bool latency_waitable_ = false;
  HWND game_window_ = nullptr;

  std::unique_ptr<GpuTimer> gpu_timer_;

  // Two timestamps per submission, up to kBusySpans submissions per frame (later ones join the
  // last), per slot.
  static constexpr uint32_t kBusySpans = 16;
  ComPtr<ID3D12QueryHeap> busy_heap_;
  ComPtr<ID3D12Resource> busy_readback_;
  uint32_t busy_stamps_[kFramesInFlight] = {};
  double busy_ns_per_tick_ = 0.0;
  uint64_t gpu_busy_ns_ = 0;

  // The debug window and its message thread.
  std::thread window_thread_;
  std::atomic<HWND> hwnd_{nullptr};
  std::atomic<uint64_t> title_frame_{0};
};

// Logs a failed HRESULT with the call text; returns true when it failed.
bool Failed(HRESULT hr, const char* what);

// A barrier moving every subresource of `resource` from `before` to `after`.
inline D3D12_RESOURCE_BARRIER TransitionBarrier(ID3D12Resource* resource,
                                                D3D12_RESOURCE_STATES before,
                                                D3D12_RESOURCE_STATES after) {
  D3D12_RESOURCE_BARRIER b = {};
  b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
  b.Transition.pResource = resource;
  b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
  b.Transition.StateBefore = before;
  b.Transition.StateAfter = after;
  return b;
}

// A buffer of `size` bytes.
constexpr D3D12_RESOURCE_DESC BufferDesc(uint64_t size,
                                         D3D12_RESOURCE_FLAGS flags = D3D12_RESOURCE_FLAG_NONE) {
  return {D3D12_RESOURCE_DIMENSION_BUFFER, 0,    size, 1, 1, 1, DXGI_FORMAT_UNKNOWN, {1, 0},
          D3D12_TEXTURE_LAYOUT_ROW_MAJOR,  flags};
}

// A committed buffer of `size` bytes on a heap of `type`, created in `state`. Logs `what` and
// returns false on failure.
bool CreateBuffer(ID3D12Device* device, D3D12_HEAP_TYPE type, uint64_t size,
                  D3D12_RESOURCE_STATES state, const char* what, ComPtr<ID3D12Resource>* out);

// D3DCompile from d3dcompiler_47.dll (Windows 10/11 and Proton ship it), loaded on the first call;
// nullptr (logged) without it.
pD3DCompile D3DCompiler();

}  // namespace pgr4::native
