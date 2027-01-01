// Racing wheels (30/12/2026, Tazz: « implementation des volants », docs/audit_volants.md and
// docs/plan_volants.md, step 1): the game sees the player's wheel. Its force feedback: src/pgr4_wheel_force.cpp.
//
// The game has all a wheel needs: a controller whose capabilities say subtype 2 (sub_82310528) gets
// its own steering (sub_822E3DA8: power 1.75, no speed limit), its own reading of the axes
// (sub_82310F60: no dead zone) and its own keys (layout 2000: shifting on RB and LB, the handbrake on
// A, the taunt on B). SDL never calls a wheel a gamepad (SDL_IsJoystickWheel), so none reached it.
// Here: an input driver beside the SDK's, over DirectInput, which gives each wheel to the game as the
// console's: the steering on the left stick's X, the accelerator on RT, the brake on LT.
//
// What is plugged and what it says: src/wheel_input.h, the launcher's too.
#include "pgr4_pad_taunt.h"
#include "pgr4_wheel.h"
#include "pgr4_wheel_drive.h"
#include "pgr4_wheel_force.h"
#include "pgr4_wheel_menus.h"
#include "pgr4_wheel_setup.h"
#include "pgr4_wheel_steer.h"
#include "wheel_input.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <chrono>
#include <climits>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <mutex>
#include <optional>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

#include <fmt/format.h>
#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/input/input_driver.h>
#include <rex/input/state_merge.h>
#include <rex/logging.h>
#include <rex/runtime.h>
#include <rex/system/xmemory.h>

REXCVAR_DEFINE_BOOL(pgr4_wheel, true, "PGR4",
                    "Racing wheels given to the game as the Xbox 360's wheel (off when the game "
                    "starts: none looked for; turned off later: as if unplugged)");
REXCVAR_DEFINE_BOOL(pgr4_wheel_keys, true, "PGR4",
                    "A wheel that takes a controller's place during the game gets the wheel's keys at "
                    "once, and a controller that takes a wheel's gets its own back");
REXCVAR_DEFINE_BOOL(pgr4_wheel_layout_locked, true, "PGR4",
                    "A wheel always has the game's own keys for wheels (its configuration 2000), the only "
                    "one the options offer it: its keys are chosen in the launcher (off: every configuration "
                    "of the game's, as the player's profile keeps)");
REXCVAR_DEFINE_BOOL(pgr4_wheel_lever_back_up, true, "PGR4",
                    "The wheel's gear lever: pulled back shifts up, pushed forward shifts down (off: "
                    "the other way round)");

REXCVAR_DEFINE_BOOL(pgr4_wheel_axes_apart, true, "PGR4",
                    "A wheel's pedal is let go until the wheel has sent it, even once its steering has been (off: from "
                    "the wheel's first report on, a pedal it has not sent yet is half pressed)");
REXCVAR_DEFINE_BOOL(pgr4_wheel_menu_keys, true, "PGR4",
                    "A wheel's keys for the menus, as the player set them, are those of every screen but the race "
                    "itself, not paused (off: the race's keys everywhere)");

REXCVAR_DEFINE_BOOL(pgr4_wheel_icons, true, "PGR4",
                    "A wheel whose buttons have the PlayStation's names shows their icons, as the launcher does (off: "
                    "the icons of the first controller that is no wheel, the Xbox's without one)");

REXCVAR_DEFINE_INT32(pgr4_wheel_gears, -1, "PGR4",
                     "The gears of the wheel's test track, chosen there (BACK) or in the game since: 0 automatic, 1 by "
                     "hand; -1: never chosen (by hand there, the game's as they are)");
REXCVAR_DEFINE_BOOL(pgr4_wheel_gears_new, false, "PGR4",
                    "They were chosen on the test track, and the player's profile is to have them at the game's next "
                    "start (set by the game)");

REXCVAR_DEFINE_BOOL(pgr4_wheel_shown_held, true, "PGR4",
                    "A car the player drives with a wheel: the steering wheel and the hands shown in it are where the "
                    "player holds theirs (off: they follow its front wheels, behind by the time the game's animation "
                    "has for a pad)");
REXCVAR_DEFINE_BOOL(pgr4_wheel_shown_start, true, "PGR4",
                    "... and before the green light of a standing start, where the game holds the car's steering straight "
                    "(off: straight until then)");
REXCVAR_DEFINE_BOOL(pgr4_wheel_shown_digits, true, "PGR4",
                    "... with all the wheel's digits after a step of the physics too, where the game has it as it keeps it for "
                    "the replay (off: up to 1.3 degrees from one frame to the next, above 60 FPS)");
REXCVAR_DEFINE_BOOL(pgr4_wheel_shown_probe_each, false, "PGR4",
                    "Development, with a capture folder: a line each frame of what the shown steering wheel follows");

bool Pgr4DrivingScreen();  // src/pgr4_menu.cpp
void Pgr4ToggleCockpitGauge();  // src/pgr4_hooks.cpp
void Pgr4KeepCockpitGauge();
void Pgr4SaveMenuSetting(const char* key, const std::string& value);
bool Pgr4P2Probe();  // src/pgr4_profile.cpp: development, with a capture folder
bool Pgr4PadKept(uint32_t place);  // ... this place's controller is kept from the game until let go

using namespace rex;         // X_RESULT and the like
using namespace rex::input;  // DeviceId, X_INPUT_STATE...

using pgr4::wheel::Clock;
using pgr4::wheel::Control;
using pgr4::wheel::Pad;
using pgr4::wheel::Source;
using pgr4::wheel::Wheel;
using pgr4::wheel::WheelPtr;

namespace {
double MsSince(Clock::time_point from) {
  return std::chrono::duration<double, std::milli>(Clock::now() - from).count();
}

// Whether the race's keys are those that count: its screen, not paused (sub_82311A70, below).
std::atomic<bool> g_driving{false};

constexpr uint64_t kFirstId = kPgr4WheelIds;

class WheelDriver final : public InputDriver {
 public:
  WheelDriver() : InputDriver(nullptr, 0) {}
  ~WheelDriver() override;

  X_STATUS Setup() override;
  void OnWindowAvailable(rex::ui::Window* window) override { Pgr4KeyboardAttach(window); }
  void EnumerateDevices(std::vector<DeviceInfo>& out) override;
  X_RESULT GetDeviceState(DeviceId id, X_INPUT_STATE* out_state) override;
  X_RESULT GetDeviceCapabilities(DeviceId id, uint32_t flags, X_INPUT_CAPABILITIES* out_caps) override;
  // A wheel has no vibration motors: the game's is taken and dropped (its shocks and kerbs are in the
  // force feedback, which the game computes on its own).
  X_RESULT SetDeviceVibration(DeviceId id, X_INPUT_VIBRATION*) override {
    return Find(id) ? X_ERROR_SUCCESS : X_ERROR_DEVICE_NOT_CONNECTED;
  }
  // PGR4 does not import XamInputGetKeystroke.
  X_RESULT GetDeviceKeystroke(DeviceId id, uint32_t, X_INPUT_KEYSTROKE*) override {
    return Find(id) ? X_ERROR_EMPTY : X_ERROR_DEVICE_NOT_CONNECTED;
  }

  // The wheel among a place's devices, as the SDK would ask it.
  Pgr4ForceWheel At(uint32_t place) const;
  void KeepFromSdl() const { wheels_.KeepFromSdl(); }
  bool InFront() const { return is_active(); }
  pgr4::wheel::Wheels* All() { return REXCVAR_GET(pgr4_wheel) ? &wheels_ : nullptr; }
  std::vector<WheelPtr> GivenWheels() const {
    return REXCVAR_GET(pgr4_wheel) ? wheels_.Given() : std::vector<WheelPtr>();
  }
  // A wheel in use has the PlayStation's names on its buttons: looked at again as the wheels change.
  bool PlayStation() {
    if (const uint32_t now = Changes() + 1; names_of_ != now) {
      names_ = pgr4::wheel::PlayStationKeys(GivenWheels());
      names_of_ = now;
    }
    return names_;
  }
  // Changes with the wheels plugged and the switch.
  uint32_t Changes() const { return wheels_.Changes() * 2 + (REXCVAR_GET(pgr4_wheel) ? 1 : 0); }

 private:
  WheelPtr Find(DeviceId id) const {
    return REXCVAR_GET(pgr4_wheel) && uint64_t(id) > kFirstId ? wheels_.Find(uint64_t(id) - kFirstId) : nullptr;
  }

  bool names_ = false;
  uint32_t names_of_ = 0;
  pgr4::wheel::Wheels wheels_{[](bool warning, const std::string& line) {
    if (warning) {
      REXLOG_WARN("{}", line);
    } else {
      REXLOG_INFO("{}", line);
    }
  }};
};

std::atomic<WheelDriver*> g_driver{nullptr};
thread_local uint64_t g_asked = 0;  // the last of ours whose capabilities the SDK asked for on this thread

WheelDriver::~WheelDriver() {
  g_driver = nullptr;
  Pgr4WheelsClose();
}

// The wheels already plugged are known before SDL starts (KeepFromSdl), unless another device's driver
// keeps DirectInput waiting: the game does not wait for it.
X_STATUS WheelDriver::Setup() {
  wheels_.SettingsIn(Pgr4WheelsFile());
  if (!wheels_.Start(3000)) return X_STATUS_UNSUCCESSFUL;
  g_driver = this;
  return X_STATUS_SUCCESS;
}

void WheelDriver::EnumerateDevices(std::vector<DeviceInfo>& out) {
  for (const WheelPtr& w : GivenWheels()) {
    DeviceInfo info;
    info.id = DeviceId(kFirstId + w->id);
    info.name = w->name;
    info.guid = w->guid;
    info.subtype = XINPUT_DEVSUBTYPE_WHEEL;
    info.guide_presses = w->guide_presses.load(std::memory_order_relaxed);
    out.push_back(std::move(info));
  }
}

X_RESULT WheelDriver::GetDeviceState(DeviceId id, X_INPUT_STATE* out_state) {
  const WheelPtr w = Find(id);
  if (!w) return X_ERROR_DEVICE_NOT_CONNECTED;
  wheels_.Ask();
  // Without the game's window in front: nothing touched, as SDL's driver answers.
  const bool active = is_active();
  const bool racing = g_driving.load(std::memory_order_relaxed);
  const bool driving = (racing || !REXCVAR_GET(pgr4_wheel_menu_keys)) && !Pgr4WheelOptionsOpen();
  pgr4::wheel::g_axes_apart = REXCVAR_GET(pgr4_wheel_axes_apart);
  // On the test track the options open, the one being set alone, as it is read there (src/pgr4_wheel_setup.cpp).
  const bool track = Pgr4WheelTrack();
  Pad now = track    ? Pgr4WheelTrackPad(w.get())
            : active ? w->Read(REXCVAR_GET(pgr4_wheel_lever_back_up), driving)
                     : Pad{};
  now.steering = Pgr4WheelScaled(now.steering, w->scale.load(std::memory_order_relaxed));
  // Player 1's controller and keyboard beside it, where they lead the menus (src/pgr4_wheel_menus.cpp): their buttons as
  // its own; a stick's ways too for our window over the race, which knows no stick.
  const X_INPUT_GAMEPAD beside = active ? Pgr4MenusFor(w.get()) : X_INPUT_GAMEPAD{};
  now.buttons |= uint16_t(uint16_t(beside.buttons) & ~pgr4::wheel::kOurs) | (Pgr4WheelOptionsOpen() ? Pgr4StickWays(beside) : 0);
  uint32_t pressed = 0;
  {
    std::lock_guard lock(w->mutex);
    // The key that closed the options over the race, and what else was held then: nothing for the game until let go.
    if (const uint32_t closed = Pgr4WheelOptionsClosed(); std::exchange(w->let_go, closed) != closed) w->turn.held = ~0u;
    if (!track) now.buttons = uint16_t(w->turn.Of(now.buttons, driving));
    pressed = now.buttons & ~w->keys;
    w->keys = now.buttons;
  }
  // The cockpit's gauge shown or not, by a key of its own: as it goes down, over the race alone.
  if (pressed & pgr4::wheel::kShowGauge && racing) Pgr4ToggleCockpitGauge();
  const bool taken = !track && Pgr4WheelOptionsTake(wheels_, w, pressed, now.buttons, racing, active);
  if (taken) now = {};
  // Their sticks and triggers in the menus alone: over the race, those are the wheel's.
  X_INPUT_STATE sticks = {};
  if (!taken && !racing && !track) {
    sticks.gamepad.thumb_lx = now.steering;
    sticks.gamepad.left_trigger = now.brake;
    sticks.gamepad.right_trigger = now.accelerator;
    MergeInto(sticks, X_INPUT_STATE{.packet_number = 0u, .gamepad = beside});
    now.steering = sticks.gamepad.thumb_lx;
    now.brake = sticks.gamepad.left_trigger;
    now.accelerator = sticks.gamepad.right_trigger;
  }
  std::lock_guard lock(w->mutex);
  w->active = active;
  if (!(now == w->last) || sticks.gamepad.thumb_ly || sticks.gamepad.thumb_rx || sticks.gamepad.thumb_ry) {
    ++w->packet;
    w->last = now;
  }
  w->history[w->reads++ % w->history.size()] = now;
  if (w->fresh) {
    w->fresh = false;
    w->wait_max_ms = std::max(w->wait_max_ms, MsSince(w->moved_at));
  }
  if (!out_state) return X_ERROR_SUCCESS;
  std::memset(out_state, 0, sizeof(*out_state));
  out_state->packet_number = w->packet;
  X_INPUT_GAMEPAD& pad = out_state->gamepad;
  pad.buttons = uint16_t(now.buttons & ~pgr4::wheel::kOurs);
  pad.left_trigger = now.brake;
  pad.right_trigger = now.accelerator;
  pad.thumb_lx = now.steering;
  pad.thumb_ly = sticks.gamepad.thumb_ly;
  pad.thumb_rx = sticks.gamepad.thumb_rx;
  pad.thumb_ry = sticks.gamepad.thumb_ry;
  return X_ERROR_SUCCESS;
}

X_RESULT WheelDriver::GetDeviceCapabilities(DeviceId id, uint32_t, X_INPUT_CAPABILITIES* out_caps) {
  if (!out_caps) return X_ERROR_BAD_ARGUMENTS;
  const WheelPtr w = Find(id);
  if (!w) return X_ERROR_DEVICE_NOT_CONNECTED;
  g_asked = uint64_t(id);
  // Subtype 2 is all the game looks at (sub_82310528). Whether it has a motor the game asks otherwise
  // (sub_826A4500, src/pgr4_wheel_force.cpp).
  std::memset(out_caps, 0, sizeof(*out_caps));
  out_caps->type = XINPUT_DEVTYPE_GAMEPAD;
  out_caps->sub_type = XINPUT_DEVSUBTYPE_WHEEL;
  if (w->hats.empty()) out_caps->flags = uint16_t(X_INPUT_CAPS_NO_NAVIGATION);
  uint32_t buttons = w->hats.empty() ? 0u : 0xFu;
  for (const Control& b : w->buttons) buttons |= b.button;
  out_caps->gamepad.buttons = uint16_t(buttons);
  out_caps->gamepad.left_trigger = out_caps->gamepad.right_trigger = 0xFF;
  out_caps->gamepad.thumb_lx = int16_t(-1);
  return X_ERROR_SUCCESS;
}
}  // namespace

// The SDK says no device's place: the one it asks for a place's capabilities is the one in the player's hands there.
Pgr4ForceWheel WheelDriver::At(uint32_t place) const {
  auto* const runtime = rex::Runtime::instance();
  auto* const input = runtime ? static_cast<InputSystem*>(runtime->input_system()) : nullptr;
  X_INPUT_CAPABILITIES caps = {};
  g_asked = 0;
  if (!input || input->GetCapabilities(place, 0, &caps) != X_ERROR_SUCCESS || !g_asked) return {};
  return {Find(DeviceId(g_asked)), wheels_.Window(), is_active()};
}
Pgr4ForceWheel Pgr4WheelAt(uint32_t place) {
  const WheelDriver* const driver = g_driver.load(std::memory_order_acquire);
  return driver ? driver->At(place) : Pgr4ForceWheel();
}

bool Pgr4WheelsInFront() {
  const WheelDriver* const driver = g_driver.load(std::memory_order_acquire);
  return driver && driver->InFront();
}

pgr4::wheel::Wheels* Pgr4Wheels() {
  WheelDriver* const driver = g_driver.load(std::memory_order_acquire);
  return driver ? driver->All() : nullptr;
}

void Pgr4WheelsClose() {
  Pgr4WheelForcesEnd();
  Pgr4KeepCockpitGauge();  // from the race: not written yet
}

std::filesystem::path Pgr4WheelsFile() {
  wchar_t exe[MAX_PATH] = {};
  GetModuleFileNameW(nullptr, exe, MAX_PATH);
  return std::filesystem::path(exe).parent_path() / pgr4::wheel::kSettingsFile;
}

std::unique_ptr<rex::system::IInputSystem> Pgr4MakeInput(bool tool_mode) {
  std::unique_ptr<WheelDriver> wheels;
  if (!tool_mode && REXCVAR_GET(pgr4_wheel)) {
    wheels = std::make_unique<WheelDriver>();
    if (wheels->Setup() == X_STATUS_SUCCESS)
      wheels->KeepFromSdl();
    else
      wheels.reset();
  }
  auto input = CreateDefaultInputSystem(tool_mode);
  if (input && wheels) input->AddDriver(std::move(wheels));
  // Local change (01/01/2027): the SDK's own places (SlotAssignment), which say which controllers there are.
  if (input && !tool_mode) static_cast<InputSystem*>(input.get())->SetDeviceAssignment(Pgr4MenusPlaces());
  return input;
}

// ---------------------------------------------------------------------------------------------------
// The game's side.
//
// The game takes a controller's keys from the player's profile, which keeps one choice for the pad and
// one for the wheel (sub_82650118), when the profile comes in, when player 2 does, and in the options
// (sub_825E63E8, sub_825E2010, sub_825E3F88): not when a controller is plugged (sub_82310528). A
// wheel plugged after the title screen would keep the pad's keys, and a pad after a wheel the
// wheel's. Here they follow the kind of controller, and only when that kind changes: a pad after a
// pad goes through the game's code alone.
//
// Which keys (Tazz, 30/12/2026: « on bloque le jeu sur tjs la config 2000 »): a wheel's controls are
// chosen in the launcher (src/pgr4_wheel_setup.cpp), each standing for a button of the console's wheel, so
// the game keeps one layout for wheels, its own default, 2000 (sub_82650118 and sub_826500B0 take it for
// "none chosen"). Said where the game asks for a player's choice (sub_82650118), given where it gives a
// place its keys (sub_82311C20), and alone in the list its options show (sub_825C88A8, called by
// Options\Controllers.lua alone).
REX_EXTERN(sub_82650118);  // (player, wheel): the layout the player chose for it
namespace {
constexpr uint32_t kInput = 0x82A90680, kInputBytes = 0x760;  // the four places, the first at +0x14
constexpr uint32_t kPlaces = kInput + 0x14, kKind = 0x685;    // its capabilities' subtype
constexpr uint32_t kPlayers = 0x82BFE2B0, kPlayerBytes = 0x22AA0, kPlayerPlace = 0x50;
constexpr uint32_t kFirstPlayer = 0x82C88E50, kSecondPlayer = 0x82C88E54;  // indexes, -1 without
constexpr uint32_t kProfile = 0x82C88E58;  // the player whose options are shown
constexpr uint32_t kLayouts = 0x82B5886C, kLayoutCount = 0x82B58874;       // sub_82311C20's
constexpr int32_t kWheelLayout = 2000;

uint32_t Be32(const uint8_t* base, uint32_t a) { return rex::memory::load_and_swap<uint32_t>(base + a); }
int32_t Be16(const uint8_t* base, uint32_t a) {
  return int16_t(rex::memory::load_and_swap<uint16_t>(base + a));
}
float BeF(const uint8_t* base, uint32_t a) { return std::bit_cast<float>(Be32(base, a)); }

struct Keys {
  int32_t layout = -1;  // none yet
  bool wheel = false;   // the kind of controller it was taken for
};
Keys g_keys[4];
std::atomic<bool> g_place_wheel[4];

// Where the game's list of layouts has this one, 0 if nowhere.
uint32_t LayoutAt(const uint8_t* base, int32_t layout) {
  const uint32_t list = Be32(base, kLayouts), count = Be32(base, kLayoutCount);
  for (uint32_t i = 0; list && i < count; ++i)
    if (int32_t(Be32(base, Be32(base, list + 4 * i) + 4)) == layout) return list + 4 * i;
  return 0;
}
bool LayoutExists(const uint8_t* base, int32_t layout) { return LayoutAt(base, layout) != 0; }
bool KindIsWheel(const uint8_t* base, uint32_t place) { return base[kPlaces + place * kInputBytes + kKind] == 2; }
bool LayoutLocked(const uint8_t* base) {
  return REXCVAR_GET(pgr4_wheel_layout_locked) && LayoutExists(base, kWheelLayout);
}
// The player whose controller is at this place, or -1.
int PlayerAt(const uint8_t* base, uint32_t place) {
  for (const uint32_t who : {kFirstPlayer, kSecondPlayer}) {
    const uint32_t index = Be32(base, who);
    if (index < 4 && base[kPlayers + index * kPlayerBytes + kPlayerPlace] == place) return int(index);
  }
  return -1;
}
}  // namespace

int Pgr4PlayerAt(const uint8_t* base, uint32_t place) { return PlayerAt(base, place); }

bool Pgr4PlaceIsWheel(int place) {
  return place >= 0 && place < 4 && REXCVAR_GET(pgr4_wheel) &&
         g_place_wheel[place].load(std::memory_order_relaxed);
}

namespace {
std::atomic<bool> g_playstation_wheel{false};
}
bool Pgr4PlayStationIcons() {
  if (Pgr4MenusPadIcons()) return rex::input::PlayStationLayout();  // the controller that leads the menus
  return rex::input::PlayStationLayout() ||
         (REXCVAR_GET(pgr4_wheel_icons) && g_playstation_wheel.load(std::memory_order_relaxed));
}

REX_EXTERN(__imp__sub_82650118);
REX_HOOK_RAW(sub_82650118) {
  const bool wheel = ctx.r4.u8 != 0;
  __imp__sub_82650118(ctx, base);
  if (wheel && LayoutLocked(base)) ctx.r3.s64 = kWheelLayout;
}

// (the script's state): a table of every layout, its name and its id.
REX_EXTERN(__imp__sub_825C88A8);
REX_HOOK_RAW(sub_825C88A8) {
  const uint32_t player = Be32(base, kProfile);
  const uint32_t place = player < 4 ? base[kPlayers + player * kPlayerBytes + kPlayerPlace] : 4;
  const bool only = place < 4 && KindIsWheel(base, place) && LayoutLocked(base);
  if (!only) {
    __imp__sub_825C88A8(ctx, base);
    return;
  }
  // The list and the scripts are the same thread's: it is one long for this call alone.
  const uint32_t list = Be32(base, kLayouts), count = Be32(base, kLayoutCount);
  rex::memory::store_and_swap<uint32_t>(base + kLayouts, LayoutAt(base, kWheelLayout));
  rex::memory::store_and_swap<uint32_t>(base + kLayoutCount, 1);
  __imp__sub_825C88A8(ctx, base);
  rex::memory::store_and_swap<uint32_t>(base + kLayouts, list);
  rex::memory::store_and_swap<uint32_t>(base + kLayoutCount, count);
  REXLOG_INFO("PGR4 wheel: the options show the keys {} alone, of {}", kWheelLayout, count);
}

REX_EXTERN(__imp__sub_82311C20);
REX_HOOK_RAW(sub_82311C20) {
  const uint32_t input = ctx.r3.u32, place = ctx.r4.u32;
  if (input == kInput && place < 4 && KindIsWheel(base, place) && LayoutLocked(base)) ctx.r5.s64 = kWheelLayout;
  const int32_t layout = ctx.r5.s32;
  __imp__sub_82311C20(ctx, base);
  if (input == kInput && place < 4)
    g_keys[place] = {layout, KindIsWheel(base, place)};
}

REX_EXTERN(__imp__sub_82310528);
REX_HOOK_RAW(sub_82310528) {
  const uint32_t pad = ctx.r3.u32, place = ctx.r4.u32;
  __imp__sub_82310528(ctx, base);
  if (place >= 4 || pad != kPlaces + place * kInputBytes) return;
  const bool wheel = base[pad + kKind] == 2;
  const Keys keys = g_keys[place];
  if (keys.layout < 0 || keys.wheel == wheel || !REXCVAR_GET(pgr4_wheel_keys)) return;
  const int player = PlayerAt(base, place);
  if (player < 0) return;
  const PPCContext saved = ctx;
  ctx.r3.u64 = kPlayers + uint32_t(player) * kPlayerBytes;
  ctx.r4.u64 = wheel ? 1 : 0;
  sub_82650118(ctx, base);
  const int32_t layout = ctx.r3.s32;
  ctx = saved;
  if (!LayoutExists(base, layout)) {
    REXLOG_WARN("PGR4 wheel: no keys {} in the game: place {} keeps {}", layout, place + 1, keys.layout);
    return;
  }
  ctx.r3.u64 = kInput;
  ctx.r4.u64 = place;
  ctx.r5.u64 = uint32_t(layout);
  sub_82311C20(ctx, base);
  ctx = saved;
  REXLOG_INFO("PGR4 wheel: place {}'s keys {} -> {} (a {} took the place)", place + 1, keys.layout, layout,
              wheel ? "wheel" : "controller");
}

// ---------------------------------------------------------------------------------------------------
// Development: the wheel's whole way in values, once a second while it moves: what the wheel sent, what
// the game was given, what it stored, what the vehicle took and where its front wheels are. Each
// part is computed again on its own and compared; a difference is a FAULT.
namespace {
struct Range {
  float low = 1e9f, high = -1e9f;
  void Take(float v) { low = std::min(low, v), high = std::max(high, v); }
};
struct Vehicle {  // on the physics' thread, read by the controllers'
  uint32_t address = 0, steps = 0, angle_bad = 0;
  float steering = 0, limit = 0;
  uint8_t up = 0, down = 0, handbrake = 0, wheel = 0, forces = 0;
  bool bike = false;
  Range steered, turned, accelerated, braked;
};
std::mutex g_vehicle_mutex;
Vehicle g_vehicle;
struct PlaceProbe {
  Range stored;
  uint32_t frames = 0, unlike = 0, unlike_row = 0, unlike_row_max = 0, vehicle_frames = 0, vehicle_unlike = 0;
};
PlaceProbe g_probe[4];
Clock::time_point g_probe_at{};
uint32_t g_places_unlike = 0;

bool Near(float a, float b, float d) { return std::fabs(a - b) <= d; }
}  // namespace

// The game's own formulas (sub_82310F60).
bool Pgr4PlaceHas(const uint8_t* base, uint32_t place, int16_t steering, uint8_t accelerator, uint8_t brake) {
  const uint32_t pad = kPlaces + place * kInputBytes;
  const float x = (float(steering) + 0.5f) / 32767.5f;
  return Near(BeF(base, pad + 0x424), x, 1e-5f) && base[pad + 0x6B8] == brake && base[pad + 0x6B9] == accelerator &&
         Near(float(base[pad + 0x6BB]) - float(base[pad + 0x6BA]), x * 255.0f, 1.01f);
}
int Pgr4PlaceKeys(int place) { return place >= 0 && place < 4 ? g_keys[place].layout : -1; }

namespace {
bool WheelAt(const uint8_t* base, uint32_t place) {
  const uint32_t pad = kPlaces + place * kInputBytes;
  return base[pad + kKind] == 2 && (base[pad + 0xD8] & 0x20);  // plugged
}

// Before the game reads its controllers again: the vehicle still has what it took from the last read.
void ProbeVehicle(const uint8_t* base) {
  std::lock_guard lock(g_vehicle_mutex);
  if (!g_vehicle.steps) return;
  for (uint32_t p = 0; p < 4; ++p) {
    if (!WheelAt(base, p)) continue;
    const uint32_t pad = kPlaces + p * kInputBytes;
    // The stick's left and right, a byte each: a car takes left minus right (sub_822DC420), a bike the
    // other way round (sub_822F9D70).
    const float left = float(base[pad + 0x6BA]) / 255.0f, right = float(base[pad + 0x6BB]) / 255.0f;
    ++g_probe[p].vehicle_frames;
    if (!Near(g_vehicle.steering, g_vehicle.bike ? right - left : left - right, 0.6f / 255.0f))
      ++g_probe[p].vehicle_unlike;
  }
}

void ProbePlaces(const uint8_t* base, const std::vector<WheelPtr>& wheels) {
  for (uint32_t p = 0; p < 4; ++p) {
    PlaceProbe& q = g_probe[p];
    if (!WheelAt(base, p)) {
      q = {};
      continue;
    }
    const uint32_t pad = kPlaces + p * kInputBytes;
    ++q.frames;
    const float stored = BeF(base, pad + 0x424);
    q.stored.Take(stored);
    bool like = Pgr4PadKept(p);  // one of the last states given
    for (const WheelPtr& w : wheels) {
      std::lock_guard lock(w->mutex);
      for (const Pad& g : w->history) like |= Pgr4PlaceHas(base, p, g.steering, g.accelerator, g.brake);
    }
    q.unlike += !like;
    q.unlike_row = like ? 0 : q.unlike_row + 1;
    q.unlike_row_max = std::max(q.unlike_row_max, q.unlike_row);
  }
}

void ProbeLines(const uint8_t* base, const std::vector<WheelPtr>& wheels) {
  std::string faults, text;
  const auto fault = [&](const std::string& what) { faults += (faults.empty() ? "" : "; ") + what; };
  bool moved = false;
  for (const WheelPtr& w : wheels) {
    std::lock_guard lock(w->mutex);
    for (int i = 0; i < 3; ++i) moved |= w->low[i] < w->high[i];
    text += fmt::format("[{}] sent: steering {}..{}, accelerator {}..{}, brake {}..{}, reported {}; {} signals, {} "
                        "failures, acquired again {}; given {} times, up to {:.1f} ms after it moved: steering {}, "
                        "accelerator {}, brake {}, buttons {:04X} ({}, {:04X} still held), window {}",
                        w->name, w->low[0], w->high[0], w->low[1], w->high[1], w->low[2], w->high[2], w->reported,
                        w->signals, w->failures, w->acquired_again, w->reads, w->wait_max_ms, w->last.steering,
                        w->last.accelerator, w->last.brake, w->last.buttons,
                        w->turn.driving ? "the race's keys" : "the menus' keys", w->turn.held,
                        w->active ? "in front" : "not in front");
    if (w->reported && !w->seen_released[0]) fault("the accelerator never let go since the first report");
    if (w->reported && !w->seen_released[1]) fault("the brake never let go since the first report");
    for (int i = 0; i < 3; ++i)
      if (w->low[i] <= w->high[i] && (w->low[i] < pgr4::wheel::kAxisLow || w->high[i] > pgr4::wheel::kAxisHigh))
        fault(fmt::format("axis {} out of its range", i));
    w->reads = w->signals = w->failures = w->acquired_again = 0;
    w->wait_max_ms = 0.0;
    for (int i = 0; i < 3; ++i) {  // from where they are now; another device's axes have none here (ReadWheel)
      const Wheel::Bound& b = w->bound[size_t(i)];
      w->low[i] = w->high[i] = b.kind == Source::kAxis && !b.device ? w->Axis(b.offset) : 0;
    }
  }
  size_t places = 0;
  for (uint32_t p = 0; p < 4; ++p) {
    PlaceProbe& q = g_probe[p];
    if (!q.frames) continue;
    ++places;
    const uint32_t pad = kPlaces + p * kInputBytes;
    const int player = PlayerAt(base, p);
    int32_t wanted = -1;
    if (player >= 0) {  // sub_82650118, for a wheel
      const uint32_t at = kPlayers + uint32_t(player) * kPlayerBytes;
      wanted = Be16(base, at + 0x20546);
      if (wanted == kWheelLayout) wanted = Be16(base, at + 0x22A9C);
      if (LayoutLocked(base)) wanted = kWheelLayout;
    }
    const Keys keys = g_keys[p];
    text += fmt::format(" | place {}: {} frames ({} not as given), flags {:02X}, stored steering {:.4f}..{:.4f}, now "
                        "{:.4f} (bytes {} {}), accelerator {}, brake {}, buttons {:07X}; player {}, keys {} (the "
                        "player's: {})",
                        p + 1, q.frames, q.unlike, base[pad + 0xD8], q.stored.low, q.stored.high,
                        BeF(base, pad + 0x424), base[pad + 0x6BA], base[pad + 0x6BB], base[pad + 0x6B9],
                        base[pad + 0x6B8], Be32(base, pad + 0x6A0), player + 1, keys.layout, wanted);
    if (q.vehicle_frames)
      text += fmt::format("; its vehicle steered otherwise in {} of {} frames", q.vehicle_unlike, q.vehicle_frames);
    if (q.unlike_row_max > 2)
      fault(fmt::format("place {} not as given in {} frames in a row", p + 1, q.unlike_row_max));
    if (keys.layout >= 0 && player >= 0) {
      if (!keys.wheel) fault(fmt::format("place {} has a pad's keys", p + 1));
      else if (keys.layout != wanted) fault(fmt::format("place {} has keys {}, not {}", p + 1, keys.layout, wanted));
    }
    if (!Pgr4PlaceIsWheel(int(p))) fault(fmt::format("place {} not known as a wheel", p + 1));
    q = {};
  }
  // The game takes a new controller at its next update: twice in a row is no longer that.
  g_places_unlike = places == wheels.size() ? 0 : g_places_unlike + 1;
  if (g_places_unlike > 1) fault(fmt::format("{} wheels given, the game has {}", wheels.size(), places));
  {
    std::lock_guard lock(g_vehicle_mutex);
    Vehicle& v = g_vehicle;
    if (v.steps) {
      moved = true;
      text += fmt::format(" | {} {:08X}: {} steps, wheel {}, forces {}, steering {:.4f}..{:.4f}, accelerator "
                          "{:.3f}..{:.3f}, brake {:.3f}..{:.3f}, up {} down {} handbrake {}",
                          v.bike ? "bike" : "car", v.address, v.steps, v.wheel, v.forces, v.steered.low,
                          v.steered.high, v.accelerated.low, v.accelerated.high, v.braked.low, v.braked.high, v.up,
                          v.down, v.handbrake);
      if (!v.bike) {
        text += fmt::format(", front wheels {:.4f}..{:.4f} rad of {:.4f}", v.turned.low, v.turned.high, v.limit);
        if (v.angle_bad) fault(fmt::format("front wheels past their limit in {} steps", v.angle_bad));
      }
    }
    v = {};
  }
  if (moved || !faults.empty())
    REXLOG_INFO("PGR4 wheel probe: {}: {}", text, faults.empty() ? "OK" : "FAULT: " + faults);
}
}  // namespace

void Pgr4WheelBikeStep(const uint8_t* base, uint32_t bike, int32_t place) {
  if (Be32(base, bike + 0x14) == 0) Pgr4WheelRides(uint32_t(place), true);
  if (!g_driver.load(std::memory_order_relaxed) || !Pgr4PlaceIsWheel(place) || !Pgr4P2Probe()) return;
  std::lock_guard lock(g_vehicle_mutex);
  Vehicle& v = g_vehicle;
  v.address = bike, v.bike = true, v.wheel = 1, ++v.steps;
  v.steering = BeF(base, bike + 0xC88);
  v.up = base[bike + 0xC9E], v.down = base[bike + 0xC9F];
  v.forces = base[bike + 0xCA0], v.handbrake = base[bike + 0xCA1];
  v.steered.Take(v.steering);
  v.accelerated.Take(BeF(base, bike + 0xC90));
  v.braked.Take(BeF(base, bike + 0xC94));
}

// The game asks what kind of controller a place has as it is plugged (sub_82310328, sub_82310528). Place
// 1 always answers, by the SDK's silent controller when there is none: a wheel plugged there after the
// start, or taken away, would never be seen as one. The game's own mask of the places whose controller
// changed (0x82A92414, a bit per place) has it take the place as unplugged and plugged again, as when
// the title screen's controller takes place 1 (src/pgr4_profile.cpp). Only when the kinds differ.
namespace {
constexpr uint32_t kChangedPlaces = 0x82A92414;
void PlugAgain(uint8_t* base, const WheelDriver& driver) {
  static uint32_t seen = 0;
  const uint32_t now = driver.Changes();
  if (now == seen) return;
  seen = now;
  auto* const runtime = rex::Runtime::instance();
  auto* const input = runtime ? static_cast<InputSystem*>(runtime->input_system()) : nullptr;
  for (uint32_t place = 0; input && place < 4; ++place) {
    X_INPUT_CAPABILITIES caps = {};
    const uint32_t pad = kPlaces + place * kInputBytes;
    if (!(base[pad + 0xD8] & 0x20) || input->GetCapabilities(place, 0, &caps) != X_ERROR_SUCCESS) continue;
    if (caps.sub_type != base[pad + kKind]) base[kChangedPlaces] |= uint8_t(1u << place);
  }
}
}  // namespace

// The gears chosen on the wheel's test track, which has a user folder of its own (Tazz, 30/12/2026: « ces choix doivent
// s'enregistrer et être appliqués directement quand on lance le jeu (un changement ensuite en jeu prend le dessus) »):
// pgr4.toml carries them to the player's profile, where the game has its transmission (ManualGears, a byte at
// + 0x2054E: Profile.SetOptionsVars, sub_825E2388, writes it, GetOptionsVars, sub_825E59E8, gives it to the race). Written
// there as the main menu opens, the profile read by then; once the game has saved it (sub_82652078, 0: done), it is the
// profile's own, as everything else of it. The player's own change of it, in either OPTIONS, comes first from then on.
namespace {
constexpr uint32_t kProfiles = 0x82BFE2B0, kProfileBytes = 0x22AA0, kProfileInUse = 0x82C88E50, kManualGears = 0x2054E;
std::atomic<uint32_t> g_gears_given{0};  // the profile that has them, not saved yet
std::atomic<bool> g_gears_saved{false};
uint32_t ProfileInUse(const uint8_t* base) {
  const uint32_t at = rex::memory::load_and_swap<uint32_t>(base + kProfileInUse);
  return at < 4 ? kProfiles + at * kProfileBytes : 0;
}
void GearsAreTheProfiles(int gears) {
  g_gears_given = 0;
  if (gears != REXCVAR_GET(pgr4_wheel_gears)) {
    REXCVAR_SET(pgr4_wheel_gears, gears);
    Pgr4SaveMenuSetting("pgr4_wheel_gears", std::to_string(gears));
  }
  if (REXCVAR_GET(pgr4_wheel_gears_new)) {
    REXCVAR_SET(pgr4_wheel_gears_new, false);
    Pgr4SaveMenuSetting("pgr4_wheel_gears_new", "false");
  }
}
}  // namespace
void Pgr4GiveWheelGears(uint8_t* base) {
  const int gears = REXCVAR_GET(pgr4_wheel_gears);
  const uint32_t profile = ProfileInUse(base);
  if (Pgr4WheelSetup() || !REXCVAR_GET(pgr4_wheel_gears_new) || gears < 0 || gears > 1 || !profile) return;
  uint8_t& manual = base[profile + kManualGears];
  REXLOG_INFO("PGR4 wheel: the test track's gears for the player's profile ({:08X}): ManualGears {} -> {}", profile, manual,
              gears);
  manual = uint8_t(gears);
  g_gears_given = profile;
}
void Pgr4KeepWheelGears() {
  if (!g_gears_saved.exchange(false)) return;
  GearsAreTheProfiles(REXCVAR_GET(pgr4_wheel_gears));
  REXLOG_INFO("PGR4 wheel: the test track's gears are saved with the player's profile");
}
REX_EXTERN(__imp__sub_825E2388);
REX_HOOK_RAW(sub_825E2388) {
  const uint32_t profile = Pgr4WheelSetup() || REXCVAR_GET(pgr4_wheel_gears) < 0 ? 0 : ProfileInUse(base);
  const uint8_t was = profile ? base[profile + kManualGears] : 0;
  __imp__sub_825E2388(ctx, base);
  if (!profile || base[profile + kManualGears] == was) return;
  GearsAreTheProfiles(base[profile + kManualGears] ? 1 : 0);
  REXLOG_INFO("PGR4 wheel: the player changed the gears in the game: ManualGears {} -> {}, the test track's too", was,
              base[profile + kManualGears]);
}
REX_EXTERN(__imp__sub_82652078);  // on the game's own thread for it, or the main one
REX_HOOK_RAW(sub_82652078) {
  const uint32_t profile = ctx.r3.u32;
  __imp__sub_82652078(ctx, base);
  if (ctx.r3.u32 == 0 && profile && g_gears_given.load() == profile) g_gears_saved = true;
}

// The four places read by the game, once a frame.
//
// The race's keys are for the race: its screens, not paused. Paused is what GothamSystem.PauseGame says
// (sub_824C1030: +0x3E of 0x82A235D8, 0 from the pause menu's opening to its end, an online race's too, whose
// time goes on), so a question asked over the race (src/pgr4_online_friends.cpp) has the menus' keys as well.
constexpr uint32_t kNotPaused = 0x82A235D8 + 0x3E;
REX_EXTERN(__imp__sub_82311A70);
REX_HOOK_RAW(sub_82311A70) {
  Pgr4PadTauntFrame(base);  // src/pgr4_pad_taunt.cpp
  WheelDriver* const driver = g_driver.load(std::memory_order_relaxed);
  std::array<WheelPtr, 4> places;
  if (driver) {
    PlugAgain(base, *driver);
    const bool driving = Pgr4DrivingScreen() && base[kNotPaused] != 0;
    const bool changed = g_driving.exchange(driving, std::memory_order_relaxed) != driving;
    if (changed && !driving) Pgr4KeepCockpitGauge();  // paused or over: pgr4.toml is not written while driving
    if (changed && Pgr4P2Probe())
      REXLOG_INFO("PGR4 wheel probe: {} (race screen {}, not paused {})",
                  driving ? "the race's keys" : "the menus' keys", Pgr4DrivingScreen(), base[kNotPaused]);
    // How far each wheel turns for the vehicle of its place, or for the menus.
    for (uint32_t p = 0; p < 4; ++p)
      if (g_place_wheel[p].load(std::memory_order_relaxed) && (places[p] = driver->At(p).wheel))
        places[p]->scale.store(Pgr4WheelTurn(p, driving).scale, std::memory_order_relaxed);
  }
  std::vector<WheelPtr> wheels;
  if (driver && Pgr4P2Probe()) wheels = driver->GivenWheels();
  if (!wheels.empty()) ProbeVehicle(base);
  __imp__sub_82311A70(ctx, base);
  Pgr4PadTauntProbe(base);
  // From the game's own byte: it takes the kind of a controller plugged later in sub_82310528, and of
  // those there as it starts in sub_82311AE8, which has its own copy of that code.
  for (uint32_t p = 0; p < 4; ++p) {
    const bool wheel = WheelAt(base, p);
    if (g_place_wheel[p].exchange(wheel, std::memory_order_relaxed) != wheel)
      REXLOG_INFO("PGR4 wheel: the game has {} at place {}", wheel ? "a wheel" : "no wheel any more", p + 1);
  }
  // The icons follow the first place's controller, as the SDK's own do.
  const bool names = Pgr4WheelTrack() ? Pgr4WheelSetupPlayStation()
                                      : WheelAt(base, 0) && (Pgr4WheelSetup() ? Pgr4WheelSetupPlayStation()
                                                                              : driver && driver->PlayStation());
  if (g_playstation_wheel.exchange(names, std::memory_order_relaxed) != names)
    REXLOG_INFO("PGR4 wheel: the first controller {} the PlayStation's button names; {} icons",
                names ? "is a wheel with" : "is no wheel with", Pgr4PlayStationIcons() ? "PlayStation" : "Xbox");
  // What the game has no place for: the gear lever, the clutch, the handbrake's way (src/pgr4_wheel_drive.cpp).
  for (uint32_t p = 0; p < 4; ++p) {
    std::optional<Pad> pad;
    if (places[p]) {
      std::lock_guard lock(places[p]->mutex);
      pad = places[p]->last;
    } else if (p == 0 && Pgr4WheelSetup()) {
      pad = Pgr4WheelSetupPad();
    }
    Pgr4WheelHands(p, pad ? &*pad : nullptr);
  }
  Pgr4WheelSetupProbe(base);
  Pgr4WheelOptionsFrame(base);
  Pgr4MenusProbe(base);
  Pgr4WheelForcesFrame(base);
  if (wheels.empty()) return;
  ProbePlaces(base, wheels);
  const auto now = Clock::now();
  if (now - g_probe_at < std::chrono::seconds(1)) return;
  g_probe_at = now;
  ProbeLines(base, wheels);
}

// (a car's steering: the car, its front wheels' angle at +4), each physics step.
REX_EXTERN(__imp__sub_822E3DA8);
REX_HOOK_RAW(sub_822E3DA8) {
  const uint32_t steering = ctx.r3.u32;
  Pgr4WheelSteersBefore(base, steering);
  __imp__sub_822E3DA8(ctx, base);
  Pgr4WheelSteersAfter(base, steering);
  const uint32_t car = Be32(base, steering);
  const uint32_t controls = car ? Be32(base, car + 0x328) : 0, data = car ? Be32(base, car + 0x324) : 0;
  if (!controls || !data || !base[controls + 0x14]) return;
  if (Be32(base, car + 0x10) == 0 && Be32(base, car + 0x14) == 0) Pgr4WheelRides(base[car + 0x24], false);
  if (!g_driver.load(std::memory_order_relaxed) || !Pgr4P2Probe()) return;
  std::lock_guard lock(g_vehicle_mutex);
  Vehicle& v = g_vehicle;
  v.address = car, v.bike = false, ++v.steps;
  v.steering = BeF(base, controls + 12), v.limit = BeF(base, data + 0x124);
  v.up = base[controls + 16], v.down = base[controls + 17], v.handbrake = base[controls + 18];
  v.wheel = base[controls + 20], v.forces = base[controls + 21];
  const float angle = BeF(base, steering + 4);
  v.angle_bad += !(std::fabs(angle) <= v.limit * 1.0001f);
  v.steered.Take(v.steering);
  v.turned.Take(angle);
  v.accelerated.Take(BeF(base, controls + 4));
  v.braked.Take(BeF(base, controls + 8));
}

// ---------------------------------------------------------------------------------------------------
// The steering wheel shown in a car, and its driver's hands (Tazz, 30/12/2026: « le mouvement du volant dans le
// jeu en vue cockpit ne suit pas exactement la vitesse de mon volant »).
//
// The game shows them by its driver's animation. sub_82484C60 gives it the front wheels' angle over their
// largest (the vehicle's +0x43C, sub_82445CB8's from the physics), and its steering node (AnimSteeringNode,
// sub_824AB168) goes toward it by 1 - e^(-the frame's time / SteeringSmoothTime), then turns the hands by the
// angle, SteeringRange at most, and gives it for the wheel (sub_82497070, read by sub_824840E0). That time is
// for a pad's stick: 0.2 s in the data, up to 99 degrees behind on the bench. Without it the wheel shown would
// jump at the end of a quick turn (90 degrees, then 60): with a wheel the front wheels go ahead of it, by three
// times its last step (sub_822E3DA8, PredictionFrames), and only as far as the tyres' grip. So what is shown is
// what is held, the share of its way the game took for this car (its controls' +0xC, left positive), over the
// same SteeringRange: both that angle and the one it comes from are put before the node runs, the first again
// after it, so that no other node of this driver and no other driver sees them.
//
// Whose: a car (+0x10 0) that a player's controller drives (+0x14 0, the place at +0x24: sub_822E2880) and
// that has the game's own mark of a wheel (its controls' +0x14). What the node is run with has the driver's
// body, the one sub_82484C60 wrote. Every other car's driver is the game's.
namespace {
constexpr uint32_t kSmoothTime = 0xCC, kRange = 0xC8, kNodeState = 0xEA;              // the node's
constexpr uint32_t kInputs = 0x74, kStates = 0x7C, kFrameTime = 0x84, kFrame = 0x88;  // what it is run with
constexpr uint32_t kSteeringInput = 0x2C;
constexpr uint32_t kStateShown = 0x170, kStateAngle = 0x184;

std::mutex g_drivers_mutex;
std::unordered_map<uint32_t, float> g_held;              // the drawn vehicles driven with a wheel: its place, -1 to 1
std::unordered_map<uint32_t, uint32_t> g_driver_bodies;  // their drivers' bodies
std::unordered_map<uint32_t, float> g_read;              // the cars held for the start: what the game read of the wheel

// Where the wheel of this driver's car is held.
std::optional<float> HeldBy(uint32_t body) {
  std::lock_guard lock(g_drivers_mutex);
  if (g_held.empty()) return {};
  const auto driver = g_driver_bodies.find(body);
  if (driver == g_driver_bodies.end()) return {};
  const auto held = g_held.find(driver->second);
  return held == g_held.end() ? std::nullopt : std::optional(held->second);
}

void PutF(uint8_t* base, uint32_t at, float v) {
  const uint32_t u = std::bit_cast<uint32_t>(v);
  for (int i = 0; i < 4; ++i) base[at + i] = uint8_t(u >> (24 - 8 * i));
}

// Development: what is held and what is shown, how far apart, and how long ago what is shown was held.
struct ShownProbe {
  struct Sample {
    double at;
    float held;
  };
  std::array<Sample, 256> last{};
  uint64_t samples = 0;
  double now = 0;
  uint32_t frames = 0;
  Range held, shown, wheels, time;
  float gap = 0, jump = 0, before = 0;  // jump: the shown one's farthest in a frame, held's own taken off
  float moved = 0;                      // the shown one's last move, degrees
  uint32_t backs = 0;                   // half a degree one way in a frame, and back in the next
  double late = 0;
  bool as_held = false;
  Clock::time_point said{};
};
std::mutex g_shown_mutex;
ShownProbe g_shown;

void ProbeShown(const uint8_t* base, uint32_t node, uint32_t run, uint32_t state, float held, bool as_held) {
  std::lock_guard lock(g_shown_mutex);
  ShownProbe& q = g_shown;
  if (q.as_held != as_held) q.frames = q.backs = 0, q.held = q.shown = q.wheels = q.time = {}, q.gap = q.jump = 0, q.late = 0;
  q.as_held = as_held;
  const float shown = BeF(base, state + kStateShown), wheels = BeF(base, Be32(base, run + kInputs) + kSteeringInput);
  const float time = BeF(base, run + kFrameTime), range = BeF(base, node + kRange);
  const float held_before = q.samples ? q.last[(q.samples - 1) % q.last.size()].held : held;
  q.now += time;
  q.last[q.samples++ % q.last.size()] = {q.now, held};
  // The last moment the wheel went through the place shown; none in what is kept: not counted.
  double late = 0;
  if (std::fabs(held - shown) * range > 0.5f) {
    const uint64_t kept = std::min<uint64_t>(q.samples, q.last.size());
    for (uint64_t back = 1; back < kept; ++back) {
      const auto& a = q.last[(q.samples - 1 - back) % q.last.size()];
      const auto& b = q.last[(q.samples - back) % q.last.size()];
      if ((a.held - shown) * (b.held - shown) > 0) continue;
      const double part = a.held == b.held ? 1.0 : (shown - a.held) / (b.held - a.held);
      late = q.now - (a.at + (b.at - a.at) * part);
      break;
    }
  }
  if (q.frames) q.jump = std::max(q.jump, (std::fabs(shown - q.before) - std::fabs(held - held_before)) * range);
  const float moved = q.samples > 1 ? (shown - q.before) * range : 0.0f;
  q.backs += std::min(std::fabs(moved), std::fabs(q.moved)) > 0.5f && moved * q.moved < 0;
  q.moved = moved;
  q.before = shown;
  ++q.frames;
  q.held.Take(held), q.shown.Take(shown), q.wheels.Take(wheels), q.time.Take(time);
  q.gap = std::max(q.gap, std::fabs(held - shown) * range);
  q.late = std::max(q.late, late);
  if (REXCVAR_GET(pgr4_wheel_shown_probe_each))
    REXLOG_INFO("PGR4 wheel shown each: {:.4f} {} pad {:.4f} held {:.4f} wheels {:.4f} shown {:.4f} drawn {:.2f} late "
                "{:.0f}", q.now, as_held ? 1 : 0, BeF(base, kPlaces + 0x424), held, wheels, shown,
                BeF(base, state + kStateAngle) * 57.29578f, late * 1000);
  const auto now = Clock::now();
  if (now - q.said < std::chrono::seconds(1)) return;
  q.said = now;
  REXLOG_INFO("PGR4 wheel shown probe: {} frames of {:.1f}..{:.1f} ms, {} (the data's time {:.3f} s, {:.0f} degrees at "
              "most); held {:.3f}..{:.3f}, shown {:.3f}..{:.3f}, the front wheels {:.3f}..{:.3f}; from held by {:.1f} "
              "degrees at most, late by {:.0f} ms at most, a jump of {:.1f} degrees, back from a frame to the next {} "
              "times: {}",
              q.frames, q.time.low * 1000, q.time.high * 1000, as_held ? "as held" : "as for a pad",
              BeF(base, node + kSmoothTime), range, q.held.low, q.held.high, q.shown.low, q.shown.high, q.wheels.low,
              q.wheels.high, q.gap, q.late * 1000, q.jump, q.backs,
              // A hand does not turn back ten times a second.
              q.backs > 10 ? "FAULT: it shakes" : q.gap <= 0.1f ? "OK" : as_held ? "FAULT" : "behind");
  q.frames = q.backs = 0, q.held = q.shown = q.wheels = q.time = {}, q.gap = q.jump = 0, q.late = 0;
}

// Development: the controls of the cars the game holds (+0x3C), as read and as drawn, a line a second while there are any.
struct HeldProbe {
  uint32_t frames = 0, still = 0, kept = 0;  // the player's before a start: all, without a step, kept on them
  uint32_t others = 0, replay = 0;           // kept: the cars of no player before a start, a replay's
  uint32_t drawn = 0, drawn_braked = 0, drawn_turned = 0;
  Range steered, braked, others_braked;
  Clock::time_point said{};
};
HeldProbe g_held_probe;  // under g_drivers_mutex

void SayHeld() {
  HeldProbe& q = g_held_probe;
  const auto now = Clock::now();
  if (now - q.said < std::chrono::seconds(1)) return;
  if (q.frames || q.others || q.replay) {
    const auto some = [&](uint32_t n) { return n && n < q.drawn; };  // drawn both ways within the second
    REXLOG_INFO("PGR4 held cars probe: before a start the player's: {} frames, {} without a step, kept on {}; read: "
                "steering {:.3f}..{:.3f}, brake {:.2f}..{:.2f}; drawn {} times, braked in {}, turned in {}; kept: the "
                "others' {} (brake up to {:.2f}), a replay's {}: {}",
                q.frames, q.still, q.kept, q.frames ? q.steered.low : 0.0f, q.frames ? q.steered.high : 0.0f,
                q.frames ? q.braked.low : 0.0f, q.frames ? q.braked.high : 0.0f, q.drawn, q.drawn_braked,
                q.drawn_turned, q.others, q.others ? q.others_braked.high : 0.0f, q.replay,
                q.kept && (some(q.drawn_braked) || some(q.drawn_turned)) ? "FAULT: its controls come and go" : "OK");
  }
  q = {};
  q.said = now;
}
}  // namespace

void Pgr4WheelNotesClear(const uint8_t* base, uint32_t physics, bool steps, bool kept) {
  const uint32_t controls = Be32(base, physics + 0x328);
  if (!controls) return;
  const bool starts = Pgr4HeldForTheStart(base, physics), player = Be32(base, physics + 0x14) == 0;
  float held = -BeF(base, controls + 0xC);
  const uint32_t place = base[physics + 0x24];
  if (place < 4) {  // with all its digits, as below
    const float whole = BeF(base, kPlaces + place * kInputBytes + 0x424);
    if (Near(whole, held, 1.01f / 255.0f)) held = whole;
  }
  std::lock_guard lock(g_drivers_mutex);
  if (starts && player && base[controls + 0x14]) {
    if (g_read.size() > 64) g_read.clear();
    g_read[physics] = held;
  }
  if (!Pgr4P2Probe()) return;
  HeldProbe& q = g_held_probe;
  const float brake = BeF(base, controls + 8);
  if (starts && player) {
    ++q.frames, q.still += !steps, q.kept += kept, q.steered.Take(held), q.braked.Take(brake);
  } else if (kept && starts) {
    ++q.others, q.others_braked.Take(brake);
  } else if (kept) {
    ++q.replay;
  }
  SayHeld();
}
void Pgr4WheelNotesVehicle(const uint8_t* base, uint32_t vehicle, uint32_t physics) {
  const bool car = Be32(base, physics + 0x10) == 0, player = Be32(base, physics + 0x14) == 0;
  const uint32_t controls = car && player ? Be32(base, physics + 0x328) : 0;
  const bool starts = controls && Pgr4HeldForTheStart(base, physics);
  std::lock_guard lock(g_drivers_mutex);
  if (starts && Pgr4P2Probe()) {
    HeldProbe& q = g_held_probe;
    ++q.drawn, q.drawn_braked += BeF(base, controls + 8) != 0, q.drawn_turned += BeF(base, controls + 0xC) != 0;
  }
  if (!controls || !base[controls + 0x14]) {
    g_held.erase(vehicle);
    return;
  }
  // The game took it as a byte each way (sub_822DC420), then, at a step, has it back as it keeps it for the replay, a 127th
  // each (sub_824E2EE8): the same with all its digits while the place has it (as src/pgr4_wheel_steer.cpp).
  float held = -BeF(base, controls + 0xC);
  const uint32_t place = base[physics + 0x24];
  if (place < 4) {
    const float whole = BeF(base, kPlaces + place * kInputBytes + 0x424);
    const float kept = REXCVAR_GET(pgr4_wheel_shown_digits) ? 1.0f / 127.0f : 0.0f;
    if (Near(whole, held, kept + 1.01f / 255.0f)) held = whole;
  }
  // Held for the start: its controls say zero, and the game read the wheel just before it put it there.
  if (starts && REXCVAR_GET(pgr4_wheel_shown_start)) {
    if (const auto read = g_read.find(physics); read != g_read.end()) held = read->second;
  }
  if (g_held.size() > 64) g_held.clear();  // vehicles long gone
  g_held[vehicle] = held;
}
void Pgr4WheelNotesDriver(uint32_t body, uint32_t vehicle) {
  std::lock_guard lock(g_drivers_mutex);
  if (g_driver_bodies.size() > 64) g_driver_bodies.clear();
  g_driver_bodies[body] = vehicle;
}

// (the steering node, what it is run with). It works once a frame: its state's first word is that frame's.
REX_EXTERN(__imp__sub_824AB168);
REX_HOOK_RAW(sub_824AB168) {
  const uint32_t node = ctx.r3.u32, run = ctx.r4.u32, body = Be32(base, run + kInputs);
  const std::optional<float> held = HeldBy(body);
  if (!held) return __imp__sub_824AB168(ctx, base);
  const uint32_t state = Be32(base, Be32(base, run + kStates)) +
                         (uint32_t(base[node + kNodeState]) << 8 | base[node + kNodeState + 1]);
  const bool works = Be32(base, state) != Be32(base, run + kFrame), as_held = REXCVAR_GET(pgr4_wheel_shown_held);
  if (works && as_held) {
    const float wheels = BeF(base, body + kSteeringInput);
    PutF(base, state + kStateShown, *held);
    PutF(base, body + kSteeringInput, *held);
    __imp__sub_824AB168(ctx, base);
    PutF(base, body + kSteeringInput, wheels);
  } else {
    __imp__sub_824AB168(ctx, base);
  }
  if (works && Pgr4P2Probe()) ProbeShown(base, node, run, state, *held, as_held);
}
