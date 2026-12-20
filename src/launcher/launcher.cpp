// PGR4Launcher: the PC release's launcher, beside pgr4.exe. Drawn with Direct2D in the style of
// the game's front end (light backdrop, heavy italic type, PGR red, slanted selection bar), driven
// by mouse, keyboard or an Xbox controller.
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
#include <mutex>
#include <string>
#include <thread>
#include <unordered_set>
#include <vector>

#include <SDL3/SDL.h>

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
  kNameEditHelp,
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
        L"Type the name, or ↑↓ letter, ←→ position, X erase. A to confirm, B to cancel.",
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
        L"Volumetric fog and lights in races. On: their shaders are prepared too (a longer first start) and the game's GRAPHICS menu offers them.",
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
        L"Tapez le nom, ou ↑↓ lettre, ←→ position, X effacer. A pour valider, B pour annuler.",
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
        L"Brouillard et lumières volumétriques en course. Activés : leurs shaders sont aussi préparés (premier lancement plus long) et le menu GRAPHISMES du jeu les propose.",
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
        L"Tippe den Namen oder ↑↓ Buchstabe, ←→ Position, X löschen. A zum Bestätigen, B zum Abbrechen.",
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
        L"Volumetrischer Nebel und Lichter in Rennen. Ein: Ihre Shader werden mit vorbereitet (längerer erster Start), und das Grafikmenü des Spiels bietet sie an.",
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
        L"Escribe el nombre, o ↑↓ letra, ←→ posición, X borrar. A para aceptar, B para cancelar.",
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
        L"Niebla y luces volumétricas en carrera. Activados: sus shaders también se preparan (primer inicio más largo) y el menú de gráficos del juego los ofrece.",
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
        L"Scrivi il nome, oppure ↑↓ lettera, ←→ posizione, X cancella. A per confermare, B per annullare.",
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
        L"Nebbia e luci volumetriche in gara. Attivati: anche i loro shader vengono preparati (primo avvio più lungo) e il menu GRAFICA del gioco li propone.",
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
        L"Napište jméno, nebo ↑↓ písmeno, ←→ pozice, X smazat. A potvrdit, B zrušit.",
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
        L"Objemová mlha a světla v závodech. Zapnuto: připraví se i jejich shadery (delší první spuštění) a nabídka grafiky ve hře je nabídne.",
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
        L"Írd be a nevet, vagy ↑↓ betű, ←→ pozíció, X törlés. A jóváhagyás, B mégse.",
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
        L"Volumetrikus köd és fények versenyben. Be: az árnyalóik is elkészülnek (hosszabb első indítás), és a játék grafikai menüje felkínálja őket.",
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
        L"Wpisz nazwę lub ↑↓ litera, ←→ pozycja, X usuń. A zatwierdź, B anuluj.",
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
        L"Wolumetryczna mgła i światła w wyścigach. Włączone: ich shadery też są przygotowywane (dłuższe pierwsze uruchomienie), a menu grafiki gry je oferuje.",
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
        L"Введите имя или ↑↓ буква, ←→ позиция, X стереть. A — подтвердить, B — отменить.",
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
        L"Объёмный туман и свет в гонках. Вкл.: их шейдеры тоже готовятся (первый запуск дольше), и меню графики игры их предлагает.",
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
        L"名前を入力、または ↑↓ 文字、←→ 位置、X 削除。A で決定、B でキャンセル。",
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
        L"レース中のボリューメトリックフォグとライト。オン：シェーダーも準備され（初回起動が長くなります）、ゲームのグラフィック設定に表示されます。",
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
        L"이름을 입력하거나 ↑↓ 글자, ←→ 위치, X 지우기. A 확인, B 취소.",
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
        L"레이스 중 체적 안개와 조명. 켜기: 셰이더도 준비되며(첫 실행이 길어짐) 게임의 그래픽 메뉴에 표시됩니다.",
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
        L"輸入名稱，或 ↑↓ 字母、←→ 位置、X 刪除。A 確認，B 取消。",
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
        L"比賽中的體積霧與光線。開啟：其著色器也會一併準備（首次啟動較久），遊戲的視訊選單會提供此選項。",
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
        L"输入名称，或 ↑↓ 字母、←→ 位置、X 删除。A 确认，B 取消。",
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
        L"比赛中的体积雾与光线。开启：其着色器也会一并准备（首次启动较久），游戏的图形菜单会提供此选项。",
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
  if (!g_playstation || (s != kPlayHelp && s != kNotSet && s != kNameEditHelp &&
                         s != kNewVersionHelp && s != kNewVersionPageHelp))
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

// A TOML literal string: no escapes, so Windows paths stay as they are.
std::string Literal(const std::wstring& w) { return "'" + Narrow(w) + "'"; }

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
  bool update_ok = false;
  std::wstring update_text;
  bool vc_ok = false;
  std::wstring gpu_name;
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
// id), else 0.
uint32_t GameVersion(const fs::path& xex) {
  const std::vector<uint8_t> d = ReadHead(xex);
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

void Check() {
  std::error_code ec;
  const fs::path xex = fs::path(g.game_dir) / "default.xex";
  g.game_found = !g.game_dir.empty() && fs::is_regular_file(xex, ec);
  g.game_version = g.game_found ? GameVersion(xex) : 0;
  g.game_ok = g.game_version == kBaseVersion || g.game_version == kTu2Version;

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
  if (g.game_dir.empty() || !fs::is_regular_file(fs::path(g.game_dir) / "default.xex", ec)) {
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

// What an update never writes: the player's settings, HD pack, logs, the DLC, the title update,
// the screenshots, the update's own folder, and any folder beside the launcher holding a game.
bool Protected(const std::string& rel) {
  std::string lower = rel;
  for (char& c : lower) c = char(std::tolower(uint8_t(c)));
  if (lower == "pgr4.toml" || lower == "textures_hd.pak" ||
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

enum class Row { kPlay, kVcRedist, kName, kGameDir, kUpdate, kDlc, kLanguage, kNetwork, kVolumetric, kMultithread, kKeyboard, kQuit, kNewVersion };

std::vector<Row> g_rows;
int g_selected = 0;
// Local change (10/12/2026, Tazz: the selection kept under the button hints, « partout pour le
// survol, car ça le fait aussi au menu principal »): the mouse moved off the menu's rows: none shown
// selected (DrawMenu), no help, no A hint, until the mouse is on a row again or the controller's or
// the keyboard's arrows or A bring the selection back where it was (that press doing nothing else).
bool g_menu_none = false;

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
  g_rows.push_back(Row::kVolumetric);  // local change (22/11/2026)
  g_rows.push_back(Row::kMultithread);  // local change (24/11/2026)
  g_rows.push_back(Row::kKeyboard);  // local change (10/12/2026)
  g_rows.push_back(Row::kQuit);
  auto index = [](Row row) {
    for (int i = 0; i < int(g_rows.size()); ++i)
      if (g_rows[i] == row) return i;
    return -1;
  };
  int next = -1;
  if (Ready() && !was_ready) {
    next = index(Row::kPlay);
  } else if (!g.game_ok && (!had_rows || selected == Row::kGameDir)) {
    next = index(Row::kGameDir);
  } else if (g.game_ok && !g.update_ok && (!had_rows || selected == Row::kGameDir)) {
    next = index(Row::kUpdate);
  }
  if (next < 0) next = index(selected);
  g_selected = next >= 0 ? next : std::clamp(g_selected, 0, int(g_rows.size()) - 1);
}

std::wstring PickFolder(HWND hwnd, const wchar_t* title) {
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
  PWSTR path = nullptr;
  if (FAILED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) return {};
  std::wstring result = path;
  CoTaskMemFree(path);
  return result;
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
// Two columns of 12: the buttons, then the sticks and the d-pad. The guide button left out
// (keybind_guide, empty in the SDK: the console's own button).
constexpr int kKeyButtonCount = 24;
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
// The selected item: row 0 the keyboard (columns 0-1) and the default keys (2-3); rows 1 to 12 a
// button's two keys, on the left (columns 0-1: kKeyButtons 0-11) and on the right (2-3: 12-23).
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

int KeyButtonOf(int row, int col) { return row < 1 ? -1 : row - 1 + (col >= 2 ? 12 : 0); }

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
  g_key_row = (g_key_row + rows + 13) % 13;
  if (g_key_row == 0 && cols) {
    g_key_col = cols > 0 ? 2 : 0;  // two items on the first row
  } else {
    g_key_col = std::clamp(g_key_col + cols, 0, 3);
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

void Activate(HWND hwnd, Row row);

// The name being edited (g_editing): its text and the cursor (a character's index, or the size
// for the next one).
bool g_editing = false;
std::wstring g_edit;
size_t g_cursor = 0;
constexpr wchar_t kNameChars[] = L" ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789";

void BeginEdit() {
  g_editing = true;
  g_edit = g.profile;
  g_cursor = g_edit.size();
  g.message.clear();
}

void EndEdit(bool keep) {
  if (keep) {
    const std::wstring name = CheckName(g_edit);
    if (name.empty()) {
      g.message = T(kNameInvalid);
      return;
    }
    SaveName(name);
  }
  g_editing = false;
  g.message.clear();
}

void EditType(wchar_t c) {
  const bool ok = (c >= L'A' && c <= L'Z') || (c >= L'a' && c <= L'z') || (c >= L'0' && c <= L'9') ||
                  c == L' ';
  if (!ok || g_edit.size() >= kMaxName) return;
  g_edit.insert(g_cursor++, 1, c);
}

// The controller's letter at the cursor: the next or previous of kNameChars.
void EditCycle(int delta) {
  const int n = int(std::size(kNameChars)) - 1;
  if (g_cursor == g_edit.size()) {
    if (g_edit.size() >= kMaxName) return;
    g_edit.push_back(L'A');
    return;
  }
  const wchar_t* at = std::wcschr(kNameChars, g_edit[g_cursor]);
  const int i = at ? int(at - kNameChars) : 0;
  g_edit[g_cursor] = kNameChars[(i + delta + n) % n];
}

void EditMove(int delta) {
  g_cursor = size_t(std::clamp(int(g_cursor) + delta, 0, int(g_edit.size())));
}

void EditErase() {
  if (g_cursor < g_edit.size()) {
    g_edit.erase(g_cursor, 1);
  } else if (!g_edit.empty()) {
    g_edit.pop_back();
    g_cursor = g_edit.size();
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
      const std::wstring dir = PickFolder(hwnd, T(kPickGame));
      if (dir.empty()) break;
      std::error_code ec;
      if (!fs::is_regular_file(fs::path(dir) / "default.xex", ec)) {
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
      BeginEdit();
      break;
    case Row::kLanguage:
    case Row::kNetwork:
    case Row::kVolumetric:
    case Row::kMultithread:
      Step(row, 1);
      break;
    case Row::kKeyboard:
      OpenKeys();  // local change (10/12/2026): its page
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
    g_small, g_badge;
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
  g_help->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
  g_small = Format(L"Segoe UI", DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_FONT_STYLE_ITALIC, 14);
  g_badge = Format(L"Segoe UI Black", DWRITE_FONT_WEIGHT_BLACK, DWRITE_FONT_STYLE_ITALIC, 20);
  g_badge->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
  g_dwrite->CreateEllipsisTrimmingSign(g_value.Get(), &g_ellipsis);
  DWRITE_TRIMMING trimming = {DWRITE_TRIMMING_GRANULARITY_CHARACTER, 0, 0};
  g_value->SetTrimming(&trimming, g_ellipsis.Get());
  g_small->SetTrimming(&trimming, g_ellipsis.Get());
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

D2D1_RECT_F RowRect(int i) {
  float top = kMenuTop;
  for (int k = 0; k < i; ++k) top += g_rows[k] == Row::kPlay ? kPlayHeight + 8 : kRowHeight;
  const float height = g_rows[i] == Row::kPlay ? kPlayHeight : kRowHeight - 6;
  return {kMenuLeft, top, kMenuRight, top + height};
}

// Local change (10/12/2026): the KEYBOARD page's 13 rows from the menu's top, its help under them;
// on a row a button's name, then its two keys, on the left half and on the right one.
constexpr float kKeysRow = 30, kKeysHalf = 464, kKeysRight = 536, kKeysName = 164, kKeysCell = 146;

float KeysHelpTop() { return kMenuTop + 13 * kKeysRow + 8; }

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
    case Row::kGameDir: return T(kGameDir);
    case Row::kUpdate: return T(kUpdate);
    case Row::kDlc: return T(kDlc);
    case Row::kName: return T(kName);
    case Row::kLanguage: return T(kLanguage);
    case Row::kNetwork: return T(kNetwork);
    case Row::kVolumetric: return T(kVolumetric);
    case Row::kMultithread: return T(kMultithread);
    case Row::kKeyboard: return T(kKeyboard);
    case Row::kQuit: return T(kQuit);
    case Row::kNewVersion: return T(kNewVersion);
  }
  return {};
}

std::wstring RowHelp(Row row) {
  switch (row) {
    case Row::kPlay: return T(kPlayHelp);
    case Row::kVcRedist: return T(kVcRedistHelp);
    case Row::kGameDir: return T(kGameDirHelp);
    case Row::kUpdate: return T(kUpdateHelp);
    case Row::kDlc: return T(kDlcHelp);
    case Row::kName: return T(kNameHelp);
    case Row::kLanguage: return T(kLanguageHelp);
    case Row::kNetwork: return T(kNetworkHelp);
    case Row::kVolumetric: return T(kVolumetricHelp);
    case Row::kMultithread: return T(kMultithreadHelp);
    case Row::kKeyboard: return T(kKeyboardHelp);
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
    case Row::kKeyboard: return KeyboardValue();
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

float HelpTop() { return std::max(498.0f, RowRect(int(g_rows.size()) - 1).bottom + 8); }

void FitLayout() {
  if (g_rows == g_fitted_rows) return;
  g_fitted_rows = g_rows;
  const bool play = !g_rows.empty() && g_rows.front() == Row::kPlay;
  // Local change (10/12/2026): the KEYBOARD page's help as low as its rows need, the window the
  // same height on both pages.
  const float top = std::max({498.0f, KeysHelpTop(),
                              RowRect(int(g_rows.size()) - 1).bottom + 8 +
                                  (play ? 0 : kPlayHeight + 8)});
  float help = 50;
  const wchar_t* const* texts = g_texts;
  const bool playstation = g_playstation;
  for (const auto& language : kTexts) {
    g_texts = language;
    for (bool ps : {false, true}) {  // the PlayStation wording of some helps too
      g_playstation = ps;
      help = std::max({help, HelpHeight(T(kPlayHelp)), HelpHeight(T(kNameEditHelp))});
      for (Row row : g_rows) help = std::max(help, HelpHeight(RowHelp(row)));
      for (Str s : {kKeyboardUseHelp, kDefaultKeysHelp, kBindHelp, kPressKey, kKeyTaken,
                    kKeyUnusable, kDefaultKeysAsk})  // local change (10/12/2026)
        help = std::max(help, HelpHeight(T(s)));
    }
  }
  g_texts = texts;
  g_playstation = playstation;
  g_help_height = std::ceil(help) + 2;
  g_hints_y = std::max(560.0f, top + g_help_height + 8);
  g_height = std::max(kHeight, g_hints_y + 40);
}

// The window to g_height (the rows changed: a check).
void FitWindow(HWND hwnd) {
  FitLayout();
  RECT rc;
  GetClientRect(hwnd, &rc);
  const int height = int(g_height * g_dpi / 96);
  if (rc.bottom != height)
    SetWindowPos(hwnd, nullptr, 0, 0, rc.right, height, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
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

void DrawMenu() {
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
    IDWriteTextFormat* format = play                                        ? g_menu_big.Get()
                                : TextWidth(RowLabel(row), g_menu.Get()) > 280 ? g_menu_small.Get()
                                                                               : g_menu.Get();
    if (play && !disabled && !selected) {
      OutlinedText(RowLabel(row), format, {r.left + 12, r.top, r.right, r.bottom}, kWhite, kRed,
                   2);
    } else {
      Text(RowLabel(row), format, {r.left + 12, r.top, r.right, r.bottom}, ink);
    }
    const float label_width = TextWidth(RowLabel(row), format);
    const float value_left = std::min(std::max(r.left + 40 + label_width, 330.0f), 400.0f);
    if (row == Row::kName && g_editing) {
      const float right = r.right - 16;
      const float width = TextWidth(g_edit, g_name.Get());
      const float left = right - std::max(width, 12.0f) - 14;
      g_render->FillRectangle({left - 8, r.top + 5, right + 6, r.bottom - 5}, Brush(kWhite, 0.95f));
      const float x = left + TextWidth(g_edit.substr(0, g_cursor), g_name.Get());
      const float cw = g_cursor < g_edit.size()
                           ? TextWidth(g_edit.substr(g_cursor, 1), g_name.Get())
                           : 12.0f;
      if (std::fmod(g_time, 1.0) < 0.6) {
        g_render->FillRectangle({x - 1, r.bottom - 11, x + cw + 1, r.bottom - 8}, Brush(kRed));
      }
      g_render->FillRectangle({x - 1, r.top + 8, x + cw + 1, r.bottom - 11}, Brush(kRed, 0.18f));
      Text(g_edit, g_name.Get(), {left, r.top, right + 40, r.bottom}, kInk);
      continue;
    }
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
  const bool show_update = !kHasBuiltInUpdate || (g.game_ok && !g.update_ok);
  // Local change (10/12/2026): no controller check (Ready).
  const float bottom = kPanel.top + 50 + (show_update ? 4 : 3) * 58.0f + 8;
  FillSlanted(kPanel.left, kPanel.top, kPanel.right, bottom, 0, Brush(kWhite, 0.75f));
  const float badge = TextWidth(T(kChecks), g_badge.Get()) + 40;
  FillSlanted(kPanel.left, kPanel.top, kPanel.left + badge, kPanel.top + 34, 10, Brush(kRed));
  Text(T(kChecks), g_badge.Get(), {kPanel.left + 6, kPanel.top, kPanel.left + badge + 16, kPanel.top + 34},
       kWhite, DWRITE_TEXT_ALIGNMENT_CENTER);
  float y = kPanel.top + 50;
  DrawCheck(y, T(kCheckGame), g.game_ok,
            g.game_ok ? T(kFound) : g.game_found ? T(kGameWrong) : T(kMissing));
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

// Each timer tick: the changelog shown on its own the first time a newer version is offered,
// unless the player is typing a name or the shaders are being prepared (then once that is done).
void AutoShowChangelog() {
  if (!g_changelog_auto || g_update_state != UpdateState::kAvailable) return;
  if (g_editing || g_precompile || g_show_precompile) return;
  g_changelog_auto = false;
  Log("update: a newer version offered: its changelog shown on its own");
  ShowChangelog();
}

// Local change (10/12/2026, Tazz: « on peut pas interagir avec la souris dans le launcher pour faire
// retour »): the button hints drawn this frame (DrawFooter, DrawKeysFooter), each clicked as its
// button (PressHint).
struct HintHit {
  D2D1_RECT_F rect;
  wchar_t letter;
};
std::vector<HintHit> g_hint_hits;

void DrawFooter() {
  const std::wstring help = !g.message.empty() ? g.message
                           : g_editing         ? std::wstring(T(kNameEditHelp))
                           : g_menu_none       ? std::wstring()  // local change (10/12/2026)
                                               : RowHelp(g_rows[std::clamp(g_selected, 0, int(g_rows.size()) - 1)]);
  const float top = HelpTop();
  Text(help, g_help.Get(), {kMenuLeft, top, kHelpRight, std::min(top + g_help_height, g_hints_y - 4)},
       g.message.empty() ? kInk : kRed);
  struct Hint {
    const wchar_t* letter;
    D2D1_COLOR_F color;
    Str label;
  };
  // Local change (10/12/2026): A only with a row selected (g_menu_none). Words alone (the mouse
  // or the keyboard last, g_pad_hints false): no SELECT but while the name is typed (Tazz:
  // « il est inutile en mode clavier souris »): the mouse leaving the rows takes the selection
  // away, so it could never be clicked, and Enter does it on the keyboard.
  std::vector<Hint> hints;
  if (g_editing || (!g_menu_none && g_pad_hints)) hints.push_back({L"A", kGreen, kSelect});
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
  if (i == 10) return g_playstation ? L"L3" : std::wstring(L"LS ") + T(kStickClick);
  if (i == 11) return g_playstation ? L"R3" : std::wstring(L"RS ") + T(kStickClick);
  if (i >= 12 && i < 16) return L"LS" + std::wstring(kArrows[i - 12]);
  if (i >= 16 && i < 20) return L"RS" + std::wstring(kArrows[i - 16]);
  if (i >= 20) return T(kDpad) + std::wstring(kArrows[i - 20]);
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
  for (int row = 1; row < 13; ++row) {
    for (int half = 0; half < 2; ++half) {
      const int i = row - 1 + half * 12;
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
  const float top = KeysHelpTop();
  Text(help, g_help.Get(), {kMenuLeft, top, kHelpRight, std::min(top + g_help_height, g_hints_y - 4)},
       g.message.empty() ? kInk : kRed);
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
  if (g_keys_page) {  // local change (10/12/2026)
    DrawKeys();
    DrawKeysFooter();
    return;
  }
  DrawMenu();
  DrawPanel();
  DrawFooter();
}

// --render <file.png>: the launcher drawn into an image at 2x, for checking its look.
bool RenderToPng(const fs::path& file) {
  ComPtr<IWICImagingFactory> wic;
  if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                              IID_PPV_ARGS(&wic)))) {
    return false;
  }
  FitLayout();
  const UINT width = UINT(kWidth * 2), height = UINT(g_height * 2);
  ComPtr<IWICBitmap> bitmap;
  wic->CreateBitmap(width, height, GUID_WICPixelFormat32bppPBGRA, WICBitmapCacheOnLoad, &bitmap);
  ComPtr<ID2D1RenderTarget> target;
  g_d2d->CreateWicBitmapRenderTarget(
      bitmap.Get(),
      D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT,
                                   D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,
                                                     D2D1_ALPHA_MODE_PREMULTIPLIED),
                                   192, 192),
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
  for (int r = 0; r < 13; ++r) {
    for (int c = 0; c < 4; ++c) {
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

void Move(int delta) {
  g.message.clear();
  g_selected = (g_selected + delta + int(g_rows.size())) % int(g_rows.size());
}

// The controller, polled each frame: the first one connected, with key repeat on the d-pad and
// the left stick.
struct Pad {
  WORD buttons = 0;
  ULONGLONG repeat_at = 0;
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

// SDL's first gamepad kept open, each frame, for PollPad (XInput pads are read there). Local change
// (10/12/2026): no longer a check (Ready).
void CheckPad() {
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
}

void PressHint(HWND hwnd, wchar_t letter);

void PollPad(HWND hwnd) {
  WORD buttons = 0;
  SHORT lx = 0, ly = 0;
  if (!g_sdl || !ReadSdlPad(buttons, lx, ly)) {
    XINPUT_STATE state = {};
    DWORD i = 0;
    for (; i < XUSER_MAX_COUNT; ++i)
      if (XInputGetState(i, &state) == ERROR_SUCCESS) break;
    if (i == XUSER_MAX_COUNT) {
      g_pad.buttons = 0;
      g_playstation = g_force_playstation;  // no controller: Xbox icons
      return;
    }
    g_playstation = g_force_playstation;
    buttons = state.Gamepad.wButtons;
    lx = state.Gamepad.sThumbLX;
    ly = state.Gamepad.sThumbLY;
  }
  constexpr SHORT kDead = 16000;
  if (ly > kDead) buttons |= XINPUT_GAMEPAD_DPAD_UP;
  if (ly < -kDead) buttons |= XINPUT_GAMEPAD_DPAD_DOWN;
  if (lx > kDead) buttons |= XINPUT_GAMEPAD_DPAD_RIGHT;
  if (lx < -kDead) buttons |= XINPUT_GAMEPAD_DPAD_LEFT;
  const WORD pressed = buttons & ~g_pad.buttons;
  if (pressed) g_pad_hints = true;  // local change (10/12/2026)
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
  // Local change (10/12/2026, Tazz: « ce menu est clavier souris, pas manette »): the KEYBOARD
  // page takes the controller's B only, as RETOUR (or ANNULER): never stuck there.
  if (g_keys_page) {
    if (act & XINPUT_GAMEPAD_B) PressHint(hwnd, L'B');
    return;
  }
  if (g_editing) {
    if (act & XINPUT_GAMEPAD_DPAD_UP) EditCycle(1);
    if (act & XINPUT_GAMEPAD_DPAD_DOWN) EditCycle(-1);
    if (act & XINPUT_GAMEPAD_DPAD_LEFT) EditMove(-1);
    if (act & XINPUT_GAMEPAD_DPAD_RIGHT) EditMove(1);
    if (act & XINPUT_GAMEPAD_X) EditErase();
    if (act & XINPUT_GAMEPAD_A) EndEdit(true);
    if (act & XINPUT_GAMEPAD_B) EndEdit(false);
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
  if (act & XINPUT_GAMEPAD_A) Activate(hwnd, g_rows[g_selected]);
  if (act & XINPUT_GAMEPAD_Y) PlayNow(hwnd);
  if (act & XINPUT_GAMEPAD_B) DestroyWindow(hwnd);
}

// Local change (10/12/2026): a button hint clicked: what its button does there (PollPad's).
void PressHint(HWND hwnd, wchar_t letter) {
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
  if (g_editing) {
    if (letter == L'A') EndEdit(true);
    if (letter == L'B') EndEdit(false);
    return;
  }
  if (letter == L'A' && !g_menu_none) Activate(hwnd, g_rows[g_selected]);
  if (letter == L'Y') PlayNow(hwnd);
  if (letter == L'B') DestroyWindow(hwnd);
}

static int g_autostart_ticks = 0;  // --autostart (wWinMain)

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam) {
  switch (msg) {
    case WM_TIMER:
      g_time += 0.016;
      PollPrecompile(hwnd);
      if (!IsWindow(hwnd)) return 0;
      PollUpdate(hwnd);  // local change (05/12/2026)
      if (!IsWindow(hwnd)) return 0;
      CheckPad();
      g_changelog_pad = 0;  // local change (05/12/2026): set again by PollPad while held
      // Local change (pgr4 project): --autostart, for some 5 seconds at most: a check still
      // missing then leaves the launcher open, as PLAY would.
      if (g_autostart_ticks > 0) {
        --g_autostart_ticks;
        if (Ready()) {
          g_autostart_ticks = 0;
          PlayNow(hwnd);
          if (!IsWindow(hwnd)) return 0;
        }
      }
      if (GetForegroundWindow() == hwnd) PollPad(hwnd);
      if (!IsWindow(hwnd)) return 0;
      AutoShowChangelog();  // local change (05/12/2026): the changelog on its own, its scroll
      ChangelogTick();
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
    case WM_DPICHANGED: {
      g_dpi = float(HIWORD(wparam));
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
      // Local change (10/12/2026): a real move (not the one Windows sends when the window shows
      // under the mouse): the words alone in the hints.
      if (g_mouse.x >= 0 && (p.x != g_mouse.x || p.y != g_mouse.y)) g_pad_hints = false;
      g_mouse = p;
      if (g_changelog_drag) {  // local change (05/12/2026): the changelog's thumb dragged
        ChangelogDragTo(p.y);
        return 0;
      }
      g_hover_button = Inside(kMinimize, p) ? 0 : Inside(kClose, p) ? 1 : -1;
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
      } else {
        const int row = RowAt(p);
        if (!g_editing && !g_precompile && !UpdateBusy() && !ChangelogShown()) {
          if (row < 0) {
            g_menu_none = true;  // local change (10/12/2026): off the rows, none selected
          } else if (g_menu_none || row != g_selected) {
            g.message.clear();
            g_menu_none = false;
            g_selected = row;
          }
        }
      }
      TRACKMOUSEEVENT track = {sizeof(track), TME_LEAVE, hwnd, 0};
      TrackMouseEvent(&track);
      return 0;
    }
    case WM_MOUSELEAVE:
      g_hover_button = -1;
      g_mouse = {-1, -1};  // local change (10/12/2026)
      if (g_keys_page && !g_key_capture) g_key_none = true;  // local change (10/12/2026)
      if (!g_keys_page && !g_editing) g_menu_none = true;
      return 0;
    case WM_LBUTTONDOWN: {
      g_pad_hints = false;  // local change (10/12/2026)
      // Local change (05/12/2026, Tazz: « la barre de scroll ne marche pas à la souris »): the
      // changelog's thumb taken (where it was gripped), or the track pressed: the thumb's middle
      // there, then dragged.
      const D2D1_POINT_2F p = ToDips(lparam);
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
      break;
    case WM_SETCURSOR:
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
      if (Inside(kMinimize, p)) {
        ShowWindow(hwnd, SW_MINIMIZE);
        return 0;
      }
      // Local change (24/11/2026): while the shaders are prepared, minimizing only (and during
      // the update: 05/12/2026).
      if (g_precompile || UpdateBusy()) return 0;
      if (Inside(kClose, p)) {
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
      const int row = RowAt(p);
      if (g_editing) {
        // A click elsewhere keeps the name typed, if it is one.
        if (row < 0 || g_rows[row] != Row::kName) EndEdit(true);
        return 0;
      }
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
      if (g_editing && !g_precompile && wparam >= 32) EditType(wchar_t(wparam));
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
      if (g_editing) {
        switch (wparam) {
          case VK_LEFT: EditMove(-1); break;
          case VK_RIGHT: EditMove(1); break;
          case VK_UP: EditCycle(1); break;
          case VK_DOWN: EditCycle(-1); break;
          case VK_HOME: g_cursor = 0; break;
          case VK_END: g_cursor = g_edit.size(); break;
          case VK_BACK:
            if (g_cursor > 0) g_edit.erase(--g_cursor, 1);
            break;
          case VK_DELETE: EditErase(); break;
          case VK_RETURN: EndEdit(true); break;
          case VK_ESCAPE: EndEdit(false); break;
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
        case VK_SPACE: Activate(hwnd, g_rows[g_selected]); break;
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
      break;
    case WM_CLOSE:
      // Local change (05/12/2026): Alt+F4 during the update cancels its download, and waits
      // for its install (half the files moved would leave the game broken).
      if (UpdateBusy()) {
        if (g_update_state == UpdateState::kDownloading) g_update_cancel = true;
        return 0;
      }
      break;
    case WM_DESTROY:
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
        const int item = std::clamp(_wtoi(argv[6]), 0, 51);
        g_key_row = item / 4;
        g_key_col = item % 4;
      }
      if (argc >= 8 && std::wstring(argv[7]) == L"capture") g_key_capture = true;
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

  // Centered on the primary monitor, at its scale.
  const POINT origin = {0, 0};
  HMONITOR monitor = MonitorFromPoint(origin, MONITOR_DEFAULTTOPRIMARY);
  UINT dpi_x = 96, dpi_y = 96;
  using GetDpiForMonitorFn = HRESULT(WINAPI*)(HMONITOR, int, UINT*, UINT*);
  if (HMODULE shcore = LoadLibraryW(L"shcore.dll")) {
    if (auto get = reinterpret_cast<GetDpiForMonitorFn>(GetProcAddress(shcore, "GetDpiForMonitor")))
      get(monitor, 0, &dpi_x, &dpi_y);
  }
  g_dpi = float(dpi_x);
  MONITORINFO info = {sizeof(info)};
  GetMonitorInfoW(monitor, &info);
  FitLayout();  // local change (24/11/2026): the window as tall as the help needs
  const int width = int(kWidth * g_dpi / 96), height = int(g_height * g_dpi / 96);
  const int x = (info.rcWork.left + info.rcWork.right - width) / 2;
  const int y = (info.rcWork.top + info.rcWork.bottom - height) / 2;
  HWND hwnd = CreateWindowExW(WS_EX_APPWINDOW, wc.lpszClassName, L"Project Gotham Racing 4",
                              WS_POPUP | WS_MINIMIZEBOX | WS_SYSMENU, x, y, width, height, nullptr,
                              nullptr, instance, nullptr);
  const DWORD round = 2;  // DWMWCP_ROUND (Windows 11)
  DwmSetWindowAttribute(hwnd, 33 /* DWMWA_WINDOW_CORNER_PREFERENCE */, &round, sizeof(round));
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
  if (g_update_threads) ExitProcess(0);
  return 0;
}
