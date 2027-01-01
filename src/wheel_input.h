// Racing wheels read through DirectInput (30/12/2026, branch steering_wheel): what is plugged, and what
// each wheel says, as a controller of the console's. Nothing here knows the game or its SDK: the game
// (src/pgr4_wheel.cpp) and the launcher (src/launcher/launcher.cpp) read the wheels by this same code.
//
// Nothing about a wheel is guessed. What each of its controls is for comes from the player (Setting, kept
// by model in wheels.toml: the launcher's WHEEL, src/wheel_setup.h). Without that, a wheel is
// used only when all of this is known:
// - it is announced by DirectInput as DI8DEVTYPE_DRIVING;
// - the steering, the accelerator and the brake are the axes DirectInput's own action map gives for a
//   racing game (IDirectInputDevice8::BuildActionMap: DIAXIS_DRIVINGR_STEER, _ACCELERATE, _BRAKE);
// - the buttons are the ones its driver names ("Cross", "Right Paddle (R1)"...);
// - the end a pedal rests at is published for Logitech's wheels (255: GIMX's wiki, "G27 PS3",
//   "released = 0xFF"; Linux's hid-lg4ff.c adds them up the same way);
// - the whole travel of the wheel, as DirectInput calibrates it, is the whole travel of the stick.
// Any other wheel is logged and waits for the player's setting.
//
// The wheels an Xbox controller driver answers for (XInput) are left to it, as before.
#pragma once

#define DIRECTINPUT_VERSION 0x0800
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <dinput.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <format>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

namespace pgr4::wheel {
using Clock = std::chrono::steady_clock;

// The console's buttons, XInput's bits (XINPUT_GAMEPAD_*).
constexpr uint32_t kUp = 0x0001, kDown = 0x0002, kLeft = 0x0004, kRight = 0x0008, kStart = 0x0010, kBack = 0x0020,
                   kLeftShoulder = 0x0100, kRightShoulder = 0x0200, kA = 0x1000, kB = 0x2000, kX = 0x4000,
                   kY = 0x8000;
// Apart from them: the guide button and the gear lever's two ways.
constexpr uint32_t kGuide = 1u << 16, kLeverBack = 1u << 17, kLeverForward = 1u << 18;
// Ours, never given to the game: a bit XInput has no button for, and the SDK's guide, which no wheel of ours says there.
constexpr uint32_t kShowGauge = 0x0800, kOpenOptions = 0x0400, kOurs = kShowGauge | kOpenOptions;

// What a wheel's controls are for: the keys of the game's own wheel (layout 2000), then the menus' own (Tazz,
// 30/12/2026: « il commence par demander les touches qui servent au menu [...] ensuite il passe à la config du
// volant »). START, BACK and the d-pad are the same in both. One is not the console's: the cockpit's gauge shown or
// not (Tazz, the same day: « dans la config au volant tu vas ajouter une touche qui permet de l'afficher ou non »). One
// is not asked for: the key of the options over a race, given from these options (Options, src/wheel_setup.h).
enum Role {
  kSteering,
  kAccelerator,
  kBrake,
  kGearUp,
  kGearDown,
  kHandbrake,
  kHorn,
  kCamera,
  kLookBack,
  kGauge,
  kPause,
  kCarNames,
  kPadUp,
  kPadDown,
  kPadLeft,
  kPadRight,
  kOptionsKey,
  kMenuA,
  kMenuB,
  kMenuX,
  kMenuY,
  kMenuLeft,   // LB
  kMenuRight,  // RB
  // What the console's wheel has not (Tazz, 30/12/2026): asked for from the options, on a wheel known to have it (Extras).
  kClutch,
  kGear1,  // the lever's gears, each a button that stays down while it is in
  kGear2,
  kGear3,
  kGear4,
  kGear5,
  kGear6,
  kGear7,
  kGearReverse,
  kRoles
};
constexpr uint32_t kRoleButton[kRoles] = {
    0,     0,   0,     kRightShoulder, kLeftShoulder, kA, kB, kX, kY, kShowGauge,    kStart,
    kBack, kUp, kDown, kLeft,          kRight,        kOpenOptions,
    kA,    kB,  kX,    kY,             kLeftShoulder, kRightShoulder};
constexpr bool IsMenuKey(int role) { return role >= kMenuA && role <= kMenuRight; }
constexpr bool IsExtra(int role) { return role >= kClutch && role < kRoles; }
constexpr bool IsGear(int role) { return role >= kGear1 && role <= kGearReverse; }
constexpr bool IsDrivingKey(int role) { return role < kPause || IsExtra(role); }  // the other ones are both
constexpr bool IsPad(int role) { return role >= kPadUp && role <= kPadRight; }
// The driving's key a menus' one is without its own: a setting from before they were asked for.
constexpr int DrivingKeyOf(int menu_key) {
  constexpr int kOf[] = {kHandbrake, kHorn, kCamera, kLookBack, kGearDown, kGearUp};
  return kOf[menu_key - kMenuA];
}

// A control, as the player's setting names it.
struct Source {
  enum Kind : uint8_t { kNone, kAxis, kButton, kHat };
  Kind kind = kNone;
  uint32_t device = 0;           // another one than the wheel (pedals, a handbrake...): ModelOf; 0: the wheel
  uint16_t number = 0;           // DirectInput's instance
  uint16_t page = 0, usage = 0;  // its HID usage: another driver may number the same controls otherwise
  // An axis (kAxisLow..kAxisHigh): let go and pressed to the end, or the wheel's full left and full right. A
  // hat: the way pressed (kUp...).
  int32_t from = 0, to = 0;
  bool Same(const Source& o) const {  // the same control; each way of a hat is one
    return kind == o.kind && device == o.device && number == o.number && (kind != kHat || from == o.from);
  }
  bool operator==(const Source&) const = default;
};
struct Setting {
  std::string name;  // the wheel's, for who reads the file
  // What its player leads the menus with (Tazz, 01/01/2027: « si vous voulez utiliser une manette ou le clavier pour contrôler
  // les menus en jeu, appuyez sur une touche de la manette ou du clavier, autrement appuyez sur une touche de votre volant »):
  // the wheel's own keys, or a controller and the keyboard, both player one's beside it (src/pgr4_wheel_menus.cpp).
  enum Menus : uint8_t { kNotSaid, kByWheel, kByPad };
  Menus menus = kNotSaid;
  std::array<Source, kRoles> roles;
  // What one of these had until the player gave it something else, and nothing has now: its driver's name for it no longer
  // counts, or it would still do what it did (Wheel::NamedDown).
  std::vector<Source> unused;
  bool operator==(const Setting&) const = default;
};
using Settings = std::map<uint32_t, Setting>;  // by model
// Whether it has the menus' own keys.
inline bool HasMenuKeys(const Setting& s) {
  return std::any_of(s.roles.begin() + kMenuA, s.roles.begin() + kMenuRight + 1,
                     [](const Source& one) { return one.kind != Source::kNone; });
}
// Whether the launcher's WHEEL asked for all it needs: the steering and the keys its own questions are led with. A
// wheel without that is not set (src/wheel_setup.cpp begins by its questions, the launcher's PLAY offers them). With the
// menus led by a controller or the keyboard, the steering is all.
inline bool Whole(const Setting& s) {
  if (s.menus == Setting::kByPad) return s.roles[kSteering].kind != Source::kNone;
  constexpr int kNeeded[] = {kSteering, kMenuA, kMenuB, kMenuX, kMenuY, kPause};
  return std::all_of(std::begin(kNeeded), std::end(kNeeded),
                     [&](int role) { return s.roles[size_t(role)].kind != Source::kNone; });
}
constexpr uint32_t ModelOf(uint16_t vendor, uint16_t product) { return uint32_t(vendor) << 16 | product; }

// The file beside pgr4.exe. `problem`: what is wrong in it (those lines are left out), or why it could not
// be written; empty when all is well. No file: no settings, no problem.
constexpr const wchar_t* kSettingsFile = L"wheels.toml";
Settings ReadSettings(const std::filesystem::path& file, std::string* problem);
bool WriteSettings(const std::filesystem::path& file, const Settings& settings, std::string* problem);

// DirectInput gives every axis over this, as SDL asks it.
constexpr LONG kAxisLow = -32768, kAxisHigh = 32767;
// SDL's (test/testcontroller.c, SDL_EVENT_JOYSTICK_AXIS_MOTION): how far an axis goes to be the one meant, and how near it
// comes back for that to be over. And (StandardizeAxisValue) the half of a side, past which a control rests at an end, not
// at its middle.
constexpr LONG kMoved = 16000, kNear = 10000, kMiddle = 32767 / 2;

struct Control {
  DWORD type = 0;       // DirectInput's: kind, instance, attributes
  DWORD offset = 0;     // in the data read
  uint32_t button = 0;  // what its name says it is for
  bool taken = false;   // the player's setting has it, for something or for nothing: its name no longer counts
  bool unfit = false;   // an axis DirectInput does not scale: not used
  bool sent = false;    // an axis: it has moved from what DirectInput said of it before any report (Wheel::Sent)
  // An axis: where it rests (its first value of its own, the farthest from the middle since), once known; whether it is
  // away from there; whether it has been pressed and let go, as a pedal is.
  LONG rest = 0;
  bool rested = false, away = false, was_away = false, with_another = false, pressed = false;
  std::wstring name;
  uint16_t page = 0, usage = 0;
  uint16_t Number() const { return uint16_t(DIDFT_GETINSTANCE(type)); }
};

// What a controller of the console's would say.
struct Pad {
  int16_t steering = 0;
  uint8_t accelerator = 0, brake = 0;
  uint16_t buttons = 0;
  // What the console's have not (src/pgr4_wheel_drive.cpp).
  static constexpr int8_t kNoLever = -2;
  uint8_t clutch = 0;      // how far it is pressed
  uint8_t handbrake = 0;   // how far it is pulled, where it is an axis
  int8_t gear = kNoLever;  // the lever's: 1 to 7, -1 reverse, 0 in none
  bool operator==(const Pad&) const = default;
};

// The menus' keys and the driving's taking over from one another: a button held as they do counts for nothing until
// it is let go (the one that left the pause menu is not a key of the race).
struct Turn {
  bool driving = false;
  uint32_t held = 0;
  uint32_t Of(uint32_t down, bool driving_now) {
    if (driving_now != driving) {
      driving = driving_now;
      held = down;
    }
    held &= down;
    return down & ~held;
  }
};

// What a wheel is known to have beside the console's (Wheels::ExtrasOf): an H-pattern gear lever, a clutch, a handbrake
// that says how far it is pulled. `_set`: the player has said which controls they are.
struct Extras {
  bool lever = false, clutch = false, handbrake = false;
  bool lever_set = false, clutch_set = false;
  bool operator==(const Extras&) const = default;
  int gears = 7;  // the lever's, as far as it is known
};
inline bool HasLever(const Setting& s) {
  return std::any_of(s.roles.begin() + kGear1, s.roles.begin() + kGearReverse, [](const Source& g) { return g.kind != Source::kNone; });
}

// Whether each axis is waited for on its own (Wheel::Sent), or a device's all together at its first report (the game's
// pgr4_wheel_axes_apart).
inline std::atomic<bool> g_axes_apart{true};

// A device plugged: a wheel, or one a wheel's setting takes something from.
struct Wheel {
  uint64_t id = 0;  // counted from 1, never the same twice
  GUID instance = {};
  std::wstring path;
  std::string name, guid;
  uint16_t vendor = 0, product = 0;
  uint32_t Model() const { return ModelOf(vendor, product); }
  bool driving = false;  // announced as a wheel
  bool listed = false;   // a wheel by SDL's list or by its own steering's usage, however it is announced
  bool unknown = false;  // nothing says it is one: its controls listed, never read (Wheels::SeeOthers)
  bool aside = false;    // ... read for as long as every device is (Wheels::SeeAll)
  // By its USB identity, its name or its controls' own (wheel_input.cpp): pedals or a gear lever apart from a wheel; an
  // H-pattern lever or a clutch that are there; a lever a wheel may have or not, there once one of its gears is in.
  bool pedals_apart = false, lever_apart = false;
  bool lever = false, clutch = false;
  int gears = 7;
  int lever_first = -1, lever_reverse = -1;  // its buttons' numbers, for that alone
  std::atomic<bool> lever_seen{false};
  IDirectInputDevice8W* device = nullptr;
  HANDLE report = nullptr;  // set by DirectInput at each change
  std::vector<Control> axes, buttons, hats;
  int steering = -1, pedals[2] = {-1, -1};  // of axes, by DirectInput's action map; the accelerator, the brake
  bool known = false;                       // used without a setting
  bool open = false;                        // read
  DWORD size = 0;                           // of the data read
  std::atomic<bool> given{false};           // to who reads the wheels
  std::atomic<bool> gone{false};
  std::atomic<uint32_t> guide_presses{0};

  mutable std::mutex mutex;  // over all that follows, and the controls' `taken`
  // Where each role is read; `device` null: here.
  struct Bound {
    Source::Kind kind = Source::kNone;
    std::shared_ptr<Wheel> device;
    DWORD offset = 0;
    int32_t from = 0, to = 0;
  };
  std::array<Bound, kRoles> bound;
  std::vector<uint8_t> data, first, scratch;
  bool readable = false;
  // Until the wheel sends a report, DirectInput answers values of its own making (the steering
  // centred, the pedals half pressed on a Driving Force GT): the pedals are read as let go until then,
  // as it is plugged and as it is taken back after a loss.
  bool reported = false;
  // Those values stay on every axis the reports have not brought yet: a wheel may send its pedals apart from its
  // steering, and one of them left alone would be half pressed as soon as the wheel is turned. So an axis is the
  // wheel's own once it has changed from them. The mutex held. `at`: its place in the data read.
  bool Sent(DWORD at) const {
    if (!reported || !g_axes_apart.load(std::memory_order_relaxed)) return reported;
    return std::any_of(axes.begin(), axes.end(), [at](const Control& a) { return a.offset == at && a.sent; });
  }
  bool active = true, guide_down = false;
  uint32_t packet = 1;
  Pad last;             // as given
  std::atomic<float> scale{1.0f};  // the steering's share of its way for the same share of this one's, as the game wants it
  uint32_t keys = 0;    // as read last, for those that go down
  uint32_t let_go = 0;  // the game's: what was held when its window was closed counts for nothing (src/pgr4_wheel.cpp)
  Turn turn;
  // The probe's.
  std::array<Pad, 16> history{};
  uint32_t reads = 0, signals = 0, failures = 0, acquired_again = 0;
  bool fresh = false;  // a change not given yet
  Clock::time_point moved_at{};
  double wait_max_ms = 0.0;
  bool seen_released[2] = {false, false};
  LONG low[3] = {LONG_MAX, LONG_MAX, LONG_MAX}, high[3] = {LONG_MIN, LONG_MIN, LONG_MIN};

  ~Wheel() {
    if (device) {
      device->Unacquire();
      device->Release();
    }
    if (report) CloseHandle(report);
  }
  // `at`: a control's place in the data read. The mutex held, or from the thread that reads.
  LONG Axis(DWORD at) const {
    LONG value = 0;
    std::memcpy(&value, data.data() + at, sizeof(value));
    return value;
  }
  bool Down(DWORD at) const { return (data[at] & 0x80) != 0; }
  // The ways a hat is pressed: hundredths of a degree clockwise from up, 0xFFFF in the low word when let go.
  uint32_t Hat(DWORD at) const {
    DWORD hat = 0;
    std::memcpy(&hat, data.data() + at, sizeof(hat));
    if (LOWORD(hat) == 0xFFFF) return 0;
    uint32_t down = 0;
    if (hat > 27000 || hat < 9000) down |= kUp;
    if (hat > 0 && hat < 18000) down |= kRight;
    if (hat > 9000 && hat < 27000) down |= kDown;
    if (hat > 18000) down |= kLeft;
    return down;
  }
  // What its driver's names say is pressed, the lever and the guide button apart. The mutex held.
  uint32_t NamedDown() const;
  // Whether the steering is this one of its axes. Its mutex held.
  bool Steers(size_t axis) const;
  // What it says, with the controls its setting takes from other devices. `lever_back_up`: the lever pulled
  // back shifts up, pushed forward down; or the other way round. `driving`: the race's keys, not the menus'.
  // Takes the mutexes, one at a time.
  Pad Read(bool lever_back_up, bool driving, uint32_t* all = nullptr) const;
};
using WheelPtr = std::shared_ptr<Wheel>;

// An axis' share of its way from `from` to `to`, 0 to 1.
inline double Way(LONG value, int32_t from, int32_t to) {
  return from == to ? 0.0 : std::clamp((double(value) - from) / (double(to) - from), 0.0, 1.0);
}

class Wheels {
 public:
  using Log = std::function<void(bool warning, const std::string& line)>;  // called from any thread
  explicit Wheels(Log log) : log_(std::move(log)) {}
  ~Wheels();
  Wheels(const Wheels&) = delete;

  // Before Start: where the players' settings are (never said: only the wheels known without one).
  void SettingsIn(std::filesystem::path file) { file_ = std::move(file); }
  // Before Start, for the player to set a wheel (src/wheel_setup.h): every game controller but XInput's is
  // read, none is given, and `each` is called at each change of one, on the thread that reads them.
  void ReadAll(std::function<void(const Wheel&)> each) { each_ = std::move(each); }

  // Before Start, for the launcher: the other devices looked at too, never read: a wheel nothing says is one is among
  // them, and could not be set by the player otherwise (Others).
  void SeeOthers() { others_ = true; }

  // Looks for the wheels, then for what is plugged later. `wait_ms`: how long to wait for the first look
  // (0: not at all; another device's driver may keep DirectInput waiting).
  bool Start(uint32_t wait_ms);
  std::vector<WheelPtr> Given() const;   // the wheels in use
  std::vector<WheelPtr> Opened() const;  // every device read
  // The wheels plugged, used or not: announced as one, in SDL's list, or set by the player.
  std::vector<WheelPtr> Plugged() const;
  // The devices that nothing says are wheels, and that have what the player's setting asks for (Whole): an axis to
  // steer, five buttons. XInput's are not among them; which ones are gamepads is for who asks to say.
  std::vector<WheelPtr> Others() const;
  WheelPtr Find(uint64_t id) const;      // one of those in use
  Setting Of(const Wheel& wheel) const;  // the player's setting for it, or what is known without one
  Setting Kept(const Wheel& wheel) const;  // the player's setting alone, empty without
  Extras ExtrasOf(const Wheel& wheel) const;  // what is known of it and of what is plugged beside it
  void Use(uint32_t model, const Setting& setting);  // from now on; not written
  // Called as `each` is (ReadAll), from now on and while the wheels are in use: a setting changed in the game itself. None: no
  // more, and not being called once this is back.
  void Watch(std::function<void(const Wheel&)> watch);
  void ReadAgain();                     // the settings' file, then the wheels: soon, on the finder's thread
  // While the wheels are in use, for the player to set one in the game itself (src/pgr4_wheel_setup.cpp): every game controller
  // but XInput's read as well, as ReadAll has them, none of those given for that. Off: let go, and the settings are the file's
  // again at once, whatever Use said since.
  void SeeAll(bool on);
  void Ask() { SetEvent(asked_); }      // read again, for a wheel that has to be asked or that was lost
  void KeepFromSdl() const;
  HWND Window() const { return window_; }  // hidden, theirs: for another use of a device (src/wheel_force.h)
  uint32_t Changes() const { return changes_.load(std::memory_order_acquire); }  // of what is plugged

 private:
  template <typename... Args>
  void Say(bool warning, std::format_string<Args...> text, Args&&... args) const {
    log_(warning, std::format(text, std::forward<Args>(args)...));
  }
  void FinderThread();
  void ReaderThread();
  void LoadSettings();
  void Look(bool bind = false);
  WheelPtr Open(const DIDEVICEINSTANCEW& found, bool read);
  void Bind();
  void ReadWheel(Wheel& w, bool signalled);
  static LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wide, LPARAM data);
  void Removed(const wchar_t* path);

  const Log log_;
  std::filesystem::path file_;
  std::function<void(const Wheel&)> each_;
  std::mutex watch_mutex_;  // before every other one of theirs
  std::function<void(const Wheel&)> watch_;
  bool others_ = false;
  std::atomic<bool> all_{false};
  mutable std::mutex mutex_;  // over wheels_ and settings_
  std::vector<WheelPtr> wheels_;
  Settings settings_;
  std::atomic<size_t> count_{0};
  std::atomic<uint32_t> changes_{0};
  uint64_t next_ = 0;
  IDirectInput8W* input_ = nullptr;  // the finder's
  std::atomic<HWND> window_{nullptr};  // ... hidden: DirectInput wants one, Windows tells it what is plugged
  HANDLE stop_ = nullptr, looked_ = nullptr, changed_ = nullptr, asked_ = nullptr;
  std::thread finder_, reader_;
};
// Whether one of these has the PlayStation's names on its buttons (wheel_input.cpp, kNames): which icons to show.
bool PlayStationKeys(const std::vector<WheelPtr>& wheels);

}  // namespace pgr4::wheel
