// Local addition: the player's gamertag. The SDK emulates one signed-in profile, named "User",
// whose saves live under <user_data_root>\<xuid>\4D5307F9. The name comes from pgr4.toml
// (pgr4_profile_name, set on PGR4Launcher's PLAYER NAME row); at the first launch without one
// (no save yet) the account is made as "PGR4 PLAYER", with player 2's ("PGR4 PLAYER 2"). It is
// given to the profile at every launch, so the game creates its save with it.

#include <fmt/format.h>
#include <rex/filesystem.h>
#include <rex/cvar.h>
#include <rex/input/flags.h>
#include <rex/logging.h>
#include <rex/runtime.h>
#include <rex/system/kernel_state.h>
#include <rex/system/xmemory.h>
#include <rex/system/xam/user_profile.h>
#include <rex/ui/keybinds.h>

#include <rex/hook.h>
#include <rex/ppc/func.h>

#include <windows.h>

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <cwctype>
#include <filesystem>
#include <fstream>
#include <string>
#include <thread>
#include <vector>

#include "pgr4_device_signs.h"
#include "pgr4_key_icons.h"
#include "pgr4_online_friends.h"
#include "pgr4_online_sessions.h"
#include "pgr4_wheel_menus.h"  // a controller and the keyboard beside a wheel
#include "pgr4_wheel_setup.h"  // ... and its test track from the options

REXCVAR_DEFINE_STRING(pgr4_profile_name, "", "PGR4",
                      "The player's gamertag (1 to 15 letters, digits or spaces, starting with a "
                      "letter); empty: PGR4 PLAYER at the first launch without a save, else "
                      "\"User\"");
REXCVAR_DEFINE_BOOL(pgr4_first_launch_done, false, "PGR4",
                    "The first launch's settings were made (definition from the screen, no "
                    "upscaler, no frame generation); false: made again at the next launch");
REXCVAR_DECLARE(int32_t, pgr4_native_resolution_scale);
REXCVAR_DECLARE(std::string, pgr4_native_capture_dir);  // pgr4-native present.cpp: development
namespace pgr4::native {
uint32_t FfxSceneHeight();  // pgr4-native fidelityfx.cpp: the render height
}
REXCVAR_DECLARE(bool, pgr4_native_upscaler);
REXCVAR_DECLARE(int32_t, pgr4_rumble_ds_preset);  // pgr4_hooks.cpp
REXCVAR_DECLARE(bool, pgr4_cockpit_body_follow);  // pgr4_hooks.cpp
// Local change (10/12/2026): the keyboard, the player it is (in place of a controller) and its
// keys (the SDK's src/input/mnk/mnk_input_driver.cpp; the launcher's KEYBOARD page writes them).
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
REXCVAR_DECLARE(bool, pgr4_native_dlss_fg);
REXCVAR_DECLARE(bool, pgr4_native_dlss_mfg_unlock);  // pgr4-native mfg_unlock.cpp
REXCVAR_DECLARE(bool, pgr4_native_frame_generation);
REXCVAR_DECLARE(double, pgr4_native_gtao_radius);     // pgr4-native scene_effects.cpp
REXCVAR_DECLARE(double, pgr4_native_gtao_intensity);
REXCVAR_DECLARE(double, pgr4_native_gtao_distance);
REXCVAR_DECLARE(bool, pgr4_native_gtao_full);
REXCVAR_DECLARE(bool, pgr4_native_gpu_serialize_fg);  // pgr4-native d3d12_device.cpp
REXCVAR_DECLARE(std::string, pgr4_native_dlss_mode);  // pgr4-native upscaler.cpp
REXCVAR_DECLARE(std::string, pgr4_native_fsr_mode);
REXCVAR_DECLARE(int32_t, pgr4_native_dlss_fg_mvec_x);  // pgr4-native upscaler.cpp
REXCVAR_DECLARE(int32_t, pgr4_native_dlss_fg_mvec_y);
REXCVAR_DECLARE(double, pgr4_native_tune_flare);       // pgr4-native shader_replace.cpp
REXCVAR_DECLARE(double, pgr4_native_tune_flare_halo);
REXCVAR_DECLARE(double, pgr4_native_tune_flare_car);  // pgr4-native shader_replace.cpp
REXCVAR_DECLARE(double, pgr4_native_tune_flare_car_no_fog);
REXCVAR_DECLARE(std::string, pgr4_native_tune_water_light_rain);
REXCVAR_DECLARE(std::string, pgr4_native_xegtao_fog);   // pgr4-native scene_effects.cpp
REXCVAR_DECLARE(double, pgr4_native_xegtao_intensity);
REXCVAR_DECLARE(double, pgr4_native_volumetric_light_strength);  // pgr4-native volumetrics.cpp
REXCVAR_DECLARE(double, pgr4_native_volumetric_light_cone);
REXCVAR_DECLARE(double, pgr4_native_volumetric_light_cone_around);
REXCVAR_DECLARE(double, pgr4_native_volumetric_fog_variation);
REXCVAR_DECLARE(double, pgr4_native_dlss5_guard);  // pgr4-native neural_rendering.cpp
REXCVAR_DECLARE(double, pgr4_native_dlss5_tone);
REXCVAR_DECLARE(double, pgr4_native_dlss5_colour);
REXCVAR_DECLARE(double, pgr4_native_dlss5_intensity);
REXCVAR_DECLARE(double, pgr4_native_dlss5_structure);
REXCVAR_DECLARE(double, pgr4_native_dlss5_look_darken);
REXCVAR_DECLARE(double, pgr4_native_dlss5_look_shadows);
REXCVAR_DECLARE(int32_t, pgr4_native_dlss5_style);
// Local change (16/11/2026): the version of the settings in pgr4.toml, for Pgr4MigrateSettings.
// A change of default reaches a pgr4.toml an earlier version wrote once, then the version is
// raised: a value the player sets afterwards, the old default included, stays.
REXCVAR_DEFINE_INT32(pgr4_settings_version, 0, "PGR4",
                     "The version of the settings in pgr4.toml (0: written before V1.4); the game "
                     "brings an older one up to date once");
// Local change (22/11/2026, Tazz: a friend's very old pgr4.toml kept the settings overlay on F2 and no
// free camera on F5): settings version 6, the release's keys a pgr4.toml lacks added to it.
REXCVAR_DEFINE_BOOL(pgr4_migrate_release_keys, true, "PGR4",
                    "Settings version 6: a release's pgr4.toml without its keys lines (the free "
                    "camera, the development keys left empty) gets them (off: nothing added)");
REXCVAR_DEFINE_STRING(pgr4_profile2_name, "", "PGR4",
                      "The second player's gamertag (split screen); empty: player 1's with \" 2\" "
                      "(made at the first launch)");

namespace {

constexpr int kMaxName = 15;
// The name of an account made without one chosen (pgr4.exe started on its own).
constexpr char kDefaultName[] = "PGR4 PLAYER";

// Player 2's gamertag from player 1's: "<name> 2" (the name cut to keep 15 characters).
std::string SecondPlayerName(std::string first) {
  if (first.empty()) first = "User";
  if (first.size() > kMaxName - 2) first.resize(kMaxName - 2);
  while (!first.empty() && first.back() == ' ') first.pop_back();
  return first + " 2";
}

// `key = value` (`value` as TOML writes it) in pgr4.toml beside the executable and the project's
// copy; a new key goes at the end after `comment`.
void SaveSetting(const std::string& key, const std::string& value, const char* comment) {
  wchar_t exe[MAX_PATH] = {};
  GetModuleFileNameW(nullptr, exe, MAX_PATH);
  // Local change (03/12/2026, issue 40): pgr4.toml beside the executable only (the project's copy
  // was tested too, without an error code: a player's D: with an error stopped the game).
  const std::vector<std::filesystem::path> paths = {std::filesystem::path(exe).parent_path() /
                                                    "pgr4.toml"};
  for (const auto& path : paths) {
    std::vector<std::string> file;
    {
      std::ifstream in(path);
      for (std::string line; std::getline(in, line);) file.push_back(line);
    }
    bool found = false;
    for (std::string& line : file) {
      const size_t start = line.find_first_not_of(" \t");
      if (start == std::string::npos || line.compare(start, key.size(), key) != 0) continue;
      const size_t eq = line.find_first_not_of(" \t", start + key.size());
      if (eq == std::string::npos || line[eq] != '=') continue;
      line = key + " = " + value;
      found = true;
    }
    if (!found) {
      file.push_back(comment);
      file.push_back(key + " = " + value);
    }
    std::ofstream out(path, std::ios::trunc);
    for (const std::string& line : file) out << line << '\n';
  }
}

// pgr4_profile_name = "<name>" (and the second player's).
void SaveName(const std::string& key, const std::string& name) {
  SaveSetting(key, "\"" + name + "\"", "# Gamertag set by src/pgr4_profile.cpp.");
}

}  // namespace

// Development (25/11/2026): player 2's sign-in and sign-out path in the log ("PGR4 p2 probe"),
// only with pgr4_native_capture_dir set (never in the release): controllers 1 and 2's Back, Start
// and Guide (every change, in values, with what the hook made of it), the sign-in asked and done,
// the sign-out asked (with the time since the sign-in and whether the combination was let go in
// between: a press read twice is flagged FAULT by itself), taken by GUIBank's GlobalUpdate, done.
// pgr4_menu.cpp adds the screens (every script, the screen update's states, a screen left empty).
bool Pgr4P2Probe() { return !REXCVAR_GET(pgr4_native_capture_dir).empty(); }
namespace {
using ProbeClock = std::chrono::steady_clock;
// A time as steady_clock ticks, read and written from the input and the sign-in threads.
using ProbeTime = std::atomic<ProbeClock::rep>;
ProbeClock::rep ProbeNow() { return ProbeClock::now().time_since_epoch().count(); }
double ProbeGapMs(ProbeClock::rep from, ProbeClock::rep to) {
  return std::chrono::duration<double, std::milli>(ProbeClock::duration(to - from)).count();
}
double ProbeMs(const ProbeTime& since) { return ProbeGapMs(since.load(), ProbeNow()); }
// The sign-in's press: its controller, when, and whether its combination was let go since.
std::atomic<int> g_probe_signin_user{-1};
ProbeTime g_probe_signin_at{0};
std::atomic<bool> g_probe_signin_released{true};
ProbeTime g_probe_signin_released_at{0};
ProbeTime g_probe_signed_in_at{0};
}  // namespace

bool Pgr4SignInSecondPlayer(HWND owner);

namespace {

// The system sign-in UI's stand-in, beside the game as the console's: XN_SYS_UI on, the dialog
// on a thread of its own in front of the game's window, then FinishSigninUI (XN_SYS_SIGNINCHANGED,
// XN_SYS_UI off). One at a time.
std::atomic<bool> g_signin_open{false};

void OpenSignin(rex::system::KernelState* kernel, bool notify_open) {
  if (g_signin_open.exchange(true)) return;
  // XN_SYS_UI (on)
  if (notify_open) kernel->BroadcastNotification(0x00000009, 1);
  HWND game = GetForegroundWindow();
  std::thread([kernel, game] {
    Pgr4SignInSecondPlayer(game);
    kernel->FinishSigninUI();
    g_signin_open = false;
  }).detach();
}

}  // namespace

// Pgr4App::OnPreLaunchModule: before the game's first instruction.
void Pgr4SetupProfile(rex::Runtime* runtime) {
  rex::system::KernelState* kernel = runtime ? runtime->kernel_state() : nullptr;
  if (!kernel || !kernel->user_profile()) return;
  rex::system::xam::UserProfile* profile = kernel->user_profile();
  // The game's own sign-in UI requests (Intro\ChangeUsers.lua); XamShowSigninUI already
  // reported the UI open.
  kernel->set_signin_ui_handler([kernel](uint32_t) { OpenSignin(kernel, false); });
  std::string name = REXCVAR_GET(pgr4_profile_name);
  if (name.empty()) {
    // A save already there: the profile it was made with keeps its name.
    char xuid[17];
    std::snprintf(xuid, sizeof(xuid), "%016llX", (unsigned long long)profile->xuid());
    const std::filesystem::path saves =
        runtime->user_data_root() / xuid / "4D5307F9" / "00000001";
    std::error_code ec;
    const bool has_save =
        std::filesystem::exists(saves, ec) && !std::filesystem::is_empty(saves, ec);
    if (has_save) return;
    // No account yet: made with the default name (the launcher writes one before).
    name = kDefaultName;
    REXCVAR_SET(pgr4_profile_name, name);
    SaveName("pgr4_profile_name", name);
    // Player 2's (split screen) made with it: "<name> 2".
    REXCVAR_SET(pgr4_profile2_name, SecondPlayerName(name));
    SaveName("pgr4_profile2_name", REXCVAR_GET(pgr4_profile2_name));
  }
  profile->set_name(name);
  REXLOG_INFO("PGR4 profile: gamertag \"{}\"", name);
}

// The system sign-in UI's stand-in (XamShowSigninUI, from the game's Intro\ChangeUsers.lua):
// the second player signed in at user index 1 (controller 2), named as before or asked now. The
// game then sets its profiles up as on a console (SetupGamerProfiles, ProfileLoad.lua: player 2
// on controller 2). `owner`: unused since player 2's name comes from player 1's.
bool Pgr4SignInSecondPlayer(HWND owner) {
  rex::Runtime* runtime = rex::Runtime::instance();
  rex::system::KernelState* kernel = runtime ? runtime->kernel_state() : nullptr;
  if (!kernel) return false;
  if (kernel->user_profile(1)) return true;
  // Player 2's profile is player 1's name with a 2 ("Tazz 2"), made with it at the first launch
  // (or by the launcher) or here for a profile made before.
  std::string name = REXCVAR_GET(pgr4_profile2_name);
  if (name.empty()) {
    name = SecondPlayerName(kernel->user_profile()->name());
    REXCVAR_SET(pgr4_profile2_name, name);
    SaveName("pgr4_profile2_name", name);
  }
  kernel->SignInUser(1, name);
  REXLOG_INFO("PGR4 profile: player 2 \"{}\" signed in", name);
  if (Pgr4P2Probe()) {
    g_probe_signed_in_at = ProbeNow();
    REXLOG_INFO("PGR4 p2 probe: sign-in done {:.1f} ms after its press on controller {}, the "
                "combination {} (signed-in mask {:X})",
                ProbeMs(g_probe_signin_at), g_probe_signin_user.load() + 1,
                g_probe_signin_released ? "let go" : "still held", kernel->signed_in_mask());
  }
  return true;
}

namespace {
// Back + Start asked for player 2's sign-out: the game's popup opens (pgr4_menu.cpp,
// Pgr4SignOutAsked from GUIBank's GlobalUpdate).
std::atomic<bool> g_signout_asked{false};
}  // namespace

bool Pgr4SignOutAsked() {
  const bool asked = g_signout_asked.exchange(false);
  if (asked && Pgr4P2Probe())
    REXLOG_INFO("PGR4 p2 probe: GUIBank's GlobalUpdate took the sign-out request");
  return asked;
}
bool Pgr4InGameScreen();  // pgr4_menu.cpp: the last screen was a race's
// Local change (27/12/2026): the sign-out goes back to the title screen, so out of the party or the race.
REXCVAR_DEFINE_BOOL(pgr4_online_hold_player2, true, "PGR4",
                    "Back + Start does not sign player 2 out while in an online party or race");

// The popup's yes (Intro\PGR4_SignOut2.lua): player 2 signed out, the game told
// (XN_SYS_SIGNINCHANGED), the title screen next.
void Pgr4SignOutSecondPlayer() {
  rex::Runtime* runtime = rex::Runtime::instance();
  rex::system::KernelState* kernel = runtime ? runtime->kernel_state() : nullptr;
  if (kernel && kernel->SignOutUser(1)) REXLOG_INFO("PGR4 profile: player 2 signed out");
  if (Pgr4P2Probe())
    REXLOG_INFO("PGR4 p2 probe: sign-out done, player 2 {} (signed-in mask {:X})",
                kernel && kernel->user_profile(1) ? "still in: FAULT" : "out",
                kernel ? kernel->signed_in_mask() : 0);
}

// Local change (29/12/2026, issue 64: PLAY ONLINE back at the multiplayer menu at once). On the
// console every controller has its own profile; here player 1 alone is signed in, at user index 0. A controller at another place (a wheel, a virtual pad or the keyboard
// before it) went on from the title screen without a profile (Intro\StartScreen.lua: Profile.NeedToBlag,
// then Blag): nothing saved, no online mode, no leaderboards.
// The controller that starts from the title screen now takes player 1's place when it would have gone
// on without a profile, the one there taking its place, and the press goes on as player 1's
// (StartScreenQuit's Lua, Pgr4PadPlace). Nobody takes it anywhere else, nor from the keyboard chosen
// as player 1 in the launcher. Back + Start on controllers 3 and 4 takes place 2 first, without a
// player 2 and unless the keyboard is player 2.
// The places are changed in the read of place 0 below: the thread that reads the controllers is the
// only one to touch them. The game is told the way it tells itself: its mask of the places whose
// controller changed (0x82A92414, a bit per place), for which its next update (sub_82310328) takes the
// place as unplugged and plugged again, the device's kind (wheel or pad) and its motors with it.
REXCVAR_DEFINE_BOOL(pgr4_pad_takes_place, true, "PGR4",
                    "The controller that starts from the title screen is player 1's, whatever its "
                    "number, and Back + Start on controllers 3 and 4 makes it player 2's (off: "
                    "without a profile, as in 2.0)");
extern "C" int rex_input_title_move_pad(uint32_t from, uint32_t to);  // the SDK's input_system.cpp
extern "C" int rex_input_title_pad_kind(uint32_t user_index);
bool Pgr4TitleScreen();  // pgr4_menu.cpp: the last screen was the title's
namespace {
// Each place's combination held, and its controller kept from the game until its buttons are let go.
// On the thread that reads the controllers.
bool g_pad_held[4], g_pad_swallow[4];
std::atomic<int> g_place_title{-1};    // the title screen's request: the place that pressed
std::atomic<int> g_place_second{-1};   // Back + Start on place 3 or 4 (2, 3)
std::atomic<int> g_place_answer{-1};   // the press goes on as this place's
std::atomic<int> g_place_start{-1};    // Start pressed and let go alone at the title screen
ProbeTime g_place_asked_at{0}, g_place_moved_at{0};
std::atomic<int> g_place_moved_to{-1};
constexpr uint32_t kPadPorts = 0x82A90680 + 0x14, kPadPortStride = 0x760;  // sub_82311A70
constexpr uint32_t kPadChanged = 0x82A92414;

rex::system::KernelState* Kernel() {
  rex::Runtime* runtime = rex::Runtime::instance();
  return runtime ? runtime->kernel_state() : nullptr;
}

// Development: the four places in values.
void ProbePlaces(uint8_t* base, const char* when) {
  if (!Pgr4P2Probe()) return;
  std::string s;
  rex::system::KernelState* kernel = Kernel();
  for (uint32_t u = 0; u < 4; ++u) {
    const uint32_t port = kPadPorts + u * kPadPortStride;
    const auto word = [&](uint32_t a) { return rex::memory::load_and_swap<uint32_t>(base + port + a); };
    s += fmt::format("{}{}: pad {}, profile {}, game's place {} (flags {:02X}, kind {}), buttons {:X}, "
                     "kept {}",
                     u ? "; " : "", u + 1, rex_input_title_pad_kind(u),
                     kernel && kernel->user_profile(u) ? "in" : "none",
                     word(0x414) == 0xFFFFFFFF ? "empty" : "plugged", base[port + 0xD8],
                     base[port + 0x685], word(0x6A0), g_pad_swallow[u]);
  }
  REXLOG_INFO("PGR4 places probe: {} | {}", when, s);
}

void PlaceMoved(uint8_t* base, int from, int to) {
  base[kPadChanged] |= uint8_t(1u << from | 1u << to);
  g_pad_swallow[from] = g_pad_swallow[to] = true;
  g_place_moved_to = to;
  g_place_moved_at = ProbeNow();
}

// Before each read of place 0: the places asked for.
void TakePlaces(uint8_t* base) {
  const int title = g_place_title.exchange(-1), second = g_place_second.exchange(-1);
  if (title > 0) {
    ProbePlaces(base, "asked at the title screen");
    const int result = rex_input_title_move_pad(uint32_t(title), 0);
    if (result == 0) {
      PlaceMoved(base, title, 0);
      g_place_answer = 0;
      REXLOG_INFO("PGR4 profile: controller {} is player 1's now (started from the title screen "
                  "without a profile)", title + 1);
    } else if (result == 1 && rex_input_title_pad_kind(0) == 0) {
      // The keyboard as player 2 and no controller at all: nobody else could start.
      g_place_answer = title;
      REXLOG_INFO("PGR4 profile: controller {} goes on as it is: no controller to move, none at "
                  "place 1", title + 1);
    } else {
      REXLOG_INFO("PGR4 profile: controller {} does not start: {}", title + 1,
                  result == 2 ? "the keyboard is player 1 (launcher)"
                              : "the keyboard is player 2 (launcher), player 1 has a controller");
    }
    g_place_asked_at = 0;
  } else if (second > 1) {
    rex::system::KernelState* kernel = Kernel();
    if (!kernel || kernel->user_profile(1)) return;
    ProbePlaces(base, "asked with Back + Start");
    const int result = rex_input_title_move_pad(uint32_t(second), 1);
    if (result == 0) {
      PlaceMoved(base, second, 1);
      REXLOG_INFO("PGR4 profile: controller {} is player 2's now (Back + Start)", second + 1);
      if (Pgr4P2Probe()) {
        g_probe_signin_user = 1;
        g_probe_signin_at = ProbeNow();
        g_probe_signin_released = false;
      }
      OpenSignin(kernel, true);
    } else {
      REXLOG_INFO("PGR4 profile: controller {} is not made player 2's: {}", second + 1,
                  result == 2 ? "the keyboard is player 2 (launcher)" : "no controller to move");
    }
  }
  // Development: half a second after, the game's place must be plugged again.
  if (const int to = g_place_moved_to; to >= 0 && ProbeMs(g_place_moved_at) > 500.0) {
    g_place_moved_to = -1;
    ProbePlaces(base, "half a second after");
    const uint32_t port = kPadPorts + uint32_t(to) * kPadPortStride;
    if (rex::memory::load_and_swap<uint32_t>(base + port + 0x414) != uint32_t(to))
      REXLOG_WARN("PGR4 places probe: FAULT, place {} is not plugged for the game after its "
                  "controller came", to + 1);
  }
}
}  // namespace

// Development (the wheel's probe, src/pgr4_wheel.cpp): this place's controller is kept from the game.
bool Pgr4PadKept(uint32_t place) { return place < 4 && g_pad_swallow[place]; }

// The title screen's script (StartScreenQuit). `what` 1: controller `pad` (a user index) pressed A or
// Start without a profile: 1 when it is taken care of, 0 as in the game. 0, each frame: 0-3 the press
// goes on as this place's, 10 + 1-3 Start was let go alone on this place (as a press), -1 nothing.
double Pgr4PadPlace(double what, double pad) {
  if (!REXCVAR_GET(pgr4_pad_takes_place)) return what == 0.0 ? -1.0 : 0.0;
  if (what == 1.0) {
    if (!(pad >= 1.0 && pad <= 3.0)) return 0.0;
    g_place_asked_at = ProbeNow();
    g_place_title = int(pad);
    return 1.0;
  }
  if (what == 2.0) {  // the title screen just came
    g_place_title = g_place_answer = g_place_start = -1;
    g_place_asked_at = 0;
    return 0.0;
  }
  if (g_place_asked_at.load() && ProbeMs(g_place_asked_at) > 1000.0) {
    g_place_asked_at = 0;
    REXLOG_WARN("PGR4 profile: FAULT, the title screen's request had no answer in 1 s (no "
                "controller read)");
  }
  if (const int answer = g_place_answer.exchange(-1); answer >= 0) return answer;
  if (const int start = g_place_start.exchange(-1); start > 0) return 10.0 + start;
  return -1.0;
}

// The console's Guide on controllers 1 and 2 (user indexes 0 and 1), as Back + Start held (or
// Guide, with guide_button pass-through). Without player 2: on controller 2, the sign-in UI there;
// the game reacts to the sign-in as on a console (back to its start screen, profiles loaded, the
// split screen unlocked). With player 2: on either, the game's popup asking whether to sign player
// 2 out and go back to one player (A yes, B no; pgr4_menu.cpp). The buttons held are kept from the
// game until released (Start would open the pause menu). In the menus, controller 2's Back and
// Start never reach the game: they are this combination's (in a race, Start pauses for player 2).
// sub_826A8F00(user, state) is the game's XamInputGetState thunk.
// Local change (01/01/2027): a controller and the keyboard that lead the menus beside a wheel are player 1's
// (src/pgr4_wheel_menus.cpp): at their own places the game has nothing of them but this combination.
bool Pgr4AutopilotInput(uint8_t* base, uint32_t state);  // src/pgr4_autopilot.cpp
bool Pgr4FreeCamInput(uint8_t* base, uint32_t state);    // src/pgr4_freecam.cpp
REX_EXTERN(__imp__sub_826A8F00);
REX_HOOK_RAW(sub_826A8F00) {
  const uint32_t user = ctx.r3.u32, state = ctx.r4.u32;
  if (user == 0) {
    TakePlaces(base);  // local change (29/12/2026, issue 64)
    rex::system::KernelState* const kernel = Kernel();
    if (const int from = Pgr4MenusLink(base, kernel && kernel->user_profile(1))) {  // local change (01/01/2027)
      const int result = rex_input_title_move_pad(uint32_t(from), 0);
      if (result == 0) PlaceMoved(base, from, 0);
      Pgr4MenusMoved(from, result);
    }
    Pgr4WheelTrackFrame();  // the wheel's test track from the options (src/pgr4_wheel_setup.cpp)
  }
  __imp__sub_826A8F00(ctx, base);
  // Local change (01/01/2027): the guide's key is in the SDK's keyboard state (its 0x0400), the controllers' is not
  // (guide_button): the console never gave it to the game, and it is player 2's combination below.
  // With guide_button, it is not either while the game is loading, nor one held since then.
  static bool guide_left[4] = {};
  if (ctx.r3.u32 == 0 && state && user < 4) {
    const bool guide = (base[state + 4] & (0x0400 >> 8)) != 0;
    guide_left[user] = guide && (guide_left[user] || Pgr4GuideWaitsForLoading());
    if (!REXCVAR_GET(guide_button) || guide_left[user]) base[state + 4] &= uint8_t(~(0x0400 >> 8));
  }
  if (user == 0 && ctx.r3.u32 == 0) Pgr4MenusStay(base, state);
  // Development: the free camera takes the controller while it is on (src/pgr4_freecam.cpp).
  if (user == 0 && state && Pgr4FreeCamInput(base, state)) {
    ctx.r3.u64 = 0;
    return;
  }
  // Development: the test driver answers for player 1 (off without pgr4_autopilot_dir).
  if (user == 0 && state && Pgr4AutopilotInput(base, state)) {
    ctx.r3.u64 = 0;
    return;
  }
  bool* const held = g_pad_held;
  bool* const swallow = g_pad_swallow;
  // Development: player 2's probe (Pgr4P2Probe), controllers 1 and 2.
  const bool probe = user < 2 && Pgr4P2Probe();
  static uint32_t probe_polls[2], probe_errors[2];
  static int probe_answer[2] = {-1, -1};
  if (probe) {
    ++probe_polls[user];
    const int answer = ctx.r3.u32 != 0 || !state ? 1 : 0;
    if (answer != probe_answer[user])
      REXLOG_INFO("PGR4 p2 probe: controller {} {} (result {:X}) at poll {}", user + 1,
                  answer ? "not read" : "read", ctx.r3.u32, probe_polls[user]);
    probe_answer[user] = answer;
    if (answer) ++probe_errors[user];
  }
  if (user >= 4 || ctx.r3.u32 != 0 || !state) return;
  // X_INPUT_STATE: packet number, then XINPUT_GAMEPAD (big-endian buttons first, 12 bytes).
  const uint16_t buttons = uint16_t(base[state + 4] << 8 | base[state + 5]);
  const bool linked = Pgr4MenusLinked(user);
  if (linked) std::memset(base + state + 4, 0, 12);
  if (Pgr4WheelTrack()) return;  // nor this combination, nor what it opens: the track's keys are its own
  constexpr uint16_t kStart = 0x0010, kBack = 0x0020, kGuide = 0x0400;
  const bool pressed = (buttons & kGuide) || (buttons & (kStart | kBack)) == (kStart | kBack);
  const bool fresh = pressed && !held[user];
  const bool was_held = held[user];
  held[user] = pressed;
  if (probe) {
    // Every change of Back, Start or Guide in values, with the whole pad (triggers, sticks: all 0
    // when the SDK blanks a pad, as without the window's focus) and the window in front.
    static uint16_t last[2];
    static ProbeClock::rep let_go_at[2];
    static uint32_t let_go_poll[2];
    constexpr uint16_t kWatch = kStart | kBack | kGuide;
    if ((buttons ^ last[user]) & kWatch) {
      DWORD front_pid = 0;
      GetWindowThreadProcessId(GetForegroundWindow(), &front_pid);
      const uint8_t* pad = base + state + 4;
      const bool blank = std::all_of(pad + 2, pad + 12, [](uint8_t b) { return b == 0; });
      std::string combo = "";
      if (was_held && !pressed) {
        let_go_at[user] = ProbeNow();
        let_go_poll[user] = probe_polls[user];
        combo = ", the combination let go";
      } else if (fresh) {
        // Both buttons let go and pressed again in under 50 ms: not a player's hands.
        const double gap = ProbeGapMs(let_go_at[user], ProbeNow());
        combo = fmt::format(", the combination pressed again after {:.1f} ms let go ({} polls){}",
                            gap, probe_polls[user] - let_go_poll[user],
                            gap < 50.0 ? ": FAULT, too short for a player's press" : "");
      }
      REXLOG_INFO("PGR4 p2 probe: controller {} buttons {:04X} -> {:04X} at poll {} ({} not read "
                  "so far), triggers {} {}, triggers and sticks {}, the game's window {}, player "
                  "2 {}, race screen {}, swallowed {}{}",
                  user + 1, last[user], buttons, probe_polls[user], probe_errors[user], pad[2],
                  pad[3], blank ? "all 0 (pad blank)" : "not 0",
                  front_pid == GetCurrentProcessId() ? "in front" : "NOT in front",
                  rex::Runtime::instance() && rex::Runtime::instance()->kernel_state() &&
                          rex::Runtime::instance()->kernel_state()->user_profile(1)
                      ? "in"
                      : "out",
                  Pgr4InGameScreen(), swallow[user], combo);
      last[user] = buttons;
    }
    if (user == g_probe_signin_user && !pressed && !g_probe_signin_released) {
      g_probe_signin_released = true;
      g_probe_signin_released_at = ProbeNow();
    }
  }
  // Local change (27/12/2026): BACK held accepts the invitation shown.
  if (user == 0) {
    Pgr4ReadDevices(base);
    Pgr4KeyIconsFrame();
    Pgr4FriendsPad(base, state);
  }
  // Local change (29/12/2026, issue 64): at the title screen, Start on a controller without a profile
  // is a press once let go without Back (with it: player 2's combination), so it is kept from the game
  // on controllers 3 and 4 there as it is on controller 2 in all the menus.
  if (user > 0 && !linked) {
    static bool start_down[4], start_alone[4];
    const bool start = (buttons & kStart) != 0;
    if (Pgr4TitleScreen() && REXCVAR_GET(pgr4_pad_takes_place) && Kernel() &&
        !Kernel()->user_profile(user)) {
      if (start && !start_down[user]) start_alone[user] = !swallow[user];
      if (buttons & kBack) start_alone[user] = false;
      if (!start && start_down[user] && start_alone[user]) g_place_start = int(user);
      if (user > 1 && (buttons & (kStart | kBack))) {
        const uint16_t kept = buttons & ~(kStart | kBack);
        base[state + 4] = uint8_t(kept >> 8);
        base[state + 5] = uint8_t(kept);
      }
    }
    if (!start) start_alone[user] = false;
    start_down[user] = start;
  }
  if (user == 1 && !linked && (buttons & (kStart | kBack)) && !Pgr4InGameScreen()) {
    const uint16_t kept = buttons & ~(kStart | kBack);
    base[state + 4] = uint8_t(kept >> 8);
    base[state + 5] = uint8_t(kept);
  }
  if (swallow[user]) {
    if (!buttons) swallow[user] = false;
    std::memset(base + state + 4, 0, 12);
    return;
  }
  if (!fresh || (user > 1 && !REXCVAR_GET(pgr4_pad_takes_place))) return;
  rex::Runtime* runtime = rex::Runtime::instance();
  rex::system::KernelState* kernel = runtime ? runtime->kernel_state() : nullptr;
  if (!kernel) return;
  if (user > 1) {  // local change (29/12/2026, issue 64): place 2 first (TakePlaces)
    if (kernel->user_profile(1)) return;
    swallow[user] = true;
    std::memset(base + state + 4, 0, 12);
    g_place_second = int(user);
    return;
  }
  if (kernel->user_profile(1) && REXCVAR_GET(pgr4_online_hold_player2) && Pgr4OnlineInSession()) {
    swallow[user] = true;
    std::memset(base + state + 4, 0, 12);
    REXLOG_INFO("PGR4 profile: player 2 stays signed in: in an online session");
  } else if (kernel->user_profile(1)) {
    g_signout_asked = true;
    swallow[user] = true;
    std::memset(base + state + 4, 0, 12);
    REXLOG_INFO("PGR4 profile: sign player 2 out? (asked on controller {})", user + 1);
    if (probe)
      REXLOG_INFO(
          "PGR4 p2 probe: sign-out asked on controller {}, {:.1f} ms after player 2's sign-in "
          "(pressed on controller {}): {}",
          user + 1, ProbeMs(g_probe_signed_in_at), g_probe_signin_user.load() + 1,
          int(user) != g_probe_signin_user ? std::string("another controller than the sign-in's")
          : g_probe_signin_released
              ? fmt::format("a new press, the sign-in's combination let go {:.1f} ms after the "
                            "sign-in",
                            ProbeGapMs(g_probe_signed_in_at, g_probe_signin_released_at))
              : std::string("FAULT, the sign-in's combination never let go since: one press "
                            "read twice"));
  } else if (user == 1) {
    if (probe) {
      g_probe_signin_user = int(user);
      g_probe_signin_at = ProbeNow();
      g_probe_signin_released = false;
      REXLOG_INFO("PGR4 p2 probe: sign-in asked on controller {} at poll {} (the sign-in UI {})",
                  user + 1, probe_polls[user], g_signin_open ? "already open" : "opened now");
    }
    OpenSignin(kernel, true);
  }
}

// Development: --pgr4_dump_image=<file> writes the loaded executable (Title Update 2 applied,
// 0x82000000, 0xE50000 bytes) before the game starts, for finding code by its data.
REXCVAR_DEFINE_STRING(pgr4_dump_image, "", "PGR4",
                      "Development: the loaded executable's image written to this file at start");

void Pgr4DumpImage() {
  const std::string path = REXCVAR_GET(pgr4_dump_image);
  if (path.empty()) return;
  constexpr uint32_t kBase = 0x82000000, kSize = 0xE50000;
  const uint8_t* image = rex::system::kernel_memory()->TranslateVirtual<const uint8_t*>(kBase);
  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  out.write(reinterpret_cast<const char*>(image), kSize);
  REXLOG_INFO("PGR4: image written to {} ({})", path, out ? "ok" : "failed");
}

namespace {

// The main display's mode (1920x1080 when Windows does not say).
void ScreenSize(uint32_t& width, uint32_t& height) {
  DEVMODEW mode = {};
  mode.dmSize = sizeof(mode);
  width = 1920;
  height = 1080;
  if (EnumDisplaySettingsW(nullptr, ENUM_CURRENT_SETTINGS, &mode) && mode.dmPelsWidth &&
      mode.dmPelsHeight) {
    width = mode.dmPelsWidth;
    height = mode.dmPelsHeight;
  }
}

}  // namespace

// Pgr4App::OnPreLaunchModule, before the renderer reads its settings: at the first launch, the
// definition from the screen (the smallest multiple of the game's frame, 1280 x render height, at
// least the screen's size: 1080p screen -> 1440p, 2160p -> 2160p), no upscaler and no frame
// generation, kept in pgr4.toml.
void Pgr4FirstLaunchConfig() {
  if (REXCVAR_GET(pgr4_first_launch_done)) return;
  uint32_t width, height;
  ScreenSize(width, height);
  const uint32_t rows = pgr4::native::FfxSceneHeight();  // pgr4_render_height, 0: the screen's
  const uint32_t need = std::max((height + rows - 1) / rows, (width + 1279) / 1280);
  const int32_t scale = std::clamp(int32_t(need), 1, 4);
  REXCVAR_SET(pgr4_native_resolution_scale, scale);
  REXCVAR_SET(pgr4_native_upscaler, false);
  REXCVAR_SET(pgr4_native_dlss_fg, false);
  REXCVAR_SET(pgr4_native_frame_generation, false);
  REXCVAR_SET(pgr4_first_launch_done, true);
  const char* comment = "# First launch's settings (src/pgr4_profile.cpp).";
  SaveSetting("pgr4_native_resolution_scale", std::to_string(scale), comment);
  SaveSetting("pgr4_native_upscaler", "false", comment);
  SaveSetting("pgr4_native_dlss_fg", "false", comment);
  SaveSetting("pgr4_native_frame_generation", "false", comment);
  SaveSetting("pgr4_first_launch_done", "true", comment);
  REXLOG_INFO("PGR4 first launch: screen {}x{}, definition {}x{}, no upscaler, no frame "
              "generation", width, height, 1280 * scale, rows * scale);
}

// Pgr4App::OnPreLaunchModule, before the renderer reads its settings: settings whose defaults
// changed, in a pgr4.toml an earlier version wrote. The game's Graphics page saves every renderer
// setting (SaveRendererSettings), so a player who changed any of them has the GTAO's tuning too,
// which only the developer overlay sets: its V1.3 defaults (radius 1 m, intensity 1, 300 m, half
// size) exactly, all four, are taken for the old defaults and become the new ones (16/11/2026,
// Tazz: 5 m, 0.15, 1500 m, full size). Any other value is a choice, kept.
// Whether pgr4.toml beside the executable sets `key` (a line `key = ...`, not commented out).
static bool HasSetting(const std::string& key) {
  wchar_t exe[MAX_PATH] = {};
  GetModuleFileNameW(nullptr, exe, MAX_PATH);
  std::ifstream in(std::filesystem::path(exe).parent_path() / "pgr4.toml");
  for (std::string line; std::getline(in, line);) {
    const size_t start = line.find_first_not_of(" \t");
    if (start == std::string::npos || line.compare(start, key.size(), key) != 0) continue;
    const size_t eq = line.find_first_not_of(" \t", start + key.size());
    if (eq != std::string::npos && line[eq] == '=') return true;
  }
  return false;
}

// Version 1 (V1.4): from V1.3's.
static void MigrateToVersion1() {
  // Local change (16/11/2026): a pgr4.toml written before the setting was in pgr4.default.toml
  // gets it, with the value it already had (the built-in default), so the player can see it.
  if (!HasSetting("pgr4_native_gpu_serialize_fg")) {
    SaveSetting("pgr4_native_gpu_serialize_fg",
                REXCVAR_GET(pgr4_native_gpu_serialize_fg) ? "true" : "false",
                "# With DLSS Frame Generation, wait for the GPU at the end of every frame (CPU and "
                "GPU in step):\n# against a wrong sky in the cars' reflections, at the cost of "
                "some frames per second. Off.");
    REXLOG_INFO("PGR4 settings: pgr4_native_gpu_serialize_fg added to pgr4.toml");
  }
  if (REXCVAR_GET(pgr4_native_gtao_radius) == 1.0 &&
      REXCVAR_GET(pgr4_native_gtao_intensity) == 1.0 &&
      REXCVAR_GET(pgr4_native_gtao_distance) == 300.0 && !REXCVAR_GET(pgr4_native_gtao_full)) {
    REXCVAR_SET(pgr4_native_gtao_radius, 5.0);
    REXCVAR_SET(pgr4_native_gtao_intensity, 0.15);
    REXCVAR_SET(pgr4_native_gtao_distance, 1500.0);
    REXCVAR_SET(pgr4_native_gtao_full, true);
    const char* comment = "# Ambient occlusion's new defaults (src/pgr4_profile.cpp).";
    SaveSetting("pgr4_native_gtao_radius", "5.000000", comment);
    SaveSetting("pgr4_native_gtao_intensity", "0.150000", comment);
    SaveSetting("pgr4_native_gtao_distance", "1500.000000", comment);
    SaveSetting("pgr4_native_gtao_full", "true", comment);
    REXLOG_INFO("PGR4 settings: the GTAO's old defaults in pgr4.toml replaced by the new ones");
  }
}

// Version 6: the release's keys lines a pgr4.toml lacks, added to it and applied now (also to the
// keys registered later, the renderer's: the SDK keeps a config value for a key not yet registered
// and gives it at its registration).
static void MigrateToVersion6() {
  wchar_t exe[MAX_PATH] = {};
  GetModuleFileNameW(nullptr, exe, MAX_PATH);
  const std::filesystem::path dir = std::filesystem::path(exe).parent_path();
#ifdef PGR4_BUILD_DIR
  if (std::error_code ec; std::filesystem::equivalent(dir, PGR4_BUILD_DIR, ec)) {
    REXLOG_INFO("PGR4 settings: version 6 (the release's keys) skipped (the development build)");
    return;
  }
#endif
  if (!REXCVAR_GET(pgr4_migrate_release_keys)) {
    REXLOG_INFO("PGR4 settings: version 6 (the release's keys) off (pgr4_migrate_release_keys)");
    return;
  }
  static const std::pair<const char*, const char*> kKeys[] = {
      {"pgr4_free_camera", "true"},     {"bind_screenshot", "\"\""},
      {"bind_overlay", "\"\""},         {"bind_renderer_switch", "\"\""},
      {"bind_achievements", "\"\""},    {"bind_upscaler", "\"\""},
      {"bind_upscaler_debug", "\"\""},  {"bind_debug_overlay", "\"\""},
      {"bind_settings", "\"\""}};
  std::vector<std::string> added;
  for (const auto& [key, value] : kKeys)
    if (!HasSetting(key)) added.push_back(std::string(key) + " = " + value);
  if (added.empty()) {
    REXLOG_INFO("PGR4 settings: version 6, the release's keys already in pgr4.toml");
    return;
  }
  // Into pgr4.toml beside the executable, under one comment (SaveSetting writes its comment for
  // each new key).
  const std::filesystem::path toml = dir / "pgr4.toml";
  std::vector<std::string> file;
  {
    std::ifstream in(toml);
    for (std::string line; std::getline(in, line);) file.push_back(line);
  }
  file.push_back("# The release's keys (src/pgr4_profile.cpp, settings version 6): F2 switches between "
                 "the game as it was");
  file.push_back("# and the enhanced version, F5 the free camera; no development key.");
  for (const std::string& line : added) file.push_back(line);
  {
    std::ofstream out(toml, std::ios::trunc);
    for (const std::string& line : file) out << line << '\n';
  }
  // Applied now, as the config file's values: those registered already set, the others kept by the
  // SDK for their registration. A file of these lines only (the rest of pgr4.toml not read again).
  std::string text;
  for (const std::string& line : added) text += line + "\n";
  const std::filesystem::path temp = std::filesystem::temp_directory_path() / "pgr4_release_keys.toml";
  {
    std::ofstream out(temp, std::ios::trunc);
    out << text;
  }
  rex::cvar::LoadConfig(temp);
  std::error_code ec;
  std::filesystem::remove(temp, ec);
  std::string list;
  for (const std::string& line : added) list += (list.empty() ? "" : ", ") + line;
  REXLOG_INFO("PGR4 settings: the release's keys added to pgr4.toml (version 6): {}", list);
}

void Pgr4MigrateSettings() {
  // Local change (16/11/2026): each step once, for a pgr4.toml older than it (pgr4_settings_version;
  // pgr4.default.toml has the current one). Before, the steps ran at every start: a player who
  // chose the GTAO's old values again had them replaced at the next.
  constexpr int32_t kSettingsVersion = 22;
  const int32_t from = REXCVAR_GET(pgr4_settings_version);
  if (from >= kSettingsVersion) return;
  if (from < 1) MigrateToVersion1();
  // Version 2 (17/11/2026): FSR's own quality mode (pgr4_native_fsr_mode), FSR having taken
  // DLSS's until then: a pgr4.toml without it gets the one FSR used, DLSS's.
  if (from < 2 && !HasSetting("pgr4_native_fsr_mode")) {
    const std::string mode = REXCVAR_GET(pgr4_native_dlss_mode);
    REXCVAR_SET(pgr4_native_fsr_mode, mode);
    SaveSetting("pgr4_native_fsr_mode", "\"" + mode + "\"",
                "# FSR's own quality mode (the same choices as DLSS's).");
    REXLOG_INFO("PGR4 settings: pgr4_native_fsr_mode added to pgr4.toml ({}, DLSS's)", mode);
  }
  // Version 3 (19/11/2026, V1.4): DLSS-G's motion vectors as DLSS SR's (pgr4_native_dlss_fg_mvec_x
  // and _y 1, with V1.4's motion vectors): a pgr4.toml holding V1.3's default (-1, -1) gets 1, 1;
  // another value the player chose stays.
  if (from < 3 && REXCVAR_GET(pgr4_native_dlss_fg_mvec_x) == -1 &&
      REXCVAR_GET(pgr4_native_dlss_fg_mvec_y) == -1) {
    REXCVAR_SET(pgr4_native_dlss_fg_mvec_x, 1);
    REXCVAR_SET(pgr4_native_dlss_fg_mvec_y, 1);
    const char* comment = "# DLSS Frame Generation's motion vectors as DLSS's (V1.4).";
    SaveSetting("pgr4_native_dlss_fg_mvec_x", "1", comment);
    SaveSetting("pgr4_native_dlss_fg_mvec_y", "1", comment);
    REXLOG_INFO("PGR4 settings: DLSS-G's motion vectors in pgr4.toml from V1.3's -1 to 1");
  }
  // Version 4 (21/11/2026, Tazz's tunings as the new defaults): a value exactly the old default
  // (the game's Graphics page saves every renderer setting, so most pgr4.toml files hold them)
  // gets the new one; another value the player chose stays.
  if (from < 4) {
    const char* comment = "# Tazz's tunings as the new defaults (src/pgr4_profile.cpp).";
    const auto number = [comment](const char* key, double now, double old_default,
                                  double new_default, auto set) {
      if (now != old_default) return;
      set(new_default);
      char text[32];
      std::snprintf(text, sizeof(text), "%.6f", new_default);
      SaveSetting(key, text, comment);
      REXLOG_INFO("PGR4 settings: {} in pgr4.toml from {} to {}", key, old_default, new_default);
    };
    const auto text = [comment](const char* key, const std::string& now, const char* old_default,
                                const char* new_default, auto set) {
      if (now != old_default) return;
      set(std::string(new_default));
      SaveSetting(key, std::string("\"") + new_default + "\"", comment);
      REXLOG_INFO("PGR4 settings: {} in pgr4.toml from \"{}\" to \"{}\"", key, old_default,
                  new_default);
    };
    // The light flares with the volumetric fog's lamps (shader_replace.cpp).
    number("pgr4_native_tune_flare", REXCVAR_GET(pgr4_native_tune_flare), 0.75, 1.0,
           [](double v) { REXCVAR_SET(pgr4_native_tune_flare, v); });
    number("pgr4_native_tune_flare_halo", REXCVAR_GET(pgr4_native_tune_flare_halo), 0.0, 0.02,
           [](double v) { REXCVAR_SET(pgr4_native_tune_flare_halo, v); });
    // The water in light rain (empty: the rain's until now).
    text("pgr4_native_tune_water_light_rain", REXCVAR_GET(pgr4_native_tune_water_light_rain), "",
         "wave_strength=1 wave_steepness=0.08 wave_noise=0.3 wave_size=1 wave_speed=0 "
         "wind_angle=0.01 sun_waves=0",
         [](const std::string& v) { REXCVAR_SET(pgr4_native_tune_water_light_rain, v); });
    // XeGTAO: 0.1 in fog, 0.2 in every other weather.
    text("pgr4_native_xegtao_fog", REXCVAR_GET(pgr4_native_xegtao_fog), "intensity=0.2 falloff=1",
         "intensity=0.1 falloff=1",
         [](const std::string& v) { REXCVAR_SET(pgr4_native_xegtao_fog, v); });
    number("pgr4_native_xegtao_intensity", REXCVAR_GET(pgr4_native_xegtao_intensity), 0.3, 0.2,
           [](double v) { REXCVAR_SET(pgr4_native_xegtao_intensity, v); });
  }
  // Version 5 (21/11/2026, Tazz's volumetric lamps saved at 20 h 57 as the new defaults): the same
  // rule, a value exactly the old default.
  if (from < 5) {
    const char* comment = "# Tazz's volumetric lamps as the new defaults (src/pgr4_profile.cpp).";
    const auto number = [comment](const char* key, double now, double old_default,
                                  double new_default, auto set) {
      if (now != old_default) return;
      set(new_default);
      char text[32];
      std::snprintf(text, sizeof(text), "%.6f", new_default);
      SaveSetting(key, text, comment);
      REXLOG_INFO("PGR4 settings: {} in pgr4.toml from {} to {}", key, old_default, new_default);
    };
    number("pgr4_native_volumetric_light_strength", REXCVAR_GET(pgr4_native_volumetric_light_strength),
           15.0, 10.0, [](double v) { REXCVAR_SET(pgr4_native_volumetric_light_strength, v); });
    number("pgr4_native_volumetric_light_cone", REXCVAR_GET(pgr4_native_volumetric_light_cone), 50.0,
           65.0, [](double v) { REXCVAR_SET(pgr4_native_volumetric_light_cone, v); });
    number("pgr4_native_volumetric_light_cone_around",
           REXCVAR_GET(pgr4_native_volumetric_light_cone_around), 0.15, 0.1,
           [](double v) { REXCVAR_SET(pgr4_native_volumetric_light_cone_around, v); });
  }
  // Version 6 (22/11/2026): the release's keys (pgr4.default.toml, its lines since V1.1): the free
  // camera on, the development keys empty. The game's code has them on F2 (the settings overlay),
  // F3, F4, F7 and the free camera off; only these lines change that, and the launcher writes
  // pgr4.default.toml only when there is no pgr4.toml, so an older one kept the development keys.
  // A line already there stays (the player's choice). Not in the development build's folder (its
  // pgr4.toml has none of these lines on purpose).
  if (from < 6) MigrateToVersion6();
  // Version 7 (22/11/2026, Tazz: "normalement ça doit être false maintenant par défaut"): the wait
  // for the GPU at each frame with DLSS Frame Generation off by default, as decided on 16/11 (branch
  // perf-cpu, never carried over); the same rule as versions 4 and 5: the old default (true, which
  // version 1 wrote into the pgr4.toml files without the line) gets the new one.
  if (from < 7 && REXCVAR_GET(pgr4_native_gpu_serialize_fg)) {
    REXCVAR_SET(pgr4_native_gpu_serialize_fg, false);
    SaveSetting("pgr4_native_gpu_serialize_fg", "false",
                "# With DLSS Frame Generation, wait for the GPU at the end of every frame: off "
                "(src/pgr4_profile.cpp).");
    REXLOG_INFO("PGR4 settings: pgr4_native_gpu_serialize_fg in pgr4.toml from true to false");
  }
  // Version 8 (23/11/2026, V1.51): the cars' headlights' flares with the volumetric fog moved from
  // 0.5 to 0.75. Back to 0.5 the same day (Tazz: « remets 0.5 pour le shader des phares en
  // volumetrique »): version 8 does nothing any more, and version 9 gives V1.51's 0.75 back its
  // 0.5, only for a pgr4.toml V1.51 brought to version 8 (an older one's 0.75 is the player's).
  if (from == 8 && REXCVAR_GET(pgr4_native_tune_flare_car) == 0.75) {
    REXCVAR_SET(pgr4_native_tune_flare_car, 0.5);
    SaveSetting("pgr4_native_tune_flare_car", "0.500000",
                "# The cars' headlights' flares with the volumetric fog (src/pgr4_profile.cpp).");
    REXLOG_INFO("PGR4 settings: pgr4_native_tune_flare_car in pgr4.toml from V1.51's 0.75 to 0.5");
  }
  // Version 10 (24/11/2026, Tazz: « fallait aussi passer le xegtao avec le brouillard de 0.1 à
  // 0.05 »): XeGTAO's intensity in fog; the same rule as versions 4 and 5: exactly the old default
  // (version 4's, which a pgr4.toml from before it has by then too) gets the new one.
  if (from < 10 && REXCVAR_GET(pgr4_native_xegtao_fog) == "intensity=0.1 falloff=1") {
    REXCVAR_SET(pgr4_native_xegtao_fog, std::string("intensity=0.05 falloff=1"));
    SaveSetting("pgr4_native_xegtao_fog", "\"intensity=0.05 falloff=1\"",
                "# XeGTAO in fog: Tazz's tuning as the new default (src/pgr4_profile.cpp).");
    REXLOG_INFO("PGR4 settings: pgr4_native_xegtao_fog in pgr4.toml from \"intensity=0.1 "
                "falloff=1\" to \"intensity=0.05 falloff=1\"");
  }
  // Versions 11 and 12 (28/11/2026): the volumetric fog's banks (pgr4-native volumetrics.cpp).
  // Version 11 first made them even (Tazz: « nappe variation à zéro corrige bien le problème »), then
  // the same morning Tazz chose 0.7 (« tu vas mettre 0.70, l'effet est parfait comme ça »). The same
  // rule as versions 4 and 5: exactly the old default (0.45, which the overlay's save wrote) gets the
  // new one; and, as version 9, version 11's 0 only for a pgr4.toml brought to version 11 (only the
  // development build's was).
  {
    const double variation = REXCVAR_GET(pgr4_native_volumetric_fog_variation);
    if ((from < 11 && variation == 0.45) || (from == 11 && variation == 0.0)) {
      REXCVAR_SET(pgr4_native_volumetric_fog_variation, 0.7);
      SaveSetting("pgr4_native_volumetric_fog_variation", "0.700000",
                  "# The volumetric fog's banks: Tazz's choice as the new default "
                  "(src/pgr4_profile.cpp).");
      REXLOG_INFO("PGR4 settings: pgr4_native_volumetric_fog_variation in pgr4.toml from {} to 0.7",
                  variation);
    }
  }
  // Version 13 (29/11/2026, issue 34): wrote pgr4_native_dlss_mfg_unlock = false where the line was
  // missing. Nothing any more since version 20: the default is true again.
  // Version 14 (05/12/2026): brought the withdrawn ARCADE back to ON; the setting itself is gone
  // since (08/12/2026), so nothing any more.
  // Version 15 (08/12/2026 17:35, Tazz: « par defaut on mets dur en fait »): DUALSENSE EFFECTS'
  // default STRONG (pgr4_rumble_ds_preset 2, pgr4_hooks.cpp); the same rule as versions 4 and 5:
  // exactly the former default (0, BALANCED) gets the new one.
  if (from < 15 && REXCVAR_GET(pgr4_rumble_ds_preset) == 0) {
    REXCVAR_SET(pgr4_rumble_ds_preset, 2);
    SaveSetting("pgr4_rumble_ds_preset", "2",
                "# DualSense: DUALSENSE EFFECTS' profile, STRONG the new default (src/pgr4_profile.cpp).");
    REXLOG_INFO("PGR4 settings: pgr4_rumble_ds_preset in pgr4.toml from 0 (BALANCED) to 2 (STRONG)");
  }
  // Version 16 (10/12/2026 20:45, Tazz: « passe par defaut a false pour le cockpit body follow »):
  // the cockpit's eye held to the drawn car off by default (pgr4_cockpit_body_follow,
  // pgr4_hooks.cpp); the same rule as versions 4 and 5: exactly the former default (true, which
  // pgr4.default.toml wrote) gets the new one.
  if (from < 16 && REXCVAR_GET(pgr4_cockpit_body_follow)) {
    REXCVAR_SET(pgr4_cockpit_body_follow, false);
    SaveSetting("pgr4_cockpit_body_follow", "false",
                "# Cockpit view: the eye held to the drawn car, off the new default (src/pgr4_profile.cpp).");
    REXLOG_INFO("PGR4 settings: pgr4_cockpit_body_follow in pgr4.toml from true to false");
  }
  // Version 17 (20/12/2026): nothing (the RTX 40's MFG unlock, on for a day, never published). The
  // number stays used: pgr4.toml files at 17 exist.
  // Version 18 (21/12/2026, Tazz: « j'ai fait mes réglages, enregistre-les comme valeurs par
  // défaut »): DLSS 5's new defaults (pgr4-native neural_rendering.cpp); the same rule as versions 4
  // and 5: exactly the former default gets the new one. Not the preset: 0 there is LIGHT chosen in
  // the menu. The look's settings were never saved with their former defaults outside development.
  if (from < 18) {
    constexpr const char* kWhy = "# DLSS 5: Tazz's choice as the new default (src/pgr4_profile.cpp).";
    if (REXCVAR_GET(pgr4_native_dlss5_style) == 1) {
      REXCVAR_SET(pgr4_native_dlss5_style, 0);
      SaveSetting("pgr4_native_dlss5_style", "0", kWhy);
      REXLOG_INFO("PGR4 settings: pgr4_native_dlss5_style in pgr4.toml from 1 to 0");
    }
    if (REXCVAR_GET(pgr4_native_dlss5_tone) == 0.0) {
      REXCVAR_SET(pgr4_native_dlss5_tone, 1.0);
      SaveSetting("pgr4_native_dlss5_tone", "1.000000", kWhy);
      REXLOG_INFO("PGR4 settings: pgr4_native_dlss5_tone in pgr4.toml from 0 to 1");
    }
    if (REXCVAR_GET(pgr4_native_dlss5_guard) == 2.0) {
      REXCVAR_SET(pgr4_native_dlss5_guard, 4.5);
      SaveSetting("pgr4_native_dlss5_guard", "4.500000", kWhy);
      REXLOG_INFO("PGR4 settings: pgr4_native_dlss5_guard in pgr4.toml from 2 to 4.5");
    }
  }
  // Version 19 (21/12/2026, Tazz: « prends les nouvelles valeurs pour le DLSS 5 que j'ai enregistrées,
  // tu les mets par défaut »): the same rule, from version 18's defaults (or those just set above).
  if (from < 19) {
    constexpr const char* kWhy = "# DLSS 5: Tazz's choice as the new default (src/pgr4_profile.cpp).";
    if (REXCVAR_GET(pgr4_native_dlss5_colour) == 1.0) {
      REXCVAR_SET(pgr4_native_dlss5_colour, 0.0);
      SaveSetting("pgr4_native_dlss5_colour", "0.000000", kWhy);
      REXLOG_INFO("PGR4 settings: pgr4_native_dlss5_colour in pgr4.toml from 1 to 0");
    }
    if (REXCVAR_GET(pgr4_native_dlss5_guard) == 4.5) {
      REXCVAR_SET(pgr4_native_dlss5_guard, 2.0);
      SaveSetting("pgr4_native_dlss5_guard", "2.000000", kWhy);
      REXLOG_INFO("PGR4 settings: pgr4_native_dlss5_guard in pgr4.toml from 4.5 to 2");
    }
    if (REXCVAR_GET(pgr4_native_dlss5_intensity) == 1.0) {
      REXCVAR_SET(pgr4_native_dlss5_intensity, 2.0);
      SaveSetting("pgr4_native_dlss5_intensity", "2.000000", kWhy);
      REXLOG_INFO("PGR4 settings: pgr4_native_dlss5_intensity in pgr4.toml from 1 to 2");
    }
    if (REXCVAR_GET(pgr4_native_dlss5_structure) == 1.0) {
      REXCVAR_SET(pgr4_native_dlss5_structure, 1.15);
      SaveSetting("pgr4_native_dlss5_structure", "1.150000", kWhy);
      REXLOG_INFO("PGR4 settings: pgr4_native_dlss5_structure in pgr4.toml from 1 to 1.15");
    }
    if (REXCVAR_GET(pgr4_native_dlss5_tone) == 1.0) {
      REXCVAR_SET(pgr4_native_dlss5_tone, 1.35);
      SaveSetting("pgr4_native_dlss5_tone", "1.350000", kWhy);
      REXLOG_INFO("PGR4 settings: pgr4_native_dlss5_tone in pgr4.toml from 1 to 1.35");
    }
    if (REXCVAR_GET(pgr4_native_dlss5_look_darken) == 0.7) {
      REXCVAR_SET(pgr4_native_dlss5_look_darken, 0.8);
      SaveSetting("pgr4_native_dlss5_look_darken", "0.800000", kWhy);
      REXLOG_INFO("PGR4 settings: pgr4_native_dlss5_look_darken in pgr4.toml from 0.7 to 0.8");
    }
    if (REXCVAR_GET(pgr4_native_dlss5_look_shadows) == 0.5) {
      REXCVAR_SET(pgr4_native_dlss5_look_shadows, 1.0);
      SaveSetting("pgr4_native_dlss5_look_shadows", "1.000000", kWhy);
      REXLOG_INFO("PGR4 settings: pgr4_native_dlss5_look_shadows in pgr4.toml from 0.5 to 1");
    }
  }
  // Version 20 (21/12/2026, Tazz: « tu vas remettre le MFG à true »): the RTX 40's MFG unlock on, the
  // default again (pgr4-native mfg_unlock.cpp). The false version 13 wrote and one the player wrote
  // look the same: both become true, once; a false written after that stays.
  if (from < 20 && !REXCVAR_GET(pgr4_native_dlss_mfg_unlock)) {
    REXCVAR_SET(pgr4_native_dlss_mfg_unlock, true);
    SaveSetting("pgr4_native_dlss_mfg_unlock", "true",
                "# DLSS Multi Frame Generation (x3 and more) on an RTX 40: on, the default. false if "
                "the game freezes or the GPU hangs; restart the game to apply.");
    REXLOG_INFO("PGR4 settings: pgr4_native_dlss_mfg_unlock in pgr4.toml from false to true");
  }
  // Version 21 (23/12/2026, Tazz: « tu mettras les valeurs des flares des phares à 1 partout »): the
  // cars' headlights' flares the game's by default, with the volumetric fog (0.5 before) and without
  // (0.75), GRAPHICS's CAR FLARE EFFECT over them; the same rule as versions 4 and 5: exactly the former
  // defaults.
  if (from < 21) {
    constexpr const char* kWhy = "# The cars' headlights' flares, 1 the game's (src/pgr4_profile.cpp).";
    if (REXCVAR_GET(pgr4_native_tune_flare_car) == 0.5) {
      REXCVAR_SET(pgr4_native_tune_flare_car, 1.0);
      SaveSetting("pgr4_native_tune_flare_car", "1.000000", kWhy);
      REXLOG_INFO("PGR4 settings: pgr4_native_tune_flare_car in pgr4.toml from 0.5 to 1");
    }
    if (REXCVAR_GET(pgr4_native_tune_flare_car_no_fog) == 0.75) {
      REXCVAR_SET(pgr4_native_tune_flare_car_no_fog, 1.0);
      SaveSetting("pgr4_native_tune_flare_car_no_fog", "1.000000", kWhy);
      REXLOG_INFO("PGR4 settings: pgr4_native_tune_flare_car_no_fog in pgr4.toml from 0.75 to 1");
    }
  }
  // Version 22 (29/12/2026, Tazz: « tu la mets vide de base dans le toml des joueurs »): the prepared shaders' folder
  // (cache_root, the SDK's), empty: where it always was. Only added to a pgr4.toml that lacks it.
  if (from < 22 && !HasSetting("cache_root")) {
    SaveSetting("cache_root", "''",
                "# The folder of the prepared shaders ('': Documents\\pgr4\\cache; 'cache': beside pgr4.exe; or a full path).");
    REXLOG_INFO("PGR4 settings: cache_root added to pgr4.toml, empty");
  }
  REXCVAR_SET(pgr4_settings_version, kSettingsVersion);
  SaveSetting("pgr4_settings_version", std::to_string(kSettingsVersion),
              "# The version of these settings (src/pgr4_profile.cpp: brought up to date once).");
  REXLOG_INFO("PGR4 settings: pgr4.toml brought up to version {}", kSettingsVersion);
}

// Local change (10/12/2026): the keyboard in the log at each start, as the game reads it: off or
// the player it is, each button's keys (keybind_<button>, the launcher's KEYBOARD page writes them); a key the
// game never presses as a warning: a name rex::ui::ParseVirtualKey does not know (the SDK's
// TokenPressed: no key), or Shift, Ctrl or Alt alone (LiveModifiers: held, they are modifiers).
// Local change (01/01/2027, Tazz: « il manque guide pour le clavier dans le launcher »): the guide's key, none in the
// SDK, is the launcher's default (G) for a pgr4.toml without its line, unless the player gave that key to another button.
void Pgr4LogKeyboard() {
  std::pair<const char*, std::string> binds[] = {
      {"a", REXCVAR_GET(keybind_a)},
      {"b", REXCVAR_GET(keybind_b)},
      {"x", REXCVAR_GET(keybind_x)},
      {"y", REXCVAR_GET(keybind_y)},
      {"left_shoulder", REXCVAR_GET(keybind_left_shoulder)},
      {"right_shoulder", REXCVAR_GET(keybind_right_shoulder)},
      {"left_trigger", REXCVAR_GET(keybind_left_trigger)},
      {"right_trigger", REXCVAR_GET(keybind_right_trigger)},
      {"back", REXCVAR_GET(keybind_back)},
      {"start", REXCVAR_GET(keybind_start)},
      {"guide", REXCVAR_GET(keybind_guide)},
      {"lstick_press", REXCVAR_GET(keybind_lstick_press)},
      {"rstick_press", REXCVAR_GET(keybind_rstick_press)},
      {"lstick_up", REXCVAR_GET(keybind_lstick_up)},
      {"lstick_down", REXCVAR_GET(keybind_lstick_down)},
      {"lstick_left", REXCVAR_GET(keybind_lstick_left)},
      {"lstick_right", REXCVAR_GET(keybind_lstick_right)},
      {"rstick_up", REXCVAR_GET(keybind_rstick_up)},
      {"rstick_down", REXCVAR_GET(keybind_rstick_down)},
      {"rstick_left", REXCVAR_GET(keybind_rstick_left)},
      {"rstick_right", REXCVAR_GET(keybind_rstick_right)},
      {"dpad_up", REXCVAR_GET(keybind_dpad_up)},
      {"dpad_down", REXCVAR_GET(keybind_dpad_down)},
      {"dpad_left", REXCVAR_GET(keybind_dpad_left)},
      {"dpad_right", REXCVAR_GET(keybind_dpad_right)},
  };
  constexpr const char* kGuideKey = "G";
  for (auto& [name, keys] : binds) {
    if (std::string_view(name) != "guide" || !keys.empty() || HasSetting("keybind_guide")) continue;
    const bool taken = std::any_of(std::begin(binds), std::end(binds), [&](const auto& other) {
      std::string all = "," + other.second + ",";
      std::erase(all, ' ');
      return all.find(std::string(",") + kGuideKey + ",") != std::string::npos;
    });
    if (taken) continue;
    keys = kGuideKey;
    REXCVAR_SET(keybind_guide, keys);
  }
  std::string list;
  for (const auto& [name, keys] : binds) {
    list += fmt::format("{}{}=\"{}\"", list.empty() ? "" : " ", name, keys);
    std::string_view rest = keys;
    while (!rest.empty()) {
      const size_t comma = rest.find(',');
      std::string_view token = rest.substr(0, comma);
      rest = comma == std::string_view::npos ? std::string_view() : rest.substr(comma + 1);
      while (!token.empty() && token.front() == ' ') token.remove_prefix(1);
      while (!token.empty() && token.back() == ' ') token.remove_suffix(1);
      if (token.empty()) continue;
      std::string_view key = token;
      for (;;) {  // the SDK's TakeModifiers
        const size_t plus = key.find('+');
        if (plus == std::string_view::npos || plus == 0) break;
        const std::string_view head = key.substr(0, plus);
        if (head != "Shift" && head != "Ctrl" && head != "Control" && head != "Alt") break;
        key.remove_prefix(plus + 1);
      }
      if (rex::ui::ParseVirtualKey(key) == rex::ui::VirtualKey::kNone) {
        REXLOG_WARN("PGR4 keyboard: keybind_{} \"{}\": no key named \"{}\", never pressed", name,
                    token, key);
      } else if (key == "Shift" || key == "Control" || key == "Alt") {
        REXLOG_WARN("PGR4 keyboard: keybind_{} \"{}\": {} alone, never pressed (a modifier)", name,
                    token, key);
      }
    }
  }
  REXLOG_INFO("PGR4 keyboard: {}; keys: {}",
              REXCVAR_GET(mnk_mode) ? fmt::format("player {} (in place of a controller)",
                                                  REXCVAR_GET(mnk_player))
                                    : std::string("off"),
              list);
}

// --pgr4_unlock_all: every Cool Wall pack unlocked in the signed-in profiles, so every car and
// bike, every city and route, the race modes and the cheats the packs hold. The pack database
// (0x82B58478: +468 its packs, +476 their number, a pack's id at +4) and the profiles (4 of
// 0x22AA0 bytes from 0x82BFE2A8, signed in when +84 is not 0) hold a byte per pack id at +19180,
// 1 when bought (UnlockCurrentPack, sub_825E7030). The bytes are set before the game reads them:
// sub_82504890 (is a pack unlocked in a profile), sub_82504BC0 (the packs' rewards), the garage
// and Cool Wall lists (sub_8259A4F8, sub_825052F0, sub_82604368, sub_82604AA0). The game saves
// them with the profile: they stay unlocked with the setting off.
REXCVAR_DECLARE(bool, pgr4_native_precompile);  // pgr4-native draw.cpp

// The launcher's precompile step (pgr4_app.h): the window hidden, no profile asked.
bool Pgr4Precompiling() { return REXCVAR_GET(pgr4_native_precompile); }

// Local change (22/11/2026, Tazz): a fresh log file at each start. The SDK's file sink appends
// (spdlog's basic_file_sink, truncate off): the development build's run.log had grown to 1.2 GB,
// every start since 16/11 after the others. The launcher's precompile writes its own beside it
// (run_precompile.log), else the game's start, which follows it, would remove its lines. Before the
// SDK opens the file (Pgr4App::OnConfigureLogging); the log_file setting as pgr4.toml or the command
// line gives it.
REXCVAR_DEFINE_BOOL(pgr4_log_fresh, true, "PGR4",
                    "The log file started afresh at each start, the launcher's precompile in its own "
                    "(<name>_precompile) (off: appended to, one file)");
bool Pgr4PcTest();  // pgr4_pc_test.cpp
bool Pgr4WheelSetup();  // pgr4_wheel_setup.cpp
REXCVAR_DECLARE(bool, pgr4_pc_test_choose);
void Pgr4FreshLog(rex::LogConfig& config) {
  const std::string file = REXCVAR_GET(log_file);
  if (file.empty() || !REXCVAR_GET(pgr4_log_fresh)) return;
  // The setting is UTF-8 text (rex::text_path, rex::path_text: utf8_paths, local change 14/12/2026).
  std::filesystem::path path = rex::text_path(file);
  // Local change (29/12/2026): so do the launcher's two runs of its PC test (src/pgr4_pc_test.cpp).
  // Local change (30/12/2026): and the wheel's setting (src/pgr4_wheel_setup.cpp).
  if (Pgr4Precompiling() || Pgr4PcTest() || Pgr4WheelSetup()) {
    std::filesystem::path name = path.stem();
    name += Pgr4Precompiling() ? "_precompile" : Pgr4WheelSetup() ? "_wheel_setup" : REXCVAR_GET(pgr4_pc_test_choose) ? "_pc_test" : "_pc_test_current";
    name += path.extension();
    path = path.parent_path() / name;
    REXCVAR_SET(log_file, rex::path_text(path));
  }
  config.log_file = path;
  std::error_code ec;
  std::filesystem::remove(path, ec);
}
void Pgr4HideWindow(void* hwnd) { ShowWindow(static_cast<HWND>(hwnd), SW_HIDE); }

// Local change (15/11/2026, Tazz): the game starts only from PGR4Launcher, which passes
// --pgr4_launcher=true with the folders it found (the game's, the title update's, the DLC's). Started
// on its own, pgr4.exe opens the launcher beside it and exits before setting anything up: a
// game\ folder beside it would otherwise make the SDK keep the saves in userdata\ beside it,
// apart from the launcher's (Documents\pgr4). The development build (its build folder) may still
// start on its own.
REXCVAR_DEFINE_BOOL(pgr4_launcher, false, "PGR4",
                    "Started by PGR4Launcher (set by the launcher on the command line only)");
// Local change (05/12/2026): read by PGR4Launcher only (its check for a newer release on GitHub,
// with its download and install). Declared here so the settings overlay, which writes pgr4.toml
// again from the known cvars (rex::cvar::SaveConfig), keeps a player's false.
REXCVAR_DEFINE_BOOL(pgr4_launcher_update_check, true, "PGR4",
                    "PGR4Launcher looks for a newer release on GitHub and offers to install it");
// Local change (27/12/2026, docs/plan_en_ligne.md): the online mode's switch, PGR4Launcher's (its
// ONLINE ACCOUNT card and page) and the game's (src/pgr4_online.cpp), read at the start.
REXCVAR_DEFINE_BOOL(pgr4_online, true, "PGR4",
                    "The online mode: PGR4Launcher's ONLINE ACCOUNT and the game's PLAY ONLINE. Off: neither");
// Development builds only (src/pgr4_online.cpp, src/online/test_service.h): two games on one PC.
REXCVAR_DEFINE_INT32(pgr4_online_test, 0, "PGR4",
                     "Development: 1 to 16, plays online with that made-up account, without the server; "
                     "0: the player's own");
REXCVAR_DEFINE_STRING(pgr4_online_service, "", "PGR4",
                      "Development: who carries the online mode, \"epic\" or \"test\" (games on this "
                      "PC only); empty: Epic for the player's account, the test one for a made-up one");
REXCVAR_DEFINE_INT32(pgr4_online_test_protocol, 0, "PGR4",
                     "Development: plays online as a game of another version, with this number");
REXCVAR_DEFINE_INT32(pgr4_online_test_device, -1, "PGR4",
                     "Development: what player 1 is said to play with, 0 a controller, 1 a wheel, 2 the keyboard; "
                     "the tens are its guest's. -1: what is really there");
REXCVAR_DEFINE_STRING(pgr4_online_test_network, "", "PGR4",
                      "Development: the network between two games on one PC, "
                      "\"delay ms,more at most ms,lost %,repeated %\"");
// Local change (27/12/2026): read by PGR4Launcher only, declared here for the same reason.
REXCVAR_DEFINE_BOOL(pgr4_launcher_hide_mouse, true, "PGR4",
                    "PGR4Launcher, a controller connected: the mouse is hidden once still for 3 s");
REXCVAR_DEFINE_BOOL(pgr4_launcher_fit_screen, true, "PGR4",
                    "PGR4Launcher drawn smaller on a screen too small for it at its scale");

bool Pgr4StartedByLauncher() {
  if (REXCVAR_GET(pgr4_launcher)) return true;
  wchar_t exe[MAX_PATH] = {};
  GetModuleFileNameW(nullptr, exe, MAX_PATH);
  const std::filesystem::path dir = std::filesystem::path(exe).parent_path();
#ifdef PGR4_BUILD_DIR
  if (std::error_code ec; std::filesystem::equivalent(dir, PGR4_BUILD_DIR, ec)) return true;
#endif
  const std::filesystem::path launcher = dir / L"PGR4Launcher.exe";
  std::error_code ec;
  if (std::filesystem::is_regular_file(launcher, ec)) {
    std::wstring command = L"\"" + launcher.wstring() + L"\"";
    STARTUPINFOW si = {sizeof(si)};
    PROCESS_INFORMATION pi = {};
    if (CreateProcessW(launcher.c_str(), command.data(), nullptr, nullptr, FALSE, 0, nullptr,
                       dir.c_str(), &si, &pi)) {
      AllowSetForegroundWindow(pi.dwProcessId);
      CloseHandle(pi.hThread);
      CloseHandle(pi.hProcess);
      return false;
    }
  }
  MessageBoxW(nullptr, L"Start the game with PGR4Launcher.exe, beside pgr4.exe.",
              L"PROJECT GOTHAM RACING 4", MB_OK | MB_ICONINFORMATION);
  return false;
}

REXCVAR_DEFINE_BOOL(pgr4_unlock_all, false, "PGR4",
                    "Every Cool Wall pack (cars, bikes, cities, routes, race modes, cheats) "
                    "unlocked in the signed-in profiles, kept in the save");

namespace {

uint32_t LoadU32(const uint8_t* base, uint32_t address) {
  const uint8_t* p = base + address;
  return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3];
}

void UnlockAllPacks(uint8_t* base) {
  if (!REXCVAR_GET(pgr4_unlock_all)) return;
  constexpr uint32_t kPacks = 0x82B58478, kProfiles = 0x82BFE2A8, kProfileSize = 0x22AA0;
  constexpr uint32_t kUnlocked = 19180, kMaxId = 4096;
  const uint32_t count = LoadU32(base, kPacks + 476), packs = LoadU32(base, kPacks + 468);
  if (!count || count > kMaxId || !packs) return;
  static uint32_t logged_mask = 0;
  for (uint32_t slot = 0; slot < 4; ++slot) {
    const uint32_t profile = kProfiles + slot * kProfileSize;
    if (!LoadU32(base, profile + 84)) continue;
    uint32_t newly = 0, max_id = 0;
    for (uint32_t i = 0; i < count; ++i) {
      const uint32_t pack = LoadU32(base, packs + 4 * i);
      if (!pack) continue;
      const uint32_t id = LoadU32(base, pack + 4);
      if (id >= kMaxId) continue;
      max_id = std::max(max_id, id);
      uint8_t& flag = base[profile + kUnlocked + id];
      if (!flag) ++newly;
      flag = 1;
    }
    if (newly && !(logged_mask & (1u << slot))) {
      logged_mask |= 1u << slot;
      REXLOG_INFO("PGR4 unlock all: profile {}: {} of {} packs unlocked (ids up to {})", slot,
                  newly, count, max_id);
    }
  }
}

}  // namespace

REX_EXTERN(__imp__sub_82504890);
REX_HOOK_RAW(sub_82504890) {
  UnlockAllPacks(base);
  __imp__sub_82504890(ctx, base);
}
REX_EXTERN(__imp__sub_82504BC0);
REX_HOOK_RAW(sub_82504BC0) {
  UnlockAllPacks(base);
  __imp__sub_82504BC0(ctx, base);
}
REX_EXTERN(__imp__sub_8259A4F8);
REX_HOOK_RAW(sub_8259A4F8) {
  UnlockAllPacks(base);
  __imp__sub_8259A4F8(ctx, base);
}
REX_EXTERN(__imp__sub_825052F0);
REX_HOOK_RAW(sub_825052F0) {
  UnlockAllPacks(base);
  __imp__sub_825052F0(ctx, base);
}
REX_EXTERN(__imp__sub_82604368);
REX_HOOK_RAW(sub_82604368) {
  UnlockAllPacks(base);
  __imp__sub_82604368(ctx, base);
}
REX_EXTERN(__imp__sub_82604AA0);
REX_HOOK_RAW(sub_82604AA0) {
  UnlockAllPacks(base);
  __imp__sub_82604AA0(ctx, base);
}
