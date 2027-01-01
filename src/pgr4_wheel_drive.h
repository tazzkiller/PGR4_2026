// What a wheel's player has beside the console's wheel (30/12/2026, branch steering_wheel): an H-pattern gear lever, a clutch,
// a handbrake that brakes as far as it is pulled. src/pgr4_wheel_drive.cpp.
#pragma once

#include <cstdint>

namespace pgr4::wheel {
struct Pad;
}

// Once a frame, the game's four places read: what each one's wheel says (null: none there).
void Pgr4WheelHands(uint32_t place, const pgr4::wheel::Pad* pad);

// A car. Its update begins and ends (sub_822E2880); its commands were taken from this place (sub_822DC420, within it).
void Pgr4WheelUpdates(uint32_t car);
void Pgr4WheelDrives(uint8_t* base, uint32_t controls, uint32_t place);
// Each physics step: after its change of gear (sub_822DE628; `changed`: there was one), after its gearbox (sub_822DE7F0).
void Pgr4WheelShifted(uint8_t* base, uint32_t gearbox, bool changed);
void Pgr4WheelDeclutches(uint8_t* base, uint32_t gearbox);
// Around the brakes of one of its wheels (sub_822E63C0).
struct Pgr4HandbrakeSwap {
  uint32_t pulled = 0, strength = 0;  // where: 0, nothing changed
  uint8_t was_pulled = 0;
  uint32_t was_strength = 0;
};
Pgr4HandbrakeSwap Pgr4WheelHandbrakes(uint8_t* base, uint32_t wheel);
void Pgr4WheelHandbraked(uint8_t* base, const Pgr4HandbrakeSwap& swap);
// Its commands kept for a replay, `flags` the byte the game has just made of them (sub_824E2660); played again from there
// (sub_824E2A40), or only read back by the race that keeps them.
void Pgr4WheelKeeps(uint8_t* base, uint32_t controls, uint32_t flags);
void Pgr4WheelPlays(uint8_t* base, uint32_t controls, uint8_t flags, bool back);

// A bike: its commands taken (sub_822F9D70), around each of its physics steps (sub_822F5750; true: Pgr4WheelHandbrakedBike
// after it, with its command as it was), after its gearbox (sub_822FB680, within it).
void Pgr4WheelDrivesBike(uint8_t* base, uint32_t bike, uint32_t place);
bool Pgr4WheelHandbrakesBike(uint8_t* base, uint32_t bike, uint32_t* was);
void Pgr4WheelHandbrakedBike(uint8_t* base, uint32_t bike, uint32_t was);
void Pgr4WheelPlaysBike(uint32_t bike);  // from a replay (sub_824E2B60)
void Pgr4WheelDeclutchesBike(uint8_t* base, uint32_t bike, bool changed);

// The gear a drawn vehicle shows, once the game has put it there (sub_82445CB8).
void Pgr4WheelShowsGear(uint8_t* base, uint32_t shown, uint32_t vehicle);
