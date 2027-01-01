// A controller and the keyboard beside a racing wheel (01/01/2027): src/pgr4_wheel_menus.cpp.
#pragma once

#include <bitset>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <set>

#include <rex/input/device_assignment.h>
#include <rex/input/input_driver.h>
#include <rex/input/input_system.h>

namespace pgr4::wheel {
struct Wheel;
}

// Whether the wheel's player may lead the menus otherwise than with it (pgr4_wheel_menus_pad).
bool Pgr4MenusByPad();

// The keyboard as a controller, by the launcher's KEYBOARD page (keybind_<button>). Asked with the game's window in front alone.
rex::input::X_INPUT_GAMEPAD Pgr4KeyboardPad();
void Pgr4KeyboardAttach(rex::ui::Window* window);  // ... which says its keys: before that, none is held
// A stick's ways, as the d-pad's: where the game's menus take them.
uint16_t Pgr4StickWays(const rex::input::X_INPUT_GAMEPAD& pad);

// The controllers and the keyboard while a wheel is set (src/pgr4_wheel_setup.cpp): read, never given to the game, never
// vibrating.
class Pgr4SetupPads {
 public:
  explicit Pgr4SetupPads(std::function<bool()> in_front);
  void Attach(rex::ui::Window* window);
  struct Said {
    uint32_t down = 0;           // the console's buttons, a stick's ways with the d-pad's
    bool any = false;            // a button, a trigger or a key, whichever, went down since the last time
    bool pads = false;           // there is a controller
    bool keys = false;           // of the two, the keyboard was used last
    std::set<uint32_t> models;   // ... theirs, as DirectInput has them (ModelOf)
  };
  Said Read(bool in_front);

 private:
  std::unique_ptr<rex::input::InputDriver> driver_;
  std::map<rex::input::DeviceId, uint32_t> pads_;  // each one's buttons, as last read
  std::bitset<256> keys_;
};

// The SDK's own places (SlotAssignment), which say as well which controllers there are: the game's.
std::unique_ptr<rex::input::DeviceAssignment> Pgr4MenusPlaces();

// Whether the game was started with a wheel, and there may be one of player 1's: not with player 2's alone.
bool Pgr4MenusWheelFirst();

// In the game, before it reads its first place: what the controllers and the keyboard have for player 1, and where they and the
// wheel are to be. `second`: there is a player 2. The place (1 to 3) whose controller is to take the first; 0, none.
int Pgr4MenusLink(const uint8_t* base, bool second);
void Pgr4MenusMoved(int from, int result);  // the SDK's answer to it
// The controller at this place is player 1's beside the wheel: the game is given nothing of it there.
bool Pgr4MenusLinked(uint32_t place);
// A press of the guide's button on one of these is the wheel's: these places' presses (a bit each), with its own.
uint32_t Pgr4MenusGuide(uint32_t places);
// The guide's key (keybind_guide), as the window hears it; then the place of the player it was pressed by since the last
// time (a bit), 0 for none: the keyboard's, or the wheel's it is beside.
void Pgr4KeyboardGuideKey(uint32_t key, bool repeated, bool shift, bool ctrl, bool alt);
uint32_t Pgr4KeyboardGuide();
// What they have for this wheel. Without a link, nothing.
rex::input::X_INPUT_GAMEPAD Pgr4MenusFor(const pgr4::wheel::Wheel* wheel);
// No wheel any more in a game started with one: the keyboard stays player 1's, with the controller (`state`, the game's own).
void Pgr4MenusStay(uint8_t* base, uint32_t state);
// A controller leads the menus: its icons are theirs. As a wheel is set, said by who sets it.
bool Pgr4MenusPadIcons();
void Pgr4MenusPadIcons(bool now);
// Beside a wheel, or once it is gone, whether the icons are the keyboard's keys: 1, or 0 for the controllers' or the wheel's.
// -1: no wheel there, nothing to say (pgr4_key_icons.cpp). As a wheel is set, said by who sets it as well.
int Pgr4MenusKeyIcons();
void Pgr4MenusKeyIcons(bool now);
// The keys of one of the wheel's lists asked for over the race: every controller (but player 2's) and the keyboard are listened
// to, whatever leads the menus, and the game has nothing of them.
void Pgr4MenusListen(bool on);
Pgr4SetupPads::Said Pgr4MenusSaid();
// Development, once the game has read its places.
void Pgr4MenusProbe(const uint8_t* base);
