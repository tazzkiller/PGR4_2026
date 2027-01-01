// The race's HUD at the edges of the whole frame (30/12/2026, Tazz: « le hud doit toujours être positionné comme en 16/9,
// mais adapté au format choisi »).
//
// The game places all of it as shares of a rectangle, one by view: GetViewportDetails (Screens\GUIBank.lua), asked by
// HUD.lua (HudHelper.lua's AdjustPositionAndSizeForViewports: 0.05 of the width for the position, the times and the map,
// 0.94 for the kudos) and sent to its gauges as a race loads (SendViewportDetails, sub_825CE0E0; sub_8245C2A8 and
// sub_8245C310: 0.853 and 0.5). That rectangle is the screen's, UIGlobals.screen, which UIEnums.lua makes 853.33 wide on a
// 16:9 screen and 640 on a 4:3 one: the same shares at other edges, no size changed. Here a 21:9 frame is given its own
// width, a 16:10 one its own height, while the race's scripts ask; the menus still see the 16:9 screen, where they stay.
// The renderer (pgr4-native draw.cpp, ui_fit 3) then draws the race's HUD over the whole frame, by the projection it
// already fits, instead of in its middle 16:9.
#include "pgr4_hud_frame.h"

#include <fmt/format.h>
#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/logging.h>

#include <algorithm>
#include <atomic>
#include <bit>
#include <cmath>
#include <cstdint>

#include <windows.h>

#include "native/fidelityfx.h"

REXCVAR_DEFINE_BOOL(pgr4_hud_whole_frame, true, "PGR4",
                    "On a screen that is not 16:9, the race's HUD at the edges of the whole picture, placed as in 16:9; "
                    "off: in its middle 16:9, as the menus (read as the game starts)");
REXCVAR_DECLARE(std::string, pgr4_native_capture_dir);
REXCVAR_DECLARE(bool, pgr4_native_fit_hud);  // pgr4-native draw.cpp
extern std::atomic<bool> g_pgr4_hud_whole;   // pgr4-native draw.cpp: this file's answer
extern std::atomic<bool> g_pgr4_hud_screen;  // ... and the race's own screen shown
extern std::atomic<uint64_t> g_pgr4_hud_names;  // ... and when the names over the vehicles were last placed (ms)
int32_t Pgr4NumViewports();  // src/pgr4_hooks.cpp
namespace pgr4::native {
void Pgr4HudWindowPlaced(const int32_t asked[4], const int32_t whole[4]);  // ... and a window of the interface, both ways
}

namespace {
constexpr double kWide = 2560.0 / 3.0;  // the game's 16:9 screen (0x82000CAC)
bool Probed() { return !REXCVAR_GET(pgr4_native_capture_dir).empty(); }
}  // namespace

Pgr4HudFrame Pgr4HudWholeFrame() {
  static const Pgr4HudFrame frame = [] {
    const float rows = float(pgr4::native::FfxSceneHeight());  // of a frame 1280 wide
    const float width = rows < 720.0f ? float(kWide) * 720.0f / rows : float(kWide);
    const float height = rows > 720.0f ? 480.0f * rows / 720.0f : 480.0f;
    return Pgr4HudFrame{320.0f - width / 2, 240.0f - height / 2, width, height};
  }();
  return frame;
}
bool Pgr4HudIsWhole() {
  static const bool whole = [] {
    const uint32_t rows = pgr4::native::FfxSceneHeight();
    const bool on = rows != 720 && REXCVAR_GET(pgr4_hud_whole_frame) && REXCVAR_GET(pgr4_native_fit_hud);
    g_pgr4_hud_whole = on;
    const Pgr4HudFrame f = Pgr4HudWholeFrame();
    if (rows != 720)
      REXLOG_INFO("PGR4 HUD: the race's {} the 1280x{} frame ({:.2f} {:.2f}, {:.2f} x {:.2f} in the interface's units)",
                  on ? "at the edges of" : "left in the middle 16:9 of", rows, f.left, f.top, f.width, f.height);
    return on;
  }();
  return whole;
}
void Pgr4HudScreen(bool shown) { g_pgr4_hud_screen = shown; }

// The interface's texts may be shown through a window of their own (clipx.. of the scripts: the race's name on the grid,
// GUIBank.lua's SetupTopBladeInfo), a scissor in the 16:9's pixels. SetScissorRect (sub_826C59D8) cuts it at the picture,
// where a 16:9 screen ends: a window beginning beyond the middle 16:9 (32:9) loses where, and the name with it. Given its
// place in the whole frame instead, which holds it; the renderer is told both, and takes the one of its draw.
bool Pgr4HudWindow(int32_t at[4]) {
  const float rows = float(pgr4::native::FfxSceneHeight());
  if (at[0] >= 0 && at[1] >= 0 && at[2] <= 1280 && at[3] <= int32_t(rows)) return false;  // all of it in the 16:9
  if (at[0] <= 0 && at[1] <= 0 && at[2] >= 1280 && at[3] >= int32_t(rows)) return false;  // the whole picture
  const float kx = std::min(1.0f, rows / 720.0f), ky = std::min(1.0f, 720.0f / rows);
  const auto place = [](int32_t v, float middle, float k) {
    return int32_t(std::clamp(std::round(middle + (float(v) - middle) * k), 0.0f, middle * 2));
  };
  const int32_t whole[4] = {place(at[0], 640.0f, kx), place(at[1], rows / 2, ky), place(at[2], 640.0f, kx),
                            place(at[3], rows / 2, ky)};
  pgr4::native::Pgr4HudWindowPlaced(at, whole);
  std::copy(whole, whole + 4, at);
  return true;
}

std::string Pgr4HudFrameLua() {
  if (!Pgr4HudIsWhole()) return {};
  const Pgr4HudFrame f = Pgr4HudWholeFrame();
  // What UIEnums.lua (SCREEN_*) and UIGlobals.lua (screen) make of the screen's width and height, made of the frame's.
  return fmt::format("\npgr4_hud_frame = {{ left = {:.6f}, top = {:.6f}, width = {:.6f}, height = {:.6f} }}\n", f.left,
                     f.top, f.width, f.height) +
         R"lua(
pgr4_hud_frame.right = pgr4_hud_frame.left + pgr4_hud_frame.width
do
  local depth, kept, left, right, width = 0, nil, nil, nil, nil
  function pgr4_hud_edges(on)
    local s, f = UIGlobals.screen, pgr4_hud_frame
    if on then
      depth = depth + 1
      if depth > 1 then return end
      kept, left, right, width = {}, SCREEN_LEFT, SCREEN_RIGHT, SCREEN_WIDTH
      for k, v in pairs(s) do kept[k] = v end
      SCREEN_LEFT, SCREEN_RIGHT, SCREEN_WIDTH = f.left, f.right, f.width
      s.left, s.right, s.width = f.left - 1, f.right, f.width + 3
      s.top, s.bottom, s.height = f.top, f.top + f.height, f.height
      s.safe_left, s.safe_right = f.left + f.width * 0.06, f.right - f.width * 0.06
      s.safe_top, s.safe_bottom = f.top + f.height * 0.06, f.top + f.height * 0.94
      s.safe_width = f.width * 0.88
    elseif depth > 0 then
      depth = depth - 1
      if depth > 0 then return end
      for k, v in pairs(kept) do s[k] = v end
      SCREEN_LEFT, SCREEN_RIGHT, SCREEN_WIDTH = left, right, width
    end
  end
  local details, lights = GetViewportDetails, SetupStartLights
  function GetViewportDetails(...)
    pgr4_hud_edges(true)
    local d = details(...)
    pgr4_hud_edges(false)
    return d
  end
  -- The start's lights, put up by the grid (321Go), the race (HUD) and the wait between them (WaitingForOthers).
  function SetupStartLights(...)
    pgr4_hud_edges(true)
    local a = lights(...)
    pgr4_hud_edges(false)
    return a
  end
end
)lua";
}
std::string Pgr4HudEdgesBefore() {
  return Pgr4HudIsWhole() ? "if pgr4_hud_edges ~= nil then pgr4_hud_edges(true) end" : "";
}
std::string Pgr4HudEdgesAfter(bool its_init) {
  if (!Pgr4HudIsWhole()) return {};
  std::string lua = "if pgr4_hud_edges ~= nil then pgr4_hud_edges(false) end\n";
  if (its_init)
    lua += R"lua(
local pgr4_init = Init
function Init(...)
  if pgr4_hud_edges ~= nil then pgr4_hud_edges(true) end
  pgr4_init(...)
  if pgr4_hud_edges ~= nil then pgr4_hud_edges(false) end
end
)lua";
  return lua;
}

// The gauges' right edge (30/12/2026, Tazz, of the split screen's: « il devrait être plus à droite »). Each view's gauges
// are laid out at a race's load by sub_8245E7E0: a middle X, a width W and a height H (engine variables, in the
// interface's units, times the view's height ratio) in the view's rectangle (0x82AAD3EC + 20 a view: width, height, left,
// top, ratio). Alone, the side ones (Vehicle.HUD.Setup.SideLayoutX 0.853, SideLayoutWidth 171) end at 708.3 on a 16:9
// screen, 11.0 past TOTAL KUDOS' own right place (HudHelper.lua, KUDOS_BALANCE's x_percent 0.94: 697.3), which is what
// their dial leaves empty there: both end together. In split screen (HorizSplitLayoutX 0.825, HorizSplitLayoutWidth 220
// x 0.75) they ended at 681.3, 27 short of it; on a 21:9 frame, alone, 24.8 short. Here they end the same 11.0 past it in
// every view: the split screen's two, whatever its layout, and the race alone in a frame that is not 16:9. Alone in 16:9,
// and the middle layout (CentreLayoutX, the bumper's twin dials), are the game's, not read here.
REXCVAR_DEFINE_BOOL(pgr4_hud_gauge_edge, true, "PGR4",
                    "Split screen, and the race alone on a screen that is not 16:9: the gauges end under TOTAL KUDOS' "
                    "right end, as the game's alone in 16:9; off: at its own shares (read at a race's load)");
static void GaugeAtTheEdge(PPCContext& ctx, uint8_t* base, bool side) {
  const uint32_t gauges = ctx.r3.u32, view = ctx.r4.u32;
  // Two views for good: the gauges' own flag is set for every other vehicle of a race alone too (sub_82416640), unseen.
  const bool split = base[gauges + 0x31] != 0 && Pgr4NumViewports() >= 2;
  if (view > 1 || !(split || (side && Pgr4HudIsWhole()))) return;
  const auto at = [base](uint32_t a) {
    const uint32_t v = uint32_t(base[a]) << 24 | uint32_t(base[a + 1]) << 16 | uint32_t(base[a + 2]) << 8 | base[a + 3];
    return double(std::bit_cast<float>(v));
  };
  const uint32_t rect = 0x82AAD3EC + 20 * view;
  const double width = at(rect), left = at(rect + 8), ratio = at(rect + 16), game = ctx.f1.f64;
  if (!(width > 0.0)) return;
  const double kudos = 0.94, whole = kWide + 3.0;  // UIGlobals.screen.width in 16:9
  const double past = (at(0x82AAD99C) - kudos) * whole + at(0x82AADA04) / 2;  // SideLayoutX, SideLayoutWidth
  const double half = ctx.f3.f64 * ratio / 2;
  const bool on = REXCVAR_GET(pgr4_hud_gauge_edge);
  if (on) ctx.f1.f64 = double(float((kudos * width + past - half) / width));
  if (Probed())
    REXLOG_INFO("PGR4 HUD gauge: {} view {}, {:.2f} wide from {:.2f}: middle {:.4f} -> {:.4f}, right edge {:.2f} -> {:.2f}, "
                "TOTAL KUDOS' {:.2f}",
                split ? "split" : "alone", view, width, left, game, ctx.f1.f64, left + game * width + half,
                left + ctx.f1.f64 * width + half, left + kudos * width);
}
REX_EXTERN(__imp__sub_8245C2A8);  // the first of a view's two layouts: the middle one alone, the split screen's
REX_HOOK_RAW(sub_8245C2A8) {
  GaugeAtTheEdge(ctx, base, false);
  __imp__sub_8245C2A8(ctx, base);
}
REX_EXTERN(__imp__sub_8245C310);  // the second: the side one alone, the split screen's
REX_HOOK_RAW(sub_8245C310) {
  GaugeAtTheEdge(ctx, base, true);
  __imp__sub_8245C310(ctx, base);
}

// A place of the picture as a place of the interface (the names over the vehicles, sub_824398D0): the game's share of the
// frame's width and height into its 853.33 x 480, which is the 16:9 screen's. Its answer about the middle, by the frame's.
REX_EXTERN(__imp__sub_8287F740);
REX_HOOK_RAW(sub_8287F740) {
  const double share = ctx.f1.f64;
  __imp__sub_8287F740(ctx, base);
  if (!Pgr4HudIsWhole()) return;
  g_pgr4_hud_names.store(GetTickCount64(), std::memory_order_relaxed);
  const double game = ctx.f1.f64;
  ctx.f1.f64 = double(float(320.0 + (game - 320.0) * Pgr4HudWholeFrame().width / kWide));
  static std::atomic<int> said{0};
  if (said.load(std::memory_order_relaxed) < 6 && Probed()) {
    ++said;
    REXLOG_INFO("PGR4 HUD frame probe: a place in the picture, {:.4f} of its width: {:.2f} -> {:.2f} (asked by {:08X})",
                share, game, ctx.f1.f64, uint32_t(ctx.lr));
  }
}
REX_EXTERN(__imp__sub_8287F778);
REX_HOOK_RAW(sub_8287F778) {
  const double share = ctx.f1.f64;
  __imp__sub_8287F778(ctx, base);
  if (!Pgr4HudIsWhole()) return;
  const double game = ctx.f1.f64;
  ctx.f1.f64 = double(float(240.0 + (game - 240.0) * Pgr4HudWholeFrame().height / 480.0));
  static std::atomic<int> said{0};
  if (said.load(std::memory_order_relaxed) < 6 && Probed()) {
    ++said;
    REXLOG_INFO("PGR4 HUD frame probe: a place in the picture, {:.4f} of its height: {:.2f} -> {:.2f} (asked by {:08X})",
                share, game, ctx.f1.f64, uint32_t(ctx.lr));
  }
}

// The rear-view mirror over the picture (30/12/2026, Tazz: « conserve sa taille 16/9, sinon l'image est déformée
// dedans »). The game films the rear in a picture of its own, always 4.4 times as wide as tall (0x821B3F54, whatever the
// frame), and sub_82324AE8 lays all of it (0 to 1 across and down, sub_823242A0) on the rectangle of its camera: shares of
// the frame's width and height (its view's, by sub_824DB0F0: 424 x 96 of 1280 x 720). The same shares of a 21:9 frame are
// wider, of a 16:10 one taller, and the picture with them. Here it has its 16:9 size: the frame's height a wider frame
// shares with the 16:9, its width a taller one; its middle and its top at the same shares, as the rest of the race's HUD.
// The cockpit's glass, which shows the same picture on the car's model, is not drawn here.
REXCVAR_DEFINE_BOOL(pgr4_mirror_keep_shape, true, "PGR4",
                    "On a screen that is not 16:9, the rear-view mirror over the picture with its 16:9 size and shape; "
                    "off: stretched with the frame");
REX_EXTERN(__imp__sub_823242A0);
REX_HOOK_RAW(sub_823242A0) {
  constexpr uint32_t kFromMirror = 0x82324DD0;  // sub_82324AE8's return
  constexpr uint32_t kViews = 0x82AB61A0;       // the race's views: their laid out shares and the frame's size
  const float rows = float(pgr4::native::FfxSceneHeight());
  if (rows != 720.0f && uint32_t(ctx.lr) == kFromMirror) {
    const auto word = [base](uint32_t a) {
      return uint32_t(base[a]) << 24 | uint32_t(base[a + 1]) << 16 | uint32_t(base[a + 2]) << 8 | base[a + 3];
    };
    const auto share = [&word](uint32_t a) { return std::bit_cast<float>(word(a)); };
    const double was[4] = {ctx.f3.f64, ctx.f4.f64, ctx.f1.f64, ctx.f2.f64};  // left, top, width, height
    const int32_t across = int32_t(word(kViews + 0x33650)), down = int32_t(word(kViews + 0x33654));
    const uint32_t views = std::min(word(kViews + 0x3364C), 4u);
    bool found = false;
    for (uint32_t v = 0; v < views; ++v) {
      const uint32_t view = kViews + 0x33558 + 0x40 * v;
      if (!base[view + 8]) continue;  // a view without a mirror
      const float x = share(view + 16), wide = share(view + 24), high = share(view + 28);
      // The game's own size of it (whole pixels, to a multiple of 8), in this frame's width and in the 16:9's height.
      const int32_t width = int32_t(wide * float(across)) & ~7, height = int32_t(high * 720.0f) & ~7;
      if (int32_t(x * float(across)) != int32_t(was[0]) || width != int32_t(was[2]) || width <= 0 || height <= 0) continue;
      found = true;
      const bool on = REXCVAR_GET(pgr4_mirror_keep_shape);
      const double k = std::min(1.0, double(rows) / 720.0);  // the frame's pixels in one of the 16:9's
      const double now[4] = {was[0] + (was[2] - width * k) / 2, was[1], width * k, height * k};
      if (on) {
        ctx.f3.f64 = double(float(now[0]));
        ctx.f1.f64 = double(float(now[2]));
        ctx.f2.f64 = double(float(now[3]));
      }
      static int said = -1;  // development
      if (Probed() && said != int(on)) {
        said = int(on);
        REXLOG_INFO("PGR4 mirror: view {} of a {} x {} frame: {:.1f} {:.1f}, {:.1f} x {:.1f} (shape {:.3f}) -> {:.1f} "
                    "{:.1f}, {:.1f} x {:.1f} (shape {:.3f}){}",
                    v, across, down, was[0], was[1], was[2], was[3], was[2] / was[3], now[0], now[1], now[2], now[3],
                    now[2] / now[3], on ? "" : " (off: left as it was)");
      }
      break;
    }
    static bool lost = false;
    if (!found && !lost && Probed()) {
      lost = true;
      REXLOG_WARN("PGR4 mirror: FAULT, {:.1f} {:.1f}, {:.1f} x {:.1f} of a {} x {} frame is no view's: left as it was", was[0],
                  was[1], was[2], was[3], across, down);
    }
  }
  __imp__sub_823242A0(ctx, base);
}
