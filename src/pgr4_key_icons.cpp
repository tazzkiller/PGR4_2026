// pgr4_key_icons.h.
#include "pgr4_key_icons.h"

#include <atomic>
#include <chrono>
#include <exception>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>

#include "key_icons.h"  // windows.h
#include "online/friends.h"
#include "pgr4_device_signs.h"
#include "pgr4_wheel_menus.h"
#include "pgr4_wheel_setup.h"

#include <rex/cvar.h>
#include <rex/logging.h>

REXCVAR_DEFINE_BOOL(pgr4_keyboard_icons, true, "PGR4",
                    "While player 1 plays with the keyboard, the buttons the game shows are the keys chosen for them, as they are on "
                    "that keyboard, instead of a controller's");

// The SDK's (mnk_input_driver.cpp): each button's keys.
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

namespace {
using pgr4::key_icons::Icon;
using pgr4::key_icons::Keys;
using Icons = std::shared_ptr<const std::vector<Icon>>;
using Clock = std::chrono::steady_clock;

std::atomic<uint32_t> g_shown{0};

// What is drawn, by a thread of its own: 50 ms of it would be seen in a race.
struct Drawing {
  std::mutex mutex;
  Icons icons;
  uint32_t which = 0;  // the drawings made
  bool busy = false;
};
Drawing& Drawn() {  // never destroyed: the thread may outlive main
  static Drawing* const drawing = new Drawing;
  return *drawing;
}

Keys Chosen() {  // in key_icons.h's order of the buttons
  return {REXCVAR_GET(keybind_a),            REXCVAR_GET(keybind_b),            REXCVAR_GET(keybind_x),
          REXCVAR_GET(keybind_y),            REXCVAR_GET(keybind_left_shoulder), REXCVAR_GET(keybind_right_shoulder),
          REXCVAR_GET(keybind_left_trigger), REXCVAR_GET(keybind_right_trigger), REXCVAR_GET(keybind_back),
          REXCVAR_GET(keybind_start),        REXCVAR_GET(keybind_guide),        REXCVAR_GET(keybind_lstick_press),
          REXCVAR_GET(keybind_rstick_press), REXCVAR_GET(keybind_lstick_up),    REXCVAR_GET(keybind_lstick_down),
          REXCVAR_GET(keybind_lstick_left),  REXCVAR_GET(keybind_lstick_right), REXCVAR_GET(keybind_rstick_up),
          REXCVAR_GET(keybind_rstick_down),  REXCVAR_GET(keybind_rstick_left),  REXCVAR_GET(keybind_rstick_right),
          REXCVAR_GET(keybind_dpad_up),      REXCVAR_GET(keybind_dpad_down),    REXCVAR_GET(keybind_dpad_left),
          REXCVAR_GET(keybind_dpad_right)};
}

// The keyboard of the game's window, which its player may change as it runs (Windows' own shortcut). Without it in front: as
// last seen, at first this thread's.
HKL Keyboard() {
  static HKL last = GetKeyboardLayout(0);
  DWORD process = 0;
  const HWND front = GetForegroundWindow();
  const DWORD thread = front ? GetWindowThreadProcessId(front, &process) : 0;
  if (thread && process == GetCurrentProcessId())
    if (const HKL now = GetKeyboardLayout(thread)) last = now;
  return last;
}

void DrawAll(const Keys& keys, HKL keyboard) {
  const Clock::time_point from = Clock::now();
  std::vector<Icon> made;
  try {
    made = pgr4::key_icons::Draw(keys, keyboard);
  } catch (const std::exception& e) {
    REXLOG_WARN("PGR4 keyboard icons: {}", e.what());
    made.clear();
  }
  const double ms = std::chrono::duration<double, std::milli>(Clock::now() - from).count();
  std::string list;
  for (const Icon& one : made)
    if (one.row != 2 || !one.column) list += (list.empty() ? "" : ", ") + one.shows;
  Drawing& drawing = Drawn();
  std::lock_guard lock(drawing.mutex);
  drawing.busy = false;
  if (made.empty()) {
    REXLOG_WARN("PGR4 keyboard icons: none could be drawn, the controller's are kept");
    return;
  }
  drawing.icons = std::make_shared<const std::vector<Icon>>(std::move(made));
  ++drawing.which;
  REXLOG_INFO("PGR4 keyboard icons: {} drawn in {:.1f} ms for the keyboard {:08X}: {}", drawing.icons->size(), ms,
              uint32_t(uintptr_t(keyboard)), list);
}

Icons Now() {
  std::lock_guard lock(Drawn().mutex);
  return Drawn().icons;
}
}  // namespace

uint32_t Pgr4KeyIcons() { return g_shown.load(std::memory_order_relaxed); }

void Pgr4KeyIconsFrame() {
  // Beside a wheel, whichever of the keyboard and the controllers was used last; else what player 1 plays with. But where the
  // wheel's own keys for the menus are chosen (Tazz, 01/01/2027: « pour le menu du bind des touches menu pour le volant il faut
  // afficher les icônes manette et pas clavier si le clavier est activé (juste ce menu) »).
  const int beside = Pgr4MenusKeyIcons();
  const bool keyboard = REXCVAR_GET(pgr4_keyboard_icons) && !Pgr4WheelMenusKeysShown() &&
                        (beside >= 0 ? beside > 0 : Pgr4PlayerDevice(0) == int(pgr4::online::kKeyboard));
  uint32_t which = 0;
  if (keyboard) {
    static Clock::time_point looked{};
    static Keys keys;
    static HKL layout = nullptr;
    const Clock::time_point now = Clock::now();
    const bool due = looked == Clock::time_point{} || now - looked >= std::chrono::milliseconds(500);
    Drawing& drawing = Drawn();
    std::lock_guard lock(drawing.mutex);
    if (due && !drawing.busy) {
      looked = now;
      Keys chosen = Chosen();
      const HKL keyboard_now = Keyboard();
      if (chosen != keys || keyboard_now != layout) {
        keys = std::move(chosen);
        layout = keyboard_now;
        drawing.busy = true;
        std::thread(DrawAll, keys, layout).detach();
      }
    }
    which = drawing.which;
  }
  if (g_shown.exchange(which, std::memory_order_relaxed) != which)
    REXLOG_INFO("PGR4 keyboard icons: {}", which ? "the keyboard's keys are shown" : "the controller's buttons are shown");
}

bool Pgr4KeyIconsOver(uint8_t* blocks, size_t pitch, uint32_t width) {
  const Icons icons = Now();
  return icons && pgr4::key_icons::PutOver(*icons, blocks, pitch, width);
}
bool Pgr4KeyIconsOverDds(std::vector<uint8_t>& file) {
  const Icons icons = Now();
  return icons && pgr4::key_icons::PutOverDds(*icons, file);
}
