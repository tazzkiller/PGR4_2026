// Local addition (06/12/2026 evening, issue 43, haptics from scratch): a DualSense in ENHANCED plays
// the game's own data (pgr4_haptics.cpp): its body the game's motor levels, its voice coils (USB)
// the game's sounds its rumble mixer feels, L2 the game's brake torque along the pedal's travel, R2
// the game's rev limiter cuts. The game's hooks (pgr4_hooks.cpp) hand it their data; it renders on
// its own thread every 4 ms from the game's latest physics step and drives the pads through the
// runtime's title API (rex_input_title_*). Any other pad stays on the game's own path.
#pragma once

#include <cstdint>

#include <rex/ppc/context.h>

namespace pgr4_haptics {
// sub_823058C8's hook, after each physics step (1/60 s of game time).
void OnStep(PPCContext& ctx, uint8_t* base);
// The car mixer's hook (sub_822DEF08, r3 the state = car + 0x32C, r4 active): the pad <-> car link.
// before_start: the game still drives the vehicle to the line (pgr4_haptics_before_start), its
// controls not yet the player's.
void OnCarMixer(const uint8_t* base, uint32_t state, bool active, bool before_start = false);
// The probe (development): after each active pass of the car mixer, its state's knock [2] and gear
// change [3] as they were before the pass; each of its sources recomputed and checked against it.
bool CarMixerProbeWanted();
void CarMixerBefore(const uint8_t* base, uint32_t state, float& knock, float& gear);
void OnCarMixerRun(const uint8_t* base, uint32_t state, float knock_before, float gear_before);
// The game destroys a vehicle: no step reads it from here on (forget), or, left as before, the probe says so.
void OnVehicleGone(uint32_t vehicle, bool forget);
// The motorbike mixer's hook (sub_822F79D8, r3 the state = bike + 3520, r4 active).
void OnBikeMixer(const uint8_t* base, uint32_t state, bool active);
// sub_822E63C0 (a wheel's brake torque = brake^2 x F, clamped): F as the game will use it (the
// ABS's force while the car's ABS byte is 1 and |v| > 1 m/s, else the pedal's) and the pedal's.
void OnBrake(const uint8_t* base, uint32_t car, int wheel, bool abs, float used, float pedal,
             float slip);
// sub_822DCA98 (the game's send of a pad's motors): its gate open, the pad's option ENHANCED.
void OnSend(uint32_t pad, bool gate_open, bool enhanced);
// A pad at the last tick (the race start's probe): linked to its vehicle, driven by the haptics,
// its kind (0 none, 1 Xbox or other, 2 DualSense; known only while linked).
struct PadState {
  bool linked = false, owned = false;
  int kind = 0;
};
PadState StateOf(uint32_t pad);

// A racing wheel's place (src/pgr4_wheel_force.cpp, 31/12/2026): the vehicle it feels, told at each of its physics steps.
// The vehicle's sounds are then read as a pad's motors have them; nothing of a pad's own changes.
void WheelFeels(int place, uint32_t vehicle);
// Their levels, one per class (pgr4_csp::Mo), as the motors have them before any scale of the pads' own: the largest of
// the game's rumble period over the knee of its FilterLimiter, 0 to 1. false: none read in the last tenth of a second.
constexpr int kWheelSounds = 11, kWheelCrash = 0, kWheelLanding = 2, kWheelSurface = 3, kWheelRoad = 9, kWheelCobbles = 10;
bool WheelSounds(int place, float (&level)[kWheelSounds]);

// The tyres' marks (pgr4_haptics_slide). sub_8243FC38 (r3 a wheel object) updates a wheel's
// effects and tracks and evaluates each track's curve through sub_8285F1A8 (r3 the curve, f1 its
// input, f1 back its value, no side effect): the values seen during one wheel's update.
struct TrackCurves {
  static constexpr int kMax = 64;
  int n = 0;
  uint32_t curve[kMax] = {};
  float y[kMax] = {};
};
// Whether sub_8243FC38's hook reads the tracks (the haptics on, the slide on or the probe).
bool WheelTracksWanted();
// The calls noted on this thread from now on go to `calls` (nullptr: none); returns the previous.
TrackCurves* WheelTracksCalls(TrackCurves* calls);
// sub_8285F1A8's hook, after the call: the curve and its value.
void OnTrackCurve(uint32_t curve, float y);
// sub_8243FC38's hook, after the call: the wheel's laying SlideFactor tracks and their values.
void OnWheelTracks(const uint8_t* base, uint32_t object, const TrackCurves& calls);
}  // namespace pgr4_haptics
