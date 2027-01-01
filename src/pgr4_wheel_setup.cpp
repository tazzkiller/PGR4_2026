// The wheel set by its player on the test track (30/12/2026, Tazz: « lancer une course (piste michelin) dans la
// launcher et de notre coté en course on creer un overlay pour configurer les touches et le volant »). The
// launcher starts the game with --pgr4_wheel_setup and a user data folder of its own: a car alone on the
// Michelin track by the way of the PC's test (src/pgr4_pc_test.cpp), a window over it. The questions and what is
// kept are src/wheel_setup.cpp's; here, what the game is given and what is shown.
//
// While it asks, the game is paused, without its menu, and the window at the screen's middle (Tazz, the same day:
// « le jeu se met en pause (sans menu) et affiche au centre l'outil de configuration »); then the car is driven,
// the window at the top right; START pauses again, for the window's own menu.
//
// The game never sees a wheel plugged or unplugged: it has one from its start to its end, still while it is paused.
// START, BACK and the guide button are not given to it: the pause menu would lead out of the track, and BACK opens the
// trial's own options (Tazz, the same day: « back options, qui ouvrira un menu pour choisir la transmission et la taille
// du tachymètre dans le cockpit [...] ces choix doivent s'enregistrer et être appliqués directement quand on lance le jeu
// (un changement ensuite en jeu prend le dessus) »). Its gears are manual until the player chose otherwise there (Tazz:
// « le jeu doit se lancer en manuel pour les vitesses, sinon on peut pas essayer »).
//
// The same options over a race of the game's, by a key the player gave them (Tazz, the same day: « le même comportement
// que ce qu'elle fait dans le circuit, donc une pause avec ce menu (attention, dans une course en ligne, mettre en pause
// n'arrête pas le jeu, donc tu dois bien respecter ça aussi) »): the race paused as START pauses it, whose time goes on in
// an online one, then the window without the pause menu; nothing of the wheels is the game's until it is closed. They begin
// there with the two lists of START's menu (Tazz, 01/01/2027: « ce menu, quand on est en jeu, doit comporter en haut ces deux
// choix aussi »), the same questions over the game's own wheels, written as each one ends.
//
// And the whole of it in the game itself, without the launcher, from the line of its options that was the controllers' (Tazz, the
// same day): Pgr4WheelTrack. The race is made as the game's own test track makes its (Playtime\TestTrackHome.lua), left as its
// own are (UILoad), for the main menu; the player's profile, options and sounds are theirs there, and only what the trial's own
// options change is changed. The wheels are the game's, the one being set brought to the first place; the others, the controllers
// and the keyboard give the game nothing, and lead the window alone.
#include "pgr4_wheel_setup.h"

#include "pgr4_pc_test.h"
#include "pgr4_wheel.h"
#include "pgr4_wheel_force.h"
#include "pgr4_wheel_menus.h"
#include "pgr4_wheel_setup_text.h"
#include "pgr4_wheel_steer.h"
#include "wheel_setup.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <set>
#include <span>
#include <vector>

#include <fmt/format.h>
#include <rex/cvar.h>
#include <rex/input/input_driver.h>
#include <rex/logging.h>
#include <rex/system/kernel_state.h>
#include <rex/system/xmemory.h>

REXCVAR_DEFINE_BOOL(pgr4_wheel_setup, false, "PGR4",
                    "PGR4Launcher's WHEEL: the Michelin track, to set a wheel (set by the launcher on the "
                    "command line only)");
REXCVAR_DEFINE_INT32(pgr4_wheel_setup_car, 1039, "PGR4",
                     "The vehicle the wheel is set with, by its number in the game's data (1039: the Enzo Ferrari); 0: "
                     "the first of the game's list");
REXCVAR_DEFINE_INT32(pgr4_wheel_setup_route, 6006, "PGR4",
                     "The Michelin track's route the wheel is set on: 6001 the oval, 6002 to 6006 the tests (short, medium, "
                     "long, complex, ultimate), 6007 the skid pan");
REXCVAR_DEFINE_BOOL(pgr4_wheel_setup_plain_loading, true, "PGR4",
                    "The Michelin track a wheel is set on loads without the frame of the race's details, which has none "
                    "to show there (off: the empty frame)");
REXCVAR_DEFINE_BOOL(pgr4_wheel_race_options, true, "PGR4",
                    "The wheel's options over a race too, by a key given to them on the wheel's test track (off: there "
                    "alone, and no such key asked for)");
REXCVAR_DEFINE_BOOL(pgr4_wheel_race_lists, true, "PGR4",
                    "The wheel's options over a race begin with its two lists of keys, the menus' and the race's, changed there as "
                    "on its test track (off: changed there alone)");
REXCVAR_DECLARE(bool, pgr4_wheel_axes_apart);
REXCVAR_DEFINE_BOOL(pgr4_wheel_stick_pad, true, "PGR4",
                    "Setting a wheel: a stick may answer for the d-pad; false: a d-pad or buttons alone (as 30/12/2026, 18:48)");
REXCVAR_DEFINE_BOOL(pgr4_wheel_setup_rebind, true, "PGR4",
                    "Setting a wheel: START's menu is of lines, with the lists of its keys, each asked for alone and exchanged with "
                    "what has it (off: a key for each thing, all asked again)");
REXCVAR_DEFINE_BOOL(pgr4_wheel_setup_wait, true, "PGR4",
                    "Setting a wheel: 5 s without touching it before the first question (off: asked at once); read as it opens");
REXCVAR_DEFINE_BOOL(pgr4_wheel_setup_welcome, true, "PGR4",
                    "Setting a wheel: a welcome over the track, the race paused, once all is asked (off: driven at once); read "
                    "as it opens");
REXCVAR_DEFINE_BOOL(pgr4_wheel_track_pads, true, "PGR4",
                    "On the wheel's test track a controller and the keyboard always lead its windows, also where the wheel's player has "
                    "them off in the menus (off: as in the menus)");
REXCVAR_DEFINE_BOOL(pgr4_wheel_menu_track, true, "PGR4",
                    "A game started with a wheel: the options' CONTROLLERS is STEERING WHEEL, which opens the wheel's test track in the "
                    "game itself (off: the controllers' page, as without a wheel); read as the game starts, then each time");
REXCVAR_DECLARE(bool, pgr4_wheel_lever_back_up);
REXCVAR_DECLARE(int32_t, pgr4_wheel_gears);
REXCVAR_DECLARE(double, pgr4_wheel_force);
REXCVAR_DECLARE(bool, pgr4_wheel_ffb_enhanced);
REXCVAR_DECLARE(double, pgr4_wheel_force_enhanced);
REXCVAR_DECLARE(bool, pgr4_wheel_feel_abs);
REXCVAR_DECLARE(bool, pgr4_wheel_linear);
REXCVAR_DECLARE(bool, pgr4_wheel_linear_with_enhanced);
REXCVAR_DECLARE(int32_t, pgr4_wheel_rotation);
REXCVAR_DECLARE(int32_t, pgr4_wheel_car_rotation);
REXCVAR_DECLARE(int32_t, pgr4_wheel_bike_rotation);
REXCVAR_DECLARE(bool, pgr4_wheel_shown_held);
REXCVAR_DECLARE(bool, pgr4_wheel_h_lever);
REXCVAR_DECLARE(bool, pgr4_wheel_clutch);
REXCVAR_DECLARE(bool, pgr4_wheel_handbrake_progressive);
REXCVAR_DECLARE(double, pgr4_cockpit_gauge_size);
REXCVAR_DECLARE(bool, pgr4_cockpit_gauge_right);

bool Pgr4DrivingScreen();  // src/pgr4_menu.cpp
bool Pgr4P2Probe();  // src/pgr4_profile.cpp: development, with a capture folder
bool Pgr4PadKept(uint32_t place);  // ... this place's controller is kept from the game until let go
void Pgr4CloseWindow();  // src/pgr4_menu.cpp: as by its close button
void Pgr4ToggleCockpitGauge();  // src/pgr4_hooks.cpp
void Pgr4SaveMenuSetting(const char* key, const std::string& value);  // ... to pgr4.toml
int CockpitGaugePercent();  // src/pgr4_menu.cpp

using namespace rex;
using namespace rex::input;
namespace text = pgr4::wheel_text;
using pgr4::wheel::Clock;
using pgr4::wheel::Control;
using pgr4::wheel::Options;
using pgr4::wheel::Pad;
using pgr4::wheel::Setting;
using pgr4::wheel::Source;
using pgr4::wheel::Teach;
using pgr4::wheel::WheelPtr;
using pgr4::wheel::Wheels;
using Setup = pgr4::wheel::Setup;
using Step = Setup::Step;

bool Pgr4WheelSetup() { return REXCVAR_GET(pgr4_wheel_setup); }

// ---------------------------------------------------------------------------------------------------
// What the game is given.
namespace {
bool LeverBackUp() { return REXCVAR_GET(pgr4_wheel_lever_back_up); }

constexpr DeviceId kOnlyId = DeviceId(0x57484C0000ull);  // src/pgr4_wheel.cpp's first, whose own count from 1

class SetupDriver final : public InputDriver {
 public:
  SetupDriver() : InputDriver(nullptr, 0) {}
  ~SetupDriver() override;
  X_STATUS Setup() override {
    if (!questions.Start(3000)) return X_STATUS_UNSUCCESSFUL;
    if (Pgr4MenusByPad()) {
      questions.KeepFromSdl();  // before it starts
      pads = std::make_unique<Pgr4SetupPads>([this] { return is_active(); });
    }
    return X_STATUS_SUCCESS;
  }
  void OnWindowAvailable(rex::ui::Window* window) override {
    if (pads) pads->Attach(window);
  }
  void EnumerateDevices(std::vector<DeviceInfo>& out) override {
    DeviceInfo info;
    info.id = kOnlyId;
    info.name = "The wheel to set";
    info.guid = "pgr4_wheel_setup";
    info.subtype = XINPUT_DEVSUBTYPE_WHEEL;
    out.push_back(std::move(info));
  }
  X_RESULT GetDeviceState(DeviceId id, X_INPUT_STATE* out_state) override {
    if (id != kOnlyId) return X_ERROR_DEVICE_NOT_CONNECTED;
    questions.Ask();
    const bool active = is_active();
    questions.InFront(active);
    pgr4::wheel::g_axes_apart = REXCVAR_GET(pgr4_wheel_axes_apart);
    pgr4::wheel::g_stick_pad = REXCVAR_GET(pgr4_wheel_stick_pad);
    pgr4::wheel::g_track_pads = REXCVAR_GET(pgr4_wheel_track_pads) && Pgr4MenusByPad();
    if (pads) {
      const Pgr4SetupPads::Said said = pads->Read(active);
      questions.Led(said.down, said.any, said.models);
      Pgr4MenusPadIcons(said.pads && questions.LedByPad());
      Pgr4MenusKeyIcons(said.keys && questions.LedByPad());
    }
    Pad now = questions.Read(LeverBackUp());
    if (!active) now = {};  // without the window in front: nothing touched
    now.steering = Pgr4WheelScaled(now.steering, Pgr4WheelTurn(0, true).scale);  // given while it is driven alone
    now.buttons &= uint16_t(~(pgr4::wheel::kStart | pgr4::wheel::kBack));
    std::lock_guard lock(mutex);
    if (now.buttons & ~last.buttons & pgr4::wheel::kShowGauge) Pgr4ToggleCockpitGauge();
    if (!(now == last)) {
      ++packet;
      last = now;
    }
    given[reads++ % given.size()] = now;
    if (!out_state) return X_ERROR_SUCCESS;
    std::memset(out_state, 0, sizeof(*out_state));
    out_state->packet_number = packet;
    out_state->gamepad.buttons = uint16_t(now.buttons & ~pgr4::wheel::kOurs);
    out_state->gamepad.left_trigger = now.brake;
    out_state->gamepad.right_trigger = now.accelerator;
    out_state->gamepad.thumb_lx = now.steering;
    return X_ERROR_SUCCESS;
  }
  X_RESULT GetDeviceCapabilities(DeviceId id, uint32_t, X_INPUT_CAPABILITIES* out_caps) override {
    if (!out_caps) return X_ERROR_BAD_ARGUMENTS;
    if (id != kOnlyId) return X_ERROR_DEVICE_NOT_CONNECTED;
    std::memset(out_caps, 0, sizeof(*out_caps));
    out_caps->type = XINPUT_DEVTYPE_GAMEPAD;
    out_caps->sub_type = XINPUT_DEVSUBTYPE_WHEEL;
    uint32_t buttons = 0;
    for (const uint32_t b : pgr4::wheel::kRoleButton) buttons |= b;
    out_caps->gamepad.buttons = uint16_t(buttons & ~pgr4::wheel::kOurs);
    out_caps->gamepad.left_trigger = out_caps->gamepad.right_trigger = 0xFF;
    out_caps->gamepad.thumb_lx = int16_t(-1);
    return X_ERROR_SUCCESS;
  }
  X_RESULT SetDeviceVibration(DeviceId id, X_INPUT_VIBRATION*) override {
    return id == kOnlyId ? X_ERROR_SUCCESS : X_ERROR_DEVICE_NOT_CONNECTED;
  }
  X_RESULT GetDeviceKeystroke(DeviceId id, uint32_t, X_INPUT_KEYSTROKE*) override {
    return id == kOnlyId ? X_ERROR_EMPTY : X_ERROR_DEVICE_NOT_CONNECTED;
  }

  bool InFront() const { return is_active(); }

  pgr4::wheel::Setup questions{[](bool warning, const std::string& line) {
                                 if (warning) {
                                   REXLOG_WARN("{}", line);
                                 } else {
                                   REXLOG_INFO("{}", line);
                                 }
                               },
                               Pgr4WheelsFile()};
  std::unique_ptr<Pgr4SetupPads> pads;  // none: the wheel's keys alone
  std::mutex mutex;  // over what follows
  Pad last;
  uint32_t packet = 1, reads = 0;
  std::array<Pad, 16> given{};  // the last ones: the probe's
};

std::atomic<SetupDriver*> g_driver{nullptr};

// In the game itself: the same questions, over its wheels (OpenTrack, below).
struct Track {
  std::shared_ptr<Setup> questions;
  Pad pad;  // what the wheel being set gives now
};
std::mutex g_track_mutex;  // over it, and nothing else meanwhile
Track g_track;
std::atomic<bool> g_on_track{false}, g_track_kept{false}, g_track_lua{false}, g_line{false};

// The questions asked now, wherever they are; none without.
std::shared_ptr<Setup> Asked() {
  if (SetupDriver* const driver = g_driver.load(std::memory_order_acquire))
    return std::shared_ptr<Setup>(std::shared_ptr<Setup>(), &driver->questions);
  std::lock_guard lock(g_track_mutex);
  return g_track.questions;
}
void WriteOptions();
SetupDriver::~SetupDriver() {
  g_driver = nullptr;
  WriteOptions();
  Pgr4WheelForcesEnd();
}

// The trial's options, in the window's order: the gears (0 automatic, 1 by hand); by hand, the wheel's gear lever and its
// clutch, and a handbrake that is an axis (src/pgr4_wheel_drive.cpp), each only where the wheel is known to have it (Tazz: « si
// on est capable de savoir si le volant a ces fonctions, tu affiches et permets leur configuration (on / off) dans le menu
// options, autrement c'est sur off et tu n'affiches rien »); the force feedback (0 ORIGINAL, the
// game's; 1 ENHANCED: src/pgr4_wheel_force.cpp) and its strength, each its own (every 5%), the one of the two alone
// shown; ENHANCED's effects, a page of their own (0 to 200%, every 5), a car's ABS among them, felt or not (Tazz,
// 01/01/2027: « pour l'abs tu mettras une option pour l'activer désactiver dans le menu »), a slide of the rear one line
// (« fusionne-les », of the two it had); the steering (0 the game's, 1
// linear), which has no line since it goes with ORIGINAL or ENHANCED (Pgr4WheelLinear), and how far the wheel turns (src/pgr4_wheel_steer.cpp), with the angles its launcher offers; whether the wheel
// shown follows the player's; the cockpit's gauge's size (50 to 100%, every 5, as the race pause's OPTIONS), its place (0
// the middle, 1 the right). Each has its effect as it changes, and is written then too, or once its key is let go (Tazz:
// « tu enregistres en temps réel »). The last line of the first page is the key that opens them in a race. Over a race, the
// first two are the lists of its keys.
enum Option {
  kOptionMenuKeys,
  kOptionRaceKeys,
  kOptionGears,
  kOptionLever,
  kOptionClutch,
  kOptionHandbrake,
  kOptionFeel,
  kOptionForce,
  kOptionFeelForce,
  kOptionEffects,
  kOptionLinear,
  kOptionTurn,
  kOptionCarTurn,
  kOptionBikeTurn,
  kOptionShown,
  kOptionGauge,
  kOptionPlace,
  kOptionKey,
  kOptionGain,  // the first of the effects, in Pgr4WheelGains' order
  kOptionAbs = kOptionGain + 4,  // ... but this one, after the tyres'
  kOptions = kOptionGain + 12
};
constexpr int GainOf(int option) { return option - kOptionGain - (option > kOptionAbs ? 1 : 0); }
constexpr int kGainStep = 5, kGainMost = 200;
constexpr int kTurns[] = {0, 270, 360, 540, 720, 900, 1080, 1440, 2520};
constexpr int kCarTurns[] = {0, 180, 270, 360, 450, 540, 720, 900, 1080};
// A bike's: 0 is the most of them, the console's wheel's way (Reach::kConsole), or the whole of a wheel whose own is not said.
constexpr int kBikeTurns[] = {90, 120, 150, 180, 210, 240, 0};
int g_options[kOptions] = {};  // as last given to the game
int g_gears = 1;               // the car's
bool g_gears_new = false;      // the script is to give them to the game
}  // namespace

bool Pgr4WheelTrack() { return g_on_track.load(std::memory_order_acquire); }
bool Pgr4WheelTrackKept() { return g_track_kept.load(std::memory_order_acquire); }

bool Pgr4WheelSetupPlayStation() {
  const std::shared_ptr<Setup> questions = Asked();
  return questions && questions->PlayStation();
}

Pad Pgr4WheelSetupPad() {
  SetupDriver* const driver = g_driver.load(std::memory_order_acquire);
  if (!driver) return {};
  std::lock_guard lock(driver->mutex);
  return driver->last;
}

Pgr4ForceWheel Pgr4WheelSetupDriven() {
  const std::shared_ptr<Setup> questions = Asked();
  if (!questions) return {};
  const SetupDriver* const driver = g_driver.load(std::memory_order_acquire);
  return {questions->Driven(), questions->Window(), driver ? driver->InFront() : Pgr4WheelsInFront()};
}

namespace {
// The nearest of these to an angle; none (0) is not one.
int TurnAt(std::span<const int> turns, int degrees) {
  const int none = int(std::ranges::find(turns, 0) - turns.begin());
  int best = none;
  for (int i = 0; degrees > 0 && i < int(turns.size()); ++i)
    if (i != none && (best == none || std::abs(turns[size_t(i)] - degrees) < std::abs(turns[size_t(best)] - degrees))) best = i;
  return best;
}
// As they are now, the gears apart. `lists`: with the two lists of keys, which the track has in START's menu.
std::vector<Options::Choice> OptionsNow(int gears, bool lists) {
  g_options[kOptionGears] = gears;
  g_options[kOptionLever] = REXCVAR_GET(pgr4_wheel_h_lever) ? 1 : 0;
  g_options[kOptionClutch] = REXCVAR_GET(pgr4_wheel_clutch) ? 1 : 0;
  g_options[kOptionHandbrake] = REXCVAR_GET(pgr4_wheel_handbrake_progressive) ? 1 : 0;
  g_options[kOptionLinear] = REXCVAR_GET(pgr4_wheel_linear) ? 1 : 0;
  g_options[kOptionTurn] = TurnAt(kTurns, REXCVAR_GET(pgr4_wheel_rotation));
  g_options[kOptionCarTurn] = TurnAt(kCarTurns, REXCVAR_GET(pgr4_wheel_car_rotation));
  g_options[kOptionBikeTurn] = TurnAt(kBikeTurns, REXCVAR_GET(pgr4_wheel_bike_rotation));
  g_options[kOptionShown] = REXCVAR_GET(pgr4_wheel_shown_held) ? 1 : 0;
  g_options[kOptionFeel] = REXCVAR_GET(pgr4_wheel_ffb_enhanced) ? 1 : 0;
  g_options[kOptionForce] = int(std::lround(std::clamp(REXCVAR_GET(pgr4_wheel_force), 0.0, 1.0) * 20));
  g_options[kOptionFeelForce] = int(std::lround(std::clamp(REXCVAR_GET(pgr4_wheel_force_enhanced), 0.0, 1.0) * 20));
  g_options[kOptionGauge] = (CockpitGaugePercent() - 50) / 5;
  g_options[kOptionPlace] = REXCVAR_GET(pgr4_cockpit_gauge_right) ? 1 : 0;
  std::vector<Options::Choice> out(kOptions);
  const auto choice = [&](int option, int count, int of = -1, int when = 0) {
    out[size_t(option)] = {.value = g_options[option], .count = count, .of = of, .when = when};
  };
  for (const int list : {kOptionMenuKeys, kOptionRaceKeys})
    out[size_t(list)] = {.there = lists && REXCVAR_GET(pgr4_wheel_race_lists), .kind = Options::kList};
  choice(kOptionGears, 2);
  choice(kOptionLever, 2, kOptionGears, 1);
  choice(kOptionClutch, 2, kOptionGears, 1);
  choice(kOptionHandbrake, 2);
  for (const auto& [option, extra] : {std::pair(kOptionLever, Options::kHLever), std::pair(kOptionClutch, Options::kClutchPedal),
                                      std::pair(kOptionHandbrake, Options::kHandbrakeWay)})
    out[size_t(option)].extra = extra, out[size_t(option)].there = false;  // until the wheel is known to have it
  choice(kOptionFeel, 2);
  choice(kOptionForce, 21, kOptionFeel, 0);
  choice(kOptionFeelForce, 21, kOptionFeel, 1);
  out[kOptionEffects] = {.of = kOptionFeel, .when = 1, .kind = Options::kMore};
  // The steering goes with the force feedback, without a line of its own (Pgr4WheelLinear).
  const bool together = REXCVAR_GET(pgr4_wheel_linear_with_enhanced);
  choice(kOptionLinear, 2);
  out[kOptionLinear].there = !together;
  choice(kOptionTurn, int(std::size(kTurns)));
  choice(kOptionCarTurn, int(std::size(kCarTurns)), together ? kOptionFeel : kOptionLinear, 1);
  choice(kOptionBikeTurn, int(std::size(kBikeTurns)));
  choice(kOptionShown, 2);
  choice(kOptionGauge, 11);
  choice(kOptionPlace, 2);
  out[kOptionKey] = {.there = REXCVAR_GET(pgr4_wheel_race_options), .kind = Options::kKey};
  const std::span<const Pgr4WheelGain> gains = Pgr4WheelGains();
  for (int i = kOptionGain; i < kOptions; ++i) {
    if (i == kOptionAbs) {
      g_options[i] = REXCVAR_GET(pgr4_wheel_feel_abs) ? 1 : 0;
      choice(i, 2);
    } else {
      g_options[i] = int(std::lround(std::clamp(gains[size_t(GainOf(i))].get() * 100, 0.0, double(kGainMost)) / kGainStep));
      choice(i, kGainMost / kGainStep + 1);
    }
    out[size_t(i)].page = 1;
  }
  return out;
}
// Before the first question.
void Prepare(Setup& questions, int gears) {
  questions.Offer(OptionsNow(gears, false));
  questions.Lists(REXCVAR_GET(pgr4_wheel_setup_rebind));
  questions.Waits(REXCVAR_GET(pgr4_wheel_setup_wait));
  questions.Welcomes(REXCVAR_GET(pgr4_wheel_setup_welcome));
  pgr4::wheel::g_asks_who = Pgr4MenusByPad();
  questions.Asks(Pgr4MenusByPad());
}
}  // namespace

std::unique_ptr<rex::system::IInputSystem> Pgr4MakeWheelSetupInput(bool) {
  auto driver = std::make_unique<SetupDriver>();
  g_gears = REXCVAR_GET(pgr4_wheel_gears) == 0 ? 0 : 1;
  Prepare(driver->questions, g_gears);
  if (driver->Setup() != X_STATUS_SUCCESS) {
    REXLOG_ERROR("PGR4 wheel setup: the wheels cannot be read");
    driver.reset();
  }
  auto input = CreateDefaultInputSystem(true);  // the silent controller alone
  if (input && driver) {
    g_driver = driver.get();
    input->AddDriver(std::move(driver));
  }
  return input;
}

// ---------------------------------------------------------------------------------------------------
// What is shown. The window's pieces are the script's (Pgr4WheelSetupLua); every text is a place of ours in
// the game's memory, whose letters change under it.
namespace {
constexpr uint32_t kTextFirst = 0x7F5E7000;  // after the radios' (pgr4_radios.h)
constexpr int kBars = 3, kLines = 17;
enum Slot {
  kSlotTitle,
  kSlotSide,  // at the heading's right
  kSlotAsk,
  kSlotFoot,
  kSlotFootLeft,
  kSlotFootKey,      // ... their icons, taller than their words; empty: with these, or none
  kSlotFootLeftKey,
  kSlotBar,
  kSlotName = kSlotBar + kBars,
  kSlotValue = kSlotName + kLines,
  kSlotHint = kSlotValue + kLines,  // the welcome's second line, or the seconds left
  kSlotHintLast,                    // a third one
  kSlotLine,                        // the game's options' line, and its help
  kSlotLineHelp,
  kSlots
};
constexpr size_t kSlotChars = 128;

std::mutex g_mutex;  // over all that follows
uint32_t g_guest = 0;
int g_language = 2;  // the menus', as the game asks for a text
std::u16string g_slots[kSlots];
bool g_shown = false;
int g_revision = 0;  // of the texts whose width is measured
double g_bars[kBars] = {};
uint32_t g_lit = 0;  // lines
int g_option_lines = 0;  // of the options, as shown
bool g_paused = true;     // the game is to be
bool g_closed = false;    // asked to close
std::set<int> g_ask_long;  // questions that do not fit with what they are for
int g_ask_role = -1;       // the one shown
std::string g_said_text;

std::u16string Say(text::Text what, const std::u16string& with = {}) {
  std::u16string s = text::kTexts[what][g_language];
  if (const size_t at = s.find(u"{0}"); at != std::u16string::npos) s.replace(at, 3, with);
  return s;
}
void Write(uint8_t* base, int slot) {
  if (!g_guest) return;
  const std::u16string& s = g_slots[slot];
  uint8_t* const at = base + g_guest + size_t(slot) * kSlotChars * 2;
  const size_t count = std::min(s.size(), kSlotChars - 1);
  for (size_t i = 0; i <= count; ++i) {
    const char16_t c = i < count ? s[i] : u'\0';
    at[2 * i] = uint8_t(c >> 8);
    at[2 * i + 1] = uint8_t(c);
  }
}
void Set(uint8_t* base, int slot, std::u16string s) {
  if (s.empty()) s = u" ";
  if (g_slots[slot] == s) return;
  g_slots[slot] = std::move(s);
  if (slot == kSlotAsk) ++g_revision;
  Write(base, slot);
}

// The game's own icon of a button of the console's (its texts have them so).
std::u16string Icon(int role) {
  switch (pgr4::wheel::kRoleButton[role]) {
    case pgr4::wheel::kA: return u"~~{A}~~";
    case pgr4::wheel::kB: return u"~~{B}~~";
    case pgr4::wheel::kX: return u"~~{X}~~";
    case pgr4::wheel::kY: return u"~~{Y}~~";
    case pgr4::wheel::kStart: return u"~~{S}~~";
    case pgr4::wheel::kBack: return u"~~{BK}~~";
    case pgr4::wheel::kLeftShoulder: return u"~~{LB}~~";
    case pgr4::wheel::kRightShoulder: return u"~~{RB}~~";
  }
  return u"~~{DP}~~";
}

// The lines, in order: a role each, the d-pad's four together.
using pgr4::wheel::kMenusList;
using pgr4::wheel::kRaceList;
// The last one, the menus' too, is asked with them. BACK opens the options once all is asked.
constexpr int kDrivingLines[] = {pgr4::wheel::kGearUp, pgr4::wheel::kGearDown, pgr4::wheel::kHandbrake,
                                 pgr4::wheel::kHorn,   pgr4::wheel::kCamera,   pgr4::wheel::kLookBack,
                                 pgr4::wheel::kGauge,  pgr4::wheel::kPadUp};
static_assert(std::size(kMenusList) <= kLines && std::size(kDrivingLines) <= kLines && std::size(kRaceList) <= kLines &&
              kOptions - kOptionGain <= kLines);
int LineOf(std::span<const int> lines, int role) {
  if (pgr4::wheel::IsPad(role)) role = pgr4::wheel::kPadUp;
  return int(std::find(lines.begin(), lines.end(), role) - lines.begin());
}
std::u16string RoleName(int role) {  // in the race
  if (pgr4::wheel::IsExtra(role)) return Say(role == pgr4::wheel::kClutch ? text::kClutch : text::kHLever);
  if (role <= pgr4::wheel::kGauge) return Say(text::Text(text::kSteering + role));
  if (role == pgr4::wheel::kOptionsKey) return Say(text::kOptions);
  return role == pgr4::wheel::kCarNames ? Say(text::kCarNames) : pgr4::wheel::IsPad(role) ? Say(text::kDPad) : Icon(role);
}
static_assert(text::kSteering + int(pgr4::wheel::kGauge) == text::kGauge);
std::u16string GearName(int role) {  // of a lever's
  return role == pgr4::wheel::kGearReverse ? std::u16string(u"R") : std::u16string(1, char16_t(u'1' + role - pgr4::wheel::kGear1));
}
std::u16string PadName(int role) {  // one way of the d-pad
  return Say(text::Text(text::kDPadUp + role - int(pgr4::wheel::kPadUp)));
}
std::u16string MenuName(int role) {  // in the menus
  std::u16string out = Icon(role);
  if (role == pgr4::wheel::kMenuA) out += u"  " + Say(text::kConfirm);
  if (role == pgr4::wheel::kMenuB) out += u"  " + Say(text::kBack);
  if (role == pgr4::wheel::kPadUp) out += u"  " + Say(text::kDPad);
  return out;
}

// A wheel's own word for a control where its driver has one (src/wheel_input.cpp, kNames), else its number,
// counted from 1 as Windows' own controllers' page does. "Horn", a Driving Force GT's horn button, by its number (Tazz,
// 30/12/2026, of its line in the list: « c'est quoi ce klaxon ! »): the game has no horn, and one of its commands is called so.
std::u16string Called(const Source& s, const std::wstring& name) {
  static constexpr struct {
    const wchar_t* name;
    text::Text what;
  } kNames[] = {{L"Cross", text::kCross},
                {L"Circle", text::kCircle},
                {L"Square", text::kSquare},
                {L"Triangle", text::kTriangle},
                {L"Right Paddle (R1)", text::kRightPaddle},
                {L"Left Paddle (L1)", text::kLeftPaddle},
                {L"Shifter Backwards", text::kLeverBack},
                {L"Shifter Forwards", text::kLeverForward}};
  if (!s.kind) return u"-";
  const std::string digits = std::to_string(s.number + 1);
  const std::u16string number(digits.begin(), digits.end());
  if (s.kind == Source::kAxis) return Say(text::kAxis, number);
  if (s.kind == Source::kHat) return Say(text::kHat);
  for (const auto& one : kNames)
    if (name == one.name) return Say(one.what);
  if (name == L"Start") return u"START";
  if (name == L"Select") return u"SELECT";
  if (name == L"PS Button") return u"PS";
  return Say(text::kButton, number);
}
std::u16string LineValue(const Setup& questions, int role) {
  if (!pgr4::wheel::IsPad(role)) return Called(questions.Has(role), questions.NamedAs(questions.Has(role)));
  for (int r = pgr4::wheel::kPadUp; r <= pgr4::wheel::kPadRight; ++r)
    if (!questions.Has(r).kind) return u"-";
  return Say(text::kFourWays);
}

// Everything, from what the questions say: which of the script's windows, counted from 1.
enum Window {
  kWindowMenus = 1,
  kWindowSteering,
  kWindowAccelerator,
  kWindowBrake,
  kWindowKeys,
  kWindowTry,
  kWindowMenu,
  kWindowOptions,
  kWindowMenusList,
  kWindowRaceList,
  kWindowWelcome,
  kWindowWait,
  kWindowWho,
  kWindowSure
};

// What pgr4.toml is to have: written whole at each of them, so not while a value's key is held and it goes by.
std::map<std::string, std::string> g_unwritten;
void WriteOptions() {
  for (const auto& [name, text] : std::exchange(g_unwritten, {})) {
    Pgr4SaveMenuSetting(name.c_str(), text);
    REXLOG_INFO("PGR4 wheel {}: {} = {}, written to pgr4.toml", Pgr4WheelSetup() ? "setup" : "options", name, text);
  }
}

// An option as it changes: the game has it from here on, and its file. The gears wait there for the player's profile
// (src/pgr4_wheel.cpp, Pgr4GiveWheelGears), which only a choice of gears is to change; over a race the script gives them to
// that profile, and the file follows it (sub_825E2388 there).
void Keep(int option, int value) {
  const char* name = nullptr;
  std::string text;
  if (option >= kOptionGain && option != kOptionAbs) {
    const Pgr4WheelGain& gain = Pgr4WheelGains()[size_t(GainOf(option))];
    gain.set(value * kGainStep / 100.0);
    g_unwritten[gain.name] = fmt::format("{:.2f}", value * kGainStep / 100.0);
    return;
  }
  switch (option) {
    case kOptionGears:
      name = "pgr4_wheel_gears", text = std::to_string(value);
      g_gears = value;
      g_gears_new = true;
      if (!Pgr4WheelSetup()) {
        REXLOG_INFO("PGR4 wheel options: the gears {} for the player's profile", value ? "by hand" : "automatic");
        return;
      }
      g_unwritten["pgr4_wheel_gears_new"] = "true";
      break;
    case kOptionLever:
      name = "pgr4_wheel_h_lever", text = value ? "true" : "false";
      REXCVAR_SET(pgr4_wheel_h_lever, value == 1);
      break;
    case kOptionClutch:
      name = "pgr4_wheel_clutch", text = value ? "true" : "false";
      REXCVAR_SET(pgr4_wheel_clutch, value == 1);
      break;
    case kOptionHandbrake:
      name = "pgr4_wheel_handbrake_progressive", text = value ? "true" : "false";
      REXCVAR_SET(pgr4_wheel_handbrake_progressive, value == 1);
      break;
    case kOptionLinear:
      name = "pgr4_wheel_linear", text = value ? "true" : "false";
      REXCVAR_SET(pgr4_wheel_linear, value == 1);
      break;
    case kOptionTurn:
      name = "pgr4_wheel_rotation", text = std::to_string(kTurns[value]);
      REXCVAR_SET(pgr4_wheel_rotation, kTurns[value]);
      break;
    case kOptionCarTurn:
      name = "pgr4_wheel_car_rotation", text = std::to_string(kCarTurns[value]);
      REXCVAR_SET(pgr4_wheel_car_rotation, kCarTurns[value]);
      break;
    case kOptionBikeTurn:
      name = "pgr4_wheel_bike_rotation", text = std::to_string(kBikeTurns[value]);
      REXCVAR_SET(pgr4_wheel_bike_rotation, kBikeTurns[value]);
      break;
    case kOptionShown:
      name = "pgr4_wheel_shown_held", text = value ? "true" : "false";
      REXCVAR_SET(pgr4_wheel_shown_held, value == 1);
      break;
    case kOptionFeel:
      name = "pgr4_wheel_ffb_enhanced", text = value ? "true" : "false";
      REXCVAR_SET(pgr4_wheel_ffb_enhanced, value == 1);
      break;
    case kOptionForce:
      name = "pgr4_wheel_force", text = fmt::format("{:.2f}", value / 20.0);
      REXCVAR_SET(pgr4_wheel_force, value / 20.0);
      break;
    case kOptionFeelForce:
      name = "pgr4_wheel_force_enhanced", text = fmt::format("{:.2f}", value / 20.0);
      REXCVAR_SET(pgr4_wheel_force_enhanced, value / 20.0);
      break;
    case kOptionGauge:
      name = "pgr4_cockpit_gauge_size", text = fmt::format("{:.2f}", (50 + 5 * value) / 100.0);
      REXCVAR_SET(pgr4_cockpit_gauge_size, (50 + 5 * value) / 100.0);
      break;
    case kOptionAbs:
      name = "pgr4_wheel_feel_abs", text = value ? "true" : "false";
      REXCVAR_SET(pgr4_wheel_feel_abs, value == 1);
      break;
    case kOptionPlace:
      name = "pgr4_cockpit_gauge_right", text = value ? "true" : "false";
      REXCVAR_SET(pgr4_cockpit_gauge_right, value == 1);
      break;
    default: return;
  }
  g_unwritten[name] = text;
}
void Keep(const Options& options) {
  if (options.all.size() != kOptions) return;
  for (int i = 0; i < kOptions; ++i)
    if (const int now = options.all[size_t(i)].value; std::exchange(g_options[i], now) != now) Keep(i, now);
  if (!options.Holding()) WriteOptions();
}

std::u16string UsedName(int role) {  // what a button is for already
  return role >= pgr4::wheel::kMenuA && role <= pgr4::wheel::kMenuRight ? Icon(role) : RoleName(role);
}

// The window's last line: a key's icon and its words on the left, words and their icon on the right, where what closes or
// goes back is (Tazz, 01/01/2027, of the options' Close: « à droite »). Tazz (30/12/2026): « agrandis un peu les
// deux icônes de boutons en bas de ce menu, qu'elles soient un peu plus visibles »: pieces of their own (the script's
// ws_foot_key).
void Foot(uint8_t* base, std::u16string left_key, std::u16string left, std::u16string key, std::u16string words) {
  Set(base, kSlotFootLeftKey, std::move(left_key));
  Set(base, kSlotFootLeft, std::move(left));
  Set(base, kSlotFootKey, std::move(key));
  Set(base, kSlotFoot, std::move(words));
}

int FootKeys() { return (g_slots[kSlotFootLeftKey] > u" " ? 1 : 0) + (g_slots[kSlotFootKey] > u" " ? 2 : 0); }

// The options' heading, lines and keys. `key`: the race's key as it is called, nothing without; `back`: the wheel has a
// BACK, which closes them. How many lines.
int ComposeOptions(uint8_t* base, const Options& o, const std::u16string& key, bool back) {
  const Options::Extra extra = o.Asking();
  const bool lever = extra == Options::kHLever, clutch = extra == Options::kClutchPedal;
  Set(base, kSlotSide, o.asking && o.taken_by >= 0 ? Say(text::kTaken, UsedName(o.taken_by))
                       : lever && o.neutral        ? Say(text::kLeverNeutral)
                       : lever                     ? Say(text::kLeverGear, GearName(o.asked))
                       : clutch                    ? Say(text::kClutchPress)
                       : o.asking                  ? Say(text::kPress)
                       : !o.saved                  ? Say(text::kNotSaved)
                       : o.page                    ? Say(text::kEffects)
                                                   : Say(text::kOptions));
  int next = 0;
  g_lit = 0;
  const auto line = [&](int option, std::u16string name, std::u16string value) {
    const Options::Choice& c = o.all[size_t(option)];
    if (!o.There(option)) return;
    if (option == o.at) g_lit = 1u << next;
    if (extra != Options::kNoExtra && option == o.at) {
      value = u"...";
    } else if (c.kind == Options::kValue) {
      value = (c.Now() > 0 ? u"<  " : u"") + value + (c.Now() < c.count - 1 ? u"  >" : u"");
    }
    Set(base, kSlotName + next, std::move(name));
    Set(base, kSlotValue + next, std::move(value));
    ++next;
  };
  const auto value = [&](int option) { return o.all[size_t(option)].Now(); };
  const auto percent = [](int value) {
    const std::string text = std::to_string(value) + "%";
    return std::u16string(text.begin(), text.end());
  };
  const auto degrees = [](std::span<const int> turns, int value, text::Text none, int unsaid = 0) {
    const int turn = turns[size_t(value)] ? turns[size_t(value)] : unsaid;
    if (!turn) return Say(none);
    const std::string text = std::to_string(turn);
    return std::u16string(text.begin(), text.end()) + u"\u00B0";
  };
  const auto yes = [&](int option) { return Say(value(option) ? text::kYes : text::kNo); };
  line(kOptionMenuKeys, Say(text::kRebindMenus), Icon(pgr4::wheel::kMenuA));
  line(kOptionRaceKeys, Say(text::kRebindRace), Icon(pgr4::wheel::kMenuA));
  line(kOptionGears, Say(text::kTransmission), Say(value(kOptionGears) ? text::kManual : text::kAutomatic));
  line(kOptionLever, Say(text::kHLever), yes(kOptionLever));
  line(kOptionClutch, Say(text::kClutch), yes(kOptionClutch));
  line(kOptionHandbrake, Say(text::kHandbrakeWay), yes(kOptionHandbrake));
  line(kOptionFeel, Say(text::kForce), Say(value(kOptionFeel) ? text::kEnhanced : text::kOriginal));
  line(kOptionForce, Say(text::kStrength), percent(5 * value(kOptionForce)));
  line(kOptionFeelForce, Say(text::kStrength), percent(5 * value(kOptionFeelForce)));
  line(kOptionEffects, Say(text::kEffects), Icon(pgr4::wheel::kMenuA));
  line(kOptionLinear, Say(text::kSteeringWay), Say(value(kOptionLinear) ? text::kLinear : text::kGamesOwn));
  line(kOptionTurn, Say(text::kTurn), degrees(kTurns, value(kOptionTurn), text::kAsTheWheel));
  line(kOptionCarTurn, Say(text::kCarTurn), degrees(kCarTurns, value(kOptionCarTurn), text::kWholeWheel));
  // Not chosen, a bike's is the console's (Tazz, 31/12/2026: « Rester à 270° »), which is the whole of a wheel not said.
  line(kOptionBikeTurn, Say(text::kBikeTurn),
       degrees(kBikeTurns, value(kOptionBikeTurn), text::kWholeWheel,
               kTurns[value(kOptionTurn)] ? int(pgr4::wheel::Reach::kConsole) : 0));
  line(kOptionShown, Say(text::kShown), yes(kOptionShown));
  line(kOptionGauge, Say(text::kGaugeSize), percent(50 + 5 * value(kOptionGauge)));
  line(kOptionPlace, Say(text::kGaugePlace), Say(value(kOptionPlace) ? text::kRight : text::kMiddle));
  line(kOptionKey, Say(text::kOptionsKey), o.asking && extra == Options::kNoExtra ? u"..." : key.empty() ? Say(text::kNoKey) : key);
  for (int i = kOptionGain; i < kOptions; ++i) {
    if (i == kOptionAbs) line(i, Say(text::kAbs), yes(i));
    else line(i, Say(text::Text(text::kAligning + GainOf(i))), percent(kGainStep * value(i)));
  }
  // What closes them on the right; without a BACK, the key itself, by its name. On the effects' page what goes back is there,
  // and what closes them all on the left.
  const std::u16string back_key = back ? Icon(pgr4::wheel::kCarNames) : u"";
  const Options::Choice& picked = o.all[size_t(o.at)];
  const bool choose = !o.asking && (picked.kind != Options::kValue || picked.Asks());
  const auto closes = [&](bool left) {
    if (o.asking) return back ? Say(text::kCancel) : std::u16string();
    if (back || key.empty()) return Say(text::kClose);
    return left ? key + u"  " + Say(text::kClose) : Say(text::kClose) + u"  " + key;
  };
  if (o.page) {
    Foot(base, back_key, closes(true), Icon(pgr4::wheel::kMenuB), Say(text::kBack));
  } else {
    Foot(base,
         lever && !o.neutral ? Icon(pgr4::wheel::kPause)
         : choose || lever   ? Icon(pgr4::wheel::kMenuA)
                             : u"",
         lever                                                    ? Say(o.neutral ? text::kConfirm : text::kSkip)
         : choose && picked.kind == Options::kValue && picked.set ? Say(text::kRedo)
         : choose                                                 ? Say(text::kChoose)
                                                                  : u"",
         back_key, closes(false));
  }
  return g_option_lines = next;
}
static_assert(text::kAligning + GainOf(kOptions - 1) == text::kShift);

// Development: what is on the screen, at each change of its words.
void SayWindow(int shown, bool plugged) {
  if (!Pgr4P2Probe()) return;
  std::string said = fmt::format("window {}, plugged {}, lines lit {:04X}:", shown, plugged, g_lit);
  for (const std::u16string& s : g_slots) {
    said += " |";
    for (const char16_t c : s) said += c < 0x80 ? char(c) : '~';
  }
  if (said == g_said_text) return;
  g_said_text = said;
  REXLOG_INFO("PGR4 wheel setup probe: {}", said);
}

// The menu of lines and its two lists, as START, then A, open them; or a key of a list asked for in its line.
void ComposeLists(uint8_t* base, const Setup& questions, const Setup::View& v, int shown) {
  const bool menu = shown == kWindowMenu;
  // All that changed; the heading has room for two (work/volant/textes_reglage.py).
  std::u16string swapped = v.note == Setup::Note::kSwapped ? UsedName(v.note_role) : u"";
  if (!v.also.empty()) swapped += u", " + UsedName(v.also[0]) + (v.also.size() > 1 ? u", ..." : u"");
  const std::span<const int> list = v.race ? std::span<const int>(kRaceList) : std::span<const int>(kMenusList);
  Set(base, kSlotSide, v.note == Setup::Note::kNotSaved  ? Say(text::kNotSaved)
                       : v.note == Setup::Note::kTaken   ? Say(text::kTaken, UsedName(v.note_role))
                       : v.note == Setup::Note::kSwapped ? Say(text::kSwapped, swapped)
                       : v.again                         ? Say(text::kPress)
                       : menu                            ? Say(text::kMenu)
                                                         : Say(v.race ? text::kDriving : text::kMenuKeys));
  const std::span<const Setup::Line> of_menu = Setup::Menu();
  const int lines = menu ? int(of_menu.size()) : int(list.size());
  constexpr text::Text kMenuTexts[] = {text::kGoOn, text::kRebindMenus, text::kRebindRace, text::kPads, text::kSaveQuit};
  static_assert(std::size(kMenuTexts) == size_t(Setup::Line::kKeep) + 1);
  for (int i = 0; i < lines; ++i) {
    const bool asked = v.again && i == v.line;
    const int role = menu ? 0 : list[size_t(i)];
    Set(base, kSlotName + i, menu                                    ? Say(kMenuTexts[int(of_menu[size_t(i)])])
                             : asked && pgr4::wheel::IsPad(v.role)   ? Icon(role) + u"  " + PadName(v.role)
                             : v.race                                ? RoleName(role)
                                                                     : MenuName(role));
    Set(base, kSlotValue + i, !menu                                          ? asked ? u"..." : LineValue(questions, role)
                              : of_menu[size_t(i)] == Setup::Line::kPads ? Say(v.by_pad ? text::kYes : text::kNo)
                                                                         : u"");
  }
  g_lit = 1u << v.line;
  if (v.again)
    Foot(base, {}, {}, v.can_leave ? Icon(pgr4::wheel::kCarNames) : u"", v.can_leave ? Say(text::kCancel) : u"");
  else
    Foot(base, Icon(pgr4::wheel::kMenuA), Say(menu ? text::kChoose : text::kChange), Icon(menu ? pgr4::wheel::kPause : pgr4::wheel::kMenuB),
         Say(menu ? text::kClose : text::kBack));
}

// The window of the menus' keys, its list or its questions.
std::atomic<bool> g_menus_keys{false};

int Compose(uint8_t* base, Setup& questions) {
  const Setup::View v = questions.Look(LeverBackUp());
  // One asked for again has its list's window, but for the steering and the pedals: their own, which show how far they go.
  const bool in_list = v.step == Step::kList || (v.again && (v.step == Step::kMenus || v.step == Step::kButtons));
  const int shown = in_list                        ? v.race ? kWindowRaceList : kWindowMenusList
                    : v.step == Step::kMenus       ? kWindowMenus
                    : v.step == Step::kSteering    ? kWindowSteering
                    : v.step == Step::kAccelerator ? kWindowAccelerator
                    : v.step == Step::kBrake       ? kWindowBrake
                    : v.step == Step::kButtons     ? kWindowKeys
                    : v.step == Step::kTry         ? kWindowTry
                    : v.step == Step::kOptions     ? kWindowOptions
                    : v.step == Step::kWelcome     ? kWindowWelcome
                    : v.step == Step::kWait        ? kWindowWait
                    : v.step == Step::kWho         ? kWindowWho
                    : v.step == Step::kSure        ? kWindowSure
                                                   : kWindowMenu;
  const bool asking = shown < kWindowTry;
  g_menus_keys.store(shown == kWindowMenus || shown == kWindowMenusList, std::memory_order_relaxed);
  g_paused = shown != kWindowTry;
  Keep(v.options);
  Set(base, kSlotTitle, Say(text::kTitle));
  const bool options = v.plugged && shown == kWindowOptions;  // ComposeOptions', below
  const bool lists = v.plugged && (in_list || (v.lists && shown == kWindowMenu));  // ComposeLists'
  if (!options && !lists)
    Set(base, kSlotSide, v.menus_only        ? Say(text::kMenuKeys)
                       : shown == kWindowMenus ? u"1 / 2 - " + Say(text::kMenuKeys)
                       : v.again             ? Say(text::kDriving)
                       : asking              ? (v.by_pad ? u"" : u"2 / 2 - ") + Say(text::kDriving)  // the menus' not asked for
                       : shown == kWindowSure    ? Say(text::kMenu)
                       : shown >= kWindowWelcome ? u""
                       : !v.plugged          ? Say(text::kPlug)
                       : shown == kWindowTry ? Say(text::kDrive)
                       : v.note == Setup::Note::kNotSaved ? Say(text::kNotSaved)
                                                          : Say(text::kMenu));
  g_ask_role = -1;
  if (!v.plugged) {
    Set(base, kSlotAsk, Say(text::kPlug));
  } else if (lists) {
  } else if (shown >= kWindowWelcome) {
    Set(base, kSlotAsk, Say(shown == kWindowWait   ? text::kStill
                            : shown == kWindowWho  ? text::kWho
                            : shown == kWindowSure ? text::kPadsOff
                                                   : text::kWelcome));
  } else if (v.note == Setup::Note::kTaken) {
    Set(base, kSlotAsk, Say(text::kTaken, shown == kWindowMenus || v.note_role == pgr4::wheel::kCarNames
                                              ? Icon(v.note_role) : RoleName(v.note_role)));
  } else if (v.step == Step::kSteering) {
    Set(base, kSlotAsk, Say(v.centre || (v.left && v.right) ? text::kCentre
                            : v.left                        ? text::kTurnRight
                                                            : text::kTurnLeft));
  } else if (v.step == Step::kMenus && !pgr4::wheel::IsPad(v.role)) {
    // These two look alike at this size: their names as well, on the console's pad, or on a wheel with the
    // PlayStation's icons, as its driver says them (src/wheel_input.cpp, kNames: Start, Select).
    Set(base, kSlotAsk, Say(text::kPressKey, Icon(v.role) + (v.role == pgr4::wheel::kPause ? u" START"
                                                             : v.role != pgr4::wheel::kCarNames ? u""
                                                             : Pgr4PlayStationIcons()           ? u" SELECT"
                                                                                                : u" BACK")));
  } else if (v.step == Step::kMenus || v.step == Step::kButtons) {
    g_ask_role = v.role;
    const std::u16string name = v.step == Step::kButtons
                                    ? RoleName(v.role)
                                    : PadName(v.role);
    Set(base, kSlotAsk, g_ask_long.contains(v.role) ? Say(text::kPress) : Say(text::kPressFor, name));
  } else if (asking) {
    Set(base, kSlotAsk, Say(v.step == Step::kAccelerator ? text::kPressAccelerator : text::kPressBrake));
  }
  Set(base, kSlotHint, !v.plugged                ? u""
                       : shown == kWindowWait    ? std::u16string(1, char16_t(u'0' + v.seconds))
                       : shown == kWindowWho     ? Say(text::kWhoPad)
                       : shown == kWindowSure    ? Say(v.menus_known ? text::kPadsOffHow : text::kPadsOffKeys)
                       : shown == kWindowWelcome ? Say(text::kWelcomeHow, Icon(pgr4::wheel::kPause) + u" START")  // as where it is asked for
                                                 : u"");
  Set(base, kSlotHintLast, v.plugged && shown == kWindowWho ? Say(text::kWhoWheel) : u"");
  g_bars[0] = v.steering;
  g_bars[1] = v.pedals[0];
  g_bars[2] = v.pedals[1];
  for (int i = 0; i < kBars; ++i) Set(base, kSlotBar + i, Say(text::Text(text::kSteering + i)));
  g_lit = 0;
  const auto line = [&](int i, std::u16string name, std::u16string value) {
    Set(base, kSlotName + i, std::move(name));
    Set(base, kSlotValue + i, std::move(value));
  };
  if (lists) {
    ComposeLists(base, questions, v, shown);
  } else if (shown == kWindowMenu) {
    line(0, Icon(pgr4::wheel::kMenuA) + u"  " + Say(text::kSaveQuit), {});
    line(1, Icon(pgr4::wheel::kMenuY) + u"  " + Say(text::kRedo), {});
    line(2, Icon(pgr4::wheel::kMenuB) + u"  " + Say(text::kQuitOnly), {});
    line(3, Icon(pgr4::wheel::kPause) + u"  " + Say(text::kResume), {});
  } else if (shown == kWindowTry) {
    // Tazz (30/12/2026): « juste direction / accélérateur / frein, et en dessous l'info quand une touche est détectée ».
    // The last one pressed: what it does, its own name; lit while it is held.
    const bool any = v.detected >= 0;
    const Source of = any ? questions.Has(v.detected) : Source();
    const bool stick = any && pgr4::wheel::IsPad(v.detected) && of.kind == Source::kAxis;
    line(0, !any ? u"" : pgr4::wheel::IsPad(v.detected) ? PadName(v.detected) : RoleName(v.detected),
         !any                              ? u""
         : pgr4::wheel::IsGear(v.detected) ? GearName(v.detected)
         : stick                           ? Say(text::kStick)
                                           : Called(of, questions.NamedAs(of)));
    g_lit = v.held ? 1 : 0;
  } else if (shown == kWindowMenus || shown == kWindowKeys) {
    const bool menus = shown == kWindowMenus;
    const std::span<const int> lines = menus ? std::span<const int>(kMenusList) : std::span<const int>(kDrivingLines);
    const int current = LineOf(lines, v.role);
    for (int i = 0; i < int(lines.size()); ++i)
      line(i, menus ? MenuName(lines[i]) : RoleName(lines[i]),
           i < current ? LineValue(questions, lines[i]) : i == current ? u"..." : u"-");
    g_lit = 1u << current;
  }
  std::u16string foot, left, foot_key, left_key;
  if (!v.plugged && Pgr4WheelTrack() && Pgr4MenusByPad()) {  // what led there leads back (Setup::Led)
    left = Say(text::kEscape), foot_key = Icon(pgr4::wheel::kMenuB), foot = Say(text::kBack);
  } else if (!v.plugged) {
    foot = Say(text::kEscape);
  } else if (v.again || v.menus_only) {
    if (v.can_leave) foot_key = Icon(pgr4::wheel::kCarNames), foot = Say(text::kCancel);
    if (v.can_pass) left_key = Icon(pgr4::wheel::kPause), left = Say(text::kSkip);
  } else if (asking) {
    if (v.can_pass) foot = Icon(pgr4::wheel::kPause) + u" " + Say(text::kSkip);
    if (v.can_leave) foot += (foot.empty() ? u"" : u"      ") + Icon(pgr4::wheel::kCarNames) + u" " + Say(text::kLeave);
  } else if (shown == kWindowWelcome) {
    left_key = Icon(pgr4::wheel::kMenuA), left = Say(text::kGoOn);
  } else if (shown == kWindowSure) {
    left_key = Icon(pgr4::wheel::kMenuA), left = Say(text::kConfirm);
    foot_key = Icon(pgr4::wheel::kMenuB), foot = Say(text::kCancel);
  } else if (shown == kWindowTry) {
    foot_key = Icon(pgr4::wheel::kPause), foot = Say(text::kMenu);
    if (v.pads_too || questions.Has(pgr4::wheel::kCarNames).kind) left_key = Icon(pgr4::wheel::kCarNames), left = Say(text::kOptions);
  }
  if (options) {
    const Source key = questions.Has(pgr4::wheel::kOptionsKey);
    ComposeOptions(base, v.options, key.kind ? Called(key, questions.NamedAs(key)) : u"",
                   v.pads_too || questions.Has(pgr4::wheel::kCarNames).kind != Source::kNone);
  } else if (!lists) {
    Foot(base, std::move(left_key), std::move(left), std::move(foot_key), std::move(foot));
  }
  SayWindow(shown, v.plugged);
  return shown;
}

// ---------------------------------------------------------------------------------------------------
// The options over a race of the game's.
//
// Asked for by the key as it goes down in the race or its countdown; the script opens them as soon as START would open the
// pause menu (after GO), and says when the race is over them no more: its end, the pause menu by another controller or by
// the wheel unplugged, an online race that has to be left. Closed by BACK or the key, on the wheel that opened them.
enum class Over { kShut, kDue, kOpen, kClosing };
struct Race {
  Over state = Over::kShut;
  WheelPtr wheel;
  uint32_t model = 0;
  int place = -1, player = -1;
  Options options;
  pgr4::wheel::Pick pick;
  Teach teach;
  std::unique_ptr<Setup> keys;  // one of its lists of keys is open
  std::u16string key;  // as it is called
  bool back = false;
} g_race;
std::atomic<Over> g_over{Over::kShut};  // its state, to look at without g_mutex
std::atomic<uint32_t> g_closed_times{0};

void SayRace(const std::string& line) { REXLOG_INFO("PGR4 wheel options: {}", line); }
void SayPick(bool warning, const std::string& line) {
  if (warning) {
    REXLOG_WARN("{}", line);
  } else {
    REXLOG_INFO("{}", line);
  }
}
void Goes(Over state) {
  g_race.state = state;
  g_over.store(state, std::memory_order_release);
  if (state != Over::kShut) return;
  WriteOptions();  // closed with a value's key held
  g_menus_keys.store(false, std::memory_order_relaxed);
  Pgr4MenusListen(false);
  g_race.keys.reset();
  g_race.wheel = nullptr;
  g_race.pick = {};
  g_race.teach = {};
}
// The key and BACK of the race's wheel.
void NameRaceKeys(const Wheels& wheels) {
  const Setting set = wheels.Of(*g_race.wheel);
  const Source& key = set.roles[pgr4::wheel::kOptionsKey];
  const Control* const c = pgr4::wheel::ControlOf(wheels.Opened(), g_race.model, key, nullptr);
  g_race.key = key.kind ? Called(key, c ? c->name : std::wstring()) : u"";
  g_race.back = set.roles[pgr4::wheel::kCarNames].kind != Source::kNone ||
                (Pgr4MenusByPad() && set.menus == Setting::kByPad);
}
// One of its lists of keys: open from here on, until its B. What is held as it opens says nothing.
void OpenKeys(Wheels& wheels, bool race) {
  SayRace(race ? "the list of the race's keys" : "the list of the menus' keys");
  pgr4::wheel::g_asks_who = Pgr4MenusByPad();
  pgr4::wheel::g_stick_pad = REXCVAR_GET(pgr4_wheel_stick_pad);
  g_race.keys = std::make_unique<Setup>(SayPick, Pgr4WheelsFile(), &wheels);
  g_race.keys->InFront(true);
  g_race.keys->Shown(true);
  g_race.keys->Read(LeverBackUp());
  const Pgr4SetupPads::Said said = Pgr4MenusSaid();
  g_race.keys->Led(said.down, false, said.models);
  g_race.keys->Edit(g_race.wheel, race);
  Pgr4MenusListen(true);
}
void CloseKeys(const Wheels& wheels) {
  g_menus_keys.store(false, std::memory_order_relaxed);
  Pgr4MenusListen(false);
  g_race.keys.reset();
  NameRaceKeys(wheels);
  SayRace("the list closed");
}
// The button let go is the key's from now on, if nothing has it.
void RaceKeyIs(Wheels& wheels, const pgr4::wheel::Wheel& device, const Control& c) {
  Options& o = g_race.options;
  const Source s = {Source::kButton, device.Model() == g_race.model ? 0 : device.Model(), c.Number(), c.page, c.usage, 0, 0};
  const std::string said = fmt::format("{}button {} ({:X}:{:X})", s.device ? device.name + ", " : "", s.number, s.page, s.usage);
  o.taken_by = pgr4::wheel::UsedBy(wheels.Of(*g_race.wheel), s, c, LeverBackUp());
  if (o.taken_by >= 0) return SayRace(fmt::format("their key: {} is for role {} already", said, o.taken_by));
  Setting set = wheels.Kept(*g_race.wheel);
  set.roles[pgr4::wheel::kOptionsKey] = s;
  wheels.Use(g_race.model, set);
  o.asking = false;
  std::string problem;
  o.saved = pgr4::wheel::KeepRoles(Pgr4WheelsFile(), g_race.model, {{int(pgr4::wheel::kOptionsKey), s}}, &problem);
  NameRaceKeys(wheels);
  SayRace(fmt::format("their key = {}, {}", said, o.saved ? "kept" : "not kept: " + problem));
}
// The lever's gears or the clutch, as asked for now; all known, they are the wheel's.
void RaceTaught(Wheels& wheels, bool known) {
  Options& o = g_race.options;
  o.Teaches(g_race.teach, known);
  if (!known || !o.all[size_t(o.at)].set) return;
  Setting set = wheels.Kept(*g_race.wheel);
  for (const auto& [role, s] : g_race.teach.Found()) set.roles[size_t(role)] = s;
  wheels.Use(g_race.model, set);
  std::string problem;
  o.saved = pgr4::wheel::KeepRoles(Pgr4WheelsFile(), g_race.model, g_race.teach.Found(), &problem);
  SayRace(fmt::format("these are {}", o.saved ? "kept" : "not kept: " + problem));
}
}  // namespace

bool Pgr4WheelOptionsOpen() { return g_over.load(std::memory_order_acquire) >= Over::kOpen; }
bool Pgr4WheelMenusKeysShown() { return g_menus_keys.load(std::memory_order_relaxed); }
uint32_t Pgr4WheelOptionsClosed() { return g_closed_times.load(std::memory_order_acquire); }

bool Pgr4WheelOptionsTake(Wheels& wheels, const WheelPtr& wheel, uint32_t pressed, uint32_t down, bool racing, bool active) {
  const Over over = g_over.load(std::memory_order_acquire);
  if (over == Over::kDue) return false;
  if (over == Over::kShut && !(racing && pressed & pgr4::wheel::kOpenOptions && REXCVAR_GET(pgr4_wheel_race_options)))
    return false;
  std::lock_guard lock(g_mutex);
  if (g_race.state == Over::kShut) {
    if (over != Over::kShut) return true;  // closed since
    g_race.wheel = wheel;
    g_race.model = wheel->Model();
    Goes(Over::kDue);
    SayRace(fmt::format("asked for by \"{}\"", wheel->name));
    return false;
  }
  if (g_race.state == Over::kDue) return false;  // asked for since, by another one
  if (g_race.state == Over::kOpen && wheel == g_race.wheel && g_race.keys) {  // its own keys are read by Setup::Report
    g_race.keys->InFront(active);
    const Pgr4SetupPads::Said said = Pgr4MenusSaid();
    g_race.keys->Led(said.down, said.any, said.models);
    if (g_race.keys->Left()) CloseKeys(wheels);
    return true;
  }
  if (g_race.state != Over::kOpen || wheel != g_race.wheel || !active) return true;
  Options& o = g_race.options;
  if (o.Asking() != Options::kNoExtra) {
    bool known = false;
    for (const WheelPtr& d : wheels.Opened()) {
      std::lock_guard one(d->mutex);
      if (known = g_race.teach.Follow(*d, SayPick); known) break;
    }
    RaceTaught(wheels, known);
  } else if (o.asking) {
    for (const WheelPtr& d : wheels.Opened()) {
      std::optional<Control> let_go;
      {
        std::lock_guard one(d->mutex);
        if (const Control* const c = g_race.pick.Follow(*d, SayPick)) let_go = *c;
      }
      if (!let_go) continue;
      RaceKeyIs(wheels, *d, *let_go);
      break;
    }
  }
  const auto now = Clock::now();
  const Options::Did did = o.Keys(pressed, down, now);
  o.Hold(down, now);
  if (did == Options::Did::kAsks && o.Asking() == Options::kNoExtra) {
    SayRace("a button for their key");
    g_race.pick.Begin(wheels.Opened(), g_race.model, wheels.Of(*wheel));
  } else if (did == Options::Did::kAsks) {
    const bool lever = o.Asking() == Options::kHLever;
    SayRace(lever ? "the gears of a lever" : "a clutch");
    g_race.teach.Begin(lever ? Teach::kLever : Teach::kPedal, wheels.Opened(), g_race.model, wheels.Of(*wheel), o.gears, LeverBackUp());
    RaceTaught(wheels, false);
  } else if (did == Options::Did::kOpens) {
    OpenKeys(wheels, o.at == kOptionRaceKeys);
  } else if (did == Options::Did::kPasses) {
    RaceTaught(wheels, g_race.teach.Pass());
  } else if (did == Options::Did::kAccepts) {
    g_race.teach.Accept();
    RaceTaught(wheels, false);
  } else if (did == Options::Did::kClosed) {
    SayRace(pressed & pgr4::wheel::kBack ? "closed by BACK" : "closed by their key");
    Goes(Over::kClosing);
  }
  return true;
}

namespace {
// (the script, each frame of a race once they are asked for) `where` it is: 1 where START would pause it, 2 not yet, 0 and
// 3 no more. The window over it: 0 none, -1 to be opened (what the race has of them is asked first).
double RaceWindow(uint8_t* base, int where) {
  if (where == 0 || where == 3) {
    SayRace(fmt::format("{}, {}", g_race.state == Over::kDue ? "no longer asked for" : "closed",
                        where ? "something else is over the race" : "not in the race any more"));
    if (Pgr4WheelOptionsOpen()) g_closed_times.fetch_add(1, std::memory_order_release);
    Goes(Over::kShut);
    return 0.0;
  }
  if (g_race.state == Over::kClosing) {
    Keep(g_race.options);
    g_closed_times.fetch_add(1, std::memory_order_release);
    Goes(Over::kShut);
    return 0.0;
  }
  if (g_race.state == Over::kDue) return where == 1 ? -1.0 : 0.0;
  if (g_race.keys && !g_race.keys->Left()) return Compose(base, *g_race.keys);
  if (const Wheels* const wheels = Pgr4Wheels()) g_race.options.Know(wheels->ExtrasOf(*g_race.wheel));
  Keep(g_race.options);
  Set(base, kSlotTitle, Say(text::kTitle));
  ComposeOptions(base, g_race.options, g_race.key, g_race.back);
  SayWindow(kWindowOptions, true);
  return kWindowOptions;
}
// (the script) The race can be paused: `here` + 1 its gears can be changed, + 2 it has one view (the cockpit's gauge has a
// size and a place of its own then). How many lines, 0 not opened. `player`: at the wheel's place.
double OpenRace(uint8_t* base, int here, int place, int player) {
  const Wheels* const wheels = Pgr4Wheels();
  if (g_race.state != Over::kDue || !wheels) return 0.0;
  g_race.place = place, g_race.player = player;
  const bool gears = here & 1 && player >= 0;
  g_race.options.all = OptionsNow(gears ? base[0x82BFE2B0 + uint32_t(player) * 0x22AA0 + 0x2054E] != 0 : g_gears, true);
  g_race.options.all[kOptionGears].there = gears;
  g_race.options.all[kOptionGauge].there = g_race.options.all[kOptionPlace].there = (here & 2) != 0;
  g_gears = g_options[kOptionGears];
  g_gears_new = false;
  g_race.options.Know(wheels->ExtrasOf(*g_race.wheel));
  g_race.options.Open();
  NameRaceKeys(*wheels);
  Goes(Over::kOpen);
  Set(base, kSlotTitle, Say(text::kTitle));
  const int lines = ComposeOptions(base, g_race.options, g_race.key, g_race.back);
  SayRace(fmt::format("open over the race: place {}, player {}, {} lines{}{}", place + 1, player + 1, lines, gears ? "" : ", the gears not to be changed",
                      here & 2 ? "" : ", two views"));
  return lines;
}
double RaceCall(uint8_t* base, int what, double a, int language) {
  if (g_over.load(std::memory_order_acquire) == Over::kShut) return what == 7 ? -1.0 : 0.0;
  int place = -1, player = -1;
  if (what == 9) {  // before g_mutex: the controllers' own lock comes first
    WheelPtr wheel;
    {
      std::lock_guard lock(g_mutex);
      wheel = g_race.wheel;
    }
    for (int p = 0; wheel && p < 4 && place < 0; ++p)
      if (Pgr4WheelAt(uint32_t(p)).wheel == wheel) place = p, player = Pgr4PlayerAt(base, uint32_t(p));
  }
  std::lock_guard lock(g_mutex);
  g_language = std::clamp(language, 0, text::kLanguages - 1);  // before the game asks for the first text
  switch (what) {
    case 0: return RaceWindow(base, int(a));
    case 1: return a >= 0.0 && a < kBars ? g_bars[int(a)] : 0.0;
    case 2: return a >= 0.0 && a < kLines && (g_lit >> int(a) & 1) ? 1.0 : 0.0;
    case 3: return g_revision;
    case 5:  // as on its track
      if (!g_race.keys || g_ask_role < 0 || !g_ask_long.insert(g_ask_role).second) return 0.0;
      Compose(base, *g_race.keys);
      return 1.0;
    case 7: return std::exchange(g_gears_new, false) ? g_gears : -1.0;
    case 8: return 1.0;  // something is to be asked each frame
    case 9: return OpenRace(base, int(a), place, player);
    case 10: return g_race.player;
    case 11: return FootKeys();
    case 12: return g_option_lines;
  }
  return 0.0;
}
}  // namespace

// The race's screen gone, or the wheel: closed whatever the script does then. Development: while they are open the race is
// paused as START would (sub_824C1030's bytes: +0x3E 0, and +0x3D 1 but in an online race, whose +0x3F is 0) and the game has
// nothing of the wheel; once closed it goes on, unless the pause menu came instead.
void Pgr4WheelOptionsFrame(const uint8_t* base) {
  static bool was_open = false;
  static uint32_t frames = 0, running = 0, stopped = 0, given = 0, stored = 0, after = 0;
  static Clock::time_point at{};
  const bool open = Pgr4WheelOptionsOpen();
  if (g_over.load(std::memory_order_acquire) == Over::kShut && !was_open && !after) return;
  const bool screen = Pgr4DrivingScreen();
  int place = -1;
  WheelPtr wheel;
  {
    std::lock_guard lock(g_mutex);
    place = g_race.place, wheel = g_race.wheel;
    if (g_race.state != Over::kShut && (!screen || wheel->gone)) {
      SayRace(screen ? "the wheel is not there any more" : "the race's screen is not there any more");
      if (open) g_closed_times.fetch_add(1, std::memory_order_release);
      Goes(Over::kShut);
    }
  }
  if (!Pgr4P2Probe()) return;
  const uint8_t paused = base[0x82A23615], goes_on = base[0x82A23616], can_stop = base[0x82A23617];
  const auto now = Clock::now();
  if (open && !was_open) frames = running = stopped = given = stored = 0, at = now;
  if (open) {
    after = 0;
    ++frames;
    running += goes_on != 0;
    stopped += (paused != 0) != (can_stop != 0);
    if (wheel) {
      std::lock_guard lock(wheel->mutex);
      given += !(wheel->last == Pad{});
    }
    stored += place >= 0 && !Pgr4PlaceHas(base, uint32_t(place), 0, 0, 0);
  }
  if (frames && (!open || now - at >= std::chrono::seconds(1))) {
    at = now;
    std::string faults;
    if (running > 2) faults += fmt::format(" not paused in {} frames;", running);
    if (stopped > 2) faults += fmt::format(" its time {} in {} frames, not as START would;", paused ? "stopped" : "going on", stopped);
    if (given > 1) faults += fmt::format(" something given in {} frames;", given);
    if (stored > 2) faults += fmt::format(" the game has something of it in {} frames;", stored);
    REXLOG_INFO("PGR4 wheel options probe: open {} frames, paused {}, goes on {}, can stop {}:{}", frames, paused, goes_on,
                can_stop, faults.empty() ? " OK" : " FAULT:" + faults);
    frames = running = stopped = given = stored = 0;
  }
  if (was_open && !open) after = 1;
  was_open = open;
  if (!after || open || ++after < 30) return;
  after = 0;
  REXLOG_INFO("PGR4 wheel options probe: closed since 30 frames, {}: paused {}, goes on {}: {}",
              screen ? "the race's screen" : "another screen", paused, goes_on, screen && !goes_on ? "FAULT: still paused" : "OK");
}

// ---------------------------------------------------------------------------------------------------
// The track from the game's options.
namespace {
int FirstPlayer(const uint8_t* base) {
  const uint32_t at = rex::memory::load_and_swap<uint32_t>(base + 0x82C88E50);
  return at < 4 ? int(at) : -1;
}
void SayTrack(const std::string& line) { REXLOG_INFO("PGR4 wheel track: {}", line); }

bool OpenTrack(const uint8_t* base) {
  Wheels* const wheels = Pgr4Wheels();
  if (!wheels || Pgr4WheelTrack()) return false;
  const WheelPtr at = Pgr4WheelAt(0).wheel;
  const int player = FirstPlayer(base);
  const auto questions = std::make_shared<Setup>(SayPick, Pgr4WheelsFile(), wheels);
  {
    std::lock_guard lock(g_mutex);
    g_gears = player >= 0 && base[0x82BFE2B0 + uint32_t(player) * 0x22AA0 + 0x2054E] != 0;  // the profile's own
    g_gears_new = g_shown = g_closed = false;
    g_paused = true;
    g_ask_role = -1;
    Prepare(*questions, g_gears);
  }
  wheels->SeeAll(true);
  questions->Begins(at ? at->Model() : 0);
  {
    std::lock_guard lock(g_track_mutex);
    g_track = {questions, {}};
  }
  g_track_kept = false;
  g_on_track.store(true, std::memory_order_release);
  SayTrack(fmt::format("opened from the options: player {}, gears {}, place 1 {}", player + 1, g_gears ? "by hand" : "automatic",
                       at ? "\"" + at->name + "\"" : std::string("without a wheel")));
  return true;
}
// Whatever was not kept is as if it had not been: the wheels' settings are their file's again. The keys held then are nothing for
// the menus until let go (src/pgr4_wheel.cpp).
void CloseTrack(std::string_view why) {
  if (!g_on_track.exchange(false)) return;
  g_menus_keys.store(false, std::memory_order_relaxed);
  std::shared_ptr<Setup> questions;
  {
    std::lock_guard lock(g_track_mutex);
    questions = std::move(g_track.questions);
    g_track = {};
  }
  const bool kept = questions && questions->Keeps();
  questions.reset();
  {
    std::lock_guard lock(g_mutex);
    WriteOptions();
  }
  if (Wheels* const wheels = Pgr4Wheels()) wheels->SeeAll(false);
  g_track_kept = kept;
  g_closed_times.fetch_add(1, std::memory_order_release);
  SayTrack(fmt::format("closed by {}, {}", why, kept ? "the wheel's setting kept" : "the wheel's setting as it was"));
}
}  // namespace

bool Pgr4WheelLine(const uint8_t* base) {
  const bool line = REXCVAR_GET(pgr4_wheel_menu_track) && g_track_lua && !Pgr4WheelSetup() && Pgr4MenusWheelFirst();
  if (g_line.exchange(line) != line) SayTrack(line ? "the options have the wheel's line" : "the options have the controllers' line");
  return line;
}

// The page adds its lines as it opens (Options\MainMenu.lua, Init): the same one at the same place, with our words.
std::string Pgr4WheelLineLua() {
  return fmt::format(R"lua(
local pgr4_init = Init
function Init(...)
  local add, help = UIButtons.AddItem, UIButtons.AddItemHelp
  UIButtons.AddItem = function(menu, item, text, ...)
    if text == UIText.IDS_CONTROLLERS then text = {} end
    return add(menu, item, text, ...)
  end
  UIButtons.AddItemHelp = function(menu, text, ...)
    if text == UIText.IDS_CONTROLLERS_HELP then text = {} end
    return help(menu, text, ...)
  end
  pgr4_init(...)
  UIButtons.AddItem, UIButtons.AddItemHelp = add, help
end
)lua", kTextFirst + int(kSlotLine), kTextFirst + int(kSlotLineHelp));
}

// As the game's own test track starts (Playtime\TestTrackHome.lua: its A, then its End), with the race of the launcher's
// (Pgr4WheelSetupScript). The vehicle of the menus' background, which the loading shows, is the race's until it is left: kept
// aside for then (ws_quit, below), as the player's profile has it from there (GUIBank.lua, StoreCarSelection).
bool Pgr4WheelTrackScript(const uint8_t* base, std::string* script) {
  if (!g_line || !OpenTrack(base)) return false;
  const int route = REXCVAR_GET(pgr4_wheel_setup_route), car = REXCVAR_GET(pgr4_wheel_setup_car);
  *script = Pgr4TestCars(base, car) + fmt::format(R"lua(
local gone = false
function Init()
  SetupScreenTimers()
  pgr4_ws_enter()
end
function StartLoop(a) return true end
function MessageUpdate(m, a, b, c, d) end
function FrameUpdate(t)
  if gone then return end
  gone = true
  UIScreen.StoreScreen(UIEnums.ScreenStorage.FE_RETURN, "Intro\\MainMenu.lua")
  UIScreen.StoreScreen(UIEnums.ScreenStorage.FE_QUIT, "Intro\\MainMenu.lua")
  ResetCallbacks()
  SetupScreenFade(UIEnums.colour.safe_white, true)
  UIScreen.SetNextScreen("Loading\\RaceLoad.lua")
end
function Render() end
function End()
  GothamSystem.StartGameMode(UIEnums.GameMode.DEBUG)
  GameDescription = {{ CityID = 3000, RouteID = {}, ReverseTrack = 0, LightingID = 0, NumLaps = -1,
    RaceModeID = UIEnums.RaceMode.STREET_RACE, NumViewports = 1, CacheCopy = 0, NumCars = 1,
    CarID = {{}}, ManufacturerID = {{}}, ColourID = {{}}, Controller = {{}}, AI = {{}} }}
  for i = 0, 7 do
    GameDescription.CarID[i] = PGR4_TEST_CARS[i + 1][1]
    GameDescription.ManufacturerID[i] = PGR4_TEST_CARS[i + 1][2]
    GameDescription.ColourID[i] = 0
    GameDescription.Controller[i] = i == 0 and 0 or -1
    GameDescription.AI[i] = i
  end
  UIGlobals.UICarOveride, UIGlobals.UICarColourOveride = GameDescription.CarID[0], 0
  GothamSystem.CreateEvent(GameDescription)
  UIGlobals.DoStartEvent = true
end
function EndLoop(a) return true end
)lua", route);
  SayTrack(fmt::format("to the test track (route {}), vehicle {}", route, car));
  return true;
}

void Pgr4WheelTrackScreen(std::string_view name) {
  if (!Pgr4WheelTrack()) return;
  std::string lower(name);
  for (char& c : lower) c = char(std::tolower(static_cast<unsigned char>(c)));
  constexpr std::string_view kScreens = "screens\\";
  std::string_view rest = lower;
  if (!rest.starts_with(kScreens)) return;  // not a screen: what all of them use
  rest.remove_prefix(kScreens.size());
  if (!rest.contains('\\') || rest.starts_with("artdata\\")) return;
  for (const std::string_view own : {"loading\\raceload.lua", "ingame\\waitingforothers.lua", "ingame\\rollingstart.lua",
                                     "ingame\\321go.lua", "ingame\\hud.lua"})
    if (rest == own) return;
  CloseTrack(name);
}

void Pgr4WheelTrackFrame() {
  if (!Pgr4WheelTrack()) return;
  const std::shared_ptr<Setup> questions = Asked();
  if (!questions) return;
  Wheels* const wheels = Pgr4Wheels();
  if (!wheels) {  // pgr4_wheel turned off meanwhile
    if (!questions->Left()) questions->Leave();
    return;
  }
  wheels->Ask();
  const bool active = Pgr4WheelsInFront();
  questions->InFront(active);
  pgr4::wheel::g_axes_apart = REXCVAR_GET(pgr4_wheel_axes_apart);
  pgr4::wheel::g_stick_pad = REXCVAR_GET(pgr4_wheel_stick_pad);
  pgr4::wheel::g_track_pads = REXCVAR_GET(pgr4_wheel_track_pads) && Pgr4MenusByPad();
  bool pad_icons = false, key_icons = false;
  if (Pgr4MenusByPad()) {
    const Pgr4SetupPads::Said said = Pgr4MenusSaid();
    questions->Led(said.down, said.any, said.models);
    pad_icons = said.pads && questions->LedByPad();
    key_icons = said.keys && questions->LedByPad();
  }
  Pgr4MenusPadIcons(pad_icons);
  Pgr4MenusKeyIcons(key_icons);
  Pad now = questions->Read(LeverBackUp());
  if (!active) now = {};  // without the window in front: nothing touched
  now.buttons &= uint16_t(~(pgr4::wheel::kStart | pgr4::wheel::kBack));
  std::lock_guard lock(g_track_mutex);
  g_track.pad = now;
}

Pad Pgr4WheelTrackPad(const pgr4::wheel::Wheel* wheel) {
  const std::shared_ptr<Setup> questions = Asked();
  if (!wheel || !questions || questions->Driven().get() != wheel) return {};
  std::lock_guard lock(g_track_mutex);
  return g_track.pad;
}
uint32_t Pgr4WheelTrackModel() {
  const std::shared_ptr<Setup> questions = Asked();
  return questions ? questions->MainModel() : 0;
}

bool Pgr4WheelTrackKey(uint32_t key, bool repeated, bool alt) {
  if (!Pgr4WheelTrack() || repeated || alt || key != VK_ESCAPE) return false;
  const std::shared_ptr<Setup> questions = Asked();
  if (!questions) return false;
  questions->Leave();
  return true;
}

bool Pgr4WheelSetupHasText(uint32_t id) { return id >= kTextFirst && id < kTextFirst + kSlots; }

uint32_t Pgr4WheelSetupText(uint8_t* base, uint32_t id, int language) {
  std::lock_guard lock(g_mutex);
  g_language = std::clamp(language, 0, text::kLanguages - 1);
  if (!g_guest) {
    g_guest = rex::system::kernel_memory()->SystemHeapAlloc(uint32_t(kSlots * kSlotChars * 2));
    if (!g_guest) return 0;
    for (int i = 0; i < kSlots; ++i) {
      if (g_slots[i].empty()) g_slots[i] = u" ";
      Write(base, i);
    }
  }
  if (id == kTextFirst + kSlotLine) Set(base, kSlotLine, Say(text::kOptionsLine));
  if (id == kTextFirst + kSlotLineHelp) Set(base, kSlotLineHelp, Say(text::kOptionsHelp));
  return g_guest + uint32_t((id - kTextFirst) * kSlotChars * 2);
}

double Pgr4WheelSetupCall(uint8_t* base, double what, double a, int language) {
  if (std::isnan(what)) return 0.0;
  const bool track = Pgr4WheelTrack();
  if (int(what) == 13) return track ? 1.0 : 0.0;  // from the game's options, now
  if (!Pgr4WheelSetup() && !track) return RaceCall(base, int(what), a, language);
  const std::shared_ptr<Setup> questions = Asked();
  std::lock_guard lock(g_mutex);
  if (!questions) return 0.0;
  if (track) g_language = std::clamp(language, 0, text::kLanguages - 1);
  switch (int(what)) {
    case 0:  // each frame: over the race or not (a); which window, or -2: the script leaves the track
      if (questions->Left() && !g_closed) {
        g_closed = true;
        REXLOG_INFO("PGR4 wheel setup: done, {}", track ? "back to the main menu" : "the game closes");
        if (!track) Pgr4CloseWindow();
      }
      if (track && g_closed) return -2.0;
      if (g_shown != (a == 1.0)) {
        g_shown = a == 1.0;
        REXLOG_INFO("PGR4 wheel setup: the window {}", g_shown ? "is over the race" : "is no longer shown");
      }
      questions->Shown(g_shown);
      if (!g_shown) g_menus_keys.store(false, std::memory_order_relaxed);
      return g_shown ? Compose(base, *questions) : 0.0;
    case 1:  // a bar: -1 to 1 the steering, 0 to 1 a pedal
      return a >= 0.0 && a < kBars ? g_bars[int(a)] : 0.0;
    case 2:  // a line's colour
      return a >= 0.0 && a < kLines && (g_lit >> int(a) & 1) ? 1.0 : 0.0;
    case 3:  // changes when a text that is measured does
      return g_revision;
    case 4:  // whether the game is to be paused
      return g_paused ? 1.0 : 0.0;
    case 5:  // the question is too long with what it is for
      if (g_ask_role < 0 || !g_ask_long.insert(g_ask_role).second) return 0.0;
      Compose(base, *questions);
      return 1.0;
    case 6:  // the race's player 1: the profile just made, whose options it then has (the title screen names it)
      rex::memory::store_and_swap<uint32_t>(base + 0x82C88E50, rex::memory::load_and_swap<uint32_t>(base + 0x82C88E58));
      return 1.0;
    case 7:  // the gears just chosen, once: the script gives them to the game (-1: none)
      return std::exchange(g_gears_new, false) ? g_gears : -1.0;
    case 10:  // whose they are
      return FirstPlayer(base);
    case 11:  // the last line's icons
      return FootKeys();
    case 12:  // the options' lines
      return g_option_lines;
  }
  return 0.0;
}

// All is done with the wheel; the keyboard is what is left without one.
bool Pgr4WheelSetupKey(uint32_t key, bool repeated, bool alt) {
  if (repeated || alt || key != VK_ESCAPE) return false;  // Alt+Enter is the window's
  REXLOG_INFO("PGR4 wheel setup: left by Escape, nothing kept");
  return true;
}

// ---------------------------------------------------------------------------------------------------
// The scripts.

bool Pgr4WheelSetupScript(const uint8_t* base, std::string_view name, std::string* script) {
  constexpr std::string_view kStart = "Intro\\TitleMovies.lua";
  if (!Pgr4WheelSetup() || !name.ends_with(kStart)) return false;
  Pgr4StartRace race;
  race.city = 3000;  // TestTrack: Michelin's; its routes, 6000 to 6007, are in docs/audit_volants.md
  // Tazz's choice among them (30/12/2026): the ultimate test, the longest (7.21 km), with every kind of bend.
  race.route = REXCVAR_GET(pgr4_wheel_setup_route);
  race.lighting = 0;
  race.cars = 1;
  race.car = REXCVAR_GET(pgr4_wheel_setup_car);  // Tazz (30/12/2026): « mets la Ferrari Enzo »
  race.laps = -1;  // no limit (IDS_NO_LIMIT): as the authors' own start
  race.started = true;
  // The game's language is found as one of our texts is asked for, where the menus' are loaded: here.
  // Its options are the pause menu's: gears by hand but if chosen otherwise, no music nor mirror (the window is over it),
  // and the speed in the unit Windows is set to (a new profile's is miles, but in Korean).
  DWORD miles = 0;
  GetLocaleInfoEx(LOCALE_NAME_USER_DEFAULT, LOCALE_IMEASURE | LOCALE_RETURN_NUMBER, reinterpret_cast<LPWSTR>(&miles),
                  sizeof(miles) / sizeof(WCHAR));
  race.at_start = fmt::format(
      "UISystem.GetStringLength({}, UIGlobals.font_style.blob_black_and_white, 10)\n"
      "  Profile.SetOptionsVars({{ ManualGears = {}, Imperial = {}, MusicVolume = 0, Mirror = 0 }}) PhotoMode.EnumeratePhotos(6, {}, 0, 0)",
      kTextFirst, g_gears, miles ? 1 : 0, int(kWheelSetupKind));
  *script = Pgr4StartRaceScript(base, race);
  REXLOG_INFO("PGR4 wheel setup: to the test track (city {} route {}), vehicle {}", race.city, race.route, race.car);
  return true;
}

// The window (Tazz's agreement on its picture, 30/12/2026): the game's own frame, as its notices' and popups'
// (src/pgr4_online_friends.cpp), a height for each of its contents. The sizes are the UI's, 640 x 480.
//
// The pause is the one its race gives itself (Ingame\HUD.lua: GothamSystem.PauseGame, once the race is on and not
// over), without the pause menu's screen.
std::string Pgr4WheelSetupLua() {
  // In the game itself, over a race, the options and what they open: all there is the same but for what opens them. And the
  // track from its options, which has all of it.
  const bool race = !Pgr4WheelSetup();
  const bool track = race && REXCVAR_GET(pgr4_wheel_menu_track);
  if (race && !track && !REXCVAR_GET(pgr4_wheel_race_options)) return {};
  g_track_lua = track;
  std::string lua = fmt::format("do\nlocal pgr4_ws_text, pgr4_ws_kind = {}, {}\n", kTextFirst, int(kWheelSetupKind));
  lua += fmt::format("local pgr4_ws_lines = {}\n", Pgr4MenusByPad() ? 5 : 4);  // START's menu (Setup::Menu)
  lua += fmt::format("local pgr4_ws_race, pgr4_ws_lists, pgr4_ws_menu, pgr4_ws_track, pgr4_ws_over = {}, {}, {}, {}, {}\n", race,
                     REXCVAR_GET(pgr4_wheel_race_lists), REXCVAR_GET(pgr4_wheel_setup_rebind), track,
                     REXCVAR_GET(pgr4_wheel_race_options));
  lua += fmt::format(
      "local pgr4_ws_side, pgr4_ws_ask, pgr4_ws_foot, pgr4_ws_foot_left, pgr4_ws_foot_key, pgr4_ws_foot_left_key, "
      "pgr4_ws_bar, pgr4_ws_name, pgr4_ws_value, pgr4_ws_hint, pgr4_ws_hint_last = "
      "{}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {}\n",
      int(kSlotSide), int(kSlotAsk), int(kSlotFoot), int(kSlotFootLeft), int(kSlotFootKey),
      int(kSlotFootLeftKey), int(kSlotBar), int(kSlotName), int(kSlotValue), int(kSlotHint), int(kSlotHintLast));
  // Tazz (30/12/2026): « faire disparaître le bloc sans texte, vers le centre droite ». InitLoadingScreenData (GUIBank)
  // makes one frame for each of its game mode's panes, all in its one ipairs loop; the DEBUG mode's, which starts this
  // race, has a single one with no text (IDS_NOWT). LoadingScreenMessageUpdate only turns them, with their sounds.
  // From the game's options, for that track alone: put there as it is opened, taken away as it is left (ws_enter, ws_leave).
  lua += fmt::format("local pgr4_ws_plain = {}\n", REXCVAR_GET(pgr4_wheel_setup_plain_loading));
  lua += R"lua(
local ws_games = nil  -- the game's own, meanwhile
local function ws_enter()
  if ws_games ~= nil then return end
  ws_games = { InitLoadingScreenData, LoadingScreenMessageUpdate, GothamSystem.GetHUD, GothamSystem.GetTargetHUD }
  local loading, _, items, targets = unpack(ws_games)
  if pgr4_ws_plain then
    function InitLoadingScreenData(screen)
      local each = ipairs
      ipairs = function() return each({}) end
      loading(screen)
      ipairs = each
    end
    function LoadingScreenMessageUpdate() end
  end
  -- The race's own speed, revs and gear (HUD.lua's TACHOMETER), alone, clear of the window.
  local function only(list, one)
    if type(list) == "table" then for item in pairs(list) do list[item] = item == one end end
    return list
  end
  function GothamSystem.GetHUD(...) return only(items(...), UIEnums.HUD_ITEM.TACHOMETER) end
  function GothamSystem.GetTargetHUD(...) return only(targets(...)) end
end
local function ws_leave()
  if ws_games == nil then return end
  InitLoadingScreenData, LoadingScreenMessageUpdate, GothamSystem.GetHUD, GothamSystem.GetTargetHUD = unpack(ws_games)
  ws_games = nil
end
if not pgr4_ws_race then ws_enter() end
local pgr4_ws_update = GlobalUpdate
local ws, ws_screen, ws_shown, ws_seen, ws_runs, ws_paused = nil, nil, 0, -1, false, false
-- The frame's mesh ends 8.4 before its width does, 10.2 before its height.
local ws_left, ws_top, ws_wide = 0, 0, 300
local ws_x0, ws_x1 = 0, 0
local ws_room = ws_wide - 8.4 - 24
local ws_ask_high, ws_line = 12.5, 13.2
local ws_foot_high, ws_key_high = 9.5, 13.5  -- the last line's words, and its keys' icons
local function ws_call(what, a) return PhotoMode.EnumeratePhotos(what, pgr4_ws_kind, a or 0, 0) end
local ws_all = {}  -- every piece made
local function ws_add(piece)
  local id = UIButtons.AddButton(piece)
  table.insert(ws_all, id)
  return id
end
local function ws_box(x, y, width, height, colour)
  return ws_add({
    type = UIEnums.ButtonTypes.GRAPHIC,
    layer = UIEnums.Layer.TOP,
    x = x, y = y, width = width, height = height, colour = colour,
    textures = { { name = UITexture.Textures.null, u = 0, v = 0, usize = 1, vsize = 1 } },
  })
end
local function ws_words(slot, x, y, height, side, style, colour)
  return ws_add({
    type = UIEnums.ButtonTypes.TEXT,
    layer = UIEnums.Layer.TOP,
    x = x, y = y, width = ws_room, height = height,
    colour = colour or UIEnums.colour.bright_white,
    justify = side, style = style, text = pgr4_ws_text + slot,
  })
end
-- What each of the contents has, from the top: the question, its bars, its lines, the keys; the one tried at the
-- top right (3% of the screen's height, 2% of its width from it), the others at the screen's middle.
local ws_parts = {
  { ask = true, first = 1, last = 0, lines = 9, foot = true },
  { ask = true, first = 1, last = 1, lines = 0, foot = true },
  { ask = true, first = 2, last = 2, lines = 0, foot = true },
  { ask = true, first = 3, last = 3, lines = 0, foot = true },
  { ask = true, first = 1, last = 0, lines = 7, foot = true },
  { ask = false, first = 1, last = 3, lines = 1, foot = true, corner = true },
  { ask = false, first = 1, last = 0, lines = pgr4_ws_menu and pgr4_ws_lines or 4, foot = pgr4_ws_menu, line = 17 },
  { ask = false, first = 1, last = 0, lines = 0, foot = true, line = 17 },
  { ask = false, first = 1, last = 0, lines = 9, foot = true },
  { ask = false, first = 1, last = 0, lines = 10, foot = true },
  { ask = true, first = 1, last = 0, lines = 0, foot = true, hint = true },
  { ask = true, first = 1, last = 0, lines = 0, foot = true, count = true },
  { ask = true, first = 1, last = 0, lines = 0, foot = true, hint = true, both = true },
  { ask = true, first = 1, last = 0, lines = 0, foot = true, hint = true },
}
-- Those a race may have: its options, and with them what its lists of keys are asked with.
local ws_raced = { [8] = true }
if pgr4_ws_lists then ws_raced = { true, true, true, true, [8] = true, [9] = true, [10] = true } end
-- The options have as many lines as the choices made leave: a frame for each count they may have.
local ws_options, ws_fewest, ws_most = 8, 6, 17
local function ws_frame_of(i) return i == ws_options and 100 + ws_parts[i].lines or i end
local function ws_measure(p)
  local y = 31
  p.line = p.line or ws_line
  p.ask_y = p.both and 39 or (p.hint or p.count) and 42 or 31.5
  if p.ask then y = y + 19 end
  if p.hint or p.count then y = 97 end  -- two lines, with room around them
  p.bars_y = y
  y = y + 23 * (p.last - p.first + 1)
  p.lines_y = y
  y = y + p.line * p.lines + 3
  p.rule_y = y
  if p.foot then y = y + 3.5 + 12 end
  p.high = y + 6 + 10.2
  local whole = pgr4_hud_frame or { right = SCREEN_RIGHT, width = SCREEN_WIDTH, top = 0, height = 480 }
  p.left = p.corner and whole.right - whole.width * 0.02 - ws_wide + 8.4
    or SCREEN_RIGHT - SCREEN_WIDTH * 0.5 - (ws_wide - 8.4) * 0.5
  p.top = p.corner and whole.top + whole.height * 0.03 or 240 - (p.high - 10.2) * 0.5
end
-- All the contents, or those of a race alone.
local function ws_make(only)
  local asks = only == nil or only[1] == true
  local red, black = "225 104 16 10", "225 0 0 0"
  local white, grey = UIGlobals.font_style.blob_black_and_white, UIGlobals.font_style.blob_black_and_grey
  local at_left, at_right = UIEnums.Justify.JUSTIFY_LEFT, UIEnums.Justify.JUSTIFY_RIGHT
  ws, ws_all = { frame = {}, bar = {}, bar_y = {}, line = {} }, {}
  -- Behind the frame's mesh and inside its round corners.
  ws.top = ws_box(0, 0, ws_wide - 20, 4, red)
  ws.head = ws_box(0, 0, ws_wide - 13, 19.5, red)
  ws.body = ws_box(0, 0, ws_wide - 13, 10, black)
  ws.bottom = ws_box(0, 0, ws_wide - 20, 5.5, black)
  local function frame_for(i)
    local p = ws_parts[i]
    ws_measure(p)
    local frame = GetDefaultFrame(p.left, p.top, ws_wide, p.high, GUIBank.df_alternate_style_pu)
    local function small(pieces)
      local out = {}
      for name, piece in pairs(pieces) do
        out[name] = {}
        for key, value in pairs(piece) do out[name][key] = value end
        out[name].size_x, out[name].size_y = piece.size_x * 0.6, piece.size_y * 0.6
      end
      return out
    end
    local corners = small(GUIBank.frame.corners)
    frame.corner_tl, frame.corner_tr = corners.tab_tl, corners.tab_tr
    frame.corner_bl, frame.corner_br = corners.tab_bl, corners.tab_br
    frame.bits = small(GUIBank.frame.bits)
    frame.foreground_shader = UIEnums.ShaderIndex.FrameForeground_Muck
    frame.background_layer = UIEnums.Layer.TOP
    frame.layer = UIEnums.Layer.TOP
    frame.foreground_layer = UIEnums.Layer.TOP
    ws.frame[ws_frame_of(i)] = ws_add(frame)
  end
  for i = 1, table.getn(ws_parts) do
    if only ~= nil and only[i] ~= true then
      -- never shown there
    elseif i ~= ws_options then
      frame_for(i)
    else
      local lines = ws_parts[i].lines
      for count = ws_fewest, ws_most do
        ws_parts[i].lines = count
        frame_for(i)
      end
      ws_parts[i].lines = lines
    end
  end
  ws.under = ws_box(0, 0, ws_wide - 13, 2.3, "255 192 32 28")
  ws.title = ws_words(0, 0, 0, 15, at_left, UIGlobals.font_style.blob_black_and_white_it, "255 255 90 78")
  ws.side = ws_words(pgr4_ws_side, 0, 0, 10, at_right, grey)
  if asks then
    ws.ask = ws_words(pgr4_ws_ask, 0, 0, ws_ask_high, UIEnums.Justify.JUSTIFY_CENTRE, white)
    ws.hint = ws_words(pgr4_ws_hint, 0, 0, 10.5, UIEnums.Justify.JUSTIFY_CENTRE, white)
    ws.hint_last = ws_words(pgr4_ws_hint_last, 0, 0, 10.5, UIEnums.Justify.JUSTIFY_CENTRE, white)
    ws.count = ws_words(pgr4_ws_hint, 0, 0, 24, UIEnums.Justify.JUSTIFY_CENTRE, white)
  end
  for i = 1, asks and 3 or 0 do
    ws.bar[i] = {
      name = ws_words(pgr4_ws_bar + i - 1, 0, 0, 10.5, at_left, white),
      back = ws_box(0, 0, ws_room, 6, "255 58 55 51"),
      fill = ws_box(0, 0, 0, 6, "255 192 32 28"),
    }
  end
  for i = 1, ws_most do
    ws.line[i] = {
      lit = ws_box(0, 0, ws_room + 6, ws_line - 0.6, "255 192 32 28"),
      name = ws_words(pgr4_ws_name + i - 1, 0, 0, 10.5, at_left, white),
      value = ws_words(pgr4_ws_value + i - 1, 0, 0, 10.5, at_right, white),
    }
  end
  ws.rule = ws_box(0, 0, ws_room, 0.8, "255 74 70 64")
  ws.foot = ws_words(pgr4_ws_foot, 0, 0, ws_foot_high, at_right, grey)
  ws.foot_left = ws_words(pgr4_ws_foot_left, 0, 0, ws_foot_high, at_left, grey)
  ws.foot_key = ws_words(pgr4_ws_foot_key, 0, 0, ws_key_high, at_right, white)
  ws.foot_left_key = ws_words(pgr4_ws_foot_left_key, 0, 0, ws_key_high, at_left, white)
end
local function ws_active(on)
  for i = 1, table.getn(ws_all) do UIButtons.SetActive(ws_all[i], on) end
end
local function ws_show(which)
  local p = ws_parts[which]
  ws_measure(p)
  local put = UIButtons.ChangePosition
  ws_left, ws_top = p.left, p.top
  ws_x0, ws_x1 = ws_left + 12, ws_left + 12 + ws_room
  ws_active(true)
  for i, frame in pairs(ws.frame) do UIButtons.SetActive(frame, i == ws_frame_of(which)) end
  put(ws.top, ws_left + 6, ws_top + 2.5)
  put(ws.head, ws_left + 2.5, ws_top + 6.5)
  put(ws.body, ws_left + 2.5, ws_top + 26)
  UIButtons.ChangeSize(ws.body, ws_wide - 13, p.high - 10.2 - 6.5 - 26)
  put(ws.bottom, ws_left + 6, ws_top + p.high - 10.2 - 6.5)
  put(ws.under, ws_left + 2.5, ws_top + 24.3)
  put(ws.title, ws_x0, ws_top + 5.6)
  put(ws.side, ws_x1, ws_top + 9)
  if ws.ask ~= nil then
    put(ws.ask, (ws_x0 + ws_x1) * 0.5, ws_top + p.ask_y)
    put(ws.hint, (ws_x0 + ws_x1) * 0.5, ws_top + (p.both and 61 or 68.5))
    put(ws.hint_last, (ws_x0 + ws_x1) * 0.5, ws_top + 76.5)
    put(ws.count, (ws_x0 + ws_x1) * 0.5, ws_top + 64)
    UIButtons.SetActive(ws.ask, p.ask)
    UIButtons.SetActive(ws.hint, p.hint == true)
    UIButtons.SetActive(ws.hint_last, p.both == true)
    UIButtons.SetActive(ws.count, p.count == true)
  end
  for i = 1, table.getn(ws.bar) do
    local on, y = i >= p.first and i <= p.last, ws_top + p.bars_y + 23 * (i - p.first)
    put(ws.bar[i].name, ws_x0, y)
    put(ws.bar[i].back, ws_x0, y + 13)
    for _, one in pairs(ws.bar[i]) do UIButtons.SetActive(one, on) end
    ws.bar_y[i] = y + 13
  end
  for i = 1, table.getn(ws.line) do
    local line, y = ws.line[i], ws_top + p.lines_y + p.line * (i - 1)
    put(line.lit, ws_x0 - 3, y - 0.6)
    put(line.name, ws_x0, y)
    put(line.value, ws_x1, y)
    UIButtons.SetActive(line.lit, false)
    UIButtons.SetActive(line.name, i <= p.lines)
    UIButtons.SetActive(line.value, i <= p.lines)
  end
  put(ws.rule, ws_x0, ws_top + p.rule_y)
  UIButtons.SetActive(ws.rule, p.foot)
  UIButtons.SetActive(ws.foot, p.foot)
  UIButtons.SetActive(ws.foot_left, p.foot)
end
-- Each icon beside its words, whose length follows them: 1 there is one on the left, + 2 on the right, behind them there, as
-- in the game's own lines.
local function ws_feet(p)
  if not p.foot then
    UIButtons.SetActive(ws.foot_left_key, false)
    UIButtons.SetActive(ws.foot_key, false)
    return
  end
  local there, y, gap = ws_call(11), ws_top + p.rule_y + 3.5, 3
  local put, long, style = UIButtons.ChangePosition, UISystem.GetStringLength, UIGlobals.font_style
  local left, right = there == 1 or there == 3, there >= 2
  UIButtons.SetActive(ws.foot_left_key, left)
  UIButtons.SetActive(ws.foot_key, right)
  local up = y - (ws_key_high - ws_foot_high) * 0.5
  put(ws.foot_left_key, ws_x0, up)
  put(ws.foot_left, ws_x0 + (left and long(pgr4_ws_text + pgr4_ws_foot_left_key, style.blob_black_and_white, ws_key_high) + gap or 0), y)
  put(ws.foot_key, ws_x1, up)
  put(ws.foot, ws_x1 - (right and long(pgr4_ws_text + pgr4_ws_foot_key, style.blob_black_and_white, ws_key_high) + gap or 0), y)
end
local function ws_light(p)
  for i = 1, table.getn(ws.line) do UIButtons.SetActive(ws.line[i].lit, i <= p.lines and ws_call(2, i - 1) == 1) end
end
-- Whether the options have another number of lines than they had.
local function ws_count(which)
  local lines = ws_call(12)
  if which ~= ws_options or lines == ws_parts[which].lines or lines < ws_fewest or lines > ws_most then return false end
  ws_parts[which].lines = lines
  return true
end
-- A question too long with what it is for is said without it.
local function ws_fits()
  if ws_call(3) == ws_seen then return end
  if UISystem.GetStringLength(pgr4_ws_text + pgr4_ws_ask, UIGlobals.font_style.blob_black_and_white, ws_ask_high) > ws_room then
    ws_call(5)
  end
  ws_seen = ws_call(3)
end
local function ws_fill(p)
  for i = p.first, p.last do
    local value = ws_call(1, i - 1)
    if i == 1 then
      local half = ws_room * 0.5
      local wide = half * math.abs(value)
      UIButtons.ChangePosition(ws.bar[i].fill, ws_x0 + half - (value < 0 and wide or 0), ws.bar_y[i])
      UIButtons.ChangeSize(ws.bar[i].fill, wide, 6)
    else
      UIButtons.ChangePosition(ws.bar[i].fill, ws_x0, ws.bar_y[i])
      UIButtons.ChangeSize(ws.bar[i].fill, ws_room * value, 6)
    end
  end
end
-- The pause's OPTIONS' own way: the profile, then the race's car from it (sub_825E2388, sub_825E59E8).
local function ws_gears()
  local gears = ws_call(7)
  if gears < 0 then return end
  if pgr4_ws_race then Profile.SetCurrent(ws_call(10)) end  -- as the pause menu before its OPTIONS: whose they are
  Profile.SetOptionsVars({ ManualGears = gears })
  Profile.GetOptionsVars(-1)
end
-- The track from the game's options left: as its own test track is from the pause menu (the popup QUIT_ARE_YOU_SURE), by the
-- save its garage makes as it is left (GarageHUD.lua), which the options' page, left for the track, did not make.
local ws_gone, ws_car = false, nil
local function ws_quit()
  if ws_gone or GUI == nil or GUI.go_timer ~= nil or GUI.race_finished ~= false or GUI.finished ~= false then return end
  ws_gone = true
  if ws ~= nil and ws_screen == Init then ws_active(false) end
  GUI.finished = true
  ws_leave()
  if ws_car ~= nil then UIGlobals.UICarOveride, UIGlobals.UICarColourOveride = ws_car[1], ws_car[2] end
  UIGlobals.QuitRaceSelected = true
  GothamSystem.QuitDebugEvent()
  if Profile.CanSave() == true then
    UIScreen.StoreScreen(UIEnums.ScreenStorage.SAVE_NEXT, "Loading\\UILoad.lua")
    UIScreen.SetNextScreen("Ingame\\EventSave.lua")
  else
    SetupScreenFade(UIEnums.colour.safe_white, true)
    UIScreen.SetNextScreen("Loading\\UILoad.lua")
  end
end
local function ws_frame()
  if UIScreen == nil or GetDefaultFrame == nil or GUIBank == nil or UITexture == nil then return end
  UIGlobals.PauseHUDInstantly = false  -- nothing leads to the pause menu
  local now = ws_call(0, UIGlobals.IsInGame == true and UIGlobals.IsLoading == false and 1 or 0)
  -- Another screen: what was drawn went with the one before, and what is made before this one's Init, called
  -- after a frame or more, goes too: made once its FrameUpdate is called.
  if ws_screen ~= Init then
    ws_screen, ws, ws_shown, ws_seen, ws_runs = Init, nil, 0, -1, false
    local screen_update = FrameUpdate
    function FrameUpdate(...)
      ws_runs = true
      return screen_update(...)
    end
  end
  if now == -2 and ws_runs then return ws_quit() end
  if now <= 0 or not ws_runs then return end
  if ws == nil then
    -- The title screen, which gives a player's controller its keys, was not seen.
    if not pgr4_ws_race then Profile.ChangeControllerConfig() end
    ws_make()
  end
  ws_gears()
  local pause = ws_call(4) == 1
  if pause ~= ws_paused and GUI ~= nil and GUI.go_timer == nil and GUI.race_finished == false then
    ws_paused = pause
    GothamSystem.PauseGame(pause)
  end
  ws_fits()
  if ws_count(now) or now ~= ws_shown then
    ws_shown = now
    ws_show(now)
  end
  local p = ws_parts[now]
  ws_fill(p)
  ws_light(p)
  ws_feet(p)
end

-- Over a race of the game's: the options, once their key has asked for them, and what they open.
local ws_over, ws_over_screen, ws_kept, ws_messages = false, nil, false, nil
-- The other controllers' keys: nothing while they are open, but the pause menu's, which comes instead and keeps the race
-- paused (Ingame\HUD.lua, MessageUpdate; the guide's is the game's own for a controller unplugged too).
local ws_nothing = {
  BUTTON_NEXT_CAMERA = true, BUTTON_CAR_NAMES = true, BUTTON_NEXT_TRACK = true, BUTTON_PREV_TRACK = true,
  BUTTON_NEXT_PLAYLIST = true, BUTTON_PREV_PLAYLIST = true,
}
local function ws_filter(message, ...)
  if ws_nothing[message] then return false end
  local done = ws_messages(message, ...)
  if message == "BUTTON_START" or message == "GUIDE_ENABLED" then ws_kept = GUI.finished == true end
  return done
end
-- 0 no race, 1 where START would pause it, 2 not yet (START waits for the countdown's end too), 3 something else over it.
local function ws_where()
  if UIGlobals.IsInGame ~= true or UIGlobals.IsLoading ~= false or GUI == nil then return 0 end
  if ws_over and ws_over_screen ~= Init then return 3 end
  if GUI.finished == true or GUI.race_finished == true or UIScreen.IsPopupActive() or
     GothamSystem.MustLeavePauseMode() == true then return 3 end
  if GUI.finished ~= false or GUI.race_finished ~= false or GUI.go_timer ~= nil or
     GUI.vp_info == nil or GUI.vp_info[0] == nil then return 2 end  -- the last one: made by its Init
  return UIGlobals.PauseHUDInstantly == true and 3 or 1
end
local function ws_shut()
  ws_over = false
  if ws_over_screen == Init then
    ws_active(false)
    if MessageUpdate == ws_filter then MessageUpdate = ws_messages end
  end
  if not ws_kept then GothamSystem.PauseGame(false) end
  ws_kept = false
end
local function ws_race()
  if ws_call(8) == 0 then
    if ws_over then ws_shut() end
    return
  end
  local now = ws_call(0, ws_where())
  if now == -1 then
    -- The pause's OPTIONS have the gears in these races alone (Ingame\IngameOptions.lua, Init).
    local gears = GothamSystem.GetRaceMode() == UIEnums.RaceMode.TIMEATTACK or
      (GothamSystem.IsNetworkMode() ~= true and GothamSystem.IsManualGearsGameModeOnly() ~= true)
    if ws_call(9, (gears and 1 or 0) + (GothamSystem.GetNumberOfViewports() == 2 and 0 or 2)) == 0 then return end
    GothamSystem.PauseGame(true)
    if ws == nil or ws_over_screen ~= Init then ws_make(ws_raced) end
    ws_count(ws_options)
    ws_over, ws_over_screen, ws_kept = true, Init, false
    ws_shown, ws_seen = ws_options, -1
    ws_show(ws_options)
    ws_messages, MessageUpdate = MessageUpdate, ws_filter
    now = ws_options
  end
  if not ws_over then return end
  if now <= 0 then return ws_shut() end
  if now ~= ws_options then ws_fits() end
  if ws_count(now) or now ~= ws_shown then
    ws_shown = now
    ws_show(now)
  end
  ws_gears()
  ws_fill(ws_parts[now])
  ws_light(ws_parts[now])
  ws_feet(ws_parts[now])
end
-- The track from the options begins with its first script (src/pgr4_wheel_setup.cpp, Pgr4WheelTrackScript) and ends as the menus
-- load again, whatever led there.
function pgr4_ws_enter()
  ws_gone, ws_paused, ws_screen, ws = false, false, nil, nil
  ws_car = { UIGlobals.UICarOveride, UIGlobals.UICarColourOveride }
  ws_enter()
end
local function ws_either()
  if ws_call(13) == 1 then
    -- Ingame\HUD.lua has no start of its own (UIScreen.SetScreenTimers(0, 0)), and the fade from the loading's white runs in a
    -- screen's start (GUIBank.lua, fadeInit_CB, from the title screen on): that white would stay over the race. The game's own
    -- races come to it by a screen that has one.
    UIGlobals.FadeFromWhite = false
    return ws_frame()
  end
  if ws_games ~= nil then
    ws_leave()
    if not ws_gone and ws_car ~= nil then UIGlobals.UICarOveride, UIGlobals.UICarColourOveride = ws_car[1], ws_car[2] end
    ws, ws_screen, ws_shown = nil, nil, 0
  end
  if pgr4_ws_over then ws_race() end
end
local ws_update = pgr4_ws_track and ws_either or pgr4_ws_race and ws_race or ws_frame
function GlobalUpdate(...)
  ws_update()
  return pgr4_ws_update(...)
end
end
)lua";
  return lua;
}

// ---------------------------------------------------------------------------------------------------
// Development: what the game has at its first place, against what it was given: nothing while it is paused, one of
// the last states read then (src/pgr4_wheel.cpp's own formulas); whether it is paused as asked (sub_824C1030's
// bytes) and its gears are as chosen (0x82B5E3F5, 1 when they are automatic, and the same of the car, +0x3D). From the game's
// options, its wheel as src/pgr4_wheel.cpp gives it, and nothing of any other place.
void Pgr4WheelSetupProbe(const uint8_t* base) {
  SetupDriver* const driver = g_driver.load(std::memory_order_acquire);
  const bool track = Pgr4WheelTrack();
  if ((!driver && !track) || !Pgr4P2Probe()) return;
  const std::shared_ptr<Setup> questions = Asked();
  if (!questions) return;
  static uint32_t frames = 0, unlike = 0, moved_early = 0, not_paused = 0, automatic = 0;
  const auto be32 = [&](uint32_t a) { return rex::memory::load_and_swap<uint32_t>(base + a); };
  const bool paused = base[0x82A23615] != 0;
  const uint32_t cars = be32(0x82A84478), car = cars ? be32(cars + 4) : 0;
  const int gears = car ? base[car + 0x3D] : -1, gear = car ? int8_t(base[car + 0xA70 + 0x1E]) : 0;  // (sub_822DE628)
  bool shown = false;
  {
    std::lock_guard lock(g_mutex);
    shown = g_shown;
    if (shown) not_paused = paused == g_paused ? 0 : not_paused + 1, automatic = gears == !g_gears ? 0 : automatic + 1;
  }
  static Clock::time_point at{};
  const Setup::View v = questions->Look(LeverBackUp());
  bool like = Pgr4PadKept(0), still = true;
  if (driver) {
    std::lock_guard lock(driver->mutex);
    for (const Pad& g : driver->given) like |= Pgr4PlaceHas(base, 0, g.steering, g.accelerator, g.brake);
    if (v.step != Step::kTry) still = driver->last == Pad{};
  } else {
    const WheelPtr wheel = Pgr4WheelAt(0).wheel;
    // Without a wheel the game has made its dead zone of the silent controller's stick (sub_82310078): nothing at all.
    constexpr uint32_t kFirst = 0x82A90694;
    like |= !wheel && std::fabs(rex::memory::load_and_swap<float>(base + kFirst + 0x424)) < 1e-5f && !base[kFirst + 0x6B8] &&
            !base[kFirst + 0x6B9] && !base[kFirst + 0x6BA] && !base[kFirst + 0x6BB];
    if (wheel) {
      std::lock_guard lock(wheel->mutex);
      for (const Pad& g : wheel->history) like |= Pgr4PlaceHas(base, 0, g.steering, g.accelerator, g.brake);
      if (v.step != Step::kTry) still = wheel->last == Pad{};
    }
  }
  static uint32_t others = 0, without = 0;
  for (uint32_t p = 1; track && p < 4; ++p)  // a place's plugged bit, its buttons as the game has them
    others += (base[0x82A90694 + p * 0x760 + 0xD8] & 0x20) && be32(0x82A90694 + p * 0x760 + 0x6A0) & 0xFFFF;
  without = !track || Pgr4PlaceIsWheel(0) || v.step != Step::kTry ? 0 : without + 1;
  ++frames;
  unlike += !like;
  moved_early += !still;
  const auto now = Clock::now();
  if (now - at < std::chrono::seconds(1)) return;
  at = now;
  std::string faults;
  if (!track && !Pgr4PlaceIsWheel(0)) faults += " place 1 has no wheel;";
  if (without > 30) faults += fmt::format(" driven, and place 1 without a wheel for {} frames;", without);
  if (others > 2) faults += fmt::format(" another place had something in {} frames;", others);
  others = 0;
  if (unlike > 2) faults += fmt::format(" not as given in {} frames;", unlike);
  if (moved_early > 2) faults += fmt::format(" given something while paused in {} frames;", moved_early);
  if (not_paused > 5) faults += fmt::format(" paused {} for {} frames, not as asked;", paused, not_paused);
  if (automatic > 5) faults += fmt::format(" gears not as chosen ({} by hand) for {} frames;", g_gears, automatic);
  REXLOG_INFO("PGR4 wheel setup probe: {} frames, step {}, role {}, plugged {}, turned left {} right {}, steering "
              "{:.3f}, pedals {:.3f} {:.3f}, pressed {:04X}, keys {}, paused {}, gears {} {}, gear {}:{}",
              frames, int(v.step), v.role, v.plugged, v.left, v.right, v.steering, v.pedals[0], v.pedals[1], v.pressed,
              Pgr4PlaceKeys(0), paused, base[0x82B5E3F5], gears, gear, faults.empty() ? " OK" : " FAULT:" + faults);
  frames = unlike = moved_early = 0;
}
