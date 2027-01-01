// A controller and the keyboard beside a racing wheel (01/01/2027, Tazz: « une manette connectée se lie aussi au joueur 1,
// sans ses vibrations, tant que le volant est connecté », « pour le clavier, si le volant est connecté il se met joueur 1 lui
// aussi », « et volant déco il reste bien sur joueur 1 (seulement si le jeu a été lancé avec le volant) ; sans volant on garde
// le fonctionnement actuel du jeu », « si le joueur a choisi manette ou clavier dans la config, les deux doivent marcher »).
//
// Only for a wheel whose player said so as it was set (Setting::menus, src/wheel_setup.cpp); without that, and without a wheel,
// nothing here does anything.
//
// The game has one controller a place, a place a player. So the wheel has the first place, where it is brought if a controller
// was there before it, and what the controllers and the keyboard have is added to what the wheel says there
// (src/pgr4_wheel.cpp), before the game reads it; at their own places the game is given nothing. Nothing of its vibrations
// reaches them either: those are for the first place, whose wheel has no motor for them.
//
// In the menus and while the race is paused, all they have; over the race their buttons alone: the steering, the
// accelerator and the brake are the wheel's. The game reads a wheel's stick without the dead zone it gives a controller's
// (sub_82310F60), so theirs is made here as it makes it.
//
// Player 2's controller is player 2's: Back + Start takes it from there as from any other place (src/pgr4_profile.cpp).
//
// On the wheel's test track from the options (Pgr4WheelTrack) they all are that window's, whatever leads the menus, and the
// game has nothing of them; the wheel being set is brought to the first place, and goes back from it if nothing was kept.
#include "pgr4_wheel_menus.h"

#include "pgr4_pad_taunt.h"
#include "pgr4_wheel.h"
#include "pgr4_wheel_force.h"
#include "pgr4_wheel_setup.h"
#include "wheel_input.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <charconv>
#include <chrono>
#include <cmath>
#include <cstring>
#include <mutex>
#include <string>
#include <string_view>

#include <fmt/format.h>
#include <rex/cvar.h>
#include <rex/input/sdl/sdl_input_driver.h>
#include <rex/input/state_merge.h>
#include <rex/logging.h>
#include <rex/runtime.h>
#include <rex/system/xmemory.h>
#include <rex/ui/keybinds.h>
#include <rex/ui/ui_event.h>
#include <rex/ui/window.h>
#include <rex/ui/window_listener.h>

REXCVAR_DEFINE_BOOL(pgr4_wheel_menus_pad, true, "PGR4",
                    "A wheel's player may lead the menus with a controller or the keyboard: asked as the wheel is set, and both are "
                    "then player 1's beside the wheel (off: not asked, and each has its own place)");
REXCVAR_DEFINE_BOOL(pgr4_keyboard_by_place, true, "PGR4",
                    "Beside a wheel, the keyboard's keys are known by their place on it, as the game knows them without one (off: by "
                    "their letter, which is another key on a keyboard that is not a QWERTY)");
REXCVAR_DECLARE(bool, mnk_mode);
REXCVAR_DECLARE(int32_t, mnk_player);
REXCVAR_DECLARE(std::string, keybind_a);
REXCVAR_DECLARE(std::string, keybind_b);
REXCVAR_DECLARE(std::string, keybind_x);
REXCVAR_DECLARE(std::string, keybind_y);
REXCVAR_DECLARE(std::string, keybind_left_shoulder);
REXCVAR_DECLARE(std::string, keybind_right_shoulder);
REXCVAR_DECLARE(std::string, keybind_left_trigger);
REXCVAR_DECLARE(std::string, keybind_right_trigger);
REXCVAR_DECLARE(std::string, keybind_back);
REXCVAR_DECLARE(std::string, keybind_start);
REXCVAR_DECLARE(std::string, keybind_guide);
REXCVAR_DECLARE(std::string, keybind_lstick_press);
REXCVAR_DECLARE(std::string, keybind_rstick_press);
REXCVAR_DECLARE(std::string, keybind_lstick_up);
REXCVAR_DECLARE(std::string, keybind_lstick_down);
REXCVAR_DECLARE(std::string, keybind_lstick_left);
REXCVAR_DECLARE(std::string, keybind_lstick_right);
REXCVAR_DECLARE(std::string, keybind_rstick_up);
REXCVAR_DECLARE(std::string, keybind_rstick_down);
REXCVAR_DECLARE(std::string, keybind_rstick_left);
REXCVAR_DECLARE(std::string, keybind_rstick_right);
REXCVAR_DECLARE(std::string, keybind_dpad_up);
REXCVAR_DECLARE(std::string, keybind_dpad_down);
REXCVAR_DECLARE(std::string, keybind_dpad_left);
REXCVAR_DECLARE(std::string, keybind_dpad_right);

extern "C" int rex_input_title_pad_kind(uint32_t user_index);  // the SDK's input_system.cpp
extern "C" uint32_t rex_input_title_game_levels(uint32_t user_index, uint16_t* low, uint16_t* high);
bool Pgr4P2Probe();  // src/pgr4_profile.cpp: development, with a capture folder

using namespace rex;
using namespace rex::input;
using pgr4::wheel::Setting;
using pgr4::wheel::Wheel;
using pgr4::wheel::WheelPtr;
using Clock = std::chrono::steady_clock;

bool Pgr4MenusByPad() { return REXCVAR_GET(pgr4_wheel_menus_pad); }

namespace {
constexpr uint16_t kStartBack = X_INPUT_GAMEPAD_START | X_INPUT_GAMEPAD_BACK;

InputSystem* Input() {
  auto* const runtime = rex::Runtime::instance();
  return runtime ? static_cast<InputSystem*>(runtime->input_system()) : nullptr;
}
bool InFront() {
  DWORD process = 0;
  GetWindowThreadProcessId(GetForegroundWindow(), &process);
  return process == GetCurrentProcessId();
}
bool KeyDown(int key) { return (GetAsyncKeyState(key) & 0x8000) != 0; }

// The keys held, by their place, each under its name on a QWERTY: what the SDK's own keyboard has (MnkInputDriver, key_down_),
// from the same events of the window (TranslateSDLScancode), which launcher and icons follow. Windows' GetAsyncKeyState has them
// by their letter: W is then the key under Q and S on an AZERTY (Tazz, 01/01/2027: « mon clavier est considéré comme qwerty et
// le zqsd est pas bon »).
class HeldKeys final : public rex::ui::WindowInputListener, public rex::ui::WindowListener {
 public:
  bool Has(int key) const { return key > 0 && key < 256 && down_[size_t(key)].load(std::memory_order_relaxed); }
  void Attach(rex::ui::Window* window) {
    if (!window || window_) return;
    window_ = window;
    window->AddInputListener(this, 0);
    window->AddListener(this);
  }
  void Key(uint32_t key, bool down) {
    if (key < 256) down_[key].store(down, std::memory_order_relaxed);
  }

  void OnKeyDown(rex::ui::KeyEvent& e) override { Key(uint32_t(e.virtual_key()), true); }
  void OnKeyUp(rex::ui::KeyEvent& e) override { Key(uint32_t(e.virtual_key()), false); }
  void OnMouseDown(rex::ui::MouseEvent& e) override { Key(MouseKey(e), true); }
  void OnMouseUp(rex::ui::MouseEvent& e) override { Key(MouseKey(e), false); }
  void OnLostFocus(rex::ui::UISetupEvent&) override {  // let go over another window, they are not heard
    for (auto& one : down_) one.store(false, std::memory_order_relaxed);
  }
  void OnClosing(rex::ui::UIEvent&) override {
    if (rex::ui::Window* const window = std::exchange(window_, nullptr)) {
      window->RemoveInputListener(this);
      window->RemoveListener(this);
    }
  }

 private:
  static uint32_t MouseKey(const rex::ui::MouseEvent& e) {
    using Button = rex::ui::MouseEvent::Button;
    return e.button() == Button::kLeft ? VK_LBUTTON : e.button() == Button::kRight ? VK_RBUTTON : e.button() == Button::kMiddle ? VK_MBUTTON : ~0u;
  }
  rex::ui::Window* window_ = nullptr;  // the window's thread
  std::array<std::atomic<bool>, 256> down_{};
};
HeldKeys& Keyboard() {  // never destroyed: the window may outlive main's own
  static HeldKeys* const keys = new HeldKeys;
  return *keys;
}
bool BoundDown(int key) { return REXCVAR_GET(pgr4_keyboard_by_place) ? Keyboard().Has(key) : KeyDown(key); }

// The SDK's own reading of these settings (src/input/mnk/mnk_input_driver.cpp, IsBindPressed): keys apart by commas, each with
// its Shift, Ctrl or Alt, which are then to be held, and no other of the three.
constexpr uint8_t kShift = 1, kCtrl = 2, kAlt = 4;
uint8_t HeldWith() {
  return uint8_t((BoundDown(VK_SHIFT) ? kShift : 0) | (BoundDown(VK_CONTROL) ? kCtrl : 0) | (BoundDown(VK_MENU) ? kAlt : 0));
}
template <typename Down>
bool Bound(const std::string& keys, uint8_t with, const Down& down) {
  std::string_view rest = keys;
  while (!rest.empty()) {
    const size_t comma = rest.find(',');
    std::string_view key = rest.substr(0, comma);
    rest = comma == std::string_view::npos ? std::string_view() : rest.substr(comma + 1);
    while (!key.empty() && key.front() == ' ') key.remove_prefix(1);
    while (!key.empty() && key.back() == ' ') key.remove_suffix(1);
    uint8_t want = 0;
    for (size_t plus = key.find('+'); plus != std::string_view::npos && plus; plus = key.find('+')) {
      const std::string_view head = key.substr(0, plus);
      const uint8_t one = head == "Shift" ? kShift : head == "Ctrl" || head == "Control" ? kCtrl : head == "Alt" ? kAlt : 0;
      if (!one) break;
      want |= one;
      key.remove_prefix(plus + 1);
    }
    if (key.empty() || want != with) continue;
    const auto code = rex::ui::ParseVirtualKey(key);
    if (code != rex::ui::VirtualKey::kNone && uint16_t(code) < 256 && down(int(code))) return true;
  }
  return false;
}

// A key that may say "the keyboard": not Escape, the window's own, nor those of Windows, of the sound or of the browser, nor one
// held with Alt or Windows'.
bool Answers(int key) {
  return key >= VK_BACK && key != VK_ESCAPE && key != VK_MENU && key != VK_LMENU && key != VK_RMENU && key != VK_LWIN &&
         key != VK_RWIN && key != VK_SLEEP && key != VK_SNAPSHOT && !(key >= VK_BROWSER_BACK && key <= VK_LAUNCH_APP2) &&
         key <= VK_OEM_102;
}
bool AnyKey(std::bitset<256>& keys, bool in_front) {
  if (!in_front) {
    keys.set();  // what is held as the window comes back says nothing
    return false;
  }
  const bool aside = KeyDown(VK_MENU) || KeyDown(VK_LWIN) || KeyDown(VK_RWIN);
  bool any = false;
  for (int key = VK_BACK; key <= VK_OEM_102; ++key) {
    const bool down = Answers(key) && KeyDown(key);
    any |= down && !keys[size_t(key)] && !aside;
    keys[size_t(key)] = down;
  }
  return any;
}

void Add(X_INPUT_GAMEPAD& to, const X_INPUT_GAMEPAD& from) {
  X_INPUT_STATE a = {}, b = {};
  a.gamepad = to, b.gamepad = from;
  MergeInto(a, b);
  to = a.gamepad;
}
uint32_t Pressed(const X_INPUT_GAMEPAD& pad) {  // its triggers as well, at XInput's own threshold for a button
  return uint16_t(pad.buttons) | (pad.left_trigger > X_INPUT_GAMEPAD_TRIGGER_THRESHOLD ? 1u << 16 : 0) |
         (pad.right_trigger > X_INPUT_GAMEPAD_TRIGGER_THRESHOLD ? 1u << 17 : 0);
}

// What the game takes of a controller's sticks (sub_82310078, called by sub_82310F60 for all but a wheel): nothing up to its
// dead zone, 0.45 (0x82004F1C) and then, once they have been pushed past 0.75 (0x82004F28) both ways, down by 0.002
// (0x82004F24) at each such reading, to 0.31 (0x82004F20); what is past it, over what is left.
struct DeadZone {
  float dead = 0.45f, low = 0.0f, high = 0.0f;
  float Of(float v) {
    const float past = std::max(0.0f, std::fabs(v) - dead) / (1.0f - dead);
    float& most = v < 0.0f ? low : high;
    most = std::max(most, past);
    if (std::min(low, high) > 0.75f && past > 0.75f) dead = std::max(0.31f, std::min(0.45f, dead - 0.002f));
    return v < 0.0f ? -past : past;
  }
  X_INPUT_GAMEPAD Of(const X_INPUT_GAMEPAD& pad) {
    X_INPUT_GAMEPAD out = pad;
    const auto one = [&](int16_t v) {
      return int16_t(std::lround(std::clamp(Of((float(v) + 0.5f) / 32767.5f), -1.0f, 1.0f) * 32767.0f));
    };
    out.thumb_lx = one(pad.thumb_lx);
    out.thumb_ly = one(pad.thumb_ly);
    out.thumb_rx = one(pad.thumb_rx);
    out.thumb_ry = one(pad.thumb_ry);
    return out;
  }
};
}  // namespace

void Pgr4KeyboardAttach(rex::ui::Window* window) {
  Keyboard().Attach(window);
  // What Windows types at the places of W, A, S and D.
  std::string letters;
  for (const UINT scan : {0x11u, 0x1Eu, 0x1Fu, 0x20u}) {
    const UINT key = MapVirtualKeyW(scan, MAPVK_VSC_TO_VK);
    letters += key >= 'A' && key <= 'Z' ? char(key) : '?';
  }
  REXLOG_INFO("PGR4 wheel menus: beside a wheel, the keyboard's keys are known by their {} (WASD is {} on this one)",
              REXCVAR_GET(pgr4_keyboard_by_place) ? "place" : "letter", letters);
}

X_INPUT_GAMEPAD Pgr4KeyboardPad() {
  const uint8_t with = HeldWith();
  const auto on = [with](const std::string& keys) { return Bound(keys, with, BoundDown); };
  const auto axis = [&](const std::string& less, const std::string& more) {
    return int16_t((on(more) ? INT16_MAX : 0) - (on(less) ? INT16_MAX : 0));
  };
  uint32_t buttons = 0;
  const auto button = [&](const std::string& keys, uint32_t bit) { buttons |= on(keys) ? bit : 0; };
  button(REXCVAR_GET(keybind_a), X_INPUT_GAMEPAD_A);
  button(REXCVAR_GET(keybind_b), X_INPUT_GAMEPAD_B);
  button(REXCVAR_GET(keybind_x), X_INPUT_GAMEPAD_X);
  button(REXCVAR_GET(keybind_y), X_INPUT_GAMEPAD_Y);
  button(REXCVAR_GET(keybind_left_shoulder), X_INPUT_GAMEPAD_LEFT_SHOULDER);
  button(REXCVAR_GET(keybind_right_shoulder), X_INPUT_GAMEPAD_RIGHT_SHOULDER);
  button(REXCVAR_GET(keybind_lstick_press), X_INPUT_GAMEPAD_LEFT_THUMB);
  button(REXCVAR_GET(keybind_rstick_press), X_INPUT_GAMEPAD_RIGHT_THUMB);
  button(REXCVAR_GET(keybind_back), X_INPUT_GAMEPAD_BACK);
  button(REXCVAR_GET(keybind_start), X_INPUT_GAMEPAD_START);
  button(REXCVAR_GET(keybind_dpad_up), X_INPUT_GAMEPAD_DPAD_UP);
  button(REXCVAR_GET(keybind_dpad_down), X_INPUT_GAMEPAD_DPAD_DOWN);
  button(REXCVAR_GET(keybind_dpad_left), X_INPUT_GAMEPAD_DPAD_LEFT);
  button(REXCVAR_GET(keybind_dpad_right), X_INPUT_GAMEPAD_DPAD_RIGHT);
  X_INPUT_GAMEPAD out = {};
  out.buttons = uint16_t(buttons);
  out.left_trigger = on(REXCVAR_GET(keybind_left_trigger)) ? 0xFF : 0;
  out.right_trigger = on(REXCVAR_GET(keybind_right_trigger)) ? 0xFF : 0;
  out.thumb_lx = axis(REXCVAR_GET(keybind_lstick_left), REXCVAR_GET(keybind_lstick_right));
  out.thumb_ly = axis(REXCVAR_GET(keybind_lstick_down), REXCVAR_GET(keybind_lstick_up));
  out.thumb_rx = axis(REXCVAR_GET(keybind_rstick_left), REXCVAR_GET(keybind_rstick_right));
  out.thumb_ry = axis(REXCVAR_GET(keybind_rstick_down), REXCVAR_GET(keybind_rstick_up));
  return out;
}

// The game's menus take a stick's way past 192 of 255 (sub_82310F60, each place's bytes at + 0x73E), its dead zone made.
uint16_t Pgr4StickWays(const X_INPUT_GAMEPAD& pad) {
  const auto past = [](int v) { return v * 255 / INT16_MAX > 192; };
  const int x = int16_t(pad.thumb_lx), y = int16_t(pad.thumb_ly);
  return uint16_t((past(y) ? X_INPUT_GAMEPAD_DPAD_UP : 0) | (past(-y) ? X_INPUT_GAMEPAD_DPAD_DOWN : 0) |
                  (past(-x) ? X_INPUT_GAMEPAD_DPAD_LEFT : 0) | (past(x) ? X_INPUT_GAMEPAD_DPAD_RIGHT : 0));
}

// A device's model from the SDK's GUID of it, SDL's (SDL_CreateJoystickGUID): two digits a byte, the low one first: the bus, a
// sum, the vendor, 0, the product, 0.
namespace {
uint32_t ModelOf(const std::string& guid) {
  const auto number = [&](size_t at) {
    uint32_t v = 0;
    if (guid.size() >= at + 4) std::from_chars(guid.data() + at, guid.data() + at + 4, v, 16);
    return uint16_t(v >> 8 | v << 8);
  };
  return pgr4::wheel::ModelOf(number(8), number(16));
}

std::mutex g_models_mutex;
std::set<uint32_t> g_models;  // the controllers' of the game, as DirectInput has them
class Places final : public DeviceAssignment {
 public:
  void OnDevicesChanged(const std::vector<DeviceInfo>& devices) override {
    std::set<uint32_t> models;
    for (const DeviceInfo& one : devices)
      if (const uint32_t model = one.synthetic || one.user >= 0 || uint64_t(one.id) >> 16 == kPgr4WheelIds >> 16 ? 0 : ModelOf(one.guid))
        models.insert(model);
    {
      std::lock_guard lock(g_models_mutex);
      g_models = std::move(models);
    }
    slots_.OnDevicesChanged(devices);
    // The places whose controller has the left stick's click (src/pgr4_pad_taunt.cpp).
    uint32_t clicks = 0;
    std::vector<DeviceId> there;
    for (uint32_t p = 0; p < 4; ++p) {
      there.clear();
      slots_.DevicesForUser(p, there);
      for (const DeviceInfo& one : devices)
        if (!one.synthetic && one.user < 0 && uint64_t(one.id) >> 16 != kPgr4WheelIds >> 16 &&
            std::find(there.begin(), there.end(), one.id) != there.end() && Pgr4PadStickClicks(one))
          clicks |= 1u << p;
    }
    Pgr4PadTauntPlaces(clicks);
  }
  void DevicesForUser(uint32_t user_index, std::vector<DeviceId>& out) const override { slots_.DevicesForUser(user_index, out); }

 private:
  SlotAssignment slots_;
};
}  // namespace
std::unique_ptr<DeviceAssignment> Pgr4MenusPlaces() { return std::make_unique<Places>(); }

// Of the keyboard and the controllers, which was used last (a button, a trigger or a stick pushed): its buttons are shown.
namespace {
struct LastUsed {
  uint32_t keys = 0, pads = 0;
  bool by_keys = false;
  static uint32_t Held(const X_INPUT_GAMEPAD& pad) {
    X_INPUT_GAMEPAD other = {};
    other.thumb_lx = pad.thumb_rx, other.thumb_ly = pad.thumb_ry;
    return Pressed(pad) | uint32_t(Pgr4StickWays(pad)) << 18 | uint32_t(Pgr4StickWays(other)) << 22;
  }
  bool Of(const X_INPUT_GAMEPAD& keyboard, const X_INPUT_GAMEPAD& controllers) {
    const uint32_t k = Held(keyboard), p = Held(controllers);
    if (k & ~std::exchange(keys, k)) by_keys = true;
    if (p & ~std::exchange(pads, p)) by_keys = false;
    return by_keys;
  }
};
}  // namespace

// ---------------------------------------------------------------------------------------------------
// While a wheel is set. The SDK's own driver of the controllers, alone: another input system would tell the game, which has
// one controller there, of every one plugged.

Pgr4SetupPads::Pgr4SetupPads(std::function<bool()> in_front) : driver_(std::make_unique<sdl::SDLInputDriver>(nullptr, 0)) {
  driver_->set_is_active_callback(std::move(in_front));
  if (driver_->Setup() != X_STATUS_SUCCESS) driver_.reset();
  keys_.set();
}
void Pgr4SetupPads::Attach(rex::ui::Window* window) {
  if (driver_) driver_->OnWindowAvailable(window);
  Pgr4KeyboardAttach(window);
}
Pgr4SetupPads::Said Pgr4SetupPads::Read(bool in_front) {
  static DeadZone dead;
  Said said;
  std::vector<DeviceInfo> there;
  if (driver_) driver_->EnumerateDevices(there);
  X_INPUT_GAMEPAD all = {};
  std::map<DeviceId, uint32_t> pads;
  for (const DeviceInfo& one : there) {
    X_INPUT_STATE state = {};
    if (driver_->GetDeviceState(one.id, &state) != X_ERROR_SUCCESS) continue;
    said.pads = true;
    said.models.insert(ModelOf(one.guid));
    // What is held as it is plugged, or as the window comes back in front, says nothing.
    const auto was = pads_.find(one.id);
    const uint32_t pressed = Pressed(state.gamepad);
    if (in_front && was != pads_.end()) said.any |= (pressed & ~was->second) != 0;
    pads[one.id] = in_front ? pressed : ~0u;
    Add(all, state.gamepad);
  }
  pads_ = std::move(pads);
  all = dead.Of(all);
  said.any |= AnyKey(keys_, in_front);
  static LastUsed last;
  const X_INPUT_GAMEPAD keys = in_front ? Pgr4KeyboardPad() : X_INPUT_GAMEPAD{};
  said.keys = last.Of(keys, all);
  if (in_front) Add(all, keys);
  said.down = (uint16_t(all.buttons) & ~pgr4::wheel::kOurs) | Pgr4StickWays(all);
  return said;
}

// ---------------------------------------------------------------------------------------------------
// In the game. All of it on the thread that reads the controllers, but for what other ones look at: g_mutex, or atomic.
namespace {
struct Link {
  bool begun = false, with_wheel = false;  // the game was started with a wheel
  bool on = false;                         // a wheel whose menus these lead is the first place's
  bool stays = false;                      // it was, and is gone: the keyboard is player 1's still
  bool keyboard_was = false;               // mnk_mode, as its player set it, off meanwhile
  uint32_t refused = 0;                    // the wheels' changes when a place could not be changed
  uint32_t refused_from = 0;
  std::array<uint32_t, 4> pressed{};       // each place's, as last read
  std::array<bool, 4> muted{};             // Back + Start: player 2's, until let go
  std::bitset<256> keys;
  DeadZone dead;
  LastUsed last;
  X_INPUT_GAMEPAD own = {};                // the keyboard's, as last read
  bool track = false;                      // on the wheel's test track from the options
  int track_from = 0;                      // ... the place its wheel was brought from
} g;
std::atomic<bool> g_with_wheel{false};
std::mutex g_mutex;  // over these two
X_INPUT_GAMEPAD g_given = {};
Pgr4SetupPads::Said g_said;
std::atomic<const Wheel*> g_wheel{nullptr};
std::atomic<uint32_t> g_linked{0};  // the places whose controllers are player 1's beside it
std::atomic<int> g_wheel_place{-1};
std::atomic<int> g_keyboard_place{-1};  // the player's the keyboard is here, the SDK having no place for it
std::atomic<uint32_t> g_guide_keys{0};
std::atomic<bool> g_pad_icons{false}, g_listens{false};
std::atomic<int> g_key_icons{-1};

// The keyboard chosen as player 1 in the launcher has the first place to itself (the SDK's SlotAssignment), where the wheel
// is to be, and the controller after it: read here meanwhile. For this session: pgr4.toml keeps what its player chose.
void KeyboardHere(bool here) {
  if (here && REXCVAR_GET(mnk_mode) && REXCVAR_GET(mnk_player) <= 1) {
    g.keyboard_was = true;
    REXCVAR_SET(mnk_mode, false);
    REXLOG_INFO("PGR4 wheel menus: the keyboard, player 1 by the launcher, is read beside the wheel");
  } else if (!here && std::exchange(g.keyboard_was, false)) {
    REXCVAR_SET(mnk_mode, true);
    REXLOG_INFO("PGR4 wheel menus: the keyboard is player 1 again, as the launcher has it");
  }
}

// What the controllers and the keyboard have, and what of it is player 1's. The first place's silent controller, and a keyboard
// the SDK has at a place, count as controllers do.
struct Heard {
  X_INPUT_GAMEPAD all = {};
  bool any = false, pad_there = false, keys = false;
  uint32_t linked = 0;
};
// `here`: the controllers of the places but these (`aside`, a bit each) are looked at; `own`: so is the keyboard, which the SDK
// has no place for; `listens`: what went down is to be known.
Heard Hear(InputSystem& input, uint32_t aside, bool here, bool own, bool listens, bool keyboard_second) {
  Heard h;
  const bool front = InFront();
  X_INPUT_STATE blocked = {};
  const bool held = input.GetState(4, &blocked) == X_ERROR_SUCCESS;  // a window of the SDK's has every controller
  X_INPUT_GAMEPAD pads = {};
  for (uint32_t p = 0; here && p < 4; ++p) {
    if (aside >> p & 1) continue;
    X_INPUT_STATE state = {};
    if (input.GetState(p, &state) != X_ERROR_SUCCESS) {
      g.pressed[p] = ~0u;
      continue;
    }
    h.linked |= 1u << p;
    h.pad_there |= rex_input_title_pad_kind(p) > 0;
    const uint32_t pressed = Pressed(state.gamepad);
    h.any |= (pressed & ~std::exchange(g.pressed[p], front ? pressed : ~0u)) != 0;
    if ((pressed & kStartBack) == kStartBack) g.muted[p] = true;
    if (!(pressed & 0xFFFF)) g.muted[p] = false;
    if (!g.muted[p]) Add(pads, state.gamepad);
  }
  for (uint32_t p = 0; p < 4; ++p)
    if (!(h.linked >> p & 1)) g.pressed[p] = ~0u, g.muted[p] = false;
  h.all = g.dead.Of(pads);
  g.own = {};
  if (own && front && !held) g.own = Pgr4KeyboardPad();
  if (here) h.keys = g.last.Of(g.own, h.all);
  if (own && front && !held) Add(h.all, g.own);
  if (listens) h.any |= !keyboard_second && AnyKey(g.keys, front && !held);
  else g.keys.set();
  return h;
}
Pgr4SetupPads::Said SaidOf(const Heard& h, bool listens) {
  Pgr4SetupPads::Said said = {(uint16_t(h.all.buttons) & ~pgr4::wheel::kOurs) | Pgr4StickWays(h.all), h.any, h.pad_there, h.keys, {}};
  if (listens) {
    std::lock_guard lock(g_models_mutex);
    said.models = g_models;
  }
  return said;
}

// On the wheel's test track from the options: who leads what is not asked here, all of them are its window's.
int TrackLink(InputSystem& input, const pgr4::wheel::Wheels& wheels, bool second) {
  if (!std::exchange(g.track, true)) {
    g.track_from = 0;
    g.pressed.fill(~0u);
    g.keys.set();
    REXLOG_INFO("PGR4 wheel menus: on the wheel's test track, the controllers and the keyboard are its window's");
  }
  KeyboardHere(true);
  const uint32_t model = Pgr4WheelTrackModel();
  WheelPtr wheel;
  int place = -1;
  uint32_t taken = second ? 2 : 0;
  for (uint32_t p = 0; p < 4; ++p) {
    const WheelPtr at = Pgr4WheelAt(p).wheel;
    if (!at) continue;
    taken |= 1u << p;
    if (second && p == 1) continue;
    if (!wheel || (at->Model() == model && wheel->Model() != model)) wheel = at, place = int(p);
  }
  const bool by_pad = Pgr4MenusByPad(), keyboard_second = second && REXCVAR_GET(mnk_mode) && REXCVAR_GET(mnk_player) == 2;
  const Heard h = Hear(input, taken, by_pad, by_pad && !REXCVAR_GET(mnk_mode), by_pad, keyboard_second);
  {
    std::lock_guard lock(g_mutex);
    g_given = {};
    g_said = by_pad ? SaidOf(h, true) : Pgr4SetupPads::Said();
  }
  g_wheel.store(nullptr, std::memory_order_relaxed);
  g_wheel_place.store(place, std::memory_order_relaxed);
  g_linked.store(place >= 0 ? 0xFu & ~(1u << place) : 0xFu, std::memory_order_relaxed);
  if (place > 0 && g.refused_from == uint32_t(place) && g.refused == wheels.Changes()) return 0;
  return std::max(place, 0);
}
}  // namespace

// A wheel that was never set is none of the game's yet, and is one all the same.
bool Pgr4MenusWheelFirst() {
  const pgr4::wheel::Wheels* const wheels = Pgr4Wheels();
  if (!wheels || !g_with_wheel.load(std::memory_order_relaxed)) return false;
  auto* const runtime = rex::Runtime::instance();
  auto* const kernel = runtime ? runtime->kernel_state() : nullptr;
  const WheelPtr theirs = kernel && kernel->user_profile(1) ? Pgr4WheelAt(1).wheel : nullptr;
  if (!theirs) return true;
  const std::vector<WheelPtr> there = wheels->Plugged();
  return std::any_of(there.begin(), there.end(), [&](const WheelPtr& w) { return w != theirs; });
}

int Pgr4MenusLink(const uint8_t* base, bool second) {
  InputSystem* const input = Input();
  pgr4::wheel::Wheels* const wheels = Pgr4Wheels();
  if (!input || !wheels || Pgr4WheelSetup()) return 0;
  const bool by_pad = Pgr4MenusByPad();
  const bool any_wheel = !wheels->Given().empty();
  if (!std::exchange(g.begun, true)) {
    g.with_wheel = !wheels->Plugged().empty();
    g_with_wheel = g.with_wheel;
    g.keys.set();
  }
  if (Pgr4WheelTrack()) return TrackLink(*input, *wheels, second);
  if (std::exchange(g.track, false)) {
    // Left: the places as they were, unless the wheel was set there: it stays player 1's.
    const int from = std::exchange(g.track_from, 0);
    Pgr4MenusPadIcons(false);
    g_linked.store(0, std::memory_order_relaxed);
    g_wheel_place.store(-1, std::memory_order_relaxed);
    if (!g.on && !g.stays) KeyboardHere(false);
    REXLOG_INFO("PGR4 wheel menus: the wheel's test track left, {}",
                !from                  ? "no place was changed"
                : Pgr4WheelTrackKept() ? "its wheel stays at the first place"
                                       : "the places as they were");
    if (from && !Pgr4WheelTrackKept()) return from;
  }
  const bool listens = by_pad && g_listens.load(std::memory_order_relaxed);
  if (!any_wheel && !g.on && !g.stays) {
    g_key_icons.store(-1, std::memory_order_relaxed);
    return 0;
  }

  // The wheel of player 1: the first one's whose player said so. At place 2 with a player 2, it is theirs; further, nobody's.
  WheelPtr wheel;
  int place = -1;
  uint32_t taken = 0;  // places with a wheel
  for (uint32_t p = 0; any_wheel && p < 4; ++p) {
    const WheelPtr at = Pgr4WheelAt(p).wheel;
    if (!at) continue;
    taken |= 1u << p;
    if (!wheel && by_pad && !(second && p) && wheels->Kept(*at).menus == Setting::kByPad) wheel = at, place = int(p);
  }
  const bool was = std::exchange(g.on, wheel != nullptr);
  if (g.on != was) {
    REXLOG_INFO("PGR4 wheel menus: {}", g.on ? fmt::format("the controllers and the keyboard are player 1's beside \"{}\" (place {})",
                                                           wheel->name, place + 1)
                                             : std::string("no more wheel beside the controllers and the keyboard"));
  }
  if (g.on) {
    g.stays = false;
    KeyboardHere(true);
  } else if (was) {
    // Unplugged: with a game started with it, all stay player 1's. Its player's choice changed, or the switch: as without.
    g.stays = by_pad && g.with_wheel && !(taken & 1);
    if (!g.stays) KeyboardHere(false);
  } else if (g.stays && (!by_pad || taken & 1)) {
    g.stays = false;
    KeyboardHere(false);
  }

  // What they have. The SDK's own keyboard, where it is on, is one of those places'.
  const bool keyboard_second = second && REXCVAR_GET(mnk_mode) && REXCVAR_GET(mnk_player) == 2;
  const bool own = (g.on || listens) ? !REXCVAR_GET(mnk_mode) : g.stays && !keyboard_second;
  const Heard h = Hear(*input, taken | (second ? 2u : 0u), g.on || listens, own, listens, keyboard_second);
  uint32_t linked = h.linked;
  if (g.stays && own && REXCVAR_GET(mnk_mode)) linked |= 1u << (std::clamp(REXCVAR_GET(mnk_player), 1, 4) - 1);

  {
    std::lock_guard lock(g_mutex);
    g_given = g.on ? h.all : X_INPUT_GAMEPAD{};
    g_said = {};
    if (g.on || listens) g_said = SaidOf(h, listens);
  }
  g_wheel.store(wheel.get(), std::memory_order_relaxed);
  g_wheel_place.store(place, std::memory_order_relaxed);
  g_keyboard_place.store(!own ? -1 : g.on ? place : g.stays ? 0 : -1, std::memory_order_relaxed);
  g_linked.store(linked, std::memory_order_relaxed);
  g_pad_icons.store(g.on && h.pad_there, std::memory_order_relaxed);
  // Once the wheel is gone: by what Pgr4MenusStay sees of player 1's controller.
  g_key_icons.store(g.on ? int(h.keys) : g.stays ? int(g.last.by_keys) : -1, std::memory_order_relaxed);

  // The places: the wheel at the first; once it is gone, the controller.
  int from = 0;
  if (g.on && place > 0 && !second) {
    from = place;
  } else if (was && !g.on && !(taken & 1)) {
    X_INPUT_STATE now = {};
    input->GetState(0, &now);  // what is there now, the wheel gone
    for (uint32_t p = 1; p < 4 && !from && rex_input_title_pad_kind(0) == 0; ++p)
      if (!(taken >> p & 1) && !(second && p == 1) && rex_input_title_pad_kind(p) > 0) from = int(p);
  }
  if (from && g.refused_from == uint32_t(from) && g.refused == wheels->Changes()) return 0;
  return from;
}

void Pgr4MenusMoved(int from, int result) {
  pgr4::wheel::Wheels* const wheels = Pgr4Wheels();
  if (g.track && !result) g.track_from = from;
  g.refused_from = result ? uint32_t(from) : 0;
  g.refused = wheels ? wheels->Changes() : 0;
  if (result)
    REXLOG_WARN("PGR4 wheel menus: place {} cannot be changed for place 1: {}", from + 1,
                result == 2 ? "the keyboard's" : "no controller to move");
  else
    REXLOG_INFO("PGR4 wheel menus: place {}'s {} is player 1's now", from + 1, g.on || g.track ? "wheel" : "controller");
}

bool Pgr4MenusLinked(uint32_t place) { return place < 4 && g_linked.load(std::memory_order_relaxed) >> place & 1; }

uint32_t Pgr4MenusGuide(uint32_t places) {
  const int wheel = g_wheel_place.load(std::memory_order_relaxed);
  return wheel >= 0 && places & g_linked.load(std::memory_order_relaxed) ? places | 1u << wheel : places;
}

// Each press, by the window's own event: none is missed between two images, and none comes without the window in front.
void Pgr4KeyboardGuideKey(uint32_t key, bool repeated, bool shift, bool ctrl, bool alt) {
  const uint8_t with = uint8_t((shift ? kShift : 0) | (ctrl ? kCtrl : 0) | (alt ? kAlt : 0));
  if (!repeated && Bound(REXCVAR_GET(keybind_guide), with, [key](int code) { return uint32_t(code) == key; }))
    g_guide_keys.fetch_add(1, std::memory_order_relaxed);
}
uint32_t Pgr4KeyboardGuide() {
  if (!g_guide_keys.exchange(0, std::memory_order_relaxed)) return 0;
  int place = g_keyboard_place.load(std::memory_order_relaxed);
  if (place < 0 && REXCVAR_GET(mnk_mode)) place = std::clamp(REXCVAR_GET(mnk_player), 1, 4) - 1;
  InputSystem* const input = Input();
  X_INPUT_STATE blocked = {};
  const bool held = input && input->GetState(4, &blocked) == X_ERROR_SUCCESS;  // typed in a window of the SDK's
  REXLOG_INFO("PGR4 keyboard: the guide's key pressed: {}", held        ? std::string("typed in a window")
                                                            : place < 0 ? std::string("the keyboard is no player's")
                                                                        : fmt::format("place {}", place + 1));
  return held || place < 0 ? 0 : 1u << place;
}

X_INPUT_GAMEPAD Pgr4MenusFor(const Wheel* wheel) {
  if (!wheel || g_wheel.load(std::memory_order_relaxed) != wheel) return {};
  std::lock_guard lock(g_mutex);
  return g_given;
}

void Pgr4MenusStay(uint8_t* base, uint32_t state) {
  if (!g.stays || g.track || !state) return;
  X_INPUT_STATE* const s = reinterpret_cast<X_INPUT_STATE*>(base + state);  // the game's own, as the SDK's: big-endian
  g.last.Of(g.own, s->gamepad);
  Add(s->gamepad, g.own);
}

bool Pgr4MenusPadIcons() { return g_pad_icons.load(std::memory_order_relaxed); }
void Pgr4MenusPadIcons(bool now) { g_pad_icons.store(now, std::memory_order_relaxed); }
int Pgr4MenusKeyIcons() { return g_key_icons.load(std::memory_order_relaxed); }
void Pgr4MenusKeyIcons(bool now) { g_key_icons.store(now ? 1 : 0, std::memory_order_relaxed); }

void Pgr4MenusListen(bool on) { g_listens.store(on, std::memory_order_relaxed); }
Pgr4SetupPads::Said Pgr4MenusSaid() {
  std::lock_guard lock(g_mutex);
  return g_said;
}

// Development: a line at each change, and each second while they are linked or stay: what each place has in the SDK and in the
// game, what is given beside the wheel. A fault: the wheel not at the first place, something of theirs at their own places, a
// vibration sent to one of them.
void Pgr4MenusProbe(const uint8_t* base) {
  if (!Pgr4P2Probe() || (!g.on && !g.stays && !g.track && !g_listens.load(std::memory_order_relaxed))) return;
  constexpr uint32_t kPlaces = 0x82A90680 + 0x14, kBytes = 0x760;
  static Clock::time_point at{};
  static std::array<uint32_t, 4> calls{};
  static uint32_t frames = 0, aside = 0, astray = 0, shaken = 0;
  const auto be32 = [&](uint32_t a) { return rex::memory::load_and_swap<uint32_t>(base + a); };
  const uint32_t linked = g_linked.load(std::memory_order_relaxed);
  const int place = g_wheel_place.load(std::memory_order_relaxed);
  ++frames;
  aside += g.on && place != 0;
  for (uint32_t p = 0; p < 4; ++p) {
    uint16_t low = 0, high = 0;
    const uint32_t now = rex_input_title_game_levels(p, &low, &high);
    const bool sent = std::exchange(calls[p], now) != now;
    if (!(linked >> p & 1)) continue;
    const uint32_t has = be32(kPlaces + p * kBytes + 0x6A0) & 0xFFFF;
    astray += has != 0 && (has & kStartBack) != kStartBack;
    shaken += sent && (low || high);
  }
  const auto now = Clock::now();
  if (now - at < std::chrono::seconds(1)) return;
  at = now;
  X_INPUT_GAMEPAD given;
  {
    std::lock_guard lock(g_mutex);
    given = g_given;
  }
  std::string text, faults;
  for (uint32_t p = 0; p < 4; ++p)
    text += fmt::format("{}{}: kind {}, {}, the game's type {} buttons {:X}", p ? "; " : "", p + 1, rex_input_title_pad_kind(p),
                        int(p) == place ? "the wheel" : linked >> p & 1 ? "linked" : "its own",
                        base[kPlaces + p * kBytes + 0x685], be32(kPlaces + p * kBytes + 0x6A0));
  if (aside > 5) faults += fmt::format(" the wheel not at place 1 in {} frames;", aside);
  if (astray > 2) faults += fmt::format(" something of theirs at their own places in {} frames;", astray);
  if (shaken) faults += fmt::format(" a vibration for one of them in {} frames;", shaken);
  REXLOG_INFO("PGR4 wheel menus probe: {} frames, {}, started with a wheel {}, keyboard {} (mnk_mode {}), {} | given: buttons {:04X}, "
              "triggers {} {}, sticks {} {} {} {}; the keyboard's {:04X}; dead zone {:.3f}:{}",
              frames, g.track ? "on the wheel's test track" : g.on ? "linked" : g.stays ? "the wheel gone, they stay" : "listened to", g.with_wheel,
              g.keyboard_was ? "player 1 by the launcher" : "as the launcher has it", REXCVAR_GET(mnk_mode), text,
              uint16_t(given.buttons), given.left_trigger, given.right_trigger, int16_t(given.thumb_lx), int16_t(given.thumb_ly),
              int16_t(given.thumb_rx), int16_t(given.thumb_ry), uint16_t(g.own.buttons), g.dead.dead,
              faults.empty() ? " OK" : " FAULT:" + faults);
  frames = aside = astray = shaken = 0;
}
