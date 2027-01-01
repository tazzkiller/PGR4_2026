// Local addition (06/12/2026, issue 43): a copy of the game's own sounds for a DualSense's voice
// coils (over USB the pad is also a 4-channel audio device, its coils on channels 3 and 4). The
// game's audio graphs are tapped where they are rendered (pgr4_haptics_csp.cpp), the focused
// vehicle's sounds summed by family per 256-sample block (48 kHz), then rendered by the pad's audio
// thread (pgr4_pad_audio.cpp) with each family's gain from the haptics (pgr4_haptics.cpp), the
// game's own mix gains, saturators and compressor. The game's own sound is never touched.
#pragma once

#include <cstdint>
#include <string>

namespace pgr4_csp {

// The families of the focused vehicle's sounds, by the game's mixer names.
enum Fam : int {
  kEngine,      // EngineMonoMixer, ExhaustMixer, the exhausts' bounce mixers
  kGear,        // UpGearSound, DownGearSound
  kLimiter,     // the exhaust pops (ExhaustPopMixer, ExhaustPop_L/RMixer)
  kCollision,   // CollisionCar/CarPartCollision (bike: CollisionBike/BikePart) mono mixers
  kScrapeCar,   // ScrapeMonoMixer (BikeScrapeMonoMixer)
  kScrapeTrack, // GroundScrapeMonoMixer
  kSkid,        // a wheel's Skid* and Spin* sounds
  kWheel,       // a wheel's rolling: *_Road_*, *_Brakes*, puddles, spray
  kBodywork,    // a wheel's knocks: suspension, rumble strip, stones, plates, manhole, gutter, joint
  kFams
};
// The tap's channels: the car's families 0-5 (both coils), the wheels' 6-11 (left, right).
constexpr int kChans = 12;
constexpr int kBlock = 256;
inline int ChanOf(int fam, int side) { return fam < kSkid ? fam : 6 + 2 * (fam - kSkid) + side; }
// FilterLimiter's knee (the game's System.txt: FilterLimiter amount 0.5): its clean ceiling.
constexpr float kFilterLimiterKnee = 0.5f;

// The tap: on while the pad's audio thread renders it (cheap off: one atomic load).
void SetTap(bool on);
// pgr4_haptics_r2_pop_kick: the exhaust pops (the limiter family, the game's sound x its mix gain)
// as the coils render them: the largest |sample| since the last call and the time rendered (false
// when nothing was rendered since, or the tap is off).
bool TakePop(float& peak, double& span_s);
// pgr4_haptics_sounds_per_pad (08/12/2026, Tazz: « un seul chemin … mets en place pour le
// splitscreen »): each pad's sounds are its own vehicle's, found by the game's own link from the
// vehicle to its sounds (its +56 handle in the sound manager's table, the record's +4's +4: the
// instance, as sub_82696278 / sub_8268FCD0 set its parameters; 18:15-18:28 probe: 192 of 192 blocks,
// each pad on its own instance in split screen). Each pad's vehicle (0: none), at each tick.
void SetPadVehicle(int pad, uint32_t vehicle);
// The pad the coils serve (pgr4_pad_audio: one DualSense at a time): theirs are its vehicle's sounds.
void SetCoilPad(int pad);
// The sounds a pad reads: its own (its slot, 0-3; 0 for any other index).
int SlotOf(int pad);

// pgr4_haptics_motor_sounds (07/12/2026): the sounds a pad that is not a DualSense feels in its
// motors, by the sound's name in the game's graphs: the crashes (the collision mixers), the scrapes
// (ScrapeMonoMixer, GroundScrapeMonoMixer), the landings (a wheel's SuspensionSound), the surfaces'
// knocks (a wheel's stones, paving stones, metal plates, manholes, gutters, bridge joints), the
// rumble strip's knocks (a wheel's RumbleStripSound, pgr4_haptics_motor_strips, 08/12/2026) and the tyres' skids (a wheel's Skid* sounds, by
// axle: the physics' wheels 0-1 front, 2-3 rear), and the exhaust pops (ExhaustPopMixer,
// ExhaustPop_LMixer, ExhaustPop_RMixer: leaf mixers, none inside another, in the 71 graphs that have
// them), and the rough surfaces' rolling (a wheel's Grass_Road_Sound, Gravel_Road_Sound,
// Cobbles_Road_Sound, in every wheel graph, cars and bikes). Each the game's sound x its mix gain, as
// the coils get it; read only while SetMotorTap is on (the coils' ring is not fed by it).
// The roads' rolling (pgr4_haptics_motor_road, 08/12/2026): a wheel's Asphalt_, Concrete_, Tarmac_,
// Sandy_, Snow_, MetalPlate_ and Spray_Road_Sound, on both motors.
enum Mo : int { kMoCrash, kMoScrape, kMoLanding, kMoSurface, kMoSkidFront, kMoSkidRear, kMoPop, kMoRough, kMoStrip, kMoRoad, kMos,
                // Past the pads' own classes, a racing wheel's (31/12/2026): the cobbles of kMoRough by themselves (its grass and
                // gravel are felt there by the game's wave for them). They stay in kMoRough too: a pad's levels are as they were.
                kMoCobbles = kMos, kMoHeard };
void SetMotorTap(bool on);
// The sounds' slots (SlotOf): one per pad.
constexpr int kSlots = 4;
// A slot's classes' (kMoHeard of them) largest |sample| since the last call and the time rendered (false when nothing
// was rendered since, or the motors' tap is off).
bool TakeMotors(int slot, float* peak, double& span_s);

// The pad's audio thread's renderer: n frames at fs into l, r.
struct Stats {
  uint64_t frames = 0, starved = 0, dropped_samples = 0;
  float in_peak[kChans] = {};          // the tapped signal (game level)
  float out_peak[kFams + 1] = {};      // after the families' gains
  float fill_min_ms = 1e9f, fill_max_ms = 0;
  double sq_in[kChans] = {}, sq_out[kFams + 1] = {};
  uint64_t n = 0;
  // The coils' sum before the game's stages, and after each.
  uint64_t gm_samples = 0, gm_knee1 = 0, gm_knee2 = 0;  // past FilterLimiter's / WorldSFXSaturator's knee
  float gm_peak_in = 0, gm_peak_sat1 = 0, gm_peak_sat2 = 0, gm_peak_out = 0;
  double gm_sq_in = 0, gm_sq_out = 0;
  float gm_gain_min = 1e9f, gm_gain_max = 0, gm_rms_max = 0, gm_makeup = 0;
  float gm_preset_min = 1e9f, gm_preset_max = -1e9f;
  uint32_t gm_blocks = 0, gm_reducing = 0, gm_no_preset = 0;
  // pgr4_haptics_coil_pop_ceiling: the pops' samples cut at the ceiling, their largest before it.
  uint64_t pop_capped = 0, pop_samples = 0;
  float pop_pre_peak = 0, pop_ceiling = 0;
};
// The families' gains ramped from prev_gain to now_gain over the n frames.
void Render(const float* prev_gain, const float* now_gain, uint32_t n, double fs, float* l, float* r,
            Stats& st);
void ResetRender();
// pgr4_haptics_coil_pop_ceiling: the coils' exhaust pops (the limiter family after its gain) cut at
// this level, each sample at most +-ceiling (0: not cut).
void SetPopCeiling(float ceiling);
// pgr4_haptics_coil_road_scale (08/12/2026): the roads' rolling sounds (the motors' kMoRoad class) into
// the coils x scale (0 to 1; 1: as the game's sound).
void SetCoilRoadScale(float scale);
// pgr4_haptics_coil_wheel_sides (10/12/2026): a wheel's skid and rolling sounds on its own side's coil
// (the physics' wheels 0, 2 left, 1, 3 right), as Custom Shaders Patch 0.3.1 sends its two sides'
// skid_int and wheel; off: on both coils, as before.
void SetCoilWheelSides(bool on);
void MergeStats(Stats& into, const Stats& from);

// The tap's and renderer's probe texts (dev), their counts restarted; FAULTs appended to faults.
std::string ProbeText(std::string& faults, bool moving);
std::string RenderText(Stats& st, std::string& faults);

}  // namespace pgr4_csp
