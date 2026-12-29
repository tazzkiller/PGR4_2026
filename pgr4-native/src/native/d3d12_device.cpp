// pgr4-native PGR4 native renderer: D3D12 device, frame command lists, swapchain and the debug
// window.
#include "d3d12_device.h"
#include "hang_probe.h"  // local change: the freeze probe

#include "clock.h"
#include "gpu_timer.h"
#include "streamline.h"
#include "xess.h"  // local addition (11/12/2026, branch xe)

#include <fmt/format.h>
#include <rex/cvar.h>
#include <rex/logging.h>

#include <simde/x86/sse.h>

#include <psapi.h>  // local change (02/12/2026): EnumProcessModulesEx
#pragma comment(lib, "version.lib")

#include <algorithm>
#include <string>
#include <cstdio>
#include <condition_variable>
#include <cwchar>
#include <filesystem>
#include <mutex>
#include <unordered_map>
#include <utility>

// Local change (pgr4 project), development: what the GPU was doing when it hung (DEVICE_HUNG, 06/11/2026: the
// log named nothing). Device Removed Extended Data: the commands in progress and the memory at fault, into
// the log and dred.txt beside the executable.
REXCVAR_DEFINE_BOOL(pgr4_native_dred, false, "PGR4 native",
                    "Development: report what the GPU was doing if the device is removed (a little slower)");

// Local change (pgr4 project): the wait below, with DLSS frame generation on. Switchable live: it costs far
// more than first measured (06/11/2026, x3 DLAA: 80 frames a second fell to about 60).
// On by default (Tazz, 07/11/2026): off, it was worse on a friend's PC. Without it the wrong sky can come back
// while the GPU is saturated.
// Local change (22/11/2026, Tazz: "normalement ça doit être false maintenant par défaut"): off by
// default, as decided on 16/11 (branch perf-cpu, never carried over); settings version 7.
// Local addition (12/12/2026, branch xe, Tazz: "aligne-la"): XeSS-FG's swapchain as Intel's frame
// generation sample makes it: 4 back buffers (basic_sample.h, FrameCount) and no frame latency
// waitable (DXSample.h: m_useWaitableSwapChain false by default; SetMaximumFrameLatency never
// called). Ours had 3 and the waitable with SetMaximumFrameLatency(3), and XeSS-FG's Present held
// the game 17 ms a frame (41 drawn a second instead of 68, run.log 12/12 20:52). Off: 3 buffers and
// the waitable, as before. Read at each swapchain's creation (XeSS-FG chosen in the menu makes one).
REXCVAR_DEFINE_BOOL(pgr4_native_xess_fg_sample_swapchain, true, "PGR4 native",
                    "XeSS-FG's swapchain as Intel's sample makes it: 4 back buffers, no frame "
                    "latency waitable (off: 3 and the waitable, as the other swapchains)");
REXCVAR_DEFINE_BOOL(pgr4_native_gpu_serialize_fg, false, "PGR4 native",
                    "Wait for the GPU at the end of every frame while DLSS frame generation is on "
                    "(against a wrong sky on the cars' reflections when the GPU is saturated)");
// Local addition (18/11/2026, Tazz): the draws' D3D12 calls replayed on a thread of their own
// (command_recorder.h). On by default; off: the draw path calls the frame's list itself, as before.
// Read at each frame's start.
REXCVAR_DEFINE_BOOL(pgr4_native_record_list, true, "PGR4 native",
                    "Record the draws' D3D12 calls and make them on the frame's list from a thread "
                    "of their own (the render thread no longer waits on the driver)");
// Local change (18/11/2026, Tazz: the render thread's load): the frame's submissions within it
// (--pgr4_native_submit_draws) made by the recorder's replay thread (CommandRecorder::SubmitList):
// the render thread submits the texture upload lists itself at once, ahead of the frame as they may
// always run, and records the frame list's submission. Off: Submit drains and submits, as before.
// Read at each frame's start.
REXCVAR_DEFINE_BOOL(pgr4_native_record_submit, true, "PGR4 native",
                    "Command recording: the submissions within a frame made by the replay thread");
// Development (18/11/2026): the recorder's bytes between two publishes and its replay thread's spin
// before it sleeps (0: the defaults, 4096 bytes and 10 us). Read at each frame's start.
REXCVAR_DEFINE_INT32(pgr4_native_record_publish_bytes, 0, "PGR4 native",
                     "Development: command recording, bytes recorded between two publishes (0: 4096)");
REXCVAR_DEFINE_INT32(pgr4_native_record_worker_spin_us, 0, "PGR4 native",
                     "Development: command recording, the replay thread's spin before it sleeps in "
                     "us (0: 10)");
REXCVAR_DEFINE_BOOL(pgr4_native_gpu_serialize, false, "PGR4 native",
                    "Debug: wait for the GPU at the end of every frame, so no frame is in flight "
                    "while the next one is recorded (slow)");
REXCVAR_DEFINE_BOOL(
    pgr4_native_hdr, true, "PGR4 native",
    "HDR10 output when the display is in HDR mode: the highlights the game renders above "
    "SDR white, which its front buffer clips, reach the screen");
REXCVAR_DEFINE_INT32(pgr4_native_hdr_peak_nits, 0, "PGR4 native",
                     "HDR output: the peak luminance in nits the image is fitted to; 0: the "
                     "display's, or 1000 when it reports none");
REXCVAR_DECLARE(int32_t, d3d12_queue_priority);
// Local change (pgr4 project), debug: PIX's GPU capturer loaded before the device, so that
// pixtool or PIX can attach to the running game and take a GPU capture.
REXCVAR_DEFINE_BOOL(pgr4_native_d3d12_debug, false, "PGR4 native",
                    "Debug: D3D12's debug layer, its errors and warnings in the log (slower)");
REXCVAR_DEFINE_BOOL(pgr4_native_pix, false, "PGR4 native",
                    "Debug: load PIX's WinPixGpuCapturer.dll (the newest under "
                    "%ProgramFiles%\\Microsoft PIX) before the device, for GPU captures");
bool Pgr4PcTest();  // src/pgr4_pc_test.cpp: the launcher's test of the PC
void Pgr4PcTestLost(const char* what);  // ... ended: too much for this card, the launcher tries lighter

namespace pgr4::native {

namespace {
constexpr UINT_PTR kTitleTimer = 1;
const wchar_t kClassName[] = L"pgr4_native_debug";
std::atomic<uint32_t> g_gpu_vendor{0x10DE};
}  // namespace

uint32_t GpuVendorId() { return g_gpu_vendor; }

bool Failed(HRESULT hr, const char* what) {
  if (SUCCEEDED(hr)) return false;
  REXLOG_ERROR("PGR4 native: {} failed: HRESULT {:08X}", what, uint32_t(hr));
  // Local change (29/12/2026): no memory left, or the card lost: the launcher's test measures nothing without it.
  if ((hr == E_OUTOFMEMORY || hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET ||
       hr == DXGI_ERROR_DEVICE_HUNG) && Pgr4PcTest())
    Pgr4PcTestLost(what);
  return true;
}

bool CreateBuffer(ID3D12Device* device, D3D12_HEAP_TYPE type, uint64_t size,
                  D3D12_RESOURCE_STATES state, const char* what, ComPtr<ID3D12Resource>* out) {
  const D3D12_HEAP_PROPERTIES heap = {type};
  const D3D12_RESOURCE_DESC desc = BufferDesc(size);
  return !Failed(device->CreateCommittedResource(&heap, D3D12_HEAP_FLAG_NONE, &desc, state, nullptr,
                                                 IID_PPV_ARGS(out->ReleaseAndGetAddressOf())),
                 what);
}

pD3DCompile D3DCompiler() {
  static const pD3DCompile compile = [] {
    const HMODULE dll = LoadLibraryW(L"d3dcompiler_47.dll");
    const auto fn =
        dll ? reinterpret_cast<pD3DCompile>(GetProcAddress(dll, "D3DCompile")) : nullptr;
    if (!fn) REXLOG_ERROR("PGR4 native: d3dcompiler_47.dll / D3DCompile not found");
    return fn;
  }();
  return compile;
}

namespace {
// Local change (02/12/2026, GitHub issue #38: a player's dred.txt held the reason alone, and not
// why the rest was missing). Every call's result is written, with DRED 1.2's outputs when the
// runtime has them: the device state, each command list's progress (all of them, by name), the
// operations around the last one done of an unfinished list with their contexts, the page
// fault's address, flags and the allocations there.
const char* BreadcrumbOpName(D3D12_AUTO_BREADCRUMB_OP op) {
  static const char* const kNames[] = {
      "SetMarker", "BeginEvent", "EndEvent", "DrawInstanced", "DrawIndexedInstanced",
      "ExecuteIndirect", "Dispatch", "CopyBufferRegion", "CopyTextureRegion", "CopyResource",
      "CopyTiles", "ResolveSubresource", "ClearRenderTargetView", "ClearUnorderedAccessView",
      "ClearDepthStencilView", "ResourceBarrier", "ExecuteBundle", "Present", "ResolveQueryData",
      "BeginSubmission", "EndSubmission", "DecodeFrame", "ProcessFrames", "AtomicCopyBufferUint",
      "AtomicCopyBufferUint64", "ResolveSubresourceRegion", "WriteBufferImmediate", "DecodeFrame1",
      "SetProtectedResourceSession", "DecodeFrame2", "ProcessFrames1", "BuildRaytracingAS",
      "EmitRaytracingASPostbuildInfo", "CopyRaytracingAS", "DispatchRays", "InitializeMetaCommand",
      "ExecuteMetaCommand", "EstimateMotion", "ResolveMotionVectorHeap", "SetPipelineState1",
      "InitializeExtensionCommand", "ExecuteExtensionCommand", "DispatchMesh", "EncodeFrame",
      "ResolveEncoderOutputMetadata", "Barrier", "BeginCommandList", "DispatchGraph",
      "SetProgram"};
  const size_t i = size_t(op);
  if (i < std::size(kNames)) return kNames[i];
  return op == 52 ? "ProcessFrames2" : "?";
}

std::string DredName(const char* a, const wchar_t* w) {
  if (a && *a) return a;
  if (!w || !*w) return "?";
  std::string s;
  for (; *w; ++w) s += *w < 128 ? char(*w) : '?';
  return s;
}

void ReportRemoved(ID3D12Device* device) {
  std::string out = fmt::format("device removed, reason {:08X}\n", uint32_t(device->GetDeviceRemovedReason()));
  ComPtr<ID3D12DeviceRemovedExtendedData> dred;
  const HRESULT qi = device->QueryInterface(IID_PPV_ARGS(&dred));
  ComPtr<ID3D12DeviceRemovedExtendedData2> dred2;
  if (SUCCEEDED(qi)) dred.As(&dred2);
  out += fmt::format("DRED interface: {:08X}, 1.2 interface: {}\n", uint32_t(qi),
                     dred2 ? "yes" : "no");
  if (dred2) out += fmt::format("device state: {}\n", int(dred2->GetDeviceState()));
  // One command list's breadcrumbs: its progress, and around the last operation done when it
  // did not finish (what the GPU was at).
  auto node_report = [&out](const auto* node, uint32_t index, const D3D12_DRED_BREADCRUMB_CONTEXT* contexts,
                            uint32_t context_count) {
    const uint32_t done = node->pLastBreadcrumbValue ? *node->pLastBreadcrumbValue : 0;
    const bool unfinished = done < node->BreadcrumbCount;
    out += fmt::format("list {} {} queue {}: {} of {} operations done{}\n", index,
                       DredName(node->pCommandListDebugNameA, node->pCommandListDebugNameW),
                       DredName(node->pCommandQueueDebugNameA, node->pCommandQueueDebugNameW), done,
                       node->BreadcrumbCount, unfinished ? " UNFINISHED" : "");
    if (!unfinished || !node->pCommandHistory) return;
    const uint32_t from = done > 12 ? done - 12 : 0;
    for (uint32_t i = from; i < node->BreadcrumbCount && i < done + 12; ++i) {
      out += fmt::format("  {}{} {}", i == done ? "> " : "  ", i,
                         BreadcrumbOpName(node->pCommandHistory[i]));
      for (uint32_t c = 0; contexts && c < context_count; ++c)
        if (contexts[c].BreadcrumbIndex == i && contexts[c].pContextString)
          out += " \"" + DredName(nullptr, contexts[c].pContextString) + "\"";
      out += "\n";
    }
  };
  if (dred2) {
    D3D12_DRED_AUTO_BREADCRUMBS_OUTPUT1 crumbs = {};
    const HRESULT hr = dred2->GetAutoBreadcrumbsOutput1(&crumbs);
    out += fmt::format("breadcrumbs: {:08X}\n", uint32_t(hr));
    uint32_t index = 0;
    if (SUCCEEDED(hr))
      for (const D3D12_AUTO_BREADCRUMB_NODE1* node = crumbs.pHeadAutoBreadcrumbNode; node && index < 256;
           node = node->pNext, ++index)
        node_report(node, index, node->pBreadcrumbContexts, node->BreadcrumbContextsCount);
    D3D12_DRED_PAGE_FAULT_OUTPUT2 fault = {};
    const HRESULT pf = dred2->GetPageFaultAllocationOutput2(&fault);
    out += fmt::format("page fault output: {:08X}\n", uint32_t(pf));
    if (SUCCEEDED(pf)) {
      out += fmt::format("page fault at {:016X}, flags {}\n", fault.PageFaultVA, int(fault.PageFaultFlags));
      const auto list = [&out](const char* what, const D3D12_DRED_ALLOCATION_NODE1* node) {
        for (int count = 0; node && count < 16; node = node->pNext, ++count)
          out += fmt::format("{}: {} (type {})\n", what, DredName(node->ObjectNameA, node->ObjectNameW),
                             int(node->AllocationType));
      };
      list("existing", fault.pHeadExistingAllocationNode);
      list("recently freed", fault.pHeadRecentFreedAllocationNode);
    }
  } else if (dred) {
    D3D12_DRED_AUTO_BREADCRUMBS_OUTPUT crumbs = {};
    const HRESULT hr = dred->GetAutoBreadcrumbsOutput(&crumbs);
    out += fmt::format("breadcrumbs: {:08X}\n", uint32_t(hr));
    uint32_t index = 0;
    if (SUCCEEDED(hr))
      for (const D3D12_AUTO_BREADCRUMB_NODE* node = crumbs.pHeadAutoBreadcrumbNode; node && index < 256;
           node = node->pNext, ++index)
        node_report(node, index, nullptr, 0);
    D3D12_DRED_PAGE_FAULT_OUTPUT fault = {};
    const HRESULT pf = dred->GetPageFaultAllocationOutput(&fault);
    out += fmt::format("page fault output: {:08X}\n", uint32_t(pf));
    if (SUCCEEDED(pf)) {
      out += fmt::format("page fault at {:016X}\n", fault.PageFaultVA);
      const auto list = [&out](const char* what, const D3D12_DRED_ALLOCATION_NODE* node) {
        for (int count = 0; node && count < 16; node = node->pNext, ++count)
          out += fmt::format("{}: {} (type {})\n", what, DredName(node->ObjectNameA, node->ObjectNameW),
                             int(node->AllocationType));
      };
      list("existing", fault.pHeadExistingAllocationNode);
      list("recently freed", fault.pHeadRecentFreedAllocationNode);
    }
  }
  REXLOG_ERROR("PGR4 native DRED: {}", out);
  wchar_t exe[MAX_PATH] = {};
  GetModuleFileNameW(nullptr, exe, MAX_PATH);
  if (std::FILE* f = _wfopen((std::filesystem::path(exe).parent_path() / "dred.txt").c_str(), L"a")) {
    std::fputs(out.c_str(), f);
    std::fclose(f);
  }
}

// Local change (02/12/2026, GitHub issue #38, Tazz: « ajoute la liste des modules au journal »):
// the modules loaded in the process, so that an overlay or injected tool (RTSS, Discord, Steam's
// overlay, ReShade...) shows in a player's run.log. At the device's creation, then at its removal
// the ones loaded since (an overlay injects itself later, at the first presents).
std::string Utf8(const std::wstring& w) {
  if (w.empty()) return {};
  const int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), int(w.size()), nullptr, 0, nullptr, nullptr);
  std::string s(size_t(std::max(n, 0)), '\0');
  if (n > 0) WideCharToMultiByte(CP_UTF8, 0, w.data(), int(w.size()), s.data(), n, nullptr, nullptr);
  return s;
}

// The file's version and company, as Explorer shows them ("" when it has none).
std::string ModuleVersion(const std::wstring& path) {
  DWORD ignored = 0;
  const DWORD size = GetFileVersionInfoSizeW(path.c_str(), &ignored);
  if (!size) return {};
  std::vector<uint8_t> data(size);
  if (!GetFileVersionInfoW(path.c_str(), 0, size, data.data())) return {};
  std::string out;
  VS_FIXEDFILEINFO* fixed = nullptr;
  UINT length = 0;
  if (VerQueryValueW(data.data(), L"\\", reinterpret_cast<void**>(&fixed), &length) && fixed)
    out = fmt::format("{}.{}.{}.{}", HIWORD(fixed->dwFileVersionMS), LOWORD(fixed->dwFileVersionMS),
                      HIWORD(fixed->dwFileVersionLS), LOWORD(fixed->dwFileVersionLS));
  struct Translation {
    WORD language, code_page;
  }* translation = nullptr;
  if (VerQueryValueW(data.data(), L"\\VarFileInfo\\Translation",
                     reinterpret_cast<void**>(&translation), &length) &&
      translation && length >= sizeof(Translation)) {
    wchar_t key[64];
    swprintf(key, std::size(key), L"\\StringFileInfo\\%04x%04x\\CompanyName", translation->language,
             translation->code_page);
    wchar_t* company = nullptr;
    if (VerQueryValueW(data.data(), key, reinterpret_cast<void**>(&company), &length) && company &&
        length > 1)
      out = Utf8(company) + (out.empty() ? "" : ", " + out);
  }
  return out;
}

std::vector<std::wstring> LoadedModules() {
  std::vector<HMODULE> modules(1024);
  DWORD needed = 0;
  if (!EnumProcessModulesEx(GetCurrentProcess(), modules.data(),
                            DWORD(modules.size() * sizeof(HMODULE)), &needed, LIST_MODULES_ALL))
    return {};
  modules.resize(std::min<size_t>(modules.size(), needed / sizeof(HMODULE)));
  std::vector<std::wstring> paths;
  for (HMODULE m : modules) {
    wchar_t path[MAX_PATH * 2] = {};
    if (GetModuleFileNameW(m, path, DWORD(std::size(path)))) paths.emplace_back(path);
  }
  return paths;
}

std::mutex g_modules_mutex;
std::vector<std::wstring> g_modules_at_start;  // lower case

std::wstring Lower(std::wstring s) {
  for (wchar_t& c : s) c = wchar_t(towlower(c));
  return s;
}

// The modules outside the Windows folder one a line, with their company and version; those in it
// (the system's and the display driver's, NVIDIA's overlay among them) by name on one line.
void LogModules(const char* when, const std::vector<std::wstring>& paths) {
  wchar_t windows[MAX_PATH] = {};
  GetWindowsDirectoryW(windows, MAX_PATH);
  const std::wstring windows_dir = Lower(windows) + L"\\";
  std::string system_names;
  size_t system_count = 0;
  for (const std::wstring& path : paths) {
    if (Lower(path).rfind(windows_dir, 0) == 0) {
      system_names += (system_count++ ? ", " : "") + Utf8(std::filesystem::path(path).filename().wstring());
      continue;
    }
    const std::string version = ModuleVersion(path);
    REXLOG_INFO("PGR4 module {}: {}{}", when, Utf8(path), version.empty() ? "" : " (" + version + ")");
  }
  REXLOG_INFO("PGR4 modules {}: {} in all, {} from the Windows folder: {}", when, paths.size(),
              system_count, system_names);
}

void LogModulesAtStart() {
  const std::vector<std::wstring> paths = LoadedModules();
  {
    std::lock_guard<std::mutex> lock(g_modules_mutex);
    g_modules_at_start.clear();
    for (const std::wstring& p : paths) g_modules_at_start.push_back(Lower(p));
  }
  LogModules("at start", paths);
}

void LogModulesSinceStart() {
  std::vector<std::wstring> added;
  {
    std::lock_guard<std::mutex> lock(g_modules_mutex);
    for (const std::wstring& p : LoadedModules())
      if (std::find(g_modules_at_start.begin(), g_modules_at_start.end(), Lower(p)) ==
          g_modules_at_start.end())
        added.push_back(p);
  }
  LogModules("loaded since the start", added);
}
}  // namespace

D3D12Device::~D3D12Device() {
  WaitIdle();
  // Local change: Streamline goes before the swapchain, queue and device it hooked.
  streamline::Shutdown();
  // Local addition (branch xe): XeSS-FG's proxy released (its back buffers too) before its context,
  // then XeLL's (the XeSS-FG guide, "Shutdown": no reference left, XeLL destroyed after).
  if (xess::Active()) {
    for (auto& b : back_buffers_) b.Reset();
    swapchain_.Reset();
  }
  xess::Shutdown();
  if (HWND h = hwnd_.load()) PostMessageW(h, WM_CLOSE, 1, 0);
  if (window_thread_.joinable()) window_thread_.join();
  if (spacing_timer_) CloseHandle(spacing_timer_);
}

LRESULT CALLBACK D3D12Device::WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
  auto* self = reinterpret_cast<D3D12Device*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
  switch (msg) {
    case WM_ERASEBKGND:
      return 1;  // the swapchain covers the client area
    case WM_TIMER:
      if (self && wp == kTitleTimer) {
        wchar_t title[96];
        std::swprintf(title, 96, L"PGR4 native (debug) - frame %llu",
                      (unsigned long long)self->title_frame_.load(std::memory_order_relaxed));
        SetWindowTextW(hwnd, title);
      }
      return 0;
    case WM_CLOSE:
      // The window lives as long as the renderer: the user's close button is ignored, the
      // destructor's WM_CLOSE (wp == 1) destroys it.
      if (wp == 1) DestroyWindow(hwnd);
      return 0;
    case WM_DESTROY:
      PostQuitMessage(0);
      return 0;
    default:
      return DefWindowProcW(hwnd, msg, wp, lp);
  }
}

bool D3D12Device::CreateWindowThread(const wchar_t* title) {
  std::mutex m;
  std::condition_variable cv;
  bool done = false;
  window_thread_ = std::thread([&, title] {
    HINSTANCE inst = GetModuleHandleW(nullptr);
    WNDCLASSEXW wc = {sizeof(wc)};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = inst;
    wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));  // IDC_ARROW (no UNICODE here)
    wc.lpszClassName = kClassName;
    RegisterClassExW(&wc);
    RECT r = {0, 0, LONG(width_), LONG(height_)};
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    // The debug window is owned by a hidden window, so it never becomes the process's "main
    // window" (.NET MainWindowHandle: unowned and visible), which input scripts focus and send
    // keys to. It never activates
    // either: a window manager that focuses the newest window (gamescope) would otherwise hand
    // it the game's keyboard input (Wine activates a window on WM_TAKE_FOCUS unless it is
    // WS_EX_NOACTIVATE).
    HWND owner =
        CreateWindowExW(0, kClassName, L"", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, inst, nullptr);
    HWND hwnd = CreateWindowExW(WS_EX_APPWINDOW | WS_EX_NOACTIVATE, kClassName, title,
                                WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, r.right - r.left,
                                r.bottom - r.top, owner, nullptr, inst, nullptr);
    if (hwnd) {
      SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
      ShowWindow(hwnd, SW_SHOWNOACTIVATE);
      SetTimer(hwnd, kTitleTimer, 500, nullptr);
    }
    {
      // Notified under the lock: once it sees done, the waiter returns and destroys cv.
      std::lock_guard lock(m);
      hwnd_.store(hwnd);
      done = true;
      cv.notify_one();
    }
    if (!hwnd) return;
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
      TranslateMessage(&msg);
      DispatchMessageW(&msg);
    }
    hwnd_.store(nullptr);
  });
  std::unique_lock lock(m);
  cv.wait(lock, [&] { return done; });
  if (!hwnd_.load()) {
    REXLOG_ERROR("PGR4 native: CreateWindowExW failed ({})", GetLastError());
    return false;
  }
  return true;
}

bool D3D12Device::Initialize(uint32_t width, uint32_t height, const wchar_t* title,
                             HWND game_window) {
  width_ = width;
  height_ = height;
  game_window_ = game_window;
  // Local change (pgr4 project), debug: D3D12's debug layer (pgr4_native_d3d12_debug), its
  // messages logged (InfoQueue callback, after the device): wrong resource states, barriers.
  if (REXCVAR_GET(pgr4_native_d3d12_debug)) {
    ComPtr<ID3D12Debug> debug;
    if (SUCCEEDED(D3D12GetDebugInterface(IID_PPV_ARGS(&debug)))) {
      debug->EnableDebugLayer();
      REXLOG_INFO("PGR4 native: D3D12 debug layer on");
    } else {
      REXLOG_ERROR("PGR4 native: D3D12 debug layer unavailable (Graphics Tools not installed?)");
    }
  }
  // Local change (pgr4 project), debug: PIX's capturer first (pgr4_native_pix).
  if (REXCVAR_GET(pgr4_native_pix) && !GetModuleHandleW(L"WinPixGpuCapturer.dll")) {
    wchar_t pf[MAX_PATH] = {};
    if (GetEnvironmentVariableW(L"ProgramFiles", pf, MAX_PATH)) {
      std::filesystem::path newest;
      std::error_code ec;
      for (const auto& e :
           std::filesystem::directory_iterator(std::filesystem::path(pf) / L"Microsoft PIX", ec))
        if (std::filesystem::exists(e.path() / L"WinPixGpuCapturer.dll") && e.path() > newest)
          newest = e.path();
      if (!newest.empty() && LoadLibraryW((newest / L"WinPixGpuCapturer.dll").c_str()))
        REXLOG_INFO("PGR4 native: PIX GPU capturer loaded from {}", newest.string());
      else
        REXLOG_ERROR("PGR4 native: PIX GPU capturer not found or not loaded");
    }
  }
  // Local change (02/12/2026, DRED's report of 10:19: the device state read, the breadcrumbs
  // and the page fault refused with 887A0004): DRED set before Streamline's start (it loads its
  // interposer over D3D12 first), not between it and the device. Checked at the next removal.
  if (REXCVAR_GET(pgr4_native_dred)) {
    // Local change (02/12/2026, GitHub issue #38): each call's result logged, and DRED 1.2's
    // breadcrumb contexts (the markers' text) asked for too.
    ComPtr<ID3D12DeviceRemovedExtendedDataSettings> settings;
    const HRESULT hr = D3D12GetDebugInterface(IID_PPV_ARGS(&settings));
    if (SUCCEEDED(hr)) {
      settings->SetAutoBreadcrumbsEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
      settings->SetPageFaultEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
      ComPtr<ID3D12DeviceRemovedExtendedDataSettings1> settings1;
      const HRESULT hr1 = settings.As(&settings1);
      if (SUCCEEDED(hr1)) settings1->SetBreadcrumbContextEnablement(D3D12_DRED_ENABLEMENT_FORCED_ON);
      REXLOG_INFO("PGR4 native: DRED on (breadcrumbs, page faults; breadcrumb contexts {})",
                  SUCCEEDED(hr1) ? "on" : fmt::format("not available, {:08X}", uint32_t(hr1)));
    } else {
      REXLOG_ERROR("PGR4 native: DRED not available: D3D12GetDebugInterface {:08X}",
                   uint32_t(hr));
    }
  }
  // Local change (pgr4 project): Streamline before any of the device's DXGI/D3D12 objects.
  // Always tried (31/10/2026): loaded only with --pgr4_native_dlss, a start with FSR or MSAA
  // chosen left DLSS out of the Graphics page until it was set by hand. A GPU without DLSS drops
  // it at SetDevice.
  // (Branch xe, 11/12/2026: also with XeSS-FG chosen. Its proxy swapchain is made on the native
  // factory and queue, Streamline's frame generation and Reflex suspended while it is the window's:
  // CreateSwapchain. Before, Streamline was not loaded then, and DLSS gone until a restart.)
  streamline::Init();
  if (Failed(CreateDXGIFactory2(0, IID_PPV_ARGS(factory_.ReleaseAndGetAddressOf())),
             "CreateDXGIFactory2"))
    return false;
  ComPtr<IDXGIAdapter1> adapter;
  if (Failed(factory_->EnumAdapterByGpuPreference(0, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE,
                                                  IID_PPV_ARGS(adapter.GetAddressOf())),
             "EnumAdapterByGpuPreference"))
    return false;
  if (Failed(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0,
                               IID_PPV_ARGS(device_.ReleaseAndGetAddressOf())),
             "D3D12CreateDevice"))
    return false;
  // A removed device signals every fence to the maximum: the report, whichever thread is stopped by it.
  // Local change (02/12/2026): with it the modules loaded in the process, at the start and those
  // loaded since at the removal (overlays). pgr4_native_dred only, off by default: nothing more in
  // a release's log or threads otherwise.
  if (REXCVAR_GET(pgr4_native_dred)) {
    LogModulesAtStart();
    ComPtr<ID3D12Fence> removed;
    HANDLE event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (event && SUCCEEDED(device_->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&removed))) &&
        SUCCEEDED(removed->SetEventOnCompletion(UINT64_MAX, event))) {
      std::thread([device = device_, removed, event] {
        SetThreadDescription(GetCurrentThread(), L"PGR4 native DRED");
        WaitForSingleObject(event, INFINITE);
        if (FAILED(device->GetDeviceRemovedReason())) {
          ReportRemoved(device.Get());
          LogModulesSinceStart();
        }
      }).detach();
    }
  }
  // Local change (pgr4 project), debug: the debug layer's messages into the log, the first 400
  // of each ID (pgr4_native_d3d12_debug).
  if (REXCVAR_GET(pgr4_native_d3d12_debug)) {
    ComPtr<ID3D12InfoQueue1> info;
    if (SUCCEEDED(device_.As(&info))) {
      DWORD cookie = 0;
      info->RegisterMessageCallback(
          [](D3D12_MESSAGE_CATEGORY, D3D12_MESSAGE_SEVERITY severity, D3D12_MESSAGE_ID id,
             LPCSTR description, void*) {
            if (severity > D3D12_MESSAGE_SEVERITY_WARNING) return;
            static std::mutex m;
            static std::unordered_map<int, int> seen;
            std::lock_guard<std::mutex> lock(m);
            if (++seen[int(id)] > 400) return;
            REXLOG_WARN("PGR4 native D3D12 debug [{} #{}]: {}", int(id), seen[int(id)],
                        description);
          },
          D3D12_MESSAGE_CALLBACK_FLAG_NONE, nullptr, &cookie);
      REXLOG_INFO("PGR4 native: D3D12 debug messages logged");
    } else {
      REXLOG_WARN("PGR4 native: no ID3D12InfoQueue1 (debug messages not logged)");
    }
  }
  // Streamline's present queue and swapchain come from proxies of the device and the factory;
  // every other call stays on the native interfaces (manual hooking).
  ID3D12Device* queue_device = device_.Get();
  // Local addition (branch xe): XeLL's context on the new device, before any GPU work (its
  // xellSetSleepMode wants the GPU idle), and the proxy's pipelines built while the game loads, when
  // XeSS-FG is asked at the start; else at its first proxy (CreateSwapchain).
  if (xess::FgRequested()) xess::Init(device_.Get());
  if (streamline::Active() && streamline::SetDevice(device_.Get())) {
    void* d = device_.Get();
    void* f = factory_.Get();
    if (streamline::Upgrade(&d) && streamline::Upgrade(&f)) {
      queue_device = static_cast<ID3D12Device*>(d);
      sl_factory_ = static_cast<IDXGIFactory6*>(f);
    } else {
      streamline::Shutdown();
    }
  }
  DXGI_ADAPTER_DESC1 ad = {};
  adapter->GetDesc1(&ad);
  char name[128] = {};
  WideCharToMultiByte(CP_UTF8, 0, ad.Description, -1, name, sizeof(name) - 1, nullptr, nullptr);
  g_gpu_vendor = ad.VendorId;
  // Local addition (13/12/2026, branch xe): XeSS-FG's maximum for the menu's row (Intel GPUs only).
  xess::QueryMaxGeneratedFrames(device_.Get(), ad.VendorId);

  // The Xenos plugin's priority (d3d12_provider.cpp): its queue still submits at every guest
  // swap, and vkd3d-proton submits a queue's lists one at a time, each after the last finished,
  // while a queue of higher priority is active (staggered submissions, command.c).
  constexpr D3D12_COMMAND_QUEUE_PRIORITY kPriorities[] = {
      D3D12_COMMAND_QUEUE_PRIORITY_NORMAL, D3D12_COMMAND_QUEUE_PRIORITY_HIGH,
      D3D12_COMMAND_QUEUE_PRIORITY_GLOBAL_REALTIME};
  D3D12_COMMAND_QUEUE_DESC qd = {};
  qd.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
  qd.Priority = kPriorities[std::clamp(REXCVAR_GET(d3d12_queue_priority), 0, 2)];
  HRESULT hr = queue_device->CreateCommandQueue(&qd, IID_PPV_ARGS(queue_.GetAddressOf()));
  // Realtime needs a privilege; the plugin falls back to high without it.
  if (FAILED(hr) && qd.Priority == D3D12_COMMAND_QUEUE_PRIORITY_GLOBAL_REALTIME) {
    qd.Priority = D3D12_COMMAND_QUEUE_PRIORITY_HIGH;
    hr = queue_device->CreateCommandQueue(&qd, IID_PPV_ARGS(queue_.GetAddressOf()));
  }
  if (Failed(hr, "CreateCommandQueue")) return false;
  queue_->SetName(L"pgr4 native queue");
  if (Failed(device_->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(fence_.GetAddressOf())),
             "CreateFence") ||
      Failed(
          device_->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(idle_fence_.GetAddressOf())),
          "CreateFence(idle)"))
    return false;
  fence_event_ = CreateAutoResetEvent();
  idle_event_ = CreateAutoResetEvent();
  if (!fence_event_ || !idle_event_) {
    REXLOG_ERROR("PGR4 native: CreateEvent failed: error {}", GetLastError());
    return false;
  }
  for (auto& a : allocators_)
    if (Failed(device_->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,
                                               IID_PPV_ARGS(a.GetAddressOf())),
               "CreateCommandAllocator"))
      return false;
  if (Failed(device_->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, allocators_[0].Get(),
                                        nullptr, IID_PPV_ARGS(list_.GetAddressOf())),
             "CreateCommandList"))
    return false;
  list_->SetName(L"pgr4 native frame");
  if (!CreateBusyTimer()) return false;
  StampBusy();
  UpdateRecording();  // local change

  BOOL tearing = FALSE;
  factory_->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING, &tearing, sizeof(tearing));
  tearing_ = tearing != FALSE;
  swapchain_flags_ = (tearing_ ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0) |
                     (latency_waitable_ ? DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT : 0);
  base_swapchain_flags_ = swapchain_flags_;
  D3D12_DESCRIPTOR_HEAP_DESC hd = {};
  hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
  hd.NumDescriptors = kMaxBackBuffers;  // (branch xe: XeSS-FG's swapchain may have more)
  if (Failed(device_->CreateDescriptorHeap(&hd, IID_PPV_ARGS(rtv_heap_.GetAddressOf())),
             "CreateDescriptorHeap(RTV)"))
    return false;
  rtv_stride_ = device_->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
  if (!game_window_ && !(CreateWindowThread(title) && CreateSwapchain(hwnd_.load()))) return false;
  REXLOG_INFO("PGR4 native: D3D12 on {} (feature level 11_0+), presenting into the {}, tearing {}",
              name, game_window_ ? "game window" : "debug window", tearing_ ? "on" : "off");
  return true;
}

bool D3D12Device::AttachSwapchain() {
  RECT r = {};
  GetClientRect(game_window_, &r);
  width_ = uint32_t((std::max)(LONG(64), r.right - r.left));
  height_ = uint32_t((std::max)(LONG(64), r.bottom - r.top));
  if (!CreateSwapchain(game_window_)) return false;
  REXLOG_INFO("PGR4 native: swapchain {}x{} in the game window", width_, height_);
  return true;
}

void D3D12Device::DetachSwapchain() {
  WaitIdle();
  for (auto& b : back_buffers_) b.Reset();
  swapchain_.Reset();
  // Local addition (branch xe): XeSS-FG's context with its proxy (no reference left to it); the next
  // swapchain gets a new one. XeLL's stays.
  xess::DestroySwapchain();
  REXLOG_INFO("PGR4 native: swapchain released");
}

// Local change (pgr4 project): is the display the window is on in HDR mode (its output's color
// space, as SetUpColorSpace reads it)? Unknown: no.
static bool DisplayInHdrMode(IDXGIFactory6* factory, HWND hwnd) {
  const HMONITOR monitor = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
  ComPtr<IDXGIAdapter1> adapter;
  for (UINT a = 0; SUCCEEDED(factory->EnumAdapters1(a, adapter.ReleaseAndGetAddressOf())); ++a) {
    ComPtr<IDXGIOutput> output;
    for (UINT o = 0; SUCCEEDED(adapter->EnumOutputs(o, output.ReleaseAndGetAddressOf())); ++o) {
      ComPtr<IDXGIOutput6> output6;
      DXGI_OUTPUT_DESC1 od = {};
      if (SUCCEEDED(output.As(&output6)) && SUCCEEDED(output6->GetDesc1(&od)) &&
          od.Monitor == monitor)
        return od.ColorSpace == DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020;
    }
  }
  return false;
}

bool D3D12Device::CreateSwapchain(HWND hwnd) {
  DXGI_SWAP_CHAIN_DESC1 sd = {};
  sd.Width = width_;
  sd.Height = height_;
  // Local change (pgr4 project): the format it will keep from its creation. A swapchain created in
  // HDR10's format and resized to SDR's on an SDR display: no resize when none is needed.
  sd.Format = REXCVAR_GET(pgr4_native_hdr) && DisplayInHdrMode(factory_.Get(), hwnd)
                  ? kHdrBackBufferFormat
                  : kBackBufferFormat;
  sd.SampleDesc.Count = 1;
  sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
  sd.Scaling = DXGI_SCALING_STRETCH;
  sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
  sd.AlphaMode = DXGI_ALPHA_MODE_IGNORE;
  // Local change (11/12/2026, branch xe): XeSS-FG's proxy when chosen (set_xess_fg), XeLL made first
  // if not yet (xellSetSleepMode wants the GPU idle: waited for). Its swapchain on the native factory
  // and queue: "XeSS-FG does not support sharing of the swap chain with any other libraries" (the
  // XeSS-FG guide), and "When using 3rd party libs use native interfaces NOT the SL proxies"
  // (Streamline's manual hooking guide); Streamline's frame generation and Reflex suspended while it
  // is the window's (streamline::Suspend), resumed with Streamline's swapchain.
  bool xess_fg = xess_fg_ && (xess::FgReady() || (WaitIdle(), xess::Init(device_.Get())));
  ID3D12CommandQueue* const native_queue =
      static_cast<ID3D12CommandQueue*>(streamline::NativeInterface(queue_.Get()));
  ComPtr<IDXGISwapChain1> sc1;
  // Local addition (12/12/2026, branch xe): XeSS-FG's as Intel's sample makes it
  // (pgr4_native_xess_fg_sample_swapchain); the others as before. Kept for its ResizeBuffers.
  const bool sample = REXCVAR_GET(pgr4_native_xess_fg_sample_swapchain);
  const auto make = [&](bool for_xess) {
    const bool as_sample = for_xess && sample;
    back_buffer_count_ = as_sample ? kXessFgBackBuffers : kBackBuffers;
    swapchain_flags_ = as_sample
                           ? base_swapchain_flags_ & ~UINT(DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT)
                           : base_swapchain_flags_;
    sd.BufferCount = back_buffer_count_;
    sd.Flags = swapchain_flags_;
    IDXGIFactory6* const swapchain_factory =
        sl_factory_ && !for_xess ? sl_factory_ : factory_.Get();
    return !Failed(swapchain_factory->CreateSwapChainForHwnd(for_xess ? native_queue : queue_.Get(),
                                                             hwnd, &sd, nullptr, nullptr,
                                                             sc1.ReleaseAndGetAddressOf()),
                   for_xess ? "CreateSwapChainForHwnd(XeSS-FG)" : "CreateSwapChainForHwnd");
  };
  streamline::Suspend(xess_fg);
  // Local addition (12/12/2026, branch xe): DLSS-G unloaded before XeSS-FG's swapchain, loaded again
  // before Streamline's (DLSS-G's guide, section 18; pgr4_native_xess_fg_unload_dlss_g).
  // (12/12/2026: and for any swapchain, DLSS-G loaded only when chosen: FrameGenerationShouldLoad.)
  streamline::LoadFrameGeneration(streamline::FrameGenerationShouldLoad(xess_fg),
                                  [this] { WaitIdle(); });
  if (!make(xess_fg)) return false;
  // Fullscreen is the window's own (SDL's in the game window).
  factory_->MakeWindowAssociation(hwnd, DXGI_MWA_NO_ALT_ENTER);
  // Local addition (11/12/2026, branch xe): XeSS-FG's proxy in its place (xess.h), made from it (the
  // guide's xefgSwapChainD3D12InitFromSwapChain: its only reference handed over, released by
  // XeSS-FG, the window's native swapchain made again by it). On failure a plain one again.
  // (11/12/2026: on the native queue; on failure Streamline's swapchain again when it is up.)
  if (xess_fg) {
    IDXGISwapChain3* proxy = nullptr;
    if (xess::WrapSwapchain(device_.Get(), native_queue, sc1.Detach(), &proxy)) {
      swapchain_.Attach(proxy);
      const bool waitable = (swapchain_flags_ & DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT) != 0;
      xess::NoteSwapchain(back_buffer_count_, waitable);
      REXLOG_INFO("PGR4 native XeSS-FG: its swapchain {} back buffers, frame latency waitable {} "
                  "({}; Intel's sample: 4, none)",
                  back_buffer_count_, waitable ? "on" : "none",
                  sample ? "as Intel's sample" : "as the other swapchains");
    } else {
      xess_fg = false;
      streamline::Suspend(false);
      streamline::LoadFrameGeneration(streamline::FrameGenerationShouldLoad(false),
                                      [this] { WaitIdle(); });
      if (!make(false)) return false;
    }
  }
  if ((!swapchain_ && Failed(sc1.As(&swapchain_), "IDXGISwapChain3")) || !SetUpColorSpace())
    return false;
  return GetBackBuffers();
}

bool D3D12Device::SetUpColorSpace() {
  constexpr DXGI_COLOR_SPACE_TYPE kHdr10 = DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020;
  const bool wanted = REXCVAR_GET(pgr4_native_hdr);
  ComPtr<IDXGIOutput> output;
  ComPtr<IDXGIOutput6> output6;
  DXGI_OUTPUT_DESC1 od = {};
  const bool described = SUCCEEDED(swapchain_->GetContainingOutput(&output)) &&
                         SUCCEEDED(output.As(&output6)) && SUCCEEDED(output6->GetDesc1(&od));
  // HDR10 only while the display is in HDR mode, which its output's color space tells (as in
  // Microsoft's D3D12HDR sample). Windows offers HDR10 to any 10-bit swapchain and shows it on
  // an SDR display clipped at SDR white. DXVK reports HDR10 there with DXVK_HDR=1, and its
  // swapchain offers it only for a surface that takes it, as gamescope's in HDR mode.
  UINT support = 0;
  hdr_ = wanted && described && od.ColorSpace == kHdr10 &&
         SUCCEEDED(swapchain_->CheckColorSpaceSupport(kHdr10, &support)) &&
         (support & DXGI_SWAP_CHAIN_COLOR_SPACE_SUPPORT_FLAG_PRESENT) &&
         !Failed(swapchain_->SetColorSpace1(kHdr10), "SetColorSpace1(HDR10)");
  if (!hdr_) {
    REXLOG_INFO("PGR4 native: SDR output{}", wanted ? " (the display is not in HDR mode)" : "");
    DXGI_SWAP_CHAIN_DESC1 current = {};
    if (FAILED(swapchain_->GetDesc1(&current)) || current.Format == kBackBufferFormat) return true;
    return !wanted || !Failed(swapchain_->ResizeBuffers(back_buffer_count_, width_, height_,
                                                        kBackBufferFormat, swapchain_flags_),
                              "ResizeBuffers(SDR)");
  }
  const float display_peak = od.MaxLuminance;
  const int32_t peak = REXCVAR_GET(pgr4_native_hdr_peak_nits);
  hdr_peak_nits_ = peak > 0 ? float(peak) : display_peak > 0.0f ? display_peak : 1000.0f;
  // The image is fitted to the peak already, so the display has nothing left to tone map.
  // Primaries: the game's, BT.709 with a D65 white, in units of 0.00002.
  DXGI_HDR_METADATA_HDR10 md = {};
  md.RedPrimary[0] = 32000, md.RedPrimary[1] = 16500;
  md.GreenPrimary[0] = 15000, md.GreenPrimary[1] = 30000;
  md.BluePrimary[0] = 7500, md.BluePrimary[1] = 3000;
  md.WhitePoint[0] = 15635, md.WhitePoint[1] = 16450;
  md.MaxMasteringLuminance = UINT(hdr_peak_nits_);
  md.MaxContentLightLevel = UINT16(std::min(hdr_peak_nits_, 65535.0f));
  ComPtr<IDXGISwapChain4> sc4;
  if (SUCCEEDED(swapchain_.As(&sc4)))
    Failed(sc4->SetHDRMetaData(DXGI_HDR_METADATA_TYPE_HDR10, sizeof(md), &md), "SetHDRMetaData");
  REXLOG_INFO("PGR4 native: HDR10 output, peak {:.0f} nits (the display reports {:.0f})",
              hdr_peak_nits_, display_peak);
  return true;
}

HANDLE D3D12Device::TakeFrameLatencyWaitable(uint32_t max_latency) {
  // (branch xe: none on XeSS-FG's swapchain made as Intel's sample, its flag left out)
  if (!(swapchain_flags_ & DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT)) return nullptr;
  // The count must hold every release the waiter has not taken yet (DXGI bounds it by this).
  if (Failed(swapchain_->SetMaximumFrameLatency(max_latency), "SetMaximumFrameLatency"))
    return nullptr;
  return swapchain_->GetFrameLatencyWaitableObject();
}

bool D3D12Device::GetBackBuffers() {
  for (uint32_t i = 0; i < back_buffer_count_; ++i) {
    if (Failed(swapchain_->GetBuffer(i, IID_PPV_ARGS(back_buffers_[i].ReleaseAndGetAddressOf())),
               "GetBuffer"))
      return false;
    D3D12_CPU_DESCRIPTOR_HANDLE h = rtv_heap_->GetCPUDescriptorHandleForHeapStart();
    h.ptr += size_t(i) * rtv_stride_;
    device_->CreateRenderTargetView(back_buffers_[i].Get(), nullptr, h);
  }
  back_index_ = swapchain_->GetCurrentBackBufferIndex();
  return true;
}

// The game window's client size changed (window resize, fullscreen toggle): the swapchain
// buffers follow; a minimized window (0x0) is skipped.
bool D3D12Device::FollowWindowSize() {
  if (!game_window_ || !swapchain_) return true;
  RECT r = {};
  if (!GetClientRect(game_window_, &r)) return true;
  const uint32_t w = uint32_t(r.right - r.left), h = uint32_t(r.bottom - r.top);
  if (w < 64 || h < 64 || (w == width_ && h == height_)) return true;
  WaitIdle();
  for (auto& b : back_buffers_) b.Reset();
  if (Failed(swapchain_->ResizeBuffers(back_buffer_count_, w, h,
                                       hdr_ ? kHdrBackBufferFormat : kBackBufferFormat,
                                       swapchain_flags_),
             "ResizeBuffers"))
    return false;
  REXLOG_INFO("PGR4 native: game window client {}x{} -> {}x{}", width_, height_, w, h);
  width_ = w;
  height_ = h;
  return GetBackBuffers();
}

D3D12_CPU_DESCRIPTOR_HANDLE D3D12Device::back_buffer_rtv() const {
  if (frame_image_) return frame_image_rtv_;
  D3D12_CPU_DESCRIPTOR_HANDLE h = rtv_heap_->GetCPUDescriptorHandleForHeapStart();
  h.ptr += size_t(back_index_) * rtv_stride_;
  return h;
}

void D3D12Device::WaitFence(uint64_t value) {
  if (fence_->GetCompletedValue() >= value) return;
  fence_->SetEventOnCompletion(value, fence_event_.get());
  HangMark hang_mark(HangWhat::kGpuFence, value);  // local change: the freeze probe
  WaitForSingleObject(fence_event_.get(), INFINITE);
}

void D3D12Device::WaitIdle() {
  // A fence of its own: the frame fence's next value belongs to the frame still being recorded,
  // whose resources would count as done before it is submitted.
  if (!queue_ || !idle_fence_ || !idle_event_) return;
  // Local change: what the draw path recorded is in the list, so nothing names a resource the
  // caller frees after this.
  if (recorder_) recorder_->Drain();
  const uint64_t v = ++idle_fence_value_;
  if (FAILED(queue_->Signal(idle_fence_.Get(), v)) || idle_fence_->GetCompletedValue() >= v) return;
  idle_fence_->SetEventOnCompletion(v, idle_event_.get());
  HangMark hang_mark(HangWhat::kGpuIdle, v);  // local change: the freeze probe
  WaitForSingleObject(idle_event_.get(), INFINITE);
}

bool D3D12Device::EnableGpuTimer() {
  if (recorder_) recorder_->Drain();  // local change: its first stamp after the recorded draws
  auto timer = std::make_unique<GpuTimer>();
  if (!timer->Initialize(device_.Get(), queue_.Get(), kFramesInFlight)) return false;
  timer->BeginFrame(list_.Get(), slot_);
  gpu_timer_ = std::move(timer);
  return true;
}

bool D3D12Device::CreateBusyTimer() {
  UINT64 frequency = 0;
  if (Failed(queue_->GetTimestampFrequency(&frequency), "GetTimestampFrequency") || !frequency)
    return false;
  busy_ns_per_tick_ = 1e9 / double(frequency);
  D3D12_QUERY_HEAP_DESC qd = {};
  qd.Type = D3D12_QUERY_HEAP_TYPE_TIMESTAMP;
  qd.Count = kFramesInFlight * kBusySpans * 2;
  return !Failed(device_->CreateQueryHeap(&qd, IID_PPV_ARGS(busy_heap_.GetAddressOf())),
                 "CreateQueryHeap(busy)") &&
         CreateBuffer(device_.Get(), D3D12_HEAP_TYPE_READBACK, uint64_t(qd.Count) * 8,
                      D3D12_RESOURCE_STATE_COPY_DEST, "busy timestamp readback", &busy_readback_);
}

void D3D12Device::StampBusy() {
  list_->EndQuery(busy_heap_.Get(), D3D12_QUERY_TYPE_TIMESTAMP,
                  slot_ * kBusySpans * 2 + busy_stamps_[slot_]++);
}

void D3D12Device::ReadBusy() {
  const uint32_t n = std::exchange(busy_stamps_[slot_], 0);
  if (n < 2) return;
  const size_t first = size_t(slot_) * kBusySpans * 2;
  const D3D12_RANGE range = {first * 8, (first + n) * 8};
  void* data = nullptr;
  if (FAILED(busy_readback_->Map(0, &range, &data))) return;
  const uint64_t* ts = static_cast<const uint64_t*>(data) + first;
  uint64_t ticks = 0;
  for (uint32_t i = 0; i + 1 < n; i += 2) ticks += ts[i + 1] > ts[i] ? ts[i + 1] - ts[i] : 0;
  const D3D12_RANGE none = {};
  busy_readback_->Unmap(0, &none);
  gpu_busy_ns_ = uint64_t(double(ticks) * busy_ns_per_tick_);
}

bool D3D12Device::OpenList() {
  const uint64_t t0 = NowNs();
  WaitFence(slot_fence_[slot_]);
  end_frame_times_.fence_ns = NowNs() - t0;
  ReadBusy();
  if (Failed(allocators_[slot_]->Reset(), "CommandAllocator::Reset") ||
      Failed(list_->Reset(allocators_[slot_].Get(), nullptr), "CommandList::Reset"))
    return false;
  StampBusy();
  if (gpu_timer_) gpu_timer_->BeginFrame(list_.Get(), slot_);
  UpdateRecording();  // local change
  return true;
}

void D3D12Device::UpdateRecording() {
  const bool want = REXCVAR_GET(pgr4_native_record_list);
  if (want && !recorder_) {
    auto recorder = std::make_unique<CommandRecorder>();
    if (recorder->Start(list_.Get())) recorder_ = std::move(recorder);
  }
  const bool on = want && recorder_;
  if (recorder_)
    recorder_->SetTuning(uint32_t(std::max(REXCVAR_GET(pgr4_native_record_publish_bytes), 0)),
                         uint32_t(std::max(REXCVAR_GET(pgr4_native_record_worker_spin_us), 0)) * 1000u);
  submit_on_replay_ = on && REXCVAR_GET(pgr4_native_record_submit);
  if (on != recording_)
    REXLOG_INFO("PGR4 native: command recording {}",
                on ? "on (the draws' D3D12 calls made from the replay thread)" : "off");
  recording_ = on;
}

bool D3D12Device::CloseAndExecute(std::span<ID3D12CommandList* const> first) {
  if (Failed(list_->Close(), "CommandList::Close")) return false;
  submit_lists_.assign(first.begin(), first.end());
  submit_lists_.push_back(list_.Get());
  // The constant uploads are streaming stores, which are weakly ordered: make them visible
  // before the GPU can read them.
  simde_mm_sfence();
  queue_->ExecuteCommandLists(UINT(submit_lists_.size()), submit_lists_.data());
  return true;
}

bool D3D12Device::Submit(std::span<ID3D12CommandList* const> first) {
  // Local change (pgr4_native_record_submit): by the replay thread, after what was recorded before.
  if (submit_on_replay_ && recording_ && !gpu_timer_) {
    // The constant uploads are streaming stores, weakly ordered: visible before the GPU reads them.
    simde_mm_sfence();
    // The texture upload lists now, alone: they run ahead of the frame (TextureCache::
    // CloseUploadLists), and their threads may reopen them before the replay would reach them.
    if (!first.empty()) queue_->ExecuteCommandLists(UINT(first.size()), first.data());
    const bool timed = busy_stamps_[slot_] + 3 <= kBusySpans * 2;
    if (timed)
      recorder_->EndQuery(busy_heap_.Get(), D3D12_QUERY_TYPE_TIMESTAMP,
                          slot_ * kBusySpans * 2 + busy_stamps_[slot_]++);
    recorder_->SubmitList(queue_.Get(), allocators_[slot_].Get());
    if (timed)
      recorder_->EndQuery(busy_heap_.Get(), D3D12_QUERY_TYPE_TIMESTAMP,
                          slot_ * kBusySpans * 2 + busy_stamps_[slot_]++);
    return !recorder_->failed();
  }
  if (recorder_) recorder_->Drain();  // local change: the draws recorded so far go too
  if (gpu_timer_) gpu_timer_->Pass(list_.Get(), GpuTimer::KeySubmit());
  // Room for this submission's end, the next one's start and the frame's end.
  const bool timed = busy_stamps_[slot_] + 3 <= kBusySpans * 2;
  if (timed) StampBusy();
  // A list may be reset while its submission runs; the allocator only once the frame's fence
  // completed (OpenList).
  if (!CloseAndExecute(first) ||
      Failed(list_->Reset(allocators_[slot_].Get(), nullptr), "CommandList::Reset"))
    return false;
  if (timed) StampBusy();
  return true;
}

void D3D12Device::CopyToBackBuffer(ID3D12Resource* image) {
  D3D12_RESOURCE_BARRIER bs[2] = {
      TransitionBarrier(image, D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_COPY_SOURCE),
      TransitionBarrier(back_buffers_[back_index_].Get(), D3D12_RESOURCE_STATE_PRESENT,
                        D3D12_RESOURCE_STATE_COPY_DEST)};
  list_->ResourceBarrier(2, bs);
  list_->CopyResource(back_buffers_[back_index_].Get(), image);
  for (D3D12_RESOURCE_BARRIER& b : bs) std::swap(b.Transition.StateBefore, b.Transition.StateAfter);
  list_->ResourceBarrier(2, bs);
}

bool D3D12Device::Present() {
  // Local change (29/12/2026): the launcher's test of the PC draws its frames and presents none: a limit of the
  // driver's (Tazz's NVIDIA one: 162 a second) or the screen's would be measured instead of the PC.
  if (Pgr4PcTest()) return true;
  // Local change: Reflex/PCL present markers around it (DLSS-G presents its frames from here).
  streamline::Marker(sl::PCLMarker::ePresentStart);
  // Local addition (branch xe): XeLL's markers and XeSS-FG's present id and state around it, as the
  // XeSS-FG guide's frame (PRESENT_START, xefgSwapChainSetPresentId, Present, PRESENT_END).
  xess::AddMarker(xess::Marker::kPresentStart);
  xess::BeforePresent();
  const HRESULT hr = vsync_ ? swapchain_->Present(present_interval_, 0)
                            : swapchain_->Present(0, tearing_ ? DXGI_PRESENT_ALLOW_TEARING : 0);
  xess::AddMarker(xess::Marker::kPresentEnd);
  if (SUCCEEDED(hr)) xess::AfterPresent();
  streamline::Marker(sl::PCLMarker::ePresentEnd);
  if (!Failed(hr, "Present")) return true;
  if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET)
    Failed(device_->GetDeviceRemovedReason(), "device removed, reason");
  return false;
}

bool D3D12Device::EndFrame(bool present, std::span<ID3D12CommandList* const> first) {
  if (recorder_) {
    recorder_->Drain();  // local change: the frame's recorded draws (and submissions)
    if (recorder_->failed()) {
      REXLOG_ERROR("PGR4 native: a submission by the command recorder's replay thread failed");
      return false;
    }
  }
  const uint64_t t0 = NowNs();
  streamline::Marker(sl::PCLMarker::eRenderSubmitStart);  // local change
  xess::AddMarker(xess::Marker::kRenderSubmitStart);      // local addition (branch xe)
  const bool shown = swapchain_ && present;
  ID3D12Resource* const image = std::exchange(frame_image_, nullptr);
  ID3D12Resource* const generated = std::exchange(generated_frame_, nullptr);
  // The generated frame goes first; the frame's image then into the back buffer after it.
  if (shown && image) CopyToBackBuffer(generated ? generated : image);
  if (gpu_timer_) gpu_timer_->EndFrame(list_.Get());
  StampBusy();
  list_->ResolveQueryData(busy_heap_.Get(), D3D12_QUERY_TYPE_TIMESTAMP, slot_ * kBusySpans * 2,
                          busy_stamps_[slot_], busy_readback_.Get(),
                          uint64_t(slot_) * kBusySpans * 2 * 8);
  if (!CloseAndExecute(first)) return false;
  streamline::Marker(sl::PCLMarker::eRenderSubmitEnd);  // local change
  xess::AddMarker(xess::Marker::kRenderSubmitEnd);      // local addition (branch xe)
  const uint64_t t1 = NowNs();
  bool ok = !shown || Present();
  if (ok && shown && generated) {
    const uint64_t generated_ns = NowNs();
    back_index_ = swapchain_->GetCurrentBackBufferIndex();
    ok = !Failed(list_->Reset(allocators_[slot_].Get(), nullptr), "CommandList::Reset");
    if (ok) CopyToBackBuffer(image);
    ok = ok && CloseAndExecute({});
    // The frame's image half the limit's interval after the generated one (set_generated_spacing).
    // The render thread waits there, so the next frame begins only after it: with the whole half interval,
    // a frame took its recording plus that half, over the limit's interval (120 fell to 90 with 13 ms of
    // recording). What the interval leaves after the time since the last frame's image, at most the half.
    uint64_t spacing = generated_spacing_ns_;
    if (spacing && last_image_present_ns_) {
      const uint64_t since = generated_ns - last_image_present_ns_;
      spacing = since < 2 * spacing ? std::min(spacing, 2 * spacing - since) : 0;
    }
    if (ok && spacing) {
      if (!spacing_timer_)
        spacing_timer_ = CreateWaitableTimerExW(nullptr, nullptr,
                                                CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
                                                TIMER_ALL_ACCESS);
      const uint64_t now = NowNs();
      if (spacing_timer_ && generated_ns + spacing > now) {
        LARGE_INTEGER due;
        due.QuadPart = -int64_t((generated_ns + spacing - now + 99) / 100);
        if (SetWaitableTimer(spacing_timer_, &due, 0, nullptr, nullptr, FALSE))
          WaitForSingleObject(spacing_timer_, INFINITE);
      }
    }
    ok = ok && Present();
    last_image_present_ns_ = NowNs();
  }
  end_frame_times_.submit_ns = t1 - t0;
  end_frame_times_.present_ns = NowNs() - t1;
  if (!ok) return false;
  end_frame_times_.presented = shown;
  end_frame_times_.frame_presents = shown ? 1 + (generated != nullptr) : 0;
  end_frame_times_.presents += end_frame_times_.frame_presents;
  uint64_t v = next_fence_++;
  if (Failed(queue_->Signal(fence_.Get(), v), "CommandQueue::Signal")) return false;
  slot_fence_[slot_] = v;
  // Local change (pgr4 project): with DLSS frame generation on, each frame completes before the next
  // one's recording. With the GPU saturated, their overlap gave the cars' cube a wrong top face (a sky
  // reflected on the rear glass, on and off with the load, 04/11/2026; which data, unknown). About 2-3 %
  // of the frame rate in heavy scenes.
  if (REXCVAR_GET(pgr4_native_gpu_serialize) ||
      (REXCVAR_GET(pgr4_native_gpu_serialize_fg) &&
       (streamline::FrameGenerationOn() || xess::Generating())))
    WaitFence(v);
  slot_ = (slot_ + 1) % kFramesInFlight;
  if (swapchain_) back_index_ = swapchain_->GetCurrentBackBufferIndex();
  if (!FollowWindowSize()) return false;
  return OpenList();
}

}  // namespace pgr4::native
