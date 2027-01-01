// How far a wheel turns and how the front wheels follow it (30/12/2026, branch steering_wheel): src/pgr4_wheel_steer.cpp.
#pragma once

#include "wheel_feel.h"

#include <cstdint>

// The steering of a place against the way of the wheel that is there, from the player's settings.
struct Pgr4Turn {
  float scale = 1;      // the steering's share of its way for the same share of the wheel's
  bool linear = false;  // a car's front wheels go as the wheel does, not as the game has them
  pgr4::wheel::Reach reach;
};
// Whether a car's front wheels go as the wheel does: with the force feedback ENHANCED, not with ORIGINAL.
bool Pgr4WheelLinear();
// `racing`: the race goes on, whose vehicle has an angle of its own; else the menus.
Pgr4Turn Pgr4WheelTurn(uint32_t place, bool racing);
int16_t Pgr4WheelScaled(int16_t steering, float scale);

// The vehicle the player of this place drives, at each of its physics steps.
void Pgr4WheelRides(uint32_t place, bool bike);
// Once a frame, a player's car has taken its commands from this place's controller (sub_822DC420).
void Pgr4WheelSteers(const uint8_t* base, uint32_t controls, uint32_t place);
// Before and after a car's own steering (sub_822E3DA8), each physics step. `steering`: the car, its front wheels' angle.
void Pgr4WheelSteersBefore(const uint8_t* base, uint32_t steering);
void Pgr4WheelSteersAfter(uint8_t* base, uint32_t steering);
