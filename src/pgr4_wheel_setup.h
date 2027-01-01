// The wheel set by its player on the test track (30/12/2026, branch steering_wheel): src/pgr4_wheel_setup.cpp.
// PGR4Launcher's WHEEL starts the game this way.
#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <string_view>

#include <rex/input/input_system.h>

namespace pgr4::wheel {
class Wheels;
struct Wheel;
struct Pad;
}

// The game started by the launcher to set a wheel: on the Michelin track, alone, with no profile, account nor
// saved game touched.
bool Pgr4WheelSetup();
// Its only controller: a wheel at the first place from the start to the end, which gives nothing until all is
// asked. No other controller, keyboard nor vibration.
std::unique_ptr<rex::system::IInputSystem> Pgr4MakeWheelSetupInput(bool tool_mode);
// A key of the game's window. True: the window is to be closed.
bool Pgr4WheelSetupKey(uint32_t key, bool repeated, bool alt);

// The game asks for its script `name`: true with ours in `script` while a wheel is set.
bool Pgr4WheelSetupScript(const uint8_t* base, std::string_view name, std::string* script);
// Added to GUIBank.lua, for the window over the race.
std::string Pgr4WheelSetupLua();
// What that script asks: PhotoMode.EnumeratePhotos(what, kWheelSetupKind, a), a number back. `language`: the menus'.
constexpr double kWheelSetupKind = 91;
double Pgr4WheelSetupCall(uint8_t* base, double what, double a, int language);
// The window's texts, ours in the game's list of texts; the options' line and its help among them (Pgr4WheelLineLua).
bool Pgr4WheelSetupHasText(uint32_t id);
uint32_t Pgr4WheelSetupText(uint8_t* base, uint32_t id, int language);

// The trial's options over a race of the game's, by a key of the wheel's own (Tazz, 30/12/2026: « mapper une touche qui
// permettra de pouvoir ouvrir ce menu dans le jeu [...] une pause avec ce menu »). A wheel of the game's just read: the
// keys that went down, all those held, whether they are the race's, whether the game's window is in front. True: the
// window has them, nothing is for the game.
bool Pgr4WheelOptionsTake(pgr4::wheel::Wheels& wheels, const std::shared_ptr<pgr4::wheel::Wheel>& wheel, uint32_t pressed,
                          uint32_t down, bool racing, bool active);
bool Pgr4WheelOptionsOpen();        // over the race now
uint32_t Pgr4WheelOptionsClosed();  // how many times so far
// The window of the wheel's menus' keys is shown, its list or its questions, wherever it is: what each of the wheel's keys is
// for there is a controller's button, so the icons are never the keyboard's keys (src/pgr4_key_icons.cpp).
bool Pgr4WheelMenusKeysShown();
// Once a frame, the controllers read by the game.
void Pgr4WheelOptionsFrame(const uint8_t* base);

// The same track from the game's options (Tazz, 01/01/2027: « quand le jeu est lancé avec un volant connecté, il faut que le menu
// options / manette s'appelle steering wheel, et que quand on valide il charge notre circuit d'essai (sans quitter le jeu), et
// quand on quitte la piste on revient au menu principal », « pas ajoute mais remplace manette »), on the game's own wheels.
// Whether the options have a wheel's line, said as their page opens: what is added to that page's script.
bool Pgr4WheelLine(const uint8_t* base);
std::string Pgr4WheelLineLua();
// That line chosen: the script to the track, in place of the controllers' page. False: that page, as without a wheel.
bool Pgr4WheelTrackScript(const uint8_t* base, std::string* script);
// The game asks for its script `name`: the track ends with the first one that is not its own.
void Pgr4WheelTrackScreen(std::string_view name);
bool Pgr4WheelTrack();      // from that line to the menus' loading
bool Pgr4WheelTrackKept();  // ... the last time, the wheel's setting was written
// Once a frame, before the game reads its first place: the questions go on, the wheel being set is read.
void Pgr4WheelTrackFrame();
// What this wheel gives the game there: nothing until all is asked, nor any other wheel.
pgr4::wheel::Pad Pgr4WheelTrackPad(const pgr4::wheel::Wheel* wheel);
uint32_t Pgr4WheelTrackModel();  // the wheel being set, 0 not said yet
// A key of the game's window. True: taken (Escape leaves the track, nothing more kept).
bool Pgr4WheelTrackKey(uint32_t key, bool repeated, bool alt);

// Whether the wheel being set has the PlayStation's names on its buttons.
bool Pgr4WheelSetupPlayStation();
// What it says as it is tried, nothing before.
pgr4::wheel::Pad Pgr4WheelSetupPad();

// Development, once a frame after the game read its controllers: what it has against what it was given.
void Pgr4WheelSetupProbe(const uint8_t* base);
