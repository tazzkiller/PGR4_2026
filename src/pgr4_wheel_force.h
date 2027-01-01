// The force feedback of the racing wheels (30/12/2026, branch steering_wheel): src/pgr4_wheel_force.cpp.
#pragma once

#include "wheel_feel.h"
#include "wheel_input.h"

#include <cstdint>
#include <span>

// The wheel the game has at a place, for its motor.
struct Pgr4ForceWheel {
  pgr4::wheel::WheelPtr wheel;  // null: none of ours there
  HWND window = nullptr;        // DirectInput wants one: the wheels' own, hidden
  bool in_front = false;        // the game's window is
};
Pgr4ForceWheel Pgr4WheelAt(uint32_t place);  // src/pgr4_wheel.cpp
Pgr4ForceWheel Pgr4WheelSetupDriven();       // src/pgr4_wheel_setup.cpp: the one being set, once its steering is known

// After each physics step of a vehicle's gearbox (src/pgr4_hooks.cpp): what the force made from its handling is made of
// (src/wheel_feel.h), where that one is chosen. A bike's `rpm`: whether its gearbox can say its speed, and how.
bool Pgr4WheelFeels();
// Through the countdown of a standing start the game holds its vehicles, their steering and their brake put to zero.
bool Pgr4HeldForTheStart(const uint8_t* base, uint32_t vehicle);
void Pgr4WheelFeelCar(const uint8_t* base, uint32_t car);
void Pgr4WheelFeelBike(const uint8_t* base, uint32_t bike, uint32_t gearbox, float rpm, const float (&suspensions)[2]);
// One call of the game's brake for a car's wheel (src/pgr4_hooks.cpp, sub_822E63C0), just made. N m.
struct Pgr4WheelBrake {
  uint32_t car = 0, wheel = 0;
  bool front = false, abs = false;
  float asked = 0;  // what the pedal asks
  float most = 0;   // with the ABS, what takes the tyre to its most grip
  float law = 0;    // what the game's law makes of the two, as read here
  float made = 0;   // what the game gives the wheel, its rolling resistance in it, a way or the other
  float stops = 0;  // ... and no more than this, what stops it
};
void Pgr4WheelBraked(const uint8_t* base, const Pgr4WheelBrake& b);

// How much of each effect of that one, in the options' order: its setting, 0 to 2 (1: as made).
struct Pgr4WheelGain {
  const char* name;
  float pgr4::wheel::Gains::* gain;
  double (*get)();
  void (*set)(double);
};
std::span<const Pgr4WheelGain> Pgr4WheelGains();

// Once a frame, the places read (src/pgr4_wheel.cpp, sub_82311A70).
void Pgr4WheelForcesFrame(uint8_t* base);
// Every motor let go for good: before the wheels go.
void Pgr4WheelForcesEnd();
