// Project Gotham Racing 4 - ReXGlue recompiled project.
// App class from pgr4-native (MIT, games/pgr4/src/pgr4_recompiled_app.h), named "pgr4" here so
// the settings file is pgr4.toml and the generated code (pgr4_init.h) matches.
#pragma once

#include <rex/input/input_system.h>
#include <rex/rex_app.h>
#include <rex/ui/keybinds.h>

#include "pgr4_wheel.h"
#include "pgr4_wheel_menus.h"
#include "pgr4_wheel_setup.h"
#include "title_launch.h"

// src/pgr4_profile.cpp: the player's gamertag, asked at the first launch.
void Pgr4SetupProfile(rex::Runtime* runtime);
void Pgr4StartOnline(rex::Runtime* runtime);  // src/pgr4_online.cpp
void Pgr4OnlineStop();                          // src/pgr4_online_sessions.cpp
void Pgr4FriendsStop();                         // src/pgr4_online_friends.cpp
void Pgr4BoardsStop();                          // src/pgr4_online_boards.cpp
void Pgr4StartRadios(rex::Runtime* runtime);  // src/pgr4_radios.cpp
void Pgr4StartAchievementNotices(rex::Runtime* runtime);  // src/pgr4_achievement_notice.cpp
// src/pgr4_profile.cpp: the first launch's renderer settings (definition from the screen).
void Pgr4DumpImage();
void Pgr4FirstLaunchConfig();
void Pgr4MigrateSettings();  // src/pgr4_profile.cpp: settings whose defaults changed
void Pgr4LogKeyboard();      // src/pgr4_profile.cpp: the keyboard and its keys, in the log
// src/pgr4_menu.cpp: the game's window brought to the front (the launcher allows it).
void Pgr4BringWindowToFront();
void Pgr4CloseWindow();  // ... closed, as by its close button
void Pgr4FindHdPack();  // src/pgr4_menu.cpp: the HD textures' pack, for GRAPHICS's row
// src/pgr4_profile.cpp: started by the launcher to compile the shaders only.
bool Pgr4Precompiling();
bool Pgr4PcTest();  // src/pgr4_pc_test.cpp: started by the launcher for its test of the PC
void Pgr4PcTestStarts();
void Pgr4PcTestWindow(void* hwnd);  // ... its window: hidden, of the screen's size
// src/pgr4_profile.cpp: the log file started afresh (pgr4_log_fresh), before the SDK opens it.
void Pgr4FreshLog(rex::LogConfig& config);
// src/pgr4_profile.cpp: false (the launcher opened instead) when pgr4.exe was started on its own.
bool Pgr4StartedByLauncher();
// src/pgr4_hooks.cpp: the game's 16:9 made the frame's own aspect (1280 x render height).
void Pgr4ApplyRenderAspect();
void Pgr4HideWindow(void* hwnd);
// src/pgr4_guest_access.cpp (built in pgr4_recomp): which guest memory accesses the recompiled code uses.
void Pgr4LogGuestAccess();

class Pgr4App : public rex::ReXApp {
 public:
  using rex::ReXApp::ReXApp;

  static std::unique_ptr<rex::ui::WindowedApp> Create(rex::ui::WindowedAppContext& ctx) {
    return std::unique_ptr<Pgr4App>(new Pgr4App(ctx, "pgr4", PPCImageConfig));
  }

  // No log file unless one is asked for (log_file in pgr4.toml, or --log_file): without a name for
  // them, the SDK makes no numbered logs beside the executable.
  void OnConfigureLogging(rex::LogConfig& config) override {
    config.app_name.clear();
    Pgr4FreshLog(config);
  }

  // Started on its own (not by PGR4Launcher): the launcher opened, nothing set up, the game exits.
  bool SetupEnvironment() override {
    return Pgr4StartedByLauncher() && rex::ReXApp::SetupEnvironment();
  }

  // Local change (29/12/2026, Tazz: « la manette vibre pendant le test »): the PC test's hidden game opens no
  // controller, only the runtime's silent one (nop): nothing sent to the player's (motors, triggers, a DualSense's
  // coils, played as USB sound whatever the vibration setting), nor read from it (the launcher's B).
  void OnPreSetup(rex::RuntimeConfig& config) override {
    // Local change (30/12/2026): a wheel being set, the wheel alone (src/pgr4_wheel_setup.cpp).
    if (Pgr4WheelSetup() && !Pgr4Precompiling()) {
      rex::cvar::SetFlagByName("pgr4_free_camera", "false");  // F5: it takes the controller
      config.input_factory = Pgr4MakeWheelSetupInput;
      return;
    }
    if (!Pgr4PcTest()) {
      // Local change (30/12/2026): the racing wheels beside the SDK's controllers (src/pgr4_wheel.cpp).
      if (!Pgr4Precompiling()) config.input_factory = Pgr4MakeInput;
      return;
    }
    Pgr4PcTestStarts();
    config.input_factory = [](bool) { return rex::input::CreateDefaultInputSystem(true); };
  }

  // Local change (30/12/2026): a wheel being set, the keyboard is its window's alone: none of the overlays'
  // keys (F2 and F3 are taken there).
  void OnKeyDown(rex::ui::KeyEvent& e) override {
    if (!Pgr4WheelSetup()) {
      // Local change (01/01/2027): the same track from the game's options, which Escape leaves.
      if (Pgr4WheelTrackKey(uint32_t(e.virtual_key()), e.prev_state(), e.is_alt_pressed())) return;
      Pgr4KeyboardGuideKey(uint32_t(e.virtual_key()), e.prev_state(), e.is_shift_pressed(), e.is_ctrl_pressed(),
                           e.is_alt_pressed());
      rex::ui::ProcessKeyEvent(e);  // ReXApp::OnKeyDown
      return;
    }
    if (Pgr4WheelSetupKey(uint32_t(e.virtual_key()), e.prev_state(), e.is_alt_pressed())) Pgr4CloseWindow();
  }

  void OnPostLoadXexImage() override { title_launch::Restore(runtime()); }

  void OnPreLaunchModule() override {
    Pgr4LogGuestAccess();
    // The launcher's precompile step (--pgr4_native_precompile, pgr4-native draw.cpp): the
    // window hidden at once, nothing asked or brought to the front; the process exits once the
    // shaders are compiled.
    if (Pgr4Precompiling()) {
      if (rex::ui::Window* w = window()) Pgr4HideWindow(w->GetNativeWindowHandle());
      return;
    }
    // Local change (29/12/2026): the launcher's test of the PC (src/pgr4_pc_test.cpp): hidden too, and
    // the race drawn as the player's, but no settings written, profile, online account nor radios.
    if (Pgr4PcTest()) {
      if (rex::ui::Window* w = window()) Pgr4PcTestWindow(w->GetNativeWindowHandle());
      Pgr4ApplyRenderAspect();
      Pgr4FindHdPack();
      return;
    }
    // On the UI thread, the window made: the release's title, the mouse cursor hidden after 3 s
    // without motion (shown again when it moves), and the window in front of the launcher.
    if (rex::ui::Window* w = window()) {
      w->SetTitle("PROJECT GOTHAM RACING 4 Edition 2026");
      w->SetCursorAutoHideDelayMs(3000);
      w->SetCursorVisibility(rex::ui::Window::CursorVisibility::kAutoHidden);
    }
    Pgr4BringWindowToFront();
    Pgr4ApplyRenderAspect();
    Pgr4DumpImage();
    Pgr4FirstLaunchConfig();
    Pgr4MigrateSettings();
    Pgr4LogKeyboard();  // local change (10/12/2026)
    Pgr4FindHdPack();   // local change (28/12/2026)
    // Local change (30/12/2026): a wheel being set: the race as the player's, but no profile, online account
    // nor radios.
    if (Pgr4WheelSetup()) return;
    Pgr4SetupProfile(runtime());
    Pgr4StartOnline(runtime());  // local change (27/12/2026): the online account
    Pgr4StartRadios(runtime());  // local change (28/12/2026): the player's own radios
    Pgr4StartAchievementNotices(runtime());  // local change (29/12/2026)
  }

  // Local change (27/12/2026): every end of the program, while the game still runs: the online rooms
  // are left, so that the other players do not wait for this PC.
  bool OnWindowCloseRequested() override {
    if (Pgr4WheelSetup()) AllowSetForegroundWindow(ASFW_ANY);  // local change (30/12/2026): the launcher comes back
    Pgr4WheelsClose();                                         // ... a wheel's motor is let go
    Pgr4FriendsStop();
    Pgr4BoardsStop();
    Pgr4OnlineStop();
    return true;
  }
  void OnShutdown() override {
    Pgr4WheelsClose();  // local change (30/12/2026)
    Pgr4FriendsStop();
    Pgr4BoardsStop();
    Pgr4OnlineStop();
  }

  // The garage's arcade cabinet launches gw.xex.
  void OnGuestThreadExit(rex::system::XThread*) override { title_launch::Continue(runtime()); }

  // The toast is an ImGui dialog, and one registered dialog keeps the presenter on the UI
  // thread's on-request path for the whole session instead of presenting from the guest output
  // thread at once.
  std::unique_ptr<rex::ui::AchievementNotificationDialog> CreateAchievementNotificationDialog()
      override {
    return nullptr;
  }
};
