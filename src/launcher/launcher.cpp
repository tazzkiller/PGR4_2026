// PGR4Launcher: the PC release's launcher, beside pgr4.exe. Drawn with Direct2D in the style of
// the game's front end (light backdrop, heavy italic type, PGR red, slanted selection bar), driven
// by mouse, keyboard or an Xbox controller.
//
// Local change (27/12/2026): the player's online account too (src/online/account.h).
//
// It checks what the game needs (its files, Title Update 2, the Visual C++ runtime, the graphics
// card), sets the game folder, the title update, the language and the system link network in
// pgr4.toml beside the executables (game_data_root, update_data_root, content_root, user_language,
// net_lan_ip: pgr4.exe reads them the same when started on its own), and starts pgr4.exe.

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <windowsx.h>
#include <tlhelp32.h>

#include <d2d1.h>
#include <d3d12.h>
#include <dwmapi.h>
#include <dwrite.h>
#include <dxgi1_6.h>
#include <iphlpapi.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shobjidl.h>
#include <wincodec.h>
#include <winhttp.h>
#include <bcrypt.h>
#include <d3dkmthk.h>  // local change (28/12/2026): HardwareScheduling
#include <wrl/client.h>
#include <xinput.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cwctype>
#include <memory>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <unordered_set>
#include <vector>

#include <SDL3/SDL.h>
#include <rex/filesystem/disc_image.h>  // local change (28/12/2026): the game's own reader
#include <xess_fg/xefg_swapchain_d3d12.h>  // local change (28/12/2026): XessFrames

#include "hd_pack.h"  // local change (28/12/2026)
#include "radio_files.h"  // local change (28/12/2026): MY RADIOS
#include "wheel_input.h"  // local change (30/12/2026): the racing wheels, as the game reads them
#include "../../pgr4-native/src/native/mfg_unlock/dlssg_provider_policy.h"
#include "../../pgr4-native/src/native/mfg_unlock/universal_wrapper_profile.h"
#include "online/account.h"   // local change (27/12/2026): the online account
#include "online/friends.h"
#include "online/boards.h"
#include "online/levels.h"
#include "online/letters.h"
#include "pgr4_online_ids.h"  // made by CMakeLists.txt (PGR4_ONLINE_IDS_DIR)

// Local change (05/12/2026): stb_image's zlib decoder inflates the release's zip (the update's);
// static, its image loaders left out.
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-function"
#define STB_IMAGE_STATIC
#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#define STBI_NO_LINEAR
#define STBI_NO_HDR
#include <stb_image.h>
#pragma clang diagnostic pop

using Microsoft::WRL::ComPtr;
namespace fs = std::filesystem;

namespace {

// ---------------------------------------------------------------------------------------------
// Texts, in the game's 13 languages: the one chosen on the LANGUAGE row (at first Windows'
// display language).

enum Str {
  kPlay,
  kPlayHelp,
  kPlayBlocked,
  kGameDir,
  kGameDirHelp,
  kUpdate,
  kUpdateHelp,
  kLanguage,
  kLanguageHelp,
  kNetwork,
  kNetworkHelp,
  kAuto,
  kQuit,
  kQuitHelp,
  kVcRedist,
  kVcRedistHelp,
  kChecks,
  kCheckGame,
  kCheckUpdate,
  kCheckVc,
  kCheckGpu,
  kNotSet,
  kFound,
  kMissing,
  kTuExtracted,
  kTuPackage,
  kTuWrong,
  kVcOk,
  kVcMissing,
  kDlss,
  kFsr,
  kNoGpu,
  kSelect,
  kBack,
  kPickGame,
  kPickUpdate,
  kNoXex,
  kNoTu,
  kLaunchFail,
  kLaunchHint,
  kName,
  kNameHelp,
  kNameInvalid,
  kGameWrong,
  kTuBuiltIn,
  kWaitGame,
  kGpuUnsupported,
  kDlc,
  kDlcHelp,
  kPickDlc,
  kNoDlc,
  kPrecompile,  // the precompile step's bar: "<text> 1240 / 3639"
  // Local change (22/11/2026): the volumetric effects' row, its help, its two values.
  kVolumetric,
  kVolumetricHelp,
  kEffectsOn,
  kEffectsOff,
  // Local change (24/11/2026): the multithreaded rendering's row (pgr4_native_draw_encode_thread),
  // its help, its two values (singular: fr, es and it agree them).
  kMultithread,
  kMultithreadHelp,
  kOneOn,
  kOneOff,
  // Local change (05/12/2026): a newer release (its row, its help, the help without its install),
  // its download and install screens, the failure, the game running, the download's cancel.
  kNewVersion,
  kNewVersionHelp,
  kNewVersionPageHelp,
  kDownloading,
  kInstalling,
  kUpdateFailed,
  kCloseGame,
  kCancel,
  // Local change (05/12/2026, Tazz: « voir le changelog et valider pour mettre à jour »): the
  // release's changelog screen: its title, its A (the update) and its B (back to the menu).
  kWhatsNew,
  kInstallUpdate,
  kReturn,
  // Local change (10/12/2026, Tazz: « un onglet keyboard input dans le launcher où on peut remapper
  // les touches, et bien sûr activer le clavier en release »): the KEYBOARD row (its help, its two
  // values), its page (off, player 1 or player 2, the default keys, a button's keys: their helps, the
  // key awaited, a key refused), the erase hint, a stick's click, the d-pad.
  kKeyboard,
  kKeyboardHelp,
  kKeysPlayer1,
  kKeysPlayer2,
  kKeysOff,
  kKeyboardUseHelp,
  kDefaultKeys,
  kDefaultKeysHelp,
  kBindHelp,
  kPressKey,
  kKeyTaken,
  kKeyUnusable,
  kDefaultKeysAsk,  // local change (10/12/2026): the default keys confirmed
  kStickClick,
  kDpad,
  // Local change (27/12/2026, docs/plan_en_ligne.md, step 1): the online account: its card on the
  // menu, its page, the fields of its forms, the keys of the on-screen keyboard, what was done,
  // what went wrong.
  kAccount,
  kAccountHelp,
  kAccountNone,
  kAccountAgain,
  kAccountIn,
  kAccountCreate,
  kAccountCreateHelp,
  kAccountSignIn,
  kAccountSignInHelp,
  kAccountChange,
  kAccountChangeHelp,
  kAccountSignOut,
  kAccountSignOutHelp,
  kAccountDelete,
  kAccountDeleteHelp,
  kAccountDeleteAsk,
  kFieldName,
  kFieldNameHelp,
  kFieldPassword,
  kFieldNewPassword,
  kFieldOldPassword,
  kFieldAgain,
  kFieldNewHelp,
  kFieldAgainHelp,
  kFieldPasswordHelp,
  kKeyShow,
  kKeyHide,
  kKeyErase,
  kAccountWait,
  kAccountCreated,
  kAccountSignedIn,
  kAccountSignedOut,
  kAccountChanged,
  kAccountDeleted,
  kErrNameTaken,
  kErrWrong,
  kErrWrongPassword,
  kErrWeak,
  kErrMismatch,
  kErrChars,
  kErrOffline,
  kErrTooMany,
  kErrBlocked,
  kErrNoAccount,
  kErrFailed,
  kErrFile,
  kErrGameRuns,
  // Local change (28/12/2026): the OPTIONS row and its page: the names and the values are those of the
  // game's own menus (src/pgr4_menu.cpp); on and off for a feminine plural and a feminine (fr, es, it).
  kOptions,
  kOptionsHelp,
  kWindowRow,
  kWindowHelp,
  kWindowed,
  kBorderless,
  kFullscreen,
  kScreenRow,
  kScreenHelp,
  kScaleRow,
  kScaleHelp,
  kAspectRow,
  kAspectHelp,
  kModeAuto,
  kFpsRow,
  kFpsHelp,
  kVsyncHelp,
  kHdRow,
  kHdHelp,
  kReflectRow,
  kReflectHelp,
  kDetailsRow,
  kDetailsHelp,
  kCrowdRow,
  kCrowdHelp,
  kFlareRow,
  kFlareHelp,
  kFlareFull,
  kFlareMedium,
  kFlareLight,
  kAoRow,
  kAoHelp,
  kAnisoRow,
  kAnisoHelp,
  kAnisoGame,
  kBlurRow,
  kBlurHelp,
  kPluralOn,
  kPluralOff,
  kSheOn,
  kSheOff,
  kOptionsGameRuns,
  kHdNoPack,      // the HD textures' row without their pack, its help
  kHdNoPackHelp,
  // Local change (28/12/2026): the OPTIONS page's ANTI-ALIASING, QUALITY and FRAME GENERATION.
  kAaRow,
  kQualityRow,
  kModeDlaa,
  kModeQuality,
  kModeBalanced,
  kModePerformance,
  kModeUltra,
  kFrameGenRow,
  kAaHelp,
  kMsaaHelp,
  kQualityHelp,
  kFrameGenHelp,
  kFgMsaaHelp,
  kFgCardHelp,
  kFgNoneHelp,
  // Local change (28/12/2026): the game as a disc image.
  kGameIso,
  kGameIsoHelp,
  kPickIso,
  kPickThis,
  kIsoNot,
  kIsoCut,
  kIsoBad,
  // Local change (28/12/2026): the MY RADIOS page. "|": the forms of a text with a number (Counted).
  kRadios,
  kRadiosHelp,
  kStations,
  kNewStation,
  kAddSongs,
  kFirstStation,
  kStationsHelp,
  kSongsHelp,
  kRadioSongs,
  kRadioRename,
  kRadioDelete,
  kRadioAdd,
  kRadioRemove,
  kRadioAsk,
  kRadioAskEmpty,
  kStationName,
  kStationNameHelp,
  kPickSongs,
  kSongsReading,
  kSongsAdded,
  kStationFull,
  kAllFull,
  kSongsProtected,
  kSongsNotMusic,
  kSongsTwice,
  kSongsNone,
  kSongsGone,
  kSongsAway,
  kStationsMost,
  kRadiosDamaged,
  kRadiosNotSaved,
  kRadiosGameRuns,
  kSongsChecking,
  kStationEmpty,
  // Local change (29/12/2026): the OPTIONS page's TEST THIS PC.
  kPcTest,
  kPcTestTitle,
  kPcTestHelp,
  kPcTestLoading,
  kPcTestYours,
  kPcTestMost,
  kPcTestNow,
  kPcTestProposed,
  kPcTestResult,
  kPcTestScreen,
  kPcTestFpsNow,
  kPcTestFpsNew,
  kPcTestDone,
  kPcTestWeak,
  kPcTestSame,
  kPcTestFailed,
  kApply,
  kPcTestApplied,
  // Local change (30/12/2026, Tazz: « lancer une course (piste Michelin) dans le launcher [...] pour configurer
  // les touches et le volant »): the WHEEL row, its help, a wheel waiting to be set; the question before the track,
  // the one at PLAY for a wheel not set, their A; the refusal.
  kWheel,
  kWheelHelp,
  kWheelToSet,
  kWheelAsk,
  kWheelAskPlay,
  kWheelSet,
  kWheelGameRuns,
  kStrCount
};

const wchar_t* const kTexts[][kStrCount] = {
    {  // en
        L"PLAY",
        L"Start Project Gotham Racing 4. Y starts it from anywhere.",
        L"Something is missing: see the checks on the right.",
        L"GAME FOLDER",
        L"The folder of your PGR4 copy, the one holding default.xex.",
        L"TITLE UPDATE 2",
        L"The Title Update 2 folder: extracted (default.xexp) or as an Xbox package.",
        L"LANGUAGE",
        L"The language of the game and of this launcher.",
        L"SYSTEM LINK NETWORK",
        L"The main System Link network. On Automatic, the game searches every network (LAN, Radmin VPN…): start the VPN before the game.",
        L"AUTOMATIC",
        L"QUIT",
        L"Close the launcher.",
        L"INSTALL VISUAL C++",
        L"The game needs the Visual C++ Redistributable 2015-2022 (x64). Opens Microsoft's download page.",
        L"CHECKS",
        L"Game",
        L"Title Update 2",
        L"Visual C++",
        L"Graphics card",
        L"Not set: A to choose",
        L"Found",
        L"Not found",
        L"Extracted",
        L"Xbox package",
        L"Unknown version",
        L"Installed",
        L"Missing",
        L"DLSS available",
        L"FSR (no DLSS)",
        L"No DirectX 12 card",
        L"SELECT",
        L"QUIT",
        L"Choose the game folder (with default.xex)",
        L"Choose the Title Update 2 folder",
        L"This folder has no default.xex.",
        L"No Title Update 2 in this folder (default.xexp or Xbox package).",
        L"Could not start pgr4.exe: it must be beside the launcher.",
        L"PLAY",
        L"PLAYER NAME",
        L"Your gamertag in the game (player 2's: the same with a 2).",
        L"1 to 15 letters, digits or spaces, starting with a letter.",
        L"Not PGR4, or an unknown version",
        L"Built into the game",
        L"Choose the game first",
        L"Too old for the game: needs DirectX 12 with resource binding tier 2",
        L"DLC",
        L"The folder of your PGR4 downloadable content (Xbox packages), installed when the game starts.",
        L"Choose the DLC folder",
        L"No PGR4 DLC package in this folder.",
        L"Preparing the shaders",
        L"VOLUMETRIC EFFECTS",
        L"Volumetric fog and lights in races. On: their shaders are prepared too (a longer first start).",
        L"ON",
        L"OFF",
        L"MULTITHREADED RENDERING",
        L"The game's draws prepared on two processor threads: more frames per second when the processor holds the game back. Turn it off if you lose performance or the game crashes.",
        L"ON",
        L"OFF",
        L"NEW VERSION",
        L"A new version of PGR4 is out: A shows what is new in it, to confirm before it is downloaded and installed. Your settings, the HD pack, the DLC and the shaders already prepared are kept.",
        L"A new version of PGR4 is out: A shows what is new in it, then opens its download page.",
        L"Downloading the update",
        L"Installing the update",
        L"The update could not be installed and nothing was changed: its page opens so you can download it yourself.",
        L"Close the game before updating.",
        L"CANCEL",
        L"UPDATE",
        L"UPDATE",
        L"BACK",
        L"KEYBOARD",
        L"Play with the keyboard as player 1 or player 2, in place of a controller, and choose its keys.",
        L"PLAYER 1",
        L"PLAYER 2",
        L"OFF",
        L"The keyboard as player 1 or player 2: it takes that controller's place, the controllers take the others. Click the arrows to change.",
        L"DEFAULT KEYS",
        L"Every key back as it was at first, after a confirmation.",
        L"Click a box or press Enter, then press the new key (with Shift, Ctrl or Alt if wanted). Right-click or Delete: erase. Two keys per button; in red: a key on two buttons.",
        L"Press the new key… Escape or a click to cancel.",
        L"The game already uses this key (F2, F5, the console): choose another.",
        L"This key cannot be used: choose another.",
        L"Put every key back as it was at first? The keys you chose will be lost.",
        L"CLICK",
        L"D-PAD",
        L"ONLINE ACCOUNT",
        L"This account lets you play online. It creates no new save: it is linked to the one you already have. Not needed to play alone, in split screen or over System Link.",
        L"Not signed in",
        L"Password needed",
        L"Signed in",
        L"CREATE AN ACCOUNT",
        L"A nickname, seen by the other players, and a password. No e-mail address. The account creates no new save: it is linked to the one you already have.",
        L"SIGN IN",
        L"With the nickname and the password of an account you already have. Your save stays the same.",
        L"CHANGE THE PASSWORD",
        L"Asks for the current password, then twice for the new one.",
        L"SIGN OUT",
        L"This PC forgets the account. The account still exists: its password opens it again.",
        L"DELETE THE ACCOUNT",
        L"Erases the account for good, after its password and a confirmation.",
        L"Delete this account for good? This cannot be undone.",
        L"NICKNAME",
        L"Up to 15 letters and digits, without accents or spaces, starting with a letter.",
        L"PASSWORD",
        L"NEW PASSWORD",
        L"CURRENT PASSWORD",
        L"PASSWORD AGAIN",
        L"6 characters at least. Write it down: a forgotten password cannot be recovered or sent again.",
        L"The same password a second time, to be sure.",
        L"This account's password.",
        L"SHOW",
        L"HIDE",
        L"ERASE",
        L"One moment…",
        L"The account is created and you are signed in.",
        L"You are signed in.",
        L"You are signed out.",
        L"The password is changed.",
        L"The account is deleted.",
        L"This nickname is already taken: choose another.",
        L"Wrong nickname or password.",
        L"Wrong password.",
        L"Too short: 6 characters at least.",
        L"The two passwords are different: type the second one again.",
        L"Only letters without accents, digits and the usual signs, without spaces.",
        L"The accounts' server does not answer: check the Internet connection, then try again.",
        L"Too many tries: wait a few minutes, then try again.",
        L"This account has been blocked.",
        L"This account no longer exists.",
        L"It did not work: try again later.",
        L"The account could not be saved on this PC.",
        L"Close the game before changing the account.",
        L"GRAPHICS OPTIONS",
        L"The game's display and graphics, the same settings as in its own menus, and the multithreaded rendering.",
        L"WINDOW MODE",
        L"Borderless: the whole screen, at the desktop's resolution. Fullscreen: the screen switches to the resolution chosen on the next line.",
        L"WINDOWED",
        L"BORDERLESS",
        L"FULLSCREEN",
        L"SCREEN RESOLUTION",
        L"The resolution the screen switches to in fullscreen. From borderless, choosing another one than the desktop's switches to fullscreen.",
        L"RESOLUTION SCALE",
        L"The definition the game is drawn at, whatever the screen's. The higher it is, the finer the picture and the harder the graphics card works.",
        L"ASPECT RATIO",
        L"The shape of the picture. Auto: the screen's.",
        L"AUTO",
        L"FRAME RATE LIMIT",
        L"The number of frames per second not to exceed. With VSYNC off, the screen's refresh rate no longer limits the game.",
        L"Each frame waits for the screen's refresh: the picture is never cut in two.",
        L"HD TEXTURES",
        L"The high-definition textures in place of the game's, when their pack is installed.",
        L"ENHANCED EFFECTS",
        L"New shaders for the cars, the water and the wet roads, with the scenery reflected in the water and on the wet roads.",
        L"ENHANCED DETAILS",
        L"The scenery's details and how far away they show. Original: the game's own. The higher it is, the harder the PC works.",
        L"ENHANCED CROWD",
        L"All the spectators near the camera in 3D, instead of flat pictures for some of them.",
        L"CAR FLARE EFFECT",
        L"The strength of the halo around the cars' headlights. Full: the original game's.",
        L"FULL",
        L"MEDIUM",
        L"LIGHT",
        L"AMBIENT OCCLUSION",
        L"GTAO: soft shadows where surfaces meet or sink in.",
        L"ANISOTROPY",
        L"How sharp the textures seen at an angle are, such as the road in the distance. Game: the original game's.",
        L"GAME",
        L"MOTION BLUR",
        L"The game's motion blur, in races and their replays.",
        L"ON",
        L"OFF",
        L"ON",
        L"OFF",
        L"Close the game before changing its options.",
        L"PACK MISSING",
        L"The HD texture pack is not installed: textures_hd.pak is missing beside pgr4.exe, or incomplete. The game keeps its own textures.",
        L"ANTI-ALIASING",
        L"QUALITY",
        L"NATIVE (100%)",
        L"QUALITY",
        L"BALANCED",
        L"PERFORMANCE",
        L"ULTRA PERFORMANCE",
        L"FRAME GENERATION",
        L"How the jagged edges are smoothed. MSAA: the original game's way. DLSS (RTX cards), FSR and XeSS (any card) draw the game at a lower definition and rebuild the picture.",
        L"The number of MSAA samples. The more there are, the smoother the edges and the harder the graphics card works.",
        L"The definition the picture is rebuilt from. Native: the full definition. The lower it is, the less the graphics card works and the less fine the picture.",
        L"Pictures generated between those the game draws, for a smoother movement.",
        L"Frame generation needs DLSS, FSR or XeSS on the ANTI-ALIASING line.",
        L"With DLSS, frame generation needs an RTX 40 or newer card, and \"Hardware-accelerated GPU scheduling\" on in Windows.",
        L"Frame generation is not available with this choice.",
        L"GAME FOLDER / ISO",
        L"The folder of your PGR4 copy (with default.xex), or its ISO. The game reads it directly, nothing is copied: leave it where it is.",
        L"Choose the game's folder or its ISO",
        L"Choose this folder",
        L"Not an Xbox 360 game ISO",
        L"Incomplete ISO: the end of the file is missing",
        L"Damaged or unreadable ISO",
        L"MY RADIOS",
        L"Your own radio stations, with your music, on top of the game's.",
        L"{} STATION|{} STATIONS",
        L"NEW STATION",
        L"ADD SONGS",
        L"Create your first station, then add your music to it.",
        L"Your stations join the game's radios: MP3, WMA, M4A, FLAC, OGG, OPUS, WAV or AIFF.",
        L"Title, artist, album, label and year come from the file's own information; without it, the title is the file's name.",
        L"SONGS",
        L"RENAME",
        L"DELETE",
        L"ADD",
        L"REMOVE",
        L"Delete “{s}” and its {} song? Your original file is not touched.|Delete “{s}” and its {} songs? Your original files are not touched.",
        L"Delete “{s}”?",
        L"STATION NAME",
        L"The station's name, as the game will show it: 34 characters at most.",
        L"Choose songs, or their folder",
        L"Reading the songs: {} / {m}",
        L"{} song added.|{} songs added.",
        L"The station is full: {} other was not taken.|The station is full: {} others were not taken.",
        L"The 190 songs of your radios are reached: {} other was not taken.|The 190 songs of your radios are reached: {} others were not taken.",
        L"{} protected file cannot be read.|{} protected files cannot be read.",
        L"{} file is not music the game can play.|{} files are not music the game can play.",
        L"{} was already in this station.|{} were already in this station.",
        L"No music in this folder.",
        L"{} song not found any more was removed from your radios.|{} songs not found any more were removed from your radios.",
        L"{} song of this station is on a disk that is not there: it will come back with it.|{} songs of this station are on a disk that is not there: they will come back with it.",
        L"24 stations are the most: delete one to create another.",
        L"The list of your stations (radios.json) is damaged and cannot be read. It is kept beside it under the name radios_damaged.json.",
        L"The list of your stations could not be saved beside pgr4.exe: nothing was changed.",
        L"The game is running: what you change here will be in it the next time it starts.",
        L"Checking your songs…",
        L"No song yet: the game will show this station once it has one.",
        L"TEST THIS PC",
        L"TESTING YOUR PC",
        L"A race of the game is being measured in the background, with no picture nor sound, at your screen's resolution (%s). Do not use the PC during the test.",
        L"LOADING THE RACE",
        L"YOUR CURRENT SETTINGS",
        L"ALL THE SETTINGS",
        L"CURRENT",
        L"PROPOSED",
        L"RESULT",
        L"%s screen at %s Hz",
        L"images/s\nwith your current\nsettings",
        L"images/s\nwith the proposed\nsettings",
        L"Measured in a busy place of the game, at your screen's resolution. Your other settings do not change.",
        L"Even with lighter settings, this PC stays under 60 images/s at your screen's resolution: these are the best ones found.",
        L"Your current settings are already the ones the test proposes for this PC.",
        L"The test could not finish: nothing was changed.",
        L"APPLY",
        L"The proposed settings are applied.",
        L"STEERING WHEEL",
        L"Set up your steering wheel on the Michelin track: its steering, its pedals and its buttons. Kept for this model.",
        L"To set up",
        L"Open the Michelin track to set up your steering wheel?",
        L"Your steering wheel is not set up yet. Set it up before playing?",
        L"SET UP",
        L"Close the game before setting up your steering wheel.",
    },
    {  // fr
        L"JOUER",
        L"Lancer Project Gotham Racing 4. Y le lance depuis n'importe où.",
        L"Il manque quelque chose pour jouer : voir les vérifications à droite.",
        L"DOSSIER DU JEU",
        L"Le dossier de votre copie de PGR4, celui qui contient default.xex.",
        L"TITLE UPDATE 2",
        L"Le dossier de la Title Update 2 : extraite (default.xexp) ou en paquet Xbox.",
        L"LANGUE",
        L"La langue du jeu et de ce lanceur.",
        L"RÉSEAU SYSTEM LINK",
        L"Le réseau principal du System Link. En automatique, le jeu cherche sur tous les réseaux (box, Radmin VPN…) : lancez le VPN avant le jeu.",
        L"AUTOMATIQUE",
        L"QUITTER",
        L"Fermer le lanceur.",
        L"INSTALLER VISUAL C++",
        L"Le jeu a besoin du Visual C++ Redistributable 2015-2022 (x64). Ouvrir la page de téléchargement de Microsoft.",
        L"VÉRIFICATIONS",
        L"Jeu",
        L"Title Update 2",
        L"Visual C++",
        L"Carte graphique",
        L"Non défini : A pour choisir",
        L"Trouvé",
        L"Introuvable",
        L"Extraite",
        L"Paquet Xbox",
        L"Version non reconnue",
        L"Installé",
        L"Manquant",
        L"DLSS disponible",
        L"FSR (pas de DLSS)",
        L"Aucune carte DirectX 12",
        L"VALIDER",
        L"QUITTER",
        L"Choisissez le dossier du jeu (avec default.xex)",
        L"Choisissez le dossier de la Title Update 2",
        L"Ce dossier ne contient pas default.xex.",
        L"Aucune Title Update 2 dans ce dossier (default.xexp ou paquet Xbox).",
        L"Impossible de lancer pgr4.exe : il doit être à côté du lanceur.",
        L"JOUER",
        L"NOM DU JOUEUR",
        L"Votre pseudo dans le jeu (celui du joueur 2 : le même suivi de 2).",
        L"De 1 à 15 lettres, chiffres ou espaces, en commençant par une lettre.",
        L"Pas PGR4 ou version inconnue",
        L"Intégrée au jeu",
        L"Choisissez d'abord le jeu",
        L"Trop ancienne pour le jeu : il faut DirectX 12 avec le resource binding tier 2",
        L"DLC",
        L"Le dossier de vos contenus téléchargeables PGR4 (paquets Xbox), installés au démarrage du jeu.",
        L"Choisissez le dossier des DLC",
        L"Aucun paquet DLC de PGR4 dans ce dossier.",
        L"Préparation des shaders",
        L"EFFETS VOLUMÉTRIQUES",
        L"Brouillard et lumières volumétriques en course. Activés : leurs shaders sont aussi préparés (premier lancement plus long).",
        L"ACTIVÉS",
        L"DÉSACTIVÉS",
        L"RENDU MULTITHREAD",
        L"Les dessins du jeu préparés sur deux fils du processeur : plus d'images par seconde quand le processeur limite le jeu. Désactivez-le en cas de perte de performances ou de plantage.",
        L"ACTIVÉ",
        L"DÉSACTIVÉ",
        L"NOUVELLE VERSION",
        L"Une nouvelle version de PGR4 est sortie : A montre ses nouveautés, à valider avant de la télécharger et de l'installer. Vos réglages, le pack HD, les DLC et les shaders déjà préparés sont gardés.",
        L"Une nouvelle version de PGR4 est sortie : A montre ses nouveautés, puis ouvre sa page de téléchargement.",
        L"Téléchargement de la mise à jour",
        L"Installation de la mise à jour",
        L"La mise à jour n'a pas pu s'installer et rien n'a été changé : sa page s'ouvre pour la télécharger vous-même.",
        L"Fermez le jeu avant la mise à jour.",
        L"ANNULER",
        L"UPDATE",
        L"METTRE À JOUR",
        L"RETOUR",
        L"CLAVIER",
        L"Jouer au clavier comme joueur 1 ou joueur 2, à la place d'une manette, et choisir ses touches.",
        L"JOUEUR 1",
        L"JOUEUR 2",
        L"DÉSACTIVÉ",
        L"Le clavier joue le joueur 1 ou le joueur 2 : il prend la place de cette manette, les manettes prennent les autres. Cliquez sur les flèches pour changer.",
        L"TOUCHES PAR DÉFAUT",
        L"Toutes les touches remises comme à l'origine, après confirmation.",
        L"Cliquez sur une case ou appuyez sur Entrée, puis sur la nouvelle touche (avec Maj, Ctrl ou Alt si vous voulez). Clic droit ou Suppr : effacer. Deux touches par bouton ; en rouge : une touche sur deux boutons.",
        L"Appuyez sur la nouvelle touche… Échap ou un clic pour annuler.",
        L"Le jeu utilise déjà cette touche (F2, F5, la console) : choisissez-en une autre.",
        L"Cette touche ne peut pas servir : choisissez-en une autre.",
        L"Remettre toutes les touches comme à l'origine ? Les touches choisies seront perdues.",
        L"CLIC",
        L"CROIX",
        L"COMPTE EN LIGNE",
        L"Ce compte sert à jouer en ligne. Il ne crée pas de nouvelle sauvegarde : il est relié à celle que vous avez déjà. Inutile pour jouer seul, en écran partagé ou en System Link.",
        L"Non connecté",
        L"Mot de passe à redonner",
        L"Connecté",
        L"CRÉER UN COMPTE",
        L"Un pseudo, vu par les autres joueurs, et un mot de passe. Aucune adresse e-mail. Le compte ne crée pas de nouvelle sauvegarde : il est relié à celle que vous avez déjà.",
        L"SE CONNECTER",
        L"Avec le pseudo et le mot de passe d'un compte que vous avez déjà. Votre sauvegarde reste la même.",
        L"CHANGER LE MOT DE PASSE",
        L"Demande le mot de passe actuel, puis deux fois le nouveau.",
        L"SE DÉCONNECTER",
        L"Ce PC oublie le compte. Le compte existe toujours : son mot de passe le rouvre.",
        L"SUPPRIMER LE COMPTE",
        L"Efface le compte pour toujours, après son mot de passe et une confirmation.",
        L"Supprimer ce compte pour toujours ? On ne peut pas revenir en arrière.",
        L"PSEUDO",
        L"15 lettres et chiffres au plus, sans accent ni espace, en commençant par une lettre.",
        L"MOT DE PASSE",
        L"NOUVEAU MOT DE PASSE",
        L"MOT DE PASSE ACTUEL",
        L"ENCORE UNE FOIS",
        L"6 caractères au moins. Notez-le : un mot de passe oublié ne peut être ni retrouvé ni renvoyé.",
        L"Le même mot de passe une deuxième fois, pour être sûr.",
        L"Le mot de passe de ce compte.",
        L"AFFICHER",
        L"CACHER",
        L"EFFACER",
        L"Un instant…",
        L"Le compte est créé et vous êtes connecté.",
        L"Vous êtes connecté.",
        L"Vous êtes déconnecté.",
        L"Le mot de passe est changé.",
        L"Le compte est supprimé.",
        L"Ce pseudo est déjà pris : choisissez-en un autre.",
        L"Pseudo ou mot de passe incorrect.",
        L"Mot de passe incorrect.",
        L"Trop court : 6 caractères au moins.",
        L"Les deux mots de passe sont différents : retapez le deuxième.",
        L"Seulement des lettres sans accent, des chiffres et les signes habituels, sans espace.",
        L"Le serveur des comptes ne répond pas : vérifiez la connexion Internet, puis réessayez.",
        L"Trop d'essais : attendez quelques minutes, puis réessayez.",
        L"Ce compte a été bloqué.",
        L"Ce compte n'existe plus.",
        L"Cela n'a pas marché : réessayez plus tard.",
        L"Le compte n'a pas pu être enregistré sur ce PC.",
        L"Fermez le jeu avant de changer le compte.",
        L"OPTIONS GRAPHIQUES",
        L"L'affichage et les graphismes du jeu, les mêmes réglages que dans ses menus, et le rendu multithread.",
        L"MODE D'AFFICHAGE",
        L"Sans bordure : tout l'écran, à la résolution du bureau. Plein écran : l'écran passe à la résolution choisie à la ligne suivante.",
        L"FENÊTRÉ",
        L"SANS BORDURE",
        L"PLEIN ÉCRAN",
        L"RÉSOLUTION D'ÉCRAN",
        L"La résolution que prend l'écran en plein écran. En sans bordure, en choisir une autre que celle du bureau fait passer en plein écran.",
        L"ÉCHELLE DE RÉSOLUTION",
        L"La définition à laquelle le jeu est dessiné, quelle que soit celle de l'écran. Plus elle est haute, plus l'image est fine et plus la carte graphique travaille.",
        L"FORMAT D'IMAGE",
        L"La forme de l'image. Auto : celle de l'écran.",
        L"AUTO",
        L"LIMITE D'IMAGES/S",
        L"Le nombre d'images par seconde à ne pas dépasser. Avec VSYNC désactivé, la fréquence de l'écran ne limite plus le jeu.",
        L"Chaque image attend le rafraîchissement de l'écran : elle n'est jamais coupée en deux.",
        L"TEXTURES HD",
        L"Les textures haute définition à la place de celles du jeu, quand leur pack est installé.",
        L"EFFETS AMÉLIORÉS",
        L"De nouveaux shaders pour les voitures, l'eau et les routes mouillées, avec le décor reflété dans l'eau et sur les routes mouillées.",
        L"DÉTAILS AMÉLIORÉS",
        L"Les détails du décor et la distance à laquelle ils se voient. Original : ceux du jeu. Plus c'est haut, plus le PC travaille.",
        L"FOULE AMÉLIORÉE",
        L"Tous les spectateurs proches de la caméra en 3D, au lieu d'images plates pour une partie d'entre eux.",
        L"HALO DES PHARES",
        L"La force du halo autour des phares des voitures. Complet : celle du jeu d'origine.",
        L"COMPLET",
        L"MOYEN",
        L"LÉGER",
        L"OCCLUSION AMBIANTE",
        L"GTAO : des ombres douces là où les surfaces se touchent ou se creusent.",
        L"ANISOTROPIE",
        L"La netteté des textures vues de biais, comme la route au loin. Jeu : celle du jeu d'origine.",
        L"JEU",
        L"FLOU DE MOUVEMENT",
        L"Le flou de mouvement du jeu, en course et dans les replays.",
        L"ACTIVÉES",
        L"DÉSACTIVÉES",
        L"ACTIVÉE",
        L"DÉSACTIVÉE",
        L"Fermez le jeu avant de changer ses options.",
        L"PACK ABSENT",
        L"Le pack de textures HD n'est pas installé : textures_hd.pak est absent à côté de pgr4.exe, ou incomplet. Le jeu garde ses propres textures.",
        L"ANTI-ALIASING",
        L"QUALITÉ",
        L"NATIVE (100 %)",
        L"QUALITÉ",
        L"ÉQUILIBRÉE",
        L"PERFORMANCE",
        L"ULTRA PERFORMANCE",
        L"GÉNÉRATION D'IMAGES",
        L"Le lissage des contours en escalier. MSAA : celui du jeu d'origine. DLSS (cartes RTX), FSR et XeSS (toutes les cartes) dessinent le jeu en définition plus basse et reconstruisent l'image.",
        L"Le nombre d'échantillons du MSAA. Plus il y en a, plus les contours sont lisses et plus la carte graphique travaille.",
        L"La définition à partir de laquelle l'image est reconstruite. Native : la définition entière. Plus elle est basse, moins la carte graphique travaille et moins l'image est fine.",
        L"Des images générées entre celles que le jeu dessine, pour un mouvement plus fluide.",
        L"La génération d'images demande DLSS, FSR ou XeSS à la ligne ANTI-ALIASING.",
        L"Avec DLSS, la génération d'images demande une carte RTX 40 ou plus récente, et la « Planification de processeur graphique à accélération matérielle » activée dans Windows.",
        L"La génération d'images n'est pas disponible avec ce choix.",
        L"DOSSIER DU JEU / ISO",
        L"Le dossier de votre copie de PGR4 (avec default.xex) ou son ISO, lu directement sans être copié : laissez-le à sa place.",
        L"Choisissez le dossier du jeu ou son ISO",
        L"Choisir ce dossier",
        L"Pas un ISO de jeu Xbox 360",
        L"ISO incomplet : la fin du fichier manque",
        L"ISO abîmé ou illisible",
        L"MES RADIOS",
        L"Vos propres stations de radio, avec vos musiques, en plus de celles du jeu.",
        L"{} STATION|{} STATIONS",
        L"NOUVELLE STATION",
        L"AJOUTER DES MORCEAUX",
        L"Créez votre première station, puis ajoutez-y vos musiques.",
        L"Vos stations s'ajoutent aux radios du jeu : MP3, WMA, M4A, FLAC, OGG, OPUS, WAV ou AIFF.",
        L"Titre, artiste, album, label et année viennent des informations du fichier ; sans elles, le titre est le nom du fichier.",
        L"MORCEAUX",
        L"RENOMMER",
        L"SUPPRIMER",
        L"AJOUTER",
        L"RETIRER",
        L"Supprimer « {s} » et son morceau ? Votre fichier d'origine n'est pas touché.|Supprimer « {s} » et ses {} morceaux ? Vos fichiers d'origine ne sont pas touchés.",
        L"Supprimer « {s} » ?",
        L"NOM DE LA STATION",
        L"Le nom de la station, tel que le jeu l'affichera : 34 caractères au plus.",
        L"Choisir des morceaux, ou leur dossier",
        L"Lecture des morceaux : {} / {m}",
        L"{} morceau ajouté.|{} morceaux ajoutés.",
        L"La station est pleine : {} autre n'a pas été pris.|La station est pleine : {} autres n'ont pas été pris.",
        L"Les 190 morceaux de vos radios sont atteints : {} autre n'a pas été pris.|Les 190 morceaux de vos radios sont atteints : {} autres n'ont pas été pris.",
        L"{} fichier protégé ne peut pas être lu.|{} fichiers protégés ne peuvent pas être lus.",
        L"{} fichier n'est pas une musique que le jeu peut lire.|{} fichiers ne sont pas des musiques que le jeu peut lire.",
        L"{} était déjà dans cette station.|{} étaient déjà dans cette station.",
        L"Aucune musique dans ce dossier.",
        L"{} morceau introuvable a été retiré de vos radios.|{} morceaux introuvables ont été retirés de vos radios.",
        L"{} morceau de cette station est sur un disque absent : il reviendra avec lui.|{} morceaux de cette station sont sur un disque absent : ils reviendront avec lui.",
        L"24 stations au plus : supprimez-en une pour en créer une autre.",
        L"La liste de vos stations (radios.json) est abîmée et ne peut pas être lue. Elle est gardée à côté sous le nom radios_damaged.json.",
        L"La liste de vos stations n'a pas pu être enregistrée à côté de pgr4.exe : rien n'a été changé.",
        L"Le jeu est ouvert : ce que vous changez ici y sera à son prochain démarrage.",
        L"Vérification de vos morceaux…",
        L"Aucun morceau pour l'instant : le jeu affichera cette station dès qu'elle en aura un.",
        L"TESTER CE PC",
        L"TEST DE VOTRE PC",
        L"Une course du jeu est mesurée en arrière-plan, sans image ni son, à la résolution de votre écran (%s). N'utilisez pas le PC pendant le test.",
        L"CHARGEMENT DE LA COURSE",
        L"VOS RÉGLAGES ACTUELS",
        L"TOUS LES RÉGLAGES",
        L"ACTUEL",
        L"PROPOSÉ",
        L"RÉSULTAT",
        L"Écran %s à %s Hz",
        L"images/s\navec vos réglages\nactuels",
        L"images/s\navec les réglages\nproposés",
        L"Mesuré dans un passage chargé du jeu, à la résolution de votre écran. Vos autres réglages ne changent pas.",
        L"Même avec des réglages allégés, ce PC reste sous 60 images/s à la résolution de votre écran : voici les meilleurs trouvés.",
        L"Vos réglages actuels sont déjà ceux que le test propose pour ce PC.",
        L"Le test n'a pas pu aller au bout : rien n'a été changé.",
        L"APPLIQUER",
        L"Les réglages proposés sont appliqués.",
        L"VOLANT",
        L"Réglez votre volant sur la piste Michelin : la direction, les pédales et les touches. Le réglage est gardé pour ce modèle de volant.",
        L"À régler",
        L"Lancer la piste Michelin pour régler votre volant ?",
        L"Votre volant n'est pas encore réglé. Le régler avant de jouer ?",
        L"RÉGLER",
        L"Fermez le jeu avant de régler votre volant.",
    },
    {  // de
        L"SPIELEN",
        L"Project Gotham Racing 4 starten. Y startet es von überall.",
        L"Es fehlt etwas: siehe die Prüfungen rechts.",
        L"SPIELORDNER",
        L"Der Ordner deiner PGR4-Kopie, der default.xex enthält.",
        L"TITLE UPDATE 2",
        L"Der Ordner des Title Update 2: entpackt (default.xexp) oder als Xbox-Paket.",
        L"SPRACHE",
        L"Die Sprache des Spiels und dieses Launchers.",
        L"SYSTEM-LINK-NETZWERK",
        L"Das Hauptnetzwerk für System Link. Bei „Automatisch“ sucht das Spiel in allen Netzwerken (LAN, Radmin VPN…): Starte das VPN vor dem Spiel.",
        L"AUTOMATISCH",
        L"BEENDEN",
        L"Den Launcher schließen.",
        L"VISUAL C++ INSTALLIEREN",
        L"Das Spiel braucht das Visual C++ Redistributable 2015-2022 (x64). Öffnet die Download-Seite von Microsoft.",
        L"PRÜFUNGEN",
        L"Spiel",
        L"Title Update 2",
        L"Visual C++",
        L"Grafikkarte",
        L"Nicht festgelegt: A zum Auswählen",
        L"Gefunden",
        L"Nicht gefunden",
        L"Entpackt",
        L"Xbox-Paket",
        L"Unbekannte Version",
        L"Installiert",
        L"Fehlt",
        L"DLSS verfügbar",
        L"FSR (kein DLSS)",
        L"Keine DirectX-12-Karte",
        L"AUSWÄHLEN",
        L"BEENDEN",
        L"Wähle den Spielordner (mit default.xex)",
        L"Wähle den Ordner des Title Update 2",
        L"Dieser Ordner enthält keine default.xex.",
        L"Kein Title Update 2 in diesem Ordner (default.xexp oder Xbox-Paket).",
        L"pgr4.exe konnte nicht gestartet werden: Es muss neben dem Launcher liegen.",
        L"SPIELEN",
        L"SPIELERNAME",
        L"Dein Gamertag im Spiel (Spieler 2: derselbe mit einer 2).",
        L"1 bis 15 Buchstaben, Ziffern oder Leerzeichen, beginnend mit einem Buchstaben.",
        L"Kein PGR4 oder unbekannte Version",
        L"Im Spiel enthalten",
        L"Wähle zuerst das Spiel",
        L"Zu alt für das Spiel: DirectX 12 mit Resource Binding Tier 2 nötig",
        L"DLC",
        L"Der Ordner deiner PGR4-Zusatzinhalte (Xbox-Pakete), beim Spielstart installiert.",
        L"Wähle den DLC-Ordner",
        L"Kein PGR4-DLC-Paket in diesem Ordner.",
        L"Shader werden vorbereitet",
        L"VOLUMETRISCHE EFFEKTE",
        L"Volumetrischer Nebel und Lichter in Rennen. Ein: Ihre Shader werden mit vorbereitet (längerer erster Start).",
        L"EIN",
        L"AUS",
        L"MULTITHREAD-RENDERING",
        L"Die Zeichenbefehle des Spiels werden auf zwei Prozessor-Threads vorbereitet: mehr Bilder pro Sekunde, wenn der Prozessor das Spiel ausbremst. Schalte es aus, wenn du Leistung verlierst oder das Spiel abstürzt.",
        L"EIN",
        L"AUS",
        L"NEUE VERSION",
        L"Eine neue Version von PGR4 ist erschienen: A zeigt ihre Neuerungen, die du bestätigst, bevor sie heruntergeladen und installiert wird. Deine Einstellungen, das HD-Paket, die DLC und die bereits vorbereiteten Shader bleiben erhalten.",
        L"Eine neue Version von PGR4 ist erschienen: A zeigt ihre Neuerungen und öffnet dann ihre Download-Seite.",
        L"Update wird heruntergeladen",
        L"Update wird installiert",
        L"Das Update konnte nicht installiert werden, es wurde nichts verändert: Seine Seite öffnet sich, damit du es selbst herunterladen kannst.",
        L"Schließe das Spiel vor dem Update.",
        L"ABBRECHEN",
        L"UPDATE",
        L"AKTUALISIEREN",
        L"ZURÜCK",
        L"TASTATUR",
        L"Mit der Tastatur als Spieler 1 oder Spieler 2 spielen, anstelle eines Controllers, und ihre Tasten wählen.",
        L"SPIELER 1",
        L"SPIELER 2",
        L"AUS",
        L"Die Tastatur als Spieler 1 oder Spieler 2: Sie nimmt den Platz dieses Controllers ein, die Controller die übrigen. Zum Wechseln auf die Pfeile klicken.",
        L"STANDARDTASTEN",
        L"Alle Tasten wieder wie ursprünglich, nach einer Bestätigung.",
        L"Ein Feld anklicken oder Eingabe drücken, dann die neue Taste (mit Umschalt, Strg oder Alt, falls gewünscht). Rechtsklick oder Entf: löschen. Zwei Tasten pro Knopf; in Rot: eine Taste auf zwei Knöpfen.",
        L"Die neue Taste drücken… Esc oder ein Klick zum Abbrechen.",
        L"Das Spiel nutzt diese Taste schon (F2, F5, die Konsole): wähle eine andere.",
        L"Diese Taste ist nicht nutzbar: wähle eine andere.",
        L"Alle Tasten wieder wie ursprünglich? Die gewählten Tasten gehen verloren.",
        L"KLICK",
        L"STEUERKREUZ",
        L"ONLINE-KONTO",
        L"Mit diesem Konto spielst du online. Es legt keinen neuen Spielstand an, sondern ist mit deinem bisherigen verknüpft. Nicht nötig, um allein, im geteilten Bildschirm oder über System Link zu spielen.",
        L"Nicht angemeldet",
        L"Passwort nötig",
        L"Angemeldet",
        L"KONTO ERSTELLEN",
        L"Ein Name, den die anderen Spieler sehen, und ein Passwort. Keine E-Mail-Adresse. Das Konto legt keinen neuen Spielstand an, sondern ist mit deinem bisherigen verknüpft.",
        L"ANMELDEN",
        L"Mit dem Namen und dem Passwort eines Kontos, das du schon hast. Dein Spielstand bleibt derselbe.",
        L"PASSWORT ÄNDERN",
        L"Fragt nach dem aktuellen Passwort, dann zweimal nach dem neuen.",
        L"ABMELDEN",
        L"Dieser PC vergisst das Konto. Das Konto besteht weiter: Sein Passwort öffnet es wieder.",
        L"KONTO LÖSCHEN",
        L"Löscht das Konto für immer, nach seinem Passwort und einer Bestätigung.",
        L"Dieses Konto für immer löschen? Das lässt sich nicht rückgängig machen.",
        L"NAME",
        L"Höchstens 15 Buchstaben und Ziffern, ohne Umlaute und Leerzeichen, beginnend mit einem Buchstaben.",
        L"PASSWORT",
        L"NEUES PASSWORT",
        L"AKTUELLES PASSWORT",
        L"NOCH EINMAL",
        L"Mindestens 6 Zeichen. Schreib es auf: Ein vergessenes Passwort kann weder wiederhergestellt noch erneut gesendet werden.",
        L"Dasselbe Passwort ein zweites Mal, um sicher zu sein.",
        L"Das Passwort dieses Kontos.",
        L"ANZEIGEN",
        L"VERBERGEN",
        L"LÖSCHEN",
        L"Einen Moment…",
        L"Das Konto ist erstellt und du bist angemeldet.",
        L"Du bist angemeldet.",
        L"Du bist abgemeldet.",
        L"Das Passwort ist geändert.",
        L"Das Konto ist gelöscht.",
        L"Dieser Name ist schon vergeben: Wähle einen anderen.",
        L"Falscher Name oder falsches Passwort.",
        L"Falsches Passwort.",
        L"Zu kurz: mindestens 6 Zeichen.",
        L"Die beiden Passwörter sind verschieden: Tippe das zweite noch einmal.",
        L"Nur Buchstaben ohne Umlaute, Ziffern und die üblichen Zeichen, ohne Leerzeichen.",
        L"Der Kontoserver antwortet nicht: Prüfe die Internetverbindung und versuche es noch einmal.",
        L"Zu viele Versuche: Warte ein paar Minuten und versuche es noch einmal.",
        L"Dieses Konto wurde gesperrt.",
        L"Dieses Konto gibt es nicht mehr.",
        L"Das hat nicht geklappt: Versuche es später noch einmal.",
        L"Das Konto konnte auf diesem PC nicht gespeichert werden.",
        L"Schließe das Spiel, bevor du das Konto änderst.",
        L"GRAFIKOPTIONEN",
        L"Anzeige und Grafik des Spiels, dieselben Einstellungen wie in seinen Menüs, und das Multithread-Rendering.",
        L"FENSTERMODUS",
        L"Rahmenlos: der ganze Bildschirm in der Auflösung des Desktops. Vollbild: Der Bildschirm wechselt zur Auflösung aus der nächsten Zeile.",
        L"FENSTER",
        L"RAHMENLOS",
        L"VOLLBILD",
        L"BILDSCHIRMAUFLÖSUNG",
        L"Die Auflösung, zu der der Bildschirm im Vollbild wechselt. Wird rahmenlos eine andere als die des Desktops gewählt, wechselt das Spiel zum Vollbild.",
        L"AUFLÖSUNGSSKALA",
        L"Die Auflösung, in der das Spiel gezeichnet wird, unabhängig vom Bildschirm. Je höher, desto feiner das Bild und desto mehr arbeitet die Grafikkarte.",
        L"BILDFORMAT",
        L"Die Form des Bildes. Auto: die des Bildschirms.",
        L"AUTO",
        L"BILDRATENLIMIT",
        L"Die Bilder pro Sekunde, die nicht überschritten werden. Ohne VSYNC begrenzt die Bildwiederholfrequenz das Spiel nicht mehr.",
        L"Jedes Bild wartet auf den Bildschirm: Es wird nie in zwei Teile zerschnitten.",
        L"HD-TEXTUREN",
        L"Die hochauflösenden Texturen anstelle der des Spiels, wenn ihr Paket installiert ist.",
        L"VERBESSERTE EFFEKTE",
        L"Neue Shader für die Autos, das Wasser und die nassen Straßen, mit der Umgebung im Wasser und auf nassen Straßen gespiegelt.",
        L"VERBESSERTE DETAILS",
        L"Die Details der Umgebung und die Entfernung, in der sie zu sehen sind. Original: die des Spiels. Je höher, desto mehr arbeitet der PC.",
        L"VERBESSERTES PUBLIKUM",
        L"Alle Zuschauer nahe der Kamera in 3D statt flacher Bilder für einen Teil von ihnen.",
        L"SCHEINWERFER-EFFEKT",
        L"Die Stärke des Lichtscheins um die Scheinwerfer der Autos. Voll: die des Originalspiels.",
        L"VOLL",
        L"MITTEL",
        L"LEICHT",
        L"UMGEBUNGSVERDECKUNG",
        L"GTAO: weiche Schatten, wo Flächen sich berühren oder vertiefen.",
        L"ANISOTROPIE",
        L"Die Schärfe schräg gesehener Texturen, etwa der Straße in der Ferne. Spiel: die des Originalspiels.",
        L"SPIEL",
        L"BEWEGUNGSUNSCHÄRFE",
        L"Die Bewegungsunschärfe des Spiels, in Rennen und ihren Wiederholungen.",
        L"EIN",
        L"AUS",
        L"EIN",
        L"AUS",
        L"Schließe das Spiel, bevor du seine Optionen änderst.",
        L"PAKET FEHLT",
        L"Das HD-Texturpaket ist nicht installiert: textures_hd.pak fehlt neben pgr4.exe oder ist unvollständig. Das Spiel behält seine eigenen Texturen.",
        L"KANTENGLÄTTUNG",
        L"QUALITÄT",
        L"NATIV (100 %)",
        L"QUALITÄT",
        L"AUSGEWOGEN",
        L"LEISTUNG",
        L"ULTRA-LEISTUNG",
        L"FRAME-GENERIERUNG",
        L"Die Glättung der Treppenkanten. MSAA: wie im Originalspiel. DLSS (RTX-Karten), FSR und XeSS (alle Karten) zeichnen das Spiel in geringerer Auflösung und setzen das Bild neu zusammen.",
        L"Die Anzahl der MSAA-Abtastungen. Je mehr, desto glatter die Kanten und desto mehr arbeitet die Grafikkarte.",
        L"Die Auflösung, aus der das Bild neu zusammengesetzt wird. Nativ: die volle Auflösung. Je niedriger, desto weniger arbeitet die Grafikkarte und desto weniger fein ist das Bild.",
        L"Bilder, die zwischen den vom Spiel gezeichneten erzeugt werden, für flüssigere Bewegungen.",
        L"Die Frame-Generierung benötigt DLSS, FSR oder XeSS in der Zeile KANTENGLÄTTUNG.",
        L"Mit DLSS benötigt die Frame-Generierung eine Karte ab RTX 40 und die in Windows aktivierte „Hardwarebeschleunigte GPU-Planung“.",
        L"Die Frame-Generierung ist mit dieser Auswahl nicht verfügbar.",
        L"SPIELORDNER / ISO",
        L"Der Ordner deiner PGR4-Kopie (mit default.xex) oder ihr ISO. Das Spiel liest direkt daraus, nichts wird kopiert: Lass alles an seinem Ort.",
        L"Wähle den Spielordner oder das ISO",
        L"Diesen Ordner wählen",
        L"Kein ISO eines Xbox 360-Spiels",
        L"Unvollständiges ISO: Das Dateiende fehlt",
        L"Beschädigtes oder unlesbares ISO",
        L"MEINE RADIOS",
        L"Deine eigenen Radiosender mit deiner Musik, zusätzlich zu denen des Spiels.",
        L"{} SENDER",
        L"NEUER SENDER",
        L"SONGS HINZUFÜGEN",
        L"Erstelle deinen ersten Sender und füge dann deine Musik hinzu.",
        L"Deine Sender kommen zu den Radios des Spiels hinzu: MP3, WMA, M4A, FLAC, OGG, OPUS, WAV oder AIFF.",
        L"Titel, Interpret, Album, Label und Jahr stammen aus den Angaben der Datei; ohne sie ist der Titel der Dateiname.",
        L"SONGS",
        L"UMBENENNEN",
        L"LÖSCHEN",
        L"HINZUFÜGEN",
        L"ENTFERNEN",
        L"„{s}“ und seinen {} Song löschen? Deine Originaldatei bleibt unberührt.|„{s}“ und seine {} Songs löschen? Deine Originaldateien bleiben unberührt.",
        L"„{s}“ löschen?",
        L"NAME DES SENDERS",
        L"Der Name des Senders, wie ihn das Spiel anzeigt: höchstens 34 Zeichen.",
        L"Songs oder ihren Ordner auswählen",
        L"Songs werden gelesen: {} / {m}",
        L"{} Song hinzugefügt.|{} Songs hinzugefügt.",
        L"Der Sender ist voll: {} weiterer wurde nicht übernommen.|Der Sender ist voll: {} weitere wurden nicht übernommen.",
        L"Die 190 Songs deiner Radios sind erreicht: {} weiterer wurde nicht übernommen.|Die 190 Songs deiner Radios sind erreicht: {} weitere wurden nicht übernommen.",
        L"{} geschützte Datei kann nicht gelesen werden.|{} geschützte Dateien können nicht gelesen werden.",
        L"{} Datei ist keine Musik, die das Spiel abspielen kann.|{} Dateien sind keine Musik, die das Spiel abspielen kann.",
        L"{} war schon in diesem Sender.|{} waren schon in diesem Sender.",
        L"Keine Musik in diesem Ordner.",
        L"{} nicht mehr auffindbarer Song wurde aus deinen Radios entfernt.|{} nicht mehr auffindbare Songs wurden aus deinen Radios entfernt.",
        L"{} Song dieses Senders liegt auf einem fehlenden Laufwerk: Er kommt mit ihm zurück.|{} Songs dieses Senders liegen auf einem fehlenden Laufwerk: Sie kommen mit ihm zurück.",
        L"Höchstens 24 Sender: Lösche einen, um einen neuen zu erstellen.",
        L"Die Liste deiner Sender (radios.json) ist beschädigt und kann nicht gelesen werden. Sie bleibt daneben unter dem Namen radios_damaged.json erhalten.",
        L"Die Liste deiner Sender konnte neben pgr4.exe nicht gespeichert werden: Nichts wurde geändert.",
        L"Das Spiel läuft: Was du hier änderst, gilt ab seinem nächsten Start.",
        L"Deine Songs werden geprüft…",
        L"Noch kein Song: Das Spiel zeigt diesen Sender, sobald er einen hat.",
        L"DIESEN PC TESTEN",
        L"DEIN PC WIRD GETESTET",
        L"Ein Rennen des Spiels wird im Hintergrund gemessen, ohne Bild und Ton, in der Auflösung deines Bildschirms (%s). Benutze den PC während des Tests nicht.",
        L"RENNEN WIRD GELADEN",
        L"DEINE EINSTELLUNGEN",
        L"ALLE EINSTELLUNGEN",
        L"AKTUELL",
        L"VORSCHLAG",
        L"ERGEBNIS",
        L"Bildschirm %s, %s Hz",
        L"Bilder/s\nmit deinen aktuellen\nEinstellungen",
        L"Bilder/s\nmit den\nvorgeschlagenen",
        L"An einer aufwendigen Stelle des Spiels gemessen, in der Auflösung deines Bildschirms. Alles andere bleibt, wie es ist.",
        L"Auch mit leichteren Einstellungen bleibt dieser PC in der Auflösung deines Bildschirms unter 60 Bildern/s: Das sind die besten gefundenen.",
        L"Deine aktuellen Einstellungen sind schon die, die der Test für diesen PC vorschlägt.",
        L"Der Test konnte nicht beendet werden: Es wurde nichts geändert.",
        L"ÜBERNEHMEN",
        L"Die vorgeschlagenen Einstellungen sind übernommen.",
        L"LENKRAD",
        L"Richte dein Lenkrad auf der Michelin-Strecke ein: Lenkung, Pedale und Tasten. Die Einstellung bleibt für dieses Lenkradmodell gespeichert.",
        L"Einzurichten",
        L"Die Michelin-Strecke starten, um dein Lenkrad einzurichten?",
        L"Dein Lenkrad ist noch nicht eingerichtet. Vor dem Spielen einrichten?",
        L"EINRICHTEN",
        L"Schließe das Spiel, bevor du dein Lenkrad einrichtest.",
    },
    {  // es
        L"JUGAR",
        L"Iniciar Project Gotham Racing 4. El botón Y lo inicia desde cualquier lugar.",
        L"Falta algo para jugar: mira las comprobaciones a la derecha.",
        L"CARPETA DEL JUEGO",
        L"La carpeta de tu copia de PGR4, la que contiene default.xex.",
        L"TITLE UPDATE 2",
        L"La carpeta de la Title Update 2: extraída (default.xexp) o como paquete de Xbox.",
        L"IDIOMA",
        L"El idioma del juego y de este lanzador.",
        L"RED SYSTEM LINK",
        L"La red principal del System Link. En automático, el juego busca en todas las redes (router, Radmin VPN…): inicia la VPN antes del juego.",
        L"AUTOMÁTICA",
        L"SALIR",
        L"Cerrar el lanzador.",
        L"INSTALAR VISUAL C++",
        L"El juego necesita Visual C++ Redistributable 2015-2022 (x64). Abre la página de descarga de Microsoft.",
        L"COMPROBACIONES",
        L"Juego",
        L"Title Update 2",
        L"Visual C++",
        L"Tarjeta gráfica",
        L"Sin definir: A para elegir",
        L"Encontrado",
        L"No se encuentra",
        L"Extraída",
        L"Paquete de Xbox",
        L"Versión no reconocida",
        L"Instalado",
        L"Falta",
        L"DLSS disponible",
        L"FSR (sin DLSS)",
        L"Ninguna tarjeta DirectX 12",
        L"ACEPTAR",
        L"SALIR",
        L"Elige la carpeta del juego (con default.xex)",
        L"Elige la carpeta de la Title Update 2",
        L"Esta carpeta no contiene default.xex.",
        L"No hay Title Update 2 en esta carpeta (default.xexp o paquete de Xbox).",
        L"No se pudo iniciar pgr4.exe: debe estar junto al lanzador.",
        L"JUGAR",
        L"NOMBRE DEL JUGADOR",
        L"Tu gamertag en el juego (el del jugador 2: el mismo con un 2).",
        L"De 1 a 15 letras, números o espacios, empezando por una letra.",
        L"No es PGR4 o versión desconocida",
        L"Integrada en el juego",
        L"Elige primero el juego",
        L"Demasiado antigua para el juego: requiere DirectX 12 con resource binding tier 2",
        L"DLC",
        L"La carpeta de tu contenido descargable de PGR4 (paquetes de Xbox), instalado al iniciar el juego.",
        L"Elige la carpeta de DLC",
        L"No hay ningún paquete DLC de PGR4 en esta carpeta.",
        L"Preparando los shaders",
        L"EFECTOS VOLUMÉTRICOS",
        L"Niebla y luces volumétricas en carrera. Activados: sus shaders también se preparan (primer inicio más largo).",
        L"ACTIVADOS",
        L"DESACTIVADOS",
        L"RENDERIZADO MULTIHILO",
        L"Los dibujos del juego se preparan en dos hilos del procesador: más imágenes por segundo cuando el procesador limita el juego. Desactívalo si pierdes rendimiento o si el juego se cierra inesperadamente.",
        L"ACTIVADO",
        L"DESACTIVADO",
        L"NUEVA VERSIÓN",
        L"Hay una nueva versión de PGR4: A muestra sus novedades, que confirmas antes de descargarla e instalarla. Se conservan tus ajustes, el pack HD, los DLC y los shaders ya preparados.",
        L"Hay una nueva versión de PGR4: A muestra sus novedades y luego abre su página de descarga.",
        L"Descargando la actualización",
        L"Instalando la actualización",
        L"No se pudo instalar la actualización y no se ha cambiado nada: se abre su página para que la descargues tú mismo.",
        L"Cierra el juego antes de actualizar.",
        L"CANCELAR",
        L"UPDATE",
        L"ACTUALIZAR",
        L"VOLVER",
        L"TECLADO",
        L"Jugar con el teclado como jugador 1 o jugador 2, en lugar de un mando, y elegir sus teclas.",
        L"JUGADOR 1",
        L"JUGADOR 2",
        L"DESACTIVADO",
        L"El teclado como jugador 1 o jugador 2: ocupa el lugar de ese mando y los mandos ocupan los demás. Haz clic en las flechas para cambiar.",
        L"TECLAS PREDETERMINADAS",
        L"Todas las teclas como al principio, tras una confirmación.",
        L"Haz clic en una casilla o pulsa Intro y luego la nueva tecla (con Mayús, Ctrl o Alt si quieres). Clic derecho o Supr: borrar. Dos teclas por botón; en rojo: una tecla en dos botones.",
        L"Pulsa la nueva tecla… Esc o un clic para cancelar.",
        L"El juego ya usa esta tecla (F2, F5, la consola): elige otra.",
        L"Esta tecla no se puede usar: elige otra.",
        L"¿Devolver todas las teclas a como estaban al principio? Las teclas elegidas se perderán.",
        L"CLIC",
        L"CRUCETA",
        L"CUENTA EN LÍNEA",
        L"Esta cuenta sirve para jugar en línea. No crea otra partida guardada: está vinculada a la que ya tienes. No hace falta para jugar solo, a pantalla dividida o por System Link.",
        L"Sin sesión iniciada",
        L"Contraseña necesaria",
        L"Sesión iniciada",
        L"CREAR UNA CUENTA",
        L"Un apodo, que ven los demás jugadores, y una contraseña. Sin correo electrónico. La cuenta no crea otra partida guardada: está vinculada a la que ya tienes.",
        L"INICIAR SESIÓN",
        L"Con el apodo y la contraseña de una cuenta que ya tienes. Conservas tu partida guardada.",
        L"CAMBIAR LA CONTRASEÑA",
        L"Pide la contraseña actual y luego dos veces la nueva.",
        L"CERRAR SESIÓN",
        L"Este PC olvida la cuenta. La cuenta sigue existiendo: su contraseña la vuelve a abrir.",
        L"ELIMINAR LA CUENTA",
        L"Borra la cuenta para siempre, tras su contraseña y una confirmación.",
        L"¿Eliminar esta cuenta para siempre? No se puede deshacer.",
        L"APODO",
        L"Hasta 15 letras y números, sin acentos ni espacios, empezando por una letra.",
        L"CONTRASEÑA",
        L"NUEVA CONTRASEÑA",
        L"CONTRASEÑA ACTUAL",
        L"OTRA VEZ",
        L"6 caracteres como mínimo. Apúntala: una contraseña olvidada no se puede recuperar ni volver a enviar.",
        L"La misma contraseña por segunda vez, para estar seguros.",
        L"La contraseña de esta cuenta.",
        L"MOSTRAR",
        L"OCULTAR",
        L"BORRAR",
        L"Un momento…",
        L"La cuenta está creada y has iniciado sesión.",
        L"Has iniciado sesión.",
        L"Has cerrado sesión.",
        L"La contraseña se ha cambiado.",
        L"La cuenta se ha eliminado.",
        L"Este apodo ya está en uso: elige otro.",
        L"Apodo o contraseña incorrectos.",
        L"Contraseña incorrecta.",
        L"Demasiado corta: 6 caracteres como mínimo.",
        L"Las dos contraseñas son distintas: escribe la segunda otra vez.",
        L"Solo letras sin acentos, números y los signos habituales, sin espacios.",
        L"El servidor de cuentas no responde: comprueba la conexión a Internet e inténtalo de nuevo.",
        L"Demasiados intentos: espera unos minutos e inténtalo de nuevo.",
        L"Esta cuenta ha sido bloqueada.",
        L"Esta cuenta ya no existe.",
        L"No ha funcionado: inténtalo más tarde.",
        L"No se pudo guardar la cuenta en este PC.",
        L"Cierra el juego antes de cambiar la cuenta.",
        L"OPCIONES GRÁFICAS",
        L"La pantalla y los gráficos del juego, los mismos ajustes que en sus menús, y el renderizado multihilo.",
        L"MODO DE VENTANA",
        L"Sin bordes: toda la pantalla, a la resolución del escritorio. Pantalla completa: la pantalla cambia a la resolución elegida en la línea siguiente.",
        L"VENTANA",
        L"SIN BORDES",
        L"PANTALLA COMPLETA",
        L"RESOLUCIÓN DE PANTALLA",
        L"La resolución que toma la pantalla en pantalla completa. En sin bordes, elegir otra distinta de la del escritorio cambia a pantalla completa.",
        L"ESCALA DE RESOLUCIÓN",
        L"La definición a la que se dibuja el juego, sea cual sea la de la pantalla. Cuanto más alta, más fina es la imagen y más trabaja la tarjeta gráfica.",
        L"FORMATO DE IMAGEN",
        L"La forma de la imagen. Auto: la de la pantalla.",
        L"AUTO",
        L"LÍMITE DE FPS",
        L"El número de imágenes por segundo que no se debe superar. Con VSYNC desactivado, la frecuencia de la pantalla ya no limita el juego.",
        L"Cada imagen espera el refresco de la pantalla: nunca se corta en dos.",
        L"TEXTURAS HD",
        L"Las texturas de alta definición en lugar de las del juego, cuando su paquete está instalado.",
        L"EFECTOS MEJORADOS",
        L"Nuevos shaders para los coches, el agua y las carreteras mojadas, con el decorado reflejado en el agua y en las carreteras mojadas.",
        L"DETALLES MEJORADOS",
        L"Los detalles del decorado y la distancia a la que se ven. Original: los del juego. Cuanto más alto, más trabaja el PC.",
        L"MULTITUD MEJORADA",
        L"Todos los espectadores cercanos a la cámara en 3D, en lugar de imágenes planas para una parte de ellos.",
        L"HALO DE LOS FAROS",
        L"La fuerza del halo alrededor de los faros de los coches. Completo: la del juego original.",
        L"COMPLETO",
        L"MEDIO",
        L"LIGERO",
        L"OCLUSIÓN AMBIENTAL",
        L"GTAO: sombras suaves donde las superficies se tocan o se hunden.",
        L"ANISOTROPÍA",
        L"La nitidez de las texturas vistas de lado, como la carretera a lo lejos. Juego: la del juego original.",
        L"JUEGO",
        L"DESENFOQUE DE MOVIMIENTO",
        L"El desenfoque de movimiento del juego, en carrera y en las repeticiones.",
        L"ACTIVADAS",
        L"DESACTIVADAS",
        L"ACTIVADA",
        L"DESACTIVADA",
        L"Cierra el juego antes de cambiar sus opciones.",
        L"SIN PAQUETE",
        L"El paquete de texturas HD no está instalado: textures_hd.pak falta junto a pgr4.exe o está incompleto. El juego conserva sus propias texturas.",
        L"ANTIALIASING",
        L"CALIDAD",
        L"NATIVA (100 %)",
        L"CALIDAD",
        L"EQUILIBRADA",
        L"RENDIMIENTO",
        L"ULTRA RENDIMIENTO",
        L"GENERACIÓN DE FOTOGRAMAS",
        L"El suavizado de los bordes dentados. MSAA: el del juego original. DLSS (tarjetas RTX), FSR y XeSS (todas las tarjetas) dibujan el juego a menor definición y reconstruyen la imagen.",
        L"El número de muestras del MSAA. Cuantas más haya, más lisos son los bordes y más trabaja la tarjeta gráfica.",
        L"La definición a partir de la que se reconstruye la imagen. Nativa: la definición completa. Cuanto más baja, menos trabaja la tarjeta gráfica y menos fina es la imagen.",
        L"Imágenes generadas entre las que dibuja el juego, para un movimiento más fluido.",
        L"La generación de fotogramas necesita DLSS, FSR o XeSS en la línea ANTIALIASING.",
        L"Con DLSS, la generación de fotogramas necesita una tarjeta RTX 40 o más reciente y la «Programación de GPU acelerada por hardware» activada en Windows.",
        L"La generación de fotogramas no está disponible con esta opción.",
        L"CARPETA DEL JUEGO / ISO",
        L"La carpeta de tu copia de PGR4 (con default.xex) o su ISO. El juego la lee directamente, sin copiar nada: déjala en su sitio.",
        L"Elige la carpeta del juego o su ISO",
        L"Elegir esta carpeta",
        L"No es un ISO de un juego de Xbox 360",
        L"ISO incompleto: falta el final del archivo",
        L"ISO dañado o ilegible",
        L"MIS RADIOS",
        L"Tus propias emisoras de radio, con tu música, además de las del juego.",
        L"{} EMISORA|{} EMISORAS",
        L"NUEVA EMISORA",
        L"AÑADIR CANCIONES",
        L"Crea tu primera emisora y añádele tu música.",
        L"Tus emisoras se suman a las radios del juego: MP3, WMA, M4A, FLAC, OGG, OPUS, WAV o AIFF.",
        L"El título, el artista, el álbum, el sello y el año salen de la información del archivo; sin ella, el título es el nombre del archivo.",
        L"CANCIONES",
        L"RENOMBRAR",
        L"ELIMINAR",
        L"AÑADIR",
        L"QUITAR",
        L"¿Eliminar «{s}» y su canción? Tu archivo original no se toca.|¿Eliminar «{s}» y sus {} canciones? Tus archivos originales no se tocan.",
        L"¿Eliminar «{s}»?",
        L"NOMBRE DE LA EMISORA",
        L"El nombre de la emisora, tal como lo mostrará el juego: 34 caracteres como máximo.",
        L"Elegir canciones, o su carpeta",
        L"Leyendo las canciones: {} / {m}",
        L"{} canción añadida.|{} canciones añadidas.",
        L"La emisora está llena: {} más no se ha añadido.|La emisora está llena: {} más no se han añadido.",
        L"Se ha llegado a las 190 canciones de tus radios: {} más no se ha añadido.|Se ha llegado a las 190 canciones de tus radios: {} más no se han añadido.",
        L"{} archivo protegido no se puede leer.|{} archivos protegidos no se pueden leer.",
        L"{} archivo no es música que el juego pueda reproducir.|{} archivos no son música que el juego pueda reproducir.",
        L"{} ya estaba en esta emisora.|{} ya estaban en esta emisora.",
        L"No hay música en esta carpeta.",
        L"{} canción que ya no se encuentra se ha quitado de tus radios.|{} canciones que ya no se encuentran se han quitado de tus radios.",
        L"{} canción de esta emisora está en un disco ausente: volverá con él.|{} canciones de esta emisora están en un disco ausente: volverán con él.",
        L"24 emisoras como máximo: elimina una para crear otra.",
        L"La lista de tus emisoras (radios.json) está dañada y no se puede leer. Se conserva al lado con el nombre radios_damaged.json.",
        L"No se ha podido guardar la lista de tus emisoras junto a pgr4.exe: no se ha cambiado nada.",
        L"El juego está abierto: lo que cambies aquí estará la próxima vez que se inicie.",
        L"Comprobando tus canciones…",
        L"Aún no hay canciones: el juego mostrará esta emisora en cuanto tenga una.",
        L"PROBAR ESTE PC",
        L"PRUEBA DE TU PC",
        L"Se está midiendo una carrera del juego en segundo plano, sin imagen ni sonido, a la resolución de tu pantalla (%s). No uses el PC durante la prueba.",
        L"CARGANDO LA CARRERA",
        L"TUS AJUSTES ACTUALES",
        L"TODOS LOS AJUSTES",
        L"ACTUAL",
        L"PROPUESTO",
        L"RESULTADO",
        L"Pantalla %s a %s Hz",
        L"imágenes/s\ncon tus ajustes\nactuales",
        L"imágenes/s\ncon los ajustes\npropuestos",
        L"Medido en un lugar cargado del juego, a la resolución de tu pantalla. Tus demás ajustes no cambian.",
        L"Incluso con ajustes más ligeros, este PC no llega a 60 imágenes/s a la resolución de tu pantalla: son los mejores que hay.",
        L"Tus ajustes actuales ya son los que la prueba propone para este PC.",
        L"La prueba no ha podido terminar: no se ha cambiado nada.",
        L"APLICAR",
        L"Los ajustes propuestos se han aplicado.",
        L"VOLANTE",
        L"Configura tu volante en la pista Michelin: la dirección, los pedales y los botones. El ajuste se guarda para este modelo de volante.",
        L"Por configurar",
        L"¿Abrir la pista Michelin para configurar tu volante?",
        L"Tu volante aún no está configurado. ¿Configurarlo antes de jugar?",
        L"CONFIGURAR",
        L"Cierra el juego antes de configurar tu volante.",
    },
    {  // it
        L"GIOCA",
        L"Avvia Project Gotham Racing 4. Y lo avvia da qualsiasi punto.",
        L"Manca qualcosa per giocare: vedi i controlli a destra.",
        L"CARTELLA DEL GIOCO",
        L"La cartella della tua copia di PGR4, quella che contiene default.xex.",
        L"TITLE UPDATE 2",
        L"La cartella della Title Update 2: estratta (default.xexp) o come pacchetto Xbox.",
        L"LINGUA",
        L"La lingua del gioco e di questo launcher.",
        L"RETE SYSTEM LINK",
        L"La rete principale del System Link. In automatico, il gioco cerca su tutte le reti (router, Radmin VPN…): avvia la VPN prima del gioco.",
        L"AUTOMATICA",
        L"ESCI",
        L"Chiudi il launcher.",
        L"INSTALLA VISUAL C++",
        L"Il gioco richiede Visual C++ Redistributable 2015-2022 (x64). Apre la pagina di download di Microsoft.",
        L"CONTROLLI",
        L"Gioco",
        L"Title Update 2",
        L"Visual C++",
        L"Scheda video",
        L"Non impostata: A per scegliere",
        L"Trovato",
        L"Non presente",
        L"Estratta",
        L"Pacchetto Xbox",
        L"Versione non riconosciuta",
        L"Installato",
        L"Mancante",
        L"DLSS disponibile",
        L"FSR (niente DLSS)",
        L"Nessuna scheda DirectX 12",
        L"CONFERMA",
        L"ESCI",
        L"Scegli la cartella del gioco (con default.xex)",
        L"Scegli la cartella della Title Update 2",
        L"Questa cartella non contiene default.xex.",
        L"Nessuna Title Update 2 in questa cartella (default.xexp o pacchetto Xbox).",
        L"Impossibile avviare pgr4.exe: deve trovarsi accanto al launcher.",
        L"GIOCA",
        L"NOME GIOCATORE",
        L"Il tuo gamertag nel gioco (quello del giocatore 2: lo stesso con un 2).",
        L"Da 1 a 15 lettere, cifre o spazi, iniziando con una lettera.",
        L"Non è PGR4 o versione sconosciuta",
        L"Integrata nel gioco",
        L"Scegli prima il gioco",
        L"Troppo vecchia per il gioco: serve DirectX 12 con resource binding tier 2",
        L"DLC",
        L"La cartella dei contenuti scaricabili di PGR4 (pacchetti Xbox), installati all'avvio del gioco.",
        L"Scegli la cartella dei DLC",
        L"Nessun pacchetto DLC di PGR4 in questa cartella.",
        L"Preparazione degli shader",
        L"EFFETTI VOLUMETRICI",
        L"Nebbia e luci volumetriche in gara. Attivati: anche i loro shader vengono preparati (primo avvio più lungo).",
        L"ATTIVATI",
        L"DISATTIVATI",
        L"RENDERING MULTITHREAD",
        L"I disegni del gioco vengono preparati su due thread del processore: più fotogrammi al secondo quando il processore limita il gioco. Disattivalo se perdi prestazioni o se il gioco si arresta in modo anomalo.",
        L"ATTIVATO",
        L"DISATTIVATO",
        L"NUOVA VERSIONE",
        L"È uscita una nuova versione di PGR4: A mostra le sue novità, da confermare prima di scaricarla e installarla. Le tue impostazioni, il pacchetto HD, i DLC e gli shader già preparati vengono conservati.",
        L"È uscita una nuova versione di PGR4: A mostra le sue novità, poi apre la sua pagina di download.",
        L"Download dell'aggiornamento",
        L"Installazione dell'aggiornamento",
        L"Impossibile installare l'aggiornamento, non è stato modificato nulla: si apre la sua pagina per scaricarlo manualmente.",
        L"Chiudi il gioco prima dell'aggiornamento.",
        L"ANNULLA",
        L"UPDATE",
        L"AGGIORNA",
        L"INDIETRO",
        L"TASTIERA",
        L"Gioca con la tastiera come giocatore 1 o giocatore 2, al posto di un controller, e scegli i suoi tasti.",
        L"GIOCATORE 1",
        L"GIOCATORE 2",
        L"DISATTIVATA",
        L"La tastiera come giocatore 1 o giocatore 2: prende il posto di quel controller, i controller prendono gli altri. Clicca sulle frecce per cambiare.",
        L"TASTI PREDEFINITI",
        L"Tutti i tasti come all'inizio, dopo una conferma.",
        L"Clicca su una casella o premi Invio, poi il nuovo tasto (con Maiusc, Ctrl o Alt se vuoi). Clic destro o Canc: cancella. Due tasti per pulsante; in rosso: un tasto su due pulsanti.",
        L"Premi il nuovo tasto… Esc o un clic per annullare.",
        L"Il gioco usa già questo tasto (F2, F5, la console): scegline un altro.",
        L"Questo tasto non si può usare: scegline un altro.",
        L"Riportare tutti i tasti come all'inizio? I tasti scelti andranno persi.",
        L"CLIC",
        L"CROCE",
        L"ACCOUNT ONLINE",
        L"Questo account ti permette di giocare online. Non crea un nuovo salvataggio: è collegato a quello che hai già. Non serve per giocare da solo, a schermo diviso o in System Link.",
        L"Accesso non eseguito",
        L"Password necessaria",
        L"Accesso eseguito",
        L"CREA UN ACCOUNT",
        L"Un nickname, visto dagli altri giocatori, e una password. Nessun indirizzo e-mail. L'account non crea un nuovo salvataggio: è collegato a quello che hai già.",
        L"ACCEDI",
        L"Con il nickname e la password di un account che hai già. Il tuo salvataggio resta lo stesso.",
        L"CAMBIA LA PASSWORD",
        L"Chiede la password attuale, poi due volte quella nuova.",
        L"ESCI DALL'ACCOUNT",
        L"Questo PC dimentica l'account. L'account esiste ancora: la sua password lo riapre.",
        L"ELIMINA L'ACCOUNT",
        L"Cancella l'account per sempre, dopo la password e una conferma.",
        L"Eliminare questo account per sempre? Non si può tornare indietro.",
        L"NICKNAME",
        L"Al massimo 15 lettere e cifre, senza accenti né spazi, iniziando con una lettera.",
        L"PASSWORD",
        L"NUOVA PASSWORD",
        L"PASSWORD ATTUALE",
        L"ANCORA UNA VOLTA",
        L"Almeno 6 caratteri. Annotala: una password dimenticata non può essere recuperata né rinviata.",
        L"La stessa password una seconda volta, per sicurezza.",
        L"La password di questo account.",
        L"MOSTRA",
        L"NASCONDI",
        L"CANCELLA",
        L"Un momento…",
        L"L'account è stato creato e l'accesso è eseguito.",
        L"Accesso eseguito.",
        L"Sei uscito dall'account.",
        L"La password è stata cambiata.",
        L"L'account è stato eliminato.",
        L"Questo nickname è già in uso: scegline un altro.",
        L"Nickname o password errati.",
        L"Password errata.",
        L"Troppo corta: almeno 6 caratteri.",
        L"Le due password sono diverse: riscrivi la seconda.",
        L"Solo lettere senza accenti, cifre e i segni abituali, senza spazi.",
        L"Il server degli account non risponde: controlla la connessione Internet, poi riprova.",
        L"Troppi tentativi: aspetta qualche minuto, poi riprova.",
        L"Questo account è stato bloccato.",
        L"Questo account non esiste più.",
        L"Non ha funzionato: riprova più tardi.",
        L"Impossibile salvare l'account su questo PC.",
        L"Chiudi il gioco prima di cambiare l'account.",
        L"OPZIONI GRAFICHE",
        L"Lo schermo e la grafica del gioco, le stesse impostazioni dei suoi menu, e il rendering multithread.",
        L"MODALITÀ FINESTRA",
        L"Senza bordi: tutto lo schermo, alla risoluzione del desktop. Schermo intero: lo schermo passa alla risoluzione scelta nella riga seguente.",
        L"FINESTRA",
        L"SENZA BORDI",
        L"SCHERMO INTERO",
        L"RISOLUZIONE SCHERMO",
        L"La risoluzione che lo schermo assume a schermo intero. In senza bordi, sceglierne una diversa da quella del desktop fa passare a schermo intero.",
        L"SCALA DI RISOLUZIONE",
        L"La definizione a cui viene disegnato il gioco, qualunque sia quella dello schermo. Più è alta, più l'immagine è fine e più lavora la scheda grafica.",
        L"FORMATO IMMAGINE",
        L"La forma dell'immagine. Auto: quella dello schermo.",
        L"AUTO",
        L"LIMITE FPS",
        L"Il numero di fotogrammi al secondo da non superare. Con VSYNC disattivato, la frequenza dello schermo non limita più il gioco.",
        L"Ogni fotogramma attende l'aggiornamento dello schermo: l'immagine non è mai tagliata in due.",
        L"TEXTURE HD",
        L"Le texture ad alta definizione al posto di quelle del gioco, quando il loro pacchetto è installato.",
        L"EFFETTI MIGLIORATI",
        L"Nuovi shader per le auto, l'acqua e le strade bagnate, con lo scenario riflesso nell'acqua e sulle strade bagnate.",
        L"DETTAGLI MIGLIORATI",
        L"I dettagli dello scenario e la distanza a cui si vedono. Original: quelli del gioco. Più è alto, più lavora il PC.",
        L"FOLLA MIGLIORATA",
        L"Tutti gli spettatori vicini alla telecamera in 3D, invece di immagini piatte per una parte di loro.",
        L"ALONE DEI FARI",
        L"La forza dell'alone attorno ai fari delle auto. Completo: quella del gioco originale.",
        L"COMPLETO",
        L"MEDIO",
        L"LEGGERO",
        L"OCCLUSIONE AMBIENTALE",
        L"GTAO: ombre morbide dove le superfici si toccano o rientrano.",
        L"ANISOTROPIA",
        L"La nitidezza delle texture viste di sbieco, come la strada in lontananza. Gioco: quella del gioco originale.",
        L"GIOCO",
        L"SFOCATURA DI MOVIMENTO",
        L"La sfocatura di movimento del gioco, in gara e nei replay.",
        L"ATTIVATE",
        L"DISATTIVATE",
        L"ATTIVATA",
        L"DISATTIVATA",
        L"Chiudi il gioco prima di cambiare le sue opzioni.",
        L"PACCHETTO ASSENTE",
        L"Il pacchetto di texture HD non è installato: textures_hd.pak manca accanto a pgr4.exe o è incompleto. Il gioco mantiene le proprie texture.",
        L"ANTIALIASING",
        L"QUALITÀ",
        L"NATIVA (100 %)",
        L"QUALITÀ",
        L"BILANCIATA",
        L"PRESTAZIONI",
        L"ULTRA PRESTAZIONI",
        L"GENERAZIONE FOTOGRAMMI",
        L"La levigatura dei contorni a scaletta. MSAA: quella del gioco originale. DLSS (schede RTX), FSR e XeSS (tutte le schede) disegnano il gioco a una definizione più bassa e ricostruiscono l'immagine.",
        L"Il numero di campioni dell'MSAA. Più sono, più i contorni sono lisci e più lavora la scheda grafica.",
        L"La definizione da cui viene ricostruita l'immagine. Nativa: la definizione intera. Più è bassa, meno lavora la scheda grafica e meno fine è l'immagine.",
        L"Immagini generate tra quelle disegnate dal gioco, per un movimento più fluido.",
        L"La generazione di fotogrammi richiede DLSS, FSR o XeSS alla riga ANTIALIASING.",
        L"Con DLSS, la generazione di fotogrammi richiede una scheda RTX 40 o più recente e la \"Pianificazione GPU con accelerazione hardware\" attivata in Windows.",
        L"La generazione di fotogrammi non è disponibile con questa scelta.",
        L"CARTELLA DEL GIOCO / ISO",
        L"La cartella della tua copia di PGR4 (con default.xex) o la sua ISO. Il gioco la legge direttamente, senza copiare nulla: lasciala al suo posto.",
        L"Scegli la cartella del gioco o la sua ISO",
        L"Scegli questa cartella",
        L"Non è l'ISO di un gioco Xbox 360",
        L"ISO incompleto: manca la fine del file",
        L"ISO danneggiato o illeggibile",
        L"LE MIE RADIO",
        L"Le tue stazioni radio, con la tua musica, in più di quelle del gioco.",
        L"{} STAZIONE|{} STAZIONI",
        L"NUOVA STAZIONE",
        L"AGGIUNGI BRANI",
        L"Crea la tua prima stazione, poi aggiungi la tua musica.",
        L"Le tue stazioni si aggiungono alle radio del gioco: MP3, WMA, M4A, FLAC, OGG, OPUS, WAV o AIFF.",
        L"Titolo, artista, album, etichetta e anno vengono dalle informazioni del file; senza, il titolo è il nome del file.",
        L"BRANI",
        L"RINOMINA",
        L"ELIMINA",
        L"AGGIUNGI",
        L"TOGLI",
        L"Eliminare \"{s}\" e il suo brano? Il tuo file originale non viene toccato.|Eliminare \"{s}\" e i suoi {} brani? I tuoi file originali non vengono toccati.",
        L"Eliminare \"{s}\"?",
        L"NOME DELLA STAZIONE",
        L"Il nome della stazione, come lo mostrerà il gioco: al massimo 34 caratteri.",
        L"Scegli dei brani, o la loro cartella",
        L"Lettura dei brani: {} / {m}",
        L"{} brano aggiunto.|{} brani aggiunti.",
        L"La stazione è piena: {} altro non è stato preso.|La stazione è piena: {} altri non sono stati presi.",
        L"Raggiunti i 190 brani delle tue radio: {} altro non è stato preso.|Raggiunti i 190 brani delle tue radio: {} altri non sono stati presi.",
        L"{} file protetto non può essere letto.|{} file protetti non possono essere letti.",
        L"{} file non è musica che il gioco può riprodurre.|{} file non sono musica che il gioco può riprodurre.",
        L"{} era già in questa stazione.|{} erano già in questa stazione.",
        L"Nessuna musica in questa cartella.",
        L"{} brano non più trovato è stato tolto dalle tue radio.|{} brani non più trovati sono stati tolti dalle tue radio.",
        L"{} brano di questa stazione è su un disco assente: tornerà con lui.|{} brani di questa stazione sono su un disco assente: torneranno con lui.",
        L"Al massimo 24 stazioni: eliminane una per crearne un'altra.",
        L"L'elenco delle tue stazioni (radios.json) è danneggiato e non può essere letto. È conservato accanto con il nome radios_damaged.json.",
        L"Non è stato possibile salvare l'elenco delle tue stazioni accanto a pgr4.exe: nulla è stato cambiato.",
        L"Il gioco è aperto: ciò che cambi qui ci sarà al suo prossimo avvio.",
        L"Controllo dei tuoi brani…",
        L"Ancora nessun brano: il gioco mostrerà questa stazione appena ne avrà uno.",
        L"PROVA QUESTO PC",
        L"PROVA DEL TUO PC",
        L"Una gara del gioco viene misurata in background, senza immagini né suoni, alla risoluzione del tuo schermo (%s). Non usare il PC durante la prova.",
        L"CARICAMENTO DELLA GARA",
        L"LE TUE IMPOSTAZIONI",
        L"TUTTE LE IMPOSTAZIONI",
        L"ATTUALE",
        L"PROPOSTO",
        L"RISULTATO",
        L"Schermo %s a %s Hz",
        L"immagini/s\ncon le tue\nimpostazioni attuali",
        L"immagini/s\ncon le impostazioni\nproposte",
        L"Misurato in un punto impegnativo del gioco, alla risoluzione del tuo schermo. Le altre impostazioni non cambiano.",
        L"Anche con impostazioni più leggere, questo PC resta sotto le 60 immagini/s alla risoluzione del tuo schermo: queste sono le migliori trovate.",
        L"Le tue impostazioni attuali sono già quelle che la prova propone per questo PC.",
        L"La prova non è arrivata alla fine: non è stato cambiato nulla.",
        L"APPLICA",
        L"Le impostazioni proposte sono state applicate.",
        L"VOLANTE",
        L"Configura il tuo volante sulla pista Michelin: lo sterzo, i pedali e i tasti. L'impostazione resta salvata per questo modello di volante.",
        L"Da configurare",
        L"Avviare la pista Michelin per configurare il volante?",
        L"Il volante non è ancora configurato. Configurarlo prima di giocare?",
        L"CONFIGURA",
        L"Chiudi il gioco prima di configurare il volante.",
    },
    {  // cz
        L"HRÁT",
        L"Spustit Project Gotham Racing 4. Tlačítko Y ji spustí odkudkoli.",
        L"Něco chybí: viz kontroly vpravo.",
        L"SLOŽKA HRY",
        L"Složka vaší kopie PGR4, ta se souborem default.xex.",
        L"TITLE UPDATE 2",
        L"Složka Title Update 2: rozbalená (default.xexp) nebo jako balíček Xbox.",
        L"JAZYK",
        L"Jazyk hry a tohoto spouštěče.",
        L"SÍŤ SYSTEM LINK",
        L"Hlavní síť pro System Link. V automatickém režimu hra hledá ve všech sítích (LAN, Radmin VPN…): spusťte VPN před hrou.",
        L"AUTOMATICKY",
        L"KONEC",
        L"Zavřít spouštěč.",
        L"INSTALOVAT VISUAL C++",
        L"Hra potřebuje Visual C++ Redistributable 2015-2022 (x64). Otevře stránku pro stažení od Microsoftu.",
        L"KONTROLY",
        L"Hra",
        L"Title Update 2",
        L"Visual C++",
        L"Grafická karta",
        L"Nenastaveno: A pro výběr",
        L"Nalezeno",
        L"Nenalezeno",
        L"Rozbalená",
        L"Balíček Xbox",
        L"Neznámá verze",
        L"Nainstalováno",
        L"Chybí",
        L"DLSS k dispozici",
        L"FSR (bez DLSS)",
        L"Žádná karta DirectX 12",
        L"POTVRDIT",
        L"KONEC",
        L"Vyberte složku hry (s default.xex)",
        L"Vyberte složku Title Update 2",
        L"Tato složka neobsahuje default.xex.",
        L"V této složce není Title Update 2 (default.xexp ani balíček Xbox).",
        L"pgr4.exe nelze spustit: musí být vedle spouštěče.",
        L"HRÁT",
        L"JMÉNO HRÁČE",
        L"Vaše jméno ve hře (hráč 2: stejné s číslem 2).",
        L"1 až 15 písmen, číslic nebo mezer, na začátku písmeno.",
        L"Není to PGR4 nebo neznámá verze",
        L"Součástí hry",
        L"Nejprve vyberte hru",
        L"Pro hru příliš stará: vyžaduje DirectX 12 s resource binding tier 2",
        L"DLC",
        L"Složka se stahovatelným obsahem PGR4 (balíčky Xbox), instalovaným při spuštění hry.",
        L"Vyberte složku s DLC",
        L"V této složce není žádný balíček DLC pro PGR4.",
        L"Příprava shaderů",
        L"OBJEMOVÉ EFEKTY",
        L"Objemová mlha a světla v závodech. Zapnuto: připraví se i jejich shadery (delší první spuštění).",
        L"ZAPNUTO",
        L"VYPNUTO",
        L"VÍCEVLÁKNOVÉ VYKRESLOVÁNÍ",
        L"Vykreslovací příkazy hry se připravují ve dvou vláknech procesoru: více snímků za sekundu, když hru brzdí procesor. Vypněte ho, pokud ztrácíte výkon nebo pokud hra padá.",
        L"ZAPNUTO",
        L"VYPNUTO",
        L"NOVÁ VERZE",
        L"Vyšla nová verze PGR4: A ukáže její novinky, které potvrdíte před stažením a instalací. Vaše nastavení, HD balíček, DLC a již připravené shadery zůstanou zachovány.",
        L"Vyšla nová verze PGR4: A ukáže její novinky a pak otevře její stránku ke stažení.",
        L"Stahování aktualizace",
        L"Instalace aktualizace",
        L"Aktualizaci se nepodařilo nainstalovat a nic nebylo změněno: otevře se její stránka, abyste si ji stáhli sami.",
        L"Před aktualizací ukončete hru.",
        L"ZRUŠIT",
        L"UPDATE",
        L"AKTUALIZOVAT",
        L"ZPĚT",
        L"KLÁVESNICE",
        L"Hrát na klávesnici jako hráč 1 nebo hráč 2 místo ovladače a zvolit její klávesy.",
        L"HRÁČ 1",
        L"HRÁČ 2",
        L"VYPNUTO",
        L"Klávesnice jako hráč 1 nebo hráč 2: zaujme místo toho ovladače, ovladače zaujmou ostatní. Změna kliknutím na šipky.",
        L"VÝCHOZÍ KLÁVESY",
        L"Všechny klávesy jako na začátku, po potvrzení.",
        L"Klikněte na políčko nebo stiskněte Enter, pak novou klávesu (případně s Shift, Ctrl nebo Alt). Pravé tlačítko myši nebo Delete: smazat. Dvě klávesy na tlačítko; červeně: klávesa na dvou tlačítkách.",
        L"Stiskněte novou klávesu… Esc nebo kliknutí zruší.",
        L"Tuto klávesu už používá hra (F2, F5, konzole): zvolte jinou.",
        L"Tuto klávesu nelze použít: zvolte jinou.",
        L"Vrátit všechny klávesy do původního stavu? Zvolené klávesy budou ztraceny.",
        L"STISK",
        L"KŘÍŽOVÝ OVLADAČ",
        L"ONLINE ÚČET",
        L"Tento účet slouží ke hraní online. Nevytváří novou uloženou hru: je propojen s tou, kterou už máte. Pro hru jednoho hráče, dělenou obrazovku ani System Link není potřeba.",
        L"Nepřihlášen",
        L"Je potřeba heslo",
        L"Přihlášen",
        L"VYTVOŘIT ÚČET",
        L"Přezdívka, kterou vidí ostatní hráči, a heslo. Žádná e-mailová adresa. Účet nevytváří novou uloženou hru: je propojen s tou, kterou už máte.",
        L"PŘIHLÁSIT SE",
        L"Přezdívkou a heslem účtu, který už máte. Vaše uložená hra zůstává stejná.",
        L"ZMĚNIT HESLO",
        L"Zeptá se na současné heslo a pak dvakrát na nové.",
        L"ODHLÁSIT SE",
        L"Tento počítač účet zapomene. Účet dál existuje: jeho heslo ho znovu otevře.",
        L"SMAZAT ÚČET",
        L"Smaže účet navždy, po zadání hesla a potvrzení.",
        L"Smazat tento účet navždy? Nelze to vrátit zpět.",
        L"PŘEZDÍVKA",
        L"Nejvýše 15 písmen a číslic, bez diakritiky a mezer, na začátku písmeno.",
        L"HESLO",
        L"NOVÉ HESLO",
        L"SOUČASNÉ HESLO",
        L"JEŠTĚ JEDNOU",
        L"Nejméně 6 znaků. Zapište si ho: zapomenuté heslo nelze obnovit ani znovu poslat.",
        L"Stejné heslo podruhé, pro jistotu.",
        L"Heslo tohoto účtu.",
        L"ZOBRAZIT",
        L"SKRÝT",
        L"SMAZAT",
        L"Okamžik…",
        L"Účet je vytvořen a jste přihlášeni.",
        L"Jste přihlášeni.",
        L"Jste odhlášeni.",
        L"Heslo je změněno.",
        L"Účet je smazán.",
        L"Tato přezdívka je už obsazená: zvolte jinou.",
        L"Nesprávná přezdívka nebo heslo.",
        L"Nesprávné heslo.",
        L"Příliš krátké: nejméně 6 znaků.",
        L"Hesla se liší: napište druhé znovu.",
        L"Jen písmena bez diakritiky, číslice a běžné znaky, bez mezer.",
        L"Server účtů neodpovídá: zkontrolujte připojení k internetu a zkuste to znovu.",
        L"Příliš mnoho pokusů: počkejte několik minut a zkuste to znovu.",
        L"Tento účet byl zablokován.",
        L"Tento účet už neexistuje.",
        L"Nepodařilo se to: zkuste to později.",
        L"Účet se na tomto počítači nepodařilo uložit.",
        L"Před změnou účtu ukončete hru.",
        L"MOŽNOSTI GRAFIKY",
        L"Zobrazení a grafika hry, stejná nastavení jako v jejích nabídkách, a vícevláknové vykreslování.",
        L"REŽIM OKNA",
        L"Bez okrajů: celá obrazovka v rozlišení plochy. Celá obrazovka: obrazovka se přepne do rozlišení vybraného na dalším řádku.",
        L"V OKNĚ",
        L"BEZ OKRAJŮ",
        L"CELÁ OBRAZOVKA",
        L"ROZLIŠENÍ OBRAZOVKY",
        L"Rozlišení, do kterého se obrazovka přepne v režimu celé obrazovky. V režimu bez okrajů volba jiného než rozlišení plochy přepne na celou obrazovku.",
        L"ŠKÁLOVÁNÍ ROZLIŠENÍ",
        L"Rozlišení, ve kterém se hra vykresluje, bez ohledu na obrazovku. Čím vyšší, tím jemnější obraz a tím více práce pro grafickou kartu.",
        L"POMĚR STRAN",
        L"Tvar obrazu. Auto: podle obrazovky.",
        L"AUTO",
        L"LIMIT SNÍMKŮ/S",
        L"Počet snímků za sekundu, který se nemá překročit. S vypnutým VSYNC už hru neomezuje obnovovací frekvence obrazovky.",
        L"Každý snímek čeká na obnovení obrazovky: obraz se nikdy nerozdělí na dvě části.",
        L"TEXTURY HD",
        L"Textury ve vysokém rozlišení místo textur hry, pokud je nainstalován jejich balíček.",
        L"VYLEPŠENÉ EFEKTY",
        L"Nové shadery pro auta, vodu a mokré silnice, s okolím odraženým ve vodě a na mokrých silnicích.",
        L"VYLEPŠENÉ DETAILY",
        L"Detaily okolí a vzdálenost, na kterou jsou vidět. Original: podle hry. Čím vyšší, tím více práce pro PC.",
        L"VYLEPŠENÝ DAV",
        L"Všichni diváci poblízku kamery ve 3D místo plochých obrázků u části z nich.",
        L"SVIT SVĚTLOMETŮ",
        L"Síla záře kolem světlometů aut. Plný: jako v původní hře.",
        L"PLNÝ",
        L"STŘEDNÍ",
        L"LEHKÝ",
        L"OKOLNÍ OKLUZE",
        L"GTAO: jemné stíny tam, kde se plochy dotýkají nebo prohlubují.",
        L"ANIZOTROPIE",
        L"Ostrost textur viděných zešikma, například silnice v dálce. Hra: jako v původní hře.",
        L"HRA",
        L"ROZMAZÁNÍ POHYBEM",
        L"Rozmazání pohybem ze hry, v závodech a jejich záznamech.",
        L"ZAPNUTO",
        L"VYPNUTO",
        L"ZAPNUTO",
        L"VYPNUTO",
        L"Před změnou možností ukončete hru.",
        L"BALÍČEK CHYBÍ",
        L"Balíček HD textur není nainstalován: textures_hd.pak vedle pgr4.exe chybí nebo je neúplný. Hra si ponechá vlastní textury.",
        L"VYHLAZOVÁNÍ HRAN",
        L"KVALITA",
        L"NATIVNÍ (100 %)",
        L"KVALITA",
        L"VYVÁŽENÁ",
        L"VÝKON",
        L"ULTRA VÝKON",
        L"GENEROVÁNÍ SNÍMKŮ",
        L"Vyhlazování zubatých hran. MSAA: jako v původní hře. DLSS (karty RTX), FSR a XeSS (všechny karty) kreslí hru v nižším rozlišení a obraz znovu složí.",
        L"Počet vzorků MSAA. Čím je jich víc, tím jsou hrany hladší a tím víc grafická karta pracuje.",
        L"Rozlišení, ze kterého se obraz skládá. Nativní: plné rozlišení. Čím je nižší, tím méně grafická karta pracuje a tím je obraz méně jemný.",
        L"Snímky generované mezi těmi, které hra kreslí, pro plynulejší pohyb.",
        L"Generování snímků vyžaduje DLSS, FSR nebo XeSS na řádku VYHLAZOVÁNÍ HRAN.",
        L"S DLSS vyžaduje generování snímků kartu RTX 40 nebo novější a ve Windows zapnuté „Plánování GPU s hardwarovou akcelerací“.",
        L"Generování snímků není s touto volbou k dispozici.",
        L"SLOŽKA HRY / ISO",
        L"Složka vaší kopie PGR4 (s default.xex), nebo její ISO. Hra ji čte přímo, nic se nekopíruje: nechte ji na jejím místě.",
        L"Vyberte složku hry nebo její ISO",
        L"Vybrat tuto složku",
        L"Není to ISO hry pro Xbox 360",
        L"Neúplné ISO: chybí konec souboru",
        L"Poškozené nebo nečitelné ISO",
        L"MOJE RÁDIA",
        L"Vaše vlastní rozhlasové stanice s vaší hudbou, navíc k těm ve hře.",
        L"{} STANICE|{} STANICE|{} STANIC",
        L"NOVÁ STANICE",
        L"PŘIDAT SKLADBY",
        L"Vytvořte svou první stanici a pak do ní přidejte svou hudbu.",
        L"Vaše stanice se přidají k rádiím hry: MP3, WMA, M4A, FLAC, OGG, OPUS, WAV nebo AIFF.",
        L"Název, interpret, album, vydavatel a rok pocházejí z údajů v souboru; bez nich je názvem jméno souboru.",
        L"SKLADBY",
        L"PŘEJMENOVAT",
        L"SMAZAT",
        L"PŘIDAT",
        L"ODEBRAT",
        L"Smazat „{s}“ a její skladbu? Váš původní soubor zůstane beze změny.|Smazat „{s}“ a její {} skladby? Vaše původní soubory zůstanou beze změny.|Smazat „{s}“ a jejích {} skladeb? Vaše původní soubory zůstanou beze změny.",
        L"Smazat „{s}“?",
        L"NÁZEV STANICE",
        L"Název stanice, jak ho hra zobrazí: nejvýše 34 znaků.",
        L"Vyberte skladby nebo jejich složku",
        L"Čtení skladeb: {} / {m}",
        L"Přidána {} skladba.|Přidány {} skladby.|Přidáno {} skladeb.",
        L"Stanice je plná: {} další nebyla přidána.|Stanice je plná: {} další nebyly přidány.|Stanice je plná: {} dalších nebylo přidáno.",
        L"Dosaženo 190 skladeb vašich rádií: {} další nebyla přidána.|Dosaženo 190 skladeb vašich rádií: {} další nebyly přidány.|Dosaženo 190 skladeb vašich rádií: {} dalších nebylo přidáno.",
        L"{} chráněný soubor nelze přečíst.|{} chráněné soubory nelze přečíst.|{} chráněných souborů nelze přečíst.",
        L"{} soubor není hudba, kterou hra umí přehrát.|{} soubory nejsou hudba, kterou hra umí přehrát.|{} souborů není hudba, kterou hra umí přehrát.",
        L"{} už v této stanici byla.|{} už v této stanici byly.|{} už v této stanici bylo.",
        L"V této složce není žádná hudba.",
        L"{} nenalezená skladba byla odebrána z vašich rádií.|{} nenalezené skladby byly odebrány z vašich rádií.|{} nenalezených skladeb bylo odebráno z vašich rádií.",
        L"{} skladba této stanice je na chybějícím disku: vrátí se s ním.|{} skladby této stanice jsou na chybějícím disku: vrátí se s ním.|{} skladeb této stanice je na chybějícím disku: vrátí se s ním.",
        L"Nejvýše 24 stanic: smažte jednu, abyste mohli vytvořit další.",
        L"Seznam vašich stanic (radios.json) je poškozený a nelze ho přečíst. Zůstává vedle pod názvem radios_damaged.json.",
        L"Seznam vašich stanic se nepodařilo uložit vedle pgr4.exe: nic se nezměnilo.",
        L"Hra běží: co zde změníte, v ní bude při jejím příštím spuštění.",
        L"Kontrola vašich skladeb…",
        L"Zatím žádná skladba: hra tuto stanici zobrazí, jakmile nějakou bude mít.",
        L"OTESTOVAT TOTO PC",
        L"TEST VAŠEHO PC",
        L"Na pozadí se měří závod ze hry, bez obrazu a zvuku, v rozlišení vaší obrazovky (%s). Během testu PC nepoužívejte.",
        L"NAČÍTÁNÍ ZÁVODU",
        L"VAŠE NASTAVENÍ",
        L"VŠECHNA NASTAVENÍ",
        L"NYNÍ",
        L"NÁVRH",
        L"VÝSLEDEK",
        L"Obrazovka %s, %s Hz",
        L"snímků/s\ns vaším současným\nnastavením",
        L"snímků/s\ns navrženým\nnastavením",
        L"Měřeno na náročném místě hry, v rozlišení vaší obrazovky. Ostatní nastavení se nemění.",
        L"I s nižším nastavením zůstává toto PC v rozlišení vaší obrazovky pod 60 snímky/s: toto je nejlepší nalezené.",
        L"Vaše současné nastavení už odpovídá tomu, které test pro toto PC navrhuje.",
        L"Test se nepodařilo dokončit: nic se nezměnilo.",
        L"POUŽÍT",
        L"Navržené nastavení bylo použito.",
        L"VOLANT",
        L"Nastavte svůj volant na trati Michelin: řízení, pedály a tlačítka. Nastavení se uloží pro tento model volantu.",
        L"K nastavení",
        L"Spustit trať Michelin a nastavit volant?",
        L"Váš volant ještě není nastaven. Nastavit ho před hraním?",
        L"NASTAVIT",
        L"Před nastavením volantu ukončete hru.",
    },
    {  // hu
        L"JÁTÉK",
        L"A Project Gotham Racing 4 indítása. Az Y bárhonnan elindítja.",
        L"Valami hiányzik: lásd az ellenőrzéseket jobbra.",
        L"JÁTÉK MAPPÁJA",
        L"A PGR4-másolatod mappája, amelyben a default.xex van.",
        L"TITLE UPDATE 2",
        L"A Title Update 2 mappája: kicsomagolva (default.xexp) vagy Xbox-csomagként.",
        L"NYELV",
        L"A játék és az indító nyelve.",
        L"SYSTEM LINK-HÁLÓZAT",
        L"A System Link fő hálózata. Automatikus módban a játék minden hálózaton keres (LAN, Radmin VPN…): a VPN-t a játék előtt indítsd el.",
        L"AUTOMATIKUS",
        L"KILÉPÉS",
        L"Az indító bezárása.",
        L"VISUAL C++ TELEPÍTÉSE",
        L"A játékhoz Visual C++ Redistributable 2015-2022 (x64) kell. Megnyitja a Microsoft letöltési oldalát.",
        L"ELLENŐRZÉSEK",
        L"Játék",
        L"Title Update 2",
        L"Visual C++",
        L"Videókártya",
        L"Nincs beállítva: A a kiválasztáshoz",
        L"Megvan",
        L"Nem található",
        L"Kicsomagolva",
        L"Xbox-csomag",
        L"Ismeretlen verzió",
        L"Telepítve",
        L"Hiányzik",
        L"DLSS elérhető",
        L"FSR (nincs DLSS)",
        L"Nincs DirectX 12-es kártya",
        L"KIVÁLASZTÁS",
        L"KILÉPÉS",
        L"Válaszd ki a játék mappáját (default.xex-szel)",
        L"Válaszd ki a Title Update 2 mappáját",
        L"Ebben a mappában nincs default.xex.",
        L"Ebben a mappában nincs Title Update 2 (default.xexp vagy Xbox-csomag).",
        L"A pgr4.exe nem indítható: az indító mellett kell lennie.",
        L"JÁTÉK",
        L"JÁTÉKOSNÉV",
        L"A játékosneved a játékban (a 2. játékosé: ugyanez 2-essel).",
        L"1–15 betű, számjegy vagy szóköz, betűvel kezdve.",
        L"Nem PGR4, vagy ismeretlen verzió",
        L"A játék tartalmazza",
        L"Előbb válaszd ki a játékot",
        L"Túl régi a játékhoz: DirectX 12 kell resource binding tier 2-vel",
        L"DLC",
        L"A PGR4 letölthető tartalmainak mappája (Xbox-csomagok), a játék indításakor települnek.",
        L"Válaszd ki a DLC-mappát",
        L"Ebben a mappában nincs PGR4 DLC-csomag.",
        L"Árnyalók előkészítése",
        L"VOLUMETRIKUS EFFEKTEK",
        L"Volumetrikus köd és fények versenyben. Be: az árnyalóik is elkészülnek (hosszabb első indítás).",
        L"BE",
        L"KI",
        L"TÖBBSZÁLÚ RENDERELÉS",
        L"A játék rajzolási parancsai két processzorszálon készülnek: több képkocka másodpercenként, amikor a processzor fogja vissza a játékot. Kapcsold ki, ha teljesítményt veszítesz, vagy ha a játék összeomlik.",
        L"BE",
        L"KI",
        L"ÚJ VERZIÓ",
        L"Megjelent a PGR4 új verziója: az A megmutatja az újdonságait, és jóváhagyás után letölti és telepíti. Beállításaid, a HD-csomag, a DLC-k és a már előkészített árnyalók megmaradnak.",
        L"Megjelent a PGR4 új verziója: az A megmutatja az újdonságait, majd megnyitja a letöltési oldalát.",
        L"A frissítés letöltése",
        L"A frissítés telepítése",
        L"A frissítést nem sikerült telepíteni, és semmi sem változott: megnyílik az oldala, hogy magad töltsd le.",
        L"A frissítés előtt zárd be a játékot.",
        L"MÉGSE",
        L"UPDATE",
        L"FRISSÍTÉS",
        L"VISSZA",
        L"BILLENTYŰZET",
        L"Játék billentyűzettel 1. vagy 2. játékosként, kontroller helyett, és a billentyűk kiválasztása.",
        L"1. JÁTÉKOS",
        L"2. JÁTÉKOS",
        L"KI",
        L"Billentyűzet 1. vagy 2. játékosként: átveszi annak a kontrollernek a helyét, a kontrollerek a többit. Váltás a nyilakra kattintva.",
        L"ALAPBILLENTYŰK",
        L"Minden billentyű visszaáll az eredetire, megerősítés után.",
        L"Kattints egy mezőre vagy nyomd meg az Entert, majd az új billentyűt (igény szerint Shifttel, Ctrl-lal vagy Alttal). Jobb kattintás vagy Delete: törlés. Gombonként két billentyű; pirossal: két gombon lévő billentyű.",
        L"Nyomd meg az új billentyűt… Esc vagy egy kattintás: mégse.",
        L"Ezt a billentyűt már a játék használja (F2, F5, konzol): válassz másikat.",
        L"Ez a billentyű nem használható: válassz másikat.",
        L"Minden billentyű visszaálljon az eredetire? A választott billentyűk elvesznek.",
        L"BENYOMÁS",
        L"IRÁNYGOMBOK",
        L"ONLINE FIÓK",
        L"Ezzel a fiókkal online játszhatsz. Nem hoz létre új mentést: ahhoz kapcsolódik, amelyik már megvan. Egyedül, osztott képernyőn vagy System Linken nem kell.",
        L"Nincs bejelentkezve",
        L"Jelszó szükséges",
        L"Bejelentkezve",
        L"FIÓK LÉTREHOZÁSA",
        L"Egy becenév, amelyet a többi játékos lát, és egy jelszó. E-mail-cím nem kell. A fiók nem hoz létre új mentést: ahhoz kapcsolódik, amelyik már megvan.",
        L"BEJELENTKEZÉS",
        L"Egy már meglévő fiók becenevével és jelszavával. A mentésed ugyanaz marad.",
        L"JELSZÓ MÓDOSÍTÁSA",
        L"Kéri a jelenlegi jelszót, majd kétszer az újat.",
        L"KIJELENTKEZÉS",
        L"Ez a PC elfelejti a fiókot. A fiók megmarad: a jelszava újra megnyitja.",
        L"FIÓK TÖRLÉSE",
        L"Végleg törli a fiókot, a jelszava és egy megerősítés után.",
        L"Végleg törlöd ezt a fiókot? Nem vonható vissza.",
        L"BECENÉV",
        L"Legfeljebb 15 betű és számjegy, ékezet és szóköz nélkül, betűvel kezdve.",
        L"JELSZÓ",
        L"ÚJ JELSZÓ",
        L"JELENLEGI JELSZÓ",
        L"MÉG EGYSZER",
        L"Legalább 6 karakter. Írd fel: az elfelejtett jelszó nem állítható vissza, és nem küldhető el újra.",
        L"Ugyanaz a jelszó másodszor is, a biztonság kedvéért.",
        L"Ennek a fióknak a jelszava.",
        L"MUTATÁS",
        L"ELREJTÉS",
        L"TÖRLÉS",
        L"Egy pillanat…",
        L"A fiók létrejött, és be vagy jelentkezve.",
        L"Bejelentkeztél.",
        L"Kijelentkeztél.",
        L"A jelszó megváltozott.",
        L"A fiók törölve.",
        L"Ez a becenév már foglalt: válassz másikat.",
        L"Hibás becenév vagy jelszó.",
        L"Hibás jelszó.",
        L"Túl rövid: legalább 6 karakter.",
        L"A két jelszó különbözik: írd be újra a másodikat.",
        L"Csak ékezet nélküli betűk, számjegyek és a szokásos jelek, szóköz nélkül.",
        L"A fiókok kiszolgálója nem válaszol: ellenőrizd az internetkapcsolatot, majd próbáld újra.",
        L"Túl sok próbálkozás: várj néhány percet, majd próbáld újra.",
        L"Ezt a fiókot letiltották.",
        L"Ez a fiók már nem létezik.",
        L"Nem sikerült: próbáld újra később.",
        L"A fiókot nem sikerült menteni erre a PC-re.",
        L"A fiók módosítása előtt zárd be a játékot.",
        L"GRAFIKAI BEÁLLÍTÁSOK",
        L"A játék képe és grafikája, ugyanazok a beállítások, mint a menüiben, és a többszálú renderelés.",
        L"ABLAKMÓD",
        L"Keret nélkül: a teljes képernyő, az asztal felbontásán. Teljes képernyő: a képernyő a következő sorban választott felbontásra vált.",
        L"ABLAKOS",
        L"KERET NÉLKÜL",
        L"TELJES KÉPERNYŐ",
        L"KÉPERNYŐFELBONTÁS",
        L"A felbontás, amelyre a képernyő teljes képernyőn vált. Keret nélküli módban az asztalétól eltérő felbontás választása teljes képernyőre vált.",
        L"FELBONTÁS SKÁLÁZÁSA",
        L"A felbontás, amelyben a játék rajzolódik, a képernyőétől függetlenül. Minél nagyobb, annál finomabb a kép, és annál többet dolgozik a videokártya.",
        L"KÉPARÁNY",
        L"A kép alakja. Automatikus: a képernyőé.",
        L"AUTOMATIKUS",
        L"FPS-KORLÁT",
        L"A másodpercenkénti képkockák száma, amelyet a játék nem lép túl. Kikapcsolt VSYNC mellett a képernyő frissítése már nem korlátozza a játékot.",
        L"Minden képkocka megvárja a képernyő frissítését: a kép soha nem válik ketté.",
        L"HD TEXTÚRÁK",
        L"A nagy felbontású textúrák a játékéi helyett, ha a csomagjuk telepítve van.",
        L"JAVÍTOTT EFFEKTEK",
        L"Új árnyalók az autókhoz, a vízhez és a nedves utakhoz, a környezet tükröződésével a vízben és a nedves utakon.",
        L"JAVÍTOTT RÉSZLETEK",
        L"A környezet részletei és a távolság, ameddig látszanak. Original: a játékéi. Minél magasabb, annál többet dolgozik a PC.",
        L"JAVÍTOTT KÖZÖNSÉG",
        L"A kamera közelében minden néző 3D-ben, az egy részüket mutató lapos képek helyett.",
        L"FÉNYSZÓRÓK FÉNYE",
        L"Az autók fényszórói körüli fénykör ereje. Teljes: az eredeti játéké.",
        L"TELJES",
        L"KÖZEPES",
        L"KÖNNYŰ",
        L"KÖRNYEZETI ÁRNYÉKOLÁS",
        L"GTAO: lágy árnyékok ott, ahol a felületek összeérnek vagy bemélyednek.",
        L"ANIZOTRÓPIA",
        L"A ferdén látott textúrák élessége, például a távoli úté. Játék: az eredeti játéké.",
        L"JÁTÉK",
        L"MOZGÁSI ELMOSÓDÁS",
        L"A játék mozgási elmosódása versenyben és a visszajátszásokban.",
        L"BE",
        L"KI",
        L"BE",
        L"KI",
        L"A beállítások módosítása előtt zárd be a játékot.",
        L"NINCS CSOMAG",
        L"A HD textúracsomag nincs telepítve: a textures_hd.pak hiányzik a pgr4.exe mellől, vagy hiányos. A játék a saját textúráit használja.",
        L"ÉLSIMÍTÁS",
        L"MINŐSÉG",
        L"NATÍV (100 %)",
        L"MINŐSÉG",
        L"KIEGYENSÚLYOZOTT",
        L"TELJESÍTMÉNY",
        L"ULTRA TELJESÍTMÉNY",
        L"KÉPKOCKA-GENERÁLÁS",
        L"A lépcsős élek simítása. MSAA: ahogy az eredeti játékban. A DLSS (RTX kártyák), az FSR és a XeSS (minden kártya) kisebb felbontáson rajzolja a játékot, és újra összeállítja a képet.",
        L"Az MSAA mintáinak száma. Minél több, annál simábbak az élek, és annál többet dolgozik a videokártya.",
        L"A felbontás, amelyből a kép újra összeáll. Natív: a teljes felbontás. Minél kisebb, annál kevesebbet dolgozik a videokártya, és annál kevésbé finom a kép.",
        L"A játék által rajzolt képek között generált képek a folyamatosabb mozgásért.",
        L"A képkocka-generáláshoz DLSS, FSR vagy XeSS kell az ÉLSIMÍTÁS sorban.",
        L"DLSS esetén a képkocka-generáláshoz RTX 40 vagy újabb kártya kell, és a Windowsban bekapcsolt „Hardveresen gyorsított GPU-ütemezés”.",
        L"A képkocka-generálás ezzel a választással nem érhető el.",
        L"JÁTÉKMAPPA / ISO",
        L"A PGR4-másolatod mappája (benne a default.xex), vagy az ISO-ja. A játék közvetlenül olvassa, semmi sem másolódik: hagyd a helyén.",
        L"Válaszd ki a játék mappáját vagy ISO-ját",
        L"Ezt a mappát választom",
        L"Nem Xbox 360-játék ISO-ja",
        L"Hiányos ISO: hiányzik a fájl vége",
        L"Sérült vagy olvashatatlan ISO",
        L"SAJÁT RÁDIÓK",
        L"A saját rádióállomásaid a saját zenéiddel, a játékéi mellett.",
        L"{} ÁLLOMÁS",
        L"ÚJ ÁLLOMÁS",
        L"ZENESZÁMOK HOZZÁADÁSA",
        L"Hozd létre az első állomásodat, majd add hozzá a zenéidet.",
        L"Az állomásaid a játék rádiói mellé kerülnek: MP3, WMA, M4A, FLAC, OGG, OPUS, WAV vagy AIFF.",
        L"A cím, az előadó, az album, a kiadó és az év a fájl adataiból származik; ezek nélkül a cím a fájl neve.",
        L"ZENESZÁMOK",
        L"ÁTNEVEZÉS",
        L"TÖRLÉS",
        L"HOZZÁADÁS",
        L"ELTÁVOLÍTÁS",
        L"Törlöd a(z) „{s}” állomást és {} zeneszámát? Az eredeti fájlok nem változnak.",
        L"Törlöd a(z) „{s}” állomást?",
        L"AZ ÁLLOMÁS NEVE",
        L"Az állomás neve, ahogyan a játék megjeleníti: legfeljebb 34 karakter.",
        L"Válassz zeneszámokat vagy mappát",
        L"Zeneszámok beolvasása: {} / {m}",
        L"{} zeneszám hozzáadva.",
        L"Az állomás megtelt: további {} nem fért be.",
        L"Elérted a rádióid 190 zeneszámos határát: további {} nem fért be.",
        L"{} védett fájl nem olvasható.",
        L"{} fájl nem olyan zene, amelyet a játék le tud játszani.",
        L"{} már szerepelt ezen az állomáson.",
        L"Nincs zene ebben a mappában.",
        L"{} már nem található zeneszám kikerült a rádióidból.",
        L"Az állomás {} zeneszáma egy hiányzó lemezen van: azzal együtt tér vissza.",
        L"Legfeljebb 24 állomás: törölj egyet, hogy újat hozhass létre.",
        L"Az állomásaid listája (radios.json) sérült, és nem olvasható. Mellette megmarad radios_damaged.json néven.",
        L"Az állomásaid listáját nem sikerült menteni a pgr4.exe mellé: semmi sem változott.",
        L"A játék fut: amit itt módosítasz, a következő indításakor lesz benne.",
        L"A zeneszámok ellenőrzése…",
        L"Még nincs zeneszám: a játék akkor mutatja ezt az állomást, amikor már lesz benne egy.",
        L"PC TESZTELÉSE",
        L"A PC-D TESZTELÉSE",
        L"A játék egyik versenyét mérjük a háttérben, kép és hang nélkül, a képernyőd felbontásán (%s). A teszt alatt ne használd a PC-t.",
        L"A VERSENY BETÖLTÉSE",
        L"JELENLEGI BEÁLLÍTÁSAID",
        L"MINDEN BEÁLLÍTÁS",
        L"JELENLEGI",
        L"JAVASOLT",
        L"EREDMÉNY",
        L"%s képernyő, %s Hz",
        L"kép/mp\na jelenlegi\nbeállításaiddal",
        L"kép/mp\na javasolt\nbeállításokkal",
        L"A játék egy igényes helyén mérve, a képernyőd felbontásán. A többi beállításod nem változik.",
        L"Ez a PC a képernyőd felbontásán könnyebb beállításokkal is 60 kép/mp alatt marad: ezek a legjobbak, amiket találtunk.",
        L"A jelenlegi beállításaid már azok, amelyeket a teszt ehhez a PC-hez javasol.",
        L"A teszt nem fejeződött be: semmi sem változott.",
        L"ALKALMAZ",
        L"A javasolt beállítások érvénybe léptek.",
        L"KORMÁNY",
        L"Állítsd be a kormányodat a Michelin pályán: a kormányzást, a pedálokat és a gombokat. A beállítás ehhez a kormánytípushoz mentve marad.",
        L"Beállítandó",
        L"Elindítod a Michelin pályát a kormány beállításához?",
        L"A kormányod még nincs beállítva. Beállítod játék előtt?",
        L"BEÁLLÍTÁS",
        L"A kormány beállítása előtt zárd be a játékot.",
    },
    {  // pl
        L"GRAJ",
        L"Uruchom Project Gotham Racing 4. Y uruchamia grę z dowolnego miejsca.",
        L"Czegoś brakuje: zobacz sprawdzenia po prawej.",
        L"FOLDER GRY",
        L"Folder twojej kopii PGR4, ten z plikiem default.xex.",
        L"TITLE UPDATE 2",
        L"Folder Title Update 2: rozpakowanej (default.xexp) lub jako pakiet Xbox.",
        L"JĘZYK",
        L"Język gry i tego launchera.",
        L"SIEĆ SYSTEM LINK",
        L"Główna sieć System Link. W trybie automatycznym gra szuka we wszystkich sieciach (LAN, Radmin VPN…): uruchom VPN przed grą.",
        L"AUTOMATYCZNIE",
        L"WYJDŹ",
        L"Zamknij launcher.",
        L"ZAINSTALUJ VISUAL C++",
        L"Gra wymaga Visual C++ Redistributable 2015-2022 (x64). Otwiera stronę pobierania Microsoftu.",
        L"SPRAWDZENIA",
        L"Gra",
        L"Title Update 2",
        L"Visual C++",
        L"Karta graficzna",
        L"Nie ustawiono: A, aby wybrać",
        L"Znaleziono",
        L"Nie znaleziono",
        L"Rozpakowana",
        L"Pakiet Xbox",
        L"Nieznana wersja",
        L"Zainstalowano",
        L"Brak",
        L"DLSS dostępny",
        L"FSR (bez DLSS)",
        L"Brak karty DirectX 12",
        L"WYBIERZ",
        L"WYJDŹ",
        L"Wybierz folder gry (z default.xex)",
        L"Wybierz folder Title Update 2",
        L"Ten folder nie zawiera default.xex.",
        L"Brak Title Update 2 w tym folderze (default.xexp lub pakiet Xbox).",
        L"Nie można uruchomić pgr4.exe: musi być obok launchera.",
        L"GRAJ",
        L"NAZWA GRACZA",
        L"Twoja nazwa w grze (gracz 2: ta sama z cyfrą 2).",
        L"Od 1 do 15 liter, cyfr lub spacji, zaczynając od litery.",
        L"To nie PGR4 lub nieznana wersja",
        L"Wbudowana w grę",
        L"Najpierw wybierz grę",
        L"Zbyt stara dla gry: wymaga DirectX 12 z resource binding tier 2",
        L"DLC",
        L"Folder z zawartością do pobrania PGR4 (pakiety Xbox), instalowaną przy uruchomieniu gry.",
        L"Wybierz folder DLC",
        L"W tym folderze nie ma żadnego pakietu DLC do PGR4.",
        L"Przygotowywanie shaderów",
        L"EFEKTY WOLUMETRYCZNE",
        L"Wolumetryczna mgła i światła w wyścigach. Włączone: ich shadery też są przygotowywane (dłuższe pierwsze uruchomienie).",
        L"WŁĄCZONE",
        L"WYŁĄCZONE",
        L"RENDEROWANIE WIELOWĄTKOWE",
        L"Polecenia rysowania gry są przygotowywane w dwóch wątkach procesora: więcej klatek na sekundę, gdy procesor ogranicza grę. Wyłącz je, jeśli tracisz wydajność lub gra się zawiesza.",
        L"WŁĄCZONE",
        L"WYŁĄCZONE",
        L"NOWA WERSJA",
        L"Wyszła nowa wersja PGR4: A pokazuje jej nowości, które zatwierdzasz przed pobraniem i instalacją. Twoje ustawienia, pakiet HD, DLC i już przygotowane shadery zostaną zachowane.",
        L"Wyszła nowa wersja PGR4: A pokazuje jej nowości, a potem otwiera jej stronę pobierania.",
        L"Pobieranie aktualizacji",
        L"Instalowanie aktualizacji",
        L"Nie udało się zainstalować aktualizacji i nic nie zostało zmienione: otwiera się jej strona, aby pobrać ją samodzielnie.",
        L"Zamknij grę przed aktualizacją.",
        L"ANULUJ",
        L"UPDATE",
        L"AKTUALIZUJ",
        L"WSTECZ",
        L"KLAWIATURA",
        L"Graj na klawiaturze jako gracz 1 lub gracz 2, zamiast kontrolera, i wybierz jej klawisze.",
        L"GRACZ 1",
        L"GRACZ 2",
        L"WYŁĄCZONA",
        L"Klawiatura jako gracz 1 lub gracz 2: zajmuje miejsce tego kontrolera, kontrolery zajmują pozostałe. Kliknij strzałki, aby zmienić.",
        L"DOMYŚLNE KLAWISZE",
        L"Wszystkie klawisze jak na początku, po potwierdzeniu.",
        L"Kliknij pole lub naciśnij Enter, potem nowy klawisz (z Shift, Ctrl lub Alt, jeśli chcesz). Prawy przycisk myszy lub Delete: usuń. Dwa klawisze na przycisk; na czerwono: klawisz na dwóch przyciskach.",
        L"Naciśnij nowy klawisz… Esc lub kliknięcie, aby anulować.",
        L"Gra już używa tego klawisza (F2, F5, konsola): wybierz inny.",
        L"Tego klawisza nie można użyć: wybierz inny.",
        L"Przywrócić wszystkie klawisze do początkowych? Wybrane klawisze zostaną utracone.",
        L"WCIŚNIĘCIE",
        L"KRZYŻAK",
        L"KONTO ONLINE",
        L"To konto służy do gry online. Nie tworzy nowego zapisu gry: jest połączone z tym, który już masz. Niepotrzebne do gry w pojedynkę, na podzielonym ekranie ani przez System Link.",
        L"Niezalogowany",
        L"Potrzebne hasło",
        L"Zalogowany",
        L"UTWÓRZ KONTO",
        L"Nick, widoczny dla innych graczy, i hasło. Bez adresu e-mail. Konto nie tworzy nowego zapisu gry: jest połączone z tym, który już masz.",
        L"ZALOGUJ SIĘ",
        L"Nickiem i hasłem konta, które już masz. Twój zapis gry pozostaje ten sam.",
        L"ZMIEŃ HASŁO",
        L"Prosi o obecne hasło, a potem dwa razy o nowe.",
        L"WYLOGUJ SIĘ",
        L"Ten komputer zapomina konto. Konto nadal istnieje: jego hasło otwiera je ponownie.",
        L"USUŃ KONTO",
        L"Usuwa konto na zawsze, po podaniu hasła i potwierdzeniu.",
        L"Usunąć to konto na zawsze? Tego nie można cofnąć.",
        L"NICK",
        L"Najwyżej 15 liter i cyfr, bez polskich znaków i spacji, zaczynając od litery.",
        L"HASŁO",
        L"NOWE HASŁO",
        L"OBECNE HASŁO",
        L"JESZCZE RAZ",
        L"Co najmniej 6 znaków. Zapisz je: zapomnianego hasła nie da się odzyskać ani wysłać ponownie.",
        L"To samo hasło drugi raz, dla pewności.",
        L"Hasło tego konta.",
        L"POKAŻ",
        L"UKRYJ",
        L"USUŃ",
        L"Chwileczkę…",
        L"Konto zostało utworzone i jesteś zalogowany.",
        L"Jesteś zalogowany.",
        L"Jesteś wylogowany.",
        L"Hasło zostało zmienione.",
        L"Konto zostało usunięte.",
        L"Ten nick jest już zajęty: wybierz inny.",
        L"Błędny nick lub hasło.",
        L"Błędne hasło.",
        L"Za krótkie: co najmniej 6 znaków.",
        L"Hasła są różne: wpisz drugie jeszcze raz.",
        L"Tylko litery bez polskich znaków, cyfry i zwykłe znaki, bez spacji.",
        L"Serwer kont nie odpowiada: sprawdź połączenie z Internetem i spróbuj ponownie.",
        L"Za dużo prób: poczekaj kilka minut i spróbuj ponownie.",
        L"To konto zostało zablokowane.",
        L"To konto już nie istnieje.",
        L"Nie udało się: spróbuj ponownie później.",
        L"Nie udało się zapisać konta na tym komputerze.",
        L"Zamknij grę przed zmianą konta.",
        L"OPCJE GRAFIKI",
        L"Obraz i grafika gry, te same ustawienia co w jej menu, oraz renderowanie wielowątkowe.",
        L"TRYB OKNA",
        L"Bez ramek: cały ekran w rozdzielczości pulpitu. Pełny ekran: ekran przełącza się na rozdzielczość wybraną w następnym wierszu.",
        L"OKNO",
        L"BEZ RAMEK",
        L"PEŁNY EKRAN",
        L"ROZDZIELCZOŚĆ EKRANU",
        L"Rozdzielczość, na którą ekran przełącza się w trybie pełnoekranowym. W trybie bez ramek wybór innej niż rozdzielczość pulpitu włącza pełny ekran.",
        L"SKALA ROZDZIELCZOŚCI",
        L"Rozdzielczość, w której rysowana jest gra, niezależnie od ekranu. Im wyższa, tym dokładniejszy obraz i tym więcej pracy dla karty graficznej.",
        L"PROPORCJE OBRAZU",
        L"Kształt obrazu. Auto: taki jak ekranu.",
        L"AUTO",
        L"LIMIT KLATEK/S",
        L"Liczba klatek na sekundę, której gra nie przekroczy. Przy wyłączonym VSYNC częstotliwość odświeżania ekranu nie ogranicza już gry.",
        L"Każda klatka czeka na odświeżenie ekranu: obraz nigdy nie jest przecięty na dwie części.",
        L"TEKSTURY HD",
        L"Tekstury w wysokiej rozdzielczości zamiast tekstur gry, gdy ich pakiet jest zainstalowany.",
        L"ULEPSZONE EFEKTY",
        L"Nowe shadery samochodów, wody i mokrych dróg, z otoczeniem odbitym w wodzie i na mokrych drogach.",
        L"ULEPSZONE DETALE",
        L"Szczegóły otoczenia i odległość, z jakiej je widać. Original: takie jak w grze. Im wyżej, tym więcej pracy dla komputera.",
        L"ULEPSZONY TŁUM",
        L"Wszyscy widzowie blisko kamery w 3D zamiast płaskich obrazków dla części z nich.",
        L"BLASK REFLEKTORÓW",
        L"Siła blasku wokół reflektorów samochodów. Pełny: jak w oryginalnej grze.",
        L"PEŁNY",
        L"ŚREDNI",
        L"LEKKI",
        L"OKLUZJA OTOCZENIA",
        L"GTAO: miękkie cienie tam, gdzie powierzchnie się stykają lub zagłębiają.",
        L"ANIZOTROPIA",
        L"Ostrość tekstur widzianych pod kątem, na przykład drogi w oddali. Gra: jak w oryginalnej grze.",
        L"GRA",
        L"ROZMYCIE RUCHU",
        L"Rozmycie ruchu z gry, w wyścigach i ich powtórkach.",
        L"WŁĄCZONE",
        L"WYŁĄCZONE",
        L"WŁ.",
        L"WYŁ.",
        L"Zamknij grę przed zmianą jej opcji.",
        L"BRAK PAKIETU",
        L"Pakiet tekstur HD nie jest zainstalowany: obok pgr4.exe brakuje pliku textures_hd.pak lub jest on niekompletny. Gra zachowuje własne tekstury.",
        L"WYGŁADZANIE KRAWĘDZI",
        L"JAKOŚĆ",
        L"NATYWNA (100 %)",
        L"JAKOŚĆ",
        L"ZRÓWNOWAŻONA",
        L"WYDAJNOŚĆ",
        L"ULTRA WYDAJNOŚĆ",
        L"GENEROWANIE KLATEK",
        L"Wygładzanie postrzępionych krawędzi. MSAA: jak w oryginalnej grze. DLSS (karty RTX), FSR i XeSS (wszystkie karty) rysują grę w niższej rozdzielczości i odtwarzają obraz.",
        L"Liczba próbek MSAA. Im więcej, tym gładsze krawędzie i tym więcej pracuje karta graficzna.",
        L"Rozdzielczość, z której odtwarzany jest obraz. Natywna: pełna rozdzielczość. Im niższa, tym mniej pracuje karta graficzna i tym mniej dokładny jest obraz.",
        L"Klatki generowane między tymi, które rysuje gra, dla płynniejszego ruchu.",
        L"Generowanie klatek wymaga DLSS, FSR lub XeSS w wierszu WYGŁADZANIE KRAWĘDZI.",
        L"Z DLSS generowanie klatek wymaga karty RTX 40 lub nowszej oraz włączonego w Windows „Planowania używania procesora GPU z przyspieszaniem sprzętowym”.",
        L"Generowanie klatek nie jest dostępne przy tym wyborze.",
        L"FOLDER GRY / ISO",
        L"Folder twojej kopii PGR4 (z default.xex) albo jej ISO. Gra czyta go bezpośrednio, nic nie jest kopiowane: zostaw go na swoim miejscu.",
        L"Wybierz folder gry lub jej ISO",
        L"Wybierz ten folder",
        L"To nie ISO gry na Xbox 360",
        L"Niekompletne ISO: brakuje końca pliku",
        L"Uszkodzone lub nieczytelne ISO",
        L"MOJE RADIA",
        L"Twoje własne stacje radiowe z twoją muzyką, obok tych z gry.",
        L"{} STACJA|{} STACJE|{} STACJI",
        L"NOWA STACJA",
        L"DODAJ UTWORY",
        L"Utwórz swoją pierwszą stację, a potem dodaj do niej swoją muzykę.",
        L"Twoje stacje dołączają do radiów gry: MP3, WMA, M4A, FLAC, OGG, OPUS, WAV lub AIFF.",
        L"Tytuł, wykonawca, album, wytwórnia i rok pochodzą z informacji w pliku; bez nich tytułem jest nazwa pliku.",
        L"UTWORY",
        L"ZMIEŃ NAZWĘ",
        L"USUŃ",
        L"DODAJ",
        L"WYJMIJ",
        L"Usunąć „{s}” i jej utwór? Twój oryginalny plik pozostanie nietknięty.|Usunąć „{s}” i jej {} utwory? Twoje oryginalne pliki pozostaną nietknięte.|Usunąć „{s}” i jej {} utworów? Twoje oryginalne pliki pozostaną nietknięte.",
        L"Usunąć „{s}”?",
        L"NAZWA STACJI",
        L"Nazwa stacji, taka jak pokaże ją gra: najwyżej 34 znaki.",
        L"Wybierz utwory lub ich folder",
        L"Odczytywanie utworów: {} / {m}",
        L"Dodano {} utwór.|Dodano {} utwory.|Dodano {} utworów.",
        L"Stacja jest pełna: nie dodano jeszcze {} utworu.|Stacja jest pełna: nie dodano jeszcze {} utworów.",
        L"Osiągnięto 190 utworów twoich radiów: nie dodano jeszcze {} utworu.|Osiągnięto 190 utworów twoich radiów: nie dodano jeszcze {} utworów.",
        L"Nie można odczytać {} chronionego pliku.|Nie można odczytać {} chronionych plików.",
        L"{} plik nie jest muzyką, którą gra może odtworzyć.|{} pliki nie są muzyką, którą gra może odtworzyć.|{} plików nie jest muzyką, którą gra może odtworzyć.",
        L"{} był już w tej stacji.|{} były już w tej stacji.|{} było już w tej stacji.",
        L"Brak muzyki w tym folderze.",
        L"{} nieznaleziony utwór usunięto z twoich radiów.|{} nieznalezione utwory usunięto z twoich radiów.|{} nieznalezionych utworów usunięto z twoich radiów.",
        L"{} utwór tej stacji jest na nieobecnym dysku: wróci razem z nim.|{} utwory tej stacji są na nieobecnym dysku: wrócą razem z nim.|{} utworów tej stacji jest na nieobecnym dysku: wrócą razem z nim.",
        L"Najwyżej 24 stacje: usuń jedną, aby utworzyć następną.",
        L"Lista twoich stacji (radios.json) jest uszkodzona i nie można jej odczytać. Pozostaje obok pod nazwą radios_damaged.json.",
        L"Nie udało się zapisać listy twoich stacji obok pgr4.exe: nic się nie zmieniło.",
        L"Gra jest uruchomiona: to, co tu zmienisz, pojawi się w niej przy następnym uruchomieniu.",
        L"Sprawdzanie twoich utworów…",
        L"Nie ma jeszcze utworów: gra pokaże tę stację, gdy pojawi się w niej pierwszy.",
        L"PRZETESTUJ TEN PC",
        L"TEST TWOJEGO PC",
        L"Wyścig z gry jest mierzony w tle, bez obrazu i dźwięku, w rozdzielczości twojego ekranu (%s). Nie używaj komputera podczas testu.",
        L"WCZYTYWANIE WYŚCIGU",
        L"TWOJE USTAWIENIA",
        L"WSZYSTKIE USTAWIENIA",
        L"OBECNE",
        L"PROPOZYCJA",
        L"WYNIK",
        L"Ekran %s, %s Hz",
        L"klatek/s\nz twoimi obecnymi\nustawieniami",
        L"klatek/s\nz proponowanymi\nustawieniami",
        L"Zmierzone w wymagającym miejscu gry, w rozdzielczości twojego ekranu. Pozostałe ustawienia się nie zmieniają.",
        L"Nawet przy lżejszych ustawieniach ten PC nie osiąga 60 klatek/s w rozdzielczości twojego ekranu: to najlepsze znalezione.",
        L"Twoje obecne ustawienia to już te, które test proponuje dla tego PC.",
        L"Testu nie udało się dokończyć: nic nie zostało zmienione.",
        L"ZASTOSUJ",
        L"Proponowane ustawienia zostały zastosowane.",
        L"KIEROWNICA",
        L"Ustaw swoją kierownicę na torze Michelin: skręt, pedały i przyciski. Ustawienie zostaje zapisane dla tego modelu kierownicy.",
        L"Do ustawienia",
        L"Uruchomić tor Michelin, aby ustawić kierownicę?",
        L"Twoja kierownica nie jest jeszcze ustawiona. Ustawić ją przed grą?",
        L"USTAW",
        L"Zamknij grę przed ustawieniem kierownicy.",
    },
    {  // ru
        L"ИГРАТЬ",
        L"Запустить Project Gotham Racing 4. Кнопка Y запускает игру откуда угодно.",
        L"Чего-то не хватает: см. проверки справа.",
        L"ПАПКА ИГРЫ",
        L"Папка вашей копии PGR4, в которой лежит default.xex.",
        L"TITLE UPDATE 2",
        L"Папка Title Update 2: распакованная (default.xexp) или пакет Xbox.",
        L"ЯЗЫК",
        L"Язык игры и этого лаунчера.",
        L"СЕТЬ SYSTEM LINK",
        L"Основная сеть для System Link. В автоматическом режиме игра ищет во всех сетях (LAN, Radmin VPN…): запустите VPN до игры.",
        L"АВТОМАТИЧЕСКИ",
        L"ВЫХОД",
        L"Закрыть лаунчер.",
        L"УСТАНОВИТЬ VISUAL C++",
        L"Игре нужен Visual C++ Redistributable 2015-2022 (x64). Открывает страницу загрузки Microsoft.",
        L"ПРОВЕРКИ",
        L"Игра",
        L"Title Update 2",
        L"Visual C++",
        L"Видеокарта",
        L"Не задано: A, чтобы выбрать",
        L"Найдено",
        L"Не найдено",
        L"Распакована",
        L"Пакет Xbox",
        L"Неизвестная версия",
        L"Установлен",
        L"Отсутствует",
        L"DLSS доступен",
        L"FSR (без DLSS)",
        L"Нет видеокарты DirectX 12",
        L"ВЫБРАТЬ",
        L"ВЫХОД",
        L"Выберите папку игры (с default.xex)",
        L"Выберите папку Title Update 2",
        L"В этой папке нет default.xex.",
        L"В этой папке нет Title Update 2 (default.xexp или пакета Xbox).",
        L"Не удалось запустить pgr4.exe: он должен лежать рядом с лаунчером.",
        L"ИГРАТЬ",
        L"ИМЯ ИГРОКА",
        L"Ваше имя в игре (у игрока 2 — то же с цифрой 2).",
        L"От 1 до 15 латинских букв, цифр или пробелов, первой — буква.",
        L"Не PGR4 или неизвестная версия",
        L"Встроена в игру",
        L"Сначала выберите игру",
        L"Слишком старая для игры: нужен DirectX 12 с resource binding tier 2",
        L"DLC",
        L"Папка с загружаемым контентом PGR4 (пакеты Xbox), который устанавливается при запуске игры.",
        L"Выберите папку DLC",
        L"В этой папке нет пакетов DLC для PGR4.",
        L"Подготовка шейдеров",
        L"ОБЪЁМНЫЕ ЭФФЕКТЫ",
        L"Объёмный туман и свет в гонках. Вкл.: их шейдеры тоже готовятся (первый запуск дольше).",
        L"ВКЛ.",
        L"ВЫКЛ.",
        L"МНОГОПОТОЧНЫЙ РЕНДЕРИНГ",
        L"Команды отрисовки игры готовятся в двух потоках процессора: больше кадров в секунду, когда игру ограничивает процессор. Отключите его, если теряется производительность или игра вылетает.",
        L"ВКЛ.",
        L"ВЫКЛ.",
        L"НОВАЯ ВЕРСИЯ",
        L"Вышла новая версия PGR4: A показывает её нововведения; после подтверждения она скачивается и устанавливается. Ваши настройки, HD-пакет, DLC и уже подготовленные шейдеры сохраняются.",
        L"Вышла новая версия PGR4: A показывает её нововведения, затем открывает страницу загрузки.",
        L"Загрузка обновления",
        L"Установка обновления",
        L"Не удалось установить обновление, ничего не изменено: открывается его страница, чтобы вы скачали его сами.",
        L"Закройте игру перед обновлением.",
        L"ОТМЕНА",
        L"UPDATE",
        L"ОБНОВИТЬ",
        L"НАЗАД",
        L"КЛАВИАТУРА",
        L"Играть на клавиатуре за игрока 1 или игрока 2 вместо геймпада и выбрать её клавиши.",
        L"ИГРОК 1",
        L"ИГРОК 2",
        L"ВЫКЛ.",
        L"Клавиатура как игрок 1 или игрок 2: она занимает место этого геймпада, геймпады — остальные. Нажмите на стрелки, чтобы сменить.",
        L"КЛАВИШИ ПО УМОЛЧАНИЮ",
        L"Все клавиши как изначально, после подтверждения.",
        L"Нажмите на ячейку или Enter, затем новую клавишу (при желании с Shift, Ctrl или Alt). Правый щелчок или Delete — стереть. Две клавиши на кнопку; красным — клавиша на двух кнопках.",
        L"Нажмите новую клавишу… Esc или щелчок — отмена.",
        L"Игра уже использует эту клавишу (F2, F5, консоль): выберите другую.",
        L"Эту клавишу нельзя использовать: выберите другую.",
        L"Вернуть все клавиши к исходным? Выбранные клавиши будут потеряны.",
        L"НАЖАТИЕ",
        L"КРЕСТОВИНА",
        L"СЕТЕВОЙ АККАУНТ",
        L"Этот аккаунт нужен для игры по сети. Он не создаёт новое сохранение, а привязан к тому, которое у вас уже есть. Не нужен для игры в одиночку, на разделённом экране и по System Link.",
        L"Вход не выполнен",
        L"Нужен пароль",
        L"Вход выполнен",
        L"СОЗДАТЬ АККАУНТ",
        L"Ник, который видят другие игроки, и пароль. Без адреса почты. Аккаунт не создаёт новое сохранение, а привязан к тому, которое у вас уже есть.",
        L"ВОЙТИ",
        L"С ником и паролем аккаунта, который у вас уже есть. Ваше сохранение остаётся прежним.",
        L"СМЕНИТЬ ПАРОЛЬ",
        L"Спрашивает текущий пароль, затем дважды новый.",
        L"ВЫЙТИ ИЗ АККАУНТА",
        L"Этот компьютер забудет аккаунт. Аккаунт останется: его пароль откроет его снова.",
        L"УДАЛИТЬ АККАУНТ",
        L"Удаляет аккаунт навсегда, после пароля и подтверждения.",
        L"Удалить этот аккаунт навсегда? Отменить это нельзя.",
        L"НИК",
        L"До 15 латинских букв и цифр, без пробелов, первой — буква.",
        L"ПАРОЛЬ",
        L"НОВЫЙ ПАРОЛЬ",
        L"ТЕКУЩИЙ ПАРОЛЬ",
        L"ЕЩЁ РАЗ",
        L"Не меньше 6 знаков. Запишите его: забытый пароль нельзя ни восстановить, ни выслать снова.",
        L"Тот же пароль второй раз, для верности.",
        L"Пароль этого аккаунта.",
        L"ПОКАЗАТЬ",
        L"СКРЫТЬ",
        L"СТЕРЕТЬ",
        L"Секунду…",
        L"Аккаунт создан, вход выполнен.",
        L"Вход выполнен.",
        L"Вы вышли из аккаунта.",
        L"Пароль изменён.",
        L"Аккаунт удалён.",
        L"Этот ник уже занят: выберите другой.",
        L"Неверный ник или пароль.",
        L"Неверный пароль.",
        L"Слишком короткий: не меньше 6 знаков.",
        L"Пароли не совпадают: введите второй ещё раз.",
        L"Только латинские буквы, цифры и обычные знаки, без пробелов.",
        L"Сервер аккаунтов не отвечает: проверьте подключение к интернету и повторите.",
        L"Слишком много попыток: подождите несколько минут и повторите.",
        L"Этот аккаунт заблокирован.",
        L"Этого аккаунта больше нет.",
        L"Не получилось: попробуйте позже.",
        L"Не удалось сохранить аккаунт на этом компьютере.",
        L"Закройте игру, прежде чем менять аккаунт.",
        L"ПАРАМЕТРЫ ГРАФИКИ",
        L"Экран и графика игры, те же настройки, что и в её меню, и многопоточный рендеринг.",
        L"РЕЖИМ ОКНА",
        L"Без рамки: весь экран в разрешении рабочего стола. Полный экран: экран переключается на разрешение, выбранное в следующей строке.",
        L"В ОКНЕ",
        L"БЕЗ РАМКИ",
        L"ПОЛНЫЙ ЭКРАН",
        L"РАЗРЕШЕНИЕ ЭКРАНА",
        L"Разрешение, на которое экран переключается в полноэкранном режиме. В режиме без рамки выбор другого разрешения, чем у рабочего стола, включает полный экран.",
        L"МАСШТАБ РАЗРЕШЕНИЯ",
        L"Разрешение, в котором рисуется игра, независимо от экрана. Чем оно выше, тем чётче картинка и тем больше работы у видеокарты.",
        L"ФОРМАТ ЭКРАНА",
        L"Форма изображения. Авто: как у экрана.",
        L"АВТО",
        L"ОГРАНИЧЕНИЕ FPS",
        L"Число кадров в секунду, которое игра не превысит. При отключённом VSYNC частота экрана больше не ограничивает игру.",
        L"Каждый кадр ждёт обновления экрана: изображение никогда не разрывается надвое.",
        L"HD-ТЕКСТУРЫ",
        L"Текстуры высокого разрешения вместо игровых, если установлен их пакет.",
        L"УЛУЧШЕННЫЕ ЭФФЕКТЫ",
        L"Новые шейдеры машин, воды и мокрых дорог, с отражением окружения в воде и на мокрых дорогах.",
        L"УЛУЧШЕННЫЕ ДЕТАЛИ",
        L"Детали окружения и расстояние, на котором они видны. Original: как в игре. Чем выше, тем больше работы у ПК.",
        L"УЛУЧШЕННАЯ ТОЛПА",
        L"Все зрители рядом с камерой в 3D вместо плоских картинок для части из них.",
        L"ОРЕОЛ ФАР",
        L"Сила ореола вокруг фар машин. Полный: как в оригинальной игре.",
        L"ПОЛНЫЙ",
        L"СРЕДНИЙ",
        L"ЛЕГКИЙ",
        L"ФОНОВОЕ ЗАТЕНЕНИЕ",
        L"GTAO: мягкие тени там, где поверхности соприкасаются или углубляются.",
        L"АНИЗОТРОПИЯ",
        L"Чёткость текстур, видимых под углом, например дороги вдали. Игра: как в оригинальной игре.",
        L"ИГРА",
        L"РАЗМЫТИЕ В ДВИЖЕНИИ",
        L"Размытие в движении из игры, в гонках и их повторах.",
        L"ВКЛ.",
        L"ВЫКЛ.",
        L"ВКЛ.",
        L"ВЫКЛ.",
        L"Закройте игру, прежде чем менять её параметры.",
        L"НЕТ ПАКЕТА",
        L"Пакет HD-текстур не установлен: файла textures_hd.pak нет рядом с pgr4.exe или он неполный. Игра использует свои текстуры.",
        L"СГЛАЖИВАНИЕ",
        L"КАЧЕСТВО",
        L"НАТИВНОЕ (100 %)",
        L"КАЧЕСТВО",
        L"БАЛАНС",
        L"ПРОИЗВОДИТЕЛЬНОСТЬ",
        L"УЛЬТРАПРОИЗВОДИТЕЛЬНОСТЬ",
        L"ГЕНЕРАЦИЯ КАДРОВ",
        L"Сглаживание ступенчатых краёв. MSAA: как в оригинальной игре. DLSS (карты RTX), FSR и XeSS (любые карты) рисуют игру в меньшем разрешении и восстанавливают изображение.",
        L"Число выборок MSAA. Чем их больше, тем ровнее края и тем сильнее нагружена видеокарта.",
        L"Разрешение, из которого восстанавливается изображение. Нативное: полное разрешение. Чем оно ниже, тем меньше нагрузка на видеокарту и тем менее чёткое изображение.",
        L"Кадры, создаваемые между теми, что рисует игра, для более плавного движения.",
        L"Для генерации кадров нужен DLSS, FSR или XeSS в строке СГЛАЖИВАНИЕ.",
        L"С DLSS для генерации кадров нужна карта RTX 40 или новее и включённое в Windows «Планирование графического процессора с аппаратным ускорением».",
        L"Генерация кадров недоступна при этом выборе.",
        L"ПАПКА ИГРЫ / ISO",
        L"Папка вашей копии PGR4 (с default.xex) или её ISO. Игра читает её напрямую, ничего не копируя: оставьте её на месте.",
        L"Выберите папку игры или её ISO",
        L"Выбрать эту папку",
        L"Это не ISO игры для Xbox 360",
        L"Неполный ISO: нет конца файла",
        L"ISO повреждён или не читается",
        L"МОИ РАДИО",
        L"Ваши собственные радиостанции с вашей музыкой, в дополнение к станциям игры.",
        L"{} СТАНЦИЯ|{} СТАНЦИИ|{} СТАНЦИЙ",
        L"НОВАЯ СТАНЦИЯ",
        L"ДОБАВИТЬ ПЕСНИ",
        L"Создайте первую станцию, а затем добавьте в неё свою музыку.",
        L"Ваши станции добавляются к радио игры: MP3, WMA, M4A, FLAC, OGG, OPUS, WAV или AIFF.",
        L"Название, исполнитель, альбом, лейбл и год берутся из данных файла; если их нет, название — имя файла.",
        L"ПЕСНИ",
        L"ПЕРЕИМЕНОВАТЬ",
        L"УДАЛИТЬ",
        L"ДОБАВИТЬ",
        L"УБРАТЬ",
        L"Удалить «{s}» и {} её песню? Ваш исходный файл не изменится.|Удалить «{s}» и {} её песни? Ваши исходные файлы не изменятся.|Удалить «{s}» и {} её песен? Ваши исходные файлы не изменятся.",
        L"Удалить «{s}»?",
        L"НАЗВАНИЕ СТАНЦИИ",
        L"Название станции, каким его покажет игра: не более 34 символов.",
        L"Выберите песни или их папку",
        L"Чтение песен: {} / {m}",
        L"Добавлена {} песня.|Добавлены {} песни.|Добавлено {} песен.",
        L"Станция заполнена: ещё {} песня не добавлена.|Станция заполнена: ещё {} песни не добавлены.|Станция заполнена: ещё {} песен не добавлено.",
        L"Достигнут предел в 190 песен: ещё {} песня не добавлена.|Достигнут предел в 190 песен: ещё {} песни не добавлены.|Достигнут предел в 190 песен: ещё {} песен не добавлено.",
        L"{} защищённый файл нельзя прочитать.|{} защищённых файла нельзя прочитать.|{} защищённых файлов нельзя прочитать.",
        L"{} файл — не музыка, которую может воспроизвести игра.|{} файла — не музыка, которую может воспроизвести игра.|{} файлов — не музыка, которую может воспроизвести игра.",
        L"{} уже была на этой станции.|{} уже были на этой станции.|{} уже было на этой станции.",
        L"В этой папке нет музыки.",
        L"{} песня не найдена и убрана из ваших радио.|{} песни не найдены и убраны из ваших радио.|{} песен не найдено, они убраны из ваших радио.",
        L"{} песня этой станции на отсутствующем диске: она вернётся вместе с ним.|{} песни этой станции на отсутствующем диске: они вернутся вместе с ним.|{} песен этой станции на отсутствующем диске: они вернутся вместе с ним.",
        L"Не более 24 станций: удалите одну, чтобы создать другую.",
        L"Список ваших станций (radios.json) повреждён и не читается. Он сохранён рядом под именем radios_damaged.json.",
        L"Не удалось сохранить список ваших станций рядом с pgr4.exe: ничего не изменено.",
        L"Игра запущена: ваши изменения появятся в ней при следующем запуске.",
        L"Проверка ваших песен…",
        L"Песен пока нет: игра покажет эту станцию, как только в ней появится хотя бы одна.",
        L"ПРОВЕРИТЬ ЭТОТ ПК",
        L"ПРОВЕРКА ВАШЕГО ПК",
        L"Гонка из игры измеряется в фоновом режиме, без изображения и звука, в разрешении вашего экрана (%s). Не пользуйтесь ПК во время проверки.",
        L"ЗАГРУЗКА ГОНКИ",
        L"ВАШИ НАСТРОЙКИ",
        L"ВСЕ НАСТРОЙКИ",
        L"СЕЙЧАС",
        L"СОВЕТ",
        L"РЕЗУЛЬТАТ",
        L"Экран %s, %s Гц",
        L"кадров/с\nс вашими текущими\nнастройками",
        L"кадров/с\nс предложенными\nнастройками",
        L"Измерено в сложном месте игры, в разрешении вашего экрана. Остальные настройки не меняются.",
        L"Даже с облегчёнными настройками этот ПК не достигает 60 кадров/с в разрешении вашего экрана: это лучшие из найденных.",
        L"Ваши текущие настройки уже такие, какие проверка предлагает для этого ПК.",
        L"Проверку не удалось завершить: ничего не изменено.",
        L"ПРИМЕНИТЬ",
        L"Предложенные настройки применены.",
        L"РУЛЬ",
        L"Настройте свой руль на трассе Michelin: рулевое управление, педали и кнопки. Настройка сохраняется для этой модели руля.",
        L"Нужна настройка",
        L"Запустить трассу Michelin, чтобы настроить руль?",
        L"Ваш руль ещё не настроен. Настроить его перед игрой?",
        L"НАСТРОИТЬ",
        L"Закройте игру, прежде чем настраивать руль.",
    },
    {  // ja
        L"プレイ",
        L"Project Gotham Racing 4 を起動します。Y ボタンでどこからでも起動できます。",
        L"足りないものがあります。右のチェックを確認してください。",
        L"ゲームフォルダー",
        L"PGR4 のコピーのフォルダー（default.xex があるフォルダー）。",
        L"TITLE UPDATE 2",
        L"Title Update 2 のフォルダー：展開済み（default.xexp）または Xbox パッケージ。",
        L"言語",
        L"ゲームとこのランチャーの言語。",
        L"システムリンクのネットワーク",
        L"システムリンクのメインネットワーク。自動ではすべてのネットワーク（LAN、Radmin VPN…）を検索します。ゲームの前に VPN を起動してください。",
        L"自動",
        L"終了",
        L"ランチャーを閉じます。",
        L"VISUAL C++ をインストール",
        L"ゲームには Visual C++ Redistributable 2015-2022 (x64) が必要です。Microsoft のダウンロードページを開きます。",
        L"チェック",
        L"ゲーム",
        L"Title Update 2",
        L"Visual C++",
        L"グラフィックカード",
        L"未設定：A で選択",
        L"見つかりました",
        L"見つかりません",
        L"展開済み",
        L"Xbox パッケージ",
        L"不明なバージョン",
        L"インストール済み",
        L"未インストール",
        L"DLSS 対応",
        L"FSR（DLSS なし）",
        L"DirectX 12 対応カードなし",
        L"決定",
        L"終了",
        L"ゲームフォルダーを選択（default.xex を含む）",
        L"Title Update 2 フォルダーを選択",
        L"このフォルダーには default.xex がありません。",
        L"このフォルダーに Title Update 2 がありません（default.xexp または Xbox パッケージ）。",
        L"pgr4.exe を起動できません。ランチャーと同じフォルダーに置いてください。",
        L"プレイ",
        L"プレイヤー名",
        L"ゲーム内のゲーマータグ（プレイヤー 2 は同じ名前に 2 が付きます）。",
        L"1〜15 文字の英字・数字・スペースで、先頭は英字にしてください。",
        L"PGR4 ではないか、不明なバージョンです",
        L"ゲームに適用済み",
        L"先にゲームを選択してください",
        L"ゲームには古すぎます：resource binding tier 2 対応の DirectX 12 が必要です",
        L"DLC",
        L"PGR4 のダウンロードコンテンツ (Xbox パッケージ) のフォルダー。ゲームの起動時にインストールされます。",
        L"DLC フォルダーを選択",
        L"このフォルダーに PGR4 の DLC パッケージがありません。",
        L"シェーダーを準備中",
        L"ボリューメトリックエフェクト",
        L"レース中のボリューメトリックフォグとライト。オン：シェーダーも準備されます（初回起動が長くなります）。",
        L"オン",
        L"オフ",
        L"マルチスレッドレンダリング",
        L"ゲームの描画処理をプロセッサーの2つのスレッドで準備します。プロセッサーが限界のときにフレームレートが上がります。パフォーマンスが下がったり、ゲームがクラッシュしたりする場合はオフにしてください。",
        L"オン",
        L"オフ",
        L"新しいバージョン",
        L"PGR4 の新しいバージョンが出ました。A で新機能を表示し、確認するとダウンロードしてインストールします。設定、HD パック、DLC、準備済みのシェーダーはそのまま残ります。",
        L"PGR4 の新しいバージョンが出ました。A で新機能を表示し、そのあとダウンロードページを開きます。",
        L"アップデートをダウンロード中",
        L"アップデートをインストール中",
        L"アップデートをインストールできませんでした。何も変更されていません。自分でダウンロードできるよう、そのページを開きます。",
        L"アップデートの前にゲームを終了してください。",
        L"キャンセル",
        L"UPDATE",
        L"アップデート",
        L"戻る",
        L"キーボード",
        L"キーボードでプレイヤー 1 またはプレイヤー 2 としてコントローラーの代わりにプレイし、キーを選びます。",
        L"プレイヤー 1",
        L"プレイヤー 2",
        L"オフ",
        L"キーボードをプレイヤー 1 またはプレイヤー 2 にします。そのコントローラーの代わりになり、コントローラーは残りの番号になります。矢印をクリックして変更。",
        L"デフォルトのキー",
        L"確認のあと、すべてのキーを最初の状態に戻します。",
        L"マスをクリックするか Enter を押し、新しいキーを押します（必要なら Shift、Ctrl、Alt と一緒に）。右クリックまたは Delete：消去。1 ボタンにキー 2 つまで。赤：2 つのボタンに同じキー。",
        L"新しいキーを押してください… Esc またはクリックでキャンセル。",
        L"このキーはゲームが使用中です（F2、F5、コンソール）。別のキーを選んでください。",
        L"このキーは使えません。別のキーを選んでください。",
        L"すべてのキーを最初の状態に戻しますか？選んだキーは失われます。",
        L"押し込み",
        L"十字キー",
        L"オンラインアカウント",
        L"オンラインで遊ぶためのアカウントです。新しいセーブデータは作られず、今あるセーブデータに結び付きます。1 人プレイ、画面分割、システムリンクでは不要です。",
        L"サインインしていません",
        L"パスワードが必要です",
        L"サインイン中",
        L"アカウントを作成",
        L"ほかのプレイヤーに見えるニックネームとパスワードだけ。メールアドレスは不要です。新しいセーブデータは作られず、今のデータに結び付きます。",
        L"サインイン",
        L"すでに持っているアカウントのニックネームとパスワードを使います。セーブデータは今のままです。",
        L"パスワードを変更",
        L"現在のパスワードと、新しいパスワードを 2 回入力します。",
        L"サインアウト",
        L"この PC からアカウント情報を消します。アカウントは残り、パスワードでまた開けます。",
        L"アカウントを削除",
        L"パスワードの入力と確認のあと、アカウントを完全に削除します。",
        L"このアカウントを完全に削除しますか？ 元に戻すことはできません。",
        L"ニックネーム",
        L"英字と数字で 15 文字まで。スペースは使えず、先頭は英字です。",
        L"パスワード",
        L"新しいパスワード",
        L"現在のパスワード",
        L"もう一度入力",
        L"6 文字以上。必ず控えてください。忘れたパスワードは復元も再送もできません。",
        L"確認のため、同じパスワードをもう一度入力してください。",
        L"このアカウントのパスワードです。",
        L"表示",
        L"隠す",
        L"削除",
        L"お待ちください…",
        L"アカウントを作成し、サインインしました。",
        L"サインインしました。",
        L"サインアウトしました。",
        L"パスワードを変更しました。",
        L"アカウントを削除しました。",
        L"このニックネームはすでに使われています。別のものを選んでください。",
        L"ニックネームまたはパスワードが違います。",
        L"パスワードが違います。",
        L"短すぎます。6 文字以上にしてください。",
        L"2 つのパスワードが違います。2 つ目をもう一度入力してください。",
        L"使えるのは半角の英字、数字、記号だけです。スペースは使えません。",
        L"アカウントのサーバーから応答がありません。インターネット接続を確認して、もう一度お試しください。",
        L"試行回数が多すぎます。数分待ってから、もう一度お試しください。",
        L"このアカウントは停止されています。",
        L"このアカウントはもうありません。",
        L"うまくいきませんでした。あとでもう一度お試しください。",
        L"この PC にアカウントを保存できませんでした。",
        L"アカウントを変更する前にゲームを終了してください。",
        L"グラフィックオプション",
        L"ゲームの表示とグラフィック（ゲームのメニューと同じ設定）、そしてマルチスレッドレンダリング。",
        L"ウィンドウモード",
        L"ボーダーレス：デスクトップの解像度で画面全体に表示します。フルスクリーン：次の行で選んだ解像度に画面が切り替わります。",
        L"ウィンドウ",
        L"ボーダーレス",
        L"フルスクリーン",
        L"ディスプレイサイズ",
        L"フルスクリーンで画面が切り替わる解像度です。ボーダーレスでデスクトップと違う解像度を選ぶと、フルスクリーンに切り替わります。",
        L"描画スケール",
        L"画面の解像度に関係なく、ゲームを描画する解像度です。高いほど画像は細かくなり、グラフィックカードの負荷が上がります。",
        L"画面比率",
        L"画像の形。自動：画面に合わせます。",
        L"自動",
        L"フレームレート上限",
        L"1 秒あたりのフレーム数の上限です。VSYNC がオフのときは、画面のリフレッシュレートはゲームを制限しません。",
        L"各フレームが画面の更新を待つので、画像が途中で切れることはありません。",
        L"HDテクスチャ",
        L"高解像度テクスチャのパックがインストールされていれば、ゲームのテクスチャの代わりに使います。",
        L"高品質なエフェクト",
        L"車、水、濡れた路面の新しいシェーダー。水と濡れた路面に景色が映り込みます。",
        L"高品質なディテール",
        L"景色のディテールと、それが見える距離です。ORIGINAL：ゲームのまま。高いほど PC の負荷が上がります。",
        L"高品質なギャラリー",
        L"カメラの近くの観客を、一部を平面の画像にせず、すべて 3D で表示します。",
        L"ヘッドライトのフレア",
        L"車のヘッドライトのまわりの光の強さです。フル：元のゲームのまま。",
        L"フル",
        L"中",
        L"軽量",
        L"アンビエントオクルージョン",
        L"GTAO：面が接するところやくぼんだところにやわらかい影をつけます。",
        L"異方性フィルタリング",
        L"遠くの路面のように、斜めから見たテクスチャの鮮明さです。ゲーム：元のゲームのまま。",
        L"ゲーム",
        L"モーションブラー",
        L"レース中とリプレイでの、ゲームのモーションブラーです。",
        L"オン",
        L"オフ",
        L"オン",
        L"オフ",
        L"オプションを変更する前にゲームを終了してください。",
        L"パックなし",
        L"HD テクスチャパックがインストールされていません。pgr4.exe と同じ場所に textures_hd.pak がないか、不完全です。ゲームは元のテクスチャを使います。",
        L"アンチエイリアス",
        L"品質",
        L"ネイティブ (100%)",
        L"品質",
        L"バランス",
        L"パフォーマンス",
        L"ウルトラパフォーマンス",
        L"フレーム生成",
        L"ギザギザの輪郭を滑らかにする方法です。MSAA：オリジナルのゲームの方法。DLSS（RTX カード）、FSR、XeSS（すべてのカード）は低い解像度でゲームを描画し、映像を再構成します。",
        L"MSAA のサンプル数です。多いほど輪郭が滑らかになり、グラフィックカードの負荷が高くなります。",
        L"映像を再構成する元の解像度です。ネイティブ：本来の解像度。低いほどグラフィックカードの負荷が下がり、映像の細かさも下がります。",
        L"ゲームが描画するフレームの間にフレームを生成し、動きをより滑らかにします。",
        L"フレーム生成には、アンチエイリアスの行で DLSS、FSR、XeSS のいずれかが必要です。",
        L"DLSS でのフレーム生成には、RTX 40 以降のカードと、Windows の「ハードウェア アクセラレータによる GPU スケジューリング」をオンにすることが必要です。",
        L"この選択ではフレーム生成を使用できません。",
        L"ゲームフォルダー / ISO",
        L"PGR4 のコピーのフォルダー（default.xex があるフォルダー）、またはその ISO。ゲームが直接読み込み、何もコピーしないので、移動しないでください。",
        L"ゲームフォルダーまたは ISO を選択",
        L"このフォルダーを選択",
        L"Xbox 360 ゲームの ISO ではありません",
        L"ISO が不完全：ファイルの末尾がありません",
        L"ISO が破損しているか読み込めません",
        L"マイ ラジオ",
        L"お持ちの音楽で作る自分だけのラジオ局。ゲームのラジオに加わります。",
        L"{} 局",
        L"新しいラジオ局",
        L"曲を追加",
        L"最初のラジオ局を作り、音楽を追加してください。",
        L"作ったラジオ局はゲームのラジオに加わります：MP3、WMA、M4A、FLAC、OGG、OPUS、WAV、AIFF。",
        L"曲名、アーティスト、アルバム、レーベル、年はファイルの情報から取得します。情報がない場合はファイル名が曲名になります。",
        L"曲",
        L"名前の変更",
        L"削除",
        L"追加",
        L"外す",
        L"「{s}」とその {} 曲を削除しますか？ 元のファイルはそのまま残ります。",
        L"「{s}」を削除しますか？",
        L"ラジオ局の名前",
        L"ゲームに表示されるラジオ局の名前です（34 文字まで）。",
        L"曲またはフォルダーを選択",
        L"曲を読み込み中：{} / {m}",
        L"{} 曲を追加しました。",
        L"このラジオ局はいっぱいです：残り {} 曲は追加されませんでした。",
        L"ラジオ全体で 190 曲に達しました：残り {} 曲は追加されませんでした。",
        L"保護された {} 個のファイルは読み込めません。",
        L"{} 個のファイルは、ゲームで再生できる音楽ではありません。",
        L"{} 曲はすでにこのラジオ局にあります。",
        L"このフォルダーに音楽はありません。",
        L"見つからなくなった {} 曲をラジオから外しました。",
        L"このラジオ局の {} 曲は、接続されていないディスクにあります。ディスクが戻ると曲も戻ります。",
        L"ラジオ局は 24 局までです。新しく作るには 1 局削除してください。",
        L"ラジオ局のリスト（radios.json）が壊れていて読み込めません。radios_damaged.json という名前で同じ場所に残してあります。",
        L"ラジオ局のリストを pgr4.exe と同じ場所に保存できませんでした。何も変更されていません。",
        L"ゲームが起動中です。ここでの変更は次回の起動時に反映されます。",
        L"曲を確認中…",
        L"まだ曲がありません。曲を追加すると、このラジオ局がゲームに表示されます。",
        L"このPCをテスト",
        L"PCのテスト",
        L"ゲームのレースを画面の解像度（%s）で、映像も音も出さずに測定しています。テスト中はPCを使わないでください。",
        L"レースを読み込み中",
        L"現在の設定",
        L"すべての設定",
        L"現在",
        L"提案",
        L"結果",
        L"画面 %s、%s Hz",
        L"枚/秒\n現在の設定",
        L"枚/秒\n提案の設定",
        L"ゲーム内の負荷の高い場所で、画面の解像度で測定しました。ほかの設定は変わりません。",
        L"設定を軽くしても、このPCは画面の解像度で毎秒60枚に届きません。見つかった中で最良の設定です。",
        L"現在の設定は、すでにこのPCに提案される設定と同じです。",
        L"テストを最後まで行えませんでした。何も変更されていません。",
        L"適用",
        L"提案の設定を適用しました。",
        L"ハンドル",
        L"ミシュランのコースでハンドルを設定します（ステアリング、ペダル、ボタン）。設定はこのハンドルの機種用に保存されます。",
        L"未設定",
        L"ミシュランのコースを起動してハンドルを設定しますか？",
        L"ハンドルがまだ設定されていません。プレイの前に設定しますか？",
        L"設定する",
        L"ハンドルを設定する前にゲームを終了してください。",
    },
    {  // ko
        L"플레이",
        L"Project Gotham Racing 4를 시작합니다. 어디서든 Y 버튼으로 시작할 수 있습니다.",
        L"무언가 빠져 있습니다. 오른쪽 확인 항목을 보세요.",
        L"게임 폴더",
        L"default.xex가 있는 PGR4 사본 폴더입니다.",
        L"TITLE UPDATE 2",
        L"Title Update 2 폴더: 압축 해제됨(default.xexp) 또는 Xbox 패키지.",
        L"언어",
        L"게임과 이 런처의 언어입니다.",
        L"시스템 연결 네트워크",
        L"시스템 연결의 기본 네트워크입니다. 자동으로 두면 모든 네트워크(LAN, Radmin VPN…)를 검색합니다. 게임 전에 VPN을 시작하세요.",
        L"자동",
        L"종료",
        L"런처를 닫습니다.",
        L"VISUAL C++ 설치",
        L"게임에 Visual C++ Redistributable 2015-2022 (x64)가 필요합니다. Microsoft 다운로드 페이지를 엽니다.",
        L"확인 항목",
        L"게임",
        L"Title Update 2",
        L"Visual C++",
        L"그래픽 카드",
        L"설정 안 됨: A로 선택",
        L"찾음",
        L"찾을 수 없음",
        L"압축 해제됨",
        L"Xbox 패키지",
        L"알 수 없는 버전",
        L"설치됨",
        L"없음",
        L"DLSS 사용 가능",
        L"FSR (DLSS 없음)",
        L"DirectX 12 카드 없음",
        L"선택",
        L"종료",
        L"게임 폴더 선택 (default.xex 포함)",
        L"Title Update 2 폴더 선택",
        L"이 폴더에 default.xex가 없습니다.",
        L"이 폴더에 Title Update 2가 없습니다 (default.xexp 또는 Xbox 패키지).",
        L"pgr4.exe를 시작할 수 없습니다. 런처와 같은 폴더에 있어야 합니다.",
        L"플레이",
        L"플레이어 이름",
        L"게임 속 게이머태그입니다(플레이어 2는 같은 이름 뒤에 2).",
        L"영문자, 숫자, 공백 1~15자이며 영문자로 시작해야 합니다.",
        L"PGR4가 아니거나 알 수 없는 버전",
        L"게임에 포함됨",
        L"먼저 게임을 선택하세요",
        L"이 게임에는 너무 오래되었습니다: resource binding tier 2를 지원하는 DirectX 12가 필요합니다",
        L"DLC",
        L"PGR4 다운로드 콘텐츠(Xbox 패키지) 폴더입니다. 게임 시작 시 설치됩니다.",
        L"DLC 폴더 선택",
        L"이 폴더에 PGR4 DLC 패키지가 없습니다.",
        L"셰이더 준비 중",
        L"체적 효과",
        L"레이스 중 체적 안개와 조명. 켜기: 셰이더도 준비됩니다(첫 실행이 길어짐).",
        L"켜기",
        L"끄기",
        L"멀티스레드 렌더링",
        L"게임의 그리기 작업을 프로세서의 두 스레드에서 준비합니다. 프로세서가 게임을 제한할 때 초당 프레임이 늘어납니다. 성능이 떨어지거나 게임이 충돌하면 끄세요.",
        L"켜기",
        L"끄기",
        L"새 버전",
        L"PGR4의 새 버전이 나왔습니다. A 버튼으로 새로운 내용을 보고, 확인하면 다운로드하여 설치합니다. 설정, HD 팩, DLC, 이미 준비된 셰이더는 그대로 유지됩니다.",
        L"PGR4의 새 버전이 나왔습니다. A 버튼으로 새로운 내용을 보고, 이어서 다운로드 페이지를 엽니다.",
        L"업데이트 다운로드 중",
        L"업데이트 설치 중",
        L"업데이트를 설치하지 못했으며 아무것도 바뀌지 않았습니다. 직접 다운로드할 수 있도록 해당 페이지를 엽니다.",
        L"업데이트하기 전에 게임을 종료하세요.",
        L"취소",
        L"UPDATE",
        L"업데이트",
        L"뒤로",
        L"키보드",
        L"컨트롤러 대신 키보드로 플레이어 1 또는 플레이어 2가 되어 플레이하고 키를 고릅니다.",
        L"플레이어 1",
        L"플레이어 2",
        L"끄기",
        L"키보드를 플레이어 1 또는 플레이어 2로 씁니다. 그 컨트롤러 자리를 대신하고 컨트롤러는 나머지 자리를 맡습니다. 화살표를 클릭해 변경.",
        L"기본 키",
        L"확인 후 모든 키를 처음 상태로 되돌립니다.",
        L"칸을 클릭하거나 Enter를 누른 뒤 새 키를 누릅니다(원하면 Shift, Ctrl, Alt와 함께). 오른쪽 클릭 또는 Delete: 지우기. 버튼당 키 2개, 빨간색: 두 버튼에 같은 키.",
        L"새 키를 누르세요… Esc 또는 클릭하면 취소.",
        L"게임이 이미 쓰는 키입니다(F2, F5, 콘솔). 다른 키를 고르세요.",
        L"이 키는 쓸 수 없습니다. 다른 키를 고르세요.",
        L"모든 키를 처음 상태로 되돌릴까요? 고른 키는 사라집니다.",
        L"누르기",
        L"방향 패드",
        L"온라인 계정",
        L"온라인으로 플레이하기 위한 계정입니다. 새 저장 데이터를 만들지 않고 이미 있는 저장 데이터에 연결됩니다. 혼자 플레이, 화면 분할, 시스템 연결에는 필요 없습니다.",
        L"로그인하지 않음",
        L"비밀번호 필요",
        L"로그인됨",
        L"계정 만들기",
        L"다른 플레이어에게 보이는 닉네임과 비밀번호만 있으면 됩니다. 이메일 주소는 필요 없습니다. 계정은 새 저장 데이터를 만들지 않고 이미 있는 저장 데이터에 연결됩니다.",
        L"로그인",
        L"이미 있는 계정의 닉네임과 비밀번호로 로그인합니다. 저장 데이터는 그대로입니다.",
        L"비밀번호 변경",
        L"현재 비밀번호를 묻고, 새 비밀번호를 두 번 묻습니다.",
        L"로그아웃",
        L"이 PC에서 계정을 지웁니다. 계정은 그대로 있으며 비밀번호로 다시 열 수 있습니다.",
        L"계정 삭제",
        L"비밀번호와 확인을 거쳐 계정을 완전히 삭제합니다.",
        L"이 계정을 완전히 삭제할까요? 되돌릴 수 없습니다.",
        L"닉네임",
        L"영문자와 숫자로 15자까지, 공백 없이 영문자로 시작해야 합니다.",
        L"비밀번호",
        L"새 비밀번호",
        L"현재 비밀번호",
        L"한 번 더 입력",
        L"6자 이상. 꼭 적어 두세요. 잊은 비밀번호는 복구하거나 다시 보낼 수 없습니다.",
        L"확인을 위해 같은 비밀번호를 한 번 더 입력하세요.",
        L"이 계정의 비밀번호입니다.",
        L"표시",
        L"숨기기",
        L"지우기",
        L"잠시만요…",
        L"계정을 만들고 로그인했습니다.",
        L"로그인했습니다.",
        L"로그아웃했습니다.",
        L"비밀번호를 변경했습니다.",
        L"계정을 삭제했습니다.",
        L"이미 사용 중인 닉네임입니다. 다른 것을 선택하세요.",
        L"닉네임 또는 비밀번호가 틀렸습니다.",
        L"비밀번호가 틀렸습니다.",
        L"너무 짧습니다. 6자 이상이어야 합니다.",
        L"두 비밀번호가 다릅니다. 두 번째 것을 다시 입력하세요.",
        L"영문자, 숫자, 일반 기호만 사용할 수 있으며 공백은 안 됩니다.",
        L"계정 서버가 응답하지 않습니다. 인터넷 연결을 확인한 뒤 다시 시도하세요.",
        L"시도 횟수가 너무 많습니다. 몇 분 뒤에 다시 시도하세요.",
        L"차단된 계정입니다.",
        L"더 이상 없는 계정입니다.",
        L"실패했습니다. 나중에 다시 시도하세요.",
        L"이 PC에 계정을 저장하지 못했습니다.",
        L"계정을 변경하기 전에 게임을 종료하세요.",
        L"그래픽 옵션",
        L"게임 메뉴와 같은 화면 및 그래픽 설정과 멀티스레드 렌더링입니다.",
        L"창 모드",
        L"테두리 없음: 바탕 화면 해상도로 화면 전체에 표시합니다. 전체 화면: 다음 줄에서 고른 해상도로 화면이 전환됩니다.",
        L"창",
        L"테두리 없음",
        L"전체 화면",
        L"화면 해상도",
        L"전체 화면에서 화면이 전환되는 해상도입니다. 테두리 없음에서 바탕 화면과 다른 해상도를 고르면 전체 화면으로 전환됩니다.",
        L"해상도 스케일",
        L"화면 해상도와 상관없이 게임을 그리는 해상도입니다. 높을수록 이미지가 세밀해지고 그래픽 카드의 부담이 커집니다.",
        L"화면비",
        L"이미지의 비율입니다. 자동: 화면에 맞춥니다.",
        L"자동",
        L"프레임 제한",
        L"넘지 않을 초당 프레임 수입니다. VSYNC를 끄면 화면 주사율이 더 이상 게임을 제한하지 않습니다.",
        L"각 프레임이 화면 갱신을 기다리므로 이미지가 둘로 잘리지 않습니다.",
        L"HD 질감",
        L"고해상도 질감 팩이 설치되어 있으면 게임의 질감 대신 사용합니다.",
        L"향상된 효과",
        L"자동차, 물, 젖은 도로의 새로운 셰이더입니다. 물과 젖은 도로에 배경이 비칩니다.",
        L"향상된 디테일",
        L"배경의 디테일과 그것이 보이는 거리입니다. ORIGINAL: 게임 그대로. 높을수록 PC의 부담이 커집니다.",
        L"향상된 관중",
        L"카메라 근처의 관중 일부를 평면 이미지로 두지 않고 모두 3D로 표시합니다.",
        L"헤드라이트 플레어",
        L"자동차 헤드라이트 주변 빛의 세기입니다. 전체: 원래 게임 그대로.",
        L"전체",
        L"중간",
        L"경량",
        L"주변광 음영",
        L"GTAO: 면이 맞닿거나 들어간 곳에 부드러운 그림자를 넣습니다.",
        L"비등방성 필터링",
        L"먼 도로처럼 비스듬히 보이는 질감의 선명도입니다. 게임: 원래 게임 그대로.",
        L"게임",
        L"모션 블러",
        L"레이스와 리플레이에서 게임의 모션 블러입니다.",
        L"켜기",
        L"끄기",
        L"켜기",
        L"끄기",
        L"옵션을 변경하기 전에 게임을 종료하세요.",
        L"팩 없음",
        L"HD 질감 팩이 설치되어 있지 않습니다. pgr4.exe 옆에 textures_hd.pak이 없거나 불완전합니다. 게임은 원래 질감을 사용합니다.",
        L"안티에일리어싱",
        L"품질",
        L"네이티브 (100%)",
        L"품질",
        L"균형",
        L"성능",
        L"울트라 성능",
        L"프레임 생성",
        L"계단 모양의 윤곽을 매끄럽게 하는 방식입니다. MSAA: 원래 게임의 방식. DLSS(RTX 카드), FSR, XeSS(모든 카드)는 낮은 해상도로 게임을 그린 뒤 화면을 재구성합니다.",
        L"MSAA의 샘플 수입니다. 많을수록 윤곽이 매끄럽고 그래픽 카드의 부담이 커집니다.",
        L"화면을 재구성하는 원본 해상도입니다. 네이티브: 전체 해상도. 낮을수록 그래픽 카드의 부담이 줄고 화면이 덜 세밀해집니다.",
        L"게임이 그리는 프레임 사이에 프레임을 생성하여 움직임을 더 부드럽게 합니다.",
        L"프레임 생성을 사용하려면 안티에일리어싱 줄에서 DLSS, FSR 또는 XeSS를 선택해야 합니다.",
        L"DLSS의 프레임 생성에는 RTX 40 이상의 카드와 Windows의 \"하드웨어 가속 GPU 일정 예약\"이 켜져 있어야 합니다.",
        L"이 선택에서는 프레임 생성을 사용할 수 없습니다.",
        L"게임 폴더 / ISO",
        L"PGR4 사본의 폴더(default.xex 포함) 또는 ISO입니다. 게임이 직접 읽으며 아무것도 복사하지 않으므로 옮기지 마세요.",
        L"게임 폴더 또는 ISO 선택",
        L"이 폴더 선택",
        L"Xbox 360 게임 ISO가 아님",
        L"불완전한 ISO: 파일 끝부분이 없음",
        L"손상되었거나 읽을 수 없는 ISO",
        L"내 라디오",
        L"내 음악으로 만드는 나만의 라디오 방송국입니다. 게임의 라디오에 추가됩니다.",
        L"방송국 {}개",
        L"새 방송국",
        L"곡 추가",
        L"첫 방송국을 만든 다음 음악을 추가하세요.",
        L"내 방송국은 게임의 라디오에 추가됩니다: MP3, WMA, M4A, FLAC, OGG, OPUS, WAV, AIFF.",
        L"제목, 아티스트, 앨범, 레이블, 연도는 파일 정보에서 가져옵니다. 정보가 없으면 파일 이름이 제목이 됩니다.",
        L"곡",
        L"이름 변경",
        L"삭제",
        L"추가",
        L"빼기",
        L"\"{s}\" 방송국과 {}곡을 삭제할까요? 원본 파일은 그대로 유지됩니다.",
        L"\"{s}\" 방송국을 삭제할까요?",
        L"방송국 이름",
        L"게임에 표시될 방송국 이름입니다. 최대 34자입니다.",
        L"곡 또는 폴더 선택",
        L"곡 읽는 중: {} / {m}",
        L"{}곡을 추가했습니다.",
        L"방송국이 가득 찼습니다: 나머지 {}곡은 추가되지 않았습니다.",
        L"라디오 전체 190곡에 도달했습니다: 나머지 {}곡은 추가되지 않았습니다.",
        L"보호된 파일 {}개는 읽을 수 없습니다.",
        L"파일 {}개는 게임에서 재생할 수 있는 음악이 아닙니다.",
        L"{}곡은 이미 이 방송국에 있습니다.",
        L"이 폴더에는 음악이 없습니다.",
        L"찾을 수 없는 {}곡을 라디오에서 뺐습니다.",
        L"이 방송국의 {}곡은 연결되지 않은 디스크에 있습니다. 디스크가 돌아오면 함께 돌아옵니다.",
        L"방송국은 최대 24개입니다. 새로 만들려면 하나를 삭제하세요.",
        L"방송국 목록(radios.json)이 손상되어 읽을 수 없습니다. 같은 위치에 radios_damaged.json 이름으로 보관됩니다.",
        L"방송국 목록을 pgr4.exe 옆에 저장할 수 없습니다. 아무것도 바뀌지 않았습니다.",
        L"게임이 실행 중입니다. 여기서 바꾼 내용은 다음에 시작할 때 적용됩니다.",
        L"곡 확인 중…",
        L"아직 곡이 없습니다. 곡을 추가하면 게임에 이 방송국이 표시됩니다.",
        L"이 PC 테스트",
        L"PC 테스트",
        L"게임의 레이스를 화면 해상도(%s)로 영상과 소리 없이 측정하고 있습니다. 테스트 중에는 PC를 사용하지 마십시오.",
        L"레이스 불러오는 중",
        L"현재 설정",
        L"모든 설정",
        L"현재",
        L"제안",
        L"결과",
        L"화면 %s, %s Hz",
        L"장/초\n현재 설정",
        L"장/초\n제안된 설정",
        L"게임에서 부하가 큰 곳을 화면 해상도로 측정했습니다. 다른 설정은 바뀌지 않습니다.",
        L"설정을 낮추어도 이 PC는 화면 해상도에서 초당 60장에 미치지 못합니다. 찾은 것 중 가장 좋은 설정입니다.",
        L"현재 설정이 이미 이 PC에 제안되는 설정과 같습니다.",
        L"테스트를 끝내지 못했습니다. 아무것도 바뀌지 않았습니다.",
        L"적용",
        L"제안된 설정을 적용했습니다.",
        L"휠",
        L"미쉐린 트랙에서 휠을 설정합니다: 조향, 페달, 버튼. 설정은 이 휠 모델에 저장됩니다.",
        L"설정 필요",
        L"미쉐린 트랙을 실행하여 휠을 설정할까요?",
        L"휠이 아직 설정되지 않았습니다. 플레이하기 전에 설정할까요?",
        L"설정",
        L"휠을 설정하기 전에 게임을 종료하세요.",
    },
    {  // tc
        L"開始遊戲",
        L"啟動 Project Gotham Racing 4。在任何位置按 Y 即可啟動。",
        L"缺少必要內容：請查看右側的檢查項目。",
        L"遊戲資料夾",
        L"你的 PGR4 副本所在的資料夾（包含 default.xex）。",
        L"TITLE UPDATE 2",
        L"Title Update 2 的資料夾：已解壓縮（default.xexp）或 Xbox 套件。",
        L"語言",
        L"遊戲與本啟動器的語言。",
        L"系統連線網路",
        L"系統連線的主要網路。自動模式會搜尋所有網路（區域網路、Radmin VPN…）：請在遊戲前啟動 VPN。",
        L"自動",
        L"結束",
        L"關閉啟動器。",
        L"安裝 VISUAL C++",
        L"遊戲需要 Visual C++ Redistributable 2015-2022 (x64)。開啟 Microsoft 下載頁面。",
        L"檢查",
        L"遊戲",
        L"Title Update 2",
        L"Visual C++",
        L"顯示卡",
        L"未設定：按 A 選擇",
        L"已找到",
        L"找不到",
        L"已解壓縮",
        L"Xbox 套件",
        L"無法辨識的版本",
        L"已安裝",
        L"缺少",
        L"支援 DLSS",
        L"FSR（無 DLSS）",
        L"沒有 DirectX 12 顯示卡",
        L"確認",
        L"結束",
        L"選擇遊戲資料夾（包含 default.xex）",
        L"選擇 Title Update 2 資料夾",
        L"此資料夾中沒有 default.xex。",
        L"此資料夾中沒有 Title Update 2（default.xexp 或 Xbox 套件）。",
        L"無法啟動 pgr4.exe：它必須與啟動器位於同一資料夾。",
        L"開始遊戲",
        L"玩家名稱",
        L"你在遊戲中的玩家代號（玩家 2 為同名加 2）。",
        L"1 到 15 個英文字母、數字或空格，並以字母開頭。",
        L"不是 PGR4 或版本不明",
        L"已整合至遊戲",
        L"請先選擇遊戲",
        L"對本遊戲而言過舊：需要支援 resource binding tier 2 的 DirectX 12",
        L"DLC",
        L"PGR4 下載內容 (Xbox 套件) 的資料夾，於遊戲啟動時安裝。",
        L"選擇 DLC 資料夾",
        L"此資料夾中沒有 PGR4 的 DLC 套件。",
        L"正在準備著色器",
        L"體積效果",
        L"比賽中的體積霧與光線。開啟：其著色器也會一併準備（首次啟動較久）。",
        L"開啟",
        L"關閉",
        L"多執行緒渲染",
        L"在處理器的兩個執行緒上準備遊戲的繪製指令：處理器限制遊戲時可提高每秒影格數。若效能下降或遊戲當機，請關閉此選項。",
        L"開啟",
        L"關閉",
        L"新版本",
        L"PGR4 推出了新版本。按 A 查看更新內容，確認後即下載並安裝；你的設定、HD 包、DLC 與已準備好的著色器都會保留。",
        L"PGR4 推出了新版本。按 A 查看更新內容，然後開啟其下載頁面。",
        L"正在下載更新",
        L"正在安裝更新",
        L"無法安裝更新，未做任何變更：將開啟其頁面，讓你自行下載。",
        L"更新前請先關閉遊戲。",
        L"取消",
        L"UPDATE",
        L"更新",
        L"返回",
        L"鍵盤",
        L"以鍵盤代替控制器作為玩家 1 或玩家 2 遊玩，並選擇按鍵。",
        L"玩家 1",
        L"玩家 2",
        L"關閉",
        L"鍵盤作為玩家 1 或玩家 2：取代該控制器的位置，控制器使用其他位置。點擊箭頭切換。",
        L"預設按鍵",
        L"確認後，所有按鍵恢復為最初設定。",
        L"點擊格子或按 Enter，再按新的按鍵（可同時按 Shift、Ctrl 或 Alt）。右鍵或 Delete：清除。每個按鈕兩個按鍵；紅色：一個按鍵用於兩個按鈕。",
        L"請按新的按鍵… 按 Esc 或點擊以取消。",
        L"遊戲已使用此按鍵（F2、F5、主控台）：請選擇其他按鍵。",
        L"此按鍵無法使用：請選擇其他按鍵。",
        L"要將所有按鍵恢復為最初設定嗎？已選的按鍵將會遺失。",
        L"按下",
        L"方向鍵",
        L"線上帳號",
        L"線上遊玩用的帳號。它不會建立新的存檔，而是連結到你現有的存檔。單人、分割畫面和系統連線都不需要。",
        L"未登入",
        L"需要密碼",
        L"已登入",
        L"建立帳號",
        L"一個其他玩家看得到的暱稱和一組密碼，不需要電子郵件地址。帳號不會建立新的存檔，而是連結到你現有的存檔。",
        L"登入",
        L"使用你已有帳號的暱稱和密碼。你的存檔維持不變。",
        L"變更密碼",
        L"先輸入目前的密碼，再輸入兩次新密碼。",
        L"登出",
        L"這台電腦會忘記此帳號。帳號仍然存在，輸入密碼即可再次開啟。",
        L"刪除帳號",
        L"輸入密碼並確認後，永久刪除帳號。",
        L"要永久刪除此帳號嗎？此動作無法復原。",
        L"暱稱",
        L"最多 15 個英文字母和數字，不含空格，並以字母開頭。",
        L"密碼",
        L"新密碼",
        L"目前的密碼",
        L"再次輸入",
        L"至少 6 個字元。請記下來：忘記的密碼無法找回，也無法重新寄送。",
        L"再輸入一次相同的密碼以確認。",
        L"此帳號的密碼。",
        L"顯示",
        L"隱藏",
        L"刪除",
        L"請稍候…",
        L"帳號已建立，並已登入。",
        L"已登入。",
        L"已登出。",
        L"密碼已變更。",
        L"帳號已刪除。",
        L"此暱稱已被使用，請選擇其他暱稱。",
        L"暱稱或密碼錯誤。",
        L"密碼錯誤。",
        L"太短：至少 6 個字元。",
        L"兩次密碼不同，請重新輸入第二次。",
        L"只能使用英文字母、數字和一般符號，不含空格。",
        L"帳號伺服器沒有回應：請檢查網際網路連線，然後再試一次。",
        L"嘗試次數過多：請等幾分鐘後再試。",
        L"此帳號已被封鎖。",
        L"此帳號已不存在。",
        L"未能成功，請稍後再試。",
        L"無法在這台電腦上儲存帳號。",
        L"變更帳號前請先關閉遊戲。",
        L"視訊選項",
        L"遊戲的顯示與圖形，與遊戲選單中的設定相同，以及多執行緒渲染。",
        L"視窗模式",
        L"無邊視窗：以桌面的解析度顯示整個螢幕。全螢幕：螢幕切換到下一行所選的解析度。",
        L"視窗",
        L"無邊視窗",
        L"全螢幕",
        L"顯示大小",
        L"全螢幕時螢幕切換到的解析度。在無邊視窗下，選擇與桌面不同的解析度會切換到全螢幕。",
        L"影像大小",
        L"繪製遊戲的解析度，與螢幕的解析度無關。越高，影像越細緻，顯示卡的負擔也越重。",
        L"畫面比例",
        L"影像的形狀。自動：與螢幕相同。",
        L"自動",
        L"畫格率上限",
        L"每秒影格數的上限。關閉 VSYNC 時，螢幕的更新率不再限制遊戲。",
        L"每個影格都等待螢幕更新：影像不會被切成兩半。",
        L"高畫質材質",
        L"安裝高畫質材質包後，以其取代遊戲的材質。",
        L"增強效果",
        L"車輛、水面與濕滑路面的新著色器，水面與濕滑路面會映出周圍景物。",
        L"增強細節",
        L"景物的細節以及可見的距離。ORIGINAL：遊戲原本的細節。越高，電腦的負擔越重。",
        L"增強人群",
        L"鏡頭附近的觀眾全部以 3D 顯示，不再有一部分是平面圖片。",
        L"車燈光環",
        L"車輛頭燈周圍光暈的強度。完整：與原版遊戲相同。",
        L"完整",
        L"中等",
        L"輕量",
        L"環境光阻隔",
        L"GTAO：在表面相接或凹陷之處加上柔和的陰影。",
        L"非等向性過濾",
        L"斜看材質時的清晰度，例如遠處的路面。遊戲：與原版遊戲相同。",
        L"遊戲",
        L"動態模糊",
        L"比賽與重播中遊戲的動態模糊。",
        L"開啟",
        L"關閉",
        L"開啟",
        L"關閉",
        L"變更選項前請先關閉遊戲。",
        L"未安裝材質包",
        L"未安裝高畫質材質包：pgr4.exe 旁沒有 textures_hd.pak，或檔案不完整。遊戲會使用原本的材質。",
        L"ANTI-ALIASING",
        L"品質",
        L"原生 (100%)",
        L"品質",
        L"平衡",
        L"效能",
        L"極致效能",
        L"畫格生成",
        L"讓鋸齒狀的邊緣變平滑的方式。MSAA：原版遊戲的方式。DLSS（RTX 顯示卡）、FSR 與 XeSS（所有顯示卡）以較低的解析度繪製遊戲，再重建畫面。",
        L"MSAA 的取樣數。越多，邊緣越平滑，顯示卡的負擔也越重。",
        L"用來重建畫面的解析度。原生：完整的解析度。越低，顯示卡的負擔越輕，畫面也越不細緻。",
        L"在遊戲繪製的畫格之間生成畫格，讓動作更流暢。",
        L"畫格生成需要在 ANTI-ALIASING 一行選擇 DLSS、FSR 或 XeSS。",
        L"使用 DLSS 時，畫格生成需要 RTX 40 或更新的顯示卡，並在 Windows 中開啟「硬體加速 GPU 排程」。",
        L"此選擇無法使用畫格生成。",
        L"遊戲資料夾 / ISO",
        L"你的 PGR4 副本所在的資料夾（包含 default.xex），或其 ISO。遊戲會直接讀取，不會複製任何內容，因此請勿移動。",
        L"選擇遊戲資料夾或其 ISO",
        L"選擇此資料夾",
        L"不是 Xbox 360 遊戲的 ISO",
        L"ISO 不完整：缺少檔案結尾",
        L"ISO 損毀或無法讀取",
        L"我的電台",
        L"用你自己的音樂建立的電台，加入遊戲的電台之中。",
        L"{} 個電台",
        L"新增電台",
        L"新增曲目",
        L"請建立第一個電台，然後加入你的音樂。",
        L"你的電台會加入遊戲的電台：MP3、WMA、M4A、FLAC、OGG、OPUS、WAV 或 AIFF。",
        L"曲名、演出者、專輯、唱片公司和年份取自檔案的資訊；沒有資訊時，以檔案名稱作為曲名。",
        L"曲目",
        L"重新命名",
        L"刪除",
        L"新增",
        L"移除",
        L"要刪除「{s}」及其 {} 首曲目嗎？你的原始檔案不會變動。",
        L"要刪除「{s}」嗎？",
        L"電台名稱",
        L"遊戲中顯示的電台名稱：最多 34 個字元。",
        L"選擇曲目或其資料夾",
        L"正在讀取曲目：{} / {m}",
        L"已新增 {} 首曲目。",
        L"電台已滿：另有 {} 首未加入。",
        L"你的電台已達 190 首曲目：另有 {} 首未加入。",
        L"{} 個受保護的檔案無法讀取。",
        L"{} 個檔案不是遊戲可播放的音樂。",
        L"{} 首已在此電台中。",
        L"此資料夾中沒有音樂。",
        L"已從你的電台移除 {} 首找不到的曲目。",
        L"此電台有 {} 首曲目在未連接的磁碟上：磁碟恢復後便會回來。",
        L"最多 24 個電台：請先刪除一個，再建立新的。",
        L"你的電台清單（radios.json）已損毀，無法讀取。它以 radios_damaged.json 的名稱保留在原處。",
        L"無法將你的電台清單儲存到 pgr4.exe 旁：沒有任何變更。",
        L"遊戲正在執行：你在此所做的變更將於下次啟動時生效。",
        L"正在檢查你的曲目…",
        L"尚無曲目：加入曲目後，遊戲才會顯示此電台。",
        L"測試這台電腦",
        L"正在測試你的電腦",
        L"正在背景以你的螢幕解析度（%s）測量遊戲中的一場比賽，沒有畫面也沒有聲音。測試期間請勿使用電腦。",
        L"正在載入比賽",
        L"你目前的設定",
        L"所有設定",
        L"目前",
        L"建議",
        L"結果",
        L"螢幕 %s，%s Hz",
        L"張/秒\n目前的設定",
        L"張/秒\n建議的設定",
        L"在遊戲中負載較重的地方，以你的螢幕解析度測量。其他設定不會改變。",
        L"即使降低設定，這台電腦在你的螢幕解析度下仍達不到每秒 60 張：以下是找到的最佳設定。",
        L"你目前的設定已經是測試為這台電腦建議的設定。",
        L"測試未能完成：沒有任何變更。",
        L"套用",
        L"已套用建議的設定。",
        L"方向盤",
        L"在米其林賽道上設定方向盤：轉向、踏板與按鍵。設定會為此型號的方向盤保留。",
        L"待設定",
        L"要啟動米其林賽道來設定方向盤嗎？",
        L"您的方向盤尚未設定。要在遊戲前先設定嗎？",
        L"設定",
        L"設定方向盤前請先關閉遊戲。",
    },
    {  // sc
        L"开始游戏",
        L"启动 Project Gotham Racing 4。在任何位置按 Y 即可启动。",
        L"缺少必要内容：请查看右侧的检查项。",
        L"游戏文件夹",
        L"你的 PGR4 副本所在的文件夹（包含 default.xex）。",
        L"TITLE UPDATE 2",
        L"Title Update 2 的文件夹：已解压（default.xexp）或 Xbox 安装包。",
        L"语言",
        L"游戏和本启动器的语言。",
        L"系统互联的网络",
        L"系统互联的主网络。自动模式会搜索所有网络（局域网、Radmin VPN…）：请在游戏前启动 VPN。",
        L"自动",
        L"退出",
        L"关闭启动器。",
        L"安装 VISUAL C++",
        L"游戏需要 Visual C++ Redistributable 2015-2022 (x64)。打开 Microsoft 下载页面。",
        L"检查",
        L"游戏",
        L"Title Update 2",
        L"Visual C++",
        L"显卡",
        L"未设置：按 A 选择",
        L"已找到",
        L"未找到",
        L"已解压",
        L"Xbox 安装包",
        L"无法识别的版本",
        L"已安装",
        L"缺失",
        L"支持 DLSS",
        L"FSR（无 DLSS）",
        L"没有 DirectX 12 显卡",
        L"确认",
        L"退出",
        L"选择游戏文件夹（包含 default.xex）",
        L"选择 Title Update 2 文件夹",
        L"此文件夹中没有 default.xex。",
        L"此文件夹中没有 Title Update 2（default.xexp 或 Xbox 安装包）。",
        L"无法启动 pgr4.exe：它必须与启动器位于同一文件夹。",
        L"开始游戏",
        L"玩家名称",
        L"你在游戏中的玩家代号（玩家 2 为同名加 2）。",
        L"1 到 15 个英文字母、数字或空格，并以字母开头。",
        L"不是 PGR4 或版本未知",
        L"已集成到游戏中",
        L"请先选择游戏",
        L"对本游戏而言过旧：需要支持 resource binding tier 2 的 DirectX 12",
        L"DLC",
        L"PGR4 下载内容 (Xbox 安装包) 的文件夹，在游戏启动时安装。",
        L"选择 DLC 文件夹",
        L"此文件夹中没有 PGR4 的 DLC 包。",
        L"正在准备着色器",
        L"体积效果",
        L"比赛中的体积雾与光线。开启：其着色器也会一并准备（首次启动较久）。",
        L"开启",
        L"关闭",
        L"多线程渲染",
        L"在处理器的两个线程上准备游戏的绘制指令：处理器限制游戏时可提高帧率。若性能下降或游戏崩溃，请关闭此选项。",
        L"开启",
        L"关闭",
        L"新版本",
        L"PGR4 推出了新版本。按 A 查看更新内容，确认后即下载并安装；你的设置、HD 包、DLC 和已准备好的着色器都会保留。",
        L"PGR4 推出了新版本。按 A 查看更新内容，然后打开其下载页面。",
        L"正在下载更新",
        L"正在安装更新",
        L"无法安装更新，未做任何更改：将打开其页面，让你自行下载。",
        L"更新前请先关闭游戏。",
        L"取消",
        L"UPDATE",
        L"更新",
        L"返回",
        L"键盘",
        L"以键盘代替控制器作为玩家 1 或玩家 2 游玩，并选择按键。",
        L"玩家 1",
        L"玩家 2",
        L"关闭",
        L"键盘作为玩家 1 或玩家 2：取代该控制器的位置，控制器使用其他位置。点击箭头切换。",
        L"默认按键",
        L"确认后，所有按键恢复为最初设置。",
        L"点击格子或按 Enter，再按新的按键（可同时按 Shift、Ctrl 或 Alt）。右键或 Delete：清除。每个按钮两个按键；红色：一个按键用于两个按钮。",
        L"请按新的按键… 按 Esc 或点击以取消。",
        L"游戏已使用此按键（F2、F5、控制台）：请选择其他按键。",
        L"此按键无法使用：请选择其他按键。",
        L"要将所有按键恢复为最初设置吗？已选的按键将会丢失。",
        L"按下",
        L"方向键",
        L"在线账号",
        L"在线游戏用的账号。它不会创建新的存档，而是关联到你现有的存档。单人、分屏和系统互联都不需要。",
        L"未登录",
        L"需要密码",
        L"已登录",
        L"创建账号",
        L"一个其他玩家看得到的昵称和一个密码，不需要电子邮件地址。账号不会创建新的存档，而是关联到你现有的存档。",
        L"登录",
        L"使用你已有账号的昵称和密码。你的存档保持不变。",
        L"更改密码",
        L"先输入当前密码，再输入两次新密码。",
        L"退出登录",
        L"这台电脑会忘记此账号。账号仍然存在，输入密码即可再次打开。",
        L"删除账号",
        L"输入密码并确认后，永久删除账号。",
        L"要永久删除此账号吗？此操作无法撤销。",
        L"昵称",
        L"最多 15 个英文字母和数字，不含空格，并以字母开头。",
        L"密码",
        L"新密码",
        L"当前密码",
        L"再次输入",
        L"至少 6 个字符。请记下来：忘记的密码无法找回，也无法重新发送。",
        L"再输入一次相同的密码以确认。",
        L"此账号的密码。",
        L"显示",
        L"隐藏",
        L"删除",
        L"请稍候…",
        L"账号已创建，并已登录。",
        L"已登录。",
        L"已退出登录。",
        L"密码已更改。",
        L"账号已删除。",
        L"此昵称已被使用，请选择其他昵称。",
        L"昵称或密码错误。",
        L"密码错误。",
        L"太短：至少 6 个字符。",
        L"两次密码不同，请重新输入第二次。",
        L"只能使用英文字母、数字和常用符号，不含空格。",
        L"账号服务器没有响应：请检查互联网连接，然后再试一次。",
        L"尝试次数过多：请等几分钟后再试。",
        L"此账号已被封禁。",
        L"此账号已不存在。",
        L"未能成功，请稍后再试。",
        L"无法在这台电脑上保存账号。",
        L"更改账号前请先关闭游戏。",
        L"图形选项",
        L"游戏的显示与图形，与游戏菜单中的设置相同，以及多线程渲染。",
        L"窗口模式",
        L"无边框：以桌面的分辨率显示整个屏幕。全屏：屏幕切换到下一行所选的分辨率。",
        L"窗口",
        L"无边框",
        L"全屏",
        L"显示尺寸",
        L"全屏时屏幕切换到的分辨率。在无边框下，选择与桌面不同的分辨率会切换到全屏。",
        L"图像尺寸",
        L"绘制游戏的分辨率，与屏幕的分辨率无关。越高，图像越细腻，显卡的负担也越重。",
        L"屏幕比例",
        L"图像的形状。自动：与屏幕相同。",
        L"自动",
        L"每秒图像上限",
        L"每秒帧数的上限。关闭 VSYNC 时，屏幕的刷新率不再限制游戏。",
        L"每一帧都等待屏幕刷新：图像不会被切成两半。",
        L"高清材质",
        L"安装高清材质包后，用其代替游戏的材质。",
        L"增强效果",
        L"车辆、水面与湿滑路面的新着色器，水面与湿滑路面会映出周围景物。",
        L"增强细节",
        L"景物的细节以及可见的距离。ORIGINAL：游戏原本的细节。越高，电脑的负担越重。",
        L"增强人群",
        L"镜头附近的观众全部以 3D 显示，不再有一部分是平面图片。",
        L"车灯光晕",
        L"车辆前灯周围光晕的强度。完整：与原版游戏相同。",
        L"完整",
        L"中等",
        L"轻量",
        L"环境光阴影",
        L"GTAO：在表面相接或凹陷之处加上柔和的阴影。",
        L"各向异性过滤",
        L"斜看材质时的清晰度，例如远处的路面。游戏：与原版游戏相同。",
        L"游戏",
        L"动态模糊",
        L"比赛与回放中游戏的动态模糊。",
        L"开启",
        L"关闭",
        L"开启",
        L"关闭",
        L"更改选项前请先关闭游戏。",
        L"未安装材质包",
        L"未安装高清材质包：pgr4.exe 旁没有 textures_hd.pak，或文件不完整。游戏会使用原本的材质。",
        L"ANTI-ALIASING",
        L"质量",
        L"原生（100%）",
        L"质量",
        L"平衡",
        L"性能",
        L"超级性能",
        L"图像生成",
        L"使锯齿状边缘变平滑的方式。MSAA：原版游戏的方式。DLSS（RTX 显卡）、FSR 与 XeSS（所有显卡）以较低的分辨率绘制游戏，再重建图像。",
        L"MSAA 的采样数。越多，边缘越平滑，显卡的负担也越重。",
        L"用于重建图像的分辨率。原生：完整的分辨率。越低，显卡的负担越轻，图像也越不细腻。",
        L"在游戏绘制的图像之间生成图像，使动作更流畅。",
        L"图像生成需要在 ANTI-ALIASING 一行选择 DLSS、FSR 或 XeSS。",
        L"使用 DLSS 时，图像生成需要 RTX 40 或更新的显卡，并在 Windows 中开启“硬件加速 GPU 计划”。",
        L"此选择无法使用图像生成。",
        L"游戏文件夹 / ISO",
        L"你的 PGR4 副本所在的文件夹（包含 default.xex），或其 ISO。游戏会直接读取，不会复制任何内容，因此请勿移动。",
        L"选择游戏文件夹或其 ISO",
        L"选择此文件夹",
        L"不是 Xbox 360 游戏的 ISO",
        L"ISO 不完整：缺少文件结尾",
        L"ISO 损坏或无法读取",
        L"我的电台",
        L"用你自己的音乐创建的电台，加入游戏的电台之中。",
        L"{} 个电台",
        L"新建电台",
        L"添加歌曲",
        L"请创建第一个电台，然后添加你的音乐。",
        L"你的电台会加入游戏的电台：MP3、WMA、M4A、FLAC、OGG、OPUS、WAV 或 AIFF。",
        L"歌名、艺术家、专辑、唱片公司和年份取自文件的信息；没有信息时，以文件名作为歌名。",
        L"歌曲",
        L"重命名",
        L"删除",
        L"添加",
        L"移除",
        L"要删除“{s}”及其 {} 首歌曲吗？你的原始文件不会改动。",
        L"要删除“{s}”吗？",
        L"电台名称",
        L"游戏中显示的电台名称：最多 34 个字符。",
        L"选择歌曲或其文件夹",
        L"正在读取歌曲：{} / {m}",
        L"已添加 {} 首歌曲。",
        L"电台已满：另有 {} 首未添加。",
        L"你的电台已达到 190 首歌曲：另有 {} 首未添加。",
        L"{} 个受保护的文件无法读取。",
        L"{} 个文件不是游戏可播放的音乐。",
        L"{} 首已在此电台中。",
        L"此文件夹中没有音乐。",
        L"已从你的电台移除 {} 首找不到的歌曲。",
        L"此电台有 {} 首歌曲在未连接的磁盘上：磁盘恢复后便会回来。",
        L"最多 24 个电台：请先删除一个，再创建新的。",
        L"你的电台列表（radios.json）已损坏，无法读取。它以 radios_damaged.json 的名称保留在原处。",
        L"无法将你的电台列表保存到 pgr4.exe 旁：没有任何更改。",
        L"游戏正在运行：你在此所做的更改将在下次启动时生效。",
        L"正在检查你的歌曲…",
        L"暂无歌曲：添加歌曲后，游戏才会显示此电台。",
        L"测试这台电脑",
        L"正在测试你的电脑",
        L"正在后台以你的屏幕分辨率（%s）测量游戏中的一场比赛，没有画面也没有声音。测试期间请勿使用电脑。",
        L"正在载入比赛",
        L"你当前的设置",
        L"所有设置",
        L"当前",
        L"建议",
        L"结果",
        L"屏幕 %s，%s Hz",
        L"张/秒\n当前的设置",
        L"张/秒\n建议的设置",
        L"在游戏中负载较重的地方，以你的屏幕分辨率测量。其他设置不会改变。",
        L"即使降低设置，这台电脑在你的屏幕分辨率下仍达不到每秒 60 张：以下是找到的最佳设置。",
        L"你当前的设置已经是测试为这台电脑建议的设置。",
        L"测试未能完成：没有任何更改。",
        L"应用",
        L"已应用建议的设置。",
        L"方向盘",
        L"在米其林赛道上设置方向盘：转向、踏板和按键。设置会为此型号的方向盘保留。",
        L"待设置",
        L"要启动米其林赛道来设置方向盘吗？",
        L"您的方向盘尚未设置。要在游戏前先设置吗？",
        L"设置",
        L"设置方向盘前请先关闭游戏。",
    },
};

// The LANGUAGE spinner: each language's own name, its XLanguage (user_language) and, for Czech and
// Hungarian (no XLanguage of their own: English on a console of that country), its user_country;
// the launcher's texts in it (kTexts).
struct Language {
  const wchar_t* name;
  int value;
  int country;
};
const Language kLanguages[] = {
    {L"ENGLISH", 1, 0},
    {L"FRANÇAIS", 4, 0},
    {L"DEUTSCH", 3, 0},
    {L"ESPAÑOL", 5, 0},
    {L"ITALIANO", 6, 0},
    {L"ČEŠTINA", 1, 23},
    {L"MAGYAR", 1, 42},
    {L"POLSKI", 11, 0},
    {L"РУССКИЙ", 12, 0},
    {L"日本語", 2, 0},
    {L"한국어", 7, 0},
    {L"繁體中文", 8, 0},
    {L"简体中文", 10, 0},
};

const wchar_t* const* g_texts = kTexts[0];
// The controller in use is a PlayStation one (PollPad), or pgr4.toml's force_playstation_layout
// (the game's too, for testing without one): its symbols in place of A, B, X and Y.
bool g_playstation = false;
bool g_force_playstation = false;

// A text; with a PlayStation controller, the button letters of those that name some (a capital A,
// B, X or Y on its own, not first) as its symbols.
const wchar_t* T(Str s) {
  if (!g_playstation || (s != kPlayHelp && s != kNotSet && s != kNewVersionHelp &&
                         s != kNewVersionPageHelp))
    return g_texts[s];
  static std::wstring texts[kStrCount];
  static const wchar_t* sources[kStrCount] = {};
  std::wstring& out = texts[s];
  if (sources[s] != g_texts[s]) {
    sources[s] = g_texts[s];
    out = g_texts[s];
    auto letter = [](wchar_t c) { return iswalpha(c) != 0; };
    for (size_t i = 0; i < out.size(); ++i) {
      const wchar_t c = out[i];
      // Not first: Hungarian's article A starts some (no text starts with a button).
      if ((c != L'A' && c != L'B' && c != L'X' && c != L'Y') || i == 0 || letter(out[i - 1]) ||
          (i + 1 < out.size() && letter(out[i + 1])))
        continue;
      out[i] = c == L'A' ? L'✕' : c == L'B' ? L'○' : c == L'X' ? L'□' : L'△';
    }
  }
  return out.c_str();
}

// The player's name when none was chosen yet.
constexpr wchar_t kDefaultName[] = L"PGR4 PLAYER";
constexpr size_t kMaxName = 15;

// The game's versions (XEX execution info): the disc's, and with Title Update 2 (its patch's
// delta descriptor goes from the first to the second), the one the code was recompiled with.
constexpr uint32_t kBaseVersion = 0x00000001;
constexpr uint32_t kTu2Version = 0x00000201;
constexpr uint32_t kTitleId = 0x4D5307F9;
constexpr uint32_t kInstallerContent = 0x000B0000;  // title updates' STFS content type

// ---------------------------------------------------------------------------------------------
// Settings in pgr4.toml (flat key = value lines; other lines and comments kept).

fs::path g_dir;  // the launcher's (and pgr4.exe's) folder

std::wstring Widen(const std::string& s) {
  if (s.empty()) return {};
  const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), nullptr, 0);
  std::wstring w(n, L'\0');
  MultiByteToWideChar(CP_UTF8, 0, s.data(), int(s.size()), w.data(), n);
  return w;
}

std::string Narrow(const std::wstring& w) {
  if (w.empty()) return {};
  const int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), int(w.size()), nullptr, 0, nullptr,
                                    nullptr);
  std::string s(n, '\0');
  WideCharToMultiByte(CP_UTF8, 0, w.data(), int(w.size()), s.data(), n, nullptr, nullptr);
  return s;
}

// Local change (03/12/2026, issue 40, Tazz: « le toml est tjs à côté de l'exe »): pgr4.toml beside
// the executables only. The project's copy (PGR4_SOURCE_TOML, a path of the development machine
// built into every executable) was also tested, without an error code: on a player's PC whose D:
// answered with an error (a drive not ready...) std::filesystem::exists threw and the launcher
// stopped right after writing pgr4.toml (0xc0000409).
std::vector<fs::path> TomlPaths() { return {g_dir / "pgr4.toml"}; }

// Local change (10/12/2026): whether pgr4.toml has `key` (a keybind_ line written empty stays empty,
// not the default), and its value.
bool FindSetting(const std::string& key, std::string& value) {
  value.clear();
  std::ifstream in(g_dir / "pgr4.toml");
  for (std::string line; std::getline(in, line);) {
    const size_t start = line.find_first_not_of(" \t");
    if (start == std::string::npos || line.compare(start, key.size(), key) != 0) continue;
    size_t eq = line.find_first_not_of(" \t", start + key.size());
    if (eq == std::string::npos || line[eq] != '=') continue;
    value = line.substr(line.find_first_not_of(" \t", eq + 1) == std::string::npos
                            ? line.size()
                            : line.find_first_not_of(" \t", eq + 1));
    if (!value.empty() && (value[0] == '"' || value[0] == '\'')) {
      const size_t end = value.find(value[0], 1);
      value = value.substr(1, end == std::string::npos ? std::string::npos : end - 1);
    } else {
      value = value.substr(0, value.find_first_of(" \t#"));
    }
    return true;
  }
  return false;
}

std::string ReadSetting(const std::string& key) {
  std::string value;
  FindSetting(key, value);
  return value;
}

// `value` as written (quoted by the caller when a string).
void WriteSetting(const std::string& key, const std::string& value) {
  for (const fs::path& path : TomlPaths()) {
    std::vector<std::string> lines;
    {
      std::ifstream in(path);
      for (std::string line; std::getline(in, line);) lines.push_back(line);
    }
    bool found = false;
    for (std::string& line : lines) {
      const size_t start = line.find_first_not_of(" \t");
      if (start == std::string::npos || line.compare(start, key.size(), key) != 0) continue;
      const size_t eq = line.find_first_not_of(" \t", start + key.size());
      if (eq == std::string::npos || line[eq] != '=') continue;
      line = key + " = " + value;
      found = true;
    }
    if (!found) lines.push_back(key + " = " + value);
    std::ofstream out(path, std::ios::trunc);
    for (const std::string& line : lines) out << line << '\n';
  }
}

// pgr4.toml beside the executables written from the built-in defaults (pgr4.default.toml) when
// it is missing, before anything reads it: without it the game has neither its folders nor the
// settings it needs past "Press Start".
constexpr char kDefaultToml[] = {
#embed PGR4_DEFAULT_TOML
    , 0};

void WriteDefaultToml() {
  std::error_code ec;
  if (fs::exists(g_dir / "pgr4.toml", ec)) return;
  std::ofstream out(g_dir / "pgr4.toml", std::ios::binary | std::ios::trunc);
  out << kDefaultToml;
}

// A TOML literal string: no escapes, so Windows paths stay as they are. Local change (28/12/2026):
// an apostrophe in it (a file's name) would end it there, and nothing would read pgr4.toml any more:
// a path with one goes between double quotes, with slashes, which need no escape either.
std::string Literal(const std::wstring& w) {
  std::string text = Narrow(w);
  if (text.find('\'') == std::string::npos) return "'" + text + "'";
  std::replace(text.begin(), text.end(), '\\', '/');
  return "\"" + text + "\"";
}

// ---------------------------------------------------------------------------------------------
// What the game needs.

struct Adapter {
  std::wstring name;
  std::wstring ip;
};

struct State {
  std::wstring game_dir, update_dir, content_dir, dlc_dir;
  int dlc_count = 0;  // PGR4's DLC packages in dlc_dir
  int language = 0;  // index in kLanguages
  int network = 0;   // 0 automatic, else 1 + index in adapters
  // Local change (22/11/2026): the volumetric effects (pgr4_native_volumetric_effects), off by default.
  bool volumetric = false;
  // Local change (24/11/2026): the multithreaded rendering (pgr4_native_draw_encode_thread), on
  // unless the toml says false (the game's default).
  bool multithread = true;
  // Local change (10/12/2026, Tazz: the keyboard « doit proposer off / joueur 1 / joueur 2 et
  // remplacer la manette »): 0 off (mnk_mode false, the SDK's default), else the player it is
  // (mnk_player), in place of a controller.
  int keyboard = 0;
  std::vector<Adapter> adapters;
  std::wstring profile;

  bool game_found = false;  // default.xex there
  uint32_t game_version = 0;  // PGR4's, 0 for another game
  bool game_ok = false;       // PGR4, the disc's version or with TU2
  Str game_fault = kStrCount;  // local change (28/12/2026): what is wrong with its disc image
  bool update_ok = false;
  std::wstring update_text;
  bool vc_ok = false;
  std::wstring gpu_name;
  uint32_t gpu_vendor = 0;  // local change (28/12/2026), with its LUID: FindCard
  LUID gpu_luid = {};
  bool rtx = false;
  bool gpu_ok = false;
  bool gpu_unsupported = false;  // a Direct3D 12 card without what the game needs

  std::wstring message;  // the last action's error, shown as help
} g;

bool IsTu2Package(const fs::path& file) {
  std::ifstream in(file, std::ios::binary);
  uint8_t header[0x364] = {};
  if (!in.read(reinterpret_cast<char*>(header), sizeof(header))) return false;
  const bool stfs = !memcmp(header, "LIVE", 4) || !memcmp(header, "PIRS", 4) ||
                    !memcmp(header, "CON ", 4);
  auto be32 = [&](size_t o) {
    return uint32_t(header[o]) << 24 | uint32_t(header[o + 1]) << 16 |
           uint32_t(header[o + 2]) << 8 | header[o + 3];
  };
  return stfs && be32(0x344) == kInstallerContent && be32(0x360) == kTitleId;
}

// PGR4's DLC packages (STFS, marketplace content) in `dir`.
constexpr uint32_t kMarketplaceContent = 0x00000002;
int DlcPackagesIn(const fs::path& dir) {
  std::error_code ec;
  if (dir.empty() || !fs::is_directory(dir, ec)) return 0;
  int count = 0;
  for (const auto& entry : fs::directory_iterator(dir, ec)) {
    if (!entry.is_regular_file(ec)) continue;
    std::ifstream in(entry.path(), std::ios::binary);
    uint8_t header[0x364] = {};
    if (!in.read(reinterpret_cast<char*>(header), sizeof(header))) continue;
    const bool stfs = !memcmp(header, "LIVE", 4) || !memcmp(header, "PIRS", 4) ||
                      !memcmp(header, "CON ", 4);
    auto be32 = [&](size_t o) {
      return uint32_t(header[o]) << 24 | uint32_t(header[o + 1]) << 16 |
             uint32_t(header[o + 2]) << 8 | header[o + 3];
    };
    if (stfs && be32(0x344) == kMarketplaceContent && be32(0x360) == kTitleId) ++count;
  }
  return count;
}

bool FolderHasTu2Package(const fs::path& dir) {
  std::error_code ec;
  if (!fs::is_directory(dir, ec)) return false;
  for (const auto& entry : fs::directory_iterator(dir, ec)) {
    if (entry.is_regular_file(ec) && entry.file_size(ec) > 0x364 && IsTu2Package(entry.path())) {
      return true;
    }
  }
  return false;
}

uint32_t Be32(const std::vector<uint8_t>& d, size_t o) {
  return o + 4 <= d.size() ? uint32_t(d[o]) << 24 | uint32_t(d[o + 1]) << 16 |
                                 uint32_t(d[o + 2]) << 8 | d[o + 3]
                           : 0;
}

// An XEX2 file's optional header `key`'s value (offset or inline data), 0 if absent.
uint32_t XexHeader(const std::vector<uint8_t>& d, uint32_t key) {
  if (d.size() < 0x18 || memcmp(d.data(), "XEX2", 4) != 0) return 0;
  const uint32_t count = Be32(d, 0x14);
  for (uint32_t i = 0; i < count && 0x20 + i * 8 <= d.size(); ++i)
    if (Be32(d, 0x18 + i * 8) == key) return Be32(d, 0x1C + i * 8);
  return 0;
}

std::vector<uint8_t> ReadHead(const fs::path& file) {
  std::vector<uint8_t> d(0x10000);
  std::ifstream in(file, std::ios::binary);
  in.read(reinterpret_cast<char*>(d.data()), std::streamsize(d.size()));
  d.resize(size_t(in.gcount()));
  return d;
}

// default.xex's version if it is PGR4's (execution info: media id, version, base version, title
// id), else 0; from its first bytes.
uint32_t GameVersion(const std::vector<uint8_t>& d) {
  const uint32_t info = XexHeader(d, 0x00040006);
  if (!info || Be32(d, info + 12) != kTitleId) return 0;
  return Be32(d, info + 4);
}

// Whether a default.xexp is Title Update 2's: its delta descriptor (size, target version, source
// version) from the disc's version to TU2's.
bool IsTu2Patch(const fs::path& xexp) {
  const std::vector<uint8_t> d = ReadHead(xexp);
  const uint32_t delta = XexHeader(d, 0x000005FF);
  return delta && Be32(d, delta + 4) == kTu2Version && Be32(d, delta + 8) == kBaseVersion;
}

// The title update from a folder: 1 extracted TU2, -1 another default.xexp, 2 a TU2 package,
// 0 none.
int UpdateIn(const fs::path& dir) {
  std::error_code ec;
  if (dir.empty() || !fs::is_directory(dir, ec)) return 0;
  const fs::path xexp = dir / "default.xexp";
  if (fs::is_regular_file(xexp, ec)) return IsTu2Patch(xexp) ? 1 : -1;
  return FolderHasTu2Package(dir) ? 2 : 0;
}

void FindAdapters() {
  g.adapters.clear();
  ULONG size = 16 * 1024;
  std::vector<uint8_t> buffer;
  ULONG ret;
  do {
    buffer.resize(size);
    ret = GetAdaptersAddresses(AF_INET, GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST |
                                            GAA_FLAG_SKIP_DNS_SERVER,
                               nullptr, reinterpret_cast<IP_ADAPTER_ADDRESSES*>(buffer.data()),
                               &size);
  } while (ret == ERROR_BUFFER_OVERFLOW);
  if (ret != NO_ERROR) return;
  for (auto* a = reinterpret_cast<IP_ADAPTER_ADDRESSES*>(buffer.data()); a; a = a->Next) {
    if (a->OperStatus != IfOperStatusUp || a->IfType == IF_TYPE_SOFTWARE_LOOPBACK) continue;
    for (auto* u = a->FirstUnicastAddress; u; u = u->Next) {
      const auto* sin = reinterpret_cast<const sockaddr_in*>(u->Address.lpSockaddr);
      if (sin->sin_family != AF_INET || (ntohl(sin->sin_addr.s_addr) >> 16) == 0xA9FE) continue;
      wchar_t ip[INET_ADDRSTRLEN] = {};
      InetNtopW(AF_INET, &sin->sin_addr, ip, INET_ADDRSTRLEN);
      g.adapters.push_back({a->FriendlyName, ip});
    }
  }
}

// The card the game will use (pgr4-native's d3d12_device.cpp: the first by high performance
// preference) and whether it can run it: a Direct3D 12 device at feature level 11_0, and resource
// binding tier 2 (the shader translator's bindless descriptors).
std::wstring g_driver;  // FindGpu: the GPU and its driver's version

void FindGpu() {
  ComPtr<IDXGIFactory6> factory;
  if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory)))) return;
  ComPtr<IDXGIAdapter1> adapter;
  if (FAILED(factory->EnumAdapterByGpuPreference(0, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE,
                                                 IID_PPV_ARGS(&adapter)))) {
    return;
  }
  DXGI_ADAPTER_DESC1 desc;
  adapter->GetDesc1(&desc);
  g.gpu_name = desc.Description;
  g.gpu_vendor = desc.VendorId;
  g.gpu_luid = desc.AdapterLuid;
  // The driver's version (the precompiled pipelines are the driver's own: a new one compiles
  // them again).
  LARGE_INTEGER umd = {};
  if (SUCCEEDED(adapter->CheckInterfaceSupport(__uuidof(IDXGIDevice), &umd)))
    g_driver = g.gpu_name + L" " + std::to_wstring(HIWORD(umd.HighPart)) + L"." +
               std::to_wstring(LOWORD(umd.HighPart)) + L"." + std::to_wstring(HIWORD(umd.LowPart)) +
               L"." + std::to_wstring(LOWORD(umd.LowPart));
  g.rtx = desc.VendorId == 0x10DE && g.gpu_name.find(L"RTX") != std::wstring::npos;
  ComPtr<ID3D12Device> device;
  if (FAILED(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device)))) {
    g.gpu_name.clear();
    return;
  }
  D3D12_FEATURE_DATA_D3D12_OPTIONS options = {};
  device->CheckFeatureSupport(D3D12_FEATURE_D3D12_OPTIONS, &options, sizeof(options));
  g.gpu_unsupported = options.ResourceBindingTier < D3D12_RESOURCE_BINDING_TIER_2;
  g.gpu_ok = !g.gpu_unsupported;
}

bool HasDll(const wchar_t* name) {
  if (HMODULE m = LoadLibraryExW(name, nullptr, LOAD_LIBRARY_AS_DATAFILE)) {
    FreeLibrary(m);
    return true;
  }
  return false;
}

void CheckUpdate();
void CheckDlc();
void Log(const std::string& line, bool error);

// Local change (28/12/2026, Tazz: « il peut choisir le répertoire de son jeu ou un iso du jeu », then
// « lire l'ISO directement »): game_data_root may be the game's Xbox 360 disc image, read where it
// is. Checked before it is taken: a disc image, whole, PGR4's, by the code the game mounts it with
// (rex/filesystem/disc_image.h). Off: pgr4_launcher_iso = false, a folder only.
bool g_iso_offered = true;

struct GameIso {
  std::wstring path;
  uint64_t size = 0;
  fs::file_time_type time = {};
  bool there = false;
  rex::filesystem::DiscImageResult result = rex::filesystem::DiscImageResult::kReadError;
  uint32_t version = 0;  // its default.xex's, 0 if it has none or another game's
};
GameIso g_iso;  // the last one read: Check comes back to it at each change of a row

bool IsIso(const std::wstring& path) {
  std::error_code ec;
  if (!g_iso_offered || path.empty() || fs::is_directory(path, ec)) return false;
  return fs::is_regular_file(path, ec) ||
         _wcsicmp(fs::path(path).extension().c_str(), L".iso") == 0;  // moved, its drive out
}

const GameIso& ReadIso(const std::wstring& path) {
  using rex::filesystem::DiscImageResult;
  GameIso iso;
  std::error_code ec;
  iso.path = path;
  iso.there = fs::is_regular_file(path, ec);
  if (iso.there) {
    iso.size = fs::file_size(path, ec);
    iso.time = fs::last_write_time(path, ec);
    if (g_iso.there && g_iso.path == path && g_iso.size == iso.size && g_iso.time == iso.time &&
        g_iso.result != DiscImageResult::kReadError)
      return g_iso;
    std::ifstream in(fs::path(path), std::ios::binary);
    auto read = [&](uint64_t offset, void* out, size_t size) {
      in.clear();
      return in.seekg(std::streamoff(offset)) &&
             in.read(static_cast<char*>(out), std::streamsize(size));
    };
    rex::filesystem::DiscImageTree tree;
    iso.result = rex::filesystem::ReadDiscImage(iso.size, read, tree);
    if (iso.result == DiscImageResult::kOk) {
      for (const auto& node : tree.root.children) {
        if (node.folder() || _stricmp(node.name.c_str(), "default.xex") != 0) continue;
        std::vector<uint8_t> head(std::min<size_t>(node.size, 0x10000));
        if (read(node.offset, head.data(), head.size())) iso.version = GameVersion(head);
        else iso.result = DiscImageResult::kReadError;
      }
    }
    char line[200];
    std::snprintf(line, sizeof(line),
                  "game: a disc image of %llu bytes, %s: partition at %llx, %u files, %llu bytes, "
                  "the last one ends at %llu, version %08x",
                  static_cast<unsigned long long>(iso.size), DiscImageResultText(iso.result),
                  static_cast<unsigned long long>(tree.game_offset), tree.files,
                  static_cast<unsigned long long>(tree.bytes),
                  static_cast<unsigned long long>(tree.data_end), iso.version);
    Log(line, iso.result != DiscImageResult::kOk || !iso.version);
  }
  return g_iso = iso;
}

// Why the game cannot be played from it, kStrCount when it can.
Str IsoFault(const GameIso& iso) {
  using rex::filesystem::DiscImageResult;
  if (!iso.there) return kMissing;
  switch (iso.result) {
    case DiscImageResult::kOk:
      return iso.version == kBaseVersion || iso.version == kTu2Version ? kStrCount : kGameWrong;
    case DiscImageResult::kNotDiscImage: return kIsoNot;
    case DiscImageResult::kTruncated: return kIsoCut;
    default: return kIsoBad;
  }
}

void Check() {
  std::error_code ec;
  const fs::path xex = fs::path(g.game_dir) / "default.xex";
  if (IsIso(g.game_dir)) {
    const GameIso& iso = ReadIso(g.game_dir);
    g.game_found = iso.there;
    g.game_version = iso.version;
    g.game_fault = IsoFault(iso);
  } else {
    g.game_found = !g.game_dir.empty() && fs::is_regular_file(xex, ec);
    g.game_version = g.game_found ? GameVersion(ReadHead(xex)) : 0;
    g.game_fault = kStrCount;
  }
  g.game_ok = g.game_fault == kStrCount &&
              (g.game_version == kBaseVersion || g.game_version == kTu2Version);

  if (!g.game_ok) {
    g.update_ok = false;
    g.update_text = T(kWaitGame);
  } else if (g.game_version == kTu2Version) {
    // Already updated: nothing to apply.
    g.update_ok = true;
    g.update_text = T(kTuBuiltIn);
  } else {
    CheckUpdate();
  }
  g.vc_ok = HasDll(L"msvcp140.dll") && HasDll(L"vcruntime140_1.dll") &&
            HasDll(L"msvcp140_atomic_wait.dll");
  CheckDlc();
}

struct EmbeddedFile {
  const char* name;
  const unsigned char* data;
  size_t size;
};

// Title Update 2 built into the launcher (PGR4_LAUNCHER_EMBED_TITLE_UPDATE): its extracted
// files, written beside the launcher when the game has none.
#ifdef PGR4_TU_DEFAULT_XEXP
const unsigned char kTuDefaultXexp[] = {
#embed PGR4_TU_DEFAULT_XEXP
};
const unsigned char kTuGwXexp[] = {
#embed PGR4_TU_GW_XEXP
};
const unsigned char kTuBin[] = {
#embed PGR4_TU_BIN
};
const EmbeddedFile kEmbeddedUpdate[] = {
    {"default.xexp", kTuDefaultXexp, sizeof(kTuDefaultXexp)},
    {"gw.xexp", kTuGwXexp, sizeof(kTuGwXexp)},
    {"Pgr4TitleUpdate.bin", kTuBin, sizeof(kTuBin)},
};

bool WriteEmbeddedUpdate(const fs::path& dir) {
  std::error_code ec;
  fs::create_directories(dir, ec);
  for (const EmbeddedFile& file : kEmbeddedUpdate) {
    std::ofstream out(dir / file.name, std::ios::binary | std::ios::trunc);
    out.write(reinterpret_cast<const char*>(file.data), std::streamsize(file.size));
    if (!out) return false;
  }
  return UpdateIn(dir) == 1;
}

// The built-in title update installed: title-update\ beside the launcher, else (a folder it
// cannot write to, like Program Files) the user's local app data. Returns its folder, or empty.
std::wstring InstallEmbeddedUpdate() {
  wchar_t* local = nullptr;
  std::vector<fs::path> dirs = {g_dir / "title-update"};
  if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &local))) {
    dirs.push_back(fs::path(local) / "PGR4" / "title-update");
    CoTaskMemFree(local);
  }
  for (const fs::path& dir : dirs)
    if (WriteEmbeddedUpdate(dir)) return dir.wstring();
  return {};
}
constexpr bool kHasBuiltInUpdate = true;
#else
std::wstring InstallEmbeddedUpdate() { return {}; }
constexpr bool kHasBuiltInUpdate = false;
#endif

// DLC packages built into the launcher (PGR4_LAUNCHER_EMBED_DLC, launcher_dlc.inc: kEmbeddedDlc),
// written into dlc\ beside it (else the user's local app data) when missing there, and given to the
// game as its dlc_root, which installs them at its start.
#ifdef PGR4_DLC_INC
#include PGR4_DLC_INC

bool WriteEmbeddedDlc(const fs::path& dir) {
  std::error_code ec;
  fs::create_directories(dir, ec);
  for (const EmbeddedFile& file : kEmbeddedDlc) {
    const fs::path path = dir / file.name;
    if (fs::is_regular_file(path, ec) && fs::file_size(path, ec) == file.size) continue;
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out.write(reinterpret_cast<const char*>(file.data), std::streamsize(file.size));
    if (!out) return false;
  }
  return true;
}

// Returns the folder the built-in DLC are in, or empty.
std::wstring InstallEmbeddedDlc() {
  wchar_t* local = nullptr;
  std::vector<fs::path> dirs = {g_dir / "dlc"};
  if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_LocalAppData, 0, nullptr, &local))) {
    dirs.push_back(fs::path(local) / "PGR4" / "dlc");
    CoTaskMemFree(local);
  }
  for (const fs::path& dir : dirs)
    if (WriteEmbeddedDlc(dir)) return dir.wstring();
  return {};
}
constexpr bool kHasBuiltInDlc = true;
constexpr int kBuiltInDlcCount = int(std::size(kEmbeddedDlc));
#else
std::wstring InstallEmbeddedDlc() { return {}; }
constexpr bool kHasBuiltInDlc = false;
constexpr int kBuiltInDlcCount = 0;
#endif

// The built-in DLC, once the game is there: written and set as dlc_root unless the chosen folder
// already has as many.
void CheckDlc() {
  if (!kHasBuiltInDlc || !g.game_ok || g.dlc_count >= kBuiltInDlcCount) return;
  const std::wstring dir = InstallEmbeddedDlc();
  if (dir.empty()) return;
  g.dlc_dir = dir;
  g.dlc_count = DlcPackagesIn(dir);
  WriteSetting("dlc_root", Literal(dir));
}

void CheckUpdate() {
  int update = 0;
  if (!g.update_dir.empty()) update = UpdateIn(g.update_dir);
  if (!update && !g.content_dir.empty()) update = FolderHasTu2Package(g.content_dir) ? 2 : 0;
  if (!update && g.game_ok) {
    update = UpdateIn(g.game_dir);
    if (!update) update = FolderHasTu2Package(fs::path(g.game_dir) / "Content") ? 2 : 0;
  }
  if (update <= 0 && g.game_ok) {
    // The disc's version without TU2: the launcher's own, when it has it.
    const std::wstring dir = InstallEmbeddedUpdate();
    if (!dir.empty()) {
      g.update_dir = dir;
      g.content_dir.clear();
      WriteSetting("update_data_root", Literal(dir));
      WriteSetting("content_root", "''");
      update = 1;
    }
  }
  g.update_ok = update > 0;
  g.update_text = update == 1   ? T(kTuExtracted)
                  : update == 2 ? T(kTuPackage)
                  : update < 0  ? T(kTuWrong)
                                : T(kMissing);
}

// The LANGUAGE row's entry for pgr4.toml's user_language and user_country, else for Windows'
// display language.
int InitialLanguage() {
  const std::string language = ReadSetting("user_language");
  const int country = std::atoi(ReadSetting("user_country").c_str());
  if (!language.empty()) {
    const int value = std::atoi(language.c_str());
    int found = -1;
    for (int i = 0; i < int(std::size(kLanguages)); ++i) {
      if (kLanguages[i].value != value) continue;
      if (kLanguages[i].country == country) return i;
      if (!kLanguages[i].country && found < 0) found = i;
    }
    if (found >= 0) return found;
  }
  const LANGID windows = GetUserDefaultUILanguage();
  const wchar_t* name = L"ENGLISH";
  switch (PRIMARYLANGID(windows)) {
    case LANG_FRENCH: name = L"FRANÇAIS"; break;
    case LANG_GERMAN: name = L"DEUTSCH"; break;
    case LANG_SPANISH: name = L"ESPAÑOL"; break;
    case LANG_ITALIAN: name = L"ITALIANO"; break;
    case LANG_CZECH: name = L"ČEŠTINA"; break;
    case LANG_HUNGARIAN: name = L"MAGYAR"; break;
    case LANG_POLISH: name = L"POLSKI"; break;
    case LANG_RUSSIAN: name = L"РУССКИЙ"; break;
    case LANG_JAPANESE: name = L"日本語"; break;
    case LANG_KOREAN: name = L"한국어"; break;
    case LANG_CHINESE:
      name = SUBLANGID(windows) == SUBLANG_CHINESE_SIMPLIFIED ||
                     SUBLANGID(windows) == SUBLANG_CHINESE_SINGAPORE
                 ? L"简体中文"
                 : L"繁體中文";
      break;
  }
  for (int i = 0; i < int(std::size(kLanguages)); ++i)
    if (std::wstring(kLanguages[i].name) == name) return i;
  return 0;
}

// An Xbox 360 gamertag: 1 to 15 ASCII letters, digits or spaces, a letter first; empty if not.
std::wstring CheckName(std::wstring name) {
  while (!name.empty() && name.back() == L' ') name.pop_back();
  while (!name.empty() && name.front() == L' ') name.erase(name.begin());
  auto letter = [](wchar_t c) { return (c >= L'A' && c <= L'Z') || (c >= L'a' && c <= L'z'); };
  if (name.empty() || name.size() > kMaxName || !letter(name[0])) return {};
  for (wchar_t c : name)
    if (!letter(c) && !(c >= L'0' && c <= L'9') && c != L' ') return {};
  return name;
}

// Player 1's name and player 2's ("<name> 2", cut to 15 characters), as pgr4.exe makes them.
void SaveName(const std::wstring& name) {
  g.profile = name;
  std::wstring second = name.substr(0, kMaxName - 2);
  while (!second.empty() && second.back() == L' ') second.pop_back();
  second += L" 2";
  WriteSetting("pgr4_profile_name", "\"" + Narrow(name) + "\"");
  WriteSetting("pgr4_profile2_name", "\"" + Narrow(second) + "\"");
}

void Load() {
  g_iso_offered = ReadSetting("pgr4_launcher_iso") != "false";  // local change (28/12/2026)
  g.game_dir = Widen(ReadSetting("game_data_root"));
  g.update_dir = Widen(ReadSetting("update_data_root"));
  g.content_dir = Widen(ReadSetting("content_root"));
  g.dlc_dir = Widen(ReadSetting("dlc_root"));
  g_force_playstation = ReadSetting("force_playstation_layout") == "true";
  g_playstation = g_force_playstation;
  g.dlc_count = DlcPackagesIn(g.dlc_dir);
  g.profile = Widen(ReadSetting("pgr4_profile_name"));
  if (g.profile.empty()) SaveName(kDefaultName);
  g.language = InitialLanguage();
  g_texts = kTexts[g.language];
  // Windows' language (English when it is none of the game's), for the game too.
  if (ReadSetting("user_language").empty()) {
    WriteSetting("user_language", std::to_string(kLanguages[g.language].value));
    if (kLanguages[g.language].country)
      WriteSetting("user_country", std::to_string(kLanguages[g.language].country));
  }
  FindAdapters();
  const std::wstring lan_ip = Widen(ReadSetting("net_lan_ip"));
  g.network = 0;
  for (size_t i = 0; i < g.adapters.size(); ++i)
    if (g.adapters[i].ip == lan_ip) g.network = int(i) + 1;
  g.volumetric = ReadSetting("pgr4_native_volumetric_effects") == "true";
  g.multithread = ReadSetting("pgr4_native_draw_encode_thread") != "false";
  // Local change (10/12/2026): as the game reads them (mnk_player 1 without its line).
  g.keyboard = ReadSetting("mnk_mode") != "true" ? 0
               : ReadSetting("mnk_player") == "2" ? 2
                                                   : 1;

  // The release's layout found on its own: game\ and title-update\ beside the launcher (the
  // folders pgr4.exe looks for itself).
  std::error_code ec;
  // Local change (31/10/2026): any folder beside the launcher holding default.xex (pgr4\, game\,
  // "Project Gotham Racing 4\"…), also when the folder set in pgr4.toml has no game any more
  // (moved). game\ and pgr4\ first, then the others in name order.
  const bool iso = IsIso(g.game_dir) && fs::is_regular_file(g.game_dir, ec);  // 28/12/2026
  if (!iso && (g.game_dir.empty() || !fs::is_regular_file(fs::path(g.game_dir) / "default.xex", ec))) {
    std::vector<fs::path> folders = {g_dir / "game", g_dir / "pgr4"};
    std::vector<fs::path> others;
    for (const auto& entry : fs::directory_iterator(g_dir, ec))
      if (entry.is_directory(ec)) others.push_back(entry.path());
    std::sort(others.begin(), others.end());
    folders.insert(folders.end(), others.begin(), others.end());
    for (const fs::path& folder : folders) {
      if (!fs::is_regular_file(folder / "default.xex", ec)) continue;
      g.game_dir = folder.wstring();
      WriteSetting("game_data_root", Literal(g.game_dir));
      break;
    }
  }
  // The folders beside the launcher, the named ones first: the title update's and the DLC's are
  // found the same way as the game's (31/10/2026), also when the folder set has none any more.
  std::vector<fs::path> beside;
  for (const auto& entry : fs::directory_iterator(g_dir, ec))
    if (entry.is_directory(ec)) beside.push_back(entry.path());
  std::sort(beside.begin(), beside.end());
  if (g.content_dir.empty() && (g.update_dir.empty() || UpdateIn(g.update_dir) == 0)) {
    std::vector<fs::path> folders = {g_dir / "title-update", g_dir / "update"};
    folders.insert(folders.end(), beside.begin(), beside.end());
    for (const fs::path& folder : folders) {
      if (UpdateIn(folder) == 0) continue;
      g.update_dir = folder.wstring();
      WriteSetting("update_data_root", Literal(g.update_dir));
      break;
    }
  }
  if (g.dlc_count == 0) {
    std::vector<fs::path> folders = {g_dir / "dlc"};
    folders.insert(folders.end(), beside.begin(), beside.end());
    for (const fs::path& folder : folders) {
      if (DlcPackagesIn(folder.wstring()) == 0) continue;
      g.dlc_dir = folder.wstring();
      g.dlc_count = DlcPackagesIn(g.dlc_dir);
      WriteSetting("dlc_root", Literal(g.dlc_dir));
      break;
    }
  }
  FindGpu();
  Check();
}

// ---------------------------------------------------------------------------------------------
// Local change (05/12/2026, Tazz: « télécharger et installer »; GitHub has release builds only): a
// newer release, offered and installed. At each start (not with --autostart), on a thread of its
// own so the window never waits for it: GitHub's latest release (releases/latest: no drafts, no
// pre-releases), its tag v<version> compared with PGR4_VERSION as decimals (1.6 < 1.65 < 1.70 <
// 1.8, as the releases are numbered). Newer: a NEW VERSION row. A downloads its zip
// (PGR4_v<version>.zip: its size and SHA-256 checked against GitHub's) into launcher-update\ beside
// the launcher, unpacks it into launcher-update\new (each file's size and CRC checked), moves each
// file into place, the ones it replaces into launcher-update\old (any failure puts every one back),
// and starts the new launcher, which deletes launcher-update\. Never written: pgr4.toml, the HD
// pack (textures_hd.pak), the DLC (dlc\), the title update (title-update\), the game's folder, the
// screenshots, the logs; the caches are in Documents. A build folder (build.ninja beside it: the
// development build) opens the release's page instead, as does a failure. With
// pgr4_launcher_update_check = false (pgr4.toml): none of it. PGR4Launcher.log beside the
// launcher says what was done (outside a build folder, only when something failed: Log).

#ifndef PGR4_VERSION
#error "PGR4_VERSION: set in CMakeLists.txt"
#endif

constexpr wchar_t kLatestReleaseUrl[] =
    L"https://api.github.com/repos/tazzkiller/PGR4_2026/releases/latest";
constexpr char kReleasePage[] = "https://github.com/tazzkiller/PGR4_2026/releases/tag/";
constexpr char kReleaseDownloads[] = "https://github.com/tazzkiller/PGR4_2026/releases/download/";
constexpr wchar_t kUpdateDir[] = L"launcher-update";

enum class UpdateState { kNone, kAvailable, kDownloading, kInstalling, kInstalled, kFailed };
std::atomic<UpdateState> g_update_state{UpdateState::kNone};
// Downloading: bytes; installing: steps (each file unpacked, then moved).
std::atomic<uint64_t> g_update_done{0}, g_update_total{0};
std::atomic<bool> g_update_cancel{false};
std::atomic<int> g_update_threads{0};  // the check's and the install's, running
struct UpdateThread {
  UpdateThread() { ++g_update_threads; }
  ~UpdateThread() { --g_update_threads; }
};

struct Release {
  std::string tag, version;     // "v1.71", "1.71"
  std::string zip_name, zip_url, sha256;  // the zip, empty if the release has none
  std::string body;             // its changelog (GitHub's Markdown), shown before the update
  uint64_t size = 0;
};
std::mutex g_release_mutex;
Release g_release;  // g_release_mutex; set before g_update_state leaves kNone

bool g_update_check = true;   // pgr4_launcher_update_check
bool g_dev_build = false;     // build.ninja beside the launcher: the page, never an install
bool g_updated = false;       // --updated: started by an install
// Local change (05/12/2026, Tazz: « voir le changelog et valider pour mettre à jour », « cette
// page doit s'ouvrir automatiquement quand une nouvelle version est dispo »): the release's
// changelog shown on its own once a newer version is offered (g_changelog_auto), and by the NEW
// VERSION row's A after; its A starts the update, its B goes back.
bool g_changelog = false;
bool g_changelog_auto = true;  // not yet shown on its own
std::string g_version = PGR4_VERSION;             // --update_test_version=<version> for tests
std::wstring g_update_url = kLatestReleaseUrl;  // --update_test_url=<url> for tests
UpdateState g_update_seen = UpdateState::kNone;  // PollUpdate's last

Release CurrentRelease() {
  std::lock_guard lock(g_release_mutex);
  return g_release;
}

bool UpdateBusy() {
  const UpdateState s = g_update_state;
  return s == UpdateState::kDownloading || s == UpdateState::kInstalling ||
         s == UpdateState::kInstalled;
}

// PGR4Launcher.log beside the launcher: written anew at each start (added to after an install),
// each line with the seconds since the start. Local change (08/12/2026, Tazz: « seulement en cas
// d'erreur »): outside a build folder, the file is only written once an error is logged (`error`),
// with every line before it kept in memory until then; an older file goes at the start (as the
// truncation did), but not after an install, where it may hold the install's error. In a build
// folder (g_dev_build), every line, as before (work\test_maj_*.ps1 read them).
std::mutex g_log_mutex;
const ULONGLONG g_log_start = GetTickCount64();
std::vector<std::string> g_log_held;  // the lines before the first error (outside a build folder)
bool g_log_written = false;           // this start's lines are in the file

void Log(const std::string& line, bool error = false) {
  std::lock_guard lock(g_log_mutex);
  static bool first = true;
  const fs::path path = g_dir / "PGR4Launcher.log";
  char time[32];
  std::snprintf(time, sizeof(time), "[%8.3f] ", double(GetTickCount64() - g_log_start) / 1000.0);
  if (first) {
    first = false;
    if (g_dev_build) {
      g_log_written = true;
      if (!g_updated) std::ofstream trunc(path, std::ios::trunc);
    } else if (!g_updated) {
      std::error_code ec;
      fs::remove(path, ec);
    }
  }
  if (!g_log_written && !error) {
    g_log_held.push_back(time + line);
    return;
  }
  std::ofstream out(path, std::ios::app);
  if (!g_log_written) {
    g_log_written = true;
    for (const std::string& held : g_log_held) out << held << '\n';
    g_log_held.clear();
  }
  out << time << line << '\n';
}

template <typename... Args>
std::string Fmt(const char* format, Args... args) {
  char text[1024];
  std::snprintf(text, sizeof(text), format, args...);
  return text;
}

// A version, "1.70" or "v1.70": its whole part and its decimals; false if it is not one.
bool ParseVersion(std::string s, uint64_t& whole, std::string& decimals) {
  if (!s.empty() && (s[0] == 'v' || s[0] == 'V')) s.erase(0, 1);
  const size_t dot = s.find('.');
  const std::string w = s.substr(0, dot);
  decimals = dot == std::string::npos ? std::string() : s.substr(dot + 1);
  if (w.empty() || w.size() > 9 || decimals.size() > 9 ||
      (dot != std::string::npos && decimals.empty())) {
    return false;
  }
  for (char c : w + decimals)
    if (c < '0' || c > '9') return false;
  whole = std::stoull(w);
  return true;
}

// <0, 0, >0 as `a` is older than, the same as, newer than `b`: the decimals as decimals (1.6 is
// 1.60, before 1.65). Unreadable: 0 (nothing offered).
int CompareVersions(const std::string& a, const std::string& b) {
  uint64_t wa, wb;
  std::string da, db;
  if (!ParseVersion(a, wa, da) || !ParseVersion(b, wb, db)) return 0;
  if (wa != wb) return wa < wb ? -1 : 1;
  const size_t n = std::max(da.size(), db.size());
  da.resize(n, '0');
  db.resize(n, '0');
  return da.compare(db) < 0 ? -1 : da.compare(db) > 0 ? 1 : 0;
}

// GitHub's answer: a JSON value (objects' members in order, strings in UTF-8).
struct Json {
  enum Type { kNull, kBool, kNumber, kString, kArray, kObject } type = kNull;
  std::string text;  // a string's, a number's as written
  std::vector<Json> items;
  std::vector<std::pair<std::string, Json>> members;

  const Json* Get(const char* key) const {
    for (const auto& [name, value] : members)
      if (name == key) return &value;
    return nullptr;
  }
  std::string String(const char* key) const {
    const Json* value = Get(key);
    return value && value->type == kString ? value->text : std::string();
  }
};

struct JsonParser {
  const char* p;
  const char* end;
  int depth = 0;

  void Space() {
    while (p < end && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r')) ++p;
  }
  static void Utf8(std::string& out, uint32_t c) {
    if (c < 0x80) {
      out += char(c);
    } else if (c < 0x800) {
      out += char(0xC0 | c >> 6);
      out += char(0x80 | (c & 0x3F));
    } else if (c < 0x10000) {
      out += char(0xE0 | c >> 12);
      out += char(0x80 | (c >> 6 & 0x3F));
      out += char(0x80 | (c & 0x3F));
    } else {
      out += char(0xF0 | c >> 18);
      out += char(0x80 | (c >> 12 & 0x3F));
      out += char(0x80 | (c >> 6 & 0x3F));
      out += char(0x80 | (c & 0x3F));
    }
  }
  bool Hex4(uint32_t& c) {
    if (end - p < 4) return false;
    c = 0;
    for (int i = 0; i < 4; ++i, ++p) {
      const char h = *p;
      const int digit = h >= '0' && h <= '9'   ? h - '0'
                        : h >= 'a' && h <= 'f' ? h - 'a' + 10
                        : h >= 'A' && h <= 'F' ? h - 'A' + 10
                                               : -1;
      if (digit < 0) return false;
      c = c << 4 | uint32_t(digit);
    }
    return true;
  }
  bool String(std::string& out) {
    if (p >= end || *p != '"') return false;
    ++p;
    while (p < end && *p != '"') {
      if (*p != '\\') {
        out += *p++;
        continue;
      }
      if (++p >= end) return false;
      const char e = *p++;
      switch (e) {
        case '"': case '\\': case '/': out += e; break;
        case 'b': out += '\b'; break;
        case 'f': out += '\f'; break;
        case 'n': out += '\n'; break;
        case 'r': out += '\r'; break;
        case 't': out += '\t'; break;
        case 'u': {
          uint32_t c;
          if (!Hex4(c)) return false;
          if (c >= 0xD800 && c < 0xDC00 && end - p >= 6 && p[0] == '\\' && p[1] == 'u') {
            p += 2;
            uint32_t low;
            if (!Hex4(low) || low < 0xDC00 || low >= 0xE000) return false;
            c = 0x10000 + ((c - 0xD800) << 10) + (low - 0xDC00);
          }
          Utf8(out, c);
          break;
        }
        default: return false;
      }
    }
    if (p >= end) return false;
    ++p;
    return true;
  }
  bool Value(Json& out) {
    Space();
    if (p >= end || ++depth > 64) return false;
    bool ok = true;
    if (*p == '{') {
      out.type = Json::kObject;
      ++p;
      Space();
      if (p < end && *p == '}') {
        ++p;
      } else {
        for (;;) {
          Space();
          std::string name;
          Json value;
          if (!String(name)) return false;
          Space();
          if (p >= end || *p++ != ':' || !Value(value)) return false;
          out.members.emplace_back(std::move(name), std::move(value));
          Space();
          if (p < end && *p == ',') { ++p; continue; }
          if (p < end && *p == '}') { ++p; break; }
          return false;
        }
      }
    } else if (*p == '[') {
      out.type = Json::kArray;
      ++p;
      Space();
      if (p < end && *p == ']') {
        ++p;
      } else {
        for (;;) {
          Json value;
          if (!Value(value)) return false;
          out.items.push_back(std::move(value));
          Space();
          if (p < end && *p == ',') { ++p; continue; }
          if (p < end && *p == ']') { ++p; break; }
          return false;
        }
      }
    } else if (*p == '"') {
      out.type = Json::kString;
      ok = String(out.text);
    } else if (end - p >= 4 && !std::memcmp(p, "true", 4)) {
      out.type = Json::kBool, out.text = "true", p += 4;
    } else if (end - p >= 5 && !std::memcmp(p, "false", 5)) {
      out.type = Json::kBool, out.text = "false", p += 5;
    } else if (end - p >= 4 && !std::memcmp(p, "null", 4)) {
      p += 4;
    } else {
      out.type = Json::kNumber;
      while (p < end && std::strchr("+-.eE0123456789", *p)) out.text += *p++;
      ok = !out.text.empty();
    }
    --depth;
    return ok;
  }
};

bool ParseJson(const std::string& text, Json& out) {
  JsonParser parser{text.data(), text.data() + text.size()};
  if (!parser.Value(out)) return false;
  parser.Space();
  return parser.p == parser.end;
}

// An HTTP(S) GET: the body handed to `sink` block by block (false from it stops). Returns the
// final status (redirects followed), 0 when it could not be had (*error: WinHTTP's).
DWORD HttpGet(const std::wstring& url, const wchar_t* headers,
              const std::function<bool(const char*, size_t)>& sink, DWORD* error) {
  *error = 0;
  URL_COMPONENTS parts = {sizeof(parts)};
  parts.dwHostNameLength = DWORD(-1);
  parts.dwUrlPathLength = DWORD(-1);
  parts.dwExtraInfoLength = DWORD(-1);
  if (!WinHttpCrackUrl(url.c_str(), DWORD(url.size()), 0, &parts)) {
    *error = GetLastError();
    return 0;
  }
  const std::wstring host(parts.lpszHostName, parts.dwHostNameLength);
  std::wstring path(parts.lpszUrlPath, parts.dwUrlPathLength);
  path.append(parts.lpszExtraInfo, parts.dwExtraInfoLength);
  struct Handle {
    HINTERNET h = nullptr;
    ~Handle() { if (h) WinHttpCloseHandle(h); }
  } session, connect, request;
  const std::wstring agent = L"PGR4Launcher/" + Widen(PGR4_VERSION);
  // The system's proxy settings (automatic since Windows 8.1); the older kind where unknown
  // (Wine).
  session.h = WinHttpOpen(agent.c_str(), WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME,
                          WINHTTP_NO_PROXY_BYPASS, 0);
  if (!session.h)
    session.h = WinHttpOpen(agent.c_str(), WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                            WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
  if (!session.h) {
    *error = GetLastError();
    return 0;
  }
  // Name, connection, sending, each read: offline or a dead network gives up within seconds.
  WinHttpSetTimeouts(session.h, 5000, 5000, 10000, 15000);
  connect.h = WinHttpConnect(session.h, host.c_str(), parts.nPort, 0);
  if (connect.h)
    request.h = WinHttpOpenRequest(connect.h, L"GET", path.c_str(), nullptr, WINHTTP_NO_REFERER,
                                   WINHTTP_DEFAULT_ACCEPT_TYPES,
                                   parts.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0);
  if (!request.h ||
      !WinHttpSendRequest(request.h, headers, DWORD(-1), WINHTTP_NO_REQUEST_DATA, 0, 0, 0) ||
      !WinHttpReceiveResponse(request.h, nullptr)) {
    *error = GetLastError();
    return 0;
  }
  DWORD status = 0, size = sizeof(status);
  WinHttpQueryHeaders(request.h, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                      WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX);
  if (status != 200) return status;
  std::vector<char> buffer(256 * 1024);
  for (;;) {
    DWORD read = 0;
    if (!WinHttpReadData(request.h, buffer.data(), DWORD(buffer.size()), &read)) {
      *error = GetLastError();
      return 0;
    }
    if (!read) break;
    if (!sink(buffer.data(), read)) {
      *error = ERROR_CANCELLED;
      return 0;
    }
  }
  return status;
}

// The update's folder beside the launcher, deleted: what an install left (the files it replaced,
// once the new launcher runs) or an interrupted one. Just after an install the old launcher may
// still be closing: tried again for some seconds.
void RemoveUpdateDir() {
  const fs::path dir = g_dir / kUpdateDir;
  std::error_code ec;
  if (!fs::exists(dir, ec)) return;
  for (int tries = 0; tries < (g_updated ? 40 : 1); ++tries) {
    fs::remove_all(dir, ec);
    if (!fs::exists(dir, ec)) {
      Log("update: launcher-update\\ deleted");
      return;
    }
    Sleep(250);
  }
  Log("update: launcher-update\\ not deleted yet: " + ec.message(), true);
}

// Local change (05/12/2026, Tazz: « il faut aussi pouvoir afficher une image si il y en a une dans
// le texte nouveauté »): the changelog's images (![...](address), <img src>), fetched after the
// check on its thread (never the window's), decoded by WIC to premultiplied BGRA; DrawChangelog
// lays them out again as each one comes. Web addresses only, 12 images, 16 MB and 4096 pixels a
// side at most, wider than 2048 scaled down.
struct ChangelogImage {
  std::wstring url;
  UINT width = 0, height = 0;
  std::vector<uint8_t> pixels;  // empty: failed
};
std::mutex g_images_mutex;
std::vector<std::shared_ptr<const ChangelogImage>> g_images;  // g_images_mutex
std::atomic<int> g_images_version{0};                         // one more per image done
std::wstring g_test_body;  // --update_test_body=<file>: this Markdown as the release's text

std::vector<std::wstring> ChangelogImageUrls(const std::string& markdown);

std::shared_ptr<ChangelogImage> FetchImage(IWICImagingFactory* wic, const std::wstring& url) {
  auto image = std::make_shared<ChangelogImage>();
  image->url = url;
  const ULONGLONG start = GetTickCount64();
  if (url.rfind(L"https://", 0) != 0 && url.rfind(L"http://", 0) != 0) {
    Log("update: changelog image not a web address, left out: " + Narrow(url), true);
    return image;
  }
  std::string bytes;
  DWORD error = 0;
  const DWORD status = HttpGet(
      url, L"Accept: image/*",
      [&](const char* data, size_t size) {
        bytes.append(data, size);
        return bytes.size() <= (16u << 20);
      },
      &error);
  const char* failure = nullptr;
  ComPtr<IWICStream> stream;
  ComPtr<IWICBitmapDecoder> decoder;
  ComPtr<IWICBitmapFrameDecode> frame;
  ComPtr<IWICFormatConverter> converter;
  UINT w = 0, h = 0;
  if (status != 200) {
    failure = "not downloaded";
  } else if (!wic || FAILED(wic->CreateStream(&stream)) ||
             FAILED(stream->InitializeFromMemory(reinterpret_cast<BYTE*>(bytes.data()),
                                                 DWORD(bytes.size()))) ||
             FAILED(wic->CreateDecoderFromStream(stream.Get(), nullptr,
                                                 WICDecodeMetadataCacheOnDemand, &decoder)) ||
             FAILED(decoder->GetFrame(0, &frame)) || FAILED(frame->GetSize(&w, &h))) {
    failure = "not an image WIC reads";
  } else if (!w || !h || w > 4096 || h > 4096) {
    failure = "too big";
  } else {
    ComPtr<IWICBitmapSource> source = frame;
    if (w > 2048) {
      ComPtr<IWICBitmapScaler> scaler;
      const UINT sh = std::max(1u, UINT(uint64_t(h) * 2048 / w));
      if (SUCCEEDED(wic->CreateBitmapScaler(&scaler)) &&
          SUCCEEDED(scaler->Initialize(frame.Get(), 2048, sh, WICBitmapInterpolationModeFant))) {
        source = scaler;
        w = 2048;
        h = sh;
      }
    }
    std::vector<uint8_t> pixels(size_t(w) * h * 4);
    if (FAILED(wic->CreateFormatConverter(&converter)) ||
        FAILED(converter->Initialize(source.Get(), GUID_WICPixelFormat32bppPBGRA,
                                     WICBitmapDitherTypeNone, nullptr, 0,
                                     WICBitmapPaletteTypeCustom)) ||
        FAILED(converter->CopyPixels(nullptr, w * 4, UINT(pixels.size()), pixels.data()))) {
      failure = "not converted";
    } else {
      image->width = w;
      image->height = h;
      image->pixels = std::move(pixels);
    }
  }
  const unsigned long long ms = GetTickCount64() - start;
  if (failure) {
    Log(Fmt("update: changelog image %s (HTTP status %lu, error %lu, %zu bytes) after %llu ms: %s",
            failure, status, error, bytes.size(), ms, Narrow(url).c_str()), true);
  } else {
    Log(Fmt("update: changelog image %ux%u (%zu bytes) after %llu ms: %s", w, h, bytes.size(), ms,
            Narrow(url).c_str()));
  }
  return image;
}

void FetchChangelogImages(const std::string& body) {
  std::vector<std::wstring> urls = ChangelogImageUrls(body);
  if (urls.empty()) return;
  if (urls.size() > 12) {
    Log(Fmt("update: %zu changelog images, the first 12 fetched", urls.size()));
    urls.resize(12);
  }
  const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
  {
    ComPtr<IWICImagingFactory> wic;
    CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic));
    for (const std::wstring& url : urls) {
      if (CurrentRelease().body != body) break;  // another release meanwhile (none so far)
      std::shared_ptr<const ChangelogImage> image = FetchImage(wic.Get(), url);
      {
        std::lock_guard lock(g_images_mutex);
        g_images.push_back(std::move(image));
      }
      ++g_images_version;
    }
  }
  if (SUCCEEDED(com)) CoUninitialize();
}

// The check (its own thread; on the main one for --render).
void CheckForUpdate() {
  const UpdateThread running;
  RemoveUpdateDir();
  const ULONGLONG start = GetTickCount64();
  std::string body;
  DWORD error = 0;
  const DWORD status = HttpGet(
      g_update_url, L"Accept: application/vnd.github+json",
      [&](const char* data, size_t size) {
        body.append(data, size);
        return body.size() < (8u << 20);
      },
      &error);
  const unsigned long long ms = GetTickCount64() - start;
  if (status != 200) {
    Log(Fmt("update check: no answer (HTTP status %lu, error %lu) after %llu ms, nothing shown",
               status, error, ms), true);
    return;
  }
  Json json;
  if (!ParseJson(body, json) || json.type != Json::kObject) {
    Log(Fmt("update check: unreadable answer (%zu bytes) after %llu ms, nothing shown",
               body.size(), ms), true);
    return;
  }
  Release release;
  release.tag = json.String("tag_name");
  uint64_t whole;
  std::string decimals;
  if (!ParseVersion(release.tag, whole, decimals)) {
    Log(Fmt("update check: latest release's tag '%s' is no version, nothing shown",
               release.tag.c_str()), true);
    return;
  }
  release.version = release.tag.substr(release.tag[0] == 'v' || release.tag[0] == 'V' ? 1 : 0);
  release.body = json.String("body").substr(0, 64 * 1024);
  if (!g_test_body.empty()) {
    std::ifstream in(fs::path(g_test_body), std::ios::binary);
    release.body.assign(std::istreambuf_iterator<char>(in), {});
    Log(Fmt("update: --update_test_body: the release's text from %s (%zu bytes)",
            Narrow(g_test_body).c_str(), release.body.size()));
  }
  // Its zip, as the releases name it; only from the project's own downloads.
  const std::string zip_name = "PGR4_v" + release.version + ".zip";
  if (const Json* assets = json.Get("assets"); assets && assets->type == Json::kArray) {
    for (const Json& asset : assets->items) {
      if (asset.String("name") != zip_name) continue;
      const std::string url = asset.String("browser_download_url");
      const Json* size = asset.Get("size");
      std::string digest = asset.String("digest");
      if (url.rfind(kReleaseDownloads, 0) != 0 || !size || size->type != Json::kNumber) break;
      release.zip_name = zip_name;
      release.zip_url = url;
      release.size = std::strtoull(size->text.c_str(), nullptr, 10);
      if (digest.rfind("sha256:", 0) == 0 && digest.size() == 7 + 64) {
        release.sha256 = digest.substr(7);
        for (char& c : release.sha256) c = char(std::tolower(uint8_t(c)));
      }
      break;
    }
  }
  const int order = CompareVersions(release.version, g_version);
  Log(Fmt("update check: this %s, latest %s (zip %s, %llu bytes, sha256 %s) after %llu ms: %s",
             g_version.c_str(), release.tag.c_str(),
             release.zip_name.empty() ? "none" : release.zip_name.c_str(),
             (unsigned long long)release.size, release.sha256.empty() ? "none" : release.sha256.c_str(),
             ms, order > 0 ? "newer, offered" : order == 0 ? "the same, nothing shown" : "older, nothing shown"));
  if (order <= 0) return;
  {
    std::lock_guard lock(g_release_mutex);
    g_release = release;
  }
  g_update_state = UpdateState::kAvailable;
  FetchChangelogImages(release.body);
}

// Whether the game runs (its files cannot be replaced then).
bool GameRunning() {
  HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
  if (snap == INVALID_HANDLE_VALUE) return false;
  bool found = false;
  PROCESSENTRY32W e = {sizeof(e)};
  for (BOOL ok = Process32FirstW(snap, &e); ok; ok = Process32NextW(snap, &e))
    if (_wcsicmp(e.szExeFile, L"pgr4.exe") == 0) found = true;
  CloseHandle(snap);
  return found;
}

uint32_t Crc32(const uint8_t* data, size_t size) {
  static uint32_t table[256];
  static const bool made = [] {
    for (uint32_t i = 0; i < 256; ++i) {
      uint32_t c = i;
      for (int k = 0; k < 8; ++k) c = c & 1 ? 0xEDB88320u ^ (c >> 1) : c >> 1;
      table[i] = c;
    }
    return true;
  }();
  (void)made;
  uint32_t crc = 0xFFFFFFFFu;
  for (size_t i = 0; i < size; ++i) crc = table[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);
  return crc ^ 0xFFFFFFFFu;
}

struct Sha256 {
  BCRYPT_ALG_HANDLE alg = nullptr;
  BCRYPT_HASH_HANDLE hash = nullptr;
  bool ok = false;
  Sha256() {
    ok = BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) >= 0 &&
         BCryptCreateHash(alg, &hash, nullptr, 0, nullptr, 0, 0) >= 0;
  }
  ~Sha256() {
    if (hash) BCryptDestroyHash(hash);
    if (alg) BCryptCloseAlgorithmProvider(alg, 0);
  }
  void Add(const char* data, size_t size) {
    if (ok) ok = BCryptHashData(hash, PUCHAR(data), ULONG(size), 0) >= 0;
  }
  std::string Hex() {
    uint8_t out[32] = {};
    if (!ok || BCryptFinishHash(hash, out, sizeof(out), 0) < 0) return {};
    std::string hex;
    for (uint8_t b : out) hex += Fmt("%02x", b);
    return hex;
  }
};

uint16_t Le16(const std::vector<uint8_t>& d, size_t o) { return uint16_t(d[o] | d[o + 1] << 8); }
uint32_t Le32(const std::vector<uint8_t>& d, size_t o) {
  return uint32_t(d[o]) | uint32_t(d[o + 1]) << 8 | uint32_t(d[o + 2]) << 16 |
         uint32_t(d[o + 3]) << 24;
}

struct ZipEntry {
  std::string rel;  // below the zip's PGR4/, '/' separated
  uint16_t method = 0;
  uint32_t crc = 0, packed = 0, size = 0;
  size_t data = 0;  // the packed bytes' offset
};

// A zip name below PGR4/ as a path beside the launcher, empty if it is not one to write there.
std::string SafeRel(const std::string& name) {
  if (name.rfind("PGR4/", 0) != 0) return {};
  const std::string rel = name.substr(5);
  size_t start = 0;
  while (start <= rel.size()) {
    const size_t slash = std::min(rel.find('/', start), rel.size());
    const std::string part = rel.substr(start, slash - start);
    if (part.empty() || part == "." || part == "..") return {};
    for (char c : part)
      if (uint8_t(c) < 32 || std::strchr("\\:*?\"<>|", c)) return {};
    start = slash + 1;
  }
  return rel;
}

// What an update never writes: the player's settings, radios, HD pack, logs, the DLC, the title update,
// the screenshots, the update's own folder, and any folder beside the launcher holding a game.
bool Protected(const std::string& rel) {
  std::string lower = rel;
  for (char& c : lower) c = char(std::tolower(uint8_t(c)));
  if (lower == "pgr4.toml" || lower == "textures_hd.pak" || lower == "radios.json" ||
      lower == "radios_damaged.json" ||
      (lower.size() >= 4 && lower.compare(lower.size() - 4, 4, ".log") == 0)) {
    return true;
  }
  const size_t slash = lower.find('/');
  if (slash == std::string::npos) return false;
  const std::string top = lower.substr(0, slash);
  if (top == "dlc" || top == "title-update" || top == "screenshots" ||
      top == Narrow(kUpdateDir)) {
    return true;
  }
  std::error_code ec;
  return fs::is_regular_file(g_dir / Widen(rel.substr(0, slash)) / "default.xex", ec);
}

bool ReadZip(const std::vector<uint8_t>& d, std::vector<ZipEntry>& entries, std::string& why) {
  size_t eocd = std::string::npos;
  for (size_t o = d.size() >= 22 ? d.size() - 22 : 0;
       d.size() >= 22 && o + 22 + 65535 >= d.size(); --o) {
    if (Le32(d, o) == 0x06054B50) {
      eocd = o;
      break;
    }
    if (!o) break;
  }
  if (eocd == std::string::npos) return why = "no zip directory", false;
  const uint32_t count = Le16(d, eocd + 10), dir = Le32(d, eocd + 16);
  if (count == 0xFFFF || dir == 0xFFFFFFFF) return why = "zip64", false;
  size_t pos = dir;
  for (uint32_t i = 0; i < count; ++i) {
    if (pos + 46 > d.size() || Le32(d, pos) != 0x02014B50) return why = "bad zip directory", false;
    ZipEntry entry;
    const uint16_t flags = Le16(d, pos + 8);
    entry.method = Le16(d, pos + 10);
    entry.crc = Le32(d, pos + 16);
    entry.packed = Le32(d, pos + 20);
    entry.size = Le32(d, pos + 24);
    const size_t name_size = Le16(d, pos + 28), extra = Le16(d, pos + 30),
                 comment = Le16(d, pos + 32), local = Le32(d, pos + 42);
    if (pos + 46 + name_size > d.size()) return why = "bad zip name", false;
    const std::string name(reinterpret_cast<const char*>(d.data()) + pos + 46, name_size);
    pos += 46 + name_size + extra + comment;
    if (!name.empty() && name.back() == '/') continue;  // a folder
    if (flags & 1) return why = "encrypted: " + name, false;
    if (entry.method != 0 && entry.method != 8) return why = "unknown method: " + name, false;
    if (entry.packed == 0xFFFFFFFF || entry.size == 0xFFFFFFFF) return why = "zip64", false;
    entry.rel = SafeRel(name);
    if (entry.rel.empty()) return why = "unsafe name: " + name, false;
    if (local + 30 > d.size() || Le32(d, local) != 0x04034B50) return why = "bad entry: " + name, false;
    entry.data = local + 30 + Le16(d, local + 26) + Le16(d, local + 28);
    if (entry.data + entry.packed > d.size()) return why = "cut entry: " + name, false;
    entries.push_back(std::move(entry));
  }
  return true;
}

void UpdateFailed(const std::string& why) {
  Log("update install: failed, nothing changed: " + why, true);
  std::error_code ec;
  fs::remove_all(g_dir / kUpdateDir, ec);
  g_update_state = UpdateState::kFailed;
}

// Download and install (their own thread).
void InstallUpdate(Release release) {
  const UpdateThread running;
  const ULONGLONG start = GetTickCount64();
  const fs::path dir = g_dir / kUpdateDir;
  std::error_code ec;
  fs::remove_all(dir, ec);
  fs::create_directories(dir / "new", ec);
  if (ec) return UpdateFailed("cannot write beside the launcher: " + ec.message());
  const fs::space_info space = fs::space(g_dir, ec);
  // The zip, its files unpacked (twice its size or so) and some room left.
  if (!ec && space.available < release.size * 4 + (256u << 20))
    return UpdateFailed(Fmt("%llu MB free, %llu MB needed", space.available >> 20,
                               (release.size * 4 + (256u << 20)) >> 20));
  Log(Fmt("update install: downloading %s (%llu bytes) from %s", release.zip_name.c_str(),
             (unsigned long long)release.size, release.zip_url.c_str()));

  // The download, its SHA-256 made as it comes.
  g_update_done = 0;
  g_update_total = release.size;
  const fs::path zip = dir / Widen(release.zip_name);
  Sha256 sha;
  DWORD error = 0;
  DWORD status;
  {
    std::ofstream out(zip, std::ios::binary | std::ios::trunc);
    status = HttpGet(
        Widen(release.zip_url), L"Accept: application/octet-stream",
        [&](const char* data, size_t size) {
          out.write(data, std::streamsize(size));
          sha.Add(data, size);
          g_update_done += size;
          return out.good() && !g_update_cancel && g_update_done <= release.size;
        },
        &error);
    out.close();
    if (status == 200 && !out) return UpdateFailed("cannot write " + release.zip_name);
  }
  if (g_update_cancel) {
    Log(Fmt("update install: download cancelled at %llu of %llu bytes, nothing changed",
               (unsigned long long)g_update_done.load(), (unsigned long long)release.size));
    fs::remove_all(dir, ec);
    g_update_cancel = false;
    g_update_state = UpdateState::kAvailable;
    return;
  }
  if (status != 200)
    return UpdateFailed(Fmt("download: HTTP status %lu, error %lu, %llu bytes", status, error,
                               (unsigned long long)g_update_done.load()));
  const std::string hex = sha.Hex();
  if (g_update_done != release.size)
    return UpdateFailed(Fmt("download: %llu bytes, GitHub says %llu",
                               (unsigned long long)g_update_done.load(), (unsigned long long)release.size));
  if (!release.sha256.empty() && hex != release.sha256)
    return UpdateFailed("download: sha256 " + hex + ", GitHub says " + release.sha256);
  Log(Fmt("update install: downloaded in %.1f s, sha256 %s (%s)",
             double(GetTickCount64() - start) / 1000.0, hex.c_str(),
             release.sha256.empty() ? "GitHub gives none" : "as GitHub's"));

  // The zip's files, each unpacked into new\ and checked.
  std::vector<uint8_t> data;
  {
    std::ifstream in(zip, std::ios::binary);
    data.assign(std::istreambuf_iterator<char>(in), {});
  }
  std::vector<ZipEntry> entries;
  std::string why;
  if (data.size() != release.size || !ReadZip(data, entries, why))
    return UpdateFailed("zip: " + (why.empty() ? std::string("cannot read it") : why));
  std::vector<ZipEntry> install;
  bool has_launcher = false, has_game = false;
  for (ZipEntry& entry : entries) {
    if (Protected(entry.rel)) {
      Log("update install: kept as it is (never written): " + entry.rel);
      continue;
    }
    has_launcher |= entry.rel == "PGR4Launcher.exe";
    has_game |= entry.rel == "pgr4.exe";
    install.push_back(std::move(entry));
  }
  if (!has_launcher || !has_game) return UpdateFailed("zip: no PGR4Launcher.exe or pgr4.exe");
  g_update_state = UpdateState::kInstalling;
  g_update_done = 0;
  g_update_total = install.size() * 2;
  for (const ZipEntry& entry : install) {
    std::vector<uint8_t> file(entry.size);
    if (entry.method == 8) {
      const int n = stbi_zlib_decode_noheader_buffer(
          reinterpret_cast<char*>(file.data()), int(file.size()),
          reinterpret_cast<const char*>(data.data()) + entry.data, int(entry.packed));
      if (n != int(entry.size)) return UpdateFailed("zip: cannot inflate " + entry.rel);
    } else {
      if (entry.packed != entry.size) return UpdateFailed("zip: bad size " + entry.rel);
      std::memcpy(file.data(), data.data() + entry.data, entry.size);
    }
    if (Crc32(file.data(), file.size()) != entry.crc) return UpdateFailed("zip: bad CRC " + entry.rel);
    const fs::path path = dir / "new" / Widen(entry.rel);
    fs::create_directories(path.parent_path(), ec);
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out.write(reinterpret_cast<const char*>(file.data()), std::streamsize(file.size()));
    out.close();
    if (!out) return UpdateFailed("cannot write " + entry.rel);
    ++g_update_done;
  }
  data.clear();
  data.shrink_to_fit();
  fs::remove(zip, ec);
  Log(Fmt("update install: %zu files unpacked and checked", install.size()));

  // Each file moved into place, the one it replaces into old\; on a failure every one put back.
  if (GameRunning()) return UpdateFailed("the game is running");
  struct Moved {
    fs::path target, old, staged;
    bool had_old;
  };
  std::vector<Moved> moved;
  auto put_back = [&] {
    for (auto it = moved.rbegin(); it != moved.rend(); ++it) {
      if (!MoveFileExW(it->target.c_str(), it->staged.c_str(), MOVEFILE_REPLACE_EXISTING))
        Log("update install: could not take back " + Narrow(it->target.wstring()), true);
      if (it->had_old && !MoveFileExW(it->old.c_str(), it->target.c_str(), MOVEFILE_REPLACE_EXISTING))
        Log("update install: could not put back " + Narrow(it->target.wstring()), true);
    }
  };
  size_t added = 0;
  for (const ZipEntry& entry : install) {
    Moved m = {g_dir / Widen(entry.rel), dir / "old" / Widen(entry.rel),
               dir / "new" / Widen(entry.rel), false};
    fs::create_directories(m.target.parent_path(), ec);
    fs::create_directories(m.old.parent_path(), ec);
    m.had_old = fs::exists(m.target, ec);
    if (m.had_old && !MoveFileExW(m.target.c_str(), m.old.c_str(), MOVEFILE_REPLACE_EXISTING)) {
      const DWORD e = GetLastError();
      put_back();
      return UpdateFailed(Fmt("cannot move %s aside (error %lu)", entry.rel.c_str(), e));
    }
    if (!MoveFileExW(m.staged.c_str(), m.target.c_str(), 0)) {
      const DWORD e = GetLastError();
      if (m.had_old) MoveFileExW(m.old.c_str(), m.target.c_str(), MOVEFILE_REPLACE_EXISTING);
      put_back();
      return UpdateFailed(Fmt("cannot move %s in (error %lu)", entry.rel.c_str(), e));
    }
    added += !m.had_old;
    moved.push_back(std::move(m));
    ++g_update_done;
  }
  Log(Fmt("update install: %s installed, %zu files (%zu new), in %.1f s; the replaced ones in "
             "launcher-update\\old until the new launcher starts",
             release.tag.c_str(), install.size(), added, double(GetTickCount64() - start) / 1000.0));
  g_update_state = UpdateState::kInstalled;
}

void OpenReleasePage(HWND hwnd) {
  const Release release = CurrentRelease();
  std::string tag = release.tag;
  for (char c : tag)
    if (!std::isalnum(uint8_t(c)) && c != '.' && c != '-' && c != '_') return;
  const std::wstring url = Widen(kReleasePage + tag);
  Log("update: release page opened: " + Narrow(url));
  ShellExecuteW(hwnd, L"open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

// The NEW VERSION row's A: the install, or its page (the development build, no zip in the release).
void StartUpdate(HWND hwnd) {
  if (g_update_state != UpdateState::kAvailable) return;
  const Release release = CurrentRelease();
  if (g_dev_build || release.zip_url.empty()) {
    Log(g_dev_build ? "update: a build folder (build.ninja): its page, no install"
                    : "update: the release has no zip: its page, no install");
    OpenReleasePage(hwnd);
    return;
  }
  if (GameRunning()) {
    Log("update: the game is running, nothing started");
    g.message = T(kCloseGame);
    return;
  }
  g_update_cancel = false;
  g_update_done = 0;
  g_update_total = release.size;
  g_update_state = UpdateState::kDownloading;
  std::thread(InstallUpdate, release).detach();
}

// The changelog screen (g_changelog): the release's text from GitHub, scrolled by the d-pad, the
// stick, the arrows and the wheel; A (Enter) the update, B (Escape) back to the menu.
float g_changelog_scroll = 0;  // DIPs from its top, as drawn
float g_changelog_target = 0;  // where it glides to (keys, wheel, a page)
float g_changelog_pad = 0;     // DIPs a second from the controller, this tick
bool g_changelog_dirty = true;  // its text to lay out again (another release, another width)
WPARAM g_changelog_key = 0;     // the key that closed it, its repeats ignored until let go

bool ChangelogShown() { return g_changelog && g_update_state == UpdateState::kAvailable; }

void ShowChangelog() {
  if (g_update_state != UpdateState::kAvailable) return;
  g_changelog = true;
  g_changelog_scroll = g_changelog_target = 0;
  g_changelog_dirty = true;
  g.message.clear();
  Log(Fmt("update: changelog of %s shown (%zu bytes)", CurrentRelease().tag.c_str(),
          CurrentRelease().body.size()));
}

void CloseChangelog(HWND hwnd, bool update) {
  if (!g_changelog) return;
  g_changelog = false;
  Log(update ? "update: confirmed on the changelog" : "update: changelog closed, nothing started");
  if (update) StartUpdate(hwnd);
}

// GitHub's Markdown as the changelog's text: headings, bullets, quotes and paragraphs (its soft
// line breaks joined), **bold**, `code` as its words, [links](address) as their words, kept with
// their address (a click opens it); each span's kind for its look.
struct ChangelogSpan {
  enum Kind { kH1, kH2, kH3, kBold, kQuote, kLink, kImage } kind;
  uint32_t start, length;
  std::wstring url;  // a link's, an image's
  float width = 0;   // an image's own (<img width>), DIPs; 0: its pixels'
};

// An <img> tag's attribute ("src", "width"), quoted either way.
std::wstring TagAttribute(const std::wstring& tag, const wchar_t* name) {
  std::wstring lower = tag;
  for (wchar_t& c : lower) c = wchar_t(std::towlower(c));
  const std::wstring key = std::wstring(L" ") + name + L"=";
  const size_t at = lower.find(key);
  if (at == std::wstring::npos) return {};
  size_t begin = at + key.size();
  if (begin >= tag.size()) return {};
  const wchar_t quote = tag[begin];
  if (quote == L'"' || quote == L'\'') {
    const size_t end = tag.find(quote, begin + 1);
    return end == std::wstring::npos ? std::wstring() : tag.substr(begin + 1, end - begin - 1);
  }
  const size_t end = tag.find_first_of(L" >/", begin);
  return tag.substr(begin, end == std::wstring::npos ? std::wstring::npos : end - begin);
}

void ChangelogText(const std::string& markdown, std::wstring& text,
                   std::vector<ChangelogSpan>& spans) {
  // A list item (- or * bullet, 1. number) keeps its depth: indented by 2 spaces or more, one
  // step in.
  enum Block { kNone, kH1, kH2, kH3, kItem, kQuote, kPara };
  struct Part {
    Block kind;
    std::wstring words;
    std::wstring mark;  // an item's bullet or number
    bool nested;
  };
  std::vector<Part> blocks;
  Block current = kNone;
  size_t start = 0;
  while (start <= markdown.size()) {
    size_t end = markdown.find('\n', start);
    if (end == std::string::npos) end = markdown.size();
    std::string line = markdown.substr(start, end - start);
    start = end + 1;
    if (!line.empty() && line.back() == '\r') line.pop_back();
    const size_t first = line.find_first_not_of(" \t");
    if (first == std::string::npos) {
      current = kNone;
      continue;
    }
    const std::wstring rest = Widen(line.substr(first));
    const size_t level = rest.find_first_not_of(L'#');
    const size_t digits = rest.find_first_not_of(L"0123456789");
    if (rest.find_first_not_of(L"-*_ ") == std::wstring::npos && rest.size() >= 3) {
      current = kNone;  // a rule
    } else if (rest[0] == L'#' && level <= 6 && (level == rest.size() || rest[level] == L' ')) {
      const size_t words = rest.find_first_not_of(L" \t", level);
      blocks.push_back({level == 1 ? kH1 : level == 2 ? kH2 : kH3,
                        words == std::wstring::npos ? std::wstring() : rest.substr(words), {},
                        false});
      current = kNone;
    } else if (rest.size() > 1 && (rest[0] == L'-' || rest[0] == L'*' || rest[0] == L'+') &&
               rest[1] == L' ') {
      blocks.push_back({kItem, rest.substr(2), L"•", first >= 2});
      current = kItem;
    } else if (digits != std::wstring::npos && digits > 0 && rest[digits] == L'.' &&
               digits + 1 < rest.size() && rest[digits + 1] == L' ') {
      blocks.push_back({kItem, rest.substr(digits + 2), rest.substr(0, digits + 1), first >= 2});
      current = kItem;
    } else if (rest[0] == L'>') {
      const std::wstring quote = rest.substr(rest.size() > 1 && rest[1] == L' ' ? 2 : 1);
      if (current == kQuote) {
        blocks.back().words += L"\n" + quote;
      } else {
        blocks.push_back({kQuote, quote, {}, false});
        current = kQuote;
      }
    } else if (current == kPara || current == kItem) {
      blocks.back().words += L" " + rest;
    } else {
      blocks.push_back({kPara, rest, {}, false});
      current = kPara;
    }
  }
  for (size_t b = 0; b < blocks.size(); ++b) {
    const Part& part = blocks[b];
    const Block kind = part.kind;
    const std::wstring& words = part.words;
    if (b) text += kind == kH1 || kind == kH2 || kind == kH3 || kind == kPara ? L"\n\n" : L"\n";
    if (kind == kItem) text += (part.nested ? L"        " : L"   ") + part.mark + L"  ";
    const uint32_t block_start = uint32_t(text.size());
    // Inline: ** toggles bold, ` is left out, [words](address) gives its words.
    uint32_t bold_start = 0, link_start = 0;
    bool bold = false, in_link = false;
    // An image: alone on its line, one object character (U+FFFC) that DrawChangelog fills.
    auto image = [&](const std::wstring& url, float width) {
      if (url.empty()) return;
      if (!text.empty() && text.back() != L'\n') text += L'\n';
      spans.push_back({ChangelogSpan::kImage, uint32_t(text.size()), 1, url, width});
      text += L"\xFFFC\n";
    };
    for (size_t i = 0; i < words.size(); ++i) {
      if (words[i] == L'!' && i + 1 < words.size() && words[i + 1] == L'[' &&
          words.find(L"](", i) != std::wstring::npos &&
          words.find(L')', words.find(L"](", i)) != std::wstring::npos) {
        // ![words](address "title")
        const size_t open = words.find(L"](", i) + 2, close = words.find(L')', open);
        std::wstring url = words.substr(open, close - open);
        if (const size_t space = url.find(L' '); space != std::wstring::npos) url.resize(space);
        image(url, 0);
        i = close;
        continue;
      }
      if (words[i] == L'<') {
        const size_t close = words.find(L'>', i);
        const bool tag = close != std::wstring::npos && i + 1 < words.size() &&
                         (std::iswalpha(words[i + 1]) || words[i + 1] == L'/');
        if (tag) {
          std::wstring name = words.substr(i + 1, std::min(close, words.find(L' ', i)) - i - 1);
          for (wchar_t& c : name) c = wchar_t(std::towlower(c));
          const std::wstring whole = words.substr(i, close - i + 1);
          if (name == L"img") {
            image(TagAttribute(whole, L"src"), float(_wtof(TagAttribute(whole, L"width").c_str())));
          } else if (name == L"br" || name == L"br/") {
            text += L'\n';
          }
          i = close;  // any other tag (<p align>, </p>, <sub>...) left out
          continue;
        }
      }
      if (words.compare(i, 2, L"**") == 0) {
        if (bold && text.size() > bold_start)
          spans.push_back({ChangelogSpan::kBold, bold_start, uint32_t(text.size()) - bold_start});
        bold = !bold;
        bold_start = uint32_t(text.size());
        ++i;
      } else if (words[i] == L'`') {
      } else if (words[i] == L']' && i + 1 < words.size() && words[i + 1] == L'(') {
        const size_t close_paren = words.find(L')', i);
        if (close_paren == std::wstring::npos) {
          text += words[i];
        } else {
          if (in_link && text.size() > link_start) {
            spans.push_back({ChangelogSpan::kLink, link_start, uint32_t(text.size()) - link_start,
                             words.substr(i + 2, close_paren - i - 2)});
          }
          in_link = false;
          i = close_paren;
        }
      } else if (words[i] == L'[' && words.find(L"](", i) != std::wstring::npos &&
                 (words.find(L'[', i + 1) > words.find(L"](", i) ||
                  words.compare(i + 1, 2, L"![") == 0)) {
        // A link's opening bracket: its words follow.
        in_link = true;
        link_start = uint32_t(text.size());
      } else {
        text += words[i];
      }
    }
    if (bold && text.size() > bold_start)
      spans.push_back({ChangelogSpan::kBold, bold_start, uint32_t(text.size()) - bold_start});
    // An image last in its block: its line break left to the block's (no empty line under it).
    if (text.size() > block_start + 1 && text.back() == L'\n' && text[text.size() - 2] == 0xFFFC) {
      text.pop_back();
      for (ChangelogSpan& span : spans)
        span.length = std::min<uint32_t>(span.length, uint32_t(text.size()) - span.start);
    }
    const uint32_t length = uint32_t(text.size()) - block_start;
    if (kind == kH1) spans.push_back({ChangelogSpan::kH1, block_start, length});
    if (kind == kH2) spans.push_back({ChangelogSpan::kH2, block_start, length});
    if (kind == kH3) spans.push_back({ChangelogSpan::kH3, block_start, length});
    if (kind == kQuote) spans.push_back({ChangelogSpan::kQuote, block_start, length});
  }
}

std::vector<std::wstring> ChangelogImageUrls(const std::string& markdown) {
  std::wstring text;
  std::vector<ChangelogSpan> spans;
  ChangelogText(markdown, text, spans);
  std::vector<std::wstring> urls;
  for (const ChangelogSpan& span : spans)
    if (span.kind == ChangelogSpan::kImage &&
        std::find(urls.begin(), urls.end(), span.url) == urls.end())
      urls.push_back(span.url);
  return urls;
}

void BuildRows();

// Each timer tick: what the update's threads did.
void PollUpdate(HWND hwnd) {
  const UpdateState state = g_update_state;
  if (state == g_update_seen) return;
  g_update_seen = state;
  if (state == UpdateState::kAvailable) {
    BuildRows();
  } else if (state == UpdateState::kFailed) {
    g.message = T(kUpdateFailed);
    OpenReleasePage(hwnd);
    g_update_state = g_update_seen = UpdateState::kAvailable;
    BuildRows();
  } else if (state == UpdateState::kInstalled) {
    // The new launcher, which deletes launcher-update\ (the old one there, this one, gone first).
    const fs::path exe = g_dir / "PGR4Launcher.exe";
    std::wstring command = L"\"" + exe.wstring() + L"\" --updated";
    STARTUPINFOW si = {sizeof(si)};
    PROCESS_INFORMATION pi = {};
    if (CreateProcessW(exe.c_str(), command.data(), nullptr, nullptr, FALSE, 0, nullptr,
                       g_dir.c_str(), &si, &pi)) {
      Log("update: new launcher started");
      AllowSetForegroundWindow(pi.dwProcessId);
      CloseHandle(pi.hThread);
      CloseHandle(pi.hProcess);
      DestroyWindow(hwnd);
    } else {
      Log(Fmt("update: new launcher not started (error %lu)", GetLastError()), true);
      g.message = T(kLaunchFail);
      // Installed all the same: this launcher goes on, without the row.
      g_update_state = g_update_seen = UpdateState::kNone;
      BuildRows();
    }
  }
}

// ---------------------------------------------------------------------------------------------
// The menu.

enum class Row { kPlay, kVcRedist, kName, kGameDir, kUpdate, kDlc, kLanguage, kNetwork, kOptions, kVolumetric, kMultithread, kRadios, kKeyboard, kWheel, kQuit, kNewVersion };

std::vector<Row> g_rows;
int g_selected = 0;
// Local change (10/12/2026, Tazz: the selection kept under the button hints, « partout pour le
// survol, car ça le fait aussi au menu principal »): the mouse moved off the menu's rows: none shown
// selected (DrawMenu), no help, no A hint, until the mouse is on a row again or the controller's or
// the keyboard's arrows or A bring the selection back where it was (that press doing nothing else).
bool g_menu_none = false;
bool g_options_said = false;  // local change (29/12/2026): the OPTIONS page's message says a thing done, not a refusal
bool g_options_offered = true;  // local change (28/12/2026): pgr4_launcher_options, the OPTIONS page
bool g_radios_offered = false;  // local change (28/12/2026): pgr4_custom_radios, the MY RADIOS page
bool g_wheel_offered = false;  // local change (30/12/2026): pgr4_launcher_wheel, the WHEEL row
bool g_wheel_plugged = false;  // a wheel is there: the row shows (CheckWheel)

// Local change (10/12/2026, Tazz, the controller check: « du coup ce check n'a plus lieu d'être »,
// the keyboard playing in place of a controller): PLAY no longer waits for a controller.
bool Ready() { return g.game_ok && g.update_ok && g.vc_ok && g.gpu_ok; }

// The rows for where things stand: PLAY once everything is there, the game folder until then,
// the title update only when the game is there without one. The selection stays on its row, or
// goes to what is missing next (PLAY once ready).
void BuildRows() {
  const bool had_rows = !g_rows.empty();
  const Row selected = had_rows ? g_rows[std::clamp(g_selected, 0, int(g_rows.size()) - 1)]
                                : Row::kPlay;
  const bool was_ready = had_rows && g_rows.front() == Row::kPlay;
  g_rows.clear();
  if (Ready()) g_rows.push_back(Row::kPlay);
  // Local change (05/12/2026): a newer release, under PLAY (the selection stays where it was).
  if (g_update_state != UpdateState::kNone && g_update_state != UpdateState::kInstalled)
    g_rows.push_back(Row::kNewVersion);
  if (!g.vc_ok) g_rows.push_back(Row::kVcRedist);
  g_rows.push_back(Row::kName);
  g_rows.push_back(Row::kGameDir);
  if (g.game_ok && !g.update_ok) g_rows.push_back(Row::kUpdate);
  // With the DLC built in, only when writing them failed.
  if (g.game_ok && (!kHasBuiltInDlc || g.dlc_count == 0)) g_rows.push_back(Row::kDlc);
  g_rows.push_back(Row::kLanguage);
  g_rows.push_back(Row::kNetwork);
  if (g_options_offered) {
    g_rows.push_back(Row::kOptions);  // local change (28/12/2026): the two rows under are on its page
  } else {
    g_rows.push_back(Row::kVolumetric);  // local change (22/11/2026)
    g_rows.push_back(Row::kMultithread);  // local change (24/11/2026)
  }
  if (g_radios_offered) g_rows.push_back(Row::kRadios);  // local change (28/12/2026)
  g_rows.push_back(Row::kKeyboard);  // local change (10/12/2026)
  // Local change (30/12/2026, Tazz: « le menu wheel ne doit s'afficher que quand un volant est détecté »): the last
  // row, so that none moves as it comes and goes.
  if (g_wheel_offered && g_wheel_plugged) g_rows.push_back(Row::kWheel);
  // Local change (28/12/2026, Tazz: « le quitter n'a pas besoin d'être dans la liste, on l'a déjà en
  // bas »): with the hints' QUIT (B, Escape, a click), no row of its own.
  if (!g_options_offered) g_rows.push_back(Row::kQuit);
  auto index = [](Row row) {
    for (int i = 0; i < int(g_rows.size()); ++i)
      if (g_rows[i] == row) return i;
    return -1;
  };
  int next = -1;
  if (Ready() && !was_ready) {
    next = index(Row::kPlay);
  } else if (!g.game_ok && !had_rows) {
    next = index(Row::kGameDir);
  } else if (g.game_ok && !g.update_ok && (!had_rows || selected == Row::kGameDir)) {
    next = index(Row::kUpdate);
  }
  if (next < 0) next = index(selected);
  g_selected = next >= 0 ? next : std::clamp(g_selected, 0, int(g_rows.size()) - 1);
}

// Tests: --pick_test=<path>|<path>...: what the dialogs answer, one after the other, without showing.
std::wstring g_pick_test;

std::wstring PickTest() {
  const size_t end = std::min(g_pick_test.find(L'|'), g_pick_test.size());
  const std::wstring path = g_pick_test.substr(0, end);
  g_pick_test.erase(0, end + 1);
  return path;
}

std::wstring PathOf(IShellItem* item) {
  PWSTR path = nullptr;
  if (!item || FAILED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) return {};
  std::wstring result = path;
  CoTaskMemFree(path);
  return result;
}

std::wstring PickFolder(HWND hwnd, const wchar_t* title) {
  if (!g_pick_test.empty()) return PickTest();
  ComPtr<IFileOpenDialog> dialog;
  if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER,
                              IID_PPV_ARGS(&dialog)))) {
    return {};
  }
  DWORD options = 0;
  dialog->GetOptions(&options);
  dialog->SetOptions(options | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
  dialog->SetTitle(title);
  if (FAILED(dialog->Show(hwnd))) return {};
  ComPtr<IShellItem> item;
  if (FAILED(dialog->GetResult(&item))) return {};
  return PathOf(item.Get());
}

// Local change (28/12/2026, Tazz: « DOSSIER DU JEU / ISO, ça doit gérer les deux là »): one dialog
// for the game's folder and for its disc image. Windows' choose either folders or files: this one
// opens files (*.iso, and default.xex, which stands for its folder), with a button of ours,
// "Choose this folder": the folder selected in the one shown, or the one shown. Wine's, on a Steam
// Deck, has all that is used here (dlls/comdlg32/itemdlg.c, Proton 7.0 to 11.0).
class GameDialogEvents : public IFileDialogEvents, public IFileDialogControlEvents {
 public:
  static constexpr DWORD kThisFolder = 100;
  std::wstring folder;  // the button's

  // On the stack, for as long as the dialog shows: not counted.
  ULONG STDMETHODCALLTYPE AddRef() override { return 2; }
  ULONG STDMETHODCALLTYPE Release() override { return 1; }
  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void** out) override {
    if (id == __uuidof(IUnknown) || id == __uuidof(IFileDialogEvents)) {
      *out = static_cast<IFileDialogEvents*>(this);
    } else if (id == __uuidof(IFileDialogControlEvents)) {
      *out = static_cast<IFileDialogControlEvents*>(this);
    } else {
      *out = nullptr;
      return E_NOINTERFACE;
    }
    return S_OK;
  }

  HRESULT STDMETHODCALLTYPE OnButtonClicked(IFileDialogCustomize* customize, DWORD id) override {
    ComPtr<IFileDialog> dialog;
    if (id != kThisFolder || FAILED(customize->QueryInterface(IID_PPV_ARGS(&dialog)))) return S_OK;
    ComPtr<IShellItem> shown, selected;
    dialog->GetFolder(&shown);
    dialog->GetCurrentSelection(&selected);
    std::wstring path = PathOf(shown.Get());
    const std::wstring inside = PathOf(selected.Get());
    // Wine keeps the last selection when another folder is shown: only one of this folder's.
    std::error_code ec;
    if (!inside.empty() && fs::is_directory(inside, ec) &&
        _wcsicmp(fs::path(inside).parent_path().c_str(), path.c_str()) == 0)
      path = inside;
    if (path.empty()) return S_OK;  // "This PC", a library: no folder of a disk
    folder = path;
    return dialog->Close(S_OK);
  }

  HRESULT STDMETHODCALLTYPE OnFileOk(IFileDialog*) override { return S_OK; }
  HRESULT STDMETHODCALLTYPE OnFolderChanging(IFileDialog*, IShellItem*) override { return S_OK; }
  HRESULT STDMETHODCALLTYPE OnFolderChange(IFileDialog*) override { return S_OK; }
  HRESULT STDMETHODCALLTYPE OnSelectionChange(IFileDialog*) override { return S_OK; }
  HRESULT STDMETHODCALLTYPE OnShareViolation(IFileDialog*, IShellItem*,
                                             FDE_SHAREVIOLATION_RESPONSE*) override {
    return E_NOTIMPL;
  }
  HRESULT STDMETHODCALLTYPE OnTypeChange(IFileDialog*) override { return S_OK; }
  HRESULT STDMETHODCALLTYPE OnOverwrite(IFileDialog*, IShellItem*,
                                        FDE_OVERWRITE_RESPONSE*) override {
    return E_NOTIMPL;
  }
  HRESULT STDMETHODCALLTYPE OnItemSelected(IFileDialogCustomize*, DWORD, DWORD) override {
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE OnCheckButtonToggled(IFileDialogCustomize*, DWORD, BOOL) override {
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE OnControlActivating(IFileDialogCustomize*, DWORD) override {
    return S_OK;
  }
};

// The game's folder or its disc image, empty if none was chosen.
std::wstring PickGame(HWND hwnd) {
  std::wstring path;
  if (!g_pick_test.empty()) {
    path = PickTest();
  } else {
    GameDialogEvents events;  // before the dialog: still there when it is let go
    ComPtr<IFileOpenDialog> dialog;
    ComPtr<IFileDialogCustomize> customize;
    DWORD cookie = 0;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(&dialog)))) {
      return {};
    }
    if (FAILED(dialog.As(&customize)) ||
        FAILED(customize->AddPushButton(GameDialogEvents::kThisFolder, T(kPickThis))) ||
        FAILED(dialog->Advise(&events, &cookie))) {
      return PickFolder(hwnd, T(kPickGame));  // as before
    }
    DWORD options = 0;
    dialog->GetOptions(&options);
    dialog->SetOptions(options | FOS_FILEMUSTEXIST | FOS_FORCEFILESYSTEM);
    const COMDLG_FILTERSPEC filter = {L"ISO, default.xex", L"*.iso;default.xex"};
    dialog->SetFileTypes(1, &filter);
    dialog->SetTitle(T(kPickIso));
    const HRESULT shown = dialog->Show(hwnd);
    dialog->Unadvise(cookie);
    if (!events.folder.empty()) return events.folder;
    ComPtr<IShellItem> item;
    if (FAILED(shown) || FAILED(dialog->GetResult(&item))) return {};
    path = PathOf(item.Get());
  }
  std::error_code ec;
  if (_wcsicmp(fs::path(path).filename().c_str(), L"default.xex") == 0 &&
      fs::is_regular_file(path, ec))
    return fs::path(path).parent_path().wstring();
  return path;
}

// Local change (10/12/2026): the keyboard's choice a step on (off, player 1, player 2, around).
void KeyboardStep(int delta) {
  g.keyboard = (g.keyboard + delta + 3) % 3;
  WriteSetting("mnk_mode", g.keyboard ? "true" : "false");
  if (g.keyboard) WriteSetting("mnk_player", std::to_string(g.keyboard));
  BuildRows();
}

void Step(Row row, int delta) {
  if (row == Row::kLanguage) {
    const int n = int(std::size(kLanguages));
    g.language = (g.language + delta + n) % n;
    const Language& language = kLanguages[g.language];
    WriteSetting("user_language", std::to_string(language.value));
    // Czech and Hungarian by the country; another language puts back the default one (the US)
    // when the country was theirs.
    const int country = std::atoi(ReadSetting("user_country").c_str());
    if (language.country) {
      WriteSetting("user_country", std::to_string(language.country));
    } else if (country == 23 || country == 42) {
      WriteSetting("user_country", "103");
    }
    g_texts = kTexts[g.language];
    Check();
  } else if (row == Row::kNetwork) {
    const int n = int(g.adapters.size()) + 1;
    g.network = (g.network + delta + n) % n;
    WriteSetting("net_lan_ip",
                 g.network ? Literal(g.adapters[g.network - 1].ip) : std::string("''"));
  } else if (row == Row::kVolumetric) {
    g.volumetric = !g.volumetric;
    WriteSetting("pgr4_native_volumetric_effects", g.volumetric ? "true" : "false");
    // Turned on: the game's option on too (Tazz: "l'option est là et activée par défaut"); the
    // player may turn it off in the game's GRAPHICS menu.
    if (g.volumetric) WriteSetting("pgr4_native_volumetric", "true");
  } else if (row == Row::kMultithread) {
    g.multithread = !g.multithread;
    WriteSetting("pgr4_native_draw_encode_thread", g.multithread ? "true" : "false");
  }
}

HANDLE g_precompile = nullptr;  // pgr4.exe compiling the shaders (PollPrecompile)
bool g_show_precompile = false;  // --render's precompile look (no process there; 24/11/2026)

bool Launch(bool precompile) {
  const fs::path exe = g_dir / "pgr4.exe";
  // The folders on the command line too (pgr4.toml has them as well).
  auto arg = [](const wchar_t* name, std::wstring value) {
    while (!value.empty() && (value.back() == L'\\' || value.back() == L'/')) value.pop_back();
    return value.empty() ? std::wstring() : std::wstring(L" --") + name + L"=\"" + value + L"\"";
  };
  std::wstring command = L"\"" + exe.wstring() + L"\"" + arg(L"game_data_root", g.game_dir) +
                         arg(L"update_data_root", g.update_dir) +
                         arg(L"content_root", g.content_dir) + arg(L"dlc_root", g.dlc_dir) +
                         L" --pgr4_launcher=true";  // pgr4.exe starts only from here (15/11/2026)
  STARTUPINFOW si = {sizeof(si)};
  if (precompile) {
    command += L" --pgr4_native_precompile=true --window_hidden=true";
    si.dwFlags = STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
  }
  PROCESS_INFORMATION pi = {};
  if (!CreateProcessW(exe.c_str(), command.data(), nullptr, nullptr, FALSE, 0, nullptr,
                      g_dir.c_str(), &si, &pi)) {
    return false;
  }
  if (precompile) {
    CloseHandle(pi.hThread);
    g_precompile = pi.hProcess;
    return true;
  }
  // The game may take the foreground from us (it brings its window to the front once made).
  AllowSetForegroundWindow(pi.dwProcessId);
  CloseHandle(pi.hThread);
  CloseHandle(pi.hProcess);
  return true;
}

// ---------------------------------------------------------------------------------------------
// Shader precompile (31/10/2026): before the game, every pipeline the game recorded (its
// Documents\pgr4\cache\pgr4-native* folders, one per draw resolution scale) compiled for the
// scale in use by pgr4.exe --pgr4_native_precompile, which then exits; a bar shows its progress.
// At each start (Tazz's choice: checked by the game itself, hidden): the game looks each one up in
// its library and compiles those missing; a bar shows its progress.

fs::path CacheDir() {
  // Local change (29/12/2026): the folder cache_root names, "cache" being the one beside pgr4.exe; the usual one
  // when it cannot be made. As the game does (rex_app.cpp).
  if (const std::wstring root = Widen(ReadSetting("cache_root")); !root.empty()) {
    const fs::path dir = g_dir / root;
    std::error_code ec;
    fs::create_directories(dir, ec);
    if (fs::is_directory(dir, ec)) return dir;
  }
  // The game's own folder when the toml names another (user_data_root: the development build's).
  if (const std::string root = ReadSetting("user_data_root"); !root.empty())
    return fs::path(root) / "cache";
  wchar_t* docs = nullptr;
  fs::path dir;
  if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, 0, nullptr, &docs))) {
    dir = fs::path(docs) / "pgr4" / "cache";
    CoTaskMemFree(docs);
  }
  return dir;
}

fs::path ScaleDir() {
  const int scale =
      std::clamp(std::atoi(ReadSetting("pgr4_native_resolution_scale").c_str()), 1, 4);
  return CacheDir() / (scale > 1 ? "pgr4-native-scale" + std::to_string(scale) : "pgr4-native");
}

// The distinct pipelines recorded in every scale's pipelines.bin (the game imports the others'),
// as the FNV-1a of each record's hashes, modifications and key (as compiled.txt has them):
// header (P4PS, format, key size, key version, session), then records: 'S' type hash dwords ucode,
// 'P' 32 bytes of hashes, the key and the session, 'T' hash session.
std::unordered_set<uint64_t> RecordedPipelines() {
  std::unordered_set<uint64_t> records;
  std::error_code ec;
  // The base list shipped beside the launcher (every city's), then the player's own.
  std::vector<fs::path> files = {g_dir / "pipelines_base.bin"};
  for (const auto& entry : fs::directory_iterator(CacheDir(), ec))
    if (entry.is_directory(ec) && entry.path().filename().native().rfind(L"pgr4-native", 0) == 0)
      files.push_back(entry.path() / "pipelines.bin");
  for (const fs::path& file : files) {
    std::ifstream in(file, std::ios::binary);
    const std::string data((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (data.size() < 20 || data.compare(0, 4, "P4PS") != 0) continue;
    uint32_t key_size = 0;
    std::memcpy(&key_size, data.data() + 8, 4);
    size_t pos = 20;
    while (pos + 4 <= data.size()) {
      uint32_t tag;
      std::memcpy(&tag, data.data() + pos, 4);
      pos += 4;
      if (tag == 'S') {
        if (pos + 16 > data.size()) break;
        uint32_t dwords;
        std::memcpy(&dwords, data.data() + pos + 12, 4);
        pos += 16 + size_t(dwords) * 4;
      } else if (tag == 'P') {
        if (pos + 36 + key_size > data.size()) break;
        uint64_t h = 0xCBF29CE484222325ull;
        for (size_t i = 0; i < 32 + key_size; ++i) {
          h ^= uint8_t(data[pos + i]);
          h *= 0x100000001B3ull;
        }
        records.insert(h);
        pos += 36 + key_size;
      } else if (tag == 'T') {
        pos += 12;
      } else {
        break;
      }
    }
  }
  return records;
}

size_t g_precompile_done = 0, g_precompile_total = 0;

bool Launch(bool precompile);
extern std::unique_ptr<pgr4::wheel::Wheels> g_wheels;  // the wheels plugged (InitWheels)
extern bool g_sdl;  // SDL started (InitPads)
bool OwnGameRunning();
fs::path AccountFolder();

bool StartPrecompile() {
  std::error_code ec;
  fs::remove(ScaleDir() / "precompile_progress.txt", ec);
  g_precompile_done = 0;
  g_precompile_total = 0;  // unknown until the game reports it (ENHANCED REFLECTIONS doubles some)
  return Launch(true);
}

// Each timer tick while it runs: its progress; once it exited, the game.
void PollPrecompile(HWND hwnd) {
  if (!g_precompile) return;
  {
    std::ifstream in(ScaleDir() / "precompile_progress.txt");
    size_t done = 0, total = 0;
    if (in >> done >> total && total) {
      g_precompile_done = done;
      g_precompile_total = total;
    }
  }
  if (WaitForSingleObject(g_precompile, 0) != WAIT_OBJECT_0) return;
  DWORD code = 1;
  GetExitCodeProcess(g_precompile, &code);
  CloseHandle(g_precompile);
  g_precompile = nullptr;
  // The game even if the step failed: it compiles what it needs as it plays.
  if (Launch(false)) {
    DestroyWindow(hwnd);
  } else {
    g.message = T(kLaunchFail);
  }
}

// ---------------------------------------------------------------------------------------------
// Local change (30/12/2026, Tazz: « lancer une course (piste Michelin) dans le launcher et [...] un overlay pour
// configurer les touches et le volant »): the WHEEL row. The game itself, on the Michelin track, asks for each of the
// wheel's controls (pgr4.exe --pgr4_wheel_setup, src/pgr4_wheel_setup.cpp) and keeps them in wheels.toml beside it.
// The player's own settings and shaders, so that it is the game as they play it; its user folder apart (wheel_setup in
// the player's, gone afterwards): neither the saves nor the account are touched. The launcher hides meanwhile and
// comes back. Off: pgr4_launcher_wheel = false.
//
// No shader prepared before (Tazz, 30/12/2026: « faut procéder pour les shaders comme avec le tester mon PC »): the
// game starts at once and makes each as it is first drawn (pgr4_native_prewarm). PLAY still prepares its own.
HANDLE g_wheel_game = nullptr;

fs::path WheelFolder() { return AccountFolder() / "wheel_setup"; }

// Its command line, after pgr4.exe's own. The keyboard plays for nobody there: the wheel alone.
std::wstring WheelArguments() {
  const auto arg = [](const wchar_t* name, std::wstring value) {
    while (!value.empty() && (value.back() == L'\\' || value.back() == L'/')) value.pop_back();
    return value.empty() ? std::wstring() : std::wstring(L" --") + name + L"=\"" + value + L"\"";
  };
  return arg(L"game_data_root", g.game_dir) + arg(L"update_data_root", g.update_dir) +
         arg(L"user_data_root", WheelFolder().wstring()) + arg(L"cache_root", CacheDir().wstring()) +
         L" --pgr4_launcher=true --pgr4_wheel_setup=true --mnk_mode=false --pgr4_native_prewarm=false";
}

void Activate(HWND hwnd, Row row);

void WheelTrack(HWND hwnd) {
  const fs::path exe = g_dir / "pgr4.exe";
  std::error_code ec;
  fs::remove_all(WheelFolder(), ec);
  fs::create_directories(WheelFolder(), ec);
  std::wstring command = L"\"" + exe.wstring() + L"\"" + WheelArguments();
  STARTUPINFOW si = {sizeof(si)};
  PROCESS_INFORMATION pi = {};
  if (!CreateProcessW(exe.c_str(), command.data(), nullptr, nullptr, FALSE, 0, nullptr, g_dir.c_str(), &si, &pi)) {
    Log(Fmt("wheel: the game does not start: error %lu", GetLastError()));
    g.message = T(kLaunchFail);
    return;
  }
  AllowSetForegroundWindow(pi.dwProcessId);
  CloseHandle(pi.hThread);
  g_wheel_game = pi.hProcess;
  Log("wheel: the Michelin track started");
  ShowWindow(hwnd, SW_HIDE);
}

// Each timer tick: the game gone, however it went, the launcher back with what was kept.
void PollWheelTrack(HWND hwnd) {
  if (!g_wheel_game || WaitForSingleObject(g_wheel_game, 0) != WAIT_OBJECT_0) return;
  DWORD code = 0;
  GetExitCodeProcess(g_wheel_game, &code);
  CloseHandle(g_wheel_game);
  g_wheel_game = nullptr;
  Log(Fmt("wheel: the game is gone (%lu)", code));
  std::error_code ec;
  fs::remove_all(WheelFolder(), ec);
  if (g_wheels) g_wheels->ReadAgain();
  ShowWindow(hwnd, SW_SHOW);
  SetForegroundWindow(hwnd);
}

// Whether SDL has a device and takes it for nothing it knows: no gamepad (its mappings), no flight or arcade stick, no
// throttle (its lists). Not listed yet: no, it may be a gamepad.
bool SdlKnowsNot(uint16_t vendor, uint16_t product) {
  if (!g_sdl) return false;
  int count = 0;
  bool seen = false, known = false;
  SDL_JoystickID* const ids = SDL_GetJoysticks(&count);
  for (int i = 0; ids && i < count; ++i) {
    if (SDL_GetJoystickVendorForID(ids[i]) != vendor || SDL_GetJoystickProductForID(ids[i]) != product) continue;
    seen = true;
    known |= SDL_IsGamepad(ids[i]) || SDL_GetJoystickTypeForID(ids[i]) != SDL_JOYSTICK_TYPE_UNKNOWN;
  }
  SDL_free(ids);
  return seen && !known;
}

// The wheel plugged, the one that is set first, and whether it is: by the setting the row's questions made, not by what
// its driver says of it. Without any, a device that nothing says is a wheel, and that nothing says is something else:
// its row is there for the player to set it (Tazz, 30/12/2026: « oui, corrige » the wheels the launcher does not
// recognise), but PLAY does not ask about it (WheelFirst).
std::pair<pgr4::wheel::WheelPtr, bool> WheelPlugged() {
  if (!g_wheels) return {};
  const auto plugged = g_wheels->Plugged();
  for (const auto& w : plugged)
    if (pgr4::wheel::Whole(g_wheels->Kept(*w))) return {w, true};
  if (!plugged.empty()) return {plugged.front(), false};
  for (const auto& w : g_wheels->Others())
    if (SdlKnowsNot(w->vendor, w->product)) return {w, false};
  return {};
}

// Local change (30/12/2026, Tazz: « quand on valide dessus faut que le launcher demande une confirmation avant de
// lancer le circuit de test », « si un volant est détecté mais pas configuré, quand on fait jouer, avant toute chose
// on doit proposer de le configurer »): a question alone in the middle, as the shaders' step. A sets the wheel, B
// gives up; at PLAY, Y plays without setting it.
enum class WheelAsk { kNone, kTrack, kPlay };
WheelAsk g_wheel_ask = WheelAsk::kNone;
uint32_t g_wheel_told = 0;      // the model PLAY was asked about and answered to go without
bool g_wheel_play_asks = true;  // not for --autostart: the game itself starts again

void OpenWheel() {
  g.message.clear();
  if (g_precompile || g_wheel_game || !WheelPlugged().first) return;
  if (!Ready()) {
    g.message = T(kPlayBlocked);
  } else if (OwnGameRunning()) {
    g.message = T(kWheelGameRuns);
  } else {
    g_wheel_ask = WheelAsk::kTrack;
  }
}

// PLAY, before anything else: whether it waits for an answer.
bool WheelFirst() {
  if (!g_wheel_offered || !g_wheel_play_asks || g_wheel_game) return false;
  const auto [wheel, set] = WheelPlugged();
  if (!wheel || set || wheel->unknown || wheel->Model() == g_wheel_told) return false;
  Log("wheel: PLAY asks first: not set: " + wheel->name);
  g_wheel_ask = WheelAsk::kPlay;
  return true;
}

void WheelAnswer(HWND hwnd, wchar_t letter) {
  const WheelAsk asked = g_wheel_ask;
  if (letter != L'A' && letter != L'B' && (letter != L'Y' || asked != WheelAsk::kPlay)) return;
  g_wheel_ask = WheelAsk::kNone;
  const auto wheel = WheelPlugged().first;
  if (letter == L'B' || !wheel) return;
  if (letter == L'Y') {
    g_wheel_told = wheel->Model();
    Log("wheel: played without setting it");
    Activate(hwnd, Row::kPlay);
  } else if (OwnGameRunning()) {
    g.message = T(kWheelGameRuns);
  } else {
    WheelTrack(hwnd);
  }
}

// Each timer tick: a wheel plugged or taken away: its row, and the question about it.
void CheckWheel() {
  const bool there = g_wheel_offered && WheelPlugged().first;
  if (!there) g_wheel_ask = WheelAsk::kNone;
  if (there == g_wheel_plugged) return;
  g_wheel_plugged = there;
  BuildRows();
}

std::wstring WheelValue() {
  const auto [wheel, set] = WheelPlugged();
  if (!wheel) return {};
  return (set ? std::wstring() : std::wstring(T(kWheelToSet)) + L" - ") + Widen(wheel->name);
}

// ---------------------------------------------------------------------------------------------
// Local change (10/12/2026, Tazz: « un onglet keyboard input dans le launcher où on peut remapper
// les touches, et bien sûr activer le clavier en release »): the KEYBOARD page.
//
// How the game takes the keyboard (rexglue-sdk src/input/mnk/mnk_input_driver.cpp): with mnk_mode
// on, a device of its own, synthetic, never taking a controller's ordinal (input_system.cpp
// RefreshDevices); local change (10/12/2026): the player mnk_player says, alone, the controllers
// taking the others in their order (device_assignment.cpp SlotAssignment); never vibrated
// (SetState: pads only). Each button's keys:
// keybind_<button>, alternatives split by commas, each with "Shift+", "Ctrl+" or "Alt+" before it
// or not (held exactly: TakeModifiers, LiveModifiers), a key by its name in the SDK's table
// (src/ui/keybinds.cpp kKeyNames, ParseVirtualKey), read again at each frame (PadBinds). A key is
// taken by its place on the keyboard, not by its letter: SDL's scancode (window_sdl.cpp ->
// ui/sdl_virtual_key.cpp TranslateSDLScancode), named after a US keyboard's key at that place.

struct KeyButton {
  const char* key;       // keybind_<key>
  const char* defaults;  // the SDK's default (mnk_input_driver.cpp, its REXCVAR_DEFINE_STRING)
};
// Two columns: the 13 buttons, then the sticks and the d-pad. Local change (01/01/2027, Tazz: « il manque
// guide pour le clavier dans le launcher »): the guide button, which opens the game's ONLINE MENU; empty in
// the SDK, its key is the game's own (src/pgr4_profile.cpp, Pgr4LogKeyboard; pressed: src/pgr4_wheel_menus.cpp).
constexpr int kKeyButtonCount = 25, kKeyRows = 13, kKeyGuide = 10;
constexpr KeyButton kKeyButtons[kKeyButtonCount] = {
    {"a", "Semicolon,Space"},
    {"b", "Quote,Backspace"},
    {"x", "L"},
    {"y", "P"},
    {"left_shoulder", "1"},
    {"right_shoulder", "3"},
    {"left_trigger", "Q,I"},
    {"right_trigger", "E,O"},
    {"back", "Z,Tab"},
    {"start", "X,Return"},
    {"guide", "G"},
    {"lstick_press", "F"},
    {"rstick_press", "K"},
    {"lstick_up", "W"},
    {"lstick_down", "S"},
    {"lstick_left", "A"},
    {"lstick_right", "D"},
    {"rstick_up", "Up"},
    {"rstick_down", "Down"},
    {"rstick_left", "Left"},
    {"rstick_right", "Right"},
    {"dpad_up", "Shift+Up"},
    {"dpad_down", "Shift+Down"},
    {"dpad_left", "Shift+Left"},
    {"dpad_right", "Shift+Right"},
};

// A key's name for the game from its place: Windows' scan code (WM_KEYDOWN's lParam bits 16-22,
// 0x80 added for an extended key, bit 24) as SDL takes it (SDL_windowsevents.c
// WindowsScanCodeToSDLScanCode: its table events/scancodes_windows.h), then the SDK's key
// (TranslateSDLScancode) and its name (kKeyNames, the first one for a key in the file). Made from
// those three files, nothing added; nullptr: a key the game does not take.
constexpr const char* kScanNames[256] = {
    nullptr, "Escape", "1", "2", "3", "4", "5", "6",  // 0x00
    "7", "8", "9", "0", "Minus", "Plus", "Backspace", "Tab",  // 0x08
    "Q", "W", "E", "R", "T", "Y", "U", "I",  // 0x10
    "O", "P", "LBracket", "RBracket", "Return", "Control", "A", "S",  // 0x18
    "D", "F", "G", "H", "J", "K", "L", "Semicolon",  // 0x20
    "Quote", "Backtick", "Shift", "Backslash", "Z", "X", "C", "V",  // 0x28
    "B", "N", "M", "Comma", "Period", "Slash", "Shift", "NumpadStar",  // 0x30
    "Alt", "Space", "CapsLock", "F1", "F2", "F3", "F4", "F5",  // 0x38
    "F6", "F7", "F8", "F9", "F10", "NumLock", "ScrollLock", "Numpad7",  // 0x40
    "Numpad8", "Numpad9", "NumpadMinus", "Numpad4", "Numpad5", "Numpad6", "NumpadPlus", "Numpad1",  // 0x48
    "Numpad2", "Numpad3", "Numpad0", nullptr, nullptr, nullptr, nullptr, "F11",  // 0x50
    "F12", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,  // 0x58
    nullptr, nullptr, nullptr, nullptr, "F13", "F14", "F15", "F16",  // 0x60
    "F17", "F18", "F19", "F20", "F21", "F22", "F23", nullptr,  // 0x68
    nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, "F24", nullptr,  // 0x70
    nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,  // 0x78
    nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,  // 0x80
    nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,  // 0x88
    nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,  // 0x90
    nullptr, nullptr, nullptr, nullptr, "Return", "Control", nullptr, nullptr,  // 0x98
    nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,  // 0xa0
    nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,  // 0xa8
    nullptr, nullptr, nullptr, nullptr, nullptr, "NumpadSlash", nullptr, "PrintScreen",  // 0xb0
    "Alt", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,  // 0xb8
    nullptr, nullptr, nullptr, nullptr, nullptr, "NumLock", "Pause", "Home",  // 0xc0
    "Up", "PageUp", nullptr, "Left", nullptr, "Right", nullptr, "End",  // 0xc8
    "Down", "PageDown", "Insert", "Delete", nullptr, nullptr, nullptr, nullptr,  // 0xd0
    nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,  // 0xd8
    nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,  // 0xe0
    nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,  // 0xe8
    nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,  // 0xf0
    nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr,  // 0xf8
};

bool g_keys_page = false;
// The selected item: row 0 the keyboard (columns 0-1) and the default keys (2-3); rows 1 to 13 a
// button's two keys, on the left (columns 0-1: kKeyButtons 0-12) and on the right (2-3: 13-24, the last row none).
int g_key_row = 0, g_key_col = 0;
bool g_key_capture = false;  // the selected key awaits the new one
// Local change (10/12/2026, Tazz: « aller sur les boutons en bas garde le hover dans les touches à
// configurer »): the mouse moved off the page's items: none shown selected (DrawKeys), A and X do
// nothing, until the mouse is on one again or the controller's or the keyboard's arrows bring the
// selection back where it was.
bool g_key_none = false;
// Local change (10/12/2026, Tazz: « touches par défaut doit demander une confirmation »): the
// default keys asked for, waiting for VALIDER (Enter) or ANNULER (Escape, a click elsewhere).
bool g_defaults_confirm = false;
std::string g_keys[kKeyButtonCount][2];  // each button's keys, as keybind_ writes them

int KeyButtonOf(int row, int col) {
  const int i = row < 1 ? -1 : row - 1 + (col >= 2 ? kKeyRows : 0);
  return i < kKeyButtonCount ? i : -1;
}

// The first two keys of a keybind_ value.
void ParseKeys(const std::string& value, std::string (&keys)[2]) {
  keys[0].clear();
  keys[1].clear();
  int n = 0;
  size_t pos = 0;
  while (n < 2) {
    const size_t comma = value.find(',', pos);
    std::string token = value.substr(pos, comma == std::string::npos ? std::string::npos : comma - pos);
    const size_t first = token.find_first_not_of(' ');
    token = first == std::string::npos ? std::string()
                                       : token.substr(first, token.find_last_not_of(' ') - first + 1);
    if (!token.empty()) keys[n++] = token;
    if (comma == std::string::npos) break;
    pos = comma + 1;
  }
}

void LoadKeys() {
  for (int i = 0; i < kKeyButtonCount; ++i) {
    std::string value;
    if (!FindSetting(std::string("keybind_") + kKeyButtons[i].key, value))
      value = kKeyButtons[i].defaults;  // as the game, without the line
    ParseKeys(value, g_keys[i]);
  }
  // Local change (01/01/2027): a pgr4.toml from before the guide's key: none when the player gave its default to
  // another button, as the game has it.
  if (std::string value; !FindSetting(std::string("keybind_") + kKeyButtons[kKeyGuide].key, value))
    for (int i = 0; i < kKeyButtonCount; ++i)
      for (const std::string& key : g_keys[i])
        if (i != kKeyGuide && key == kKeyButtons[kKeyGuide].defaults) g_keys[kKeyGuide][0].clear();
}

void SaveKeys(int i) {
  std::string value;
  for (const std::string& key : g_keys[i]) {
    if (key.empty()) continue;
    if (!value.empty()) value += ',';
    value += key;
  }
  WriteSetting(std::string("keybind_") + kKeyButtons[i].key, "\"" + value + "\"");
}

// A key's modifiers (TakeModifiers' names) and its name.
struct KeyParts {
  bool shift = false, ctrl = false, alt = false;
  std::string key;
};

KeyParts SplitKey(const std::string& token) {
  KeyParts parts;
  std::string_view t = token;
  for (;;) {
    const size_t plus = t.find('+');
    if (plus == std::string_view::npos || plus == 0) break;
    const std::string_view head = t.substr(0, plus);
    if (head == "Shift") {
      parts.shift = true;
    } else if (head == "Ctrl" || head == "Control") {
      parts.ctrl = true;
    } else if (head == "Alt") {
      parts.alt = true;
    } else {
      break;
    }
    t.remove_prefix(plus + 1);
  }
  parts.key = std::string(t);
  return parts;
}

std::string JoinKey(const KeyParts& parts) {
  return std::string(parts.shift ? "Shift+" : "") + (parts.ctrl ? "Ctrl+" : "") +
         (parts.alt ? "Alt+" : "") + parts.key;
}

// A name's place (kScanNames' index), -1 for none.
int KeyIndex(const std::string& name) {
  for (int i = 0; i < 256; ++i)
    if (kScanNames[i] && name == kScanNames[i]) return i;
  return -1;
}

// The key at that place as the player's own keyboard names it (Windows, its layout: a French
// keyboard's Z for the game's W).
std::wstring KeyCapLabel(int index) {
  LONG lparam = LONG(index & 0x7F) << 16;
  if (index & 0x80) lparam |= 1 << 24;
  if (index == 0xC6) lparam = 0x45 << 16;  // Pause: SDL's 0xE046 for its scan code 0x45
  wchar_t name[64] = {};
  if (GetKeyNameTextW(lparam, name, 64) <= 0) return Widen(kScanNames[index]);
  CharUpperW(name);
  return name;
}

std::wstring KeyLabel(const std::string& token) {
  const KeyParts parts = SplitKey(token);
  std::wstring label;
  if (parts.shift) label += KeyCapLabel(0x2A) + L"+";
  if (parts.ctrl) label += KeyCapLabel(0x1D) + L"+";
  if (parts.alt) label += KeyCapLabel(0x38) + L"+";
  const int index = KeyIndex(parts.key);
  return label + (index >= 0 ? KeyCapLabel(index) : Widen(parts.key));
}

// The keys the game itself takes in a release: F2 (bind_original_look, pgr4-native renderer.cpp),
// F5 (the free camera, pgr4_freecam.cpp), the console's (bind_console "Backtick", the SDK's
// rex_app.cpp), and Alt+F4 (Windows closes the game).
bool KeyTaken(const KeyParts& parts) {
  return parts.key == "F2" || parts.key == "F5" || parts.key == "Backtick" ||
         (parts.alt && parts.key == "F4");
}

// The same key on another button too (both pressed by it), or a name the game does not know.
bool KeyFaulty(const std::string& token) {
  const KeyParts parts = SplitKey(token);
  if (KeyIndex(parts.key) < 0) return true;
  const std::string key = JoinKey(parts);
  int count = 0;
  for (const auto& keys : g_keys)
    for (const std::string& other : keys)
      if (!other.empty() && JoinKey(SplitKey(other)) == key) ++count;
  return count > 1;
}

void OpenKeys() {
  g_key_none = false;  // local change (10/12/2026)
  g_defaults_confirm = false;
  LoadKeys();
  g_keys_page = true;
  g_key_row = 0;
  g_key_col = 0;
  g_key_capture = false;
  g.message.clear();
}

void CloseKeys() {
  g_menu_none = false;  // local change (10/12/2026)
  g_defaults_confirm = false;
  g_keys_page = false;
  g_key_capture = false;
  g.message.clear();
}

void KeysMove(int rows, int cols) {
  g.message.clear();
  if (g_key_none) {  // local change (10/12/2026): the selection back where it was
    g_key_none = false;
    return;
  }
  // Local change (10/12/2026, Tazz: arrows « comme sur la page principale »): left and right
  // change the keyboard's choice, as the menu's spinners do (the default keys: from the buttons
  // under them, up).
  if (rows == 0 && cols && g_key_row == 0 && g_key_col < 2) {
    KeyboardStep(cols > 0 ? 1 : -1);
    return;
  }
  g_key_row = (g_key_row + rows + kKeyRows + 1) % (kKeyRows + 1);
  if (g_key_row == 0 && cols) {
    g_key_col = cols > 0 ? 2 : 0;  // two items on the first row
  } else {
    g_key_col = std::clamp(g_key_col + cols, 0, 3);
  }
  // Local change (01/01/2027): nothing at the right of the left column's last row.
  if (g_key_row > 0 && KeyButtonOf(g_key_row, g_key_col) < 0) {
    if (cols) g_key_col = 1;
    else g_key_row = rows > 0 ? 0 : g_key_row - 1;
  }
}

void KeysActivate() {
  g.message.clear();
  if (g_key_none) {  // local change (10/12/2026): the selection back first
    g_key_none = false;
    return;
  }
  if (g_key_row == 0 && g_key_col < 2) {
    KeyboardStep(1);
  } else if (g_key_row == 0) {
    g_defaults_confirm = true;  // local change (10/12/2026): asked first (KeysResetDefaults)
  } else {
    g_key_capture = true;
  }
}

// Local change (10/12/2026): the default keys, confirmed: every button's keys as the SDK's.
void KeysResetDefaults() {
  g_defaults_confirm = false;
  g.message.clear();
  for (int i = 0; i < kKeyButtonCount; ++i) {
    ParseKeys(kKeyButtons[i].defaults, g_keys[i]);
    SaveKeys(i);
  }
}

void KeysErase() {
  if (g_key_none) {  // local change (10/12/2026): the selection back first
    g_key_none = false;
    return;
  }
  const int i = KeyButtonOf(g_key_row, g_key_col);
  if (i < 0) return;
  g.message.clear();
  g_keys[i][g_key_col & 1].clear();
  SaveKeys(i);
}

// The new key for the selected one: WM_KEYDOWN's (or WM_SYSKEYDOWN's) lParam, the modifiers held
// with it.
void CaptureKey(LPARAM lparam) {
  g_key_capture = false;
  const int scan = int((lparam >> 16) & 0x7F);  // SDL drops the high bit too
  const bool extended = ((lparam >> 24) & 1) != 0;
  int index = scan | (extended ? 0x80 : 0);
  if (!extended && scan == 0x45) index = 0xC6;  // Pause (SDL: 0xE046)
  const char* name = scan ? kScanNames[index] : nullptr;
  if (!name) {
    g.message = T(kKeyUnusable);
    return;
  }
  KeyParts parts;
  parts.shift = GetKeyState(VK_SHIFT) < 0;
  parts.ctrl = GetKeyState(VK_CONTROL) < 0;
  parts.alt = GetKeyState(VK_MENU) < 0;
  parts.key = name;
  if (KeyTaken(parts)) {
    g.message = T(kKeyTaken);
    return;
  }
  const int i = KeyButtonOf(g_key_row, g_key_col);
  if (i < 0) return;
  g_keys[i][g_key_col & 1] = JoinKey(parts);
  SaveKeys(i);
}

// ---------------------------------------------------------------------------------------------
// Local change (28/12/2026, Tazz: « je veux ajouter un menu option où dedans on mettra les options
// graphiques du jeu et le multithreading »): the OPTIONS page, the rows he chose in his order, the
// multithreaded rendering after them. They are the settings of pgr4.toml the game's DISPLAY and
// GRAPHICS pages change too (src/pgr4_menu.cpp: CurrentValues, RowsFor, ApplyPage), with the same
// choices and the same rules, read again each time the page opens. A setting is written only when its
// row is changed: one its row cannot show exactly (another screen's mode or rate, a value set by hand)
// shows as the nearest and stays. Off: pgr4_launcher_options = false, the menu's VOLUMETRIC EFFECTS and
// MULTITHREADED RENDERING rows back.
enum class Option {
  kWindow, kScreen, kScale, kAa, kQuality, kFrameGen, kAspect, kFps, kVsync, kHd,
  kEffects, kDetails, kCrowd, kFlare, kVolumetric, kAo, kAniso, kBlur, kMultithread
};
constexpr int kOptionCount = 19, kOptionColumn = 10;  // two columns, down the first then the second

bool g_options_page = false;
int g_option = 0;
bool g_option_none = false;  // the mouse off the rows, as g_menu_none

struct ScreenMode {
  int width = 0, height = 0;
  bool operator==(const ScreenMode&) const = default;
};
struct FpsChoice {
  int interval = 1, limit = 0;  // limit 0: the screen's rate over interval
  bool operator==(const FpsChoice&) const = default;
};
struct Options {
  // As the game will start; what the player asked for on each of the two rows is kept apart, one
  // changing the other (ApplyScreen).
  int window = 1, window_asked = 1;  // 0 windowed, 1 borderless, 2 fullscreen
  ScreenMode screen, screen_asked;
  ScreenMode desktop;
  std::vector<ScreenMode> modes;
  int hz = 60;
  std::vector<FpsChoice> rates;
  FpsChoice rate;
  int scale = 1, height = 0, details = 0, flare = 0, anisotropy = 1;
  bool hd_pack = true;  // the HD textures' pack is there (hd_pack.h)
  // Each upscaler its own quality and frame generation, by its kind (kAa's): 0 MSAA, 1 DLSS, 2 FSR,
  // 3 XeSS (src/pgr4_menu.cpp Values).
  int aa = 0, msaa = 2;
  std::string mode[4];
  bool frame_gen[4] = {};
  int frames[4] = {1, 1, 1, 1};  // generated between two drawn ones
  bool vsync = false, hd = true, effects = true, crowd = false, volumetric = false, ao = false,
       blur = true, multithread = true;
} g_options;

// Tests: --options_test=<hz>:<width>x<height>:<its other modes, between commas>: another screen.
std::string g_options_test;

constexpr int kAspects[] = {0, 720, 800, 548, 360};  // pgr4_render_height: the screen's shape, 16:9...
constexpr int kAnisotropies[] = {1, 2, 4, 8, 16};
constexpr int kFpsLimits[] = {30, 60, 90, 120, 144, 165, 240};
constexpr int kMsaas[] = {2, 4, 8};  // Tazz: « c'est 2/4/8 »; 1 (the game's menu has it) shows as 2X, kept
// The upscalers' quality modes, right toward NATIVE as on the game's page (its "mode" row), and their names.
constexpr const char* kModes[] = {"ultra_performance", "performance", "balanced", "quality", "dlaa", "auto"};
constexpr Str kModeNames[] = {kModeUltra, kModePerformance, kModeBalanced, kModeQuality, kModeDlaa, kModeAuto};
constexpr const char* kModeKeys[] = {nullptr, "pgr4_native_dlss_mode", "pgr4_native_fsr_mode",
                                     "pgr4_native_xess_mode"};
constexpr const char* kFrameGenKeys[] = {nullptr, "pgr4_native_dlss_fg", "pgr4_native_frame_generation",
                                         "pgr4_native_xess_fg"};
constexpr const char* kFramesKeys[] = {nullptr, "pgr4_native_dlss_fg_frames", nullptr,
                                       "pgr4_native_xess_fg_frames"};

bool ReadBool(const char* key, bool missing) {
  std::string value;
  if (!FindSetting(key, value)) return missing;
  return value == "true" || value == "1";
}
int ReadInt(const char* key, int missing) {
  std::string value;
  return FindSetting(key, value) && !value.empty() ? std::atoi(value.c_str()) : missing;
}
void WriteOption(const char* key, const std::string& value) {
  WriteSetting(key, value);
  Log(Fmt("options: %s = %s", key, value.c_str()));
}
void WriteOption(const char* key, bool value) { WriteOption(key, std::string(value ? "true" : "false")); }

// The screen the game opens on, its name for Windows: `monitor`'s (rexglue-sdk src/ui/window_sdl.cpp
// CenterOnConfiguredDisplay: 1 the main one, then the others as Windows lists them, SDL's order), the
// main one without it or past the last.
std::wstring GameScreen() {
  struct Search {
    int wanted, others = 0;
    std::wstring main, other;
  } search{ReadInt("monitor", 0)};
  EnumDisplayMonitors(nullptr, nullptr, [](HMONITOR monitor, HDC, LPRECT, LPARAM data) -> BOOL {
    Search& search = *reinterpret_cast<Search*>(data);
    MONITORINFOEXW info = {};
    info.cbSize = sizeof(info);
    if (!GetMonitorInfoW(monitor, &info)) return TRUE;
    if (info.dwFlags & MONITORINFOF_PRIMARY) {
      search.main = info.szDevice;
    } else if (++search.others + 1 == search.wanted) {
      search.other = info.szDevice;
    }
    return TRUE;
  }, LPARAM(&search));
  return search.other.empty() ? search.main : search.other;
}

// Its resolutions and its rate, as the game's DISPLAY page lists them (pgr4_menu.cpp ScreenModes,
// ScreenHz): at least 1280x720 and wider than high, the ten largest, the desktop's among them.
void FindScreenModes() {
  Options& o = g_options;
  o.modes.clear();
  o.desktop = {1920, 1080};
  o.hz = 60;
  const auto add = [](ScreenMode m) {
    std::vector<ScreenMode>& modes = g_options.modes;
    if (m.width >= 1280 && m.height >= 720 && m.width > m.height &&
        std::find(modes.begin(), modes.end(), m) == modes.end())
      modes.push_back(m);
  };
  int hz = 0;
  if (!g_options_test.empty()) {
    ScreenMode m;
    int read = 0;
    const char* text = g_options_test.c_str();
    if (sscanf_s(text, "%d:%dx%d%n", &hz, &m.width, &m.height, &read) == 3) o.desktop = m;
    for (text += read; *text && sscanf_s(text + 1, "%dx%d%n", &m.width, &m.height, &read) == 2;
         text += 1 + read)
      add(m);
  } else {
    const std::wstring screen = GameScreen();
    DEVMODEW mode = {};
    mode.dmSize = sizeof(mode);
    for (DWORD i = 0; EnumDisplaySettingsW(screen.c_str(), i, &mode); ++i)
      add({int(mode.dmPelsWidth), int(mode.dmPelsHeight)});
    if (EnumDisplaySettingsW(screen.c_str(), ENUM_REGISTRY_SETTINGS, &mode) && mode.dmPelsWidth)
      o.desktop = {int(mode.dmPelsWidth), int(mode.dmPelsHeight)};
    if (EnumDisplaySettingsW(screen.c_str(), ENUM_CURRENT_SETTINGS, &mode))
      hz = int(mode.dmDisplayFrequency);
  }
  if (std::find(o.modes.begin(), o.modes.end(), o.desktop) == o.modes.end())
    o.modes.push_back(o.desktop);
  std::sort(o.modes.begin(), o.modes.end(), [](const ScreenMode& a, const ScreenMode& b) {
    return a.width * a.height != b.width * b.height ? a.width * a.height < b.width * b.height
                                                    : a.width < b.width;
  });
  while (o.modes.size() > 10)
    o.modes.erase(o.modes.begin() + (o.modes.front() == o.desktop ? 1 : 0));
  if (hz >= 24) o.hz = hz;
  constexpr int kRates[] = {60, 72, 75, 90, 100, 120, 144, 165, 170, 175, 180, 200, 240, 280, 360};
  for (int rate : kRates)
    if (o.hz + 1 == rate) {
      o.hz = rate;
      break;
    }
}

int FpsRate(const FpsChoice& c) {
  return c.limit ? c.limit : (g_options.hz + c.interval / 2) / c.interval;
}

// The frame rates, as the game's (FpsChoices): the screen's over 1 to 4 (30 at least), and the fixed
// limits under it not within 5 % of one of those; ten at most.
void FindFpsChoices() {
  const int hz = g_options.hz;
  std::vector<FpsChoice>& choices = g_options.rates;
  choices.clear();
  for (int n = 4; n >= 1; --n)
    if (n == 1 || hz / n >= 30) choices.push_back({n, 0});
  const size_t fractions = choices.size();
  for (int limit : kFpsLimits) {
    bool close = limit >= hz;
    for (size_t i = 0; i < fractions; ++i)
      close |= std::abs(FpsRate(choices[i]) - limit) * 20 <= limit;
    if (!close) choices.push_back({1, limit});
  }
  while (choices.size() > 10) choices.erase(choices.begin() + fractions);
  std::stable_sort(choices.begin(), choices.end(), [](const FpsChoice& a, const FpsChoice& b) {
    return FpsRate(a) < FpsRate(b);
  });
}

// Until the first launch the game picks the scale from the main screen (src/pgr4_profile.cpp
// Pgr4FirstLaunchConfig, pgr4-native fidelityfx.cpp FfxSceneHeight): the smallest one at least as
// large as it. Shown here before it does.
bool FirstLaunchDone() { return ReadBool("pgr4_first_launch_done", false); }
int FirstLaunchScale() {
  DEVMODEW mode = {};
  mode.dmSize = sizeof(mode);
  int width = 1920, height = 1080;
  if (!g_options_test.empty()) {
    width = g_options.desktop.width;
    height = g_options.desktop.height;
  } else if (EnumDisplaySettingsW(nullptr, ENUM_CURRENT_SETTINGS, &mode) && mode.dmPelsWidth &&
             mode.dmPelsHeight) {
    width = int(mode.dmPelsWidth);
    height = int(mode.dmPelsHeight);
  }
  const int set = g_options.height;
  const int rows = set ? std::clamp(set, 360, 2160)
                       : std::clamp(int(std::lround(1280.0 * height / width / 2.0)) * 2, 360, 800);
  return std::clamp(std::max((height + rows - 1) / rows, (width + 1279) / 1280), 1, 4);
}

// What the graphics card can have on the ANTI-ALIASING, QUALITY and FRAME GENERATION rows. The game asks
// Streamline (pgr4-native streamline.cpp SetDevice), which the launcher does not start: the same facts are
// looked up where Streamline and the game's code take them.
struct Card {
  bool asked = false;  // the card itself: once a run
  std::wstring name;
  uint32_t vendor = 0;
  int major = 0, minor = 0;  // CUDA's compute capability: 8.9 an RTX 40, more an RTX 50 or later
  bool scheduling = true;    // Windows' hardware-accelerated GPU scheduling, which DLSS-G needs
  int intel_frames = 1;      // XeSS-FG's most
  // With the files beside the game and its settings, at each opening of the page:
  bool dlss = false, xess = false;
  bool frame_gen[4] = {};
  int frames[4] = {1, 1, 1, 1};  // the most generated between two drawn ones
} g_card;

// Tests: --card_test=<vendor, hexadecimal>:<CUDA major>.<minor>:<scheduling 0/1>:<XeSS-FG's most, 0: asked
// of its library>:<name>: another card.
std::string g_card_test;

// As the RTX 40 unlock tells one (mfg_unlock/midpoint_fix.cpp VerifyAdaAdapter): CUDA's device with the
// adapter's LUID. 0.0 without CUDA.
void CudaCapability(const LUID& luid, int& major, int& minor) {
  HMODULE cuda = LoadLibraryExW(L"nvcuda.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
  if (!cuda) return;
  const auto init = reinterpret_cast<int(WINAPI*)(unsigned)>(GetProcAddress(cuda, "cuInit"));
  const auto count_of = reinterpret_cast<int(WINAPI*)(int*)>(GetProcAddress(cuda, "cuDeviceGetCount"));
  const auto device_of = reinterpret_cast<int(WINAPI*)(int*, int)>(GetProcAddress(cuda, "cuDeviceGet"));
  const auto capability_of = reinterpret_cast<int(WINAPI*)(int*, int*, int)>(
      GetProcAddress(cuda, "cuDeviceComputeCapability"));
  const auto luid_of = reinterpret_cast<int(WINAPI*)(char*, unsigned*, int)>(
      GetProcAddress(cuda, "cuDeviceGetLuid"));
  int count = 0;
  if (init && count_of && device_of && capability_of && luid_of && init(0) == 0 && count_of(&count) == 0) {
    for (int i = 0; i < count; ++i) {
      int device = 0, a = 0, b = 0;
      LUID other = {};
      unsigned node = 0;
      if (device_of(&device, i) != 0 || capability_of(&a, &b, device) != 0 ||
          luid_of(reinterpret_cast<char*>(&other), &node, device) != 0 ||
          std::memcmp(&other, &luid, sizeof(luid)) != 0)
        continue;
      major = a;
      minor = b;
    }
  }
  FreeLibrary(cuda);
}

// Windows' "Hardware-accelerated GPU scheduling" on for the adapter; one Windows does not tell counts as on.
bool HardwareScheduling(const LUID& luid) {
  D3DKMT_OPENADAPTERFROMLUID open = {};
  open.AdapterLuid = luid;
  if (D3DKMTOpenAdapterFromLuid(&open) != 0) return true;
  D3DKMT_WDDM_2_7_CAPS caps = {};
  D3DKMT_QUERYADAPTERINFO query = {};
  query.hAdapter = open.hAdapter;
  query.Type = KMTQAITYPE_WDDM_2_7_CAPS;
  query.pPrivateDriverData = &caps;
  query.PrivateDriverDataSize = sizeof(caps);
  const bool read = D3DKMTQueryAdapterInfo(&query) == 0;
  D3DKMT_CLOSEADAPTER close = {open.hAdapter};
  D3DKMTCloseAdapter(&close);
  return !read || caps.HwSchEnabled;
}

// XeSS-FG's most generated frames on an Intel card, as the game asks it (xess.cpp QueryMaxGeneratedFrames).
int XessFrames(const LUID& luid) {
  ComPtr<IDXGIFactory4> factory;
  ComPtr<IDXGIAdapter1> adapter;
  ComPtr<ID3D12Device> device;
  if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory))) ||
      FAILED(factory->EnumAdapterByLuid(luid, IID_PPV_ARGS(&adapter))) ||
      FAILED(D3D12CreateDevice(adapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device))))
    return 1;
  // XeLL first, as the game loads them (xess.cpp LoadFg).
  HMODULE xell = LoadLibraryW((g_dir / L"libxell.dll").c_str());
  HMODULE fg = LoadLibraryW((g_dir / L"libxess_fg.dll").c_str());
  int most = 1;
  if (xell && fg) {
    const auto create = reinterpret_cast<decltype(&xefgSwapChainD3D12CreateContext)>(
        GetProcAddress(fg, "xefgSwapChainD3D12CreateContext"));
    const auto properties = reinterpret_cast<decltype(&xefgSwapChainGetProperties)>(
        GetProcAddress(fg, "xefgSwapChainGetProperties"));
    const auto destroy =
        reinterpret_cast<decltype(&xefgSwapChainDestroy)>(GetProcAddress(fg, "xefgSwapChainDestroy"));
    xefg_swapchain_handle_t context = nullptr;
    if (create && properties && destroy &&
        create(device.Get(), &context) >= XEFG_SWAPCHAIN_RESULT_SUCCESS && context) {
      xefg_swapchain_properties_t p = {};
      const xefg_swapchain_result_t r = properties(context, &p);
      if (r >= XEFG_SWAPCHAIN_RESULT_SUCCESS && p.maxSupportedInterpolations > 0)
        most = int(p.maxSupportedInterpolations);
      Log(Fmt("options: XeSS-FG: xefgSwapChainGetProperties %d, %u frame(s) at most", int(r),
              p.maxSupportedInterpolations));
      destroy(context);
    }
  }
  if (fg) FreeLibrary(fg);
  if (xell) FreeLibrary(xell);
  return most;
}

// The most frames the DLSS-G beside the game was built to generate, which the RTX 40 unlock gives an RTX 40
// (mfg_unlock.cpp PatchWrapperMaximum, its pattern, read here in the file). 1 when it is not found once.
int DlssGMost(const fs::path& file) {
  std::ifstream in(file, std::ios::binary);
  const std::string data((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  const auto* bytes = reinterpret_cast<const uint8_t*>(data.data());
  IMAGE_DOS_HEADER dos = {};
  IMAGE_NT_HEADERS64 nt = {};
  if (data.size() < sizeof(dos)) return 1;
  std::memcpy(&dos, bytes, sizeof(dos));
  if (dos.e_magic != IMAGE_DOS_SIGNATURE || dos.e_lfanew <= 0 ||
      size_t(dos.e_lfanew) + sizeof(nt) > data.size())
    return 1;
  std::memcpy(&nt, bytes + dos.e_lfanew, sizeof(nt));
  if (nt.Signature != IMAGE_NT_SIGNATURE) return 1;
  size_t at = size_t(dos.e_lfanew) + offsetof(IMAGE_NT_HEADERS64, OptionalHeader) + nt.FileHeader.SizeOfOptionalHeader;
  uint32_t most = 0;
  int found = 0;
  for (int i = 0; i < nt.FileHeader.NumberOfSections; ++i, at += sizeof(IMAGE_SECTION_HEADER)) {
    IMAGE_SECTION_HEADER section = {};
    if (at + sizeof(section) > data.size()) return 1;
    std::memcpy(&section, bytes + at, sizeof(section));
    if (!(section.Characteristics & IMAGE_SCN_MEM_EXECUTE) || section.PointerToRawData >= data.size()) continue;
    const uint8_t* begin = bytes + section.PointerToRawData;
    const size_t size = std::min<size_t>(section.SizeOfRawData, data.size() - section.PointerToRawData);
    for (size_t k = 0; k + universal_wrapper_profile::kPatternSize <= size; ++k) {
      if (!universal_wrapper_profile::Matches(begin + k, size - k)) continue;
      std::memcpy(&most, begin + k + universal_wrapper_profile::kMaximumOffset, sizeof(most));
      ++found;
    }
  }
  return found == 1 ? int(most) : 1;
}

// Whether the RTX 40 unlock takes this nvngx_dlssg.dll: its version one it knows (dlssg_provider_policy.cpp
// SupportedProviderVersionMatches).
bool DlssGUnlockable(const fs::path& file) {
  DWORD ignored = 0;
  std::vector<uint8_t> data(GetFileVersionInfoSizeW(file.c_str(), &ignored));
  VS_FIXEDFILEINFO* info = nullptr;
  UINT size = 0;
  if (data.empty() || !GetFileVersionInfoW(file.c_str(), 0, DWORD(data.size()), data.data()) ||
      !VerQueryValueW(data.data(), L"\\", reinterpret_cast<void**>(&info), &size) || !info || size < sizeof(*info))
    return false;
  return dlssg_provider_policy::IsSupportedVersion({HIWORD(info->dwFileVersionMS), LOWORD(info->dwFileVersionMS),
                                                    HIWORD(info->dwFileVersionLS)});
}

void FindCard() {
  Card& c = g_card;
  const auto there = [](std::initializer_list<const wchar_t*> files) {
    std::error_code ec;
    return std::all_of(files.begin(), files.end(),
                       [&](const wchar_t* file) { return fs::is_regular_file(g_dir / file, ec); });
  };
  c.xess = there({L"libxess.dll"});                                 // xess::SrAvailable
  c.frame_gen[3] = there({L"libxess_fg.dll", L"libxell.dll"});      // xess::FgAvailable
  if (!c.asked) {
    c.asked = true;
    c.name = g.gpu_name;
    c.vendor = g.gpu_vendor;
    const ULONGLONG start = GetTickCount64();
    if (!g_card_test.empty()) {
      int scheduling = 1, frames = 1, name = 0;
      if (sscanf_s(g_card_test.c_str(), "%x:%d.%d:%d:%d:%n", &c.vendor, &c.major, &c.minor, &scheduling, &frames,
                   &name) == 5)
        c.name = Widen(g_card_test.substr(size_t(name)));
      c.scheduling = scheduling != 0;
      c.intel_frames = frames;
    } else if (c.vendor == 0x10DE) {
      CudaCapability(g.gpu_luid, c.major, c.minor);
      c.scheduling = HardwareScheduling(g.gpu_luid);
    }
    if (c.vendor == 0x8086 && c.frame_gen[3] && (g_card_test.empty() || !c.intel_frames))
      c.intel_frames = XessFrames(g.gpu_luid);
    Log(Fmt("options: the card: %s, vendor %04X, CUDA %d.%d, hardware scheduling %d, asked in %d ms",
            Narrow(c.name).c_str(), c.vendor, c.major, c.minor, c.scheduling, int(GetTickCount64() - start)));
  }
  // DLSS: an RTX card (as the checks say it) and Streamline's files.
  const bool rtx = c.vendor == 0x10DE && c.name.find(L"RTX") != std::wstring::npos;
  c.dlss = rtx && there({L"sl.interposer.dll", L"sl.common.dll", L"sl.dlss.dll", L"nvngx_dlss.dll"});
  // Its frame generation: an RTX 40 or newer; without CUDA (a driver of another system), by the name.
  const bool unknown = c.major == 0;
  const bool rtx40 = unknown ? c.name.find(L"GeForce RTX 40") != std::wstring::npos : c.major == 8 && c.minor == 9;
  const bool newer = unknown ? c.name.find(L"GeForce RTX 50") != std::wstring::npos : c.major > 8;
  c.frame_gen[1] = c.dlss && (rtx40 || newer) && c.scheduling &&
                   there({L"sl.dlss_g.dll", L"nvngx_dlssg.dll", L"sl.reflex.dll"});
  // More than one frame: an RTX 50, or an RTX 40 with pgr4_native_dlss_mfg_unlock (mfg_unlock::Apply's
  // conditions). At most x6, as the game's row.
  const bool unlocked = rtx40 && !unknown && ReadBool("pgr4_native_dlss_mfg_unlock", true) &&
                        ReadSetting("pgr4_native_streamline_dev_dir").empty() &&
                        DlssGUnlockable(g_dir / L"nvngx_dlssg.dll");
  c.frames[1] = c.frame_gen[1] && (newer || unlocked) ? std::clamp(DlssGMost(g_dir / L"sl.dlss_g.dll"), 1, 5) : 1;
  // FSR's: with the game's frames paced (NativeRenderer::CanFsrFrameGeneration).
  c.frame_gen[2] = ReadInt("pgr4_native_frame_latency", 3) > 0;
  c.frames[3] = c.frame_gen[3] ? std::clamp(c.intel_frames, 1, 3) : 1;
  Log(Fmt("options: DLSS %d, its frame generation %d up to X%d (unlock %d); FSR's %d; XeSS %d, its %d up to X%d",
          c.dlss, c.frame_gen[1], c.frames[1] + 1, unlocked, c.frame_gen[2], c.xess, c.frame_gen[3],
          c.frames[3] + 1));
}

// The kinds the ANTI-ALIASING row offers: DLSS and XeSS where there are (pgr4_menu.cpp UpscalerKinds).
std::vector<int> AaKinds() {
  std::vector<int> kinds = {0};
  if (g_card.dlss) kinds.push_back(1);
  kinds.push_back(2);
  if (g_card.xess) kinds.push_back(3);
  return kinds;
}

// The settings as the game reads them at its start, its own defaults for those pgr4.toml lacks.
void LoadOptions() {
  Options& o = g_options;
  FindScreenModes();
  FindFpsChoices();
  o.window = !ReadBool("fullscreen", true) ? 0 : ReadBool("fullscreen_exclusive", false) ? 2 : 1;
  o.screen = o.desktop;
  ScreenMode m;
  if (sscanf_s(ReadSetting("fullscreen_resolution").c_str(), "%dx%d", &m.width, &m.height) == 2 &&
      m.width > 0 && m.height > 0)
    o.screen = m;
  o.window_asked = o.window;
  o.screen_asked = o.screen;
  o.height = ReadInt("pgr4_render_height", 0);
  o.scale = FirstLaunchDone() ? std::clamp(ReadInt("pgr4_native_resolution_scale", 1), 1, 4)
                              : FirstLaunchScale();
  // The kind in use as the game chooses it (pgr4_menu.cpp CurrentValues); the first launch puts the
  // upscaler and two of the frame generations off (Pgr4FirstLaunchConfig).
  FindCard();
  const bool done = FirstLaunchDone();
  o.aa = !done || !ReadBool("pgr4_native_upscaler", false)        ? 0
         : g_card.xess && ReadBool("pgr4_native_xess", false)     ? 3
         : g_card.dlss && ReadBool("pgr4_native_dlss", false)     ? 1
                                                                  : 2;
  o.msaa = ReadInt("pgr4_native_msaa", 2);
  for (int kind = 1; kind < 4; ++kind) {
    std::string mode;
    o.mode[kind] = FindSetting(kModeKeys[kind], mode) ? mode : "auto";
    o.frame_gen[kind] = (done || kind == 3) && ReadBool(kFrameGenKeys[kind], false);
    o.frames[kind] = kFramesKeys[kind] ? ReadInt(kFramesKeys[kind], 1) : 1;
  }
  o.rate.limit = std::max(0, ReadInt("pgr4_native_fps_limit", 0));
  o.rate.interval =
      o.rate.limit ? 1 : std::clamp(ReadInt("pgr4_native_present_interval", 1), 1, 4);
  o.vsync = ReadBool("d3d12_present_vsync", false);
  o.hd = ReadBool("pgr4_native_texture_hd", true);
  std::string pack_name;
  if (!FindSetting("pgr4_native_texture_hd_pack", pack_name)) pack_name = "textures_hd.pak";
  const pgr4::HdPack pack =
      pack_name.empty() ? pgr4::HdPack() : pgr4::FindHdPack(g_dir / Widen(pack_name));
  o.hd_pack = pack.there;
  Log(Fmt("options: the HD textures' pack: %s (%u entries, %llu bytes)", pack.state, pack.entries,
          static_cast<unsigned long long>(pack.bytes)));
  o.effects = ReadBool("pgr4_native_enhanced_reflections", true);
  o.details = std::clamp(ReadInt("pgr4_native_details", 0), 0, 3);
  o.crowd = ReadBool("pgr4_crowd_all_3d", false);
  o.flare = std::clamp(ReadInt("pgr4_native_car_flare", 0), 0, 2);
  // Two settings, one row: the launcher's, which has their shaders prepared, and the game's row.
  o.volumetric = ReadBool("pgr4_native_volumetric_effects", false) &&
                 ReadBool("pgr4_native_volumetric", false);
  o.ao = ReadBool("pgr4_native_gtao", false);
  o.anisotropy = ReadInt("pgr4_native_anisotropy", 1);
  o.blur = !ReadBool("pgr4_disable_motion_blur", false);
  o.multithread = ReadBool("pgr4_native_draw_encode_thread", true);
}

// Local change (28/12/2026): the HD textures without their pack: the row says it, with nothing to choose
// (the game's GRAPHICS page has no such row then); their setting stays as it is.
// So does FRAME GENERATION with MSAA (Tazz: « le framegen comme texture HD, désactivé quand sur MSAA »), and
// with an upscaler whose own the card cannot run.
bool OptionMissing(Option option) {
  if (option == Option::kFrameGen) return !g_options.aa || !g_card.frame_gen[g_options.aa];
  return option == Option::kHd && !g_options.hd_pack;
}
// The most frames generated with the anti-aliasing chosen: more than one, the row has the multipliers.
int MostFrames() { return g_card.frames[g_options.aa]; }
int OptionChoices(Option option) {
  if (OptionMissing(option)) return 1;
  switch (option) {
    case Option::kWindow: return 3;
    case Option::kScreen: return int(g_options.modes.size());
    case Option::kScale: return 4;
    case Option::kAa: return int(AaKinds().size());
    case Option::kQuality: return int(g_options.aa ? std::size(kModes) : std::size(kMsaas));
    case Option::kFrameGen: return MostFrames() + 1;
    case Option::kAspect: return int(std::size(kAspects));
    case Option::kFps: return int(g_options.rates.size());
    case Option::kDetails: return 4;
    case Option::kFlare: return 3;
    case Option::kAniso: return int(std::size(kAnisotropies));
    default: return 2;
  }
}

// The choice shown for a setting.
int OptionNow(Option option) {
  const Options& o = g_options;
  const auto place = [](const auto& list, const auto& value, int missing) {
    const auto at = std::find(std::begin(list), std::end(list), value);
    return at == std::end(list) ? missing : int(at - std::begin(list));
  };
  switch (option) {
    case Option::kWindow: return o.window;
    case Option::kScreen: return place(o.modes, o.screen, place(o.modes, o.desktop, 0));
    case Option::kScale: return o.scale - 1;
    case Option::kAa: return place(AaKinds(), o.aa, 0);
    case Option::kQuality:
      return o.aa ? place(kModes, o.mode[o.aa], int(std::size(kModes)) - 1) : place(kMsaas, o.msaa, 0);
    case Option::kFrameGen:
      return !OptionMissing(option) && o.frame_gen[o.aa] ? std::clamp(o.frames[o.aa], 1, MostFrames()) : 0;
    case Option::kAspect: return place(kAspects, o.height, 0);
    case Option::kFps: {
      int nearest = int(o.rates.size()) - 1;
      for (int i = 0; i < int(o.rates.size()); ++i)
        if (std::abs(FpsRate(o.rates[size_t(i)]) - FpsRate(o.rate)) <
            std::abs(FpsRate(o.rates[size_t(nearest)]) - FpsRate(o.rate)))
          nearest = i;
      return place(o.rates, o.rate, nearest);
    }
    case Option::kVsync: return o.vsync;
    case Option::kHd: return OptionMissing(option) ? 0 : o.hd;
    case Option::kEffects: return o.effects;
    case Option::kDetails: return o.details;
    case Option::kCrowd: return o.crowd;
    case Option::kFlare: return o.flare;
    case Option::kVolumetric: return o.volumetric;
    case Option::kAo: return o.ao;
    case Option::kAniso: return place(kAnisotropies, o.anisotropy, 0);
    case Option::kBlur: return o.blur;
    case Option::kMultithread: return o.multithread;
  }
  return 0;
}

std::wstring OptionLabel(Option option) {
  switch (option) {
    case Option::kWindow: return T(kWindowRow);
    case Option::kScreen: return T(kScreenRow);
    case Option::kScale: return T(kScaleRow);
    case Option::kAa: return T(kAaRow);
    case Option::kQuality: return T(kQualityRow);
    case Option::kFrameGen: return T(kFrameGenRow);
    case Option::kAspect: return T(kAspectRow);
    case Option::kFps: return T(kFpsRow);
    case Option::kVsync: return L"VSYNC";
    case Option::kHd: return T(kHdRow);
    case Option::kEffects: return T(kReflectRow);
    case Option::kDetails: return T(kDetailsRow);
    case Option::kCrowd: return T(kCrowdRow);
    case Option::kFlare: return T(kFlareRow);
    case Option::kVolumetric: return T(kVolumetric);
    case Option::kAo: return T(kAoRow);
    case Option::kAniso: return T(kAnisoRow);
    case Option::kBlur: return T(kBlurRow);
    case Option::kMultithread: return T(kMultithread);
  }
  return {};
}

Str OptionHelp(Option option) {
  constexpr Str kHelps[kOptionCount] = {
      kWindowHelp,  kScreenHelp, kScaleHelp, kAaHelp, kQualityHelp, kFrameGenHelp,
      kAspectHelp,  kFpsHelp,    kVsyncHelp, kHdHelp, kReflectHelp, kDetailsHelp,
      kCrowdHelp,   kFlareHelp,  kVolumetricHelp, kAoHelp, kAnisoHelp, kBlurHelp,
      kMultithreadHelp};
  if (option == Option::kQuality && !g_options.aa) return kMsaaHelp;
  return kHelps[int(option)];
}
// Why a row has nothing to choose (OptionMissing).
Str OptionMissingHelp(Option option) {
  if (option == Option::kHd) return kHdNoPackHelp;
  return g_options.aa == 0 ? kFgMsaaHelp : g_options.aa == 1 ? kFgCardHelp : kFgNoneHelp;
}

// A choice as the game's menus name it.
std::wstring OptionText(Option option, int i) {
  switch (option) {
    case Option::kWindow: return T(i == 0 ? kWindowed : i == 1 ? kBorderless : kFullscreen);
    case Option::kScreen: {
      const ScreenMode& m = g_options.modes[size_t(i)];
      return std::to_wstring(m.width) + L"X" + std::to_wstring(m.height);
    }
    case Option::kScale:
      return std::to_wstring(i + 1) + L"X (" + std::to_wstring(720 * (i + 1)) + L"P)";
    case Option::kAa: {
      static const wchar_t* const kKinds[] = {L"MSAA", L"NVIDIA DLSS", L"AMD FSR", L"INTEL XESS"};
      return kKinds[AaKinds()[size_t(i)]];
    }
    case Option::kQuality:
      return g_options.aa ? std::wstring(T(kModeNames[i])) : std::to_wstring(kMsaas[i]) + L"X";
    case Option::kFrameGen:
      return i && MostFrames() > 1 ? L"X" + std::to_wstring(i + 1) : std::wstring(T(i ? kSheOn : kSheOff));
    case Option::kAspect: {
      static const wchar_t* const kShapes[] = {nullptr, L"16:9", L"16:10", L"21:9", L"32:9"};
      return i ? kShapes[i] : T(kModeAuto);
    }
    case Option::kFps: return std::to_wstring(FpsRate(g_options.rates[size_t(i)]));
    case Option::kHd: return T(OptionMissing(option) ? kHdNoPack : i ? kPluralOn : kPluralOff);
    case Option::kEffects:
    case Option::kVolumetric: return T(i ? kEffectsOn : kEffectsOff);
    case Option::kDetails: {
      static const wchar_t* const kLevels[] = {L"ORIGINAL", L"HIGH", L"ULTRA", L"ULTRA+"};
      return kLevels[i];
    }
    case Option::kFlare: return T(i == 0 ? kFlareFull : i == 1 ? kFlareMedium : kFlareLight);
    case Option::kAo: return i ? std::wstring(L"GTAO") : std::wstring(T(kSheOff));
    case Option::kAniso:
      return i ? std::to_wstring(kAnisotropies[i]) + L"X" : std::wstring(T(kAnisoGame));
    case Option::kVsync:
    case Option::kCrowd: return T(i ? kSheOn : kSheOff);
    case Option::kBlur:
    case Option::kMultithread: return T(i ? kOneOn : kOneOff);
  }
  return {};
}

// The window mode and the screen's resolution, one of them just asked for, by the game's rule
// (ApplyPage): borderless is at the desktop's resolution. Another resolution chosen from it: fullscreen;
// borderless chosen: the desktop's. The page applying each step at once where the game's does it when
// it closes, the row passed through gives the other one back what the player had asked for there.
void ApplyScreen(bool by_resolution) {
  Options& o = g_options;
  int window = o.window_asked;
  ScreenMode screen = o.screen_asked;
  if (window == 1 && !(screen == o.desktop)) {
    if (by_resolution) {
      window = 2;
    } else {
      screen = o.desktop;
    }
  }
  if (!(screen == o.screen))
    WriteOption("fullscreen_resolution",
                screen == o.desktop ? std::string("\"\"")
                                    : "\"" + std::to_string(screen.width) + "x" +
                                          std::to_string(screen.height) + "\"");
  if (window != o.window) {
    WriteOption("fullscreen_exclusive", window == 2);
    WriteOption("fullscreen", window != 0);
  }
  o.window = window;
  o.screen = screen;
}

// Before the first launch, a setting that launch would write over (src/pgr4_profile.cpp
// Pgr4FirstLaunchConfig) is changed: all it sets written as it does, and done with.
void EndFirstLaunch() {
  if (FirstLaunchDone()) return;
  WriteOption("pgr4_native_resolution_scale", std::to_string(g_options.scale));
  WriteOption("pgr4_native_upscaler", false);
  WriteOption("pgr4_native_dlss_fg", false);
  WriteOption("pgr4_native_frame_generation", false);
  WriteOption("pgr4_first_launch_done", true);
}

void SetOption(Option option, int i) {
  Options& o = g_options;
  switch (option) {
    case Option::kWindow:
      o.window_asked = i;
      ApplyScreen(false);
      break;
    case Option::kScreen:
      o.screen_asked = o.modes[size_t(i)];
      ApplyScreen(true);
      break;
    case Option::kScale:
      o.scale = i + 1;
      EndFirstLaunch();
      WriteOption("pgr4_native_resolution_scale", std::to_string(o.scale));
      break;
    // These three as the game's page writes them (pgr4_menu.cpp ApplyPage): MSAA leaves the upscalers'
    // settings as they are, each upscaler keeps its own.
    case Option::kAa:
      EndFirstLaunch();
      o.aa = AaKinds()[size_t(i)];
      if (o.aa) {
        WriteOption("pgr4_native_dlss", o.aa == 1);
        WriteOption("pgr4_native_xess", o.aa == 3);
      }
      WriteOption("pgr4_native_upscaler", o.aa != 0);
      break;
    case Option::kQuality:
      if (o.aa) {
        o.mode[o.aa] = kModes[i];
        WriteOption(kModeKeys[o.aa], "\"" + o.mode[o.aa] + "\"");
      } else {
        WriteOption("pgr4_native_msaa", std::to_string(o.msaa = kMsaas[i]));
      }
      break;
    case Option::kFrameGen:
      WriteOption(kFrameGenKeys[o.aa], o.frame_gen[o.aa] = i != 0);
      if (i && MostFrames() > 1) WriteOption(kFramesKeys[o.aa], std::to_string(o.frames[o.aa] = i));
      break;
    case Option::kAspect:
      o.height = kAspects[i];
      WriteOption("pgr4_render_height", std::to_string(o.height));
      if (!FirstLaunchDone()) o.scale = FirstLaunchScale();
      break;
    case Option::kFps:
      o.rate = o.rates[size_t(i)];
      WriteOption("pgr4_native_present_interval", std::to_string(o.rate.interval));
      WriteOption("pgr4_native_fps_limit", std::to_string(o.rate.limit));
      break;
    case Option::kVsync: WriteOption("d3d12_present_vsync", o.vsync = i != 0); break;
    case Option::kHd: WriteOption("pgr4_native_texture_hd", o.hd = i != 0); break;
    case Option::kEffects:
      WriteOption("pgr4_native_enhanced_reflections", o.effects = i != 0);
      break;
    case Option::kDetails:
      WriteOption("pgr4_native_details", std::to_string(o.details = i));
      break;
    case Option::kCrowd: WriteOption("pgr4_crowd_all_3d", o.crowd = i != 0); break;
    case Option::kFlare:
      WriteOption("pgr4_native_car_flare", std::to_string(o.flare = i));
      break;
    case Option::kVolumetric:  // as the menu's row did (Step)
      WriteOption("pgr4_native_volumetric_effects", o.volumetric = i != 0);
      if (i) WriteOption("pgr4_native_volumetric", true);
      break;
    case Option::kAo: WriteOption("pgr4_native_gtao", o.ao = i != 0); break;
    case Option::kAniso:
      WriteOption("pgr4_native_anisotropy", std::to_string(o.anisotropy = kAnisotropies[i]));
      break;
    case Option::kBlur:
      o.blur = i != 0;
      WriteOption("pgr4_disable_motion_blur", !o.blur);
      break;
    case Option::kMultithread:
      WriteOption("pgr4_native_draw_encode_thread", o.multithread = i != 0);
      break;
  }
}

// Whether the game of this folder runs: it saves its settings from its own pages, over what would be
// written here meanwhile. One whose folder Windows does not tell counts.
bool OwnGameRunning() {
  const fs::path own = g_dir / "pgr4.exe";
  std::error_code missing;
  if (!fs::exists(own, missing)) return false;
  HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
  if (snap == INVALID_HANDLE_VALUE) return false;
  bool found = false;
  PROCESSENTRY32W e = {sizeof(e)};
  for (BOOL ok = Process32FirstW(snap, &e); ok && !found; ok = Process32NextW(snap, &e)) {
    if (_wcsicmp(e.szExeFile, L"pgr4.exe") != 0) continue;
    std::wstring path(32768, L'\0');
    DWORD size = DWORD(path.size());
    HANDLE process = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, e.th32ProcessID);
    const bool read = process && QueryFullProcessImageNameW(process, 0, path.data(), &size);
    if (process) CloseHandle(process);
    path.resize(read ? size : 0);
    std::error_code ec;
    found = !read || fs::equivalent(path, own, ec) || ec;
  }
  CloseHandle(snap);
  return found;
}

void OpenOptions() {
  LoadOptions();
  g_options_page = true;
  g_option = 0;
  g_option_none = false;
  g.message.clear();
  const Options& o = g_options;
  std::string shown;
  for (int i = 0; i < kOptionCount; ++i)
    shown += Fmt(" %d/%d", OptionNow(Option(i)) + 1, OptionChoices(Option(i)));
  Log(Fmt("options: opened; the screen: %dx%d at %d Hz; first launch done %d; shown:", o.desktop.width,
          o.desktop.height, o.hz, FirstLaunchDone()) + shown);
}

void CloseOptions() {
  g_options_page = false;
  g_menu_none = false;
  g.message.clear();
}

void OptionsMove(int delta) {
  g.message.clear();
  if (g_option_none) {  // the selection back where it was
    g_option_none = false;
    return;
  }
  g_option = (g_option + delta + kOptionCount) % kOptionCount;
}

void OptionStep(int delta) {
  g.message.clear();
  if (g_option_none) {
    g_option_none = false;
    return;
  }
  if (OptionMissing(Option(g_option))) return;
  if (OwnGameRunning()) {
    Log("options: the game is running, nothing changed");
    g.message = T(kOptionsGameRuns);
    g_options_said = false;
    return;
  }
  const Option option = Option(g_option);
  const int n = OptionChoices(option);
  SetOption(option, (OptionNow(option) + delta + n) % n);
}

void Activate(HWND hwnd, Row row);

// ---------------------------------------------------------------------------------------------
// Local change (27/12/2026, docs/plan_en_ligne.md, step 1, Tazz: « la connexion du joueur à son
// compte multi se fera dans le launcher (créer un compte, se connecter, etc.) »): the ONLINE
// ACCOUNT, a card under the checks and its page (X on the menu). A nickname and a password, no e-mail address
// (Tazz's choice); src/online/account.h asks Firebase and keeps the account in the player's
// folder. Player 1's alone.
//
// The page: what can be done with the account there is, then a form, one field at a time, with an
// on-screen keyboard (a controller has no other, nor a Steam Deck) which the mouse presses too; a
// real keyboard types straight into the field. The player's name too is typed in such a form (Tazz:
// « intègre notre système avec clavier pour Nom du joueur »), with or without an account. A question to the server has a thread of its own,
// never the window's; its answer is taken here (PollAccount).
//
// Off: pgr4_online = false in pgr4.toml, or no identifiers in the build (PGR4_ONLINE_IDS_DIR).

using pgr4::online::AccountReply;
using pgr4::online::AccountResult;

bool g_account_offered = false;
uint16_t g_account_test_port = 0;  // --account_test_port=<port>: tests, a server on this PC
pgr4::online::KeptAccount g_account;

enum class Form { kNone, kCreate, kSignIn, kChange, kDelete, kPlayer, kStation };
enum class Field { kName, kPassword, kOld, kNew, kAgain, kPlayer, kStation };
enum class AccountRow { kCreate, kSignIn, kChange, kSignOut, kDelete };
// The letters, their capitals, the signs.
enum class KeySet { kSmall, kCapital, kSigns };

bool g_account_page = false;
bool g_account_none = false;   // the mouse off the page's rows and keys: none selected
int g_account_row = 0;         // the page's selected row
Form g_form = Form::kNone;
int g_form_step = 0;        // the form's field being filled
std::string g_form_text[3];  // its fields', printable ASCII; a station's name in UTF-8
size_t g_form_cursor = 0;    // where the next character goes in it (FormCursor)
bool g_account_free = false;   // the nickname typed is nobody's
bool g_form_show = false;   // the password shown
bool g_account_sure = false;   // the deletion's confirmation awaited
bool g_form_swallow = false;  // the space that opened the form: not typed into it
bool g_form_swallow_key = false;  // nor the X that opened a station's name (28/12/2026)
std::wstring g_account_note;   // what was done, in the help's place
KeySet g_screen_set = KeySet::kSmall;
int g_screen_row = 1, g_screen_col = 0;  // the on-screen keyboard's selected key
// Firebase says no most: a password manager's fit.
constexpr size_t kLongestPassword = 128;

// The question under way: its answer, once.
struct AccountJob {
  std::mutex mutex;
  bool done = false;
  AccountReply reply;
};
std::shared_ptr<AccountJob> g_account_job;
bool g_account_checking = false;  // it is only whether a nickname is taken
std::atomic<int> g_account_threads{0};

// The game's user folder: saves, cache (rexglue-sdk src/ui/rex_app.cpp SetupEnvironment; the
// launcher always gives the game its folder, so never userdata\ beside it).
fs::path AccountFolder() {
  if (const std::wstring root = Widen(ReadSetting("user_data_root")); !root.empty())
    return g_dir / root;
  wchar_t* docs = nullptr;
  fs::path dir;
  if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, 0, nullptr, &docs)))
    dir = fs::path(docs) / "pgr4";
  CoTaskMemFree(docs);
  return dir;
}

void LoadAccount() {
  uint32_t error = 0;
  g_account = pgr4::online::ReadAccount(AccountFolder(), &error);
  if (error) Log(Fmt("account: its file: error %u", error), true);
  Log(g_account.account.name.empty() ? "account: none on this PC"
      : g_account.again              ? "account: on this PC, its password needed"
                                     : "account: on this PC");
}

std::vector<AccountRow> AccountRows() {
  if (g_account.account.name.empty()) return {AccountRow::kCreate, AccountRow::kSignIn};
  if (g_account.again) return {AccountRow::kSignIn, AccountRow::kSignOut};
  return {AccountRow::kChange, AccountRow::kSignOut, AccountRow::kDelete};
}

std::vector<Field> FormFields() {
  switch (g_form) {
    case Form::kCreate:
      return {Field::kName, Field::kNew, Field::kAgain};
    case Form::kSignIn: return {Field::kName, Field::kPassword};
    case Form::kChange:
      return {Field::kOld, Field::kNew, Field::kAgain};
    case Form::kDelete: return {Field::kOld};
    case Form::kPlayer: return {Field::kPlayer};
    case Form::kStation: return {Field::kStation};
    default: return {};
  }
}

Field FieldNow() { return FormFields()[size_t(g_form_step)]; }

// A name, not a password: shown, with neither signs nor SHOW.
bool NameField(Field field) {
  return field == Field::kName || field == Field::kPlayer || field == Field::kStation;
}
// A form with a name alone: the player's, a station's (28/12/2026).
bool NameForm() { return g_form == Form::kPlayer || g_form == Form::kStation; }
bool g_radio_rename = false;  // the station's name being typed: the chosen station's, or a new one's
std::wstring ChosenStationName();
void NameStation(const std::wstring& name);

// The online account's page, or a form.
bool PageShown() { return g_account_page || g_form != Form::kNone; }

size_t& FormCursor() {
  g_form_cursor = std::min(g_form_cursor, g_form_text[g_form_step].size());
  return g_form_cursor;
}
// Local change (28/12/2026): the cursor's place a letter further or back (in UTF-8, several bytes for some).
size_t FormStep(int by) {
  const std::string& text = g_form_text[g_form_step];
  size_t at = FormCursor();
  do {
    if (by < 0 ? at == 0 : at >= text.size()) break;
    at += by;
  } while (at < text.size() && (uint8_t(text[at]) & 0xC0) == 0x80);
  return at;
}

// The change of a password or a deletion under way: its answer is waited for (the key kept on this
// PC may be the old one already).
bool AccountUnsafe() {
  return g_account_job && !g_account_checking &&
         (g_form == Form::kChange || g_form == Form::kDelete);
}

void WipeText(std::string& text) {
  SecureZeroMemory(text.data(), text.size());
  text.clear();
}

void FormGoTo(int step) {
  g_form_step = step;
  g_form_cursor = g_form_text[step].size();
  // On the letters; on OK (ScreenKeyNow keeps it to the last key) when there is a text already.
  const bool filled = !g_form_text[step].empty();
  g_screen_row = filled ? 99 : 1;
  g_screen_col = filled ? 99 : 0;
  g_screen_set = NameField(FieldNow()) && g_form_text[step].empty()
                      ? KeySet::kCapital
                      : KeySet::kSmall;
}

void OpenForm(Form form) {
  g_form = form;
  g_account_none = false;
  for (std::string& text : g_form_text) {
    WipeText(text);
    text.reserve(kLongestPassword);  // typed in place, no copy left behind
  }
  g_account_free = g_form_show = g_account_sure = false;
  if (form == Form::kSignIn) {
    g_form_text[0] = g_account.account.name;
  } else if (form == Form::kCreate) {
    // The name they already have in the game, if it can be a nickname.
    if (const std::string name = Narrow(g.profile); pgr4::online::ValidName(name))
      g_form_text[0] = name;
  } else if (form == Form::kPlayer) {
    g_form_text[0] = Narrow(CheckName(g.profile));
    g.message.clear();
  } else if (form == Form::kStation) {
    if (g_radio_rename) g_form_text[0] = Narrow(ChosenStationName());
    g.message.clear();
  }
  FormGoTo(0);
}

void CloseForm() {
  for (std::string& text : g_form_text) WipeText(text);
  g_form = Form::kNone;
  g_form_step = 0;
  g_account_free = g_form_show = g_account_sure = false;
  g_account_row = 0;
  g_menu_none = false;
}

void OpenAccountPage() {
  LoadAccount();  // another launcher, or the game, may have changed it
  g_account_page = true;
  g_account_none = false;
  g_account_row = 0;
  g_account_note.clear();
  g.message.clear();
}

void CloseAccountPage() {
  CloseForm();
  g_account_page = false;
  g_menu_none = false;
  g_account_note.clear();
  g.message.clear();
}

pgr4::online::AccountServer AccountServerNow() {
  pgr4::online::AccountServer server;
  server.test_port = g_account_test_port;
  server.api_key = g_account_test_port ? "test" : pgr4::online::kFirebaseApiKey;
  server.log = [](const std::string& line, bool error) { Log(line, error); };
  return server;
}

void AskAccount(bool checking, std::function<AccountReply()> question) {
  g_account_checking = checking;
  g_account_job = std::make_shared<AccountJob>();
  ++g_account_threads;
  std::thread([job = g_account_job, question = std::move(question)] {
    AccountReply reply = question();
    {
      std::lock_guard lock(job->mutex);
      job->reply = std::move(reply);
      job->done = true;
    }
    --g_account_threads;
  }).detach();
}

// The account's friends, its results on the leaderboards (those kept on this PC too) and its levels in the
// ranked races, before the account itself. Refused: the rules are not published, so nothing of it was ever
// written there.
bool ForgetPlayer(const pgr4::online::Account& account, const std::string& proof) {
  using pgr4::online::StoreResult;
  if (g_account_test_port) return true;
  pgr4::online::StoreServer server;
  server.project = pgr4::online::kFirebaseProject;
  const auto gone = [](StoreResult result) {
    return result == StoreResult::kDone || result == StoreResult::kRefused;
  };
  const StoreResult levels = pgr4::online::ForgetLevels(server, account.number, proof);
  Log(Fmt("account: its levels deleted: %s", pgr4::online::NameOf(levels)));
  if (!gone(levels)) return false;
  const StoreResult boards = pgr4::online::ForgetBoards(server, AccountFolder(), account.number, proof);
  Log(Fmt("account: its results deleted: %s", pgr4::online::NameOf(boards)));
  if (!gone(boards)) return false;
  const StoreResult friends =
      pgr4::online::ForgetFriends(server, account.number, account.name, proof);
  Log(Fmt("account: its friends deleted: %s", pgr4::online::NameOf(friends)));
  return gone(friends);
}

void SendForm() {
  const auto server = AccountServerNow();
  const Form form = g_form;
  const bool named = form == Form::kCreate || form == Form::kSignIn;
  const std::string name = named ? g_form_text[0] : g_account.account.name;
  std::string first = g_form_text[named ? 1 : 0], second = g_form_text[1];
  AskAccount(false, [=]() mutable {
    namespace online = pgr4::online;
    AccountReply reply = form == Form::kCreate   ? online::CreateAccount(server, name, first)
                         : form == Form::kSignIn ? online::OpenAccount(server, name, first)
                         : form == Form::kChange
                             ? online::ChangePassword(server, name, first, second)
                             : online::DeleteAccount(server, name, first, ForgetPlayer);
    WipeText(first);
    WipeText(second);
    return reply;
  });
}

const wchar_t* AccountError(AccountResult result) {
  switch (result) {
    case AccountResult::kNameTaken: return T(kErrNameTaken);
    case AccountResult::kNoAccount:
    case AccountResult::kWrong:
      if (g_form == Form::kSignIn) return T(kErrWrong);
      return T(result == AccountResult::kWrong ? kErrWrongPassword : kErrNoAccount);
    case AccountResult::kWeak: return T(kErrWeak);
    case AccountResult::kTooMany: return T(kErrTooMany);
    case AccountResult::kBlocked: return T(kErrBlocked);
    case AccountResult::kUnreachable: return T(kErrOffline);
    default: return T(kErrFailed);
  }
}

void AccountAnswered(const AccountReply& reply) {
  const AccountResult result = reply.result;
  if (g_account_checking) {
    if (result == AccountResult::kFree) {
      g_account_free = true;
      FormGoTo(1);
    } else {
      g.message = AccountError(result);
    }
    return;
  }
  if (result == AccountResult::kDone) {
    const Form form = g_form;
    const fs::path folder = AccountFolder();
    const uint32_t error = form == Form::kDelete
                               ? pgr4::online::ForgetAccount(folder)
                               : pgr4::online::KeepAccount(folder, reply.account);
    Log(Fmt(form == Form::kDelete ? "account: its file deleted (error %u)"
                                         : "account: its file written (error %u)",
            error),
        error != 0);
    CloseForm();
    LoadAccount();
    if (error) {
      g.message = T(kErrFile);
    } else {
      g_account_note = T(form == Form::kCreate   ? kAccountCreated
                         : form == Form::kSignIn ? kAccountSignedIn
                         : form == Form::kChange ? kAccountChanged
                                                        : kAccountDeleted);
    }
    return;
  }
  // The field to fill again; the same question again by OK for what is not a field's fault.
  g.message = AccountError(result);
  g_account_sure = false;
  int again = -1;
  if (result == AccountResult::kNameTaken) {
    g_account_free = false;
    again = 0;
  } else if (result == AccountResult::kNoAccount || result == AccountResult::kWrong) {
    again = g_form == Form::kSignIn ? 1 : 0;
  } else if (result == AccountResult::kWeak) {
    again = 1;
  }
  if (again < 0) return;
  for (int i = again; i < 3; ++i)
    if (i > 0 || result != AccountResult::kNameTaken) WipeText(g_form_text[i]);
  FormGoTo(again);
}

// Tests only (--account_test_port): what the page shows, in the log, each time it changes; the
// texts typed by their lengths.
void TraceAccount() {
  static std::string last;
  std::string now = Fmt("account: page %d form %d field %d lengths %zu %zu %zu asked %d sure %d says: ",
                        g_account_page, int(g_form), g_form_step, g_form_text[0].size(),
                        g_form_text[1].size(), g_form_text[2].size(), g_account_job != nullptr,
                        g_account_sure);
  now += Narrow(g.message.empty() ? g_account_note : g.message);
  if (now == last) return;
  last = now;
  Log(now);
}

void TraceMenu();

// Each timer tick: the answer, once it is there.
void PollAccount() {
  if (g_account_test_port) {
    TraceAccount();
    TraceMenu();
  }
  if (!g_account_job) return;
  AccountReply reply;
  {
    std::lock_guard lock(g_account_job->mutex);
    if (!g_account_job->done) return;
    reply = std::move(g_account_job->reply);
  }
  g_account_job.reset();
  AccountAnswered(reply);
}

void FormSubmit() {
  if (g_account_job || g_form == Form::kNone) return;
  g.message.clear();
  if (g_account_sure) {
    // Opened before the game was started: it would go on with that account, and what it writes from then on
    // would stay online, of nobody. The question stays, for once it is closed.
    if (GameRunning()) {
      Log("account: the game is running, nothing deleted");
      g.message = T(kErrGameRuns);
      return;
    }
    SendForm();
    return;
  }
  const std::string& text = g_form_text[g_form_step];
  switch (FieldNow()) {
    case Field::kName:
      if (!pgr4::online::ValidName(text)) {
        g.message = T(kFieldNameHelp);
        return;
      }
      // Whether it is taken is said before a password is asked for.
      if (g_form == Form::kCreate && !g_account_free) {
        AskAccount(true, [server = AccountServerNow(), name = text] {
          return pgr4::online::CheckName(server, name);
        });
        return;
      }
      break;
    case Field::kPlayer: {
      const std::wstring name = CheckName(Widen(text));
      if (name.empty()) {
        g.message = T(kNameInvalid);
        return;
      }
      SaveName(name);
      CloseForm();
      return;
    }
    case Field::kStation: {  // local change (28/12/2026)
      std::wstring name = Widen(text);
      while (!name.empty() && name.back() == L' ') name.pop_back();
      while (!name.empty() && name.front() == L' ') name.erase(0, 1);
      if (name.empty()) {
        g.message = T(kStationNameHelp);
        return;
      }
      CloseForm();
      NameStation(name);
      return;
    }
    case Field::kPassword:
    case Field::kOld:
      if (text.empty()) {
        g.message = T(kFieldPasswordHelp);
        return;
      }
      break;
    case Field::kNew:
      if (text.size() < pgr4::online::kShortestPassword) {
        g.message = T(kErrWeak);
        return;
      }
      break;
    case Field::kAgain:
      if (text != g_form_text[g_form_step - 1]) {
        WipeText(g_form_text[g_form_step]);
        g.message = T(kErrMismatch);
        return;
      }
      break;
  }
  if (g_form_step + 1 < int(FormFields().size())) {
    FormGoTo(g_form_step + 1);
  } else if (g_form == Form::kDelete) {
    g_account_sure = true;
  } else {
    SendForm();
  }
}

void FormType(wchar_t c) {
  if (g_account_job || g_account_sure || g_form == Form::kNone) return;
  g.message.clear();
  const Field field = FieldNow();
  const bool letter = (c >= L'A' && c <= L'Z') || (c >= L'a' && c <= L'z') || (c >= L'0' && c <= L'9');
  // A password: what every keyboard and the on-screen one can type.
  // Local change (28/12/2026): a station's name: any letter of any language, by a real keyboard.
  const bool sign = c >= L' ' && (c < 0x7F || c > 0x9F) && (c < 0xD800 || c > 0xF8FF) && c < 0xFFF0 &&
                    c != 0xFEFF && !(c >= 0x200B && c <= 0x200F) && !(c >= 0x2028 && c <= 0x202E);
  const bool good = field == Field::kName     ? letter
                    : field == Field::kPlayer ? letter || c == L' '
                    : field == Field::kStation ? sign
                                              : c > L' ' && c <= L'~';
  if (!good) {
    g.message = T(field == Field::kName ? kFieldNameHelp
                  : field == Field::kPlayer ? kNameInvalid
                  : field == Field::kStation ? kStationNameHelp
                                            : kErrChars);
    return;
  }
  std::string& text = g_form_text[g_form_step];
  if (field == Field::kStation) {
    if (Widen(text).size() >= pgr4::kStationName) return;
    const std::string typed = Narrow(std::wstring(1, c));
    text.insert(FormCursor(), typed);
    g_form_cursor += typed.size();
    return;
  }
  if (text.size() >= (field == Field::kName     ? pgr4::online::kLongestName
                      : field == Field::kPlayer ? kMaxName
                                                : kLongestPassword))
    return;
  text.insert(FormCursor()++, 1, char(c));
  if (field == Field::kName) g_account_free = false;
}

// The character before the cursor, or (`ahead`, a real keyboard's Delete) the one at it.
void FormErase(bool ahead = false) {
  if (g_account_job || g_account_sure || g_form == Form::kNone) return;
  g.message.clear();
  std::string& text = g_form_text[g_form_step];
  size_t& cursor = FormCursor();
  if (ahead ? cursor >= text.size() : cursor == 0) return;
  const size_t to = FormStep(ahead ? 1 : -1), from = std::min(cursor, to);  // local change (28/12/2026)
  text.erase(from, std::max(cursor, to) - from);
  cursor = from;
  if (FieldNow() == Field::kName) g_account_free = false;
}

// Ctrl+V: a password manager's.
void FormPaste(HWND hwnd) {
  if (!OpenClipboard(hwnd)) return;
  std::wstring text;
  if (HANDLE data = GetClipboardData(CF_UNICODETEXT)) {
    if (const auto* from = static_cast<const wchar_t*>(GlobalLock(data))) {
      text.assign(from, wcsnlen(from, std::min<size_t>(GlobalSize(data) / sizeof(wchar_t), 4096)));
      GlobalUnlock(data);
    }
  }
  CloseClipboard();
  while (!text.empty() && (text.back() == L'\n' || text.back() == L'\r')) text.pop_back();
  for (const wchar_t c : text) {
    FormType(c);
    if (!g.message.empty()) break;
  }
  SecureZeroMemory(text.data(), text.size() * sizeof(wchar_t));
}

void AccountBack() {
  g.message.clear();
  g_account_note.clear();
  if (g_account_job) {
    if (AccountUnsafe()) return;
    g_account_job.reset();  // its thread ends on its own, unheard
    Log("account: the question given up");
  } else if (g_account_sure) {
    g_account_sure = false;
  } else if (g_form == Form::kNone) {
    CloseAccountPage();
  } else if (g_form_step > 0) {
    WipeText(g_form_text[g_form_step]);
    FormGoTo(g_form_step - 1);
  } else {
    CloseForm();
  }
}

// The page's selected row. Not while the game runs: it plays with the account there is.
void AccountActivate() {
  g.message.clear();
  g_account_note.clear();
  if (g_account_none) {  // the selection back first, as the menu's
    g_account_none = false;
    return;
  }
  const std::vector<AccountRow> rows = AccountRows();
  g_account_row = std::clamp(g_account_row, 0, int(rows.size()) - 1);
  if (GameRunning()) {
    g.message = T(kErrGameRuns);
    return;
  }
  switch (rows[size_t(g_account_row)]) {
    case AccountRow::kCreate: OpenForm(Form::kCreate); break;
    case AccountRow::kSignIn: OpenForm(Form::kSignIn); break;
    case AccountRow::kChange: OpenForm(Form::kChange); break;
    case AccountRow::kDelete: OpenForm(Form::kDelete); break;
    case AccountRow::kSignOut: {
      const uint32_t error = pgr4::online::ForgetAccount(AccountFolder());
      Log(Fmt("account: signed out, its file deleted (error %u)", error), error != 0);
      LoadAccount();
      g_account_row = 0;
      if (error) {
        g.message = T(kErrFile);
      } else {
        g_account_note = T(kAccountSignedOut);
      }
      break;
    }
  }
}

// The on-screen keyboard: ten keys a row, the page's whole width. The digits; the letters where the
// player's own keyboard has them; what the other keys do.
struct ScreenKey {
  enum Kind { kChar, kSet, kSpace, kShow, kErase, kOk } kind;
  wchar_t c;
  D2D1_RECT_F rect;
};
constexpr float kPadLeft = 48, kPadRight = 1000, kPadTop = 344, kPadRow = 42;

std::vector<std::vector<ScreenKey>> ScreenKeys() {
  std::vector<std::wstring> rows;
  if (g_screen_set == KeySet::kSigns) {
    rows = {L"!\"#$%&'()*", L"+,-./:;<=>", L"?@[\\]^_`{|", L"}~"};
  } else {
    rows = pgr4::online::LetterRows();
    if (g_screen_set == KeySet::kSmall)
      for (std::wstring& row : rows)
        for (wchar_t& c : row) c = wchar_t(c - L'A' + L'a');
    rows.insert(rows.begin(), L"1234567890");
  }
  constexpr float kWide = (kPadRight - kPadLeft) / 10;
  std::vector<std::vector<ScreenKey>> keys;
  float top = kPadTop;
  const auto key = [&](ScreenKey::Kind kind, wchar_t c, float left, float width) {
    return ScreenKey{kind, c, {left + 2, top, left + width - 2, top + kPadRow - 4}};
  };
  for (const std::wstring& row : rows) {
    float left = (kPadLeft + kPadRight - kWide * float(row.size())) / 2;
    keys.emplace_back();
    for (const wchar_t c : row) {
      keys.back().push_back(key(ScreenKey::kChar, c, left, kWide));
      left += kWide;
    }
    top += kPadRow;
  }
  std::vector<ScreenKey::Kind> acts = {ScreenKey::kSet, ScreenKey::kErase, ScreenKey::kOk};
  if (NameForm()) acts.insert(acts.begin() + 1, ScreenKey::kSpace);
  if (!NameField(FieldNow())) acts.insert(acts.begin() + 1, ScreenKey::kShow);
  const float wide = (kPadRight - kPadLeft) / float(acts.size());
  keys.emplace_back();
  for (size_t i = 0; i < acts.size(); ++i)
    keys.back().push_back(key(acts[i], 0, kPadLeft + wide * float(i), wide));
  return keys;
}

KeySet NextKeySet() {
  if (g_screen_set == KeySet::kSmall) return KeySet::kCapital;
  if (g_screen_set == KeySet::kCapital && (!NameField(FieldNow()) || FieldNow() == Field::kStation))
    return KeySet::kSigns;
  return KeySet::kSmall;
}

// The keyboard's selected key, kept on it when its rows changed under it.
const ScreenKey& ScreenKeyNow(const std::vector<std::vector<ScreenKey>>& keys) {
  g_screen_row = std::clamp(g_screen_row, 0, int(keys.size()) - 1);
  const auto& row = keys[size_t(g_screen_row)];
  g_screen_col = std::clamp(g_screen_col, 0, int(row.size()) - 1);
  return row[size_t(g_screen_col)];
}

void ScreenPress(const ScreenKey& key) {
  switch (key.kind) {
    case ScreenKey::kChar: FormType(key.c); break;
    case ScreenKey::kSet: g_screen_set = NextKeySet(); break;
    case ScreenKey::kSpace: FormType(L' '); break;
    case ScreenKey::kShow: g_form_show = !g_form_show; break;
    case ScreenKey::kErase: FormErase(); break;
    case ScreenKey::kOk: FormSubmit(); break;
  }
}

// The controller's arrows, and a real keyboard's on the page's rows.
void AccountMove(int dx, int dy) {
  if (g_account_job || g_account_sure) return;
  if (g_account_none) {
    g_account_none = false;
    return;
  }
  if (g_form == Form::kNone) {
    if (!dy) return;
    g.message.clear();
    g_account_note.clear();
    const int n = int(AccountRows().size());
    g_account_row = (g_account_row + dy + n) % n;
    return;
  }
  const auto keys = ScreenKeys();
  const ScreenKey from = ScreenKeyNow(keys);
  if (dx) {
    const int n = int(keys[size_t(g_screen_row)].size());
    g_screen_col = (g_screen_col + dx + n) % n;
    return;
  }
  // The key above or below the middle of this one, round the top and the bottom.
  const float middle = (from.rect.left + from.rect.right) / 2;
  g_screen_row = (g_screen_row + dy + int(keys.size())) % int(keys.size());
  const auto& row = keys[size_t(g_screen_row)];
  float nearest = 1e9f;
  for (size_t i = 0; i < row.size(); ++i) {
    const float away = std::max({0.0f, row[i].rect.left - middle, middle - row[i].rect.right});
    if (away < nearest) {
      nearest = away;
      g_screen_col = int(i);
    }
  }
}

// The controller's A.
void AccountPressA() {
  if (g_account_job) return;
  if (g_form == Form::kNone) {
    AccountActivate();
  } else if (g_account_sure) {
    FormSubmit();
  } else if (g_account_none) {
    g_account_none = false;
  } else {
    const auto keys = ScreenKeys();
    ScreenPress(ScreenKeyNow(keys));
  }
}

// ---------------------------------------------------------------------------------------------
// Local change (28/12/2026, Tazz: « dans le launcher un menu Mes Radios qui permet de créer une station et
// d'ajouter ses fichiers », « un système sur deux colonnes, à gauche les stations, à droite les tracks de la
// station »): the MY RADIOS page. Its list is src/radios.h's radios.json, which the game adds to its own radios
// (src/pgr4_radios.cpp); the files are asked by threads (radio_files.h), their answers taken here (PollRadios).
// Songs are read where they are, never copied; one that is gone leaves the list, by itself: the files are
// looked for when the launcher opens and again before the game starts. One whose disk is not here is only
// hidden: it comes back with its disk.
//
// Off: pgr4_custom_radios = false in pgr4.toml (the game's switch too): no row, nothing asked.

constexpr int kRadioLines = 8;     // a column's lines
constexpr int kRadioBottom = -1;   // the line under them: NEW STATION, ADD SONGS
struct RadioSpot {
  int column = -1;  // 0 the stations, 1 the songs of the chosen one, -1 nothing
  int line = 0;     // from the first of all, or kRadioBottom
  bool operator==(const RadioSpot&) const = default;
};

bool g_radios_page = false;
pgr4::RadioList g_radios;
bool g_radios_closed = false;          // the list is there but could not be opened: never written over
std::set<std::string> g_radio_away;    // the songs whose disk is not here
int g_radio_station = 0;               // the chosen one
RadioSpot g_radio_focus = {0, 0};      // the controller's and the keyboard's; what X and Y act on
RadioSpot g_radio_hover;               // under the mouse
bool g_radio_mouse = false;            // the mouse used last: red only under it, the focus greyed
int g_radio_tops[2] = {};              // each column's first line shown
bool g_radio_sure = false;             // a station's deletion to confirm
std::wstring g_radio_note;             // what was done, in the help's place
enum class NoteInk { kPlain, kGood, kBad };
NoteInk g_radio_note_ink = NoteInk::kPlain;
std::shared_ptr<pgr4::RadioCheck> g_radio_check;
std::shared_ptr<pgr4::RadioAdding> g_radio_adding;
bool g_radio_play = false;             // PLAY asked: the game once the songs were looked for...
bool g_radio_ready = false;            // ...which they were
ULONGLONG g_radio_play_since = 0;
std::atomic<int> g_radio_threads{0};

// A text with a number: its form for it (one | a few | more, as many as the language has).
int CountForm(int language, int n) {
  if (language == 5) return n == 1 ? 0 : n >= 2 && n <= 4 ? 1 : 2;  // Czech
  const int tens = n % 100, ones = n % 10;
  const bool few = ones >= 2 && ones <= 4 && (tens < 12 || tens > 14);
  if (language == 7) return n == 1 ? 0 : few ? 1 : 2;                         // Polish
  if (language == 8) return ones == 1 && tens != 11 ? 0 : few ? 1 : 2;        // Russian
  if (language == 1) return n < 2 ? 0 : 1;                                    // French
  return n == 1 ? 0 : 1;
}
std::wstring Counted(Str text, int n, int language, const std::wstring& name = {}) {
  std::wstring all = g_texts[text];
  for (int form = CountForm(language, n); form > 0 && all.find(L'|') != all.npos; --form)
    all.erase(0, all.find(L'|') + 1);
  all.resize(std::min(all.find(L'|'), all.size()));
  if (const size_t at = all.find(L"{}"); at != all.npos) all.replace(at, 2, std::to_wstring(n));
  if (const size_t at = all.find(L"{s}"); at != all.npos) all.replace(at, 3, name);
  return all;
}
std::wstring Counted(Str text, int n, const std::wstring& name = {}) { return Counted(text, n, g.language, name); }

std::wstring ChosenStationName() {
  const size_t at = size_t(g_radio_station);
  return at < g_radios.stations.size() ? g_radios.stations[at].name : std::wstring();
}

// The page itself; the window of a station's name is over it (Form::kStation).
bool RadiosShown() { return g_radios_page && g_form == Form::kNone; }
void RadioNote(const std::wstring& text, NoteInk ink) {
  g_radio_note = text;
  g_radio_note_ink = ink;
}

pgr4::RadioStation* StationNow() {
  if (g_radios.stations.empty()) return nullptr;
  g_radio_station = std::clamp(g_radio_station, 0, int(g_radios.stations.size()) - 1);
  return &g_radios.stations[size_t(g_radio_station)];
}
// Its songs that show: where each is in it.
std::vector<int> SongsShown() {
  std::vector<int> shown;
  if (const pgr4::RadioStation* station = StationNow())
    for (int i = 0; i < int(station->tracks.size()); ++i)
      if (!g_radio_away.count(station->tracks[size_t(i)].uid)) shown.push_back(i);
  return shown;
}
// How many more songs the chosen station can take.
int RoomInStation() {
  const pgr4::RadioStation* station = StationNow();
  if (!station) return 0;
  return std::max(0, std::min(int(pgr4::kMostInStation) - int(station->tracks.size()),
                              pgr4::kMostTracks - int(g_radios.Tracks())));
}
int RadioCount(int column) {
  return column == 0 ? int(g_radios.stations.size()) : int(SongsShown().size());
}
bool RadioHasBottom(int column) {
  return column == 0 ? int(g_radios.stations.size()) < pgr4::kMostStations : RoomInStation() > 0;
}
int RadioTopMost(int column) { return std::max(0, RadioCount(column) - kRadioLines); }

// After any change: the focus on a line there is, the columns no further than their end.
void FixRadios() {
  StationNow();
  if (g_radio_focus.column == 1 && !RadioCount(1) && !RadioHasBottom(1)) g_radio_focus = {0, g_radio_station};
  const int column = g_radio_focus.column, count = RadioCount(column);
  if (g_radio_focus.line != kRadioBottom || !RadioHasBottom(column))
    g_radio_focus.line = count ? std::clamp(g_radio_focus.line, 0, count - 1) : kRadioBottom;
  for (int c : {0, 1}) g_radio_tops[c] = std::clamp(g_radio_tops[c], 0, RadioTopMost(c));
}
// The focus' line among those shown.
void ShowRadioFocus() {
  FixRadios();
  const auto show = [](int column, int line) {
    int& top = g_radio_tops[column];
    if (line == kRadioBottom) {
      top = RadioTopMost(column);
    } else {
      top = std::clamp(top, line - kRadioLines + 1, line);
    }
    top = std::clamp(top, 0, RadioTopMost(column));
  };
  show(g_radio_focus.column, g_radio_focus.line);
  if (g_radio_focus.column == 1) show(0, g_radio_station);
}
void ChooseStation(int station) {
  if (station != g_radio_station) g_radio_tops[1] = 0;
  g_radio_station = station;
}

// The list read from its file. One that is no list is kept beside it under another name.
void LoadRadios() {
  const fs::path file = g_dir / "radios.json";
  pgr4::RadioList list;
  pgr4::RadioFile state = pgr4::RadioFile::kNone;
  for (int tries = 0; tries < 5; ++tries) {
    state = pgr4::ReadRadios(file, list);
    if (state != pgr4::RadioFile::kClosed) break;
    Sleep(50);  // held for a moment, by an antivirus say
  }
  g_radios_closed = state == pgr4::RadioFile::kClosed;
  if (state == pgr4::RadioFile::kDamaged) {
    const bool kept = MoveFileExW(file.c_str(), (g_dir / "radios_damaged.json").c_str(), MOVEFILE_REPLACE_EXISTING);
    g_radios_closed = !kept;
    Log(Fmt("radios: radios.json is damaged, %s", kept ? "put aside" : "not put aside either"), true);
    RadioNote(T(kRadiosDamaged), NoteInk::kBad);
  }
  if (g_radios_closed) Log("radios: radios.json cannot be opened", true);
  g_radios = std::move(list);
  FixRadios();
}

// The changed list written, then taken. Nothing changes when it cannot be written.
bool SaveRadios(pgr4::RadioList list) {
  if (g_radios_closed || !pgr4::WriteRadios(g_dir / "radios.json", list)) {
    Log(Fmt("radios: radios.json not written (error %lu)", GetLastError()), true);
    RadioNote(T(kRadiosNotSaved), NoteInk::kBad);
    return false;
  }
  g_radios = std::move(list);
  FixRadios();
  return true;
}

// A thread asks which songs are still there.
void StartRadioCheck() {
  if (g_radio_check) g_radio_check->stop = true;
  g_radio_check = std::make_shared<pgr4::RadioCheck>();
  for (const pgr4::RadioStation& s : g_radios.stations)
    g_radio_check->songs.insert(g_radio_check->songs.end(), s.tracks.begin(), s.tracks.end());
  ++g_radio_threads;
  std::thread([check = g_radio_check] {
    check->Run();
    --g_radio_threads;
  }).detach();
}

// What it found so far; whether this PC's own drives have all answered.
bool TakeRadioCheck() {
  if (!g_radio_check) return true;
  std::vector<pgr4::RadioCheck::Found> found;
  bool near_done, done;
  {
    std::lock_guard lock(g_radio_check->mutex);
    found.swap(g_radio_check->found);
    near_done = g_radio_check->near_done;
    done = g_radio_check->done;
  }
  if (done) g_radio_check.reset();
  std::set<std::string> gone;
  std::map<std::string, const pgr4::RadioTrack*> again;
  for (const auto& f : found) {
    if (f.presence == pgr4::RadioPresence::kGone) gone.insert(f.uid);
    if (f.presence == pgr4::RadioPresence::kAway) {
      g_radio_away.insert(f.uid);
    } else {
      g_radio_away.erase(f.uid);
    }
    if (f.read_again) again[f.uid] = &f.now;
  }
  if (!gone.empty() || !again.empty()) {
    pgr4::RadioList list = g_radios;
    int removed = 0;
    for (pgr4::RadioStation& s : list.stations) {
      removed += int(std::erase_if(s.tracks, [&](const pgr4::RadioTrack& t) { return gone.count(t.uid) != 0; }));
      for (pgr4::RadioTrack& t : s.tracks) {
        const auto it = again.find(t.uid);
        if (it == again.end()) continue;
        const pgr4::RadioTrack& now = *it->second;
        t.bytes = now.bytes;
        t.time = now.time;
        t.title = now.title;
        t.artist = now.artist;
        t.album = now.album;
        t.label = now.label;
        t.year = now.year;
        t.seconds = now.seconds;
      }
    }
    const std::wstring note = g_radio_note;
    const NoteInk ink = g_radio_note_ink;
    // Not written: gone from the screen all the same, and found again the next time.
    if (!SaveRadios(list)) {
      RadioNote(note, ink);
      g_radios = std::move(list);
      FixRadios();
    }
    if (removed) {
      const std::wstring said = Counted(kSongsGone, removed);
      RadioNote(said, NoteInk::kBad);
      if (!g_keys_page && !g_options_page && !g_radios_page && !PageShown()) g.message = said;
    }
    Log(Fmt("radios: %d songs gone from their disk, removed; %d read again", removed, int(again.size())));
  }
  if (done)
    Log(Fmt("radios: %d stations, %d songs, %d on a disk that is not here", int(g_radios.stations.size()),
            int(g_radios.Tracks()), int(g_radio_away.size())));
  return near_done;
}

// What adding songs came to, a sentence for each thing to say.
std::wstring SongsSaid(int added, int left, bool all, int locked, int not_music, int twice, int language) {
  std::wstring said;
  const auto say = [&](Str text, int n) {
    if (n) said += (said.empty() ? L"" : L" ") + Counted(text, n, language);
  };
  say(kSongsAdded, added);
  say(all ? kAllFull : kStationFull, left);
  say(kSongsProtected, locked);
  say(kSongsNotMusic, not_music);
  say(kSongsTwice, twice);
  return said.empty() ? std::wstring(g_texts[kSongsNone]) : said;
}

// Songs being added: a thread reads them.
void StartAdding(std::vector<std::wstring> files, const std::wstring& folder) {
  const pgr4::RadioStation* station = StationNow();
  if (!station || g_radio_adding || (files.empty() && folder.empty())) return;
  g_radio_adding = std::make_shared<pgr4::RadioAdding>();
  g_radio_adding->station = station->uid;
  g_radio_adding->files = std::move(files);
  g_radio_adding->folder = folder;
  g_radio_adding->room = RoomInStation();
  for (const pgr4::RadioTrack& t : station->tracks) g_radio_adding->had.insert(pgr4::RadioFolded(t.path));
  ++g_radio_threads;
  std::thread([adding = g_radio_adding] {
    adding->Run();
    --g_radio_threads;
  }).detach();
}

// They are read: into the station.
void TakeAdded() {
  const auto adding = std::exchange(g_radio_adding, nullptr);
  pgr4::RadioList list = g_radios;
  int added = 0;
  bool all = false;
  for (pgr4::RadioStation& station : list.stations) {
    if (station.uid != adding->station) continue;
    for (pgr4::RadioTrack& t : adding->songs) {
      if (station.tracks.size() >= pgr4::kMostInStation || !(t.id = pgr4::NewTrackNumber(list))) break;
      t.uid = pgr4::NewRadioUid();
      station.tracks.push_back(std::move(t));
      ++added;
    }
    all = station.tracks.size() < pgr4::kMostInStation;
  }
  Log(Fmt("radios: %d songs added, %d more than fit, %d protected, %d not music, %d already there", added,
          adding->left, adding->locked, adding->not_music, adding->twice));
  if (added && !SaveRadios(std::move(list))) return;
  const bool well = added && !adding->left && !adding->locked && !adding->not_music;
  RadioNote(SongsSaid(added, adding->left, all, adding->locked, adding->not_music, adding->twice, g.language),
            well ? NoteInk::kGood : NoteInk::kBad);
  if (added) {  // the last ones in sight
    if (g_radio_focus.line != kRadioBottom) g_radio_focus = {1, RadioCount(1) - 1};
    g_radio_tops[1] = RadioTopMost(1);
  }
  FixRadios();
}

void Activate(HWND hwnd, Row row);

// Each timer tick: the threads' answers; the game, when PLAY waits for them.
void PollRadios(HWND hwnd) {
  const bool answered = TakeRadioCheck();
  if (g_radio_adding && g_radio_adding->done) TakeAdded();
  if (!g_radio_play || !answered) return;
  g_radio_play = false;
  // Another page opened meanwhile: PLAY again when they are done with it.
  if (g_keys_page || g_options_page || g_radios_page || PageShown()) return;
  g_radio_ready = true;
  Activate(hwnd, Row::kPlay);
  g_radio_ready = false;
}

// PLAY: the songs looked for a last time first (Tazz: « si des fichiers ont disparu… »), on this PC's own
// drives; the game follows by itself (PollRadios), at once most of the time. False: the game now.
bool RadiosFirst() {
  if (g_radio_ready || !g_radios_offered || !g_radios.Tracks()) return false;
  if (g_radio_play) {  // asked again while a drive keeps silent: without its answer (the game looks too)
    if (GetTickCount64() - g_radio_play_since < 1000) return true;
    Log("radios: PLAY again, the songs' check not waited for", true);
    g_radio_play = false;
    return false;
  }
  StartRadioCheck();
  g_radio_play = true;
  g_radio_play_since = GetTickCount64();
  return true;
}

void OpenRadios() {
  // What was found since the launcher opened is still said here, once.
  const std::wstring note = std::exchange(g_radio_note, {});
  g.message.clear();
  LoadRadios();
  if (g_radio_note.empty() && !note.empty()) RadioNote(note, NoteInk::kBad);
  if (g_radio_note.empty() && OwnGameRunning()) RadioNote(T(kRadiosGameRuns), NoteInk::kPlain);
  g_radios_page = true;
  g_radio_mouse = g_radio_sure = false;
  g_radio_hover = {};
  g_radio_station = 0;
  g_radio_focus = {0, 0};
  g_radio_tops[0] = g_radio_tops[1] = 0;
  FixRadios();
  StartRadioCheck();
}

void CloseRadios() {
  g_radios_page = false;
  g_radio_sure = false;
  g_menu_none = false;
  g_radio_note.clear();
  g.message.clear();
}

// The files chosen in Windows' dialog, or a folder (its "Choose this folder" button).
void PickSongs(HWND hwnd) {
  std::vector<std::wstring> files;
  std::wstring folder;
  if (!g_pick_test.empty()) {
    std::wstring all = PickTest();
    std::error_code ec;
    if (fs::is_directory(all, ec)) {
      folder = std::exchange(all, {});
    }
    while (!all.empty()) {
      const size_t end = std::min(all.find(L';'), all.size());
      files.push_back(all.substr(0, end));
      all.erase(0, end + 1);
    }
  } else {
    GameDialogEvents events;  // before the dialog: still there when it is let go
    ComPtr<IFileOpenDialog> dialog;
    ComPtr<IFileDialogCustomize> customize;
    DWORD cookie = 0;
    if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog))))
      return;
    const bool button = SUCCEEDED(dialog.As(&customize)) &&
                        SUCCEEDED(customize->AddPushButton(GameDialogEvents::kThisFolder, T(kPickThis))) &&
                        SUCCEEDED(dialog->Advise(&events, &cookie));
    DWORD options = 0;
    dialog->GetOptions(&options);
    dialog->SetOptions(options | FOS_ALLOWMULTISELECT | FOS_FILEMUSTEXIST | FOS_FORCEFILESYSTEM);
    std::wstring kinds;
    for (const wchar_t* kind : pgr4::kSongKinds) kinds += (kinds.empty() ? L"*" : L";*") + std::wstring(kind);
    const COMDLG_FILTERSPEC filters[] = {{L"MP3, WMA, M4A, FLAC, OGG, OPUS, WAV, AIFF", kinds.c_str()},
                                         {L"*.*", L"*.*"}};
    dialog->SetFileTypes(UINT(std::size(filters)), filters);
    dialog->SetTitle(T(kPickSongs));
    // The player's music at first; then where Windows was left.
    PWSTR music = nullptr;
    ComPtr<IShellItem> start;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Music, 0, nullptr, &music)) &&
        SUCCEEDED(SHCreateItemFromParsingName(music, nullptr, IID_PPV_ARGS(&start))))
      dialog->SetDefaultFolder(start.Get());
    CoTaskMemFree(music);
    const HRESULT shown = dialog->Show(hwnd);
    if (button) dialog->Unadvise(cookie);
    folder = events.folder;
    ComPtr<IShellItemArray> chosen;
    DWORD count = 0;
    if (folder.empty() && SUCCEEDED(shown) && SUCCEEDED(dialog->GetResults(&chosen))) chosen->GetCount(&count);
    for (DWORD i = 0; i < count; ++i) {
      ComPtr<IShellItem> item;
      if (FAILED(chosen->GetItemAt(i, &item))) continue;
      if (std::wstring path = PathOf(item.Get()); !path.empty()) files.push_back(std::move(path));
    }
  }
  StartAdding(std::move(files), folder);
}

// The name typed (Form::kStation): the chosen station's new one, or a new station.
void NameStation(const std::wstring& name) {
  g_radio_note.clear();
  pgr4::RadioList list = g_radios;
  if (g_radio_rename) {
    if (!StationNow()) return;
    list.stations[size_t(g_radio_station)].name = name;
    if (SaveRadios(std::move(list))) Log("radios: a station renamed");
    return;
  }
  pgr4::RadioStation station;
  station.id = pgr4::NewRadioNumber(list);
  station.uid = pgr4::NewRadioUid();
  station.name = name;
  if (!station.id) return;
  list.stations.push_back(std::move(station));
  if (!SaveRadios(std::move(list))) return;
  Log(Fmt("radios: a new station, %d now", int(g_radios.stations.size())));
  ChooseStation(int(g_radios.stations.size()) - 1);
  g_radio_focus = {1, kRadioBottom};  // its songs next
  ShowRadioFocus();
}

void DeleteStation() {
  g_radio_sure = false;
  if (!StationNow()) return;
  pgr4::RadioList list = g_radios;
  list.stations.erase(list.stations.begin() + g_radio_station);
  if (!SaveRadios(std::move(list))) return;
  Log(Fmt("radios: a station deleted, %d left", int(g_radios.stations.size())));
  g_radio_tops[1] = 0;
  StationNow();
  g_radio_focus = {0, g_radio_station};
  ShowRadioFocus();
}

void RemoveSong() {
  const std::vector<int> shown = SongsShown();
  if (g_radio_focus.column != 1 || g_radio_focus.line < 0 || g_radio_focus.line >= int(shown.size())) return;
  pgr4::RadioList list = g_radios;
  auto& songs = list.stations[size_t(g_radio_station)].tracks;
  songs.erase(songs.begin() + shown[size_t(g_radio_focus.line)]);
  if (SaveRadios(std::move(list))) Log(Fmt("radios: a song removed, %d left", int(g_radios.Tracks())));
  if (!g_radio_mouse) ShowRadioFocus();
}

// The controller's arrows, the keyboard's. After the mouse, the first press only brings the selection back.
void RadiosMove(int dx, int dy) {
  if (g_radio_adding || g_radio_sure) return;
  g_radio_note.clear();
  if (g_radio_mouse) {
    g_radio_mouse = false;
    ShowRadioFocus();
    return;
  }
  const int column = g_radio_focus.column;
  if (dx < 0 && column == 1) g_radio_focus = {0, g_radio_station};
  if (dx > 0 && column == 0 && StationNow() && (RadioCount(1) || RadioHasBottom(1)))
    g_radio_focus = {1, RadioCount(1) ? 0 : kRadioBottom};
  if (dy) {
    const int count = RadioCount(column), lines = count + RadioHasBottom(column);
    const int from = g_radio_focus.line == kRadioBottom ? count : g_radio_focus.line;
    const int to = lines ? (from + dy + lines) % lines : 0;
    g_radio_focus.line = to == count ? kRadioBottom : to;
    if (column == 0 && to < count) ChooseStation(to);
  }
  ShowRadioFocus();
}

void NewStation() {
  g_radio_rename = false;
  OpenForm(Form::kStation);
}

void RadiosPressA(HWND hwnd) {
  if (g_radio_adding) return;
  if (g_radio_sure) {
    DeleteStation();
    return;
  }
  g_radio_note.clear();
  if (g_radio_mouse) {
    g_radio_mouse = false;
    ShowRadioFocus();
  } else if (g_radio_focus == RadioSpot{0, kRadioBottom}) {
    NewStation();
  } else if (g_radio_focus.column == 0) {
    RadiosMove(1, 0);
  } else if (g_radio_focus.line == kRadioBottom) {
    PickSongs(hwnd);
  }
}

void RadiosPressX(HWND hwnd) {
  if (g_radio_adding || g_radio_sure || !StationNow()) return;
  g_radio_note.clear();
  if (g_radio_focus.column == 1) {
    if (RoomInStation()) PickSongs(hwnd);
  } else if (g_radio_focus.line != kRadioBottom) {
    g_radio_rename = true;
    OpenForm(Form::kStation);
  }
}

void RadiosPressY() {
  if (g_radio_adding || g_radio_sure || !StationNow()) return;
  g_radio_note.clear();
  if (g_radio_focus.column == 1) {
    RemoveSong();
  } else if (g_radio_focus.line != kRadioBottom) {
    g_radio_sure = true;
  }
}

// `out`: the hint clicked, which leaves the page at once.
void RadiosBack(bool out) {
  g_radio_note.clear();
  if (g_radio_adding) {
    g_radio_adding->stop = true;  // its thread ends on its own, unheard
    g_radio_adding.reset();
    Log("radios: adding songs given up");
  } else if (g_radio_sure) {
    g_radio_sure = false;
  } else if (g_radio_focus.column == 1 && !out) {
    g_radio_focus = {0, g_radio_station};
    ShowRadioFocus();
  } else {
    CloseRadios();
  }
}

void PlayNow(HWND hwnd) {
  if (Ready()) Activate(hwnd, Row::kPlay);
}

void Activate(HWND hwnd, Row row) {
  g.message.clear();
  switch (row) {
    case Row::kPlay:
      if (g_precompile) {
        break;  // already preparing the shaders
      } else if (!Ready()) {
        g.message = T(kPlayBlocked);
      } else if (WheelFirst()) {
        break;  // local change (30/12/2026): then here again (WheelAnswer)
      } else if (RadiosFirst()) {
        break;  // local change (28/12/2026): the radios' songs looked for, then here again (PollRadios)
      } else if (!RecordedPipelines().empty() && StartPrecompile()) {
        break;  // the game once the shaders are ready (PollPrecompile)
      } else if (Launch(false)) {
        DestroyWindow(hwnd);
      } else {
        g.message = T(kLaunchFail);
      }
      break;
    case Row::kVcRedist:
      ShellExecuteW(hwnd, L"open", L"https://aka.ms/vs/17/release/vc_redist.x64.exe", nullptr,
                    nullptr, SW_SHOWNORMAL);
      break;
    case Row::kGameDir: {
      // Local change (28/12/2026): or its disc image; one that will not do changes nothing.
      const std::wstring dir = g_iso_offered ? PickGame(hwnd) : PickFolder(hwnd, T(kPickGame));
      if (dir.empty()) break;
      std::error_code ec;
      if (g_iso_offered && !fs::is_directory(dir, ec)) {
        if (const Str fault = IsoFault(ReadIso(dir)); fault != kStrCount) {
          g.message = T(fault);
          break;
        }
      } else if (!fs::is_regular_file(fs::path(dir) / "default.xex", ec)) {
        g.message = T(kNoXex);
        break;
      }
      g.game_dir = dir;
      WriteSetting("game_data_root", Literal(dir));
      break;
    }
    case Row::kUpdate: {
      const std::wstring dir = PickFolder(hwnd, T(kPickUpdate));
      if (dir.empty()) break;
      const int update = UpdateIn(dir);
      if (update == 1 || update == -1) {
        // Extracted (an unknown default.xexp is kept, and shown as such).
        g.update_dir = dir;
        g.content_dir.clear();
      } else if (update == 2) {
        // A package: installed from there at start (content_root).
        g.content_dir = dir;
        g.update_dir.clear();
      } else {
        g.message = T(kNoTu);
        break;
      }
      WriteSetting("update_data_root", Literal(g.update_dir));
      WriteSetting("content_root", Literal(g.content_dir));
      break;
    }
    case Row::kDlc: {
      const std::wstring dir = PickFolder(hwnd, T(kPickDlc));
      if (dir.empty()) break;
      const int count = DlcPackagesIn(dir);
      if (!count) {
        g.message = T(kNoDlc);
        break;
      }
      g.dlc_dir = dir;
      g.dlc_count = count;
      WriteSetting("dlc_root", Literal(dir));
      break;
    }
    case Row::kName:
      OpenForm(Form::kPlayer);  // local change (27/12/2026)
      break;
    case Row::kLanguage:
    case Row::kNetwork:
    case Row::kVolumetric:
    case Row::kMultithread:
      Step(row, 1);
      break;
    case Row::kOptions:
      OpenOptions();  // local change (28/12/2026): its page
      break;
    case Row::kRadios:
      OpenRadios();  // local change (28/12/2026): its page
      break;
    case Row::kKeyboard:
      OpenKeys();  // local change (10/12/2026): its page
      break;
    case Row::kWheel:
      OpenWheel();  // local change (30/12/2026): its question first
      break;
    case Row::kQuit:
      DestroyWindow(hwnd);
      break;
    case Row::kNewVersion:
      ShowChangelog();  // its A starts the update (05/12/2026)
      break;
  }
  Check();
  BuildRows();
}

// ---------------------------------------------------------------------------------------------
// Drawing.

constexpr float kWidth = 1040, kHeight = 600;  // DIPs
constexpr D2D1_COLOR_F kRed = {0.80f, 0.05f, 0.09f, 1};
constexpr D2D1_COLOR_F kDarkRed = {0.55f, 0.02f, 0.05f, 1};
constexpr D2D1_COLOR_F kInk = {0.10f, 0.10f, 0.11f, 1};
constexpr D2D1_COLOR_F kGrey = {0.42f, 0.42f, 0.45f, 1};
constexpr D2D1_COLOR_F kWhite = {1, 1, 1, 1};
constexpr D2D1_COLOR_F kGreen = {0.13f, 0.62f, 0.22f, 1};
constexpr D2D1_COLOR_F kYellow = {0.93f, 0.66f, 0.04f, 1};

ComPtr<ID2D1Factory> g_d2d;
ComPtr<IDWriteFactory> g_dwrite;
ComPtr<ID2D1HwndRenderTarget> g_target;
ID2D1RenderTarget* g_render = nullptr;  // the target being drawn on
ComPtr<ID2D1SolidColorBrush> g_brush;
ComPtr<ID2D1LinearGradientBrush> g_backdrop;
ComPtr<IDWriteTextFormat> g_title_small, g_title_big, g_menu, g_menu_small, g_menu_big, g_value,
    g_name, g_help,
    g_small, g_value_small, g_badge, g_option_long,  // the last: the OPTIONS page's longest names (28/12/2026)
    g_radio_badge, g_radio_name, g_radio_song, g_radio_said;  // MY RADIOS (28/12/2026): cut by "…"
ComPtr<IDWriteInlineObject> g_ellipsis;
float g_dpi = 96;
int g_hover_button = -1;  // 0 minimize, 1 close
double g_time = 0;

ComPtr<IDWriteTextFormat> Format(const wchar_t* family, DWRITE_FONT_WEIGHT weight,
                                 DWRITE_FONT_STYLE style, float size) {
  ComPtr<IDWriteTextFormat> format;
  g_dwrite->CreateTextFormat(family, nullptr, weight, style, DWRITE_FONT_STRETCH_NORMAL, size,
                             L"", &format);
  format->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
  format->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
  return format;
}

void CreateFormats() {
  g_title_small = Format(L"Segoe UI Black", DWRITE_FONT_WEIGHT_BLACK, DWRITE_FONT_STYLE_ITALIC, 24);
  g_title_big = Format(L"Segoe UI Black", DWRITE_FONT_WEIGHT_BLACK, DWRITE_FONT_STYLE_ITALIC, 62);
  g_menu = Format(L"Segoe UI Black", DWRITE_FONT_WEIGHT_BLACK, DWRITE_FONT_STYLE_ITALIC, 25);
  g_menu_small = Format(L"Segoe UI Black", DWRITE_FONT_WEIGHT_BLACK, DWRITE_FONT_STYLE_ITALIC, 19);
  g_menu_big = Format(L"Segoe UI Black", DWRITE_FONT_WEIGHT_BLACK, DWRITE_FONT_STYLE_ITALIC, 36);
  g_value = Format(L"Segoe UI", DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STYLE_ITALIC, 15);
  g_name = Format(L"Segoe UI", DWRITE_FONT_WEIGHT_BOLD, DWRITE_FONT_STYLE_NORMAL, 18);
  g_help = Format(L"Segoe UI", DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STYLE_ITALIC, 17);
  g_help->SetWordWrapping(DWRITE_WORD_WRAPPING_WRAP);
  g_help->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_FAR);  // DrawHelp
  g_small = Format(L"Segoe UI", DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STYLE_ITALIC, 14);
  g_value_small = Format(L"Segoe UI", DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STYLE_ITALIC, 13);  // 29/12/2026
  g_badge = Format(L"Segoe UI Black", DWRITE_FONT_WEIGHT_BLACK, DWRITE_FONT_STYLE_ITALIC, 20);
  g_badge->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
  g_option_long = Format(L"Segoe UI Black", DWRITE_FONT_WEIGHT_BLACK, DWRITE_FONT_STYLE_ITALIC, 16);
  g_dwrite->CreateEllipsisTrimmingSign(g_value.Get(), &g_ellipsis);
  DWRITE_TRIMMING trimming = {DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0};
  g_value->SetTrimming(&trimming, g_ellipsis.Get());
  g_small->SetTrimming(&trimming, g_ellipsis.Get());
  g_radio_badge = Format(L"Segoe UI Black", DWRITE_FONT_WEIGHT_BLACK, DWRITE_FONT_STYLE_ITALIC, 20);
  g_radio_name = Format(L"Segoe UI Black", DWRITE_FONT_WEIGHT_BLACK, DWRITE_FONT_STYLE_ITALIC, 19);
  g_radio_song = Format(L"Segoe UI", DWRITE_FONT_WEIGHT_BOLD, DWRITE_FONT_STYLE_NORMAL, 16);
  g_radio_said = Format(L"Segoe UI", DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STYLE_ITALIC, 15);
  g_radio_said->SetWordWrapping(DWRITE_WORD_WRAPPING_WRAP);
  for (IDWriteTextFormat* format : {g_radio_badge.Get(), g_radio_name.Get(), g_radio_song.Get()})
    format->SetTrimming(&trimming, g_ellipsis.Get());
}

void CreateTarget(HWND hwnd) {
  if (g_target) return;
  RECT rc;
  GetClientRect(hwnd, &rc);
  g_d2d->CreateHwndRenderTarget(
      D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT,
                                   D2D1::PixelFormat(DXGI_FORMAT_UNKNOWN, D2D1_ALPHA_MODE_UNKNOWN),
                                   g_dpi, g_dpi),
      D2D1::HwndRenderTargetProperties(hwnd, D2D1::SizeU(rc.right, rc.bottom)), &g_target);
  g_target->CreateSolidColorBrush(kInk, &g_brush);
  const D2D1_GRADIENT_STOP stops[] = {{0, {0.97f, 0.97f, 0.97f, 1}},
                                      {0.6f, {0.90f, 0.90f, 0.91f, 1}},
                                      {1, {0.80f, 0.80f, 0.82f, 1}}};
  ComPtr<ID2D1GradientStopCollection> collection;
  g_target->CreateGradientStopCollection(stops, 3, &collection);
  g_target->CreateLinearGradientBrush(
      D2D1::LinearGradientBrushProperties(D2D1::Point2F(0, 0), D2D1::Point2F(0, kHeight)),
      collection.Get(), &g_backdrop);
}

ID2D1SolidColorBrush* Brush(D2D1_COLOR_F color, float alpha = 1) {
  color.a *= alpha;
  g_brush->SetColor(color);
  return g_brush.Get();
}

// A parallelogram leaning right by `skew` DIPs over its height.
void FillSlanted(float left, float top, float right, float bottom, float skew, ID2D1Brush* brush) {
  ComPtr<ID2D1PathGeometry> path;
  g_d2d->CreatePathGeometry(&path);
  ComPtr<ID2D1GeometrySink> sink;
  path->Open(&sink);
  sink->BeginFigure(D2D1::Point2F(left + skew, top), D2D1_FIGURE_BEGIN_FILLED);
  sink->AddLine(D2D1::Point2F(right + skew, top));
  sink->AddLine(D2D1::Point2F(right, bottom));
  sink->AddLine(D2D1::Point2F(left, bottom));
  sink->EndFigure(D2D1_FIGURE_END_CLOSED);
  sink->Close();
  g_render->FillGeometry(path.Get(), brush);
}

void FillTriangle(D2D1_POINT_2F a, D2D1_POINT_2F b, D2D1_POINT_2F c, ID2D1Brush* brush) {
  ComPtr<ID2D1PathGeometry> path;
  g_d2d->CreatePathGeometry(&path);
  ComPtr<ID2D1GeometrySink> sink;
  path->Open(&sink);
  sink->BeginFigure(a, D2D1_FIGURE_BEGIN_FILLED);
  sink->AddLine(b);
  sink->AddLine(c);
  sink->EndFigure(D2D1_FIGURE_END_CLOSED);
  sink->Close();
  g_render->FillGeometry(path.Get(), brush);
}

void Text(const std::wstring& text, IDWriteTextFormat* format, D2D1_RECT_F rect,
          D2D1_COLOR_F color, DWRITE_TEXT_ALIGNMENT align = DWRITE_TEXT_ALIGNMENT_LEADING) {
  format->SetTextAlignment(align);
  g_render->DrawTextW(text.c_str(), UINT32(text.size()), format, rect, Brush(color),
                      D2D1_DRAW_TEXT_OPTIONS_CLIP);
}

// The game's outlined headings: the outline drawn around, then the fill.
void OutlinedText(const std::wstring& text, IDWriteTextFormat* format, D2D1_RECT_F rect,
                  D2D1_COLOR_F fill, D2D1_COLOR_F outline, float width) {
  format->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
  for (int i = 0; i < 12; ++i) {
    const float a = float(i) * 3.14159265f / 6;
    const D2D1_RECT_F r = {rect.left + width * std::cos(a), rect.top + width * std::sin(a),
                           rect.right + width * std::cos(a), rect.bottom + width * std::sin(a)};
    g_render->DrawTextW(text.c_str(), UINT32(text.size()), format, r, Brush(outline));
  }
  g_render->DrawTextW(text.c_str(), UINT32(text.size()), format, rect, Brush(fill));
}

float TextWidth(const std::wstring& text, IDWriteTextFormat* format) {
  ComPtr<IDWriteTextLayout> layout;
  g_dwrite->CreateTextLayout(text.c_str(), UINT32(text.size()), format, 2000, 200, &layout);
  DWRITE_TEXT_METRICS metrics = {};
  layout->GetMetrics(&metrics);
  return metrics.widthIncludingTrailingWhitespace;
}

// Layout.
constexpr float kMenuLeft = 48, kMenuRight = 590, kMenuTop = 182, kRowHeight = 41,
                kPlayHeight = 58;
constexpr D2D1_RECT_F kPanel = {632, 186, 1000, 470};
constexpr D2D1_RECT_F kMinimize = {948, 10, 984, 40}, kClose = {990, 10, 1030, 40};

// Local change (27/12/2026): the checks' bottom (DrawPanel's), and the online account's card under
// them (it only shows: X opens the page), the window as tall as without it.
float PanelBottom() {
  const bool show_update = !kHasBuiltInUpdate || (g.game_ok && !g.update_ok);
  return kPanel.top + 50 + (show_update ? 4 : 3) * 58.0f + 8;
}
constexpr float kAccountCard = 90;
D2D1_RECT_F AccountCardRect() {
  const float top = PanelBottom() + 12;
  return {kPanel.left, top, kPanel.right, top + kAccountCard};
}

D2D1_RECT_F RowRect(int i) {
  float top = kMenuTop;
  for (int k = 0; k < i; ++k) top += g_rows[k] == Row::kPlay ? kPlayHeight + 8 : kRowHeight;
  const float height = g_rows[i] == Row::kPlay ? kPlayHeight : kRowHeight - 6;
  return {kMenuLeft, top, kMenuRight, top + height};
}

// Local change (10/12/2026): the KEYBOARD page's 14 rows from the menu's top, its help under them;
// on a row a button's name, then its two keys, on the left half and on the right one.
constexpr float kKeysRow = 28, kKeysHalf = 464, kKeysRight = 536, kKeysName = 164, kKeysCell = 146;

float KeysHelpTop() { return kMenuTop + (kKeyRows + 1) * kKeysRow + 6; }

D2D1_RECT_F KeyItemRect(int row, int col) {
  const float top = kMenuTop + row * kKeysRow, bottom = top + kKeysRow - 4;
  const float half = col < 2 ? kMenuLeft : kKeysRight;
  if (row == 0) return {half, top, half + kKeysHalf, bottom};
  const float left = half + kKeysName + (col & 1) * (kKeysCell + 8);
  return {left, top, left + kKeysCell, bottom};
}


// Local change (10/12/2026): the keyboard's choice: off, player 1, player 2.
std::wstring KeyboardValue() {
  return g.keyboard == 1 ? T(kKeysPlayer1) : g.keyboard == 2 ? T(kKeysPlayer2) : T(kKeysOff);
}

std::wstring RowLabel(Row row) {
  switch (row) {
    case Row::kPlay: return T(kPlay);
    case Row::kVcRedist: return T(kVcRedist);
    case Row::kGameDir: return T(g_iso_offered ? kGameIso : kGameDir);
    case Row::kUpdate: return T(kUpdate);
    case Row::kDlc: return T(kDlc);
    case Row::kName: return T(kName);
    case Row::kLanguage: return T(kLanguage);
    case Row::kNetwork: return T(kNetwork);
    case Row::kOptions: return T(kOptions);
    case Row::kVolumetric: return T(kVolumetric);
    case Row::kMultithread: return T(kMultithread);
    case Row::kRadios: return T(kRadios);
    case Row::kKeyboard: return T(kKeyboard);
    case Row::kWheel: return T(kWheel);
    case Row::kQuit: return T(kQuit);
    case Row::kNewVersion: return T(kNewVersion);
  }
  return {};
}

std::wstring RowHelp(Row row) {
  switch (row) {
    case Row::kPlay: return T(kPlayHelp);
    case Row::kVcRedist: return T(kVcRedistHelp);
    case Row::kGameDir: return T(g_iso_offered ? kGameIsoHelp : kGameDirHelp);
    case Row::kUpdate: return T(kUpdateHelp);
    case Row::kDlc: return T(kDlcHelp);
    case Row::kName: return T(kNameHelp);
    case Row::kLanguage: return T(kLanguageHelp);
    case Row::kNetwork: return T(kNetworkHelp);
    case Row::kOptions: return T(kOptionsHelp);
    case Row::kVolumetric: return T(kVolumetricHelp);
    case Row::kMultithread: return T(kMultithreadHelp);
    case Row::kRadios: return T(kRadiosHelp);
    case Row::kKeyboard: return T(kKeyboardHelp);
    case Row::kWheel: return T(kWheelHelp);
    case Row::kQuit: return T(kQuitHelp);
    case Row::kNewVersion:
      return g_dev_build || CurrentRelease().zip_url.empty() ? T(kNewVersionPageHelp)
                                                             : T(kNewVersionHelp);
  }
  return {};
}

std::wstring RowValue(Row row) {
  switch (row) {
    case Row::kGameDir: return g.game_dir.empty() ? T(kNotSet) : g.game_dir;
    case Row::kUpdate: {
      const std::wstring& dir = !g.update_dir.empty() ? g.update_dir : g.content_dir;
      if (!dir.empty()) return dir;
      return g.update_ok ? g.update_text : T(kNotSet);
    }
    case Row::kDlc:
      return g.dlc_dir.empty() ? T(kNotSet)
                               : std::to_wstring(g.dlc_count) + L" DLC  " + g.dlc_dir;
    case Row::kName: return g.profile;
    case Row::kLanguage: return kLanguages[g.language].name;
    case Row::kNetwork:
      return g.network ? g.adapters[g.network - 1].name + L" " + g.adapters[g.network - 1].ip
                       : T(kAuto);
    case Row::kVolumetric: return g.volumetric ? T(kEffectsOn) : T(kEffectsOff);
    case Row::kMultithread: return g.multithread ? T(kOneOn) : T(kOneOff);
    case Row::kRadios:
      return g_radios.stations.empty() ? std::wstring() : Counted(kStations, int(g_radios.stations.size()));
    case Row::kKeyboard: return KeyboardValue();
    case Row::kWheel: return WheelValue();
    case Row::kNewVersion:
      return L"V" + Widen(g_version) + L"  →  V" + Widen(CurrentRelease().version);
    default: return {};
  }
}

bool IsSpinner(Row row) {
  return row == Row::kLanguage || row == Row::kNetwork || row == Row::kVolumetric ||
         row == Row::kMultithread;
}

// Local change (24/11/2026, Tazz: « affiche le texte sur la totalité de la longueur et les boutons
// en dessous »): the help line spans the menu's left edge to the panel's right one, the button
// hints under it, and the window as tall as the tallest help needs (each language, each row of
// these rows, PLAY counted before it shows so a check does not move it); 600 at least.
constexpr float kHelpRight = 1000;
float g_height = kHeight;            // the window's height, DIPs
float g_help_height = 50;            // the help box's height
float g_hints_y = 560;               // the button hints' top
std::vector<Row> g_fitted_rows;      // the rows those were measured for

float HelpHeight(const std::wstring& text) {
  ComPtr<IDWriteTextLayout> layout;
  g_dwrite->CreateTextLayout(text.c_str(), UINT32(text.size()), g_help.Get(), kHelpRight - kMenuLeft,
                             2000, &layout);
  DWRITE_TEXT_METRICS metrics = {};
  layout->GetMetrics(&metrics);
  return metrics.height;
}

// Local change (27/12/2026): the online account's card counted.
float CardBottom() { return g_account_offered ? AccountCardRect().bottom : 0; }

void FitLayout() {
  if (g_rows == g_fitted_rows) return;
  g_fitted_rows = g_rows;
  const bool play = !g_rows.empty() && g_rows.front() == Row::kPlay;
  // Local change (10/12/2026): the KEYBOARD page's help as low as its rows need, the window the
  // same height on both pages.
  const float top = std::max({498.0f, KeysHelpTop(), CardBottom() + 8,
                              RowRect(int(g_rows.size()) - 1).bottom + 8 +
                                  (play ? 0 : kPlayHeight + 8) +
                                  (g_wheel_offered && !g_wheel_plugged ? kRowHeight : 0)});  // 30/12/2026
  float help = 50;
  const wchar_t* const* texts = g_texts;
  const bool playstation = g_playstation;
  for (const auto& language : kTexts) {
    g_texts = language;
    for (bool ps : {false, true}) {  // the PlayStation wording of some helps too
      g_playstation = ps;
      help = std::max({help, HelpHeight(T(kPlayHelp)), HelpHeight(T(kNameInvalid))});
      for (Row row : g_rows) help = std::max(help, HelpHeight(RowHelp(row)));
      for (Str s : {kKeyboardUseHelp, kDefaultKeysHelp, kBindHelp, kPressKey, kKeyTaken,
                    kKeyUnusable, kDefaultKeysAsk})  // local change (10/12/2026)
        help = std::max(help, HelpHeight(T(s)));
      if (g_wheel_offered)  // local change (30/12/2026)
        for (Str s : {kWheelHelp, kWheelGameRuns}) help = std::max(help, HelpHeight(T(s)));
      if (g_options_offered) {  // local change (28/12/2026): the OPTIONS page's
        for (int i = 0; i < kOptionCount; ++i)
          help = std::max(help, HelpHeight(T(OptionHelp(Option(i)))));
        for (Str s : {kOptionsGameRuns, kHdNoPackHelp, kMsaaHelp, kQualityHelp, kFgMsaaHelp, kFgCardHelp,
                      kFgNoneHelp, kPcTestHelp, kPcTestDone, kPcTestWeak, kPcTestSame, kPcTestFailed,
                      kPcTestApplied})
          help = std::max(help, HelpHeight(T(s)));
      }
      if (g_radios_offered) {  // local change (28/12/2026): the MY RADIOS page's, the longest there can be
        const int index = int(&language - kTexts);
        for (Str s : {kRadiosHelp, kStationsHelp, kSongsHelp, kStationNameHelp, kSongsNone, kStationsMost,
                      kRadiosDamaged, kRadiosNotSaved, kRadiosGameRuns, kSongsChecking})
          help = std::max(help, HelpHeight(T(s)));
        help = std::max({help, HelpHeight(Counted(kRadioAsk, 40, index, std::wstring(pgr4::kStationName, L'O'))),
                         HelpHeight(Counted(kSongsAway, 40, index)), HelpHeight(Counted(kSongsGone, 190, index)),
                         HelpHeight(SongsSaid(40, 999, false, 99, 99, 0, index))});
      }
      if (g_account_offered)  // local change (27/12/2026): the online account's
        for (Str s : {kAccountHelp, kAccountCreateHelp, kAccountSignInHelp, kAccountChangeHelp, kAccountSignOutHelp,
                      kAccountDeleteHelp, kAccountDeleteAsk, kFieldNameHelp, kFieldNewHelp,
                      kFieldAgainHelp, kFieldPasswordHelp, kAccountCreated, kErrNameTaken,
                      kErrMismatch, kErrChars, kErrOffline, kErrTooMany, kErrFile, kErrGameRuns,
                      kErrWrong, kErrWrongPassword, kErrWeak, kErrBlocked, kErrNoAccount, kErrFailed})
          help = std::max(help, HelpHeight(T(s)));
    }
  }
  g_texts = texts;
  g_playstation = playstation;
  g_help_height = std::ceil(help) + 2;
  g_hints_y = std::max(560.0f, top + g_help_height + 8);
  g_height = std::max(kHeight, g_hints_y + 40);
}

// Local change (27/12/2026, Tazz: « que tout tienne bien dans le launcher sur toutes les
// résolutions »): 1040 x 680 at the monitor's scale is more than some screens have over their
// taskbar (1920x1080 at 175 %: 1097 x 569): the window's top and its hints were out of them. Drawn
// smaller there, just enough to be whole; at the monitor's scale where it fits, as before. Off:
// pgr4_launcher_fit_screen = false.
bool g_fit_screen = true;
float g_screen_dpi = 96;  // the monitor's scale; g_dpi: the one drawn at
bool g_moving = false;    // the window being moved: fitted once let go, wholly on one monitor
// Tests: --screen_test=<width>x<height>@<percent>, a screen in place of the real one, its taskbar
// 48 DIPs high; --screen_test_next=<the same>: 1 s later the window goes to that one, by the
// message Windows sends.
RECT g_screen_test = {}, g_screen_test_next = {};
float g_screen_test_dpi = 0, g_screen_test_next_dpi = 0;

void ParseScreen(const wchar_t* text, RECT& work, float& dpi) {
  int width = 0, height = 0, percent = 0;
  if (swscanf_s(text, L"%dx%d@%d", &width, &height, &percent) != 3 || percent <= 0) return;
  dpi = 96 * percent / 100.0f;
  work = {0, 0, width, height - LONG(48 * dpi / 96)};
}

// The monitor's part free of the taskbar.
RECT WorkArea(HMONITOR monitor) {
  if (g_screen_test_dpi > 0) return g_screen_test;
  MONITORINFO info = {sizeof(info)};
  GetMonitorInfoW(monitor, &info);
  return info.rcWork;
}

float FittedDpi(const RECT& work) {
  const float width = float(work.right - work.left), height = float(work.bottom - work.top);
  if (!g_fit_screen || width <= 0 || height <= 0) return g_screen_dpi;
  return std::min({g_screen_dpi, width * 96 / kWidth, height * 96 / g_height});
}

SIZE WindowSize() { return {LONG(kWidth * g_dpi / 96), LONG(g_height * g_dpi / 96)}; }

void LogWindow(HWND hwnd, const RECT& work) {
  RECT at = {};
  GetWindowRect(hwnd, &at);
  Log(Fmt("window: %ldx%ld at %ld %ld, drawn at %.1f%%; the screen: %ldx%ld free at %ld %ld, scale %.0f%%",
          at.right - at.left, at.bottom - at.top, at.left, at.top, g_dpi * 100 / 96,
          work.right - work.left, work.bottom - work.top, work.left, work.top,
          g_screen_dpi * 100 / 96));
}

// The window to g_height (the rows changed: a check) and to its screen; when its size changes, moved
// if it would stick out.
void FitWindow(HWND hwnd) {
  FitLayout();
  if (g_fit_screen && (g_moving || IsIconic(hwnd))) return;
  const RECT work = WorkArea(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST));
  const float dpi = FittedDpi(work);
  if (dpi != g_dpi) {
    g_dpi = dpi;
    if (g_target) g_target->SetDpi(dpi, dpi);
  }
  const SIZE size = WindowSize();
  RECT rc;
  GetClientRect(hwnd, &rc);
  if (rc.right == size.cx && rc.bottom == size.cy) return;
  RECT at;
  GetWindowRect(hwnd, &at);
  if (g_fit_screen) {
    at.left = std::max(work.left, std::min(at.left, work.right - size.cx));
    at.top = std::max(work.top, std::min(at.top, work.bottom - size.cy));
  }
  SetWindowPos(hwnd, nullptr, at.left, at.top, size.cx, size.cy, SWP_NOZORDER | SWP_NOACTIVATE);
  LogWindow(hwnd, work);
}

void DrawBackdrop() {
  g_backdrop->SetEndPoint(D2D1::Point2F(0, g_height));
  g_render->FillRectangle(D2D1::RectF(0, 0, kWidth, g_height), g_backdrop.Get());
  // Wide pale bands drifting right, like the front end's backdrops.
  const float drift = float(std::fmod(g_time * 12.0, 260.0));
  for (int i = -2; i < 7; ++i) {
    const float x = i * 260.0f + drift;
    FillSlanted(x, 0, x + 120, g_height, 340, Brush(kWhite, 0.35f));
  }
  // Speed lines in the bottom right corner.
  for (int i = 0; i < 6; ++i) {
    const float x = 760 + i * 46.0f;
    const float phase = float(std::fmod(g_time * 0.8 + i * 0.37, 1.0));
    FillSlanted(x, 492, x + 18 + 10 * phase, g_height, -90, Brush(kRed, 0.05f + 0.07f * i / 5));
  }
  // The red rule under the heading.
  FillSlanted(0, 160, 700, 166, 6, Brush(kRed));
  FillSlanted(700, 160, kWidth, 166, 6, Brush(kInk, 0.12f));
}

// The title screen's logo with its 2026 tag, decoded here: the launcher's own version
// (textures\launcher_logo.bin, the tag centred under PROJECT GOTHAM RACING; no texture hash, so the
// game leaves it), else the game's logo texture as the release replaces it
// (textures\7463904A23B98655.bin, the tag under the 4). Both 1024x512 BC3, one level; made by
// tools/logo_2026/make_logo.py. The part holding the logo and the tag.
constexpr uint32_t kLogoWidth = 1024, kLogoHeight = 512;
constexpr D2D1_RECT_F kLaunchLogoSource = {12, 128, 1022, 474};
constexpr D2D1_RECT_F kGameLogoSource = {12, 128, 1022, 508};
D2D1_RECT_F g_logo_source = kLaunchLogoSource;

// One BC3 (DXT5) block's 16 texels as premultiplied BGRA.
void DecodeBc3Block(const uint8_t* block, uint8_t out[16][4]) {
  uint8_t alpha[8] = {block[0], block[1]};
  if (alpha[0] > alpha[1]) {
    for (int i = 1; i < 7; ++i) alpha[i + 1] = uint8_t(((7 - i) * alpha[0] + i * alpha[1]) / 7);
  } else {
    for (int i = 1; i < 5; ++i) alpha[i + 1] = uint8_t(((5 - i) * alpha[0] + i * alpha[1]) / 5);
    alpha[6] = 0;
    alpha[7] = 255;
  }
  uint64_t alpha_bits = 0;
  for (int i = 0; i < 6; ++i) alpha_bits |= uint64_t(block[2 + i]) << (8 * i);
  const uint16_t c0 = uint16_t(block[8] | block[9] << 8), c1 = uint16_t(block[10] | block[11] << 8);
  int colors[4][3];
  for (int k = 0; k < 2; ++k) {
    const uint16_t c = k ? c1 : c0;
    colors[k][0] = (c >> 11 & 31) * 255 / 31;
    colors[k][1] = (c >> 5 & 63) * 255 / 63;
    colors[k][2] = (c & 31) * 255 / 31;
  }
  for (int j = 0; j < 3; ++j) {
    colors[2][j] = (2 * colors[0][j] + colors[1][j]) / 3;
    colors[3][j] = (colors[0][j] + 2 * colors[1][j]) / 3;
  }
  const uint32_t color_bits = uint32_t(block[12]) | uint32_t(block[13]) << 8 |
                              uint32_t(block[14]) << 16 | uint32_t(block[15]) << 24;
  for (int t = 0; t < 16; ++t) {
    const int a = alpha[alpha_bits >> (3 * t) & 7];
    const int* rgb = colors[color_bits >> (2 * t) & 3];
    out[t][0] = uint8_t(rgb[2] * a / 255);  // B
    out[t][1] = uint8_t(rgb[1] * a / 255);  // G
    out[t][2] = uint8_t(rgb[0] * a / 255);  // R
    out[t][3] = uint8_t(a);
  }
}

// The logo's bitmap for the target being drawn on (made once per target), null without the file.
ID2D1Bitmap* LogoBitmap() {
  static ID2D1RenderTarget* made_for = nullptr;
  static ComPtr<ID2D1Bitmap> bitmap;
  static std::vector<uint8_t> pixels;
  static bool read = false;
  if (!read) {
    read = true;
    const size_t want = size_t(kLogoWidth / 4) * (kLogoHeight / 4) * 16;
    std::vector<uint8_t> blocks;
    for (const char* file : {"launcher_logo.bin", "7463904A23B98655.bin"}) {
      std::ifstream in(g_dir / "textures" / file, std::ios::binary);
      blocks.assign(std::istreambuf_iterator<char>(in), {});
      if (blocks.size() == want) break;
      g_logo_source = kGameLogoSource;
    }
    if (blocks.size() == want) {
      pixels.resize(size_t(kLogoWidth) * kLogoHeight * 4);
      uint8_t texels[16][4];
      for (uint32_t by = 0; by < kLogoHeight / 4; ++by)
        for (uint32_t bx = 0; bx < kLogoWidth / 4; ++bx) {
          DecodeBc3Block(blocks.data() + (size_t(by) * (kLogoWidth / 4) + bx) * 16, texels);
          for (int t = 0; t < 16; ++t)
            std::memcpy(&pixels[((size_t(by) * 4 + t / 4) * kLogoWidth + bx * 4 + t % 4) * 4],
                        texels[t], 4);
        }
    }
  }
  if (pixels.empty()) return nullptr;
  if (made_for != g_render) {
    made_for = g_render;
    bitmap.Reset();
    g_render->CreateBitmap(D2D1::SizeU(kLogoWidth, kLogoHeight), pixels.data(), kLogoWidth * 4,
                           D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,
                                                                    D2D1_ALPHA_MODE_PREMULTIPLIED)),
                           &bitmap);
  }
  return bitmap.Get();
}

void DrawHeader() {
  if (ID2D1Bitmap* logo = LogoBitmap()) {
    // The logo over the heading's height (the red rule at 160).
    const float height = 150;
    const D2D1_RECT_F& source = g_logo_source;
    const float width = height * (source.right - source.left) / (source.bottom - source.top);
    g_render->DrawBitmap(logo, {36, 6, 36 + width, 6 + height}, 1.0f,
                         D2D1_BITMAP_INTERPOLATION_MODE_LINEAR, source);
  } else {
    Text(L"PROJECT GOTHAM", g_title_small.Get(), {50, 20, 600, 52}, kInk);
    OutlinedText(L"RACING 4", g_title_big.Get(), {44, 44, 600, 128}, kWhite, kRed, 3);
    const float x = 52 + TextWidth(L"RACING 4", g_title_big.Get()) + 10;
    FillSlanted(x, 80, x + 54, 112, 10, Brush(kRed));
    Text(L"PC", g_badge.Get(), {x + 2, 80, x + 62, 112}, kWhite, DWRITE_TEXT_ALIGNMENT_CENTER);
  }
  if (!g.profile.empty()) {
    Text(g.profile, g_menu.Get(), {600, 112, 1000, 150}, kInk, DWRITE_TEXT_ALIGNMENT_TRAILING);
  }
  // Minimize and close.
  if (g_hover_button == 0) g_render->FillRectangle(kMinimize, Brush(kInk, 0.10f));
  g_render->DrawLine({960, 25}, {972, 25}, Brush(kInk), 1.5f);
  // Local change (24/11/2026): no close while the shaders are prepared (it does nothing then).
  if (g_precompile || g_show_precompile || UpdateBusy()) return;
  if (g_hover_button == 1) g_render->FillRectangle(kClose, Brush(kRed));
  const D2D1_COLOR_F cross = g_hover_button == 1 ? kWhite : kInk;
  g_render->DrawLine({1004, 19}, {1016, 31}, Brush(cross), 1.5f);
  g_render->DrawLine({1016, 19}, {1004, 31}, Brush(cross), 1.5f);
}

void DrawAccountCard(D2D1_RECT_F r);  // local change (27/12/2026)

void DrawMenu() {
  if (g_account_offered) DrawAccountCard(AccountCardRect());  // local change (27/12/2026)
  for (int i = 0; i < int(g_rows.size()); ++i) {
    const Row row = g_rows[i];
    const D2D1_RECT_F r = RowRect(i);
    const bool selected = !g_menu_none && i == g_selected;
    const bool play = row == Row::kPlay;
    const bool disabled = play && !Ready();
    if (selected) {
      FillSlanted(r.left - 14, r.top, r.right, r.bottom, 14, Brush(disabled ? kGrey : kRed));
      FillSlanted(r.right + 4, r.top, r.right + 14, r.bottom, 14,
                  Brush(disabled ? kGrey : kDarkRed));
    } else if (play) {
      FillSlanted(r.left - 14, r.top, r.right, r.bottom, 14, Brush(kInk, 0.08f));
    }
    const D2D1_COLOR_F ink = selected ? kWhite : disabled ? kGrey : kInk;
    // Local change (28/12/2026): the graphics options' row has no value beside its name: never smaller.
    const bool narrow = row != Row::kOptions && TextWidth(RowLabel(row), g_menu.Get()) > 280;
    IDWriteTextFormat* format = play     ? g_menu_big.Get()
                                : narrow ? g_menu_small.Get()
                                         : g_menu.Get();
    if (play && !disabled && !selected) {
      OutlinedText(RowLabel(row), format, {r.left + 12, r.top, r.right, r.bottom}, kWhite, kRed,
                   2);
    } else {
      Text(RowLabel(row), format, {r.left + 12, r.top, r.right, r.bottom}, ink);
    }
    const float label_width = TextWidth(RowLabel(row), format);
    const float value_left = std::min(std::max(r.left + 40 + label_width, 330.0f), 400.0f);
    const std::wstring value = RowValue(row);
    if (value.empty()) continue;
    if (IsSpinner(row)) {
      // The game's spinner: the value between two red arrows.
      const float right = r.right - 16, cy = (r.top + r.bottom) / 2;
      const D2D1_COLOR_F arrow = selected ? kWhite : kRed;
      FillTriangle({value_left, cy}, {value_left + 9, cy - 8}, {value_left + 9, cy + 8},
                   Brush(arrow));
      FillTriangle({right, cy}, {right - 9, cy - 8}, {right - 9, cy + 8}, Brush(arrow));
      Text(value, g_value.Get(), {value_left + 14, r.top, right - 14, r.bottom}, ink,
           DWRITE_TEXT_ALIGNMENT_CENTER);
    } else {
      Text(value, g_value.Get(), {value_left, r.top, r.right - 16, r.bottom},
           selected ? kWhite : kGrey, DWRITE_TEXT_ALIGNMENT_TRAILING);
    }
  }
}

void DrawCheck(float y, const wchar_t* label, bool ok, const std::wstring& detail) {
  const D2D1_ELLIPSE dot = {{kPanel.left + 30, y + 14}, 9, 9};
  g_render->FillEllipse(dot, Brush(ok ? kGreen : kRed));
  if (ok) {
    g_render->DrawLine({dot.point.x - 4.5f, dot.point.y}, {dot.point.x - 1, dot.point.y + 4},
                       Brush(kWhite), 2);
    g_render->DrawLine({dot.point.x - 1, dot.point.y + 4}, {dot.point.x + 5, dot.point.y - 4},
                       Brush(kWhite), 2);
  } else {
    g_render->DrawLine({dot.point.x - 4, dot.point.y - 4}, {dot.point.x + 4, dot.point.y + 4},
                       Brush(kWhite), 2);
    g_render->DrawLine({dot.point.x + 4, dot.point.y - 4}, {dot.point.x - 4, dot.point.y + 4},
                       Brush(kWhite), 2);
  }
  Text(label, g_menu.Get(), {kPanel.left + 50, y - 2, kPanel.right - 16, y + 30}, kInk);
  Text(detail, g_small.Get(), {kPanel.left + 50, y + 28, kPanel.right - 16, y + 48},
       ok ? kGrey : kRed);
}

void DrawPanel() {
  // Local change (10/12/2026): no controller check (Ready).
  const float bottom = PanelBottom();  // local change (27/12/2026)
  FillSlanted(kPanel.left, kPanel.top, kPanel.right, bottom, 0, Brush(kWhite, 0.75f));
  const float badge = TextWidth(T(kChecks), g_badge.Get()) + 40;
  FillSlanted(kPanel.left, kPanel.top, kPanel.left + badge, kPanel.top + 34, 10, Brush(kRed));
  Text(T(kChecks), g_badge.Get(), {kPanel.left + 6, kPanel.top, kPanel.left + badge + 16, kPanel.top + 34},
       kWhite, DWRITE_TEXT_ALIGNMENT_CENTER);
  float y = kPanel.top + 50;
  DrawCheck(y, T(kCheckGame), g.game_ok,
            g.game_ok                     ? T(kFound)
            : g.game_fault != kStrCount ? T(g.game_fault)
            : g.game_found              ? T(kGameWrong)
                                        : T(kMissing));
  y += 58;
  // With the title update built in, the player never needs to know about it: shown only if
  // installing it failed.
  if (!kHasBuiltInUpdate || (g.game_ok && !g.update_ok)) {
    DrawCheck(y, T(kCheckUpdate), g.update_ok, g.update_text);
    y += 58;
  }
  DrawCheck(y, T(kCheckVc), g.vc_ok, g.vc_ok ? T(kVcOk) : T(kVcMissing));
  y += 58;
  DrawCheck(y, T(kCheckGpu), g.gpu_ok,
            g.gpu_ok            ? g.gpu_name + L" · " + (g.rtx ? T(kDlss) : T(kFsr))
            : g.gpu_unsupported ? std::wstring(T(kGpuUnsupported))
                                : std::wstring(T(kNoGpu)));
}

// A PlayStation face button: a dark disc and its symbol in its colour, for an Xbox letter.
void DrawPlayStationButton(float x, float y, wchar_t letter) {
  const D2D1_POINT_2F c = {x + 13, y + 13};
  g_render->FillEllipse({c, 13, 13}, Brush(D2D1::ColorF(0.13f, 0.13f, 0.15f)));
  const float k = 6.0f, w = 2.4f;
  switch (letter) {
    case L'A': {  // cross
      const D2D1_COLOR_F blue = D2D1::ColorF(0.49f, 0.70f, 0.91f);
      g_render->DrawLine({c.x - k, c.y - k}, {c.x + k, c.y + k}, Brush(blue), w);
      g_render->DrawLine({c.x - k, c.y + k}, {c.x + k, c.y - k}, Brush(blue), w);
      break;
    }
    case L'B':  // circle
      g_render->DrawEllipse({c, k, k}, Brush(D2D1::ColorF(1.0f, 0.40f, 0.40f)), w);
      break;
    case L'X':  // square
      g_render->DrawRectangle({c.x - k * 0.86f, c.y - k * 0.86f, c.x + k * 0.86f, c.y + k * 0.86f},
                              Brush(D2D1::ColorF(0.90f, 0.63f, 0.82f)), w);
      break;
    case L'Y': {  // triangle
      const D2D1_COLOR_F green = D2D1::ColorF(0.25f, 0.89f, 0.63f);
      const D2D1_POINT_2F p[3] = {{c.x, c.y - k * 1.05f}, {c.x + k * 1.05f, c.y + k * 0.75f},
                                  {c.x - k * 1.05f, c.y + k * 0.75f}};
      for (int i = 0; i < 3; ++i) g_render->DrawLine(p[i], p[(i + 1) % 3], Brush(green), w);
      break;
    }
  }
}

// Local change (10/12/2026, Tazz: « quand la souris ou le clavier prend le contrôle, fais
// disparaître les touches manette des boutons pour valider / retour », « et crée un hover souris
// sur les boutons »): the controller's icons in the button hints only while the controller was
// the last one used (PollPad: a press); the mouse moved or clicked, or a key pressed (WndProc):
// the words alone, each on a red slant under the mouse, as the menu's selected row.
bool g_pad_hints = true;
D2D1_POINT_2F g_mouse = {-1, -1};  // the mouse in the window, DIPs; out of it: {-1, -1}

// Local change (27/12/2026, Tazz: « elle doit disparaître après quelques secondes si une manette est
// branchée dans le launcher, car elle interfère autrement avec les sélections à la manette si le
// curseur est placé sur une autre option », « cacher la souris si elle est seulement immobile »):
// Windows also sends WM_MOUSEMOVE when the mouse did not move, which selected what it lies on again.
// With a controller connected, those no longer count, and a mouse that has not moved for 3 s, the
// game window's time (src/pgr4_app.h), is hidden, the selection back to the controller. The least
// move shows it and it selects again. The controller used hides it at once, without those 3 s (Tazz:
// « dès qu'un input manette est détecté »). Off: pgr4_launcher_hide_mouse = false.
bool g_hide_mouse = true;
bool g_pad_here = false;      // a controller connected (CheckPad, PollPad)
bool g_mouse_hidden = false;
bool g_mouse_inside = false;  // over the window...
bool g_mouse_title = false;   // ...or its top, which moves it
POINT g_mouse_last = {LONG_MIN, LONG_MIN};  // its last place on the screen
ULONGLONG g_mouse_moved = 0;  // when it came there
bool g_mouse_test = false;    // --mouse_test: tests, as if a controller were connected
constexpr ULONGLONG kMouseHides = 3000;

bool Inside(D2D1_RECT_F r, D2D1_POINT_2F p);

// A hint's width: its icon (the controller's) and its word.
float HintWidth(const wchar_t* label) {
  return (g_pad_hints ? 32 : 0) + TextWidth(label, g_menu.Get());
}
// Between two hints: as the footers had them, with icons; as the KEYBOARD page's, words alone.
float HintGap() { return g_pad_hints ? 22.0f : 34.0f; }

// A hint's area: clicked (g_hint_hits) and lit under the mouse.
D2D1_RECT_F HintRect(float x, float y, float width) {
  return {x - 6, y - 6, x + width + 6, y + 32};
}

// A word alone, on the red slant under the mouse when it can be clicked.
void DrawWordHint(float x, float y, const wchar_t* label, bool clickable) {
  const float width = TextWidth(label, g_menu.Get());
  const D2D1_RECT_F r = HintRect(x, y, width);
  const bool hover = clickable && Inside(r, g_mouse);
  if (hover) FillSlanted(r.left - 7, r.top, r.right - 7, r.bottom, 14, Brush(kRed));
  Text(label, g_menu.Get(), {x, y - 4, x + width + 40, y + 30}, hover ? kWhite : kInk);
}

// A controller's button: its Xbox letter in its colour, or its PlayStation symbol.
void DrawButtonIcon(float x, float y, const wchar_t* letter, D2D1_COLOR_F color) {
  if (g_playstation) {
    DrawPlayStationButton(x, y, letter[0]);
  } else {
    g_render->FillEllipse({{x + 13, y + 13}, 13, 13}, Brush(color));
    Text(letter, g_badge.Get(), {x, y - 1, x + 26, y + 26}, kWhite, DWRITE_TEXT_ALIGNMENT_CENTER);
  }
}

void DrawButtonHint(float x, float y, const wchar_t* letter, D2D1_COLOR_F color,
                    const wchar_t* label, bool clickable = true) {
  if (!g_pad_hints) {  // local change (10/12/2026): the mouse or the keyboard last
    DrawWordHint(x, y, label, clickable);
    return;
  }
  DrawButtonIcon(x, y, letter, color);
  Text(label, g_menu.Get(), {x + 32, y - 4, x + 400, y + 30}, kInk);
}

// The precompile step alone, in the middle under the heading (local change, 24/11/2026, Tazz: « fais
// tout disparaître et mets-le au milieu du launcher », the inputs being off meanwhile): its name,
// the bar, the count once the game reports it.
void DrawPrecompile() {
  const float mid = (166 + g_height) / 2, left = 220, right = kWidth - 220;
  const float part =
      std::min(1.0f, float(g_precompile_done) / float(std::max<size_t>(g_precompile_total, 1)));
  Text(T(kPrecompile), g_menu_big.Get(), {0, mid - 64, kWidth, mid - 14}, kInk,
       DWRITE_TEXT_ALIGNMENT_CENTER);
  FillSlanted(left, mid, right, mid + 14, 5, Brush(kInk, 0.15f));
  if (part > 0) FillSlanted(left, mid, left + (right - left) * part, mid + 14, 5, Brush(kRed));
  if (g_precompile_total) {
    Text(std::to_wstring(g_precompile_done) + L" / " + std::to_wstring(g_precompile_total),
         g_menu_small.Get(), {0, mid + 24, kWidth, mid + 52}, kInk, DWRITE_TEXT_ALIGNMENT_CENTER);
  }
}

// Local change (30/12/2026): the wheel's question alone, as the precompile step: the row's name, the wheel's, what is
// asked, and its buttons where every page has them.
struct HintHit {
  D2D1_RECT_F rect;
  wchar_t letter;
};
std::vector<HintHit> g_hint_hits;

void DrawWheelAsk() {
  const float mid = (166 + g_height) / 2;
  const auto wheel = WheelPlugged().first;
  Text(T(kWheel), g_menu_big.Get(), {0, mid - 84, kWidth, mid - 34}, kInk, DWRITE_TEXT_ALIGNMENT_CENTER);
  if (wheel)
    Text(Widen(wheel->name), g_name.Get(), {0, mid - 30, kWidth, mid - 4}, kGrey, DWRITE_TEXT_ALIGNMENT_CENTER);
  Text(T(g_wheel_ask == WheelAsk::kPlay ? kWheelAskPlay : kWheelAsk), g_menu_small.Get(),
       {60, mid + 12, kWidth - 60, mid + 44}, kInk, DWRITE_TEXT_ALIGNMENT_CENTER);
  struct Hint {
    const wchar_t* letter;
    D2D1_COLOR_F color;
    Str label;
  };
  std::vector<Hint> hints = {{L"A", kGreen, kWheelSet}};
  if (g_wheel_ask == WheelAsk::kPlay) hints.push_back({L"Y", kYellow, kLaunchHint});
  hints.push_back({L"B", kRed, kCancel});
  float x = kHelpRight;
  for (int i = int(hints.size()) - 1; i >= 0; --i) {
    const float width = HintWidth(T(hints[i].label));
    x -= width;
    DrawButtonHint(x, g_hints_y, hints[i].letter, hints[i].color, T(hints[i].label));
    g_hint_hits.push_back({HintRect(x, g_hints_y, width), hints[i].letter[0]});
    x -= HintGap();
  }
}

// Local change (05/12/2026): the update's download or install alone, as the precompile step: its
// name and version, the bar, the megabytes or the files; B cancels the download.
void DrawUpdate() {
  const bool installing = g_update_state == UpdateState::kInstalling ||
                          g_update_state == UpdateState::kInstalled;
  const uint64_t done = g_update_done, total = g_update_total;
  const float mid = (166 + g_height) / 2, left = 220, right = kWidth - 220;
  const float part = std::min(1.0f, float(double(done) / double(std::max<uint64_t>(total, 1))));
  Text(std::wstring(T(installing ? kInstalling : kDownloading)) + L"  V" +
           Widen(CurrentRelease().version),
       g_menu_big.Get(), {0, mid - 64, kWidth, mid - 14}, kInk, DWRITE_TEXT_ALIGNMENT_CENTER);
  FillSlanted(left, mid, right, mid + 14, 5, Brush(kInk, 0.15f));
  if (part > 0) FillSlanted(left, mid, left + (right - left) * part, mid + 14, 5, Brush(kRed));
  if (total) {
    const std::wstring count =
        installing ? std::to_wstring(done) + L" / " + std::to_wstring(total)
                   : std::to_wstring(done >> 20) + L" / " + std::to_wstring(total >> 20) + L" MB";
    Text(count, g_menu_small.Get(), {0, mid + 24, kWidth, mid + 52}, kInk,
         DWRITE_TEXT_ALIGNMENT_CENTER);
  }
  if (!installing) {
    const float x = kHelpRight - HintWidth(T(kCancel));  // local change (10/12/2026)
    DrawButtonHint(x, g_hints_y, L"B", kRed, T(kCancel), false);
  }
}

// Local change (05/12/2026, Tazz: « j'avais demandé à voir le changelog et de valider pour mettre
// à jour »): the release's changelog, under its title and version, in a white panel scrolled
// inside; A (UPDATE) starts the update, B (BACK) the menu again.
ComPtr<IDWriteTextFormat> g_changelog_format;
ComPtr<IDWriteTextLayout> g_changelog_layout;
std::vector<ChangelogSpan> g_changelog_spans;
float g_changelog_max = 0;               // the most it scrolls
D2D1_RECT_F g_changelog_hints[2] = {};  // A's and B's hints, for the mouse
// For the mouse too: where the text was drawn (its top left, the clip), the scroll bar's track
// and thumb (empty when the text fits), the thumb dragged (its grip from its top).
D2D1_POINT_2F g_changelog_origin = {};
D2D1_RECT_F g_changelog_clip = {}, g_changelog_track = {}, g_changelog_thumb = {};
bool g_changelog_drag = false;
float g_changelog_grip = 0;

int g_changelog_images_seen = -1;  // g_images_version laid out

// An image in the changelog's text: DirectWrite keeps its room on its line, D2D's text renderer
// asks it to draw itself there (the layout's origin included); its bitmap made from the decoded
// pixels for each target drawn on (the window's, --render's), as LogoBitmap.
class ChangelogPicture final : public IDWriteInlineObject {
 public:
  ChangelogPicture(std::shared_ptr<const ChangelogImage> image, float width, float height,
                   float line)
      : image_(std::move(image)), width_(width), height_(height), line_(width > 0 ? line : 0) {}
  HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void** out) noexcept override {
    if (id == __uuidof(IUnknown) || id == __uuidof(IDWriteInlineObject)) {
      *out = static_cast<IDWriteInlineObject*>(this);
      AddRef();
      return S_OK;
    }
    *out = nullptr;
    return E_NOINTERFACE;
  }
  ULONG STDMETHODCALLTYPE AddRef() noexcept override { return ULONG(++refs_); }
  ULONG STDMETHODCALLTYPE Release() noexcept override {
    const long left = --refs_;
    if (!left) delete this;
    return ULONG(left);
  }
  HRESULT STDMETHODCALLTYPE Draw(void*, IDWriteTextRenderer*, FLOAT x, FLOAT y, BOOL, BOOL,
                                 IUnknown*) noexcept override {
    if (!image_ || image_->pixels.empty() || width_ <= 0) return S_OK;
    if (made_for_ != g_render) {
      made_for_ = g_render;
      bitmap_.Reset();
      g_render->CreateBitmap(
          D2D1::SizeU(image_->width, image_->height), image_->pixels.data(), image_->width * 4,
          D2D1::BitmapProperties(
              D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED)),
          &bitmap_);
    }
    if (bitmap_) {
      x += (line_ - width_) / 2;  // centred on its line (Tazz, 05/12/2026)
      g_render->DrawBitmap(bitmap_.Get(), {x, y, x + width_, y + height_}, 1.0f,
                           D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
    }
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE GetMetrics(DWRITE_INLINE_OBJECT_METRICS* m) noexcept override {
    *m = {line_, height_, height_, FALSE};  // the whole line: the image alone on it
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE GetOverhangMetrics(DWRITE_OVERHANG_METRICS* o) noexcept override {
    *o = {};
    return S_OK;
  }
  HRESULT STDMETHODCALLTYPE GetBreakConditions(DWRITE_BREAK_CONDITION* before,
                                               DWRITE_BREAK_CONDITION* after) noexcept override {
    *before = *after = DWRITE_BREAK_CONDITION_NEUTRAL;
    return S_OK;
  }

 private:
  std::atomic<long> refs_{1};
  std::shared_ptr<const ChangelogImage> image_;
  float width_, height_, line_;  // the image's size, its line's width
  ID2D1RenderTarget* made_for_ = nullptr;
  ComPtr<ID2D1Bitmap> bitmap_;
};

D2D1_RECT_F ChangelogBox() { return {kMenuLeft - 14, 222, kHelpRight, g_hints_y - 14}; }

// Keys, the wheel, a page: where the text glides to (ChangelogTick).
void ScrollChangelog(float by) {
  g_changelog_target = std::clamp(g_changelog_target + by, 0.0f, g_changelog_max);
}

// Each timer tick, by the time gone (not by tick: the same at any timer rate, Tazz's rule 2): the
// controller's speed moves the text at once, the target is reached by an ease of some 50 ms.
void ChangelogTick() {
  static LARGE_INTEGER frequency = {}, last = {};
  LARGE_INTEGER now;
  QueryPerformanceCounter(&now);
  if (!frequency.QuadPart) QueryPerformanceFrequency(&frequency);
  const float dt = last.QuadPart ? std::min(0.1f, float(double(now.QuadPart - last.QuadPart) /
                                                        double(frequency.QuadPart)))
                                 : 0.0f;
  last = now;
  if (!ChangelogShown() || g_changelog_drag) return;
  if (g_changelog_pad != 0) {
    g_changelog_target = std::clamp(g_changelog_target + g_changelog_pad * dt, 0.0f, g_changelog_max);
    g_changelog_scroll = g_changelog_target;
    return;
  }
  const float gap = g_changelog_target - g_changelog_scroll;
  g_changelog_scroll = std::abs(gap) < 0.5f ? g_changelog_target
                                            : g_changelog_scroll + gap * (1 - std::exp(-dt * 20));
}

void DrawChangelog() {
  const Release release = CurrentRelease();
  const D2D1_RECT_F box = ChangelogBox();
  const float pad = 20, bar = 10, width = box.right - box.left - 2 * pad - bar;
  if (g_changelog_dirty || !g_changelog_layout || g_changelog_images_seen != g_images_version) {
    g_changelog_dirty = false;
    g_changelog_images_seen = g_images_version;
    if (!g_changelog_format) {
      g_changelog_format =
          Format(L"Segoe UI", DWRITE_FONT_WEIGHT_NORMAL, DWRITE_FONT_STYLE_NORMAL, 16);
      g_changelog_format->SetWordWrapping(DWRITE_WORD_WRAPPING_WRAP);
      g_changelog_format->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
      g_changelog_format->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_LEADING);
    }
    std::wstring text;
    g_changelog_spans.clear();
    ChangelogText(release.body, text, g_changelog_spans);
    g_changelog_layout.Reset();
    g_dwrite->CreateTextLayout(text.c_str(), UINT32(text.size()), g_changelog_format.Get(), width,
                               100000, &g_changelog_layout);
    for (const ChangelogSpan& span : g_changelog_spans) {
      const DWRITE_TEXT_RANGE range = {span.start, span.length};
      switch (span.kind) {
        case ChangelogSpan::kH1:
          g_changelog_layout->SetFontSize(25, range);
          g_changelog_layout->SetFontWeight(DWRITE_FONT_WEIGHT_BLACK, range);
          g_changelog_layout->SetFontStyle(DWRITE_FONT_STYLE_ITALIC, range);
          break;
        case ChangelogSpan::kH2:
          g_changelog_layout->SetFontSize(21, range);
          g_changelog_layout->SetFontWeight(DWRITE_FONT_WEIGHT_BLACK, range);
          g_changelog_layout->SetFontStyle(DWRITE_FONT_STYLE_ITALIC, range);
          break;
        case ChangelogSpan::kH3:
          g_changelog_layout->SetFontSize(18, range);
          g_changelog_layout->SetFontWeight(DWRITE_FONT_WEIGHT_BOLD, range);
          break;
        case ChangelogSpan::kBold:
          g_changelog_layout->SetFontWeight(DWRITE_FONT_WEIGHT_BOLD, range);
          break;
        case ChangelogSpan::kQuote:
          g_changelog_layout->SetFontStyle(DWRITE_FONT_STYLE_ITALIC, range);
          break;
        case ChangelogSpan::kLink:
          // Words underlined; a link around an image not (its line's whole width would be).
          if (text.find(L'\xFFFC', span.start) >= span.start + span.length)
            g_changelog_layout->SetUnderline(TRUE, range);
          break;
        case ChangelogSpan::kImage: {
          // Its own size (or <img width>), within the text's width and the panel's height;
          // nothing until it is fetched (or when it failed).
          std::shared_ptr<const ChangelogImage> image;
          {
            std::lock_guard lock(g_images_mutex);
            for (const auto& i : g_images)
              if (i->url == span.url) image = i;
          }
          float w = 0, h = 0;
          if (image && !image->pixels.empty()) {
            const float most_h = box.bottom - box.top - 2 * 14 - 8;
            w = std::min(float(image->width), width - 2);
            if (span.width > 0) w = std::min(w, span.width);
            h = w * float(image->height) / float(image->width);
            if (h > most_h) {
              h = most_h;
              w = h * float(image->width) / float(image->height);
            }
          }
          ComPtr<IDWriteInlineObject> picture;
          picture.Attach(new ChangelogPicture(image, w, h, width - 1));
          g_changelog_layout->SetInlineObject(picture.Get(), range);
          break;
        }
      }
    }
  }
  // The title and the version, as the menu's rows.
  const std::wstring title = T(kWhatsNew);
  Text(title, g_menu_big.Get(), {kMenuLeft, 168, kHelpRight, 214}, kInk);
  Text(L"V" + Widen(g_version) + L"  →  V" + Widen(release.version), g_menu.Get(),
       {kMenuLeft + TextWidth(title, g_menu_big.Get()) + 24, 168, kHelpRight, 214}, kRed);
  // The text, clipped to its panel; the # headings in the ink of the screen's title (Tazz,
  // 05/12/2026: « ces titres-là de la même couleur que UPDATE »), the others and the links red.
  FillSlanted(box.left, box.top, box.right, box.bottom, 0, Brush(kWhite, 0.75f));
  DWRITE_TEXT_METRICS metrics = {};
  if (g_changelog_layout) g_changelog_layout->GetMetrics(&metrics);
  const float view = box.bottom - box.top - 2 * 14;
  g_changelog_max = std::max(0.0f, metrics.height - view);
  g_changelog_scroll = std::clamp(g_changelog_scroll, 0.0f, g_changelog_max);
  g_changelog_target = std::clamp(g_changelog_target, 0.0f, g_changelog_max);
  if (g_changelog_layout) {
    ComPtr<ID2D1SolidColorBrush> red;
    g_render->CreateSolidColorBrush(kRed, &red);
    for (const ChangelogSpan& span : g_changelog_spans) {
      if (span.kind == ChangelogSpan::kH2 || span.kind == ChangelogSpan::kH3 ||
          span.kind == ChangelogSpan::kLink) {
        g_changelog_layout->SetDrawingEffect(red.Get(), {span.start, span.length});
      }
    }
    g_changelog_clip = {box.left, box.top + 4, box.right, box.bottom - 4};
    g_changelog_origin = {box.left + pad, box.top + 14 - g_changelog_scroll};
    g_render->PushAxisAlignedClip(g_changelog_clip, D2D1_ANTIALIAS_MODE_ALIASED);
    g_render->DrawTextLayout(g_changelog_origin, g_changelog_layout.Get(), Brush(kInk));
    g_render->PopAxisAlignedClip();
    // The red brush belongs to this target: dropped from the layout before the next one.
    for (const ChangelogSpan& span : g_changelog_spans)
      g_changelog_layout->SetDrawingEffect(nullptr, {span.start, span.length});
  }
  // The scroll bar: the thumb dragged, or the track clicked (the mouse: WndProc).
  g_changelog_track = g_changelog_thumb = {};
  if (g_changelog_max > 0) {
    const float top = box.top + 14, bottom = box.bottom - 14, x = box.right - pad / 2 - bar;
    const float thumb = std::max(30.0f, (bottom - top) * view / metrics.height);
    const float y = top + (bottom - top - thumb) * g_changelog_scroll / g_changelog_max;
    g_changelog_track = {x - 1, top, x + 7, bottom};
    g_changelog_thumb = {x - 1, y, x + 7, y + thumb};
    g_render->FillRectangle({x + 1, top, x + 5, bottom}, Brush(kInk, 0.12f));
    g_render->FillRectangle(g_changelog_thumb, Brush(g_changelog_drag ? kDarkRed : kRed));
  }
  // A: the update; B: back.
  // Local change (10/12/2026): words alone after the mouse or the keyboard (HintWidth), their
  // clicked area then the one lit (HintRect).
  const float b_width = HintWidth(T(kReturn));
  const float a_width = HintWidth(T(kInstallUpdate));
  const float b_x = kHelpRight - b_width, a_x = b_x - HintGap() - a_width;
  DrawButtonHint(a_x, g_hints_y, L"A", kGreen, T(kInstallUpdate));
  DrawButtonHint(b_x, g_hints_y, L"B", kRed, T(kReturn));
  if (g_pad_hints) {
    g_changelog_hints[0] = {a_x, g_hints_y - 4, a_x + a_width, g_hints_y + 30};
    g_changelog_hints[1] = {b_x, g_hints_y - 4, b_x + b_width, g_hints_y + 30};
  } else {
    g_changelog_hints[0] = HintRect(a_x, g_hints_y, a_width);
    g_changelog_hints[1] = HintRect(b_x, g_hints_y, b_width);
  }
}

bool Inside(D2D1_RECT_F r, D2D1_POINT_2F p);

// The link under a point of the changelog's text, if any.
const ChangelogSpan* ChangelogLinkAt(D2D1_POINT_2F p) {
  if (!g_changelog_layout || !Inside(g_changelog_clip, p)) return nullptr;
  BOOL trailing = FALSE, inside = FALSE;
  DWRITE_HIT_TEST_METRICS hit = {};
  g_changelog_layout->HitTestPoint(p.x - g_changelog_origin.x, p.y - g_changelog_origin.y,
                                   &trailing, &inside, &hit);
  if (!inside) return nullptr;
  for (const ChangelogSpan& span : g_changelog_spans) {
    if (span.kind == ChangelogSpan::kLink && hit.textPosition >= span.start &&
        hit.textPosition < span.start + span.length) {
      return &span;
    }
  }
  return nullptr;
}

// The scroll bar's track, a little wider for the mouse.
bool ChangelogBarAt(D2D1_POINT_2F p) {
  if (g_changelog_track.bottom <= g_changelog_track.top) return false;
  const D2D1_RECT_F r = {g_changelog_track.left - 8, g_changelog_track.top,
                         g_changelog_track.right + 8, g_changelog_track.bottom};
  return Inside(r, p);
}

// The thumb's top at y less its grip: the scroll from its place on the track.
void ChangelogDragTo(float y) {
  const float room = (g_changelog_track.bottom - g_changelog_track.top) -
                     (g_changelog_thumb.bottom - g_changelog_thumb.top);
  if (room <= 0) return;
  const float part = (y - g_changelog_grip - g_changelog_track.top) / room;
  g_changelog_scroll = g_changelog_target = std::clamp(part, 0.0f, 1.0f) * g_changelog_max;
}

// A link of the changelog opened in the browser: web addresses only.
void OpenChangelogLink(HWND hwnd, const ChangelogSpan& link) {
  if (link.url.rfind(L"https://", 0) != 0 && link.url.rfind(L"http://", 0) != 0) {
    Log("update: changelog link not opened (not a web address): " + Narrow(link.url), true);
    return;
  }
  Log("update: changelog link opened: " + Narrow(link.url));
  ShellExecuteW(hwnd, L"open", link.url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

bool PcTestShown();  // local change (29/12/2026)

// Each timer tick: the changelog shown on its own the first time a newer version is offered,
// unless the player is typing a name or the shaders are being prepared (then once that is done).
void AutoShowChangelog() {
  if (!g_changelog_auto || g_update_state != UpdateState::kAvailable) return;
  if (g_precompile || g_show_precompile) return;
  if (g_form != Form::kNone) return;  // local change (27/12/2026)
  if (PcTestShown()) return;  // local change (29/12/2026)
  if (g_wheel_ask != WheelAsk::kNone) return;  // local change (30/12/2026)
  g_changelog_auto = false;
  Log("update: a newer version offered: its changelog shown on its own");
  ShowChangelog();
}

// Local change (10/12/2026, Tazz: « on peut pas interagir avec la souris dans le launcher pour faire
// retour »): the button hints drawn this frame (DrawFooter, DrawKeysFooter), each clicked as its
// button (PressHint): HintHit and g_hint_hits, above DrawWheelAsk.

// Local change (28/12/2026, Tazz: « ici le texte doit partir du bas et pas du haut »): a page's help from
// the bottom: its last line at the same place over the hints on every page, the others above it. The box
// is as high as the tallest help (FitLayout).
void DrawHelp(const std::wstring& help, D2D1_COLOR_F ink) {
  const float bottom = g_hints_y - 8;
  Text(help, g_help.Get(), {kMenuLeft, bottom - g_help_height, kHelpRight, bottom}, ink);
}

void DrawFooter() {
  const std::wstring help = !g.message.empty() ? g.message
                           : g_radio_play && GetTickCount64() - g_radio_play_since > 300
                               ? std::wstring(T(kSongsChecking))  // local change (28/12/2026): a drive waking up
                           : g_menu_none       ? std::wstring()  // local change (10/12/2026)
                                               : RowHelp(g_rows[std::clamp(g_selected, 0, int(g_rows.size()) - 1)]);
  DrawHelp(help, g.message.empty() ? kInk : kRed);
  struct Hint {
    const wchar_t* letter;
    D2D1_COLOR_F color;
    Str label;
  };
  // Local change (10/12/2026): A only with a row selected (g_menu_none). Words alone (the mouse
  // or the keyboard last, g_pad_hints false): no SELECT (Tazz:
  // « il est inutile en mode clavier souris »): the mouse leaving the rows takes the selection
  // away, so it could never be clicked, and Enter does it on the keyboard.
  std::vector<Hint> hints;
  if (!g_menu_none && g_pad_hints) hints.push_back({L"A", kGreen, kSelect});
  // Local change (27/12/2026, Tazz: « tu ajoutes en bas compte en ligne avec X avant Jouer »).
  if (g_account_offered) hints.push_back({L"X", D2D1::ColorF(0.10f, 0.40f, 0.85f), kAccount});
  if (Ready()) hints.push_back({L"Y", kYellow, kLaunchHint});
  hints.push_back({L"B", kRed, kBack});
  float x = kHelpRight;
  for (int i = int(hints.size()) - 1; i >= 0; --i) {
    const float width = HintWidth(T(hints[i].label));  // local change (10/12/2026)
    x -= width;
    DrawButtonHint(x, g_hints_y, hints[i].letter, hints[i].color, T(hints[i].label));
    g_hint_hits.push_back({HintRect(x, g_hints_y, width), hints[i].letter[0]});
    x -= HintGap();
  }
  // The launcher's installed version, on the left of the hints' line (Tazz, 05/12/2026: then
  // « plus petit et en noir »): the menu's small size, in the hints' ink, centred on their line;
  // g_version, the one the update check compares.
  Text(L"V" + Widen(g_version), g_menu_small.Get(), {kMenuLeft, g_hints_y - 4, x, g_hints_y + 30},
       kInk);
}

// Local change (10/12/2026): the KEYBOARD page. A button's name as the controller in use shows it
// (DrawButtonHint's letters or symbols for A, B, X and Y).
std::wstring KeyButtonName(int i) {
  static const wchar_t* const kXbox[] = {L"LB", L"RB", L"LT", L"RT", L"BACK", L"START"};
  static const wchar_t* const kPlayStation[] = {L"L1", L"R1", L"L2", L"R2", L"CREATE", L"OPTIONS"};
  static const wchar_t* const kArrows[] = {L" ↑", L" ↓", L" ←", L" →"};
  if (i >= 4 && i < 10) return (g_playstation ? kPlayStation : kXbox)[i - 4];
  if (i == kKeyGuide) return g_playstation ? L"PS" : L"GUIDE";
  if (i == 11) return g_playstation ? L"L3" : std::wstring(L"LS ") + T(kStickClick);
  if (i == 12) return g_playstation ? L"R3" : std::wstring(L"RS ") + T(kStickClick);
  if (i >= 13 && i < 17) return L"LS" + std::wstring(kArrows[i - 13]);
  if (i >= 17 && i < 21) return L"RS" + std::wstring(kArrows[i - 17]);
  if (i >= 21) return T(kDpad) + std::wstring(kArrows[i - 21]);
  return {};
}

// Local change (10/12/2026): the page's keyboard choice, its arrows: the right one at the item's
// right edge, the left one past the widest of the three values.
float KeysValueRight() { return KeyItemRect(0, 0).right - 16; }
float KeysValueLeft() {
  float width = 0;
  for (Str s : {kKeysOff, kKeysPlayer1, kKeysPlayer2})
    width = std::max(width, TextWidth(T(s), g_menu_small.Get()));
  return KeysValueRight() - width - 28;
}

void DrawKeys() {
  // The first row: the keyboard on or off, the default keys.
  for (int c : {0, 2}) {
    const D2D1_RECT_F r = KeyItemRect(0, c);
    const bool selected = !g_key_none && g_key_row == 0 && (g_key_col < 2) == (c < 2);
    if (selected) {
      FillSlanted(r.left - 14, r.top, r.right, r.bottom, 10, Brush(kRed));
    } else {
      FillSlanted(r.left - 14, r.top, r.right, r.bottom, 10, Brush(kWhite, 0.75f));
    }
    const D2D1_COLOR_F ink = selected ? kWhite : kInk;
    Text(c < 2 ? T(kKeyboard) : T(kDefaultKeys), g_menu_small.Get(),
         {r.left + 8, r.top, r.right - 12, r.bottom}, ink);
    if (c < 2) {
      // Local change (10/12/2026, Tazz: « des petites flèches comme sur la page principale »):
      // the menu's spinner, the value between two arrows.
      const float left = KeysValueLeft(), right = KeysValueRight(), cy = (r.top + r.bottom) / 2;
      const D2D1_COLOR_F arrow = selected ? kWhite : kRed;
      FillTriangle({left, cy}, {left + 9, cy - 8}, {left + 9, cy + 8}, Brush(arrow));
      FillTriangle({right, cy}, {right - 9, cy - 8}, {right - 9, cy + 8}, Brush(arrow));
      Text(KeyboardValue(), g_menu_small.Get(), {left + 14, r.top, right - 14, r.bottom},
           selected ? kWhite : kRed, DWRITE_TEXT_ALIGNMENT_CENTER);
    }
  }
  static const wchar_t* const kFace[] = {L"A", L"B", L"X", L"Y"};
  const D2D1_COLOR_F face[] = {kGreen, kRed, D2D1::ColorF(0.10f, 0.40f, 0.85f), kYellow};
  for (int row = 1; row <= kKeyRows; ++row) {
    for (int half = 0; half < 2; ++half) {
      const int i = KeyButtonOf(row, half * 2);
      if (i < 0) continue;
      const D2D1_RECT_F first = KeyItemRect(row, half * 2);
      const float name_left = first.left - kKeysName;
      if (i < 4) {
        DrawButtonIcon(name_left + 4, first.top + (first.bottom - first.top - 26) / 2, kFace[i],
                       face[i]);
      } else {
        Text(KeyButtonName(i), g_menu_small.Get(), {name_left, first.top, first.left - 8, first.bottom},
             kInk);
      }
      for (int slot = 0; slot < 2; ++slot) {
        const int col = half * 2 + slot;
        const D2D1_RECT_F r = KeyItemRect(row, col);
        const bool selected = !g_key_none && g_key_row == row && g_key_col == col;
        FillSlanted(r.left, r.top, r.right, r.bottom, 8,
                    selected ? Brush(kRed) : Brush(kWhite, 0.75f));
        const std::string& key = g_keys[i][slot];
        std::wstring text;
        D2D1_COLOR_F ink = kInk;
        if (selected && g_key_capture) {
          text = std::fmod(g_time, 1.0) < 0.6 ? L"…" : L"";
          ink = kWhite;
        } else if (key.empty()) {
          text = L"—";
          ink = selected ? kWhite : kGrey;
        } else {
          text = KeyLabel(key);
          ink = selected ? kWhite : KeyFaulty(key) ? kRed : kInk;
        }
        Text(text, g_value.Get(), {r.left + 6, r.top, r.right - 2, r.bottom}, ink,
             DWRITE_TEXT_ALIGNMENT_CENTER);
      }
    }
  }
}

void DrawKeysFooter() {
  const std::wstring help = !g.message.empty() ? g.message
                            : g_defaults_confirm ? std::wstring(T(kDefaultKeysAsk))
                            : g_key_capture    ? std::wstring(T(kPressKey))
                            : g_key_none || g_key_row > 0 ? std::wstring(T(kBindHelp))
                            : g_key_col < 2    ? std::wstring(T(kKeyboardUseHelp))
                                               : std::wstring(T(kDefaultKeysHelp));
  DrawHelp(help, g.message.empty() ? kInk : kRed);
  // Local change (10/12/2026, Tazz: A and X « pas utiles dans le menu clavier », « pas besoin
  // d'afficher la touche B, juste retour », « ce menu est clavier souris, pas manette »): words
  // only, clicked (PressHint: 'A' confirms, 'B' gives up or goes back).
  struct Hint {
    wchar_t action;
    Str label;
  };
  std::vector<Hint> hints;
  if (g_defaults_confirm) {
    hints = {{L'A', kSelect}, {L'B', kCancel}};
  } else if (g_key_capture) {
    hints = {{L'B', kCancel}};
  } else {
    hints = {{L'B', kReturn}};
  }
  float x = kHelpRight;
  for (int i = int(hints.size()) - 1; i >= 0; --i) {
    const float width = TextWidth(T(hints[i].label), g_menu.Get());
    x -= width;
    DrawWordHint(x, g_hints_y, T(hints[i].label), true);  // local change (10/12/2026): lit
    g_hint_hits.push_back({HintRect(x, g_hints_y, width), hints[i].action});
    x -= 34;
  }
}

// Local change (28/12/2026): the OPTIONS page's rows: the menu's (its red slant, its spinners), ten on
// the left then nine on the right.
constexpr float kOptionPitch = 39, kOptionHeight = 33, kOptionWidth = 438, kOptionsRight = 548;

D2D1_RECT_F OptionRect(int i) {
  const float left = i < kOptionColumn ? kMenuLeft : kOptionsRight;
  const float top = kMenuTop + float(i % kOptionColumn) * kOptionPitch;
  return {left, top, left + kOptionWidth, top + kOptionHeight};
}

// A row's name, in the largest size that leaves its longest choice its room, and its left arrow.
struct OptionLook {
  std::wstring label;
  IDWriteTextFormat* format;
  float arrow;
};
OptionLook LookOf(int i) {
  const Option option = Option(i);
  const D2D1_RECT_F r = OptionRect(i);
  float widest = 0;
  for (int k = 0; k < OptionChoices(option); ++k)
    widest = std::max(widest, TextWidth(OptionText(option, k), g_value.Get()));
  // Its arrows where they are whatever the anti-aliasing: the upscalers' modes, on and off.
  if (option == Option::kQuality)
    for (Str name : kModeNames) widest = std::max(widest, TextWidth(T(name), g_value.Get()));
  if (option == Option::kFrameGen)
    for (Str name : {kSheOn, kSheOff}) widest = std::max(widest, TextWidth(T(name), g_value.Get()));
  const float last = r.right - 16 - widest - 36;  // the arrow's furthest place
  OptionLook look = {OptionLabel(option), g_menu_small.Get(), std::min(r.left + 250, last)};
  float width = TextWidth(look.label, look.format);
  if (r.left + 12 + width + 10 > last) {
    look.format = g_option_long.Get();
    width = TextWidth(look.label, look.format);
  }
  look.arrow = std::min(last, std::max(look.arrow, r.left + 12 + width + 10));
  return look;
}

void DrawOptions() {
  for (int i = 0; i < kOptionCount; ++i) {
    const Option option = Option(i);
    const D2D1_RECT_F r = OptionRect(i);
    const bool selected = !g_option_none && i == g_option;
    if (selected) {
      FillSlanted(r.left - 14, r.top, r.right, r.bottom, 14, Brush(kRed));
      FillSlanted(r.right + 4, r.top, r.right + 14, r.bottom, 14, Brush(kDarkRed));
    } else {
      FillSlanted(r.left - 14, r.top, r.right, r.bottom, 14, Brush(kWhite, 0.75f));
    }
    const bool missing = OptionMissing(option);
    // The HD textures without their pack are to be put right: in red; FRAME GENERATION only greyed.
    const bool greyed = missing && option != Option::kHd;
    const D2D1_COLOR_F ink = selected ? kWhite : greyed ? kGrey : kInk, arrow = selected ? kWhite : kRed;
    const OptionLook look = LookOf(i);
    Text(look.label, look.format, {r.left + 12, r.top, look.arrow, r.bottom}, ink);
    const float left = look.arrow, right = r.right - 16, cy = (r.top + r.bottom) / 2;
    if (!missing) {
      FillTriangle({left, cy}, {left + 9, cy - 8}, {left + 9, cy + 8}, Brush(arrow));
      FillTriangle({right, cy}, {right - 9, cy - 8}, {right - 9, cy + 8}, Brush(arrow));
    }
    Text(OptionText(option, OptionNow(option)), g_value.Get(), {left + 14, r.top, right - 14, r.bottom},
         missing && !greyed && !selected ? kRed : ink, DWRITE_TEXT_ALIGNMENT_CENTER);
  }
}

// ---------------------------------------------------------------------------------------------
// Local change (29/12/2026, Tazz: « une touche qui propose un benchmark du hardware et propose une configuration
// pour jouer dans de bonnes conditions », « pas de manière visible (avec barre de progression) », « toujours se caler
// sur la résolution actuelle de l'écran, et pour du MSAA »): Y on the OPTIONS page, TEST THIS PC. The game itself draws
// a race, hidden and silent (pgr4.exe --pgr4_pc_test, src/pgr4_pc_test.cpp), from the highest settings, at the scale
// that fills the screen, with MSAA, for those that hold 60 images a second; before it, once with the player's settings
// when they are in MSAA too. No upscaler nor frame generation in it, ever (Tazz: « rien des upscalers »). Its user
// folder and its shaders are its own (pc_test in the player's, gone afterwards): neither the saves, the account nor the
// caches are touched, and pgr4.toml changes only with APPLY. Off: pgr4_launcher_pc_test = false.
enum class PcTest { kNone, kRunning, kResult };
PcTest g_pc_test = PcTest::kNone;
bool g_pc_test_offered = true;

// What the game measures one step at a time, in its order (src/pgr4_pc_test.cpp Value).
constexpr int kPcTestSettings = 8;
constexpr Option kPcTestOptions[kPcTestSettings] = {Option::kQuality, Option::kHd, Option::kEffects, Option::kDetails,
                                                    Option::kCrowd, Option::kVolumetric, Option::kAo, Option::kAniso};
constexpr const char* kPcTestNames[kPcTestSettings] = {"msaa", "hd", "effects", "details", "crowd", "volumetric", "ao",
                                                       "aniso"};
// The page's lines.
constexpr Option kPcTestLines[] = {Option::kScale, Option::kAa, Option::kQuality, Option::kHd, Option::kEffects,
                                   Option::kDetails, Option::kCrowd, Option::kVolumetric, Option::kAo, Option::kAniso};

struct PcTestRun {
  HANDLE process = nullptr, job = nullptr;
  bool compared = false;    // the player's settings measured first
  bool choosing = false;    // the second run
  int msaa = 8, hd = 1;     // the second run's start: lighter when the game could not hold it
  int part = 0, setting = -1, value = 0;  // progress.txt: thousandths, what is measured
  bool measured = false;    // the race was reached
  std::string said;         // progress.txt as last read, and when it changed
  ULONGLONG moved = 0, read = 0;
  float bar = 0;
  double fps_now = 0, fps_new = 0;
  bool holds = false;
  Options proposed;
} g_pc_run;

fs::path PcTestFolder() { return AccountFolder() / "pc_test"; }

// The scale that fills the game's screen (FirstLaunchScale's rule, for the screen the game opens on).
int PcTestScale() {
  const ScreenMode& screen = g_options.desktop;
  const int set = g_options.height;
  const int rows = set ? std::clamp(set, 360, 2160)
                       : std::clamp(int(std::lround(1280.0 * screen.height / screen.width / 2.0)) * 2, 360, 800);
  return std::clamp(std::max((screen.height + rows - 1) / rows, (screen.width + 1279) / 1280), 1, 4);
}

void PcTestEndProcess() {
  PcTestRun& r = g_pc_run;
  if (r.process) {
    TerminateProcess(r.process, 1);
    WaitForSingleObject(r.process, 5000);
    CloseHandle(r.process);
  }
  if (r.job) CloseHandle(r.job);
  r.process = r.job = nullptr;
}

// Given up, or over: nothing of it left.
void PcTestStop() {
  if (g_pc_test == PcTest::kNone) return;
  if (g_pc_test == PcTest::kRunning) {
    PcTestEndProcess();
    SetThreadExecutionState(ES_CONTINUOUS);
    std::error_code ec;
    fs::remove_all(PcTestFolder(), ec);
  }
  g_pc_test = PcTest::kNone;
}

bool PcTestLaunch() {
  PcTestRun& r = g_pc_run;
  const Options& o = g_options;
  const fs::path exe = g_dir / "pgr4.exe", folder = PcTestFolder();
  std::error_code ec;
  fs::create_directories(folder, ec);
  fs::remove(folder / "progress.txt", ec);
  fs::remove(folder / "result.txt", ec);
  const auto arg = [](const wchar_t* name, std::wstring value) {
    while (!value.empty() && (value.back() == L'\\' || value.back() == L'/')) value.pop_back();
    return value.empty() ? std::wstring() : std::wstring(L" --") + name + L"=\"" + value + L"\"";
  };
  std::wstring command = L"\"" + exe.wstring() + L"\"" + arg(L"game_data_root", g.game_dir) +
                         arg(L"update_data_root", g.update_dir) + arg(L"user_data_root", folder.wstring()) +
                         arg(L"cache_root", (folder / "cache").wstring()) + arg(L"pgr4_pc_test_out", folder.wstring());
  // Its own window never shown, nor heard, nor held back; the frames drawn alone are counted.
  command += L" --pgr4_launcher=true --pgr4_pc_test=true --window_hidden=true --audio_mute=true --vibration=false"
             L" --fullscreen=true --fullscreen_exclusive=false --d3d12_present_vsync=false"
             L" --pgr4_native_present_interval=1 --pgr4_native_fps_limit=0 --pgr4_native_dlss_fg=false"
             L" --pgr4_native_frame_generation=false --pgr4_native_xess_fg=false --pgr4_native_prewarm=false"
             L" --pgr4_native_upscaler=false --pgr4_native_dlss5=false";
  const auto set = [&command](const wchar_t* name, int value) {
    command += std::wstring(L" --") + name + L"=" + std::to_wstring(value);
  };
  const auto flag = [&command](const wchar_t* name, bool on) {
    command += std::wstring(L" --") + name + (on ? L"=true" : L"=false");
  };
  // It starts light on the card's memory, and goes up to these when they fit (src/pgr4_pc_test.cpp Fits).
  const int msaa = r.choosing ? r.msaa : o.msaa;
  set(L"pgr4_native_msaa", std::min(msaa, 2));
  flag(L"pgr4_native_texture_hd", false);
  set(L"pgr4_pc_test_msaa", msaa);
  flag(L"pgr4_pc_test_hd", r.choosing ? r.hd != 0 : o.hd_pack && o.hd);
  if (r.choosing) {
    flag(L"pgr4_pc_test_choose", true);
    set(L"pgr4_native_resolution_scale", r.proposed.scale);
    flag(L"pgr4_native_enhanced_reflections", true);
    set(L"pgr4_native_details", 3);
    flag(L"pgr4_crowd_all_3d", true);
    flag(L"pgr4_native_volumetric_effects", true);
    flag(L"pgr4_native_volumetric", true);
    flag(L"pgr4_native_gtao", true);
    set(L"pgr4_native_anisotropy", 16);
  } else {  // the rest as pgr4.toml has it; the scale the first launch would set, as the page shows it
    set(L"pgr4_native_resolution_scale", o.scale);
  }
  STARTUPINFOW si = {sizeof(si)};
  si.dwFlags = STARTF_USESHOWWINDOW;
  si.wShowWindow = SW_HIDE;
  PROCESS_INFORMATION pi = {};
  // In a job of the launcher's: however the launcher ends, the hidden game ends with it.
  r.job = CreateJobObjectW(nullptr, nullptr);
  JOBOBJECT_EXTENDED_LIMIT_INFORMATION limit = {};
  limit.BasicLimitInformation.LimitFlags = JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
  if (r.job) SetInformationJobObject(r.job, JobObjectExtendedLimitInformation, &limit, sizeof(limit));
  if (!CreateProcessW(exe.c_str(), command.data(), nullptr, nullptr, FALSE, CREATE_SUSPENDED, nullptr, g_dir.c_str(),
                      &si, &pi)) {
    Log(Fmt("PC test: the game does not start: error %lu", GetLastError()));
    PcTestEndProcess();
    return false;
  }
  if (r.job && !AssignProcessToJobObject(r.job, pi.hProcess))
    Log(Fmt("PC test: no job: error %lu", GetLastError()));
  ResumeThread(pi.hThread);
  CloseHandle(pi.hThread);
  r.process = pi.hProcess;
  r.part = r.value = 0;
  r.setting = -1;
  r.measured = false;
  r.said.clear();
  r.moved = GetTickCount64();
  if (r.choosing)
    Log(Fmt("PC test: the search started, scale %d, from MSAA %d, HD textures %d", r.proposed.scale, r.msaa, r.hd));
  else
    Log(Fmt("PC test: the player's settings started, scale %d, MSAA %d", o.scale, o.msaa));
  return true;
}

void PcTestFailed() {
  Log("PC test: not finished, nothing changed");
  PcTestStop();
  g.message = T(kPcTestFailed);
}

void PcTestStart() {
  g.message.clear();
  if (!g_pc_test_offered || !Ready() || g_pc_test != PcTest::kNone) return;
  if (OwnGameRunning()) {
    g.message = T(kOptionsGameRuns);
    return;
  }
  LoadOptions();  // the screen as it is now
  g_pc_run = {};
  g_pc_run.hd = g_options.hd_pack;
  g_pc_run.proposed = g_options;
  g_pc_run.proposed.aa = 0;
  g_pc_run.proposed.scale = PcTestScale();
  g_pc_run.compared = g_options.aa == 0;
  g_pc_run.choosing = !g_pc_run.compared;
  std::error_code ec;
  fs::remove_all(PcTestFolder(), ec);
  g_pc_test = PcTest::kRunning;
  SetThreadExecutionState(ES_CONTINUOUS | ES_SYSTEM_REQUIRED | ES_DISPLAY_REQUIRED);
  if (!PcTestLaunch()) PcTestFailed();
}

// The second run's settings, of result.txt; false when it is not whole.
bool PcTestRead(double& fps, bool& holds, int (&value)[kPcTestSettings]) {
  std::ifstream in(PcTestFolder() / "result.txt");
  std::string name;
  int read = 0;
  while (in >> name && name != "end") {
    double v = 0;
    if (!(in >> v)) return false;
    if (name == "fps") fps = v;
    if (name == "holds") holds = v != 0;
    for (int i = 0; i < kPcTestSettings; ++i)
      if (name == kPcTestNames[i]) value[i] = int(v), ++read;
  }
  return name == "end" && read == kPcTestSettings && fps > 0;
}

// The game says where it is; three minutes without a word (it says each frame's shaders and textures while it gets
// ready), and it is taken for stopped.
ULONGLONG g_pc_test_silence = 180000;  // tests: --pc_test_silence=<ms>

void PollPcTest() {
  PcTestRun& r = g_pc_run;
  if (g_pc_test != PcTest::kRunning) return;
  const ULONGLONG now = GetTickCount64();
  if (now - r.read < 100) return;
  r.read = now;
  if (std::ifstream in(PcTestFolder() / "progress.txt"); in) {
    std::string line;
    std::getline(in, line);
    int part = 0, setting = 0, value = 0;
    if (line != r.said && sscanf_s(line.c_str(), "%d %d %d", &part, &setting, &value) == 3) {
      r.said = line;
      r.moved = now;
      r.part = part;
      r.setting = setting;
      r.value = value;
      r.measured |= setting != -1;
    }
  }
  const float part = float(r.part) / 1000;
  r.bar = std::max(r.bar, !r.compared ? part : r.choosing ? 0.3f + 0.7f * part : 0.3f * part);
  const bool over = WaitForSingleObject(r.process, 0) == WAIT_OBJECT_0;
  if (!over && now - r.moved < g_pc_test_silence) return;
  DWORD code = 0;
  GetExitCodeProcess(r.process, &code);
  PcTestEndProcess();
  double fps = 0;
  bool holds = false;
  int value[kPcTestSettings] = {};
  const bool read = over && PcTestRead(fps, holds, value);
  Log(Fmt("PC test: the game %s, code %lX; %s, %.1f images/s", over ? "ended" : "silent, ended", code,
          read ? "measured" : "no result", fps));
  if (!r.choosing) {
    if (read) r.fps_now = fps;  // else unknown: the search is made all the same
    r.choosing = true;
    if (!PcTestLaunch()) PcTestFailed();
    return;
  }
  if (!read) {
    // It drew, then fell: too much for this card. Lighter: fewer samples, then without the HD textures. Fallen before
    // its first measure, the lightest of all: no use in trying again.
    if (!r.measured || (r.msaa == 2 && !r.hd)) return PcTestFailed();
    if (r.msaa > 2) {
      r.msaa /= 2;
    } else {
      r.hd = 0;
    }
    if (!PcTestLaunch()) PcTestFailed();
    return;
  }
  Options& p = r.proposed;
  r.fps_new = fps;
  r.holds = holds;
  p.msaa = value[0];
  if (p.hd_pack) p.hd = value[1] != 0;
  p.effects = value[2] != 0;
  p.details = value[3];
  p.crowd = value[4] != 0;
  p.volumetric = value[5] != 0;
  p.ao = value[6] != 0;
  p.anisotropy = value[7];
  PcTestStop();
  g_pc_test = PcTest::kResult;
}

// Whether a line's setting is another one than now.
bool PcTestChanges(Option option) {
  const Options &o = g_options, &p = g_pc_run.proposed;
  switch (option) {
    case Option::kScale: return o.scale != p.scale;
    case Option::kAa: return o.aa != p.aa;
    case Option::kQuality: return o.aa != p.aa || o.msaa != p.msaa;
    case Option::kHd: return o.hd_pack && o.hd != p.hd;
    case Option::kEffects: return o.effects != p.effects;
    case Option::kDetails: return o.details != p.details;
    case Option::kCrowd: return o.crowd != p.crowd;
    case Option::kVolumetric: return o.volumetric != p.volumetric;
    case Option::kAo: return o.ao != p.ao;
    case Option::kAniso: return o.anisotropy != p.anisotropy;
    default: return false;
  }
}
bool PcTestChangesAny() {
  return std::any_of(std::begin(kPcTestLines), std::end(kPcTestLines), PcTestChanges);
}
// Its name with the settings now, or with the proposed ones.
std::wstring PcTestText(Option option, bool proposed) {
  const Options kept = g_options;
  if (proposed) g_options = g_pc_run.proposed;
  const std::wstring text = OptionText(option, OptionNow(option));
  g_options = kept;
  return text;
}

void PcTestApply() {
  if (!PcTestChangesAny()) return;
  if (OwnGameRunning()) {
    g.message = T(kOptionsGameRuns);
    return;
  }
  const Options p = g_pc_run.proposed;
  const auto at = [](const auto& list, int value) {
    return int(std::find(std::begin(list), std::end(list), value) - std::begin(list));
  };
  std::string changed;
  for (const Option option : kPcTestLines) {
    if (!PcTestChanges(option)) continue;
    changed += Fmt(" %d", int(option));
    switch (option) {
      case Option::kScale: SetOption(option, p.scale - 1); break;
      case Option::kAa: SetOption(option, 0); break;
      case Option::kQuality: if (g_options.msaa != p.msaa) SetOption(option, at(kMsaas, p.msaa)); break;
      case Option::kHd: SetOption(option, p.hd); break;
      case Option::kEffects: SetOption(option, p.effects); break;
      case Option::kDetails: SetOption(option, p.details); break;
      case Option::kCrowd: SetOption(option, p.crowd); break;
      case Option::kVolumetric: SetOption(option, p.volumetric); break;
      case Option::kAo: SetOption(option, p.ao); break;
      case Option::kAniso: SetOption(option, at(kAnisotropies, p.anisotropy)); break;
      default: break;
    }
  }
  Log("PC test: applied, the options" + changed);
  PcTestStop();
  g.message = T(kPcTestApplied);
  g_options_said = true;
}

void PcTestBack() {
  g.message.clear();
  if (g_pc_test == PcTest::kRunning) Log("PC test: given up");
  PcTestStop();
}

// A text with "%s" filled, one after the other.
std::wstring PcTestFilled(Str text, std::initializer_list<std::wstring> with) {
  std::wstring all = T(text);
  for (const std::wstring& w : with)
    if (const size_t at = all.find(L"%s"); at != all.npos) all.replace(at, 2, w);
  return all;
}
std::wstring PcTestScreenText() {
  return std::to_wstring(g_options.desktop.width) + L"\u00A0x\u00A0" + std::to_wstring(g_options.desktop.height);
}

void DrawPcTestBar() {
  const PcTestRun& r = g_pc_run;
  const float mid = (166 + g_height) / 2, left = 220, right = kWidth - 220;
  Text(T(kPcTestTitle), g_menu_big.Get(), {0, mid - 64, kWidth, mid - 14}, kInk, DWRITE_TEXT_ALIGNMENT_CENTER);
  FillSlanted(left, mid, right, mid + 14, 5, Brush(kInk, 0.15f));
  if (r.bar > 0) FillSlanted(left, mid, left + (right - left) * std::min(r.bar, 1.0f), mid + 14, 5, Brush(kRed));
  std::wstring what;
  if (r.setting < 0 || r.setting >= kPcTestSettings) {
    what = T(r.setting == -1 ? kPcTestLoading : r.choosing ? kPcTestMost : kPcTestYours);
  } else {
    const Option option = kPcTestOptions[r.setting];
    const int value = option == Option::kAniso
                          ? int(std::find(std::begin(kAnisotropies), std::end(kAnisotropies), r.value) - kAnisotropies)
                          : r.value;
    what = (option == Option::kQuality ? L"MSAA" : OptionLabel(option)) +
           (kLanguages[g.language].value == 4 ? L" : " : L": ") +
           (option == Option::kQuality ? std::to_wstring(value) + L"X"
                                       : OptionText(option, std::clamp(value, 0, OptionChoices(option) - 1)));
  }
  Text(what, g_menu_small.Get(), {0, mid + 24, kWidth, mid + 52}, kInk, DWRITE_TEXT_ALIGNMENT_CENTER);
  DrawHelp(PcTestFilled(kPcTestHelp, {PcTestScreenText()}), kInk);
  const float width = HintWidth(T(kCancel)), x = kHelpRight - width;
  DrawButtonHint(x, g_hints_y, L"B", kRed, T(kCancel));
  g_hint_hits.push_back({HintRect(x, g_hints_y, width), L'B'});
}

// In the largest of these sizes that fits.
IDWriteTextFormat* PcTestFit(const std::wstring& text, float width, std::initializer_list<IDWriteTextFormat*> formats) {
  for (IDWriteTextFormat* format : formats)
    if (TextWidth(text, format) <= width) return format;
  return *(formats.end() - 1);
}

void DrawPcTestResult() {
  const PcTestRun& r = g_pc_run;
  const float left = kMenuLeft, right = 640, top = kMenuTop - 2, first = 356, second = 498;
  Text(T(kPcTestNow), g_value.Get(), {first, top, second - 10, top + 28}, kGrey, DWRITE_TEXT_ALIGNMENT_CENTER);
  Text(T(kPcTestProposed), g_value.Get(), {second, top, right - 10, top + 28}, kRed, DWRITE_TEXT_ALIGNMENT_CENTER);
  float y = top + 32;
  for (const Option option : kPcTestLines) {
    const bool changed = PcTestChanges(option);
    FillSlanted(left - 14, y, right, y + 31, 12, Brush(kWhite, 0.75f));
    if (changed) FillSlanted(second, y, right, y + 31, 12, Brush(kRed));
    const std::wstring label = OptionLabel(option), now = PcTestText(option, false), after = PcTestText(option, true);
    Text(label, PcTestFit(label, first - left - 20, {g_menu_small.Get(), g_option_long.Get()}),
         {left + 12, y, first, y + 31}, kInk);
    IDWriteTextFormat* const format =
        PcTestFit(now, second - first - 14, {g_value.Get(), g_small.Get(), g_value_small.Get()});
    // One upscaler's mode is longer in Russian than the column: over the room its name leaves.
    const bool wide = TextWidth(now, format) > second - first - 10;
    Text(now, format, {wide ? first - 80 : first, y, second - (wide ? 6 : 10), y + 31}, kGrey,
         wide ? DWRITE_TEXT_ALIGNMENT_TRAILING : DWRITE_TEXT_ALIGNMENT_CENTER);
    Text(after, PcTestFit(after, right - second - 24, {g_value.Get(), g_small.Get(), g_value_small.Get()}),
         {second, y, right - 10, y + 31}, changed ? kWhite : kInk, DWRITE_TEXT_ALIGNMENT_CENTER);
    y += 36;
  }
  const float a = 672, b = kHelpRight;
  g_render->FillRectangle({a, top, b, y - 5}, Brush(kWhite, 0.75f));
  FillSlanted(a, top, a + 210, top + 34, 10, Brush(kRed));
  Text(T(kPcTestResult), g_radio_badge.Get(), {a + 16, top, a + 206, top + 34}, kWhite, DWRITE_TEXT_ALIGNMENT_CENTER);
  Text(g_card.name, PcTestFit(g_card.name, b - a - 30, {g_value.Get(), g_small.Get(), g_value_small.Get()}),
       {a + 20, top + 50, b - 10, top + 76}, kInk);
  const std::wstring screen = PcTestFilled(kPcTestScreen, {PcTestScreenText(), std::to_wstring(g_options.hz)});
  Text(screen, PcTestFit(screen, b - a - 30, {g_value.Get(), g_small.Get(), g_value_small.Get()}),
       {a + 20, top + 78, b - 10, top + 104}, kGrey);
  // Rounded down: 59.7 is not 60.
  const auto images = [](double fps) { return std::to_wstring(int(fps)); };
  const bool both = r.fps_now > 0;  // the player's settings measured too; else the proposed ones' alone, between
  if (both) {
    Text(images(r.fps_now), g_title_big.Get(), {a + 20, top + 132, a + 160, top + 214}, kGrey);
    Text(T(kPcTestFpsNow), g_value.Get(), {a + 156, top + 132, b - 6, top + 214}, kGrey);
  }
  const float at = top + (both ? 246 : 189);
  Text(images(r.fps_new), g_title_big.Get(), {a + 20, at, a + 160, at + 82}, kRed);
  Text(T(kPcTestFpsNew), g_value.Get(), {a + 156, at, b - 6, at + 82}, kInk);
  const bool changes = PcTestChangesAny();
  DrawHelp(!g.message.empty() ? g.message
                              : std::wstring(T(!r.holds ? kPcTestWeak : changes ? kPcTestDone : kPcTestSame)),
           g.message.empty() ? kInk : kRed);
  float width = HintWidth(T(kReturn)), x = kHelpRight - width;
  DrawButtonHint(x, g_hints_y, L"B", kRed, T(kReturn));
  g_hint_hits.push_back({HintRect(x, g_hints_y, width), L'B'});
  if (!changes) return;
  width = HintWidth(T(kApply));
  x -= HintGap() + width;
  DrawButtonHint(x, g_hints_y, L"A", kGreen, T(kApply));
  g_hint_hits.push_back({HintRect(x, g_hints_y, width), L'A'});
}
bool PcTestShown() { return g_pc_test != PcTest::kNone; }

void DrawOptionsFooter() {
  const bool missing = !g_option_none && OptionMissing(Option(g_option));
  const bool no_pack = missing && Option(g_option) == Option::kHd;
  const std::wstring help = !g.message.empty() ? g.message
                            : g_option_none    ? std::wstring(T(kOptionsHelp))
                            : missing          ? std::wstring(T(OptionMissingHelp(Option(g_option))))
                                               : std::wstring(T(OptionHelp(Option(g_option))));
  DrawHelp(help, (g.message.empty() || g_options_said) && !no_pack ? kInk : kRed);
  // BACK alone (Tazz: « juste B pour retour, les choix s'enregistrent toujours quand ils sont modifiés »):
  // nothing to confirm, so A changes nothing here, nor Enter.
  float width = HintWidth(T(kReturn)), x = kHelpRight - width;
  DrawButtonHint(x, g_hints_y, L"B", kRed, T(kReturn));
  g_hint_hits.push_back({HintRect(x, g_hints_y, width), L'B'});
  if (!g_pc_test_offered || !Ready()) return;  // local change (29/12/2026): TEST THIS PC, with a game to run
  width = HintWidth(T(kPcTest));
  x -= HintGap() + width;
  DrawButtonHint(x, g_hints_y, L"Y", kYellow, T(kPcTest));
  g_hint_hits.push_back({HintRect(x, g_hints_y, width), L'Y'});
}

// Local change (28/12/2026): the MY RADIOS page: the stations on the left, the chosen one's songs on the right,
// each in its white panel under a red title, eight lines and the one that adds.
constexpr float kRadioTop = 186, kRadioEnd = 574, kRadioPitch = 37, kRadioHeight = 30;
constexpr float kRadioFirst = kRadioTop + 46, kRadioLast = kRadioEnd - 40;  // the first line, the adding one
constexpr float kRadioLeft[2] = {kMenuLeft, 432}, kRadioRight[2] = {396, kHelpRight};

D2D1_RECT_F RadioLineRect(int column, int line) {
  const float y = line == kRadioBottom ? kRadioLast
                                       : kRadioFirst + kRadioPitch * float(line - g_radio_tops[column]);
  return {kRadioLeft[column], y, kRadioRight[column], y + kRadioHeight};
}
bool RadioScrolls(int column) { return RadioTopMost(column) > 0; }
D2D1_RECT_F RadioBar(int column) {
  return {kRadioRight[column] - 10, kRadioFirst, kRadioRight[column] - 5, kRadioFirst + 294};
}
D2D1_RECT_F RadioThumb(int column) {
  D2D1_RECT_F r = RadioBar(column);
  const float all = r.bottom - r.top, count = float(std::max(RadioCount(column), 1));
  r.top += all * float(g_radio_tops[column]) / count;
  r.bottom = r.top + all * float(kRadioLines) / count;
  return r;
}

void DrawRadioTitle(int column, const std::wstring& text) {
  const float left = kRadioLeft[column], width = std::min(TextWidth(text, g_radio_badge.Get()) + 40, 400.0f);
  FillSlanted(left, kRadioTop, left + width, kRadioTop + 34, 10, Brush(kRed));
  Text(text, g_radio_badge.Get(), {left + 16, kRadioTop, left + width - 4, kRadioTop + 34}, kWhite,
       DWRITE_TEXT_ALIGNMENT_CENTER);
}

std::wstring SongTime(int seconds) {
  if (seconds <= 0) return {};
  const int hours = seconds / 3600, minutes = seconds / 60 % 60;
  return Widen(hours ? Fmt("%d:%02d:%02d", hours, minutes, seconds % 60) : Fmt("%d:%02d", minutes, seconds % 60));
}

void DrawRadios() {
  FixRadios();
  const pgr4::RadioStation* station = StationNow();
  for (int column : {0, 1})
    g_render->FillRectangle({kRadioLeft[column], kRadioTop, kRadioRight[column], kRadioEnd}, Brush(kWhite, 0.75f));
  DrawRadioTitle(0, T(kRadios));
  if (station)
    Text(std::to_wstring(g_radios.Tracks()) + L" / " + std::to_wstring(pgr4::kMostTracks), g_value.Get(),
         {kRadioLeft[0], kRadioTop, kRadioRight[0] - 14, kRadioTop + 34}, kGrey, DWRITE_TEXT_ALIGNMENT_TRAILING);

  // A line's bar: red under the mouse, or the controller's and the keyboard's; grey for the chosen station, and
  // for the song X and Y act on while the mouse is elsewhere. Its texts' ink then.
  const RadioSpot lit = g_radio_adding ? RadioSpot{} : g_radio_mouse && !g_radio_sure ? g_radio_hover : g_radio_focus;
  const auto bar = [&](int column, int line) {
    const D2D1_RECT_F r = RadioLineRect(column, line);
    const bool chosen = column == 0 ? line == g_radio_station && station
                                    : g_radio_focus == RadioSpot{column, line} && line != kRadioBottom;
    const float right = r.right - (RadioScrolls(column) || column == 1 ? 16 : 2);
    if (lit == RadioSpot{column, line}) {
      FillSlanted(r.left + 3, r.top, right - 14, r.bottom, 8, Brush(kRed));
      FillSlanted(right - 10, r.top, right - 4, r.bottom, 8, Brush(kDarkRed));
      return true;
    }
    if (chosen) FillSlanted(r.left + 3, r.top, right - 14, r.bottom, 8, Brush(kInk, 0.10f));
    return false;
  };
  const auto scroll = [&](int column) {
    if (!RadioScrolls(column)) return;
    g_render->FillRectangle(RadioBar(column), Brush(kInk, 0.10f));
    g_render->FillRectangle(RadioThumb(column), Brush(kRed));
  };
  const auto bottom = [&](int column, Str text) {
    if (!RadioHasBottom(column)) return;
    const D2D1_RECT_F r = RadioLineRect(column, kRadioBottom);
    const bool red = bar(column, kRadioBottom);
    Text(L"+  " + std::wstring(T(text)), g_radio_name.Get(), {r.left + 20, r.top - 2, r.right - 20, r.bottom},
         red ? kWhite : kRed);
  };

  const float shift = RadioScrolls(0) ? 14.0f : 0.0f;
  for (int i = g_radio_tops[0]; i < std::min(RadioCount(0), g_radio_tops[0] + kRadioLines); ++i) {
    const D2D1_RECT_F r = RadioLineRect(0, i);
    const bool red = bar(0, i);
    const pgr4::RadioStation& s = g_radios.stations[size_t(i)];
    Text(s.name, g_radio_name.Get(), {r.left + 20, r.top - 2, r.right - 66 - shift, r.bottom}, red ? kWhite : kInk);
    Text(std::to_wstring(s.tracks.size()), g_value.Get(), {r.right - 80 - shift, r.top - 2, r.right - 30 - shift, r.bottom},
         red ? kWhite : kGrey, DWRITE_TEXT_ALIGNMENT_TRAILING);
  }
  scroll(0);
  bottom(0, kNewStation);

  const D2D1_RECT_F middle = {kRadioLeft[1] + 30, kRadioTop, kRadioRight[1] - 30, kRadioEnd};
  if (!station) {
    Text(T(kFirstStation), g_radio_said.Get(), middle, kGrey, DWRITE_TEXT_ALIGNMENT_CENTER);
    return;
  }
  DrawRadioTitle(1, station->name);
  Text(std::to_wstring(station->tracks.size()) + L" / " + std::to_wstring(pgr4::kMostInStation), g_value.Get(),
       {kRadioLeft[1], kRadioTop, kRadioRight[1] - 14, kRadioTop + 34}, kGrey, DWRITE_TEXT_ALIGNMENT_TRAILING);
  const std::vector<int> shown = SongsShown();
  if (station->tracks.empty())
    Text(T(kStationEmpty), g_radio_said.Get(), middle, kGrey, DWRITE_TEXT_ALIGNMENT_CENTER);
  for (int i = g_radio_tops[1]; i < std::min(int(shown.size()), g_radio_tops[1] + kRadioLines); ++i) {
    const D2D1_RECT_F r = RadioLineRect(1, i);
    const bool red = bar(1, i);
    const pgr4::RadioTrack& t = station->tracks[size_t(shown[size_t(i)])];
    const D2D1_COLOR_F ink = red ? kWhite : kInk, grey = red ? kWhite : kGrey;
    const float top = r.top - 2;
    Text(std::to_wstring(i + 1), g_value.Get(), {r.left + 12, top, r.left + 42, r.bottom}, grey,
         DWRITE_TEXT_ALIGNMENT_TRAILING);
    Text(t.title.empty() ? fs::path(t.path).stem().wstring() : t.title, g_radio_song.Get(),
         {r.left + 54, top, r.left + 312, r.bottom}, ink);
    Text(t.artist, g_value.Get(), {r.left + 324, top, r.left + 480, r.bottom}, grey);
    Text(SongTime(t.seconds), g_value.Get(), {r.left + 482, top, r.right - 30, r.bottom}, grey,
         DWRITE_TEXT_ALIGNMENT_TRAILING);
  }
  scroll(1);
  bottom(1, kAddSongs);
}

// The chosen station's songs whose disk is not here.
int SongsAway() {
  const pgr4::RadioStation* station = StationNow();
  return station ? int(station->tracks.size() - SongsShown().size()) : 0;
}

void DrawRadiosFooter() {
  const pgr4::RadioStation* station = StationNow();
  const bool song = g_radio_focus.column == 1, line = g_radio_focus.line != kRadioBottom;
  std::wstring help;
  D2D1_COLOR_F ink = kInk;
  if (g_radio_adding) {
    help = Counted(kSongsReading, g_radio_adding->read);
    if (const size_t at = help.find(L"{m}"); at != help.npos)
      help.replace(at, 3, std::to_wstring(g_radio_adding->total));
  } else if (g_radio_sure && station) {
    const int songs = int(station->tracks.size());
    help = Counted(songs ? kRadioAsk : kRadioAskEmpty, songs, station->name);
    ink = kRed;
  } else if (!g_radio_note.empty()) {
    help = g_radio_note;
    ink = g_radio_note_ink == NoteInk::kGood ? kGreen : g_radio_note_ink == NoteInk::kBad ? kRed : kInk;
  } else if (const int away = SongsAway(); away && (song || line)) {
    help = Counted(kSongsAway, away);
  } else {
    help = T(song ? kSongsHelp : RadioHasBottom(0) ? kStationsHelp : kStationsMost);
  }
  DrawHelp(help, ink);

  struct Hint {
    const wchar_t* letter;
    D2D1_COLOR_F color;
    Str label;
  };
  const D2D1_COLOR_F blue = D2D1::ColorF(0.10f, 0.40f, 0.85f);
  std::vector<Hint> hints;
  if (g_radio_adding) {
    hints = {{L"B", kRed, kCancel}};
  } else if (g_radio_sure) {
    hints = {{L"A", kGreen, kRadioDelete}, {L"B", kRed, kCancel}};
  } else {
    // As the menu's: words alone (the mouse or the keyboard last), only what can be clicked.
    if (g_pad_hints && !line) hints.push_back({L"A", kGreen, kSelect});
    if (g_pad_hints && line && !song) hints.push_back({L"A", kGreen, kRadioSongs});
    if (line && !song && station) {
      hints.push_back({L"X", blue, kRadioRename});
      hints.push_back({L"Y", kYellow, kRadioDelete});
    }
    if (line && song) {
      if (RoomInStation()) hints.push_back({L"X", blue, kRadioAdd});
      hints.push_back({L"Y", kYellow, kRadioRemove});
    }
    hints.push_back({L"B", kRed, kReturn});
  }
  float x = kHelpRight;
  for (int i = int(hints.size()) - 1; i >= 0; --i) {
    const float width = HintWidth(T(hints[size_t(i)].label));
    x -= width;
    DrawButtonHint(x, g_hints_y, hints[size_t(i)].letter, hints[size_t(i)].color, T(hints[size_t(i)].label));
    g_hint_hits.push_back({HintRect(x, g_hints_y, width), hints[size_t(i)].letter[0]});
    x -= HintGap();
  }
}

// Local change (27/12/2026): the ONLINE ACCOUNT page's rows, on the menu's places.
D2D1_RECT_F AccountRowRect(int i) {
  const float top = kMenuTop + float(i) * kRowHeight;
  return {kMenuLeft, top, kMenuRight, top + kRowHeight - 6};
}

D2D1_RECT_F FieldRect(int i) {
  const float top = 226 + float(i) * 37;
  if (NameForm()) return {kMenuLeft + 12, top + 18, 540, top + 50};  // alone, no label
  return {380, top, 860, top + 32};
}

// Under the checks on the menu, at their place on the page: its title, the nickname and whether
// this PC is signed in. It only shows.
void DrawAccountCard(D2D1_RECT_F r) {
  g_render->FillRectangle(r, Brush(kWhite, 0.75f));
  const float badge = TextWidth(T(kAccount), g_badge.Get()) + 40;
  FillSlanted(r.left, r.top, r.left + badge, r.top + 34, 10, Brush(kRed));
  Text(T(kAccount), g_badge.Get(), {r.left + 6, r.top, r.left + badge + 16, r.top + 34}, kWhite,
       DWRITE_TEXT_ALIGNMENT_CENTER);
  const std::wstring name = Widen(g_account.account.name);
  const bool in = !name.empty() && !g_account.again;
  const float top = r.top + 38, left = r.left + 50, right = r.right - 16;
  const D2D1_ELLIPSE dot = {{r.left + 30, name.empty() ? (top + r.bottom - 4) / 2 : top + 15}, 6, 6};
  g_render->FillEllipse(dot, Brush(in ? kGreen : !name.empty() ? kYellow : kGrey));
  const wchar_t* state = T(in ? kAccountIn : name.empty() ? kAccountNone : kAccountAgain);
  if (name.empty()) {
    Text(state, g_value.Get(), {left, top, right, r.bottom - 4}, kGrey);
    return;
  }
  // As the checks: the nickname, its state under it. Fifteen wide letters: smaller.
  IDWriteTextFormat* format =
      TextWidth(name, g_menu.Get()) <= right - left ? g_menu.Get() : g_menu_small.Get();
  Text(name, format, {left, top, r.right, top + 30}, kInk);
  Text(state, g_small.Get(), {left, top + 28, right, r.bottom - 4}, kGrey);
}

Str AccountRowText(AccountRow row, bool help) {
  switch (row) {
    case AccountRow::kCreate: return help ? kAccountCreateHelp : kAccountCreate;
    case AccountRow::kSignIn: return help ? kAccountSignInHelp : kAccountSignIn;
    case AccountRow::kChange: return help ? kAccountChangeHelp : kAccountChange;
    case AccountRow::kSignOut: return help ? kAccountSignOutHelp : kAccountSignOut;
    case AccountRow::kDelete: return help ? kAccountDeleteHelp : kAccountDelete;
  }
  return kAccount;
}

Str FieldText(Field field, bool help) {
  switch (field) {
    case Field::kName: return help ? kFieldNameHelp : kFieldName;
    case Field::kPassword: return help ? kFieldPasswordHelp : kFieldPassword;
    case Field::kOld: return help ? kFieldPasswordHelp : kFieldOldPassword;
    case Field::kNew: return help ? kFieldNewHelp : kFieldNewPassword;
    case Field::kAgain: return help ? kFieldAgainHelp : kFieldAgain;
    case Field::kPlayer: return help ? kNameInvalid : kName;
    case Field::kStation: return help ? kStationNameHelp : kStationName;  // local change (28/12/2026)
  }
  return kAccount;
}

void DrawForm() {
  const Str title = g_form == Form::kCreate   ? kAccountCreate
                    : g_form == Form::kSignIn ? kAccountSignIn
                    : g_form == Form::kChange ? kAccountChange
                    : g_form == Form::kDelete ? kAccountDelete
                    : g_form == Form::kStation ? kStationName
                                              : kName;
  Text(T(title), g_menu.Get(), {kMenuLeft + 12, kMenuTop, kHelpRight, kMenuTop + 36}, kRed);
  if (g_form == Form::kChange || g_form == Form::kDelete)
    Text(Widen(g_account.account.name), g_menu.Get(), {600, kMenuTop, kHelpRight, kMenuTop + 36},
         kInk, DWRITE_TEXT_ALIGNMENT_TRAILING);
  const std::vector<Field> fields = FormFields();
  const bool typing = !g_account_job && !g_account_sure;
  for (int i = 0; i < int(fields.size()); ++i) {
    const D2D1_RECT_F r = FieldRect(i);
    const bool now = i == g_form_step;
    // A new account's new password is its only one.
    const Str label = g_form == Form::kCreate && fields[size_t(i)] == Field::kNew
                          ? kFieldPassword
                          : FieldText(fields[size_t(i)], false);
    if (!NameForm())
      Text(T(label), g_menu_small.Get(), {kMenuLeft + 12, r.top, r.left - 10, r.bottom},
           i <= g_form_step ? kInk : kGrey);
    g_render->FillRectangle(r, Brush(kWhite, now ? 0.95f : i < g_form_step ? 0.75f : 0.35f));
    if (now) g_render->FillRectangle({r.left, r.bottom - 3, r.right, r.bottom}, Brush(kRed));
    std::wstring text = Widen(g_form_text[i]);
    if (!NameField(fields[size_t(i)]) && !(g_form_show && now)) text.assign(text.size(), L'•');
    // A text longer than its field: the part with the cursor.
    const float room = r.right - r.left - 30;
    size_t cursor = now ? Widen(g_form_text[i].substr(0, FormCursor())).size() : 0;
    while (cursor > 0 && TextWidth(text.substr(0, cursor), g_name.Get()) > room) {
      text.erase(0, 1);
      --cursor;
    }
    Text(text, g_name.Get(), {r.left + 12, r.top, r.right, r.bottom}, kInk);
    if (now && typing && std::fmod(g_time, 1.0) < 0.6) {
      const float x = r.left + 12 + TextWidth(text.substr(0, cursor), g_name.Get());
      g_render->FillRectangle({x + 1, r.top + 6, x + 3, r.bottom - 7}, Brush(kRed));
    }
    if (fields[size_t(i)] == Field::kName && g_account_free) {  // nobody's: a tick
      const D2D1_ELLIPSE dot = {{r.right + 20, (r.top + r.bottom) / 2}, 9, 9};
      g_render->FillEllipse(dot, Brush(kGreen));
      g_render->DrawLine({dot.point.x - 4.5f, dot.point.y}, {dot.point.x - 1, dot.point.y + 4},
                         Brush(kWhite), 2);
      g_render->DrawLine({dot.point.x - 1, dot.point.y + 4}, {dot.point.x + 5, dot.point.y - 4},
                         Brush(kWhite), 2);
    }
  }
  if (!typing) return;
  const auto keys = ScreenKeys();
  const ScreenKey* selected = g_account_none ? nullptr : &ScreenKeyNow(keys);
  for (const auto& row : keys) {
    for (const ScreenKey& key : row) {
      const bool lit = &key == selected;
      const D2D1_RECT_F& r = key.rect;
      FillSlanted(r.left, r.top, r.right - 8, r.bottom, 8,
                  lit ? Brush(kRed) : Brush(kWhite, key.kind == ScreenKey::kChar ? 0.75f : 0.95f));
      if (key.kind == ScreenKey::kSpace) {  // its sign on the phones' keyboards, no word
        const float x = (r.left + r.right) / 2, y = (r.top + r.bottom) / 2;
        const D2D1_COLOR_F ink = lit ? kWhite : kInk;
        g_render->DrawLine({x - 22, y + 5}, {x + 22, y + 5}, Brush(ink), 2.5f);
        g_render->DrawLine({x - 22, y - 2}, {x - 22, y + 6}, Brush(ink), 2.5f);
        g_render->DrawLine({x + 22, y - 2}, {x + 22, y + 6}, Brush(ink), 2.5f);
        continue;
      }
      const KeySet next = NextKeySet();
      const std::wstring text =
          key.kind == ScreenKey::kChar    ? std::wstring(1, key.c)
          : key.kind == ScreenKey::kErase ? T(kKeyErase)
          : key.kind == ScreenKey::kShow  ? T(g_form_show ? kKeyHide : kKeyShow)
          : key.kind == ScreenKey::kOk    ? L"OK"
          : next == KeySet::kCapital       ? L"ABC"
          : next == KeySet::kSigns         ? L"#+="
                                           : L"abc";
      Text(text, key.kind == ScreenKey::kChar ? g_name.Get() : g_menu_small.Get(), r,
           lit ? kWhite : key.kind == ScreenKey::kOk ? kRed : kInk, DWRITE_TEXT_ALIGNMENT_CENTER);
    }
  }
}

void DrawAccountPage() {
  if (g_form != Form::kNone) {
    DrawForm();
    return;
  }
  const std::vector<AccountRow> rows = AccountRows();
  for (int i = 0; i < int(rows.size()); ++i) {
    const D2D1_RECT_F r = AccountRowRect(i);
    const bool selected = !g_account_none && i == g_account_row;
    if (selected) {
      FillSlanted(r.left - 14, r.top, r.right, r.bottom, 14, Brush(kRed));
      FillSlanted(r.right + 4, r.top, r.right + 14, r.bottom, 14, Brush(kDarkRed));
    }
    Text(T(AccountRowText(rows[size_t(i)], false)), g_menu.Get(),
         {r.left + 12, r.top, r.right, r.bottom}, selected ? kWhite : kInk);
  }
  DrawAccountCard({kPanel.left, kPanel.top, kPanel.right, kPanel.top + kAccountCard});
}

void DrawAccountFooter() {
  const std::vector<AccountRow> rows = AccountRows();
  const bool form = g_form != Form::kNone;
  std::wstring help;
  D2D1_COLOR_F ink = kInk;
  if (g_account_job) {
    help = T(kAccountWait);
  } else if (!g.message.empty()) {
    help = g.message;
    ink = kRed;
  } else if (g_account_sure) {
    help = T(kAccountDeleteAsk);
    ink = kRed;
  } else if (form) {
    help = T(FieldText(FieldNow(), true));
  } else if (!g_account_note.empty()) {
    help = g_account_note;
    ink = kGreen;
  } else if (!g_account_none) {
    help = T(AccountRowText(rows[size_t(std::clamp(g_account_row, 0, int(rows.size()) - 1))], true));
  } else {
    help = T(kAccountHelp);
  }
  DrawHelp(help, ink);
  struct Hint {
    const wchar_t* letter;
    D2D1_COLOR_F color;
    Str label;
  };
  std::vector<Hint> hints;
  const D2D1_COLOR_F blue = D2D1::ColorF(0.10f, 0.40f, 0.85f);
  if (g_account_job) {
    if (!AccountUnsafe()) hints.push_back({L"B", kRed, kCancel});
  } else if (g_account_sure) {
    hints = {{L"A", kGreen, kSelect}, {L"B", kRed, kCancel}};
  } else {
    // As the menu's: words alone (the mouse or the keyboard last), only what can be clicked.
    if (g_pad_hints && !g_account_none) hints.push_back({L"A", kGreen, kSelect});
    if (g_pad_hints && form) hints.push_back({L"X", blue, kKeyErase});
    if (g_pad_hints && form && !NameField(FieldNow()))
      hints.push_back({L"Y", kYellow, g_form_show ? kKeyHide : kKeyShow});
    hints.push_back({L"B", kRed, kReturn});
  }
  float x = kHelpRight;
  for (int i = int(hints.size()) - 1; i >= 0; --i) {
    const float width = HintWidth(T(hints[size_t(i)].label));
    x -= width;
    DrawButtonHint(x, g_hints_y, hints[size_t(i)].letter, hints[size_t(i)].color,
                   T(hints[size_t(i)].label));
    g_hint_hits.push_back({HintRect(x, g_hints_y, width), hints[size_t(i)].letter[0]});
    x -= HintGap();
  }
}

void Draw() {
  g_render->SetTransform(D2D1::Matrix3x2F::Identity());
  g_hint_hits.clear();  // local change (10/12/2026): the footers' hints, drawn again
  DrawBackdrop();
  DrawHeader();
  if (g_precompile || g_show_precompile) {  // local change (24/11/2026): the step alone
    DrawPrecompile();
    return;
  }
  if (UpdateBusy()) {  // local change (05/12/2026): the update's step alone
    DrawUpdate();
    return;
  }
  if (g_changelog && g_update_state == UpdateState::kAvailable) {  // local change (05/12/2026)
    DrawChangelog();
    return;
  }
  if (g_wheel_ask != WheelAsk::kNone) {  // local change (30/12/2026)
    DrawWheelAsk();
    return;
  }
  if (g_keys_page) {  // local change (10/12/2026)
    DrawKeys();
    DrawKeysFooter();
    return;
  }
  if (g_pc_test != PcTest::kNone) {  // local change (29/12/2026)
    if (g_pc_test == PcTest::kRunning) DrawPcTestBar(); else DrawPcTestResult();
    return;
  }
  if (g_options_page) {  // local change (28/12/2026)
    DrawOptions();
    DrawOptionsFooter();
    return;
  }
  if (RadiosShown()) {  // local change (28/12/2026)
    DrawRadios();
    DrawRadiosFooter();
    return;
  }
  if (PageShown()) {  // local change (27/12/2026)
    DrawAccountPage();
    DrawAccountFooter();
    return;
  }
  DrawMenu();
  DrawPanel();
  DrawFooter();
}

// --render <file.png>: the launcher drawn into an image at 2x (at a screen's own size with
// --screen_test), for checking its look.
bool RenderToPng(const fs::path& file) {
  ComPtr<IWICImagingFactory> wic;
  if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                              IID_PPV_ARGS(&wic)))) {
    return false;
  }
  FitLayout();
  // Local change (27/12/2026): with --screen_test, at the size that screen has it.
  float dpi = 192;
  if (g_screen_test_dpi > 0) {
    g_screen_dpi = g_screen_test_dpi;
    dpi = FittedDpi(g_screen_test);
  }
  const UINT width = UINT(kWidth * dpi / 96), height = UINT(g_height * dpi / 96);
  ComPtr<IWICBitmap> bitmap;
  wic->CreateBitmap(width, height, GUID_WICPixelFormat32bppPBGRA, WICBitmapCacheOnLoad, &bitmap);
  ComPtr<ID2D1RenderTarget> target;
  g_d2d->CreateWicBitmapRenderTarget(
      bitmap.Get(),
      D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT,
                                   D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,
                                                     D2D1_ALPHA_MODE_PREMULTIPLIED),
                                   dpi, dpi),
      &target);
  target->CreateSolidColorBrush(kInk, &g_brush);
  const D2D1_GRADIENT_STOP stops[] = {{0, {0.97f, 0.97f, 0.97f, 1}},
                                      {0.6f, {0.90f, 0.90f, 0.91f, 1}},
                                      {1, {0.80f, 0.80f, 0.82f, 1}}};
  ComPtr<ID2D1GradientStopCollection> collection;
  target->CreateGradientStopCollection(stops, 3, &collection);
  target->CreateLinearGradientBrush(
      D2D1::LinearGradientBrushProperties(D2D1::Point2F(0, 0), D2D1::Point2F(0, kHeight)),
      collection.Get(), &g_backdrop);
  g_render = target.Get();
  target->BeginDraw();
  Draw();
  target->EndDraw();
  g_render = nullptr;
  ComPtr<IWICStream> stream;
  wic->CreateStream(&stream);
  if (FAILED(stream->InitializeFromFilename(file.c_str(), GENERIC_WRITE))) return false;
  ComPtr<IWICBitmapEncoder> encoder;
  wic->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder);
  encoder->Initialize(stream.Get(), WICBitmapEncoderNoCache);
  ComPtr<IWICBitmapFrameEncode> frame;
  encoder->CreateNewFrame(&frame, nullptr);
  frame->Initialize(nullptr);
  frame->SetSize(width, height);
  WICPixelFormatGUID format = GUID_WICPixelFormat32bppPBGRA;
  frame->SetPixelFormat(&format);
  frame->WriteSource(bitmap.Get(), nullptr);
  frame->Commit();
  encoder->Commit();
  return true;
}

void Render(HWND hwnd) {
  CreateTarget(hwnd);
  g_render = g_target.Get();
  g_render->BeginDraw();
  Draw();
  if (g_render->EndDraw() == D2DERR_RECREATE_TARGET) {
    g_target.Reset();
    g_brush.Reset();
    g_backdrop.Reset();
  }
}

// ---------------------------------------------------------------------------------------------
// Input.

D2D1_POINT_2F ToDips(LPARAM lparam) {
  return {GET_X_LPARAM(lparam) * 96.0f / g_dpi, GET_Y_LPARAM(lparam) * 96.0f / g_dpi};
}

bool Inside(D2D1_RECT_F r, D2D1_POINT_2F p) {
  return p.x >= r.left && p.x < r.right && p.y >= r.top && p.y < r.bottom;
}

int RowAt(D2D1_POINT_2F p) {
  for (int i = 0; i < int(g_rows.size()); ++i) {
    D2D1_RECT_F r = RowRect(i);
    r.left -= 14;
    if (Inside(r, p)) return i;
  }
  return -1;
}

// The item under the mouse (a button's name: its first key).
bool KeyItemAt(D2D1_POINT_2F p, int& row, int& col) {
  for (int r = 0; r <= kKeyRows; ++r) {
    for (int c = 0; c < 4; ++c) {
      if (r > 0 && KeyButtonOf(r, c) < 0) continue;
      D2D1_RECT_F rect = KeyItemRect(r, c);
      if (r > 0 && (c & 1) == 0) rect.left -= kKeysName;
      if (Inside(rect, p)) {
        row = r;
        col = c;
        return true;
      }
    }
  }
  return false;
}

// Local change (28/12/2026): the OPTIONS page's row under the mouse, -1 for none; hovered, clicked.
int OptionAt(D2D1_POINT_2F p) {
  for (int i = 0; i < kOptionCount; ++i) {
    D2D1_RECT_F r = OptionRect(i);
    r.left -= 14;
    if (Inside(r, p)) return i;
  }
  return -1;
}
void OptionHover(D2D1_POINT_2F p) {
  const int i = OptionAt(p);
  if (i >= 0 && (g_option_none || i != g_option)) {
    g.message.clear();
    g_option = i;
  }
  g_option_none = i < 0;
}
void OptionClick(D2D1_POINT_2F p) {
  OptionHover(p);
  if (g_option_none) return;
  // As the KEYBOARD page's choice: the value left of its middle back, right of it or the name on.
  const float left = LookOf(g_option).arrow, right = OptionRect(g_option).right - 16;
  OptionStep(p.x >= left - 8 && p.x < (left + right) / 2 ? -1 : 1);
}

// Local change (27/12/2026): what is under the mouse on the ONLINE ACCOUNT page, selected (`select`) or
// only looked for: a row, or a key of the on-screen keyboard.
bool AccountItemAt(D2D1_POINT_2F p, bool select) {
  if (g_form == Form::kNone) {
    for (int i = 0; i < int(AccountRows().size()); ++i) {
      D2D1_RECT_F r = AccountRowRect(i);
      r.left -= 14;
      if (!Inside(r, p)) continue;
      if (select && (g_account_none || i != g_account_row)) {
        g.message.clear();
        g_account_note.clear();
        g_account_row = i;
      }
      return true;
    }
    return false;
  }
  if (g_account_job || g_account_sure) return false;
  const auto keys = ScreenKeys();
  for (int i = 0; i < int(keys.size()); ++i) {
    for (int k = 0; k < int(keys[size_t(i)].size()); ++k) {
      if (!Inside(keys[size_t(i)][size_t(k)].rect, p)) continue;
      if (select) {
        g_screen_row = i;
        g_screen_col = k;
      }
      return true;
    }
  }
  return false;
}

void RadiosHover(D2D1_POINT_2F p);
// After a click, another set of rows or keys, or the menu again: selected only what is under the mouse.
void SelectUnderMouse(D2D1_POINT_2F p) {
  if (RadiosShown()) {  // local change (28/12/2026)
    RadiosHover(p);
    return;
  }
  if (PageShown()) {
    const std::wstring said = g.message, note = g_account_note;  // the click's own: kept
    g_account_none = !AccountItemAt(p, true);
    g.message = said;
    g_account_note = note;
    return;
  }
  const int row = RowAt(p);
  g_menu_none = row < 0;
  if (row >= 0) g_selected = row;
}

// Local change (28/12/2026): the MY RADIOS page under the mouse. A line under it is red; a click chooses it: a
// station (its songs shown), a song (what REMOVE takes away), the line that adds.
int g_radio_drag = -1;     // the column whose scroll bar is dragged
float g_radio_grip = 0;    // where its thumb was taken, from its top
int g_radio_wheel = 0;     // a wheel's part of a notch

RadioSpot RadioAt(D2D1_POINT_2F p) {
  if (g_radio_adding || g_radio_sure) return {};
  for (int column : {0, 1}) {
    if (p.x < kRadioLeft[column] || p.x >= kRadioRight[column] - (RadioScrolls(column) ? 16 : 0)) continue;
    if (column == 1 && !StationNow()) return {};
    if (RadioHasBottom(column) && Inside(RadioLineRect(column, kRadioBottom), p)) return {column, kRadioBottom};
    const int end = std::min(RadioCount(column), g_radio_tops[column] + kRadioLines);
    for (int i = g_radio_tops[column]; i < end; ++i)
      if (Inside(RadioLineRect(column, i), p)) return {column, i};
  }
  return {};
}
void RadiosHover(D2D1_POINT_2F p) {
  g_radio_mouse = true;
  g_radio_hover = RadioAt(p);
}

// The column whose scroll bar is there, a little wider for the mouse; -1 for none.
int RadioBarAt(D2D1_POINT_2F p) {
  for (int column : {0, 1}) {
    if (!RadioScrolls(column)) continue;
    D2D1_RECT_F r = RadioBar(column);
    r.left -= 6;
    r.right += 5;
    if (Inside(r, p)) return column;
  }
  return -1;
}
void RadioDragTo(float y) {
  const D2D1_RECT_F bar = RadioBar(g_radio_drag), thumb = RadioThumb(g_radio_drag);
  const float room = (bar.bottom - bar.top) - (thumb.bottom - thumb.top);
  if (room <= 0) return;
  const float part = std::clamp((y - g_radio_grip - bar.top) / room, 0.0f, 1.0f);
  g_radio_tops[g_radio_drag] = int(std::lround(part * float(RadioTopMost(g_radio_drag))));
}
bool RadioBarPressed(D2D1_POINT_2F p) {
  if (g_precompile || UpdateBusy() || ChangelogShown() || !RadiosShown()) return false;
  g_radio_drag = RadioBarAt(p);
  if (g_radio_drag < 0) return false;
  const D2D1_RECT_F thumb = RadioThumb(g_radio_drag);
  const bool on = p.y >= thumb.top && p.y < thumb.bottom;
  g_radio_grip = on ? p.y - thumb.top : (thumb.bottom - thumb.top) / 2;
  if (!on) RadioDragTo(p.y);
  return true;
}

// Three lines a notch, in the column under the mouse: where the message says, its cursor maybe hidden.
void RadiosWheel(int delta, D2D1_POINT_2F p) {
  g_radio_wheel += delta;
  const int lines = g_radio_wheel * 3 / WHEEL_DELTA;
  g_radio_wheel -= lines * WHEEL_DELTA / 3;
  const int column = p.x >= kRadioLeft[1] ? 1 : 0;
  g_radio_tops[column] = std::clamp(g_radio_tops[column] - lines, 0, RadioTopMost(column));
  if (g_mouse.x >= 0) RadiosHover(g_mouse);
}

void RadiosClick(HWND hwnd, D2D1_POINT_2F p) {
  if (g_radio_sure) {  // a click elsewhere than on the hints: given up
    g_radio_sure = false;
    RadiosHover(p);
    return;
  }
  RadiosHover(p);
  const RadioSpot at = g_radio_hover;
  if (at.column < 0) return;
  g_radio_note.clear();
  if (at.line == kRadioBottom) {
    if (at.column == 0) {
      NewStation();
      SelectUnderMouse(p);
    } else {
      PickSongs(hwnd);
    }
    return;
  }
  if (at.column == 0) ChooseStation(at.line);
  g_radio_focus = at;
  FixRadios();
}

void Move(int delta) {
  g.message.clear();
  g_selected = (g_selected + delta + int(g_rows.size())) % int(g_rows.size());
}

// The controller, polled each frame: the first one connected, with key repeat on the d-pad and
// the left stick.
struct Pad {
  WORD buttons = 0;
  ULONGLONG repeat_at = 0;
  bool xinput = false;  // local change (27/12/2026): read by XInput, SDL has none
  uint64_t held = 0;    // local change (27/12/2026): all that is held (SdlPadHeld, XInputPadHeld)
  bool used = false;    // ...something more of it this time, or a direction that repeats
} g_pad;

// SDL's gamepads (local change): PlayStation controllers too, which XInput does not see, and
// their family for the button hints (g_playstation). XInput if SDL does not start.
bool g_sdl = false;
SDL_Gamepad* g_gamepad = nullptr;

// Local change (08/12/2026, Tazz: « Relâcher les gâchettes dès que le jeu détecte la DualSense »,
// « Oui, vas-y »): a DualSense keeps the last adaptive-trigger effect it was sent while it stays on.
// The game frees its triggers only when its window closes (SDLInputDriver::OnClosing, the SDK's
// sdl_input_driver.cpp); a game stopped otherwise (Stop-Process -Force, a crash, the task manager)
// leaves them hard, up to the next race. Every DualSense the launcher sees (at its start, and each
// one connected while it is open) is sent once the same free report as the game's: enable bits
// 0x0c (both triggers), each trigger's mode 0x05 (pgr4_haptics.cpp Release(); SDL's
// DS5EffectsState_t: the right trigger's effect at 10, the left's at 21; 47 bytes). Kept open while
// the launcher runs (SDL sends the report from its rumble thread). Not while pgr4.exe runs (the
// game's own effect, sent again only when it changes, or the shaders' precompile): looked at again
// once a second, the pad freed once it has stopped. Off: pgr4_launcher_free_triggers = false in
// pgr4.toml (read at the launcher's start, once its folder and log are known).
bool g_free_triggers = false;
std::vector<std::pair<SDL_JoystickID, SDL_Gamepad*>> g_freed;

void FreeDualSenseTriggers() {
  if (!g_free_triggers) return;
  int count = 0;
  SDL_JoystickID* ids = SDL_GetGamepads(&count);
  // Those gone: closed, so one connected again is freed again.
  for (size_t i = 0; i < g_freed.size();) {
    bool here = false;
    for (int k = 0; ids && k < count; ++k) here = here || ids[k] == g_freed[i].first;
    if (!here) {
      if (g_freed[i].second) SDL_CloseGamepad(g_freed[i].second);
      g_freed.erase(g_freed.begin() + i);
    } else {
      ++i;
    }
  }
  for (int i = 0; ids && i < count; ++i) {
    const SDL_JoystickID id = ids[i];
    if (SDL_GetGamepadTypeForID(id) != SDL_GAMEPAD_TYPE_PS5) continue;
    bool done = false;
    for (const auto& f : g_freed) done = done || f.first == id;
    if (done) continue;
    // The game running: not now (a process list once a second at most).
    static ULONGLONG game_checked = 0;
    static bool game_running = false, game_logged = false;
    const ULONGLONG now = GetTickCount64();
    if (game_checked == 0 || now - game_checked >= 1000) {
      game_checked = now;
      game_running = GameRunning();
    }
    if (game_running) {
      if (!game_logged) Log(Fmt("DualSense %u: pgr4.exe runs, its triggers left to it for now", unsigned(id)));
      game_logged = true;
      continue;
    }
    game_logged = false;
    SDL_Gamepad* pad = SDL_OpenGamepad(id);
    if (!pad) {
      Log(Fmt("DualSense %u: not opened to free its triggers: %s", unsigned(id), SDL_GetError()), true);
      g_freed.emplace_back(id, nullptr);
      continue;
    }
    uint8_t report[47] = {};
    report[0] = 0x0c;   // both triggers' effects
    report[10] = 0x05;  // the right trigger: free
    report[21] = 0x05;  // the left trigger: free
    const bool ok = SDL_SendGamepadEffect(pad, report, int(sizeof(report)));
    const SDL_JoystickConnectionState link = SDL_GetGamepadConnectionState(pad);
    const char* name = SDL_GetGamepadName(pad);
    Log(Fmt("DualSense %u (%s, %s): triggers freed (0x0c, R2 0x05, L2 0x05): %s%s", unsigned(id),
            name ? name : "?",
            link == SDL_JOYSTICK_CONNECTION_WIRED      ? "USB"
            : link == SDL_JOYSTICK_CONNECTION_WIRELESS ? "Bluetooth"
                                                       : "connection unknown",
            ok ? "sent" : "refused: ", ok ? "" : SDL_GetError()), !ok);
    g_freed.emplace_back(id, pad);
  }
  SDL_free(ids);
}

void InitPads() {
  SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
  g_sdl = SDL_Init(SDL_INIT_GAMEPAD);
}

// After pgr4.toml and the log (g_dir): the switch, then the DualSenses already connected.
void InitFreeTriggers() {
  g_free_triggers = g_sdl && ReadSetting("pgr4_launcher_free_triggers") != "false";
  Log(g_free_triggers ? "DualSense triggers freed when seen (pgr4_launcher_free_triggers)"
                      : g_sdl ? "DualSense triggers not freed (pgr4_launcher_free_triggers = false)"
                              : "DualSense triggers not freed (SDL not started)");
  FreeDualSenseTriggers();
}

// The first gamepad's buttons, as XInput's; false without one.
bool ReadSdlPad(WORD& buttons, SHORT& lx, SHORT& ly) {
  SDL_UpdateGamepads();
  FreeDualSenseTriggers();  // each DualSense connected since
  if (g_gamepad && !SDL_GamepadConnected(g_gamepad)) {
    SDL_CloseGamepad(g_gamepad);
    g_gamepad = nullptr;
  }
  if (!g_gamepad) {
    int count = 0;
    SDL_JoystickID* ids = SDL_GetGamepads(&count);
    if (ids && count > 0) g_gamepad = SDL_OpenGamepad(ids[0]);
    SDL_free(ids);
    if (!g_gamepad) return false;
  }
  const SDL_GamepadType type = SDL_GetGamepadType(g_gamepad);
  g_playstation = g_force_playstation || type == SDL_GAMEPAD_TYPE_PS3 ||
                  type == SDL_GAMEPAD_TYPE_PS4 || type == SDL_GAMEPAD_TYPE_PS5;
  struct Map {
    SDL_GamepadButton sdl;
    WORD xinput;
  };
  static constexpr Map kMap[] = {
      {SDL_GAMEPAD_BUTTON_SOUTH, XINPUT_GAMEPAD_A},       {SDL_GAMEPAD_BUTTON_EAST, XINPUT_GAMEPAD_B},
      {SDL_GAMEPAD_BUTTON_WEST, XINPUT_GAMEPAD_X},        {SDL_GAMEPAD_BUTTON_NORTH, XINPUT_GAMEPAD_Y},
      {SDL_GAMEPAD_BUTTON_DPAD_UP, XINPUT_GAMEPAD_DPAD_UP},
      {SDL_GAMEPAD_BUTTON_DPAD_DOWN, XINPUT_GAMEPAD_DPAD_DOWN},
      {SDL_GAMEPAD_BUTTON_DPAD_LEFT, XINPUT_GAMEPAD_DPAD_LEFT},
      {SDL_GAMEPAD_BUTTON_DPAD_RIGHT, XINPUT_GAMEPAD_DPAD_RIGHT},
  };
  buttons = 0;
  for (const Map& m : kMap)
    if (SDL_GetGamepadButton(g_gamepad, m.sdl)) buttons |= m.xinput;
  lx = SDL_GetGamepadAxis(g_gamepad, SDL_GAMEPAD_AXIS_LEFTX);
  // SDL's y grows downward, XInput's upward.
  ly = SHORT(std::clamp(-int(SDL_GetGamepadAxis(g_gamepad, SDL_GAMEPAD_AXIS_LEFTY)), -32768, 32767));
  return true;
}

// Local change (27/12/2026): all that is held on the controller, one bit each, whether the launcher has
// a use for it or not; the sticks (one bit a side) and the triggers from XInput's own dead zones.
uint64_t PadAxisHeld(int bit, int value, int dead) {
  return value > dead ? 1ull << bit : value < -dead ? 1ull << (bit + 1) : 0;
}

uint64_t SdlPadHeld() {
  static_assert(SDL_GAMEPAD_BUTTON_COUNT <= 32);
  uint64_t held = 0;
  for (int i = 0; i < SDL_GAMEPAD_BUTTON_COUNT; ++i)
    if (SDL_GetGamepadButton(g_gamepad, SDL_GamepadButton(i))) held |= 1ull << i;
  const auto axis = [](SDL_GamepadAxis one) { return int(SDL_GetGamepadAxis(g_gamepad, one)); };
  constexpr int kTrigger = XINPUT_GAMEPAD_TRIGGER_THRESHOLD * SDL_JOYSTICK_AXIS_MAX / 255;
  return held | PadAxisHeld(32, axis(SDL_GAMEPAD_AXIS_LEFTX), XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE) |
         PadAxisHeld(34, axis(SDL_GAMEPAD_AXIS_LEFTY), XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE) |
         PadAxisHeld(36, axis(SDL_GAMEPAD_AXIS_RIGHTX), XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE) |
         PadAxisHeld(38, axis(SDL_GAMEPAD_AXIS_RIGHTY), XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE) |
         PadAxisHeld(40, axis(SDL_GAMEPAD_AXIS_LEFT_TRIGGER), kTrigger) |
         PadAxisHeld(42, axis(SDL_GAMEPAD_AXIS_RIGHT_TRIGGER), kTrigger);
}

uint64_t XInputPadHeld(const XINPUT_GAMEPAD& pad) {
  return pad.wButtons | PadAxisHeld(32, pad.sThumbLX, XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE) |
         PadAxisHeld(34, pad.sThumbLY, XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE) |
         PadAxisHeld(36, pad.sThumbRX, XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE) |
         PadAxisHeld(38, pad.sThumbRY, XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE) |
         PadAxisHeld(40, pad.bLeftTrigger, XINPUT_GAMEPAD_TRIGGER_THRESHOLD) |
         PadAxisHeld(42, pad.bRightTrigger, XINPUT_GAMEPAD_TRIGGER_THRESHOLD);
}

// Local change (30/12/2026, Tazz: « j'ai pas le controle dans le launcher avec le volant »): the racing
// wheels too, which neither SDL's gamepads nor XInput have: read by the game's own code
// (src/wheel_input.h), so a wheel's buttons do here what they do in the game. Beside a controller, not
// instead of it. Its d-pad and buttons only: turned, or left turned by the player, it would step the
// row's setting. Off with the game's own switch: pgr4_wheel = false in pgr4.toml.
std::unique_ptr<pgr4::wheel::Wheels> g_wheels;
bool g_wheel_here = false;  // one plugged (CheckPad)
bool g_wheel_used = false;  // it, not a controller, was the last one pressed
WORD g_wheel_buttons = 0;   // held

void InitWheels() {
  if (ReadSetting("pgr4_wheel") == "false") {
    Log("wheels not read (pgr4_wheel = false)");
    return;
  }
  g_wheels = std::make_unique<pgr4::wheel::Wheels>([](bool warning, const std::string& line) {
    Log(warning ? "warning: " + line : line);
  });
  g_wheels->SettingsIn(g_dir / pgr4::wheel::kSettingsFile);  // the player's, as the game reads them
  g_wheels->SeeOthers();
  if (!g_wheels->Start(0)) g_wheels.reset();  // never waited for: the window comes first
}

// Whether a wheel's own buttons have the PlayStation's names (src/wheel_input.cpp, kNames): the hints' icons.
bool WheelIsPlayStation() { return pgr4::wheel::PlayStationKeys(g_wheels->Given()); }

// What is held on the wheels plugged.
WORD WheelButtons() {
  if (!g_wheel_here) return 0;
  g_wheels->Ask();
  uint32_t down = 0;
  for (const auto& w : g_wheels->Given()) down |= w->Read(true, false).buttons;  // the menus' keys
  return WORD(down & ~pgr4::wheel::kOurs);
}

// SDL's first gamepad kept open, each frame, for PollPad (XInput pads are read there). Local change
// (10/12/2026): no longer a check (Ready).
void CheckPad() {
  CheckWheel();  // local change (30/12/2026)
  g_wheel_here = g_wheels && !g_wheels->Given().empty();  // local change (30/12/2026)
  if (!g_sdl) return;
  SDL_UpdateGamepads();
  if (g_gamepad && !SDL_GamepadConnected(g_gamepad)) {
    SDL_CloseGamepad(g_gamepad);
    g_gamepad = nullptr;
  }
  if (!g_gamepad) {
    int count = 0;
    SDL_JoystickID* ids = SDL_GetGamepads(&count);
    if (ids && count > 0) g_gamepad = SDL_OpenGamepad(ids[0]);
    SDL_free(ids);
  }
  g_pad_here = g_gamepad || g_pad.xinput || g_wheel_here;  // local change (27/12/2026)
}

void PressHint(HWND hwnd, wchar_t letter);

void PollPad(HWND hwnd) {
  WORD buttons = 0;
  SHORT lx = 0, ly = 0;
  uint64_t held = 0;  // local change (27/12/2026)
  const WORD wheel = WheelButtons();  // local change (30/12/2026)
  if (g_sdl && ReadSdlPad(buttons, lx, ly)) {
    held = SdlPadHeld();
  } else {
    XINPUT_STATE state = {};
    DWORD i = 0;
    for (; i < XUSER_MAX_COUNT; ++i)
      if (XInputGetState(i, &state) == ERROR_SUCCESS) break;
    g_pad.xinput = i < XUSER_MAX_COUNT;  // local change (27/12/2026)
    if (i == XUSER_MAX_COUNT) state = {};
    if (i == XUSER_MAX_COUNT && !g_wheel_here) {
      g_pad.buttons = 0;
      g_pad.held = 0;
      g_playstation = g_force_playstation;  // no controller: Xbox icons
      return;
    }
    g_playstation = g_force_playstation;
    buttons = state.Gamepad.wButtons;
    lx = state.Gamepad.sThumbLX;
    ly = state.Gamepad.sThumbLY;
    held = XInputPadHeld(state.Gamepad);
  }
  // Local change (30/12/2026): the wheel beside it. The hints' icons are those of the last one pressed.
  if (held & ~g_pad.held) g_wheel_used = false;
  if (wheel & ~g_wheel_buttons) g_wheel_used = true;
  g_wheel_buttons = wheel;
  if (g_wheel_here && (g_wheel_used || !(g_gamepad || g_pad.xinput)))
    g_playstation = g_force_playstation || WheelIsPlayStation();
  buttons |= wheel;
  held |= uint64_t(wheel) << 44;  // after the controller's (SdlPadHeld, XInputPadHeld)
  constexpr SHORT kDead = 16000;
  if (ly > kDead) buttons |= XINPUT_GAMEPAD_DPAD_UP;
  if (ly < -kDead) buttons |= XINPUT_GAMEPAD_DPAD_DOWN;
  if (lx > kDead) buttons |= XINPUT_GAMEPAD_DPAD_RIGHT;
  if (lx < -kDead) buttons |= XINPUT_GAMEPAD_DPAD_LEFT;
  const WORD pressed = buttons & ~g_pad.buttons;
  constexpr WORD kDirections = XINPUT_GAMEPAD_DPAD_UP | XINPUT_GAMEPAD_DPAD_DOWN |
                               XINPUT_GAMEPAD_DPAD_LEFT | XINPUT_GAMEPAD_DPAD_RIGHT;
  WORD act = pressed;
  const ULONGLONG now = GetTickCount64();
  if (pressed & kDirections) {
    g_pad.repeat_at = now + 400;
  } else if ((buttons & kDirections) && now >= g_pad.repeat_at) {
    act |= buttons & kDirections;
    g_pad.repeat_at = now + 120;
  }
  g_pad.buttons = buttons;
  // Local change (27/12/2026): the controller used: the mouse hidden (HideStillMouse), the icons back in
  // the hints (10/12/2026).
  g_pad.used = act || (held & ~g_pad.held);
  g_pad.held = held;
  if (g_pad.used) g_pad_hints = true;
  // Local change (24/11/2026): nothing while the shaders are prepared (g_precompile), the game next.
  if (g_precompile) return;
  // Local change (05/12/2026): during the update only B, which cancels its download.
  if (UpdateBusy()) {
    if ((act & XINPUT_GAMEPAD_B) && g_update_state == UpdateState::kDownloading)
      g_update_cancel = true;
    return;
  }
  // Local change (05/12/2026, Tazz: « le scroll à la manette est pas fluide »): the changelog
  // scrolled smoothly while the stick or the d-pad is held, as fast as the stick is pushed
  // (ChangelogTick moves it by the time gone); left and right a page; A the update, B back.
  if (ChangelogShown()) {
    const D2D1_RECT_F box = ChangelogBox();
    const float page = box.bottom - box.top - 60;
    constexpr float kFastest = 1100;  // DIPs a second, stick all the way or d-pad
    constexpr SHORT kStickDead = 7000;
    if (ly > kStickDead || ly < -kStickDead) {
      const float push = (std::abs(float(ly)) - kStickDead) / (32767.0f - kStickDead);
      g_changelog_pad = (ly > 0 ? -1.0f : 1.0f) * kFastest * std::min(1.0f, push * push);
    } else if (buttons & XINPUT_GAMEPAD_DPAD_UP) {
      g_changelog_pad = -kFastest * 0.7f;
    } else if (buttons & XINPUT_GAMEPAD_DPAD_DOWN) {
      g_changelog_pad = kFastest * 0.7f;
    }
    if (act & XINPUT_GAMEPAD_DPAD_LEFT) ScrollChangelog(-page);
    if (act & XINPUT_GAMEPAD_DPAD_RIGHT) ScrollChangelog(page);
    if (act & XINPUT_GAMEPAD_A) {
      CloseChangelog(hwnd, true);
    } else if (act & XINPUT_GAMEPAD_B) {
      CloseChangelog(hwnd, false);
    }
    return;
  }
  if (g_wheel_ask != WheelAsk::kNone) {  // local change (30/12/2026)
    if (act & XINPUT_GAMEPAD_A) {
      WheelAnswer(hwnd, L'A');
    } else if (act & XINPUT_GAMEPAD_B) {
      WheelAnswer(hwnd, L'B');
    } else if (act & XINPUT_GAMEPAD_Y) {
      WheelAnswer(hwnd, L'Y');
    }
    return;
  }
  // Local change (10/12/2026, Tazz: « ce menu est clavier souris, pas manette »): the KEYBOARD
  // page takes the controller's B only, as RETOUR (or ANNULER): never stuck there.
  if (g_keys_page) {
    if (act & XINPUT_GAMEPAD_B) PressHint(hwnd, L'B');
    return;
  }
  if (g_pc_test != PcTest::kNone) {  // local change (29/12/2026)
    if (act & XINPUT_GAMEPAD_B) {
      PcTestBack();
    } else if ((act & XINPUT_GAMEPAD_A) && g_pc_test == PcTest::kResult) {
      PcTestApply();
    }
    return;
  }
  if (g_options_page) {  // local change (28/12/2026)
    if (act & XINPUT_GAMEPAD_Y) return PcTestStart();  // local change (29/12/2026)
    if (act & XINPUT_GAMEPAD_DPAD_UP) OptionsMove(-1);
    if (act & XINPUT_GAMEPAD_DPAD_DOWN) OptionsMove(1);
    if (act & XINPUT_GAMEPAD_DPAD_LEFT) OptionStep(-1);
    if (act & XINPUT_GAMEPAD_DPAD_RIGHT) OptionStep(1);
    if (act & XINPUT_GAMEPAD_B) CloseOptions();
    return;
  }
  if (RadiosShown()) {  // local change (28/12/2026)
    if (act & XINPUT_GAMEPAD_DPAD_UP) RadiosMove(0, -1);
    if (act & XINPUT_GAMEPAD_DPAD_DOWN) RadiosMove(0, 1);
    if (act & XINPUT_GAMEPAD_DPAD_LEFT) RadiosMove(-1, 0);
    if (act & XINPUT_GAMEPAD_DPAD_RIGHT) RadiosMove(1, 0);
    if (act & XINPUT_GAMEPAD_A) {
      RadiosPressA(hwnd);
    } else if (act & XINPUT_GAMEPAD_X) {
      RadiosPressX(hwnd);
    } else if (act & XINPUT_GAMEPAD_Y) {
      RadiosPressY();
    } else if (act & XINPUT_GAMEPAD_B) {
      RadiosBack(false);
    }
    return;
  }
  if (PageShown()) {  // local change (27/12/2026)
    if (act & XINPUT_GAMEPAD_DPAD_UP) AccountMove(0, -1);
    if (act & XINPUT_GAMEPAD_DPAD_DOWN) AccountMove(0, 1);
    if (act & XINPUT_GAMEPAD_DPAD_LEFT) AccountMove(-1, 0);
    if (act & XINPUT_GAMEPAD_DPAD_RIGHT) AccountMove(1, 0);
    if (act & XINPUT_GAMEPAD_A) {
      AccountPressA();
    } else if (act & XINPUT_GAMEPAD_X) {
      FormErase();
    } else if (act & XINPUT_GAMEPAD_Y) {
      if (g_form != Form::kNone) g_form_show = !g_form_show;
    } else if (act & XINPUT_GAMEPAD_B) {
      AccountBack();
    }
    return;
  }
  // Local change (10/12/2026): no row selected (the mouse off them): the arrows or A bring the
  // selection back, nothing else.
  constexpr WORD kMenuKeys = XINPUT_GAMEPAD_DPAD_UP | XINPUT_GAMEPAD_DPAD_DOWN |
                             XINPUT_GAMEPAD_DPAD_LEFT | XINPUT_GAMEPAD_DPAD_RIGHT | XINPUT_GAMEPAD_A;
  if (g_menu_none && (act & kMenuKeys)) {
    g_menu_none = false;
    act &= WORD(~kMenuKeys);
  }
  if (act & XINPUT_GAMEPAD_DPAD_UP) Move(-1);
  if (act & XINPUT_GAMEPAD_DPAD_DOWN) Move(1);
  if (act & XINPUT_GAMEPAD_DPAD_LEFT) Step(g_rows[g_selected], -1);
  if (act & XINPUT_GAMEPAD_DPAD_RIGHT) Step(g_rows[g_selected], 1);
  if ((act & XINPUT_GAMEPAD_X) && g_account_offered) {  // local change (27/12/2026)
    OpenAccountPage();
    return;
  }
  if (act & XINPUT_GAMEPAD_A) Activate(hwnd, g_rows[g_selected]);
  if (act & XINPUT_GAMEPAD_Y) PlayNow(hwnd);
  if (act & XINPUT_GAMEPAD_B) DestroyWindow(hwnd);
}

// Local change (10/12/2026): a button hint clicked: what its button does there (PollPad's).
void PressHint(HWND hwnd, wchar_t letter) {
  if (g_wheel_ask != WheelAsk::kNone) {  // local change (30/12/2026)
    WheelAnswer(hwnd, letter);
    g_menu_none = true;  // the mouse on the hints, off the rows
    return;
  }
  if (g_keys_page) {
    // Local change (10/12/2026): VALIDER / ANNULER of the default keys, ANNULER of a key awaited,
    // RETOUR.
    if (g_defaults_confirm) {
      if (letter == L'A') KeysResetDefaults();
      if (letter == L'B') g_defaults_confirm = false;
      return;
    }
    if (g_key_capture) {
      if (letter == L'B') g_key_capture = false;
      return;
    }
    if (letter == L'B') {
      CloseKeys();
      g_menu_none = true;  // the mouse on the hints, off the rows
    }
    return;
  }
  if (g_pc_test != PcTest::kNone) {  // local change (29/12/2026)
    if (letter == L'A' && g_pc_test == PcTest::kResult) PcTestApply();
    if (letter == L'B') PcTestBack();
    if (g_pc_test == PcTest::kNone) g_option_none = true;  // the mouse on the hints, off the rows
    return;
  }
  if (g_options_page) {  // local change (28/12/2026)
    if (letter == L'Y') PcTestStart();  // local change (29/12/2026)
    if (letter == L'B') {
      CloseOptions();
      g_menu_none = true;  // as the KEYBOARD page's
    }
    return;
  }
  if (RadiosShown()) {  // local change (28/12/2026)
    if (letter == L'A') {
      if (g_radio_sure || !g_radio_mouse) RadiosPressA(hwnd);
    } else if (letter == L'X') {
      RadiosPressX(hwnd);
    } else if (letter == L'Y') {
      RadiosPressY();
    } else if (letter == L'B') {
      RadiosBack(true);
      if (!g_radios_page) g_menu_none = true;  // as the KEYBOARD page's
    }
    return;
  }
  if (PageShown()) {  // local change (27/12/2026)
    if (letter == L'A') {
      if (g_account_sure) FormSubmit(); else AccountPressA();
    } else if (letter == L'X') {
      FormErase();
    } else if (letter == L'Y') {
      g_form_show = !g_form_show;
    } else if (letter == L'B') {
      AccountBack();
      if (!PageShown()) g_menu_none = true;  // as the KEYBOARD page's
      if (RadiosShown()) RadiosHover(g_mouse);
    }
    return;
  }
  if (letter == L'X') {  // local change (27/12/2026)
    OpenAccountPage();
    g_account_none = true;  // the mouse on the hints, off its rows
    return;
  }
  if (letter == L'A' && !g_menu_none) Activate(hwnd, g_rows[g_selected]);
  if (letter == L'Y') PlayNow(hwnd);
  if (letter == L'B') DestroyWindow(hwnd);
}

// Tests: the MY RADIOS page, as TraceMenu.
std::string TraceRadios() {
  if (!g_radios_offered) return {};
  std::string text = Fmt(" radios %d %d away %d", int(g_radios.stations.size()), int(g_radios.Tracks()),
                         int(g_radio_away.size()));
  if (!g_radios_page) return text;
  text += Fmt(" page: station %d focus %d %d mouse %d hover %d %d tops %d %d songs %d room %d sure %d adding %d form %d",
              g_radio_station, g_radio_focus.column, g_radio_focus.line, g_radio_mouse, g_radio_hover.column,
              g_radio_hover.line, g_radio_tops[0], g_radio_tops[1], RadioCount(1), RoomInStation(), g_radio_sure,
              g_radio_adding != nullptr, int(g_form));
  for (const HintHit& hit : g_hint_hits)
    text += Fmt(" %c@%d,%d", char(hit.letter), int(hit.rect.left + hit.rect.right) / 2,
                int(hit.rect.top + hit.rect.bottom) / 2);
  return text + " note " + Narrow(g_radio_note);
}

void TraceMenu() {
  static std::string last;
  std::string hint;
  for (const HintHit& hit : g_hint_hits)
    if (hit.letter == L'X')
      hint = Fmt(" X at %d %d", int(hit.rect.left + hit.rect.right) / 2,
                 int(hit.rect.top + hit.rect.bottom) / 2);
  if (g_options_page)  // local change (28/12/2026)
    hint += Fmt(" option %d %d/%d none %d%s", g_option, OptionNow(Option(g_option)) + 1,
                OptionChoices(Option(g_option)), g_option_none, g.message.empty() ? "" : " refused");
  if (PcTestShown()) {  // local change (29/12/2026)
    const PcTestRun& r = g_pc_run;
    hint += Fmt(" pctest %d choosing %d msaa %d hd %d setting %d value %d bar %d changes %d fps %d %d", int(g_pc_test),
                r.choosing, r.msaa, r.hd, r.setting, r.value, int(r.bar * 100), PcTestChangesAny(), int(r.fps_now),
                int(r.fps_new));
  }
  if (PcTestShown() || g_options_page)
    for (const HintHit& hit : g_hint_hits)
      hint += Fmt(" %c@%d,%d", char(hit.letter), int(hit.rect.left + hit.rect.right) / 2,
                  int(hit.rect.top + hit.rect.bottom) / 2);
  if (g_wheel_ask != WheelAsk::kNone) {  // local change (30/12/2026)
    hint += Fmt(" wheel asks %d", int(g_wheel_ask));
    for (const HintHit& hit : g_hint_hits)
      hint += Fmt(" %c@%d,%d", char(hit.letter), int(hit.rect.left + hit.rect.right) / 2,
                  int(hit.rect.top + hit.rect.bottom) / 2);
  }
  // Local change (28/12/2026): where the game stands, and what the last press said.
  hint += Fmt(" game %d%d wrong %d update %d rows %d", g.game_found, g.game_ok,
              g.game_fault != kStrCount, g.update_ok, int(g_rows.size()));
  hint += TraceRadios();
  if (!g.message.empty()) hint += " said " + Narrow(g.message);
  const std::string now = Fmt("menu: row %d none %d key none %d page none %d mouse hidden %d", g_selected,
                              g_menu_none, g_key_none, g_account_none, g_mouse_hidden) + hint;
  if (now == last) return;
  last = now;
  Log(now);
}

// Local change (27/12/2026): the mouse moved or clicked: shown again, its 3 s from now.
void MouseUsed(HWND hwnd, int part) {
  g_mouse_moved = GetTickCount64();
  if (!g_mouse_hidden) return;
  g_mouse_hidden = false;
  SendMessageW(hwnd, WM_SETCURSOR, WPARAM(hwnd), MAKELPARAM(part, WM_MOUSEMOVE));
}

// A message of the mouse at a place of the screen: whether it moved. The first one is Windows' for the
// window opened under it.
bool MouseMoved(HWND hwnd, POINT at, int part) {
  const bool first = g_mouse_last.x == LONG_MIN;
  const bool same = at.x == g_mouse_last.x && at.y == g_mouse_last.y;
  g_mouse_last = at;
  if (first) g_mouse_moved = GetTickCount64();
  if (first || same) return false;
  MouseUsed(hwnd, part);
  return true;
}

// Each timer tick, after PollPad: a press that only brings the selection back has done so.
void HideStillMouse(HWND hwnd) {
  const bool pad = std::exchange(g_pad.used, false);
  if (g_mouse_hidden && !g_pad_here) MouseUsed(hwnd, HTCLIENT);  // the controller gone
  if (g_mouse_hidden || !g_hide_mouse || !g_pad_here || !(g_mouse_inside || g_mouse_title) ||
      g_changelog_drag || g_radio_drag >= 0 || (!pad && GetTickCount64() - g_mouse_moved < kMouseHides))
    return;
  g_mouse_hidden = true;
  SetCursor(nullptr);
  // As if it had left, but for the selection.
  g_mouse = {-1, -1};
  g_hover_button = -1;
  g_menu_none = g_key_none = g_account_none = g_option_none = g_radio_mouse = false;
}

static int g_autostart_ticks = 0;  // --autostart (wWinMain)

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
  switch (msg) {
    case WM_TIMER:
      g_time += 0.016;
      PollPrecompile(hwnd);
      if (!IsWindow(hwnd)) return 0;
      PollWheelTrack(hwnd);  // local change (30/12/2026)
      PollUpdate(hwnd);  // local change (05/12/2026)
      PollAccount();     // local change (27/12/2026)
      if (!IsWindow(hwnd)) return 0;
      PollRadios(hwnd);  // local change (28/12/2026)
      PollPcTest();      // local change (29/12/2026)
      if (!IsWindow(hwnd)) return 0;
      CheckPad();
      g_changelog_pad = 0;  // local change (05/12/2026): set again by PollPad while held
      // Local change (pgr4 project): --autostart, for some 5 seconds at most: a check still
      // missing then leaves the launcher open, as PLAY would.
      if (g_autostart_ticks > 0) {
        --g_autostart_ticks;
        if (Ready()) {
          g_autostart_ticks = 0;
          g_wheel_play_asks = false;  // local change (30/12/2026)
          PlayNow(hwnd);
          if (IsWindow(hwnd)) g_wheel_play_asks = !g_precompile && !g_radio_play;
          if (!IsWindow(hwnd)) return 0;
        }
      }
      if (GetForegroundWindow() == hwnd) PollPad(hwnd);
      if (!IsWindow(hwnd)) return 0;
      if (g_mouse_test) g_pad_here = true;
      HideStillMouse(hwnd);  // local change (27/12/2026)
      AutoShowChangelog();  // local change (05/12/2026): the changelog on its own, its scroll
      ChangelogTick();
      if (g_screen_test_next_dpi > 0 && g_time > 1) {  // tests: onto the next screen
        g_screen_test = g_screen_test_next;
        g_screen_test_dpi = std::exchange(g_screen_test_next_dpi, 0.0f);
        RECT to;
        GetWindowRect(hwnd, &to);
        const float by = g_screen_test_dpi / g_screen_dpi;
        to.right = to.left + LONG((to.right - to.left) * by);
        to.bottom = to.top + LONG((to.bottom - to.top) * by);
        const WORD scale = WORD(g_screen_test_dpi);
        SendMessageW(hwnd, WM_DPICHANGED, MAKEWPARAM(scale, scale), LPARAM(&to));
      }
      FitWindow(hwnd);  // local change (24/11/2026): the rows changed, the help's room with them
      InvalidateRect(hwnd, nullptr, FALSE);
      return 0;
    case WM_PAINT: {
      PAINTSTRUCT ps;
      BeginPaint(hwnd, &ps);
      Render(hwnd);
      EndPaint(hwnd, &ps);
      return 0;
    }
    case WM_ERASEBKGND:
      return 1;
    case WM_SIZE:
      if (g_target) g_target->Resize(D2D1::SizeU(LOWORD(lparam), HIWORD(lparam)));
      return 0;
    case WM_ENTERSIZEMOVE:  // local change (27/12/2026)
    case WM_EXITSIZEMOVE:
      g_moving = msg == WM_ENTERSIZEMOVE;
      return 0;
    case WM_DPICHANGED: {
      // Local change (27/12/2026): as much larger or smaller as the screen's; FitWindow then.
      g_dpi *= HIWORD(wparam) / g_screen_dpi;
      g_screen_dpi = float(HIWORD(wparam));
      if (g_target) g_target->SetDpi(g_dpi, g_dpi);
      const RECT* r = reinterpret_cast<const RECT*>(lparam);
      SetWindowPos(hwnd, nullptr, r->left, r->top, r->right - r->left, r->bottom - r->top,
                   SWP_NOZORDER | SWP_NOACTIVATE);
      return 0;
    }
    case WM_NCHITTEST: {
      POINT pt = {GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam)};
      ScreenToClient(hwnd, &pt);
      const D2D1_POINT_2F p = {pt.x * 96.0f / g_dpi, pt.y * 96.0f / g_dpi};
      if (p.y < 160 && !Inside(kMinimize, p) && !Inside(kClose, p)) return HTCAPTION;
      return HTCLIENT;
    }
    case WM_MOUSEMOVE: {
      const D2D1_POINT_2F p = ToDips(lparam);
      // Local change (27/12/2026): with a controller, a mouse that did not move does nothing.
      g_mouse_inside = true;
      POINT at = {GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam)};
      ClientToScreen(hwnd, &at);
      const bool still = !MouseMoved(hwnd, at, HTCLIENT) && g_hide_mouse && g_pad_here;
      if (!g_mouse_test) {
        TRACKMOUSEEVENT track = {sizeof(track), TME_LEAVE, hwnd, 0};
        TrackMouseEvent(&track);
      }
      if (still) return 0;
      // Local change (10/12/2026): a real move (not the one Windows sends when the window shows
      // under the mouse): the words alone in the hints.
      const bool moved = p.x != g_mouse.x || p.y != g_mouse.y;
      if (g_mouse.x >= 0 && moved) g_pad_hints = false;
      g_mouse = p;
      if (g_changelog_drag) {  // local change (05/12/2026): the changelog's thumb dragged
        ChangelogDragTo(p.y);
        return 0;
      }
      g_hover_button = Inside(kMinimize, p) ? 0 : Inside(kClose, p) ? 1 : -1;
      if (g_radio_drag >= 0) {  // local change (28/12/2026): MY RADIOS' scroll bar dragged
        RadioDragTo(p.y);
        return 0;
      }
      if (g_wheel_ask != WheelAsk::kNone) return 0;  // local change (30/12/2026): its hints only
      if (g_keys_page) {  // local change (10/12/2026): the KEYBOARD page's items
        int key_row = 0, key_col = 0;
        if (!g_key_capture && !g_precompile && !UpdateBusy() && !ChangelogShown()) {
          if (!KeyItemAt(p, key_row, key_col)) {
            g_key_none = true;  // local change (10/12/2026): off the items, none selected
          } else if (g_key_none || key_row != g_key_row || key_col != g_key_col) {
            g.message.clear();
            g_key_none = false;
            g_key_row = key_row;
            g_key_col = key_col;
          }
        }
      } else if (g_options_page) {  // local change (28/12/2026)
        if (!g_precompile && !UpdateBusy() && !ChangelogShown() && !PcTestShown()) OptionHover(p);
      } else if (RadiosShown()) {  // local change (28/12/2026)
        if (moved && !g_precompile && !UpdateBusy() && !ChangelogShown()) RadiosHover(p);
      } else if (PageShown()) {  // local change (27/12/2026)
        if (!g_precompile && !UpdateBusy() && !ChangelogShown())
          g_account_none = !AccountItemAt(p, true);
      } else {
        const int row = RowAt(p);
        if (!g_precompile && !UpdateBusy() && !ChangelogShown()) {
          if (row < 0) {
            g_menu_none = true;  // local change (10/12/2026): off the rows, none selected
          } else if (g_menu_none || row != g_selected) {
            g.message.clear();
            g_menu_none = false;
            g_selected = row;
          }
        }
      }
      return 0;
    }
    // Local change (27/12/2026): the mouse on the window's top (HTCAPTION).
    case WM_NCMOUSEMOVE: {
      g_mouse_title = true;
      MouseMoved(hwnd, {GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam)}, int(wparam));
      TRACKMOUSEEVENT track = {sizeof(track), TME_LEAVE | TME_NONCLIENT, hwnd, 0};
      TrackMouseEvent(&track);
      break;
    }
    case WM_NCMOUSELEAVE:
      g_mouse_title = false;
      break;
    case WM_MOUSELEAVE:
      g_mouse_inside = false;  // local change (27/12/2026)
      g_hover_button = -1;
      g_mouse = {-1, -1};  // local change (10/12/2026)
      if (g_keys_page && !g_key_capture) g_key_none = true;  // local change (10/12/2026)
      if (PageShown()) g_account_none = true;  // local change (27/12/2026)
      if (g_options_page) g_option_none = true;  // local change (28/12/2026)
      g_radio_hover = {};  // local change (28/12/2026)
      if (!g_keys_page && !g_options_page && !g_radios_page && !PageShown()) g_menu_none = true;
      return 0;
    case WM_LBUTTONDOWN: {
      MouseUsed(hwnd, HTCLIENT);  // local change (27/12/2026)
      g_pad_hints = false;  // local change (10/12/2026)
      // Local change (05/12/2026, Tazz: « la barre de scroll ne marche pas à la souris »): the
      // changelog's thumb taken (where it was gripped), or the track pressed: the thumb's middle
      // there, then dragged.
      const D2D1_POINT_2F p = ToDips(lparam);
      if (RadioBarPressed(p)) {  // local change (28/12/2026)
        SetCapture(hwnd);
        return 0;
      }
      if (!ChangelogShown() || !ChangelogBarAt(p)) break;  // as before: DefWindowProcW
      g_changelog_drag = true;
      if (p.y >= g_changelog_thumb.top && p.y < g_changelog_thumb.bottom) {
        g_changelog_grip = p.y - g_changelog_thumb.top;
      } else {
        g_changelog_grip = (g_changelog_thumb.bottom - g_changelog_thumb.top) / 2;
        ChangelogDragTo(p.y);
      }
      SetCapture(hwnd);
      return 0;
    }
    case WM_CAPTURECHANGED:
      g_changelog_drag = false;  // local change (05/12/2026)
      g_radio_drag = -1;  // local change (28/12/2026)
      break;
    case WM_SETCURSOR:
      if (g_mouse_hidden) {  // local change (27/12/2026)
        SetCursor(nullptr);
        return TRUE;
      }
      // Local change (10/12/2026): the hand over the footers' button hints.
      if (LOWORD(lparam) == HTCLIENT && !ChangelogShown()) {
        POINT pt;
        GetCursorPos(&pt);
        ScreenToClient(hwnd, &pt);
        const D2D1_POINT_2F p = {pt.x * 96.0f / g_dpi, pt.y * 96.0f / g_dpi};
        for (const HintHit& hit : g_hint_hits) {
          if (Inside(hit.rect, p)) {
            SetCursor(LoadCursorW(nullptr, IDC_HAND));
            return TRUE;
          }
        }
      }
      // Local change (05/12/2026): the hand over the changelog's links, its scroll bar, its hints.
      if (LOWORD(lparam) == HTCLIENT && ChangelogShown()) {
        POINT pt;
        GetCursorPos(&pt);
        ScreenToClient(hwnd, &pt);
        const D2D1_POINT_2F p = {pt.x * 96.0f / g_dpi, pt.y * 96.0f / g_dpi};
        if (g_changelog_drag || ChangelogLinkAt(p) || ChangelogBarAt(p) ||
            Inside(g_changelog_hints[0], p) || Inside(g_changelog_hints[1], p)) {
          SetCursor(LoadCursorW(nullptr, IDC_HAND));
          return TRUE;
        }
      }
      break;
    case WM_LBUTTONUP: {
      g_pad_hints = false;  // local change (10/12/2026)
      const D2D1_POINT_2F p = ToDips(lparam);
      if (g_changelog_drag) {  // local change (05/12/2026): the thumb let go, nothing clicked
        g_changelog_drag = false;
        ReleaseCapture();
        return 0;
      }
      if (g_radio_drag >= 0) {  // local change (28/12/2026)
        g_radio_drag = -1;
        ReleaseCapture();
        RadiosHover(p);
        return 0;
      }
      if (Inside(kMinimize, p)) {
        ShowWindow(hwnd, SW_MINIMIZE);
        return 0;
      }
      // Local change (24/11/2026): while the shaders are prepared, minimizing only (and during
      // the update: 05/12/2026).
      if (g_precompile || UpdateBusy()) return 0;
      if (Inside(kClose, p)) {
        if (AccountUnsafe()) return 0;  // local change (27/12/2026)
        DestroyWindow(hwnd);
        return 0;
      }
      // Local change (05/12/2026): on the changelog, its two hints and its links only.
      if (ChangelogShown()) {
        if (Inside(g_changelog_hints[0], p)) {
          CloseChangelog(hwnd, true);
        } else if (Inside(g_changelog_hints[1], p)) {
          CloseChangelog(hwnd, false);
        } else if (const ChangelogSpan* link = ChangelogLinkAt(p)) {
          OpenChangelogLink(hwnd, *link);
        }
        return 0;
      }
      // Local change (10/12/2026): a button hint clicked as its button.
      for (const HintHit& hit : g_hint_hits) {
        if (Inside(hit.rect, p)) {
          PressHint(hwnd, hit.letter);
          return 0;
        }
      }
      if (g_wheel_ask != WheelAsk::kNone) return 0;  // local change (30/12/2026): its hints only
      // Local change (10/12/2026): the KEYBOARD page; a click while a key is awaited gives up.
      if (g_keys_page) {
        int key_row = 0, key_col = 0;
        if (g_defaults_confirm) {
          g_defaults_confirm = false;  // local change (10/12/2026): a click elsewhere: given up
        } else if (g_key_capture) {
          g_key_capture = false;
        } else if (KeyItemAt(p, key_row, key_col)) {
          g_key_none = false;
          g_key_row = key_row;
          g_key_col = key_col;
          // Local change (10/12/2026): the keyboard's value, left of its middle back, right on.
          if (key_row == 0 && key_col < 2 && p.x >= KeysValueLeft() - 8) {
            KeyboardStep(p.x < (KeysValueLeft() + KeysValueRight()) / 2 ? -1 : 1);
          } else {
            KeysActivate();
          }
        }
        return 0;
      }
      if (PcTestShown()) return 0;  // local change (29/12/2026): its hints only
      if (g_options_page) {  // local change (28/12/2026)
        OptionClick(p);
        return 0;
      }
      if (RadiosShown()) {  // local change (28/12/2026)
        RadiosClick(hwnd, p);
        return 0;
      }
      if (PageShown()) {  // local change (27/12/2026)
        if (!AccountItemAt(p, true)) return 0;
        g_account_none = false;
        AccountPressA();
        SelectUnderMouse(p);
        return 0;
      }
      const int row = RowAt(p);
      if (row < 0) return 0;
      g_selected = row;
      g_menu_none = false;  // local change (10/12/2026)
      if (IsSpinner(g_rows[row])) {
        // Left of the value's middle steps back, right of it forward.
        const D2D1_RECT_F r = RowRect(row);
        Step(g_rows[row], p.x < (330.0f + r.right) / 2 ? -1 : 1);
      } else {
        Activate(hwnd, g_rows[row]);
        // Local change (10/12/2026): the KEYBOARD page opened by the click: selected only what
        // is under the mouse.
        int key_row = 0, key_col = 0;
        if (g_keys_page && !KeyItemAt(p, key_row, key_col)) g_key_none = true;
        if (PageShown()) SelectUnderMouse(p);  // local change (27/12/2026)
        if (g_options_page) OptionHover(p);  // local change (28/12/2026)
        if (RadiosShown()) RadiosHover(p);
      }
      return 0;
    }
    case WM_RBUTTONUP: {
      g_pad_hints = false;  // local change (10/12/2026)
      // Local change (10/12/2026, Tazz: the page « clavier souris »): a right-click on a key
      // erases it.
      const D2D1_POINT_2F p = ToDips(lparam);
      int key_row = 0, key_col = 0;
      if (g_keys_page && !g_key_capture && !g_defaults_confirm && !g_precompile && !UpdateBusy() &&
          !ChangelogShown() && KeyItemAt(p, key_row, key_col) && key_row > 0) {
        g_key_none = false;
        g_key_row = key_row;
        g_key_col = key_col;
        KeysErase();
      }
      return 0;
    }
    case WM_CHAR:
      if (PageShown()) {  // local change (27/12/2026)
        const bool typed = (!g_form_swallow || wparam != L' ') &&
                           (!g_form_swallow_key || (wparam != L'x' && wparam != L'X'));
        if (g_precompile || UpdateBusy() || ChangelogShown()) return 0;
        if (wparam == 0x16) {
          FormPaste(hwnd);  // Ctrl+V
        } else if (wparam >= 32 && typed) {
          FormType(wchar_t(wparam));
        }
        return 0;
      }
      return 0;
    case WM_KEYDOWN:
      g_pad_hints = false;  // local change (10/12/2026)
      if (g_precompile) return 0;  // local change (24/11/2026): the shaders being prepared
      // Local change (05/12/2026): during the update only Escape, which cancels its download.
      if (UpdateBusy()) {
        if (wparam == VK_ESCAPE && g_update_state == UpdateState::kDownloading)
          g_update_cancel = true;
        return 0;
      }
      // Local change (05/12/2026): the changelog: arrows, page keys and Home/End scroll it;
      // Enter (Space) the update, Escape (Backspace) back; a held key's repeats do nothing, here
      // and in the menu after it (Escape there would close the launcher).
      if (wparam == g_changelog_key && (lparam & (1 << 30))) return 0;
      if (ChangelogShown()) {
        const D2D1_RECT_F box = ChangelogBox();
        const float page = box.bottom - box.top - 60;
        const bool repeat = (lparam & (1 << 30)) != 0;
        switch (wparam) {
          case VK_UP: ScrollChangelog(-48); break;
          case VK_DOWN: ScrollChangelog(48); break;
          case VK_PRIOR: ScrollChangelog(-page); break;
          case VK_NEXT: ScrollChangelog(page); break;
          case VK_HOME: ScrollChangelog(-1e9f); break;
          case VK_END: ScrollChangelog(1e9f); break;
          case VK_RETURN:
          case VK_SPACE:
            if (!repeat) {
              g_changelog_key = wparam;
              CloseChangelog(hwnd, true);
            }
            break;
          case VK_ESCAPE:
          case VK_BACK:
            if (!repeat) {
              g_changelog_key = wparam;
              CloseChangelog(hwnd, false);
            }
            break;
        }
        return 0;
      }
      // Local change (30/12/2026): the wheel's question: Enter (Space) sets it, F5 plays as in the menu, Escape
      // (Backspace) gives up; not a held key's repeats, the one that asked among them.
      if (g_wheel_ask != WheelAsk::kNone) {
        if (lparam & (1 << 30)) return 0;
        const wchar_t letter = wparam == VK_RETURN || wparam == VK_SPACE  ? L'A'
                               : wparam == VK_ESCAPE || wparam == VK_BACK ? L'B'
                               : wparam == VK_F5                          ? L'Y'
                                                                          : L'\0';
        if (!letter) return 0;
        g_changelog_key = wparam;  // its repeats: nothing in the menu after
        WheelAnswer(hwnd, letter);
        return 0;
      }
      // Local change (10/12/2026): the KEYBOARD page. A key awaited: the next one pressed (not a
      // held key's repeats; Shift, Ctrl and Alt are taken with it), Escape gives up. Else the
      // arrows, Enter (Space) the item, Delete (Backspace) erases a key, Escape back to the menu
      // (its repeats then do nothing there: g_changelog_key).
      if (g_keys_page) {
        const bool repeat = (lparam & (1 << 30)) != 0;
        // Local change (10/12/2026): the default keys asked for: Enter confirms, Escape gives up.
        if (g_defaults_confirm) {
          if (!repeat && (wparam == VK_RETURN || wparam == VK_SPACE)) KeysResetDefaults();
          if (!repeat && wparam == VK_ESCAPE) {
            g_defaults_confirm = false;
            g_changelog_key = wparam;  // its repeats: nothing on the page
          }
          return 0;
        }
        if (g_key_capture) {
          if (repeat) return 0;
          if (wparam == VK_ESCAPE) {
            g_key_capture = false;
          } else if (wparam != VK_SHIFT && wparam != VK_CONTROL && wparam != VK_MENU &&
                     wparam != VK_LWIN && wparam != VK_RWIN) {
            CaptureKey(lparam);
          }
          return 0;
        }
        switch (wparam) {
          case VK_UP: KeysMove(-1, 0); break;
          case VK_DOWN: KeysMove(1, 0); break;
          case VK_LEFT: KeysMove(0, -1); break;
          case VK_RIGHT: KeysMove(0, 1); break;
          case VK_RETURN:
          case VK_SPACE:
            if (!repeat) KeysActivate();
            break;
          case VK_DELETE:
          case VK_BACK: KeysErase(); break;
          case VK_F5: PlayNow(hwnd); break;
          case VK_ESCAPE:
            if (!repeat) {
              g_changelog_key = wparam;
              CloseKeys();
            }
            break;
        }
        return 0;
      }
      if (PcTestShown()) {  // local change (29/12/2026)
        if (lparam & (1 << 30)) return 0;
        if (wparam == VK_ESCAPE || wparam == VK_BACK) {
          g_changelog_key = wparam;  // its repeats: nothing on the page after
          PcTestBack();
        } else if ((wparam == VK_RETURN || wparam == VK_SPACE) && g_pc_test == PcTest::kResult) {
          g_changelog_key = wparam;
          PcTestApply();
        }
        return 0;
      }
      if (g_options_page) {  // local change (28/12/2026): the OPTIONS page, as the menu's keys
        const bool repeat = (lparam & (1 << 30)) != 0;
        switch (wparam) {
          case 'Y':  // local change (29/12/2026)
            if (!repeat) PcTestStart();
            break;
          case VK_UP: OptionsMove(-1); break;
          case VK_DOWN: OptionsMove(1); break;
          case VK_LEFT: OptionStep(-1); break;
          case VK_RIGHT: OptionStep(1); break;
          case VK_ESCAPE:
          case VK_BACK:
            if (repeat) break;
            g_changelog_key = wparam;  // its repeats: nothing in the menu after
            CloseOptions();
            break;
        }
        return 0;
      }
      if (RadiosShown()) {  // local change (28/12/2026): the MY RADIOS page
        const bool repeat = (lparam & (1 << 30)) != 0;
        switch (wparam) {
          case VK_UP: RadiosMove(0, -1); break;
          case VK_DOWN: RadiosMove(0, 1); break;
          case VK_LEFT: RadiosMove(-1, 0); break;
          case VK_RIGHT: RadiosMove(1, 0); break;
          case VK_RETURN:
          case VK_SPACE:
            if (repeat) break;
            g_changelog_key = wparam;  // its repeats: nothing in the name's window after
            RadiosPressA(hwnd);
            g_form_swallow = wparam == VK_SPACE;
            break;
          case 'X':
          case VK_F2:
            if (!repeat) RadiosPressX(hwnd);
            g_form_swallow_key = wparam == 'X' && g_form != Form::kNone;
            break;
          case 'Y':
          case VK_DELETE: if (!repeat) RadiosPressY(); break;
          case VK_ESCAPE:
          case VK_BACK:
            if (repeat) break;
            g_changelog_key = wparam;  // its repeats: nothing in the menu after
            RadiosBack(false);
            break;
        }
        return 0;
      }
      // Local change (27/12/2026): the ONLINE ACCOUNT page. Its rows as the menu's; in a form the
      // letters go to the field (WM_CHAR), Enter or Tab to the next one, Escape back.
      if (PageShown()) {
        const bool repeat = (lparam & (1 << 30)) != 0;
        const bool form = g_form != Form::kNone;
        if (!repeat) g_form_swallow = g_form_swallow_key = false;  // the space held is not typed either
        switch (wparam) {
          case VK_UP: if (!form) AccountMove(0, -1); break;
          case VK_DOWN: if (!form) AccountMove(0, 1); break;
          case VK_LEFT:
            if (form) g_form_cursor = FormStep(-1);
            break;
          case VK_RIGHT: if (form) g_form_cursor = FormStep(1); break;
          case VK_HOME: g_form_cursor = 0; break;
          case VK_END: if (form) g_form_cursor = g_form_text[g_form_step].size(); break;
          case VK_SPACE:
            if (form || repeat) break;
            AccountActivate();
            g_form_swallow = true;
            break;
          case VK_TAB:
          case VK_RETURN:
            if (repeat) break;
            g_changelog_key = wparam;  // its repeats: nothing in the menu after
            if (form) {
              FormSubmit();
            } else if (wparam == VK_RETURN) {
              AccountActivate();
            }
            break;
          case VK_BACK: FormErase(); break;
          case VK_DELETE: FormErase(true); break;
          case VK_ESCAPE:
            if (repeat) break;
            g_changelog_key = wparam;  // its repeats: nothing in the menu after
            AccountBack();
            break;
        }
        return 0;
      }
      // Local change (10/12/2026): no row selected: the arrows, Enter or Space bring it back only.
      if (g_menu_none && (wparam == VK_UP || wparam == VK_DOWN || wparam == VK_LEFT ||
                          wparam == VK_RIGHT || wparam == VK_RETURN || wparam == VK_SPACE)) {
        g_menu_none = false;
        return 0;
      }
      switch (wparam) {
        case VK_UP: Move(-1); break;
        case VK_DOWN: Move(1); break;
        case VK_LEFT: Step(g_rows[g_selected], -1); break;
        case VK_RIGHT: Step(g_rows[g_selected], 1); break;
        case VK_RETURN:
        case VK_SPACE:
          Activate(hwnd, g_rows[g_selected]);
          g_form_swallow = wparam == VK_SPACE;  // local change (27/12/2026)
          break;
        case 'X':  // local change (27/12/2026): the controller's X
          if (g_account_offered) OpenAccountPage();
          break;
        case VK_F5: PlayNow(hwnd); break;
        case VK_ESCAPE: DestroyWindow(hwnd); break;
      }
      return 0;
    case WM_KEYUP:
      if (wparam == g_changelog_key) g_changelog_key = 0;  // local change (05/12/2026)
      return 0;
    // Local change (10/12/2026): a key awaited on the KEYBOARD page: Alt held with it, or F10
    // (Windows' system keys), taken too, and Alt alone does not open the window's menu.
    case WM_SYSKEYDOWN:
    case WM_SYSKEYUP:
      if (msg == WM_SYSKEYDOWN) g_pad_hints = false;  // local change (10/12/2026)
      if (g_keys_page && g_key_capture) {
        if (msg == WM_SYSKEYDOWN && !(lparam & (1 << 30)) && wparam != VK_MENU &&
            wparam != VK_SHIFT && wparam != VK_CONTROL)
          CaptureKey(lparam);
        return 0;
      }
      break;
    case WM_MOUSEWHEEL:  // local change (05/12/2026): the changelog scrolled
      g_pad_hints = false;  // local change (10/12/2026)
      if (ChangelogShown()) {
        ScrollChangelog(-float(GET_WHEEL_DELTA_WPARAM(wparam)) / WHEEL_DELTA * 60);
        return 0;
      }
      if (RadiosShown() && !g_precompile && !UpdateBusy() && g_radio_drag < 0) {  // local change (28/12/2026)
        POINT at = {GET_X_LPARAM(lparam), GET_Y_LPARAM(lparam)};
        ScreenToClient(hwnd, &at);
        RadiosWheel(GET_WHEEL_DELTA_WPARAM(wparam), ToDips(MAKELPARAM(at.x, at.y)));
        return 0;
      }
      break;
    case WM_CLOSE:
      // Local change (05/12/2026): Alt+F4 during the update cancels its download, and waits
      // for its install (half the files moved would leave the game broken).
      if (UpdateBusy()) {
        if (g_update_state == UpdateState::kDownloading) g_update_cancel = true;
        return 0;
      }
      if (AccountUnsafe()) return 0;  // local change (27/12/2026): its answer first
      break;
    case WM_DESTROY:
      PcTestStop();  // local change (29/12/2026): the hidden game ended, its folder gone
      PostQuitMessage(0);
      return 0;
  }
  return DefWindowProcW(hwnd, msg, wparam, lparam);
}

}  // namespace

// --autostart (the game, after a change of render scale): the game gone first, then as PLAY once
// the checks are done.
static void WaitForGameExit() {
  for (int tries = 0; tries < 300; ++tries) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return;
    bool found = false;
    PROCESSENTRY32W e = {sizeof(e)};
    for (BOOL ok = Process32FirstW(snap, &e); ok; ok = Process32NextW(snap, &e))
      if (_wcsicmp(e.szExeFile, L"pgr4.exe") == 0) found = true;
    CloseHandle(snap);
    if (!found) return;
    Sleep(100);
  }
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
  InitPads();

  // The executable's path, however long (MAX_PATH would cut a deep folder's).
  std::wstring exe(MAX_PATH, L'\0');
  for (;;) {
    const DWORD n = GetModuleFileNameW(nullptr, exe.data(), DWORD(exe.size()));
    if (n < exe.size()) {
      exe.resize(n);
      break;
    }
    exe.resize(exe.size() * 2);
  }
  g_dir = fs::path(exe).parent_path();

  // Local change (05/12/2026): the update's flags. --updated: started by an install;
  // --update_test_version=<version>: this launcher taken for that version; --update_test_url=<url>:
  // the check asks that address (an unreachable one: offline); --update_test_body=<file>: that
  // Markdown file as the release's text (its images, say).
  bool autostart = false;
  {
    int count = 0;
    wchar_t** args = CommandLineToArgvW(GetCommandLineW(), &count);
    for (int i = 1; i < count; ++i) {
      const std::wstring arg = args[i];
      const std::wstring version = L"--update_test_version=", url = L"--update_test_url=";
      if (arg == L"--updated") g_updated = true;
      if (arg == L"--autostart") autostart = true;
      if (arg.rfind(version, 0) == 0) g_version = Narrow(arg.substr(version.size()));
      if (arg.rfind(url, 0) == 0) g_update_url = arg.substr(url.size());
      if (arg.rfind(L"--update_test_body=", 0) == 0) g_test_body = arg.substr(19);
      // Local change (27/12/2026): tests of the online account, against a server on this PC.
      if (arg.rfind(L"--account_test_port=", 0) == 0)
        g_account_test_port = uint16_t(_wtoi(arg.c_str() + 20));
      if (arg == L"--mouse_test") g_mouse_test = true;
      if (arg.rfind(L"--screen_test=", 0) == 0)
        ParseScreen(arg.c_str() + 14, g_screen_test, g_screen_test_dpi);
      if (arg.rfind(L"--options_test=", 0) == 0) g_options_test = Narrow(arg.substr(15));  // 28/12/2026
      if (arg.rfind(L"--card_test=", 0) == 0) g_card_test = Narrow(arg.substr(12));
      if (arg.rfind(L"--pc_test_silence=", 0) == 0) g_pc_test_silence = _wtoi(arg.c_str() + 18);  // 29/12/2026
      if (arg.rfind(L"--pick_test=", 0) == 0) g_pick_test = arg.substr(12);
      if (arg.rfind(L"--screen_test_next=", 0) == 0)
        ParseScreen(arg.c_str() + 19, g_screen_test_next, g_screen_test_next_dpi);
    }
    LocalFree(args);
  }
  {
    std::error_code ec;
    g_dev_build = fs::exists(g_dir / "build.ninja", ec);
  }

  D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, g_d2d.GetAddressOf());
  DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
                      reinterpret_cast<IUnknown**>(g_dwrite.GetAddressOf()));
  CreateFormats();
  WriteDefaultToml();
  Load();
  g_update_check = ReadSetting("pgr4_launcher_update_check") != "false";
  if (g_update_check) {
    Log("launcher " PGR4_VERSION + std::string(g_version != PGR4_VERSION ? " (taken for " + g_version + ")" : "") +
        (g_dev_build ? ", a build folder: no install" : "") + (g_updated ? ", started by an update" : ""));
  }
  InitFreeTriggers();
  InitWheels();  // local change (30/12/2026)
  // Local change (27/12/2026): the online account (src/online/account.h).
  g_hide_mouse = ReadSetting("pgr4_launcher_hide_mouse") != "false";
  g_fit_screen = ReadSetting("pgr4_launcher_fit_screen") != "false";
  g_options_offered = ReadSetting("pgr4_launcher_options") != "false";  // local change (28/12/2026)
  g_pc_test_offered = ReadSetting("pgr4_launcher_pc_test") != "false";  // local change (29/12/2026)
  g_account_offered = ReadSetting("pgr4_online") != "false" &&
                      pgr4::online::kFirebaseApiKey[0] != 0 && (pgr4::online::kReleased || g_dev_build);
  g_radios_offered = ReadSetting("pgr4_custom_radios") != "false";  // local change (28/12/2026)
  g_wheel_offered = ReadSetting("pgr4_wheel") != "false" && ReadSetting("pgr4_launcher_wheel") != "false";
  if (g_radios_offered) {
    av_log_set_level(AV_LOG_QUIET);
    LoadRadios();
    if (!g_radio_note.empty()) g.message = g_radio_note;
    StartRadioCheck();
  }
  if (g_account_offered) LoadAccount();
  BuildRows();

  int argc = 0;
  wchar_t** argv = CommandLineToArgvW(GetCommandLineW(), &argc);
  if (argc >= 3 && std::wstring(argv[1]) == L"--render") {
    // Local change (05/12/2026): the check done first (its row drawn); a sixth argument "update":
    // the download's step as it shows, half done.
    if (g_update_check) CheckForUpdate();
    if (argc >= 6 && std::wstring(argv[5]) == L"update" &&
        g_update_state == UpdateState::kAvailable) {
      g_update_total = CurrentRelease().size;
      g_update_done = g_update_total / 2;
      g_update_state = UpdateState::kDownloading;
    }
    BuildRows();
    if (argc >= 4) g_selected = std::clamp(_wtoi(argv[3]), 0, int(g_rows.size()) - 1);
    if (argc >= 5) {
      g.language = std::clamp(_wtoi(argv[4]), 0, int(std::size(kLanguages)) - 1);
      g_texts = kTexts[g.language];
      Check();
    }
    // A fifth argument "precompile": the shaders' step as it shows, half done.
    if (argc >= 6 && std::wstring(argv[5]) == L"precompile") {
      g_show_precompile = true;
      g_precompile_done = 1820;
      g_precompile_total = 3639;
    }
    // Local change (05/12/2026): "changelog": the update's changelog, a seventh argument its
    // scroll (DIPs; past its end: its end).
    if (argc >= 6 && std::wstring(argv[5]) == L"changelog") {
      ShowChangelog();
      if (argc >= 7) g_changelog_scroll = g_changelog_target = float(_wtof(argv[6]));
    }
    // Local change (10/12/2026): "keys": the KEYBOARD page, a seventh argument its item (row * 4 +
    // column), an eighth "capture": that key awaited.
    if (argc >= 6 && std::wstring(argv[5]) == L"keys") {
      OpenKeys();
      if (argc >= 7) {
        const int item = std::clamp(_wtoi(argv[6]), 0, kKeyRows * 4 + 1);
        g_key_row = item / 4;
        g_key_col = item % 4;
      }
      if (argc >= 8 && std::wstring(argv[7]) == L"capture") g_key_capture = true;
    }
    // Local change (28/12/2026): "options": the OPTIONS page, a seventh argument its row (-1: none).
    if (argc >= 6 && std::wstring(argv[5]) == L"options") {
      OpenOptions();
      if (argc >= 7) g_option = _wtoi(argv[6]);
      g_option_none = g_option < 0;
      g_option = std::clamp(g_option, 0, kOptionCount - 1);
    }
    // Local change (29/12/2026): "pctest": its bar (setting, value), or with "result" its result: the images a
    // second now and then, whether they hold, the eight settings proposed.
    if (argc >= 6 && std::wstring(argv[5]) == L"pctest") {
      OpenOptions();
      PcTestRun& r = g_pc_run;
      r.proposed = g_options;
      r.proposed.aa = 0;
      r.proposed.scale = PcTestScale();
      if (argc >= 18 && std::wstring(argv[6]) == L"result") {
        g_pc_test = PcTest::kResult;
        r.fps_now = _wtof(argv[7]);
        r.fps_new = _wtof(argv[8]);
        r.holds = _wtoi(argv[9]) != 0;
        r.proposed.msaa = _wtoi(argv[10]);
        r.proposed.hd = _wtoi(argv[11]) != 0;
        r.proposed.effects = _wtoi(argv[12]) != 0;
        r.proposed.details = _wtoi(argv[13]);
        r.proposed.crowd = _wtoi(argv[14]) != 0;
        r.proposed.volumetric = _wtoi(argv[15]) != 0;
        r.proposed.ao = _wtoi(argv[16]) != 0;
        r.proposed.anisotropy = _wtoi(argv[17]);
      } else {
        g_pc_test = PcTest::kRunning;
        r.choosing = true;
        r.bar = 0.42f;
        if (argc >= 8) r.setting = _wtoi(argv[6]), r.value = _wtoi(argv[7]);
      }
    }
    // Local change (28/12/2026): "radios": the MY RADIOS page: the column, its line (-1 the adding one), the
    // station, then "sure", "name", "rename", "read" or the five numbers of songs added.
    if (argc >= 6 && std::wstring(argv[5]) == L"radios") {
      g_radio_check->stop = true;
      OpenRadios();
      while (g_radio_threads) Sleep(1);
      TakeRadioCheck();
      if (argc >= 9) {
        ChooseStation(_wtoi(argv[8]));
        g_radio_focus = {_wtoi(argv[6]), _wtoi(argv[7])};
        ShowRadioFocus();
      }
      const std::wstring look = argc >= 10 ? argv[9] : L"";
      if (look == L"sure") g_radio_sure = true;
      if (look == L"name") NewStation();
      if (look == L"rename") RadiosPressX(nullptr);
      if (look == L"read") {
        g_radio_adding = std::make_shared<pgr4::RadioAdding>();
        g_radio_adding->read = 12;
        g_radio_adding->total = 40;
      }
      if (argc >= 14)
        RadioNote(SongsSaid(_wtoi(argv[9]), _wtoi(argv[10]), false, _wtoi(argv[11]), _wtoi(argv[12]), _wtoi(argv[13]),
                            g.language), NoteInk::kBad);
    }
    // Local change (27/12/2026): "account": the ONLINE ACCOUNT page: a nickname ("-": none, "?name": its
    // password needed), a form (0 none to 4, 5 the player's name), its field, its three texts.
    if (argc >= 7 && std::wstring(argv[5]) == L"account") {
      OpenAccountPage();
      std::string name = Narrow(argv[6]);
      g_account = {};
      g_account.again = name[0] == '?';
      if (g_account.again) name.erase(0, 1);
      if (name != "-") g_account.account.name = name;
      if (argc >= 9) {
        OpenForm(Form(std::clamp(_wtoi(argv[7]), 1, 5)));
        for (int i = 9; i < argc && i < 12; ++i) g_form_text[i - 9] = Narrow(argv[i]);
        FormGoTo(std::clamp(_wtoi(argv[8]), 0, int(FormFields().size()) - 1));
        g_account_free = g_form == Form::kCreate && g_form_step > 0;
      } else if (argc == 8) {  // the row selected, or -1 for none: the mouse off them
        g_account_row = _wtoi(argv[7]);
        g_account_none = g_account_row < 0;
      }
    } else if (argc >= 6 && std::wstring(argv[5]).rfind(L"card=", 0) == 0) {
      g_account = {};
      g_account.account.name = Narrow(argv[5] + 5);
    }
    const bool ok = RenderToPng(argv[2]);
    CoUninitialize();
    return ok ? 0 : 1;
  }

  WNDCLASSEXW wc = {sizeof(wc)};
  wc.style = CS_DROPSHADOW;
  wc.lpfnWndProc = WndProc;
  wc.hInstance = instance;
  wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
  wc.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(1));
  wc.lpszClassName = L"PGR4Launcher";
  RegisterClassExW(&wc);

  // Centered on the primary monitor, at its scale (less on a screen too small for it: FittedDpi).
  const POINT origin = {0, 0};
  HMONITOR monitor = MonitorFromPoint(origin, MONITOR_DEFAULTTOPRIMARY);
  UINT dpi_x = 96, dpi_y = 96;
  using GetDpiForMonitorFn = HRESULT(WINAPI*)(HMONITOR, int, UINT*, UINT*);
  if (HMODULE shcore = LoadLibraryW(L"shcore.dll")) {
    if (auto get = reinterpret_cast<GetDpiForMonitorFn>(GetProcAddress(shcore, "GetDpiForMonitor")))
      get(monitor, 0, &dpi_x, &dpi_y);
  }
  g_screen_dpi = g_screen_test_dpi > 0 ? g_screen_test_dpi : float(dpi_x);
  const RECT work = WorkArea(monitor);
  FitLayout();  // local change (24/11/2026): the window as tall as the help needs
  g_dpi = FittedDpi(work);  // local change (27/12/2026)
  const auto [width, height] = WindowSize();
  const int x = (work.left + work.right - width) / 2;
  const int y = (work.top + work.bottom - height) / 2;
  HWND hwnd = CreateWindowExW(WS_EX_APPWINDOW, wc.lpszClassName, L"Project Gotham Racing 4",
                              WS_POPUP | WS_MINIMIZEBOX | WS_SYSMENU, x, y, width, height, nullptr,
                              nullptr, instance, nullptr);
  const DWORD round = 2;  // DWMWCP_ROUND (Windows 11)
  DwmSetWindowAttribute(hwnd, 33 /* DWMWA_WINDOW_CORNER_PREFERENCE */, &round, sizeof(round));
  LogWindow(hwnd, work);  // local change (27/12/2026)
  CheckPad();  // local change (27/12/2026): the window may open under the mouse
  if (g_mouse_test) g_pad_here = true;
  ShowWindow(hwnd, show);
  SetTimer(hwnd, 1, 16, nullptr);
  // Local change (pgr4 project): the game asked to run again: as PLAY, its shaders first.
  for (int i = 1; i < argc; ++i)
    if (std::wstring(argv[i]) == L"--autostart") {
      WaitForGameExit();
      g_autostart_ticks = 300;
    }
  // Local change (05/12/2026): the check for a newer release, the window already shown and never
  // waiting for it (not with --autostart: the game follows at once).
  if (g_update_check && !autostart) std::thread(CheckForUpdate).detach();

  MSG msg;
  while (GetMessageW(&msg, nullptr, 0, 0)) {
    TranslateMessage(&msg);
    DispatchMessageW(&msg);
  }
  CoUninitialize();
  // Local change (05/12/2026): a check still waiting for GitHub is ended with the process, before
  // the globals it uses are destroyed.
  // Local change (28/12/2026): the radios' too, one maybe waiting for a drive.
  // Local change (30/12/2026): the wheels' too, one maybe waiting for another device's driver.
  if (g_update_threads || g_account_threads || g_radio_threads || g_wheels) ExitProcess(0);  // the account's too (27/12/2026)
  return 0;
}
