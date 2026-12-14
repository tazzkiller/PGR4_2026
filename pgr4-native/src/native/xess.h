// Local addition (pgr4 project, not in pgr4-native, 11/12/2026): Intel XeSS 3 (SDK 3.0.2,
// thirdparty/xess): XeSS Super Resolution as the upscaler's third backend (upscaler.h), and XeSS
// Frame Generation with Xe Low Latency (XeLL), which XeSS-FG requires.
//
// The three DLLs (libxess.dll, libxess_fg.dll, libxell.dll, Intel's signed binaries) are loaded at
// run time from beside the executable, as FidelityFX's and Streamline's are: nothing links them, and
// a missing one only leaves its feature out (logged).
//
// XeSS-FG works through a proxy swapchain (xess_fg_developer_guide_english.md, "Initialization"):
// the native swapchain is created as before, handed over to XeSS-FG (its last reference, which
// XeSS-FG releases) and replaced by the proxy, through which every later call goes. It shares the
// swapchain with no other library ("Compatibility with Third-Party Frame Generation Software"): with
// XeSS-FG asked at the start, Streamline (DLSS, DLSS-G, Reflex) is not loaded (d3d12_device.cpp),
// and FidelityFX's frame generation is not made (renderer.cpp).
//
// Per frame, as the guide's sample (basic_sample_frame_generation) and the XeLL guide's checklist
// require: xellSleep with the frame's id first (BeginFrame), the six markers with that id (the
// simulation's in BeginFrame, the submission's and the present's in D3D12Device::EndFrame and
// Present), the scene's motion vectors, depth and constants tagged with that id (TagScene, from the
// upscaler), the back buffer's interpolation area and the HUD-less image (TagBackbuffer), and the id
// set as the present's before it (BeforePresent).
//
// Threading: LoadSr from the thread that makes the upscaler; the rest on the thread that records the
// frames and presents (NativeRenderer::Execute*), as XeSS-FG's non thread-safe calls require.
#pragma once

#include <d3d12.h>
#include <dxgi1_6.h>

#include <xess/xess.h>
#include <xess/xess_d3d12.h>

#include <cstdint>
#include <functional>

namespace pgr4::native::xess {

// --- XeSS Super Resolution -------------------------------------------------------------------

// Whether --pgr4_native_xess asks for XeSS Super Resolution (in place of FSR and DLSS).
bool SrRequested();

// libxess.dll's functions, loaded once; nullptr (logged) when the DLL or one of them is missing.
struct SrApi {
  decltype(&xessD3D12CreateContext) create_context = nullptr;
  decltype(&xessD3D12BuildPipelines) build_pipelines = nullptr;
  decltype(&xessD3D12Init) init = nullptr;
  decltype(&xessD3D12Execute) execute = nullptr;
  decltype(&xessDestroyContext) destroy_context = nullptr;
  decltype(&xessGetOptimalInputResolution) optimal_input = nullptr;
  decltype(&xessSetVelocityScale) set_velocity_scale = nullptr;
  decltype(&xessSetLoggingCallback) set_logging = nullptr;
  decltype(&xessIsOptimalDriver) is_optimal_driver = nullptr;
  decltype(&xessGetVersion) get_version = nullptr;
};
const SrApi* LoadSr();
// Its messages (warnings and errors) into the log.
void SetSrLogging(xess_context_handle_t ctx);
// The result's name, for the log.
const char* SrResultName(xess_result_t r);

// libxess.dll beside the executable (the menu's INTEL XESS choice; its functions or its context may
// still fail: the upscaler then FSR, logged).
bool SrAvailable();

// --- XeSS Frame Generation and XeLL ----------------------------------------------------------

// Whether XeSS-FG is asked for at the start: --pgr4_native_xess_fg with --pgr4_native_xess (each
// frame generation with its own upscaler). Read once: XeLL made with the device then and the proxy's
// pipelines built in the background while the game loads (Init). Local change (11/12/2026): only
// that; the swapchain follows the menu's choice at each frame (NativeRenderer::
// FollowXessFgSwapchain), XeLL made at the first proxy when not asked at the start.
bool FgRequested();
// With the GPU idle: loads libxell.dll and libxess_fg.dll and creates the XeLL context (its sleep
// mode set). False (logged) on failure: no XeSS-FG then for the session (FgAvailable false).
// Again after Shutdown (XeSS-FG left, then chosen again).
bool Init(ID3D12Device* device);
// XeLL's context made (Init succeeded): XeSS-FG's proxy may be made (WrapSwapchain).
bool FgReady();
// Hands `swapchain` (its only reference: XeSS-FG's from then, or released here when it cannot take
// it) over to a new XeSS-FG
// context made on `queue`, and returns its proxy in *proxy. False (logged) on failure, *proxy null:
// the native swapchain is gone then, and the caller makes a plain one again.
bool WrapSwapchain(ID3D12Device* device, ID3D12CommandQueue* queue, IDXGISwapChain1* swapchain,
                   IDXGISwapChain3** proxy);
// After every reference to the proxy (and its back buffers) is released and the GPU is idle: the
// XeSS-FG context, which releases the native swapchain.
void DestroySwapchain();
// Before the device goes, or XeSS-FG left (the swapchain detached, the GPU idle: Reflex may run
// again): DestroySwapchain, then the XeLL context (after XeSS-FG's, as required).
void Shutdown();
// A proxy swapchain is presenting (XeSS-FG available).
bool Active();
// For the menu's frame generation row with XeSS, and the swapchain's choice: the proxy presenting,
// or its two DLLs beside the executable and neither XeLL nor the proxy failed here (logged).
bool FgAvailable();
// XeSS-FG generates this frame (enabled at its last BeforePresent).
bool Generating();
// The frames XeSS-FG generates per drawn frame (--pgr4_native_xess_fg_frames within its maximum).
uint32_t GeneratedFrames();
// Local addition (13/12/2026, Tazz: the multipliers on Arc as DLSS-G's on RTX 50): the most frames
// XeSS-FG can generate per drawn frame here, for the menu's row: the proxy's maximum when it is up,
// else the one QueryMaxGeneratedFrames read (1 until then, and on any non-Intel GPU).
uint32_t MaxGeneratedFrames();
// With the device made: on an Intel GPU only (the guide's Requirements: "On non-Intel GPUs the
// maximum number of generated frames is one"), XeSS-FG's maximum read from a context not
// initialized (its "Controlling the Number of Generated Frames": xefgSwapChainGetProperties), the
// early one when made, else one made for it and destroyed. Logged.
void QueryMaxGeneratedFrames(ID3D12Device* device, uint32_t vendor_id);
// The frame limit XeLL applies, in frames shown a second (generated ones included; 0: none), in
// place of the renderer's own limiter (the XeLL guide: "FPS Cap is controlled via
// xellSetSleepMode"). Set from any thread; applied at the next BeginFrame when it changed.
void SetFrameLimit(double shown_fps);
// Local addition (12/12/2026, development probe): once per frame while XeSS-FG is up, the display's
// refresh rate, whether presents wait for it, and the frame's GPU time and the GPU's idle time
// before it (gpu_timer.h; negative: GPU timing off), for the probe's pacing fault.
void NoteFrame(double display_hz, bool vsync, double gpu_ms, double gpu_idle_ms);
// Local addition (12/12/2026, branch xe): the proxy's swapchain (back buffers, frame latency
// waitable), for the probe (D3D12Device::CreateSwapchain).
void NoteSwapchain(uint32_t back_buffers, bool waitable);

// Once per frame at its start (NativeRenderer::BeginFrameModules): a changed frame limit applied
// (after `wait_idle`, which waits for the GPU: xellSetSleepMode's requirement), then xellSleep and
// the simulation markers with the frame's id; or, for a frame GameFrameBegin slept for, its
// RENDERSUBMIT_START.
void BeginFrame(uint64_t frame, const std::function<void()>& wait_idle);
// Local addition (11/12/2026, pgr4_native_xell_game_thread), the game's thread with the render
// thread: at its frame's start (after the renderer's own waits), xellSleep and
// XELL_SIMULATION_START with the frame's id; at its Swap, XELL_SIMULATION_END. The id is the one
// BeginFrame gets for that frame on the render thread.
void GameFrameBegin(uint64_t frame);
void GameFrameEnd(uint64_t frame);
// XeLL's submission and present markers with the frame's id (D3D12Device).
enum class Marker { kRenderSubmitStart, kRenderSubmitEnd, kPresentStart, kPresentEnd };
void AddMarker(Marker marker);
// The frame's scene (Upscaler::Upscale): its motion vectors (current to previous, UV units: scaled
// by the render size) and depth (reversed), both NON_PIXEL_SHADER_RESOURCE until the present, at
// width x height; its camera (row vectors, row-major, without jitter) and jitter (render pixels).
struct SceneConstants {
  const float* view = nullptr;        // world to view
  const float* projection = nullptr;  // view to clip
  float jitter[2] = {};
  bool reset = false;
  float frame_ms = 0.0f;
};
void TagScene(ID3D12Resource* motion, ID3D12Resource* depth, uint32_t width, uint32_t height,
              const SceneConstants& constants);
// The game's image within the back buffer (the Presenter's aspect-fit rectangle) and the frame's
// HUD-less image (the back buffers' size and format, PRESENT; null without).
void TagBackbuffer(int32_t left, int32_t top, int32_t width, int32_t height,
                   ID3D12Resource* hudless);
// Right before the frame's Present: generation on or off for it, and the present's id.
void BeforePresent();
// Right after it: the present's status, for the probe.
void AfterPresent();

}  // namespace pgr4::native::xess
