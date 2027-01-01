// The PC's test (local addition, pgr4 project, 29/12/2026): PGR4Launcher's GRAPHICS OPTIONS, TEST THIS PC. The game
// started hidden (--pgr4_pc_test, with a user data folder of its own) goes to a race with no menu nor profile, by the
// authors' own way: their DHRUVA build's title screen (Intro\StartScreen.lua) makes an event and shows
// Loading\RaceLoad.lua, whose DEBUG game mode shows Ingame\HUD.lua at once.
#include "pgr4_pc_test.h"

#include <windows.h>

#include "native/render_targets.h"
#include "native/renderer.h"
#include "native/test_frame.h"

#include <fmt/format.h>
#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/logging.h>
#include <rex/system/kernel_state.h>
#include <rex/system/xmemory.h>

#include <algorithm>
#include <cmath>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

REXCVAR_DEFINE_BOOL(pgr4_pc_test, false, "PGR4",
                    "PGR4Launcher's test of this PC: a race drawn hidden and measured (set by the launcher on the "
                    "command line only)");
REXCVAR_DEFINE_STRING(pgr4_pc_test_race, "", "PGR4",
                      "Development: the test's race, \"city route lighting cars player started\" (none: the "
                      "heaviest start of the game's)");

REXCVAR_DEFINE_STRING(pgr4_pc_test_plan, "", "PGR4",
                      "Development: the settings measured one after the other, \"m8h1e1d3c1v1a1n16,...\" (MSAA, HD "
                      "textures, enhanced effects, details, crowd, volumetric, occlusion, anisotropy), then the end");
REXCVAR_DECLARE(int32_t, pgr4_native_msaa);
namespace pgr4::native {
REXCVAR_DECLARE(bool, pgr4_native_texture_hd);  // textures.cpp
}
using pgr4::native::FLAGS_pgr4_native_texture_hd_storage_;
REXCVAR_DECLARE(bool, pgr4_native_enhanced_reflections);
REXCVAR_DECLARE(int32_t, pgr4_native_details);
REXCVAR_DECLARE(bool, pgr4_crowd_all_3d);
REXCVAR_DECLARE(bool, pgr4_native_volumetric);
REXCVAR_DECLARE(bool, pgr4_native_gtao);
REXCVAR_DECLARE(int32_t, pgr4_native_anisotropy);

REXCVAR_DEFINE_STRING(pgr4_pc_test_out, "", "PGR4",
                      "The test's folder: progress.txt and result.txt, read by the launcher (set by it on the command "
                      "line only)");
REXCVAR_DEFINE_BOOL(pgr4_pc_test_choose, false, "PGR4",
                    "The test looks for the settings that hold 60 images a second, from those it starts with; off: "
                    "it measures them alone (set by the launcher on the command line only)");
REXCVAR_DEFINE_INT32(pgr4_pc_test_msaa, 0, "PGR4",
                     "The most MSAA the test goes to, from the one it starts with, if the card's memory allows it; 0: "
                     "the one it starts with (set by the launcher on the command line only)");
REXCVAR_DEFINE_BOOL(pgr4_pc_test_hd, false, "PGR4",
                    "With pgr4_pc_test_msaa: the HD textures too (set by the launcher on the command line only)");
REXCVAR_DEFINE_DOUBLE(pgr4_pc_test_target, 60.0, "PGR4", "The test's images a second (development: another)");
REXCVAR_DEFINE_INT32(pgr4_pc_test_break, 0, "PGR4",
                     "Development: the test ends as by a crash when it measures with this MSAA");

bool Pgr4InGameScreen();  // pgr4_menu.cpp

bool Pgr4PcTest() { return REXCVAR_GET(pgr4_pc_test); }

// A crash ends the test at once (no window of Windows' own): the launcher sees the exit code. Its place, in the log.
LONG WINAPI TestCrashed(EXCEPTION_POINTERS* e) {
  void* at[48];
  const int n = CaptureStackBackTrace(0, 48, at, nullptr);
  const uintptr_t base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
  std::string stack;
  for (int i = 0; i < n; ++i) stack += fmt::format(" {:X}", reinterpret_cast<uintptr_t>(at[i]) - base);
  REXLOG_ERROR("PGR4 test: crashed, {:08X} at pgr4.exe+{:X}; the stack{}", uint32_t(e->ExceptionRecord->ExceptionCode),
               reinterpret_cast<uintptr_t>(e->ExceptionRecord->ExceptionAddress) - base, stack);
  rex::FlushLogging();
  TerminateProcess(GetCurrentProcess(), 3);
  return EXCEPTION_EXECUTE_HANDLER;
}

void Pgr4PcTestStarts() {
  SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOGPFAULTERRORBOX | SEM_NOOPENFILEERRORBOX);
  SetUnhandledExceptionFilter(TestCrashed);
}

void Pgr4PcTestLost(const char* what) {
  REXLOG_ERROR("PGR4 test: too much for this card: {} failed", what);
  rex::FlushLogging();
  TerminateProcess(GetCurrentProcess(), 4);
}

// Never shown, but as the full screen's: no border, the whole of its screen (the back buffer follows the client's size,
// D3D12Device::FollowWindowSize).
void Pgr4PcTestWindow(void* hwnd) {
  const HWND window = static_cast<HWND>(hwnd);
  ShowWindow(window, SW_HIDE);
  MONITORINFO mi = {sizeof(mi)};
  if (!GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTOPRIMARY), &mi)) return;
  const RECT& r = mi.rcMonitor;
  SetWindowLongPtrW(window, GWL_STYLE, WS_POPUP);
  SetWindowPos(window, nullptr, r.left, r.top, r.right - r.left, r.bottom - r.top,
               SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
  RECT c = {};
  GetClientRect(window, &c);
  REXLOG_INFO("PGR4 test: the window hidden, {}x{}", c.right, c.bottom);
}

namespace {
uint32_t Be32(const uint8_t* p) { return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3]; }
}  // namespace

// ---------------------------------------------------------------------------------------------
// The measures: on the renderer's thread, each frame (native/test_frame.h).
namespace {
using pgr4::native::NativeRenderer;
using pgr4::native::TestFrame;
using Clock = std::chrono::steady_clock;

struct Config {
  int msaa = 2, hd = 1, effects = 1, details = 3, crowd = 1, volumetric = 1, ao = 1, aniso = 16;
  bool operator==(const Config&) const = default;
};
std::string Name(const Config& c) {
  return fmt::format("m{}h{}e{}d{}c{}v{}a{}n{}", c.msaa, c.hd, c.effects, c.details, c.crowd, c.volumetric, c.ao,
                     c.aniso);
}
Config Now() {
  return {REXCVAR_GET(pgr4_native_msaa),        REXCVAR_GET(pgr4_native_texture_hd),
          REXCVAR_GET(pgr4_native_enhanced_reflections), REXCVAR_GET(pgr4_native_details),
          REXCVAR_GET(pgr4_crowd_all_3d),       REXCVAR_GET(pgr4_native_volumetric),
          REXCVAR_GET(pgr4_native_gtao),        REXCVAR_GET(pgr4_native_anisotropy)};
}
// As the GRAPHICS page does while the game runs (src/pgr4_menu.cpp ApplyPage); nothing written in pgr4.toml.
void Apply(const Config& c) {
  const Config now = Now();
  REXCVAR_SET(pgr4_native_texture_hd, c.hd != 0);
  REXCVAR_SET(pgr4_native_enhanced_reflections, c.effects != 0);
  REXCVAR_SET(pgr4_native_details, c.details);
  REXCVAR_SET(pgr4_crowd_all_3d, c.crowd != 0);
  REXCVAR_SET(pgr4_native_volumetric, c.volumetric != 0);
  REXCVAR_SET(pgr4_native_gtao, c.ao != 0);
  NativeRenderer* const r = NativeRenderer::Live();
  if (!r) return;
  r->QueueSettings([r, c, now] {
    if (c.msaa != now.msaa) {
      REXCVAR_SET(pgr4_native_msaa, c.msaa);
      r->RequestMsaa();
    }
    if (c.aniso != now.aniso) {
      REXCVAR_SET(pgr4_native_anisotropy, c.aniso);
      r->RequestAnisotropy();
    }
  });
}

// One measure. The race is ready when, for kQuiet, no frame was held back, no pipeline made or awaited, no texture
// created and no HD version awaited; what no longer moves for kStuck is no longer waited for (HD versions a full video
// memory leaves out). Then the frames of kMeasure at least. In seconds.
constexpr double kQuiet = 1.0, kStuck = 5.0, kMeasure = 2.0;
struct Measure {
  Config config;
  double fps = 0, frame_ms = 0, gpu_ms = 0, worst_ms = 0, draws = 0, ready_s = 0;
  uint64_t made = 0, left = 0;  // pipelines made before it, draws that waited for one; HD versions left out
  uint64_t video_used = 0, video_budget = 0;
};
enum class Stage { kLoading, kReady, kMeasuring, kDone } g_stage = Stage::kLoading;
Measure g_now;
Clock::time_point g_began, g_quiet, g_moved;
uint64_t g_frames = 0, g_ns = 0, g_gpu_ns = 0, g_draws = 0, g_worst = 0, g_left = 0;
std::vector<Config> g_plan;  // development: pgr4_pc_test_plan
size_t g_plan_at = 0;

double Since(Clock::time_point t) { return std::chrono::duration<double>(Clock::now() - t).count(); }

void Begin(const Config& c) {
  g_now = {};
  g_now.config = c;
  Apply(c);
  g_began = g_quiet = g_moved = Clock::now();
  g_left = ~0ull;
  g_stage = Stage::kReady;
}

// The settings, each a step at a time toward the lightest: its place in the launcher's page
// (src/launcher/launcher.cpp PcTestLine) and its next value.
constexpr int kSettings = 8;
int& Value(Config& c, int setting) {
  int* const at[kSettings] = {&c.msaa, &c.hd, &c.effects, &c.details, &c.crowd, &c.volumetric, &c.ao, &c.aniso};
  return *at[setting];
}
// A step lighter; false at its lightest. MSAA down to 2X, the launcher's last.
bool Lighter(Config& c, int setting) {
  int& v = Value(c, setting);
  if (v <= (setting == 0 ? 2 : setting == 7 ? 1 : 0)) return false;
  v = setting == 0 || setting == 7 ? v / 2 : v - 1;
  return true;
}

// First the fewest samples and no HD textures (kFits): a card too small for more would take seconds for a frame, all of
// the PC with it, or be started again by Windows. What more samples would take of its memory is known from there: they
// are only tried when they fit, and when these hold.
// Then from the heaviest settings: measured, then each one a step lighter alone, for what it costs on this PC; the costliest
// ones lightened first, one after the other, each time measured, until the images a second hold. Again from there when
// one step of each was not enough. What saves less than two measures of the same settings differ by is left alone.
// Settings are taken when they hold twice, for the slower of the two.
struct Choice {
  enum class Step { kFits, kBase, kCosts, kAgain, kLighten } step = Step::kBase;
  Config full;  // the heaviest asked for
  Config base, best;
  double base_ms = 0, noise_ms = 0;
  double cost_ms[kSettings] = {};
  std::vector<int> order;  // the settings to lighten, the costliest first
  size_t at = 0;
  int done = 0;
  bool confirming = false;  // settings that held once, measured again
  Measure first;
} g_choice;
bool Holds(const Measure& m) { return m.fps >= REXCVAR_GET(pgr4_pc_test_target); }

std::filesystem::path Out(const char* name) {
  const std::string dir = REXCVAR_GET(pgr4_pc_test_out);
  return dir.empty() ? std::filesystem::path() : std::filesystem::path(reinterpret_cast<const char8_t*>(dir.c_str())) / name;
}
// Written aside then put in place: the launcher never reads half of one. While it reads the one before, a moment,
// Windows refuses to replace it.
void Write(const char* name, const std::string& text) {
  const std::filesystem::path to = Out(name);
  if (to.empty()) return;
  std::filesystem::path part = to;
  part += ".part";
  std::ofstream(part, std::ios::binary) << text;
  std::error_code ec;
  for (int i = 0; i < 20; ++i) {
    std::filesystem::rename(part, to, ec);
    if (!ec) return;
    Sleep(1);
  }
}
// How far (thousandths), what is measured: a setting and its value, -1 the race's loading, -2 all of them; and what
// moves while the race gets ready, for the launcher to tell a slow PC from a stopped test.
struct Said { int part = 0, setting = -1, value = 0; } g_said;
void Progress(int thousandths, int setting, int value, uint64_t moves) {
  g_said = {thousandths, setting, value};
  Write("progress.txt", fmt::format("{} {} {} {}\n", thousandths, setting, value, moves));
}
void MeasureProgress(int setting, int value) {
  // The loading a quarter; some twenty measures at the most seen, the last ones ever closer to the end.
  const double done = double(g_choice.done++);
  Progress(REXCVAR_GET(pgr4_pc_test_choose) ? int(250 + 740 * done / (done + 8)) : 700, setting, value, 0);
}

void End(const Measure& m) {
  g_stage = Stage::kDone;
  std::string text = fmt::format("fps {:.2f}\ngpu_ms {:.3f}\nholds {}\n", m.fps, m.gpu_ms, Holds(m) ? 1 : 0);
  static constexpr const char* kNames[kSettings] = {"msaa", "hd", "effects", "details", "crowd", "volumetric", "ao", "aniso"};
  Config c = m.config;
  for (int i = 0; i < kSettings; ++i) text += fmt::format("{} {}\n", kNames[i], Value(c, i));
  Write("result.txt", text + "end\n");
  REXLOG_INFO("PGR4 test: done: {}, {:.1f} images/s", Name(m.config), m.fps);
  rex::FlushLogging();
  TerminateProcess(GetCurrentProcess(), 0);
}

bool OverMemory(const Measure& m) { return m.video_budget && m.video_used > m.video_budget; }

// The settings to go on with, from what the lightest take of the card's memory.
void Fits(const Measure& m) {
  Choice& s = g_choice;
  const bool choose = REXCVAR_GET(pgr4_pc_test_choose);
  const auto& targets = NativeRenderer::Live()->render_targets();
  const uint64_t now = targets.SceneBytes(m.config.msaa), others = m.video_used - std::min(now, m.video_used);
  const auto fits = [&](int msaa) { return !m.video_budget || others + targets.SceneBytes(msaa) <= m.video_budget; };
  REXLOG_INFO("PGR4 test: the card's memory: {} of {} MB, {} of them the scene's targets with MSAA {}; {} MB with 4, "
              "{} MB with 8", m.video_used >> 20, m.video_budget >> 20, now >> 20, m.config.msaa,
              targets.SceneBytes(4) >> 20, targets.SceneBytes(8) >> 20);
  Config c = s.full;
  if (choose) {
    if (!Holds(m)) c.msaa = m.config.msaa;  // more samples never draw faster
    while (c.msaa > m.config.msaa && !fits(c.msaa)) c.msaa /= 2;
  } else if (!fits(c.msaa)) {  // the player's settings: no figure rather than a card stuck
    REXLOG_INFO("PGR4 test: done: the player's MSAA {} does not fit in the card's memory: not measured", c.msaa);
    rex::FlushLogging();
    TerminateProcess(GetCurrentProcess(), 0);
  }
  s.step = Choice::Step::kBase;
  MeasureProgress(-2, 0);
  Begin(c);
}

void Next(Measure m) {
  Choice& s = g_choice;
  if (s.step == Choice::Step::kBase || s.step == Choice::Step::kLighten) {
    if (std::exchange(s.confirming, false)) {
      if (s.first.fps < m.fps) m = s.first;
    } else if (Holds(m)) {
      s.confirming = true;
      s.first = m;
      return Begin(m.config);
    }
  }
  const auto lighten = [&s](int setting) {
    Lighter(s.best, setting);
    MeasureProgress(setting, Value(s.best, setting));
    Begin(s.best);
  };
  switch (s.step) {
    case Choice::Step::kFits: return;  // Fits
    case Choice::Step::kBase:
      s.base = s.best = m.config;
      // Over Windows' budget, or HD versions the renderer keeps out for want of memory: without them.
      if (s.base.hd && (m.left || OverMemory(m))) {
        REXLOG_INFO("PGR4 test: the card's memory is too small for the HD textures here");
        return lighten(1);
      }
      if (s.base.msaa > 2 && OverMemory(m)) {
        REXLOG_INFO("PGR4 test: the card's memory is too small for MSAA {} here", s.base.msaa);
        return lighten(0);
      }
      if (Holds(m)) return End(m);
      s.base_ms = m.frame_ms;
      s.order.clear();
      s.at = 0;
      s.step = Choice::Step::kCosts;
      break;
    case Choice::Step::kCosts: {
      const int setting = s.order.back();
      s.cost_ms[setting] = s.base_ms - m.frame_ms;
      break;
    }
    case Choice::Step::kAgain: {
      s.noise_ms = std::abs(s.base_ms - m.frame_ms);
      std::string costs;
      for (const int setting : s.order) costs += fmt::format(" {}:{:.2f}", setting, s.cost_ms[setting]);
      REXLOG_INFO("PGR4 test: from {}, a step of each saves (ms):{}; two measures of it differ by {:.2f}", Name(s.base),
                  costs, s.noise_ms);
      std::erase_if(s.order, [&s](int setting) { return s.cost_ms[setting] <= s.noise_ms; });
      std::stable_sort(s.order.begin(), s.order.end(), [&s](int a, int b) { return s.cost_ms[a] > s.cost_ms[b]; });
      if (s.order.empty()) return End(m);  // nothing left that this PC would feel
      s.step = Choice::Step::kLighten;
      s.at = 0;
      return lighten(s.order[s.at++]);
    }
    case Choice::Step::kLighten:
      if (Holds(m)) return End(m);
      if (s.at < s.order.size()) return lighten(s.order[s.at++]);
      s.step = Choice::Step::kBase;  // a step of each was not enough: again from there
      return Next(m);
  }
  // The next cost: the settings still able to go lighter, one at a time.
  for (int i = s.order.empty() ? 0 : s.order.back() + 1; i < kSettings; ++i) {
    Config c = s.base;
    if (!Lighter(c, i)) continue;
    s.order.push_back(i);
    MeasureProgress(i, Value(c, i));
    return Begin(c);
  }
  if (s.order.empty()) return End(m);  // all at their lightest
  s.step = Choice::Step::kAgain;
  MeasureProgress(-2, 0);
  Begin(s.base);
}

void Finished(const Measure& m) {
  REXLOG_INFO("PGR4 test: {}: {:.1f} images/s, {:.2f} ms (worst {:.1f}), GPU {:.2f} ms, {:.0f} draws; ready in {:.1f} s, "
              "{} pipelines or draws waiting for one seen before it, {} HD versions left out, video memory {} of {} MB",
              Name(m.config), m.fps, m.frame_ms, m.worst_ms, m.gpu_ms, m.draws, m.ready_s, m.made, m.left,
              m.video_used >> 20, m.video_budget >> 20);
  if (!g_plan.empty()) {
    if (++g_plan_at < g_plan.size()) return Begin(g_plan[g_plan_at]);
    return End(m);
  }
  if (g_choice.step == Choice::Step::kFits) return Fits(m);
  if (REXCVAR_GET(pgr4_pc_test_choose)) return Next(m);
  End(m);
}

void OnFrame(const TestFrame& f) {
  switch (g_stage) {
    case Stage::kLoading: {
      if (!Pgr4InGameScreen() || f.draws < 1000) {  // the race's screen, its scene drawn
        if (f.frame % 64 == 0) Progress(int(std::min<uint64_t>(f.frame / 8, 200)), -1, 0, f.frame);
        return;
      }
      const std::string plan = REXCVAR_GET(pgr4_pc_test_plan);
      for (size_t at = 0; at < plan.size();) {
        Config c = Now();
        if (sscanf(plan.c_str() + at, "m%dh%de%dd%dc%dv%da%dn%d", &c.msaa, &c.hd, &c.effects, &c.details, &c.crowd,
                   &c.volumetric, &c.ao, &c.aniso) >= 1)
          g_plan.push_back(c);
        at = plan.find(',', at);
        at = at == std::string::npos ? plan.size() : at + 1;
      }
      if (const int most = REXCVAR_GET(pgr4_pc_test_msaa); most && g_plan.empty()) {
        g_choice.step = Choice::Step::kFits;
        g_choice.full = Now();
        g_choice.full.msaa = most;
        g_choice.full.hd = REXCVAR_GET(pgr4_pc_test_hd);
      }
      MeasureProgress(-1, 0);
      Begin(g_plan.empty() ? Now() : g_plan[0]);
      return;
    }
    case Stage::kReady: {
      g_now.made += f.pipelines;
      if (f.frame % 32 == 0 && (f.pipelines || f.textures))  // shaders and textures to come: not stopped
        Progress(g_said.part, g_said.setting, g_said.value, g_now.made + f.textures);
      if (REXCVAR_GET(pgr4_pc_test_break) == g_now.config.msaa) TerminateProcess(GetCurrentProcess(), 3);
      if (f.textures != g_left) {
        g_left = f.textures;
        g_moved = Clock::now();
      }
      if (!f.shown || f.pipelines || f.created || (f.textures && Since(g_moved) < kStuck)) g_quiet = Clock::now();
      if (Since(g_quiet) < kQuiet) return;
      g_now.ready_s = Since(g_began) - kQuiet;
      g_now.left = f.textures;
      g_frames = g_ns = g_gpu_ns = g_draws = g_worst = 0;
      g_stage = Stage::kMeasuring;
      return;
    }
    case Stage::kMeasuring: {
      if (!f.shown || f.pipelines || f.created) {  // not over after all
        g_now.made += f.pipelines;
        g_quiet = Clock::now();
        g_stage = Stage::kReady;
        return;
      }
      ++g_frames;
      g_ns += f.frame_ns;
      g_gpu_ns += f.gpu_ns;
      g_draws += f.draws;
      g_worst = std::max(g_worst, f.frame_ns);
      if (double(g_ns) < kMeasure * 1e9) return;
      const double n = double(g_frames);
      g_now.frame_ms = double(g_ns) / 1e6 / n;
      g_now.fps = 1000.0 / g_now.frame_ms;
      g_now.gpu_ms = double(g_gpu_ns) / 1e6 / n;
      g_now.draws = double(g_draws) / n;
      g_now.worst_ms = double(g_worst) / 1e6;
      g_now.video_used = f.video_used;
      g_now.video_budget = f.video_budget;
      Finished(g_now);
      return;
    }
    case Stage::kDone: return;
  }
}
}  // namespace

bool Pgr4PcTestScript(const uint8_t* base, std::string_view name, std::string* script) {
  if (!Pgr4PcTest()) return false;
  auto ends = [&](std::string_view end) {
    return name.size() >= end.size() && name.substr(name.size() - end.size()) == end;
  };
  if (!ends("Intro\\TitleMovies.lua")) return false;
  pgr4::native::g_test_frame = OnFrame;
  // The start with the most draws of the hundred routes' (work/test_pc/circuits.tsv: some 10 000, the next one 9 700,
  // the middle one 4 300), the player last on the grid; under the storm, its heaviest weather (5 % over the others).
  // The race never starts: the same picture for each measure, and at the same number of draws a started one costs the
  // same (10.8 ms against 10.8), four processors only too.
  Pgr4StartRace race = {.city = 1001, .route = 1243, .lighting = 4, .cars = 8, .player = 7};
  int started = 0;
  sscanf(REXCVAR_GET(pgr4_pc_test_race).c_str(), "%d %d %d %d %d %d", &race.city, &race.route, &race.lighting, &race.cars,
         &race.player, &started);
  race.started = started != 0;
  REXLOG_INFO("PGR4 test: city {} route {} lighting {} cars {} player {} started {}", race.city, race.route, race.lighting,
              race.cars, race.player, started);
  *script = Pgr4StartRaceScript(base, race);
  return true;
}

std::string Pgr4StartRaceScript(const uint8_t* base, const Pgr4StartRace& race) {
  const std::string script = fmt::format(R"lua(
local loaded, gone = false, false
function Init() GothamSystem.KickOffUIBackLoad() end
function StartLoop(a) return true end
function MessageUpdate(m, a, b, c, d) if m == "UI_LOADED" then loaded = true end end
function FrameUpdate(t)
  if not loaded or gone then return end
  gone = true
  Profile.Blag(0) Profile.SetCurrent(0)
  {}
  GothamSystem.StartGameMode(UIEnums.GameMode.DEBUG)
  if {} == 0 then GothamSystem.RaceStarted = function() end end
  GameDescription = {{ CityID = {}, RouteID = {}, ReverseTrack = 0, LightingID = {}, NumLaps = {},
    RaceModeID = UIEnums.RaceMode.STREET_RACE, NumViewports = 1, CacheCopy = 0, NumCars = {},
    CarID = {{}}, ManufacturerID = {{}}, ColourID = {{}}, Controller = {{}}, AI = {{}} }}
  for i = 0, 7 do
    GameDescription.CarID[i] = PGR4_TEST_CARS[i + 1][1]
    GameDescription.ManufacturerID[i] = PGR4_TEST_CARS[i + 1][2]
    GameDescription.ColourID[i] = 0
    GameDescription.Controller[i] = i == {} and 0 or -1
    GameDescription.AI[i] = i
  end
  UIGlobals.UICarOveride = GameDescription.CarID[0]
  GothamSystem.CreateEvent(GameDescription)
  UIGlobals.DoStartEvent = true
  UIScreen.StoreScreen(UIEnums.ScreenStorage.FE_RETURN, "Intro\\StartScreen.lua")
  UIScreen.StoreScreen(UIEnums.ScreenStorage.FE_QUIT, "Intro\\StartScreen.lua")
  ResetCallbacks()
  UIScreen.SetNextScreen("Loading\\RaceLoad.lua")
end
function Render() end
function End() end
function EndLoop(a) return true end
)lua", race.at_start, race.started ? 1 : 0, race.city, race.route, race.lighting, race.laps, race.cars, race.player);
  return Pgr4TestCars(base, race.car) + script;
}

std::string Pgr4TestCars(const uint8_t* base, int car) {
  // Eight cars from the list of those the game knows (82B584B4 their addresses, 82B584BC how many; +4 a vehicle's id),
  // evenly taken, but the first place's when it is named; a vehicle's maker: the first of the ids at +16.
  std::string table = "PGR4_TEST_CARS = {";
  const uint32_t list = Be32(base + 0x82B584B4), count = Be32(base + 0x82B584BC);
  uint32_t first = 0;
  for (uint32_t i = 0; car && i < count; ++i)
    if (Be32(base + Be32(base + list + 4 * i) + 4) == uint32_t(car)) first = i;
  for (uint32_t i = 0; i < 8 && count; ++i) {
    const uint32_t v = Be32(base + list + 4 * (i ? i * count / 8 : first));
    uint32_t maker = 0;
    const uint32_t p = Be32(base + v + 0x10);
    if (p && std::memcmp(base + p, base + v + 0x14, 2) == 0 && Be32(base + p + 4))
      maker = Be32(base + Be32(base + p + 4) + (uint32_t(base[v + 0x16]) << 8 | base[v + 0x17]) + 4);
    table += fmt::format("{{ {}, {} }}, ", Be32(base + v + 4), maker);
  }
  return table + "}\n";
}
