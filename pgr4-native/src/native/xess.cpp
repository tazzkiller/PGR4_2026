// Local addition (pgr4 project, 11/12/2026): Intel XeSS Super Resolution, XeSS Frame Generation and
// XeLL (xess.h).
#include "xess.h"

#include "log.h"

#include <xell/xell.h>
#include <xell/xell_d3d12.h>
#include <xess_fg/xefg_swapchain.h>
#include <xess_fg/xefg_swapchain_d3d12.h>
#include <xess_fg/xefg_swapchain_debug.h>

#include <windows.h>

#include <rex/filesystem.h>
#include <rex/cvar.h>
#include <rex/logging.h>
#include <rex/system/xfile.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <map>
#include <mutex>
#include <string>
#include <unordered_map>

REXCVAR_DEFINE_BOOL(pgr4_native_xess, false, "PGR4 native",
                    "Intel XeSS Super Resolution in place of FSR and DLSS for the upscaler "
                    "(--pgr4_native_upscaler); needs libxess.dll beside the executable")
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);
REXCVAR_DEFINE_BOOL(pgr4_native_xess_fg, false, "PGR4 native",
                    "Intel XeSS Frame Generation (with XeLL) with XeSS Super Resolution: generated "
                    "frames between the drawn ones; needs libxess_fg.dll and libxell.dll beside "
                    "the executable. Read at the start (the swapchain is XeSS-FG's proxy); off "
                    "later: no frame generated, the proxy stays")
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);
REXCVAR_DEFINE_INT32(pgr4_native_xess_fg_frames, 1, "PGR4 native",
                     "XeSS-FG: frames generated per drawn frame, within what it supports (one on "
                     "non-Intel GPUs: xess_fg_developer_guide_english.md, Requirements)")
    .range(1, 3);
// Local addition (11/12/2026): the guide's "Recommendations for UI Handling": "1. Default
// configuration - UI composition disabled. Provide HUD-less and UI textures if possible.", then
// "2. UI composition with XEFG_SWAPCHAIN_UI_MODE_AUTO". Read at each frame.
REXCVAR_DEFINE_BOOL(pgr4_native_xess_fg_compose, false, "PGR4 native",
                    "XeSS-FG: UI composition enabled (the HUD composed over the generated frames "
                    "from the HUD-less image, UI mode AUTO); off: the UI interpolated with the image, "
                    "Intel's default and first recommendation. Read at each frame");
REXCVAR_DEFINE_BOOL(pgr4_native_xess_fg_hudless, true, "PGR4 native",
                    "XeSS-FG: the HUD-less image given (hudless.h), its UI composed from the back "
                    "buffer and it (UI mode BACKBUFFER_HUDLESS), as DLSS-G gets it; off: the whole "
                    "image interpolated, HUD included")
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);
REXCVAR_DEFINE_INT32(pgr4_native_xess_fg_debug, 0, "PGR4 native",
                     "Debug, XeSS-FG: 1 marks the generated frames (purple boxes and lines), 2 shows "
                     "only the generated frames (xefgSwapChainEnableDebugFeature)")
    .range(0, 2);
// Local addition (11/12/2026): the XeLL guide's "Sleep": "At the beginning of each frame, before
// sampling user input, an application should call xellSleep"; its "Simulation" markers delimit
// "the time period when the application does CPU calculations ... During this time the
// application samples input devices". The game simulates (and reads the pad) on its own thread,
// one frame ahead of the render thread: xellSleep on the render thread held only the rendering,
// and the game's frames began about two drawn frames before their present at any rate
// (perf_dev.148.csv, 11/12/2026: 66.6 ms at 30, 44.4 at 45, 34.2 at 60, 25.4 at 80).
REXCVAR_DEFINE_BOOL(pgr4_native_xell_game_thread, true, "PGR4 native",
                    "XeLL: xellSleep and the simulation markers on the game's thread, at its frame's "
                    "start and its Swap (the render thread's submission and present markers kept); "
                    "off: all on the render thread at its frame's start. Read at each frame");
// Local change (12/12/2026): the frame time given to XeSS-FG. Its guide: "frameRenderTime - frame
// time (inverse of the current frame rate) in milliseconds, set to 0 if not available"; "On
// non-Intel GPUs, XeSS-FG can use frameRenderTime to sanity-check presentation pacing. If the value
// is unavailable, it is safe to keep this field set to zero". The time measured between frames
// (upscaler.cpp) holds the proxy's own Present wait: run.log 12/12/2026 20:26:58-20:27:06, after a
// 72.8 ms frame, 66 frames a second fell to 43 and stayed there, Present waiting 17 ms a frame with
// the GPU idle 10.6 ms between frames at its full clock (nvidia-smi 2865 MHz, 56 % busy).
REXCVAR_DEFINE_BOOL(pgr4_native_xess_fg_frame_time_zero, true, "PGR4 native",
                    "XeSS-FG: frameRenderTime given as 0 (its guide: safe when unavailable); off: "
                    "the time measured between frames, Present's wait included. Read at each frame");
REXCVAR_DEFINE_BOOL(pgr4_native_xess_probe, true, "PGR4 native",
                    "Development (the capture dir set): XeSS-FG's and XeLL's probe in the log every "
                    "2 s (presents, frames shown, generated, results, tags, latency)");
extern std::atomic<bool> g_pgr4_dev;          // draw.cpp

namespace pgr4::native::xess {

namespace {

std::filesystem::path ExeDir() {
  wchar_t path[MAX_PATH] = {};
  GetModuleFileNameW(nullptr, path, MAX_PATH);
  return std::filesystem::path(path).parent_path();
}

// A DLL beside the executable (its full path: nothing found through the search path instead).
HMODULE LoadBeside(const wchar_t* name) {
  const std::filesystem::path dll = ExeDir() / name;
  HMODULE m = LoadLibraryW(dll.c_str());
  if (!m)
    REXLOG_ERROR("PGR4 native XeSS: cannot load {} ({})", rex::path_text(dll), uint32_t(GetLastError()));
  return m;
}

template <typename T>
bool Get(HMODULE m, T& out, const char* dll, const char* name) {
  out = reinterpret_cast<T>(GetProcAddress(m, name));
  if (!out) REXLOG_ERROR("PGR4 native XeSS: {} has no {}", dll, name);
  return out != nullptr;
}

// Local change (11/12/2026): Intel's messages counted each on its own: the first 4 of each logged,
// then at its 10th, 100th, 1000th... with its count. Before, one budget of 64 for all, which a
// flood of one message (-12 at every frame, run.log 07:28:39) used up in under a second, every
// other message after it lost (the XeSS-FG guide: "check all relevant log messages").
void LogIntel(const char* who, const char* message, bool error) {
  static std::mutex mutex;
  static std::unordered_map<std::string, uint64_t> counts;
  uint64_t n = 0;
  {
    std::lock_guard<std::mutex> lock(mutex);
    std::string key = message ? message : "";
    // At most 512 distinct messages kept; past them, all counted under one.
    if (counts.size() >= 512 && !counts.count(key)) key = "(other messages)";
    n = ++counts[key];
  }
  bool shown = n <= 4;
  for (uint64_t p = 10; !shown && p <= n; p *= 10) shown = n == p;
  if (!shown) return;
  if (error)
    REXLOG_ERROR("PGR4 native {}: {}{}", who, message ? message : "",
                 n > 4 ? fmt::format(" ({} times)", n) : std::string());
  else
    REXLOG_WARN("PGR4 native {}: {}{}", who, message ? message : "",
                n > 4 ? fmt::format(" ({} times)", n) : std::string());
}

void SrLog(const char* message, xess_logging_level_t level) {
  LogIntel("XeSS-SR", message, level >= XESS_LOGGING_LEVEL_ERROR);
}

void FgLog(const char* message, xefg_swapchain_logging_level_t level, void*) {
  LogIntel("XeSS-FG", message, level >= XEFG_SWAPCHAIN_LOGGING_LEVEL_ERROR);
}

void XellLog(const char* message, xell_logging_level_t level) {
  LogIntel("XeLL", message, level >= XELL_LOGGING_LEVEL_ERROR);
}

struct FgApi {
  decltype(&xellD3D12CreateContext) xell_create = nullptr;
  decltype(&xellDestroyContext) xell_destroy = nullptr;
  decltype(&xellSetSleepMode) xell_set_sleep_mode = nullptr;
  decltype(&xellSleep) xell_sleep = nullptr;
  decltype(&xellAddMarkerData) xell_marker = nullptr;
  decltype(&xellSetLoggingCallback) xell_set_logging = nullptr;
  decltype(&xellGetFramesReports) xell_reports = nullptr;
  decltype(&xellGetVersion) xell_version = nullptr;
  decltype(&xefgSwapChainD3D12CreateContext) create = nullptr;
  decltype(&xefgSwapChainD3D12InitFromSwapChain) init_from_swapchain = nullptr;
  decltype(&xefgSwapChainD3D12GetSwapChainPtr) get_swapchain = nullptr;
  decltype(&xefgSwapChainD3D12TagFrameResource) tag_resource = nullptr;
  decltype(&xefgSwapChainD3D12GetInitializationParameters) get_init_params = nullptr;
  decltype(&xefgSwapChainGetProperties) get_properties = nullptr;
  decltype(&xefgSwapChainTagFrameConstants) tag_constants = nullptr;
  decltype(&xefgSwapChainSetEnabled) set_enabled = nullptr;
  decltype(&xefgSwapChainSetPresentId) set_present_id = nullptr;
  decltype(&xefgSwapChainGetLastPresentStatus) last_present_status = nullptr;
  decltype(&xefgSwapChainSetLoggingCallback) set_logging = nullptr;
  decltype(&xefgSwapChainDestroy) destroy = nullptr;
  decltype(&xefgSwapChainSetLatencyReduction) set_latency_reduction = nullptr;
  decltype(&xefgSwapChainSetNumInterpolatedFrames) set_frames = nullptr;
  decltype(&xefgSwapChainSetUiCompositionState) set_ui_composition = nullptr;
  decltype(&xefgSwapChainEnableDebugFeature) enable_debug = nullptr;
  decltype(&xefgSwapChainGetVersion) version = nullptr;
  decltype(&xefgSwapChainD3D12BuildPipelines) build_pipelines = nullptr;
  decltype(&xefgSwapChainGetPipelineBuildStatus) build_status = nullptr;
};

// The proxy's initialization flags, the same for its pipelines' early build (the header: "*Must* be
// identical to flags passed to initialization function"). The scene's depth is reversed (cleared
// to 0, tested GEQUAL); its motion vectors are low-res (the render size), un-jittered, current to
// previous, in UV units (scaled by TagScene's motionVectorScale to pixels): no other flag.
constexpr uint32_t kFgInitFlags = XEFG_SWAPCHAIN_INIT_FLAG_INVERTED_DEPTH;

// The probe's counts over its 2 s.
struct Probe {
  uint64_t presents = 0, shown = 0, enabled = 0, scene_tags = 0, bb_tags = 0, hudless_tags = 0;
  uint64_t tag_failures = 0, resets = 0, skips = 0, limit_changes = 0;
  // Generating frames with the scene but no HUD-less image while it is given (the capture missed
  // it). In UI mode BACKBUFFER_HUDLESS each was refused (-12, run.log 11/12/2026 with the capture
  // still DLSS-G's only); in AUTO the frame is generated without it.
  uint64_t scenes_without_hudless = 0;
  uint64_t composed = 0;  // generating frames with UI composition enabled
  // Local addition (12/12/2026): the pacing (pgr4_native_xess_fg_frame_time_zero). The frame time
  // measured and the one given (TagScene), Present's own wait (BeforePresent to AfterPresent) and
  // the time between presents' ends, the GPU's frame and idle time and the display (NoteFrame).
  uint64_t measured_n = 0, given_zero = 0;
  double measured_sum = 0.0, measured_max = 0.0, given_sum = 0.0;
  uint64_t present_ns = 0, present_max_ns = 0, period_ns = 0, periods = 0;
  uint64_t gpu_n = 0;
  double gpu_sum = 0.0, gpu_idle_sum = 0.0, hz = 0.0;
  bool vsync = false;
  std::map<int, uint64_t> results;  // frameGenResult: presents
};

struct State {
  FgApi api;
  bool loaded = false;
  xell_context_handle_t xell = nullptr;
  xefg_swapchain_handle_t ctx = nullptr;  // with a proxy swapchain
  // Made at Init, its pipelines building in the background until the proxy is made from it (the
  // guide's "Asynchronous Shader Compilation"); started when.
  xefg_swapchain_handle_t early = nullptr;
  // Local addition (11/12/2026): XeLL or the proxy failed on this machine: XeSS-FG no longer offered
  // (FgAvailable) nor tried again at each frame (the renderer's swapchain follows the menu's choice).
  bool fg_failed = false;
  std::chrono::steady_clock::time_point early_start;
  std::atomic<bool> active{false};         // ctx made, for the game thread (Active)
  uint32_t max_frames = 1;                // xefg_swapchain_properties_t::maxSupportedInterpolations
  // Local addition (13/12/2026): the maximum read before any proxy (QueryMaxGeneratedFrames).
  std::atomic<uint32_t> supported{1};
  uint32_t frames = 0;                    // the interpolated frames last set
  uint32_t frames_failed = 0;             // a number refused (not asked again until it changes)
  bool hudless_mode = false;              // the HUD-less image given (pgr4_native_xess_fg_hudless)
  // The frame: its id (xellSleep's, the present's), what it tagged and whether it presented.
  uint32_t id = 0;
  bool scene = false, bb = false, hudless = false, presented = false;
  // As DLSS-G (streamline.cpp fg_skip): a scene tagged and never presented (the game loading) left
  // the history on a frame never shown: the next two frames start it over.
  int skip = 0;
  bool enabled = false;   // xefgSwapChainSetEnabled's last
  std::atomic<bool> generating{false};  // the same, for the game thread (Generating)
  int composition = -1;   // xefgSwapChainSetUiCompositionState's last, -1 none
  std::atomic<uint32_t> limit_us{0};
  // Local addition (11/12/2026, pgr4_native_xell_game_thread): xellSleep and xellSetSleepMode never
  // at once (the game's thread sleeps, the render thread changes the mode), nor XeLL destroyed
  // during a sleep. The markers are not held by it.
  std::mutex xell_mutex;
  // The frame ids the game's thread slept for, by id modulo 8 (it is at most two frames ahead of
  // the render thread: QueueSwap waits for the frame before the one it queues).
  std::atomic<uint32_t> game_slept[8] = {};
  bool submit_started = false;          // this frame's RENDERSUBMIT_START given at its start
  uint32_t last_id = 0;                 // the render thread's last frame id
  // xellSleep's own wait, from either thread (the probe's 2 s), and where it was called.
  std::atomic<uint64_t> sleeps{0}, sleep_ns{0}, sleep_max_ns{0}, game_sleeps{0};
  std::atomic<uint64_t> render_sleeps{0}, ids_out_of_step{0};
  uint32_t applied_limit_us = 0;
  uint32_t chain_buffers = 0;   // NoteSwapchain (12/12/2026)
  bool chain_waitable = false;
  // Local addition (12/12/2026): Present's start and the last present's end (the probe's pacing).
  std::chrono::steady_clock::time_point present_start{}, present_end{};
  Probe probe;
  std::chrono::steady_clock::time_point probe_last = std::chrono::steady_clock::now();
  uint32_t faults_logged = 0;
};
State g;

bool Ok(xefg_swapchain_result_t r) { return int(r) >= 0; }  // warnings are positive (the guide)

const char* FgResultName(int r) {
  switch (r) {
    case 0: return "success";
    case 2: return "warning old driver";
    case 3: return "warning too few frames";
    case 4: return "warning frame ids mismatch";
    case 5: return "warning missing present status";
    case 6: return "warning resource sizes mismatch (interpolation skipped)";
    case -1: return "unsupported device";
    case -2: return "unsupported driver";
    case -3: return "uninitialized";
    case -4: return "invalid argument";
    case -5: return "out of video memory";
    case -6: return "device";
    case -7: return "not implemented";
    case -8: return "invalid context";
    case -9: return "operation in progress";
    case -10: return "unsupported";
    case -11: return "cannot load library";
    case -12: return "mismatch input resources";
    case -13: return "incorrect output resources";
    case -14: return "incorrect input resources";
    case -15: return "latency reduction unsupported";
    case -16: return "latency reduction function missing";
    case -17: return "HRESULT failure";
    case -18: return "DXGI invalid call";
    case -19: return "pointer still in use";
    case -20: return "invalid descriptor heap";
    case -21: return "wrong call order";
    default: return "unknown";
  }
}

bool LoadFg() {
  if (g.loaded) return true;
  HMODULE xell = LoadBeside(L"libxell.dll");
  HMODULE fg = LoadBeside(L"libxess_fg.dll");
  if (!xell || !fg) return false;
  FgApi& a = g.api;
  const char* const xd = "libxell.dll";
  const char* const fd = "libxess_fg.dll";
  bool ok = Get(xell, a.xell_create, xd, "xellD3D12CreateContext") &&
            Get(xell, a.xell_destroy, xd, "xellDestroyContext") &&
            Get(xell, a.xell_set_sleep_mode, xd, "xellSetSleepMode") &&
            Get(xell, a.xell_sleep, xd, "xellSleep") &&
            Get(xell, a.xell_marker, xd, "xellAddMarkerData") &&
            Get(xell, a.xell_set_logging, xd, "xellSetLoggingCallback") &&
            Get(xell, a.xell_reports, xd, "xellGetFramesReports") &&
            Get(xell, a.xell_version, xd, "xellGetVersion");
  ok = ok && Get(fg, a.create, fd, "xefgSwapChainD3D12CreateContext") &&
       Get(fg, a.init_from_swapchain, fd, "xefgSwapChainD3D12InitFromSwapChain") &&
       Get(fg, a.get_swapchain, fd, "xefgSwapChainD3D12GetSwapChainPtr") &&
       Get(fg, a.tag_resource, fd, "xefgSwapChainD3D12TagFrameResource") &&
       Get(fg, a.get_init_params, fd, "xefgSwapChainD3D12GetInitializationParameters") &&
       Get(fg, a.get_properties, fd, "xefgSwapChainGetProperties") &&
       Get(fg, a.tag_constants, fd, "xefgSwapChainTagFrameConstants") &&
       Get(fg, a.set_enabled, fd, "xefgSwapChainSetEnabled") &&
       Get(fg, a.set_present_id, fd, "xefgSwapChainSetPresentId") &&
       Get(fg, a.last_present_status, fd, "xefgSwapChainGetLastPresentStatus") &&
       Get(fg, a.set_logging, fd, "xefgSwapChainSetLoggingCallback") &&
       Get(fg, a.destroy, fd, "xefgSwapChainDestroy") &&
       Get(fg, a.set_latency_reduction, fd, "xefgSwapChainSetLatencyReduction") &&
       Get(fg, a.set_frames, fd, "xefgSwapChainSetNumInterpolatedFrames") &&
       Get(fg, a.set_ui_composition, fd, "xefgSwapChainSetUiCompositionState") &&
       Get(fg, a.enable_debug, fd, "xefgSwapChainEnableDebugFeature") &&
       Get(fg, a.version, fd, "xefgSwapChainGetVersion") &&
       Get(fg, a.build_pipelines, fd, "xefgSwapChainD3D12BuildPipelines") &&
       Get(fg, a.build_status, fd, "xefgSwapChainGetPipelineBuildStatus");
  if (!ok) return false;
  g.loaded = true;
  return true;
}

// XeLL's sleep mode: latency reduction on (required before XeSS-FG is enabled: the XeSS-FG guide,
// "XeLL"), and the frame limit (minimumIntervalUs, the XeLL guide's "Enable Features").
bool ApplySleepMode(uint32_t limit_us) {
  xell_sleep_params_t p = {};
  p.minimumIntervalUs = limit_us;
  p.bLowLatencyMode = 1;
  p.bLowLatencyBoost = 0;
  // Taken as applied either way: a failure is not tried again at each frame (each after the GPU's
  // wait), only at the limit's next change.
  g.applied_limit_us = limit_us;
  std::lock_guard<std::mutex> lock(g.xell_mutex);
  if (const xell_result_t r = g.api.xell_set_sleep_mode(g.xell, &p); r != XELL_RESULT_SUCCESS) {
    PGR4_LOG_FIRST(8, ERROR, "PGR4 native XeLL: xellSetSleepMode failed ({})", int(r));
    return false;
  }
  return true;
}

void LogProbe(double seconds) {
  Probe& p = g.probe;
  const uint64_t generated = p.shown > p.presents ? p.shown - p.presents : 0;
  // The fault this probe is for (FSR's frame generation made almost none: « quasiment zéro
  // image »): generation on at many presents and few frames generated.
  const bool few = p.enabled >= 20 && generated * 2 < p.enabled * GeneratedFrames();
  const bool never = p.scene_tags >= 20 && p.enabled == 0 && REXCVAR_GET(pgr4_native_xess_fg);
  const std::string no_hudless =
      p.scenes_without_hudless
          ? " FAULT: " + std::to_string(p.scenes_without_hudless) +
                " frames with the scene but no HUD-less image (the capture missed it)"
          : std::string();
  std::string results;
  for (const auto& [code, n] : p.results)
    results += (results.empty() ? "" : ", ") + std::to_string(n) + " " + FgResultName(code);
  // XeLL's reports: from the frames' start (their simulation markers, set together at BeginFrame
  // after xellSleep) to their present's end.
  std::string latency = "no reports";
  if (g.xell && g.api.xell_reports) {
    static xell_frame_report_t reports[64];
    std::memset(reports, 0, sizeof(reports));
    if (g.api.xell_reports(g.xell, reports) == XELL_RESULT_SUCCESS) {
      double sum = 0.0;
      uint32_t n = 0;
      for (const xell_frame_report_t& r : reports)
        if (r.m_sim_start_ts && r.m_present_end_ts > r.m_sim_start_ts) {
          sum += double(r.m_present_end_ts - r.m_sim_start_ts) / 1e6;
          ++n;
        }
      if (n) latency = std::to_string(n) + " frames, frame start to present end " +
                       std::to_string(sum / n).substr(0, 5) + " ms";
    }
  }
  const uint64_t sleeps = g.sleeps.exchange(0), sleep_ns = g.sleep_ns.exchange(0),
                 sleep_max_ns = g.sleep_max_ns.exchange(0), game_sleeps = g.game_sleeps.exchange(0),
                 render_sleeps = g.render_sleeps.exchange(0),
                 out_of_step = g.ids_out_of_step.exchange(0);
  if (sleeps)
    latency += fmt::format(", xellSleep {:.2f} ms a frame (max {:.2f}), {} on the game's thread, {} "
                           "on the render thread",
                           double(sleep_ns) / double(sleeps) / 1e6, double(sleep_max_ns) / 1e6,
                           game_sleeps, render_sleeps);
  const std::string id_fault =
      out_of_step ? fmt::format(" FAULT: {} frame ids out of step between the game's thread and "
                                "the render thread",
                                out_of_step)
                  : std::string();
  // The pacing: what was given as the frame time, Present's wait against the time between
  // presents, and the GPU. Its fault: the GPU idle more than one refresh before each frame on
  // average while fewer frames were shown than the display refreshes and no frame limit was set
  // (a refresh it could have filled went by unused, the game waiting in Present).
  std::string pacing = fmt::format(
      "; frame time {} (measured {:.2f} ms, max {:.2f}; given {:.2f} ms, {} of {} frames as 0)",
      REXCVAR_GET(pgr4_native_xess_fg_frame_time_zero) ? "given as 0" : "given as measured",
      p.measured_n ? p.measured_sum / double(p.measured_n) : 0.0, p.measured_max,
      p.measured_n ? p.given_sum / double(p.measured_n) : 0.0, p.given_zero, p.measured_n);
  const double present_ms = p.presents ? double(p.present_ns) / double(p.presents) / 1e6 : 0.0;
  const double period_ms = p.periods ? double(p.period_ns) / double(p.periods) / 1e6 : 0.0;
  pacing += fmt::format("; Present waited {:.2f} ms a frame (max {:.2f}) of {:.2f} ms between presents",
                        present_ms, double(p.present_max_ns) / 1e6, period_ms);
  if (p.gpu_n) {
    const double gpu_ms = p.gpu_sum / double(p.gpu_n), idle_ms = p.gpu_idle_sum / double(p.gpu_n);
    const double shown_per_s = seconds > 0.0 ? double(p.shown) / seconds : 0.0;
    // (12/12/2026: and Present waiting more than a refresh: the 2D screens at 30 a second, GPU
    // idle and Present not waiting, were taken for it.)
    const bool pacing_fault = p.hz > 0.0 && idle_ms > 1000.0 / p.hz && shown_per_s < p.hz &&
                              present_ms > 1000.0 / p.hz && g.applied_limit_us == 0;
    pacing += fmt::format("; GPU {:.2f} ms a frame, idle {:.2f} ms before each; display {:.0f} Hz, "
                          "vsync {}; swapchain {} back buffers, waitable {}{}",
                          gpu_ms, idle_ms, p.hz, p.vsync ? "on" : "off", g.chain_buffers,
                          g.chain_waitable ? "on" : "none",
                          pacing_fault ? fmt::format(" FAULT: the GPU idle {:.2f} ms a frame (more "
                                                     "than a refresh, {:.2f} ms) with {:.1f} shown a "
                                                     "second, Present waiting {:.2f} ms",
                                                     idle_ms, 1000.0 / p.hz, shown_per_s, present_ms)
                                       : "");
  } else {
    pacing += "; GPU timing off";
  }
  const bool dev = g_pgr4_dev.load(std::memory_order_relaxed) && REXCVAR_GET(pgr4_native_xess_probe);
  if (dev || ((few || never || !no_hudless.empty() || !id_fault.empty()) && g.faults_logged < 20)) {
    if (!dev) ++g.faults_logged;
    REXLOG_INFO(
        "PGR4 native XeSS-FG over {:.2f} s: {} presents, {} frames shown ({} generated, {:.1f} shown "
        "a second), generation on "
        "at {} presents ({} with UI composition), x{} asked (max x{}); tags: {} scenes, {} back buffers, {} HUD-less, {} "
        "failed; {} history resets, {} restarts after an unshown scene; results: {}; XeLL: {}, "
        "frame limit {} us ({} changes){}{}{}{}{}",
        seconds, p.presents, p.shown, generated, seconds > 0.0 ? double(p.shown) / seconds : 0.0,
        p.enabled, p.composed, GeneratedFrames() + 1, g.max_frames + 1,
        p.scene_tags, p.bb_tags, p.hudless_tags, p.tag_failures, p.resets, p.skips,
        results.empty() ? "none" : results, latency, g.applied_limit_us, p.limit_changes,
        few ? " FAULT: few frames generated" : "", never ? " FAULT: generation never on" : "",
        no_hudless, id_fault, pacing);
  }
  g.probe = {};
}

}  // namespace

// --- XeSS Super Resolution -------------------------------------------------------------------

bool SrRequested() { return REXCVAR_GET(pgr4_native_xess); }

const SrApi* LoadSr() {
  static const SrApi api = [] {
    SrApi a;
    HMODULE m = LoadBeside(L"libxess.dll");
    if (!m) return a;
    const char* const d = "libxess.dll";
    const bool ok = Get(m, a.create_context, d, "xessD3D12CreateContext") &&
                    Get(m, a.build_pipelines, d, "xessD3D12BuildPipelines") &&
                    Get(m, a.init, d, "xessD3D12Init") &&
                    Get(m, a.execute, d, "xessD3D12Execute") &&
                    Get(m, a.destroy_context, d, "xessDestroyContext") &&
                    Get(m, a.optimal_input, d, "xessGetOptimalInputResolution") &&
                    Get(m, a.set_velocity_scale, d, "xessSetVelocityScale") &&
                    Get(m, a.set_logging, d, "xessSetLoggingCallback") &&
                    Get(m, a.is_optimal_driver, d, "xessIsOptimalDriver") &&
                    Get(m, a.get_version, d, "xessGetVersion");
    if (!ok) return SrApi{};
    xess_version_t v = {};
    if (a.get_version(&v) == XESS_RESULT_SUCCESS)
      REXLOG_INFO("PGR4 native XeSS-SR: libxess.dll {}.{}.{}", v.major, v.minor, v.patch);
    return a;
  }();
  return api.create_context ? &api : nullptr;
}

bool SrAvailable() {
  // Its file only: the menu does not load it (LoadSr does, when the upscaler is made with it).
  std::error_code ec;
  return std::filesystem::is_regular_file(ExeDir() / L"libxess.dll", ec);
}

void SetSrLogging(xess_context_handle_t ctx) {
  if (const SrApi* a = LoadSr()) a->set_logging(ctx, XESS_LOGGING_LEVEL_WARNING, SrLog);
}

const char* SrResultName(xess_result_t r) {
  switch (r) {
    case XESS_RESULT_WARNING_NONEXISTING_FOLDER: return "warning nonexisting folder";
    case XESS_RESULT_WARNING_OLD_DRIVER: return "warning old driver";
    case XESS_RESULT_SUCCESS: return "success";
    case XESS_RESULT_ERROR_UNSUPPORTED_DEVICE: return "unsupported device (SM 6.4 needed)";
    case XESS_RESULT_ERROR_UNSUPPORTED_DRIVER: return "unsupported driver";
    case XESS_RESULT_ERROR_UNINITIALIZED: return "uninitialized";
    case XESS_RESULT_ERROR_INVALID_ARGUMENT: return "invalid argument";
    case XESS_RESULT_ERROR_DEVICE_OUT_OF_MEMORY: return "out of video memory";
    case XESS_RESULT_ERROR_DEVICE: return "device";
    case XESS_RESULT_ERROR_NOT_IMPLEMENTED: return "not implemented";
    case XESS_RESULT_ERROR_INVALID_CONTEXT: return "invalid context";
    case XESS_RESULT_ERROR_OPERATION_IN_PROGRESS: return "operation in progress";
    case XESS_RESULT_ERROR_UNSUPPORTED: return "unsupported";
    case XESS_RESULT_ERROR_CANT_LOAD_LIBRARY: return "cannot load library";
    case XESS_RESULT_ERROR_WRONG_CALL_ORDER: return "wrong call order";
    default: return "unknown";
  }
}

// --- XeSS Frame Generation and XeLL ----------------------------------------------------------

bool FgRequested() {
  static const bool requested = REXCVAR_GET(pgr4_native_xess) && REXCVAR_GET(pgr4_native_xess_fg);
  return requested;
}

bool Init(ID3D12Device* device) {
  if (g.xell) return true;
  if (g.fg_failed) return false;
  if (!LoadFg()) {
    REXLOG_ERROR("PGR4 native XeSS-FG: libxell.dll or libxess_fg.dll missing; no frame generation");
    g.fg_failed = true;
    return false;
  }
  if (const xell_result_t r = g.api.xell_create(device, &g.xell); r != XELL_RESULT_SUCCESS) {
    REXLOG_ERROR("PGR4 native XeLL: xellD3D12CreateContext failed ({}); no XeSS frame generation",
                 int(r));
    g.xell = nullptr;
    g.fg_failed = true;
    return false;
  }
  g.api.xell_set_logging(g.xell, XELL_LOGGING_LEVEL_WARNING, XellLog);
  // No GPU work yet (the device was just made): xellSetSleepMode's requirement holds.
  if (!ApplySleepMode(g.limit_us.load(std::memory_order_relaxed))) {
    g.api.xell_destroy(g.xell);
    g.xell = nullptr;
    g.fg_failed = true;
    return false;
  }
  xell_version_t v = {};
  xefg_swapchain_version_t fv = {};
  g.api.xell_version(&v);
  g.api.version(&fv);
  REXLOG_INFO("PGR4 native XeSS-FG: libxess_fg.dll {}.{}.{}, libxell.dll {}.{}.{}, latency "
              "reduction on",
              fv.major, fv.minor, fv.patch, v.major, v.minor, v.patch);
  // The guide's "Asynchronous Shader Compilation": the context made early and its pipelines built
  // in the background (non-blocking) while the game loads; the proxy's initialization waits for
  // them. Without it (a failure here) MakeProxy makes its context as before, built at its init.
  FgApi& a = g.api;
  xefg_swapchain_handle_t ctx = nullptr;
  if (const xefg_swapchain_result_t r = a.create(device, &ctx); !Ok(r)) {
    REXLOG_WARN("PGR4 native XeSS-FG: early xefgSwapChainD3D12CreateContext failed ({}, {})",
                int(r), FgResultName(int(r)));
    return true;
  }
  a.set_logging(ctx, XEFG_SWAPCHAIN_LOGGING_LEVEL_WARNING, FgLog, nullptr);
  const auto t0 = std::chrono::steady_clock::now();
  if (const xefg_swapchain_result_t r = a.set_latency_reduction(ctx, g.xell); !Ok(r)) {
    REXLOG_WARN("PGR4 native XeSS-FG: early xefgSwapChainSetLatencyReduction failed ({}, {})",
                int(r), FgResultName(int(r)));
    a.destroy(ctx);
    return true;
  }
  if (const xefg_swapchain_result_t r = a.build_pipelines(ctx, nullptr, 0, kFgInitFlags); !Ok(r)) {
    REXLOG_WARN("PGR4 native XeSS-FG: xefgSwapChainD3D12BuildPipelines failed ({}, {})", int(r),
                FgResultName(int(r)));
    a.destroy(ctx);
    return true;
  }
  g.early = ctx;
  g.early_start = t0;
  REXLOG_INFO("PGR4 native XeSS-FG: pipelines building in the background ({:.1f} ms to start)",
              std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0)
                  .count());
  return true;
}

namespace {
bool MakeProxy(ID3D12Device* device, ID3D12CommandQueue* queue, IDXGISwapChain1* swapchain,
               IDXGISwapChain3** proxy) {
  *proxy = nullptr;
  if (!g.xell) {
    swapchain->Release();
    return false;
  }
  FgApi& a = g.api;
  // The context made at Init with its pipelines (building or built), else one made now.
  xefg_swapchain_handle_t ctx = g.early;
  const bool early = ctx != nullptr;
  g.early = nullptr;
  if (!early) {
    if (const xefg_swapchain_result_t r = a.create(device, &ctx); !Ok(r)) {
      REXLOG_ERROR("PGR4 native XeSS-FG: xefgSwapChainD3D12CreateContext failed ({}, {})", int(r),
                   FgResultName(int(r)));
      swapchain->Release();
      return false;
    }
    a.set_logging(ctx, XEFG_SWAPCHAIN_LOGGING_LEVEL_WARNING, FgLog, nullptr);
  }
  // Without it the proxy fails to initialize (the guide, "XeLL"); already set on the early one.
  if (const xefg_swapchain_result_t r =
          early ? XEFG_SWAPCHAIN_RESULT_SUCCESS : a.set_latency_reduction(ctx, g.xell);
      !Ok(r)) {
    REXLOG_ERROR("PGR4 native XeSS-FG: xefgSwapChainSetLatencyReduction failed ({}, {})", int(r),
                 FgResultName(int(r)));
    a.destroy(ctx);
    swapchain->Release();
    return false;
  }
  xefg_swapchain_properties_t props = {};
  const bool props_read = Ok(a.get_properties(ctx, &props));
  xefg_swapchain_d3d12_init_params_t p = {};
  // Ownership goes to XeSS-FG, which releases it (the guide's example: swapChain.Detach()).
  p.pApplicationSwapChain = swapchain;
  p.initFlags = kFgInitFlags;
  // The guide's "Controlling the Number of Generated Frames": the maximum "is set during the proxy
  // swap chain initialization and cannot be updated"; "The easiest way to initialize is to set the
  // maximum interpolated frames to XEFG_SWAPCHAIN_USE_MAX_SUPPORTED_INTERPOLATED_FRAMES and then
  // adjust the number of generated frames" (BeforePresent: xefgSwapChainSetNumInterpolatedFrames).
  p.maxInterpolatedFrames = XEFG_SWAPCHAIN_USE_MAX_SUPPORTED_INTERPOLATED_FRAMES;
  g.hudless_mode = REXCVAR_GET(pgr4_native_xess_fg_hudless);
  // AUTO: the HUD-less image used when given ("Optional" in the guide's comparison table), the frame
  // generated without it otherwise. BACKBUFFER_HUDLESS ("Required") refused every frame without it.
  p.uiMode = XEFG_SWAPCHAIN_UI_MODE_AUTO;
  // The early build's state when the proxy is made (its initialization waits for it), and the
  // initialization's time.
  const int build = early ? int(a.build_status(ctx)) : 1;
  const auto t_init = std::chrono::steady_clock::now();
  const xefg_swapchain_result_t init_result = a.init_from_swapchain(ctx, queue, &p);
  const double init_ms =
      std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t_init).count();
  const double since_build_ms =
      early ? std::chrono::duration<double, std::milli>(t_init - g.early_start).count() : 0.0;
  if (!early)
    REXLOG_INFO("PGR4 native XeSS-FG: proxy initialization {:.1f} ms, its pipelines built by it",
                init_ms);
  else if (build == 0)
    REXLOG_INFO("PGR4 native XeSS-FG: proxy initialization {:.1f} ms, its pipelines built in the "
                "background ({:.0f} ms after their start)",
                init_ms, since_build_ms);
  else
    REXLOG_INFO("PGR4 native XeSS-FG: proxy initialization {:.1f} ms, its pipelines still building "
                "({}) {:.0f} ms after their start: waited",
                init_ms, FgResultName(build), since_build_ms);
  if (const xefg_swapchain_result_t r = init_result; !Ok(r)) {
    REXLOG_ERROR("PGR4 native XeSS-FG: xefgSwapChainD3D12InitFromSwapChain failed ({}, {}); a plain "
                 "swapchain instead",
                 int(r), FgResultName(int(r)));
    a.destroy(ctx);
    return false;
  }
  if (const xefg_swapchain_result_t r =
          a.get_swapchain(ctx, __uuidof(IDXGISwapChain3), reinterpret_cast<void**>(proxy));
      !Ok(r) || !*proxy) {
    REXLOG_ERROR("PGR4 native XeSS-FG: xefgSwapChainD3D12GetSwapChainPtr failed ({}, {})", int(r),
                 FgResultName(int(r)));
    *proxy = nullptr;
    a.destroy(ctx);
    return false;
  }
  // The maximum applied (the initialization parameters read back), else the one the properties gave.
  xefg_swapchain_d3d12_init_params_t got = {};
  const bool read = Ok(a.get_init_params(ctx, &got)) && got.maxInterpolatedFrames > 0 &&
                    got.maxInterpolatedFrames != XEFG_SWAPCHAIN_USE_MAX_SUPPORTED_INTERPOLATED_FRAMES;
  g.max_frames = read ? got.maxInterpolatedFrames
                 : props_read && props.maxSupportedInterpolations > 0
                     ? props.maxSupportedInterpolations
                     : 1;
  g.ctx = ctx;
  // Local change (11/12/2026): the probe from this proxy on (its first line covered the time since
  // the last proxy, or since the start: run.log 11/12/2026 09:59:52, "over 51.02 s: 0 presents").
  g.probe = {};
  g.probe_last = std::chrono::steady_clock::now();
  g.present_end = {};
  g.sleeps.store(0);
  g.sleep_ns.store(0);
  g.sleep_max_ns.store(0);
  g.game_sleeps.store(0);
  g.render_sleeps.store(0);
  g.ids_out_of_step.store(0);
  g.active.store(true, std::memory_order_release);
  g.frames = g.max_frames;  // XeSS-FG's default: the maximum (the header)
  g.frames_failed = 0;
  g.enabled = false;
  g.generating.store(false, std::memory_order_relaxed);
  g.composition = -1;
  a.set_enabled(ctx, 0);
  if (const int32_t debug = REXCVAR_GET(pgr4_native_xess_fg_debug); debug > 0)
    a.enable_debug(ctx,
                   debug == 1 ? XEFG_SWAPCHAIN_DEBUG_FEATURE_TAG_INTERPOLATED_FRAMES
                              : XEFG_SWAPCHAIN_DEBUG_FEATURE_SHOW_ONLY_INTERPOLATION,
                   1, nullptr);
  REXLOG_INFO("PGR4 native XeSS-FG: proxy swapchain made, up to {} generated frame(s) ({}), {} "
              "asked; UI mode AUTO, HUD-less image {}",
              g.max_frames, read ? "initialized with the maximum supported" : "from its properties",
              GeneratedFrames(), g.hudless_mode ? "given" : "not given");
  return true;
}
}  // namespace

bool WrapSwapchain(ID3D12Device* device, ID3D12CommandQueue* queue, IDXGISwapChain1* swapchain,
                   IDXGISwapChain3** proxy) {
  if (MakeProxy(device, queue, swapchain, proxy)) return true;
  g.fg_failed = true;
  // Without XeSS-FG, XeLL off too (its checklist: "disable latency reduction feature if XeSS-FG is
  // not supported"): the frames then as without XeSS-FG asked, the renderer's own pacing and limit.
  if (g.xell) {
    std::lock_guard<std::mutex> lock(g.xell_mutex);
    g.api.xell_destroy(g.xell);
    g.xell = nullptr;
    REXLOG_WARN("PGR4 native XeSS-FG: unavailable; XeLL off, the frames as without it");
  }
  return false;
}

void DestroySwapchain() {
  if (!g.ctx) return;
  if (const xefg_swapchain_result_t r = g.api.destroy(g.ctx); !Ok(r))
    REXLOG_ERROR("PGR4 native XeSS-FG: xefgSwapChainDestroy failed ({}, {})", int(r),
                 FgResultName(int(r)));
  g.ctx = nullptr;
  g.active.store(false, std::memory_order_release);
  g.enabled = false;
  g.generating.store(false, std::memory_order_relaxed);
}

void Shutdown() {
  DestroySwapchain();
  if (g.early) {  // made at Init, no proxy made from it
    g.api.destroy(g.early);
    g.early = nullptr;
  }
  if (g.xell) {
    std::lock_guard<std::mutex> lock(g.xell_mutex);
    g.api.xell_destroy(g.xell);
    g.xell = nullptr;
  }
}

bool FgReady() { return g.xell != nullptr; }

// Local change (11/12/2026): offered whichever frame generation runs now (the swapchain follows the
// menu's choice, no restart), unless XeLL or the proxy failed on this machine.
bool FgAvailable() {
  if (Active()) return true;
  if (g.fg_failed) return false;
  std::error_code ec;
  const std::filesystem::path dir = ExeDir();
  return std::filesystem::is_regular_file(dir / L"libxess_fg.dll", ec) &&
         std::filesystem::is_regular_file(dir / L"libxell.dll", ec);
}
bool Active() { return g.active.load(std::memory_order_acquire); }
bool Generating() { return g.generating.load(std::memory_order_relaxed); }

uint32_t GeneratedFrames() {
  return std::clamp(uint32_t(std::max(1, REXCVAR_GET(pgr4_native_xess_fg_frames))), 1u,
                    std::max(1u, g.max_frames));
}

uint32_t MaxGeneratedFrames() {
  return Active() ? std::max(1u, g.max_frames) : std::max(1u, g.supported.load());
}

void QueryMaxGeneratedFrames(ID3D12Device* device, uint32_t vendor_id) {
  if (vendor_id != 0x8086) {
    REXLOG_INFO("PGR4 native XeSS-FG: at most 1 generated frame on this GPU (vendor 0x{:04X}; "
                "the guide: one on non-Intel GPUs), not queried",
                vendor_id);
    return;
  }
  if (!FgAvailable() || !LoadFg()) return;
  FgApi& a = g.api;
  xefg_swapchain_handle_t ctx = g.early;
  const bool own = ctx == nullptr;
  if (own) {
    if (const xefg_swapchain_result_t r = a.create(device, &ctx); !Ok(r)) {
      REXLOG_WARN("PGR4 native XeSS-FG: xefgSwapChainD3D12CreateContext for its maximum failed "
                  "({}, {}); 1 generated frame offered",
                  int(r), FgResultName(int(r)));
      return;
    }
  }
  xefg_swapchain_properties_t props = {};
  const xefg_swapchain_result_t r = a.get_properties(ctx, &props);
  if (Ok(r) && props.maxSupportedInterpolations > 0)
    g.supported.store(props.maxSupportedInterpolations);
  if (own) a.destroy(ctx);
  REXLOG_INFO("PGR4 native XeSS-FG: up to {} generated frame(s) on this Intel GPU "
              "(xefgSwapChainGetProperties: {}, {} context)",
              g.supported.load(), FgResultName(int(r)), own ? "its own" : "the early");
}

// xellSleep, its time counted for the probe (either thread; under xell_mutex: never during
// xellSetSleepMode or XeLL's destruction).
static bool SleepTimed(uint32_t id, bool game_thread) {
  std::lock_guard<std::mutex> lock(g.xell_mutex);
  if (!g.xell) return false;
  const auto t0 = std::chrono::steady_clock::now();
  g.api.xell_sleep(g.xell, id);
  // On the game's thread its simulation starts here ("After xellSleep was called,
  // XELL_SIMULATION_START is expected to be the first marker"), before the frame is taken as slept
  // for (GameFrameBegin) and before XeLL can be destroyed.
  if (game_thread) g.api.xell_marker(g.xell, id, XELL_SIMULATION_START);
  const uint64_t ns = uint64_t(
      std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - t0)
          .count());
  g.sleeps.fetch_add(1, std::memory_order_relaxed);
  g.sleep_ns.fetch_add(ns, std::memory_order_relaxed);
  uint64_t max = g.sleep_max_ns.load(std::memory_order_relaxed);
  while (ns > max && !g.sleep_max_ns.compare_exchange_weak(max, ns, std::memory_order_relaxed)) {
  }
  (game_thread ? g.game_sleeps : g.render_sleeps).fetch_add(1, std::memory_order_relaxed);
  return true;
}

void GameFrameBegin(uint64_t frame) {
  if (!g.xell || !REXCVAR_GET(pgr4_native_xell_game_thread)) return;
  const uint32_t id = uint32_t(frame);
  if (SleepTimed(id, true)) g.game_slept[id % 8].store(id, std::memory_order_release);
}

void GameFrameEnd(uint64_t frame) {
  const uint32_t id = uint32_t(frame);
  if (g.game_slept[id % 8].load(std::memory_order_acquire) != id) return;
  std::lock_guard<std::mutex> lock(g.xell_mutex);
  if (g.xell) g.api.xell_marker(g.xell, id, XELL_SIMULATION_END);
}

void SetFrameLimit(double shown_fps) {
  g.limit_us.store(shown_fps > 0.0 ? uint32_t(std::lround(1e6 / shown_fps)) : 0u,
                   std::memory_order_relaxed);
}

void BeginFrame(uint64_t frame, const std::function<void()>& wait_idle) {
  if (!g.xell) return;
  if (const uint32_t limit = g.limit_us.load(std::memory_order_relaxed);
      limit != g.applied_limit_us) {
    // The GPU waited for: counted by the probe (a limit going back and forth would cost frames).
    wait_idle();
    ++g.probe.limit_changes;
    if (ApplySleepMode(limit))
      PGR4_LOG_FIRST(32, INFO, "PGR4 native XeLL: frame limit {}",
                     limit ? std::to_string(limit) + " us" : "none (the renderer's own)");
  }
  if (g.scene && !g.presented) {
    g.skip = 2;
    ++g.probe.skips;
  } else if (g.skip > 0) {
    --g.skip;
  }
  g.scene = g.bb = g.hudless = g.presented = false;
  g.id = uint32_t(frame);
  // The ids increase ("increasing frame_id values", the XeLL guide's "Sleep"): one not past the
  // last is a fault of their count (the probe's), the next one taken instead.
  if (g.last_id && g.id <= g.last_id) {
    g.ids_out_of_step.fetch_add(1, std::memory_order_relaxed);
    g.id = g.last_id + 1;
  }
  g.last_id = g.id;
  g.submit_started = false;
  if (g.game_slept[g.id % 8].load(std::memory_order_acquire) == g.id) {
    // Slept for on the game's thread at its start (GameFrameBegin), its simulation markers there:
    // its command lists are populated from here (the guide's "RenderSubmit").
    g.api.xell_marker(g.xell, g.id, XELL_RENDERSUBMIT_START);
    g.submit_started = true;
  } else {
    // The first XeLL call with the frame's id, before its markers (the XeLL guide, "Sleep").
    SleepTimed(g.id, false);
    // The game's simulation runs on its own threads; the frame's recording starts here (as
    // streamline.cpp's markers).
    g.api.xell_marker(g.xell, g.id, XELL_SIMULATION_START);
    g.api.xell_marker(g.xell, g.id, XELL_SIMULATION_END);
  }
  if (const auto now = std::chrono::steady_clock::now();
      g.ctx && now - g.probe_last >= std::chrono::seconds(2)) {
    LogProbe(std::chrono::duration<double>(now - g.probe_last).count());
    g.probe_last = now;
  }
}

void AddMarker(Marker marker) {
  if (!g.xell) return;
  // Given at the frame's start when its sleep was on the game's thread (BeginFrame).
  if (marker == Marker::kRenderSubmitStart && g.submit_started) return;
  static constexpr xell_latency_marker_type_t kTypes[] = {
      XELL_RENDERSUBMIT_START, XELL_RENDERSUBMIT_END, XELL_PRESENT_START, XELL_PRESENT_END};
  g.api.xell_marker(g.xell, g.id, kTypes[int(marker)]);
}

void TagScene(ID3D12Resource* motion, ID3D12Resource* depth, uint32_t width, uint32_t height,
              const SceneConstants& c) {
  if (!g.ctx || !motion || !depth || !c.view || !c.projection) return;
  FgApi& a = g.api;
  xefg_swapchain_d3d12_resource_data_t r = {};
  r.validity = XEFG_SWAPCHAIN_RV_UNTIL_NEXT_PRESENT;
  r.resourceBase = {0, 0};
  r.resourceSize = {width, height};  // the same for both (the guide's "Resource Tagging")
  r.incomingState = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
  r.type = XEFG_SWAPCHAIN_RES_MOTION_VECTOR;
  r.pResource = motion;
  bool ok = Ok(a.tag_resource(g.ctx, nullptr, g.id, &r));
  r.type = XEFG_SWAPCHAIN_RES_DEPTH;
  r.pResource = depth;
  ok = Ok(a.tag_resource(g.ctx, nullptr, g.id, &r)) && ok;
  xefg_swapchain_frame_constant_data_t k = {};
  std::memcpy(k.viewMatrix, c.view, sizeof(k.viewMatrix));
  std::memcpy(k.projectionMatrix, c.projection, sizeof(k.projectionMatrix));
  k.jitterOffsetX = c.jitter[0];
  k.jitterOffsetY = c.jitter[1];
  k.motionVectorScaleX = float(width);
  k.motionVectorScaleY = float(height);
  k.resetHistory = c.reset || g.skip > 0 ? 1u : 0u;
  const bool zero = REXCVAR_GET(pgr4_native_xess_fg_frame_time_zero);
  k.frameRenderTime = zero ? 0.0f : c.frame_ms;
  ++g.probe.measured_n;
  g.probe.measured_sum += c.frame_ms;
  g.probe.measured_max = std::max(g.probe.measured_max, double(c.frame_ms));
  g.probe.given_sum += k.frameRenderTime;
  g.probe.given_zero += zero;
  ok = Ok(a.tag_constants(g.ctx, g.id, &k)) && ok;
  if (!ok) {
    ++g.probe.tag_failures;
    PGR4_LOG_FIRST(8, WARN, "PGR4 native XeSS-FG: the scene's tags failed at frame {}", g.id);
  }
  if (k.resetHistory) ++g.probe.resets;
  ++g.probe.scene_tags;
  g.scene = true;
}

void TagBackbuffer(int32_t left, int32_t top, int32_t width, int32_t height,
                   ID3D12Resource* hudless) {
  if (!g.ctx || width <= 0 || height <= 0) return;
  xefg_swapchain_d3d12_resource_data_t r = {};
  r.type = XEFG_SWAPCHAIN_RES_BACKBUFFER;  // the interpolation area only (the guide, "Letterboxing")
  r.validity = XEFG_SWAPCHAIN_RV_UNTIL_NEXT_PRESENT;
  r.resourceBase = {uint32_t(std::max(left, 0)), uint32_t(std::max(top, 0))};
  r.resourceSize = {uint32_t(width), uint32_t(height)};
  bool ok = Ok(g.api.tag_resource(g.ctx, nullptr, g.id, &r));
  g.bb = true;
  ++g.probe.bb_tags;
  if (hudless && g.hudless_mode) {
    r.type = XEFG_SWAPCHAIN_RES_HUDLESS_COLOR;
    r.pResource = hudless;
    // Drawn this frame by the Presenter and left in PRESENT until the present (hudless.h).
    r.incomingState = D3D12_RESOURCE_STATE_PRESENT;
    const bool h = Ok(g.api.tag_resource(g.ctx, nullptr, g.id, &r));
    ok = h && ok;
    g.hudless = h;
    g.probe.hudless_tags += h;
  }
  if (!ok) {
    ++g.probe.tag_failures;
    PGR4_LOG_FIRST(8, WARN, "PGR4 native XeSS-FG: the back buffer's tags failed at frame {}", g.id);
  }
}

void NoteSwapchain(uint32_t back_buffers, bool waitable) {
  g.chain_buffers = back_buffers;
  g.chain_waitable = waitable;
}

void NoteFrame(double display_hz, bool vsync, double gpu_ms, double gpu_idle_ms) {
  if (!g.ctx) return;
  Probe& p = g.probe;
  p.hz = display_hz;
  p.vsync = vsync;
  if (gpu_ms < 0.0 || gpu_idle_ms < 0.0) return;
  ++p.gpu_n;
  p.gpu_sum += gpu_ms;
  p.gpu_idle_sum += gpu_idle_ms;
}

void BeforePresent() {
  if (!g.ctx) return;
  FgApi& a = g.api;
  // Generation from frames with the scene's inputs only (not the menus' or loading screens': the
  // guide recommends it off there), never while the game plays a video (as DLSS-G, streamline.cpp).
  // --pgr4_native_xess_fg read each frame (off later: nothing generated, the proxy stays).
  const bool want = g.scene && g.bb && REXCVAR_GET(pgr4_native_xess_fg) &&
                    rex::system::XFile::OpenMovies() == 0;
  if (want) {
    if (const uint32_t frames = GeneratedFrames(); frames != g.frames && frames != g.frames_failed) {
      // Expensive (the guide): only when it changed; a refused one not asked again.
      if (const xefg_swapchain_result_t r = a.set_frames(g.ctx, frames); Ok(r)) {
        g.frames = frames;
        g.frames_failed = 0;
        REXLOG_INFO("PGR4 native XeSS-FG: {} generated frame(s) per drawn frame", frames);
      } else {
        g.frames_failed = frames;
        // The header: on any error but INVALID_ARGUMENT, XeSS-FG disables frame generation and the
        // swap chain should be initialized again (rare).
        REXLOG_ERROR("PGR4 native XeSS-FG: xefgSwapChainSetNumInterpolatedFrames({}) failed ({}, {}){}",
                     frames, int(r), FgResultName(int(r)),
                     r == XEFG_SWAPCHAIN_RESULT_ERROR_INVALID_ARGUMENT
                         ? ""
                         : "; frame generation disabled by XeSS-FG until the next start");
      }
    }
    // The HUD-less image is given each frame it was captured (TagBackbuffer); a scene frame
    // without it is counted by the probe. UI composition from it only when chosen
    // (pgr4_native_xess_fg_compose) and the frame has it.
    if (g.scene && g.hudless_mode && !g.hudless) ++g.probe.scenes_without_hudless;
    const bool compose = g.hudless && REXCVAR_GET(pgr4_native_xess_fg_compose);
    if (compose) ++g.probe.composed;
    const int composition = compose ? XEFG_SWAPCHAIN_UI_COMPOSITION_STATE_ENABLED
                                    : XEFG_SWAPCHAIN_UI_COMPOSITION_STATE_DISABLED;
    if (composition != g.composition &&
        Ok(a.set_ui_composition(g.ctx, xefg_swapchain_ui_composition_state_t(composition))))
      g.composition = composition;
  }
  if (want != g.enabled) {
    if (const xefg_swapchain_result_t r = a.set_enabled(g.ctx, want ? 1u : 0u); Ok(r)) {
      g.enabled = want;
      g.generating.store(want, std::memory_order_relaxed);
      PGR4_LOG_FIRST(16, INFO, "PGR4 native XeSS-FG: generation {} at frame {}",
                     want ? "on" : "off", g.id);
    } else {
      PGR4_LOG_FIRST(8, ERROR, "PGR4 native XeSS-FG: xefgSwapChainSetEnabled({}) failed ({}, {})",
                     want, int(r), FgResultName(int(r)));
    }
  }
  a.set_present_id(g.ctx, g.id);
  g.present_start = std::chrono::steady_clock::now();
}

void AfterPresent() {
  if (!g.ctx) return;
  g.presented = true;
  xefg_swapchain_present_status_t s = {};
  Probe& p = g.probe;
  ++p.presents;
  const auto end = std::chrono::steady_clock::now();
  const auto ns = [](std::chrono::steady_clock::duration d) {
    return uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(d).count());
  };
  const uint64_t wait = ns(end - g.present_start);
  p.present_ns += wait;
  p.present_max_ns = std::max(p.present_max_ns, wait);
  if (g.present_end.time_since_epoch().count()) {
    p.period_ns += ns(end - g.present_end);
    ++p.periods;
  }
  g.present_end = end;
  if (Ok(g.api.last_present_status(g.ctx, &s))) {
    p.shown += s.framesPresented;
    p.enabled += s.isFrameGenEnabled != 0;
    ++p.results[int(s.frameGenResult)];
    if (int(s.frameGenResult) < 0)
      PGR4_LOG_FIRST(16, ERROR, "PGR4 native XeSS-FG: frame {} not generated: {} ({})", g.id,
                     FgResultName(int(s.frameGenResult)), int(s.frameGenResult));
  }
}

}  // namespace pgr4::native::xess
