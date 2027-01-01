// Local addition: the native renderer's settings in the game's own Options menu, on its GRAPHICS
// page.
//
// PGR4's front end is Lua 5.1 (the executable's "UIScript" resource, zlib-compressed files read
// through sub_82883CC0, which finds a file by name, and sub_82883D30, which reads it like fread
// for lua_load). The game's Options\Graphics.lua only shows a test card; here the game gets our
// own page in its place (upscaler, quality mode, frame generation, definition, MSAA, anisotropy;
// the DLSS preset's row E, K, L, M), Lua source generated each time it opens with the current settings, made
// like Options\General.lua (SetupVariableSpinner rows, UIButtons.AddItem/SetSelection).
//
// Saving (A) asks for the screen "Options\PN_<one digit per row>.lua" (the upscaler's page:
// then DLSS's and FSR's own quality, sharpening and frame generation, 17/11/2026): the find hook
// decodes the digits, queues the settings for the renderer (NativeRenderer::QueueSettings), writes pgr4.toml,
// and gives the game the real Options\MainMenu.lua under that name. The rows' texts are our own
// text ids (kTextBase + n) that the text lookup sub_8289B1D0 resolves to UTF-16BE strings in
// guest memory.

#include <windows.h>

#include "hd_pack.h"  // local addition (28/12/2026)
#include "pgr4_hud_frame.h"
#include "pgr4_achievement_notice.h"
#include "pgr4_device_signs.h"
#include "pgr4_online.h"
#include "pgr4_online_boards.h"
#include "pgr4_online_friends.h"
#include "pgr4_online_sessions.h"
#include "pgr4_pad_taunt.h"
#include "pgr4_pc_test.h"
#include "pgr4_radios.h"
#include "pgr4_wheel.h"
#include "pgr4_wheel_setup.h"
#include "native/neural_rendering.h"
#include "native/overlay.h"
#include "native/render_targets.h"
#include "native/renderer.h"
#include "native/streamline.h"
#include "native/xess.h"  // local addition (11/12/2026, branch xe)

#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/input/input.h>
#include <rex/logging.h>
#include <rex/ppc/func.h>
#include <rex/runtime.h>
#include <rex/system/kernel_state.h>
#include <rex/system/util/xdbf_utils.h>
#include <rex/system/xcontent.h>
#include <rex/system/xmemory.h>
#include <rex/ui/image_decode.h>

#include <algorithm>
#include <chrono>
#include <array>
#include <atomic>
#include <bit>
#include <cctype>
#include <cmath>
#include <limits>
#include <utility>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <map>
#include <mutex>
#include <span>
#include <filesystem>
#include <fstream>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <vector>

REXCVAR_DECLARE(bool, pgr4_native_dlss);
REXCVAR_DECLARE(std::string, pgr4_native_dlss_mode);
REXCVAR_DECLARE(std::string, pgr4_native_fsr_mode);  // pgr4-native upscaler.cpp
REXCVAR_DECLARE(std::string, pgr4_native_dlss_preset);
REXCVAR_DECLARE(bool, pgr4_native_dlss_fg);
REXCVAR_DECLARE(int32_t, pgr4_native_dlss_fg_frames);
REXCVAR_DECLARE(int32_t, pgr4_native_xess_fg_frames);  // local addition (13/12/2026)
REXCVAR_DECLARE(bool, pgr4_native_frame_generation);
// Local addition (11/12/2026, branch xe): Intel XeSS (pgr4-native xess.cpp, upscaler.cpp).
REXCVAR_DECLARE(bool, pgr4_native_xess);
REXCVAR_DECLARE(bool, pgr4_native_xess_fg);
REXCVAR_DECLARE(std::string, pgr4_native_xess_mode);
REXCVAR_DECLARE(double, pgr4_native_sharpen_xess);
REXCVAR_DECLARE(int32_t, pgr4_native_resolution_scale);
REXCVAR_DECLARE(int32_t, pgr4_render_height);  // pgr4-native renderer.cpp
REXCVAR_DECLARE(bool, pgr4_split_side_by_side);  // src/pgr4_hooks.cpp (DISPLAY's split screen)
REXCVAR_DECLARE(int32_t, pgr4_native_msaa);
REXCVAR_DECLARE(int32_t, pgr4_native_anisotropy);
REXCVAR_DECLARE(bool, fullscreen);
REXCVAR_DECLARE(bool, fullscreen_exclusive);
REXCVAR_DECLARE(std::string, fullscreen_resolution);
extern bool g_pgr4_race_screen;  // pgr4-native draw.cpp
extern bool g_pgr4_race_loaded;  // pgr4-native draw.cpp: the race's weather read, no screen since
REXCVAR_DECLARE(bool, pgr4_disable_motion_blur);
REXCVAR_DECLARE(int32_t, pgr4_native_present_interval);
REXCVAR_DECLARE(int32_t, pgr4_native_brightness);
REXCVAR_DECLARE(std::string, pgr4_script_dump_dir);
REXCVAR_DECLARE(bool, pgr4_unlock_all);  // src/pgr4_profile.cpp
REXCVAR_DECLARE(int32_t, pgr4_native_fps_limit);
REXCVAR_DECLARE(bool, pgr4_native_gtao);      // pgr4-native scene_effects.cpp
namespace pgr4::native {
REXCVAR_DECLARE(bool, pgr4_native_texture_hd);  // pgr4-native textures.cpp
REXCVAR_DECLARE(std::string, pgr4_native_texture_hd_pack);
}
using pgr4::native::FLAGS_pgr4_native_texture_hd_storage_;
using pgr4::native::FLAGS_pgr4_native_texture_hd_pack_storage_;
REXCVAR_DECLARE(bool, pgr4_menu_hd_needs_pack);  // further on
REXCVAR_DECLARE(bool, pgr4_menu_volumetric_always);  // further on
REXCVAR_DECLARE(bool, pgr4_menu_scale_shaders);      // further on
REXCVAR_DECLARE(bool, pgr4_native_enhanced_reflections);  // pgr4-native shader_replace.cpp
REXCVAR_DECLARE(int32_t, pgr4_native_details);  // pgr4-native tunables.cpp
REXCVAR_DECLARE(bool, pgr4_crowd_all_3d);  // src/pgr4_hooks.cpp
REXCVAR_DECLARE(int32_t, pgr4_native_car_flare);  // pgr4-native shader_replace.cpp
REXCVAR_DECLARE(bool, pgr4_native_volumetric);  // pgr4-native volumetrics.cpp (off by default)
REXCVAR_DECLARE(bool, pgr4_native_volumetric_effects);  // volumetrics.cpp: the launcher's choice
REXCVAR_DECLARE(double, pgr4_native_sharpen_dlss);  // pgr4-native upscaler.cpp
REXCVAR_DECLARE(bool, pgr4_native_dlss5);  // pgr4-native neural_rendering.cpp
REXCVAR_DECLARE(int32_t, pgr4_native_dlss5_preset);
REXCVAR_DECLARE(bool, pgr4_native_dlss5_before_upscale);
REXCVAR_DECLARE(double, pgr4_native_sharpen_fsr);

// pgr4_profile.cpp: Back + Start asked for player 2's sign-out (once), and the sign-out.
bool Pgr4SignOutAsked();
void Pgr4SignOutSecondPlayer();
bool Pgr4P2Probe();  // development: player 2's sign-in and sign-out probe (pgr4_native_capture_dir)
void Pgr4SaveMenuSwitch(const char* key, bool value);  // pgr4_hooks.cpp: a switch kept in pgr4.toml

namespace {

using pgr4::native::NativeRenderer;

// Our text ids: below 2^31 (the scripts pass them as Lua numbers), clear of the ranges the text
// resolvers handle themselves (0x1000-0x7FFE, from 0xFFFFFF9B) and of the .loc files' hashes.
constexpr uint32_t kTextBase = 0x7F5E0000;
constexpr uint32_t kTauntClick = kTextBase + 0x4800;  // the controls' screen's (TauntText), after the levels' names

const char* const kModes[] = {"auto", "dlaa", "quality", "balanced", "performance",
                              "ultra_performance"};
// DLSS Super Resolution's presets offered (pgr4_native_dlss_preset), as kPresetE and the next.
const char* const kDlssPresets[] = {"E", "K", "L", "M"};
const int kMsaa[] = {1, 2, 4, 8};
const int kAniso[] = {1, 2, 4, 8, 16};
// The image format's render heights (pgr4_render_height): 0 the screen's shape, then 1280 x 720
// (16:9), x 800 (16:10), x 548 (21:9), x 360 (32:9).
const int kAspects[] = {0, 720, 800, 548, 360};
const int kBrightLevels[] = {60, 70, 80, 90, 100, 110, 120, 130, 140, 150};

// The page's texts, by id offset.
enum Text : uint32_t {
  kTitle,
  kUpscaler,
  kUpscalerOff,
  kUpscalerDlss,
  kUpscalerFsr,
  kQuality,
  kModeAuto,
  kModeDlaa,
  kModeQuality,
  kModeBalanced,
  kModePerformance,
  kModeUltra,
  kFrameGen,
  kOff,
  kOn,
  kScale,
  kScale1,
  kScale2,
  kScale3,
  kScale4,
  kMsaaRow,
  kMsaa1,
  kMsaa2,
  kMsaa4,
  kMsaa8,
  kAnisoRow,
  kAnisoGame,
  kAniso2,
  kAniso4,
  kAniso8,
  kAniso16,
  kDisplayTitle,
  kDisplayHelp,
  kGraphicsHelp,
  kWindowRow,
  kWindowed,
  kBorderless,
  kFullscreen,
  kBlurRow,
  kBlurOff,
  kBlurOn,
  kFpsRow,
  kFpsDiv1,  // the screen's refresh rate (ScreenHz) over 1 to 4, made at run time
  kFpsDiv2,
  kFpsDiv3,
  kFpsDiv4,
  kFpsLimit30,  // the fixed limits (kFpsLimits)
  kFpsLimit60,
  kFpsLimit90,
  kFpsLimit120,
  kFpsLimit144,
  kFpsLimit165,
  kFpsLimit240,
  kResolutionRow,  // the screen resolution row (ScreenModes)
  kRes0,           // its choices, made at run time
  kRes1,
  kRes2,
  kRes3,
  kRes4,
  kRes5,
  kRes6,
  kRes7,
  kRes8,
  kRes9,
  kFgX2,  // DLSS Multi Frame Generation's multipliers (the dlssfg row)
  kFgX3,
  kFgX4,
  kFgX5,
  kFgX6,
  kMsaaTitle,   // PC DISPLAY's MSAA row
  kDlssFgRow,   // PC DISPLAY's frame generation row: DLSS-G's (an NVIDIA GPU that has it)
  kFsrFgRow,    // or FidelityFX's
  kBrightRow,   // PC DISPLAY's brightness (pgr4_native_brightness), kBrightLevels' percents
  kBright60,
  kBright70,
  kBright80,
  kBright90,
  kBright100,
  kBright110,
  kBright120,
  kBright130,
  kBright140,
  kBright150,
  kVersionTag,  // the title screen's bottom left: the build's version and author
  kQuitTitle,    // the title screen's quit popup (StartScreenQuit)
  kQuitMessage,
  kQuitHint,     // its button help: the B button in the game's markup
  kSystemLinkHelp,  // in place of the game's IDS_OVER_A_SYSTEM_LINK_HELP (kIdsSystemLinkHelp)
  kMultiPlayerHelp,  // in place of the game's IDS_MULTI_PLAYER_HELP (kIdsMultiPlayerHelp)
  kSignOutTitle,     // player 2's sign-out popup (GuiBankLostHost's GlobalUpdate, Pgr4SignOutAsked)
  kSignOutMessage,
  kLocalXenonHelp,    // in place of the game's IDS_LOCAL_XENON_HELP (kIdsLocalXenonHelp)
  kLocalXenonHelpPs,  // the same with a PlayStation controller (its buttons' names)
  kGtaoRow,   // PC DISPLAY's GTAO (pgr4_native_gtao), off / on
  kSharpRow,  // PC GRAPHICS's sharpening, with an upscaler (pgr4_native_sharpen_dlss or _fsr)
  kSharp0,
  kSharp20 = kSharp0 + 20,
  kHdRow,       // GRAPHICS's HD textures (pgr4_native_texture_hd), off / on
  kReflectRow,  // its enhanced effects (pgr4_native_enhanced_reflections), off / on
  kDetailsRow,  // its enhanced details (pgr4_native_details), kDetailOriginal to kDetailUltra, kDetailUltraPlus
  kAoRow,       // its ambient occlusion (pgr4_native_gtao), off / GTAO
  kImageRow,    // its IMAGE AND SMOOTHNESS: the upscaler, A opens its page (kImagePage)
  kImageOpen,   // the same with "(A to configure)" (~~{A}~~: the button's icon), GRAPHICS's row
  kRestartTitle,    // the render scale changed: the popup asking to restart the game
  kRestartMessage,
  kVsyncRow,  // the same word in every language
  kDetailOriginal,  // the enhanced details' choices, the same words too
  kDetailHigh,
  kDetailUltra,
  kAspectRow,   // DISPLAY's image format (pgr4_render_height): AUTO (kModeAuto), then kAspect169..
  kAspect169,   // the formats, the same in every language
  kAspect1610,
  kAspect219,
  kAspect329,
  kVolumetricRow,  // GRAPHICS's volumetric effects (pgr4_native_volumetric), off / on
  // Local change (25/11/2026, Tazz): DISPLAY's split screen (pgr4_split_side_by_side): horizontal
  // (the game's top and bottom halves, the default) / vertical (its hidden left and right ones).
  kSplitRow,
  kSplitHorizontal,
  kSplitVertical,
  kSplitNextRace,  // changed from the pause: it applies from the next race (PN_TellNextRace)
  // Local change (23/11/2026): off / on agreeing with their row in French, Spanish and Italian
  // (kOff and kOn are feminine singular there, la génération d'images, la generación, la
  // generazione): the HD textures feminine plural, the enhanced and volumetric effects masculine
  // plural. Every other language: kOff and kOn (TextIn), the same words on every row.
  kOffFemPlural,
  kOnFemPlural,
  kOffMascPlural,
  kOnMascPlural,
  // Local change (02/12/2026, Tazz): Y deletes the selected photo or replay of the local lists
  // (DeleteContentLua): its button help in place of the game's IDS_CHOOSE_NEW_LOCATION, and the
  // popup's messages (its title the game's IDS_ARE_YOU_SURE).
  kDeleteHint,
  kDeletePhoto,
  kDeleteReplay,
  // Local change (03/12/2026, Tazz): the achievements screen of PGR ON DEMAND (after VIEW PHOTOS):
  // its entry and help, and the status line of a locked / unlocked achievement (the date follows).
  // The entry is Xbox's own name for achievements in each language (Tazz, 04/12/2026), from
  // Microsoft's required terminology for certification (console-certification-terminology,
  // "achievement"), in the plural: the game has none of its own (its IDS_ACHIEVEMENTS is PGR
  // SHOP, and no text of its .loc names Xbox's achievements).
  kAchEntry,
  kAchHelp,
  kAchLocked,
  kAchUnlocked,
  // Local change (04/12/2026, issue 43): the game's Vibration row's ENHANCED and ORIGINAL
  // (VibrationModesLua), in each language agreeing with the game's own word for the row
  // (PGR4GameStrings.loc, 0x847F1451: VIBRACE, VIBRACIÓN, VIBRAZIONE and ВИБРАЦИЯ feminine,
  // WIBRACJE plural).
  kVibEnhanced,
  kVibOriginal,
  // Local change (05/12/2026, Tazz: « retirer le mode arcade de adaptive trigger dans les menus,
  // changer simulation par activé et renommer adaptive trigger par DualSense Effects »): the row's
  // name DUALSENSE EFFECTS in each language (DUALSENSE kept as the name; every glyph checked
  // against the game's own texts of each language, work/loc_dump/check_dualsense_effects.py, all
  // ok), its value OFF agreeing with it (effects: French's, Spanish's and Italian's masculine
  // plural).
  kDsEffectsRow,
  kDsEffectsOff,
  // Local change (06/12/2026 14:30, Tazz: « le menu dualsense effects proposera les presets plutôt
  // que on / off », « sans off »): DualSense Gamepad Assist's presets by its own names in every
  // language, as ORIGINAL, HIGH and ULTRA are (every glyph checked against the game's own texts of
  // each language, work/loc_dump/check_ds_presets.py, all ok).
  kDsPresetBalanced,
  kDsPresetComfort,
  kDsPresetStrong,
  // Local addition (11/12/2026, branch xe): the upscaler's INTEL XESS, the same in every language
  // as NVIDIA DLSS and AMD FSR.
  kUpscalerXess,
  // Local change (20/12/2026): the line of the game's CHEATS menu (OPTIONS) that brings the modes of
  // the game's events into the custom race, and its number.
  kCheatEvents,
  kCheatNumber,
  // Local change (20/12/2026, Tazz: « tu vas mettre ces modifs dans un ultra+ que tu ajouteras au menu »):
  // the enhanced details' fourth choice, the same in every language as ORIGINAL, HIGH and ULTRA.
  kDetailUltraPlus,
  // Local change (20/12/2026, Tazz: « ajoute l'option pour l'activer, désactiver dans le menu dlss »):
  // DLSS 5 (pgr4_native_dlss5), the same word in every language: off, then its two models
  // (pgr4_native_dlss5_preset), the light one (0) and the full one (1, the default).
  kDlss5Row,
  kDlss5Light,
  kDlss5Full,
  // Local change (21/12/2026, Tazz: « tu ajouteras une option on / off après dlss5 dans le menu »):
  // DLSS 5 before the upscale (pgr4_native_dlss5_before_upscale), off / on.
  kDlss5BeforeRow,
  // Local change (20/12/2026, Tazz: « après qualité tu vas ajouter un choix preset »): DLSS Super
  // Resolution's preset, the same in every language.
  kPresetRow,
  kPresetE,
  kPresetK,
  kPresetL,
  kPresetM,
  // Local change (23/12/2026, Tazz: « pour la foule en 3d tu vas ajouter un choix dans la page graphics
  // pour l'activer ou non »): GRAPHICS's crowd in 3D (pgr4_crowd_all_3d), off / on. Named as the other
  // enhanced ones (Tazz: « foule en 3d doit s'appeler foule améliorée dans le menu comme les autres »).
  kCrowd3dRow,
  // Local change (23/12/2026, Tazz: « tu vas ajouter dans graphics un choix pour le flare sous le nom car
  // flare effect [...] full = 1, medium = 0.75 et light = 0.5 », « avec full par défaut », « après foule
  // améliorée »): GRAPHICS's cars' headlights' flares (pgr4_native_car_flare), kDlss5Full, kFlareMedium,
  // kDlss5Light.
  kCarFlareRow,
  kFlareMedium,
  // Local change (27/12/2026, docs/plan_en_ligne.md): the online mode's (pgr4_online.h), in place of the
  // game's texts naming Xbox LIVE, Gold, the Guide button or the console (kOnlineTexts). Every glyph
  // checked against the game's own texts of each language (work/etape2/poser_menu.py, all ok).
  kOnlinePlay,  // Tazz: « "Jouer sur Xbox LIVE" doit devenir "Jouer en Ligne" »
  kOnlinePlayHelp,
  kMultiPlayerOnlineHelp,  // the main menu's MULTIPLAYER, with an account connected
  kOnlineHeader,
  kOnlineNeed,
  kOnlineLost,
  kTooManyProfiles,
  kOnThisPc,
  kProfileWarning,
  kNoNetwork,
  kOnlineScoreboards,  // Tazz: « tu mettras CLASSEMENTS EN LIGNE »
  // Local change (28/12/2026, docs/plan_en_ligne.md, step 8): the leaderboards' and ghosts' texts that
  // name Xbox LIVE, without it.
  kOnlineScoreboard,
  kGettingScoreboard,
  kGhostHelp,
  kGettingTargets,
  kGettingGhost,
  kPartyGaming,  // the same day: the title of the parties' windows
  // Local change (29/12/2026): the volumetric effects turned on without their shaders
  // (PN_AskVolumetric).
  kVolumetricRestart,
  // Local change (30/12/2026, Tazz: « un choix pour afficher ce compteur en vue cockpit »): the race pause's row, in
  // the game's own words where it has them (its row IDS_SPEEDO_HUD, IDS_CAMERA_DASH_ONLY).
  kCockpitGaugeRow,
  // ... and its size (the same day: « le choix de sa taille, qui ira de 50 à 100 % par tranche de 5 % »).
  kCockpitGaugeSizeRow,
  kCockpitGauge50,  // ... to 100%, every 5
  kCockpitGauge100 = kCockpitGauge50 + 10,
  // ... and its place (the same day: « sa position, avec comme choix centre ou droite »).
  kCockpitGaugePlaceRow,
  kCockpitGaugeMiddle,
  kCockpitGaugeRight,
  // Local change (01/01/2027, Tazz): kRestartMessage for the render scale: each has its own shaders (PN_AskRestart).
  kScaleRestart,
  kTextCount
};
// IDS_OVER_A_SYSTEM_LINK_HELP (PGR4UIStrings.loc), the Multiplayer menu's system link line:
// "linked Xbox 360 consoles", here a local network or a VPN.
constexpr uint32_t kIdsSystemLinkHelp = 0x7699B523;
// IDS_LOCAL_XENON_HELP, the Multiplayer menu's split screen line: how player 2 signs in or out
// (Back + Start, pgr4_profile.cpp).
constexpr uint32_t kIdsLocalXenonHelp = 0xBC1CBF62;
// IDS_MULTI_PLAYER_HELP, the main menu's Multiplayer line: Xbox LIVE no longer named.
constexpr uint32_t kIdsMultiPlayerHelp = 0x00B21147;
// The game's texts given ours where the online mode is offered (Pgr4OnlineOffered).
struct OnlineText {
  uint32_t game;
  Text ours;
};
constexpr OnlineText kOnlineTexts[] = {
    {0x930DCDD9, kOnlinePlay},      // IDS_ON_XBOX_LIVE
    {0xB28CD025, kOnlinePlayHelp},  // IDS_ON_XBOX_LIVE_HELP
    {0x89F4A2CC, kOnlineHeader},    // IDS_XBOX_LIVE, the popups' title
    {0x64FD0E03, kOnlineHeader},    // IDS_NEED_GOLD_HEADER
    {0x2FC6D5B0, kOnlineNeed},      // IDS_NEED_GOLD_TEXT
    {0xA96EB367, kOnlineNeed},      // IDS_NETWORK_JOIN_PROFILE_PROBLEM: no account connected (sub_82651418)
    {0x0DA9BCBD, kOnlineLost},      // IDS_NET_CABLE_REMOVED
    {0xB37B7B2C, kTooManyProfiles},  // IDS_TOO_MANY_PROFILES_TEXT
    {0x4F30E2F0, kOnThisPc},        // IDS_LOCAL_XENON
    {0x8A8C9051, kProfileWarning},  // IDS_PROFILE_WARNING
    {0xA697CCB2, kNoNetwork},       // IDS_SYS_LINK_NO_CONNECTION
    {0x2DE85886, kOnlineScoreboards},  // IDS_XBL_SCOREBOARDS
    {0x1E41864F, kOnlineScoreboard},  // IDS_XBOX_LIVE_LEADERBOARD
    {0x4FA53BE0, kGettingScoreboard},  // IDS_GETTING_LEADERBOARD
    {0x2A797387, kGhostHelp},  // IDS_GHOST_XL_HELP
    {0x48D25D38, kGettingTargets},  // IDS_TIME_ATTACK_GETTING_TARGETS
    {0x02345619, kGettingGhost},  // IDS_DOWNLOADING_GHOST_XBOX_LIVE
    {0xCD8B95EE, kPartyGaming},  // IDS_PARTY: the game's own words, Xbox LIVE aside
};
// The texts no language changes.
const char16_t* const kTexts[kTextCount] = {
    nullptr, nullptr, nullptr, u"NVIDIA DLSS", u"AMD FSR", nullptr, nullptr, nullptr, nullptr,
    nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, u"1X (720P)", u"2X (1440P)",
    u"3X (2160P)", u"4X (2880P)", nullptr, u"1X", u"2X", u"4X", u"8X", nullptr, nullptr, u"2X",
    u"4X", u"8X", u"16X", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,
    nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, u"30",
    u"60",    u"90",    u"120",   u"144",   u"165",   u"240",   nullptr, nullptr,
    nullptr,  nullptr,  nullptr,  nullptr,  nullptr,  nullptr,  nullptr, nullptr,
    nullptr,  u"X2",    u"X3",    u"X4",    u"X5",    u"X6",    u"MSAA",
    u"DLSS FRAME GENERATION", u"FSR FRAME GENERATION", nullptr, u"60%", u"70%", u"80%", u"90%",
    u"100%", u"110%", u"120%", u"130%", u"140%", u"150%", u"V2.1 (TAZZ)",
};

// The others, in each of the game's languages (the loc folders' order), every glyph one the game's
// own texts of that language use (its fonts hold no others).
enum Lang : uint32_t { kCz, kDe, kEn, kEs, kFr, kHu, kIt, kJa, kKo, kPl, kRu, kSc, kTc, kLangCount };
constexpr Text kLocalized[] = {kTitle,     kUpscaler,     kUpscalerOff, kQuality,         kModeAuto,
                               kModeDlaa,  kModeQuality,  kModeBalanced, kModePerformance, kModeUltra,
                               kFrameGen,  kOff,          kOn,          kScale,           kMsaaRow,
                               kAnisoRow,  kAnisoGame,    kDisplayTitle, kDisplayHelp,     kGraphicsHelp,
                               kWindowRow, kWindowed,     kBorderless,  kFullscreen,
                               kBlurRow,   kBlurOff,      kBlurOn,      kFpsRow,
                               kQuitTitle, kQuitMessage,  kQuitHint,     kSystemLinkHelp,
                               kMultiPlayerHelp, kResolutionRow, kBrightRow,
                               kSignOutTitle, kSignOutMessage, kLocalXenonHelp,
                               kLocalXenonHelpPs, kSharpRow,
                               kHdRow, kReflectRow, kDetailsRow, kAoRow, kImageRow, kImageOpen,
                               kRestartTitle, kRestartMessage,
                               kAspectRow, kVolumetricRow, kSplitRow, kSplitHorizontal,
                               kSplitVertical, kSplitNextRace, kDeleteHint, kDeletePhoto,
                               kDeleteReplay, kAchEntry, kAchHelp, kAchLocked, kAchUnlocked,
                               kVibEnhanced, kVibOriginal,
                               kOnlinePlay, kOnlinePlayHelp, kMultiPlayerOnlineHelp, kOnlineHeader,
                               kOnlineNeed, kOnlineLost, kTooManyProfiles, kOnThisPc,
                               kProfileWarning, kNoNetwork, kOnlineScoreboards,
                               kOnlineScoreboard, kGettingScoreboard, kGhostHelp,
                               kGettingTargets, kGettingGhost, kPartyGaming};
constexpr size_t kLocalizedCount = std::size(kLocalized);
const char16_t* const kTranslations[kLangCount][kLocalizedCount] = {
    {  // cz
        u"GRAFIKA",
        u"VYHLAZOVÁNÍ HRAN",
        u"MSAA",
        u"KVALITA",
        u"AUTO",
        u"NATIVNÍ (100 %)",
        u"KVALITA",
        u"VYVÁŽENÁ",
        u"VÝKON",
        u"ULTRA VÝKON",
        u"GENEROVÁNÍ SNÍMKŮ",
        u"VYPNUTO",
        u"ZAPNUTO",
        u"ŠKÁLOVÁNÍ ROZLIŠENÍ",
        u"MSAA",
        u"ANIZOTROPIE",
        u"HRA",
        u"ZOBRAZENÍ",
        u"Režim okna, rozlišení, limit snímků/s a jas",
        u"Obraz a plynulost, textury HD, efekty, anizotropie a rozmazání pohybem",
        u"REŽIM OKNA",
        u"V OKNĚ",
        u"BEZ OKRAJŮ",
        u"CELÁ OBRAZOVKA",
        u"ROZMAZÁNÍ POHYBEM",
        u"VYPNUTO",
        u"ZAPNUTO",
        u"LIMIT SNÍMKŮ/S",
        u"UKONČIT HRU",
        u"Opravdu chcete ukončit hru?",
        u"UKONČIT ~~{B}~~",
        u"Hrajte proti ostatním v místní síti (LAN) nebo přes VPN",
        u"Hrajte s ostatními na rozdělené obrazovce nebo v síti (LAN nebo VPN)",
        u"ROZLIŠENÍ OBRAZOVKY",
        u"JAS",
        u"HRÁČ 2",
        u"Odhlásit hráče 2 a vrátit se k jednomu hráči?",
        u"Hráč 2: BACK + START pro přihlášení nebo odhlášení",
        u"Hráč 2: SHARE + OPTIONS pro přihlášení nebo odhlášení",
        u"OSTROST",
        u"TEXTURY HD",
        u"VYLEPŠENÉ EFEKTY",
        u"VYLEPŠENÉ DETAILY",
        u"OKOLNÍ OKLUZE",
        u"OBRAZ A PLYNULOST",
        u"OBRAZ A PLYNULOST (~~{A}~~ PRO NASTAVENÍ )",
        u"RESTARTOVAT HRU",
        u"Toto nastavení vyžaduje restart hry. Restartovat nyní?",
        u"POMĚR STRAN",
        u"OBJEMOVÉ EFEKTY",
        u"ROZDĚLENÁ OBRAZOVKA",
        u"VODOROVNĚ",
        u"SVISLE",
        u"Změna se projeví v příštím závodě.",
        u"~~{Y}~~ ODSTRANIT",
        u"Odstranit tuto fotografii? Tuto akci nelze vrátit.",
        u"Odstranit tento záznam? Tuto akci nelze vrátit.",
        u"HERNÍ ÚSPĚCHY",
        u"Seznam herních úspěchů a jak je získat",
        u"Zatím nezískáno",
        u"Získáno",
        u"VYLEPŠENÁ",
        u"PŮVODNÍ",
        u"HRÁT ONLINE",
        u"Najděte si perfektní soupeře přes internet",
        u"Hrajte s ostatními online, na rozdělené obrazovce nebo v síti (LAN nebo VPN)",
        u"ONLINE",
        u"Chcete-li hrát online, potřebujete účet přihlášený ve spouštěči a připojení k internetu.",
        u"Stav připojení online se změnil. Veškerý neuložený postup byl ztracen.",
        u"V této herní oblasti máte přihlášeno příliš mnoho profilů hráče. Odhlaste přebytečné profily hráče.",
        u"HRÁT NA TOMTO PC",
        u"Upozornění: Pokud změníte svůj profil hráče nebo stav online během hraní hry PGR 4, ztratíte veškerý neuložený postup.",
        u"Tento počítač není připojen k žádné síti. Než začnete hrát přes přímé propojení, zkontrolujte kabel nebo Wi-Fi.",
        u"ŽEBŘÍČKY ONLINE",
        u"ŽEBŘÍČEK ONLINE",
        u"Načítání žebříčku...",
        u"Zvolte jedno z nejlepších stínových vozidel z žebříčků online",
        u"Získávání cílů souboje s časem. ~~/n~~Počkejte prosím...",
        u"Stahování stínového vozidla... Počkejte prosím.",
        u"SKUPINA",
    },
    {  // de
        u"GRAFIK",
        u"KANTENGLÄTTUNG",
        u"MSAA",
        u"QUALITÄT",
        u"AUTO",
        u"NATIV (100 %)",
        u"QUALITÄT",
        u"AUSGEWOGEN",
        u"LEISTUNG",
        u"ULTRA-LEISTUNG",
        u"FRAME-GENERIERUNG",
        u"AUS",
        u"EIN",
        u"AUFLÖSUNGSSKALA",
        u"MSAA",
        u"ANISOTROPIE",
        u"SPIEL",
        u"ANZEIGE",
        u"Fenstermodus, Auflösung, Bildratenlimit und Helligkeit",
        u"Bild und Flüssigkeit, HD-Texturen, Effekte, Anisotropie und Bewegungsunschärfe",
        u"FENSTERMODUS",
        u"FENSTER",
        u"RAHMENLOS",
        u"VOLLBILD",
        u"BEWEGUNGSUNSCHÄRFE",
        u"AUS",
        u"EIN",
        u"BILDRATENLIMIT",
        u"SPIEL BEENDEN",
        u"Möchtest du das Spiel wirklich beenden?",
        u"BEENDEN ~~{B}~~",
        u"Spiele gegen andere über ein lokales Netzwerk (LAN) oder ein VPN",
        u"Spiele mit anderen im geteilten Bildschirm oder über ein Netzwerk (LAN oder VPN)",
        u"BILDSCHIRMAUFLÖSUNG",
        u"HELLIGKEIT",
        u"SPIELER 2",
        u"Spieler 2 abmelden und zu einem Spieler zurückkehren?",
        u"Spieler 2: BACK + START zum An- oder Abmelden",
        u"Spieler 2: SHARE + OPTIONS zum An- oder Abmelden",
        u"SCHÄRFE",
        u"HD-TEXTUREN",
        u"VERBESSERTE EFFEKTE",
        u"VERBESSERTE DETAILS",
        u"UMGEBUNGSVERDECKUNG",
        u"BILD UND FLÜSSIGKEIT",
        u"BILD UND FLÜSSIGKEIT (~~{A}~~ ZUM EINSTELLEN )",
        u"SPIEL NEU STARTEN",
        u"Diese Einstellung erfordert einen Neustart des Spiels. Jetzt neu starten?",
        u"BILDFORMAT",
        u"VOLUMETRISCHE EFFEKTE",
        u"GETEILTER BILDSCHIRM",
        u"HORIZONTAL",
        u"VERTIKAL",
        u"Die Änderung wird ab dem nächsten Rennen wirksam.",
        u"~~{Y}~~ LÖSCHEN",
        u"Dieses Foto löschen? Dies kann nicht rückgängig gemacht werden.",
        u"Diese Wiederholung löschen? Dies kann nicht rückgängig gemacht werden.",
        u"ERFOLGE",
        u"Alle Erfolge und wie man sie freischaltet",
        u"Noch nicht freigeschaltet",
        u"Freigeschaltet am",
        u"VERBESSERT",
        u"ORIGINAL",
        u"ONLINE SPIELEN",
        u"Finde online die perfekten Gegner",
        u"Spiele mit anderen online, im geteilten Bildschirm oder über ein Netzwerk (LAN oder VPN)",
        u"ONLINE",
        u"Um online zu spielen, brauchst du ein im Launcher angemeldetes Konto und eine Internetverbindung.",
        u"Dein Online-Verbindungsstatus hat sich geändert. Nicht gespeicherter Fortschritt ging dabei verloren.",
        u"Für diesen Spielbereich sind zu viele Spielerprofile angemeldet. Bitte melde weitere Profile ab.",
        u"DIESER PC",
        u"Achtung: Durch das Verändern des Spielerprofils oder des Online-Status während PGR 4 gehen nicht gespeicherte Spielfortschritte verloren.",
        u"Dieser PC ist mit keinem Netzwerk verbunden. Überprüfe das Kabel oder das WLAN, bevor du über System Link spielst.",
        u"ONLINE-BESTENLISTEN",
        u"ONLINE-BESTENLISTE",
        u"Bestenliste wird geladen...",
        u"Wählen Sie einen der Top-Geister aus den Online-Bestenlisten.",
        u"'Gegen die Zeit'-Ziele werden heruntergeladen. ~~/n~~Bitte warten...",
        u"Geist wird heruntergeladen... Bitte warten.",
        u"TEAMSPIELE",
    },
    {  // en
        u"GRAPHICS",
        u"ANTI-ALIASING",
        u"MSAA",
        u"QUALITY",
        u"AUTO",
        u"NATIVE (100%)",
        u"QUALITY",
        u"BALANCED",
        u"PERFORMANCE",
        u"ULTRA PERFORMANCE",
        u"FRAME GENERATION",
        u"OFF",
        u"ON",
        u"RESOLUTION SCALE",
        u"MSAA",
        u"ANISOTROPY",
        u"GAME",
        u"DISPLAY",
        u"Window mode, resolution, frame rate limit and brightness",
        u"Image and smoothness, HD textures, effects, anisotropy and motion blur",
        u"WINDOW MODE",
        u"WINDOWED",
        u"BORDERLESS",
        u"FULLSCREEN",
        u"MOTION BLUR",
        u"OFF",
        u"ON",
        u"FRAME RATE LIMIT",
        u"QUIT GAME",
        u"Are you sure you want to quit the game?",
        u"QUIT ~~{B}~~",
        u"Play against others over a local network (LAN) or a VPN",
        u"Play with others in split screen or over a network (LAN or VPN)",
        u"SCREEN RESOLUTION",
        u"BRIGHTNESS",
        u"PLAYER 2",
        u"Sign player 2 out and go back to one player?",
        u"Player 2: BACK + START to sign in or sign out",
        u"Player 2: SHARE + OPTIONS to sign in or sign out",
        u"SHARPNESS",
        u"HD TEXTURES",
        u"ENHANCED EFFECTS",
        u"ENHANCED DETAILS",
        u"AMBIENT OCCLUSION",
        u"IMAGE AND SMOOTHNESS",
        u"IMAGE AND SMOOTHNESS (~~{A}~~ TO CONFIGURE )",
        u"RESTART GAME",
        u"This setting requires restarting the game. Restart now?",
        u"ASPECT RATIO",
        u"VOLUMETRIC EFFECTS",
        u"SPLIT SCREEN",
        u"HORIZONTAL",
        u"VERTICAL",
        u"The change will apply from the next race.",
        u"~~{Y}~~ DELETE",
        u"Delete this photo? This cannot be undone.",
        u"Delete this replay? This cannot be undone.",
        u"ACHIEVEMENTS",
        u"Every achievement and how to unlock it",
        u"Not unlocked yet",
        u"Unlocked on",
        u"ENHANCED",
        u"ORIGINAL",
        u"PLAY ONLINE",
        u"Find the perfect opponents online",
        u"Play with others online, in split screen or over a network (LAN or VPN)",
        u"ONLINE",
        u"To play online, you need an account open in the launcher and an Internet connection.",
        u"Your online connection status has changed. Any unsaved progress has been lost.",
        u"You have too many gamer profiles signed in to play in this game area. Please sign out additional profiles.",
        u"PLAY ON THIS PC",
        u"Warning: Changing your gamer profile or online status while playing PGR 4 will result in the loss of any unsaved progress.",
        u"This PC is not connected to a network. Check its cable or its Wi-Fi before playing over System Link.",
        u"ONLINE LEADERBOARDS",
        u"ONLINE LEADERBOARD",
        u"Getting Leaderboard...",
        u"Choose one of the top ghosts from the online Leaderboards",
        u"Acquiring Time Attack Targets. ~~/n~~One moment please ...",
        u"Downloading Ghost... Please Wait.",
        u"PARTY GAMING",
    },
    {  // es
        u"GRÁFICOS",
        u"ANTIALIASING",
        u"MSAA",
        u"CALIDAD",
        u"AUTO",
        u"NATIVA (100 %)",
        u"CALIDAD",
        u"EQUILIBRADA",
        u"RENDIMIENTO",
        u"ULTRA RENDIMIENTO",
        u"GENERACIÓN DE FOTOGRAMAS",
        u"DESACTIVADA",
        u"ACTIVADA",
        u"ESCALA DE RESOLUCIÓN",
        u"MSAA",
        u"ANISOTROPÍA",
        u"JUEGO",
        u"PANTALLA",
        u"Modo de ventana, resolución, límite de FPS y brillo",
        u"Imagen y fluidez, texturas HD, efectos, anisotropía y desenfoque de movimiento",
        u"MODO DE VENTANA",
        u"VENTANA",
        u"SIN BORDES",
        u"PANTALLA COMPLETA",
        u"DESENFOQUE DE MOVIMIENTO",
        u"DESACTIVADO",
        u"ACTIVADO",
        u"LÍMITE DE FPS",
        u"SALIR DEL JUEGO",
        u"¿Seguro que quieres salir del juego?",
        u"SALIR ~~{B}~~",
        u"Juega contra otros en una red local (LAN) o mediante una VPN",
        u"Juega con otros en pantalla dividida o en red (LAN o VPN)",
        u"RESOLUCIÓN DE PANTALLA",
        u"BRILLO",
        u"JUGADOR 2",
        u"¿Desconectar al jugador 2 y volver a un solo jugador?",
        u"Jugador 2: BACK + START para conectarse o desconectarse",
        u"Jugador 2: SHARE + OPTIONS para conectarse o desconectarse",
        u"NITIDEZ",
        u"TEXTURAS HD",
        u"EFECTOS MEJORADOS",
        u"DETALLES MEJORADOS",
        u"OCLUSIÓN AMBIENTAL",
        u"IMAGEN Y FLUIDEZ",
        u"IMAGEN Y FLUIDEZ (~~{A}~~ PARA CONFIGURAR )",
        u"REINICIAR EL JUEGO",
        u"Este ajuste requiere reiniciar el juego. ¿Reiniciar ahora?",
        u"FORMATO DE IMAGEN",
        u"EFECTOS VOLUMÉTRICOS",
        u"PANTALLA DIVIDIDA",
        u"HORIZONTAL",
        u"VERTICAL",
        u"El cambio se aplicará en la próxima carrera.",
        u"~~{Y}~~ BORRAR",
        u"¿Borrar esta foto? No se podrá recuperar.",
        u"¿Borrar esta repetición? No se podrá recuperar.",
        u"LOGROS",
        u"Todos los logros y cómo conseguirlos",
        u"Aún no conseguido",
        u"Conseguido el",
        u"MEJORADA",
        u"ORIGINAL",
        u"JUGAR EN LÍNEA",
        u"Encuentra a los adversarios perfectos en línea",
        u"Juega con otros en línea, en pantalla dividida o en red (LAN o VPN)",
        u"EN LÍNEA",
        u"Para jugar en línea necesitas una cuenta abierta en el lanzador y una conexión a Internet.",
        u"El estado de tu conexión en línea ha cambiado. Los progresos sin guardar se han perdido.",
        u"Has iniciado sesiones con demasiados perfiles de jugador en esta área de juego. Cierra las sesiones de más perfiles de jugador.",
        u"JUGAR EN ESTE PC",
        u"Atención: Si cambias tu perfil de jugador o tu estado en línea mientras juegas con PGR 4 se perderán todos los progresos sin guardar.",
        u"Este PC no está conectado a ninguna red. Comprueba el cable o la red Wi-Fi antes de jugar el modo Interconexión.",
        u"MARCADORES EN LÍNEA",
        u"MARCADOR EN LÍNEA",
        u"Obteniendo marcador...",
        u"Elige uno de los mejores fantasmas de los marcadores en línea",
        u"Adquiriendo objetivos de Ataque por tiempos. ~~/n~~Un momento...",
        u"Descargando fantasma... Espera.",
        u"JUEGOS EN GRUPO",
    },
    {  // fr
        u"GRAPHISMES",
        u"ANTI-ALIASING",
        u"MSAA",
        u"QUALITÉ",
        u"AUTO",
        u"NATIVE (100 %)",
        u"QUALITÉ",
        u"ÉQUILIBRÉE",
        u"PERFORMANCE",
        u"ULTRA PERFORMANCE",
        u"GÉNÉRATION D'IMAGES",
        u"DÉSACTIVÉE",
        u"ACTIVÉE",
        u"ÉCHELLE DE RÉSOLUTION",
        u"MSAA",
        u"ANISOTROPIE",
        u"JEU",
        u"AFFICHAGE",
        u"Mode d'affichage, résolution, limite d'images/s et luminosité",
        u"Image et fluidité, textures HD, effets, anisotropie et flou de mouvement",
        u"MODE D'AFFICHAGE",
        u"FENÊTRÉ",
        u"SANS BORDURE",
        u"PLEIN ÉCRAN",
        u"FLOU DE MOUVEMENT",
        u"DÉSACTIVÉ",
        u"ACTIVÉ",
        u"LIMITE D'IMAGES/S",
        u"QUITTER LE JEU",
        u"Voulez-vous vraiment quitter le jeu ?",
        u"QUITTER ~~{B}~~",
        u"Jouez contre d'autres joueurs en réseau local (LAN) ou par VPN",
        u"Jouez avec d'autres joueurs en écran partagé ou en réseau (LAN ou VPN)",
        u"RÉSOLUTION D'ÉCRAN",
        u"LUMINOSITÉ",
        u"JOUEUR 2",
        u"Déconnecter le joueur 2 et revenir à un seul joueur ?",
        u"Joueur 2 : BACK + START pour se connecter ou se déconnecter",
        u"Joueur 2 : SHARE + OPTIONS pour se connecter ou se déconnecter",
        u"NETTETÉ",
        u"TEXTURES HD",
        u"EFFETS AMÉLIORÉS",
        u"DÉTAILS AMÉLIORÉS",
        u"OCCLUSION AMBIANTE",
        u"IMAGE ET FLUIDITÉ",
        u"IMAGE ET FLUIDITÉ (~~{A}~~ POUR CONFIGURER )",
        u"REDÉMARRER LE JEU",
        u"Ce réglage nécessite de redémarrer le jeu. Redémarrer maintenant ?",
        u"FORMAT D'IMAGE",
        u"EFFETS VOLUMÉTRIQUES",
        u"ÉCRAN PARTAGÉ",
        u"HORIZONTAL",
        u"VERTICAL",
        u"Le changement s'appliquera à la prochaine course.",
        u"~~{Y}~~ SUPPRIMER",
        u"Supprimer cette photo ? Cette action est définitive.",
        u"Supprimer ce replay ? Cette action est définitive.",
        u"SUCCÈS",
        u"La liste des succès et comment les débloquer",
        u"Pas encore débloqué",
        u"Débloqué le",
        u"AMÉLIORÉE",
        u"ORIGINALE",
        u"JOUER EN LIGNE",
        u"Trouvez des adversaires de taille en ligne",
        u"Jouez avec d'autres joueurs en ligne, en écran partagé ou en réseau (LAN ou VPN)",
        u"EN LIGNE",
        u"Pour jouer en ligne, il faut un compte ouvert dans le lanceur et une connexion Internet.",
        u"Le statut de votre connexion en ligne a changé. Toute progression non sauvegardée a été perdue.",
        u"Vous avez actuellement trop de profils de joueur actifs pour le mode de jeu choisi. Veuillez déconnecter les autres profils.",
        u"SUR CE PC",
        u"Attention : Changer votre profil de joueur ou votre statut en ligne pendant que vous jouez à PGR 4 causera la perte de tous les progrès non enregistrés.",
        u"Ce PC n'est connecté à aucun réseau. Vérifiez son câble ou son Wi-Fi avant de jouer en liaison multiconsole.",
        u"CLASSEMENTS EN LIGNE",
        u"CLASSEMENT EN LIGNE",
        u"Téléchargement du classement...",
        u"Choisissez l'un des meilleurs fantômes des classements en ligne",
        u"Chargement des objectifs du Contre-la-montre. ~~/n~~Veuillez patienter...",
        u"Téléchargement du fantôme en cours... Veuillez patienter.",
        u"PARTIES EN GROUPE",
    },
    {  // hu
        u"GRAFIKA",
        u"ÉLSIMÍTÁS",
        u"MSAA",
        u"MINŐSÉG",
        u"AUTOMATIKUS",
        u"NATÍV (100 %)",
        u"MINŐSÉG",
        u"KIEGYENSÚLYOZOTT",
        u"TELJESÍTMÉNY",
        u"ULTRA TELJESÍTMÉNY",
        u"KÉPKOCKA-GENERÁLÁS",
        u"KI",
        u"BE",
        u"FELBONTÁS SKÁLÁZÁSA",
        u"MSAA",
        u"ANIZOTRÓPIA",
        u"JÁTÉK",
        u"KIJELZŐ",
        u"Ablakmód, felbontás, FPS-korlát és fényerő",
        u"Kép és folyamatosság, HD textúrák, effektek, környezeti árnyékolás, anizotrópia és mozgási elmosódás",
        u"ABLAKMÓD",
        u"ABLAKOS",
        u"KERET NÉLKÜL",
        u"TELJES KÉPERNYŐ",
        u"MOZGÁSI ELMOSÓDÁS",
        u"KI",
        u"BE",
        u"FPS-KORLÁT",
        u"KILÉPÉS A JÁTÉKBÓL",
        u"Biztosan ki szeretnél lépni a játékból?",
        u"KILÉPÉS ~~{B}~~",
        u"Játssz mások ellen helyi hálózaton (LAN) vagy VPN-en keresztül",
        u"Játssz másokkal osztott képernyőn vagy hálózaton (LAN vagy VPN)",
        u"KÉPERNYŐFELBONTÁS",
        u"FÉNYERŐ",
        u"2. JÁTÉKOS",
        u"Kijelentkezteted a 2. játékost, és visszaváltasz egyjátékos módra?",
        u"2. játékos: BACK + START a be- vagy kijelentkezéshez",
        u"2. játékos: SHARE + OPTIONS a be- vagy kijelentkezéshez",
        u"ÉLESSÉG",
        u"HD TEXTÚRÁK",
        u"JAVÍTOTT EFFEKTEK",
        u"JAVÍTOTT RÉSZLETEK",
        u"KÖRNYEZETI ÁRNYÉKOLÁS",
        u"KÉP ÉS FOLYAMATOSSÁG",
        u"KÉP ÉS FOLYAMATOSSÁG (~~{A}~~: BEÁLLÍTÁS )",
        u"JÁTÉK ÚJRAINDÍTÁSA",
        u"Ehhez a beállításhoz újra kell indítani a játékot. Újraindítás most?",
        u"KÉPARÁNY",
        u"VOLUMETRIKUS EFFEKTEK",
        u"OSZTOTT KÉPERNYŐ",
        u"VÍZSZINTES",
        u"FÜGGŐLEGES",
        u"A változás a következő versenytől lép életbe.",
        u"~~{Y}~~ TÖRLÉS",
        u"Törlöd ezt a fotót? A művelet nem vonható vissza.",
        u"Törlöd ezt a visszajátszást? A művelet nem vonható vissza.",
        u"EREDMÉNYEK",
        u"Az összes eredmény és a megszerzésük módja",
        u"Még nincs megszerezve",
        u"Megszerezve:",
        u"JAVÍTOTT",
        u"EREDETI",
        u"JÁTÉK ONLINE",
        u"Találj tökéletes ellenfeleket az interneten",
        u"Játssz másokkal online, osztott képernyőn vagy hálózaton (LAN vagy VPN)",
        u"ONLINE",
        u"Az online játékhoz az indítóban bejelentkezett fiók és internetkapcsolat szükséges.",
        u"Online kapcsolati státuszod megváltozott. Az elmentetlen folyamatok elvesztek.",
        u"Ehhez a játéktípushoz túl sok játékosprofillal jelentkeztél be. Kérjük, hogy a többi játékosprofillal jelentkezz ki.",
        u"JÁTÉK EZEN A PC-N",
        u"Figyelem: Ha PGR 4 játék közben megváltoztatod játékosprofilodat vagy online státuszodat, minden el nem mentett eredményed elvész.",
        u"Ez a PC nem csatlakozik hálózathoz. Ellenőrizd a kábelt vagy a Wi-Fi-t, mielőtt rendszerkapcsolatban játszanál.",
        u"ONLINE TOPLISTÁK",
        u"ONLINE TOPLISTA",
        u"Toplista lekérdezése...",
        u"Csúcs szellemautó választása az online Toplistákról",
        u"Idő elleni verseny – célok letöltése. ~~/n~~Egy pillanat ...",
        u"Szellemautó letöltése... Kis türelmet...",
        u"CSAPATJÁTÉK",
    },
    {  // it
        u"GRAFICA",
        u"ANTIALIASING",
        u"MSAA",
        u"QUALITÀ",
        u"AUTO",
        u"NATIVA (100 %)",
        u"QUALITÀ",
        u"BILANCIATA",
        u"PRESTAZIONI",
        u"ULTRA PRESTAZIONI",
        u"GENERAZIONE FOTOGRAMMI",
        u"DISATTIVATA",
        u"ATTIVATA",
        u"SCALA DI RISOLUZIONE",
        u"MSAA",
        u"ANISOTROPIA",
        u"GIOCO",
        u"SCHERMO",
        u"Modalità finestra, risoluzione, limite FPS e luminosità",
        u"Immagine e fluidità, texture HD, effetti, anisotropia e sfocatura di movimento",
        u"MODALITÀ FINESTRA",
        u"FINESTRA",
        u"SENZA BORDI",
        u"SCHERMO INTERO",
        u"SFOCATURA DI MOVIMENTO",
        u"DISATTIVATA",
        u"ATTIVATA",
        u"LIMITE FPS",
        u"ESCI DAL GIOCO",
        u"Vuoi davvero uscire dal gioco?",
        u"ESCI ~~{B}~~",
        u"Sfida altri giocatori su una rete locale (LAN) o tramite VPN",
        u"Gioca con altri in schermo condiviso o in rete (LAN o VPN)",
        u"RISOLUZIONE SCHERMO",
        u"LUMINOSITÀ",
        u"GIOCATORE 2",
        u"Disconnettere il giocatore 2 e tornare a un solo giocatore?",
        u"Giocatore 2: BACK + START per accedere o uscire",
        u"Giocatore 2: SHARE + OPTIONS per accedere o uscire",
        u"NITIDEZZA",
        u"TEXTURE HD",
        u"EFFETTI MIGLIORATI",
        u"DETTAGLI MIGLIORATI",
        u"OCCLUSIONE AMBIENTALE",
        u"IMMAGINE E FLUIDITÀ",
        u"IMMAGINE E FLUIDITÀ (~~{A}~~ PER CONFIGURARE )",
        u"RIAVVIA IL GIOCO",
        u"Questa impostazione richiede il riavvio del gioco. Riavviare ora?",
        u"FORMATO IMMAGINE",
        u"EFFETTI VOLUMETRICI",
        u"SCHERMO CONDIVISO",
        u"ORIZZONTALE",
        u"VERTICALE",
        u"La modifica verrà applicata dalla prossima gara.",
        u"~~{Y}~~ ELIMINA",
        u"Eliminare questa foto? L'operazione è definitiva.",
        u"Eliminare questo replay? L'operazione è definitiva.",
        u"OBIETTIVI",
        u"Tutti gli obiettivi e come sbloccarli",
        u"Non ancora sbloccato",
        u"Sbloccato il",
        u"MIGLIORATA",
        u"ORIGINALE",
        u"GIOCA ONLINE",
        u"Trova avversari adatti online",
        u"Gioca con altri online, in schermo condiviso o in rete (LAN o VPN)",
        u"ONLINE",
        u"Per giocare online servono un account aperto nel launcher e una connessione a Internet.",
        u"Lo stato della connessione online è cambiato. I progressi non salvati sono persi.",
        u"Il numero di profili giocatore connessi è eccessivo per giocare in quest'area di gioco. Scollega alcuni profili.",
        u"GIOCA SU QUESTO PC",
        u"Attenzione: La modifica del tuo profilo giocatore o del tuo stato online mentre giochi a PGR 4 causa la perdita dei progressi non salvati.",
        u"Questo PC non è connesso a nessuna rete. Controlla il cavo o il Wi-Fi prima di giocare tramite System Link.",
        u"CLASSIFICHE ONLINE",
        u"CLASSIFICA ONLINE",
        u"Caricamento classifica...",
        u"Scegli uno dei migliori fantasmi dalle classifiche online",
        u"Acquisizione obiettivi Sfida al cronometro. ~~/n~~Attendi...",
        u"Download fantasma... Attendi.",
        u"PARTITE IN GRUPPO",
    },
    {  // ja
        u"グラフィック",
        u"アンチエイリアス",
        u"MSAA",
        u"画質",
        u"自動",
        u"ネイティブ (100%)",
        u"クオリティ",
        u"バランス",
        u"パフォーマンス",
        u"ウルトラパフォーマンス",
        u"フレーム生成",
        u"オフ",
        u"オン",
        u"レンダリングスケール",
        u"MSAA",
        u"異方性フィルタリング",
        u"ゲーム",
        u"ディスプレイ",
        u"ウィンドウモード、ディスプレイサイズ、フレームレート上限、輝度",
        u"画質となめらかさ、HDテクスチャ、エフェクト、異方性フィルタリング、モーションブラー",
        u"ウィンドウモード",
        u"ウィンドウ",
        u"ボーダーレス",
        u"フルスクリーン",
        u"モーションブラー",
        u"オフ",
        u"オン",
        u"フレームレート上限",
        u"ゲーム終了",
        u"ゲームを終了しますか?",
        u"終了 ~~{B}~~",
        u"ローカルネットワーク (LAN) または VPN で他のプレイヤーと対戦",
        u"画面分割またはネットワーク (LAN または VPN) で他のプレイヤーと対戦",
        u"ディスプレイサイズ",
        u"輝度",
        u"プレイヤー2",
        u"プレイヤー2をサインアウトして1人プレイに戻りますか?",
        u"プレイヤー2: BACK + START でサインイン/サインアウト",
        u"プレイヤー2: SHARE + OPTIONS でサインイン/サインアウト",
        u"シャープネス",
        u"HDテクスチャ",
        u"高画質エフェクト",
        u"高画質ディテール",
        u"アンビエントオクルージョン",
        u"画質となめらかさ",
        u"画質となめらかさ (~~{A}~~で設定 )",
        u"ゲームをリブート",
        u"この設定はゲームのリブート後に有効になります。今すぐリブートしますか?",
        u"アスペクトレシオ",
        u"ボリューメトリックエフェクト",
        u"画面分割",
        u"上下",
        u"よこ並び",
        u"変更は次のレースから適用されます。",
        u"~~{Y}~~ 削除",
        u"この写真を削除しますか? 元に戻すことはできません。",
        u"このリプレイを削除しますか? 元に戻すことはできません。",
        u"実績",
        u"すべての実績と獲得の条件",
        u"未獲得",
        u"獲得日:",
        u"エンハンス",
        u"オリジナル",
        u"オンラインでプレイ",
        u"オンラインで最適なライバルと対戦",
        u"オンライン、画面分割、ネットワーク (LAN または VPN) で他のプレイヤーと対戦",
        u"オンライン",
        u"オンラインでプレイするには、ランチャーでサインインしたアカウントとインターネット接続が必要です",
        u"オンラインの接続状況が変更されました。保存されていないデータは失われました",
        u"ゲーム エリアにサインインしているゲーマー プロフィールが多すぎます。他のプロフィールからサインアウトしてください",
        u"この PC",
        u"警告: PGR 4 のプレイ中にゲーマー プロフィールまたはオンラインの接続状況を変更すると、保存されていないデータは失われます",
        u"この PC はネットワークに接続されていません。システム リンクでプレイする前に、LAN ケーブルまたは Wi-Fi を確認してください",
        u"オンライン ランキング",
        u"オンライン ランキング",
        u"ランキングを取得中...",
        u"オンライン ランキング上位のゴースト",
        u"タイム アタック目標を取得しています~~/n~~しばらくお待ちください...",
        u"ゴーストをダウンロード中です... しばらくお待ちください",
        u"パーティー ゲーム",
    },
    {  // ko
        u"그래픽",
        u"안티에일리어싱",
        u"MSAA",
        u"품질",
        u"자동",
        u"네이티브 (100%)",
        u"품질",
        u"균형",
        u"성능",
        u"울트라 성능",
        u"프레임 생성",
        u"끄기",
        u"켜기",
        u"해상도 스케일",
        u"MSAA",
        u"비등방성 필터링",
        u"게임",
        u"디스플레이",
        u"창 모드, 화면 해상도, 프레임 제한, 밝기",
        u"화질과 부드러움, HD 질감, 효과, 주변광 음영, 비등방성 필터링, 모션 블러",
        u"창 모드",
        u"창",
        u"테두리 없음",
        u"전체 화면",
        u"모션 블러",
        u"끄기",
        u"켜기",
        u"프레임 제한",
        u"게임 종료",
        u"게임을 종료하시겠습니까?",
        u"종료 ~~{B}~~",
        u"로컬 네트워크(LAN) 또는 VPN으로 다른 플레이어와 대전합니다.",
        u"화면 분할 또는 네트워크(LAN 또는 VPN)로 다른 플레이어와 함께 플레이합니다.",
        u"화면 해상도",
        u"밝기",
        u"플레이어 2",
        u"플레이어 2를 로그아웃하고 1인 플레이로 돌아가시겠습니까?",
        u"플레이어 2: BACK + START로 로그인/로그아웃",
        u"플레이어 2: SHARE + OPTIONS로 로그인/로그아웃",
        u"선명도",
        u"HD 질감",
        u"향상된 효과",
        u"향상된 디테일",
        u"주변광 음영",
        u"화질과 부드러움",
        u"화질과 부드러움 (~~{A}~~로 설정 )",
        u"게임 다시 시작",
        u"이 설정을 적용하려면 게임을 다시 시작해야 합니다. 지금 다시 시작하시겠습니까?",
        u"화면비",
        u"체적 효과",
        u"화면 분할",
        u"상하",
        u"좌우",
        u"변경 사항은 다음 레이스부터 적용됩니다.",
        u"~~{Y}~~ 삭제",
        u"이 사진을 삭제하시겠습니까? 되돌릴 수 없습니다.",
        u"이 리플레이를 삭제하시겠습니까? 되돌릴 수 없습니다.",
        u"도전 과제",
        u"모든 도전 과제와 달성 방법",
        u"아직 달성하지 않음",
        u"달성일:",
        u"향상됨",
        u"오리지널",
        u"온라인 레이스",
        u"온라인에서 가장 알맞은 상대를 검색합니다.",
        u"온라인, 화면 분할 또는 네트워크(LAN 또는 VPN)로 다른 플레이어와 함께 플레이합니다.",
        u"온라인",
        u"온라인으로 플레이하려면 런처에서 로그인한 계정과 인터넷 연결이 필요합니다.",
        u"온라인 연결상태가 변경되었습니다. 저장하지 않은 진행 내용은 잃게 됩니다.",
        u"로그인된 게이머 프로필이 너무 많으므로 게임을 실행할 수 없습니다. 다른 게이머 프로필은 로그아웃하십시오.",
        u"오프라인 레이스",
        u"경고: PGR 4를 플레이 중에 게이머 프로필이나 온라인 정보를 변경하면 저장하지 않은 진행 내용은 잃게 됩니다.",
        u"이 PC가 네트워크에 연결되어 있지 않습니다. 시스템 연결로 플레이하기 전에 케이블이나 Wi-Fi를 확인하십시오.",
        u"온라인 순위표",
        u"온라인 순위표",
        u"순위표를 불러오는 중입니다.",
        u"온라인 순위표에서 상위권 고스트를 선택합니다 .",
        u"타임 어택 목표를 가져오는 중입니다. 잠시 기다려 주십시오 .",
        u"고스트를 다운로드하는 중입니다. 잠시 기다려 주십시오 .",
        u"파티 게임",
    },
    {  // pl
        u"GRAFIKA",
        u"WYGŁADZANIE KRAWĘDZI",
        u"MSAA",
        u"JAKOŚĆ",
        u"AUTO",
        u"NATYWNA (100 %)",
        u"JAKOŚĆ",
        u"ZRÓWNOWAŻONA",
        u"WYDAJNOŚĆ",
        u"ULTRA WYDAJNOŚĆ",
        u"GENEROWANIE KLATEK",
        u"WYŁ.",
        u"WŁ.",
        u"SKALA ROZDZIELCZOŚCI",
        u"MSAA",
        u"ANIZOTROPIA",
        u"GRA",
        u"EKRAN",
        u"Tryb okna, rozdzielczość, limit klatek/s i jasność",
        u"Obraz i płynność, tekstury HD, efekty, anizotropia i rozmycie ruchu",
        u"TRYB OKNA",
        u"OKNO",
        u"BEZ RAMEK",
        u"PEŁNY EKRAN",
        u"ROZMYCIE RUCHU",
        u"WYŁ.",
        u"WŁ.",
        u"LIMIT KLATEK/S",
        u"WYJDŹ Z GRY",
        u"Czy na pewno chcesz wyjść z gry?",
        u"WYJDŹ ~~{B}~~",
        u"Graj z innymi w sieci lokalnej (LAN) lub przez VPN",
        u"Graj z innymi na podzielonym ekranie lub w sieci (LAN lub VPN)",
        u"ROZDZIELCZOŚĆ EKRANU",
        u"JASNOŚĆ",
        u"GRACZ 2",
        u"Wylogować gracza 2 i wrócić do jednego gracza?",
        u"Gracz 2: BACK + START, aby się zalogować lub wylogować",
        u"Gracz 2: SHARE + OPTIONS, aby się zalogować lub wylogować",
        u"OSTROŚĆ",
        u"TEKSTURY HD",
        u"ULEPSZONE EFEKTY",
        u"ULEPSZONE DETALE",
        u"OKLUZJA OTOCZENIA",
        u"OBRAZ I PŁYNNOŚĆ",
        u"OBRAZ I PŁYNNOŚĆ (~~{A}~~, ABY USTAWIĆ )",
        u"URUCHOM GRĘ PONOWNIE",
        u"To ustawienie wymaga ponownego uruchomienia gry. Uruchomić ponownie teraz?",
        u"PROPORCJE OBRAZU",
        u"EFEKTY WOLUMETRYCZNE",
        u"PODZIELONY EKRAN",
        u"POZIOMO",
        u"PIONOWO",
        u"Zmiana zostanie zastosowana od następnego wyścigu.",
        u"~~{Y}~~ USUŃ",
        u"Usunąć to zdjęcie? Tej operacji nie można cofnąć.",
        u"Usunąć tę powtórkę? Tej operacji nie można cofnąć.",
        u"OSIĄGNIĘCIA",
        u"Wszystkie osiągnięcia i sposób ich zdobycia",
        u"Jeszcze nie zdobyte",
        u"Zdobyto",
        u"ULEPSZONE",
        u"ORYGINALNE",
        u"GRAJ ONLINE",
        u"Znajdź idealnych przeciwników przez Internet",
        u"Graj z innymi online, na podzielonym ekranie lub w sieci (LAN lub VPN)",
        u"ONLINE",
        u"Aby grać online, potrzebujesz konta zalogowanego w programie startowym i połączenia z Internetem.",
        u"Status połączenia online uległ zmianie. Wszelkie niezapisane zmiany zostały utracone.",
        u"Masz za dużo zalogowanych profilów graczy, by móc grać w tym obszarze gry. Wyloguj dodatkowe profile graczy.",
        u"GRAJ NA TYM PC",
        u"Uwaga: Zmiana profilu gracza lub statusu online podczas gry w PGR 4 spowoduje utratę wszelkich niezapisanych postępów.",
        u"Ten komputer nie jest podłączony do żadnej sieci. Sprawdź kabel lub Wi-Fi, zanim rozpoczniesz grę przez połączenie systemowe.",
        u"RANKINGI ONLINE",
        u"RANKING ONLINE",
        u"Pozyskiwanie Rankingu...",
        u"Wybierz jeden z najlepszych fantomów online",
        u"Pozyskiwanie czasówek. ~~/n~~Jedną chwilę...",
        u"Pobieranie fantomu... Proszę czekać.",
        u"GRY DRUŻYNOWE",
    },
    {  // ru
        u"ГРАФИКА",
        u"СГЛАЖИВАНИЕ",
        u"MSAA",
        u"КАЧЕСТВО",
        u"АВТО",
        u"НАТИВНОЕ (100 %)",
        u"КАЧЕСТВО",
        u"БАЛАНС",
        u"ПРОИЗВОДИТЕЛЬНОСТЬ",
        u"УЛЬТРАПРОИЗВОДИТЕЛЬНОСТЬ",
        u"ГЕНЕРАЦИЯ КАДРОВ",
        u"ВЫКЛ.",
        u"ВКЛ.",
        u"МАСШТАБ РАЗРЕШЕНИЯ",
        u"MSAA",
        u"АНИЗОТРОПИЯ",
        u"ИГРА",
        u"ЭКРАН",
        u"Режим окна, разрешение, ограничение FPS и яркость",
        u"Изображение и плавность, HD-текстуры, эффекты, анизотропия и размытие в движении",
        u"РЕЖИМ ОКНА",
        u"В ОКНЕ",
        u"БЕЗ РАМКИ",
        u"ПОЛНЫЙ ЭКРАН",
        u"РАЗМЫТИЕ В ДВИЖЕНИИ",
        u"ВЫКЛ.",
        u"ВКЛ.",
        u"ОГРАНИЧЕНИЕ FPS",
        u"ВЫХОД ИЗ ИГРЫ",
        u"Вы действительно хотите выйти из игры?",
        u"ВЫХОД ~~{B}~~",
        u"Играйте с другими по локальной сети (LAN) или через VPN",
        u"Играйте с другими на разделенном экране или по сети (LAN или VPN)",
        u"РАЗРЕШЕНИЕ ЭКРАНА",
        u"ЯРКОСТЬ",
        u"ИГРОК 2",
        u"Выйти из профиля игрока 2 и вернуться к одному игроку?",
        u"Игрок 2: BACK + START — вход или выход из профиля",
        u"Игрок 2: SHARE + OPTIONS — вход или выход из профиля",
        u"РЕЗКОСТЬ",
        u"HD-ТЕКСТУРЫ",
        u"УЛУЧШЕННЫЕ ЭФФЕКТЫ",
        u"УЛУЧШЕННЫЕ ДЕТАЛИ",
        u"ФОНОВОЕ ЗАТЕНЕНИЕ",
        u"ИЗОБРАЖЕНИЕ И ПЛАВНОСТЬ",
        u"ИЗОБРАЖЕНИЕ И ПЛАВНОСТЬ (~~{A}~~: НАСТРОЙКА )",
        u"ПЕРЕЗАПУСК ИГРЫ",
        u"Для этого параметра нужно перезапустить игру. Перезапустить сейчас?",
        u"ФОРМАТ ЭКРАНА",
        u"ОБЪЕМНЫЕ ЭФФЕКТЫ",
        u"РАЗДЕЛЕННЫЙ ЭКРАН",
        u"ГОРИЗОНТАЛЬНО",
        u"ВЕРТИКАЛЬНО",
        u"Изменение вступит в силу со следующей гонки.",
        u"~~{Y}~~ УДАЛИТЬ",
        u"Удалить эту фотографию? Это действие нельзя отменить.",
        u"Удалить этот повтор? Это действие нельзя отменить.",
        u"ДОСТИЖЕНИЯ",
        u"Все достижения и способы их получения",
        u"Ещё не получено",
        u"Получено",
        u"УЛУЧШЕННАЯ",
        u"ОРИГИНАЛЬНАЯ",
        u"ИГРАТЬ ОНЛАЙН",
        u"Найдите идеальных соперников онлайн",
        u"Играйте с другими онлайн, на разделенном экране или по сети (LAN или VPN)",
        u"ОНЛАЙН",
        u"Для игры онлайн нужны учетная запись, открытая в лаунчере, и подключение к Интернету.",
        u"Состояние сетевого соединения изменено. Любое несохраненное прохождение было утеряно.",
        u"Для игры в этой зоне слишком много активных профилей игроков. Выйдите из лишних профилей игроков.",
        u"ИГРАТЬ НА ЭТОМ ПК",
        u"Внимание! Изменение вашего профиля игрока или сетевого статуса во время игры в PGR 4 приведёт к потере несохранённых данных.",
        u"Этот компьютер не подключен к сети. Проверьте кабель или Wi-Fi перед игрой по связи между консолями.",
        u"СПИСКИ ЛИДЕРОВ ОНЛАЙН",
        u"СПИСОК ЛИДЕРОВ ОНЛАЙН",
        u"Загрузка списка лидеров...",
        u"Выберите один из наилучших призраков из списков лидеров онлайн",
        u"Загрузка трасс для заезда на время. ~~/n~~Подождите...",
        u"Загрузка призрака... Подождите.",
        u"КОМАНДА",
    },
    {  // sc
        u"图形",
        u"ANTI-ALIASING",
        u"MSAA",
        u"质量",
        u"自动",
        u"原生（100%）",
        u"质量",
        u"平衡",
        u"性能",
        u"超级性能",
        u"图像生成",
        u"关",
        u"开",
        u"图像尺寸",
        u"MSAA",
        u"各向异性过滤",
        u"游戏",
        u"显示",
        u"窗口模式、显示尺寸、每秒图像上限与亮度",
        u"图像与顺滑度、高清材质、效果、各向异性过滤与动态模糊",
        u"窗口模式",
        u"窗口",
        u"无边框",
        u"全屏",
        u"动态模糊",
        u"关",
        u"开",
        u"每秒图像上限",
        u"退出游戏",
        u"确定要退出游戏吗?",
        u"退出 ~~{B}~~",
        u"通过局域网 (LAN) 或 VPN 与其他玩家对战",
        u"通过分屏或网络 (LAN 或 VPN) 与其他玩家对战",
        u"显示尺寸",
        u"亮度",
        u"玩家 2",
        u"要注销玩家 2 并返回单人游戏吗?",
        u"玩家 2：按 BACK + START 登录或注销",
        u"玩家 2：按 SHARE + OPTIONS 登录或注销",
        u"锐化",
        u"高清材质",
        u"增强效果",
        u"增强细节",
        u"环境光阴影",
        u"图像与顺滑度",
        u"图像与顺滑度 (~~{A}~~ 设置 )",
        u"重新启动游戏",
        u"此设置需要重新启动游戏。现在重新启动吗?",
        u"屏幕比例",
        u"体积效果",
        u"分屏",
        u"上下",
        u"左右",
        u"更改将从下一场比赛开始生效。",
        u"~~{Y}~~ 删除",
        u"删除这张照片吗? 删除后将无法找回。",
        u"删除这段回放吗? 删除后将无法找回。",
        u"成就",
        u"所有成就及其解锁方法",
        u"尚未解锁",
        u"解锁日期：",
        u"增强",
        u"原版",
        u"在线游戏",
        u"在线寻找最适合您的对手",
        u"通过在线、分屏或网络 (LAN 或 VPN) 与其他玩家对战",
        u"在线",
        u"要在线游戏，您需要在启动程序中登录帐户并连接网络。",
        u"在线连接状态已更改。任何未保存的内容都已丢失。",
        u"在此游戏区域中，您登录的玩家档案过多，以至于无法进行游戏。请注销其他档案。",
        u"在本 PC 上玩游戏",
        u"警告 ：PGR 4 游戏过程中更改您的玩家档案或在线状态，将导致任何未保存的进度丢失。",
        u"本 PC 没有连接到网络。通过系统互联进行游戏之前，请确认网线或 Wi-Fi 已连接。",
        u"在线排行榜",
        u"在线排行榜",
        u"正在读取排行榜...",
        u"从在线排行榜选择一辆顶级参照车",
        u"正在获取计时赛目标。~~/n~~请稍候...",
        u"正在下载参照车... ~~/n~~请稍候。",
        u"派对游戏",
    },
    {  // tc
        u"視訊",
        u"ANTI-ALIASING",
        u"MSAA",
        u"畫面等級",
        u"自動",
        u"完整 (100%)",
        u"畫面優先",
        u"平衡",
        u"效能",
        u"超高效能",
        u"畫格生成",
        u"關閉",
        u"開啟",
        u"影像大小",
        u"MSAA",
        u"非等向性",
        u"遊戲",
        u"顯示",
        u"視窗模式、顯示大小、畫格率上限與亮度",
        u"畫質與流暢度、高畫質材質、效果、非等向性過濾與動態模糊",
        u"顯示模式",
        u"非全螢幕",
        u"BORDERLESS",
        u"全螢幕",
        u"動態模糊",
        u"關閉",
        u"開啟",
        u"畫格率上限",
        u"離開遊戲",
        u"確定要離開遊戲嗎？",
        u"離開 ~~{B}~~",
        u"透過區域網路 (LAN) 或 VPN 與其他車手競速",
        u"透過分割畫面或網路 (LAN 或 VPN) 與其他車手競速",
        u"顯示大小",
        u"亮度",
        u"玩家 2",
        u"要登出玩家 2 並返回單人遊戲嗎？",
        u"玩家 2：按 BACK + START 登入或登出",
        u"玩家 2：按 SHARE + OPTIONS 登入或登出",
        u"SHARPNESS",
        u"HD TEXTURES",
        u"增強效果",
        u"增強細節",
        u"環境光影",
        u"畫面與流暢度",
        u"畫面與流暢度 (~~{A}~~ 設定 )",
        u"重新啟動遊戲",
        u"此設定必須重新啟動遊戲才能生效。現在重新啟動嗎？",
        u"畫面比例",
        u"體積效果",
        u"分割畫面",
        u"上下",
        u"左右",
        u"變更將從下一場比賽開始生效。",
        u"~~{Y}~~ 刪除",
        u"刪除這張照片嗎？此操作無法復原。",
        u"刪除這段重播嗎？此操作無法復原。",
        u"成就",
        u"所有成就及其解鎖方法",
        u"尚未解鎖",
        u"解鎖日期：",
        u"增強",
        u"經典",
        u"線上遊戲",
        u"在線上尋找最合適的對手",
        u"透過線上、分割畫面或網路 (LAN 或 VPN) 與其他車手競速",
        u"線上",
        u"要玩線上遊戲，請先在啟動程式登入帳號並連上網路。",
        u"您的線上連線狀態已改變，所有未儲存的進度已遺失。",
        u"有太多的玩家設定檔登入，請登出多餘的設定檔。",
        u"單機多人",
        u"警告：在進行 PGR 4 遊戲時，變更玩家設定檔或線上連線狀態，會造成任何尚未儲存的進度遺失。",
        u"這部 PC 沒有連上網路。在玩系統連線遊戲前，請確認網路線或 Wi-Fi 有接妥。",
        u"線上排行榜",
        u"線上排行榜",
        u"取得排行榜資料中...",
        u"選擇線上排行榜中最頂尖的幽靈車",
        u"取得計時賽目標時間中。~~/n~~請稍候...",
        u"下載幽靈車中，請稍候...",
        u"組隊遊戲",
    },
};

// IDS_GRAPHICS in each language, then IDS_OPTIONS for the three that share GRAFIKA: how the text
// lookup tells the game's language.
constexpr uint32_t kIdsGraphicsText = 0x249A8385;
constexpr uint32_t kIdsOptionsText = 0xE34ABAC1;
const char16_t* const kGraphicsNames[kLangCount] = {
    u"GRAFIKA", u"GRAFIK",   u"GRAPHICS", u"GRÁFICOS", u"GRAPHISMES", u"GRAFIKA", u"GRAFICA",
    u"グラフィック", u"그래픽", u"GRAFIKA", u"ГРАФИКА", u"图形", u"視訊",
};
const char16_t* const kOptionsNames[kLangCount] = {
    u"MOŽNOSTI", nullptr, nullptr, nullptr, nullptr, u"OPCIÓK", nullptr,
    nullptr,     nullptr, u"OPCJE", nullptr, nullptr, nullptr,
};

// The refresh rate of the screen showing the game (the foreground window's monitor's current
// mode), the frame rate row's last choice; 60 if unknown.
int ScreenHz() {
  HMONITOR monitor = MonitorFromWindow(GetForegroundWindow(), MONITOR_DEFAULTTOPRIMARY);
  MONITORINFOEXW info = {};
  info.cbSize = sizeof(info);
  DEVMODEW mode = {};
  mode.dmSize = sizeof(mode);
  if (!GetMonitorInfoW(monitor, &info) ||
      !EnumDisplaySettingsW(info.szDevice, ENUM_CURRENT_SETTINGS, &mode) ||
      mode.dmDisplayFrequency < 24) {
    return 60;
  }
  const int hz = int(mode.dmDisplayFrequency);
  constexpr int kRates[] = {60, 72, 75, 90, 100, 120, 144, 165, 170, 175, 180, 200, 240, 280, 360};
  for (int rate : kRates)
    if (hz + 1 == rate) return rate;
  return hz;
}

// The frame rate row's choices, the slowest first. The screen's rate over 1 to 4 of its refreshes
// per frame (at least 30 FPS; pgr4_native_present_interval is that count): exact fractions of the
// refresh, each frame shown for as many refreshes, smooth on any screen, with or without variable
// refresh. And fixed limits below the screen's rate, by a sleep (pgr4_native_fps_limit, the
// interval 1), but those 5 % or less from a fraction: without variable refresh, a rate between two
// fractions (120 on a 165 Hz screen) shows frames for 1 or 2 refreshes in turn, a steady judder.
// At most 10 (the page saves each row's choice as one digit).
struct FpsChoice {
  int interval, limit;  // limit 0: the screen's rate over interval
  bool operator==(const FpsChoice&) const = default;
};
constexpr Text kFpsTexts[] = {kFpsDiv1, kFpsDiv2, kFpsDiv3, kFpsDiv4};
constexpr int kFpsLimits[] = {30, 60, 90, 120, 144, 165, 240};
std::atomic<int> g_screen_hz{60};
// The screen resolution row's choices: the modes of the game's monitor (EnumDisplaySettings), at
// least 1280x720 and wider than high, the smallest first; at most 10, the largest kept (one digit
// per row), the desktop's among them. Exclusive fullscreen's mode (the SDK's
// fullscreen_resolution, empty for the desktop's); borderless is the desktop's own.
struct ScreenMode {
  int width = 0, height = 0;
  bool operator==(const ScreenMode&) const = default;
};
std::mutex g_modes_mutex;
std::vector<ScreenMode> g_modes;  // ScreenModes' last, for its texts
bool GameMonitor(MONITORINFOEXW& info) {
  HMONITOR monitor = MonitorFromWindow(GetForegroundWindow(), MONITOR_DEFAULTTOPRIMARY);
  info = {};
  info.cbSize = sizeof(info);
  return GetMonitorInfoW(monitor, &info) != 0;
}
// The desktop's mode (the registry's: the current one is exclusive fullscreen's while it shows).
ScreenMode DesktopMode() {
  MONITORINFOEXW info;
  DEVMODEW mode = {};
  mode.dmSize = sizeof(mode);
  if (GameMonitor(info) && EnumDisplaySettingsW(info.szDevice, ENUM_REGISTRY_SETTINGS, &mode))
    return {int(mode.dmPelsWidth), int(mode.dmPelsHeight)};
  return {int(info.rcMonitor.right - info.rcMonitor.left),
          int(info.rcMonitor.bottom - info.rcMonitor.top)};
}
std::vector<ScreenMode> ScreenModes() {
  // Enumerated again after two seconds only: a page asks for them several times as it is made, and
  // the monitor's hundreds of modes took a moment each time (the page opened with a hitch).
  static std::chrono::steady_clock::time_point last;
  const auto now = std::chrono::steady_clock::now();
  {
    std::lock_guard<std::mutex> lock(g_modes_mutex);
    if (!g_modes.empty() && now - last < std::chrono::seconds(2)) return g_modes;
  }
  last = now;
  std::vector<ScreenMode> modes;
  MONITORINFOEXW info;
  if (GameMonitor(info)) {
    DEVMODEW mode = {};
    mode.dmSize = sizeof(mode);
    for (DWORD i = 0; EnumDisplaySettingsW(info.szDevice, i, &mode); ++i) {
      const ScreenMode m{int(mode.dmPelsWidth), int(mode.dmPelsHeight)};
      if (m.width >= 1280 && m.height >= 720 && m.width > m.height &&
          std::find(modes.begin(), modes.end(), m) == modes.end())
        modes.push_back(m);
    }
  }
  const ScreenMode desktop = DesktopMode();
  if (std::find(modes.begin(), modes.end(), desktop) == modes.end()) modes.push_back(desktop);
  std::sort(modes.begin(), modes.end(), [](const ScreenMode& a, const ScreenMode& b) {
    return a.width * a.height != b.width * b.height ? a.width * a.height < b.width * b.height
                                                    : a.width < b.width;
  });
  // The ten largest, the desktop's among them (local change, 17/11/2026: with ten larger ones it
  // was dropped, and the page showed and saved the largest instead).
  while (modes.size() > 10)
    modes.erase(modes.begin() + (modes.front() == desktop && modes.size() > 1 ? 1 : 0));
  std::lock_guard<std::mutex> lock(g_modes_mutex);
  g_modes = modes;
  return modes;
}
bool IsResText(Text t) { return t >= kRes0 && t <= kRes9; }
ScreenMode ResMode(Text t) {
  std::lock_guard<std::mutex> lock(g_modes_mutex);
  const size_t i = size_t(t - kRes0);
  return i < g_modes.size() ? g_modes[i] : ScreenMode{};
}
std::string ModeName(const ScreenMode& m) {
  return std::to_string(m.width) + "x" + std::to_string(m.height);
}
// fullscreen_resolution's mode, the desktop's if empty or unreadable.
ScreenMode ChosenMode() {
  ScreenMode m;
  if (std::sscanf(REXCVAR_GET(fullscreen_resolution).c_str(), "%dx%d", &m.width, &m.height) == 2 &&
      m.width > 0 && m.height > 0)
    return m;
  return DesktopMode();
}
std::u16string g_res_text[10];

int FpsRate(const FpsChoice& c, int hz) {
  return c.limit ? c.limit : (hz + c.interval / 2) / c.interval;
}
std::vector<FpsChoice> FpsChoices() {
  const int hz = g_screen_hz = ScreenHz();
  std::vector<FpsChoice> choices;
  for (int n = 4; n >= 1; --n)
    if (n == 1 || hz / n >= 30) choices.push_back({n, 0});
  const size_t fractions = choices.size();
  for (int limit : kFpsLimits) {
    bool close = limit >= hz;
    for (size_t i = 0; i < fractions; ++i)
      close |= std::abs(FpsRate(choices[i], hz) - limit) * 20 <= limit;
    if (!close) choices.push_back({1, limit});
  }
  while (choices.size() > 10) choices.erase(choices.begin() + fractions);
  std::stable_sort(choices.begin(), choices.end(), [hz](const FpsChoice& a, const FpsChoice& b) {
    return FpsRate(a, hz) < FpsRate(b, hz);
  });
  return choices;
}
Text FpsText(const FpsChoice& c) {
  for (size_t i = 0; i < std::size(kFpsLimits); ++i)
    if (c.limit == kFpsLimits[i]) return Text(kFpsLimit30 + i);
  return kFpsTexts[std::clamp(c.interval, 1, 4) - 1];
}
bool IsFpsText(Text t) { return t >= kFpsDiv1 && t <= kFpsDiv4; }
std::u16string g_fps_text[4];

const char16_t* TextIn(Lang lang, Text t) {
  if (IsResText(t)) {
    const ScreenMode m = ResMode(t);
    const std::string name = std::to_string(m.width) + "X" + std::to_string(m.height);
    std::u16string& text = g_res_text[t - kRes0];
    text.assign(name.begin(), name.end());
    return text.c_str();
  }
  if (IsFpsText(t)) {
    const int interval = int(t - kFpsDiv1) + 1;
    const std::string fps = std::to_string((g_screen_hz.load() + interval / 2) / interval);
    std::u16string& text = g_fps_text[interval - 1];
    text.assign(fps.begin(), fps.end());
    return text.c_str();
  }
  // Off / on agreeing with their row: French's, Spanish's and Italian's own, kOff and kOn in the
  // others.
  if (t >= kOffFemPlural && t <= kOnMascPlural) {
    static constexpr const char16_t* kFrench[] = {u"DÉSACTIVÉES", u"ACTIVÉES", u"DÉSACTIVÉS",
                                                  u"ACTIVÉS"};
    static constexpr const char16_t* kSpanish[] = {u"DESACTIVADAS", u"ACTIVADAS", u"DESACTIVADOS",
                                                   u"ACTIVADOS"};
    static constexpr const char16_t* kItalian[] = {u"DISATTIVATE", u"ATTIVATE", u"DISATTIVATI",
                                                   u"ATTIVATI"};
    if (lang == kFr) return kFrench[t - kOffFemPlural];
    if (lang == kEs) return kSpanish[t - kOffFemPlural];
    if (lang == kIt) return kItalian[t - kOffFemPlural];
    return TextIn(lang, (t - kOffFemPlural) % 2 == 0 ? kOff : kOn);
  }
  if (t == kCockpitGaugeRow) {
    static constexpr const char16_t* kName[kLangCount] = {
        u"TACHOMETR Z POHLEDU JEZDCE", u"HUD: TACHO IM COCKPIT", u"COCKPIT TACHOMETER", u"CUENTARREVOLUCIONES INTERIOR",
        u"ATH TACHYMÈTRE COCKPIT", u"ÓRÁK BELSŐ NÉZETBEN", u"TACHIMETRO VISUALE INTERNA", u"コックピット タコメーター",
        u"운전석 속도계 표시", u"ZEGARY W KOKPICIE", u"ПРИБОРЫ В КОКПИТЕ", u"车手视角转速表", u"車內視角轉速表"};
    return kName[lang];
  }
  if (t == kCockpitGaugeSizeRow) {
    static constexpr const char16_t* kName[kLangCount] = {
        u"VELIKOST TACHOMETRU JEZDCE", u"TACHO-GRÖSSE IM COCKPIT", u"COCKPIT TACHOMETER SIZE",
        u"TAMAÑO CUENTARREVOLUCIONES", u"TAILLE TACHYMÈTRE COCKPIT", u"BELSŐ NÉZET: ÓRÁK MÉRETE",
        u"DIMENSIONI TACHIMETRO", u"コックピット メーター サイズ", u"운전석 속도계 크기", u"ROZMIAR ZEGARÓW W KOKPICIE",
        u"РАЗМЕР ПРИБОРОВ В КОКПИТЕ", u"车手视角转速表大小", u"車內視角轉速表大小"};
    return kName[lang];
  }
  if (t >= kCockpitGauge50 && t <= kCockpitGauge100) {
    static constexpr const char16_t* kPercent[] = {u"50%", u"55%", u"60%", u"65%", u"70%", u"75%",
                                                   u"80%", u"85%", u"90%", u"95%", u"100%"};
    return kPercent[t - kCockpitGauge50];
  }
  if (t == kCockpitGaugePlaceRow) {
    static constexpr const char16_t* kName[kLangCount] = {
        u"POLOHA TACHOMETRU JEZDCE", u"TACHO-POSITION IM COCKPIT", u"COCKPIT TACHOMETER POSITION",
        u"POSICIÓN CUENTARREVOLUCIONES", u"POSITION TACHYMÈTRE COCKPIT", u"BELSŐ NÉZET: ÓRÁK HELYE",
        u"POSIZIONE TACHIMETRO", u"コックピット メーター 位置", u"운전석 속도계 위치", u"POZYCJA ZEGARÓW W KOKPICIE",
        u"МЕСТО ПРИБОРОВ В КОКПИТЕ", u"车手视角转速表位置", u"車內視角轉速表位置"};
    return kName[lang];
  }
  if (t == kCockpitGaugeMiddle || t == kCockpitGaugeRight) {
    // Words the race's fonts have (loc/*/fonts/game_font.dat): fewer characters than the menus'.
    static constexpr const char16_t* kPlace[2][kLangCount] = {
        {u"UPROSTŘED", u"MITTE", u"CENTER", u"CENTRO", u"CENTRE", u"KÖZÉPEN", u"CENTRO", u"中心", u"중앙", u"ŚRODEK",
         u"ПО ЦЕНТРУ", u"居中", u"置中"},
        {u"VPRAVO", u"RECHTS", u"RIGHT", u"DERECHA", u"DROITE", u"JOBBRA", u"DESTRA", u"みぎ", u"오른쪽", u"PO PRAWEJ",
         u"СПРАВА", u"右侧", u"右方"}};
    return kPlace[t - kCockpitGaugeMiddle][lang];
  }
  if (t == kDsEffectsRow) {
    static constexpr const char16_t* kName[kLangCount] = {
        u"EFEKTY DUALSENSE",  u"DUALSENSE-EFFEKTE",  u"DUALSENSE EFFECTS", u"EFECTOS DUALSENSE",
        u"EFFETS DUALSENSE",  u"DUALSENSE EFFEKTEK", u"EFFETTI DUALSENSE", u"DUALSENSE エフェクト",
        u"DUALSENSE 효과",    u"EFEKTY DUALSENSE",   u"ЭФФЕКТЫ DUALSENSE", u"DUALSENSE 效果",
        u"DUALSENSE 效果"};
    return kName[lang];
  }
  // Every character checked against the game's own texts of each language (work/loc_dump); Korean
  // without the word shader, whose first letter the game's texts do not have.
  if (t == kVolumetricRestart) {
    static constexpr const char16_t* kMessage[kLangCount] = {
        u"Hra se musí restartovat, aby se načetly shadery těchto efektů. Restartovat nyní?",
        u"Das Spiel muss neu gestartet werden, um die Shader dieser Effekte zu laden. Jetzt neu starten?",
        u"The game must restart to load the shaders of these effects. Restart now?",
        u"El juego debe reiniciarse para cargar los shaders de estos efectos. ¿Reiniciar ahora?",
        u"Le jeu doit redémarrer pour charger les shaders de ces effets. Redémarrer maintenant ?",
        u"Az effektek árnyalóinak betöltéséhez újra kell indítani a játékot. Újraindítás most?",
        u"Il gioco deve essere riavviato per caricare gli shader di questi effetti. Riavviare ora?",
        u"エフェクトのシェーダーはゲームのリブート後に読み込まれます。今すぐリブートしますか?",
        u"이 효과를 불러오려면 게임을 다시 시작해야 합니다. 지금 다시 시작하시겠습니까?",
        u"Aby wczytać shadery tych efektów, trzeba ponownie uruchomić grę. Uruchomić teraz?",
        u"Чтобы загрузить шейдеры этих эффектов, нужно перезапустить игру. Перезапустить сейчас?",
        u"需要重新启动游戏以加载这些效果的着色器。现在重新启动吗?",
        u"必須重新啟動遊戲以載入這些效果的著色器。現在重新啟動嗎？"};
    return kMessage[lang];
  }
  // None of these restarts' texts says a race in progress is lost (Tazz, 01/01/2027: « les gens sont pas bêtes »).
  // Every character in the menus' fonts and in the race's, which has fewer (loc/*/fonts/game_font.dat): Japanese
  // without 必要, Chinese without 译 and 編譯, Korean as above.
  if (t == kScaleRestart) {
    static constexpr const char16_t* kMessage[kLangCount] = {
        u"Toto nastavení vyžaduje restart hry. Může být nutné znovu předkompilovat shadery. Restartovat nyní?",
        u"Diese Einstellung erfordert einen Neustart des Spiels. Die Shader müssen eventuell neu "
        u"vorkompiliert werden. Jetzt neu starten?",
        u"This setting requires restarting the game. The shaders may need to be precompiled again. Restart "
        u"now?",
        u"Este ajuste requiere reiniciar el juego. Puede que haya que volver a precompilar los shaders. "
        u"¿Reiniciar ahora?",
        u"Ce réglage nécessite de redémarrer le jeu. Une nouvelle précompilation des shaders peut être "
        u"nécessaire. Redémarrer maintenant ?",
        u"Ehhez a beállításhoz újra kell indítani a játékot. Szükség lehet az árnyalók újbóli előkészítésére. "
        u"Újraindítás most?",
        u"Questa impostazione richiede il riavvio del gioco. Potrebbe essere necessaria una nuova "
        u"precompilazione degli shader. Riavviare ora?",
        u"この設定はゲームのリブート後に有効になります。シェーダーの再コンパイルが行われる場合があります。今すぐリブートしますか?",
        u"이 설정을 적용하려면 게임을 다시 시작해야 합니다. 그래픽 데이터를 다시 준비해야 할 수도 있습니다. 지금 다시 시작하시겠습니까?",
        u"To ustawienie wymaga ponownego uruchomienia gry. Może być konieczna ponowna prekompilacja shaderów. "
        u"Uruchomić ponownie teraz?",
        u"Для этого параметра нужно перезапустить игру. Может потребоваться новая предкомпиляция шейдеров. "
        u"Перезапустить сейчас?",
        u"此设置需要重新启动游戏。可能需要重新准备着色器。现在重新启动吗?",
        u"此設定必須重新啟動遊戲才能生效。著色器可能必須重新準備。現在重新啟動嗎？"};
    return kMessage[lang];
  }
  if (t == kUpscalerXess) return u"INTEL XESS";
  // ~~/sN~~: the game's own size of a text, in hundredths; N so that the name ends before the line's
  // ON / OFF mark (Options\\Cheats.lua), by the widths in the game's fonts. Every glyph checked
  // against the game's own texts of each language (work/loc_dump).
  if (t == kCheatEvents) {
    static constexpr const char16_t* kName[kLangCount] = {
        u"~~/s80~~Herní události v nestandardní hře",
        u"~~/s85~~Spiel-Events in eigenen Rennen",
        u"~~/s95~~Game events in custom race",
        u"~~/s60~~Eventos del juego en carrera personalizada",
        u"~~/s70~~Épreuves du jeu en mode personnalisé",
        u"~~/s60~~A játék versenyei testreszabott versenyben",
        u"~~/s70~~Eventi del gioco in gara personalizzata",
        u"~~/s70~~カスタム レースでゲームのイベント",
        u"조건 매치에서 게임 이벤트",
        u"~~/s65~~Zadania z gry w niestandardowym wyścigu",
        u"~~/s65~~События игры в пользовательской гонке",
        u"自定义比赛中的游戏赛事",
        u"自訂競賽中的遊戲賽事"};
    return kName[lang];
  }
  if (t == kCheatNumber) return u"2.";
  if (t == kDsPresetBalanced) return u"BALANCED";
  // 08/12/2026 17:35 (Tazz: « dur / équilbré / léger / off »): COMFORT shown as LIGHT.
  if (t == kDsPresetComfort) return u"LIGHT";
  if (t == kDsPresetStrong) return u"STRONG";
  if (t == kDsEffectsOff) {
    if (lang == kFr || lang == kEs || lang == kIt) return TextIn(lang, kOffMascPlural);
    return TextIn(lang, kOff);
  }
  if (t == kGtaoRow) return u"GTAO";
  if (t == kVsyncRow) return u"VSYNC";
  if (t == kDetailOriginal) return u"ORIGINAL";
  if (t == kDetailHigh) return u"HIGH";
  if (t == kDetailUltra) return u"ULTRA";
  if (t == kDetailUltraPlus) return u"ULTRA+";
  if (t == kDlss5Row) return u"DLSS 5";
  // Every glyph checked against the game's own texts (work/loc_dump/check_dlss5_modes.py, all ok).
  if (t == kDlss5Light) {
    static constexpr const char16_t* kName[kLangCount] = {
        u"LEHKÝ", u"LEICHT", u"LIGHT", u"LIGERO", u"LÉGER",  u"KÖNNYŰ", u"LEGGERO",
        u"軽量",  u"경량",   u"LEKKI", u"ЛЕГКИЙ", u"轻量", u"精簡"};
    return kName[lang];
  }
  if (t == kDlss5Full) {
    static constexpr const char16_t* kName[kLangCount] = {
        u"PLNÝ", u"VOLL", u"FULL",  u"COMPLETO", u"COMPLET", u"TELJES", u"COMPLETO",
        u"フル", u"전체", u"PEŁNY", u"ПОЛНЫЙ",   u"完整",    u"完整"};
    return kName[lang];
  }
  // (work/loc_dump/check_dlss5_before.py, all ok.)
  if (t == kDlss5BeforeRow) {
    static constexpr const char16_t* kName[kLangCount] = {
        u"DLSS 5 PŘED UPSCALE", u"DLSS 5 VOR UPSCALE", u"DLSS 5 BEFORE UPSCALE",
        u"DLSS 5 ANTES DE UPSCALE", u"DLSS 5 AVANT UPSCALE", u"DLSS 5 UPSCALE ELŐTT",
        u"DLSS 5 PRIMA DI UPSCALE", u"UPSCALEの前にDLSS 5", u"UPSCALE 전에 DLSS 5",
        u"DLSS 5 PRZED UPSCALE", u"DLSS 5 ДО UPSCALE", u"DLSS 5 在 UPSCALE 之前",
        u"DLSS 5 在 UPSCALE 之前"};
    return kName[lang];
  }
  // Feminine singular in French, Spanish and Italian, as kOff and kOn are there. The game's texts have no
  // word for its crowd; every glyph checked against them (work/loc_dump/check_enhanced_crowd.py, all ok).
  if (t == kCrowd3dRow) {
    static constexpr const char16_t* kName[kLangCount] = {
        u"VYLEPŠENÝ DAV",      u"VERBESSERTES PUBLIKUM", u"ENHANCED CROWD",
        u"MULTITUD MEJORADA",  u"FOULE AMÉLIORÉE",       u"JAVÍTOTT KÖZÖNSÉG",
        u"FOLLA MIGLIORATA",   u"高画質ギャラリー",    u"향상된 관중",
        u"ULEPSZONY TŁUM",     u"УЛУЧШЕННАЯ ТОЛПА",      u"增强人群",
        u"增強人群"};
    return kName[lang];
  }
  // Masculine in every language, as kDlss5Full and kDlss5Light (work/loc_dump/check_car_flare.py, all ok).
  if (t == kCarFlareRow) {
    static constexpr const char16_t* kName[kLangCount] = {
        u"SVIT SVĚTLOMETŮ",     u"SCHEINWERFER-EFFEKT", u"CAR FLARE EFFECT",
        u"HALO DE LOS FAROS",   u"HALO DES PHARES",     u"FÉNYSZÓRÓK FÉNYE",
        u"ALONE DEI FARI",      u"ヘッドライトのフレア", u"헤드라이트 플레어",
        u"BLASK REFLEKTORÓW",   u"ОРЕОЛ ФАР",           u"车灯光晕",
        u"車輛光環"};
    return kName[lang];
  }
  if (t == kFlareMedium) {
    static constexpr const char16_t* kName[kLangCount] = {
        u"STŘEDNÍ", u"MITTEL", u"MEDIUM", u"MEDIO",   u"MOYEN", u"KÖZEPES", u"MEDIO",
        u"中",      u"중간",   u"ŚREDNI", u"СРЕДНИЙ", u"中等",  u"中等"};
    return kName[lang];
  }
  if (t == kPresetRow) return u"PRESET";
  if (t == kPresetE) return u"E";
  if (t == kPresetK) return u"K";
  if (t == kPresetL) return u"L";
  if (t == kPresetM) return u"M";
  if (t == kAspect169) return u"16:9";
  if (t == kAspect1610) return u"16:10";
  if (t == kAspect219) return u"21:9";
  if (t == kAspect329) return u"32:9";
  if (t >= kSharp0 && t <= kSharp20) {
    static std::u16string sharp[21];
    std::u16string& text = sharp[t - kSharp0];
    if (text.empty()) {
      const int n = int(t - kSharp0) * 5;  // hundredths
      const std::string v = std::to_string(n / 100) + "." + char('0' + n / 10 % 10) + char('0' + n % 10);
      text.assign(v.begin(), v.end());
    }
    return text.c_str();
  }
  for (size_t i = 0; i < kLocalizedCount; ++i)
    if (kLocalized[i] == t) return kTranslations[lang][i];
  return kTexts[t];
}

template <size_t N, typename T>
int IndexOf(const T (&values)[N], const T& v, int fallback) {
  for (size_t i = 0; i < N; ++i)
    if (values[i] == v) return int(i);
  return fallback;
}
int ModeIndex(const std::string& v) {
  for (int i = 0; i < 6; ++i)
    if (v == kModes[i]) return i;
  return 0;
}

// The rows: their title, their items (value = index), and the current value.
struct Row {
  const char* name;  // GUI field
  Text title;
  std::vector<Text> items;
  int value;
};

// The page's values: the upscaler (0 native, 1 DLSS, 2 FSR, 3 XeSS) and the others as row indices.
struct Values {
  int upscaler = 0, scale = 1, msaa = 1, aniso = 0;
  // Local change (17/11/2026): each upscaler its own, [1] DLSS's and [2] FSR's ([0] unused): the
  // quality mode (index in kModes), the frame generation (off / on) and the sharpening (0.00 to
  // 1.00 in 0.05 steps, kSharp0..kSharp20). The page shows those of the upscaler chosen on it
  // (ShownKind). Before, one quality mode served both (pgr4_native_dlss_mode), the frame
  // generation row set DLSS-G and FSR's together, and the page showed the sharpening of the
  // upscaler in use whichever it was shown for: a change for one changed the other.
  // Local change (11/12/2026, branch xe): [3] XeSS's.
  int mode[4] = {0, 0, 0, 0};
  int framegen[4] = {0, 0, 0, 0};
  int sharp[4] = {3, 3, 3, 3};
  int window = 1;  // windowed, borderless, exclusive fullscreen (the SDK's window cvars)
  int blur = 0;    // motion blur off / on (pgr4_disable_motion_blur)
  int res = 0;     // index in ScreenModes (fullscreen_resolution)
  int dlssfg = 0;  // DLSS-G off, or its frames generated (the dlssfg row, MfgRow)
  int xefg = 0;    // XeSS-FG off, or its frames generated (the xefg row, XessMfgRow; 13/12/2026)
  int dlss5 = 0;   // DLSS 5 off, light, full (pgr4_native_dlss5, pgr4_native_dlss5_preset)
  int dlss5_before = 0;  // DLSS 5 before the upscale, off / on (pgr4_native_dlss5_before_upscale)
  int preset = 0;  // index in kDlssPresets (pgr4_native_dlss_preset)
  int bright = 4;  // index in kBrightLevels (pgr4_native_brightness)
  int fps = 0;     // index in FpsChoices (pgr4_native_present_interval, pgr4_native_fps_limit)
  int vsync = 1;   // off / on (d3d12_present_vsync)
  int gtao = 0;    // off / on (pgr4_native_gtao; the method follows the image: scene_effects.cpp)
  int hd = 1;      // HD textures off / on (pgr4_native_texture_hd)
  int reflect = 0;  // enhanced effects off / on (pgr4_native_enhanced_reflections)
  int details = 0;  // enhanced details: original, high, ultra, ultra+ (pgr4_native_details)
  int crowd3d = 0;  // the crowd in 3D off / on (pgr4_crowd_all_3d)
  int car_flare = 0;  // the cars' flares: full, medium, light (pgr4_native_car_flare)
  int volumetric = 0;  // volumetric effects off / on (pgr4_native_volumetric)
  int aspect = 0;  // index in kAspects (pgr4_render_height): auto, 16:9, 16:10, 21:9, 32:9
  int split = 0;   // split screen: horizontal / vertical (pgr4_split_side_by_side)
};

// The pages: DISPLAY (window mode, definition, frame rate limit, brightness), GRAPHICS (image and
// smoothness, HD textures, reflections, anisotropy, motion blur) and, from its
// IMAGE AND SMOOTHNESS row, the upscaler's (anti-aliasing, quality, sharpening, frame generation,
// MSAA).
enum Page { kDisplayPage, kGraphicsPage, kImagePage };

// Local addition (11/12/2026, branch xe): the upscalers offered, as their items' kinds (0 none,
// 1 DLSS, 2 FSR, 3 XeSS), DLSS with Streamline up, XeSS with libxess.dll there.
std::vector<int> UpscalerKinds() {
  std::vector<int> kinds = {0};
  if (pgr4::native::streamline::Active()) kinds.push_back(1);
  kinds.push_back(2);
  if (pgr4::native::xess::SrAvailable()) kinds.push_back(3);
  return kinds;
}
// The item of `kind` among them; one not offered: FSR's (as DLSS's was without Streamline).
int UpscalerItem(int kind) {
  const std::vector<int> kinds = UpscalerKinds();
  for (size_t i = 0; i < kinds.size(); ++i)
    if (kinds[i] == kind) return int(i);
  for (size_t i = 0; i < kinds.size(); ++i)
    if (kind != 0 && kinds[i] == 2) return int(i);
  return 0;
}
std::vector<Text> UpscalerTexts() {
  std::vector<Text> texts;
  for (const int kind : UpscalerKinds())
    texts.push_back(kind == 1   ? kUpscalerDlss
                    : kind == 2 ? kUpscalerFsr
                    : kind == 3 ? kUpscalerXess
                                : kUpscalerOff);
  return texts;
}

Values CurrentValues() {
  NativeRenderer* r = NativeRenderer::Live();
  const bool dlss_ok = pgr4::native::streamline::Active();
  Values v;
  // Local change (branch xe): XeSS first when asked, as Upscaler::Initialize chooses.
  v.upscaler = !(r && r->upscaler_on())                                       ? 0
               : pgr4::native::xess::SrAvailable() && REXCVAR_GET(pgr4_native_xess) ? 3
               : dlss_ok && REXCVAR_GET(pgr4_native_dlss)                     ? 1
                                                                              : 2;
  v.mode[1] = ModeIndex(REXCVAR_GET(pgr4_native_dlss_mode));
  v.mode[2] = ModeIndex(REXCVAR_GET(pgr4_native_fsr_mode));
  v.mode[3] = ModeIndex(REXCVAR_GET(pgr4_native_xess_mode));
  v.framegen[1] = REXCVAR_GET(pgr4_native_dlss_fg) ? 1 : 0;
  v.framegen[2] = REXCVAR_GET(pgr4_native_frame_generation) ? 1 : 0;
  v.framegen[3] = REXCVAR_GET(pgr4_native_xess_fg) ? 1 : 0;
  // As its row can show it (RowsFor: x2 to x6, up to the maximum), so that an unchanged row is
  // not taken for a change (ApplyPage).
  v.dlssfg = REXCVAR_GET(pgr4_native_dlss_fg)
                 ? int(std::min({pgr4::native::streamline::GeneratedFrames(), 5u,
                                 pgr4::native::streamline::MaxGeneratedFrames()}))
                 : 0;
  // Local addition (13/12/2026): as its row can show it (RowsFor: x2 to x4, up to the maximum).
  v.xefg = REXCVAR_GET(pgr4_native_xess_fg)
               ? std::clamp(REXCVAR_GET(pgr4_native_xess_fg_frames), 1,
                            int(std::min(3u, pgr4::native::xess::MaxGeneratedFrames())))
               : 0;
  v.dlss5 = !REXCVAR_GET(pgr4_native_dlss5) ? 0 : REXCVAR_GET(pgr4_native_dlss5_preset) == 1 ? 2 : 1;
  v.dlss5_before = REXCVAR_GET(pgr4_native_dlss5_before_upscale) ? 1 : 0;
  // Another preset (set in pgr4.toml or the overlay) shows as E, kept unless the row is changed.
  for (int i = 0; i < int(std::size(kDlssPresets)); ++i)
    if (_stricmp(REXCVAR_GET(pgr4_native_dlss_preset).c_str(), kDlssPresets[i]) == 0) v.preset = i;
  v.scale = std::clamp(REXCVAR_GET(pgr4_native_resolution_scale), 1, 4) - 1;
  v.aspect = IndexOf(kAspects, int(REXCVAR_GET(pgr4_render_height)), 0);
  v.split = REXCVAR_GET(pgr4_split_side_by_side) ? 1 : 0;
  // The level nearest the setting.
  for (int i = 0; i < int(std::size(kBrightLevels)); ++i)
    if (std::abs(kBrightLevels[i] - REXCVAR_GET(pgr4_native_brightness)) <
        std::abs(kBrightLevels[v.bright] - REXCVAR_GET(pgr4_native_brightness)))
      v.bright = i;
  v.msaa = IndexOf(kMsaa, int(REXCVAR_GET(pgr4_native_msaa)), 1);
  v.aniso = IndexOf(kAniso, int(REXCVAR_GET(pgr4_native_anisotropy)), 0);
  v.window = !REXCVAR_GET(fullscreen) ? 0 : (REXCVAR_GET(fullscreen_exclusive) ? 2 : 1);
  v.blur = REXCVAR_GET(pgr4_disable_motion_blur) ? 0 : 1;
  const std::string vsync = rex::cvar::GetFlagByName("d3d12_present_vsync");
  v.vsync = vsync == "true" || vsync == "1" ? 1 : 0;
  v.gtao = REXCVAR_GET(pgr4_native_gtao) ? 1 : 0;
  v.hd = REXCVAR_GET(pgr4_native_texture_hd) ? 1 : 0;
  v.reflect = REXCVAR_GET(pgr4_native_enhanced_reflections) ? 1 : 0;
  v.details = std::clamp(REXCVAR_GET(pgr4_native_details), 0, 3);
  v.crowd3d = REXCVAR_GET(pgr4_crowd_all_3d) ? 1 : 0;
  v.car_flare = std::clamp(REXCVAR_GET(pgr4_native_car_flare), 0, 2);
  // On with both: the launcher's choice (their shaders prepared) and the game's own switch.
  v.volumetric =
      REXCVAR_GET(pgr4_native_volumetric_effects) && REXCVAR_GET(pgr4_native_volumetric) ? 1 : 0;
  v.sharp[1] = std::clamp(int(std::lround(REXCVAR_GET(pgr4_native_sharpen_dlss) * 20)), 0, 20);
  v.sharp[2] = std::clamp(int(std::lround(REXCVAR_GET(pgr4_native_sharpen_fsr) * 20)), 0, 20);
  v.sharp[3] = std::clamp(int(std::lround(REXCVAR_GET(pgr4_native_sharpen_xess) * 20)), 0, 20);
  const std::vector<ScreenMode> modes = ScreenModes();
  const ScreenMode chosen = ChosenMode();
  // A mode the list lacks (another screen's): the desktop's shown (local change, 17/11/2026; the
  // largest before). Only shown: the page writes the row only when the player changes it.
  v.res = int(modes.size()) - 1;
  for (size_t i = 0; i < modes.size(); ++i)
    if (modes[i] == DesktopMode()) v.res = int(i);
  for (size_t i = 0; i < modes.size(); ++i)
    if (modes[i] == chosen) v.res = int(i);
  const std::vector<FpsChoice> fps = FpsChoices();
  const int limit = std::max(0, int(REXCVAR_GET(pgr4_native_fps_limit)));
  const FpsChoice now{limit ? 1 : int(REXCVAR_GET(pgr4_native_present_interval)), limit};
  // A frame rate the list lacks (another screen's refresh rate, a limit set in pgr4.toml): the
  // nearest shown (local change, 17/11/2026; the fastest before), the setting kept unless changed.
  const int hz = g_screen_hz.load();
  v.fps = int(fps.size()) - 1;
  for (size_t i = 0; i < fps.size(); ++i)
    if (std::abs(FpsRate(fps[i], hz) - FpsRate(now, hz)) <
        std::abs(FpsRate(fps[size_t(v.fps)], hz) - FpsRate(now, hz)))
      v.fps = int(i);
  for (size_t i = 0; i < fps.size(); ++i)
    if (fps[i] == now) v.fps = int(i);
  return v;
}

// Whether DLSS-G generates more than one frame per drawn frame here: the dlssfg row.
bool MfgRow() {
  // (11/12/2026, branch xe: supported, off or not while XeSS-FG runs: streamline.h.)
  return pgr4::native::streamline::FrameGenerationSupported() &&
         pgr4::native::streamline::MaxGeneratedFrames() > 1;
}

// Local addition (13/12/2026, Tazz): whether XeSS-FG generates more than one frame per drawn frame
// here (an Intel GPU: xess::QueryMaxGeneratedFrames): the xefg row, as DLSS-G's dlssfg row.
bool XessMfgRow() {
  return pgr4::native::xess::FgAvailable() && pgr4::native::xess::MaxGeneratedFrames() > 1;
}

// The upscaler whose own values the page shows: the one chosen on it, else (MSAA, its rows hidden)
// DLSS where it is available, FSR otherwise.
int ShownKind(const Values& v) {
  return v.upscaler ? v.upscaler : (pgr4::native::streamline::Active() ? 1 : 2);
}

// Local addition (28/12/2026, Tazz: « en jeu l'option ne doit pas apparaître quand le pack n'est pas
// présent »): the HD textures' pack (hd_pack.h), looked for once, at the game's start (Pgr4FindHdPack),
// as the renderer lists it once: one put there while the game runs is not in it before the next start.
bool HdPackThere() {
  static const bool there = [] {
    const std::string name = REXCVAR_GET(pgr4_native_texture_hd_pack);
    wchar_t exe[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    pgr4::HdPack pack;
    if (!name.empty())
      pack = pgr4::FindHdPack(std::filesystem::path(exe).parent_path() / std::filesystem::path(name));
    REXLOG_INFO("PGR4 HD textures: the pack is {} ({} entries, {} bytes); GRAPHICS {} its row",
                pack.state, pack.entries, pack.bytes,
                pack.there || !REXCVAR_GET(pgr4_menu_hd_needs_pack) ? "has" : "does not have");
    return pack.there;
  }();
  return there;
}

// The page's rows, all of them: the page shows MSAA without an upscaler, the quality and frame
// generation (when that upscaler has it) with one (PN_Layout).
std::vector<Row> RowsFor(Page page, const Values& v) {
  NativeRenderer* r = NativeRenderer::Live();
  std::vector<Row> rows;
  if (page == kDisplayPage) {
    rows.push_back({"window", kWindowRow, {kWindowed, kBorderless, kFullscreen}, v.window});
    std::vector<Text> res;
    for (size_t i = 0; i < ScreenModes().size(); ++i) res.push_back(Text(kRes0 + i));
    rows.push_back({"res", kResolutionRow, res, v.res});
    rows.push_back({"scale", kScale, {kScale1, kScale2, kScale3, kScale4}, v.scale});
    rows.push_back({"aspect", kAspectRow, {kModeAuto, kAspect169, kAspect1610, kAspect219, kAspect329},
                    v.aspect});
    rows.push_back({"split", kSplitRow, {kSplitHorizontal, kSplitVertical}, v.split});
    std::vector<Text> fps;
    for (const FpsChoice& c : FpsChoices()) fps.push_back(FpsText(c));
    rows.push_back({"fps", kFpsRow, fps, v.fps});
    rows.push_back({"vsync", kVsyncRow, {kOff, kOn}, v.vsync});
    std::vector<Text> bright;
    for (size_t i = 0; i < std::size(kBrightLevels); ++i) bright.push_back(Text(kBright60 + i));
    rows.push_back({"bright", kBrightRow, bright, v.bright});
    return rows;
  }
  // Local change (11/12/2026, branch xe): the upscalers offered (UpscalerKinds), XeSS's added.
  const std::vector<Text> upscalers = UpscalerTexts();
  const int upscaler = UpscalerItem(v.upscaler);
  if (page == kGraphicsPage) {
    // IMAGE AND SMOOTHNESS: the upscaler, its page on A (PN_open).
    rows.push_back({"image", kImageOpen, upscalers, upscaler});
    // Local change (28/12/2026): without its pack no row, and its setting left as it is (DecodePage).
    if (HdPackThere() || !REXCVAR_GET(pgr4_menu_hd_needs_pack))
      rows.push_back({"hd", kHdRow, {kOffFemPlural, kOnFemPlural}, v.hd});
    rows.push_back({"reflect", kReflectRow, {kOffMascPlural, kOnMascPlural}, v.reflect});
    rows.push_back({"details", kDetailsRow, {kDetailOriginal, kDetailHigh, kDetailUltra, kDetailUltraPlus},
                    v.details});
    rows.push_back({"crowd3d", kCrowd3dRow, {kOff, kOn}, v.crowd3d});
    rows.push_back({"carflare", kCarFlareRow, {kDlss5Full, kFlareMedium, kDlss5Light}, v.car_flare});
    // Local change (21/11/2026, Tazz): the volumetric fog and lights, the overlay's checkbox
    // (pgr4_native_volumetric, read at each frame), off by default.
    // Local change (22/11/2026): only with the launcher's VOLUMETRIC EFFECTS on.
    // Local change (29/12/2026, Tazz: « je voudrais que le choix soit tjs disponible »): always;
    // turned on without the launcher's, the restart is asked first (PN_AskVolumetric).
    if (REXCVAR_GET(pgr4_native_volumetric_effects) || REXCVAR_GET(pgr4_menu_volumetric_always))
      rows.push_back({"volumetric", kVolumetricRow, {kOffMascPlural, kOnMascPlural}, v.volumetric});
    // GTAO (in races, the garage, replays and the photo mode): hidden on 03/11/2026 (1.3 ms a frame at
    // scale 3 for little to see), back on 14/11/2026 at Tazz's request; off by default (pgr4_native_gtao).
    // One choice for both of the renderer's occlusions (16/11/2026): ours with MSAA, Intel's
    // XeGTAO under an upscaler (pgr4-native scene_effects.cpp, pgr4_native_ao_method).
    rows.push_back({"ao", kAoRow, {kOff, kGtaoRow}, v.gtao});
    rows.push_back(
        {"aniso", kAnisoRow, {kAnisoGame, kAniso2, kAniso4, kAniso8, kAniso16}, v.aniso});
    rows.push_back({"blur", kBlurRow, {kBlurOff, kBlurOn}, v.blur});
    return rows;
  }
  rows.push_back({"upscaler", kUpscaler, upscalers, upscaler});
  // The quality mode, DLSS's or FSR's (Upscaler::Initialize), each its own.
  const int kind = ShownKind(v);
  rows.push_back({"mode",
                  kQuality,
                  {kModeAuto, kModeDlaa, kModeQuality, kModeBalanced, kModePerformance,
                   kModeUltra},
                  v.mode[kind]});
  // Local addition (20/12/2026, Tazz): DLSS's preset, with DLSS (PN_Shows).
  if (pgr4::native::streamline::Active())
    rows.push_back({"preset", kPresetRow, {kPresetE, kPresetK, kPresetL, kPresetM}, v.preset});
  // The upscaler's sharpening (Upscaler::Sharpen, its CAS after DLSS or FSR), one per upscaler:
  // the one chosen on the page gets it. Restored 31/10/2026 (only in the overlay since the
  // per-upscaler settings, absent from both menus).
  {
    std::vector<Text> items;
    for (int i = 0; i <= 20; ++i) items.push_back(Text(kSharp0 + i));
    rows.push_back({"sharp", kSharpRow, items, v.sharp[kind]});
  }
  // Local addition (20/12/2026): DLSS 5, with DLSS (PN_Shows), on an RTX 40 or 50 with the
  // model's file beside the game.
  if (pgr4::native::NeuralRendering::Available()) {
    rows.push_back({"dlss5", kDlss5Row, {kBlurOff, kDlss5Light, kDlss5Full}, v.dlss5});
    rows.push_back({"dlss5before", kDlss5BeforeRow, {kBlurOff, kBlurOn}, v.dlss5_before});
  }
  // Frame generation with the upscaler's own: DLSS-G with DLSS, FidelityFX's with FSR, XeSS-FG
  // with XeSS (branch xe).
  // (11/12/2026, branch xe: each offered whichever runs now; the swapchain follows the choice.)
  if (pgr4::native::streamline::FrameGenerationSupported() ||
      (r && r->CanFsrFrameGeneration()) || pgr4::native::xess::FgAvailable())
    rows.push_back({"framegen", kFrameGen, {kOff, kOn}, v.framegen[kind]});
  // DLSS-G's multipliers in its place when it generates more than one frame (an RTX 50, or an
  // RTX 40 unlocked: mfg_unlock.h): off, x2 up to x(maximum + 1).
  if (MfgRow()) {
    std::vector<Text> items = {kOff};
    for (uint32_t n = 1; n <= std::min(5u, pgr4::native::streamline::MaxGeneratedFrames()); ++n)
      items.push_back(Text(kFgX2 + n - 1));
    rows.push_back({"dlssfg", kFrameGen, items, std::min(v.dlssfg, int(items.size()) - 1)});
  }
  // Local addition (13/12/2026, Tazz): XeSS-FG's multipliers in its place on an Intel GPU that
  // generates more than one frame (the guide's "Controlling the Number of Generated Frames"): off,
  // x2 up to x(maximum + 1), at most x4 (--pgr4_native_xess_fg_frames' range).
  if (XessMfgRow()) {
    std::vector<Text> items = {kOff};
    for (uint32_t n = 1; n <= std::min(3u, pgr4::native::xess::MaxGeneratedFrames()); ++n)
      items.push_back(Text(kFgX2 + n - 1));
    rows.push_back({"xefg", kFrameGen, items, std::min(v.xefg, int(items.size()) - 1)});
  }
  rows.push_back({"msaa", kMsaaRow, {kMsaa1, kMsaa2, kMsaa4, kMsaa8}, v.msaa});
  return rows;
}

// The page being shown: its values (the settings', or as last chosen on it before it was made
// again for another upscaler) and its rows, which its digits follow.
Page g_page = kGraphicsPage;
// Opened from the race's pause menu (Ingame\PauseMenu.lua): drawn as its screens are, and back
// there; else from the main menu.
bool g_from_pause = false;
// The main menu's entry PC DISPLAY or PC GRAPHICS was opened from (its value), to select again on the
// way back; NaN: none.
double g_main_menu_return = std::numeric_limits<double>::quiet_NaN();
Values g_page_values;
std::vector<Row> g_page_rows;
// GRAPHICS's values when its IMAGE AND SMOOTHNESS page opened (as applied then), for its return.
Values g_graphics_values;

// `digits` (one per g_page_rows row) over g_page_values.
Values DecodePage(const std::string& digits) {
  Values v = g_page_values;
  const std::vector<int> kinds = UpscalerKinds();  // branch xe
  for (size_t i = 0; i < g_page_rows.size() && i < digits.size(); ++i) {
    const char c = char(std::tolower(static_cast<unsigned char>(digits[i])));
    const int d = c >= 'a' && c <= 'z' ? c - 'a' + 10 : c - '0';
    if (d < 0 || d >= int(g_page_rows[i].items.size())) continue;
    const std::string_view name = g_page_rows[i].name;
    if (name == "upscaler" || name == "image") v.upscaler = kinds[size_t(d)];
    else if (name == "mode") v.mode[ShownKind(v)] = d;
    else if (name == "framegen") v.framegen[ShownKind(v)] = d;
    else if (name == "dlssfg") v.dlssfg = d;
    else if (name == "xefg") v.xefg = d;
    else if (name == "dlss5") v.dlss5 = d;
    else if (name == "dlss5before") v.dlss5_before = d;
    else if (name == "preset") v.preset = d;
    else if (name == "scale") v.scale = d;
    else if (name == "aspect") v.aspect = d;
    else if (name == "split") v.split = d;
    else if (name == "msaa") v.msaa = d;
    else if (name == "aniso") v.aniso = d;
    else if (name == "window") v.window = d;
    else if (name == "res") v.res = d;
    else if (name == "bright") v.bright = d;
    else if (name == "gtao" || name == "ao") v.gtao = d;
    else if (name == "hd") v.hd = d;
    else if (name == "reflect") v.reflect = d;
    else if (name == "details") v.details = d;
    else if (name == "crowd3d") v.crowd3d = d;
    else if (name == "carflare") v.car_flare = d;
    else if (name == "volumetric") v.volumetric = d;
    else if (name == "sharp") v.sharp[ShownKind(v)] = d;
    else if (name == "blur") v.blur = d;
    else if (name == "fps") v.fps = d;
    else if (name == "vsync") v.vsync = d;
  }
  // The upscaler's page: after its rows, DLSS's, FSR's then XeSS's quality mode, sharpening and
  // frame generation (PN_Digits, PN_per), each as last chosen for it on the page.
  if (g_page == kImagePage && digits.size() == g_page_rows.size() + 9) {
    for (int kind = 1; kind <= 3; ++kind) {
      int d[3];
      for (int k = 0; k < 3; ++k) {
        const char c = char(std::tolower(
            static_cast<unsigned char>(digits[g_page_rows.size() + size_t(kind - 1) * 3 + k])));
        d[k] = c >= 'a' && c <= 'z' ? c - 'a' + 10 : c - '0';
      }
      if (d[0] >= 0 && d[0] < int(std::size(kModes))) v.mode[kind] = d[0];
      if (d[1] >= 0 && d[1] <= 20) v.sharp[kind] = d[1];
      if (d[2] == 0 || d[2] == 1) v.framegen[kind] = d[2];
    }
  }
  // Local addition (13/12/2026): with XeSS-FG's multipliers, its on/off is theirs (the framegen row
  // is hidden for XeSS then), for the restart's question and the pages' values.
  if (XessMfgRow()) v.framegen[3] = v.xefg > 0 ? 1 : 0;
  return v;
}

std::string Id(Text t) { return std::to_string(kTextBase + t); }

// The page, as Options\General.lua builds its own (same calls and layout).
std::string PageScript(Page page, const Values& values) {
  g_page = page;
  g_page_values = values;
  g_page_rows = RowsFor(page, values);
  const std::vector<Row>& rows = g_page_rows;
  std::string s;
  s += "GUI = { optionChosen = 0, maxOption = " + std::to_string(rows.size() - 1) +
       ", effects_scroll_group = { type = UIEnums.ButtonTypes.GROUPSTART, group_type = "
       "UIEnums.GroupType.OFFSET, x = 0, y = 0 } }\n";
  s += "PN_rows = {";
  for (const Row& row : rows) s += "\"" + std::string(row.name) + "_ID\",";
  s += "}\n";
  // The upscaler of each of its row's items (0 none, 1 DLSS, 2 FSR, 3 XeSS), and which has frame
  // generation.
  NativeRenderer* r = NativeRenderer::Live();
  {
    const std::vector<int> kinds = UpscalerKinds();
    s += "PN_kinds = {";
    for (size_t i = 0; i < kinds.size(); ++i)
      s += "[" + std::to_string(i) + "] = " + std::to_string(kinds[i]) + ", ";
    s += "}\n";
  }
  s += std::string("PN_mfg = ") + (MfgRow() ? "true" : "false") + "\n";
  s += std::string("PN_xmfg = ") + (XessMfgRow() ? "true" : "false") + "\n";  // 13/12/2026
  // The upscaler's page: each upscaler's own quality mode, sharpening and frame generation, put on
  // the rows when it is chosen there (FrameUpdate) and sent after them (PN_Digits).
  if (page == kImagePage) {
    s += "PN_per = {";
    for (int kind = 1; kind <= 3; ++kind)
      s += "[" + std::to_string(kind) + "] = {" + std::to_string(values.mode[kind]) + ", " +
           std::to_string(values.sharp[kind]) + ", " + std::to_string(values.framegen[kind]) +
           "}, ";
    s += "}\n";
  } else {
    s += "PN_per = nil\n";
  }
  s += std::string("PN_fg = {[1] = ") +
       (pgr4::native::streamline::FrameGenerationSupported() ? "true" : "false") + ", [2] = " +
       (r && r->CanFsrFrameGeneration() ? "true" : "false") + ", [3] = " +
       (pgr4::native::xess::FgAvailable() ? "true" : "false") + "}\n";
  if (g_from_pause) {
    // As Ingame\IngameOptions.lua: the race faded behind, the in-game slide group and frame, the
    // frame down to the main menu's bottom (its own, 38 points higher, left rows to scroll to).
    s += R"(function Init()
  SetupScreenTimers()
  SetupInfoText(UIText.IDS_BACK_B, 1, false)
  SetupFadedBackground(UIEnums.Layer.BACKGROUND)
  SetupIngameSlideGroup()
  local frame = GetDefaultFrame(113.33333333333334, UIGlobals.screen.safe_top + 40, 413.3333333333333, UIGlobals.screen.safe_bottom - 70, GUIBank.df_alternate_style_pu)
  frame.background_layer = UIEnums.Layer.LAYER_1
  frame.foreground_layer = UIEnums.Layer.LAYER_2
  UIButtons.AddButton(frame)
)";
  } else {
    s += R"(function Init()
  SetupFadePanel()
  SetupScreenTimers()
  SetupInfoText(UIText.IDS_BACK_B, 1, false)
  SetupSlideMenuInfo()
  local frame = GetDefaultFrame(113.33333333333334, UIGlobals.screen.safe_top, 453.3333333333333, UIGlobals.screen.safe_bottom - 30)
  frame.panel = 1
  UIButtons.AddButton(frame)
)";
  }
  s += "  SetupFrameTitle(frame, " +
       Id(page == kDisplayPage ? kDisplayTitle : page == kImagePage ? kImageRow : kTitle) + ")\n";
  s += R"(  local y = frame.y + UIGlobals.frame_mainbox_offset_y + 12
  local step = UIGlobals.options_cr / 2
  local x = 320
  local w = 350 - x * 0.5 - 16
  GUI.lower_clip = frame.height - y + 16
  -- The frame's bottom (its top plus its height).
  GUI.bottom = frame.y + frame.height
  SetClipToFrame(GUIBank.variable_spinner, frame)
  GUI.effects_scroll_group.ID = UIButtons.AddButton(GUI.effects_scroll_group)
  GUIBank.spinner_y = UIGlobals.screen.safe_top + 12
  GUIBank.spinner_cr = 40
)";
  for (const Row& row : rows) {
    const std::string field = std::string("GUI.") + row.name + "_ID";
    s += "  " + field + " = SetupVariableSpinner(" + Id(row.title) + ", y, x, w" +
         (g_from_pause ? ")\n" : ", 1)\n");
    // Added last to first: the game's spinners step through their items the other way round
    // (right went from 1440p down to 720p), so right goes up the list as written. The quality's
    // list runs from the best down, and right goes up it the other way (toward NATIVE).
    const bool forward = std::string_view(row.name) == "mode";
    for (size_t k = 0; k < row.items.size(); ++k) {
      const size_t i = forward ? k : row.items.size() - 1 - k;
      s += "  UIButtons.AddItem(" + field + ", " + std::to_string(i) + ", " + Id(row.items[i]) +
           ", false)\n";
    }
    s += "  UIButtons.SetSelection(" + field + ", " + std::to_string(row.value) + ")\n";
    s += "  y = y + step * 2\n";
  }
  // Saved: DISPLAY and GRAPHICS back to the menu they came from, the upscaler's page back to
  // GRAPHICS (PA_; B: PK_, nothing applied). GRAPHICS's IMAGE AND SMOOTHNESS opens it (PG_, the
  // page's other rows applied first).
  s += std::string("PN_save = \"") +
       (page == kDisplayPage ? "PD_" : page == kImagePage ? "PA_" : "PN_") + "\"\n";
  s += std::string("PN_back = \"") +
       (page == kImagePage ? "Intro\\\\PK_.lua"
        : g_from_pause     ? "Ingame\\\\PauseMenu.lua"
                           : "Intro\\\\MainMenu.lua") +
       "\"\n";
  s += std::string("PN_open = ") + (page == kGraphicsPage ? "\"image_ID\"" : "nil") + "\n";
  // Every page applied when left with B too (as with A): its help shows BACK (B) only.
  s += "PN_back_saves = true\n";
  if (page == kImagePage)
    s += "  GUI.upscaler_start = UIButtons.GetSelection(GUI.upscaler_ID)\n";
  // The render scale: applied by restarting the game, asked first (PN_AskRestart).
  if (page == kDisplayPage) {
    s += "  GUI.scale_start = UIButtons.GetSelection(GUI.scale_ID)\n";
    s += "  GUI.aspect_start = UIButtons.GetSelection(GUI.aspect_ID)\n";
    // Local change (25/11/2026, Tazz): the split screen changed from the pause (a race) applies
    // from the next race's load: told on leaving (PN_TellNextRace).
    if (g_from_pause) {
      s += "  GUI.split_start = UIButtons.GetSelection(GUI.split_ID)\n";
      s += "  GUI.split_title = " + Id(kSplitRow) + "\n";
      s += "  GUI.split_message = " + Id(kSplitNextRace) + "\n";
    }
    s += "  GUI.restart_title = " + Id(kRestartTitle) + "\n";
    s += "  GUI.restart_message = " + Id(kRestartMessage) + "\n";
    // Local change (01/01/2027, Tazz): the launcher keeps the shaders of each render scale apart: one not used yet has
    // them all to prepare.
    const bool shaders = REXCVAR_GET(pgr4_menu_scale_shaders);
    if (shaders) s += "  GUI.scale_message = " + Id(kScaleRestart) + "\n";
    REXLOG_INFO("PGR4 menu: a render scale changed asks for the restart {} the shaders' sentence "
                "(pgr4_menu_scale_shaders {})", shaders ? "with" : "without", shaders);
  }
  // Local change (29/12/2026): the volumetric effects' shaders: the launcher prepares them at each
  // start when its own choice is on (pgr4_native_volumetric_effects, which the running game never
  // changes). Off as the game started: they are missing, turning the effects on asks to restart.
  if (page == kGraphicsPage) {
    const bool prepared = REXCVAR_GET(pgr4_native_volumetric_effects);
    if (!prepared && REXCVAR_GET(pgr4_menu_volumetric_always)) {
      s += "  GUI.restart_title = " + Id(kRestartTitle) + "\n";
      s += "  GUI.volumetric_message = " + Id(kVolumetricRestart) + "\n";
    }
    REXLOG_INFO("PGR4 menu: volumetric effects {}, their shaders {} by the launcher "
                "(pgr4_native_volumetric_effects {}, pgr4_native_volumetric {}){}",
                values.volumetric ? "on" : "off", prepared ? "prepared" : "not prepared", prepared,
                REXCVAR_GET(pgr4_native_volumetric),
                prepared && r && !r->volumetrics() ? " FAULT: prepared, the renderer has none"
                                                   : "");
  }
  // Local addition (12/12/2026, branch xe): XeSS-FG chosen after DLSS-G ran in this session applies
  // at the next launch (NativeRenderer::XessFgNeedsRelaunch): the restart asked on leaving (PN_AskXefg).
  if (page != kDisplayPage && NativeRenderer::XessFgNeedsRelaunch() &&
      pgr4::native::xess::FgAvailable()) {
    s += "  GUI.xefg_relaunch = true\n";
    s += "  GUI.xefg_saved = " + std::to_string(values.framegen[3]) + "\n";
    if (page == kGraphicsPage) s += "  GUI.xefg_row_start = UIButtons.GetSelection(GUI.image_ID)\n";
    s += "  GUI.restart_title = " + Id(kRestartTitle) + "\n";
    s += "  GUI.restart_message = " + Id(kRestartMessage) + "\n";
  }
  s += R"(  -- Where the rows went, for PN_Layout to place them again.
  GUI.pos = {}
  for i = 1, #PN_rows do
    local px, py, pz = UIButtons.GetPosition(GUI[PN_rows[i]])
    GUI.pos[i] = {px, py, pz}
  end
  GUI.row_dy = 0
  if #PN_rows > 1 then GUI.row_dy = GUI.pos[2][2] - GUI.pos[1][2] end
  -- The rows the frame holds (the pause menu's is smaller): beyond, the page scrolls.
  GUI.capacity = #PN_rows
  if GUI.row_dy > 0 then
    GUI.capacity = math.max(4, math.floor((GUI.bottom - GUI.pos[1][2]) / GUI.row_dy))
  end
  GUI.scroll = 0
  PN_Layout()
  ActivateOptions()
end
-- Whether a row shows for the upscaler chosen.
function PN_Shows(name)
  local kind = 0
  if GUI.upscaler_ID ~= nil then kind = PN_kinds[UIButtons.GetSelection(GUI.upscaler_ID)] or 0 end
  if name == "mode_ID" then return kind ~= 0 end
  if name == "sharp_ID" then return kind ~= 0 end
  if name == "framegen_ID" then return kind ~= 0 and PN_fg[kind] == true and not (kind == 1 and PN_mfg) and not (kind == 3 and PN_xmfg) end
  if name == "dlss5_ID" then return kind == 1 end
  if name == "dlss5before_ID" then return kind == 1 end
  if name == "preset_ID" then return kind == 1 end
  if name == "dlssfg_ID" then return kind == 1 and PN_mfg end
  if name == "xefg_ID" then return kind == 3 and PN_xmfg end
  if name == "msaa_ID" then return kind == 0 end
  return true
end
-- The rows shown one under the other from the first row's place, the others out of the frame.
function PN_Layout()
  GUI.visible = {}
  for i = 1, #PN_rows do
    if PN_Shows(PN_rows[i]) then GUI.visible[#GUI.visible + 1] = PN_rows[i] end
  end
  GUI.maxOption = #GUI.visible - 1
  if GUI.optionChosen > GUI.maxOption then GUI.optionChosen = GUI.maxOption end
  PN_Place()
end
-- The shown rows one under the other from the first row's place, scrolled to keep the chosen
-- one in the frame with a row more past it (the next one shows before it is reached: rows below
-- are not left to guess); the others, and those scrolled out, out of the frame.
function PN_Place()
  local n = #GUI.visible
  local margin = 0
  if GUI.capacity >= 3 then margin = 1 end
  if GUI.optionChosen - margin < GUI.scroll then GUI.scroll = GUI.optionChosen - margin end
  if GUI.optionChosen + margin >= GUI.scroll + GUI.capacity then GUI.scroll = GUI.optionChosen + margin - GUI.capacity + 1 end
  if GUI.scroll < 0 then GUI.scroll = 0 end
  if GUI.scroll > math.max(0, n - GUI.capacity) then GUI.scroll = math.max(0, n - GUI.capacity) end
  local slot = {}
  for k = 1, n do slot[GUI.visible[k]] = k - 1 - GUI.scroll end
  for i = 1, #PN_rows do
    local p = GUI.pos[i]
    local s = slot[PN_rows[i]]
    if s ~= nil and s >= 0 and s < GUI.capacity then
      UIButtons.ChangePosition(GUI[PN_rows[i]], p[1], GUI.pos[1][2] + s * GUI.row_dy, p[3])
    else
      UIButtons.ChangePosition(GUI[PN_rows[i]], p[1], -4000, p[3])
    end
  end
end
function StartLoop(a) return true end
function MessageUpdate(msg, a, b, c, d)
  if GUI.finished == true then return end
  if (msg == "BUTTON_BACK" or msg == "BUTTON_NEXT") and PN_AskRestart() then return end
  if (msg == "BUTTON_BACK" or msg == "BUTTON_NEXT") and PN_AskVolumetric() then return end
  if (msg == "BUTTON_BACK" or (msg == "BUTTON_NEXT" and not (PN_open ~= nil and GUI.visible[GUI.optionChosen + 1] == PN_open))) and PN_AskXefg() then return end
  if (msg == "BUTTON_BACK" or msg == "BUTTON_NEXT") and PN_TellNextRace() then return end
  if msg == "BUTTON_BACK" then
    GUI.finished = true
    PlayMenuBack()
    if PN_back_saves then
      UIScreen.SetNextScreen("Intro\\" .. PN_save .. PN_Digits() .. ".lua")
    else
      UIScreen.SetNextScreen(PN_back)
    end
  elseif msg == "BUTTON_UP" then
    PlayMenuMove()
    if GUI.optionChosen > 0 then GUI.optionChosen = GUI.optionChosen - 1 else GUI.optionChosen = GUI.maxOption end
    ActivateOptions()
  elseif msg == "BUTTON_DOWN" then
    PlayMenuMove()
    if GUI.optionChosen < GUI.maxOption then GUI.optionChosen = GUI.optionChosen + 1 else GUI.optionChosen = 0 end
    ActivateOptions()
  elseif msg == "BUTTON_NEXT" then
    GUI.finished = true
    PlayMenuNext()
    if PN_open ~= nil and GUI.visible[GUI.optionChosen + 1] == PN_open then
      UIScreen.SetNextScreen("Intro\\PG_" .. PN_Digits() .. ".lua")
    else
      UIScreen.SetNextScreen("Intro\\" .. PN_save .. PN_Digits() .. ".lua")
    end
  end
end
-- The render scale or the image format changed: the game restarts to apply them (the scale's
-- shaders compiled by the launcher); the rows back to the values in use only if the player says no.
function PN_AskRestart()
  if GUI.scale_start == nil or CustomPopup == nil or SetupCustomPopup == nil then return false end
  if UIButtons.GetSelection(GUI.scale_ID) == GUI.scale_start and
     (GUI.aspect_start == nil or UIButtons.GetSelection(GUI.aspect_ID) == GUI.aspect_start) then
    return false
  end
  local message = GUI.restart_message
  if GUI.scale_message ~= nil and UIButtons.GetSelection(GUI.scale_ID) ~= GUI.scale_start then message = GUI.scale_message end
  CustomPopup.Data["PGR4_RESTART"] = {
    darken = true,
    title_text_ID = GUI.restart_title,
    message_text_ID = message,
    next_text_ID = UIText.IDS_YES_A,
    back_text_ID = UIText.IDS_NO_B,
    next_screen = "Intro\\PX_" .. PN_Digits() .. ".lua",
    back_CB = function()
      UIButtons.SetSelection(GUI.scale_ID, GUI.scale_start)
      if GUI.aspect_start ~= nil then UIButtons.SetSelection(GUI.aspect_ID, GUI.aspect_start) end
    end,
  }
  SetupCustomPopup("PGR4_RESTART")
  return true
end
-- The volumetric effects turned on while the launcher has not prepared their shaders
-- (GUI.volumetric_message): the restart asked as the render scale's, through the launcher, which
-- prepares them. No: off again.
function PN_AskVolumetric()
  if GUI.volumetric_message == nil then return false end
  if CustomPopup == nil or SetupCustomPopup == nil then return false end
  if UIButtons.GetSelection(GUI.volumetric_ID) ~= 1 then return false end
  CustomPopup.Data["PGR4_VOLUMETRIC"] = {
    darken = true,
    title_text_ID = GUI.restart_title,
    message_text_ID = GUI.volumetric_message,
    next_text_ID = UIText.IDS_YES_A,
    back_text_ID = UIText.IDS_NO_B,
    next_screen = "Intro\\PX_" .. PN_Digits() .. ".lua",
    back_CB = function() UIButtons.SetSelection(GUI.volumetric_ID, 0) end,
  }
  SetupCustomPopup("PGR4_VOLUMETRIC")
  return true
end
-- XeSS chosen with its frame generation after DLSS-G ran in this session (GUI.xefg_relaunch): it
-- applies at the next launch, as Intel's plugin asks (no real-time switching between frame
-- generations); the restart asked as the render scale's. No: XeSS's frame generation off (the
-- upscaler's page), or the upscaler as it was (GRAPHICS).
function PN_AskXefg()
  if GUI.xefg_relaunch ~= true or CustomPopup == nil or SetupCustomPopup == nil then return false end
  local row = GUI.upscaler_ID
  if row == nil then row = GUI.image_ID end
  if row == nil or (PN_kinds[UIButtons.GetSelection(row)] or 0) ~= 3 then return false end
  local fg = GUI.xefg_saved
  if PN_per ~= nil then
    PN_Keep(3)
    fg = PN_per[3][3]
  end
  if GUI.xefg_ID ~= nil and PN_xmfg then
    if UIButtons.GetSelection(GUI.xefg_ID) > 0 then fg = 1 else fg = 0 end
  end
  if fg ~= 1 then return false end
  CustomPopup.Data["PGR4_XEFG"] = {
    darken = true,
    title_text_ID = GUI.restart_title,
    message_text_ID = GUI.restart_message,
    next_text_ID = UIText.IDS_YES_A,
    back_text_ID = UIText.IDS_NO_B,
    next_screen = "Intro\\PX_" .. PN_Digits() .. ".lua",
    back_CB = function()
      if PN_per ~= nil then
        PN_per[3][3] = 0
        if GUI.framegen_ID ~= nil then UIButtons.SetSelection(GUI.framegen_ID, 0) end
        if GUI.xefg_ID ~= nil then UIButtons.SetSelection(GUI.xefg_ID, 0) end
      elseif GUI.xefg_row_start ~= nil then
        UIButtons.SetSelection(row, GUI.xefg_row_start)
      end
    end,
  }
  SetupCustomPopup("PGR4_XEFG")
  return true
end
-- The split screen changed from the pause: it applies from the next race (the game lays the views
-- out at a race's load); told by the game's popup, A only, then the page saved as it would be.
function PN_TellNextRace()
  if GUI.split_start == nil or CustomPopup == nil or SetupCustomPopup == nil then return false end
  if UIButtons.GetSelection(GUI.split_ID) == GUI.split_start then return false end
  GUI.split_start = nil
  CustomPopup.Data["PGR4_SPLIT_NEXT_RACE"] = {
    darken = true,
    title_text_ID = GUI.split_title,
    message_text_ID = GUI.split_message,
    next_text_ID = UIText.IDS_CONTINUE_A,
    no_back = true,
    next_screen = "Intro\\" .. PN_save .. PN_Digits() .. ".lua",
  }
  SetupCustomPopup("PGR4_SPLIT_NEXT_RACE")
  return true
end
-- One character per row: 0-9, then a, b, c... from 10 (the sharpening's 21 steps).
PN_letters = {"a", "b", "c", "d", "e", "f", "g", "h", "i", "j", "k", "l", "m", "n", "o", "p"}
function PN_Char(s)
  if s >= 10 then return PN_letters[s - 9] end
  return "" .. s
end
-- The rows of the upscaler `kind` (1 DLSS, 2 FSR, 3 XeSS) into PN_per, or PN_per's onto them.
function PN_Keep(kind)
  if PN_per == nil or PN_per[kind] == nil then return end
  PN_per[kind][1] = UIButtons.GetSelection(GUI.mode_ID)
  PN_per[kind][2] = UIButtons.GetSelection(GUI.sharp_ID)
  if GUI.framegen_ID ~= nil then PN_per[kind][3] = UIButtons.GetSelection(GUI.framegen_ID) end
end
function PN_Load(kind)
  if PN_per == nil or PN_per[kind] == nil then return end
  UIButtons.SetSelection(GUI.mode_ID, PN_per[kind][1])
  UIButtons.SetSelection(GUI.sharp_ID, PN_per[kind][2])
  if GUI.framegen_ID ~= nil then UIButtons.SetSelection(GUI.framegen_ID, PN_per[kind][3]) end
end
function PN_Digits()
  local digits = ""
  for i = 1, #PN_rows do
    digits = digits .. PN_Char(UIButtons.GetSelection(GUI[PN_rows[i]]))
  end
  -- The upscaler's page: DLSS's, FSR's then XeSS's own values after the rows (DecodePage).
  if PN_per ~= nil and GUI.upscaler_ID ~= nil then
    PN_Keep(PN_kinds[UIButtons.GetSelection(GUI.upscaler_ID)] or 0)
    for kind = 1, 3 do
      digits = digits .. PN_Char(PN_per[kind][1]) .. PN_Char(PN_per[kind][2]) .. PN_Char(PN_per[kind][3])
    end
  end
  return digits
end
-- Another upscaler: its rows in place, with its own quality, sharpening and frame generation
-- (nothing applied before A).
function FrameUpdate(a)
  if GUI.finished == true or GUI.upscaler_start == nil then return end
  local now = UIButtons.GetSelection(GUI.upscaler_ID)
  if now ~= GUI.upscaler_start then
    PN_Keep(PN_kinds[GUI.upscaler_start] or 0)
    PN_Load(PN_kinds[now] or 0)
    GUI.upscaler_start = now
    PN_Layout()
    ActivateOptions()
  end
end
function Render() end
function End() end
function EndLoop(a) return true end
function ActivateOptions()
  if GUI.capacity ~= nil and #GUI.visible > GUI.capacity then PN_Place() end
  local chosen = GUI.visible[GUI.optionChosen + 1]
  for i = 1, #PN_rows do
    UIButtons.SetSelected(GUI[PN_rows[i]], PN_rows[i] == chosen)
  end
end
)";
  return s;
}

// Applies the page's values on the renderer's thread.
// Local change (pgr4 project): the launcher beside the game started to run it again (its shaders
// first, at the new render scale), the game closed. False if there is no launcher.
void (*g_close_game)() = nullptr;  // CloseGameWindow, defined further on
bool Pgr4RestartThroughLauncher() {
  wchar_t exe[MAX_PATH] = {};
  GetModuleFileNameW(nullptr, exe, MAX_PATH);
  const std::filesystem::path launcher = std::filesystem::path(exe).parent_path() / L"PGR4Launcher.exe";
  std::error_code ec;
  if (!std::filesystem::is_regular_file(launcher, ec)) return false;
  std::wstring command = L"\"" + launcher.wstring() + L"\" --autostart";
  STARTUPINFOW si = {sizeof(si)};
  PROCESS_INFORMATION pi = {};
  if (!CreateProcessW(launcher.c_str(), command.data(), nullptr, nullptr, FALSE, 0, nullptr,
                      launcher.parent_path().c_str(), &si, &pi))
    return false;
  AllowSetForegroundWindow(pi.dwProcessId);
  CloseHandle(pi.hThread);
  CloseHandle(pi.hProcess);
  if (g_close_game) g_close_game();
  return true;
}

// What the player changed on the page, `want` against `opened` (the values it opened with), for
// the log: "row from -> to, ...", empty when nothing.
std::string PageChanges(const Values& opened, const Values& want) {
  std::string out;
  const auto note = [&out](const char* name, int from, int to) {
    if (from == to) return;
    out += std::string(out.empty() ? "" : ", ") + name + " " + std::to_string(from) + " -> " +
           std::to_string(to);
  };
  note("upscaler", opened.upscaler, want.upscaler);
  note("dlss mode", opened.mode[1], want.mode[1]);
  note("fsr mode", opened.mode[2], want.mode[2]);
  note("xess mode", opened.mode[3], want.mode[3]);
  note("dlss sharpening", opened.sharp[1], want.sharp[1]);
  note("fsr sharpening", opened.sharp[2], want.sharp[2]);
  note("xess sharpening", opened.sharp[3], want.sharp[3]);
  note("dlss 5", opened.dlss5, want.dlss5);
  note("dlss 5 before the upscale", opened.dlss5_before, want.dlss5_before);
  note("dlss preset", opened.preset, want.preset);
  note("dlss-g", opened.framegen[1], want.framegen[1]);
  note("fsr frame generation", opened.framegen[2], want.framegen[2]);
  note("xess frame generation", opened.framegen[3], want.framegen[3]);
  note("dlss-g frames", opened.dlssfg, want.dlssfg);
  note("xess-fg frames", opened.xefg, want.xefg);
  note("scale", opened.scale, want.scale);
  note("aspect", opened.aspect, want.aspect);
  note("split screen", opened.split, want.split);
  note("msaa", opened.msaa, want.msaa);
  note("aniso", opened.aniso, want.aniso);
  note("window", opened.window, want.window);
  note("res", opened.res, want.res);
  note("fps", opened.fps, want.fps);
  note("vsync", opened.vsync, want.vsync);
  note("brightness", opened.bright, want.bright);
  note("ao", opened.gtao, want.gtao);
  note("hd", opened.hd, want.hd);
  note("reflections", opened.reflect, want.reflect);
  note("details", opened.details, want.details);
  note("crowd in 3D", opened.crowd3d, want.crowd3d);
  note("car flares", opened.car_flare, want.car_flare);
  note("volumetric", opened.volumetric, want.volumetric);
  note("blur", opened.blur, want.blur);
  return out;
}

// Local change (17/11/2026): only the rows the player changed on the page (`want` against
// `opened`, the values the page opened with: g_page_values), the others left as they are now.
// Before, every save wrote every setting from the page's values: DISPLAY wrote GRAPHICS's and the
// other way round, a value a row cannot show exactly (a brightness between its steps, a frame rate
// limit or a screen mode it does not list) was replaced by the one it showed, and a change made
// meanwhile elsewhere (the overlay) was undone.
void ApplyPage(const Values& want, const Values& opened, bool restart = false) {
  NativeRenderer* r = NativeRenderer::Live();
  if (!r) return;
  const Values now = CurrentValues();
  const std::string changes = PageChanges(opened, want);
  // The window and the screen resolution: exclusive fullscreen's mode, which a mode other than the
  // desktop's needs (borderless is at the desktop's; the window keeps its size). Another resolution
  // chosen in borderless: exclusive; borderless chosen alone: at the desktop's resolution (local
  // change, 17/11/2026: it was turned back into exclusive without a word).
  const bool res_changed = want.res != opened.res;
  if (res_changed || want.window != opened.window) {
    const std::vector<ScreenMode> modes = ScreenModes();
    ScreenMode mode =
        res_changed ? modes[std::clamp(want.res, 0, int(modes.size()) - 1)] : ChosenMode();
    int window = want.window;
    if (window == 1 && !(mode == DesktopMode())) {
      if (res_changed)
        window = 2;
      else
        mode = DesktopMode();
    }
    const std::string res = mode == DesktopMode() ? "" : ModeName(mode);
    if (res != REXCVAR_GET(fullscreen_resolution))
      rex::cvar::SetFlagByName("fullscreen_resolution", res);
    if (window != now.window) {
      rex::cvar::SetFlagByName("fullscreen_exclusive", window == 2 ? "true" : "false");
      rex::cvar::SetFlagByName("fullscreen", window != 0 ? "true" : "false");
    }
  }
  // Read where they act (the motion blur flag, the frame limiter): set as they are.
  if (want.fps != opened.fps) {
    const std::vector<FpsChoice> fps = FpsChoices();
    const FpsChoice& chosen = fps[std::clamp(want.fps, 0, int(fps.size()) - 1)];
    REXCVAR_SET(pgr4_native_present_interval, chosen.interval);
    REXCVAR_SET(pgr4_native_fps_limit, chosen.limit);
  }
  // Read at each frame.
  if (want.vsync != opened.vsync)
    rex::cvar::SetFlagByName("d3d12_present_vsync", want.vsync ? "true" : "false");
  // Read at each present.
  if (want.bright != opened.bright)
    REXCVAR_SET(pgr4_native_brightness, kBrightLevels[std::clamp(want.bright, 0, 9)]);
  // Read at each frame.
  if (want.gtao != opened.gtao) REXCVAR_SET(pgr4_native_gtao, want.gtao != 0);
  if (want.hd != opened.hd) REXCVAR_SET(pgr4_native_texture_hd, want.hd != 0);
  if (want.reflect != opened.reflect)
    REXCVAR_SET(pgr4_native_enhanced_reflections, want.reflect != 0);
  if (want.details != opened.details)
    REXCVAR_SET(pgr4_native_details, std::clamp(want.details, 0, 3));
  // Read at each of the crowd's load passes (src/pgr4_hooks.cpp).
  if (want.crowd3d != opened.crowd3d) REXCVAR_SET(pgr4_crowd_all_3d, want.crowd3d != 0);
  // Read at each of the flares' draws (pgr4-native shader_replace.cpp LightFlareFactor).
  if (want.car_flare != opened.car_flare)
    REXCVAR_SET(pgr4_native_car_flare, std::clamp(want.car_flare, 0, 2));
  if (want.volumetric != opened.volumetric)
    REXCVAR_SET(pgr4_native_volumetric, want.volumetric != 0);
  // Read at each frame (pgr4-native renderer.cpp ApplyMotionBlurRule: a race and its replay).
  if (want.blur != opened.blur) REXCVAR_SET(pgr4_disable_motion_blur, want.blur == 0);
  // Read at each frame (pgr4-native neural_rendering.cpp).
  if (want.dlss5 != opened.dlss5) {
    REXCVAR_SET(pgr4_native_dlss5, want.dlss5 != 0);
    if (want.dlss5) REXCVAR_SET(pgr4_native_dlss5_preset, want.dlss5 == 2 ? 1 : 0);
  }
  if (want.dlss5_before != opened.dlss5_before)
    REXCVAR_SET(pgr4_native_dlss5_before_upscale, want.dlss5_before != 0);
  // Read at each upscale: each upscaler's own sharpening.
  if (want.sharp[1] != opened.sharp[1])
    REXCVAR_SET(pgr4_native_sharpen_dlss, want.sharp[1] * 0.05);
  if (want.sharp[2] != opened.sharp[2])
    REXCVAR_SET(pgr4_native_sharpen_fsr, want.sharp[2] * 0.05);
  if (want.sharp[3] != opened.sharp[3])
    REXCVAR_SET(pgr4_native_sharpen_xess, want.sharp[3] * 0.05);
  r->QueueSettings([r, want, opened, changes, restart] {
    bool recreate = false, rebuild = false, msaa = false, aniso = false;
    if (want.upscaler != opened.upscaler) {
      if (want.upscaler) {
        const bool dlss = want.upscaler == 1;
        // Local change (branch xe): XeSS's switch too (Upscaler::Initialize: XeSS first).
        const bool xess = want.upscaler == 3;
        if (dlss != REXCVAR_GET(pgr4_native_dlss) || xess != REXCVAR_GET(pgr4_native_xess))
          recreate = true;
        REXCVAR_SET(pgr4_native_dlss, dlss);
        REXCVAR_SET(pgr4_native_xess, xess);
      }
      r->RequestUpscaler(want.upscaler != 0);
    }
    // Each upscaler its own quality mode (local change, 17/11/2026), the upscaler on or not; the
    // one in use made again when its own changed.
    if (want.mode[1] != opened.mode[1]) {
      REXCVAR_SET(pgr4_native_dlss_mode, std::string(kModes[want.mode[1]]));
      if (want.upscaler == 1) recreate = true;
    }
    // Read at each upscale: Streamline makes DLSS again with it at the next one, no restart
    // (upscaler.cpp EvaluateDlss, its options_key; sl.dlss dlssEntry.cpp, modeOrSizeOrPresetChanged).
    if (want.preset != opened.preset)
      REXCVAR_SET(pgr4_native_dlss_preset,
                  std::string(kDlssPresets[std::clamp(want.preset, 0, int(std::size(kDlssPresets)) - 1)]));
    if (want.mode[2] != opened.mode[2]) {
      REXCVAR_SET(pgr4_native_fsr_mode, std::string(kModes[want.mode[2]]));
      if (want.upscaler == 2) recreate = true;
    }
    if (want.mode[3] != opened.mode[3]) {
      REXCVAR_SET(pgr4_native_xess_mode, std::string(kModes[want.mode[3]]));
      if (want.upscaler == 3) recreate = true;
    }
    // Each frame generation its own choice (local change, 17/11/2026; before, both followed the
    // row whichever upscaler it was shown for): DLSS-G its row's, or its multiplier's with Multi
    // Frame Generation, FSR's its own.
    if (MfgRow()) {
      if (want.dlssfg != opened.dlssfg) {
        REXCVAR_SET(pgr4_native_dlss_fg, want.dlssfg > 0);
        if (want.dlssfg > 0) REXCVAR_SET(pgr4_native_dlss_fg_frames, want.dlssfg);
      }
    } else if (want.framegen[1] != opened.framegen[1]) {
      REXCVAR_SET(pgr4_native_dlss_fg, want.framegen[1] == 1);
    }
    if (want.framegen[2] != opened.framegen[2])
      REXCVAR_SET(pgr4_native_frame_generation, want.framegen[2] == 1);
    // XeSS-FG (branch xe): read at each frame; its proxy swapchain made or left at the next frame
    // (11/12/2026: NativeRenderer::FollowXessFgSwapchain, no restart).
    // Local change (13/12/2026): its multipliers' row on an Intel GPU (XessMfgRow), as DLSS-G's;
    // the count applied at the next present (xess.cpp BeforePresent: xefgSwapChainSetNumInterpolatedFrames).
    if (XessMfgRow()) {
      if (want.xefg != opened.xefg) {
        REXCVAR_SET(pgr4_native_xess_fg, want.xefg > 0);
        if (want.xefg > 0) REXCVAR_SET(pgr4_native_xess_fg_frames, want.xefg);
      }
    } else if (want.framegen[3] != opened.framegen[3]) {
      REXCVAR_SET(pgr4_native_xess_fg, want.framegen[3] == 1);
    }
    if (want.upscaler && r->CanFsrFrameGeneration()) r->RequestFsrFrameGeneration();
    if (!want.upscaler && want.msaa != opened.msaa) {
      REXCVAR_SET(pgr4_native_msaa, kMsaa[want.msaa]);
      msaa = true;
    }
    if (want.scale != opened.scale) {
      REXCVAR_SET(pgr4_native_resolution_scale, want.scale + 1);
      rebuild = true;
    }
    // The image format: read at the start (pgr4-native fidelityfx.cpp), saved for the restart the
    // page asked for.
    if (want.aspect != opened.aspect)
      REXCVAR_SET(pgr4_render_height,
                  kAspects[std::clamp(want.aspect, 0, int(std::size(kAspects)) - 1)]);
    // Local change (25/11/2026): the split screen's layout, read at each race's load (src/pgr4_hooks.cpp
    // Pgr4SideBySideHook), and our renderer's side by side views (renderer.cpp SwitchUpscaler, again
    // through the MSAA's request, the same samples).
    if (want.split != opened.split) {
      REXCVAR_SET(pgr4_split_side_by_side, want.split == 1);
      msaa = true;
    }
    if (want.aniso != opened.aniso) {
      REXCVAR_SET(pgr4_native_anisotropy, kAniso[want.aniso]);
      aniso = true;  // local change (08/12/2026): the samplers only (RequestAnisotropy)
    }
    // The render scale asked for a restart: saved, the game started again (no launcher: live).
    // The upscaler as chosen, or as it is now when the page left it (its switch above is
    // between frames, after this).
    const std::string saved = pgr4::native::SaveRendererSettings(
        want.upscaler != opened.upscaler ? want.upscaler != 0 : r->upscaler_on());
    REXLOG_INFO("PGR4 menu: settings applied ({}); {}", changes.empty() ? "nothing changed" : changes,
                saved);
    if (restart && Pgr4RestartThroughLauncher()) {
      REXLOG_INFO("PGR4 menu: restarting through the launcher");
      return;
    }
    if (recreate) r->RequestUpscalerRecreate();
    if (msaa) r->RequestMsaa();
    if (rebuild) r->RequestRebuild();
    if (aniso) r->RequestAnisotropy();  // RebuildPipeline drops it when both
  });
}


// The script sub_82883D30 serves instead of the found file, empty when none.
std::string g_script;
size_t g_script_pos = 0;
int g_names_logged = 0;

bool EndsWith(std::string_view s, std::string_view end) {
  return s.size() >= end.size() && s.substr(s.size() - end.size()) == end;
}

// Guest UTF-16BE copies of our texts, made at their first lookup in a language.
std::mutex g_text_mutex;
uint32_t g_text_guest[kLangCount][kTextCount] = {};

uint32_t GuestText(Lang lang, Text t) {
  std::lock_guard<std::mutex> lock(g_text_mutex);
  static std::unordered_map<int, uint32_t> fps_guest;  // by rate and interval
  static std::unordered_map<int64_t, uint32_t> res_guest;  // by screen mode
  const ScreenMode res = IsResText(t) ? ResMode(t) : ScreenMode{};
  uint32_t& cached = IsFpsText(t)   ? fps_guest[g_screen_hz * 8 + int(t - kFpsDiv1)]
                     : IsResText(t) ? res_guest[int64_t(res.width) << 32 | res.height]
                                    : g_text_guest[lang][t];
  if (cached) return cached;
  const std::u16string_view text = TextIn(lang, t);
  auto* memory = rex::system::kernel_memory();
  const uint32_t bytes = uint32_t((text.size() + 1) * 2);
  const uint32_t addr = memory->SystemHeapAlloc(bytes);
  if (!addr) return 0;
  auto* out = memory->TranslateVirtual<uint8_t*>(addr);
  for (size_t i = 0; i <= text.size(); ++i) {
    const char16_t c = i < text.size() ? text[i] : u'\0';
    out[2 * i] = uint8_t(c >> 8);
    out[2 * i + 1] = uint8_t(c & 0xFF);
  }
  cached = addr;
  return addr;
}

// A guest UTF-16BE text (0: none).
std::u16string ReadGuestText(const uint8_t* base, uint32_t addr, size_t limit = 64) {
  std::u16string text;
  if (!addr) return text;
  for (const uint8_t* p = base + addr; (p[0] | p[1]) && text.size() < limit; p += 2)
    text.push_back(char16_t((p[0] << 8) | p[1]));
  return text;
}

// The game's language, from its own IDS_GRAPHICS (and IDS_OPTIONS) text, kept for the text's
// address.
uint32_t g_lang_graphics = 0;
Lang g_lang = kEn;

// The last script the find hook was asked for.
std::string g_last_screen;
std::atomic<bool> g_in_game_screen{false};  // the last screen was a race's (InGame\...)
std::atomic<bool> g_driving_screen{false};  // ... one where the vehicle is driven (local change, 30/12/2026)
std::atomic<bool> g_title_screen{false};    // the last screen was the title's (Intro\StartScreen.lua)
// The last screen shows a race, the garage (InGame\GarageHUD.lua), a replay or the photo mode
// over them: where the GTAO applies (pgr4-native scene_effects.cpp).
std::atomic<bool> g_gtao_screen{false};

// The pause menu's entry chosen (GetSelection answered OPTIONS for it): the page to serve in place
// of Ingame\IngameOptions.lua.
enum PauseTarget { kPauseNone, kPauseDisplay, kPauseGraphics };
std::atomic<PauseTarget> g_pause_target{kPauseNone};
// From Ingame\PauseMenu.lua's load to its first entry: its table.getn calls (both of
// GUI.currentUI, its frame's height and a debug print) count the two entries it will get.
std::atomic<bool> g_pause_sizing{false};
// Their values in the pause menu (its own are 1-8 and -99), and its OPTIONS (OP_OPTIONS).
constexpr double kPauseDisplayValue = 9001, kPauseGraphicsValue = 9002, kPauseOptionsValue = 4;

}  // namespace

// The title screen (Intro\StartScreen.lua) quits on B, after the game's own confirmation popup
// (CustomPopup.Data, SetupCustomPopup: its texts IDS_QUIT and IDS_ARE_YOU_SURE_QUIT, A yes, B no).
// The game's script is read as it would be (sub_82883D30 after the find) and given back inside a
// Lua chunk that loads it (loadstring takes compiled chunks), then wraps its MessageUpdate: B opens
// the popup, every other message goes to the game's. Yes goes to Intro\PGR4_Quit.lua, which closes
// the window as its close button does.
REX_EXTERN(__imp__sub_82883CC0);
REX_EXTERN(__imp__sub_82883D30);
bool EndsWithNoCase(std::string_view s, std::string_view end) {
  if (s.size() < end.size()) return false;
  for (size_t i = 0; i < end.size(); ++i)
    if (std::tolower(static_cast<unsigned char>(s[s.size() - end.size() + i])) !=
        std::tolower(static_cast<unsigned char>(end[i])))
      return false;
  return true;
}
constexpr uint32_t kScriptReadPos = 0x82CA976C;  // sub_82883D30's offset in the found file (-1: none)
constexpr const char* kQuitScreen =
    "function Init() end function StartLoop(a) return true end function MessageUpdate(m,a,b,c,d) "
    "end function FrameUpdate(t) end function Render() end function End() end "
    "function EndLoop(a) return true end";
// The game's script `name` (the loader's find at hand in ctx), read as the loader would, inside a
// Lua chunk that runs it (loadstring takes compiled chunks) and then `after`; empty if it could
// not be read.
std::string WrapGameScript(PPCContext& ctx, uint8_t* base, const std::string& name,
                           const std::string& after, const std::string& before = {}) {
  const PPCContext saved = ctx;
  __imp__sub_82883CC0(ctx, base);  // the game's find, as the loader asked
  ctx = saved;
  static uint32_t buffer = 0;
  constexpr uint32_t kChunk = 0x10000;
  if (!buffer) buffer = rex::system::kernel_memory()->SystemHeapAlloc(kChunk);
  if (!buffer) return {};
  const uint32_t pos = rex::memory::load_and_swap<uint32_t>(base + kScriptReadPos);
  rex::memory::store_and_swap<uint32_t>(base + kScriptReadPos, 0);
  std::string bytes;
  for (int i = 0; i < 256; ++i) {
    ctx.r3.u64 = buffer;
    ctx.r4.u64 = kChunk;
    __imp__sub_82883D30(ctx, base);
    const uint32_t n = ctx.r3.u32;
    if (!n || n > kChunk) break;
    bytes.append(reinterpret_cast<const char*>(base + buffer), n);
  }
  ctx = saved;
  rex::memory::store_and_swap<uint32_t>(base + kScriptReadPos, pos);
  if (bytes.size() < 12 || bytes.compare(0, 4, "\x1bLua") != 0) {
    REXLOG_WARN("PGR4 menu: {} read as {} bytes, not a Lua chunk: left as it is", name,
                bytes.size());
    return {};
  }
  std::string s = "local pgr4_chunk = loadstring(\"";
  s.reserve(bytes.size() * 4 + 1024);
  for (const unsigned char c : bytes) {
    if (c >= 0x20 && c < 0x7F && c != '"' && c != '\\') {
      s += char(c);
    } else {
      char esc[5];
      std::snprintf(esc, sizeof(esc), "\\%03u", unsigned(c));
      s += esc;
    }
  }
  s += "\")\n" + before + "\npgr4_chunk()\n" + after;
  return s;
}

// Local change (29/12/2026, issue 64): a controller that starts from the title screen without a
// profile takes player 1's place first (pgr4_profile.cpp, pgr4_pad_takes_place), then its press goes
// on. Asked through PhotoMode.EnumeratePhotos(what, kPlaceKind, pad) (its hook below).
constexpr double kPlaceKind = 92.0;
double Pgr4PadPlace(double what, double pad);  // pgr4_profile.cpp

std::string StartScreenQuit(PPCContext& ctx, uint8_t* base, const std::string& name) {
  std::string s = WrapGameScript(ctx, base, name, R"lua(
CustomPopup.Data["PGR4_QUIT_GAME"] = {
  darken = true,
  title_text_ID = )lua" + Id(kQuitTitle) + R"lua(,
  message_text_ID = )lua" + Id(kQuitMessage) + R"lua(,
  next_text_ID = UIText.IDS_YES_A,
  back_text_ID = UIText.IDS_NO_B,
  next_screen = "Intro\\PGR4_Quit.lua",
}
local function pgr4_place(what, pad)
  return PhotoMode.EnumeratePhotos(what, )lua" + std::to_string(int(kPlaceKind)) + R"lua(, pad)
end
local pgr4_init = Init
function Init()
  pgr4_place(2, 0)
  pgr4_init()
  SetupInfoText()lua" + Id(kQuitHint) + R"lua(, 1.0, false)
  SetupInfoText()lua" + Id(kVersionTag) + R"lua(, 1.0, true)
end
local pgr4_message_update = MessageUpdate
function MessageUpdate(message, a, b, c, d)
  if message == "BUTTON_BACK" then
    SetupCustomPopup("PGR4_QUIT_GAME")
    return
  end
  -- A controller without a profile: its place first, the press after (FrameUpdate).
  if message == "BUTTON_NEXT" and a ~= 0 and Profile.NeedToBlag(a) == true and pgr4_place(1, a) == 1 then
    return false
  end
  return pgr4_message_update(message, a, b, c, d)
end
local pgr4_frame_update = FrameUpdate
function FrameUpdate(t)
  local pad = pgr4_place(0, 0)
  if pad >= 0 and UIScreen.IsPopupActive() == false then
    if pad >= 10 then
      MessageUpdate("BUTTON_NEXT", pad - 10, 0, 0, 0)
    else
      pgr4_message_update("BUTTON_NEXT", pad, 0, 0, 0)
    end
    return
  end
  return pgr4_frame_update(t)
end
)lua");
  if (!s.empty()) REXLOG_INFO("PGR4 menu: the title screen with B to quit");
  return s;
}

// The multiplayer menu (Intro\MultiPlayerMenu.lua): its help line, which GUIBank's SetupSlideMenu
// draws dark grey ("255 45 45 45") for every slide menu, white over this one's dark picture. The
// menu's table goes through UIButtons.AddButton during Init: its help_colour changed there.
// The controls screen (Options\Controllers.lua) with a PlayStation controller: its labels sit
// around the controller's picture at GUI.button_positions (1 left stick, 7 d-pad, ...), set for
// the Xbox 360 controller, whose left stick is above its d-pad. The DualSense's d-pad is above
// its left stick: those two places swapped. The picture is textures\playstation's.
// Local change (01/01/2027): with the stunt on the left stick's click (src/pgr4_pad_taunt.cpp), its
// label under the left stick's, as far as the game sets its own two by two (LB at 123, LT at 143).
std::string ControllersScreen(PPCContext& ctx, uint8_t* base, const std::string& name, bool playstation,
                              bool click) {
  std::string lua;
  if (playstation) {
    lua += R"lua(
if GUI ~= nil and GUI.button_positions ~= nil then
  local p = GUI.button_positions
  p[1], p[7] = p[7], p[1]
end
)lua";
  }
  if (click) {
    lua += R"lua(
local pgr4_init = Init
function Init()
  pgr4_init()
  local stick, label = GUI.button_positions[1], GUI.controller_button
  label.text, label.justify = )lua" +
           std::to_string(kTauntClick) + R"lua(, GUI.button_justify[1]
  label.x, label.y = stick.x, stick.y - 60 + 20
  UIButtons.AddButton(label)
end
)lua";
  }
  return WrapGameScript(ctx, base, name, lua);
}

// The career's garage choice (CareerMode\Garage.lua) with --pgr4_unlock_all: its Init makes the
// garages above the career's Rating (0 amateur, 1 pro, 2 hotshot, 3 master) unselectable
// (UIButtons.SetMenuItemActive(menu, i, false)); left selectable. OfflineCareer.GoingToGarage
// takes any of the 4.
std::string GarageAllUnlocked(PPCContext& ctx, uint8_t* base, const std::string& name) {
  return WrapGameScript(ctx, base, name, R"lua(
local pgr4_init = Init
function Init()
  local set_active = UIButtons.SetMenuItemActive
  UIButtons.SetMenuItemActive = function(menu, item, active, ...)
    if active == false then return end
    return set_active(menu, item, active, ...)
  end
  pgr4_init()
  UIButtons.SetMenuItemActive = set_active
end
)lua");
}

// Local change (04/12/2026, issue 43, Tazz: « enhanced / original (à la place de oui) / non »,
// the game's own row): Options\General.lua's VIBRATION row (GUI.vibration_select_ID, made by
// SetupVariableSpinner then UIButtons.AddItem(row, 0, IDS_OFF, false) and (row, 1, IDS_ON, false),
// its value opts.Vibration from Profile.GetOptionsVars, saved by SetOptionsVars) with ORIGINAL (2)
// and ENHANCED (1) in place of ON: OFF, ORIGINAL, ENHANCED in the spinner's order, ORIGINAL
// between the two others whichever way it turns. The script's chunk makes GUI anew, so the row's
// id is this page's. The values' meaning: VibrationEnhanced (pgr4_hooks.cpp).
std::string VibrationModesLua() {
  return R"lua(
local pgr4_vib_init = Init
function Init()
  local add = UIButtons.AddItem
  UIButtons.AddItem = function(menu, item, text, ...)
    if GUI.vibration_select_ID ~= nil and menu == GUI.vibration_select_ID and item == 1 then
      add(menu, 2, )lua" +
         Id(kVibOriginal) + R"lua(, ...)
      return add(menu, 1, )lua" +
         Id(kVibEnhanced) + R"lua(, ...)
    end
    return add(menu, item, text, ...)
  end
  pgr4_vib_init()
  UIButtons.AddItem = add
end
)lua";
}

// Local change (04/12/2026, Tazz: « ajouter le choix vibration dans le menu options de la pause en
// course », « ajouter en dessous de vibration dans les deux menu (course et principal) une option
// sous vibration »): the race pause's OPTIONS get the VIBRATION row of OPTIONS > GENERAL (its same
// values, saved with the page's A), and both pages the DualSense row under VIBRATION.
REXCVAR_DECLARE(bool, pgr4_rumble_pad_dualsense);  // pgr4_hooks.cpp
// Local change (05/12/2026, Tazz: « et comme on sait reconaitre les manette tu va le griser de la
// même manière que sur originale quand la manette n'est pas une dual sense »): the DualSense row
// shown OFF, faded and passed by UP and DOWN (AdaptiveRowLua, as VIBRATION not on ENHANCED does)
// while no DualSense is connected (rex::input::DualSenseConnected: any pad of SDL's type PS5, the
// Edge too; a DualShock 4 has no adaptive triggers), read as the page opens; the player's value
// kept and saved as it is.
// Local change (05/12/2026, Tazz: « renommer adaptive trigger par DualSense Effects »), then
// (08/12/2026 17:09, Tazz: « on va créer 3 profils dualsenses effect a la place de ON, equilibré /
// confort / dur [...] equilibré sera notre profil actuelle »; 17:35: « l'ordre de dualsenses effect
// doit être dur / équilbré / léger / off », COMFORT named LIGHT): the row DUALSENSE EFFECTS
// (kDsEffectsRow) offers STRONG, BALANCED, LIGHT (kDsPresetFirst + 2, + 0, + 1:
// pgr4_rumble_ds_preset, which picks the triggers' resistance tops: pgr4_haptics.cpp) and OFF (0:
// pgr4_rumble_pad_dualsense false, both adaptive triggers freed). BALANCED is the former ON.
REXCVAR_DECLARE(int32_t, pgr4_rumble_ds_preset);  // pgr4_hooks.cpp
// The presets' values in the row (apart from 0, OFF; 1 and 2 were the former ON and ARCADE).
constexpr int kDsPresetFirst = 11;
// The row's state as the page opens, for its log line: no DualSense connected.
bool AdaptiveNoDualSense() { return !rex::input::DualSenseConnected(); }
// The row's value and state as the page opens, for its log line (the VIBRATION row may fade it
// too, in the page's Lua).
std::string AdaptiveRowState() {
  static const char* const kPresetNames[3] = {"balanced", "light", "strong"};
  const int preset = std::clamp(int(REXCVAR_GET(pgr4_rumble_ds_preset)), 0, 2);
  const char* value = REXCVAR_GET(pgr4_rumble_pad_dualsense) ? kPresetNames[preset] : "off";
  return fmt::format("(the player's {}; a DualSense {}; {})", value,
                     rex::input::DualSenseConnected() ? "connected" : "not connected",
                     AdaptiveNoDualSense() ? "shown OFF, faded" : "shown as the player's");
}
// pgr4_hooks.cpp: DUALSENSE EFFECTS OFF (pgr4_rumble_pad_dualsense false), written to pgr4.toml
// when it changes.
void Pgr4SetDualSenseEffectsOff(const char* page);
// pgr4_hooks.cpp: the DUALSENSE EFFECTS preset 0-2 set (pgr4_rumble_ds_preset, and
// pgr4_rumble_pad_dualsense on), written to pgr4.toml when it changes.
void Pgr4SetDualSensePreset(int preset, const char* page);
// The DUALSENSE EFFECTS rows' save, through PhotoMode.EnumeratePhotos(selection, kind, page)
// (its hook, sub_825DEF08): page 1 OPTIONS > GENERAL, 2 the race pause's OPTIONS.
constexpr double kAdaptiveKind = 94.0;

// The DUALSENSE EFFECTS row made with the game's own SetupVariableSpinner (Screens\GUIBank.lua:
// it only fills GUIBank.variable_spinner and adds the button) at y, its other arguments the row
// above's: STRONG, BALANCED, LIGHT and OFF, the value pgr4_rumble_pad_dualsense (off 0) and
// pgr4_rumble_ds_preset (kDsPresetFirst + preset) give as the page opens.
// Tazz (04/12/2026): « en original il faut bien sur que gachette adapative devienne une option non
// accessible car forcement désactivé ». The triggers run with ENHANCED alone (pgr4_hooks.cpp,
// pad_ds: pgr4_rumble_pad_dualsense and VibrationEnhanced), so with VIBRATION on another value
// (read from its row as it is now: at the page's Init, after each message and each frame) the row
// shows OFF, faded as the game fades what cannot be chosen (UIButtons.ChangeButtonColour(id,
// "128 255 255 255"), back with "255 255 255 255": MedalPursuitEventEndOfEventMenu.lua's
// fadedOutColour), and UP and DOWN go past it; the player's own value is kept, shown again with
// ENHANCED and the one saved.
std::string AdaptiveRowLua() {
  const int preset = std::clamp(int(REXCVAR_GET(pgr4_rumble_ds_preset)), 0, 2);
  return std::string("\nlocal pgr4_adaptive_no_dualsense = ") +
         (AdaptiveNoDualSense() ? "true" : "false") +
         R"lua(
local function pgr4_adaptive_row(spinner, y, ...)
  local id = spinner()lua" +
         Id(kDsEffectsRow) + R"lua(, y, ...)
  UIButtons.AddItem(id, )lua" + std::to_string(kDsPresetFirst + 2) + ", " + Id(kDsPresetStrong) + R"lua(, false)
  UIButtons.AddItem(id, )lua" + std::to_string(kDsPresetFirst) + ", " + Id(kDsPresetBalanced) + R"lua(, false)
  UIButtons.AddItem(id, )lua" + std::to_string(kDsPresetFirst + 1) + ", " + Id(kDsPresetComfort) + R"lua(, false)
  UIButtons.AddItem(id, 0, )lua" + Id(kDsEffectsOff) +
         R"lua(, false)
  GUI.pgr4_adaptive_choice = )lua" +
         (!REXCVAR_GET(pgr4_rumble_pad_dualsense) ? std::string("0")
                                                  : std::to_string(kDsPresetFirst + preset)) +
         R"lua(
  GUI.pgr4_adaptive_open = true
  UIButtons.SetSelection(id, GUI.pgr4_adaptive_choice)
  return id
end
local function pgr4_adaptive_allowed(v)
  if pgr4_adaptive_no_dualsense then return false end
  if type(v) ~= "number" then return true end
  return v == 1
end
local function pgr4_adaptive_refresh(v)
  local id = GUI.pgr4_adaptive_ID
  if id == nil then return end
  local open = pgr4_adaptive_allowed(v)
  if open == GUI.pgr4_adaptive_open then return end
  GUI.pgr4_adaptive_open = open
  if open then
    UIButtons.SetSelection(id, GUI.pgr4_adaptive_choice)
    UIButtons.ChangeButtonColour(id, "255 255 255 255")
  else
    GUI.pgr4_adaptive_choice = UIButtons.GetSelection(id)
    UIButtons.SetSelection(id, 0)
    UIButtons.ChangeButtonColour(id, "128 255 255 255")
  end
end
local function pgr4_adaptive_saved()
  if GUI.pgr4_adaptive_open then return UIButtons.GetSelection(GUI.pgr4_adaptive_ID) end
  return GUI.pgr4_adaptive_choice
end
)lua";
}

// Options\General.lua (Screens_Options_General: rows 0 to 6 at y + options_cr each, VIBRATION
// the last, made by SetupVariableSpinner(IDS_VIBRATION, y, 320, x, 1); GUI.maxOption 6, UP and
// DOWN wrapping around it; ActivateOptions deselecting the seven by name and selecting
// GUI.optionChosen 0 to 6; BUTTON_NEXT saving when GUI.finished is not set): the DUALSENSE
// EFFECTS row 7 made just after VIBRATION's, one options_cr under it, GUI.maxOption 7,
// ActivateOptions selecting it at 7, BUTTON_NEXT handing its value over before the game's save.
// Not open (AdaptiveRowLua): DOWN from VIBRATION wraps to row 0, UP from row 0 stops on VIBRATION.
// Tazz (04/12/2026): « tu as oublié de mettre le scroll comme on l'a mis sur display »: the eight
// rows scrolled as our DISPLAY page scrolls (PageScript's PN_Place, the same frame,
// GetDefaultFrame(113.33, safe_top, 453.33, safe_bottom - 30), taken from the page's
// SetupFrameTitle(frame, ...)): each row's place noted after Init (UIButtons.GetPosition), the
// rows the frame holds from the first row's place down to its bottom, and at each ActivateOptions
// those shown one under the other from the first row's place, with a row more past the chosen one,
// the others out of the frame (y -4000). All of them held: placed as the game placed them.
std::string AdaptiveGeneralLua() {
  return AdaptiveRowLua() + R"lua(
local function pgr4_adaptive_vibration()
  if GUI.vibration_select_ID == nil then return nil end
  return UIButtons.GetSelection(GUI.vibration_select_ID)
end
local pgr4_general_rows = {"speedo_select_ID", "garage_stick_select_ID",
  "names_above_cars_select_ID", "gears_select_ID", "garage_y_select_ID", "language_select_ID",
  "vibration_select_ID", "pgr4_adaptive_ID"}
local function pgr4_general_scroll_setup()
  GUI.pgr4_pos = nil
  local pos = {}
  for i = 1, #pgr4_general_rows do
    local id = GUI[pgr4_general_rows[i]]
    if id == nil then return end
    local px, py, pz = UIButtons.GetPosition(id)
    pos[i] = {px, py, pz}
  end
  local dy = pos[2][2] - pos[1][2]
  local f = GUI.pgr4_frame
  if dy <= 0 or f == nil or f.y == nil or f.height == nil then return end
  GUI.pgr4_row_dy = dy
  GUI.pgr4_capacity = math.max(4, math.floor((f.y + f.height - pos[1][2]) / dy))
  GUI.pgr4_scroll = 0
  GUI.pgr4_pos = pos
end
local function pgr4_general_place()
  local pos = GUI.pgr4_pos
  if pos == nil then return end
  local n = #pgr4_general_rows
  local capacity = GUI.pgr4_capacity
  if capacity >= n then return end
  local margin = 0
  if capacity >= 3 then margin = 1 end
  local chosen = GUI.optionChosen
  if chosen - margin < GUI.pgr4_scroll then GUI.pgr4_scroll = chosen - margin end
  if chosen + margin >= GUI.pgr4_scroll + capacity then GUI.pgr4_scroll = chosen + margin - capacity + 1 end
  if GUI.pgr4_scroll < 0 then GUI.pgr4_scroll = 0 end
  if GUI.pgr4_scroll > n - capacity then GUI.pgr4_scroll = n - capacity end
  for i = 1, n do
    local p = pos[i]
    local s = i - 1 - GUI.pgr4_scroll
    if s >= 0 and s < capacity then
      UIButtons.ChangePosition(GUI[pgr4_general_rows[i]], p[1], pos[1][2] + s * GUI.pgr4_row_dy, p[3])
    else
      UIButtons.ChangePosition(GUI[pgr4_general_rows[i]], p[1], -4000, p[3])
    end
  end
end
local pgr4_adaptive_init = Init
function Init()
  local spinner, title = SetupVariableSpinner, SetupFrameTitle
  SetupFrameTitle = function(frame, ...)
    GUI.pgr4_frame = frame
    return title(frame, ...)
  end
  SetupVariableSpinner = function(text, y, ...)
    local id = spinner(text, y, ...)
    if text == UIText.IDS_VIBRATION and GUI.pgr4_adaptive_ID == nil then
      GUI.pgr4_adaptive_ID = pgr4_adaptive_row(spinner, y + UIGlobals.options_cr, ...)
    end
    return id
  end
  pgr4_adaptive_init()
  SetupVariableSpinner, SetupFrameTitle = spinner, title
  if GUI.pgr4_adaptive_ID ~= nil then
    GUI.pgr4_adaptive_index = GUI.maxOption + 1
    GUI.maxOption = GUI.pgr4_adaptive_index
    pgr4_adaptive_refresh(pgr4_adaptive_vibration())
    pgr4_general_scroll_setup()
    ActivateOptions()
  end
end
local pgr4_adaptive_activate = ActivateOptions
function ActivateOptions()
  pgr4_adaptive_activate()
  if GUI.pgr4_adaptive_ID ~= nil then
    UIButtons.SetSelected(GUI.pgr4_adaptive_ID, GUI.optionChosen == GUI.pgr4_adaptive_index)
    pgr4_general_place()
  end
end
local pgr4_adaptive_message = MessageUpdate
function MessageUpdate(msg, ...)
  if msg == "BUTTON_NEXT" and GUI.finished ~= true and GUI.pgr4_adaptive_ID ~= nil then
    PhotoMode.EnumeratePhotos(pgr4_adaptive_saved(), )lua" +
         std::to_string(int(kAdaptiveKind)) + R"lua(, 1)
  end
  local r = pgr4_adaptive_message(msg, ...)
  if GUI.pgr4_adaptive_ID ~= nil then
    pgr4_adaptive_refresh(pgr4_adaptive_vibration())
    if not GUI.pgr4_adaptive_open and GUI.optionChosen == GUI.pgr4_adaptive_index then
      if msg == "BUTTON_DOWN" then
        GUI.optionChosen = 0
      else
        GUI.optionChosen = GUI.pgr4_adaptive_index - 1
      end
      ActivateOptions()
    end
  end
  return r
end
local pgr4_adaptive_frame = FrameUpdate
function FrameUpdate(...)
  local r = pgr4_adaptive_frame(...)
  if GUI.pgr4_adaptive_ID ~= nil then pgr4_adaptive_refresh(pgr4_adaptive_vibration()) end
  return r
end
)lua";
}

// Local change (30/12/2026, Tazz: « un choix pour afficher ce compteur en vue cockpit », « là où on trouve les
// vibrations », « au-dessus de CARTE »): the race pause's OPTIONS have the cockpit's gauge (pgr4_hooks.cpp,
// pgr4_cockpit_gauge) between the game's SPEEDO HUD and its MAP, the last of its rows and there in every race
// (map_exist), one options_cr lower; OFF or ON as the game's own, saved by A through
// PhotoMode.EnumeratePhotos(value, kind). Under it its size, in percents of the bumper view's (Tazz, the same day: « de
// 50 à 100 % par tranche de 5 % »), then its place, the middle or the right (« centre ou droite, et centre par défaut »),
// but in split screen, whose gauge is another one, never reduced nor moved.
REXCVAR_DECLARE(bool, pgr4_cockpit_gauge);
REXCVAR_DECLARE(double, pgr4_cockpit_gauge_size);
void Pgr4SetCockpitGauge(bool on);
REXCVAR_DECLARE(bool, pgr4_cockpit_gauge_right);
void Pgr4SetCockpitGaugeSize(int percent);
void Pgr4SetCockpitGaugeRight(bool right);
int32_t Pgr4NumViewports();  // src/pgr4_hooks.cpp
void Pgr4SplitLayoutDue(bool due);  // src/pgr4_hooks.cpp: a loading screen shown
int CockpitGaugePercent() {  // the row's nearest to the setting
  const double size = REXCVAR_GET(pgr4_cockpit_gauge_size);
  return int(std::lround(std::clamp(size > 0.0 ? size : 1.0, 0.5, 1.0) * 20.0)) * 5;
}
constexpr double kCockpitGaugeKind = 90.0;
// Ingame\IngameOptions.lua, the race pause's OPTIONS (Screens_InGame_IngameOptions: its rows,
// each there or not by race, made by SetupVariableSpinner(text, y, 320, x) at y + options_cr
// each inside GUI.effects_scroll_group, put in GUI.options_ID[GUI.maxOption] (from 1) with
// GUI.maxOption + 1; then SetupGroupEnd twice, the first ending the scrolling group, and
// GUI.lower_clip from the last y; the scroll bar's thumb from the rows' count,
// SetupFrameScrollBar(frame, true, (h / (options_cr n)) h, ...) with h = frame.height -
// frame_mainbox_offset_y - 28; A saving a table of its own rows through
// Profile.SetOptionsVars, which writes only the fields given (sub_825E2388, read in full),
// B leaving; UP and DOWN stopping at the first and last rows; the values from
// currentHUDOptions, Profile.GetOptionsVars(-1)). Here, at the first SetupGroupEnd after its
// rows (GUIBank's helpers never call it), VIBRATION (as OPTIONS > GENERAL's: OFF, ORIGINAL,
// ENHANCED) and DUALSENSE EFFECTS one options_cr
// under the last row, each in GUI.options_ID; lower_clip and the thumb for them; A saving
// Vibration as OPTIONS > GENERAL does (Profile.SetOptionsVars, then
// Profile.ChangeControllerRumble: sub_825E4020, which only copies the main profile's byte to its
// pad, sub_8230FE08) and handing DUALSENSE EFFECTS' value over, after the game's own save.
// DUALSENSE EFFECTS not open (AdaptiveRowLua), the last row: DOWN stops on the one above it.
std::string PauseOptionsLua() {
  const bool size_row = Pgr4NumViewports() < 2;
  std::string size_items;
  for (int i = kCockpitGauge100 - kCockpitGauge50; size_row && i >= 0; --i)  // RIGHT goes to the item added before
    size_items += "      UIButtons.AddItem(id, " + std::to_string(50 + 5 * i) + ", " + Id(Text(kCockpitGauge50 + i)) +
                  ", false)\n";
  if (size_row)
    size_items = "      id = spinner(" + Id(kCockpitGaugeSizeRow) + ", y, a, b, c)\n" + size_items +
                 "      UIButtons.SetSelection(id, " + std::to_string(CockpitGaugePercent()) + R"lua()
      GUI.options_ID[GUI.maxOption] = id
      GUI.maxOption = GUI.maxOption + 1
      GUI.pgr4_cockpit_size_ID = id
      y = y + UIGlobals.options_cr
      id = spinner()lua" + Id(kCockpitGaugePlaceRow) + R"lua(, y, a, b, c)
      UIButtons.AddItem(id, 3, )lua" + Id(kCockpitGaugeRight) + R"lua(, false)
      UIButtons.AddItem(id, 2, )lua" + Id(kCockpitGaugeMiddle) + R"lua(, false)
      UIButtons.SetSelection(id, )lua" + (REXCVAR_GET(pgr4_cockpit_gauge_right) ? "3" : "2") + R"lua()
      GUI.options_ID[GUI.maxOption] = id
      GUI.maxOption = GUI.maxOption + 1
      GUI.pgr4_cockpit_place_ID = id
      y = y + UIGlobals.options_cr
)lua";
  const std::string vib_items = "        UIButtons.AddItem(id, 2, " + Id(kVibOriginal) +
                                ", false)\n        UIButtons.AddItem(id, 1, " + Id(kVibEnhanced) +
                                ", false)\n";
  return AdaptiveRowLua() + R"lua(
local function pgr4_pause_profile_vibration()
  local v = currentHUDOptions ~= nil and currentHUDOptions.Vibration or 1
  if type(v) ~= "number" then v = 1 end
  return v
end
local function pgr4_pause_vibration_now()
  if GUI.pgr4_vibration_ID ~= nil then return UIButtons.GetSelection(GUI.pgr4_vibration_ID) end
  return pgr4_pause_profile_vibration()
end
local pgr4_pause_init = Init
function Init()
  local spinner, group_end, scroll = SetupVariableSpinner, SetupGroupEnd, SetupFrameScrollBar
  local extra = )lua" + std::string(size_row ? "5" : "3") + R"lua(
  local last_y, last_a, last_b, last_c, added = nil, nil, nil, nil, false
  SetupFrameScrollBar = function(frame, flag, size, ...)
    if type(size) == "number" and size > 0 and type(frame) == "table" and frame.height ~= nil then
      local h = (frame.height - UIGlobals.frame_mainbox_offset_y) - 28
      local n = (h * h) / (UIGlobals.options_cr * size)
      size = size * n / (n + extra)
    end
    return scroll(frame, flag, size, ...)
  end
  SetupVariableSpinner = function(text, y, a, b, c)
    if text == UIText.IDS_MAP then
      local id = spinner()lua" + Id(kCockpitGaugeRow) + R"lua(, y, a, b, c)
      UIButtons.AddItem(id, 0, UIText.IDS_OFF, false)
      UIButtons.AddItem(id, 1, UIText.IDS_ON, false)
      UIButtons.SetSelection(id, )lua" + (REXCVAR_GET(pgr4_cockpit_gauge) ? "1" : "0") + R"lua()
      GUI.options_ID[GUI.maxOption] = id
      GUI.maxOption = GUI.maxOption + 1
      GUI.pgr4_cockpit_ID = id
      y = y + UIGlobals.options_cr
)lua" + size_items + R"lua(    end
    last_y, last_a, last_b, last_c = y, a, b, c
    return spinner(text, y, a, b, c)
  end
  SetupGroupEnd = function(...)
    if last_y ~= nil and not added then
      added = true
      local y = last_y
      do
        y = y + UIGlobals.options_cr
        local id = spinner(UIText.IDS_VIBRATION, y, last_a, last_b, last_c)
        UIButtons.AddItem(id, 0, UIText.IDS_OFF, false)
)lua" + vib_items + R"lua(        UIButtons.SetSelection(id, pgr4_pause_profile_vibration())
        GUI.options_ID[GUI.maxOption] = id
        GUI.maxOption = GUI.maxOption + 1
        GUI.pgr4_vibration_ID = id
      end
      do
        y = y + UIGlobals.options_cr
        local id = pgr4_adaptive_row(spinner, y, last_a, last_b, last_c)
        GUI.pgr4_adaptive_index = GUI.maxOption
        GUI.options_ID[GUI.maxOption] = id
        GUI.maxOption = GUI.maxOption + 1
        GUI.pgr4_adaptive_ID = id
      end
    end
    return group_end(...)
  end
  pgr4_pause_init()
  SetupVariableSpinner, SetupGroupEnd, SetupFrameScrollBar = spinner, group_end, scroll
  if added and GUI.lower_clip ~= nil then
    GUI.lower_clip = GUI.lower_clip + extra * UIGlobals.options_cr
  end
  pgr4_adaptive_refresh(pgr4_pause_vibration_now())
end
local pgr4_pause_message = MessageUpdate
function MessageUpdate(msg, ...)
  local saving = msg == "BUTTON_A" and GUI.finished ~= true
  local r = pgr4_pause_message(msg, ...)
  if saving then
    if GUI.pgr4_cockpit_ID ~= nil then
      PhotoMode.EnumeratePhotos(UIButtons.GetSelection(GUI.pgr4_cockpit_ID), )lua" +
         std::to_string(int(kCockpitGaugeKind)) + R"lua(, 0, 0)
    end
    if GUI.pgr4_cockpit_size_ID ~= nil then
      PhotoMode.EnumeratePhotos(UIButtons.GetSelection(GUI.pgr4_cockpit_size_ID), )lua" +
         std::to_string(int(kCockpitGaugeKind)) + R"lua(, 0, 0)
    end
    if GUI.pgr4_cockpit_place_ID ~= nil then
      PhotoMode.EnumeratePhotos(UIButtons.GetSelection(GUI.pgr4_cockpit_place_ID), )lua" +
         std::to_string(int(kCockpitGaugeKind)) + R"lua(, 0, 0)
    end
    if GUI.pgr4_vibration_ID ~= nil then
      Profile.SetOptionsVars({Vibration = UIButtons.GetSelection(GUI.pgr4_vibration_ID)})
      Profile.ChangeControllerRumble()
    end
    if GUI.pgr4_adaptive_ID ~= nil then
      PhotoMode.EnumeratePhotos(pgr4_adaptive_saved(), )lua" +
         std::to_string(int(kAdaptiveKind)) + R"lua(, 2)
    end
  end
  if GUI.pgr4_adaptive_ID ~= nil then
    pgr4_adaptive_refresh(pgr4_pause_vibration_now())
    if not GUI.pgr4_adaptive_open and GUI.optionChosen == GUI.pgr4_adaptive_index and
       GUI.pgr4_adaptive_index > 1 then
      GUI.optionChosen = GUI.pgr4_adaptive_index - 1
      ActivateOptions()
    end
  end
  return r
end
local pgr4_pause_frame = FrameUpdate
function FrameUpdate(...)
  local r = pgr4_pause_frame(...)
  if GUI.pgr4_adaptive_ID ~= nil then pgr4_adaptive_refresh(pgr4_pause_vibration_now()) end
  return r
end
)lua";
}

// The career's home (CareerMode\CareerHome.lua) with --pgr4_unlock_all: its Init adds the test
// track (item 6, IDS_CARSELECT_MY_TESTTRACK, which opens CareerMode\TestTrack\TestTrackHome.lua)
// only above the amateur Rating (vars.Rating > 0), just before the difficulty (item 4); added
// there whatever the Rating, the career's own Rating left as it is.
std::string CareerHomeTestTrack(PPCContext& ctx, uint8_t* base, const std::string& name) {
  return WrapGameScript(ctx, base, name, R"lua(
local pgr4_init = Init
function Init()
  local add, help = UIButtons.AddItem, UIButtons.AddItemHelp
  local test_track = false
  UIButtons.AddItem = function(menu, item, text, ...)
    if item == 6 then test_track = true end
    if item == 4 and not test_track then
      test_track = true
      add(menu, 6, UIText.IDS_CARSELECT_MY_TESTTRACK, false)
      help(menu, UIText.IDS_CARSELECT_MY_TESTTRACK_HELP)
    end
    return add(menu, item, text, ...)
  end
  pgr4_init()
  UIButtons.AddItem = add
end
)lua");
}

// Local change (02/12/2026, Tazz: « corrige le script »). The local replays' list
// (Replay\UIShowYourReplays.lua): its city badge (GUI.city_badge_big, texture "null", colour
// "96 255 255 255": a white square), route and cars get their values in UpdateVars only, which
// reads UIGameData.GetLocalReplayInfo (sub_825C9060: the header of the last replay read,
// 0x82BDDAA8) and returns at once for the selection it last showed (GUI.selection, -1 at the
// start). The game calls it when the list is made (FINISHED_ENUMERATING_SAVES), before any
// replay's data is read, and on up and down; FrameUpdate reads the selection's data
// (StartAsyncGetLocalReplayData, ContinueAsyncGetLocalReplayData: sub_825E9270 copies the header)
// and then only shows the panel (ShowVars(true)). So the badge stayed white until the first
// press, and then showed the previous selection's city. Here, once the selection's data is read
// without error and the selection is still that one, UpdateVars runs again for it.
std::string ReplaysCityBadgeLua() {
  return R"lua(
local pgr4_frame_update = FrameUpdate
function FrameUpdate(t)
  local reading = getting_replay_info
  local r = pgr4_frame_update(t)
  if reading == true and getting_replay_info == false and finished == true and
      error ~= true and replay_info_index == UIButtons.GetSelection(GUI.left_menu_ID) then
    GUI.selection = -1
    UpdateVars()
  end
  return r
end
)lua";
}

// Local change (02/12/2026, Tazz: « changer l'interaction avec Y pour à la place proposer de
// supprimer la photo sélectionnée (pareil pour les replays) »). The local photos' and replays'
// lists (PhotoMode\UIShowYourPhotos.lua, Replay\UIShowYourReplays.lua): Y (BUTTON_MENU1) asked
// for another storage device (UIHardware.FindXbox360SaveLocation(user, 0, 512), its help
// IDS_CHOOSE_NEW_LOCATION), which the PC does not have. With something shown to delete, Y opens
// the game's yes / no popup (CustomPopup.Data, SetupCustomPopup, as its RESET_DEFAULTS_SURE) and
// yes asks PhotoMode.EnumeratePhotos(index, kind): the hook (sub_825DEF08) deletes the list's
// entry with the game's own delete (sub_8288A4F0) and then enumerates as the game does, whose
// FINISHED_ENUMERATING_SAVES makes the screen fill its list again. With nothing to delete, Y does
// what the game did. The conditions are those of the screen's A: the photo shown (loaded, the
// selection's), the replay's data read (replay_ready, none being read).
std::string DeleteContentLua(bool photos) {
  const std::string can_delete =
      photos ? "GUI.finished ~= true and GUI.screen_saver_active == 0 and "
               "GUI.looking_for_save ~= true and photo_ready == true and loading_finished == true "
               "and showing_photo == UIButtons.GetSelection(GUI.left_menu_ID)"
             : "startingRace ~= true and replay_ready == true and getting_replay_info ~= true";
  return R"lua(
local pgr4_delete_init = Init
function Init()
  local setup = SetupInfoText
  SetupInfoText = function(text, a, b)
    if text == UIText.IDS_CHOOSE_NEW_LOCATION then text = )lua" +
         Id(kDeleteHint) + R"lua( end
    return setup(text, a, b)
  end
  pgr4_delete_init()
  SetupInfoText = setup
end
local pgr4_delete_message_update = MessageUpdate
function MessageUpdate(message, a, b, c, d)
  if message == "BUTTON_MENU1" and CustomPopup ~= nil and SetupCustomPopup ~= nil and
      stringNo ~= nil and stringNo > 0 and )lua" +
         can_delete + R"lua( then
    local index = UIButtons.GetSelection(GUI.left_menu_ID)
    CustomPopup.Data["PGR4_DELETE_CONTENT"] = {
      darken = true,
      title_text_ID = UIText.IDS_ARE_YOU_SURE,
      message_text_ID = )lua" +
         Id(photos ? kDeletePhoto : kDeleteReplay) + R"lua(,
      next_text_ID = UIText.IDS_YES_A,
      back_text_ID = UIText.IDS_NO_B,
      next_CB = function() PhotoMode.EnumeratePhotos(index, )lua" +
         (photos ? "112" : "114") + R"lua() end,
    }
    SetupCustomPopup("PGR4_DELETE_CONTENT")
    return false
  end
  return pgr4_delete_message_update(message, a, b, c, d)
end
)lua";
}

// Local change (20/12/2026, Tazz: the hidden modes had no objective once started). The text ids of
// the objectives (ObjectiveText, at the end of this file), and whether one applies.
constexpr uint32_t kObjectiveBase = kTextBase + 0x3000;
enum : uint32_t {
  kObjectiveMenu,      // the level and its target, for the mode, route and level chosen
  kObjectivePreRace,   // the race's objective, the game's own sentence
  kObjectiveFinished,  // reached or not, at the finish
  kObjectiveTimedOut,  // the same, out of time
  kObjectiveTexts
};
uint32_t ObjectiveText(PPCContext& ctx, uint8_t* base, uint32_t which);
// The levels' names with a number (the second event of a route: LevelNameText).
constexpr uint32_t kLevelNameBase = kTextBase + 0x4000, kLevelNames = 8, kLevelNumbers = 8;
uint32_t LevelNameText(PPCContext& ctx, uint8_t* base, uint32_t which);
// The levels of every route of the mode chosen, for the script: {[route]={text id, ...}, ...}.
std::string ObjectiveLevelsLua(const uint8_t* base);
bool ObjectiveModeChosen(const uint8_t* base);   // in the custom race's menus
bool ObjectiveOwnCars(const uint8_t* base);      // its events bring their opponents
// The vehicles the event is for: the class's id, 0 for any, and the type (0 cars, 1 bikes, 2 both).
std::pair<uint32_t, uint32_t> ObjectiveVehicles(const uint8_t* base);
bool ObjectiveRaceRunning(const uint8_t* base);  // the race was started with one
bool ObjectiveReached(const uint8_t* base);
void SyncObjectiveLevel(PPCContext& ctx, uint8_t* base);
void CustomRaceScreen(PPCContext& ctx, uint8_t* base, const std::string& name);

// Local change (20/12/2026, Tazz: the vehicle forgotten when the livery editor is left). The
// vehicle lists X opens the editor from (CareerMode\CarSelect.lua, PGRArcade\ChooseVehicle.lua,
// PlayTime\TimeAttack\TimeAttackChooseCategory.lua: the time attack and the test track;
// WorldChallenge\ChooseWorldChallengeVehicle.lua, its vehicle given by the event, the paint alone
// lost) note the vehicle in UIGlobals.LiveryEditVehicle
// alone; the editor's exits call RestoreCarSelection (GUIBank), which puts back the last vehicle
// stored, a race's, and the list opens on UIGlobals.UICarOveride: on its first line when that
// vehicle is not listed. The vehicle and its paint are kept when the editor is opened, and are the
// ones the list opens on next. `categories` (TimeAttackChooseCategory.lua): that screen opens on
// its categories, the vehicles behind a press of A, and the editor is opened from the vehicles alone
// (its mode 1); its Init has the vehicle's category selected, and what its BUTTON_NEXT does there
// follows, without the sound (20/12/2026, Tazz: « le jeu ramène sur la catégorie et pas sur le
// véhicule »).
std::string PaintReturnLua(bool categories) {
  return std::string(categories ? "local pgr4_categories = true\n" : "") + R"lua(
local pgr4_list_init, pgr4_list_message = Init, MessageUpdate
local function pgr4_to_vehicle()
  local context = GUI_VS.context[0]
  VS_ChangeMode(1, GUI.details_info_ID)
  UIGlobals.SelectionChicklet = 1
  local vehicle = UIButtons.GetSelection(context.car_menu_ID)
  local item = context.vehicle_item[vehicle]
  if item ~= nil then
    ChangeCarChicklets(item)
    ChangeCarLogo(item)
    ChangeCarStatisticsPanel(item)
    if UIGlobals.UICarOveride ~= vehicle then
      ChangeVehicleOveride(vehicle)
      VS_PaintPickerChangeVehicle(vehicle)
    end
  end
end
function Init(...)
  local painted = UIGlobals.pgr4_painted
  UIGlobals.pgr4_painted = nil
  if painted ~= nil then
    UIGlobals.UICarOveride = painted.vehicle
    if painted.paint ~= nil then UIGlobals.UICarColourOveride = painted.paint end
  end
  local r = pgr4_list_init(...)
  if painted ~= nil and pgr4_categories then pgr4_to_vehicle() end
  return r
end
function MessageUpdate(message, ...)
  if message ~= "BUTTON_MENU2" or GUI.finished == true then
    return pgr4_list_message(message, ...)
  end
  local picker, paint = GUI.paint_picker_ID, nil
  if picker == nil and GUI_VS ~= nil and GUI_VS.context ~= nil and GUI_VS.context[0] ~= nil then
    picker = GUI_VS.context[0].paint_picker_ID
  end
  if picker ~= nil then paint = UIButtons.GetSelection(picker) end
  local r = pgr4_list_message(message, ...)
  if GUI.finished == true then
    UIGlobals.pgr4_painted = {vehicle = UIGlobals.LiveryEditVehicle, paint = paint}
  end
  return r
end
)lua";
}

// Local change (20/12/2026, Tazz: « Modes de course cachés et Météos cachées »).
// PlayTime\ChooseRaceMode.lua on one console (UIGlobals.PlayMode LOCAL) adds STREET_RACE and
// ELIMINATION only. Added here after them: the modes that the game's own events play
// (0x82B586C4: PGR Arcade), with their names and help texts, in the game's files in every
// language. Left out: GATE_CHASE, KUDOS_CHALLENGE, DRIFT, CAPTURE_THE_FLAG (no event of the game
// plays them; DRIFT has no icon either, CAPTURE_THE_FLAG no rules), CAT_AND_MOUSE (online teams).
// The panel: 4 of the rows, as many as the online list has, the menu scrolling to the others
// (VERTICAL_MENU, num_rows), the online panel's bottom (safe_top + 30 + 396 * (0.08 + 0.78)), the
// split and the help text placed by the screen's own formula for that list, 24 * (rows + 1).
std::string HiddenModesLua() {
  return R"lua(
local pgr4_modes = {
  {"ONE_ON_ONE", "ONE_ON_ONE", "_HELP"},
  {"HOTLAP", "HOT_LAP", "_CAREER_HELP"},
  {"TIMED_RUN", "TIMED_RUN", "_CAREER_HELP"},
  {"TIME_VS_KUDOS", "TIME_VS_KUDOS", "_CAREER_HELP"},
  {"SUPERSTAR", "SUPERSTAR", "_CAREER_HELP"},
  {"OVERTAKE", "OVERTAKE", "_CAREER_HELP"},
  {"BREAKTHROUGH", "BREAKTHROUGH", "_CAREER_HELP"},
  {"SPEED_CHALLENGE", "SPEED_CHALLENGE", "_CAREER_HELP"},
  {"CONE_CHALLENGE", "CONE_CHALLENGE", "_CAREER_HELP"},
  {"CONE_ATTACK", "CONE_ATTACK", "_HELP"},
  {"AUTOCROSS", "AUTOCROSS", "_CAREER_HELP"},
}
local pgr4_mode_help = {}
local pgr4_mode_init = Init
function Init()
  if UIGlobals.PlayMode ~= UIEnums.PlayModes.LOCAL then return pgr4_mode_init() end
  local default_frame, add, add_item = GetDefaultFrame, UIButtons.AddButton, UIButtons.AddItem
  local rows, frame = 4, nil
  local top = UIGlobals.screen.safe_top
  GUI.right_menu.num_rows = rows
  GetDefaultFrame = function(x, y, w, h, ...)
    if frame ~= nil then return default_frame(x, y, w, h, ...) end
    frame = default_frame(x, top + 48, w, 30 + 396 * (0.08 + 0.78) - 48, ...)
    return frame
  end
  UIButtons.AddButton = function(button, ...)
    if button ~= nil and button == frame then
      local split = GUI.right_menu.height * (rows + 1)
      frame.split_h.height = split
      frame.pb_panel.y = top + 30 + (208 + 120) * 0.08 + split - 10
    end
    return add(button, ...)
  end
  UIButtons.AddItem = function(menu, item, text, ...)
    local r = add_item(menu, item, text, ...)
    if item == UIEnums.RaceMode.ELIMINATION then
      for _, m in ipairs(pgr4_modes) do
        local id, name = UIEnums.RaceMode[m[1]], UIText["IDS_RACEMODE_" .. m[2]]
        if id ~= nil and name ~= nil and UIGlobals.race_mode_icon_rc[id] ~= nil then
          pgr4_mode_help[id] = UIText["IDS_RACEMODE_" .. m[2] .. m[3]]
          add_item(menu, id, name, false)
        end
      end
    end
    return r
  end
  pgr4_mode_init()
  GetDefaultFrame, UIButtons.AddButton, UIButtons.AddItem = default_frame, add, add_item
end
local pgr4_mode_frame_update = FrameUpdate
function FrameUpdate(t)
  local before = GUI.selection
  local r = pgr4_mode_frame_update(t)
  if GUI.selection ~= before and pgr4_mode_help[GUI.selection] ~= nil then
    UIButtons.ChangeButtonText(GUI.helpText.ID, pgr4_mode_help[GUI.selection])
  end
  return r
end
)lua";
}

// PlayTime\ChooseOptions.lua on one console. `modes`: the routes listed follow the mode
// (UIGameData.GetRoutes, hooked below); the profile's last city and route may not be among them:
// changed here, before the screen fills its lists, for a route of the same city, else of the first
// city that has one, with the first weather if the last one is not of that city. `weathers`: the
// list's fourth row (the Nurburgring, 14 weathers, 4 a row; 3 rows fit above the weather's name)
// is reached by the picker's own scrolling (sub_8260A3A8, when the rows are higher than it),
// clipped as the driver's nationality picker is.
// `objective` (a mode of ours chosen): the game's event gives the laps and the way round, so the
// laps' row is DIFFICULTY, the levels of the route's events (PlayTime's Laps, from 1, hold the one
// chosen meanwhile: SyncObjectiveLevel), and the text under the route is the level and its target.
// `levels`: ObjectiveLevelsLua; the row's list is made again when the route changes, as the screen
// makes the routes' list again when the city does (UpdateRoutes), and its frame is higher by the
// rows past the laps' 10. `own_cars`: the event has its own opponents, the lobby's number of AI
// does not count.
std::string HiddenOptionsLua(bool modes, bool weathers, bool objective, bool own_cars,
                             const std::string& levels) {
  std::string s = "local pgr4_modes_on, pgr4_weathers_on, pgr4_objective, pgr4_own_cars = ";
  s += modes ? "true, " : "false, ";
  s += weathers ? "true, " : "false, ";
  s += objective ? "true, " : "false, ";
  s += own_cars ? "true\n" : "false\n";
  s += "local pgr4_objective_text = " + std::to_string(kObjectiveBase + kObjectiveMenu) + "\n";
  s += "local pgr4_levels = " + levels + "\n";
  return s + R"lua(
local pgr4_levels_route, pgr4_rows = nil, 10
for _, list in pairs(pgr4_levels) do
  if table.getn(list) > pgr4_rows then pgr4_rows = table.getn(list) end
end
local function pgr4_route(city, wanted)
  local first = nil
  for _, r in ipairs(UIGameData.GetRoutes(city)) do
    if r.route_number > 0 and r.unlocked == true then
      if r.id == wanted then return wanted end
      first = first or r.id
    end
  end
  return first
end
local function pgr4_fit_options()
  local v = PlayTime.GetPlayTimeVars()
  local city, route = v.City, pgr4_route(v.City, v.Route)
  if route == nil then
    for _, c in ipairs(UIGameData.GetCities()) do
      if route == nil and c.id ~= 3000 then
        route = pgr4_route(c.id, nil)
        city = c.id
      end
    end
  end
  if route == nil or (city == v.City and route == v.Route) then return end
  local list, weather = UIGameData.GetWeather(city, route), nil
  for _, w in ipairs(list) do
    if city == v.City and w.id == v.Weather then weather = w.id end
  end
  if weather == nil then
    if list[1] == nil then return end
    weather = list[1].id
  end
  PlayTime.SetPlayTimeVars({City = city, Route = route, Weather = weather})
end
local pgr4_options_init = Init
function Init()
  if UIGlobals.PlayMode ~= UIEnums.PlayModes.LOCAL then return pgr4_options_init() end
  if pgr4_modes_on then pgr4_fit_options() end
  local add, add_item, title = UIButtons.AddButton, UIButtons.AddItem, SetupFrameTitle
  local slidey, laps_frame = SetupOptionSlideyGroup, false
  if pgr4_objective then
    local swap, laps = {[UIText.IDS_NUMBER_OF_LAPS] = UIText.IDS_DIFFICULTY}, {}
    for i = 1, 10 do laps[UIText["IDS_LAPS_" .. i]] = true end
    SetupOptionSlideyGroup = function(x, y, name, ...)
      local r = slidey(x, y, name, ...)
      laps_frame = name == "Selection" .. GUI.SEL_NUM_LAPS
      return r
    end
    UIButtons.AddItem = function(menu, item, text, ...)
      if text == nil then return add_item(menu, item, text, ...) end
      if laps[text] then return end
      local r = add_item(menu, item, swap[text] or text, ...)
      if text == UIText.IDS_REVERSE or (pgr4_own_cars and text == UIText.IDS_NUMBER_OF_AI) then
        UIButtons.SetMenuItemActive(menu, item, false)
      end
      return r
    end
    SetupFrameTitle = function(frame, text, ...)
      if text == UIText.IDS_NUMBER_OF_LAPS then text = UIText.IDS_DIFFICULTY end
      return title(frame, text, ...)
    end
  end
  UIButtons.AddButton = function(button, ...)
    if pgr4_objective and button ~= nil and button.text == "0.LOBBY.LAPS" then
      button.text = pgr4_objective_text
    end
    if laps_frame and button ~= nil then
      laps_frame = false
      local height = button.height
      button.height = height + GUI.opts_menu.width * (pgr4_rows - 10)
      local r = add(button, ...)
      button.height = height
      return r
    end
    if pgr4_weathers_on and button ~= nil and button == GUI.weather_picker then
      button.height = 3 * (button.item_height + button.item_spacing_y)
      button.clipx = button.x - 8
      button.clipy = button.y - 8
      button.clipsizex = button.x + button.width + 2
      button.clipsizey = button.y + button.height + 2
    end
    return add(button, ...)
  end
  pgr4_options_init()
  UIButtons.AddButton, UIButtons.AddItem, SetupFrameTitle = add, add_item, title
  SetupOptionSlideyGroup = slidey
  if pgr4_objective then pgr4_fill_levels() end
end
if pgr4_objective then
  function pgr4_fill_levels()
    local options = GUI.customRaceOptions
    if options == nil or options.Route == pgr4_levels_route or GUI.finished == true then return end
    local list, menu = pgr4_levels[options.Route], GUI.panel_ID[GUI.SEL_NUM_LAPS][3]
    if list == nil then return end
    pgr4_levels_route = options.Route
    UIButtons.ClearItems(menu)
    UIButtons.ResetCurrentItem(menu)
    for i, text in ipairs(list) do UIButtons.AddItem(menu, i, text, false) end
    if list[options.Laps] == nil then
      options.Laps = 1
      PlayTime.SetPlayTimeVars(options)
    end
    UIButtons.SetSelection(menu, options.Laps)
    if GUI.lapsTextId ~= nil then
      UIButtons.ChangeButtonText(GUI.lapsTextId, pgr4_objective_text)
    end
  end
  local pgr4_options_frame = FrameUpdate
  function FrameUpdate(...)
    local r = pgr4_options_frame(...)
    pgr4_fill_levels()
    return r
  end
  local pgr4_options_message = MessageUpdate
  function MessageUpdate(...)
    local r = pgr4_options_message(...)
    if GUI.lapsTextId ~= nil and GUI.finished ~= true then
      UIButtons.ChangeButtonText(GUI.lapsTextId, pgr4_objective_text)
    end
    return r
  end
end
)lua";
}

// PlayTime\SinglePlayerLobby.lua with a mode of ours: the level and its target, not the laps.
// `vehicle_class` (0: any): the vehicle list as PlayTime\Lobby.lua, the online lobby, has it with
// LockToVehicleClass: opened on that class's vehicles, BACK closing it, not going to the classes,
// and the class named among the race's options. `vehicle_type`: 0 cars, 1 bikes, 2 both.
std::string ObjectiveLobbyLua(uint32_t vehicle_class, uint32_t vehicle_type) {
  return "local pgr4_objective_text, pgr4_class, pgr4_type = " +
         std::to_string(kObjectiveBase + kObjectiveMenu) + ", " + std::to_string(vehicle_class) +
         ", " + std::to_string(vehicle_type) + R"lua(
local pgr4_lobby_init, pgr4_lobby_message = Init, MessageUpdate
function Init()
  local add, scroll = UIButtons.AddButton, SetupLobbyScrollingMessage
  UIButtons.AddButton = function(button, ...)
    if button ~= nil and button.text == "0.LOBBY.LAPS" then button.text = pgr4_objective_text end
    return add(button, ...)
  end
  if pgr4_class > 0 then
    SetupLobbyScrollingMessage = function(...)
      for _, c in ipairs(UIGameData.GetVehicleClasses()) do
        if c.id == pgr4_class then
          AddScrollData(GUI, UIText.IDS_LOCK_TO_VEHICLE_CLASS, c.name)
        end
      end
      return scroll(...)
    end
  end
  pgr4_lobby_init()
  UIButtons.AddButton, SetupLobbyScrollingMessage = add, scroll
  if pgr4_class > 0 and pgr4_type < 2 then
    GUI_VS.context[0].vmask =
        pgr4_type == 1 and UIEnums.VehicleTypeMask.Bikes or UIEnums.VehicleTypeMask.Cars
    VS_RefreshCatagoryTable()
    VS_UpdateVehicleMaskText()
  end
end
if pgr4_class > 0 then
  function MessageUpdate(message, pad, ...)
    if message == "ENABLE_CAR_SELECT" and GUI.finished ~= true and GUI.show_vs == false then
      local show = VS_ShowCatagories
      VS_ShowCatagories = function() end
      local r = pgr4_lobby_message(message, pad, ...)
      VS_ShowCatagories = show
      UIButtons.SetSelection(GUI_VS.context[0].class_menu_ID, pgr4_class)
      VS_ChangeMode(1, GUI.details_info_ID)
      return r
    end
    if message == "BUTTON_BACK" and GUI.finished ~= true and GUI.show_vs == true and
       GUI_VS.context[0].mode == 1 and pad == GUI.vs_controller and
       GUI.vs_control_disabled == false then
      VS_ChangeMode(0, GUI.details_info_ID)
      GUI.show_vs = false
      VS_ShowCatagories(false)
      VS_ShowVehicles(false)
      UIScreen.AddMessage("CANCEL_CAR_SELECT", pad,
                          UIButtons.GetSelection(GUI_VS.context[0].car_menu_ID))
      UIGlobals.Selection1 = 0
      return false
    end
    return pgr4_lobby_message(message, pad, ...)
  end
end
)lua";
}

// Ingame\321Go.lua and Ingame\RollingStart.lua: the target before the race, which they show in the
// career only ("0.CAREER.PRE_RACE_TARGET" reads the career's event), with the same GUIBank call.
std::string ObjectivePreRaceLua() {
  return "local pgr4_objective_text = " + std::to_string(kObjectiveBase + kObjectivePreRace) +
         R"lua(
local pgr4_prerace_init = Init
function Init()
  local blade, shown = SetupBottomBladeText, false
  SetupBottomBladeText = function()
    shown = true
    return blade(pgr4_objective_text)
  end
  pgr4_prerace_init()
  SetupBottomBladeText = blade
  if not shown then blade(pgr4_objective_text) end
end
)lua";
}

// Ingame\PlayerFinished.lua and Ingame\PlayerTimedOut.lua: whether the target was reached, in
// place of FINISHED and TIMEOUT; not reached, the arcade's losing sound for the winning one.
std::string ObjectiveResultLua(uint32_t text, bool lost) {
  return "local pgr4_objective_text, pgr4_lost = " + std::to_string(kObjectiveBase + text) +
         (lost ? ", true" : ", false") + R"lua(
local pgr4_result_init = Init
function Init()
  if GUI.text ~= nil then GUI.text.text = pgr4_objective_text end
  local play = UISystem.PlaySound
  UISystem.PlaySound = function(sound, ...)
    if pgr4_lost and sound == UIEnums.FrontendSound.PostRaceWinStart then
      sound = UIEnums.FrontendSound.PostRaceLoseStart
    end
    return play(sound, ...)
  end
  pgr4_result_init()
  UISystem.PlaySound = play
end
)lua";
}

// Local change (27/12/2026, pgr4_online.h): "PLAY ONLINE" in the MULTIPLAYER menu. There (Tazz: « on
// grise pas on le retire »), it can always be opened: the game's two questions (XboxLive.ReadyForUse,
// Profile.VerifyForXBL) are yes while this menu asks them, the game being online only from the next
// page on. The account lost or found while the menu is open (table.getn of pgr4_online_probe, 2312
// long): the menu made again, where it was, without the line or with it.
std::string OnlineLineLua() {
  if (!Pgr4OnlineOffered()) return {};
  return std::string("local pgr4_online_line = ") + (Pgr4OnlineLine() ? "true" : "false") + R"lua(
local pgr4_online_init, pgr4_online_message, pgr4_online_update = Init, MessageUpdate, FrameUpdate
local pgr4_online_probe = {}
for i = 1, 2312 do pgr4_online_probe[i] = true end
local function pgr4_online_yes() return true end
local function pgr4_online_open(f, ...)
  if not pgr4_online_line then return f(...) end
  local ready, verify = XboxLive.ReadyForUse, Profile.VerifyForXBL
  XboxLive.ReadyForUse, Profile.VerifyForXBL = pgr4_online_yes, pgr4_online_yes
  local result = f(...)
  XboxLive.ReadyForUse, Profile.VerifyForXBL = ready, verify
  return result
end
function Init() pgr4_online_open(pgr4_online_init) end
function MessageUpdate(...) return pgr4_online_open(pgr4_online_message, ...) end
function FrameUpdate(...)
  pgr4_online_open(pgr4_online_update, ...)
  if GUI.finished ~= true and CustomPopup.CurrentData == nil and
     table.getn(pgr4_online_probe) == 1 then
    GUI.finished = true
    StoreMenuSelection(GUI.menu_ID)
    UIScreen.SetNextScreen("Intro\\MultiPlayerMenu.lua")
  end
end
)lua";
}

// An entry this build does not serve yet, `value` in its menu: a popup instead, with the game's own
// words `text` (docs/plan_en_ligne.md: ranked races, step 7; leaderboards, step 8).
std::string OnlineLaterLua(int value, const char* text) {
  return "local pgr4_later_value, pgr4_later_text = " + std::to_string(value) + ", UIText." + text +
         R"lua(
local pgr4_later_message = MessageUpdate
function MessageUpdate(message, ...)
  if GUI.finished ~= true and message == "BUTTON_NEXT" and
     UIButtons.GetSelection(GUI.menu_ID) == pgr4_later_value then
    PlayMenuNext()
    CustomPopup.Data["PGR4_ONLINE_LATER"] = {
      darken = true,
      title_text_ID = UIText.IDS_XBOX_LIVE,
      message_text_ID = pgr4_later_text,
      next_text_ID = UIText.IDS_CONTINUE_A,
      no_back = true,
    }
    SetupCustomPopup("PGR4_ONLINE_LATER")
    return false
  end
  return pgr4_later_message(message, ...)
end
)lua";
}

// The online page (Intro\XboxLiveMenu.lua): back to the MULTIPLAYER menu once the account is lost.
std::string OnlinePageLua() {
  return (Pgr4BoardsServed() ? std::string() : OnlineLaterLua(1, "IDS_LEADERBOARD_ERROR")) + R"lua(
local pgr4_online_update = FrameUpdate
local pgr4_online_probe = {}
for i = 1, 2312 do pgr4_online_probe[i] = true end
function FrameUpdate(...)
  pgr4_online_update(...)
  if GUI.finished ~= true and CustomPopup.CurrentData == nil and not UIScreen.IsPopupActive() and
     table.getn(pgr4_online_probe) == 1 then
    GUI.finished = true
    UIScreen.SetNextScreen("Intro\\MultiPlayerMenu.lua")
  end
end
)lua";
}

// In place of the online page when the account was lost on the way: the MULTIPLAYER menu, asked from
// FrameUpdate (from Init it is lost: pgr4_signout_to_title). The same for an invitation accepted, whose
// page (Shared\ProcessGameInvite.lua) ends what GUIBank began.
constexpr const char* kOnlineGone = R"lua(
local gone = false
function Init() UIGlobals.ProcessingGameInvite = false end
function StartLoop(a) return true end
function MessageUpdate(m, a, b, c, d) end
function FrameUpdate(t)
  if not gone then
    gone = true
    UIScreen.SetNextScreen("Intro\\MultiPlayerMenu.lua")
  end
end
function Render() end
function End() end
function EndLoop(a) return true end
)lua";

std::string MultiPlayerMenuWhiteHelp(PPCContext& ctx, uint8_t* base, const std::string& name) {
  return WrapGameScript(ctx, base, name, R"lua(
local pgr4_init = Init
function Init()
  local add = UIButtons.AddButton
  UIButtons.AddButton = function(button, ...)
    if type(button) == "table" and button.help_colour ~= nil then
      button.help_colour = "255 255 255 255"
    end
    return add(button, ...)
  end
  pgr4_init()
  UIButtons.AddButton = add
end
)lua" + OnlineLineLua());
}

// GUIBank's GlobalUpdate (Screens\GUIBank.lua, run every frame): during a system link game it
// watches the cable, and once it is unplugged it closes the sessions and goes to the title screen
// (through UILoad from a race). The SDK reports the cable unplugged when every PC the game talks
// to is lost (src/system/xsocket.cpp): for a client, the host. Here a client then goes back to the
// system link menu (PlayTime\SystemLinkMenu.lua), from a race, the lobby or a menu, and the watch
// resumes once the link is back. The host (NetRaceCore.HostInfo's second value: the host is this
// console) keeps its race, the cable taken as plugged.
std::string GuiBankLostHost(PPCContext& ctx, uint8_t* base, const std::string& name) {
  return WrapGameScript(ctx, base, name, R"lua(
local pgr4_update = GlobalUpdate
local pgr4_cable = XboxLive.EthernetCableConnected
local function pgr4_plugged() return true end
-- Player 2's sign-out (local change): Back + Start with player 2 signed in, which the host tells
-- through table.getn of pgr4_probe, 2311 long (Lua 5.1: its length; 1 when asked, else 0); the
-- game's popup, A yes (to Intro\PGR4_SignOut2.lua), B no.
local pgr4_probe = {}
for i = 1, 2311 do pgr4_probe[i] = true end
local function pgr4_signout_popup()
  if table.getn(pgr4_probe) ~= 1 then return end
  if UIGlobals.IsLoading == true or UIGlobals.CriticalUISection == true then return end
  if CustomPopup == nil or SetupCustomPopup == nil then return end
  CustomPopup.Data["PGR4_SIGNOUT_P2"] = {
    darken = true,
    title_text_ID = )lua" + Id(kSignOutTitle) + R"lua(,
    message_text_ID = )lua" + Id(kSignOutMessage) + R"lua(,
    next_text_ID = UIText.IDS_YES_A,
    back_text_ID = UIText.IDS_NO_B,
    next_screen = "Intro\\PGR4_SignOut2.lua",
  }
  SetupCustomPopup("PGR4_SIGNOUT_P2")
end
-- Player 2 signed out (Intro\PGR4_SignOut2.lua's Init, pgr4_signout_title_from_update): the title
-- screen next, as this update does on a profile change (CleanUpGoingBackToStartScreen, from a race
-- through UILoad, then false). From a screen's Init the request is lost: the screen update sets
-- its state to 1 after Init (sub_82882AC8), which left the screen empty.
local function pgr4_signout_to_title()
  if pgr4_signout_go_title ~= true or UIGlobals.IsLoading == true or
     UIGlobals.CriticalUISection == true then
    return false
  end
  pgr4_signout_go_title = false
  CleanUpGoingBackToStartScreen()
  if UIGlobals.IsInGame == true then
    UIScreen.StoreScreen(UIEnums.ScreenStorage.FE_QUIT, "Intro\\StartScreen.lua")
    UIScreen.StoreScreen(UIEnums.ScreenStorage.FE_RETURN, "Intro\\StartScreen.lua")
    UIGlobals.QuitRaceSelected = false
    GothamSystem.QuitDebugEvent()
    UIScreen.SetNextScreen("Loading\\UILoad.lua")
  else
    UIScreen.SetNextScreen("Intro\\StartScreen.lua")
  end
  return true
end
function GlobalUpdate(...)
  if pgr4_signout_to_title() then return false end
  pgr4_signout_popup()
  if pgr4_rewatch_cable == true and pgr4_cable() == true then
    pgr4_rewatch_cable = false
    UIGlobals.MonitorSysLinkCable = true
  end
  if UIGlobals.MonitorSysLinkCable == true and UIGlobals.IsLoading == false and
     UIGlobals.CriticalUISection == false and pgr4_cable() == false then
    local active, local_host = NetRaceCore.HostInfo()
    if local_host == true then
      XboxLive.EthernetCableConnected = pgr4_plugged
      local result = pgr4_update(...)
      XboxLive.EthernetCableConnected = pgr4_cable
      return result
    end
    UIGlobals.MonitorSysLinkCable = false
    pgr4_rewatch_cable = true
    CleanUpGoingBackToStartScreen()
    NetParty.Close()
    NetRaceCore.Close()
    if UIGlobals.IsInGame == true then
      UIScreen.StoreScreen(UIEnums.ScreenStorage.FE_QUIT, "PlayTime\\SystemLinkMenu.lua")
      UIScreen.StoreScreen(UIEnums.ScreenStorage.FE_RETURN, "PlayTime\\SystemLinkMenu.lua")
      UIGlobals.QuitRaceSelected = false
      GothamSystem.QuitDebugEvent()
      UIScreen.SetNextScreen("Loading\\UILoad.lua")
    else
      UIScreen.SetNextScreen("PlayTime\\SystemLinkMenu.lua")
    end
    return false
  end
  return pgr4_update(...)
end
)lua");
}
// Local change (25/11/2026, the side by side split screen's HUD, src/pgr4_hooks.cpp
// pgr4_split_side_by_side_hud): run after Screens\GUIBank.lua (after GuiBankLostHost's Lua).
// GetViewportDetails (GUIBank main/131: with 2 viewports the top and bottom bands, left, top or
// cy - 25, width, height / 2 + 25) gives each player the left or right half of the interface's
// screen (UIGlobals.screen, 640x480 units) while the game's scripts see VerticalSplitScreen set in
// player 1's options (Pgr4SideBySideLuaHook, only with the side by side HUD), as its 3-4 viewport
// branch gives its quarters (topLeftX left or cx, sizeX width / 2). Everything placed from it
// follows: the 2D items (HudHelper's AdjustPositionAndSizeForViewports, from HUD.lua's Init) and
// the 3D gauges' rectangle (SendViewportDetails, at the race's load). pgr4_side_by_side() is read
// by HudHelper's wrapper too (below).
std::string HudSideBySideLua() {
  return R"lua(
function pgr4_side_by_side()
  if GothamSystem == nil or GothamSystem.GetNumberOfViewports == nil or
     GothamSystem.GetNumberOfViewports() ~= 2 or Profile == nil then
    return false
  end
  local ok, o = pcall(function()
    return Profile.GetOptionsVars(GothamSystem.GetProfileIdInViewport(0))
  end)
  if not ok or o == nil then return false end
  local v = o.VerticalSplitScreen
  return v == 1 or v == true
end
-- No slide at the start in the halves (25/11/2026, Tazz: « qu'elles se positionnent direct »): at
-- the GO (UIGlobals.HUD_Show_GO), HUD.lua's Init (pc 262-327) starts each scroll group 150 units
-- out (x, y = +-150), copies that into its effects (the first holding it out, the second moving
-- it to its own tox, toy), then UIButtons.AddButton; in a 428-wide half they crossed into the
-- other player's. Such a group starts where its second effect ends, every point of its effects
-- there: placed at once, at the same place. Installed at the first side by side
-- GetViewportDetails (HUD.lua calls it before adding its items).
local function pgr4_install_no_slide()
  if pgr4_add_button ~= nil or UIButtons == nil or UIButtons.AddButton == nil then return end
  pgr4_add_button = UIButtons.AddButton
  UIButtons.AddButton = function(t, ...)
    if type(t) == "table" and type(t.effects) == "table" and pgr4_side_by_side() and
       (t.x == 150 or t.x == -150 or t.y == 150 or t.y == -150) then
      local last = t.effects[2]
      local fx, fy = 0, 0
      if type(last) == "table" then fx, fy = last.tox or 0, last.toy or 0 end
      t.x, t.y = fx, fy
      for _, e in pairs(t.effects) do
        if type(e) == "table" then
          if e.fromx ~= nil then e.fromx = fx end
          if e.fromy ~= nil then e.fromy = fy end
          if e.tox ~= nil then e.tox = fx end
          if e.toy ~= nil then e.toy = fy end
        end
      end
    end
    return pgr4_add_button(t, ...)
  end
end
local pgr4_viewport_details = GetViewportDetails
if pgr4_viewport_details ~= nil then
  function GetViewportDetails(n, ...)
    local d = pgr4_viewport_details(n, ...)
    if d ~= nil and pgr4_side_by_side() then
      pgr4_install_no_slide()
      local s = UIGlobals.screen
      if n == 0 then d.topLeftX = s.left else d.topLeftX = s.cx end
      d.topLeftY = s.top
      d.sizeX = s.width / 2
      d.sizeY = s.height
    end
    return d
  end
end
)lua";
}
// Screens\HudHelper.lua: its AdjustPositionAndSizeForViewports puts the kudos stars' bank (bank_x)
// at SCREEN_RIGHT - 64 for every viewport (HudHelper pc 448-450), bank_y at the view's top + 32;
// with the side by side HUD, the bank at its half's right edge - 66 (the same 682 for player 2).
std::string HudHelperSideBySide(PPCContext& ctx, uint8_t* base, const std::string& name) {
  // Local change (30/12/2026): the stars' own places are made from the screen's edges as this script is run.
  return WrapGameScript(ctx, base, name, Pgr4HudEdgesAfter(false) + R"lua(
local pgr4_adjust = AdjustPositionAndSizeForViewports
if pgr4_adjust ~= nil then
  function AdjustPositionAndSizeForViewports(vd, item, ...)
    local result = pgr4_adjust(vd, item, ...)
    if pgr4_side_by_side ~= nil and pgr4_side_by_side() and vd ~= nil and item ~= nil and
       UIEnums ~= nil and UIEnums.ButtonTypes ~= nil and
       item.type == UIEnums.ButtonTypes.KUDOS_STAR_DISPLAY then
      item.bank_x = vd.topLeftX + vd.sizeX - 66
    end
    return result
  end
end
)lua", Pgr4HudEdgesBefore());
}
// The game's window: its process's visible top-level window, else null.
HWND GameWindow() {
  HWND found = nullptr;
  EnumWindows(
      [](HWND hwnd, LPARAM out) -> BOOL {
        DWORD pid = 0;
        GetWindowThreadProcessId(hwnd, &pid);
        if (pid != GetCurrentProcessId() || !IsWindowVisible(hwnd) || GetWindow(hwnd, GW_OWNER))
          return TRUE;
        *reinterpret_cast<HWND*>(out) = hwnd;
        return FALSE;
      },
      reinterpret_cast<LPARAM>(&found));
  return found;
}
// Closes the game's window as its close button does (the app shuts the title down).
void CloseGameWindow() {
  if (HWND hwnd = GameWindow()) PostMessageW(hwnd, WM_CLOSE, 0, 0);
}
void Pgr4CloseWindow() { CloseGameWindow(); }
// The game's window in front (src/pgr4_app.h, once it is made): the launcher that started the game
// allowed it (AllowSetForegroundWindow) before closing.
void Pgr4BringWindowToFront() {
  HWND hwnd = GameWindow();
  if (!hwnd) return;
  if (IsIconic(hwnd)) ShowWindow(hwnd, SW_RESTORE);
  SetForegroundWindow(hwnd);
  BringWindowToTop(hwnd);
  SetActiveWindow(hwnd);
}

// Local addition (28/12/2026): at the game's start (pgr4_app.h).
void Pgr4FindHdPack() { HdPackThere(); }
REXCVAR_DEFINE_BOOL(pgr4_menu_hd_needs_pack, true, "PGR4",
                    "GRAPHICS has its HD TEXTURES row only with their pack beside the game "
                    "(pgr4_native_texture_hd_pack; off: always); read each time the page opens");
REXCVAR_DEFINE_BOOL(pgr4_menu_volumetric_always, true, "PGR4",
                    "GRAPHICS always has its VOLUMETRIC EFFECTS row: turned on while the launcher "
                    "has not prepared their shaders (pgr4_native_volumetric_effects off as the "
                    "game started), the game asks to restart (off: the row only with the "
                    "launcher's choice on)");
REXCVAR_DEFINE_BOOL(pgr4_menu_scale_shaders, true, "PGR4",
                    "DISPLAY's question on a render scale changed says too that the shaders may need to be "
                    "precompiled again (off: the restart alone); read each time the page opens");
REXCVAR_DEFINE_BOOL(pgr4_signout_title_from_update, true, "PGR4",
                    "Player 2's sign-out goes on to the title screen from GUIBank's GlobalUpdate, "
                    "as the game does on a profile change (off: from Intro\\PGR4_SignOut2.lua's "
                    "Init, where the request is lost and the screen stays empty); read at each "
                    "sign-out");
REXCVAR_DEFINE_BOOL(pgr4_menu_pages_keep_screen, true, "PGR4",
                    "Our options pages' screens (Intro\\P?_) leave the race screen as it was (off: "
                    "classed as menu screens, the race's effects off after a setting changed from "
                    "the pause)");
// Local change (02/12/2026, Tazz: « corrige le script »): ReplaysCityBadge. Read when the screen's
// script is loaded.
REXCVAR_DEFINE_BOOL(pgr4_replays_city_badge, true, "PGR4",
                    "The replays list (PGR On Demand, local replays) shows the selected replay's "
                    "city badge, route and cars once its data is read, not only after a press up or "
                    "down (the game's script left a white square)");
// Local change (02/12/2026, Tazz): DeleteContentLua and the EnumeratePhotos hook. Read when the
// lists' scripts are loaded and at each deletion asked.
REXCVAR_DEFINE_BOOL(pgr4_menu_delete_content, true, "PGR4",
                    "In the local photos' and replays' lists, Y deletes the selected one after the "
                    "game's yes / no popup (off: Y asks for another storage device, as on the "
                    "console)");

// Local change (20/12/2026, Tazz: « Modes de course cachés et Météos cachées »). The custom race
// (one console: solo and split screen; online unchanged). See HiddenModesLua and the hooks of
// sub_825C2CF0 and sub_825C4B00. Read when the screens' scripts are loaded and at each list.
// Tazz (20/12/2026): « il faudrait que les modes cachés s'activent dans le menu personnalisé à
// partir d'un choix du menu cheat [...] sur off par défaut ». Set by the CHEATS menu's line
// (pgr4_menu_events_cheat, the hooks of sub_82899F28 and sub_825E56D0), written to pgr4.toml.
REXCVAR_DEFINE_BOOL(pgr4_menu_events_cheat, true, "PGR4",
                    "The game's CHEATS menu (OPTIONS) has, after its own, a line that turns "
                    "pgr4_menu_hidden_modes on and off (off: the game's list alone)");
REXCVAR_DEFINE_BOOL(pgr4_menu_hidden_modes, false, "PGR4",
                    "The custom race's mode list has, after STREET RACE and ELIMINATION, the 11 "
                    "other modes the game plays in its own events, each on the routes that have "
                    "an event of the game for it (off: the two modes of the console)");
REXCVAR_DEFINE_BOOL(pgr4_menu_mode_objectives, true, "PGR4",
                    "Those modes' races have the objective of the game's event on that route, at "
                    "the difficulty chosen in place of the laps (off: no target, no time limit)");
REXCVAR_DEFINE_BOOL(pgr4_menu_mode_opponents, true, "PGR4",
                    "Those races have their own number of AI, none at first; the one chosen for a "
                    "street race or an elimination stays theirs (off: one number for them all)");
REXCVAR_DEFINE_BOOL(pgr4_menu_mode_class, true, "PGR4",
                    "Those races are for the vehicle class of the game's event, as a class locked "
                    "in the console's online lobby (off: any vehicle)");
REXCVAR_DEFINE_BOOL(pgr4_menu_career_events, true, "PGR4",
                    "Those modes have the career's events too, on their routes, at the career's "
                    "three difficulties after the event's five levels, the result to reach being "
                    "the best rival's (off: PGR Arcade's and the Medal Pursuit's events alone)");
REXCVAR_DEFINE_BOOL(pgr4_menu_event_reverse, true, "PGR4",
                    "Those races are run the way round of the game's event (off: always forward)");
REXCVAR_DEFINE_BOOL(pgr4_menu_hidden_weathers, true, "PGR4",
                    "The custom race's weather list has the 13 weathers with a light of their own "
                    "that the game keeps for its events (off: the weathers of the console)");
REXCVAR_DEFINE_BOOL(pgr4_menu_paint_return, true, "PGR4",
                    "Leaving the livery editor goes back to the vehicle it was opened on (off: to "
                    "the last vehicle raced in the career or PGR Arcade, as on the console)");
REXCVAR_DEFINE_BOOL(pgr4_menu_custom_race_memory, true, "PGR4",
                    "The custom race on one's own opens with the last one's vehicle, paint, mode, "
                    "opponents and options, kept on disk (off: the console's, a Ferrari Enzo and "
                    "STREET RACE each time)");
REXCVAR_DEFINE_BOOL(pgr4_menu_weather_icons, true, "PGR4",
                    "Those weathers have the icon of the city's weather of the same name (off: the "
                    "icon of their own card, another one for three of them)");

// ---------------------------------------------------------------------------------------------
// Local change (03/12/2026, Tazz: « tu mets le menu dans pgr on demand après photo, oubli pas la
// gestion des langues »). The achievements screen. PGR ON DEMAND (ContentServer\MainMenu.lua) gets
// an ACHIEVEMENTS entry (value 2) after VIEW PHOTOS, which opens ContentServer\PGR4_Achievements.lua:
// the game's local photos' list (PhotoMode\UIShowYourPhotos.lua: the list on the left, the photo and
// its texts on the right) with the title's achievements in place of the photos. The game itself has
// no such list (docs\etude_succes.md). Data: the XDBF of default.xex (title_xdbf: names and
// descriptions in 10 languages, points, 64x64 PNG icons) and the unlocks the runtime keeps
// (achievements(): IsUnlocked, GetUnlockTime, the PC's clock as a FILETIME). The icons go into the
// photo's texture (-98, *0x82AB413C) the way the photos' load writes a photo there (sub_825DE820),
// asked by the script through PhotoMode.EnumeratePhotos(0, 97), and are shown beside the list's
// names (AchievementsScreenLua). Read when PGR ON DEMAND's script is loaded and when the screen
// opens.
REXCVAR_DEFINE_BOOL(pgr4_menu_achievements_grey_locked, true, "PGR4",
                    "The icons of the achievements not unlocked yet are shown in grey (off: in "
                    "colour); read each time the achievements' screen opens");
REXCVAR_DEFINE_BOOL(pgr4_menu_achievements_hide_unreachable, true, "PGR4",
                    "The achievements' screen leaves out the 8 that need Xbox LIVE or its servers "
                    "(Ranked Match, PGR On Demand's uploads and votes, Xbox LIVE opponents), its "
                    "count too; read once, when the achievements are first read");
REXCVAR_DEFINE_DOUBLE(pgr4_menu_achievements_locked_opacity, 0.6, "PGR4",
                      "Opacity of the icons of the achievements not unlocked yet (1: opaque), "
                      "their buttons' colour alpha; read each time the achievements' screen opens");
REXCVAR_DEFINE_BOOL(pgr4_menu_achievements_icon_alpha, true, "PGR4",
                    "The achievements' icons drawn with their transparency (the photos' texture "
                    "read with its alpha while the screen is shown; off: their corners black); "
                    "read each time the achievements' screen opens");
REXCVAR_DEFINE_BOOL(pgr4_menu_achievements_texture_size, true, "PGR4",
                    "The achievements' icons laid out in the photos' texture at its own size, "
                    "which follows the render height (1280 x 548 in 21:9, 800 in 16:10; off: "
                    "1280x720 assumed, as before: no icons in another format); read each time the "
                    "achievements' screen opens");
REXCVAR_DEFINE_BOOL(pgr4_menu_achievements, true, "PGR4",
                    "PGR ON DEMAND has an ACHIEVEMENTS entry after VIEW PHOTOS: every achievement "
                    "with its icon, description and unlock date (off: the menu as on the "
                    "console)");
extern std::atomic<bool> g_pgr4_dev;  // pgr4-native draw.cpp: development only
REXCVAR_DECLARE(std::string, pgr4_native_capture_dir);  // native/draw.cpp: development logs

namespace {

// Text ids of the screen, from kAchBase + : a row's name, description, status (unlocked on
// <date> / not unlocked yet), and the count unlocked; no gamerscore on screen.
constexpr uint32_t kAchBase = kTextBase + 0x1000;
constexpr uint32_t kAchName = 0, kAchDesc = 100, kAchStatus = 200;
constexpr uint32_t kAchSummary = 400, kAchIds = 401;
constexpr size_t kAchMax = 100;  // entries listed at most (each range above holds 100)
// PhotoMode.EnumeratePhotos(0, 97): every icon written into the photos' texture (once, at the
// screen's Init). PhotoMode.EnumeratePhotos(selection, 96, first): the first row the icons are
// placed for, and the rows shown (dev probe). PhotoMode.EnumeratePhotos(0, 95): the screen's End,
// the photos' texture given back its opaque alpha (SetPhotoTextureAlpha).
constexpr double kAchAtlasKind = 97.0, kAchScrollKind = 96.0, kAchEndKind = 95.0;
// The photos' list (UIShowYourPhotos) has num_rows 14 of height 18 (its width and backing_height
// 18 too): 252 units. Ours: rows of 22 for the icons of 64 texels at 64/3 units (the interface is
// 480 units high: 64 pixels on a 1440-line screen), as many rows as the list's area holds (the
// frame's scroll bar's track, GUI.frame.height - 80, in rows of about 22: 12 of 21.93).
constexpr uint32_t kAchRowHeight = 22;
constexpr double kAchIconUnits = 64.0 / 3.0;
// The icons' left margin in the row's backing (the game's backing_x -32 from the list's x) and
// the names' column after them (the game's photos: offsetx -28).
constexpr double kAchIconX = -26.0, kAchNameX = 2.0;
static_assert(kTextCount < 0x1000, "our texts reach the achievements' ids");

// The XDBF's language (XLanguage) for each of the game's: it has no Czech, Hungarian or simplified
// Chinese, which get the English (as the runtime does for a language it lacks).
constexpr uint32_t kAchXLanguage[kLangCount] = {1, 3, 1, 5, 4, 1, 6, 2, 7, 11, 12, 1, 8};
// Characters of the XDBF's texts that the game's font of that language lacks (each font has only
// the characters of its language's .loc: work\loc_dump\*.chars, compared on 03/12/2026). An
// achievement whose name or description has one is shown in English (Korean: 9 of the 50,
// traditional Chinese: 20). The other missing characters are replaced (AchClean).
const std::u16string_view kAchMissing[kLangCount] = {
    u"", u"", u"", u"", u"", u"", u"", u"", u"괴맨멈묘윌젠풋", u"", u"", u"",
    u"俏凌娃屈拼探撓擊擦東某濃炮牆犢秀臣茅西蹟"};

struct AchEntry {
  uint32_t id = 0, image_id = 0, gamerscore = 0;
  std::string label[13], description[13];  // UTF-8, by XLanguage
};

// The achievements the port cannot give (Tazz, 04/12/2026: « retire les succès [impossibles] et
// ajuste le nombre total »): Xbox LIVE is left out of the port (only split screen and System Link
// play), so neither Ranked Match nor PGR On Demand's servers exist. By the XDBF's descriptions:
// 13 1-2 Finish, 14 Team Domination, 15 Team Leader (Ranked Match Team Championship), 47 First
// Timer (Ranked Match Championship), 61 PGR On Demand - Photo, 62 PGR On Demand - Video (upload
// and vote), 63 Giant Killer (a Rank 1 human on Xbox LIVE), 65 Beat Bizarre (a PGR 4 team member
// on Xbox LIVE).
constexpr uint32_t kAchUnreachable[] = {13, 14, 15, 47, 61, 62, 63, 65};

AchEntry AchRead(const rex::system::util::XdbfGameData& db, const auto& e) {
  AchEntry a;
  a.id = uint16_t(e.id);
  a.image_id = uint32_t(e.image_id);
  a.gamerscore = uint16_t(e.gamerscore);
  for (uint32_t x = 1; x < 13; ++x) {
    const auto language = rex::system::XLanguage(x);
    a.label[x] = db.GetStringTableEntry(language, uint16_t(e.label_id));
    a.description[x] = db.GetStringTableEntry(language, uint16_t(e.description_id));
  }
  return a;
}

// The title's achievements in the XDBF's order (ids 12 to 65 for PGR4), read once; without those
// above with pgr4_menu_achievements_hide_unreachable.
const std::vector<AchEntry>& AchCatalog() {
  static std::once_flag once;
  static std::vector<AchEntry> list;
  std::call_once(once, [] {
    auto* kernel = rex::system::kernel_state();
    if (!kernel) return;
    const rex::system::util::XdbfGameData db = kernel->title_xdbf();
    if (!db.is_valid()) {
      REXLOG_WARN("PGR4 menu: no XDBF in the title: no achievements to list");
      return;
    }
    uint32_t points = 0, total = 0;
    std::string left_out;
    const bool hide = REXCVAR_GET(pgr4_menu_achievements_hide_unreachable);
    for (const auto& e : db.GetAchievements()) {
      if (list.size() >= kAchMax) break;
      ++total;
      if (hide && std::find(std::begin(kAchUnreachable), std::end(kAchUnreachable),
                            uint32_t(uint16_t(e.id))) != std::end(kAchUnreachable)) {
        left_out += " " + std::to_string(uint16_t(e.id));
        continue;
      }
      AchEntry a = AchRead(db, e);
      points += a.gamerscore;
      list.push_back(std::move(a));
    }
    REXLOG_INFO("PGR4 menu: {} achievements read from the XDBF, {} listed ({} points), {} left out "
                "as unreachable in the port (pgr4_menu_achievements_hide_unreachable {}):{}",
                total, list.size(), points, total - list.size(), hide, left_out);
  });
  return list;
}

std::u16string Utf8To16(std::string_view s) {
  std::u16string out;
  for (size_t i = 0; i < s.size();) {
    const uint8_t b = uint8_t(s[i]);
    uint32_t c;
    size_t n;
    if (b < 0x80) c = b, n = 1;
    else if ((b >> 5) == 6) c = b & 0x1F, n = 2;
    else if ((b >> 4) == 14) c = b & 0x0F, n = 3;
    else if ((b >> 3) == 30) c = b & 0x07, n = 4;
    else {
      ++i;
      continue;
    }
    if (i + n > s.size()) break;
    for (size_t k = 1; k < n; ++k) c = c << 6 | (uint8_t(s[i + k]) & 0x3F);
    i += n;
    if (c >= 0x10000) {
      c -= 0x10000;
      out += char16_t(0xD800 + (c >> 10));
      out += char16_t(0xDC00 + (c & 0x3FF));
    } else {
      out += char16_t(c);
    }
  }
  return out;
}
std::u16string Ascii16(std::string_view s) { return std::u16string(s.begin(), s.end()); }

// An XDBF text as the font of `lang` can show it: its ending "\r\n" dropped and a line break inside
// made a space (the Russian description of n° 54 has one); '#' (only the English font has it:
// "Rank #1", "Puzzle #2") and '№' (Russian "Загадка №2", which its font lacks) taken out; in
// simplified Chinese (English texts), ' made ’; in traditional Chinese (English texts when its own
// lack a character), ! made ！. The fonts have every other character (checked as for kAchMissing).
std::u16string AchClean(Lang lang, std::u16string t) {
  while (!t.empty() && (t.back() == u'\r' || t.back() == u'\n' || t.back() == u' ')) t.pop_back();
  std::u16string out;
  for (size_t i = 0; i < t.size(); ++i) {
    const char16_t c = t[i];
    if (c == u'\r' || c == u'\n') {
      if (!out.empty() && out.back() != u' ') out += u' ';
      continue;
    }
    if ((c == u'#' && lang != kEn) || c == u'№') continue;
    if (c == u'\'' && lang == kSc) out += u'’';
    else if (c == u'!' && lang == kTc) out += u'！';
    else out += c;
  }
  return out;
}

// An achievement's name and description for the font of `lang`, and whether they are English in
// place of that language's (AchClean, kAchMissing).
struct AchStrings {
  std::u16string name, description;
  bool english = false;
};
AchStrings AchTexts(Lang lang, const AchEntry& a) {
  auto get = [&](uint32_t x) {
    return AchStrings{AchClean(lang, Utf8To16(a.label[x])),
                      AchClean(lang, Utf8To16(a.description[x])), x == 1 && kAchXLanguage[lang] != 1};
  };
  AchStrings s = get(kAchXLanguage[lang]);
  const std::u16string_view missing = kAchMissing[lang];
  auto lacks = [&](const std::u16string& t) {
    return t.find_first_of(missing.data(), 0, missing.size()) != std::u16string::npos;
  };
  if (s.name.empty() || (!missing.empty() && (lacks(s.name) || lacks(s.description))))
    s = get(1);
  return s;
}

// For the notice of any of them (pgr4_achievement_notice.h): those the screen leaves out too.
const AchEntry* AchAny(uint32_t id) {
  static std::mutex mutex;
  static std::map<uint32_t, AchEntry> others;
  const std::vector<AchEntry>& list = AchCatalog();
  const auto listed = std::find_if(list.begin(), list.end(), [&](const AchEntry& a) { return a.id == id; });
  if (listed != list.end()) return &*listed;
  std::lock_guard<std::mutex> lock(mutex);
  if (const auto it = others.find(id); it != others.end()) return &it->second;
  auto* kernel = rex::system::kernel_state();
  if (!kernel) return nullptr;
  const rex::system::util::XdbfGameData db = kernel->title_xdbf();
  if (!db.is_valid()) return nullptr;
  for (const auto& e : db.GetAchievements())
    if (uint32_t(uint16_t(e.id)) == id) return &others.emplace(id, AchRead(db, e)).first->second;
  return nullptr;
}

// The PC's local date of a FILETIME, written as in `lang` (empty if there is none).
std::u16string AchDate(Lang lang, uint64_t filetime) {
  constexpr uint64_t kUnixEpoch = 116444736000000000ull;  // 1970-01-01 as a FILETIME
  if (filetime <= kUnixEpoch) return {};
  const std::time_t t = std::time_t((filetime - kUnixEpoch) / 10000000ull);
  std::tm tm{};
  if (localtime_s(&tm, &t) != 0) return {};
  const int d = tm.tm_mday, m = tm.tm_mon + 1, y = tm.tm_year + 1900;
  char text[32];
  switch (lang) {
    case kJa:
    case kKo:
    case kSc:
    case kTc:
      std::snprintf(text, sizeof(text), "%04d/%02d/%02d", y, m, d);
      break;
    case kHu:
      std::snprintf(text, sizeof(text), "%04d.%02d.%02d.", y, m, d);
      break;
    case kCz:
    case kDe:
    case kPl:
    case kRu:
      std::snprintf(text, sizeof(text), "%02d.%02d.%04d", d, m, y);
      break;
    default:
      std::snprintf(text, sizeof(text), "%02d/%02d/%04d", d, m, y);
      break;
  }
  return Ascii16(text);
}

const rex::system::AchievementManager* AchUnlocks() {
  auto* kernel = rex::system::kernel_state();
  return kernel ? &kernel->achievements() : nullptr;
}

// The list's order (Tazz, 04/12/2026: « que les succès débloqués s'affichent en premier et classés
// par date d'obtention, du plus vieux au plus récent »): row -> index in AchCatalog. The unlocked
// ones by their unlock time (FILETIME), oldest first, then the others in the XDBF's order; equal
// times keep the XDBF's order (stable sort). Made again at each opening of the screen
// (AchNewOrder, under g_text_mutex as the texts that read it).
std::vector<uint32_t> g_ach_order;
void AchNewOrder() {
  const std::vector<AchEntry>& list = AchCatalog();
  const rex::system::AchievementManager* unlocks = AchUnlocks();
  struct Row {
    uint32_t index;
    bool unlocked;
    uint64_t time;
  };
  std::vector<Row> rows;
  for (uint32_t i = 0; i < list.size(); ++i) {
    const bool unlocked = unlocks && unlocks->IsUnlocked(list[i].id);
    rows.push_back({i, unlocked, unlocked ? unlocks->GetUnlockTime(list[i].id) : 0});
  }
  std::stable_sort(rows.begin(), rows.end(), [](const Row& a, const Row& b) {
    if (a.unlocked != b.unlocked) return a.unlocked;
    return a.unlocked && a.time < b.time;
  });
  g_ach_order.clear();
  for (const Row& r : rows) g_ach_order.push_back(r.index);
}

// The text of the achievements' id kAchBase + offset in `lang` (offset % 100: the list's row).
std::u16string AchText(Lang lang, uint32_t offset) {
  const std::vector<AchEntry>& list = AchCatalog();
  const rex::system::AchievementManager* unlocks = AchUnlocks();
  auto unlocked = [&](const AchEntry& a) { return unlocks && unlocks->IsUnlocked(a.id); };
  // No gamerscore on screen (Tazz, 04/12/2026): Xbox points mean nothing in the port.
  if (offset == kAchSummary) {
    uint32_t count = 0;
    for (const AchEntry& a : list) count += unlocked(a) ? 1 : 0;
    return Ascii16(std::to_string(count) + " / " + std::to_string(list.size()));
  }
  const uint32_t row = offset % 100, kind = offset - row;
  if (row >= g_ach_order.size() || g_ach_order[row] >= list.size()) return {};
  const AchEntry& a = list[g_ach_order[row]];
  switch (kind) {
    case kAchName:
      return AchTexts(lang, a).name;
    case kAchDesc:
      return AchTexts(lang, a).description;
    case kAchStatus: {
      if (!unlocked(a)) return TextIn(lang, kAchLocked);
      std::u16string s = TextIn(lang, kAchUnlocked);
      if (const std::u16string date = AchDate(lang, unlocks->GetUnlockTime(a.id)); !date.empty()) {
        // The full-width colon ends the Chinese prefixes: no space after it.
        if (s.back() != u'：') s += u' ';
        s += date;
      }
      return s;
    }
  }
  return {};
}

// Guest UTF-16BE copies of the achievements' texts, made again (in place when they fit) once a
// generation: AchNewGeneration at each opening of the screen, for the unlocks since.
struct AchGuest {
  uint32_t addr = 0, capacity = 0, generation = 0;
};
std::unordered_map<uint32_t, AchGuest> g_ach_guest;  // by language << 16 | offset
uint32_t g_ach_generation = 1;
void AchNewGeneration() {
  std::lock_guard<std::mutex> lock(g_text_mutex);
  AchNewOrder();
  ++g_ach_generation;
}
uint32_t AchGuestText(Lang lang, uint32_t offset) {
  std::lock_guard<std::mutex> lock(g_text_mutex);
  AchGuest& g = g_ach_guest[uint32_t(lang) << 16 | offset];
  if (g.addr && g.generation == g_ach_generation) return g.addr;
  const std::u16string text = AchText(lang, offset);
  const uint32_t chars = uint32_t(text.size() + 1);
  if (chars > g.capacity) {
    const uint32_t addr = rex::system::kernel_memory()->SystemHeapAlloc(chars * 2);
    if (!addr) return 0;
    g.addr = addr;
    g.capacity = chars;
  }
  auto* out = rex::system::kernel_memory()->TranslateVirtual<uint8_t*>(g.addr);
  for (uint32_t k = 0; k < chars; ++k) {
    const char16_t c = k < text.size() ? text[k] : u'\0';
    out[2 * k] = uint8_t(c >> 8);
    out[2 * k + 1] = uint8_t(c & 0xFF);
  }
  g.generation = g_ach_generation;
  return g.addr;
}

// The game's texture of the photos (name -98): k_8_8_8_8, tiled, made by sub_824B8200 as
// 1280x720, whose 720 our hooks make the render height (config/tu2.toml, Pgr4RenderHeightHook at
// 0x824B8274 and 0x824B82D8): 1280x548 in 21:9, 1280x800 in 16:10, 1280x360 in 32:9.
constexpr uint32_t kPhotoTexturePointer = 0x82AB413C;
constexpr uint32_t kPhotoWidth = 1280, kPhotoHeight = 720;
// The icons in it, as the XDBF has them (64x64), each in a 66x66 cell whose border repeats its
// edge (the bilinear filter at the icon's edge reads its own texels, not the next icon's): as many
// cells a row as the texture's width holds (19 in 1280), the list's row r in cell r. The script's
// u, v (AchievementsScreenLua) and the writer (WriteAchievementAtlas) both lay them out in the
// size AchievementsScreenLua reads (g_ach_texture_w, _h; Tazz, 04/12/2026: icons broken in 21:9,
// where the writer wanted 1280x720 and wrote nothing, and the v were over 720).
constexpr uint32_t kAchIcon = 64, kAchCell = 66;
std::atomic<uint32_t> g_ach_texture_w{kPhotoWidth}, g_ach_texture_h{kPhotoHeight};

// The photos' texture's size from its fetch constant (the header's +0x1C, word 2: width - 1 in
// bits 0-12, height - 1 in bits 13-25; the game's 0059E4FF is 1280x720), what the GPU samples
// the u, v in. 0 when the texture is not made yet.
uint32_t PhotoTextureSize(const uint8_t* base, uint32_t& w, uint32_t& h) {
  w = h = 0;
  const uint32_t texture = rex::memory::load_and_swap<uint32_t>(base + kPhotoTexturePointer);
  if (!texture) return 0;
  const uint32_t word2 = rex::memory::load_and_swap<uint32_t>(base + texture + 0x1C + 8);
  w = (word2 & 0x1FFF) + 1;
  h = ((word2 >> 13) & 0x1FFF) + 1;
  return word2;
}

// sub_827D83E8's texel address (the photos' load): x, y in a 32-bit tiled texture `width` wide.
uint32_t PhotoTexelOffset(uint32_t x, uint32_t y, uint32_t width) {
  uint32_t u = ((x & 7) + (y & 6) * 4) * 4;
  u = ((x >> 5) + ((width + 0x1F) >> 5) * (y >> 5)) * 0x200 + ((u & 0xFFFFFFF0) + (y & 1) * 8) * 2 +
      (u & 0xF) + (y & 8) * 0x20;
  return (((u & 0xFFFFFE00) + (y & 0x10) * 0x10) * 2 + (u & 0x1C0)) * 4 +
         (((x & 0xFFFFFFF8) + (y & 0x7FFFFFFB) * 2) & 0x18) * 8 + (u & 0x3F);
}

// The photos' texture is made X8R8G8B8 (sub_824B8200: sub_822B3FC8 with the format 0x28280106):
// its fetch constant (the header's +0x1C, 6 words) reads W as one (word 3, bits 10-12 = 5; the
// photos are opaque), so the icons' transparent corners came out black. While the achievements'
// screen is shown W reads the texels' alpha (3); its End gives the game's back. The swizzle is read
// at each bind (pgr4-native: TextureCache::Get builds the view's component mapping from the fetch
// constant, textures.cpp). Returns the word 3 found, for the log.
constexpr uint32_t kFetchWord3 = 0x1C + 12, kSwizzleWShift = 10, kSwizzleWMask = 7u << 10;
uint32_t g_photo_word3_saved = 0;  // the game's word 3 while ours is in, 0 otherwise
uint32_t SetPhotoTextureAlpha(uint8_t* base, uint32_t texture, bool alpha) {
  if (!texture) return 0;
  uint8_t* word = base + texture + kFetchWord3;
  const uint32_t found = rex::memory::load_and_swap<uint32_t>(word);
  if (alpha) {
    if (((found & kSwizzleWMask) >> kSwizzleWShift) != 5) return found;  // not the game's: left
    g_photo_word3_saved = found;
    rex::memory::store_and_swap<uint32_t>(word, (found & ~kSwizzleWMask) | 3u << kSwizzleWShift);
  } else if (g_photo_word3_saved) {
    // Only ours given back (the texture made again since would have the game's already).
    if (found == ((g_photo_word3_saved & ~kSwizzleWMask) | 3u << kSwizzleWShift))
      rex::memory::store_and_swap<uint32_t>(word, g_photo_word3_saved);
    g_photo_word3_saved = 0;
  }
  return found;
}

}  // namespace

// Local change (29/12/2026): for the notice of an achievement (pgr4_achievement_notice.h).
std::vector<uint32_t> Pgr4AchievementsListed() {
  std::vector<uint32_t> ids;
  for (const AchEntry& a : AchCatalog()) ids.push_back(a.id);
  return ids;
}
bool Pgr4AchievementOf(uint32_t id, int language, std::u16string& name, uint32_t& image) {
  const AchEntry* const a = AchAny(id);
  if (!a) return false;
  const Lang lang = Lang(std::clamp(language, 0, int(kLangCount) - 1));
  name = AchTexts(lang, *a).name;
  // Local change (31/12/2026): a race has the small font alone (loc\<language>\fonts\game_font.dat, kAchMissing is of
  // the menus' larger one). Of its characters the traditional Chinese names lack these, 8 of the 50: in English, as
  // AchTexts does. The Japanese, Korean and simplified Chinese ones lack none (work\police_course\liste.md).
  constexpr std::u16string_view kRaceMissing = u"霸王冠軍覺鬼斧工今敵";
  if (lang == kTc && name.find_first_of(kRaceMissing) != std::u16string::npos)
    name = AchClean(lang, Utf8To16(a->label[1]));
  image = a->image_id;
  return true;
}
uint32_t Pgr4PictureTexel(uint32_t x, uint32_t y, uint32_t width) { return PhotoTexelOffset(x, y, width); }

REX_EXTERN(sub_826C87A0);  // the surface of a texture's level (r3 texture, r4 level)
REX_EXTERN(sub_826C8C40);  // the surface's D3DSURFACE_DESC (width at +0x18, height at +0x1C)
REX_EXTERN(sub_826C8CD8);  // LockRect(surface, rect, area, flags): rect = pitch, then the texels
REX_EXTERN(sub_826C6BA8);  // UnlockRect(surface)
REX_EXTERN(sub_826CF670);  // the surface released

namespace {

// Every icon of the list written into the photos' texture, the list's row r in the cell r
// (kAchCell), by the photos' load's own path (sub_825DE820 and sub_827D8708): the texture's level 0
// (sub_826C87A0), its description (sub_826C8C40), locked for writing (sub_826C8CD8, flags 0: our
// lock hook marks the write, BeforeTextureLock, so the texture shows the memory and not an older
// resolve), the texels written where sub_827D83E8 writes them (bytes B, G, R, and here the alpha),
// unlocked (sub_826C6BA8) and released (sub_826CF670). Once, at the screen's Init: the PNGs decoded
// first, then one lock for all of them, at the lock's address as the guest sees it (GuestPtr: the
// 0xE0000000 range's 4 KB offset) and read back where the GPU reads it. With
// pgr4_menu_achievements_icon_alpha the texture reads the alpha while the screen is shown
// (SetPhotoTextureAlpha) and the colours stay straight; without it they are premultiplied (the
// corners black). An icon of another size than 64x64 is taken by its nearest texel. With
// pgr4_menu_achievements_grey_locked, the icon of an achievement not unlocked yet is written in
// grey (Rec. 709 luma of the colour as written, the alpha kept): the
// atlas is written again at each opening, so an unlock shows in colour the next time.
void WriteAchievementAtlas(PPCContext& ctx, uint8_t* base) {
  const auto t0 = std::chrono::steady_clock::now();
  const std::vector<AchEntry>& list = AchCatalog();
  std::vector<uint32_t> order;
  {
    std::lock_guard<std::mutex> lock(g_text_mutex);
    order = g_ach_order;
  }
  auto* kernel = rex::system::kernel_state();
  if (!kernel || order.empty() || order.size() > kAchMax) {
    REXLOG_WARN("PGR4 menu: achievements' icons asked with {} rows listed: nothing written",
                order.size());
    return;
  }
  const rex::system::util::XdbfGameData db = kernel->title_xdbf();
  constexpr size_t kIconBytes = size_t(kAchIcon) * kAchIcon * 4;
  std::vector<uint8_t> icons(order.size() * kIconBytes, 0);
  std::vector<uint32_t> undecoded;
  uint32_t other_size = 0, greyed = 0;
  const bool grey_locked = REXCVAR_GET(pgr4_menu_achievements_grey_locked);
  // With the alpha read (pgr4_menu_achievements_icon_alpha) the colours stay straight: the menus'
  // quads blend source alpha / one minus source alpha (RB_BLENDCONTROL 07010706 in the draw log),
  // which multiplies them by the alpha itself. Without it, premultiplied (black corners).
  const bool icon_alpha = REXCVAR_GET(pgr4_menu_achievements_icon_alpha);
  const rex::system::AchievementManager* unlocks = AchUnlocks();
  std::vector<uint8_t> grey(order.size(), 0);
  for (size_t r = 0; r < order.size(); ++r) {
    const AchEntry& a = list[order[r]];
    grey[r] = grey_locked && !(unlocks && unlocks->IsUnlocked(a.id));
    int w = 0, h = 0;
    std::vector<uint8_t> rgba;
    if (const auto block = db.GetEntry(rex::system::util::XdbfSection::kImage, a.image_id))
      rgba = rex::ui::DecodeImageRGBA(block.buffer, block.size, w, h);
    if (rgba.empty() || w <= 0 || h <= 0) {
      undecoded.push_back(a.id);
      continue;
    }
    if (w != int(kAchIcon) || h != int(kAchIcon)) ++other_size;
    uint8_t* icon = icons.data() + r * kIconBytes;
    for (uint32_t y = 0; y < kAchIcon; ++y) {
      for (uint32_t x = 0; x < kAchIcon; ++x) {
        const uint8_t* p =
            rgba.data() + (size_t(y * uint32_t(h) / kAchIcon) * w + x * uint32_t(w) / kAchIcon) * 4;
        uint8_t* q = icon + (size_t(y) * kAchIcon + x) * 4;
        for (int c = 0; c < 3; ++c)
          q[c] = icon_alpha ? p[c] : uint8_t((p[c] * p[3] + 127) / 255);
        q[3] = p[3];
        if (grey[r]) {
          // 0.2126, 0.7152, 0.0722 in 1/65536 (sum 65536): at most 255.
          const uint32_t luma = (13933u * q[0] + 46871u * q[1] + 4732u * q[2] + 32768u) >> 16;
          q[0] = q[1] = q[2] = uint8_t(luma);
        }
      }
    }
    greyed += grey[r];
  }
  const uint32_t texture = rex::memory::load_and_swap<uint32_t>(base + kPhotoTexturePointer);
  if (!texture) {
    REXLOG_WARN("PGR4 menu: the photos' texture is not made: achievements' icons not written");
    return;
  }
  // The description (32 bytes) and the lock's rect (8), in guest memory.
  static uint32_t scratch = 0;
  if (!scratch) scratch = rex::system::kernel_memory()->SystemHeapAlloc(64);
  if (!scratch) return;
  std::memset(base + scratch, 0, 64);
  const PPCContext saved = ctx;
  ctx.r3.u64 = texture;
  ctx.r4.u64 = 0;
  sub_826C87A0(ctx, base);
  const uint32_t surface = ctx.r3.u32;
  ctx = saved;
  if (!surface) {
    REXLOG_WARN("PGR4 menu: no surface for the photos' texture {:08X}: achievements' icons not "
                "written",
                texture);
    return;
  }
  ctx.r3.u64 = surface;
  ctx.r4.u64 = scratch;
  sub_826C8C40(ctx, base);
  ctx = saved;
  const uint32_t format = rex::memory::load_and_swap<uint32_t>(base + scratch);
  const uint32_t width = rex::memory::load_and_swap<uint32_t>(base + scratch + 0x18);
  const uint32_t height = rex::memory::load_and_swap<uint32_t>(base + scratch + 0x1C);
  uint32_t texels = 0, physical = 0;
  bool written = false;
  // Each icon's centre texel read back (B, G, R, A) against its computed value (R, G, B, A).
  struct Check {
    uint8_t read[4] = {}, computed[4] = {};
  };
  std::vector<Check> checks(order.size());
  uint32_t different = 0;
  // The layout the script's u, v were computed in (AchievementsScreenLua), which must be this
  // surface's size, and hold every row's cell.
  const uint32_t layout_w = g_ach_texture_w.load(std::memory_order_relaxed);
  const uint32_t layout_h = g_ach_texture_h.load(std::memory_order_relaxed);
  const uint32_t per_row = layout_w / kAchCell;
  const bool fits = per_row && order.size() <= size_t(per_row) * (layout_h / kAchCell);
  if (width == layout_w && height == layout_h && fits) {
    ctx.r3.u64 = surface;
    ctx.r4.u64 = scratch + 0x20;
    ctx.r5.u64 = 0;
    ctx.r6.u64 = 0;
    sub_826C8CD8(ctx, base);
    ctx = saved;
    texels = rex::memory::load_and_swap<uint32_t>(base + scratch + 0x24);
    // The lock's pointer is in 0xE0000000 (physical 4 KB pages), which the guest sees 4 KB
    // further (physical = address - 0xE0000000 + 0x1000): base + texels alone wrote one 32x32
    // tile (0x1000 bytes) early, every icon 32 texels left of its cell and 4 KB before the
    // texture overwritten (read in the game's memory on 04/12/2026). GuestPtr adds that offset as
    // the recompiled code does (rex::memory::detail::PhysicalHostOffset).
    uint8_t* const host = texels ? rex::memory::GuestPtr(base, texels) : nullptr;
    // The texture as the GPU reads it, through the physical 64 KB view (0xA0000000, no offset):
    // the fetch constant's base (the header's +0x20) less 0xE0000000, plus 0x1000 there.
    const uint32_t fetch_base =
        rex::memory::load_and_swap<uint32_t>(base + texture + 0x20) & 0xFFFFF000u;
    physical =
        (fetch_base & 0x1FFFFFFFu) + (fetch_base >= 0xE0000000u ? 0x1000u : 0u);
    const uint8_t* const gpu = base + 0xA0000000u + physical;
    if (texels) {
      for (size_t r = 0; r < order.size(); ++r) {
        const uint8_t* icon = icons.data() + r * kIconBytes;
        const uint32_t cx = uint32_t(r % per_row) * kAchCell;
        const uint32_t cy = uint32_t(r / per_row) * kAchCell;
        for (uint32_t y = 0; y < kAchCell; ++y) {
          const uint32_t iy = uint32_t(std::clamp<int>(int(y) - 1, 0, int(kAchIcon) - 1));
          for (uint32_t x = 0; x < kAchCell; ++x) {
            const uint32_t ix = uint32_t(std::clamp<int>(int(x) - 1, 0, int(kAchIcon) - 1));
            const uint8_t* q = icon + (size_t(iy) * kAchIcon + ix) * 4;
            uint8_t* texel = host + PhotoTexelOffset(cx + x, cy + y, width);
            texel[0] = q[2];  // B
            texel[1] = q[1];  // G
            texel[2] = q[0];  // R
            texel[3] = q[3];  // A
          }
        }
        constexpr uint32_t kCentre = kAchIcon / 2;
        Check& k = checks[r];
        std::memcpy(k.read, gpu + PhotoTexelOffset(cx + 1 + kCentre, cy + 1 + kCentre, width), 4);
        std::memcpy(k.computed, icon + (size_t(kCentre) * kAchIcon + kCentre) * 4, 4);
        if (k.read[0] != k.computed[2] || k.read[1] != k.computed[1] ||
            k.read[2] != k.computed[0] || k.read[3] != k.computed[3])
          ++different;
      }
      ctx.r3.u64 = surface;
      sub_826C6BA8(ctx, base);
      ctx = saved;
      written = true;
    }
  }
  ctx.r3.u64 = surface;
  sub_826CF670(ctx, base);
  ctx = saved;
  // The texture read with its alpha while the screen is shown (or the game's swizzle kept).
  const uint32_t word3 = written ? SetPhotoTextureAlpha(base, texture, icon_alpha) : 0;
  const uint32_t word3_now =
      rex::memory::load_and_swap<uint32_t>(base + texture + kFetchWord3);
  const double ms =
      std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
  if (!written) {
    REXLOG_WARN("PGR4 menu: the photos' texture {:08X} is {}x{} format {:08X}, texels {:08X}, the "
                "script's u, v laid out in {}x{} ({} cells a row, {} rows{}): achievements' "
                "icons not written",
                texture, width, height, format, texels, layout_w, layout_h, per_row,
                order.size(), fits ? "" : ", NOT HELD");
    return;
  }
  std::string ids;
  for (uint32_t id : undecoded) ids += " " + std::to_string(id);
  REXLOG_INFO("PGR4 menu: achievements' icons: {} written into the photos' texture {:08X} "
              "(surface {:08X}, {}x{}, format {:08X}, texels {:08X}), {} not decoded{}, {} not "
              "64x64, {} in grey (not unlocked, pgr4_menu_achievements_grey_locked {}), {} "
              "centres read where the GPU reads (physical {:08X}) different; fetch word 3 {:08X} -> "
              "{:08X} (swizzle W {} -> {}, 3 the alpha, 5 one; "
              "pgr4_menu_achievements_icon_alpha {}); {:.2f} ms",
              order.size() - undecoded.size(), texture, surface, width, height, format, texels,
              undecoded.size(), ids, other_size, greyed, grey_locked, different, physical, word3,
              word3_now, (word3 & kSwizzleWMask) >> kSwizzleWShift,
              (word3_now & kSwizzleWMask) >> kSwizzleWShift, icon_alpha, ms);
  if (icon_alpha && ((word3_now & kSwizzleWMask) >> kSwizzleWShift) != 3)
    REXLOG_WARN("PGR4 menu: the photos' texture's fetch word 3 is {:08X}, not the game's "
                "X8R8G8B8 swizzle: the achievements' icons keep it (corners black)",
                word3_now);
  // Development, or a centre that differs: each row's icon, its cell and its centre.
  const bool dev = g_pgr4_dev.load(std::memory_order_relaxed);
  for (size_t r = 0; r < order.size(); ++r) {
    const Check& k = checks[r];
    const bool agree = k.read[0] == k.computed[2] && k.read[1] == k.computed[1] &&
                       k.read[2] == k.computed[0] && k.read[3] == k.computed[3];
    if (agree && !dev) continue;
    const AchEntry& a = list[order[r]];
    REXLOG_INFO("PGR4 achievements probe: icon of row {} (id {}, image {}) in cell {},{}: centre "
                "read BGRA {:02X} {:02X} {:02X} {:02X}, computed RGBA {:02X} {:02X} {:02X} "
                "{:02X}, {}{}",
                r, a.id, a.image_id, (r % per_row) * kAchCell,
                (r / per_row) * kAchCell, k.read[0], k.read[1], k.read[2], k.read[3],
                k.computed[0], k.computed[1], k.computed[2], k.computed[3],
                grey[r] ? "grey (locked)" : "colour",
                agree ? "" : " DIFFERENT");
    // A grey icon must read back with B = G = R; a colour one is not checked for that.
    if (grey[r] && !(k.read[0] == k.read[1] && k.read[1] == k.read[2]))
      REXLOG_WARN("PGR4 achievements probe: icon of row {} (id {}) meant grey reads back BGRA "
                  "{:02X} {:02X} {:02X}: NOT GREY",
                  r, a.id, k.read[0], k.read[1], k.read[2]);
  }
}

// Development (pgr4_native_capture_dir set): one frame's draws logged (<capture dir>\draws-f<n>.txt,
// the menus' quads with their whole vertices) a second after the icons are written, the screen
// shown by then: <capture dir>\draw-debug.txt at 0, then 16 (the renderer logs on the bit's rising
// edge, polling every 15 frames), then 0 again. What the icons' quads carry to the GPU (their
// corners' texture coordinates) and the photos' texture as bound, without asking for a test.
[[maybe_unused]] void LogAchievementsDraws() {
  static std::atomic<bool> busy{false};
  const std::string dir = REXCVAR_GET(pgr4_native_capture_dir);
  if (dir.empty() || busy.exchange(true)) return;
  const std::filesystem::path path = std::filesystem::path(dir) / "draw-debug.txt";
  std::thread([path] {
    auto put = [&](const char* mask) {
      if (std::FILE* f = std::fopen(path.string().c_str(), "w")) {
        std::fputs(mask, f);
        std::fclose(f);
      }
    };
    put("0");
    std::this_thread::sleep_for(std::chrono::milliseconds(1000));
    put("16");
    std::this_thread::sleep_for(std::chrono::milliseconds(2000));
    put("0");
    REXLOG_INFO("PGR4 achievements probe: draws logged to {} (draws-f*.txt, its newest)",
                path.parent_path().string());
    busy.store(false);
  }).detach();
}

// Development: the first row the icons' group is placed for (the script's, at each change) against
// the one the list's render shows for that selection (sub_8288FB70: selection - num_rows / 2,
// within 0 and rows - num_rows): MISMATCH if they differ, the icons then not beside their names.
// The rows shown are the script's (the list's area, the frame's scroll bar's track, in rows of about
// 22): its num_rows, their height and that area logged with them, TOO MANY if they overrun it.
void LogAchievementsScroll(double selection, double first, double rows, double area,
                           double height) {
  if (!g_pgr4_dev.load(std::memory_order_relaxed)) return;
  const int n = int(AchCatalog().size());
  const int r = std::isnan(rows) ? 0 : int(rows);
  const int hidden = std::max(0, n - r);
  const int shown = std::clamp(int(selection) - r / 2, 0, hidden);
  // Checked (04/12/2026, 455 lines, none wrong): only a wrong placement or rows overrunning
  // their area is written now.
  if (double(shown) == first && r * height <= area + 0.01) return;
  REXLOG_WARN("PGR4 achievements probe: selection {} -> icons placed for first row {}, the list's "
              "{} ({} rows, {} shown of {:.3f} units, {:.3f} together, in an area of {:.3f}, {} "
              "hidden){}{}",
              selection, first, shown, n, r, height, r * height, area, hidden,
              double(shown) == first ? "" : " MISMATCH",
              r * height > area + 0.01 ? " TOO MANY" : "");
}

// The screen's End: the photos' texture given back its opaque alpha (SetPhotoTextureAlpha).
void EndAchievementsScreen(uint8_t* base) {
  const uint32_t texture = rex::memory::load_and_swap<uint32_t>(base + kPhotoTexturePointer);
  const uint32_t found = SetPhotoTextureAlpha(base, texture, false);
  const uint32_t now = texture ? rex::memory::load_and_swap<uint32_t>(base + texture + kFetchWord3) : 0;
  REXLOG_INFO("PGR4 menu: achievements' screen ended: the photos' texture {:08X} fetch word 3 "
              "{:08X} -> {:08X} (swizzle W {} -> {}, 5 the game's){}",
              texture, found, now, (found & kSwizzleWMask) >> kSwizzleWShift,
              (now & kSwizzleWMask) >> kSwizzleWShift,
              ((now & kSwizzleWMask) >> kSwizzleWShift) == 5 ? "" : " NOT GIVEN BACK");
}

std::string Utf16To8(std::u16string_view s) {
  std::string out;
  for (size_t i = 0; i < s.size(); ++i) {
    uint32_t c = s[i];
    if (c >= 0xD800 && c < 0xDC00 && i + 1 < s.size())
      c = 0x10000 + ((c - 0xD800) << 10) + (s[++i] - 0xDC00);
    if (c < 0x80) {
      out += char(c);
    } else if (c < 0x800) {
      out += char(0xC0 | c >> 6), out += char(0x80 | (c & 0x3F));
    } else if (c < 0x10000) {
      out += char(0xE0 | c >> 12), out += char(0x80 | (c >> 6 & 0x3F)),
          out += char(0x80 | (c & 0x3F));
    } else {
      out += char(0xF0 | c >> 18), out += char(0x80 | (c >> 12 & 0x3F)),
          out += char(0x80 | (c >> 6 & 0x3F)), out += char(0x80 | (c & 0x3F));
    }
  }
  return out;
}

// At each opening of the screen: its totals and language; in development every row as the screen
// will show it (name, status, description), its unlock time (the order's key), and those shown in
// English in place of their language. A row out of order (an unlocked one after a locked one, or
// an older unlock after a newer) is written ORDER.
void LogAchievementsScreen(Lang lang) {
  const std::vector<AchEntry>& list = AchCatalog();
  REXLOG_INFO("PGR4 menu: achievements' screen, {} (page language {})",
              Utf16To8(AchText(lang, kAchSummary)), uint32_t(lang));
  if (!g_pgr4_dev.load(std::memory_order_relaxed)) return;
  const rex::system::AchievementManager* unlocks = AchUnlocks();
  bool previous_unlocked = true;
  uint64_t previous_time = 0;
  for (uint32_t row = 0; row < g_ach_order.size(); ++row) {
    const AchEntry& a = list[g_ach_order[row]];
    const bool unlocked = unlocks && unlocks->IsUnlocked(a.id);
    const uint64_t time = unlocked ? unlocks->GetUnlockTime(a.id) : 0;
    const bool in_order =
        (previous_unlocked || !unlocked) && (!unlocked || !previous_unlocked || time >= previous_time);
    previous_unlocked = unlocked;
    if (unlocked) previous_time = time;
    const AchStrings s = AchTexts(lang, a);
    REXLOG_INFO("PGR4 achievements probe: row {} id {} image {}{} unlock {:016X}{}: \"{}\" | \"{}\" "
                "| \"{}\"",
                row, a.id, a.image_id, s.english ? " (English)" : "", time,
                in_order ? "" : " ORDER", Utf16To8(s.name),
                Utf16To8(AchText(lang, kAchStatus + row)), Utf16To8(s.description));
  }
}

// PGR ON DEMAND's entry: added (value 2) after VIEW PHOTOS's help, before the game's
// RestoreMenuSelection so that coming back selects it again; A on it opens our screen as the
// game's entries open theirs (StoreMenuSelection, PlayMenuNext, GUI.finished). The loading
// screen's capture goes off there and on again at B, as the game does around its photos
// (ContentServer\MainMenu.lua's VIEW PHOTOS, ViewPhotosMenu.lua's B): on, it resolves each frame
// into the photos' texture's memory (sub_825CC2F0 sets 0x82A9425A, read by sub_824C4AC0, whose
// resolve sub_826CBEE0) and the icon was gone two frames after its upload (run.log 03/12, 23:49).
std::string AchievementsEntryLua() {
  return R"lua(
local pgr4_ach_init = Init
function Init()
  local help = UIButtons.AddItemHelp
  UIButtons.AddItemHelp = function(menu, text, ...)
    local r = help(menu, text, ...)
    if text == UIText.IDS_VIEW_PHOTOS_HELP then
      UIButtons.AddItem(menu, 2, )lua" +
         Id(kAchEntry) + R"lua(, false)
      help(menu, )lua" +
         Id(kAchHelp) + R"lua()
    end
    return r
  end
  pgr4_ach_init()
  UIButtons.AddItemHelp = help
end
local pgr4_ach_message_update = MessageUpdate
function MessageUpdate(message, a, b, c, d)
  if message == "BUTTON_NEXT" and GUI.finished ~= true and
      UIButtons.GetSelection(GUI.menu_ID) == 2 then
    StoreMenuSelection(GUI.menu_ID)
    PlayMenuNext()
    GUI.finished = true
    GothamSystem.EnableLoadingScreenCapture(false)
    UIScreen.SetNextScreen("ContentServer\\PGR4_Achievements.lua")
    return false
  end
  return pgr4_ach_message_update(message, a, b, c, d)
end
)lua";
}

// Our screen, after the game's photos' list chunk (its GUI, Init and the rest defined). Tazz,
// 04/12/2026: « je veux les icônes en 64x64 qui s'affichent dans la liste à gauche avant le nom du
// succès, que les succès débloqués s'affichent en premier et classés par date d'obtention [...],
// que l'affichage du nombre et des points s'affiche dans la barre mais aligné à droite de là où il
// y a SUCCÈS, et du coup dans le côté droit les textes qu'on a déjà, centrés dans le cadre rouge ».
// - The list: the rows in AchNewOrder's order; the game's flag column left empty (IDS_NOWT, as the
//   game's photos' list), the names 30 further right (offsetx -28 -> kAchNameX) and each row's
//   icon, 64/3 units square (64 pixels on a 1440-line screen, the interface 480 units high), 6
//   units into the row's backing (kAchIconX), before them, in rows of about 22 (the game's 18)
//   filling the list's area (the frame's scroll bar's track: 12 of 21.93). The
//   engine's list has no column of pictures (LeaderboardColumnTypes: STRING, WIDE_STRING, NUMBER,
//   POS, TIME_AND_DATE, ARROW, sub_82884B08): the icons are buttons of their own in a group moved
//   with the list, as the game moves its pictures with a menu (CareerMode\ViewCoolWallPack:
//   GROUPSTART OFFSET, ChangePosition(group, width * -GetScrollDelta(menu)) each frame), clipped
//   to the rows shown (clipx, clipy and clipsizex, clipsizey: the right and bottom edges, as
//   GUIBank's SetClipToFrame sets them). The group follows the list's first row shown, as its
//   render takes it (sub_8288FB70: selection - num_rows / 2 within 0 and rows - num_rows;
//   GetScrollDelta is only
//   selection / (rows - 1), for the scroll bar), checked by LogAchievementsScroll.
//   Each icon in the photos' texture (-98, WriteAchievementAtlas, once at Init).
// - The count unlocked (no gamerscore) in the frame's title bar, right-justified, as the game titles a frame on its right
//   (Intro\ProfileChoose*: SetupFrameTitle(right edge - frame_corner.tab_tr.size_x, y,
//   JUSTIFY_RIGHT, text)).
// - On the right: the photo (and its shadow) out of sight, PREVIEW's text empty and its band
//   (the frame's pb_panel) the whole right panel (y 48, h 1000, as TestTrackHome); the status and
//   the description
//   (wrapped, as the game's error text) centred on y 250 (the game's photo's centre, the whole
//   panel's middle) for a 3-line description.
// Its Init is the game's, with the title, the list and the help changed while it runs: no Y
// (another storage device), no device search, the last row seen selected. The game's FrameUpdate
// (the photos' load), MessageUpdate (full screen, screen saver, storage device) and End (their
// clean-up) are replaced: the texts of the selection when it changes, the icons with the scroll,
// B back to PGR ON DEMAND.
std::string AchievementsScreenLua(const uint8_t* base, size_t count) {
  const std::string n = std::to_string(count);
  auto id = [](uint32_t offset) { return std::to_string(kAchBase + offset); };
  auto num = [](double v) {
    char text[32];
    std::snprintf(text, sizeof(text), "%.9g", v);
    return std::string(text);
  };
  // Each row's icon: its cell's u, v, and its button's colour (A R G B, as the game's colours:
  // GUIBank's pb_panel "128 0 0 0"). The menus' quads multiply the texel by that colour and
  // blend by the alpha (RB_BLENDCONTROL 07010706): an icon not unlocked yet gets
  // pgr4_menu_achievements_locked_opacity as its alpha (Tazz, 04/12/2026: « garde le gris mais
  // ajoute une opacité à 0.60 dessus »). The order is the opening's (AchNewGeneration first).
  const double opacity = std::clamp(REXCVAR_GET(pgr4_menu_achievements_locked_opacity), 0.0, 1.0);
  const int locked_alpha = int(opacity * 255.0 + 0.5);
  std::vector<uint32_t> order;
  {
    std::lock_guard<std::mutex> lock(g_text_mutex);
    order = g_ach_order;
  }
  const std::vector<AchEntry>& list = AchCatalog();
  const rex::system::AchievementManager* unlocks = AchUnlocks();
  // The cells laid out in the photos' texture's own size (its fetch constant), which follows the
  // render height, kept for the writer (WriteAchievementAtlas): the menu itself stays in the
  // central 16:9 in every format, only the texture changes. Off, or the texture not made yet:
  // 1280x720, the game's.
  uint32_t tex_w = 0, tex_h = 0;
  const uint32_t word2 = PhotoTextureSize(base, tex_w, tex_h);
  const bool own_size = REXCVAR_GET(pgr4_menu_achievements_texture_size);
  if (!own_size || !word2) {
    tex_w = kPhotoWidth;
    tex_h = kPhotoHeight;
  }
  g_ach_texture_w.store(tex_w, std::memory_order_relaxed);
  g_ach_texture_h.store(tex_h, std::memory_order_relaxed);
  const uint32_t per_row = std::max<uint32_t>(tex_w / kAchCell, 1);
  REXLOG_INFO("PGR4 menu: achievements' icons laid out in {}x{} ({} cells a row, {} rows of {}; "
              "the photos' texture's fetch word 2 {:08X}, pgr4_menu_achievements_texture_size {})",
              tex_w, tex_h, per_row, (count + per_row - 1) / per_row, tex_h / kAchCell, word2,
              own_size);
  uint32_t dimmed = 0;
  std::string uv = "{";
  for (size_t r = 0; r < count; ++r) {
    const bool locked = r < order.size() && order[r] < list.size() &&
                        !(unlocks && unlocks->IsUnlocked(list[order[r]].id));
    dimmed += locked;
    uv += "{" + num(double((r % per_row) * kAchCell + 1) / tex_w) + "," +
          num(double((r / per_row) * kAchCell + 1) / tex_h) + ",\"" +
          std::to_string(locked ? locked_alpha : 255) + " 255 255 255\"},";
  }
  uv += "}";
  REXLOG_INFO("PGR4 menu: achievements' screen: {} of {} icons not unlocked at opacity {} (alpha "
              "{}, pgr4_menu_achievements_locked_opacity), the order of {} rows",
              dimmed, count, opacity, locked_alpha, order.size());
  return R"lua(
GUI.photo.x = -1000
GUI.preview.text = UIText.IDS_NOWT
GUI.left_menu.name_column.offsetx = )lua" +
         num(kAchNameX) + R"lua(
GUI.pgr4_status = {
  panel = 1, ID = -1, layer = UIEnums.Layer.LAYER_3, type = UIEnums.ButtonTypes.TEXT,
  x = 530.6, y = 205, width = 300, height = 24, colour = "255 255 255 255",
  font = UIFont.Arial_12, text = UIText.IDS_NOWT, justify = UIEnums.Justify.JUSTIFY_CENTRE,
  style = UIGlobals.font_style.blob_white_and_black,
}
GUI.pgr4_desc = {
  panel = 1, ID = -1, do_wrapping = true, layer = UIEnums.Layer.LAYER_3,
  type = UIEnums.ButtonTypes.TEXT, x = 530.6, y = 233, width = 300, height = 24,
  colour = "255 255 255 255", font = UIFont.Arial_12, text = UIText.IDS_NOWT,
  justify = UIEnums.Justify.JUSTIFY_CENTRE, style = UIGlobals.font_style.blob_white_and_black,
}
local pgr4_ach_uv = )lua" +
         uv + R"lua(
pgr4_ach_rows = 1
pgr4_ach_area = 0
pgr4_ach_shown = -1
pgr4_ach_first = -1
local function pgr4_ach_fill()
  UIButtons.ClearItems(GUI.left_menu_ID)
  UIButtons.RefreshItems(GUI.left_menu_ID)
  stringNo = 0
  for i = 0, )lua" +
         n + R"lua( - 1 do
    UIButtons.AddItem(GUI.left_menu_ID, i, UIText.IDS_NOWT, false, 0)
    UIButtons.AddItem(GUI.left_menu_ID, i, )lua" +
         id(kAchName) + R"lua( + i, false, 1)
    stringNo = stringNo + 1
  end
  local h = GUI.frame.height - 64 - 44
  SetupFrameScrollBar(GUI.frame, false, (h / ()lua" +
         n + R"lua( * GUI.left_menu.width)) * h)
  scroll_update = true
end
local function pgr4_ach_icons()
  local x = GUI.left_menu.x + )lua" +
         num(kAchIconX) + R"lua(
  local y = GUI.left_menu.y
  local h = GUI.left_menu.height
  GUI.pgr4_icons_ID = UIButtons.AddButton({
    type = UIEnums.ButtonTypes.GROUPSTART, group_type = UIEnums.GroupType.OFFSET, x = 0, y = 0,
  })
  for i = 0, )lua" +
         n + R"lua( - 1 do
    UIButtons.AddButton({
      panel = 1, ID = -1, layer = UIEnums.Layer.LAYER_3, type = UIEnums.ButtonTypes.GRAPHIC,
      x = x, y = y + i * h + (h - )lua" +
         num(kAchIconUnits) + R"lua() / 2, width = )lua" +
         num(kAchIconUnits) + R"lua(, height = )lua" +
         num(kAchIconUnits) + R"lua(,
      justify = UIEnums.Justify.TOP_LEFT, colour = pgr4_ach_uv[i + 1][3],
      clipx = x - 2, clipy = y, clipsizex = x + )lua" +
         num(kAchIconUnits + 2) + R"lua(, clipsizey = y + pgr4_ach_rows * h,
      textures = {{name = -98, u = pgr4_ach_uv[i + 1][1], v = pgr4_ach_uv[i + 1][2],
                   usize = )lua" +
         num(double(kAchIcon) / tex_w) + R"lua(, vsize = )lua" +
         num(double(kAchIcon) / tex_h) + R"lua(}},
    })
  end
  SetupGroupEnd()
end
local pgr4_ach_init = Init
function Init()
  local title, info, fill = SetupFrameTitle, SetupInfoText, FillPhotoMenu
  local device, last = UIGlobals.ShowDeviceSelector, UIGlobals.LastViewedPhoto
  SetupFrameTitle = function(frame, text, ...) return title(frame, )lua" +
         Id(kAchEntry) + R"lua(, ...) end
  SetupInfoText = function(text, ...)
    if text == UIText.IDS_CHOOSE_NEW_LOCATION then return end
    return info(text, ...)
  end
  FillPhotoMenu = pgr4_ach_fill
  UIGlobals.ShowDeviceSelector = false
  UIGlobals.LastViewedPhoto = UIGlobals.pgr4_ach_last or 0
  -- The frame's red panel (pb_panel, the game's at y 80 and 90 high behind its PREVIEW text)
  -- from the right panel's top to its bottom, as TestTrackHome makes its own (y 48, h 1000). The
  -- list's rows fill its area, the frame's scroll bar's track beside it (GUIBank's
  -- SetupFrameScrollBar: from frame.y + 54, where the list starts too, frame.height - 80 long):
  -- as many rows of about 22 as it holds (12, of 21.93), each of the area over their count.
  local add = UIButtons.AddButton
  UIButtons.AddButton = function(button, ...)
    if button == GUI.frame and button.pb_panel ~= nil then
      button.pb_panel.y = 48
      button.pb_panel.h = 1000
    elseif button == GUI.left_menu then
      pgr4_ach_area = GUI.frame.height - 80
      pgr4_ach_rows = math.floor(pgr4_ach_area / )lua" +
         std::to_string(kAchRowHeight) + R"lua( + 0.5)
      if pgr4_ach_rows < 1 then pgr4_ach_rows = 1 end
      local h = pgr4_ach_area / pgr4_ach_rows
      button.width, button.height, button.backing_height = h, h, h
      button.num_rows = pgr4_ach_rows
    end
    return add(button, ...)
  end
  pgr4_ach_init()
  UIButtons.AddButton = add
  SetupFrameTitle, SetupInfoText, FillPhotoMenu = title, info, fill
  UIGlobals.ShowDeviceSelector, UIGlobals.LastViewedPhoto = device, last
  SetupFrameTitle((GUI.frame.x + GUI.frame.width) - UIGlobals.frame_corner.tab_tr.size_x,
    GUI.frame.y, UIEnums.Justify.JUSTIFY_RIGHT, )lua" +
         id(kAchSummary) + R"lua(, GUI.frame.background_layer, 28, GUI.frame.panel)
  GUI.pgr4_status.ID = UIButtons.AddButton(GUI.pgr4_status)
  GUI.pgr4_desc.ID = UIButtons.AddButton(GUI.pgr4_desc)
  PhotoMode.EnumeratePhotos(0, )lua" +
         std::to_string(int(kAchAtlasKind)) + R"lua()
  pgr4_ach_icons()
end
function FrameUpdate(t)
  local selected = UIButtons.GetSelection(GUI.left_menu_ID)
  local scroll = UIButtons.GetScrollDelta(GUI.left_menu_ID)
  if scroll ~= nil then
    if scroll_update == true then MoveScrollBarV(scroll) end
  end
  if selected ~= nil and selected >= 0 then
    -- The list's first row shown, as its render takes it (sub_8288FB70): the selection less half
    -- the rows, within 0 and the rows not shown.
    local hidden = )lua" +
         n + R"lua( - pgr4_ach_rows
    if hidden < 0 then hidden = 0 end
    local first = selected - math.floor(pgr4_ach_rows / 2)
    if first > hidden then first = hidden end
    if first < 0 then first = 0 end
    if first ~= pgr4_ach_first then
      UIButtons.ChangePosition(GUI.pgr4_icons_ID, 0, -first * GUI.left_menu.height, 0)
      PhotoMode.EnumeratePhotos(selected, )lua" +
         std::to_string(int(kAchScrollKind)) + R"lua(, first, pgr4_ach_rows, pgr4_ach_area,
        GUI.left_menu.height)
      pgr4_ach_first = first
    end
  end
  if selected ~= nil and selected >= 0 and selected ~= pgr4_ach_shown then
    pgr4_ach_shown = selected
    UIGlobals.pgr4_ach_last = selected
    UIButtons.ChangeButtonText(GUI.pgr4_status.ID, )lua" +
         id(kAchStatus) + R"lua( + selected)
    UIButtons.ChangeButtonText(GUI.pgr4_desc.ID, )lua" +
         id(kAchDesc) + R"lua( + selected)
  end
end
function MessageUpdate(message, a, b, c, d)
  if GUI.finished == true then return end
  if message == "BUTTON_BACK" then
    GUI.finished = true
    EndFadePanel(false)
    PlayMenuBack()
    GothamSystem.EnableLoadingScreenCapture(true)
    UIScreen.SetNextScreen("ContentServer\\MainMenu.lua")
  end
end
function End()
  PhotoMode.EnumeratePhotos(0, )lua" +
         std::to_string(int(kAchEndKind)) + R"lua()
end
)lua";
}

}  // namespace

// sub_82883CC0(ui, name): finds the UIScript file `name` (its index at ui+27540).
REX_HOOK_RAW(sub_82883CC0) {
  const std::string name(reinterpret_cast<const char*>(base + ctx.r4.u32));
  if (g_names_logged < 40) {
    ++g_names_logged;
    REXLOG_INFO("PGR4 menu: script {}", name);
  } else if (Pgr4P2Probe()) {
    // Development: player 2's probe has every script (the names above stop after 40).
    REXLOG_INFO("PGR4 p2 probe: script {}", name);
  }
  g_script.clear();
  g_script_pos = 0;
  if (Pgr4PcTestScript(base, name, &g_script)) return;  // local change (29/12/2026): the PC's test
  if (Pgr4WheelSetupScript(base, name, &g_script)) return;  // local change (30/12/2026): the wheel's setting
  // Local change (27/12/2026): the online mode, before the screen's Init.
  const bool online_there = Pgr4OnlineScreen(ctx, base, name);
  Pgr4WheelTrackScreen(name);  // local change (01/01/2027): the wheel's test track from the options, left
  if (const std::string dir = REXCVAR_GET(pgr4_script_dump_dir); !dir.empty()) {
    std::string file = name;
    for (char& c : file)
      if (c == '\\' || c == '/') c = '_';
    std::error_code ec;
    std::filesystem::remove(std::filesystem::path(dir) / file, ec);  // read again from the start
  }
  const std::string previous = std::exchange(g_last_screen, name);
  // Local change (27/12/2026): the friends' window and the pages it opens from (pgr4_online_friends.h).
  Pgr4FriendsScreen(name);
  if (EndsWithNoCase(name, kFriendsScript)) {
    g_script = Pgr4FriendsWindowLua();
    return;
  }
  if (EndsWithNoCase(name, "Shared\\ProcessGameInvite.lua") && !online_there) {
    g_script = kOnlineGone;
    return;
  }
  if (Pgr4Online() && Pgr4FriendsOn()) {
    const bool party = EndsWithNoCase(name, "Party\\PartyLobby.lua");
    if (party || EndsWithNoCase(name, "PlayTime\\Lobby.lua")) {
      if (std::string script = WrapGameScript(ctx, base, name,
                                              party ? Pgr4FriendsPartyLua() : Pgr4FriendsLobbyLua());
          !script.empty()) {
        g_script = std::move(script);
        return;
      }
    }
  }
  // Our options pages' own screens (Intro\PG_, PA_, PK_, PR_, PX_, PN_, PD_: the values carried in
  // the name, below) show over the screen that opened them, the pause menu or the main menu: they
  // leave the race screen as it was (pgr4_menu_pages_keep_screen; 21/11/2026, a setting changed
  // from the pause classed the race as left, GTAO and the volumetric fog off until the next pause).
  const bool our_page = [&] {
    for (const char* p : {"Intro\\PG_", "Intro\\PA_", "Intro\\PK_", "Intro\\PR_", "Intro\\PX_",
                          "Intro\\PN_", "Intro\\PD_"})
      if (name.find(p) != std::string::npos && EndsWith(name, ".lua")) return true;
    return false;
  }();
  const bool race_before = g_gtao_screen;
  // A race's screens are Screens\Ingame\... (3-2-1-Go, HUD, pause and its pages). Only screens
  // in a folder of Screens\ count: helpers (Screens\GUIBank.lua), popups and shared pieces show
  // over either.
  if (!(our_page && REXCVAR_GET(pgr4_menu_pages_keep_screen))) {
    std::string lower(name);
    for (char& c : lower) c = char(std::tolower(static_cast<unsigned char>(c)));
    constexpr std::string_view kScreens = "screens\\";
    if (lower.rfind(kScreens, 0) == 0) {
      const std::string_view rest = std::string_view(lower).substr(kScreens.size());
      if (rest.find('\\') != std::string_view::npos && rest.rfind("shared\\", 0) != 0) {
        g_in_game_screen = rest.rfind("ingame\\", 0) == 0;
        // The countdown, the rolling start and the race: the only ones that ask for the race's keys
        // (BUTTON_NEXT_CAMERA, BUTTON_CAR_NAMES: HUD.lua alone) or lead to it.
        g_driving_screen = rest == "ingame\\hud.lua" || rest == "ingame\\321go.lua" || rest == "ingame\\rollingstart.lua";
        // The race's HUD; and the wait for the others before it, which shows its lights.
        Pgr4HudScreen(g_driving_screen || rest == "ingame\\waitingforothers.lua");
        Pgr4SplitLayoutDue(rest.starts_with("loading\\"));
        g_title_screen = rest == "intro\\startscreen.lua";
        constexpr std::string_view kSceneScreens[] = {
            "replay\\watchreplay.lua", "photomode\\photomode.lua", "photomode\\photoeffects.lua",
            "photomode\\savephoto.lua", "photomode\\uploadphoto.lua"};
        g_gtao_screen = g_in_game_screen || std::find(std::begin(kSceneScreens),
                                                      std::end(kSceneScreens),
                                                      rest) != std::end(kSceneScreens);
        g_pgr4_race_screen = g_gtao_screen;
        g_pgr4_race_loaded = false;  // the screen says it from now on
      }
    }
  }
  // Every change of the race screen logged (the script names above stop after 40), and our pages
  // seen keeping it.
  if (race_before != g_gtao_screen || our_page)
    REXLOG_INFO("PGR4 menu: race screen {} -> {} at {}{}", race_before ? "on" : "off",
                g_gtao_screen ? "on" : "off", name,
                our_page ? (REXCVAR_GET(pgr4_menu_pages_keep_screen) ? " (our options page: kept)"
                                                                     : " (our options page: classed, switch off)")
                         : "");
  g_pause_sizing = EndsWith(name, "Ingame\\PauseMenu.lua");
  if (EndsWith(name, "Ingame\\IngameOptions.lua") && g_pause_target != kPauseNone) {
    const Page page = g_pause_target == kPauseDisplay ? kDisplayPage : kGraphicsPage;
    g_pause_target = kPauseNone;
    g_from_pause = true;
    REXLOG_INFO("PGR4 menu: {} from the pause menu", page == kDisplayPage ? "DISPLAY" : "GRAPHICS");
    g_script = PageScript(page, CurrentValues());
    return;
  }
  if (EndsWith(name, "Intro\\MainMenu.lua")) g_from_pause = false;
  // The title screen: B asks to quit (StartScreenQuit). Its confirmation, once given.
  if (EndsWithNoCase(name, "Intro\\StartScreen.lua")) {
    if (std::string script = StartScreenQuit(ctx, base, name); !script.empty()) {
      g_script = std::move(script);
      return;
    }
  }
  // Local change (01/01/2027, Tazz: « quand le jeu est lancé avec un volant connecté, il faut que le menu options / manette
  // s'appelle steering wheel, et que quand on valide il charge notre circuit d'essai »): src/pgr4_wheel_setup.cpp.
  if (EndsWithNoCase(name, "Options\\MainMenu.lua") && Pgr4WheelLine(base)) {
    if (std::string script = WrapGameScript(ctx, base, name, Pgr4WheelLineLua()); !script.empty()) {
      g_script = std::move(script);
      return;
    }
  }
  if (EndsWithNoCase(name, "Options\\Controllers.lua") && Pgr4WheelTrackScript(base, &g_script)) return;
  if (const bool click = Pgr4PadTauntShown(base);
      EndsWithNoCase(name, "Options\\Controllers.lua") && (rex::input::PlayStationLayout() || click)) {
    if (std::string script = ControllersScreen(ctx, base, name, rex::input::PlayStationLayout(), click);
        !script.empty()) {
      REXLOG_INFO("PGR4 menu: the controls' screen{}{}", rex::input::PlayStationLayout() ? ", a PlayStation controller's" : "",
                  click ? ", the stunt on the left stick's click" : "");
      g_script = std::move(script);
      return;
    }
  }
  if (EndsWithNoCase(name, "CareerMode\\Garage.lua") && REXCVAR_GET(pgr4_unlock_all)) {
    if (std::string script = GarageAllUnlocked(ctx, base, name); !script.empty()) {
      REXLOG_INFO("PGR4 menu: every garage selectable");
      g_script = std::move(script);
      return;
    }
  }
  // Local change (20/12/2026): the livery editor left for the vehicle it was opened on.
  if (REXCVAR_GET(pgr4_menu_paint_return) &&
      (EndsWithNoCase(name, "CareerMode\\CarSelect.lua") ||
       EndsWithNoCase(name, "PGRArcade\\ChooseVehicle.lua") ||
       EndsWithNoCase(name, "WorldChallenge\\ChooseWorldChallengeVehicle.lua") ||
       EndsWithNoCase(name, "PlayTime\\TimeAttack\\TimeAttackChooseCategory.lua"))) {
    if (std::string script = WrapGameScript(
            ctx, base, name,
            PaintReturnLua(EndsWithNoCase(name, "TimeAttackChooseCategory.lua"))); !script.empty()) {
      REXLOG_INFO("PGR4 menu: {}: the livery editor comes back to its vehicle", name);
      g_script = std::move(script);
      return;
    }
  }
  CustomRaceScreen(ctx, base, name);
  // Local change (20/12/2026): the custom race's hidden modes and weathers.
  if (EndsWithNoCase(name, "PlayTime\\ChooseRaceMode.lua") &&
      REXCVAR_GET(pgr4_menu_hidden_modes)) {
    if (std::string script = WrapGameScript(ctx, base, name, HiddenModesLua()); !script.empty()) {
      REXLOG_INFO("PGR4 menu: {}: the game's other modes added to the custom race", name);
      g_script = std::move(script);
      return;
    }
  }
  // Always: with the modes turned off in the CHEATS menu, the laps are the player's again.
  if (EndsWithNoCase(name, "PlayTime\\ChooseOptions.lua")) SyncObjectiveLevel(ctx, base);
  if (EndsWithNoCase(name, "PlayTime\\ChooseOptions.lua") &&
      (REXCVAR_GET(pgr4_menu_hidden_modes) || REXCVAR_GET(pgr4_menu_hidden_weathers))) {
    const bool objective = ObjectiveModeChosen(base);
    if (std::string script = WrapGameScript(
            ctx, base, name,
            HiddenOptionsLua(REXCVAR_GET(pgr4_menu_hidden_modes),
                             REXCVAR_GET(pgr4_menu_hidden_weathers), objective,
                             objective && ObjectiveOwnCars(base),
                             objective ? ObjectiveLevelsLua(base) : "{}"));
        !script.empty()) {
      REXLOG_INFO("PGR4 menu: {}: routes by mode {}, hidden weathers {}, objective {}", name,
                  REXCVAR_GET(pgr4_menu_hidden_modes) ? "on" : "off",
                  REXCVAR_GET(pgr4_menu_hidden_weathers) ? "on" : "off", objective ? "on" : "off");
      g_script = std::move(script);
      return;
    }
  }
  // Local change (20/12/2026): the hidden modes' objectives.
  if (EndsWithNoCase(name, "PlayTime\\SinglePlayerLobby.lua")) {
    SyncObjectiveLevel(ctx, base);
    if (ObjectiveModeChosen(base)) {
      const auto [vehicle_class, vehicle_type] = ObjectiveVehicles(base);
      if (std::string script =
              WrapGameScript(ctx, base, name, ObjectiveLobbyLua(vehicle_class, vehicle_type));
          !script.empty()) {
        REXLOG_INFO("PGR4 menu: {}: the game's event, vehicle class {} type {}", name,
                    vehicle_class, vehicle_type);
        g_script = std::move(script);
        return;
      }
    }
  }
  if (ObjectiveRaceRunning(base)) {
    const bool finished = EndsWithNoCase(name, "Ingame\\PlayerFinished.lua"),
               timed_out = EndsWithNoCase(name, "Ingame\\PlayerTimedOut.lua");
    const bool reached = ObjectiveReached(base);
    std::string lua;
    if (EndsWithNoCase(name, "Ingame\\321Go.lua") ||
        EndsWithNoCase(name, "Ingame\\RollingStart.lua"))
      lua = ObjectivePreRaceLua();
    else if (finished || timed_out)
      lua = ObjectiveResultLua(finished ? kObjectiveFinished : kObjectiveTimedOut, !reached);
    if (!lua.empty()) {
      if (std::string script = WrapGameScript(ctx, base, name, lua); !script.empty()) {
        REXLOG_INFO("PGR4 menu: {}: with the race's objective{}", name,
                    !finished && !timed_out ? "" : reached ? ", reached" : ", missed");
        g_script = std::move(script);
        return;
      }
    }
  }
  // Local change (04/12/2026, issue 43): the game's VIBRATION row (VibrationModesLua) and, under
  // it, DUALSENSE EFFECTS (AdaptiveGeneralLua).
  if (EndsWithNoCase(name, "Options\\General.lua")) {
    if (std::string script =
            WrapGameScript(ctx, base, name, VibrationModesLua() + AdaptiveGeneralLua());
        !script.empty()) {
      REXLOG_INFO("PGR4 menu: {}: its VIBRATION row OFF, ORIGINAL and ENHANCED, DUALSENSE "
                  "EFFECTS under it {}",
                  name, AdaptiveRowState());
      g_script = std::move(script);
      return;
    }
  }
  // Local change (04/12/2026): the race pause's OPTIONS with VIBRATION and DUALSENSE EFFECTS
  // (PauseOptionsLua); our DISPLAY and GRAPHICS pages served above.
  if (EndsWithNoCase(name, "Ingame\\IngameOptions.lua")) {
    if (std::string script = WrapGameScript(ctx, base, name, PauseOptionsLua()); !script.empty()) {
      REXLOG_INFO("PGR4 menu: {}: VIBRATION and DUALSENSE EFFECTS {} added under its rows", name,
                  AdaptiveRowState());
      g_script = std::move(script);
      return;
    }
  }
  if (EndsWithNoCase(name, "CareerMode\\CareerHome.lua") && REXCVAR_GET(pgr4_unlock_all)) {
    if (std::string script = CareerHomeTestTrack(ctx, base, name); !script.empty()) {
      REXLOG_INFO("PGR4 menu: the test track in the career's home");
      g_script = std::move(script);
      return;
    }
  }
  // Local change (02/12/2026): the replays' city badge (ReplaysCityBadgeLua) and, in both local
  // lists, Y to delete (DeleteContentLua), each on its own switch.
  if (EndsWithNoCase(name, "Replay\\UIShowYourReplays.lua") &&
      (REXCVAR_GET(pgr4_replays_city_badge) || REXCVAR_GET(pgr4_menu_delete_content))) {
    std::string after;
    if (REXCVAR_GET(pgr4_replays_city_badge)) after += ReplaysCityBadgeLua();
    if (REXCVAR_GET(pgr4_menu_delete_content)) after += DeleteContentLua(false);
    if (std::string script = WrapGameScript(ctx, base, name, after); !script.empty()) {
      REXLOG_INFO("PGR4 menu: the replays' list{}{}",
                  REXCVAR_GET(pgr4_replays_city_badge)
                      ? ", its city badge, route and cars once each replay is read"
                      : "",
                  REXCVAR_GET(pgr4_menu_delete_content) ? ", Y to delete the selected replay" : "");
      g_script = std::move(script);
      return;
    }
  }
  // Local change (03/12/2026): the achievements' entry of PGR ON DEMAND (AchievementsEntryLua) and
  // its screen, the game's photos' list read in its place (AchievementsScreenLua).
  if (EndsWithNoCase(name, "ContentServer\\MainMenu.lua") && REXCVAR_GET(pgr4_menu_achievements) &&
      !AchCatalog().empty()) {
    if (std::string script = WrapGameScript(ctx, base, name, AchievementsEntryLua());
        !script.empty()) {
      REXLOG_INFO("PGR4 menu: PGR ON DEMAND, its ACHIEVEMENTS entry");
      g_script = std::move(script);
      return;
    }
  }
  if (constexpr std::string_view kAchScreen = "ContentServer\\PGR4_Achievements.lua";
      EndsWithNoCase(name, kAchScreen)) {
    const size_t count = AchCatalog().size();
    const std::string photos =
        name.substr(0, name.size() - kAchScreen.size()) + "PhotoMode\\UIShowYourPhotos.lua";
    static uint32_t photos_name = 0;
    if (!photos_name) photos_name = rex::system::kernel_memory()->SystemHeapAlloc(256);
    std::string script;
    if (count && photos_name && photos.size() < 256) {
      std::memcpy(base + photos_name, photos.c_str(), photos.size() + 1);
      ctx.r4.u64 = photos_name;  // the game's find and read of its photos' list
      AchNewGeneration();  // the unlocks since the last time, before the script reads them
      script = WrapGameScript(ctx, base, photos, AchievementsScreenLua(base, count));
    }
    if (script.empty()) {
      REXLOG_WARN("PGR4 menu: achievements' screen not made ({} achievements, {} not read): back "
                  "to PGR ON DEMAND",
                  count, photos);
      g_script = R"lua(
function Init() UIScreen.SetNextScreen("ContentServer\\MainMenu.lua") end
function StartLoop(a) return true end
function MessageUpdate(m, a, b, c, d) end
function FrameUpdate(t) end
function Render() end
function End() end
function EndLoop(a) return true end
)lua";
      return;
    }
    LogAchievementsScreen(g_lang);
    g_script = std::move(script);
    return;
  }
  if (EndsWithNoCase(name, "PhotoMode\\UIShowYourPhotos.lua") &&
      REXCVAR_GET(pgr4_menu_delete_content)) {
    if (std::string script = WrapGameScript(ctx, base, name, DeleteContentLua(true));
        !script.empty()) {
      REXLOG_INFO("PGR4 menu: the photos' list, Y to delete the selected photo");
      g_script = std::move(script);
      return;
    }
  }
  if (EndsWithNoCase(name, "Intro\\XboxLiveMenu.lua") && Pgr4OnlineOffered()) {
    if (!online_there) {
      g_script = kOnlineGone;
      return;
    }
    if (std::string script = WrapGameScript(ctx, base, name, OnlinePageLua() + Pgr4FriendsPageLua());
        !script.empty()) {
      g_script = std::move(script);
      return;
    }
  }
  Pgr4KeepWheelGears();  // local change (30/12/2026): what is left to write of the test track's gears
  if (EndsWithNoCase(name, "Intro\\MainMenu.lua")) {
    Pgr4GiveWheelGears(base);
    if (const std::string line = Pgr4FriendsMainMenuLua(); !line.empty()) {
      if (std::string script = WrapGameScript(ctx, base, name, line); !script.empty()) {
        g_script = std::move(script);
        return;
      }
    }
  }
  if (EndsWithNoCase(name, "Party\\PartyMenu.lua") && Pgr4Online() && !Pgr4OnlineRanked()) {
    if (std::string script = WrapGameScript(ctx, base, name, OnlineLaterLua(0, "IDS_LSP_UNAVAILABLE"));
        !script.empty()) {
      g_script = std::move(script);
      return;
    }
  }
  // Local change (28/12/2026): the ghosts' manager looks at PGR on Demand's right only where that service is
  // there (LSP.LSPServiceUnavailable), and leaves its two lines lit without it: both stay grey, as they are
  // without the leaderboards.
  if (EndsWithNoCase(name, "GhostManager\\MainMenu.lua") && Pgr4OnlineBoards() && Pgr4GhostsServed()) {
    if (std::string script = WrapGameScript(ctx, base, name, R"lua(
local pgr4_init = Init
function Init()
  pgr4_init()
  UIButtons.SetMenuItemActive(GUI.ghost_menu.ID, 1, false)
  UIButtons.SetMenuItemActive(GUI.ghost_menu.ID, 3, false)
end
)lua");
        !script.empty()) {
      g_script = std::move(script);
      return;
    }
  }
  // Local change (27/12/2026): the search's list asks NetParty.CheckSessionContentInUse about the session
  // chosen the time before, and only then notes the one chosen now.
  if (EndsWithNoCase(name, "PlayTime\\XBLChooseSession.lua") && Pgr4OnlineCheckChosen()) {
    if (std::string script = WrapGameScript(ctx, base, name, R"lua(
local pgr4_update = MessageUpdate
function MessageUpdate(msg, ...)
  if msg == "BUTTON_NEXT" then
    UIGlobals.NetSessionIndexToJoin = UIButtons.GetSelection(GUI.host_select.ID)
  end
  return pgr4_update(msg, ...)
end
)lua");
        !script.empty()) {
      g_script = std::move(script);
      return;
    }
  }
  if (EndsWithNoCase(name, "Intro\\MultiPlayerMenu.lua")) {
    if (std::string script = MultiPlayerMenuWhiteHelp(ctx, base, name); !script.empty()) {
      g_script = std::move(script);
      return;
    }
  }
  if (EndsWithNoCase(name, "Screens\\GUIBank.lua")) {
    if (std::string script = GuiBankLostHost(ctx, base, name); !script.empty()) {
      g_script = std::move(script) + HudSideBySideLua() +  // local change (25/11/2026)
                 Pgr4HudFrameLua() +                        // local change (30/12/2026): after the halves'
                 "\ndo\n" + Pgr4LoadingLua() + "end\n" +     // local change (01/01/2027)
                 Pgr4FriendsNoticeLua() +                   // local change (27/12/2026)
                 Pgr4WheelSetupLua();                       // local change (30/12/2026)
      return;
    }
  }
  // Local change (25/11/2026): the side by side HUD's kudos stars (HudHelperSideBySide).
  if (EndsWithNoCase(name, "Screens\\HudHelper.lua")) {
    if (std::string script = HudHelperSideBySide(ctx, base, name); !script.empty()) {
      g_script = std::move(script);
      return;
    }
  }
  // Local change (30/12/2026): the start's screens, at the edges of a frame that is not 16:9 (pgr4_hud_frame.h).
  if (Pgr4HudIsWhole() &&
      (EndsWithNoCase(name, "Ingame\\321Go.lua") || EndsWithNoCase(name, "Ingame\\RollingStart.lua"))) {
    if (std::string script = WrapGameScript(ctx, base, name, Pgr4HudEdgesAfter(true), Pgr4HudEdgesBefore());
        !script.empty()) {
      g_script = std::move(script);
      return;
    }
  }
  if (EndsWith(name, "Intro\\PGR4_SignOut2.lua")) {
    Pgr4SignOutSecondPlayer();
    // pgr4_signout_title_from_update (read at each sign-out): the title screen from GUIBank's
    // GlobalUpdate (GuiBankLostHost's pgr4_signout_to_title), as the game does on a profile
    // change; off, from this Init as before (lost: sub_82882AC8 sets state 1 after Init, the
    // screen left empty).
    if (REXCVAR_GET(pgr4_signout_title_from_update)) {
      g_script = R"lua(
function Init() pgr4_signout_go_title = true end
function StartLoop(a) return true end
function MessageUpdate(m, a, b, c, d) end
function FrameUpdate(t) end
function Render() end
function End() end
function EndLoop(a) return true end
)lua";
      return;
    }
    g_script = R"lua(
function Init()
  CleanUpGoingBackToStartScreen()
  if UIGlobals.IsInGame == true then
    UIScreen.StoreScreen(UIEnums.ScreenStorage.FE_QUIT, "Intro\\StartScreen.lua")
    UIScreen.StoreScreen(UIEnums.ScreenStorage.FE_RETURN, "Intro\\StartScreen.lua")
    UIGlobals.QuitRaceSelected = false
    GothamSystem.QuitDebugEvent()
    UIScreen.SetNextScreen("Loading\\UILoad.lua")
  else
    UIScreen.SetNextScreen("Intro\\StartScreen.lua")
  end
end
function StartLoop(a) return true end
function MessageUpdate(m, a, b, c, d) end
function FrameUpdate(t) end
function Render() end
function End() end
function EndLoop(a) return true end
)lua";
    return;
  }
  if (EndsWith(name, "Intro\\PGR4_Quit.lua")) {
    REXLOG_INFO("PGR4 menu: quit confirmed on the title screen");
    CloseGameWindow();
    g_script = kQuitScreen;
    return;
  }
  // PC GRAPHICS: the main menu's value 6 (the debug builds' Intro\TestArea.lua), or
  // Options\Graphics.lua.
  if (EndsWith(name, "Intro\\TestArea.lua") || EndsWith(name, "Options\\Graphics.lua")) {
    g_from_pause = false;
    if (EndsWith(name, "Intro\\TestArea.lua")) g_main_menu_return = 6.0;
    g_script = PageScript(kGraphicsPage, CurrentValues());
    return;
  }
  // PC DISPLAY: the main menu's value 99 (Xbox LIVE's session error screen, which needs a LIVE
  // session to come up otherwise).
  if (EndsWith(name, "Shared\\XboxLiveSessionError.lua") &&
      EndsWith(previous, "Intro\\MainMenu.lua")) {
    g_from_pause = false;
    g_main_menu_return = 99.0;
    g_script = PageScript(kDisplayPage, CurrentValues());
    return;
  }
  // GRAPHICS's IMAGE AND SMOOTHNESS (A on it): GRAPHICS applied, its upscaler too, and the
  // upscaler's page for it.
  if (const size_t at = name.find("Intro\\PG_"); at != std::string::npos && EndsWith(name, ".lua")) {
    const size_t first = at + std::strlen("Intro\\PG_");
    const Values v = DecodePage(name.substr(first, name.size() - 4 - first));
    ApplyPage(v, g_page_values);
    g_graphics_values = v;
    g_script = PageScript(kImagePage, v);
    return;
  }
  // The upscaler's page saved: applied, GRAPHICS again with it.
  if (const size_t at = name.find("Intro\\PA_"); at != std::string::npos && EndsWith(name, ".lua")) {
    const size_t first = at + std::strlen("Intro\\PA_");
    const Values v = DecodePage(name.substr(first, name.size() - 4 - first));
    ApplyPage(v, g_page_values);
    g_graphics_values = v;
    g_script = PageScript(kGraphicsPage, v);
    return;
  }
  // ... or left (B): GRAPHICS as it was.
  if (EndsWith(name, "Intro\\PK_.lua")) {
    g_script = PageScript(kGraphicsPage, g_graphics_values);
    return;
  }
  // The page made again for the upscaler chosen on it (nothing applied).
  if (const size_t at = name.find("Intro\\PR_"); at != std::string::npos && EndsWith(name, ".lua")) {
    const size_t first = at + std::strlen("Intro\\PR_");
    g_script = PageScript(kGraphicsPage, DecodePage(name.substr(first, name.size() - 4 - first)));
    return;
  }
  // The render scale, or the volumetric effects' shaders, confirmed: saved, and the game restarts.
  if (const size_t at = name.find("Intro\\PX_"); at != std::string::npos && EndsWith(name, ".lua")) {
    const size_t first = at + std::strlen("Intro\\PX_");
    g_close_game = CloseGameWindow;
    const Values v = DecodePage(name.substr(first, name.size() - 4 - first));
    // Local change (29/12/2026): the launcher's choice on too, in pgr4.toml only: the launcher
    // reads it there and prepares the shaders; this game goes on without them until it closes.
    if (v.volumetric && !REXCVAR_GET(pgr4_native_volumetric_effects)) {
      Pgr4SaveMenuSwitch("pgr4_native_volumetric_effects", true);
      Pgr4SaveMenuSwitch("pgr4_native_volumetric", true);
      REXLOG_INFO("PGR4 menu: volumetric effects turned on without their shaders: both settings on "
                  "in pgr4.toml, the game restarts for the launcher to prepare them");
    }
    ApplyPage(v, g_page_values, true);
    g_script = kQuitScreen;
    return;
  }
  // Saved: applied, and the real main menu under the name the page asked for.
  size_t at = name.find("Intro\\PN_");
  if (at == std::string::npos) at = name.find("Intro\\PD_");
  if (at != std::string::npos && EndsWith(name, ".lua")) {
    const size_t first = at + std::strlen("Intro\\PN_");
    ApplyPage(DecodePage(name.substr(first, name.size() - 4 - first)), g_page_values);
    static uint32_t main_menu = 0;
    const std::string real =
        name.substr(0, at) + (g_from_pause ? "Ingame\\PauseMenu.lua" : "Intro\\MainMenu.lua");
    g_last_screen = real;  // the main menu shown, for PC DISPLAY's value 99 from it
    // Back to the pause menu: its frame sized for our entry too, as when it loads by its name.
    g_pause_sizing = g_from_pause;
    if (!main_menu) main_menu = rex::system::kernel_memory()->SystemHeapAlloc(256);
    if (main_menu && real.size() < 256) {
      std::memcpy(base + main_menu, real.c_str(), real.size() + 1);
      ctx.r4.u64 = main_menu;
    }
  }
  __imp__sub_82883CC0(ctx, base);
}

// sub_82883D30(buffer, size): reads the found file on, returns the bytes read. Development:
// --pgr4_script_dump_dir copies the game's scripts as read (Lua 5.1 bytecode), one file each.
REXCVAR_DEFINE_STRING(pgr4_script_dump_dir, "", "PGR4",
                      "Development: the game's UI scripts written to this folder as it reads them");
REX_HOOK_RAW(sub_82883D30) {
  if (g_script.empty()) {
    const uint32_t buffer = ctx.r3.u32;
    __imp__sub_82883D30(ctx, base);
    if (const std::string dir = REXCVAR_GET(pgr4_script_dump_dir); !dir.empty() && ctx.r3.u32) {
      std::string file = g_last_screen;
      for (char& c : file)
        if (c == '\\' || c == '/') c = '_';
      std::error_code ec;
      std::filesystem::create_directories(dir, ec);
      std::ofstream(std::filesystem::path(dir) / file, std::ios::binary | std::ios::app)
          .write(reinterpret_cast<const char*>(base + buffer), ctx.r3.u32);
    }
    return;
  }
  const size_t n = std::min<size_t>(ctx.r4.u32, g_script.size() - g_script_pos);
  std::memcpy(base + ctx.r3.u32, g_script.data() + g_script_pos, n);
  g_script_pos += n;
  ctx.r3.u64 = n;
}

// Local change (20/12/2026): the weathers the game does not list that the custom race lists
// (sub_825C4B00 below), by city (CityID) and place in the city's weathers, with their internal
// name, checked before use. Of the weathers without the byte +0x78, those with a light of their
// own that the game's events play (its weather scripts, 0x82B58854); the others are the states
// between two weathers (blend, No Bloom, dry or wet track) or look as a listed one does.
namespace {
struct HiddenWeather {
  uint32_t city, index;
  const char* name;
};
constexpr HiddenWeather kHiddenWeathers[] = {
    {1001, 11, "Sun  up"},
    {1001, 12, "Sun Down"},
    {1002, 10, "Overcast No Sun"},
    {1003, 10, "Overcast Bright"},
    {2000, 9, "Light Rain Dry Bright"},
    {2000, 13, "Overcast Downpour"},
    {2001, 10, "Sunset No Sun"},
    {2001, 16, "Overcast Bright"},
    {2002, 14, "Early Evening"},
    {2003, 10, "Overcast Bright"},
    {2003, 15, "Light Rain No Sun Dry Track"},
    {2004, 4, "Overcast"},
    {2004, 5, "Sunset Snowing"}};
// Their names: the game's own (the card's text id), with 2, 3... when the city's list already has
// that name: text ids kWeatherBase + place in kHiddenWeathers.
constexpr uint32_t kWeatherBase = kTextBase + 0x2000;
struct HiddenWeatherText {
  uint32_t game = 0, number = 1;  // the game's text id, which one of that name in the list
  uint32_t guest = 0;             // the text made, in guest memory
};
HiddenWeatherText g_hidden_weather_text[std::size(kHiddenWeathers)];
constexpr uint32_t kHiddenWeatherChars = 80;  // ReadGuestText stops at 64

// Local change (27/12/2026): the online mode's text in place of the game's `asked`, or `asked`.
uint32_t OnlineTextFor(const uint8_t* base, uint32_t asked) {
  if (Pgr4OnlineOffered())
    for (const OnlineText& text : kOnlineTexts)
      if (text.game == asked) return kTextBase + text.ours;
  return asked;
}

// Local change (27/12/2026): the question before this player leaves their party (IDS_LEAVE_PARTY, asked by
// PartyLobby.lua alone), without the line under it, which said they would be sent out of it, as a leader
// can now do. The game's own text in each language, a line break, the question, a line break and that
// line, up to the second break. `game`: that text; itself when it has no second line.
constexpr uint32_t kIdsLeaveParty = 0x9F64F2BC;
constexpr uint32_t kLeavePartyChars = 128;  // 61 at most (German)
uint32_t g_leave_party_text = 0;            // in guest memory
// Local change (01/01/2027): the game's IDS_TAUNT with its own icon of the left stick's click, as the
// controls' screen has the sticks' (the icon after the text: sub_8259A4F8, LEFT_STICK).
constexpr uint32_t kIdsTaunt = 0xD6C8F821;
constexpr uint32_t kTauntChars = 128;  // 22 at most, its icon 9
uint32_t g_taunt_text = 0;             // in guest memory
uint32_t TauntText(uint8_t* base, uint32_t game) {
  std::u16string text = ReadGuestText(base, game, kTauntChars - 16);
  text += u" ~~{L3}~~";
  std::lock_guard<std::mutex> lock(g_text_mutex);
  if (!g_taunt_text) g_taunt_text = rex::system::kernel_memory()->SystemHeapAlloc(kTauntChars * 2);
  if (!g_taunt_text) return game;
  for (size_t i = 0; i <= text.size(); ++i) {
    const char16_t c = i < text.size() ? text[i] : u'\0';
    base[g_taunt_text + 2 * i] = uint8_t(c >> 8);
    base[g_taunt_text + 2 * i + 1] = uint8_t(c & 0xFF);
  }
  return g_taunt_text;
}
uint32_t g_leave_party_said = 0;            // the text last told to the log
uint32_t LeavePartyText(uint8_t* base, uint32_t game) {
  constexpr std::u16string_view kBreak = u"~~/n~~";
  const std::u16string text = ReadGuestText(base, game, 512);
  if (text.empty()) return game;  // not in this text manager
  const size_t end = text.find(kBreak, kBreak.size());
  const bool cut = end != std::u16string::npos && end < kLeavePartyChars;
  std::lock_guard<std::mutex> lock(g_text_mutex);
  if (std::exchange(g_leave_party_said, game) != game) {
    REXLOG_INFO("PGR4 online: the question to leave a party: {} of its {} characters shown{}",
                cut ? end : text.size(), text.size(), cut ? "" : " (FAULT: no second line found)");
  }
  if (!cut) return game;
  if (!g_leave_party_text)
    g_leave_party_text = rex::system::kernel_memory()->SystemHeapAlloc(kLeavePartyChars * 2);
  if (!g_leave_party_text) return game;
  for (size_t i = 0; i <= end; ++i) {
    const char16_t c = i < end ? text[i] : u'\0';
    base[g_leave_party_text + 2 * i] = uint8_t(c >> 8);
    base[g_leave_party_text + 2 * i + 1] = uint8_t(c & 0xFF);
  }
  return g_leave_party_text;
}
}  // namespace

REXCVAR_DEFINE_BOOL(pgr4_online_leave_short, true, "PGR4",
                    "The question before leaving a party, without the game's line that says one will be removed "
                    "from it");

// sub_8289B1D0(locmgr, hash): the UTF-16BE text of a text id.
REX_EXTERN(__imp__sub_8289B1D0);
REX_HOOK_RAW(sub_8289B1D0) {
  const uint32_t asked = ctx.r4.u32;
  if (asked >= kObjectiveBase && asked < kObjectiveBase + kObjectiveTexts) {
    ctx.r3.u64 = ObjectiveText(ctx, base, asked - kObjectiveBase);
    return;
  }
  if (asked >= kLevelNameBase && asked < kLevelNameBase + kLevelNames * kLevelNumbers) {
    ctx.r3.u64 = LevelNameText(ctx, base, asked - kLevelNameBase);
    return;
  }
  const bool wheel_setup = Pgr4WheelSetupHasText(asked);  // local change (30/12/2026)
  if (Pgr4RadiosHasText(asked)) {  // local change (28/12/2026): the player's own radios
    ctx.r3.u64 = Pgr4RadiosText(base, asked);
    return;
  }
  if (asked >= kWeatherBase && asked < kWeatherBase + std::size(kHiddenWeathers)) {
    HiddenWeatherText& t = g_hidden_weather_text[asked - kWeatherBase];
    ctx.r4.u64 = t.game;
    __imp__sub_8289B1D0(ctx, base);
    std::u16string text = ReadGuestText(base, ctx.r3.u32);
    if (text.empty()) return;
    std::lock_guard<std::mutex> lock(g_text_mutex);
    if (!t.guest) t.guest = rex::system::kernel_memory()->SystemHeapAlloc(kHiddenWeatherChars * 2);
    if (!t.guest) return;
    text += u' ';
    text += char16_t(u'0' + t.number);
    for (size_t i = 0; i <= text.size(); ++i) {
      const char16_t c = i < text.size() ? text[i] : u'\0';
      base[t.guest + 2 * i] = uint8_t(c >> 8);
      base[t.guest + 2 * i + 1] = uint8_t(c & 0xFF);
    }
    ctx.r3.u64 = t.guest;
    return;
  }
  if (asked == kTauntClick) {  // local change (01/01/2027)
    ctx.r4.u64 = kIdsTaunt;
    __imp__sub_8289B1D0(ctx, base);
    ctx.r3.u64 = TauntText(base, ctx.r3.u32);
    return;
  }
  // Local change (27/12/2026): another of the game's own texts, which says what happened online. Those
  // the title update brought (from 0x1000 on) are its program's: *(0x82CA1780), as sub_828814C0 asks it.
  if (const uint32_t why = Pgr4OnlineText(asked); why != asked) {
    const auto word = [base](uint32_t at) { return rex::memory::load_and_swap<uint32_t>(base + at); };
    const uint32_t update = word(0x82CA1780);
    if (why < 0x7FFF && update) {
      ctx.r3.u64 = update;
      ctx.r4.u64 = why - 0x1000;
      rex::runtime::ResolveIndirectFunction(word(word(update) + 4))(ctx, base);
    } else {
      ctx.r4.u64 = why;
      __imp__sub_8289B1D0(ctx, base);
    }
    return;
  }
  // The game's texts given ours instead.
  const uint32_t id =
      asked == kIdsSystemLinkHelp    ? kTextBase + kSystemLinkHelp
      : asked == kIdsMultiPlayerHelp
          ? kTextBase + (Pgr4OnlineReady(base) ? kMultiPlayerOnlineHelp : kMultiPlayerHelp)
      : asked == kIdsLocalXenonHelp
          ? kTextBase + (rex::input::PlayStationLayout() ? kLocalXenonHelpPs : kLocalXenonHelp)
          : OnlineTextFor(base, asked);
  // Local change (03/12/2026): the achievements' screen's texts too (kAchBase), in the language
  // found the same way.
  const bool achievement = id >= kAchBase && id < kAchBase + kAchIds;
  const bool friends = Pgr4FriendsHasText(id);  // local change (27/12/2026)
  if ((id >= kTextBase && id < kTextBase + kTextCount) || achievement || friends || wheel_setup) {
    const uint64_t locmgr = ctx.r3.u64;
    ctx.r4.u64 = kIdsGraphicsText;
    __imp__sub_8289B1D0(ctx, base);
    if (const uint32_t graphics = ctx.r3.u32; graphics != g_lang_graphics) {
      g_lang_graphics = graphics;
      const std::u16string name = ReadGuestText(base, graphics);
      std::u16string options;
      bool options_read = false;
      // A text manager without IDS_GRAPHICS (in a race) keeps the language the menus had.
      const Lang before = g_lang;
      for (uint32_t l = 0; l < kLangCount; ++l) {
        if (name != kGraphicsNames[l]) continue;
        if (kOptionsNames[l]) {
          if (!std::exchange(options_read, true)) {
            ctx.r3.u64 = locmgr;
            ctx.r4.u64 = kIdsOptionsText;
            __imp__sub_8289B1D0(ctx, base);
            options = ReadGuestText(base, ctx.r3.u32);
          }
          if (options != kOptionsNames[l]) continue;
        }
        g_lang = Lang(l);
        break;
      }
      if (g_lang != before) REXLOG_INFO("PGR4 menu: page language {}", uint32_t(g_lang));
    }
    if (const uint32_t addr = wheel_setup   ? Pgr4WheelSetupText(base, id, g_lang)
                              : friends     ? Pgr4FriendsText(base, id, g_lang)
                              : achievement ? AchGuestText(g_lang, id - kAchBase)
                                          : GuestText(g_lang, Text(id - kTextBase))) {
      ctx.r3.u64 = addr;
      return;
    }
    ctx.r3.u64 = locmgr;
    ctx.r4.u64 = asked;
  }
  __imp__sub_8289B1D0(ctx, base);
  if (asked == kIdsLeaveParty && REXCVAR_GET(pgr4_online_leave_short))  // local change (27/12/2026)
    ctx.r3.u64 = LeavePartyText(base, ctx.r3.u32);
}

// ---------------------------------------------------------------------------------------------
// Main menu entries taken out: the Lua binding UIButtons.AddItem(menu, value, text, isdata) skips
// the entries whose text id is listed (an Xbox Live service that is gone), and the
// UIButtons.AddItemHelp that follows each of them.

REX_EXTERN(sub_82505EE0);  // lua_tonumber(L, index)
REX_EXTERN(sub_82505BE0);  // lua_type(L, index)
REX_EXTERN(sub_8288A4F0);  // the content list's delete (DeleteListedContent)

namespace {

// IDS_TOURNAMENTS (PGR4UIStrings.loc), the Title Update's XBOX LIVE MARKETPLACE (its own text
// 0x1074, main menu value 7), and the Multiplayer menu's IDS_ON_XBOX_LIVE (PLAY ON XBOX LIVE):
// its split screen and system link stay. The Options menu's IDS_CHANGE_SAVE_LOCATION (value 10)
// too: the save always goes to the one storage device the PC has.
// Local change (27/12/2026): IDS_ON_XBOX_LIVE stays with an account connected (Pgr4OnlineLine).
constexpr uint32_t kIdsOnXboxLive = 0x930DCDD9;
constexpr uint32_t kHiddenTexts[] = {0x5375EAB6, 0x1074, kIdsOnXboxLive, 0x1C44C3BE};
// The main menu's MULTIPLAYER (value 1), after which go the game's PGR SHOP (IDS_ACHIEVEMENTS,
// value 2), PC DISPLAY (value 99) and PC GRAPHICS (value 6), our texts, then the game's OPTIONS
// (value 5); the game's own PGR SHOP and OPTIONS, added later, go. PGR ON DEMAND stays last. The
// Options menu's own GRAPHICS (value 0) goes.
constexpr uint32_t kIdsMultiPlayer = 0x49E2E16D, kIdsGraphics = 0x249A8385;
struct Entry {
  double value;
  uint32_t text, help;
  bool moved;  // the game's own entry, which it adds again later
};
constexpr Entry kEntries[] = {
    {2.0, 0x6F2C457B, 0x6A4A6D74, true},  // IDS_ACHIEVEMENTS (PGR SHOP), its help
    {99.0, kTextBase + kDisplayTitle, kTextBase + kDisplayHelp, false},
    {6.0, kTextBase + kTitle, kTextBase + kGraphicsHelp, false},
    {5.0, 0xE34ABAC1, 0x6C1C662A, true},  // IDS_OPTIONS, its help
};
bool g_insert_graphics = false;
// The main menu the entries went in, until the game's own moved ones are skipped (NaN: none).
double g_moved_menu = std::numeric_limits<double>::quiet_NaN();
int g_moved_left = 0;

uint32_t LoadBe32(const uint8_t* base, uint32_t a) {
  return uint32_t(base[a]) << 24 | uint32_t(base[a + 1]) << 16 | uint32_t(base[a + 2]) << 8 |
         base[a + 3];
}
void StoreBe32(uint8_t* base, uint32_t a, uint32_t v) {
  for (int i = 0; i < 4; ++i) base[a + i] = uint8_t(v >> (24 - 8 * i));
}
// Lua 5.1's stack (lua_State: top at +8, base at +12; TValue: big-endian double, then tt at +8,
// 16 bytes): argument `index` (from 1) of the C call on `L` set to the number `v`.
void SetLuaNumber(uint8_t* base, uint32_t L, int index, double v) {
  const uint32_t slot = LoadBe32(base, L + 12) + 16 * uint32_t(index - 1);
  uint64_t bits;
  std::memcpy(&bits, &v, 8);
  StoreBe32(base, slot, uint32_t(bits >> 32));
  StoreBe32(base, slot + 4, uint32_t(bits));
  StoreBe32(base, slot + 8, 3);  // LUA_TNUMBER
}
// Argument `index` set to the boolean `v` (Value's int b first, tt LUA_TBOOLEAN).
void SetLuaBoolean(uint8_t* base, uint32_t L, int index, bool v) {
  const uint32_t slot = LoadBe32(base, L + 12) + 16 * uint32_t(index - 1);
  StoreBe32(base, slot, v ? 1 : 0);
  StoreBe32(base, slot + 4, 0);
  StoreBe32(base, slot + 8, 1);  // LUA_TBOOLEAN
}
bool g_skip_help = false;

// Argument `index` of the Lua call on `L` as a number, NaN if it is not one; ctx kept.
double LuaNumber(PPCContext& ctx, uint8_t* base, uint32_t L, int index) {
  const PPCContext saved = ctx;
  ctx.r3.u64 = L;
  ctx.r4.s64 = index;
  sub_82505BE0(ctx, base);
  double v = std::numeric_limits<double>::quiet_NaN();
  if (ctx.r3.s32 == 3) {  // LUA_TNUMBER
    ctx = saved;
    ctx.r3.u64 = L;
    ctx.r4.s64 = index;
    sub_82505EE0(ctx, base);
    v = ctx.f1.f64;
  }
  ctx = saved;
  return v;
}

// Local change (02/12/2026, Tazz): Y deletes the selected photo or replay (DeleteContentLua).
// The game's content list (sub_8288A600 fills it, at 0x82A6F208): 200 XCONTENT_DATA of 0x134 bytes
// (device +0, type +4, display name +8, file name +0x108), the count at +0xF0A0 (0x82A7E2A8), the
// device at +0xF0A4, the last delete's result at +0xF0A8, the user at +0xF0B8. Its lists'
// ids (UIGameData.GetPhotos and GetReplays, sub_825C1B78 and sub_825C1D08) are the entries'
// indices, those whose file name ends in p and in r. The entry is deleted as the game deletes its
// save (sub_82650880): sub_8288A4F0(list, file name, display name), XamContentDelete with the
// list's device and user, content type 1.
constexpr uint32_t kContentList = 0x82A6F208;
constexpr uint32_t kContentEntryBytes = 0x134;
constexpr uint32_t kContentMax = 200;
void DeleteListedContent(PPCContext& ctx, uint8_t* base, double index_value, double kind_value) {
  const uint32_t count = LoadBe32(base, kContentList + 0xF0A0);
  const char kind = kind_value == 112.0 ? 'p' : kind_value == 114.0 ? 'r' : 0;
  if (!kind || !(index_value >= 0) || index_value != std::floor(index_value) ||
      index_value >= double(std::min(count, kContentMax))) {
    REXLOG_WARN("PGR4 menu: delete of entry {} ({}) asked, {} listed: nothing deleted",
                index_value, kind_value, count);
    return;
  }
  const uint32_t entry = kContentList + uint32_t(index_value) * kContentEntryBytes;
  const char* file = reinterpret_cast<const char*>(base + entry + 0x108);
  const size_t length = strnlen(file, 42);
  const std::string file_name(file, length);
  // Only a photo (.p) or a replay (.r) of the list asked for: never the save (pgr4.save).
  if (length < 3 || file[length - 2] != '.' || file[length - 1] != kind) {
    REXLOG_WARN("PGR4 menu: delete of entry {} asked as a {}, which is \"{}\": nothing deleted",
                uint32_t(index_value), kind == 'p' ? "photo" : "replay", file_name);
    return;
  }
  const PPCContext saved = ctx;
  ctx.r3.u64 = kContentList;
  ctx.r4.u64 = entry + 0x108;
  ctx.r5.u64 = entry + 8;
  sub_8288A4F0(ctx, base);
  const bool deleted = ctx.r3.u32 != 0;
  ctx = saved;
  const uint32_t result = LoadBe32(base, kContentList + 0xF0A8);
  if (deleted)
    REXLOG_INFO("PGR4 menu: {} \"{}\" deleted (entry {} of {})", kind == 'p' ? "photo" : "replay",
                file_name, uint32_t(index_value), count);
  else
    REXLOG_WARN("PGR4 menu: {} \"{}\" not deleted: XamContentDelete {:08X}",
                kind == 'p' ? "photo" : "replay", file_name, result);
}

}  // namespace

// PhotoMode.EnumeratePhotos() (sub_825DEF08), which both lists call to list the device's photos
// and replays. With an index and a kind (DeleteContentLua's yes), that entry deleted first.
REX_EXTERN(__imp__sub_825DEF08);
REX_HOOK_RAW(sub_825DEF08) {
  // Local change (03/12/2026): the achievements' screen asks for its icons with the kind 97
  // (WriteAchievementAtlas; in development a draw log after it, LogAchievementsDraws) and tells the
  // first row its icons are placed for with the kind 96 (LogAchievementsScroll); nothing
  // enumerated, no results.
  if (REXCVAR_GET(pgr4_menu_achievements)) {
    const double kind = LuaNumber(ctx, base, ctx.r3.u32, 2);
    if (kind == kAchAtlasKind || kind == kAchScrollKind || kind == kAchEndKind) {
      if (kind == kAchAtlasKind) {
        WriteAchievementAtlas(ctx, base);
        // The draw log at each opening (LogAchievementsDraws) is off since the icons' cut was
        // found (04/12/2026: the 0xE0000000 range's 4 KB); call it here to log the quads again.
      } else if (kind == kAchScrollKind) {
        LogAchievementsScroll(LuaNumber(ctx, base, ctx.r3.u32, 1),
                              LuaNumber(ctx, base, ctx.r3.u32, 3),
                              LuaNumber(ctx, base, ctx.r3.u32, 4),
                              LuaNumber(ctx, base, ctx.r3.u32, 5),
                              LuaNumber(ctx, base, ctx.r3.u32, 6));
      } else {
        EndAchievementsScreen(base);
      }
      ctx.r3.u64 = 0;
      return;
    }
  }
  // Local change (27/12/2026): the friends' scripts (pgr4_online_friends.h): a number back, pushed on
  // the Lua stack as sub_82506330 does (its top at +8).
  if (LuaNumber(ctx, base, ctx.r3.u32, 2) == kFriendsKind) {
    const uint32_t L = ctx.r3.u32;
    const double answer = Pgr4FriendsCall(base, LuaNumber(ctx, base, L, 1), LuaNumber(ctx, base, L, 3));
    Pgr4DrawAchievementPicture(ctx, base);  // local change (29/12/2026): the notice just put up may ask for one
    Pgr4DrawDeviceSigns(ctx, base);         // local change (01/01/2027): the friends' window, for its players
    const uint32_t top = LoadBe32(base, L + 8);
    uint64_t bits;
    std::memcpy(&bits, &answer, 8);
    StoreBe32(base, top, uint32_t(bits >> 32));
    StoreBe32(base, top + 4, uint32_t(bits));
    StoreBe32(base, top + 8, 3);  // LUA_TNUMBER
    StoreBe32(base, L + 8, top + 16);
    ctx.r3.u64 = 1;
    return;
  }
  // Local change (29/12/2026, issue 64): the title screen's questions (StartScreenQuit); and (30/12/2026) those
  // of the window a wheel is set in (src/pgr4_wheel_setup.cpp).
  const bool wheel_setup = LuaNumber(ctx, base, ctx.r3.u32, 2) == kWheelSetupKind;
  if (wheel_setup || LuaNumber(ctx, base, ctx.r3.u32, 2) == kPlaceKind) {
    const uint32_t L = ctx.r3.u32;
    const double what = LuaNumber(ctx, base, L, 1), with = LuaNumber(ctx, base, L, 3);
    const double answer = wheel_setup ? Pgr4WheelSetupCall(base, what, with, g_lang) : Pgr4PadPlace(what, with);
    const uint32_t top = LoadBe32(base, L + 8);
    uint64_t bits;
    std::memcpy(&bits, &answer, 8);
    StoreBe32(base, top, uint32_t(bits >> 32));
    StoreBe32(base, top + 4, uint32_t(bits));
    StoreBe32(base, top + 8, 3);  // LUA_TNUMBER
    StoreBe32(base, L + 8, top + 16);
    ctx.r3.u64 = 1;
    return;
  }
  // Local change (30/12/2026): the cockpit's gauge rows' save (PauseOptionsLua): 0 or 1, its place, 2 or 3
  // (the right), or its size in percents.
  if (LuaNumber(ctx, base, ctx.r3.u32, 2) == kCockpitGaugeKind) {
    const double on = LuaNumber(ctx, base, ctx.r3.u32, 1);
    if (on == 0.0 || on == 1.0) Pgr4SetCockpitGauge(on == 1.0);
    if (on == 2.0 || on == 3.0) Pgr4SetCockpitGaugeRight(on == 3.0);
    if (on >= 50.0 && on <= 100.0) Pgr4SetCockpitGaugeSize(int(on));
    ctx.r3.u64 = 0;
    return;
  }
  // Local change (04/12/2026): the DUALSENSE EFFECTS rows' save (AdaptiveGeneralLua,
  // PauseOptionsLua): the selection (0 OFF, kDsPresetFirst + 0-2 a preset) and the page; nothing
  // enumerated, no results.
  if (LuaNumber(ctx, base, ctx.r3.u32, 2) == kAdaptiveKind) {
    const double selection = LuaNumber(ctx, base, ctx.r3.u32, 1);
    const double page = LuaNumber(ctx, base, ctx.r3.u32, 3);
    const char* from = page == 2.0 ? "the race pause's OPTIONS" : "OPTIONS > GENERAL";
    const double top = double(kDsPresetFirst + 2);
    if (std::isnan(selection) || selection < 0.0 || selection > top ||
        (selection != 0.0 && selection < double(kDsPresetFirst)))
      REXLOG_WARN("PGR4 menu: DUALSENSE EFFECTS saved from {} without a selection 0 or {}-{} ({}): "
                  "left as it is",
                  from, kDsPresetFirst, top, selection);
    else if (selection == 0.0)
      Pgr4SetDualSenseEffectsOff(from);
    else
      Pgr4SetDualSensePreset(int(selection) - kDsPresetFirst, from);
    ctx.r3.u64 = 0;
    return;
  }
  if (REXCVAR_GET(pgr4_menu_delete_content)) {
    const uint32_t L = ctx.r3.u32;
    const double index = LuaNumber(ctx, base, L, 1);
    const double kind = LuaNumber(ctx, base, L, 2);
    if (!std::isnan(index) && !std::isnan(kind)) DeleteListedContent(ctx, base, index, kind);
  }
  __imp__sub_825DEF08(ctx, base);
}

REX_EXTERN(__imp__sub_82893F68);
REX_HOOK_RAW(sub_82893F68) {
  const uint32_t L = ctx.r3.u32;
  const double text = LuaNumber(ctx, base, L, 3);
  g_skip_help = false;
  if (!std::isnan(text)) {
    const uint32_t id = uint32_t(int64_t(text));
    if (id == kIdsMultiPlayer && LuaNumber(ctx, base, L, 2) == 1.0) g_insert_graphics = true;
    g_pause_sizing = false;
    if (id == kIdsOptionsText && EndsWith(g_last_screen, "PauseMenu.lua") &&
        LuaNumber(ctx, base, L, 2) == kPauseOptionsValue) {
      // The pause menu adds (menu, op, text, false): the same call's stack made each entry.
      const PPCContext saved = ctx;
      __imp__sub_82893F68(ctx, base);
      const std::pair<double, Text> entries[] = {{kPauseDisplayValue, kDisplayTitle},
                                                 {kPauseGraphicsValue, kTitle}};
      for (const auto& [value, text] : entries) {
        SetLuaNumber(base, L, 2, value);
        SetLuaNumber(base, L, 3, double(kTextBase + text));
        ctx = saved;
        __imp__sub_82893F68(ctx, base);
      }
      ctx = saved;
      ctx.r3.u64 = 0;
      return;
    }
    if (g_moved_left > 0 && LuaNumber(ctx, base, L, 1) == g_moved_menu) {
      const double value = LuaNumber(ctx, base, L, 2);
      for (const Entry& entry : kEntries)
        if (entry.moved && entry.text == id && entry.value == value) {
          if (--g_moved_left == 0) g_moved_menu = std::numeric_limits<double>::quiet_NaN();
          g_skip_help = true;
          ctx.r3.u64 = 0;
          return;
        }
    }
    if (id == kIdsGraphics && LuaNumber(ctx, base, L, 2) == 0.0) {
      g_skip_help = true;
      ctx.r3.u64 = 0;
      return;
    }
    for (const uint32_t hidden : kHiddenTexts)
      if (id == hidden && !(id == kIdsOnXboxLive && Pgr4OnlineLine())) {
        g_skip_help = true;
        ctx.r3.u64 = 0;  // no results
        return;
      }
  }
  __imp__sub_82893F68(ctx, base);
}

// pgr4_ui_message_probe (development): the screens' update (sub_82882AC8: GlobalUpdate,
// StartLoop, FrameUpdate, then MessageUpdate for each queued message, the queue then emptied).
// The queue: 48-byte records from +140 (the message's name, then four floats at +32..+44), their
// number at +6284. With the byte at +10520 set, the update empties the queue and returns at once.
// Logged: each call that has a message or the byte set, with the time since the previous call.
REXCVAR_DEFINE_BOOL(pgr4_ui_message_probe, false, "PGR4",
                    "Development: the screens' queued messages (buttons) and their update, in the "
                    "log");
REX_EXTERN(__imp__sub_82882AC8);
REX_HOOK_RAW(sub_82882AC8) {
  if (REXCVAR_GET(pgr4_ui_message_probe)) {
    const uint32_t ui = ctx.r3.u32;
    const uint8_t skip = base[ui + 10520];
    const uint32_t count = LoadBe32(base, ui + 6284);
    static auto last = std::chrono::steady_clock::now();
    const auto now = std::chrono::steady_clock::now();
    const double ms = std::chrono::duration<double, std::milli>(now - last).count();
    last = now;
    if (count || skip) {
      std::string names;
      for (uint32_t i = 0; i < std::min<uint32_t>(count, 8); ++i) {
        const char* name = reinterpret_cast<const char*>(base + ui + 140 + 48 * i);
        names += " ";
        names.append(name, strnlen(name, 32));
      }
      REXLOG_INFO("PGR4 ui messages: {} queued{}, skip {}, {:.1f} ms since the last update ({})",
                  count, names, skip, ms, g_last_screen);
    }
  }
  // Development: player 2's probe (Pgr4P2Probe). The update's state at +136 (0 Init, 1 StartLoop
  // until the start time at +10512, 2 FrameUpdate / MessageUpdate / Render, 4 EndLoop until the
  // end time at +10516, 3 End then the next screen, named at +0, loaded: state 0 and this update
  // again), its timer at +128: every change, in values, within an update or between two (set by
  // SetNextScreen_CB from native code). FAULT by itself: Intro\PGR4_SignOut2.lua still the screen
  // 2 s after it came (the title screen never asked: the screen stays empty).
  if (!Pgr4P2Probe()) {
    __imp__sub_82882AC8(ctx, base);
    return;
  }
  const uint32_t ui = ctx.r3.u32;
  auto state_of = [&] { return LoadBe32(base, ui + 136); };
  auto float_at = [&](uint32_t a) {
    const uint32_t bits = LoadBe32(base, ui + a);
    float f;
    std::memcpy(&f, &bits, 4);
    return f;
  };
  auto next_of = [&] {
    const char* next = reinterpret_cast<const char*>(base + ui);
    return std::string(next, strnlen(next, 64));
  };
  // Each update object's last state (a few: the screens', maybe the popups'); depth > 0: called
  // again from within (state 3 loads the next screen, then updates it).
  static uint32_t uis[8], last_state[8];
  static int depth = 0;
  size_t slot = 0;
  while (slot < 8 && uis[slot] && uis[slot] != ui) ++slot;
  const bool known = slot < 8 && uis[slot] == ui;
  if (slot < 8 && !uis[slot]) {
    uis[slot] = ui;
    REXLOG_INFO("PGR4 p2 probe: screen update object {:08X}", ui);
  }
  const uint32_t before = state_of();
  if (known && depth == 0 && before != last_state[slot])
    REXLOG_INFO("PGR4 p2 probe: screen update {:08X} state {} -> {} between updates (next \"{}\", "
                "timer {:.3f}) on {}",
                ui, last_state[slot], before, next_of(), float_at(128), g_last_screen);
  ++depth;
  __imp__sub_82882AC8(ctx, base);
  --depth;
  const uint32_t after = state_of();
  if (after != before || !known)
    REXLOG_INFO("PGR4 p2 probe: screen update {:08X}{} state {} -> {} (next \"{}\", timer {:.3f}, "
                "start {:.3f}, end {:.3f}, skip {}) on {}",
                ui, depth ? " (within)" : "", before, after, next_of(), float_at(128),
                float_at(10512), float_at(10516), base[ui + 10520], g_last_screen);
  if (slot < 8) last_state[slot] = after;
  if (depth) return;
  static std::string shown;
  static auto shown_at = std::chrono::steady_clock::now();
  static bool reported = false;
  if (shown != g_last_screen) {
    shown = g_last_screen;
    shown_at = std::chrono::steady_clock::now();
    reported = false;
  }
  if (!reported && EndsWith(shown, "Intro\\PGR4_SignOut2.lua") &&
      std::chrono::steady_clock::now() - shown_at > std::chrono::seconds(2)) {
    reported = true;
    REXLOG_INFO("PGR4 p2 probe: FAULT, Intro\\PGR4_SignOut2.lua still the screen 2 s after it "
                "came (state {}, next \"{}\"): the title screen never asked, the screen empty",
                after, next_of());
  }
}

// UIButtons.GetSelection(button) (sub_82894880): its value pushed. One of the pause menu's entries
// reads as OPTIONS (its handler then asks for Ingame\IngameOptions.lua), the page noted for it.
REX_EXTERN(__imp__sub_82894880);
REX_EXTERN(sub_82894948);  // UIButtons.SetSelection(button, value)
REX_HOOK_RAW(sub_82894880) {
  const uint32_t L = ctx.r3.u32;
  // Back from PC DISPLAY or PC GRAPHICS, the main menu's first look at its menu: its entry selected
  // again, with SetSelection(menu, value) on this call's stack.
  if (!std::isnan(g_main_menu_return) && EndsWith(g_last_screen, "Intro\\MainMenu.lua")) {
    const uint32_t top = LoadBe32(base, L + 8);
    uint64_t chosen;
    const double value = g_main_menu_return;
    std::memcpy(&chosen, &value, 8);
    StoreBe32(base, top, uint32_t(chosen >> 32));
    StoreBe32(base, top + 4, uint32_t(chosen));
    StoreBe32(base, top + 8, 3);  // LUA_TNUMBER
    StoreBe32(base, L + 8, top + 16);
    const PPCContext saved = ctx;
    sub_82894948(ctx, base);
    ctx = saved;
    StoreBe32(base, L + 8, top);
    g_main_menu_return = std::numeric_limits<double>::quiet_NaN();
    REXLOG_INFO("PGR4 menu: main menu back on its entry {}", value);
  }
  __imp__sub_82894880(ctx, base);
  if (ctx.r3.u32 != 1) return;
  const uint32_t slot = LoadBe32(base, L + 8) - 16;
  if (LoadBe32(base, slot + 8) != 3) return;  // LUA_TNUMBER
  uint64_t bits = uint64_t(LoadBe32(base, slot)) << 32 | LoadBe32(base, slot + 4);
  double value;
  std::memcpy(&value, &bits, 8);
  PauseTarget target = kPauseNone;
  if (value == kPauseDisplayValue) target = kPauseDisplay;
  else if (value == kPauseGraphicsValue) target = kPauseGraphics;
  else if (value != kPauseOptionsValue) return;
  g_pause_target = target;
  if (target == kPauseNone) return;
  const double options = kPauseOptionsValue;
  std::memcpy(&bits, &options, 8);
  StoreBe32(base, slot, uint32_t(bits >> 32));
  StoreBe32(base, slot + 4, uint32_t(bits));
}

// Local change (29/12/2026, issue 64): Profile.Blag(pad) (sub_825E1EB8), the game going on without a
// profile for this controller (nothing saved, no online mode): said in the log, nothing changed.
REX_EXTERN(__imp__sub_825E1EB8);
REX_HOOK_RAW(sub_825E1EB8) {
  const double pad = LuaNumber(ctx, base, ctx.r3.u32, 1);
  REXLOG_INFO("PGR4 profile: controller {:.0f} goes on without a profile, at {}", pad + 1.0,
              g_last_screen);
  __imp__sub_825E1EB8(ctx, base);
}

// table.getn(t) (sub_82521A00): its count pushed. While the pause menu sizes its frame, two more
// (PC DISPLAY, PC GRAPHICS) when it has more than CONTINUE and QUIT (every list but that one has OPTIONS).
REX_EXTERN(__imp__sub_82521A00);
REX_HOOK_RAW(sub_82521A00) {
  const uint32_t L = ctx.r3.u32;
  __imp__sub_82521A00(ctx, base);
  if (ctx.r3.u32 != 1) return;
  const uint32_t slot = LoadBe32(base, L + 8) - 16;
  if (LoadBe32(base, slot + 8) != 3) return;  // LUA_TNUMBER
  uint64_t bits = uint64_t(LoadBe32(base, slot)) << 32 | LoadBe32(base, slot + 4);
  double count;
  std::memcpy(&count, &bits, 8);
  // Local change: GlobalUpdate's question (table.getn of its 2311-long probe): 1 once Back + Start
  // asked for player 2's sign-out (Pgr4SignOutAsked), else 0.
  // Local change (27/12/2026): the same for the online line (OnlineLineLua), 2312 long.
  if (count == 2311.0 || count == 2312.0) {
    count = (count == 2311.0 ? Pgr4SignOutAsked() : Pgr4OnlineLineChanged(base)) ? 1.0 : 0.0;
    std::memcpy(&bits, &count, 8);
    StoreBe32(base, slot, uint32_t(bits >> 32));
    StoreBe32(base, slot + 4, uint32_t(bits));
    return;
  }
  if (!g_pause_sizing || count <= 2) return;
  count += 2;
  std::memcpy(&bits, &count, 8);
  StoreBe32(base, slot, uint32_t(bits >> 32));
  StoreBe32(base, slot + 4, uint32_t(bits));
}

REX_EXTERN(__imp__sub_828941C8);
REX_HOOK_RAW(sub_828941C8) {
  if (std::exchange(g_skip_help, false)) {
    ctx.r3.u64 = 0;
    return;
  }
  if (std::exchange(g_insert_graphics, false)) {
    // MULTIPLAYER's help, then each entry and its help with the same call's stack: (menu, help)
    // made (menu, value, text, false) for AddItem, then (menu, help) for this.
    const PPCContext saved = ctx;
    const uint32_t L = ctx.r3.u32;
    const double menu = LuaNumber(ctx, base, L, 1);
    __imp__sub_828941C8(ctx, base);
    const uint32_t top = LoadBe32(base, L + 8), stack = LoadBe32(base, L + 12);
    // The layout checked: argument 1 where it should be.
    double first;
    const uint64_t bits = uint64_t(LoadBe32(base, stack)) << 32 | LoadBe32(base, stack + 4);
    std::memcpy(&first, &bits, 8);
    if (top != stack + 32 || LoadBe32(base, stack + 8) != 3 || first != menu) {
      REXLOG_WARN("PGR4 menu: unexpected Lua stack; no PC entries");
      return;
    }
    for (const Entry& entry : kEntries) {
      SetLuaNumber(base, L, 1, menu);
      SetLuaNumber(base, L, 2, entry.value);
      SetLuaNumber(base, L, 3, double(entry.text));
      SetLuaBoolean(base, L, 4, false);  // isdata, as the game's own calls
      StoreBe32(base, L + 8, stack + 64);
      ctx = saved;
      __imp__sub_82893F68(ctx, base);
      SetLuaNumber(base, L, 1, menu);
      SetLuaNumber(base, L, 2, double(entry.help));
      StoreBe32(base, L + 8, stack + 32);
      ctx = saved;
      __imp__sub_828941C8(ctx, base);
    }
    StoreBe32(base, L + 8, top);
    g_moved_menu = menu;
    g_moved_left = 0;
    for (const Entry& entry : kEntries) g_moved_left += entry.moved ? 1 : 0;
    REXLOG_INFO("PGR4 menu: PGR SHOP, PC DISPLAY, PC GRAPHICS and OPTIONS entries added");
    ctx = saved;
    ctx.r3.u64 = 0;
    return;
  }
  __imp__sub_828941C8(ctx, base);
}

// Whether the screen shown is a race's (Ingame\...).
bool Pgr4InGameScreen() { return g_in_game_screen; }
bool Pgr4DrivingScreen() { return g_driving_screen; }  // local change (30/12/2026): src/pgr4_wheel.cpp
bool Pgr4TitleScreen() { return g_title_screen; }
bool Pgr4GtaoScreen() { return g_gtao_screen; }

// ---------------------------------------------------------------------------------------------
// Local change (20/12/2026, Tazz: « Modes de course cachés et Météos cachées »). The custom
// race's lists of routes and weathers. Only in that game mode (0x82B5DD24 = 4,
// SINGLE_PLAYER_PLAYTIME: solo and split screen), never online, in the career, the arcade or the
// time attack.

namespace {

constexpr uint32_t kGameMode = 0x82B5DD24, kCustomRace = 4;
constexpr uint32_t kLobbyMode = 0x82B5DD4C;  // the mode chosen (PlayTime.SetPlayTimeVars)

// The modes added to the menu (HiddenModesLua).
constexpr uint32_t kHotLap = 1008, kOneOnOne = 1009, kOvertake = 1010, kConeAttack = 1016;
constexpr uint32_t kHiddenModes[] = {1000, 1001, 1003, kHotLap,     kOneOnOne, kOvertake,
                                     1011, 1013, 1015, kConeAttack, 1018};
bool IsHiddenMode(uint32_t mode) {
  return std::find(std::begin(kHiddenModes), std::end(kHiddenModes), mode) !=
         std::end(kHiddenModes);
}

// The game's own events give the objectives. PGR Arcade's (0x82B586C4, count +8; sub_825658C8
// starts one) and the Medal Pursuit's (0x82B58D5C; sub_8257B758): +4 its id, +0x20 its route (a
// reference: block, key, offset), +0x28 a byte, the way round (sub_82578400, sub_8257B9C8), and a
// pointer to its settings for each of the five levels (STEEL the first). The settings: +0
// RaceModeID, +4 laps, +8 the time in ms, +0x14 the targets, +0x18 how many, +0x1C the cars (0x1C
// bytes: +4 the place on the grid), +0x20 how many, the player's one included.
// The vehicles it is for, as its menus read them: in PGR Arcade, its chapter's (+0x10) class
// (+0x34; EventClass, sub_825E6968) and type (+0x30: 0 cars, 1 bikes, 2 both; sub_825CF430); in
// the Medal Pursuit, the class (+0x24) of its vehicle (+0x38; sub_825E77D8).
// The career's (sub_82571FC8 starts one): its championships (0x82B5867C, count +8): +4 the id,
// +0xC0 the kind (0 a championship, 1 to 3 the majors, 4 an invitational, 5 a major's qualifier),
// +0xC4 the contestants, +0xC8 the class, and for each of the three difficulties the references of
// its events and how many (+0x90, +0x98, +0xA0). An event: +4 the id, +0x48 the route, +0x50 the
// way round, +0x54 its settings, and what the rivals do (CareerTarget). Left out: the majors, whose
// rounds have their own rules, and the events of the Nurburgring in the snow (city 2004), which
// the custom race has as weathers of the other one.
constexpr uint32_t kLevels = 5, kDifficulties = 3, kCars = 0, kBikes = 1, kCarsAndBikes = 2;
constexpr uint32_t kSnowCity = 2004;
struct GameEvent {
  bool career = false, reverse = false;
  uint32_t vehicle_class = 0, vehicle_type = kCarsAndBikes, contestants = 0;
  uint32_t levels = 0;  // kLevels, or the career's kDifficulties
  uint32_t ids[kLevels] = {}, records[kLevels] = {}, settings[kLevels] = {};
};
uint32_t ReferencedRecord(const uint8_t* base, uint32_t at) {
  const uint32_t block = LoadBe32(base, at), key = LoadBe32(base, at + 4);
  if (!block || LoadBe32(base, block) >> 16 != key >> 16) return 0;
  const uint32_t records = LoadBe32(base, block + 4);
  return records ? records + (key & 0xFFFF) : 0;
}
bool EventSettings(const uint8_t* base, uint32_t settings, uint32_t mode) {
  return settings && LoadBe32(base, settings) == mode;
}
bool HasTarget(const uint8_t* base, uint32_t settings) {
  return int32_t(LoadBe32(base, settings + 0x18)) > 0 && LoadBe32(base, settings + 0x14);
}
// The rivals' results of a career event: by sector (+0x30, count +0x34) or whole (+0x28, +0x2C).
bool HasRivals(const uint8_t* base, uint32_t event, uint32_t contestants) {
  return contestants > 1 && (int32_t(LoadBe32(base, event + 0x34)) > 1 ||
                             int32_t(LoadBe32(base, event + 0x2C)) > 1);
}
// Calls `found(route, event)` for the mode's events that have a target at each level, PGR Arcade's
// first, the career's last, until it returns true.
template <typename F>
void ForEachEvent(const uint8_t* base, uint32_t mode, F&& found) {
  constexpr struct {
    uint32_t table, first_level;
  } kTables[] = {{0x82B586C4, 0x44}, {0x82B58D5C, 0x50}};
  for (const auto& t : kTables) {
    const uint32_t events = LoadBe32(base, t.table), count = LoadBe32(base, t.table + 8);
    for (uint32_t i = 0; events && i < count && i < 4096; ++i) {
      const uint32_t event = LoadBe32(base, events + i * 4);
      if (!event) continue;
      GameEvent e;
      e.levels = kLevels;
      bool complete = true;
      for (uint32_t l = 0; l < kLevels && complete; ++l) {
        const uint32_t settings = LoadBe32(base, event + t.first_level - 4 * l);
        e.ids[l] = LoadBe32(base, event + 4);
        e.records[l] = event;
        e.settings[l] = settings;
        complete = EventSettings(base, settings, mode) && HasTarget(base, settings) &&
                   int32_t(LoadBe32(base, settings + 0x20)) > 0;
      }
      if (!complete) continue;
      const bool arcade = t.table == kTables[0].table;
      const uint32_t owner = ReferencedRecord(base, event + (arcade ? 0x10 : 0x38));
      if (const uint32_t vehicles =
              owner ? ReferencedRecord(base, owner + (arcade ? 0x34 : 0x24)) : 0)
        e.vehicle_class = LoadBe32(base, vehicles + 4);
      if (arcade && owner) e.vehicle_type = LoadBe32(base, owner + 0x30);
      e.reverse = base[event + 0x28] != 0;
      const uint32_t route = ReferencedRecord(base, event + 0x20);
      if (route && found(LoadBe32(base, route + 4), e)) return;
    }
  }
  if (!REXCVAR_GET(pgr4_menu_career_events)) return;
  const uint32_t championships = LoadBe32(base, 0x82B5867C), count = LoadBe32(base, 0x82B58684);
  for (uint32_t i = 0; championships && i < count && i < 1024; ++i) {
    const uint32_t championship = LoadBe32(base, championships + i * 4);
    if (!championship) continue;
    const uint32_t kind = LoadBe32(base, championship + 0xC0);
    if (kind >= 1 && kind <= 3) continue;
    const uint32_t vehicles = ReferencedRecord(base, championship + 0xC8);
    uint32_t events = 32;
    for (uint32_t d = 0; d < kDifficulties; ++d)
      events = std::min(events, LoadBe32(base, championship + 0x94 + 8 * d));
    for (uint32_t k = 0; k < events; ++k) {
      GameEvent e;
      e.career = true;
      e.levels = kDifficulties;
      e.contestants = LoadBe32(base, championship + 0xC4);
      if (vehicles) e.vehicle_class = LoadBe32(base, vehicles + 4);
      uint32_t route = 0;
      bool complete = true;
      for (uint32_t d = 0; d < kDifficulties && complete; ++d) {
        const uint32_t list = LoadBe32(base, championship + 0x90 + 8 * d);
        const uint32_t event = list ? ReferencedRecord(base, list + 8 * k) : 0;
        const uint32_t settings = event ? LoadBe32(base, event + 0x54) : 0;
        complete = EventSettings(base, settings, mode) &&
                   (HasRivals(base, event, e.contestants) || HasTarget(base, settings));
        if (!complete) break;
        e.ids[d] = LoadBe32(base, event + 4);
        e.records[d] = event;
        e.settings[d] = settings;
        const uint32_t r = ReferencedRecord(base, event + 0x48);
        const bool reverse = base[event + 0x50] != 0;
        complete = r && (!d || (r == route && reverse == e.reverse));
        route = r;
        e.reverse = reverse;
      }
      if (!complete) continue;
      const uint32_t city = ReferencedRecord(base, route + 0x10);
      if (city && LoadBe32(base, city + 4) == kSnowCity) continue;
      if (found(LoadBe32(base, route + 4), e)) return;
    }
  }
}
// The routes a mode of ours is offered on: those of its events.
std::vector<uint32_t> HiddenModeRoutes(const uint8_t* base, uint32_t mode) {
  std::vector<uint32_t> routes;
  if (!IsHiddenMode(mode)) return routes;
  ForEachEvent(base, mode, [&](uint32_t route, const GameEvent&) {
    if (std::find(routes.begin(), routes.end(), route) == routes.end()) routes.push_back(route);
    return false;
  });
  return routes;
}

// What the DIFFICULTY row lists for a route, every event of the mode on it: a route may have one of
// PGR Arcade or of the Medal Pursuit and one or two of the career, each with its own target,
// vehicles and way round. None is left out: first the five medals, then the career's three
// difficulties; a second event of either sort has the same names with the number 2.
struct EventLevel {
  uint32_t id = 0, record = 0, settings = 0, contestants = 0;
  uint32_t vehicle_class = 0, vehicle_type = kCarsAndBikes;
  bool career = false, reverse = false;
  uint32_t name = 0, number = 1;  // the place in kIdsLevels; which event of that sort
};
std::vector<EventLevel> EventLevels(const uint8_t* base, uint32_t mode, uint32_t route) {
  std::vector<EventLevel> levels;
  if (!IsHiddenMode(mode)) return levels;
  uint32_t medals = 0, career = 0;
  ForEachEvent(base, mode, [&](uint32_t r, const GameEvent& e) {
    if (r != route) return false;
    const uint32_t number = e.career ? ++career : ++medals;
    for (uint32_t l = 0; l < e.levels && number <= kLevelNumbers; ++l)
      levels.push_back({e.ids[l], e.records[l], e.settings[l], e.contestants, e.vehicle_class,
                        e.vehicle_type, e.career, e.reverse, (e.career ? kLevels : 0) + l,
                        number});
    return false;
  });
  return levels;
}

// The custom race's choices (PlayTime.SetPlayTimeVars) and the race's settings.
constexpr uint32_t kLobbyRoute = 0x82B5DD54, kLobbyLaps = 0x82B5DD58, kLobbyReverse = 0x82B5DD5C,
                   kLobbyStates = 0x82B5DD98, kLobbySlotSize = 0x48;  // 2 a player, 4 an AI
constexpr uint32_t kRaceCars = 0x82B5E398, kRaceSlots = 0x82B5E3A0, kRaceSlotSize = 0x140,
                   kRaceMode = 0x82B5EDC4, kRaceViews = 0x82B5EDD4, kRaceLaps = 0x82B5EE70;

// The level chosen (its place in EventLevels), kept from one race to the next; while a mode of ours
// is chosen, the lobby's laps hold it (from 1) and the player's own laps and way round wait here.
// Local change (20/12/2026, Tazz: the AI chosen for his race turned up in the time trial and the
// one on one): so does the number of AI of the player's own race. The game's events are for the
// player alone or bring their opponents: a mode of ours starts with none of the lobby's, and has
// its own number if the player adds some, until another of them is chosen.
struct ObjectiveLevel {
  bool active = false;
  uint32_t level = 0, laps = 3, reverse = 0;
  uint32_t opponents = 0;                  // of the player's own race
  uint32_t mode = 0, event_opponents = 0;  // the last mode of ours, and the AI added to it
} g_objective_level;
uint32_t LobbyOpponents(const uint8_t* base) {
  uint32_t count = 0;
  for (uint32_t i = 0; i < 8; ++i)
    if (LoadBe32(base, kLobbyStates + i * kLobbySlotSize) == 4) ++count;
  return count;
}
// Of the mode and route chosen; one the route does not have is its first, as in the script.
EventLevel ChosenLevel(const uint8_t* base) {
  const std::vector<EventLevel> levels =
      EventLevels(base, LoadBe32(base, kLobbyMode), LoadBe32(base, kLobbyRoute));
  const uint32_t chosen = LoadBe32(base, kLobbyLaps) - 1;
  return levels.empty() ? EventLevel{} : levels[chosen < levels.size() ? chosen : 0];
}
// The event the race was started with.
struct ObjectiveRace {
  uint32_t mode = 0, settings = 0, object = 0;
} g_objective_race;

}  // namespace

// sub_825C2CF0(L): UIGameData.GetRoutes(city), {name, id, route_number, unlocked} for each route
// of the city (0x82B585E0: the order, 0x82B585EC: the records; record +4 id, +0x18 number, +0x20
// type). It leaves out type 3 (the autocross's routes and the test track's special one). For a
// mode with routes of its own, the numbered routes it cannot use take type 3 during the call and
// the autocross's two type 1, put back after; route 0 stays (the screen takes entry 2).
REX_EXTERN(__imp__sub_825C2CF0);
REX_HOOK_RAW(sub_825C2CF0) {
  std::vector<uint32_t> allowed;
  if (REXCVAR_GET(pgr4_menu_hidden_modes) && LoadBe32(base, kGameMode) == kCustomRace)
    allowed = HiddenModeRoutes(base, LoadBe32(base, kLobbyMode));
  if (allowed.empty()) {
    __imp__sub_825C2CF0(ctx, base);
    return;
  }
  std::vector<std::pair<uint32_t, uint32_t>> changed;  // record's +0x20, what it had
  const uint32_t order = LoadBe32(base, 0x82B585E0), records = LoadBe32(base, 0x82B585EC),
                 count = LoadBe32(base, 0x82B585F4);
  uint32_t kept = 0;
  for (uint32_t i = 0; order && records && i < count && i < 1024; ++i) {
    const uint32_t record = LoadBe32(base, records + LoadBe32(base, order + i * 4) * 4);
    if (!record || int32_t(LoadBe32(base, record + 0x18)) <= 0) continue;
    const uint32_t type = LoadBe32(base, record + 0x20);
    const bool ok =
        std::find(allowed.begin(), allowed.end(), LoadBe32(base, record + 4)) != allowed.end();
    kept += ok;
    const uint32_t want = !ok ? 3 : type == 3 ? 1 : type;
    if (want == type) continue;
    changed.emplace_back(record + 0x20, type);
    StoreBe32(base, record + 0x20, want);
  }
  __imp__sub_825C2CF0(ctx, base);
  for (const auto& [at, type] : changed) StoreBe32(base, at, type);
  static uint32_t logged = 0;
  if (const uint32_t mode = LoadBe32(base, kLobbyMode); std::exchange(logged, mode) != mode)
    REXLOG_INFO("PGR4 menu: custom race mode {}: {} of its {} routes found, {} records changed "
                "during the list",
                mode, kept, allowed.size(), changed.size());
}

// sub_825C4B00(L): UIGameData.GetWeather(city, route), {name, id, weather_icon} for each weather
// of the city (0x82B585D4; city +4 id, +0x14 weathers, +0x18 count; weather, 0x7C bytes: +0
// internal name, +4 text id, +8 icon, +0x78 listed), then Nurburgring in the snow's (id 100 +). Our
// weathers listed during the call, under their names above. Tazz (20/12/2026): « pluie forte 2 de
// Macau a pas l'icône de pluie forte mais un autre »: the cards the game never lists do not all
// have the icon of their name (Macau's Overcast Downpour is HEAVY RAIN with the clouds, Light Rain
// Dry Bright OVERCAST with the rain, the Nurburgring's Sunset Snowing SUNSET with the fog). Theirs
// is the one of the city's own listed weather of that name, when there is one.
REX_EXTERN(__imp__sub_825C4B00);
REX_HOOK_RAW(sub_825C4B00) {
  if (!REXCVAR_GET(pgr4_menu_hidden_weathers) || LoadBe32(base, kGameMode) != kCustomRace) {
    __imp__sub_825C4B00(ctx, base);
    return;
  }
  struct Saved {
    uint32_t card, text, icon;
  };
  std::vector<Saved> changed;
  std::string icons;
  const uint32_t cities = LoadBe32(base, 0x82B585D4), count = LoadBe32(base, 0x82B585DC);
  for (uint32_t c = 0; cities && c < count && c < 64; ++c) {
    const uint32_t city = LoadBe32(base, cities + c * 4);
    if (!city) continue;
    const uint32_t id = LoadBe32(base, city + 4), cards = LoadBe32(base, city + 0x14),
                   card_count = LoadBe32(base, city + 0x18);
    for (uint32_t i = 0; i < std::size(kHiddenWeathers); ++i) {
      const HiddenWeather& h = kHiddenWeathers[i];
      if (h.city != id || h.index >= card_count || !cards) continue;
      const uint32_t card = cards + h.index * 0x7C, name = LoadBe32(base, card);
      if (base[card + 0x78] || !name ||
          std::strcmp(reinterpret_cast<const char*>(base + name), h.name) != 0)
        continue;
      const uint32_t text = LoadBe32(base, card + 4);
      uint32_t number = 1, icon = LoadBe32(base, card + 8);
      for (uint32_t k = 0; k < card_count; ++k) {
        const uint32_t other = cards + k * 0x7C;
        if (!base[other + 0x78]) continue;
        if (number == 1 && LoadBe32(base, other + 4) == text &&
            REXCVAR_GET(pgr4_menu_weather_icons))
          icon = LoadBe32(base, other + 8);
        // Ours listed before this one have their own ids: the game's text behind them counts.
        uint32_t other_text = LoadBe32(base, other + 4);
        if (other_text >= kWeatherBase && other_text < kWeatherBase + std::size(kHiddenWeathers))
          other_text = g_hidden_weather_text[other_text - kWeatherBase].game;
        number += other_text == text;
      }
      g_hidden_weather_text[i].game = text;
      g_hidden_weather_text[i].number = number;
      changed.push_back({card, text, LoadBe32(base, card + 8)});
      icons += fmt::format(" [{} {}: {}{}]", id, h.name, changed.back().icon,
                           icon != changed.back().icon ? fmt::format(" -> {}", icon) : "");
      StoreBe32(base, card + 8, icon);
      base[card + 0x78] = 1;
      if (number > 1) StoreBe32(base, card + 4, kWeatherBase + i);
    }
  }
  __imp__sub_825C4B00(ctx, base);
  for (const Saved& c : changed) {
    StoreBe32(base, c.card + 4, c.text);
    StoreBe32(base, c.card + 8, c.icon);
    base[c.card + 0x78] = 0;
  }
  static bool logged = false;
  if (!std::exchange(logged, true))
    REXLOG_INFO("PGR4 menu: custom race: {} of {} hidden weathers listed, icons{}", changed.size(),
                std::size(kHiddenWeathers), icons);
}

REX_EXTERN(__imp__sub_82579B20);
REX_EXTERN(sub_82526018);  // the mode's object: (0x82B5DC18, RaceModeID)

namespace {

uint32_t ModeObject(PPCContext& ctx, uint8_t* base, uint32_t mode) {
  const PPCContext saved = ctx;
  ctx.r3.u64 = 0x82B5DC18;
  ctx.r4.u64 = mode;
  sub_82526018(ctx, base);
  const uint32_t object = ctx.r3.u32;
  ctx = saved;
  return object;
}
// A mode's own function: its table's entry, (object, a, b).
void CallMode(PPCContext& ctx, uint8_t* base, uint32_t object, uint32_t entry, uint32_t a,
              uint32_t b) {
  const PPCContext saved = ctx;
  if (PPCFunc* f =
          rex::runtime::ResolveIndirectFunction(LoadBe32(base, LoadBe32(base, object) + entry))) {
    ctx.r3.u64 = object;
    ctx.r4.s64 = int32_t(a);
    ctx.r5.u64 = b;
    f(ctx, base);
  }
  ctx = saved;
}
std::string Ascii(const std::u16string& text) {
  std::string s;
  for (const char16_t c : text) s += c < 128 ? char(c) : '?';
  return s;
}

// The game's texts, in its files in every language.
// IDS_STEEL to IDS_PLATINUM, then IDS_CAREER_DIFFICULTY_EASY, _MEDIUM and _HARD.
constexpr uint32_t kIdsLevels[kLevelNames] = {0x867CAC0B, 0xC35FF5A6, 0x462DBEBD, 0xB98C94CF,
                                              0xE83668E3, 0x1FC7E7BA, 0x25A332A7, 0xA89BCB44};
constexpr uint32_t kIdsNoText = 0x49165562;                         // IDS_NOWT
constexpr uint32_t kIdsFinished = 0xE9A2DF5A, kIdsTimeout = 0x4997E592,
                   kIdsTargetCompleted = 0xD49427E8,
                   kIdsFailed = 0x027EF916;  // IDS_PGR_ARCADE_FAILED, loaded in a race

REX_EXTERN(sub_828D9A38);  // rand

// The result to reach in a career event: what each mode's own setup takes as its target in the
// career, the best of the rivals' results (sub_8252DC78, sub_8252F7A8, sub_82532978, sub_8253BA20,
// sub_8253EF98, sub_82540DA8, sub_82543AE0, sub_82548788, sub_82549660: the highest in the modes
// below, else the lowest). The results are drawn as sub_82571FC8 draws them: contestant 0 is the
// player; each result is the sum of its sectors, or whole; of a pair of floats, the first when
// they are equal as integers, 0 when one is 0, else the first plus rand modulo (signed) their
// difference. Without rivals (an invitational, a qualifier), the event's own target.
int32_t DrawCareerTarget(PPCContext& ctx, uint8_t* base, const EventLevel& level) {
  if (!HasRivals(base, level.record, level.contestants)) return 0;
  const PPCContext saved = ctx;
  const uint32_t mode = LoadBe32(base, level.settings);
  const bool highest = mode == 1001 || mode == kOvertake || mode == 1011 || mode == 1013;
  const auto draw = [&](uint32_t pair) -> int32_t {
    const float first = std::bit_cast<float>(LoadBe32(base, pair)),
                last = std::bit_cast<float>(LoadBe32(base, pair + 4));
    if (int32_t(first) == int32_t(last)) return int32_t(first);
    const int32_t span = int32_t(last - first);
    if (first == 0.0f || last == 0.0f || !span) return 0;
    sub_828D9A38(ctx, base);
    const int32_t random = int32_t(ctx.r3.u32);
    ctx = saved;
    return random % span + int32_t(first);
  };
  const bool sectors = int32_t(LoadBe32(base, level.record + 0x34)) > 0;
  const uint32_t list = LoadBe32(base, level.record + (sectors ? 0x30 : 0x28));
  const uint32_t count = std::min(LoadBe32(base, level.record + (sectors ? 0x34 : 0x2C)),
                                  level.contestants);
  int32_t best = 0;
  std::string results;
  for (uint32_t c = 1; list && c < count; ++c) {
    int32_t result = 0;
    if (sectors) {
      const uint32_t pairs = LoadBe32(base, list + 8 * c), n = LoadBe32(base, list + 8 * c + 4);
      for (uint32_t k = 0; pairs && k < n && k < 64; ++k) result += draw(pairs + 8 * k);
    } else {
      result = draw(list + 8 * c);
    }
    results += fmt::format(" {}", result);
    if (!best || (highest ? result > best : result < best)) best = result;
  }
  if (!REXCVAR_GET(pgr4_native_capture_dir).empty())
    REXLOG_INFO("PGR4 career event {} mode {}: rivals' results{}, the best {}{}", level.id, mode,
                results, best, best > 0 ? "" : ", FAULT: no result");
  return best;
}

// The settings to race a level with: PGR Arcade's and the Medal Pursuit's as they are; a career
// event's, copied with the drawn target as the only one, kept for the session. A career event for
// the player alone lists no car where the others list one, the player's, replaced by the car
// chosen (sub_82579B20 below): that of the mode's first other event.
uint32_t LevelSettings(PPCContext& ctx, uint8_t* base, const EventLevel& level) {
  if (!level.career || !level.settings) return level.settings;
  constexpr uint32_t kSize = 0x40;
  struct Copy {
    uint32_t guest = 0, id = 0;
    int32_t target = 0;
  };
  static std::mutex mutex;
  static std::map<uint32_t, Copy> copies;  // by the event's settings
  std::lock_guard<std::mutex> lock(mutex);
  Copy& copy = copies[level.settings];
  if (!copy.guest) copy.guest = rex::system::kernel_memory()->SystemHeapAlloc(kSize + 4);
  if (!copy.guest) return 0;
  if (copy.id != level.id) {
    copy.id = level.id;
    copy.target = DrawCareerTarget(ctx, base, level);
  }
  std::memcpy(base + copy.guest, base + level.settings, kSize);
  if (copy.target > 0) {
    StoreBe32(base, copy.guest + kSize, uint32_t(copy.target));
    StoreBe32(base, copy.guest + 0x14, copy.guest + kSize);
    StoreBe32(base, copy.guest + 0x18, 1);
  }
  if (!LoadBe32(base, copy.guest + 0x20)) {
    ForEachEvent(base, LoadBe32(base, level.settings), [&](uint32_t, const GameEvent& e) {
      if (e.career) return true;
      StoreBe32(base, copy.guest + 0x1C, LoadBe32(base, e.settings[0] + 0x1C));
      StoreBe32(base, copy.guest + 0x20, 1);
      return true;
    });
  }
  return copy.guest;
}

}  // namespace

// "NORMAL", or "NORMAL 2" for the second event of that sort on the route.
uint32_t LevelNameText(PPCContext& ctx, uint8_t* base, uint32_t which) {
  ctx.r4.u64 = kIdsLevels[which % kLevelNames];
  __imp__sub_8289B1D0(ctx, base);
  const uint32_t game = ctx.r3.u32, number = which / kLevelNames + 1;
  std::u16string text = ReadGuestText(base, game);
  if (text.empty() || number < 2) return game;
  std::lock_guard<std::mutex> lock(g_text_mutex);
  static uint32_t guest[kLevelNames * kLevelNumbers] = {};
  if (!guest[which])
    guest[which] = rex::system::kernel_memory()->SystemHeapAlloc(kHiddenWeatherChars * 2);
  if (!guest[which]) return game;
  text += u' ';
  text += char16_t(u'0' + number);
  for (size_t i = 0; i <= text.size(); ++i) {
    const char16_t c = i < text.size() ? text[i] : u'\0';
    base[guest[which] + 2 * i] = uint8_t(c >> 8);
    base[guest[which] + 2 * i + 1] = uint8_t(c & 0xFF);
  }
  return guest[which];
}
std::string ObjectiveLevelsLua(const uint8_t* base) {
  const uint32_t mode = LoadBe32(base, kLobbyMode);
  std::string lua = "{", log;
  for (const uint32_t route : HiddenModeRoutes(base, mode)) {
    const std::vector<EventLevel> levels = EventLevels(base, mode, route);
    lua += fmt::format("[{}]={{", route);
    for (const EventLevel& l : levels)
      lua += fmt::format("{},", kLevelNameBase + (l.number - 1) * kLevelNames + l.name);
    lua += "},";
    log += fmt::format(" {}:{}", route, levels.size());
  }
  REXLOG_INFO("PGR4 menu: custom race mode {}: levels by route{}", mode, log);
  return lua + "}";
}

bool ObjectiveModeChosen(const uint8_t* base) {
  return REXCVAR_GET(pgr4_menu_hidden_modes) && REXCVAR_GET(pgr4_menu_mode_objectives) &&
         LoadBe32(base, kGameMode) == kCustomRace && IsHiddenMode(LoadBe32(base, kLobbyMode));
}
// ONE ON ONE's opponent and OVERTAKE's cars; the other modes' events are for the player alone.
bool ObjectiveOwnCars(const uint8_t* base) {
  const uint32_t mode = LoadBe32(base, kLobbyMode);
  return mode == kOneOnOne || mode == kOvertake;
}
std::pair<uint32_t, uint32_t> ObjectiveVehicles(const uint8_t* base) {
  if (!REXCVAR_GET(pgr4_menu_mode_class) || !ObjectiveModeChosen(base)) return {0, kCarsAndBikes};
  const EventLevel level = ChosenLevel(base);
  return {level.vehicle_class, level.vehicle_type};
}
bool ObjectiveRaceRunning(const uint8_t* base) {
  return g_objective_race.settings && LoadBe32(base, kGameMode) == kCustomRace &&
         LoadBe32(base, kRaceMode) == g_objective_race.mode;
}
// A player's race state, 100 bytes at 0x82B5E0AC: bit 0x80 set by the mode when its target is
// reached, +4 the position (0 the first).
bool ObjectiveReached(const uint8_t* base) {
  const uint32_t players = std::clamp(LoadBe32(base, kRaceViews), 1u, 4u);
  for (uint32_t p = 0; p < players; ++p) {
    const uint32_t state = 0x82B5E0AC + p * 100;
    if (g_objective_race.mode == kOneOnOne ? LoadBe32(base, state + 4) == 0
                                           : (base[state] & 0x80) != 0)
      return true;
  }
  return false;
}
REX_EXTERN(sub_8252B308);  // (lobby, count): AI added or taken out to have that many
void SetLobbyOpponents(PPCContext& ctx, uint8_t* base, uint32_t count) {
  const PPCContext saved = ctx;
  ctx.r3.u64 = 0x82B5DD40;  // the lobby
  ctx.r4.u64 = std::min(count, 7u);
  sub_8252B308(ctx, base);
  ctx = saved;
}
// The number of AI, the lobby's being of the mode that was chosen before.
void SyncObjectiveOpponents(PPCContext& ctx, uint8_t* base, bool chosen) {
  ObjectiveLevel& o = g_objective_level;
  const uint32_t mode = LoadBe32(base, kLobbyMode);
  if (!REXCVAR_GET(pgr4_menu_mode_opponents) ||
      (chosen == o.active && (!chosen || mode == o.mode)))
    return;
  const uint32_t before = LobbyOpponents(base);
  (o.active ? o.event_opponents : o.opponents) = before;
  if (chosen && mode != o.mode) {
    o.mode = mode;
    o.event_opponents = 0;
  }
  const uint32_t wanted = chosen ? o.event_opponents : o.opponents;
  if (wanted != before) SetLobbyOpponents(ctx, base, wanted);
  const uint32_t after = LobbyOpponents(base);
  REXLOG_INFO("PGR4 menu: custom race mode {}: AI {} -> {} ({}; {} in the player's own race){}", mode,
              before, after, chosen ? "a game's event" : "the player's own", o.opponents,
              after == wanted ? "" : fmt::format(", FAULT: {} wanted", wanted));
}
void SyncObjectiveLevel(PPCContext& ctx, uint8_t* base) {
  ObjectiveLevel& o = g_objective_level;
  if (LoadBe32(base, kGameMode) != kCustomRace) return;
  const bool chosen = ObjectiveModeChosen(base);
  SyncObjectiveOpponents(ctx, base, chosen);
  if (chosen == o.active) return;
  o.active = chosen;
  if (chosen) {
    o.laps = LoadBe32(base, kLobbyLaps);
    o.reverse = LoadBe32(base, kLobbyReverse);
    StoreBe32(base, kLobbyLaps, o.level + 1);
    StoreBe32(base, kLobbyReverse, 0);
  } else {
    o.level = LoadBe32(base, kLobbyLaps) - 1;
    StoreBe32(base, kLobbyLaps, o.laps);
    StoreBe32(base, kLobbyReverse, o.reverse);
  }
}

// The vehicles (0x82B584B4, count 0x82B584BC): +4 the id, +0xC cat and mouse's only, +0x1C the type
// (0 car, 1 bike), +0x24 the class, +0x70 the pack that has it (0: the game's disc).
namespace {
uint32_t VehicleRecord(const uint8_t* base, uint32_t id) {
  const uint32_t records = LoadBe32(base, 0x82B584B4), count = LoadBe32(base, 0x82B584BC);
  for (uint32_t i = 0; records && i < count && i < 4096; ++i) {
    const uint32_t v = LoadBe32(base, records + i * 4);
    if (v && LoadBe32(base, v + 4) == id) return v;
  }
  return 0;
}
uint32_t VehicleClass(const uint8_t* base, uint32_t vehicle) {
  const uint32_t c = vehicle ? ReferencedRecord(base, vehicle + 0x24) : 0;
  return c ? LoadBe32(base, c + 4) : 0;
}
bool VehicleAllowed(const uint8_t* base, uint32_t vehicle, uint32_t wanted_class, uint32_t type) {
  return vehicle && VehicleClass(base, vehicle) == wanted_class &&
         (type == kCarsAndBikes || LoadBe32(base, vehicle + 0x1C) == type);
}
// The class's vehicles of the game's disc, in the order of the game's list by performance
// (0x82B58938; sub_825C40E0).
std::vector<uint32_t> ClassVehicles(const uint8_t* base, uint32_t wanted_class, uint32_t type) {
  std::vector<uint32_t> list;
  const uint32_t records = LoadBe32(base, 0x82B584B4), count = LoadBe32(base, 0x82B584BC),
                 order = LoadBe32(base, 0x82B58938);
  for (uint32_t i = 0; records && order && i < count && i < 4096; ++i) {
    const uint32_t index = LoadBe32(base, order + i * 4);
    const uint32_t v = index < count ? LoadBe32(base, records + index * 4) : 0;
    if (!VehicleAllowed(base, v, wanted_class, type) || base[v + 0xC] || LoadBe32(base, v + 0x70) ||
        LoadBe32(base, v + 4) == 7004)  // sub_825C40E0 asks for its own unlock
      continue;
    list.push_back(v);
  }
  return list;
}
}  // namespace

// sub_8252B630(lobby): when the lobby opens, the cars (or the bikes) that LockToVehicleType leaves
// out are changed, players' and AI's alike, for one car (or one bike) of the game's in its first
// colour. The same here for the class of the event: a player has the first of the class's list, a
// car for a car and a bike for a bike when there is one; an AI one of them at random, as the game
// draws the AI's cars in the player's class (sub_8252B308).
REX_EXTERN(__imp__sub_8252B630);
REX_HOOK_RAW(sub_8252B630) {
  __imp__sub_8252B630(ctx, base);
  const auto [wanted, type] = ObjectiveVehicles(base);
  if (!wanted) return;
  const PPCContext saved = ctx;
  const std::vector<uint32_t> list = ClassVehicles(base, wanted, type);
  std::string changes;
  for (uint32_t i = 0; i < 8 && !list.empty(); ++i) {
    const uint32_t state = LoadBe32(base, kLobbyStates + i * kLobbySlotSize);
    if (state != 2 && state != 4) continue;
    uint8_t* car = base + kLobbyStates + i * kLobbySlotSize + 0x30;  // a half word, then the colour
    const uint32_t id = uint32_t(car[0]) << 8 | car[1], vehicle = VehicleRecord(base, id);
    if (VehicleAllowed(base, vehicle, wanted, type)) continue;
    uint32_t chosen = list[0];
    if (state == 4) {
      sub_828D9A38(ctx, base);
      chosen = list[ctx.r3.u32 % list.size()];
      ctx = saved;
    } else if (vehicle) {
      for (const uint32_t v : list) {
        if (LoadBe32(base, v + 0x1C) != LoadBe32(base, vehicle + 0x1C)) continue;
        chosen = v;
        break;
      }
    }
    const uint32_t chosen_id = LoadBe32(base, chosen + 4);
    car[0] = uint8_t(chosen_id >> 8);
    car[1] = uint8_t(chosen_id);
    car[2] = 0;
    changes += fmt::format(" [{}: {} {} class {} -> {}]", i, state == 4 ? "AI" : "player", id,
                           VehicleClass(base, vehicle), chosen_id);
  }
  REXLOG_INFO("PGR4 menu: the lobby's vehicles for class {} type {} ({} in its list):{}", wanted,
              type, list.size(), changes.empty() ? " unchanged" : changes);
}

// The guest text of one of our objective ids. The targets are worded by the modes themselves:
// +0x4C (object, target, 1) the short text, at object + 0x4E ("12 Kudos Stars", a time, a speed),
// +0x58 (object, settings) the sentence, at object + 0x1DE.
uint32_t ObjectiveText(PPCContext& ctx, uint8_t* base, uint32_t which) {
  const PPCContext saved = ctx;
  const auto game_text = [&](uint32_t id) {
    ctx = saved;
    ctx.r4.u64 = id;
    __imp__sub_8289B1D0(ctx, base);
    const uint32_t addr = ctx.r3.u32;
    ctx = saved;
    return addr;
  };
  if (which == kObjectiveFinished || which == kObjectiveTimedOut) {
    const uint32_t plain = which == kObjectiveFinished ? kIdsFinished : kIdsTimeout;
    // ONE ON ONE against the other player: one of the two has won.
    const bool both = g_objective_race.mode == kOneOnOne && LoadBe32(base, kRaceViews) > 1;
    return game_text(!ObjectiveRaceRunning(base) || both ? plain
                     : ObjectiveReached(base)            ? kIdsTargetCompleted
                     : which == kObjectiveTimedOut       ? kIdsTimeout
                                                         : kIdsFailed);
  }
  std::u16string text;
  if (which == kObjectiveMenu && ObjectiveModeChosen(base)) {
    const uint32_t mode = LoadBe32(base, kLobbyMode);
    const EventLevel level = ChosenLevel(base);
    const uint32_t settings = LevelSettings(ctx, base, level);
    ctx = saved;
    text = ReadGuestText(
        base, LevelNameText(ctx, base, (level.number - 1) * kLevelNames + level.name));
    ctx = saved;
    const uint32_t object = settings ? ModeObject(ctx, base, mode) : 0;
    if (object && mode != kOneOnOne) {
      const uint32_t target = LoadBe32(base, LoadBe32(base, settings + 0x14));
      // CONE ATTACK words its own count (+0x898), not the target given.
      const uint32_t count = LoadBe32(base, object + 0x898);
      if (mode == kConeAttack) StoreBe32(base, object + 0x898, target);
      // BREAKTHROUGH words its checkpoints in its own race only (sub_8252E068), else the number.
      const uint32_t race_mode = LoadBe32(base, kRaceMode);
      StoreBe32(base, kRaceMode, mode);
      CallMode(ctx, base, object, 0x4C, target, 1);
      StoreBe32(base, kRaceMode, race_mode);
      if (mode == kConeAttack) StoreBe32(base, object + 0x898, count);
      text += u" - " + ReadGuestText(base, object + 0x4E, 199);
    }
  } else if (which == kObjectivePreRace && ObjectiveRaceRunning(base)) {
    CallMode(ctx, base, g_objective_race.object, 0x58, g_objective_race.settings, 0);
    text = ReadGuestText(base, g_objective_race.object + 0x1DE, 199);
  }
  if (text.empty()) return game_text(kIdsNoText);
  constexpr uint32_t kChars = 256;
  static uint32_t guest[kObjectiveTexts] = {};
  static std::u16string shown[kObjectiveTexts];
  if (!guest[which])
    guest[which] = rex::system::kernel_memory()->SystemHeapAlloc(kChars * 2);
  if (!guest[which]) return game_text(kIdsNoText);
  if (text.size() >= kChars) text.resize(kChars - 1);
  if (shown[which] != text) {
    shown[which] = text;
    for (size_t i = 0; i <= text.size(); ++i) {
      const char16_t c = i < text.size() ? text[i] : u'\0';
      base[guest[which] + 2 * i] = uint8_t(c >> 8);
      base[guest[which] + 2 * i + 1] = uint8_t(c & 0xFF);
    }
    if (!REXCVAR_GET(pgr4_native_capture_dir).empty())
      REXLOG_INFO("PGR4 objective text {}: \"{}\"", which, Ascii(text));
  }
  ctx = saved;
  return guest[which];
}

// Local change (20/12/2026, Tazz: the vehicle and the choices forgotten in the menus). The custom
// race on one's own. CUSTOM RACE in SinglePlayerMenu.lua reads the options back from the profile
// (sub_825E02B8 -> sub_82529880: 0x48 bytes copied to the lobby's +8, the mode in them always
// STREET RACE), empties the lobby and adds the player (Lobby.AddPrimaryPlayer, sub_825E7F90) with
// the vehicle written in its constructor, 1039, a Ferrari Enzo (sub_82529380). Neither the vehicle,
// the mode nor the number of AI is kept anywhere, and the options reach the disk only with the
// game's next save. Ours are read from the lobby at each of its screens and at the race's start,
// and written in the profile's folder; they are put back once the player is added, when the modes'
// screen loads: the mode, the options (sub_82529210's fourteen, lobby +0x10 to +0x44), the
// player's vehicle and paint (slot +0x30 and +0x32, as sub_8260F688 writes the vehicle chosen) and
// the AI (sub_8252B308, as PlayTime.SetPlayTimeVars adds them). Only from SinglePlayerMenu.lua and
// with one player in the lobby: split screen, system link and LIVE keep the game's.
namespace {
constexpr uint32_t kLobby = 0x82B5DD40, kLobbyOptions = kLobby + 0x10, kLobbyOptionCount = 14;
constexpr uint32_t kOptionLaps = 2, kOptionReverse = 3;  // kLobbyLaps, kLobbyReverse
struct CustomRaceMemory {
  uint32_t mode = 0, level = 0, vehicle = 0, paint = 0;
  uint32_t opponents = 0, event_opponents = 0;  // the player's own race's, a mode of ours's
  std::array<uint32_t, kLobbyOptionCount> options{};
  bool operator==(const CustomRaceMemory&) const = default;
} g_custom_race;
// Read from the disk; the player alone's menu was the last of the two; the player just added.
bool g_custom_race_read = false, g_custom_race_solo = false, g_custom_race_entered = false;

std::filesystem::path CustomRacePath() {
  auto* kernel = rex::system::kernel_state();
  auto* runtime = rex::Runtime::instance();
  if (!kernel || !kernel->user_profile() || !runtime || runtime->user_data_root().empty())
    return {};
  return runtime->user_data_root() /
         fmt::format("{:016X}", uint64_t(kernel->user_profile()->xuid())) / "pgr4_custom_race.txt";
}
// One line: the format's number, mode, level, vehicle, paint, the opponents (1: one number, always
// taken as the player's own race's; 2: the mode of ours's after it), then the options.
void ReadCustomRace() {
  if (std::exchange(g_custom_race_read, true)) return;
  std::ifstream file(CustomRacePath());
  uint32_t version = 0;
  CustomRaceMemory m;
  if (!(file >> version) || (version != 1 && version != 2)) return;
  file >> m.mode >> m.level >> m.vehicle >> m.paint >> m.opponents;
  if (version == 2) file >> m.event_opponents;
  for (uint32_t& o : m.options) file >> o;
  if (file) g_custom_race = m;
}
std::string CustomRaceText(const CustomRaceMemory& m) {
  std::string options;
  for (const uint32_t o : m.options) options += fmt::format(" {}", o);
  return fmt::format("mode {} level {} vehicle {} paint {} opponents {} event's {} options{}",
                     m.mode, m.level, m.vehicle, m.paint, m.opponents, m.event_opponents, options);
}
// The lobby as it is, when it is one player's custom race.
bool LobbyCustomRace(const uint8_t* base, CustomRaceMemory& m) {
  if (!g_custom_race_solo || LoadBe32(base, kGameMode) != kCustomRace) return false;
  uint32_t players = 0;
  m = {};
  for (uint32_t i = 0; i < 8; ++i) {
    const uint32_t slot = kLobbyStates + i * kLobbySlotSize, state = LoadBe32(base, slot);
    if (state != 0 && state != 4) ++players;
    if (state != 2) continue;
    m.vehicle = uint32_t(base[slot + 0x30]) << 8 | base[slot + 0x31];
    m.paint = base[slot + 0x32];
  }
  if (players != 1 || !m.vehicle) return false;
  m.mode = LoadBe32(base, kLobbyMode);
  for (uint32_t i = 0; i < kLobbyOptionCount; ++i)
    m.options[i] = LoadBe32(base, kLobbyOptions + 4 * i);
  // While a mode of ours is chosen, the lobby's laps are its level: the player's own are kept.
  const ObjectiveLevel& o = g_objective_level;
  m.opponents = LobbyOpponents(base);
  if (REXCVAR_GET(pgr4_menu_mode_opponents)) {
    if (o.mode == m.mode) m.event_opponents = o.active ? m.opponents : o.event_opponents;
    if (o.active) m.opponents = o.opponents;
  }
  m.level = o.active ? m.options[kOptionLaps] - 1 : o.level;
  if (o.active) {
    m.options[kOptionLaps] = o.laps;
    m.options[kOptionReverse] = o.reverse;
  }
  return true;
}

void StoreCustomRace(const uint8_t* base, const std::string& when) {
  CustomRaceMemory m;
  // Not between the player added with the game's vehicle and ours put back.
  if (!REXCVAR_GET(pgr4_menu_custom_race_memory) || g_custom_race_entered ||
      !LobbyCustomRace(base, m))
    return;
  ReadCustomRace();
  if (m == g_custom_race) return;
  g_custom_race = m;
  const std::filesystem::path path = CustomRacePath();
  if (path.empty()) return;
  std::error_code error;
  std::filesystem::create_directories(path.parent_path(), error);
  std::ofstream file(path, std::ios::trunc);
  file << "2 " << m.mode << ' ' << m.level << ' ' << m.vehicle << ' ' << m.paint << ' '
       << m.opponents << ' ' << m.event_opponents;
  for (const uint32_t o : m.options) file << ' ' << o;
  file << '\n';
  file.close();
  REXLOG_INFO("PGR4 menu: custom race kept at {}: {}{}", when, CustomRaceText(m),
              file ? "" : ", FAULT: not written");
}
}  // namespace

REX_EXTERN(__imp__sub_825E7F90);  // Lobby.AddPrimaryPlayer()
REX_HOOK_RAW(sub_825E7F90) {
  __imp__sub_825E7F90(ctx, base);
  g_custom_race_entered = g_custom_race_solo && LoadBe32(base, kGameMode) == kCustomRace;
  // The menus empty the lobby just before: none of an earlier custom race's AI comes back.
  g_objective_level.opponents = g_objective_level.event_opponents = 0;
}

namespace {
void RestoreCustomRace(PPCContext& ctx, uint8_t* base) {
  if (!std::exchange(g_custom_race_entered, false) || !REXCVAR_GET(pgr4_menu_custom_race_memory))
    return;
  ReadCustomRace();
  CustomRaceMemory now;
  const CustomRaceMemory& m = g_custom_race;
  if (!m.vehicle || !LobbyCustomRace(base, now)) return;
  const std::string before = CustomRaceText(now);
  // A mode of ours only while the CHEATS menu's line has them listed.
  const bool listed = m.mode == 1012 || m.mode == 1006 ||  // STREET RACE, ELIMINATION
                      (IsHiddenMode(m.mode) && REXCVAR_GET(pgr4_menu_hidden_modes));
  if (listed) StoreBe32(base, kLobbyMode, m.mode);
  for (uint32_t i = 0; i < kLobbyOptionCount; ++i)
    StoreBe32(base, kLobbyOptions + 4 * i, m.options[i]);
  g_objective_level.active = false;  // the laps just put back are the player's
  g_objective_level.level = m.level;
  g_objective_level.mode = m.mode;
  g_objective_level.event_opponents = m.event_opponents;
  const bool vehicle = VehicleRecord(base, m.vehicle) != 0;  // no more with a pack taken out
  for (uint32_t i = 0; vehicle && i < 8; ++i) {
    const uint32_t slot = kLobbyStates + i * kLobbySlotSize;
    if (LoadBe32(base, slot) != 2) continue;
    base[slot + 0x30] = uint8_t(m.vehicle >> 8);
    base[slot + 0x31] = uint8_t(m.vehicle);
    base[slot + 0x32] = uint8_t(m.paint);
  }
  SetLobbyOpponents(ctx, base, m.opponents);
  LobbyCustomRace(base, now);
  REXLOG_INFO("PGR4 menu: custom race put back: {} -> {}{}", before, CustomRaceText(now),
              now == m              ? ""
              : !listed || !vehicle ? " (mode or vehicle not available)"
                                    : ", FAULT: not as kept: " + CustomRaceText(m));
}
}  // namespace

// The loading of the custom race's screens, before ours are made.
void CustomRaceScreen(PPCContext& ctx, uint8_t* base, const std::string& name) {
  if (EndsWithNoCase(name, "Intro\\MultiPlayerMenu.lua")) g_custom_race_solo = false;
  if (EndsWithNoCase(name, "Intro\\SinglePlayerMenu.lua") ||
      EndsWithNoCase(name, "PlayTime\\ChooseRaceMode.lua") ||
      EndsWithNoCase(name, "PlayTime\\ChooseOptions.lua") ||
      EndsWithNoCase(name, "PlayTime\\SinglePlayerLobby.lua"))
    StoreCustomRace(base, name);
  if (EndsWithNoCase(name, "Intro\\SinglePlayerMenu.lua")) g_custom_race_solo = true;
  if (EndsWithNoCase(name, "PlayTime\\ChooseRaceMode.lua")) RestoreCustomRace(ctx, base);
}

// sub_82579B20: the lobby's START, its settings copied to the race's (0x82B5E380) and the mode set
// up by its function +0x20 with no event (object, 0, 0): no target, no time limit. For the modes
// added to the menu, that function is called again as PGR Arcade calls it (sub_825658C8), with the
// settings of the game's event on that route at the level chosen: (object, settings, 1), the laps
// being the settings' own. It takes the targets and the time limit, and fills the race's cars from
// the event's, the first of them in the player's place, adding each to the cars' count (from 0, as
// PGR Arcade leaves it); PGR Arcade then writes the player's car back over it, as here, leaving its
// place on the grid. The way round is the event's, given as the lobby's own for the call.
REX_HOOK_RAW(sub_82579B20) {
  SyncObjectiveLevel(ctx, base);
  StoreCustomRace(base, "the race's start");
  g_objective_race = {};
  const uint32_t mode = LoadBe32(base, kLobbyMode), lobby_reverse = LoadBe32(base, kLobbyReverse);
  const bool wanted = ObjectiveModeChosen(base);
  EventLevel event;
  if (wanted) event = ChosenLevel(base);
  const uint32_t settings = LevelSettings(ctx, base, event);
  const bool reverse = event.reverse && REXCVAR_GET(pgr4_menu_event_reverse);
  if (settings) StoreBe32(base, kLobbyReverse, reverse);
  const uint32_t event_cars = settings ? LoadBe32(base, settings + 0x20) : 0;
  // An event with opponents takes the cars' places: none of the lobby's AI.
  std::vector<uint32_t> hidden;
  for (uint32_t i = 1; event_cars > 1 && i < 8; ++i) {
    const uint32_t state = kLobbyStates + i * kLobbySlotSize;
    if (LoadBe32(base, state) != 4) continue;
    hidden.push_back(state);
    StoreBe32(base, state, 0);
  }
  __imp__sub_82579B20(ctx, base);
  for (const uint32_t state : hidden) StoreBe32(base, state, 4);
  StoreBe32(base, kLobbyReverse, lobby_reverse);
  const PPCContext saved = ctx;

  const uint32_t object = ModeObject(ctx, base, mode);
  if (settings && object) {
    const uint32_t views = LoadBe32(base, kRaceViews), cars = LoadBe32(base, kRaceCars);
    const std::vector<uint8_t> slots(base + kRaceSlots, base + kRaceSlots + 8 * kRaceSlotSize);
    StoreBe32(base, kRaceCars, 0);
    CallMode(ctx, base, object, 0x20, settings, 1);
    StoreBe32(base, kRaceLaps, LoadBe32(base, settings + 4));
    const auto put_back = [&](uint32_t slot, uint32_t from, uint32_t to) {
      std::copy_n(slots.data() + slot * kRaceSlotSize + from, to - from,
                  base + kRaceSlots + slot * kRaceSlotSize + from);
    };
    // The player's slot: the event's target (+0x58) stays, and with opponents its place on the
    // grid (+0x44, a byte, and +0x48 to +0x4F).
    const bool lobby_cars = event_cars == 1 || (mode == kOneOnOne && views > 1);
    put_back(0, 0, lobby_cars ? 0x58 : 0x44);
    if (!lobby_cars) {
      put_back(0, 0x45, 0x48);
      put_back(0, 0x50, 0x58);
    }
    put_back(0, 0x5C, kRaceSlotSize);
    if (lobby_cars) {
      for (uint32_t i = 1; i < 8; ++i) put_back(i, 0, kRaceSlotSize);
      StoreBe32(base, kRaceCars, cars);
    } else {
      // Split screen: the other players in the places of the first opponents.
      for (uint32_t i = 1; i < std::clamp(views, 1u, 4u); ++i) {
        put_back(i, 0, 0x44);
        put_back(i, 0x50, kRaceSlotSize);
      }
    }
    g_objective_race = {mode, settings, object};
  }
  ctx = saved;
  if (REXCVAR_GET(pgr4_native_capture_dir).empty()) return;
  std::string targets, grid, faults;
  const uint32_t race_cars = LoadBe32(base, kRaceCars), race_views = LoadBe32(base, kRaceViews);
  const auto [wanted_class, wanted_type] = ObjectiveVehicles(base);
  if (settings && object && event_cars > 1 && !(mode == kOneOnOne && race_views > 1) &&
      race_cars != event_cars)
    faults += fmt::format(", FAULT: {} cars, the event has {}", race_cars, event_cars);
  if (settings && (base[0x82B5E390] != 0) != reverse) faults += ", FAULT: the other way round";
  for (uint32_t i = 0; settings && i < LoadBe32(base, settings + 0x18) && i < 8; ++i)
    targets += fmt::format("{}{}", i ? "," : "",
                           int32_t(LoadBe32(base, LoadBe32(base, settings + 0x14) + i * 4)));
  for (uint32_t i = 0; i < LoadBe32(base, kRaceCars) && i < 8; ++i) {
    const uint32_t slot = kRaceSlots + i * kRaceSlotSize;
    const uint32_t vehicle = VehicleRecord(base, LoadBe32(base, slot + 0x28));
    if (wanted_class && i < race_views &&
        !VehicleAllowed(base, vehicle, wanted_class, wanted_type))
      faults += fmt::format(", FAULT: player {}'s vehicle out of class {}", i, wanted_class);
    grid += fmt::format(" [{}: car {} class {} state {} place {} {:.0f} target {}]", i,
                        LoadBe32(base, slot + 0x28), VehicleClass(base, vehicle),
                        LoadBe32(base, slot + 0x40),
                        int32_t(int8_t(base[slot + 0x44])),
                        std::bit_cast<float>(LoadBe32(base, slot + 0x4C)),
                        int32_t(LoadBe32(base, slot + 0x58)));
  }
  REXLOG_INFO("PGR4 custom race start: mode {} city {} route {} reverse {} laps {} weather {} "
              "script {} cars {} views {}, mode's object {:#x} time limit {}",
              LoadBe32(base, kRaceMode), LoadBe32(base, 0x82B5E388), LoadBe32(base, 0x82B5E38C),
              uint32_t(base[0x82B5E390]), int32_t(LoadBe32(base, kRaceLaps)),
              LoadBe32(base, 0x82B5EDA0), int32_t(LoadBe32(base, 0x82B5EDD0)),
              LoadBe32(base, kRaceCars), LoadBe32(base, kRaceViews), object,
              object ? int32_t(LoadBe32(base, object + 0x820)) : 0);
  if (wanted)
    REXLOG_INFO("PGR4 custom race objective: {} event {} class {} type {} level {} ({} {}) reverse "
                "{} targets {} time {} laps {} cars {}{}{}{}",
                event.career ? "career" : "medal", event.id, event.vehicle_class,
                event.vehicle_type, LoadBe32(base, kLobbyLaps), event.name, event.number, reverse,
                targets, settings ? int32_t(LoadBe32(base, settings + 8)) : 0,
                settings ? int32_t(LoadBe32(base, settings + 4)) : 0, event_cars, grid,
                targets.empty() || !object ? ", FAULT: no objective" : "", faults);
}

// ---------------------------------------------------------------------------------------------
// Local change (20/12/2026, Tazz: the hidden modes from « un choix du menu cheat [...] sur off par
// défaut »). OPTIONS > CHEATS (Options\Cheats.lua) is one list, "0.CHEAT.LIST", that
// UIButtons.FillLeaderboard makes again at its opening and after each X. Its filling (sub_825B21F8,
// 0x825B2DF4) writes a row's four columns as wide texts (sub_82899B38: the number, the name, ON or
// OFF, the mark ~~ON~~ or ~~OFF~~) and ends the row with the value UIButtons.GetSelection gives
// (sub_82899F28). Cheat 0 is left out of it, so its one row is TV CAMERAS, value 1. Ours is written
// after it the same way. X hands the row's value to Profile.ToggleCheat (sub_825E56D0), which keeps
// five bytes in the profile, 0 to 4: ours has its own value and is kept in pgr4.toml, the profile
// untouched.
namespace {
constexpr uint32_t kCheatEventsValue = 100, kLastGameCheat = 1;
constexpr uint32_t kLocManager = 0x82CA178C;  // sub_8289B1D0's, as sub_828814C0 gives it
constexpr uint32_t kIdsOn = 0xDB82A124, kIdsOff = 0x683C87D0;    // IDS_ON, IDS_OFF
constexpr uint32_t kMarkOn = 0x821DF39C, kMarkOff = 0x821DF3AC;  // ~~ON~~, ~~OFF~~
}  // namespace
REX_EXTERN(__imp__sub_82899F28);  // (list, value, 1): the row ends
REX_EXTERN(sub_82899B38);         // (list, column, 0, text, -1, 0): a column of the row
REX_HOOK_RAW(sub_82899F28) {
  const uint32_t list = ctx.r3.u32, value = ctx.r4.u32;
  const PPCContext row = ctx;
  __imp__sub_82899F28(ctx, base);
  constexpr char kName[] = "0.CHEAT.LIST";
  if (value != kLastGameCheat || !REXCVAR_GET(pgr4_menu_events_cheat) ||
      std::memcmp(base + list + 0x90D0, kName, sizeof(kName)) != 0)
    return;
  const PPCContext after = ctx;
  const bool on = REXCVAR_GET(pgr4_menu_hidden_modes);
  ctx = row;
  ctx.r3.u64 = kLocManager;
  ctx.r4.u64 = on ? kIdsOn : kIdsOff;
  __imp__sub_8289B1D0(ctx, base);
  const uint32_t columns[] = {GuestText(g_lang, kCheatNumber), GuestText(g_lang, kCheatEvents),
                              ctx.r3.u32, on ? kMarkOn : kMarkOff};
  for (uint32_t i = 0; i < std::size(columns); ++i) {
    if (!columns[i]) continue;
    ctx = row;
    ctx.r3.u64 = list;
    ctx.r4.u64 = i;
    ctx.r5.u64 = 0;
    ctx.r6.u64 = columns[i];
    ctx.r7.s64 = -1;
    ctx.r8.u64 = 0;
    sub_82899B38(ctx, base);
  }
  ctx = row;
  ctx.r3.u64 = list;
  ctx.r4.u64 = kCheatEventsValue;
  ctx.r5.u64 = 1;
  __imp__sub_82899F28(ctx, base);
  ctx = after;
  REXLOG_INFO("PGR4 menu: the CHEATS list: the game's events in the custom race {}, {} rows",
              on ? "on" : "off", LoadBe32(base, list + 0x3CDC));
}

REX_EXTERN(__imp__sub_825E56D0);  // Profile.ToggleCheat(value)
REX_EXTERN(sub_82506638);         // lua_pushboolean(L, b)
REX_HOOK_RAW(sub_825E56D0) {
  const uint32_t L = ctx.r3.u32;
  if (LuaNumber(ctx, base, L, 1) != double(kCheatEventsValue)) {
    __imp__sub_825E56D0(ctx, base);
    return;
  }
  const bool on = !REXCVAR_GET(pgr4_menu_hidden_modes);
  REXCVAR_SET(pgr4_menu_hidden_modes, on);
  Pgr4SaveMenuSwitch("pgr4_menu_hidden_modes", on);
  REXLOG_INFO("PGR4 menu: the CHEATS list: the game's events in the custom race turned {}",
              on ? "on" : "off");
  ctx.r3.u64 = L;
  ctx.r4.u64 = on ? 1 : 0;
  sub_82506638(ctx, base);
  ctx.r3.u64 = 1;
}
