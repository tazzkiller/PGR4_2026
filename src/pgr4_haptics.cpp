// Local addition (06/12/2026 evening, issue 43, haptics from scratch; Tazz: « fais-moi une vraie
// expérience next gen », « les roues, les vitesses, le moteur, les surfaces, les éléments en jeu,
// tout », « sans reprendre d'infos ou valeurs des autres jeux »).
// A DualSense whose pad option is ENHANCED, driving a car, feels the car's physics through every
// output of the pad. Each effect is a quantity of PGR4's own physics, at each physics step, taken
// as a fraction of the full scale the game itself gives that quantity, on the format's full range
// (the DualSense's effect report, as SDL's DS5EffectsState lays it out). Frequencies are the car's
// own: its engine's rotation, its tyres' slip over the road, its limiter's cuts.
//
// - Body (two actuators; USB and Bluetooth):
//   - the game's own motor levels as it sends them (XInputSetState after its rumble mixer
//     sub_822DEF08: suspension, rear slide, rumble strips, rough ground, crashes, gear changes,
//     puddles), through rex_input_title_game_levels;
//   - plus (an Xbox or other pad's alone, since 06/12/2026 20:45), on the light motor, the road
//     oscillation the game computes for a force feedback
//     wheel (sub_822E2880, sent by sub_823105F0 as OscillationMagnitude (255) x it, 0-255): each
//     wheel x 0.25: rough ground (1, 2, 15) x RoughGroundOscillationScale (0.6), a rumble strip (6)
//     x RumbleStripOscillationScale (1.0), |its spring +0x2C| x SuspensionOscillationScale (0.5);
//     the front wheels' chatter (x = |WheelXSlide (+0xE4)| / (transTyreSlipScale +0x5C x
//     tyreSlip +0x54); x < 1: (x - 0.75 (0x8200109C)) x ChatterScale (0x82A81F5C) x 2, else
//     (2 - x) x ChatterScale x 0.5); all x the front wheels on the ground (0.5 each) x min(|v| /
//     FeedbackSpeed (10), 1), plus the mixer's knock [2] (car +0x334); at the game's own scale
//     (06/12 19:06: the chatter over its own top buzzed the light actuator at full nearly all the
//     time); combined as the game's mixer combines its sources (a + b - a b).
// - Voice coils (USB, pgr4_pad_audio.cpp): the game's own sounds of the families its rumble mixer
//   feels (the wheels' rolling on each surface, their knocks, skids, collisions, gear changes; a
//   bike's engine), through the game's own mix and stages, the families' sum at 1 / FilterLimiter's
//   knee (0.5, the game's own clean ceiling), so the game's limiter is the coils' full scale.
// - L2 (brake):
//   - a resistance along its travel shaped as the game's brake torque: brake^2 = pedal^(2 r) (r =
//     raiseBrakeToPower, params +0x140), none while brake^2 <= 0.01 (0x82258A4C) (sub_822E63C0);
//   - while a braked wheel slides or the game's ABS holds the torque back, it vibrates instead: its
//     strength the larger of the wheel's longitudinal slide as the game's mixer weighs a slide
//     (|WheelZSlide (+0x160)| ^ Power 2.0 (0x82A81BF8)) and the share of the asked torque the ABS
//     takes away (sub_822E63C0's F, ABS's against the pedal's); its frequency the tyre's slip over
//     the road, |v - w r| / (2 pi r) (the wheel's turn from its angle +0x20 each step, r the
//     tyre's radius, tyreDiameter params +0x1A0 / 2).
// - R2 (throttle), one effect at a time:
//   - the limiter: while the game's rev limiter cuts and only then (car +0xA90, raised over
//     revLimit params +0x198 x 0.10472 (0x82002040), lowered under revLimit x powerCutFraction
//     +0x164, the engine's demand held at 0 meanwhile, sub_822DE7F0), full strength at the
//     engine's rotation; the cuts' rhythm is the flag's own up and down (07/12/2026,
//     pgr4_haptics_r2_limiter_rhythm: for as long as the cuts follow one another, at their own
//     rate);
//   - a gear change (pgr4_haptics_r2_gear_kick, 07/12/2026): the resistance + the game's gear kick,
//     over the effects here; a slide with the throttle pressed (pgr4_haptics_r2_slide_soft) softens
//     the resistance by the tyre marks instead of vibrating;
//   - else a driven wheel's spin (a wheel turning faster than the road): as the lock-up above;
//   - else a resistance along its travel shaped as the game's power demand, throttle ^
//     raiseThrottleToPower (params +0x188, sub_822E22B0; the engine's demand car +0xA84).
// - A slide (pgr4_haptics_slide, 06/12/2026 21:50): while the game makes a slide's tyre marks, R2
//   alone (pgr4_haptics_slide_r2_only), with the throttle pressed, softens by the marks' strength.
// - A knock (pgr4_haptics_knock, 06/12/2026 21:50): both triggers harden at once, as strong as the
//   game's pad mixer adds the car's knock to its stronger motor, over every other trigger effect.
// - No rumble strip in a DualSense's triggers (08/12/2026 10:03).
// - Over Bluetooth (pgr4_pad_audio.cpp) the coils play through the pad's
//   report 0x32; the pad's own levels are sent 0 meanwhile, the coils playing them.
// A bike (its physics step sub_822F5750, its vehicle = the mixer state's [4], MotorbikeDynamics =
// vehicle +3200, laid out by the game's schema at 0x82A197F0: brakes +0x114, engine +0x144, tyres
// +0x1C4, geometry +0x48, rumble +0x250):
// - body and coils as a car's (the game's levels, the bike mixer's families);
// - L2 (the front brake lever, vehicle +3220, the slot the car's brake fills): a resistance
//   along its travel in a straight line, as the game's front brake follows the lever (vehicle +4004
//   += (lever - it) x dt / fullBrakesSmoothTime, sub_822F5750) and its torque is that brake x
//   factors (sub_822FBD08); while the front tyre slips under braking it vibrates instead: its
//   strength the share of the brake torque the game's tyre takes away for its slip (sub_822FBD08:
//   torque = brake x (1 - |wheel +152| / (tyres longitudinalTyreSlipScale +0x1E8 x +0x200))), its
//   frequency the front tyre's turn on the road, |v| / (2 pi frontWheelRadius (+0x54));
// - R2: the limiter (the gearbox's cut flag, vehicle +3152 +28, raised over limiterRPM (+0x15C)
//   and lowered under limiterRPM x powerCutFraction (+0x168), sub_822FB680) while it is up, at
//   rpm / 60; else
//   the rear wheel's spin as the bike mixer computes it (sub_822F79D8: (|rear +384| / (+0x1E8 x
//   +0x204) - wheelSpinCutOff (+0x25C)) x wheelSpinScale (+0x260), rear on the ground, not on
//   ice) at the rear tyre's turn on the road, |v| / (2 pi rearWheelRadius (+0x58)); else a
//   resistance along its travel in a straight line, as the bike's
//   engine takes its throttle (sub_822F5750), up to pgr4_haptics_bike_r2_top steps; the flag also
//   rises at each gear change, so only the limiter's cuts vibrate (pgr4_haptics_bike_limiter_only),
//   and a gear change hardens R2 by its mixer's gear kick (pgr4_haptics_bike_gear_kick).
// Any other pad (kind 1, an Xbox or other) in ENHANCED: its own profile (pgr4_haptics_motors' note
// below); a pad in ORIGINAL or OFF stays on the game's own path.
#include "pgr4_haptics.h"
#include "pgr4_haptics_csp.h"
#include "pgr4_pad_audio.h"

#include <fmt/format.h>
#include <rex/cvar.h>
#include <rex/logging.h>
#include <rex/ppc/func.h>

#include <windows.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>

extern std::atomic<bool> g_pgr4_dev;  // pgr4-native draw.cpp: development only (the probe)

extern "C" void rex_input_title_haptics(uint32_t user_index, bool own, uint16_t low,
                                        uint16_t high, uint16_t left, uint16_t right);
extern "C" void rex_input_title_trigger_effect(uint32_t user_index, const uint8_t* effect,
                                               const uint8_t* release, uint32_t size);
extern "C" int rex_input_title_pad_kind(uint32_t user_index);
bool Pgr4PlaceIsWheel(int place);  // src/pgr4_wheel.cpp
extern "C" void rex_input_title_audio_haptics(uint32_t user_index, bool kept);
extern "C" uint32_t rex_input_title_game_levels(uint32_t user_index, uint16_t* low, uint16_t* high);
// rexglue-sdk sdl_input_driver.cpp: the trigger levels the driver passed on since the last call
// (returned and cleared): [0] through WGI, [1] WGI's failures, [2] through SDL, [3] SDL's
// refusals, [4] [5] changes with the left / right trigger on, [6] [7] the largest, [8] [9] the last.
extern "C" void rex_input_take_trigger_probe(uint32_t out[10]);

REX_EXTERN(sub_822FAEB8);  // a bike engine's speed in rpm (its gearbox at the vehicle + 3152) -> f1

// The settings. Since the cleanup of 08/12/2026 (Tazz: what both profiles do stays exactly as it is,
// the rest goes): a note below with no REXCVAR_DEFINE after it is an effect always on, its former
// switch's name kept as the effect's label in the code; the rejected paths and their switches are gone.

REXCVAR_DEFINE_BOOL(pgr4_haptics, true, "PGR4",
                    "Haptics (issue 43, from scratch): a DualSense in ENHANCED feels the car's "
                    "physics (body, voice coils, L2, R2); off: every pad on the game's own path");
// Local change (07/12/2026, Tazz: « on passe aux autres manettes et comme la DualSense on repart
// from scratch, pour le moment on oublie les impulse triggers, donc tu vas reprendre de notre profil
// DualSense tout ce qu'on peut envoyer sur les moteurs d'une manette Xbox ou autre », then « vas-y
// sans les pétarades »): a pad that is not a DualSense (the runtime's kind 1: any pad but a PS5
// one) in ENHANCED gets the DualSense profile's body (the game's own levels, the engine layer) and,
// on its two motors, the triggers' effects a motor can carry, each the same 0-1 quantity on the
// motor's full range, combined with the body as a + b - a b:
// - L2's lock-up / ABS (Feel::lock) and R2's driven-wheel spin (Feel::spin) on the light motor;
// - the limiter on both motors while the game's cut is up (Feel::limiter), at
//   pgr4_haptics_r2_limiter_level's steps (5 of 8).
// The game's own pad mixer (sub_822DEF08) has none of these; it places each of its sources by a
// balance b (0-2): its state [1] += x min(2 - b, 1), [0] += x max(b - 1, 0), [1] going to the heavy
// motor and [0] to the light (sub_822DC7B0 from sub_822E2880): suspension and knocks on the heavy,
// rough ground and rumble strips on the light, a gear change on both. Tazz's choice by that rule:
// the tyre on the road (lock-up, ABS, spin) on the light, the limiter with the gear change on both.
// No exhaust pops (Tazz), no resistance, no frequency (a motor has its speed alone), no voice coils.
// Local change (07/12/2026, Tazz: « Tous » for the pgr4_haptic branch's motor effects, rebuilt from
// the game's data; « Oui, les sons »: the motors follow the game's own sounds, as the DualSense's
// voice coils; « le plus logique » for the motors the game does not place): a pad that is not a
// DualSense (pgr4_haptics_motors) feels in its motors the game's own sounds of the focused vehicle,
// as the coils' tap reads them (pgr4_haptics_csp.cpp: each sound x the game's mix gains to the car's
// dry output), by class (pgr4_csp::Mo):
// - the crashes (the collision mixers) on the heavy motor, as the game's pad mixer places its knock
//   (sub_822DEF08: [2] x CollisionScale, CollisionLeftRightBalance 1 (0x82A818A4): all on [1], the
//   heavy motor);
// - the scrapes along a wall or a car (ScrapeMonoMixer, GroundScrapeMonoMixer: their volume
//   Scrape_RumbleVolume / WorldScrapeVolume by the game's ScrapeForce, Collision.txt #02A-#02D,
//   ended 0.4 s after the last contact by WorldScrapeEnvelope) on the heavy motor: the game's pad
//   mixer has no scrape; a contact of the body, placed as its knock (Tazz: « le plus logique »);
// - the landings (a wheel's SuspensionSound, played as it touches down: SuspensionTimerVolume (its
//   time in the air, 0 s 0, 1 s 2) x SuspensionSpringForceVolume (its spring, 15000 0.5, 20000 1.5),
//   Wheel_Dry.txt #0D2-#0DB) on the heavy motor, as the game places its springs (SuspensionForce,
//   balance 0: all on [1]);
// - the surfaces' knocks (a wheel's stones on grass and gravel, paving stones, metal plates,
//   manholes, ridged gutters, bridge joints) on the light motor, as the game places its rough ground
//   (codes 1, 2, 15 on the front wheels: [0], the light motor); not the rumble strip (the game's pad
//   mixer has its own), not the rolling sounds (a road never at rest: the road oscillation rejected
//   on 06/12, pgr4_haptics_body_road);
// - the tyres' skids (a wheel's Skid* sounds; not the spins, R2's spin layer has them): the rear
//   wheels' split as the game splits its rear slide (sub_822DEF08: a = (the rear wheels' +0x30 x
//   0.5 each, not with their surface modifier +0x100 at 3, ice) / SlideFactorMax (0x82A81BC4),
//   1 - a with SwapMotors; heavy min(Multiplier (0x82A81C98) x (1 - a), 1), light min(Multiplier x a,
//   1); LeftMotorOn / RightMotorOn full), its share computed whether the wheels' slide flag is up or
//   not (the game's own source runs with it up only); the front wheels' on the light motor, as the
//   game places what it feels from the front wheels (Tazz: « le plus logique »). A motorbike's
//   (no such rule for it): both on the light motor.
// Each class's level: the largest |sample| of its sound over the game's rumble period (its pad
// mixer runs once every two 1/60 s physics steps, pgr4_hooks.cpp MixerHook: 1/30 s), over the
// game's FilterLimiter knee (0.5, System.txt), as the R2 pop kick reads the pops; combined with the
// body as a + b - a b. No understeer or oversteer of their own: the game tells neither apart (no code
// compares the axles), the skids carry each axle's. Each pad its own vehicle's sounds
// (pgr4_haptics_sounds_per_pad).
// pgr4_haptics_motor_strips (08/12/2026, Tazz: « Son des vibreurs aux moteurs », after the strips
// left the triggers: only the game's own strip pulse stayed, the light motor at full 100 ms, off
// 33 ms (sub_822DEF08, Rumble.RumbleStrip.*)). The DualSense's coils play the wheel's rumble strip
// sound (pgr4_haptics_csp WheelFam: RumbleStrip in the bodywork family); here a wheel's
// RumbleStripSound (Wheel_Dry #0CE, a one-shot per stripe at the wheel's speed, x RumbleStripMixer's
// RumbleStripVolumeFiltered) on the light motor, where the game's pad mixer places its strips
// (Rumble.RumbleStrip.LRBalance 2: all on [0], the light motor), at the level every motor sound has
// (its peak over the game's rumble period / FilterLimiter's knee), combined a + b - a b. Read each tick.
// Local change (08/12/2026, Tazz: « mets avant les vibreurs sur el gros moteur aussi », after the light
// motor was found at its top on each strip, 07:11:49 "up to low 42510 high 65535", run_0812_strips.log):
// the rumble strips' knock sound (pgr4_haptics_motor_strips) on the heavy motor too, at the same level,
// combined a + b - a b as every motor sound. Not the game's choice: its pad mixer puts its strip pulse
// on the light motor alone (Rumble.RumbleStrip.LRBalance 2), and that pulse stays there.
// Local change (07/12/2026, Tazz: « mets les pétarades »; then, the 05:27 test's pops at 0.22 of the
// motors at most (their sound's peak 0.17), « le plus logique pour les ressentir »): the exhaust pops
// (the limiter family's mixers) on both motors, as the limiter (Tazz's choice for the cut, with the
// gear change on both), each a kick at pgr4_haptics_r2_pop_level's strength (5 of 8, the limiter's
// own) while a pop is there by the DualSense's R2 pop kick's own reading (its sound's peak / the
// FilterLimiter knee x that level, a step of 8 or more), held over the game's rumble period.
// Local change (07/12/2026, Tazz: « tjs pas de petarade »; the 05:36 test's pop kicks on the motors
// lasted 49 ms on average (2272 ticks in 186 events at 251 ticks a second), every other class 196 ms
// to 1.7 s, work/run_0712_kick.log): a pop's kick falls on the motors as the game lets its own knock
// fall on them (the pad mixer's [2], taken by max, x Rumble.CollisionFallOff (0x82A8183C, 0.5) at the
// end of each of its 30 passes a second, sub_822DEF08 l.196), in real time: the level held is the
// kick or the last level x CollisionFallOff ^ (30 x the time since), the larger.
// Local change (08/12/2026, Tazz: « arret et ralentis comme pour la couche moteur », after the 07:10
// test where every lift of the throttle kicked both motors: the game pops when the throttle falls
// fast (Ferrari_EnzoFerrari.txt #0B6 PopFuel by ThrottleGradient, #0B7 PopFuelThrottle under 0.15,
// #0B8 PopFrequency over 0.35 of the revs), pops in 310 of 569 s, work/run_0812_strips.log): the
// pops on the motors weighted as the engine layer is (pgr4_haptics_body_engine), w = max(standing,
// idle), standing = clamp(2 - v, 0, 1), idle = clamp((1.4 idleRevs - revs) / (0.2 idleRevs), 0, 1),
// no idle part with idleRevs out of 650-2300: the same numbers, the layer's own (not the game's, said
// to Tazz with the layer). The kick and its fall are weighted at each tick; the level they fall
// from stays the unweighted one. R2's pop (pgr4_haptics_xbox_trigger_grip_only) is not changed.
// Local change (07/12/2026, Tazz: « Oui, les deux moteurs » for the game's rolling sound of grass,
// gravel and cobbles, after « j'ai l'impression que dans l'autre branche on les sentait beaucoup
// mieux »): each wheel's rolling sound on those surfaces (Wheel_Dry.txt: its volume by the ground
// speed, grass 0 to 1 at 70 m/s, gravel and cobbles 0 to 1.5 at 100 m/s, x WheelOnGround and the
// slide's modifiers) on both motors. The game's pad mixer has rough ground on the light motor from the
// front wheels only (codes 1, 2, 15) and no cobbles.
// Local change (07/12/2026, Tazz: « pour les surfaces ça marche un peu trop bien là, je pense que
// comme la couche moteur 75 % serait bien », then « pgr4_haptics_motor_rough_scale à 0.5 », at
// 06:18 « couche moteur et surface à 0.25 », at 17:45 « passe aussi les surfaces à 0.5 pour les
// moteurs »): the rough rolling's level on the motors x this. 1: as before. Read at each tick.
// Default (08/12/2026 13:10, Tazz on the Xbox pad: « tu appliques les réglages qu'on a actuellement par
// défaut, tout ce que je t'ai fait activer ou désactiver »): 0.25, his hot test of 12:27.
REXCVAR_DEFINE_DOUBLE(pgr4_haptics_motor_rough_scale, 0.25, "PGR4",
                      "Haptics (pgr4_haptics_motor_rough): the rough rolling's strength on the motors "
                      "(1 as before)");
// Local change (08/12/2026, Tazz: « ajoutes les mais fait en sorte que je puisse le régler a chaud »,
// after « pourquoi on a pas le bruit de roulement sur xbox ? »): a pad that is not a DualSense feels
// in both motors (as the rough rolling, Tazz's choice of 07/12) the game's rolling sound of the roads:
// each wheel's Asphalt_, Concrete_, Tarmac_, Sandy_, Snow_, MetalPlate_ and Spray_Road_Sound (the
// wheel graphs: their volume by the ground speed), the game's sound x its mix gain as the other
// classes, x pgr4_haptics_motor_road_scale (1: the sound's level as it is; 0.01 by default, Tazz at 22:00 « passe le 0.01 »
// then « tu peux garder 0.01 par defaut pour la xbox »; before 0.05, Tazz at 19:35 « 0.05 »; before 0.10 at 19:33, 0.15 at 19:28, 0.25, Tazz at
// 19:14 after the 19:10 test, sent up to 0.94 at 1: « passe le a 0.25 »). Read at each tick.
REXCVAR_DEFINE_DOUBLE(pgr4_haptics_motor_road_scale, 0.01, "PGR4",
                      "Haptics (pgr4_haptics_motor_road): the roads' rolling strength on the motors "
                      "(0 to 1; 1: the sound's level as it is)");
// Local change (08/12/2026 19:25, Tazz on the Xbox pad: « la dualsense ne vibre pas du tout aussi fort
// on dirait la que le gros moteur recois bcp trop », then « Oui, petit moteur »): the roads' rolling
// on the light motor alone, where the game's other surface sounds already go (the surfaces class:
// paving, plates, joints). The 19:14 test at 0.25 had it 0.10-0.22 on the heavy motor all along a
// straight (19:14:08: the heavy motor 0.22, the road 0.22). The DualSense is not touched (its coils
// play the wheels' sound).
// Local change (07/12/2026, Tazz: « réduis un peu l'intensité de la couche moteur », then « Moteur de
// la voiture », « 75 % », then at 06:18 « couche moteur et surface à 0.25 »): the engine layer
// (pgr4_haptics_body_engine) x this on a pad that is not a DualSense (the DualSense's as
// validated). 1: as before. Read at each tick.
REXCVAR_DEFINE_DOUBLE(pgr4_haptics_motors_engine_scale, 0.25, "PGR4",
                      "Haptics: the engine layer's strength on a pad that is not a DualSense (1 as before)");
// Local change (08/12/2026 11:55, Tazz on the Xbox pad: what made the motors so strong in the race;
// the 11:50-11:52 probe, Quebec in Storm: a motor at full in 73 of 128 s, the rear skid at 0.9 or
// more in 58 of them (its heavy share 1.00), the front skid in 17; then « oui ajoute-le à 0.5 »):
// the tyres' skid sounds (front and rear, the classes pgr4_haptics_motor_skid turns on) on the
// motors x this, after their level over the knee, before the rear's split. His value, not the
// game's, as pgr4_haptics_motor_rough_scale. 1: as before. Read at each tick. A pad that is not a
// DualSense only (the motors' path).
REXCVAR_DEFINE_DOUBLE(pgr4_haptics_motor_skid_scale, 0.5, "PGR4",
                      "Haptics (pgr4_haptics_motor_skid): the tyres' skid sounds' strength on the motors "
                      "(1 as before)");
// Local change (07/12/2026, Tazz: « voir pour intégrer impulse chez nous après avoir examiné comment
// ils font » (ZephyrSkies7/SimpleImpulseH2, Akeyroid7/a7-impulse), then « tu t'es bien basé sur les
// repos pour faire les effets », « recopier dualsense c'était la chose à ne pas faire »): a car's
// impulse triggers (a pad that is not a DualSense, pgr4_haptics_motors) as those two make them.
// SimpleImpulseH2 (config.ini): « Impulse triggers: braking / acceleration slip ». a7-impulse
// (assettocorsa/apps/lua/A7-Impulse/xbox_trigger.lua), as written:
// - ndSlipB: the front wheels' slip, normalised to the tyre's peak, in the braking sense, their
//   weighted average; ndSlipA: the four wheels', in the driving sense;
// - impulseL = min(1 < ndSlipB and (log(ndSlipB, TRIGGER_RUMBLE_MAX_SLIP 1000) x (1 -
//   TRIGGER_RUMBLE_MIN 0.1) + 0.1) or 0 + (absInAction and TRIGGER_RUMBLE_ABS 0.5 or 0), 1) (Lua:
//   the ABS's 0.5 only while ndSlipB <= 1); impulseR = min(1 < ndSlipA and (the same) or 0, 1);
// - sent as saturate(impulse x TRIGGER_RUMBLE_INTENSITY 0.1) at each step: a steady level.
// PGR4's: a wheel's longitudinal slip EC (+0xEC) over tyreSlip (CarDynamics +0x54), the tyre's grip at
// its peak at 1 (sub_822E8810, work/rea/tyre_curve_audit.md §5); its sense by the wheel's own turn
// against the road (w r - v: < 0 braking, > 0 driving, its turn read at each step); the wheels on the
// ground alike (a7 weighs them by their load, which is not read here: each wheel on the ground 1, in
// the air 0); the ABS in action: the game's brake calls this step with its ABS law taking torque
// away (the ABS's cut > 0). Sending as SimpleImpulseH2 (source/dllmain.cpp): a level goes out once it
// has moved by 1 % or more, an exact 0 always. A car's only (a7 has no bike).
// Local change (07/12/2026, Tazz: « le rupteur, les pétarades, les vibreurs, les chocs et les passages
// de rapport [...] t'es censé les adapter pour qu'ils vibrent normalement et soient présents »): those
// five in the impulse triggers too, adapted as a7-impulse adapts an event (its ABS: a fixed level
// while it lasts, no rate), each a level that holds or falls, never a pulse train:
// - the limiter: its run of cuts (LimiterEdge's run, a car's or a bike's) at
//   pgr4_haptics_r2_limiter_level (5 of 8, Tazz's), steady while the run lasts; RT;
// - the exhaust pop: its level on the motors (pgr4_haptics_motor_pops: a kick at 5 of 8 falling as
//   the game's knock, x CollisionFallOff a pass); RT;
// - the gear change: the game's gear kick [3] as it falls (gearChangeFalloff a pass); RT;
// - the knock (a car): the game's [2] share as it falls (CollisionFallOff a pass); both;
// - the rumble strip: the game's own strip pulse switches on and off (the 06:04 test: 0.1 / 0, 10 to
//   23 sends a second, the trigger's motor starting and stalling, « bruit de canard »), so here its
//   pulse's strength (KerbScale x its share) while a wheel is on the strip (a car's test, surface 6),
//   a bike's wave at its crest while on a strip (6, 17); both.
// Each trigger the largest of a7's and these, x the scale, sent by the 1 % rule. A bike gets these
// (no a7 slip: a7 has none).
// pgr4_haptics_xbox_trigger_grip_only (08/12/2026, Tazz: « Oui, fais-le », then « rupteur,
// pétarades tu vas les mettre mais seulement quand la voiture est au ralenti ou à l'arrêt »).
// Every reference puts only the tyres' loss of grip in the impulse triggers: a7-impulse (its README:
// "based on tire slip conditions"; xbox_trigger.lua lines 52-69, the slip and the ABS),
// SimpleImpulseH2 (config.ini: "Impulse triggers: braking / acceleration slip"), Forza Motorsport 5
// (Turn 10: the ABS and the tyres locking, stronger "beyond the threshold of your tires"),
// Project CARS 1.3 ("triggers will rumble on losing traction when braking"); knocks, rumble strips
// and the engine on the grip motors. So, for a car: no gear change, knock nor rumble strip in the
// triggers (they stay on the motors); the limiter and the pops in RT only while the car stands
// still, |v| (car +0x1D0) under the game's own Dynamics.Cars.MaxSpeedForReverse (0x82A82154,
// 0.5 m/s: the speed under which sub_822E2228 lets the brake reverse). A bike as before.
// 1.0 since 07/12/2026 06:29 (Tazz: « Oui, à chaud »): a7-impulse's TRIGGER_RUMBLE_INTENSITY 0.1
// sent at most 0.05 left (ABS) and 0.04 right (work/run_0712_025.log), nothing felt; 1.0 is
// SimpleImpulseH2's trigger_intensity (config.ini: "1.0 = full strength as the game sends it").
// 0.3 since 07/12/2026 17:40, Tazz's choice after 1.0, 0.5 and 0.3 hot on the same laps
// (« c'est mieux à 0.3 »; work/run_0712_scale05.log, run_0712_scale03.log).
REXCVAR_DEFINE_DOUBLE(pgr4_haptics_xbox_trigger_scale, 0.3, "PGR4",
                      "Haptics (pgr4_haptics_xbox_triggers): the triggers' strength, SimpleImpulseH2's "
                      "trigger_intensity (1.0); a7-impulse's TRIGGER_RUMBLE_INTENSITY is 0.1");
// pgr4_haptics_xbox_trigger_min (07/12/2026 17:40, Tazz: « Oui, vas-y »): a trigger is at 0 or at a7-impulse's
// least, never between. a7's curve gives 0 or TRIGGER_RUMBLE_MIN (0.1, xbox_trigger.lua line 13) and up
// before its intensity; here each trigger's level, before pgr4_haptics_xbox_trigger_scale, under 0.1
// is 0. The 0.3 test (work/run_0712_scale03.log): the gear kick's fall [3] held the right trigger
// under 0.1 in 115 of 288 seconds driven, the motor crawling (« bruit de canard »). Read each tick.
// pgr4_haptics_xbox_trigger_side (07/12/2026 17:55, Tazz: « Oui, ajoute-le »): the right trigger also
// while the rear slides sideways past its tyre's limit. a7-impulse counts only the slip along the
// tyre's force (xbox_trigger.lua line 62, ndSlip x -cos of the force's angle), so a sideways drift
// gives it little: in the 0.3 test (work/run_0712_min.log) the rear slid with the throttle in 29
// seconds and a7's right trigger had a level in 11. An addition to a7, not a7: the rear wheels'
// lateral slip over the game's own lateral limit, x = |WheelXSlide (+0xE4)| / (transTyreSlipScale
// (+0x5C) x tyreSlip (+0x54)) (sub_822E8810's lateral curve peaks there, work/rea/tyre_curve_audit.md),
// averaged over the rear wheels on the ground as a7 averages (weight 1 on the ground, 0 in the air),
// through a7's curve: 0 up to 1, then log(x, 1000) x 0.9 + 0.1, at most 1. A car's. Read each tick.
// Two profiles, nothing shared (Tazz, 08/12/2026: « deux profil completement distinc », « un pour les
// dualsense et un pour les manette xbox ou autre », « aucune ne doit etre lié a l'autre »): until
// then these effects of an Xbox or other pad read the DualSense's settings (pgr4_haptics_l2_lock,
// _r2_spin, _r2_limiter, _r2_limiter_level, _r2_pop_level, _r2_gear_kick, _bike_gear_kick, _knock,
// _body_*, _l2_abs_soft through the lock's level, _bike_limiter_only through the limiter's flag).
// Each now has its own, at the value it had (so the pad behaves as tested); the DualSense keeps the
// old names, read by a DualSense only.
REXCVAR_DEFINE_BOOL(pgr4_haptics_xbox_lock_abs, false, "PGR4",
                    "Haptics, an Xbox or other pad: the ABS's cut in the lock's rumble too (off: the "
                    "sliding wheel alone, as before the split with pgr4_haptics_l2_abs_soft on)");
REXCVAR_DEFINE_INT32(pgr4_haptics_xbox_limiter_level, 5, "PGR4",
                     "Haptics, an Xbox or other pad: the rev limiter's strength, in steps of 8 (0 none)");
REXCVAR_DEFINE_INT32(pgr4_haptics_xbox_pop_level, 5, "PGR4",
                     "Haptics, an Xbox or other pad: an exhaust pop's kick at the game's clean ceiling "
                     "(0.5), in steps of 8 (0: none)");
// Local change (08/12/2026 15:53, Tazz on the Xbox pad on a bike: « à moto on passe pas le moteur comme
// sur la dual sense ? », then « Oui, fais-le »): with pgr4_haptics_xbox_body_game off (his choice of
// 12:18) the motors had no engine on a bike (the car's engine layer is a car's). The bike mixer's own
// engine source, as the game sends it (sub_822F79D8, source 2, work/rea/export/822f79d8.c): e =
// clamp(((1 - clutch (bike +0xC60) x +0x274) x rpm / limiterRPM (+0x15C) - +0x268) x +0x26C, 0, 1)
// (MotorbikeDynamics *(bike +0xC80)); the light motor [0] (the game's r6, high) gets e x +0x270, the
// heavy [1] (r5, low) e x (1 - +0x270), each combined as the game does, a + b - a b
// (docs/haptique_v2_donnees_jeu.md 3, sub_822F9D70's send). x this: 1 as the game, 0 off. Read at
// each tick. A DualSense is not touched (its coils play the engine's sound,
// pgr4_haptics_bike_coil_engine_scale).
// Default 0.5 since 08/12/2026 16:12 (Tazz on the Xbox pad, tested hot at 0.75 then 0.5 at 16:04-16:05,
// « Défaut à 0,5 »). Not in any pgr4.toml: no migration.
REXCVAR_DEFINE_DOUBLE(pgr4_haptics_xbox_bike_engine_scale, 0.5, "PGR4",
                      "Haptics, an Xbox or other pad on a bike: the bike mixer's engine on the motors as "
                      "the game sends it, x this (1 as the game, 0 off)");
// pgr4_haptics_xbox_body_road (08/12/2026 13:10, Tazz on the Xbox pad: « tu appliques les réglages
// qu'on a actuellement par défaut, tout ce que je t'ai fait activer ou désactiver »): the light motor
// gets the road oscillation of the game's force feedback wheel, his hot test of 12:33; not the game's
// own motor levels (pgr4_haptics_xbox_body_game, his hot test of 12:18).
// Local change (08/12/2026 13:20, Tazz on the Xbox pad: the triggers' « canard », « cette saturation
// ne devrait simplement pas arriver », « aucun jeu de course auquel j'ai joué a fait ça », then
// « 30/s (le jeu) »). The game sends its pad state 30 times a second (XInputSetState, the probe's
// « the game's SetState 25-31 calls » a second, 13:05:42-58); this pad's state (motors and triggers
// in one call) went out each 4 ms tick a level moved: 65 to 189 sends a second, 169 and 186 at the
// canard of 13:05:56-57, 154 and 189 at 12:46:47-48. SimpleImpulseH2 sends the same four channels
// once every 16 ms at most (fh2_trigger.py UPDATE_INTERVAL 0.016). On: a send at most for each of the
// game's own SetState calls (InputSystem's title_game_calls_), its levels the latest computed; a
// change waits for the game's next call. Handing the pad back stays immediate. The DualSense is not
// touched.
// pgr4_haptics_xbox_motors_paced (08/12/2026 16:22, Tazz after trying the motors apart hot at 16:14:
// « et pour xbox oui 30 doit etre le par defaut »): the motors at the game's pace with the triggers.
// Local change (08/12/2026, Tazz: 13:25 « crée-le aussi pour la DualSense, changeable à chaud », 14:10
// « un seul réglage »): one pace for all a DualSense is sent, its motors' levels, its adaptive
// triggers' report and the body's levels its coils play (pgr4_pad_audio::Motors, read once a block by
// the coils' renderer; the game's sounds on the coils are an audio stream, not paced). The game's own
// rhythms only: 30, at most once for each of the game's XInputSetState calls (InputSystem::SetState,
// title_game_calls_); 60, at most once for each of the game's physics steps (its step counter
// 0x82A17644, the step the captured feel is from; a step is 1/60 s of game time, 0x82001170), the
// clock R2's slide softening moves on (pgr4_haptics_r2_slide_soft_steps_down / _up); any other value: each tick
// something changed, as before. 0 by default (the DualSense profile frozen by Tazz at 11:48; his test
// through set.txt). Read at each tick.
REXCVAR_DEFINE_INT32(pgr4_haptics_ds_pace, 0, "PGR4",
                     "Haptics, a DualSense: its motors, trigger report and coils' body levels paced: 30 the "
                     "game's XInputSetState calls, 60 the game's physics steps; else each tick");
// A DualSense's body has no road oscillation since 06/12/2026 20:45 (Tazz: « Oui, coupe-la »): the
// 20:29 test (work/run_0612_2040.log) had it in 374 of 396 seconds (its springs) and the light side
// never at rest while driving; it doubles the sources the game's own pad mixer already sends
// (sub_822DEF08: suspension, rumble strips, the knock [2]). An Xbox or other pad's light motor keeps it
// (pgr4_haptics_xbox_body_road) with the wheel sound's knocks below (pgr4_haptics_xbox_body_surfaces).
// Local change (06/12/2026, Tazz: « Oui, celles du jeu », after the pgr4_haptic branch (b8cf344)
// was found to give the surfaces over Bluetooth through the motors): the knocks the game's own
// wheel sound gives (Game\Audio\Wheel_Dry.dat, work/audit_audio/graphs/dump/Wheel_Dry.txt; its
// node semantics in work/audit_audio/graphs/RAPPORT_GRAPHES.md), each wheel's own:
// - paving stones (code 4): PavingStoneTimer (#096) += PavingStoneSpeedFrequencyModifier
//   (GroundSpeed: 0 at 0, 20 at 100 m/s, constant past) x PavingStonesVolume (1 on 4, else 0) a
//   second, by audio blocks of 256 / 48000 s; at 1 a joint, back to 0 (PavingStoneScript #0B0);
// - metal plates (10), manholes (11), bridge joints (13): one knock as the wheel's code enters
//   (GateSwitch, threshold 0.5 on the surface's array); ridged gutters (12): its gate on
//   RidgedGutterVolume = MiscWheelSpeedVolumeModifier x the array x WheelOnGround, so only from
//   25 m/s;
// - a knock's level its sound's volume: MiscWheelSpeedVolumeModifier (GroundSpeed: 0.1 up to 5,
//   1 from 50 m/s) x WheelOnGround; GroundSpeed |car +0x3B0| and WheelOnGround the wheel's +0xFC,
//   as sub_826A38B8 hands them to the sound (its inputs 1 and 5).
// Into the road oscillation as the game's own knock [2] enters it (sub_822E2880: + car +0x334,
// x 1), as [2] takes an impulse (max) and loses it (x CollisionFallOff, 0x82A8183C, at each of the
// mixer's 30 passes a second of game time). An Xbox or other pad's (a DualSense's coils play these very
// sounds, the Bodywork family). Not taken: the plates' rolling sound and the paving volume's 30 Hz
// low-pass (it settles in 5 ms; a joint comes 0.1 s or more after entering).
// Local change (06/12/2026, Tazz: « regarde aussi dans l'autre branche pour la couche moteur », then
// « oui sans le battement »): the engine layer of the pgr4_haptic branch (b8cf344,
// pgr4_rumble_sim_engine_idle_only, validated 05/12 18:34 « couche moteur OK »), as it was, its
// beat at revs / 120 Hz (pgr4_rumble_sim_ds_engine_beat) left out. From the car's own data
// (CarDynamics): engineVibrationScale +0x1FC, engineResonanceScale +0x200 at engineResonanceRPM
// +0x204, idleRevs +0x17C (as sub_822DDB88 reads it); the revs car +0xA70 x 0x8200203C (rad/s to
// rpm), the speed |car +0x1D0|. Its numbers that are not the game's (said to Tazz before):
//   layer = engineVibrationScale x 0.5 x w + engineResonanceScale x 0.4 x exp(-d^2) x w,
//   d = (revs - engineResonanceRPM) / (0.06 engineResonanceRPM), w = max(standing, idle),
//   standing = clamp(2 - v, 0, 1), idle = clamp((1.4 idleRevs - revs) / (0.2 idleRevs), 0, 1)
//   (no idle part with idleRevs out of 650-2300), nothing under 100 rpm or with the car's engine
//   values out of the 115 cars' ranges (0.15-0.55, 0.15-0.55, 1200-8200 rpm);
// eased up 1 - exp(-60 dt) and down 1 - exp(-25 dt) by real time, then with the game's own levels
// as g + a - g a. The branch put it on a DualSense's light motor alone so that the runtime's PS5
// share (vibration_ps5_light_to_heavy) gave both sides the same level; this path sends the levels
// raw (title_raw, no share), so it goes on both motors alike: the same result. Cars only, as in
// the branch.
// Local change (08/12/2026, Tazz: « un seul chemin, fais la sonde d'abord et mets en place pour le
// splitscreen »; 18:28 « le jeu detecte pas les surface par joueurs »): each pad's sounds are its own
// vehicle's, found by the game's own way from a vehicle to its sounds (its +56 handle in the sound
// manager's table, the record's +4's +4 the instance, as sub_82696278 / sub_8268FCD0 set its
// parameters; the 18:15-18:28 probe: 192 of 192 blocks, each pad on its own instance in split screen):
// the DualSense's coils (their pad's), a pad's motors (pgr4_haptics_motor_sounds), the pops on R2. One
// way, one view or two.
// Local change (08/12/2026, Tazz: « passe rupteur et petarade dans la bobine »): the coils also play
// the game's exhaust pops, the limiter family (ExhaustPopMixer, ExhaustPop_LMixer, ExhaustPop_RMixer:
// the sound graphs' Pop_L/RSound, fired by PopFuel x PopFrequency, a quick lift of the throttle at
// high revs), at the coils' other families' gain. The game has no limiter sound of its own (no such
// node in the graphs, work/audit_audio/graphs/dump): its limiter is the engine's sound cut and
// resumed, the engine family, not on a car's coils.
// Local change (08/12/2026, Tazz: « on definis le max qu'elle peuve atteindre genre 0.75 », the pops
// alone, « Coupées à 0,75 »): the pops' sound (the limiter family after its gain, on the coils'
// scale where 1 is the pad's full scale, the Bluetooth report's 8 bits) cut at this level, each
// sample at most +-this, before the sum and the game's stages; the other families untouched. Tazz's
// value, read at each tick; 0: not cut (as before). 0.5 since 08/12/2026 22:00 (Tazz: « mettre 0.5 pour
// ca : coil_pop_ceiling »; before 0.75).
REXCVAR_DEFINE_DOUBLE(pgr4_haptics_coil_pop_ceiling, 0.5, "PGR4",
                      "Haptics, a DualSense: the coils' exhaust pops cut at this level (1: the pad's "
                      "full scale); 0: not cut");
// Local addition (08/12/2026 22:00, Tazz: « motor_road_scale c'est possible que tu ajoutes le même
// réglage pour la dualsense a 0.5 de base ? »): the DualSense's own setting (no setting shared with
// the Xbox profile): the roads' rolling sounds (the same as pgr4_haptics_motor_road: each wheel's
// Asphalt_, Concrete_, Tarmac_, Sandy_, Snow_, MetalPlate_ and Spray_Road_Sound) into the coils x this,
// the other wheel sounds untouched. Read at each tick (pgr4_csp::SetCoilRoadScale); 1: as before.
// 0.75 since 08/12/2026 22:27 (Tazz: « motor_road_scale a 0.75 pour la dualsense »).
REXCVAR_DEFINE_DOUBLE(pgr4_haptics_coil_road_scale, 0.75, "PGR4",
                      "Haptics, a DualSense: the roads' rolling sounds in the coils x this (0 to 1; 1: "
                      "the game's sound as it is)");
// Local addition (10/12/2026, Tazz: « sans toucher à la config actuelle, tu en fais une nouvelle config
// avec une clé dans le toml pour l'activer »): a DualSense's coils, a wheel's skid and rolling sounds on
// its own side's coil as Custom Shaders Patch 0.3.1 sends them (pgr4_csp::SetCoilWheelSides, the
// game's wheels 0, 2 left and 1, 3 right); every other sound on both. Off by default (his ask: a key
// to turn it on); off: the coils as before. Read at each tick.
// Local addition (10/12/2026, Tazz: « ok prépare la piste 1 », a key off by default): a DualSense our
// haptics drive gets its body's levels without the game's gear change (the mixer's [3] and its
// fall, about 1.4 s at 0.3 x 0.9 a pass), the gear felt by its sound in the coils and on R2, as
// Custom Shaders Patch 0.3.1 puts no gear change on a DualSense's motors (OnCarMixerRun). Off: the
// game's levels as they are. Read at each pass of the game's mixer. On by default since 10/12/2026
// 20:45 (Tazz: « nos deux reglage de custom shader activé par defaut »); in no pgr4.toml: no migration.
REXCVAR_DEFINE_BOOL(pgr4_haptics_ds_body_no_gear, true, "PGR4",
                    "Haptics, a DualSense: the game's gear change taken out of the body's vibration (its "
                    "sound in the coils and R2's kick stay); off: the game's levels as they are");
// On by default since 10/12/2026 20:45 (Tazz, the same words); in no pgr4.toml: no migration.
REXCVAR_DEFINE_BOOL(pgr4_haptics_coil_wheel_sides, true, "PGR4",
                    "Haptics, a DualSense in a car: each wheel's skid and rolling sounds on its own side's "
                    "coil (left wheels left, right wheels right), the other sounds on both (a bike's on "
                    "both); off: all on both");
// Local addition (06/12/2026 21:50, Tazz: « tu mets tout en place direct »; his choices: the
// pressed pedal, the knocks as a sudden hardening). A car's slide from the game's own tyre marks:
// each wheel's update of its effects and tracks (sub_8243FC38, the wheel object r3) is hooked
// (OnWheelTracks); the mark (0-1) is how much rubber the game lays for that slide, the car's its
// wheels' largest, on the format's 8 steps, its rate the tyre's turn on the road, |v| / (2 pi r) (r =
// tyreDiameter / 2). The wheel's vehicle -> the pad's car: sub_82437AA8's list 0x82AAAFE0 (count
// 0x82AAB008, at most 10) and its physics *(*(0x82A84478) + 8 i + 4) (the car the dashboard reads |v|
// from).
// Tazz (08/12/2026, « sous la pluie ou la neige y'a plus de trace de pneu », « tu fais toi même la
// formule en amont pour que trace ou non ca fasse pareil »): in rain and on ice the game lays no
// slide mark (the 10:41-10:50 probe: Storm 1 step with a mark for 2634 with the rear past its grip,
// Icy 0 for 2979), its event set for a wet or icy wheel having none. The mark is then the game's
// own formula taken upstream of the track, the same in any weather: the wheel's SlideFactor as
// sub_8243FC38 makes it (the physics wheel sub_82445480(vehicle + 736, index) +92 x 0x82AABE7C,
// bounded by 0x82258A24 then 0x82258A0C), 0 while the physics wheel's +109 is down (as the game
// zeroes its tracks' alpha), through the game's SlideFactor curve read from its own event tables at
// every wheel update, as sub_8243FC38 finds the track's (08/12/2026, Tazz: « tu mets en place pour
// que ca marche direct », no laid track needed first): 0x82B58478 +848 + 4 x surface the wheel's
// track type, +836 the types, [type][variant + 7] its set (under the type's +24), the type's sets at
// +20 (12 bytes each: events at +4, their count at +8, 8 bytes an event); an event's definition
// through its handle, its trigger at +28 (1 SlideFactor), its keys at +32 (16 bytes: x, y, +8, +12),
// their count at +36, each key built as sub_8285F250 does (x, y, tan(+8 x 0x8215E060) x 0x82258A50,
// the same of +12; sub_8285F080 drops a key whose x is not past the last one's). The largest of the
// set's SlideFactor curves, as the largest of its laid tracks was read. A wet or icy set with no
// SlideFactor event: the first of its type's sets that has one, else of another surface's type.
// Evaluated as sub_8285F1A8 does (the key by sub_8285EE20's halving, sub_8285EE70's cubic Bezier:
// P0 = y0, P1 = y0 + t0 x dx, P2 = y1 - t1 x dx, P3 = y1, its weights from the game's constants
// 0x8200139C, 0x820011B8, 0x82160028). No track's alpha, no ramp: the curve's value at the step,
// as the marks were read.
// Local change (06/12/2026 23:55, Tazz after his test: « le dérapage on va le mettre que dans la
// gâchette de droite et sur la gauche mettre l'abs »): the slide on R2 alone.
// Local change (08/12/2026 14:20, Tazz after his test with pgr4_haptics_l2_abs_soft off: « il faut
// qu'on la sente plus, là j'ai jamais senti la moindre vibration, fais-moi un truc réglable à chaud »;
// the 14:10-14:11 probe: the ABS's cut up to 0.12-0.47, L2 at 1-4 of 8, mostly 1-2). A DualSense, a
// car: L2's vibration for the ABS is min(1, the ABS's cut x this),
// on the format's 8 steps; its frequency stays the wheel's road turn. 1 by default: as before. Tazz's
// own value, through set.txt; read at each physics step. The lock-up's slide and the Xbox pad's
// lock (pgr4_haptics_xbox_lock_abs) are not touched.
// Default (08/12/2026 15:50, Tazz on the DualSense after his race: « parfait », then « Pétarades sur la
// gâchette droite tu remets à 5, le reste c'est bon »): his hot values of 15:34-15:45 as the defaults.
// The key is in no pgr4.toml, menu or launcher (no migration).
REXCVAR_DEFINE_DOUBLE(pgr4_haptics_l2_abs_vib_scale, 4.0, "PGR4",
                      "Haptics, a DualSense, a car: L2's ABS vibration = the ABS's cut x this (1: as it is)");
// Local change (08/12/2026 18:25, Tazz: "on va limiter le max de l'abs a 6 et pas 8 pour la
// dualsense"). A DualSense, a car: the ABS's share of L2's vibration
// (the cut x pgr4_haptics_l2_abs_vib_scale) is held to this many of the format's 8 steps; the
// sliding braked wheel's (lock_z) is not touched, nor the Xbox pad. 8: as before. Read at each
// physics step. 18:59 at 4 (Tazz: "ok tu vas le passé a 4 alors !"), then back to 6 with the
// lock-up's own (Tazz: "les deux a 6 du coup").
REXCVAR_DEFINE_INT32(pgr4_haptics_l2_abs_vib_top, 6, "PGR4",
                     "Haptics, a DualSense, a car: the ABS's L2 vibration at most this many of 8 steps (8: "
                     "as before)");
// Local change (08/12/2026 about 19:02, Tazz: "les deux a 6 du coup", after the 18:57 test: the sliding
// braked wheel's vibration up to 1.06, 8 of 8, over the ABS's 6). A DualSense, a car: the sliding
// braked wheel's share of L2's vibration (lock_z, its WheelZSlide) held to this many of the format's
// 8 steps; the bike's L2 and the Xbox pad's
// (lock_xb) not touched. 8: as before. Read at each physics step.
REXCVAR_DEFINE_INT32(pgr4_haptics_l2_lock_vib_top, 6, "PGR4",
                     "Haptics, a DualSense, a car: the sliding braked wheel's L2 vibration at most "
                     "this many of 8 steps (8: as before)");
// Local change (07/12/2026, Tazz's choices after his test: the limiter « Vibre au rythme des
// coupures », the gear change « R2 durcit, comme le jeu », the slide on R2 « R2 cède »; a bike: « t'es
// sûr que ça a une logique sur moto de faire pareil que les voitures », then « Seulement pendant la
// coupure »). Cars only, the three below; a bike keeps R2 vibrating while its cut flag is up.
// - pgr4_haptics_r2_limiter_rhythm: the car's limiter on R2 for as long as its cuts follow one
//   another, at their own rate. The cut flag (car +0xA90, sub_822DE7F0) rises over revLimit and falls
//   under revLimit x powerCutFraction; with the throttle held the engine climbs back to the next cut.
//   A run of cuts starts at a limiter rise (the engine over the resume speed) and ends when the
//   engine's speed falls in a step whose flag was down at its start and end (the engine's demand
//   given back, yet slowing: no climb to another cut). The rate: one cut per the steps between the
//   run's last two rises, 1 / (steps x 1/60 s); the run's first cut, before a second, at the engine's
//   rotation as before.
// - pgr4_haptics_r2_gear_kick: a gear change hardens R2 as the game kicks its motors. The car's
//   gearbox (sub_822DDBE8 up, sub_822DE150 down) calls sub_822DEEE8(gearChangeImpulse params +0x1E4,
//   the mixer state car +0x32C): [3] = max([3], impulse x 0.0001 (0x82258A40)), 0.3 for all 115 cars
//   (work/vehicledata/audit_vibrations_par_voiture.md); sub_822DEF08 adds [3] to both motors as it
//   is, clamps them to 1, and multiplies [3] by gearChangeFalloff (+0x1E8, 0.9) each pass (30 a
//   second of game time, pgr4_hooks.cpp MixerHook). R2's resistance at each zone: its own (the power
//   demand's shape) + [3] (car +0x338), as the game adds it, on the format's 8 steps. Over R2's
//   limiter and spin; under a knock. A bike: no gear kick (its mixer's [3], bike +0xDCC, is
//   written only by its reset, 0x822F4D1C, and its own fall; the probe reports it).
// Local change (07/12/2026, Tazz: « Garde les deux »): each exhaust pop hardens R2 for as long as
// its sound plays, the limiter's vibration kept between pops. The pops are only in the car's (or
// bike's) sound graph (Audi_RS4.txt #0AB-#0C5: Pop_L/RTimer -> Pop_L/RScript -> Pop_L/RSound, one
// of 6 waves, into ExhaustPop_L/RMixer at Random 0.5-1 x PopVolumeRPMModifier); the game's pad
// mixer (sub_822DEF08) reads none of them. The coils' tap reads those mixers' output, x the game's
// mix gain to the dry output (pgr4_haptics_csp.cpp, family limiter); its largest |sample| in each
// render, over FilterLimiter's knee 0.5 (the game's clean ceiling, the coils' full scale), x
// pgr4_haptics_r2_pop_level's steps, is the kick, on the format's 8 steps (Level). It takes the gear
// kick's place: over the limiter's vibration, spin and grip; with a gear kick, the larger of the two.
// Needs the coils' sound (a DualSense, USB or Bluetooth).
REXCVAR_DEFINE_INT32(pgr4_haptics_r2_pop_level, 5, "PGR4",
                     "Haptics, a DualSense: an exhaust pop's kick on R2 at the game's clean ceiling (0.5), in steps "
                     "of 8 (0: none)");
// - pgr4_haptics_r2_slide_soft: with the throttle pressed, the tyre marks' slide softens R2 instead
//   of vibrating it: each zone's resistance x (1 - the mark), the mark (0-1) the game's SlideFactor
//   curve (pgr4_haptics_slide).
// Local change (07/12/2026, Tazz: the bike's throttle grip « était trop dure », then his value
// « 4 crans »): the game gives a throttle grip no force; R2's straight line on a bike (its throttle
// to its engine as it is) tops out at this many of the format's 8 steps (0: free). Read at each step.
// Then (08/12/2026 11:37, Tazz: « passe a 3 en moto »): 3; then tried at 2 in his race and kept (11:47,
// « 2 accelerrateur et 3 frein »): 2.
REXCVAR_DEFINE_INT32(pgr4_haptics_bike_r2_top, 2, "PGR4",
                     "Haptics, a bike: R2's resistance at the end of its travel, in steps of 8 "
                     "(a straight line from 0; 0 free, 8 the former full)");
// Local change (07/12/2026, Tazz: a car's triggers too hard, 7-8 steps of 8 at the end of their
// travel « contre 4 à 6 dans les dépôts étudiés »). The game gives its brake torque and its power
// demand no trigger force; their full went to the format's top (8). It now goes to this many steps,
// the shape along the travel still the game's (scaled), by default the recompiled racing port's
// tops: its brake held to 6 and its throttle to 5 (its ps5_feedback.h:47). 8: as
// before. Read at each step. Then (08/12/2026, Tazz: « en voiture tu passe 6 a 5 et 5 a 4 pour la
// resistance normal »): his values, L2 5 and R2 4. These keys are in no pgr4.toml (no migration).
// Default (08/12/2026 15:50, Tazz on the DualSense after his race: « parfait », then « Pétarades sur la
// gâchette droite tu remets à 5, le reste c'est bon »): his hot values of 15:34-15:45 as the defaults.
// The key is in no pgr4.toml, menu or launcher (no migration).
REXCVAR_DEFINE_INT32(pgr4_haptics_l2_top, 2, "PGR4",
                     "Haptics, a car: L2's resistance at the game's full brake torque, in steps of "
                     "8 (0 free, 8 the former full)");
REXCVAR_DEFINE_INT32(pgr4_haptics_r2_top, 4, "PGR4",
                     "Haptics, a car: R2's resistance at the game's full power demand, in steps of "
                     "8 (0 free, 8 the former full)");
// Local change (07/12/2026, Tazz: « L2 à 4 comme moto gp pour les motos »): a bike's L2, its front
// brake's straight line, tops out at this many steps, by default the recompiled bike port's left
// trigger strength 4 (its adaptive_triggers.cpp:21, dualsense_lt_strength). 8: as before. Read at
// each step. Then (08/12/2026 11:47, Tazz after trying it in his race: « 2 accelerrateur et 3 frein »): 3.
REXCVAR_DEFINE_INT32(pgr4_haptics_bike_l2_top, 3, "PGR4",
                     "Haptics, a bike: L2's resistance at the end of its travel, in steps of 8 (a "
                     "straight line from 0; 0 free, 8 the former full)");
// Local change (08/12/2026 17:09, Tazz: « on va créer 3 profils dualsenses effect a la place de ON,
// equilibré / confort / dur, ou on va definir des dureté differente sur le frein et
// l'accélérateur, equilibré sera notre profil actuelle »; his values: COMFORT a car's brake 1 and
// throttle 2, a bike's brake 2 and throttle 1; STRONG « +1 cran partout »): the DUALSENSE EFFECTS
// profile (pgr4_rumble_ds_preset: 0 BALANCED, 1 COMFORT, 2 STRONG) picks the triggers' tops.
// BALANCED: the four keys above as they are; COMFORT and STRONG: their own four. Nothing else
// changes with the profile. Read at each step.
// COMFORT is shown LIGHT since 17:35 (Tazz: « dur / équilbré / léger / off »); its keys keep their names.
REXCVAR_DEFINE_INT32(pgr4_haptics_comfort_l2_top, 1, "PGR4",
                     "Haptics, DUALSENSE EFFECTS COMFORT: a car's L2 top, in steps of 8");
REXCVAR_DEFINE_INT32(pgr4_haptics_comfort_r2_top, 2, "PGR4",
                     "Haptics, DUALSENSE EFFECTS COMFORT: a car's R2 top, in steps of 8");
REXCVAR_DEFINE_INT32(pgr4_haptics_comfort_bike_l2_top, 2, "PGR4",
                     "Haptics, DUALSENSE EFFECTS COMFORT: a bike's L2 top, in steps of 8");
REXCVAR_DEFINE_INT32(pgr4_haptics_comfort_bike_r2_top, 1, "PGR4",
                     "Haptics, DUALSENSE EFFECTS COMFORT: a bike's R2 top, in steps of 8");
REXCVAR_DEFINE_INT32(pgr4_haptics_strong_l2_top, 3, "PGR4",
                     "Haptics, DUALSENSE EFFECTS STRONG: a car's L2 top, in steps of 8");
REXCVAR_DEFINE_INT32(pgr4_haptics_strong_r2_top, 5, "PGR4",
                     "Haptics, DUALSENSE EFFECTS STRONG: a car's R2 top, in steps of 8");
REXCVAR_DEFINE_INT32(pgr4_haptics_strong_bike_l2_top, 4, "PGR4",
                     "Haptics, DUALSENSE EFFECTS STRONG: a bike's L2 top, in steps of 8");
REXCVAR_DEFINE_INT32(pgr4_haptics_strong_bike_r2_top, 3, "PGR4",
                     "Haptics, DUALSENSE EFFECTS STRONG: a bike's R2 top, in steps of 8");
// Local change (07/12/2026, the 00:33 test, work/run_0712_abs.log: a bike's cut flag also rises at
// each gear change (one rise, 6 steps) and its mixer's gear slot rises then; Tazz: the bike's R2 at
// the limiter « Seulement pendant la coupure », its gear kick « Oui, comme le jeu »).
// - pgr4_haptics_bike_limiter_only: a bike's R2 vibrates only for the limiter's cuts: a rise with
//   the engine at limiterRPM (+0x15C) or over and the gear (its gearbox vehicle +3152, +12) held,
//   and while the gear holds.
// - pgr4_haptics_bike_gear_kick: a bike's gear change hardens R2 as its mixer (sub_822F79D8, the
//   state's [3] at bike +0xDC0 + 12) kicks its motors: k = [3] x the rumble block's +0x2A8, kept in
//   0-1 ([3] first times +0x2A0 each pass); the light motor gets k x (1 - +0x2A4), the heavy k x
//   +0x2A4, each combined as a + b - a b. R2's zones: Comb(its shape, k x max(+0x2A4, 1 - +0x2A4)),
//   the share on the stronger motor, as a car's knock.
// Local change (07/12/2026, Tazz: « pour les motos on ressent pas du tout les surfaces », his choice
// « Son du moteur dosé par le jeu »; the 00:39 probe: on a bike the coils' engine family at RMS
// 2.0-2.5 against the wheels' 0.26-0.32, their sum past FilterLimiter's knee in 75-85 % of the
// blocks, the surfaces drowned). The bike mixer (sub_822F79D8, its source 2) doses its engine
// through the motors as clamp(((1 - clutch (vehicle +0xC60) x +0x274) x rpm / limiterRPM (+0x15C) -
// +0x268) x +0x26C, 0, 1) (0 and 1 at 0x82258A0C and 0x82258A24), the throttle not read. The coils'
// engine family gets that share of its gain.
// Local change (08/12/2026 11:30, Tazz: « la couche moteur à moto, on peux la reduire ? », then
// « oui ajoute-le à 0,5 », then in his race at 11:32 « 0.25 », at 11:40 « 0.15 par defaut »): his own scale on a bike's engine in a DualSense's coils, after the bike
// mixer's dosing (pgr4_haptics_bike_coil_engine_mix). Not from the game: his value, read at every
// tick so it can be tried in a race through set.txt. The wheels, bodywork, skid, crash and gear
// families, the triggers, the cars and the Xbox profile are not touched (the coils are a
// DualSense's alone). 1: as before.
REXCVAR_DEFINE_DOUBLE(pgr4_haptics_bike_coil_engine_scale, 0.15, "PGR4",
                      "Haptics, a DualSense on a bike: the engine in the coils times this (Tazz's "
                      "choice, 0.15), after the game's dosing; 1: as before");
// Tazz (08/12/2026, « fait en sorte qu'on puisse l'ajuster avec nos trace de pneus a chaud »): the
// tyre mark's weight in R2's slide softening, R2 x (1 - min(1, mark x this)), read at each tick
// (set.txt); named after DualSense Gamepad Assist's release pulses it was first made for (turned down
// on 08/12/2026 09:30, « mais moi je veux que la gachette se ramollisse »). 1: the mark as it is; 2
// Tazz's choice for the pulses (09:20, « remets le poids a 2 »); 3 since the softening took it
// (08/12/2026 09:45, after 2, 4 and 3: « 3 c'est parfait ! »). In no pgr4.toml: no migration.
REXCVAR_DEFINE_DOUBLE(pgr4_haptics_r2_slide_pulse_mark_scale, 3.0, "PGR4",
                      "Haptics, a car: the tyre mark's weight in R2's slide softening, R2 x (1 - min(1, "
                      "mark x this)) (1: as it is)");
// pgr4_haptics_r2_slide_pulse_first (08/12/2026 09:15, Tazz: « Oui, à-coups d'abord », for the pulses
// then, since 09:30, the softening alike): while a mark softens R2 with the throttle pressed, it takes
// R2 before the wheelspin's and the rear grip's vibrations; the limiter and the kicks keep their places.
// Tazz (08/12/2026 09:30, « mais moi je veux que la gachette se ramollisse »; the softening R2 x (1 -
// mark) lost 0-1 step, the marks under 0.15 most of the time): the softening with the same mark
// weight as the pulses (pgr4_haptics_r2_slide_pulse_mark_scale, read at each tick), R2 x (1 - min(1,
// mark x weight)); at 2, a mark of 0.25 halves R2, 0.5 frees it. Softened to free (every zone at step
// 0), R2 stays free, no vibration (Tazz, 08/12/2026 10:40: « desactive les vibrations quand elle devient
// molle »).
// Tazz (08/12/2026 10:40, « que ca fasse tjs 4/3/2/1/0 », « pour pas que ca crée des a coup »; his
// choices: one step per physics step, both ways): the slide's softening reaches R2 one step of the
// format's 8 at a time, at most one a physics step of game time (kStep, 1/60 s; the step counter
// the capture runs on, StepNow), down as the mark rises and back up as it falls, so 4 -> 0 takes 4
// steps (67 ms of game time) and never jumps; game time, so the same at any frame rate, and held
// while the game is paused. Only the softening's depth is stepped: R2's own shape and the gear/pop
// kicks go at once. Settled (the depth reached), R2 is exactly as without it.
// Tazz (08/12/2026 14:25, « mets aussi le fait qu'on puisse choisir si on veut le dérapage graduel en
// descente et en montée »): one choice each way, both on by default (as before). Down: R2 softening
// as the slide grows (4 -> 3 -> 2 -> 1 -> 0); up: R2 firming back as it fades (0 -> 1 -> ... -> 4).
// Off on one way: that way the softening's level at once. Read at each tick.
// Default (08/12/2026 15:50, Tazz on the DualSense after his race: « parfait », then « Pétarades sur la
// gâchette droite tu remets à 5, le reste c'est bon »): his hot values of 15:34-15:45 as the defaults.
// The key is in no pgr4.toml, menu or launcher (no migration).
REXCVAR_DEFINE_BOOL(pgr4_haptics_r2_slide_soft_steps_up, false, "PGR4",
                    "Haptics, a car: R2 firming back after a slide goes one step at a time, at most one a "
                    "physics step (1/60 s of game time); off: at once");
// Local change (07/12/2026, Tazz: drifts felt only with the handbrake, then « oui on test » to R2
// vibrating past the rear tyres' grip). The 03:03 probe (work/run_0712_slide.log): with the rear
// past its grip, the tyre marks at 0 in 21 % of the steps (no mark under about twice the limit) and
// R2 losing no step in 229 throttle steps. The rear's grip as the game measures it: a rear wheel's
// lateral slide over its tyre's limit, x = |WheelXSlide (+0xE4)| / (transTyreSlipScale +0x5C x
// tyreSlip +0x54), where the force feedback's chatter turns (sub_822E2880: x under 1 grips, from 1
// it falls away). While a rear wheel's x is 1 or more with the throttle pressed, R2 vibrates at the
// tyre's turn on the road, |v| / (2 pi r) (as the marks did), after the limiter, the wheelspin and
// the gear kick, before the marks' softening. Its strength is not the game's: in steps of 8, read
// at each tick; by default the recompiled racing port's R2 vibration top, its zones' strengths held
// to 5 (its ps5_feedback.h:39-47, the throttle's 0x26).
// By the tyre marks (07/12/2026, Tazz « sur les traces », after the Audi_RS4 vibrating in mild turns
// at full throttle with the game's flag up: slide 1.1-1.8, no mark, its skid sound faint, its pad
// mixer's rear slide 0.000-0.003; real slides 2.3-8.2, marks 0.43-1.00): R2 vibrates while the rear
// wheels lay a mark, its strength the rear's largest mark (the game's SlideFactor curve, 0-1) x
// pgr4_haptics_r2_grip_level of 8 (Level(mark x Top(level))).
REXCVAR_DEFINE_INT32(pgr4_haptics_r2_grip_level, 5, "PGR4",
                     "Haptics, a car: pgr4_haptics_r2_grip's strength, in steps of 8 (0 none)");
// The rev limiter's R2 vibration strength: the game's limiter is a flag (cutting or not), with no
// strength of its own; Tazz's choice (07/12/2026): 6 of 8 (it was 8), then « réduis encore » at
// 04:17: 5. Read at each tick.
REXCVAR_DEFINE_INT32(pgr4_haptics_r2_limiter_level, 5, "PGR4",
                     "Haptics, a DualSense: R2's vibration strength at the rev limiter, in steps of 8 (0 none)");
// The car's knock (the mixer state's [2], car +0x334) hardens both triggers at once: the share the
// game's pad mixer adds of it to its stronger motor (sub_822DEF08: [2] x CollisionScale
// (0x82A81870) x min(c2 - CollisionBalance (0x82A818A4), c1) to the heavy one, x (balance - c1 if
// over 0, else c0) to the light one; c0, c1, c2 at 0x82258A0C, 0x82258A24, 0x821B5D88), as a
// resistance over the whole travel on the format's 8 steps, over every other trigger effect, while
// it is at a step or more; it falls as the game lets it fall ([2] x CollisionFallOff each pass).
// Local change (07/12/2026, Tazz: « il faudrait aussi que rouler sur les vibreurs fasse vibrer les
// gâchettes en plus des moteurs (voiture et motos) »). The game's own rumble strip on the motors, in an
// Xbox or other pad's impulse triggers (its strength the share on the stronger motor):
// - a car (sub_822DEF08, read in full): while a wheel's code (+0x114 & 0x1F) is 6, out of a pulse
//   its phase [7] (car +0x348) grows by |v| x SpeedScale (0x82A81A68) each pass and over
//   TotalLength (0x82A81AD0) a pulse starts ([5], car +0x340), lasting OnLength (0x82A81A9C)
//   passes; during it the heavy motor gets Scale (0x82A81A34) x min(c2 - LRBalance (0x82A81B04),
//   c1), the light one Scale x (LRBalance - c1 if over 0, else c0), c0 c1 c2 the knock's. The
//   triggers read the pulse flag [5] while a wheel is on a strip, as the mixer adds it only then:
//   the flag stays up when the wheels leave the strip (until 07/12/2026 01:30 the triggers read
//   the flag alone and stayed hard after a strip, the 01:17 test).
// - a bike (sub_822F79D8, its source 3, read in its machine code: Ghidra stops there): for each
//   wheel on the ground (+428) whose surface (+420, a u32) is 6 or 17, a = clamp((+0x27C x |v| x
//   sin((n - 1) x 1/60 (0x82001170) / +0x290 x |v|) - +0x284) x +0x288, 0, 1) (sin: sub_828D84C8;
//   n the physics step counter 0x82A17644; |v| the vehicle's velocity +464 as a vector), the light
//   motor a x +0x28C, the heavy a x (1 - +0x28C), each combined as a + b - a b; only while
//   singleEffect (+0x2C4) is 3 or -1. The triggers: the stronger motor's share.
// Tazz (08/12/2026 10:05, « on est censé avoir deux profils complètement distincts », « un pour les
// dualsense et un pour les manettes xbox ou autre »): pgr4_haptics_kerb is the profile of a pad that
// is not a DualSense (its impulse triggers); a DualSense's triggers never get the strips (10:03, « non
// plus de vibreurs qui durcisse la manette !!! »).

// pgr4_hooks.cpp: the menus' DUALSENSE EFFECTS preset (0 BALANCED, 1 COMFORT, 2 STRONG).
REXCVAR_DECLARE(int32_t, pgr4_rumble_ds_preset);
// pgr4_hooks.cpp: the menus' DUALSENSE EFFECTS, ON (true) or OFF (false), set by the row at once.
REXCVAR_DECLARE(bool, pgr4_rumble_pad_dualsense);
// Local change (08/12/2026 15:57, Tazz: « remettre le menu dualsense effect sur on ou off, on de base et
// sur off il coupe tout les effets lié a l'adapattif », « et sur off il passe aussi comme pour xbox sur
// 30 fps ( laisse moi pouvoir tester a chaud ) »). With DUALSENSE EFFECTS OFF:
// pgr4_haptics_ds_off_free_triggers: the adaptive triggers' report is the free one (Release(), the
// one sent as the pad is handed back), so no trigger effect at all; the coils and the pad's motors go
// on as they are. No impulse levels on them either (08/12/2026 17:09: « non bah a off pas de vibration
// tant pis »).
// pgr4_haptics_ds_off_pace: the pace the DualSense is sent at with DUALSENSE EFFECTS OFF, in place of
// pgr4_haptics_ds_pace: 30 the game's XInputSetState calls (the pace an Xbox pad gets,
// pgr4_haptics_xbox_game_pace), 60 the game's physics steps, any other value as pgr4_haptics_ds_pace.
// Read at each tick, the menu's row too.
REXCVAR_DEFINE_INT32(pgr4_haptics_ds_off_pace, 30, "PGR4",
                     "Haptics, a DualSense with DUALSENSE EFFECTS OFF: its pace (30 the game's XInputSetState "
                     "calls as an Xbox pad, 60 the game's physics steps, else pgr4_haptics_ds_pace)");
namespace pgr4_haptics {
namespace {
// The DualSense's pace this tick: pgr4_haptics_ds_pace, or with DUALSENSE EFFECTS OFF
// pgr4_haptics_ds_off_pace when it is 30 or 60.
int32_t DsPace() {
  if (!REXCVAR_GET(pgr4_rumble_pad_dualsense)) {
    const int32_t off = REXCVAR_GET(pgr4_haptics_ds_off_pace);
    if (off == 30 || off == 60) return off;
  }
  return REXCVAR_GET(pgr4_haptics_ds_pace);
}
// The DUALSENSE EFFECTS profile this tick (pgr4_rumble_ds_preset: 0 BALANCED, 1 COMFORT, 2 STRONG).
int32_t DsProfile() { return std::clamp<int32_t>(REXCVAR_GET(pgr4_rumble_ds_preset), 0, 2); }
// A trigger's resistance top in steps of 8 (0-8) for the menu's profile (pgr4_haptics_ds_profile_tops):
// bike or car, L2 or R2.
int32_t TopSteps(bool bike, bool r2) {
  const int32_t p = DsProfile();
  int32_t v;
  if (p == 1)
    v = bike ? (r2 ? REXCVAR_GET(pgr4_haptics_comfort_bike_r2_top) : REXCVAR_GET(pgr4_haptics_comfort_bike_l2_top))
             : (r2 ? REXCVAR_GET(pgr4_haptics_comfort_r2_top) : REXCVAR_GET(pgr4_haptics_comfort_l2_top));
  else if (p == 2)
    v = bike ? (r2 ? REXCVAR_GET(pgr4_haptics_strong_bike_r2_top) : REXCVAR_GET(pgr4_haptics_strong_bike_l2_top))
             : (r2 ? REXCVAR_GET(pgr4_haptics_strong_r2_top) : REXCVAR_GET(pgr4_haptics_strong_l2_top));
  else
    v = bike ? (r2 ? REXCVAR_GET(pgr4_haptics_bike_r2_top) : REXCVAR_GET(pgr4_haptics_bike_l2_top))
             : (r2 ? REXCVAR_GET(pgr4_haptics_r2_top) : REXCVAR_GET(pgr4_haptics_l2_top));
  return std::clamp<int32_t>(v, 0, 8);
}

// ---- Guest memory ----
const uint8_t* G(const uint8_t* base, uint32_t a) {
  return base + a + (a >= 0xE0000000u ? 0x1000u : 0u);
}
uint32_t U32(const uint8_t* p) {
  return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3];
}
float F32(const uint8_t* p) {
  const uint32_t u = U32(p);
  float f;
  std::memcpy(&f, &u, 4);
  return f;
}
float Fin(float v) { return std::isfinite(v) ? v : 0.0f; }
float Unit(float v) { return std::isfinite(v) ? std::clamp(v, 0.0f, 1.0f) : 0.0f; }
// The game's mixer's combination of two sources (D:822def08, D:822f79d8).
float Comb(float a, float b) { return Unit(a + b - a * b); }
// A guest pointer worth reading: not null (its first 64 KB never mapped) and under the top 256 MB.
bool Guest(uint32_t a) { return a >= 0x10000u && a < 0xF0000000u; }
int32_t StepNow(const uint8_t* base) { return int32_t(U32(base + 0x82A17644)); }
double Now() {
  return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
constexpr double kStep = 1.0 / 60.0;  // a physics step of game time
constexpr float kTwoPi = 6.28318530718f;

// ---- The DualSense's effect report (47 bytes, SDL's DS5EffectsState without its report id) ----
// Byte 0 0x0C: both triggers' effects valid; R2 at 10-20, L2 at 21-31. A trigger's 11 bytes: its
// mode; 0x21 (resistance by zone) and 0x26 (vibration by zone): the zones' mask (10 bits, bytes
// 1-2), their strengths 1-8 (3 bits a zone, value - 1, bytes 3-6), 0x26 its frequency in Hz (byte
// 9, 1-255); 0x05: free.
constexpr uint32_t kReport = 47;
constexpr int kR2 = 10, kL2 = 21;
using Report = std::array<uint8_t, kReport>;
void Zones(uint8_t* t, uint8_t mode, const uint8_t* level, uint8_t hz) {
  std::memset(t, 0, 11);
  uint16_t mask = 0;
  uint32_t bits = 0;
  for (unsigned z = 0; z < 10; ++z) {
    if (!level[z]) continue;
    mask |= uint16_t(1u << z);
    bits |= (std::min<unsigned>(level[z], 8u) - 1u) << (3 * z);
  }
  if (!mask) {
    t[0] = 0x05;
    return;
  }
  t[0] = mode;
  t[1] = uint8_t(mask);
  t[2] = uint8_t(mask >> 8);
  for (unsigned i = 0; i < 4; ++i) t[3 + i] = uint8_t(bits >> (8 * i));
  if (mode == 0x26) t[9] = hz;
}
// A vibration over the whole travel: a strength 0-1 on the format's 8 steps, a frequency in Hz.
uint8_t Level(float s) { return uint8_t(std::clamp<long>(std::lround(8.0 * Unit(s)), 0, 8)); }
// A resistance's top (pgr4_haptics_l2_top, pgr4_haptics_r2_top) as a share of the format's 8 steps.
float Top(int32_t steps) { return float(std::clamp<int32_t>(steps, 0, 8)) / 8.0f; }
uint8_t Hz(float f) {
  return uint8_t(std::clamp<long>(std::isfinite(f) ? std::lround(f) : 1, 1, 255));
}
void Vibrate(uint8_t* t, uint8_t level, uint8_t hz) {
  uint8_t all[10];
  std::fill(std::begin(all), std::end(all), level);
  Zones(t, 0x26, all, hz);
}
const Report& Release() {
  static const Report r = [] {
    Report p{};
    p[0] = 0x0c;
    p[kR2] = 0x05;
    p[kL2] = 0x05;
    return p;
  }();
  return r;
}

// ---- The game's constants (read from the game's image once) ----
struct Consts {
  bool read = false;
  float min_b2 = 0, max_torque = 0;  // 0x82258A4C, 0x82002B24 (sub_822E63C0)
  float rpm_to_rad = 0;              // 0x82002040 (sub_822DE7F0)
  float rad_to_rpm = 0;              // 0x8200203C (the branch's revs)
  float chatter_c = 0, chatter_scale = 0;  // 0x8200109C, 0x82A81F5C (sub_822E2880)
  float slide_power = 0;                   // 0x82A81BF8 (the car mixer's rear slide)
  float mix_c0 = 0, mix_c1 = 0, mix_c2 = 0;  // 0x82258A0C, 0x82258A24, 0x821B5D88 (the knock's shares)
};
// The force feedback wheel's tunables (Wheel.DrivingEffects.*), read live (sub_822E2880).
float RoughScale(const uint8_t* b) { return F32(G(b, 0x82A81FF8)); }   // RoughGroundOscillationScale
float StripScale(const uint8_t* b) { return F32(G(b, 0x82A81FC4)); }   // RumbleStripOscillationScale
float SpringScale(const uint8_t* b) { return F32(G(b, 0x82A82060)); }  // SuspensionOscillationScale
float FeedbackSpeed(const uint8_t* b) { return F32(G(b, 0x82A81F28)); }  // FeedbackSpeed
float ChatterPeriod(const uint8_t* b) { return F32(G(b, 0x82A81F90)); }  // ChatterPeriod
float StripPeriod(const uint8_t* b) { return F32(G(b, 0x82A8202C)); }  // RumbleStripOscillationPeriod
int32_t OscMagnitude(const uint8_t* b) { return int32_t(U32(G(b, 0x82A92734))); }  // 255
int32_t OscPeriod(const uint8_t* b) { return int32_t(U32(G(b, 0x82A92768))); }     // 300
float CollisionFallOff(const uint8_t* b) { return F32(G(b, 0x82A8183C)); }  // the knock's 0.5
float CollisionScale(const uint8_t* b) { return F32(G(b, 0x82A81870)); }    // the knock's 5
float CollisionBalance(const uint8_t* b) { return F32(G(b, 0x82A818A4)); }  // its balance, 1
float KerbScale(const uint8_t* b) { return F32(G(b, 0x82A81A34)); }    // the strip pulse's 5
float KerbBalance(const uint8_t* b) { return F32(G(b, 0x82A81B04)); }  // its LRBalance, 2
// The car mixer's passes a second of game time (the console's 30 images a second;
// docs/haptique_v2_donnees_jeu.md 2.7: « à 30 passes par seconde »).
constexpr double kMixerPasses = 30.0;
// Wheel_Dry.dat's audio block (RAPPORT_GRAPHES.md, Timer: t += blocks x (256 / 48000) x rate).
constexpr double kAudioBlock = 256.0 / 48000.0;
// A PiecewiseLinearFunction with shapeExp 1: linear between its points, constant past its ends
// (RAPPORT_GRAPHES.md, 0x13). Both curves here are even in GroundSpeed.
float MiscWheelSpeedVolume(float gs) {  // #092: (5, 0.1), (50, 1)
  const float a = std::fabs(gs);
  return a <= 5.0f ? 0.1f : a >= 50.0f ? 1.0f : 0.1f + 0.9f * (a - 5.0f) / 45.0f;
}
float PavingStoneSpeedFrequency(float gs) {  // #093: (0, 0), (100, 20)
  return std::min(std::fabs(gs), 100.0f) * 0.2f;
}
Consts g_k;
void ReadConsts(const uint8_t* base) {
  if (g_k.read) return;
  g_k.min_b2 = F32(G(base, 0x82258A4C));
  g_k.max_torque = F32(G(base, 0x82002B24));
  g_k.rpm_to_rad = F32(G(base, 0x82002040));
  g_k.rad_to_rpm = F32(G(base, 0x8200203C));
  g_k.chatter_c = F32(G(base, 0x8200109C));
  g_k.chatter_scale = F32(G(base, 0x82A81F5C));
  g_k.slide_power = F32(G(base, 0x82A81BF8));
  g_k.mix_c0 = F32(G(base, 0x82258A0C));
  g_k.mix_c1 = F32(G(base, 0x82258A24));
  g_k.mix_c2 = F32(G(base, 0x821B5D88));
  g_k.read = true;
  if (g_pgr4_dev.load(std::memory_order_relaxed))
    REXLOG_INFO("PGR4 haptics: the game's constants: brake^2 over {} (0x82258A4C), torque up to {} "
                "(0x82002B24), rpm to rad/s {} (0x82002040), rad/s to rpm {} (0x8200203C), chatter "
                "c {} (0x8200109C) scale {} (0x82A81F5C), slide power {} (0x82A81BF8), the knock's "
                "shares c0 {} (0x82258A0C) c1 {} (0x82258A24) c2 {} (0x821B5D88)",
                g_k.min_b2, g_k.max_torque, g_k.rpm_to_rad, g_k.rad_to_rpm, g_k.chatter_c,
                g_k.chatter_scale, g_k.slide_power, g_k.mix_c0, g_k.mix_c1, g_k.mix_c2);
}

// ---- The game's data, by physics step (under g_mutex) ----
// One call of sub_822E63C0 (a wheel's brake torque) for the pad's car in a step: the force the
// game multiplies by brake^2 (the ABS's when its conditions hold, else the pedal's), the pedal's.
struct BrakeCall {
  float used = 0.0f, pedal = 0.0f;
  bool abs = false;
};
constexpr int kMaxCalls = 32;
struct Link {
  uint32_t vehicle = 0;
  bool bike = false;
  int32_t n = INT32_MIN;  // the step of the mixer's last driving call
};
// What a step leaves for the render thread.
struct Feel {
  bool valid = false;
  uint8_t l2[10] = {};          // the brake's resistance by zone
  float lock = 0, lock_hz = 0;  // L2's vibration
  float lock_xb = 0;  // an Xbox or other pad's lock level (pgr4_haptics_xbox_lock_abs)
  float spin = 0, spin_hz = 0;  // R2's wheelspin
  bool limiter = false;
  float limiter_hz = 0;
  float collision_falloff = 0;  // Rumble.CollisionFallOff (0x82A8183C), the knock's fall a pass
  float limiter_rate = 0;    // the cuts' own rate (Hz), 0 until a run's second cut
  bool limiter_run = false;  // a run of cuts under way
  // An Xbox or other pad's (pgr4_haptics_xbox_bike_limiter_only on a bike; a car's are the same).
  bool limiter_xb = false, limiter_run_xb = false;
  float gear = 0;            // the car mixer's gear kick [3] (car +0x338), 0-1; a bike's share
  bool gear_comb = false;    // a bike's: combined with R2's shape as a + b - a b
  float engine_mix = 0;             // a bike's: its mixer's engine source as it computes it (0-1)
  float engine_bal = 0;             // a bike's: its mixer's engine balance (MotorbikeRumble +0x270)
  float road = 0;                   // the wheel's oscillation magnitude, 0-1 (an Xbox pad's light motor)
  float road_surf = 0;              // the same with the wheel sound's knocks (no coils)
  float engine_body = 0;            // the engine layer's target (pgr4_haptics_body_engine)
  float idle_w = 0;                 // the engine layer's weight, standing or at idle (0-1)
  float speed = 0;                  // |v| (car +0x1D0), m/s (the probe's driving ticks)
  float r2[10] = {};                // R2's resistance by zone (0-1)
  // pgr4_haptics_slide: the car's tyre mark (0-1), its wheel (-1: none), the tyre's turn on the
  // road (Hz); the throttle (the car's command +4, 0-1).
  float mark = 0, mark_hz = 0;
  int mark_wheel = -1;
  float throttle = 0;
  // pgr4_haptics_xbox_trigger_grip_only: |v| under MaxSpeedForReverse.
  bool still = false;
  // pgr4_haptics_r2_grip: the rear wheels' largest tyre mark (0-1).
  float grip_mark = 0;
  // pgr4_haptics_knock: the knock's share on the game's stronger motor (0-1).
  float knock = 0;
  // pgr4_haptics_kerb: the rumble strip's share on the game's stronger motor (0-1; the probe's).
  float kerb = 0;
  // pgr4_haptics_xbox_triggers (a7-impulse): the front wheels' normalised slip in the braking sense,
  // the four wheels' in the driving sense (averages over the wheels on the ground); the ABS in action.
  float nd_brake = 0, nd_drive = 0;
  float nd_side = 0;  // pgr4_haptics_xbox_trigger_side: the rear wheels' lateral slip over its limit
  bool abs_on = false;
  float kerb_steady = 0;  // the strip's pulse (car) or wave crest (bike) strength while on it
  // pgr4_haptics_motor_skid: the rear slide's split on the heavy and light motors, as the game's pad
  // mixer computes it (a car's; 1 and 0 until computed).
  float skid_heavy = 1.0f, skid_light = 0.0f;
};
// The car mixer's sources (sub_822DEF08), in the order it adds them.
enum MxSrc { kMxForce, kMxSpring, kMxSlide, kMxStrip, kMxRough, kMxKnock, kMxGear, kMxShallow, kMxDeep, kMxSrc };
constexpr const char* kMxName[kMxSrc] = {"suspension force", "suspension springs", "rear slide",
                                         "rumble strip",     "rough ground",       "crash",
                                         "gear change",      "shallow puddles",    "deep puddles"};
struct Capture {
  Link link;
  uint32_t vehicle = 0;
  bool bike = false;
  // The brake calls of the step under way (by the game's step counter).
  int32_t calls_n = INT32_MIN;
  int ncalls = 0;
  BrakeCall calls[kMaxCalls];
  int32_t last_n = INT32_MIN;
  float angle[4] = {};
  bool angle_ok = false;
  bool cut = false;
  int32_t lim_rise_n = INT32_MIN;  // the limiter's last rise
  int period = 0;                  // the steps between its last two rises
  // pgr4_haptics_r2_limiter_rhythm: a run of cuts under way, the steps between its last two rises,
  // the engine's speed at the last step (any unit; a falling speed ends a run).
  bool lim_run = false;
  bool lim_run_xb = false;  // an Xbox or other pad's (its own limiter flag)
  int run_period = 0;
  float lim_revs = 0.0f;
  // pgr4_haptics_bike_limiter_only: the cut under way is the limiter's; the last step's gear.
  bool bike_lim_cut = false;
  int32_t bike_gear = INT32_MIN;
  // The wheel sound's knocks (pgr4_haptics_body_surfaces): each wheel's paving timer and gates,
  // the audio blocks' time left over, the knock.
  float pave_t[4] = {};
  bool gate[4][4] = {};  // plates, manholes, gutters, bridge joints
  double block_left = 0.0;
  float sknock = 0.0f;
  // pgr4_haptics_kerb: the pulse (a car) or the wave over a step (a bike) at the last step, its
  // last rise.
  bool kerb_prev = false;
  int32_t kerb_rise_n = INT32_MIN;
  uint32_t kerb_run = 0;           // a bike: steps on a strip in a row
  bool kerb_run_hit = false, kerb_run_done = false;  // a step reached in the run; counted
  Feel feel;
  // Probe (development): this window's values.
  struct Q {
    // The car mixer by source (OnCarMixerRun, development): its active passes; for each source
    // (kMx*) and motor ([0] heavy, [1] light) the passes it added to, its sum (for the mean), its
    // largest, the passes it was the largest source; the game's totals ([0], [1]) summed and
    // largest, the passes over 1 before the game's bound; the heavy motor erased by the front right
    // wheel's rough ground (passes, the largest erased), the debug levels forced; the recomputed
    // totals against the game's (passes differing, the largest gap, the first's values).
    uint32_t mx_runs = 0, mx_over[2] = {}, mx_erased = 0, mx_debug = 0, mx_differ = 0;
    uint32_t mx_on[kMxSrc][2] = {}, mx_top[kMxSrc][2] = {};
    float mx_sum[kMxSrc][2] = {}, mx_max[kMxSrc][2] = {};
    float mx_out_sum[2] = {}, mx_out_max[2] = {}, mx_erased_max = 0, mx_gap_max = 0;
    std::string mx_first;
    // pgr4_haptics_ds_body_no_gear: passes by outcome (OnCarMixerRun's ng), the largest gear change
    // taken out, the game's levels and ours (largest, heavy / light), the passes ours went over the game's.
    uint32_t ng_why[6] = {}, ng_over = 0;
    float ng_gear_max = 0, ng_game_max[2] = {}, ng_sent_max[2] = {};
    uint32_t steps = 0, no_calls = 0, overflow = 0, bad_calls = 0, bad_car = 0;
    uint32_t name_ptr = 0;  // the car's CarDynamics +0: its name (sub_822DCBC0 finds it by this)
    std::string name;
    float pedal_max = 0, throttle_max = 0, speed_max = 0;
    // pgr4_haptics_xbox_trigger_grip_only: steps standing still; MaxSpeedForReverse as read.
    uint32_t still_steps = 0;
    float rv_max_speed = 0;
    float chatter_max = 0, x_max = 0;
    float road_max = 0, rough_max = 0, strip_max = 0, spring_max = 0, knock_max = 0;
    float road_hz_min = 1e9f, road_hz_max = 0, p_throttle = 0;
    uint32_t road_steps = 0;
    float lock_max = 0, lock_hz_min = 1e9f, lock_hz_max = 0, abs_cut_max = 0, lock_z_max = 0;
    float nd_max = 0;  // a wheel's |EC| / tyreSlip at most (pgr4_haptics_xbox_triggers)
    float spin_max = 0, spin_hz_min = 1e9f, spin_hz_max = 0;
    float z_max = 0;
    float roll_min = 1e9f, roll_max = 0;  // w r / |v| of free-rolling wheels (the turn's check)
    uint32_t roll_n = 0, alias_fix = 0;
    uint32_t cut_steps = 0, lim_steps = 0, lim_rises = 0, shift_rises = 0;
    float abs_vib_max = 0;  // pgr4_haptics_l2_abs_vib_scale: L2's ABS vibration after the scale
    float abs_vib_raw_max = 0;  // the same before pgr4_haptics_l2_abs_vib_top
    float lock_vib_max = 0;     // the lock-up's share after pgr4_haptics_l2_lock_vib_top
    // pgr4_haptics_r2_limiter_rhythm: runs started, ended by the engine slowing (and of those with
    // the throttle still full), steps in a run, its rate (Hz).
    uint32_t runs = 0, run_ends = 0, run_ends_full = 0, run_steps = 0;
    float rate_min = 1e9f, rate_max = 0;
    // pgr4_haptics_r2_gear_kick: the gear kick [3] at most, steps at a step or more, the car's
    // gearChangeImpulse x 0.0001 and gearChangeFalloff; a bike's [3] at most.
    float gear_max = 0, gear_impulse = 0, gear_falloff = 0;
    float bike_r2_top = 0;  // pgr4_haptics_bike_r2_top as read, over 8
    // pgr4_haptics_l2_top / pgr4_haptics_r2_top as read (over 8; a bike's L2
    // pgr4_haptics_bike_l2_top); the last step's zones as shaped (a car's before the ABS), and as
    // they were at 8.
    float l2_top = 0, r2_top = 0;
    uint8_t l2_zones[10] = {}, l2_zones8[10] = {}, r2_zones[10] = {}, r2_zones8[10] = {};
    // A bike's cuts by kind (the limiter's, a shift's), rpm / limiterRPM at their rises, gear
    // changes and the gears seen; its mixer's [3] (the state's, and the former reading at the
    // vehicle +0xDCC), whether the state's vehicle is the bike itself, the share on the stronger
    // motor, the rumble block's +0x2A0 +0x2A4 +0x2A8, steps with the share at a step or more.
    uint32_t bike_lim_rises = 0, bike_shift_rises = 0, bike_shifts = 0, bike_share_steps = 0;
    float bike_lim_ratio_min = 1e9f, bike_lim_ratio_max = 0, bike_shift_ratio_min = 1e9f,
          bike_shift_ratio_max = 0, bike_g3_max = 0, bike_g3_veh_max = 0, bike_share_max = 0,
          bike_gfall = 0, bike_gbal = 0, bike_gscale = 0;
    int bike_gear_lo = 1 << 30, bike_gear_hi = -(1 << 30);
    bool bike_same = false;
    uint32_t gear_steps = 0;
    int period_min = 1 << 30, period_max = 0;
    float r = 0, radius = 0, eng_vib = 0, rev_limit = 0, resume = 0;
    uint32_t mixer_calls = 0, mixer_active = 0, mixer_driving = 0;
    // A bike's.
    float lever_max = 0, front_brake_max = 0, front_x_max = 0, rpm_min = 1e9f, rpm_max = 0;
    float limiter_rpm = 0, power_cut = 0, front_radius = 0, rear_radius = 0;
    float spin_src_max = 0;
    float bike_mix_min = 1e9f, bike_mix_max = 0;  // pgr4_haptics_bike_coil_engine_mix: the share
    uint32_t rpm_skipped = 0;
    // The wheel sound's knocks.
    float gs_max = 0, sk_max = 0, sk_vol_max = 0, pave_expect = 0, road_surf_max = 0;
    uint32_t joints = 0, entries[4] = {}, pave_steps = 0;
    // The engine layer.
    float eb_vib = 0, eb_res_scale = 0, eb_res_rpm = 0, eb_idle = 0, eb_revs_min = 1e9f,
          eb_revs_max = 0, eb_w_max = 0, eb_layer_max = 0, eb_res_max = 0;
    uint32_t eb_steps = 0, eb_out_of_range = 0, eb_bad = 0;
    // pgr4_haptics_slide: the tyre marks (the car's largest), steps with a mark at a step or more,
    // with the brake / throttle pressed then, steps with no marks stored for the car, the wheels'
    // updates seen, the turn's frequency.
    float mark_max = 0, mark_hz_min = 1e9f, mark_hz_max = 0;
    uint32_t mark_steps = 0, mark_brake = 0, mark_throttle = 0, mark_missing = 0, mark_updates = 0;
    uint32_t mark_wheels[4] = {};
    // pgr4_haptics_slide_formula: wheel updates sliding (input at 0.5 or more) with no curve read, by
    // the curve's source (the wheel's set, another set of its type, another surface's type).
    uint32_t sf_no_curve = 0, sf_from[3] = {};
    // pgr4_haptics_knock: the knock's share at most, steps at a step or more, CollisionScale and
    // CollisionBalance as read, the shares heavy / light.
    float knock_share_max = 0, knock_scale = 0, knock_bal = 0, knock_heavy = 0, knock_light = 0;
    uint32_t knock_steps = 0;
    // pgr4_haptics_kerb: steps with a wheel on a strip, steps in a pulse (a bike: its share at a
    // step or more), pulses, steps between pulses, the share at most, the settings read (a car:
    // Scale, LRBalance; a bike: +0x27C, +0x284, +0x288, +0x28C, +0x290, singleEffect), the wave's
    // frequency |v| / (2 pi +0x290) at most (Hz), the surface codes seen.
    uint32_t kerb_on = 0, kerb_steps = 0, kerb_pulses = 0, kerb_gap_min = 1u << 30, kerb_gap_max = 0;
    float kerb_max = 0, kerb_scale = 0, kerb_bal = 0, kerb_hz_max = 0;
    float kerb_peak_max = 0;  // a bike: the wave's crest by its own values (sin at 1), the share
    float kerb_k[5] = {};
    int32_t kerb_single = 0;
    uint32_t kerb_codes = 0;  // bit per code 0-31
    // A car: steps with the game's pulse flag up and no wheel on a strip (the mixer adds nothing
    // then); a bike: runs on a strip as long as the wave's own period, its crest at a step or
    // more, with no step reached.
    uint32_t kerb_flag_off = 0, kerb_crest_missed = 0;
    // L2's ABS: steps with the ABS taking a step or more of the torque.
    uint32_t abs_steps = 0;
  } q;
};
std::mutex g_mutex;
Capture g_cap[4];
uint32_t g_gone[4] = {};  // the pad's linked vehicle, destroyed and still linked (OnVehicleGone without `forget`)
std::atomic<bool> g_thread_started{false};

// The send hook's view of each pad (any thread).
struct Gate {
  std::atomic<bool> enhanced{false};
  std::atomic<uint32_t> calls{0}, open_calls{0};
};
std::array<Gate, 4> g_gate{};
// Each pad: a DualSense our haptics drive (own, at the last tick), for the car mixer's pass
// (pgr4_haptics_ds_body_no_gear).
std::array<std::atomic<bool>, 4> g_ds_owned{};
// Each pad at the last tick (StateOf): bit 0 linked, bit 1 owned, its kind from bit 2.
std::array<std::atomic<uint32_t>, 4> g_pad_state{};

void LimiterEdge(Capture& c, bool cut, bool lim, bool lim_xb, float revs, float throttle, int32_t n, Feel& f);

// pgr4_haptics_kerb's probe: the surface codes seen (a bit each).
std::string CodesText(uint32_t bits) {
  std::string t;
  for (int k = 0; k < 32; ++k)
    if (bits & (1u << k)) t += fmt::format("{}{}", t.empty() ? "" : " ", k);
  return t.empty() ? std::string("none") : t;
}

// A trigger's 10 zones' levels.
std::string ZonesText(const uint8_t* z) {
  std::string t;
  for (int i = 0; i < 10; ++i) t += fmt::format("{}{}", i ? " " : "", z[i]);
  return t;
}

// ---- The game's tyre marks (pgr4_haptics_slide), by the pad's car (the game's threads) ----
struct WheelMark {
  // The game's SlideFactor input, clamp(physics wheel +92 x SlideFactorScale 0x82AABE7C, 0, 1) as
  // sub_8243FC38 makes it; the physics wheel's +116 (the surface index the game takes), +120 (the
  // event set's variant) and +109; the track event tables' indices as sub_8243FC38 reads them
  // (0x82B58478: +848 the track type of the surface, +836 the types, [type][variant + 7] the set,
  // the type's +24 its count; the set's events at the type's +20 + 12 x set, their count at +8).
  float sf_in = 0.0f;
  float formula = 0.0f;   // pgr4_haptics_slide_formula: the game's curve at sf_in (0 with +109 down)
  // Its curve: 0 the wheel's set, 1 another set of its type, 2 another surface's type, -1 none.
  int8_t curve_from = -1;
  uint8_t b109 = 0;
  int32_t surface = -9, type = -9, set = -9;
};
struct CarMarks {
  uint32_t vehicle = 0;
  WheelMark wheel[4];
  uint32_t updates = 0;  // the wheels' updates since CaptureCar last read them
};
std::mutex g_marks_mutex;
std::unordered_map<uint32_t, CarMarks> g_marks;
// pgr4_haptics_slide_formula: a SlideFactor curve as sub_8243FC38 builds a track's from its event.
struct SfCurve {
  int n = 0;            // keys
  float k[8][4] = {};   // x, y, +8, +12
};
uint16_t U16(const uint8_t* p) { return uint16_t(uint32_t(p[0]) << 8 | p[1]); }
// An event entry of a track set (8 bytes) as sub_8243FC38 takes it: its handle U32(+0) valid when
// the handle's +0 halfword is the entry's +4, the definition at the handle's +4 plus the entry's
// +6; 0 if not valid.
uint32_t SetEventDef(const uint8_t* base, uint32_t entry) {
  const uint8_t* e = G(base, entry);
  const uint32_t hdr = U32(e);
  if (!Guest(hdr) || U16(G(base, hdr)) != U16(e + 4)) return 0;
  const uint32_t b = U32(G(base, hdr) + 4);
  return Guest(b) ? b + U16(e + 6) : 0;
}
// A track's curve from its event definition, as sub_8243FC38 builds it: the keys at +32, their
// count at +36, each through sub_8285F250 (x, y; +8 and +12 each tan(v x 0x8215E060) x 0x82258A50,
// the product in single precision, the tangent sub_828D9A80 in double rounded to single) and
// sub_8285F080 (a key whose x is not past the last one's dropped). False under two keys (the game
// then sets a constant through sub_823D1308) or over 8 (not read).
bool SfCurveFromDef(const uint8_t* base, uint32_t def, SfCurve& c) {
  c = SfCurve{};
  const uint8_t* d = G(base, def);
  const uint32_t keys = U32(d + 32);
  const int32_t n = int32_t(U32(d + 36));
  if (!Guest(keys) || n < 2 || n > 8) return false;
  const float c1 = F32(G(base, 0x8215E060)), c2 = F32(G(base, 0x82258A50));
  for (int32_t i = 0; i < n; ++i) {
    const uint8_t* k = G(base, keys + 16u * uint32_t(i));
    const float x = F32(k);
    if (c.n && x <= c.k[c.n - 1][0]) continue;  // sub_8285F080
    const float a = F32(k + 8) * c1, b = F32(k + 12) * c1;
    c.k[c.n][0] = x;
    c.k[c.n][1] = F32(k + 4);
    c.k[c.n][2] = float(std::tan(double(a))) * c2;
    c.k[c.n][3] = float(std::tan(double(b))) * c2;
    ++c.n;
  }
  return c.n >= 2;
}
// sub_8285F1A8 on a curve read from the game: the key by sub_8285EE20, then sub_8285EE70.
float SfCurveValue(const uint8_t* base, const SfCurve& c, float x) {
  const float zero = F32(G(base, 0x82258A0C)), one = F32(G(base, 0x82258A24));
  const int n = c.n;
  if (n <= 1) return zero;
  int lo = 0, hi = n - 1;  // sub_8285EE20
  if (hi > 1) {
    do {
      const int mid = (hi + lo) >> 1;
      if (x < c.k[mid][0]) hi = mid;
      else lo = mid;
    } while (hi > lo + 1);
  }
  if (lo < 0 || lo >= n) return zero;
  if (lo + 1 >= n) return c.k[lo][1];
  const float* k0 = c.k[lo];  // sub_8285EE70
  const float* k1 = c.k[lo + 1];
  const float dx = k1[0] - k0[0];
  if (F32(G(base, 0x821B468C)) >= dx) return k0[1];
  const float inv = std::fabs(dx) > F32(G(base, 0x8225F360)) ? 1.0f / dx : 0.0f;
  float t = (x - k0[0]) * inv;
  t = std::min(std::max(t, zero), one);
  const float a = F32(G(base, 0x8200139C)), b = F32(G(base, 0x820011B8)), cc = F32(G(base, 0x82160028));
  const float t2 = t * t, t3 = t2 * t;
  const float w0 = a * t2 - t3 - a * t + one;
  const float w1 = a * t + (a * t3 - b * t2);
  const float w2 = cc * t3 + a * t2;
  const float p1 = k0[3] * dx + k0[1], p2 = k1[1] - k1[2] * dx;
  return k0[1] * w0 + p1 * w1 + p2 * w2 + k1[1] * t3;
}
// A track set's SlideFactor events (trigger +28 = 1) at x: the largest of their curves' values, as
// the largest of the laid tracks was read, the definition and curve giving it; their count.
int SetSlideCurves(const uint8_t* base, uint32_t set, float x, float& best, uint32_t& best_def,
                   SfCurve& best_c) {
  const uint8_t* st = G(base, set);
  const uint32_t list = U32(st + 4);
  const int32_t count = int32_t(U32(st + 8));
  int found = 0;
  for (int32_t i = 0; Guest(list) && i < count && i < 32; ++i) {
    const uint32_t def = SetEventDef(base, list + 8u * uint32_t(i));
    if (!Guest(def) || U32(G(base, def) + 28) != 1) continue;
    SfCurve c;
    if (!SfCurveFromDef(base, def, c)) continue;
    const float v = Unit(SfCurveValue(base, c, x));
    if (!found || v > best) {
      best = v;
      best_def = def;
      best_c = c;
    }
    ++found;
  }
  return found;
}
thread_local TrackCurves* t_curves = nullptr;

// The car's physics at the end of a step.
void CaptureCar(const uint8_t* base, Capture& c, int32_t n, int32_t gap) {
  Capture::Q& q = c.q;
  ++q.steps;
  Feel f;
  const uint8_t* p = G(base, c.vehicle);
  const uint32_t params = U32(p + 0x324), cmd = U32(p + 0x328);
  if (!Guest(params) || !Guest(cmd) || !g_k.read) {
    ++q.bad_car;
    c.feel = Feel{};
    c.angle_ok = false;
    return;
  }
  const uint8_t* cd = G(base, params);
  const uint8_t* cm = G(base, cmd);
  if (const uint32_t np = U32(cd); np != q.name_ptr) {  // probe: the car's name, as the game looks it up
    q.name_ptr = np;
    q.name.clear();
    if (Guest(np)) {
      const uint8_t* sp = G(base, np);
      for (int i = 0; i < 48 && sp[i] >= 0x20 && sp[i] < 0x7F; ++i) q.name += char(sp[i]);
    }
  }
  const float v = Fin(F32(p + 0x1D0)), av = std::fabs(v);
  const float throttle = Unit(F32(cm + 4)), pedal = Unit(F32(cm + 8));
  const float brake = Fin(F32(p + 2880)), b2 = brake * brake;  // the game's brake after its curve
  // pgr4_haptics_xbox_trigger_grip_only: standing still, |v| under the game's own speed under which
  // sub_822E2228 lets the brake reverse.
  {
    const float max_rev = Fin(F32(G(base, 0x82A82154)));  // Dynamics.Cars.MaxSpeedForReverse
    f.still = av < max_rev;
    q.still_steps += f.still;
    q.rv_max_speed = max_rev;
  }
  const float r = F32(cd + 0x140), radius = 0.5f * F32(cd + 0x1A0);
  const float eng_rad = Fin(F32(p + 0xA70));
  const float rev_limit = Fin(F32(cd + 0x198)), resume_frac = Fin(F32(cd + 0x164));
  const float eng_vib = Unit(F32(cd + 0x1FC));
  const float tss = F32(cd + 0x5C) * F32(cd + 0x54);  // transTyreSlipScale x tyreSlip
  q.r = r;
  q.radius = radius;
  q.eng_vib = eng_vib;
  q.rev_limit = rev_limit;
  q.resume = resume_frac;
  q.pedal_max = std::max(q.pedal_max, pedal);
  q.throttle_max = std::max(q.throttle_max, throttle);
  q.speed_max = std::max(q.speed_max, av);
  if (!(radius > 0.0f) || !std::isfinite(radius) || !(r > 0.0f) || !std::isfinite(r)) {
    ++q.bad_car;
    c.feel = Feel{};
    c.angle_ok = false;
    return;
  }
  // L2's resistance: the game's brake torque shape along the travel (each zone's middle), its full
  // at pgr4_haptics_l2_top steps.
  const float l2_top = Top(TopSteps(false, false));
  q.l2_top = l2_top;
  for (int z = 0; z < 10; ++z) {
    const float bz = std::pow((float(z) + 0.5f) / 10.0f, r);
    const float bz2 = bz * bz;
    f.l2[z] = bz2 > g_k.min_b2 ? Level(bz2 * l2_top) : 0;
    q.l2_zones8[z] = bz2 > g_k.min_b2 ? Level(bz2) : 0;
  }
  std::memcpy(q.l2_zones, f.l2, sizeof(q.l2_zones));
  // The ABS's share of the asked torque, at the pedal as it is (this step's brake calls).
  float abs_cut = 0.0f;
  if (c.calls_n == n && c.ncalls) {
    if (b2 > g_k.min_b2) {
      const double top = double(g_k.max_torque);
      double asked = 0.0, given = 0.0;
      bool abs = false;
      for (int i = 0; i < c.ncalls; ++i) {
        asked += std::clamp(double(b2) * c.calls[i].pedal, 0.0, top);
        given += std::clamp(double(b2) * c.calls[i].used, 0.0, top);
        abs |= c.calls[i].abs;
      }
      if (abs && asked > 0.0) abs_cut = Unit(float(1.0 - given / asked));
    }
  } else {
    ++q.no_calls;
  }
  q.abs_cut_max = std::max(q.abs_cut_max, abs_cut);
  q.abs_steps += Level(abs_cut) >= 1;
  // The ABS in action this step (a7-impulse's absInAction for an Xbox pad's LT, f.abs_on).
  const bool abs_live = abs_cut > 0.0f && c.calls_n == n && c.ncalls;
  // The wheels: turn, slip, slides.
  float lock_z = 0, lock_hz = 0, spin = 0, spin_hz = 0;
  // The force feedback wheel's oscillation (sub_822E2880), summed as the game sums it: each wheel
  // x 0.25 (0x82258A68); rough ground (1, 2, 15) x RoughGroundOscillationScale, a rumble strip (6)
  // x RumbleStripOscillationScale, |the wheel's spring +0x2C| x SuspensionOscillationScale; the
  // front wheels (index 0, 1) their chatter, and 0.5 (0x82258A18) each while on the ground.
  float chatter = 0, surf = 0, rough_n = 0, front_ground = 0, rough = 0, strip = 0, springs = 0;
  const bool turn_ok = c.angle_ok && gap == 1;
  const float tyre_slip = Fin(F32(cd + 0x54));  // tyreSlip, the tyre's grip peak (a7's ndSlip 1)
  float ndb_sum = 0, ndb_w = 0, nda_sum = 0, nda_w = 0, nds_sum = 0, nds_w = 0;
  for (int i = 0; i < 4; ++i) {
    const uint8_t* w = p + 0x4B0 + 0x170 * i;
    const float angle = F32(w + 0x20);
    const bool ground = w[0xFC] != 0;
    const float z = std::fabs(Fin(F32(w + 0x160)));
    q.z_max = std::max(q.z_max, z);
    if (i >= 2 && tss > 0.0f) {  // pgr4_haptics_xbox_trigger_side: the rear's lateral slip, x
      const float wgt = ground ? 1.0f : 0.0f;
      nds_sum += std::fabs(Fin(F32(w + 0xE4))) / tss * wgt;
      nds_w += wgt;
    }
    {
      const uint8_t code = w[0x114] & 0x1F;
      const float spring = std::fabs(Fin(F32(w + 0x2C))) * SpringScale(base) * 0.25f;
      if (code == 1 || code == 2 || code == 15) {
        rough_n += 0.25f;
        rough += RoughScale(base) * 0.25f;
      }
      if (code == 6) strip += StripScale(base) * 0.25f;
      springs += spring;
      rough_n += spring;
      if (i < 2 && ground) front_ground += 0.5f;
      if (i < 2 && tss > 0.0f) {
        const float x = std::fabs(Fin(F32(w + 0xE4))) / tss;
        q.x_max = std::max(q.x_max, x);
        const float cs = g_k.chatter_scale, cc = g_k.chatter_c;
        chatter += x >= 1.0f ? std::max(2.0f - x, 0.0f) * cs * 0.5f
                             : std::max(x - cc, 0.0f) * cs * 2.0f;
      }
    }
    if (turn_ok && std::isfinite(angle)) {
      // The wheel's turn this step; its 2 pi ambiguity settled by the road's own turn.
      const float d = angle - c.angle[i];
      const float expect = av / radius * float(kStep);
      float best = std::fabs(d), err = std::fabs(best - expect);
      int best_k = 0;
      for (int k = -3; k <= 3; ++k) {
        const float m = std::fabs(d + kTwoPi * float(k));
        if (std::fabs(m - expect) < err) {
          err = std::fabs(m - expect);
          best = m;
          best_k = k;
        }
      }
      q.alias_fix += best_k != 0;
      const float wr = best / float(kStep) * radius;  // the tyre's surface speed
      const float slip = wr - av;                     // > 0 spinning, < 0 locking
      const float hz = std::fabs(slip) / (kTwoPi * radius);
      const float s = std::pow(z, g_k.slide_power);  // the mixer's weighing of a slide
      if (ground && throttle <= 0.0f && pedal <= 0.0f && av > 1.0f) {
        q.roll_min = std::min(q.roll_min, wr / av);
        q.roll_max = std::max(q.roll_max, wr / av);
        ++q.roll_n;
      }
      if (ground && slip > 0.0f && s > spin) {
        spin = s;
        spin_hz = hz;
      }
      // a7-impulse's ndSlip, longitudinal, signed + driving, - braking; its weight on the ground.
      if (tyre_slip > 0.0f) {
        const float nd = std::fabs(Fin(F32(w + 0xEC))) / tyre_slip;
        const float e = slip > 0.0f ? nd : slip < 0.0f ? -nd : 0.0f;
        const float wgt = ground ? 1.0f : 0.0f;
        if (i < 2) {
          ndb_sum += -e * wgt;
          ndb_w += wgt;
        }
        nda_sum += e * wgt;
        nda_w += wgt;
        q.nd_max = std::max(q.nd_max, nd);
      }
      if (ground && slip < 0.0f && b2 > g_k.min_b2 && s > lock_z) {
        lock_z = s;
        lock_hz = hz;
      }
    }
    c.angle[i] = angle;
  }
  c.angle_ok = true;
  f.nd_brake = ndb_w > 0.0f ? ndb_sum / ndb_w : 0.0f;  // a7's weightedAverage: 0 with no weight
  f.nd_drive = nda_w > 0.0f ? nda_sum / nda_w : 0.0f;
  f.nd_side = nds_w > 0.0f ? nds_sum / nds_w : 0.0f;
  f.abs_on = abs_live;
  q.lock_z_max = std::max(q.lock_z_max, lock_z);
  // Its magnitude: clamp(int(OscillationMagnitude x ((chatter + surfaces) x front ground x
  // min(|v| / FeedbackSpeed, 1) + the mixer's knock [2] (car +0x334))), 0, 255) (sub_822E2880,
  // sub_823105F0), here over its 255.
  surf = rough + strip + springs;
  const float fs = FeedbackSpeed(base);
  const float speed_k = fs > 0.0f ? std::min(av / fs, 1.0f) : 0.0f;
  const float knock = Fin(F32(p + 0x334));
  const int32_t mag_top = OscMagnitude(base);
  const float amp = (chatter + surf) * front_ground * speed_k + knock;
  const long mag = std::clamp<long>(long(float(mag_top) * Fin(amp)), 0, std::max<int32_t>(mag_top, 0));
  f.road = mag_top > 0 ? float(mag) / float(mag_top) : 0.0f;
  // The wheel sound's knocks (pgr4_haptics_body_surfaces), in this step's game time.
  {
    const double dt = gap > 0 ? double(gap) * kStep : 0.0;
    const float gx = Fin(F32(p + 0x3B0)), gy = Fin(F32(p + 0x3B4)), gz = Fin(F32(p + 0x3B8));
    const float gs = std::sqrt(gx * gx + gy * gy + gz * gz);  // GroundSpeed (sub_826A38B8 input 1)
    q.gs_max = std::max(q.gs_max, gs);
    const float fo = CollisionFallOff(base);
    if (dt > 0.0 && fo >= 0.0f && fo < 1.0f)
      c.sknock *= float(std::pow(double(fo), kMixerPasses * dt));
    const float misc = MiscWheelSpeedVolume(gs);
    // The audio blocks this step covers (their time carried over to the next step).
    c.block_left += dt;
    int blocks = 0;
    while (c.block_left >= kAudioBlock && blocks < 4096) {
      c.block_left -= kAudioBlock;
      ++blocks;
    }
    bool paving = false;
    for (int i = 0; i < 4; ++i) {
      const uint8_t* w = p + 0x4B0 + 0x170 * i;
      const uint8_t code = w[0x114] & 0x1F;
      const float on_ground = float(w[0xFC]);  // WheelOnGround (input 5)
      const float vol = misc * on_ground;      // the knocks' gainLin, its surface's array at 1
      // Paving stones: the timer by audio blocks; at 1 a joint, back to 0.
      if (code == 4) {
        paving = true;
        const float rate = PavingStoneSpeedFrequency(gs);
        q.pave_expect += float(rate * dt);
        for (int b = 0; b < blocks; ++b) {
          c.pave_t[i] += float(kAudioBlock) * rate;
          if (c.pave_t[i] >= 1.0f) {
            c.pave_t[i] = 0.0f;
            ++q.joints;
            c.sknock = std::max(c.sknock, vol);
            q.sk_vol_max = std::max(q.sk_vol_max, vol);
          }
        }
      }
      // The gates: plates, manholes, bridge joints on their array; gutters on their volume.
      const float x[4] = {code == 10 ? 1.0f : 0.0f, code == 11 ? 1.0f : 0.0f,
                          code == 12 ? vol : 0.0f, code == 13 ? 1.0f : 0.0f};
      for (int k = 0; k < 4; ++k) {
        const bool open = x[k] >= 0.5f;
        if (open && !c.gate[i][k]) {
          ++q.entries[k];
          c.sknock = std::max(c.sknock, vol);
          q.sk_vol_max = std::max(q.sk_vol_max, vol);
        }
        c.gate[i][k] = open;
      }
    }
    q.pave_steps += paving;
    q.sk_max = std::max(q.sk_max, c.sknock);
    const float amp_s = amp + c.sknock;
    const long mag_s =
        std::clamp<long>(long(float(mag_top) * Fin(amp_s)), 0, std::max<int32_t>(mag_top, 0));
    f.road_surf = mag_top > 0 ? float(mag_s) / float(mag_top) : 0.0f;
    q.road_surf_max = std::max(q.road_surf_max, f.road_surf);
  }
  // Its period, for the probe: (rand + 0.25) x R + (ChatterPeriod x chatter + StripPeriod x
  // surfaces) / (their sum + 0.01) x (1 - R) / |0.1 v + 1|, R = min(rough + springs, 1), x
  // OscillationPeriod (300); the HID PID periodic effect's period is in ms. Its random part at
  // its middle (0.5) here.
  {
    const float r_mix = std::clamp(rough_n, 0.0f, 1.0f);
    const float sum = chatter + surf;
    const float vdiv = std::fabs(Fin(F32(p + 0x1D0)) * 0.1f + 1.0f);
    const float per = (0.5f + 0.25f) * r_mix +
                      (ChatterPeriod(base) * chatter + StripPeriod(base) * surf) / (sum + 0.01f) *
                          (vdiv > 0.0f ? (1.0f - r_mix) / vdiv : 0.0f);
    const float ms = per * float(OscPeriod(base));
    if (mag > 0 && ms > 0.0f) {
      q.road_hz_min = std::min(q.road_hz_min, 1000.0f / ms);
      q.road_hz_max = std::max(q.road_hz_max, 1000.0f / ms);
    }
  }
  q.road_steps += mag > 0;
  q.road_max = std::max(q.road_max, f.road);
  q.rough_max = std::max(q.rough_max, rough);
  q.strip_max = std::max(q.strip_max, strip);
  q.spring_max = std::max(q.spring_max, springs);
  q.knock_max = std::max(q.knock_max, knock);
  q.chatter_max = std::max(q.chatter_max, chatter);
  // R2's resistance: the game's power demand, throttle ^ raiseThrottleToPower (params +0x188).
  const float pt = Fin(F32(cd + 0x188));
  q.p_throttle = pt;
  // Its full at pgr4_haptics_r2_top steps.
  const float r2_top = Top(TopSteps(false, true));
  q.r2_top = r2_top;
  for (int z = 0; z < 10; ++z) {
    const float s = pt > 0.0f ? std::pow((float(z) + 0.5f) / 10.0f, pt) : 0.0f;
    f.r2[z] = s * r2_top;
    q.r2_zones[z] = Level(f.r2[z]);
    q.r2_zones8[z] = Level(s);
  }
  // L2's vibration: the larger of the sliding braked wheel and the ABS's cut.
  // pgr4_haptics_l2_lock_vib_top: the sliding braked wheel's at most that many of the 8 steps.
  const float lock_v = std::min(lock_z, Top(REXCVAR_GET(pgr4_haptics_l2_lock_vib_top)));
  q.lock_vib_max = std::max(q.lock_vib_max, lock_v);
  {
    // pgr4_haptics_l2_abs_vib_scale: the ABS's cut x Tazz's scale (1: as it is).
    const float abs_raw = Unit(abs_cut * float(REXCVAR_GET(pgr4_haptics_l2_abs_vib_scale)));
    // pgr4_haptics_l2_abs_vib_top: at most that many of the 8 steps.
    const float abs_vib = std::min(abs_raw, Top(REXCVAR_GET(pgr4_haptics_l2_abs_vib_top)));
    q.abs_vib_raw_max = std::max(q.abs_vib_raw_max, abs_raw);
    q.abs_vib_max = std::max(q.abs_vib_max, abs_vib);
    f.lock = std::max(lock_v, abs_vib);
    f.lock_hz = lock_v >= abs_vib ? lock_hz : av / (kTwoPi * radius);  // the ABS: the road's turn
  }
  // An Xbox or other pad's: its own setting (pgr4_haptics_xbox_lock_abs), never the DualSense's.
  f.lock_xb = REXCVAR_GET(pgr4_haptics_xbox_lock_abs) ? std::max(lock_z, abs_cut) : lock_z;
  if (Level(f.lock)) {
    q.lock_max = std::max(q.lock_max, f.lock);
    q.lock_hz_min = std::min(q.lock_hz_min, f.lock_hz);
    q.lock_hz_max = std::max(q.lock_hz_max, f.lock_hz);
  }
  f.spin = spin;
  f.spin_hz = spin_hz;
  if (Level(spin)) {
    q.spin_max = std::max(q.spin_max, spin);
    q.spin_hz_min = std::min(q.spin_hz_min, spin_hz);
    q.spin_hz_max = std::max(q.spin_hz_max, spin_hz);
  }
  // R2's limiter: the cut flag up with the engine over the game's resume speed.
  const bool cut = p[0xA90] != 0;
  const float resume = rev_limit * resume_frac * g_k.rpm_to_rad;
  const bool lim = cut && eng_rad >= resume;
  q.cut_steps += cut;
  q.lim_steps += lim;
  LimiterEdge(c, cut, lim, lim, eng_rad, throttle, n, f);  // a car's flag has no setting
  f.limiter_hz = eng_rad / kTwoPi;
  // The engine layer (pgr4_haptics_body_engine): the pgr4_haptic branch's, standing or at idle.
  {
    const float revs = eng_rad * g_k.rad_to_rpm;
    const float vib = Fin(F32(cd + 0x1FC)), res_scale = Fin(F32(cd + 0x200));
    const float res_rpm = Fin(F32(cd + 0x204)), idle = Fin(F32(cd + 0x17C));
    const auto in = [](float x, float lo, float hi) { return x >= lo && x <= hi; };
    q.eb_vib = vib;
    q.eb_res_scale = res_scale;
    q.eb_res_rpm = res_rpm;
    q.eb_idle = idle;
    const bool ok = in(vib, 0.15f, 0.55f) && in(res_scale, 0.15f, 0.55f) &&
                    in(res_rpm, 1200.0f, 8200.0f);
    q.eb_out_of_range += !ok;
    const float w_stand = std::clamp(2.0f - av, 0.0f, 1.0f);
    const float w_idle = in(idle, 650.0f, 2300.0f)
                             ? std::clamp((1.4f * idle - revs) / (0.2f * idle), 0.0f, 1.0f)
                             : 0.0f;
    const float w = std::max(w_stand, w_idle);
    f.idle_w = w;  // pgr4_haptics_motor_pops_idle_only
    if (ok && revs > 100.0f) {
      const float d = (revs - res_rpm) / (0.06f * res_rpm);
      const float res = res_scale * 0.4f * std::exp(-d * d) * w;
      f.engine_body = vib * 0.5f * w + res;
      ++q.eb_steps;
      q.eb_revs_min = std::min(q.eb_revs_min, revs);
      q.eb_revs_max = std::max(q.eb_revs_max, revs);
      q.eb_w_max = std::max(q.eb_w_max, w);
      q.eb_res_max = std::max(q.eb_res_max, res);
      q.eb_layer_max = std::max(q.eb_layer_max, f.engine_body);
      if (av > 2.0f && (!in(idle, 650.0f, 2300.0f) || revs > 1.4f * idle) && f.engine_body > 0.0f)
        ++q.eb_bad;
    }
  }
  // pgr4_haptics_slide: the game's tyre marks for this car (its wheels' last updates), the tyre's
  // turn on the road, the pedals.
  float wmark[4] = {};  // each wheel's
  {
    std::lock_guard lock(g_marks_mutex);
    const auto it = g_marks.find(c.vehicle);
    if (it == g_marks.end()) {
      ++q.mark_missing;
    } else {
      CarMarks& cm = it->second;
      for (int i = 0; i < 4; ++i) {
        const WheelMark& m = cm.wheel[i];
        // pgr4_haptics_slide_formula: the mark is the game's own formula upstream of its tracks.
        const float mk = m.formula;
        wmark[i] = mk;
        if (mk > f.mark) {
          f.mark = mk;
          f.mark_wheel = i;
        }
        q.sf_no_curve += m.surface != -9 && m.curve_from < 0 && m.sf_in >= 0.5f;
        if (m.curve_from >= 0 && m.curve_from < 3) ++q.sf_from[m.curve_from];
      }
      q.mark_updates += cm.updates;
      cm.updates = 0;
    }
  }
  f.mark_hz = av / (kTwoPi * radius);
  f.grip_mark = std::max(wmark[2], wmark[3]);
  f.throttle = throttle;
  q.mark_max = std::max(q.mark_max, f.mark);
  if (Level(f.mark)) {
    ++q.mark_steps;
    q.mark_brake += pedal > 0.0f;
    q.mark_throttle += throttle > 0.0f;
    if (f.mark_wheel >= 0) ++q.mark_wheels[f.mark_wheel];
    q.mark_hz_min = std::min(q.mark_hz_min, f.mark_hz);
    q.mark_hz_max = std::max(q.mark_hz_max, f.mark_hz);
  }
  // pgr4_haptics_motor_skid: the car mixer's rear slide split (sub_822DEF08, its settings read each
  // step), by its rule whether the rear wheels' slide flag is up or not: its share a = (the rear
  // wheels' +0x30 x 0.5 each, not with their +0x100 at 3) / SlideFactorMax, 1 - a with SwapMotors;
  // heavy min(Multiplier (1 - a), 1), light min(Multiplier a, 1); LeftMotorOn / RightMotorOn full.
  {
    const float one = g_k.mix_c1, zero = g_k.mix_c0;
    const float half = F32(G(base, 0x82258A18));
    const float sfmax = Fin(F32(G(base, 0x82A81BC4))), mult = Fin(F32(G(base, 0x82A81C98)));
    const uint8_t swap = G(base, 0x82A81C2C)[0], left_on = G(base, 0x82A81C50)[0],
                  right_on = G(base, 0x82A81C74)[0];
    float s2 = zero;
    if (int32_t(U32(p + 0x890)) != 3) s2 = Fin(F32(p + 0x7C0)) * half;
    if (int32_t(U32(p + 0xA00)) != 3) s2 = Fin(F32(p + 0x930)) * half + s2;
    float a2 = sfmax != 0.0f ? s2 / sfmax : zero;
    if (one < a2) a2 = one;
    if (swap) a2 = one - a2;
    f.skid_heavy = left_on ? one : std::min(mult * (one - a2), one);
    f.skid_light = right_on ? one : std::min(mult * a2, one);
  }
  // pgr4_haptics_knock: the knock's share on the game's stronger motor, as sub_822DEF08 adds it.
  {
    const float scale = Fin(CollisionScale(base)), bal = Fin(CollisionBalance(base));
    const float heavy = std::min(g_k.mix_c2 - bal, g_k.mix_c1);
    const float light = bal - g_k.mix_c1 > 0.0f ? bal - g_k.mix_c1 : g_k.mix_c0;
    f.knock = Unit(knock * scale * std::max(heavy, light));
    q.knock_scale = scale;
    q.knock_bal = bal;
    q.knock_heavy = heavy;
    q.knock_light = light;
    q.knock_share_max = std::max(q.knock_share_max, f.knock);
    q.knock_steps += Level(f.knock) >= 1;
  }
  // pgr4_haptics_kerb: the mixer's strip pulse [5] (car +0x340), as sub_822DEF08 adds it.
  {
    bool on = false;
    for (int i = 0; i < 4; ++i) {
      const uint8_t code = p[0x4B0 + 0x170 * i + 0x114] & 0x1F;
      on |= code == 6;
      q.kerb_codes |= 1u << code;
    }
    const bool flag = p[0x340] != 0;
    const bool pulse = flag && on;  // the mixer's add sits inside its strip test
    q.kerb_flag_off += flag && !on;
    const float scale = Fin(KerbScale(base)), bal = Fin(KerbBalance(base));
    const float heavy = std::min(g_k.mix_c2 - bal, g_k.mix_c1);
    const float light = bal - g_k.mix_c1 > 0.0f ? bal - g_k.mix_c1 : g_k.mix_c0;
    f.kerb = pulse ? Unit(scale * std::max(heavy, light)) : 0.0f;
    f.kerb_steady = on ? Unit(scale * std::max(heavy, light)) : 0.0f;
    q.kerb_on += on;
    q.kerb_steps += pulse;
    if (pulse && !c.kerb_prev) {
      ++q.kerb_pulses;
      if (c.kerb_rise_n != INT32_MIN) {
        const uint32_t gap = uint32_t(n - c.kerb_rise_n);
        q.kerb_gap_min = std::min(q.kerb_gap_min, gap);
        q.kerb_gap_max = std::max(q.kerb_gap_max, gap);
      }
      c.kerb_rise_n = n;
    }
    c.kerb_prev = pulse;
    q.kerb_max = std::max(q.kerb_max, f.kerb);
    q.kerb_scale = scale;
    q.kerb_bal = bal;
  }
  // pgr4_haptics_r2_gear_kick: the mixer's gear kick [3] (car +0x338), as sub_822DEF08 adds it.
  f.gear = Unit(Fin(F32(p + 0x338)));
  q.gear_max = std::max(q.gear_max, f.gear);
  q.gear_steps += Level(f.gear) >= 1;
  q.gear_impulse = Fin(F32(cd + 0x1E4)) * Fin(F32(G(base, 0x82258A40)));
  q.gear_falloff = Fin(F32(cd + 0x1E8));
  f.speed = av;
  f.collision_falloff = CollisionFallOff(base);
  f.valid = true;
  c.feel = f;
}

// The cut flag's rises: the limiter's period (both vehicles); the runs of cuts
// (pgr4_haptics_r2_limiter_rhythm, read for a car only).
void LimiterEdge(Capture& c, bool cut, bool lim, bool lim_xb, float revs, float throttle, int32_t n, Feel& f) {
  Capture::Q& q = c.q;
  // An Xbox or other pad's run, from its own flag (lim_xb), by the same rule.
  if (c.lim_run_xb && !cut && !c.cut && revs < c.lim_revs) c.lim_run_xb = false;
  if (cut && !c.cut && lim_xb) c.lim_run_xb = true;
  // A run ends when the engine slows through a step whose flag was down at its start and end.
  if (c.lim_run && !cut && !c.cut && revs < c.lim_revs) {
    c.lim_run = false;
    c.run_period = 0;
    ++q.run_ends;
    q.run_ends_full += throttle >= 1.0f;
  }
  if (cut && !c.cut) {
    if (lim) {
      if (c.lim_rise_n != INT32_MIN && n > c.lim_rise_n) {
        c.period = n - c.lim_rise_n;
        q.period_min = std::min(q.period_min, c.period);
        q.period_max = std::max(q.period_max, c.period);
      }
      if (c.lim_run && c.lim_rise_n != INT32_MIN && n > c.lim_rise_n) {
        c.run_period = n - c.lim_rise_n;
      } else {
        c.run_period = 0;
        ++q.runs;
      }
      c.lim_run = true;
      c.lim_rise_n = n;
      ++q.lim_rises;
    } else {
      ++q.shift_rises;
    }
  }
  c.cut = cut;
  c.lim_revs = revs;
  q.run_steps += c.lim_run;
  f.limiter_rate = c.run_period > 0 ? float(1.0 / (double(c.run_period) * kStep)) : 0.0f;
  if (f.limiter_rate > 0.0f) {
    q.rate_min = std::min(q.rate_min, f.limiter_rate);
    q.rate_max = std::max(q.rate_max, f.limiter_rate);
  }
  // R2 vibrates while the game's cut is up and only then (06/12 19:06: held for the period
  // between two rises, it stayed on for up to 1112 steps after a single rise): the cuts' own
  // rhythm is the flag's own up and down. A car with pgr4_haptics_r2_limiter_rhythm: the run.
  f.limiter = lim;
  f.limiter_run = c.lim_run;
  f.limiter_xb = lim_xb;
  f.limiter_run_xb = c.lim_run_xb;
}

// A bike's physics at the end of a step (see the head of this file).
void CaptureBike(PPCContext& ctx, uint8_t* base, Capture& c, int32_t n) {
  Capture::Q& q = c.q;
  ++q.steps;
  Feel f;
  const uint32_t state = c.vehicle + 3520;
  const uint32_t veh = U32(G(base, state) + 16);
  const uint32_t pa = Guest(veh) ? U32(G(base, veh) + 3200) : 0;
  if (!Guest(veh) || !Guest(pa)) {
    ++q.bad_car;
    c.feel = Feel{};
    return;
  }
  const uint8_t* v = G(base, veh);
  const uint8_t* P = G(base, pa);
  const float vx = Fin(F32(v + 464)), vy = Fin(F32(v + 468)), vz = Fin(F32(v + 472));
  const float speed = std::sqrt(vx * vx + vy * vy + vz * vz);
  const float throttle = Unit(F32(v + 3216)), lever = Unit(F32(v + 3220));
  const float front_brake = Unit(F32(v + 4004)), clutch = Unit(F32(v + 3168));
  const float limiter_rpm = Fin(F32(P + 0x15C)), power_cut = Fin(F32(P + 0x168));
  const float rf = Fin(F32(P + 0x54)), rr = Fin(F32(P + 0x58));
  const float slip_scale = Fin(F32(P + 0x1E8));
  q.speed_max = std::max(q.speed_max, speed);
  q.throttle_max = std::max(q.throttle_max, throttle);
  q.lever_max = std::max(q.lever_max, lever);
  q.front_brake_max = std::max(q.front_brake_max, front_brake);
  q.limiter_rpm = limiter_rpm;
  q.power_cut = power_cut;
  q.front_radius = rf;
  q.rear_radius = rr;
  if (!(rf > 0.0f) || !(rr > 0.0f) || !(limiter_rpm > 0.0f)) {
    ++q.bad_car;
    c.feel = Feel{};
    return;
  }
  // The engine's speed as the bike mixer reads it (its gearbox at the vehicle + 3152).
  float rpm = 0.0f;
  if (U32(v + 3152) && U32(v + 3156)) {
    PPCContext call = ctx;
    call.r3.u64 = veh + 3152;
    sub_822FAEB8(call, base);  // reads only (read in full 04/12/2026)
    rpm = std::max(Fin(float(call.f1.f64)), 0.0f);
    q.rpm_min = std::min(q.rpm_min, rpm);
    q.rpm_max = std::max(q.rpm_max, rpm);
  } else {
    ++q.rpm_skipped;
  }
  // L2's resistance: the front brake follows the lever in a straight line, up to
  // pgr4_haptics_bike_l2_top steps of 8.
  const float l2_top = Top(TopSteps(true, false));
  q.l2_top = l2_top;
  for (int z = 0; z < 10; ++z) {
    f.l2[z] = Level((float(z) + 0.5f) / 10.0f * l2_top);
    q.l2_zones8[z] = Level((float(z) + 0.5f) / 10.0f);
  }
  std::memcpy(q.l2_zones, f.l2, sizeof(q.l2_zones));
  // L2's vibration: the share of the front brake the game's tyre takes away for its slip.
  const uint8_t* wf = v + 2192;
  // sub_822FA910's scale for a wheel: +0x1E8 x (+0x200 for the wheel whose index (+4) is 0, else
  // +0x204), the wheel's index read as the game reads it.
  const auto wheel_scale = [&](const uint8_t* w) {
    return slip_scale * Fin(F32(P + (U32(w + 4) == 0 ? 0x200 : 0x204)));
  };
  const float front_scale = wheel_scale(wf);
  if (wf[428] && front_brake > 0.0f && front_scale > 0.0f) {
    const float x = Unit(std::fabs(Fin(F32(wf + 152))) / front_scale);
    q.front_x_max = std::max(q.front_x_max, x);
    f.lock = x;
    f.lock_xb = x;
    f.lock_hz = speed / (kTwoPi * rf);
    if (Level(f.lock)) {
      q.lock_max = std::max(q.lock_max, f.lock);
      q.lock_hz_min = std::min(q.lock_hz_min, f.lock_hz);
      q.lock_hz_max = std::max(q.lock_hz_max, f.lock_hz);
    }
  }
  // R2: the rear wheel's spin, as the bike mixer computes it.
  const float rear_scale = wheel_scale(v + 2672);
  if (v[0xC1C] && U32(v + 0xC18) != 3 && rear_scale > 0.0f) {
    f.spin = Unit((std::fabs(Fin(F32(v + 0xBF0))) / rear_scale - Fin(F32(P + 0x25C))) *
                  Fin(F32(P + 0x260)));
    f.spin_hz = speed / (kTwoPi * rr);
    q.spin_src_max = std::max(q.spin_src_max, f.spin);
    if (Level(f.spin)) {
      q.spin_hz_min = std::min(q.spin_hz_min, f.spin_hz);
      q.spin_hz_max = std::max(q.spin_hz_max, f.spin_hz);
    }
  }
  // R2: the limiter (the gearbox's cut flag, vehicle +3152 +28). The flag also rises at each gear
  // change (the 00:33 test): the limiter's cut is one that rises with the engine at limiterRPM or
  // over and the gear held, and stays the limiter's while the gear holds. (Until 07/12/2026 00:10
  // every step was given as the limiter's, R2 vibrating at every tick; until 00:32 every cut.)
  const bool cut = v[3152 + 28] != 0;
  const int32_t gear = int32_t(U32(v + 3152 + 12));
  const bool shifted = c.bike_gear != INT32_MIN && gear != c.bike_gear;
  q.bike_shifts += shifted;
  q.bike_gear_lo = std::min<int>(q.bike_gear_lo, gear);
  q.bike_gear_hi = std::max<int>(q.bike_gear_hi, gear);
  if (cut && !c.cut) {
    const float ratio = rpm / limiter_rpm;
    c.bike_lim_cut = rpm >= limiter_rpm && !shifted;
    if (c.bike_lim_cut) {
      ++q.bike_lim_rises;
      q.bike_lim_ratio_min = std::min(q.bike_lim_ratio_min, ratio);
      q.bike_lim_ratio_max = std::max(q.bike_lim_ratio_max, ratio);
    } else {
      ++q.bike_shift_rises;
      q.bike_shift_ratio_min = std::min(q.bike_shift_ratio_min, ratio);
      q.bike_shift_ratio_max = std::max(q.bike_shift_ratio_max, ratio);
    }
  }
  if (shifted) c.bike_lim_cut = false;
  c.bike_gear = gear;
  // pgr4_haptics_bike_limiter_only (a DualSense) and pgr4_haptics_xbox_bike_limiter_only (an Xbox or
  // other pad): the limiter's cuts only, each profile its own flag.
  const bool lim = cut && c.bike_lim_cut;
  const bool lim_xb = cut && c.bike_lim_cut;
  q.cut_steps += cut;
  q.lim_steps += lim;
  LimiterEdge(c, cut, lim, lim_xb, rpm, throttle, n, f);
  // pgr4_haptics_bike_gear_kick: the bike mixer's gear kick [3] (the state bike +0xDC0, + 12).
  {
    const uint8_t* st = G(base, state);
    const float g3 = Fin(F32(st + 12));
    const float fall = Fin(F32(P + 0x2A0)), bal = Fin(F32(P + 0x2A4)), scale = Fin(F32(P + 0x2A8));
    const float k = std::clamp(scale * g3, 0.0f, 1.0f);
    f.gear = Unit(k * std::max(bal, 1.0f - bal));
    f.gear_comb = true;
    q.bike_g3_max = std::max(q.bike_g3_max, g3);
    q.bike_g3_veh_max = std::max(q.bike_g3_veh_max, Fin(F32(v + 0xDCC)));
    q.bike_same = veh == c.vehicle;
    q.bike_share_max = std::max(q.bike_share_max, f.gear);
    q.bike_share_steps += Level(f.gear) >= 1;
    q.bike_gfall = fall;
    q.bike_gbal = bal;
    q.bike_gscale = scale;
  }
  // pgr4_haptics_kerb: the bike mixer's source 3 for the strips (6, 17), as it computes it.
  {
    const float k27c = Fin(F32(P + 0x27C)), k284 = Fin(F32(P + 0x284)), k288 = Fin(F32(P + 0x288));
    const float k28c = Fin(F32(P + 0x28C)), k290 = Fin(F32(P + 0x290));
    const int32_t single = int32_t(U32(P + 0x2C4));
    const float step = F32(G(base, 0x82001170));  // 1/60
    float light = 0.0f, heavy = 0.0f, crest_l = 0.0f, crest_h = 0.0f;
    bool on = false;
    if ((single == 3 || single == -1) && k290 != 0.0f) {
      for (int w = 0; w < 2; ++w) {
        const uint8_t* wh = v + 2192 + 480 * w;
        if (!wh[428]) continue;
        const uint32_t code = U32(wh + 420);
        if (code < 32) q.kerb_codes |= 1u << code;
        if (code != 6 && code != 17) continue;
        on = true;
        const float x = std::sin(float(n - 1) * step / k290 * speed);
        const float a = std::clamp(std::max(k27c * speed * x - k284, 0.0f) * k288, 0.0f, 1.0f);
        const float bl = a * k28c, bh = a * (1.0f - k28c);
        const float crest = std::clamp(std::max(k27c * speed - k284, 0.0f) * k288, 0.0f, 1.0f);
        q.kerb_peak_max = std::max(q.kerb_peak_max, crest * std::max(k28c, 1.0f - k28c));
        light = light + bl - light * bl;
        heavy = heavy + bh - heavy * bh;
        const float cl = crest * k28c, ch = crest * (1.0f - k28c);  // the wave at its crest
        crest_l = crest_l + cl - crest_l * cl;
        crest_h = crest_h + ch - crest_h * ch;
      }
    }
    f.kerb = Unit(std::max(light, heavy));
    f.kerb_steady = Unit(std::max(crest_l, crest_h));
    const bool pulse = Level(f.kerb) >= 1;
    // The probe: a run on the strip as long as the wave's own period (2 pi +0x290 / |v|, in steps
    // of the counter's 1/60) whose crest is at a step or more must reach a step.
    if (on) {
      ++c.kerb_run;
      c.kerb_run_hit |= pulse;
      const float crest = std::clamp(std::max(k27c * speed - k284, 0.0f) * k288, 0.0f, 1.0f);
      const float period = speed > 0.0f && step > 0.0f
                               ? kTwoPi * std::fabs(k290) / speed / step
                               : 1e9f;
      if (!c.kerb_run_done && !c.kerb_run_hit && float(c.kerb_run) > period &&
          Level(crest * std::max(k28c, 1.0f - k28c))) {
        ++q.kerb_crest_missed;
        c.kerb_run_done = true;
      }
    } else {
      c.kerb_run = 0;
      c.kerb_run_hit = c.kerb_run_done = false;
    }
    q.kerb_on += on;
    q.kerb_steps += pulse;
    if (pulse && !c.kerb_prev) {
      ++q.kerb_pulses;
      if (c.kerb_rise_n != INT32_MIN) {
        const uint32_t gap = uint32_t(n - c.kerb_rise_n);
        q.kerb_gap_min = std::min(q.kerb_gap_min, gap);
        q.kerb_gap_max = std::max(q.kerb_gap_max, gap);
      }
      c.kerb_rise_n = n;
    }
    c.kerb_prev = pulse;
    q.kerb_max = std::max(q.kerb_max, f.kerb);
    if (on && k290 != 0.0f)
      q.kerb_hz_max = std::max(q.kerb_hz_max, speed / (kTwoPi * std::fabs(k290)));
    q.kerb_k[0] = k27c;
    q.kerb_k[1] = k284;
    q.kerb_k[2] = k288;
    q.kerb_k[3] = k28c;
    q.kerb_k[4] = k290;
    q.kerb_single = single;
  }
  f.limiter_hz = rpm / 60.0f;
  // R2's resistance: the bike's throttle goes to its engine in a straight line (sub_822F5750:
  // vehicle +4008 eases toward the throttle +3216), up to pgr4_haptics_bike_r2_top steps of 8.
  const float top = float(TopSteps(true, true)) / 8.0f;
  for (int z = 0; z < 10; ++z) f.r2[z] = (float(z) + 0.5f) / 10.0f * top;
  q.bike_r2_top = top;
  // The bike mixer's engine source (sub_822F79D8, source 2), the throttle not read: the coils'
  // engine share (pgr4_haptics_bike_coil_engine_mix).
  f.engine_mix = Unit(std::max(((1.0f - clutch * Fin(F32(P + 0x274))) * rpm / limiter_rpm -
                                Fin(F32(P + 0x268))),
                               0.0f) *
                      Fin(F32(P + 0x26C)));
  f.engine_bal = Fin(F32(P + 0x270));  // pgr4_haptics_xbox_bike_engine_scale: the light motor's share
  q.bike_mix_max = std::max(q.bike_mix_max, f.engine_mix);
  q.bike_mix_min = std::min(q.bike_mix_min, f.engine_mix);
  f.collision_falloff = CollisionFallOff(base);
  f.valid = true;
  c.feel = f;
}

void ResetCapture(Capture& c, uint32_t vehicle, bool bike) {
  const Link link = c.link;
  const Capture::Q q = c.q;
  c = Capture{};
  c.link = link;
  c.q = q;
  c.vehicle = vehicle;
  c.bike = bike;
}

// ---- The render thread (every 4 ms of real time; its data are the game's latest step) ----
struct PadOut {
  bool owned = false, body_owned = false, audio_kept = false, report_valid = false;
  uint16_t sent[2] = {};
  uint16_t tsent[2] = {};  // the impulse triggers' levels last sent (pgr4_haptics_xbox_triggers)
  bool it_abs_prev = false;
  // pgr4_haptics_xbox_trigger_min: per trigger ticks at a7's least or more, ticks under it (cut to
  // 0), ticks a level under it was sent (a fault).
  uint32_t mn_on[2] = {}, mn_under[2] = {}, mn_sent_under[2] = {};
  // pgr4_haptics_xbox_game_pace: the game's SetState calls seen at the last tick, sends since its
  // last call, ticks a change waited for the game's next call, the longest wait (ms), two sends
  // between two of its calls (a fault), the waiting change's start.
  uint32_t pc_calls = 0, pc_in_call = 0, pc_held = 0, pc_double = 0;
  double pc_wait_max = 0.0, pc_wait_t = 0.0;
  uint32_t pc_slots = 0;  // the slots in this window
  // pgr4_haptics_ds_pace: the game's calls and physics step last seen, a slot this tick, the physics
  // steps in this window's slots and the most in one slot (60).
  uint32_t ds_calls = 0;
  int32_t ds_step = INT32_MIN;
  bool ds_slot_new = false;
  uint32_t ds_steps = 0, ds_step_jump_max = 0, ds_step_jumps = 0;
  // pgr4_haptics_ds_pace: the DualSense's trigger report the same way, in the same slots.
  uint32_t pr_in_call = 0, pr_held = 0, pr_double = 0;
  // pgr4_haptics_ds_off_free_triggers: ticks with DUALSENSE EFFECTS OFF, and those whose report had
  // an effect cut.
  uint32_t ds_off_ticks = 0, ds_off_cut = 0;
  double pr_wait_max = 0.0, pr_wait_t = 0.0;
  // pgr4_haptics_ds_pace: the body's levels handed to the coils, in the same slots: the levels last
  // handed over, changes, a change held for the next slot (ticks), the longest wait (ms), two
  // hand-overs in one slot (a fault), the waiting change's start.
  uint32_t cc_in_slot = 0, cc_updates = 0, cc_held = 0, cc_double = 0;
  double cc_wait_max = 0.0, cc_wait_t = 0.0;
  uint16_t coil_sent[2] = {0, 0};
  bool coil_valid = false;
  // The probe: ticks; per trigger ticks at a level, a7's ndSlip and impulse at most, the level sent
  // at most, starts from 0; the ABS's ticks and its switches on; ticks held by the 1 % rule, sends.
  uint32_t it_ticks = 0, it_on[2] = {}, it_starts[2] = {}, it_abs = 0, it_abs_starts = 0, it_held = 0;
  uint32_t it_sends = 0, it_over = 0;
  // Ticks each source gave its trigger's level (0 a7 L, 1 a7 R, 2 limiter, 3 pop, 4 gear, 5 knock,
  // 6 strip) and its level (0-1) at most.
  uint32_t it_src[7] = {};
  // pgr4_haptics_xbox_trigger_side: ticks its level was past 0 and ticks it gave the right trigger's
  // level; the rear's x and its level at most.
  uint32_t sd_on = 0, sd_won = 0;
  // pgr4_haptics_xbox_trigger_grip_only: per event (limiter, pop, gear, knock, strip) ticks it was
  // cut and ticks it was kept (standing still); ticks standing still.
  uint32_t go_cut[5] = {}, go_kept[5] = {}, still_ticks = 0;
  float sd_x_max = 0, sd_lvl_max = 0;
  float it_src_max[7] = {};
  float it_nd_max[2] = {}, it_imp_max[2] = {}, it_out_max[2] = {};
  Report report{};
  int kind = 0;
  double probe_t = 0.0;
  uint32_t game_calls0 = 0;
  // Probe (development): this window's counts.
  uint32_t ticks = 0, owned_ticks = 0, sends = 0, reports = 0, kept_ticks = 0, coil_ticks = 0;
  // pgr4_haptics_bike_coil_engine_mix: ticks the coils' engine gain was dosed, its range over the
  // family's full gain.
  uint32_t eng_mix_ticks = 0;
  float eng_mix_min = 1e9f, eng_mix_max = 0.0f;
  // pgr4_haptics_bike_coil_engine_scale: the bike's coil ticks, those with the scale applied, its
  // value (last), the engine gain sent over full (range), ticks where the gain sent is not full x
  // the game's share x the scale.
  uint32_t bike_coil_ticks = 0, eng_scale_ticks = 0, eng_scale_bad = 0;
  float eng_scale = -1.0f, bk_sent_min = 1e9f, bk_sent_max = 0.0f;
  // The coils over Bluetooth: ticks with them (the levels sent 0), and among them
  // those with a level the coils play instead (a side's byte 1 or more).
  uint32_t bt_ticks = 0, bt_levels = 0;
  uint8_t r2_lim_lvl = 0;  // the limiter's strength last sent (probe)
  uint32_t l2_resist = 0, l2_vib = 0, r2_limiter = 0, r2_spin = 0, r2_resist = 0;
  // pgr4_haptics_l2_top / pgr4_haptics_r2_top (a bike's L2: pgr4_haptics_bike_l2_top): zones sent
  // resisting over their top (R2 a car's, the gear kick's share not counted), zone-ticks.
  uint32_t l2_over = 0, r2_over = 0;
  // pgr4_haptics_r2_grip: ticks R2 vibrated for it (its level, Hz), ticks it was due with nothing
  // placed before it and R2 not vibrating (a fault).
  uint32_t r2_grip = 0, r2_grip_missed = 0;
  uint8_t r2_grip_lvl = 0;
  float r2_grip_hz_min = 1e9f, r2_grip_hz_max = 0;
  // pgr4_haptics_slide / pgr4_haptics_knock: ticks with R2 on the marks, ticks a mark with the
  // throttle pressed was not carried; ticks both triggers hardened, their level at most.
  uint32_t r2_slide = 0, slide_missed = 0, knock_ticks = 0;
  // pgr4_haptics_r2_limiter_rhythm: R2's limiter ticks at the cuts' rate; pgr4_haptics_r2_gear_kick:
  // ticks R2 kicked, its level at most; pgr4_haptics_r2_slide_soft: ticks R2 softened by a mark, the
  // last one's zones (its shape, then as sent) and mark.
  uint32_t r2_rate = 0, r2_gear = 0, r2_soft = 0;
  uint8_t r2_gear_lvl_max = 0, r2_soft_full[10] = {}, r2_soft_sent[10] = {};
  float r2_soft_mark = 0.0f;
  // pgr4_haptics_r2_slide_pulse_first: ticks R2's softened resistance went over the wheelspin's,
  // over the rear grip's; ticks a softening due was not sent (a fault).
  uint32_t pl_over_spin = 0, pl_over_grip = 0, pl_first_missed = 0;
  // pgr4_haptics_r2_slide_soft_weighted: ticks softened (R2 free in them), at the finger's zone the
  // steps lost at most and in all, the share kept at least, the marks, the weight; the last tick's
  // step at the finger, its own and as sent.
  uint32_t so_ticks = 0, so_free = 0, so_lost_sum = 0;
  int so_lost_max = 0;
  float so_keep_min = 1.0f, so_mark_min = 1e9f, so_mark_max = 0, so_scale = 0;
  uint8_t so_finger_own = 0, so_finger_sent = 0;
  // pgr4_haptics_r2_slide_soft_steps_down / _up: each zone's softening depth as sent (steps of 8) and the physics
  // step it was last moved at (both carried across windows); the probe: ticks held apart from the
  // depth due, steps moved down / up, the largest move in one physics step, moves over one a step
  // (a fault).
  uint8_t st_loss[10] = {};
  int32_t st_n = INT32_MIN;
  uint32_t st_held = 0, st_down = 0, st_up = 0, st_over = 0;
  int st_move_max = 0;
  uint8_t knock_lvl_max = 0;
  uint32_t surf_sent = 0;  // ticks with the wheel sound's knocks
  float eng_ease = 0.0f;                   // the engine layer eased (pgr4_haptics_body_engine)
  double eng_t = 0.0;
  float eng_sent_max = 0.0f;
  // pgr4_haptics_xbox_bike_engine_scale: ticks sent, the heavy and light motors' engine at most, the
  // bike's engine share at most and its balance's range.
  uint32_t xbe_ticks = 0;
  float xbe_heavy = 0.0f, xbe_light = 0.0f, xbe_share = 0.0f, xbe_bal_min = 1e9f, xbe_bal_max = -1e9f;
  uint32_t eng_ticks = 0;  // ticks the engine layer reaches the report's byte 1 or more
  double eng_on_t = 0.0;   // the last tick the engine layer's target was over 0
  // Driving (over 2 m/s): ticks; with a side's report byte 1 or more, sent and by part (the game's
  // levels, the road oscillation, the engine layer); the bytes' sums; the engine layer still at a
  // byte after its fade.
  uint32_t mv_ticks = 0, mv_sent = 0, mv_game = 0, mv_road = 0, mv_engine = 0, eng_late = 0;
  uint64_t mv_sum[2] = {};
  uint16_t glo_max = 0, ghi_max = 0, lo_max = 0, hi_max = 0;
  uint32_t not_owned[4] = {};  // master off, not ENHANCED, no vehicle, not a DualSense
  // pgr4_haptics_r2_pop_kick: ticks with a new pop peak, ticks holding the last one, the longest
  // wait between two (ms), ticks past the time rendered with no new one (0 then); the raw peak at most; ticks a pop makes a step or more; kicks (count,
  // length min-max in ms, level at most), ticks R2 kicked by a pop (during a limiter cut, outside
  // one); ticks a pop at a step did not harden R2 (a fault); ticks with no coils' sound (no pop
  // read).
  uint32_t pop_reads = 0, pop_held = 0, pop_lapsed = 0, pop_ticks = 0, pop_kicks = 0, r2_pop = 0,
           pop_cut = 0, pop_free = 0, pop_missed = 0, pop_no_sound = 0;
  float pop_gap_max_ms = 0, pop_raw_max = 0, pop_len_min_ms = 1e9f, pop_len_max_ms = 0;
  uint8_t pop_lvl_max = 0;
  // pgr4_haptics_motors: the pad owned as a DualSense (coils, triggers) or as another pad (motors
  // alone); ticks owned as another pad; ticks each layer was on the motors and its level at most;
  // ticks a motor was sent under a layer it carries (a fault).
  bool owned_ds = false;
  uint32_t mo_ticks = 0, mo_lock = 0, mo_spin = 0, mo_lim = 0, mo_under = 0;
  float mo_lock_max = 0, mo_spin_max = 0, mo_lim_max = 0;
  // pgr4_haptics_motor_sounds: ticks it ran, ticks with a new read of the sounds, the longest wait
  // between two reads (ms); per class: ticks at a report byte or more, ticks at full, the level at
  // most, the raw peak at most; the rear skid's split (heavy, light) least and most while it is felt.
  uint32_t ms_ticks = 0, ms_reads = 0, ms_on[pgr4_csp::kMos] = {}, ms_full[pgr4_csp::kMos] = {};
  float ms_gap_max_ms = 0, ms_lvl_max[pgr4_csp::kMos] = {}, ms_raw_max[pgr4_csp::kMos] = {};
  float ms_wh_min = 1e9f, ms_wh_max = 0, ms_wl_min = 1e9f, ms_wl_max = 0;
  // The pop's level held on the motors (pgr4_haptics_motor_pop_falloff) and its time; ticks it was
  // sent by its fall alone (over the kick, at a report byte or more); the fall-off read; ticks with
  // the rough rolling on and its scale.
  float mo_pop_hold = 0.0f;
  double mo_pop_t = 0.0;
  uint32_t ms_pop_fell = 0, ms_rough_scaled = 0, ms_road_scaled = 0;
  // pgr4_haptics_motor_road_light: ticks the road went to the light motor alone, the heavy motor
  // sent up to.
  uint32_t rd_light = 0;
  float rd_low_max = 0.0f;
  // pgr4_haptics_motor_skid_scale: ticks a skid was scaled (front or rear, at a byte or more after
  // it), the scale read, the skids' largest before and after it, ticks one went past the scale.
  uint32_t ms_skid_scaled = 0, ms_skid_over = 0;
  float ms_skid_scale = -1.0f, ms_skid_before_max = 0.0f, ms_skid_after_max = 0.0f;
  // pgr4_haptics_motor_pops_idle_only: ticks a pop was on (a report byte or more) before the weight,
  // sent whole (w 1), sent weighted (0 < w < 1), cut (w 0); the weight's range while a pop was on;
  // the pop sent up to, and ticks one was sent with w 0 (fault).
  uint32_t pw_on = 0, pw_whole = 0, pw_part = 0, pw_cut = 0, pw_bad = 0;
  // pgr4_haptics_motor_strips_heavy: ticks the strips' sound went on the heavy motor, its level up to,
  // the heavy motor's level before and after it.
  uint32_t sh_ticks = 0;
  float sh_max = 0.0f, sh_low_before_max = 0.0f, sh_low_max = 0.0f;
  float pw_min = 1e9f, pw_max = 0.0f, pw_sent_max = 0.0f;
  float ms_pop_fo_min = 1e9f, ms_pop_fo_max = 0.0f;
  // Events ended (a class from a report byte up to back under it): count, their peaks' sum and least.
  uint32_t ms_events[pgr4_csp::kMos] = {};
  float ms_ev_peak_sum[pgr4_csp::kMos] = {}, ms_ev_peak_min[pgr4_csp::kMos] = {1e9f, 1e9f, 1e9f, 1e9f, 1e9f,
                                                                               1e9f, 1e9f, 1e9f, 1e9f, 1e9f};
};
PadOut g_out[4];
// pgr4_haptics_r2_pop_kick, kept across the probe's windows: the last pop peak, when it came and
// until when it holds (the time the coils rendered with it), the kick under way and when it began.
struct PopHold {
  float peak = 0.0f;
  double read_t = 0.0, until = 0.0, kick_t = 0.0;
  bool kicking = false;
};
PopHold g_pop_hold[4];
// pgr4_haptics_motor_sounds: the sounds' peaks as read, each with its time, kept over the game's
// rumble period (1/30 s: its pad mixer once every two 1/60 s physics steps); one per sounds' slot
// (pgr4_csp::SlotOf: per pad, or one for every pad).
struct MoHist {
  static constexpr int kN = 32;  // 128 ms of 4 ms ticks
  double t[kN] = {};
  float pk[kN][pgr4_csp::kMoHeard] = {};
  int head = 0;
  double last_read = 0.0;
};
MoHist g_mo_hist[pgr4_csp::kSlots];
constexpr double kGameRumblePeriod = 2.0 / 60.0;
const char* const kMoNames[pgr4_csp::kMos] = {"crash",     "scrape", "landing", "surfaces", "skid front",
                                              "skid rear", "pops",   "rough rolling", "rumble strips",
                                              "road rolling"};
// pgr4_haptics_motor_sounds' probe: each class's event under way (its level at a report byte or
// more) and its peak, per pad, across the probe's windows.
struct MoEvent {
  bool on[pgr4_csp::kMos] = {};
  float peak[pgr4_csp::kMos] = {};
};
MoEvent g_mo_ev[4];

// The coils' families: those whose physics the game's own rumble mixer feels (D:822def08,
// D:822f79d8; docs/haptique_v2_donnees_jeu.md 2.7 and 3), at 1 / FilterLimiter's knee.
void Families(bool bike, float* gain) {
  const float g = 1.0f / pgr4_csp::kFilterLimiterKnee;  // pgr4_haptics_coils_full
  for (int f = 0; f < pgr4_csp::kFams; ++f) gain[f] = 0.0f;
  gain[pgr4_csp::kWheel] = g;      // rough ground, puddles: the wheels' rolling on each surface
  gain[pgr4_csp::kBodywork] = g;   // suspension, rumble strips: the wheels' knocks
  gain[pgr4_csp::kSkid] = g;       // the tyres' slides and spins
  gain[pgr4_csp::kCollision] = g;  // its crash source [2]
  gain[pgr4_csp::kGear] = g;       // its gear change source [3]
  if (bike) gain[pgr4_csp::kEngine] = g;  // the bike's mixer's engine source
  gain[pgr4_csp::kLimiter] = g;  // the exhaust pops (pgr4_haptics_coil_pops)
}

PadOut NextWindow(const PadOut& o, double now, uint32_t calls) {
  PadOut next;
  next.owned = o.owned;
  next.body_owned = o.body_owned;
  next.audio_kept = o.audio_kept;
  next.report_valid = o.report_valid;
  next.sent[0] = o.sent[0];
  next.sent[1] = o.sent[1];
  next.tsent[0] = o.tsent[0];
  next.tsent[1] = o.tsent[1];
  next.it_abs_prev = o.it_abs_prev;
  next.pc_calls = o.pc_calls;
  next.pc_in_call = o.pc_in_call;
  next.pc_wait_t = o.pc_wait_t;
  next.ds_calls = o.ds_calls;
  next.ds_step = o.ds_step;
  next.pr_in_call = o.pr_in_call;
  next.pr_wait_t = o.pr_wait_t;
  next.cc_in_slot = o.cc_in_slot;
  next.cc_wait_t = o.cc_wait_t;
  next.coil_sent[0] = o.coil_sent[0];
  next.coil_sent[1] = o.coil_sent[1];
  next.coil_valid = o.coil_valid;
  next.report = o.report;
  next.kind = o.kind;
  next.owned_ds = o.owned_ds;
  next.eng_ease = o.eng_ease;
  next.eng_t = o.eng_t;
  next.eng_on_t = o.eng_on_t;
  next.mo_pop_hold = o.mo_pop_hold;
  next.mo_pop_t = o.mo_pop_t;
  std::memcpy(next.st_loss, o.st_loss, sizeof(next.st_loss));
  next.st_n = o.st_n;
  next.probe_t = now;
  next.game_calls0 = calls;
  return next;
}

// The probe (development): once a second for a pad with a vehicle or owned, in values.
void ProbeLine(int pad, PadOut& o, double now) {
  Capture::Q q;
  Link link;
  bool bike = false;
  int period = 0;
  {
    std::lock_guard lock(g_mutex);
    Capture& c = g_cap[pad];
    q = c.q;
    c.q = Capture::Q{};
    link = c.link;
    bike = c.bike;
    period = c.period;
  }
  Gate& g = g_gate[pad];
  const uint32_t gate_calls = g.calls.exchange(0), gate_open = g.open_calls.exchange(0);
  const bool enhanced = g.enhanced.load();
  std::string faults;
  const auto fault = [&](const std::string& w) { faults += (faults.empty() ? "" : "; ") + w; };
  uint16_t lo = 0, hi = 0;
  const uint32_t calls = rex_input_title_game_levels(uint32_t(pad), &lo, &hi);
  const auto mm = [](float a, float b) { return a > b ? 0.0f : a; };
  std::string t = fmt::format(
      "PGR4 haptics: pad {} {} ({}), {} {:08X} linked at step {}; {} ticks, owned {}; not owned: "
      "master off {}, not ENHANCED {}, no vehicle {}, neither a DualSense nor an Xbox pad {}; the game's "
      "send gate open in {} of {} calls; mixer {} calls ({} active, {} driving); {} steps (car data "
      "unusable {})",
      pad, o.kind == 2 ? "DualSense" : o.kind == 1 ? "Xbox" : "no pad",
      enhanced ? "ENHANCED" : "not ENHANCED", bike ? "bike" : "car", link.vehicle, link.n, o.ticks,
      o.owned_ticks, o.not_owned[0], o.not_owned[1], o.not_owned[2], o.not_owned[3], gate_open,
      gate_calls, q.mixer_calls, q.mixer_active, q.mixer_driving, q.steps, q.bad_car);
  // The car mixer by source (OnCarMixerRun): heavy / light motor, each source's passes, mean while
  // on, largest, passes it was the largest; the game's totals.
  if (q.mx_runs) {
    t += fmt::format("; the game's mixer by source ({} passes; heavy / light: passes on, mean while on, largest, "
                     "passes the largest):",
                     q.mx_runs);
    for (int i = 0; i < kMxSrc; ++i) {
      if (!q.mx_on[i][0] && !q.mx_on[i][1]) continue;
      t += fmt::format(" {} {} {:.3f} {:.3f} {} / {} {:.3f} {:.3f} {},", kMxName[i], q.mx_on[i][0],
                       q.mx_on[i][0] ? q.mx_sum[i][0] / float(q.mx_on[i][0]) : 0.0f, q.mx_max[i][0], q.mx_top[i][0],
                       q.mx_on[i][1], q.mx_on[i][1] ? q.mx_sum[i][1] / float(q.mx_on[i][1]) : 0.0f, q.mx_max[i][1],
                       q.mx_top[i][1]);
    }
    t += fmt::format(" the game's totals heavy mean {:.3f} up to {:.3f} (over 1 before its bound {}), light mean {:.3f} "
                     "up to {:.3f} (over 1 {}); the heavy motor erased by the front right wheel's rough ground {} "
                     "passes (up to {:.3f}); debug levels {}; recomputed against the game: differing {} (up to {:.5f})",
                     q.mx_out_sum[0] / float(q.mx_runs), q.mx_out_max[0], q.mx_over[0],
                     q.mx_out_sum[1] / float(q.mx_runs), q.mx_out_max[1], q.mx_over[1], q.mx_erased,
                     q.mx_erased_max, q.mx_debug, q.mx_differ, q.mx_gap_max);
    t += fmt::format("; the gear change out of a DualSense's body (pgr4_haptics_ds_body_no_gear): key off {}, "
                     "not a driven DualSense {}, no gear change {}, left as the game's (recomputed apart) {}, debug "
                     "levels {}, taken out {} (the gear change up to {:.3f}; the game's levels up to heavy {:.3f} "
                     "light {:.3f}, sent up to {:.3f} {:.3f}; sent over the game's {})",
                     q.ng_why[0], q.ng_why[1], q.ng_why[2], q.ng_why[3], q.ng_why[4], q.ng_why[5], q.ng_gear_max,
                     q.ng_game_max[0], q.ng_game_max[1], q.ng_sent_max[0], q.ng_sent_max[1], q.ng_over);
    if (q.ng_why[3])
      fault(fmt::format("the gear change left in a DualSense's body in {} passes (the recomputed sum apart from "
                        "the game's)", q.ng_why[3]));
    if (q.ng_over) fault(fmt::format("the gear change taken out raised a level in {} passes", q.ng_over));
    if (q.mx_differ)
      fault(fmt::format("the game's mixer recomputed differs in {} of {} passes (up to {:.5f}; first: {})",
                        q.mx_differ, q.mx_runs, q.mx_gap_max, q.mx_first));
  }
  t += fmt::format(
      "; car: name \"{}\" ({:08X}), speed up to {:.1f} m/s, throttle up to {:.2f}, brake up to {:.2f}, r {:.2f}, tyre "
      "radius {:.3f} m, engineVibrationScale {:.2f}, revLimit {:.0f} rpm, resume fraction {:.3f}",
      q.name, q.name_ptr, q.speed_max, q.throttle_max, q.pedal_max, q.r, q.radius, q.eng_vib, q.rev_limit, q.resume);
  t += fmt::format(
      "; body ({}, the game's levels {}): the game's SetState {} calls, its levels up to low {} high {} (now {} "
      "{}); the "
      "wheel's road oscillation {} (up to {:.3f} in {} steps, at {:.1f}-{:.1f} Hz; its parts up "
      "to: rough ground {:.3f}, rumble strips {:.3f}, springs {:.3f}, chatter {:.3f} (front slide "
      "x up to {:.2f}), knock {:.3f}); sent {} times, up to low {} high {}, last {} {}",
      o.kind == 2 ? "DualSense" : "Xbox/other", o.kind == 2 ? "on" : "off",
      calls - o.game_calls0, o.glo_max, o.ghi_max, lo, hi, o.kind == 2 ? "off" : "on",
      q.road_max, q.road_steps,
      mm(q.road_hz_min, q.road_hz_max), q.road_hz_max, q.rough_max, q.strip_max, q.spring_max,
      q.chatter_max, q.x_max, q.knock_max, o.sends, o.lo_max, o.hi_max, o.sent[0], o.sent[1]);
  // pgr4_haptics_xbox_game_pace (a pad that is not a DualSense).
  // pgr4_haptics_ds_pace (a DualSense: its motors, trigger report and coils' body levels, one slot).
  {
    const int32_t dsp = DsPace();
    const bool pace_on = o.kind == 2 ? (dsp == 30 || dsp == 60) : true;
    if (pace_on && o.pc_double)
      fault(fmt::format("two sends in one slot {} times", o.pc_double));
    if (o.kind == 2 && pace_on && o.pr_double)
      fault(fmt::format("two trigger reports in one slot {} times", o.pr_double));
    if (o.kind == 2 && pace_on && o.cc_double)
      fault(fmt::format("two hand-overs of the body's levels to the coils in one slot {} times", o.cc_double));
    t += fmt::format(
        "; the game's pace ({}) {}{}: {} slots for the game's {} SetState calls{}; motors: {} sends, a change "
        "held for the next slot {} ticks, the longest wait {:.1f} ms, two sends in one slot {}",
        o.kind == 2 ? "DualSense" : "Xbox/other", pace_on ? "on" : "off",
        o.kind == 2 && dsp == 60   ? " at 60 (the game's physics steps)"
        : o.kind == 2 && dsp == 30 ? " at 30 (the game's SetState calls)"
                                   : "",
        o.pc_slots, calls - o.game_calls0,
        o.kind == 2 && dsp == 60 ? fmt::format(" and {} physics steps (slots with more than one {}, the most "
                                               "{})",
                                               o.ds_steps, o.ds_step_jumps, o.ds_step_jump_max)
                                 : std::string(),
        o.sends, o.pc_held, o.pc_wait_max, o.pc_double);
    if (o.kind == 2)
      t += fmt::format(
          "; trigger reports {} (held for the next slot {} ticks, the longest wait {:.1f} ms, two in one slot "
          "{}); the body's levels changed on the coils {} times (held for the next slot {} ticks, the longest "
          "wait {:.1f} ms, two in one slot {}), now {}/{}",
          o.reports, o.pr_held, o.pr_wait_max, o.pr_double, o.cc_updates, o.cc_held, o.cc_wait_max,
          o.cc_double, o.coil_sent[0] >> 8, o.coil_sent[1] >> 8);
    if (o.kind == 2)
      t += fmt::format(
          "; DUALSENSE EFFECTS {} (tops: car L2 {} R2 {}, bike L2 {} R2 {}; pace with OFF {}): OFF {} ticks, "
          "a trigger effect cut {} ticks",
          !REXCVAR_GET(pgr4_rumble_pad_dualsense) ? "OFF"
          : DsProfile() == 1                      ? "LIGHT"
          : DsProfile() == 2                      ? "STRONG"
                                                  : "BALANCED",
          TopSteps(false, false), TopSteps(false, true), TopSteps(true, false), TopSteps(true, true),
          REXCVAR_GET(pgr4_haptics_ds_off_pace), o.ds_off_ticks, o.ds_off_cut);
  }
  // pgr4_haptics_motors (a pad that is not a DualSense).
  t += fmt::format(
      "; motors (not a DualSense): owned {} ticks; lock-up (ABS in it {}) on the light motor {} ticks up to "
      "{:.3f}; spin on the light motor {} ticks up to {:.3f}; limiter on both {} ticks at {:.3f} (now {} of "
      "8); sent under a layer {} ticks",
      o.mo_ticks, REXCVAR_GET(pgr4_haptics_xbox_lock_abs) ? "on" : "off", o.mo_lock, o.mo_lock_max, o.mo_spin,
      o.mo_spin_max, o.mo_lim, o.mo_lim_max, std::clamp<int32_t>(REXCVAR_GET(pgr4_haptics_xbox_limiter_level), 0, 8),
      o.mo_under);
  if (o.mo_under) fault(fmt::format("a motor sent under a layer it carries in {} ticks", o.mo_under));
  // pgr4_haptics_motor_sounds.
  {
    std::string cls;
    for (int c = 0; c < pgr4_csp::kMos; ++c)
      cls += fmt::format("{}{} {} ticks (full {}) up to {:.3f} (raw {:.3f}), events {} (peak mean {:.3f}, least {:.3f})",
                         c ? ", " : "", kMoNames[c], o.ms_on[c], o.ms_full[c], o.ms_lvl_max[c], o.ms_raw_max[c],
                         o.ms_events[c], o.ms_events[c] ? o.ms_ev_peak_sum[c] / float(o.ms_events[c]) : 0.0f,
                         o.ms_events[c] ? o.ms_ev_peak_min[c] : 0.0f);
    t += fmt::format(
        "; motor sounds (pops kicks at {} of 8): {} ticks, sounds read in {} (longest wait {:.1f} ms), the "
        "sounds of slot {}; heavy: crash, scrape, landing, rear skid x its heavy share; light: surfaces, front "
        "skid, rear skid x its light share, rumble strips, road rolling; both: pops, rough rolling; by class: "
        "{}; rear skid's share while felt: heavy {:.2f}-{:.2f}, light {:.2f}-{:.2f}; the engine layer x {:.2f} "
        "(not a DualSense), sent up to {:.3f}; pops falling as the game's knock (CollisionFallOff "
        "{:.2f}-{:.2f}), sent by their fall alone {} ticks; rough rolling x {:.2f} in {} ticks; road rolling "
        "x {:.2f} in {} ticks (the light motor alone {}, the heavy motor up to {:.3f}); skids x {:.2f} "
        "(Tazz's choice) in {} ticks, their level up to {:.3f} before it, {:.3f} after it, past it {} ticks",
        std::clamp<int32_t>(REXCVAR_GET(pgr4_haptics_xbox_pop_level), 0, 8), o.ms_ticks, o.ms_reads,
        o.ms_gap_max_ms, pgr4_csp::SlotOf(pad), cls, mm(o.ms_wh_min, o.ms_wh_max), o.ms_wh_max,
        mm(o.ms_wl_min, o.ms_wl_max), o.ms_wl_max, Unit(float(REXCVAR_GET(pgr4_haptics_motors_engine_scale))),
        o.eng_sent_max, mm(o.ms_pop_fo_min, o.ms_pop_fo_max), o.ms_pop_fo_max, o.ms_pop_fell,
        Unit(float(REXCVAR_GET(pgr4_haptics_motor_rough_scale))), o.ms_rough_scaled,
        Unit(float(REXCVAR_GET(pgr4_haptics_motor_road_scale))), o.ms_road_scaled, o.rd_light, o.rd_low_max,
        o.ms_skid_scale, o.ms_skid_scaled, o.ms_skid_before_max, o.ms_skid_after_max, o.ms_skid_over);
    if (bike)
      t += fmt::format(
          "; the bike's engine on the motors (not a DualSense) x {:.2f}: sent in {} ticks, heavy up to "
          "{:.3f}, light up to {:.3f}, the mixer's engine share up to {:.3f}, its balance {:.3f}-{:.3f}",
          REXCVAR_GET(pgr4_haptics_xbox_bike_engine_scale), o.xbe_ticks, o.xbe_heavy, o.xbe_light, o.xbe_share,
          o.xbe_bal_min > o.xbe_bal_max ? 0.0f : o.xbe_bal_min,
          o.xbe_bal_min > o.xbe_bal_max ? 0.0f : o.xbe_bal_max);
    if (o.ms_skid_over)
      fault(fmt::format("a skid sent past its scale {:.2f} in {} ticks", o.ms_skid_scale, o.ms_skid_over));
    t += fmt::format(
        "; pops standing or at idle (the engine layer's weight): on in {} ticks, sent whole {}, "
        "weighted {}, cut {} (weight {:.2f}-{:.2f}), sent up to {:.3f}",
        o.pw_on, o.pw_whole, o.pw_part, o.pw_cut, mm(o.pw_min, o.pw_max), o.pw_max, o.pw_sent_max);
    if (o.pw_bad) fault(fmt::format("a pop on the motors in {} ticks with the weight at 0", o.pw_bad));
    t += fmt::format(
        "; rumble strips on the heavy motor too: {} ticks, the sound up to {:.3f}, the heavy motor "
        "before it up to {:.3f}, with it up to {:.3f}",
        o.sh_ticks, o.sh_max, o.sh_low_before_max, o.sh_low_max);
    if (o.ms_on[pgr4_csp::kMoStrip] && !o.sh_ticks)
      fault(fmt::format("the strips' sound on the light motor in {} ticks, never on the heavy one",
                        o.ms_on[pgr4_csp::kMoStrip]));
    if (o.ms_ticks && q.steps && !o.ms_reads)
      fault(fmt::format("the motors' sounds never read in {} ticks", o.ms_ticks));
    for (int c = 0; c < pgr4_csp::kMos; ++c)
      if (!std::isfinite(o.ms_raw_max[c])) fault(fmt::format("motor sound {} not finite", kMoNames[c]));
    // pgr4_haptics_motor_strips: the game pulsed for a strip, the sounds were read, its sound never felt.
    if (q.kerb_pulses && o.ms_reads && !o.ms_on[pgr4_csp::kMoStrip])
      fault(fmt::format("{} strip pulses of the game without a rumble strip sound on the light motor",
                        q.kerb_pulses));
    // The fall-off read while pops fell: the game's 0.5 (0x82A8183C); anything else is a wrong read.
    if (o.ms_pop_fo_max > 0.0f && (o.ms_pop_fo_min < 0.0f || o.ms_pop_fo_max >= 1.0f))
      fault(fmt::format("CollisionFallOff out of range ({:.3f}-{:.3f})", o.ms_pop_fo_min, o.ms_pop_fo_max));
  }
  if (o.it_ticks) {
    t += fmt::format(
        "; impulse triggers (a7-impulse, x {:.2f}): {} ticks; LT at a level {} ticks, started from 0 {} "
        "times, ndSlipB up to {:.3f}, impulse up to {:.3f}, sent up to {:.4f}; RT {} ticks, started {} "
        "times, ndSlipA up to {:.3f}, impulse up to {:.3f}, sent up to {:.4f}; ABS in action {} ticks "
        "({} switches on); a wheel's |EC| / tyreSlip up to {:.3f}; held by the 1 % rule {} ticks, sent "
        "{} times; the level given by (ticks, up to) a7 L {} {:.3f}, a7 R {} {:.3f}, limiter {} "
        "{:.3f}, pop {} {:.3f}, gear {} {:.3f}, knock {} {:.3f}, strip {} {:.3f}",
        Unit(float(REXCVAR_GET(pgr4_haptics_xbox_trigger_scale))), o.it_ticks, o.it_on[0], o.it_starts[0],
        o.it_nd_max[0], o.it_imp_max[0], o.it_out_max[0], o.it_on[1], o.it_starts[1], o.it_nd_max[1],
        o.it_imp_max[1], o.it_out_max[1], o.it_abs, o.it_abs_starts, q.nd_max, o.it_held, o.it_sends,
        o.it_src[0], o.it_src_max[0], o.it_src[1], o.it_src_max[1], o.it_src[2], o.it_src_max[2], o.it_src[3],
        o.it_src_max[3], o.it_src[4], o.it_src_max[4], o.it_src[5], o.it_src_max[5], o.it_src[6],
        o.it_src_max[6]);
    // pgr4_haptics_xbox_trigger_side.
    t += fmt::format(
        "; the rear's sideways slide: x up to {:.3f}, at a level {} ticks (up to {:.3f}), giving R's "
        "level {} ticks",
        o.sd_x_max, o.sd_on, o.sd_lvl_max, o.sd_won);
    if (!(o.sd_x_max >= 0.0f) || !std::isfinite(o.sd_x_max)) fault("the rear's sideways slide not finite");
    // pgr4_haptics_xbox_trigger_grip_only.
    t += fmt::format(
        "; grip only: standing still (|v| < MaxSpeedForReverse {:.2f}) {} ticks ({} steps); events cut / "
        "kept standing still: limiter {}/{}, pop {}/{}, gear {}/{}, knock {}/{}, strip {}/{}",
        q.rv_max_speed, o.still_ticks, q.still_steps, o.go_cut[0], o.go_kept[0], o.go_cut[1], o.go_kept[1],
        o.go_cut[2], o.go_kept[2], o.go_cut[3], o.go_kept[3], o.go_cut[4], o.go_kept[4]);
    if (q.steps && !(q.rv_max_speed > 0.0f))
      fault("MaxSpeedForReverse not read");
    if (o.go_kept[2] || o.go_kept[3] || o.go_kept[4])
      fault("a gear change, knock or strip kept in the triggers with grip only");
    // pgr4_haptics_xbox_trigger_min.
    t += fmt::format(
        "; a7's least (0.1): ticks at it or more L {} R {}, under it (cut to 0) L {} R {}, "
        "sent under it L {} R {}",
        o.mn_on[0], o.mn_on[1], o.mn_under[0], o.mn_under[1], o.mn_sent_under[0], o.mn_sent_under[1]);
    if (o.mn_sent_under[0] || o.mn_sent_under[1])
      fault(fmt::format("a trigger sent under a7's least in {} ticks", o.mn_sent_under[0] + o.mn_sent_under[1]));
    // What the pad's driver passed on (pgr4_haptics_xbox_triggers' end of the path).
    uint32_t drv[10] = {};
    rex_input_take_trigger_probe(drv);
    t += fmt::format(
        "; the driver passed on {} trigger changes through WGI ({} failed), {} through SDL ({} refused), "
        "left on in {}, right on in {}, up to {:.4f} {:.4f}, last {:.4f} {:.4f}",
        drv[0], drv[1], drv[2], drv[3], drv[4], drv[5], drv[6] / 65535.0f, drv[7] / 65535.0f,
        drv[8] / 65535.0f, drv[9] / 65535.0f);
    if (drv[1] || drv[3]) fault(fmt::format("the driver failed {} trigger sends (WGI {}, SDL {})", drv[1] + drv[3], drv[1], drv[3]));
    if (o.it_over) fault(fmt::format("an impulse trigger over its scale in {} ticks", o.it_over));
    if (!(q.nd_max >= 0.0f) || !std::isfinite(q.nd_max)) fault("a wheel's |EC| / tyreSlip not finite");
  }
  if (!bike) {
    t += fmt::format(
        "; wheels: |WheelZSlide| up to {:.2f}, free-rolling w r / v {:.3f}-{:.3f} ({} samples), "
        "turns settled past 2 pi {}",
        q.z_max, mm(q.roll_min, q.roll_max), q.roll_max, q.roll_n, q.alias_fix);
    t += fmt::format(
        "; L2: {} ticks resisting, {} vibrating; lock-up slide up to {:.2f} (held to {} of 8: its "
        "vibration up to {:.2f}, {} of 8), the ABS's cut up to "
        "{:.2f}, vibration up to {:.2f} at {:.1f}-{:.1f} Hz; brake calls (steps without {}, past "
        "{}: {}, not finite {})",
        o.l2_resist, o.l2_vib, q.lock_z_max, REXCVAR_GET(pgr4_haptics_l2_lock_vib_top), q.lock_vib_max,
        int(Level(q.lock_vib_max)), q.abs_cut_max, q.lock_max,
        mm(q.lock_hz_min, q.lock_hz_max), q.lock_hz_max, q.no_calls, kMaxCalls, q.overflow,
        q.bad_calls);
    t += fmt::format(
        "; the resistances' tops (steps of 8): L2 {}, R2 {}; last step's zones L2 {} (at 8: {}), "
        "R2 {} (at 8: {}); zones sent over their top: L2 {}, R2 {}",
        std::lround(q.l2_top * 8.0f), std::lround(q.r2_top * 8.0f), ZonesText(q.l2_zones),
        ZonesText(q.l2_zones8), ZonesText(q.r2_zones), ZonesText(q.r2_zones8), o.l2_over, o.r2_over);
    if (o.l2_over || o.r2_over)
      fault(fmt::format("a resistance over its top: L2 {} zone-ticks, R2 {}", o.l2_over, o.r2_over));
    t += fmt::format(
        "; R2 past the rear's grip (by the rear's marks): vibrating {} ticks up to step {} (top {}), "
        "{:.1f}-{:.1f} Hz",
        o.r2_grip, o.r2_grip_lvl, std::clamp<int32_t>(REXCVAR_GET(pgr4_haptics_r2_grip_level), 0, 8),
        mm(o.r2_grip_hz_min, o.r2_grip_hz_max), o.r2_grip_hz_max);
    if (o.r2_grip_missed)
      fault(fmt::format("R2 not vibrating past the rear's grip in {} ticks", o.r2_grip_missed));
    t += fmt::format(
        "; R2: resisting {} ticks (raiseThrottleToPower {:.2f}), limiter {} ticks at step {} (now {}) (cut in {} "
        "steps, the limiter's in {}, its rises {}, other rises {}, between rises {}-{} steps, last "
        "{}), spin {} ticks (up to {:.2f} at {:.1f}-{:.1f} Hz)",
        o.r2_resist, q.p_throttle, o.r2_limiter, o.r2_lim_lvl, REXCVAR_GET(pgr4_haptics_r2_limiter_level), q.cut_steps, q.lim_steps, q.lim_rises, q.shift_rises,
        q.period_min > q.period_max ? 0 : q.period_min, q.period_max, period, o.r2_spin, q.spin_max,
        mm(q.spin_hz_min, q.spin_hz_max), q.spin_hz_max);
    t += fmt::format(
        "; slide (the tyre marks, the game's formula): mark up to {:.3f} in {} steps at a step or more "
        "(brake pressed {}, throttle pressed {}; by wheel FL {} FR {} RL {} RR {}), at {:.1f}-{:.1f} Hz; "
        "wheel updates {}, no marks for the car {} steps; R2 on it {} ticks, the throttle's mark not "
        "carried {} ticks",
        q.mark_max, q.mark_steps, q.mark_brake, q.mark_throttle, q.mark_wheels[0], q.mark_wheels[1],
        q.mark_wheels[2], q.mark_wheels[3], mm(q.mark_hz_min, q.mark_hz_max), q.mark_hz_max, q.mark_updates,
        q.mark_missing, o.r2_slide, o.slide_missed);
    t += fmt::format(
        "; the formula's curve from the game's event tables by wheel updates: the wheel's set {}, another "
        "set of its type {}, another surface's type {}; sliding with no curve read {} wheel updates",
        q.sf_from[0], q.sf_from[1], q.sf_from[2], q.sf_no_curve);
    if (q.sf_no_curve)
      fault(fmt::format("the car slid with no SlideFactor curve read in {} wheel updates", q.sf_no_curve));
    t += fmt::format(
        "; L2 ABS: the ABS taking a step or more of the torque in {} steps (up to {:.2f}), its vibration x "
        "{:.2f} up to {:.2f} ({} of 8; held to {} of 8, before it up to {:.2f}, {} of 8)",
        q.abs_steps, q.abs_cut_max, REXCVAR_GET(pgr4_haptics_l2_abs_vib_scale), q.abs_vib_max,
        int(Level(q.abs_vib_max)), REXCVAR_GET(pgr4_haptics_l2_abs_vib_top), q.abs_vib_raw_max,
        int(Level(q.abs_vib_raw_max)));
    t += fmt::format(
        "; knock: its share up to {:.3f} (CollisionScale {:.2f}, CollisionBalance {:.2f}, "
        "shares heavy {:.2f} light {:.2f}) in {} steps at a step or more; both triggers hardened "
        "{} ticks, up to step {}",
        q.knock_share_max, q.knock_scale, q.knock_bal, q.knock_heavy, q.knock_light, q.knock_steps,
        o.knock_ticks, o.knock_lvl_max);
    t += fmt::format(
        "; rumble strips: a wheel on one in {} steps, the game's pulse in {} steps ({} pulses, "
        "{}-{} steps from one to the next), its share up to {:.3f} (Scale {:.2f}, LRBalance "
        "{:.2f}); surface codes seen {}; the pulse flag left up off the strips in {} steps (not felt, "
        "as the mixer)",
        q.kerb_on, q.kerb_steps, q.kerb_pulses, q.kerb_gap_min > q.kerb_gap_max ? 0 : q.kerb_gap_min,
        q.kerb_gap_max, q.kerb_max, q.kerb_scale, q.kerb_bal, CodesText(q.kerb_codes), q.kerb_flag_off);
    if (q.kerb_steps > q.kerb_on)
      fault(fmt::format("the strip pulse felt in {} steps, more than the {} with a wheel on a strip",
                        q.kerb_steps, q.kerb_on));
    {
      std::string full, sent;
      for (int z = 0; z < 10; ++z) {
        full += fmt::format("{}{}", z ? " " : "", o.r2_soft_full[z]);
        sent += fmt::format("{}{}", z ? " " : "", o.r2_soft_sent[z]);
      }
      t += fmt::format(
          "; R2 limiter rhythm: runs {} (ended by the engine slowing {}, with the throttle full "
          "{}), steps in a run {}, its rate {:.1f}-{:.1f} Hz, R2 at the cuts' rate {} ticks; gear kick: "
          "the game's [3] up to {:.3f} (gearChangeImpulse x 0.0001 = {:.3f}, gearChangeFalloff "
          "{:.2f}) in {} steps at a step or more, R2 kicked {} ticks up to step {}; R2 slide: "
          "softened {} ticks, last at mark {:.2f}: zones {} -> {}",
          q.runs, q.run_ends, q.run_ends_full, q.run_steps, mm(q.rate_min, q.rate_max), q.rate_max, o.r2_rate,
          q.gear_max, q.gear_impulse, q.gear_falloff, q.gear_steps, o.r2_gear, o.r2_gear_lvl_max, o.r2_soft,
          o.r2_soft_mark, full, sent);
      if (q.gear_steps && !o.r2_gear && o.owned_ticks && o.owned_ds)
        fault("a gear kick at a step or more never hardened R2");
      {
        t += fmt::format(
            "; R2 slide first: over the wheelspin {} ticks, over the rear's grip {}, the softening lost {}",
            o.pl_over_spin, o.pl_over_grip, o.pl_first_missed);
        t += fmt::format(
            "; R2 slide softening weighted: {} ticks (R2 free in {}), marks {:.2f}-{:.2f} x {:.2f}, "
            "kept down to {:.2f}, at the finger up to -{} steps (mean -{:.1f}), last {} -> {}",
            o.so_ticks, o.so_free, mm(o.so_mark_min, o.so_mark_max), o.so_mark_max, o.so_scale,
            o.so_ticks ? o.so_keep_min : 1.0f, o.so_lost_max,
            o.so_ticks ? float(o.so_lost_sum) / float(o.so_ticks) : 0.0f, o.so_finger_own,
            o.so_finger_sent);
        t += fmt::format(
            "; R2 softening step by step (firming back {}): held apart from the depth due {} ticks, "
            "zone-steps down {} up {}, the largest move in a physics step {}, over one a step {}",
            REXCVAR_GET(pgr4_haptics_r2_slide_soft_steps_up) ? "stepped" : "at once", o.st_held, o.st_down,
            o.st_up, o.st_move_max, o.st_over);
        if (o.st_over)
          fault(fmt::format("R2's softening moved more than one step a physics step in {} zone-ticks", o.st_over));
        if (o.pl_first_missed)
          fault(fmt::format("R2's slide first: {} ticks the softening did not reach R2's resistance",
                            o.pl_first_missed));
      }
      if (q.steps > q.bad_car &&
          !(q.gear_impulse > 0.0f && q.gear_falloff > 0.0f && q.gear_falloff < 1.0f))
        fault(fmt::format("gear kick values out of range ({:.3f}, {:.2f})", q.gear_impulse,
                          q.gear_falloff));
      if (q.gear_impulse > 0.0f && q.gear_max > q.gear_impulse + 0.001f)
        fault(fmt::format("the gear kick {:.3f} past the car's impulse {:.3f}", q.gear_max,
                          q.gear_impulse));
      // Every cut its own run: the engine slowed between two cuts of one run (the end test wrong).
      if (q.lim_rises >= 4 && q.runs == q.lim_rises)
        fault(fmt::format("each of the {} limiter cuts began its own run", q.lim_rises));
      // A run of cuts held through a whole window with no cut in it is a stuck run.
      if (q.steps >= 50 && q.run_steps >= q.steps && !q.cut_steps)
        fault(fmt::format("a limiter run held {} steps without a cut", q.run_steps));
    }
    if (o.slide_missed)
      fault(fmt::format("the throttle's tyre mark not carried by R2 in {} ticks", o.slide_missed));
    if (q.steps > q.bad_car && q.speed_max > 2.0f && !q.mark_updates)
      fault("no tyre-mark update for the car while it moved");
    if (q.knock_steps && !o.knock_ticks && o.owned_ticks && o.owned_ds)
      fault("a knock at a step or more never hardened the triggers");
    t += fmt::format(
        "; the wheel sound's knocks (an Xbox or other pad's road oscillation): GroundSpeed up to {:.1f} m/s "
        "(|v| up to {:.1f}), paving {} steps ({:.2f} joints due, {} played), entries plates {} manholes {} "
        "gutters {} bridge joints {}, volume up to {:.3f}, knock up to {:.3f}, the oscillation with them up "
        "to {:.3f}; sent in {} ticks",
        q.gs_max, q.speed_max,
        q.pave_steps, q.pave_expect, q.joints, q.entries[0], q.entries[1], q.entries[2],
        q.entries[3], q.sk_vol_max, q.sk_max, q.road_surf_max, o.surf_sent);
    t += fmt::format(
        "; the engine layer: engineVibrationScale {:.2f}, resonance {:.2f} at {:.0f} rpm, "
        "idleRevs {:.0f}; {} steps on (out of range {}), revs {:.0f}-{:.0f}, weight up to {:.2f}, "
        "resonance up to {:.3f}, layer up to {:.3f}; eased and sent at a byte or more in {} ticks, "
        "up to {:.3f}, past its fade {}",
        q.eb_vib, q.eb_res_scale,
        q.eb_res_rpm, q.eb_idle, q.eb_steps, q.eb_out_of_range,
        mm(q.eb_revs_min, q.eb_revs_max), q.eb_revs_max, q.eb_w_max, q.eb_res_max, q.eb_layer_max,
        o.eng_ticks, o.eng_sent_max, o.eng_late);
    t += fmt::format(
        "; driving (over 2 m/s): {} ticks, a side at byte 1 or more in {} (the game's levels in "
        "{}, the road in {}, the engine layer in {}), mean bytes left {:.1f} right {:.1f}",
        o.mv_ticks, o.mv_sent, o.mv_game, o.mv_road, o.mv_engine,
        o.mv_ticks ? double(o.mv_sum[0]) / o.mv_ticks : 0.0,
        o.mv_ticks ? double(o.mv_sum[1]) / o.mv_ticks : 0.0);
    if (o.eng_late)
      fault(fmt::format("the engine layer still felt {} ticks past its fade", o.eng_late));
    if (q.steps > q.bad_car && q.eb_out_of_range == q.steps - q.bad_car)
      fault("the car's engine vibration values out of the 115 cars' ranges");
    // A layer while driving off idle (over 2 m/s and over 1.4 idleRevs) is a wrong weight.
    if (q.eb_bad) fault(fmt::format("the engine layer on in {} steps driving off idle", q.eb_bad));
    // GroundSpeed is the car's speed: a reading far from |v| is a wrong field.
    if (q.speed_max > 5.0f && std::fabs(q.gs_max - q.speed_max) > 0.1f * q.speed_max)
      fault(fmt::format("GroundSpeed {:.1f} against |v| {:.1f}", q.gs_max, q.speed_max));
    // Paving: the joints due by the timer and those played differ by more than one per wheel.
    if (std::fabs(q.pave_expect - float(q.joints)) > 4.0f + 0.05f * q.pave_expect)
      fault(fmt::format("paving joints {} against {:.2f} due", q.joints, q.pave_expect));
    if (q.bad_car) fault(fmt::format("the car's data unusable in {} steps", q.bad_car));
    if (q.overflow) fault(fmt::format("more than {} brake calls in {} steps", kMaxCalls, q.overflow));
    if (q.bad_calls) fault(fmt::format("{} brake calls with forces not finite", q.bad_calls));
    if (q.steps && q.no_calls == q.steps) fault("no brake call for the pad's car in any step");
    // The turn's check: a free-rolling tyre's surface goes at the road's speed; a factor of 2 off
    // (a diameter for a radius, a wrong angle field) is a broken reading, not a slip.
    if (q.roll_n >= 10 && (q.roll_min > 2.0f || q.roll_max < 0.5f))
      fault(fmt::format("the wheels' turn does not match the road when rolling free ({:.3f}-{:.3f})",
                        q.roll_min, q.roll_max));
    if (q.z_max > 1.001f) fault(fmt::format("|WheelZSlide| {:.3f} past the game's 1", q.z_max));
    if (o.r2_limiter && !q.lim_steps)
      fault(fmt::format("R2's limiter on {} ticks without a cut", o.r2_limiter));
    if (q.steps > q.bad_car && !(q.p_throttle > 0.0f)) fault("raiseThrottleToPower not over 0");
  }
  if (bike) {
    t += fmt::format(
        "; bike: speed up to {:.1f} m/s, throttle up to {:.2f}, front brake lever up to {:.2f} "
        "(the game's front brake up to {:.2f}), rpm {:.0f}-{:.0f} (limiterRPM {:.0f}, "
        "powerCutFraction {:.3f}; not read in {} steps), wheel radius front {:.3f} rear {:.3f} m",
        q.speed_max, q.throttle_max, q.lever_max, q.front_brake_max, mm(q.rpm_min, q.rpm_max),
        q.rpm_max, q.limiter_rpm, q.power_cut, q.rpm_skipped, q.front_radius, q.rear_radius);
    t += fmt::format(
        "; L2: {} ticks resisting, {} vibrating; the front tyre's slip share up to {:.2f}, "
        "vibration up to {:.2f} at {:.1f}-{:.1f} Hz",
        o.l2_resist, o.l2_vib, q.front_x_max, q.lock_max, mm(q.lock_hz_min, q.lock_hz_max),
        q.lock_hz_max);
    t += fmt::format(
        "; R2: resisting {} ticks, limiter {} ticks at step {} (now {}) (cut in {} steps, its rises {}, between rises "
        "{}-{} steps, last {}), spin {} ticks (the mixer's rear spin up to {:.2f}, at {:.1f}-{:.1f} Hz)",
        o.r2_resist, o.r2_limiter, o.r2_lim_lvl, REXCVAR_GET(pgr4_haptics_r2_limiter_level), q.cut_steps, q.lim_rises,
        q.period_min > q.period_max ? 0 : q.period_min,
        q.period_max, period, o.r2_spin, q.spin_src_max, mm(q.spin_hz_min, q.spin_hz_max),
        q.spin_hz_max);
    t += fmt::format(
        "; L2's top {} steps of 8 (last step's zones {}, at 8: {}; sent over it {} zone-ticks), "
        "R2's top {} steps of 8; cuts: the limiter's rises {} (rpm / limiterRPM {:.3f}-{:.3f}), "
        "a shift's {} ({:.3f}-{:.3f}), gear changes {} (gears {}-{}), the limiter's alone felt; gear "
        "kick: the mixer's [3] up to {:.3f} (the vehicle's +0xDCC {:.3f}, the state's vehicle the "
        "bike {}), falloff {:.2f} balance {:.2f} scale {:.2f}, the share up to {:.3f} in {} steps "
        "at a step or more, R2 kicked {} ticks up to step {}",
        std::lround(q.l2_top * 8.0f), ZonesText(q.l2_zones), ZonesText(q.l2_zones8), o.l2_over,
        std::lround(q.bike_r2_top * 8.0f), q.bike_lim_rises, mm(q.bike_lim_ratio_min, q.bike_lim_ratio_max),
        q.bike_lim_ratio_max, q.bike_shift_rises, mm(q.bike_shift_ratio_min, q.bike_shift_ratio_max),
        q.bike_shift_ratio_max, q.bike_shifts, q.bike_gear_lo > q.bike_gear_hi ? 0 : q.bike_gear_lo,
        q.bike_gear_lo > q.bike_gear_hi ? 0 : q.bike_gear_hi, q.bike_g3_max, q.bike_g3_veh_max,
        q.bike_same ? "yes" : "no", q.bike_gfall, q.bike_gbal, q.bike_gscale, q.bike_share_max,
        q.bike_share_steps, o.r2_gear, o.r2_gear_lvl_max);
    if (o.l2_over) fault(fmt::format("L2 over its top in {} zone-ticks", o.l2_over));
    t += fmt::format(
        "; coils' engine dosed by the mixer: its engine share {:.3f}-{:.3f}, the engine gain "
        "applied {:.3f}-{:.3f} of full in {} ticks",
        q.bike_mix_min > q.bike_mix_max ? 0.0f : q.bike_mix_min, q.bike_mix_max,
        o.eng_mix_ticks ? o.eng_mix_min : 0.0f, o.eng_mix_max, o.eng_mix_ticks);
    t += fmt::format(
        "; the bike's coils engine scale {:.3f} (Tazz's choice) in {} of {} ticks, the engine gain "
        "sent {:.3f}-{:.3f} of full, not full x the game's share x the scale in {} ticks",
        o.eng_scale, o.eng_scale_ticks, o.bike_coil_ticks,
        o.bk_sent_min > o.bk_sent_max ? 0.0f : o.bk_sent_min, o.bk_sent_max, o.eng_scale_bad);
    if (o.eng_scale_ticks != o.bike_coil_ticks || o.eng_scale_bad)
      fault(fmt::format("the bike's coils engine scale applied in {} of {} ticks, the gain sent off in {}",
                        o.eng_scale_ticks, o.bike_coil_ticks, o.eng_scale_bad));
    t += fmt::format(
        "; rumble strips: a wheel on one in {} steps, the mixer's wave at a step or more in {} "
        "steps ({} rises, {}-{} steps from one to the next, up to {:.1f} Hz), its share up to "
        "{:.3f} (+0x27C {:.3f}, +0x284 {:.3f}, +0x288 {:.3f}, +0x28C {:.3f}, +0x290 {:.3f}, "
        "singleEffect {}); surface codes seen {}",
        q.kerb_on, q.kerb_steps, q.kerb_pulses,
        q.kerb_gap_min > q.kerb_gap_max ? 0 : q.kerb_gap_min, q.kerb_gap_max, q.kerb_hz_max,
        q.kerb_max, q.kerb_k[0], q.kerb_k[1], q.kerb_k[2], q.kerb_k[3], q.kerb_k[4], q.kerb_single,
        CodesText(q.kerb_codes));
    if (q.kerb_crest_missed)
      fault(fmt::format("{} runs on a strip a whole wave long, its crest at a step or more (up to "
                        "{:.3f}), never at a step", q.kerb_crest_missed, q.kerb_peak_max));
    if (q.steps > q.bad_car && q.kerb_single != 3 && q.kerb_single != -1)
      fault(fmt::format("the bike mixer's singleEffect {} leaves its strips out", q.kerb_single));
    if (o.coil_ticks && !o.eng_mix_ticks)
      fault("the coils on a bike with the engine gain never dosed");
    if (o.eng_mix_ticks && (o.eng_mix_min < 0.0f || o.eng_mix_max > 1.0f))
      fault(fmt::format("the coils' engine gain out of 0-1 of full ({:.3f}-{:.3f})", o.eng_mix_min,
                        o.eng_mix_max));
    if (o.r2_limiter && !q.lim_steps)
      fault(fmt::format("the bike's R2 limiter on {} ticks without a limiter cut", o.r2_limiter));
    if (q.bike_share_steps && !o.r2_gear && o.owned_ticks && o.owned_ds)
      fault("a bike gear kick at a step or more never hardened R2");
    if (q.bike_shifts && !(q.bike_g3_max > 0.0f))
      fault(fmt::format("{} bike gear changes with the mixer's [3] never raised", q.bike_shifts));
    if (q.steps > q.bad_car && !(q.bike_gfall > 0.0f && q.bike_gfall < 1.0f && q.bike_gscale > 0.0f &&
                                 q.bike_gbal >= 0.0f && q.bike_gbal <= 1.0f))
      fault(fmt::format("the bike's gear kick values out of range ({:.2f}, {:.2f}, {:.2f})",
                        q.bike_gfall, q.bike_gbal, q.bike_gscale));
    if (q.bad_car) fault(fmt::format("the bike's data unusable in {} steps", q.bad_car));
    if (q.steps && q.rpm_skipped == q.steps) fault("the bike's rpm not read in any step");
    if (q.steps > q.bad_car && !(q.front_radius > 0.0f && q.rear_radius > 0.0f))
      fault("a bike wheel radius not over 0");
    if (q.steps > q.bad_car && !(q.limiter_rpm > 0.0f)) fault("limiterRPM not over 0");
  }
  // pgr4_haptics_r2_pop_kick (a car's and a bike's).
  t += fmt::format(
      "; R2 pop kick: pop peaks read {} ticks, held {}, lapsed {}, longest wait {:.1f} ms; raw peak "
      "up to {:.4f} (/ 0.5 = {:.3f}); a step or more in {} ticks (level up to {}, top {}); kicks {} "
      "lasting {:.1f}-{:.1f} ms; R2 kicked {} ticks (in a limiter cut {}, outside {}), R2 at the "
      "limiter {} ticks; no coils' sound {} ticks",
      o.pop_reads, o.pop_held, o.pop_lapsed,
      o.pop_gap_max_ms, o.pop_raw_max, o.pop_raw_max / pgr4_csp::kFilterLimiterKnee, o.pop_ticks,
      o.pop_lvl_max, std::clamp<int32_t>(REXCVAR_GET(pgr4_haptics_r2_pop_level), 0, 8), o.pop_kicks,
      o.pop_len_min_ms > o.pop_len_max_ms ? 0.0f : o.pop_len_min_ms, o.pop_len_max_ms, o.r2_pop,
      o.pop_cut, o.pop_free, o.r2_limiter, o.pop_no_sound);
  if (o.pop_missed) fault(fmt::format("R2 not hardened by a pop at a step or more in {} ticks", o.pop_missed));
  if (!std::isfinite(o.pop_raw_max) || o.pop_raw_max < 0.0f)
    fault(fmt::format("a pop peak out of range ({})", o.pop_raw_max));
  t += fmt::format("; {} effect reports sent; coils asked in {} ticks, kept with the body in {}, "
                   "over Bluetooth in {} (the pad's levels 0, its coils playing a level in {})",
                   o.reports, o.coil_ticks, o.kept_ticks, o.bt_ticks, o.bt_levels);
  if (o.audio_kept && pgr4_pad_audio::Bluetooth(pad) && (o.sent[0] || o.sent[1]))
    fault(fmt::format("coils over Bluetooth with the pad's levels {} {} (its rumble emulation on)",
                      o.sent[0] >> 8, o.sent[1] >> 8));
  if (o.coil_ticks) {
    t += pgr4_pad_audio::Probe(pad, faults);
    t += pgr4_csp::ProbeText(faults, q.steps > 0);
  } else if (o.ms_ticks) {  // pgr4_haptics_motor_sounds: the tap without the coils
    t += pgr4_csp::ProbeText(faults, q.steps > 0);
  }
  if (link.vehicle && q.steps && o.kind == 2 && enhanced && REXCVAR_GET(pgr4_haptics) &&
      !o.owned_ticks)
    fault("a driven DualSense in ENHANCED not owned");
  if (link.vehicle && q.steps && o.kind == 1 && enhanced && REXCVAR_GET(pgr4_haptics) && !o.owned_ticks)
    fault("a driven pad (not a DualSense) in ENHANCED not owned");
  REXLOG_INFO("{}: {}", t, faults.empty() ? std::string("OK") : "FAULT: " + faults);
  o = NextWindow(o, now, calls);
}

// A racing wheel's vehicle and its sounds (WheelFeels, WheelSounds): told by the physics, read each tick.
struct WheelEar {
  std::atomic<uint32_t> vehicle{0};
  std::atomic<double> told{-1.0}, read{-1.0};
  std::array<std::atomic<float>, pgr4_csp::kMoHeard> level{};
};
std::array<WheelEar, 4> g_wheel_ear;
static_assert(kWheelSounds == pgr4_csp::kMoHeard && kWheelCrash == pgr4_csp::kMoCrash && kWheelLanding == pgr4_csp::kMoLanding &&
              kWheelSurface == pgr4_csp::kMoSurface && kWheelRoad == pgr4_csp::kMoRoad && kWheelCobbles == pgr4_csp::kMoCobbles);

void Tick(double now) {
  const bool master = REXCVAR_GET(pgr4_haptics);
  const bool probe = g_pgr4_dev.load(std::memory_order_relaxed);
  // pgr4_haptics_motor_sounds: each slot's sounds read since the last tick, and each class's largest
  // over the game's rumble period.
  float mo_lvl_s[pgr4_csp::kSlots][pgr4_csp::kMoHeard] = {};
  bool mo_read_s[pgr4_csp::kSlots] = {};
  float mo_gap_ms_s[pgr4_csp::kSlots] = {};
  for (int sl = 0; sl < pgr4_csp::kSlots; ++sl) {
    MoHist& h = g_mo_hist[sl];
    float pk[pgr4_csp::kMoHeard];
    double span = 0.0;
    if (pgr4_csp::TakeMotors(sl, pk, span)) {
      h.head = (h.head + 1) % MoHist::kN;
      h.t[h.head] = now;
      for (int c = 0; c < pgr4_csp::kMoHeard; ++c) h.pk[h.head][c] = pk[c];
      if (h.last_read > 0.0) mo_gap_ms_s[sl] = float((now - h.last_read) * 1000.0);
      h.last_read = now;
      mo_read_s[sl] = true;
    }
    for (int i = 0; i < MoHist::kN; ++i)
      if (h.t[i] > 0.0 && now - h.t[i] < kGameRumblePeriod)
        for (int c = 0; c < pgr4_csp::kMoHeard; ++c) mo_lvl_s[sl][c] = std::max(mo_lvl_s[sl][c], h.pk[i][c]);
  }
  bool mo_any = false;
  for (int pad = 0; pad < 4; ++pad) {
    PadOut& o = g_out[pad];
    bool linked = false, bike = false;
    int32_t step_n = INT32_MIN;  // the physics step the feel is from (pgr4_haptics_r2_slide_soft_steps_down / _up)
    uint32_t vehicle = 0;
    Feel f;
    {
      std::lock_guard lock(g_mutex);
      const Capture& c = g_cap[pad];
      // Linked: the mixer drove this pad's vehicle within the last 12 steps (a pad whose vehicle
      // is gone, a race left, is let go).
      linked = c.link.vehicle && c.vehicle == c.link.vehicle && c.last_n != INT32_MIN &&
               c.last_n - c.link.n <= 12;
      bike = c.bike;
      f = c.feel;
      step_n = c.last_n;
      vehicle = linked ? c.vehicle : 0;
    }
    // A racing wheel feels this place's vehicle: the one it was told, before the line of a rolling start too.
    WheelEar& ear = g_wheel_ear[size_t(pad)];
    const bool wheel_feels = Pgr4PlaceIsWheel(pad) && now - ear.told.load(std::memory_order_acquire) < 0.25;
    if (wheel_feels) vehicle = ear.vehicle.load(std::memory_order_relaxed);
    // The pad's vehicle: its own sounds (each pad its own vehicle's) and the tap's link probe.
    pgr4_csp::SetPadVehicle(pad, vehicle);
    // This pad's sounds' slot (its own vehicle's).
    const int mo_slot = pgr4_csp::SlotOf(pad);
    const float* const mo_lvl = mo_lvl_s[mo_slot];
    const bool mo_read = mo_read_s[mo_slot];
    const float mo_gap_ms = mo_gap_ms_s[mo_slot];
    if (wheel_feels) {
      mo_any = true;
      for (size_t c = 0; c < ear.level.size(); ++c)
        ear.level[c].store(Unit(mo_lvl[c] / pgr4_csp::kFilterLimiterKnee), std::memory_order_relaxed);
      if (mo_read) ear.read.store(now, std::memory_order_release);
    }
    const bool enhanced = g_gate[pad].enhanced.load(std::memory_order_relaxed);
    // Local change (30/12/2026): a racing wheel is no pad to either profile (src/pgr4_wheel.cpp).
    const int kind = linked && !Pgr4PlaceIsWheel(pad) ? rex_input_title_pad_kind(uint32_t(pad)) : 0;
    // A DualSense (coils, triggers), or another pad (kind 1: its motors and impulse triggers).
    const bool ds = kind == 2;
    const bool own = master && enhanced && linked && (ds || kind == 1);
    g_ds_owned[pad].store(own && ds, std::memory_order_relaxed);
    g_pad_state[pad].store(uint32_t(linked) | uint32_t(own) << 1 | uint32_t(kind) << 2,
                           std::memory_order_relaxed);
    o.kind = kind;
    ++o.ticks;
    // A pad owned as the other kind is handed back first (its triggers and coils).
    const bool swap = own && o.owned && o.owned_ds != ds;
    if (!own || swap) {
      if (!own) ++o.not_owned[!linked ? 2 : !master ? 0 : !enhanced ? 1 : 3];
      if (o.owned) {  // hand the pad back to the game's own path, its triggers free, coils off
        if (o.body_owned) rex_input_title_haptics(uint32_t(pad), false, 0, 0, 0, 0);
        o.tsent[0] = o.tsent[1] = 0;
        if (o.audio_kept) rex_input_title_audio_haptics(uint32_t(pad), false);
        if (o.owned_ds)
          rex_input_title_trigger_effect(uint32_t(pad), Release().data(), Release().data(), kReport);
        o.owned = o.body_owned = o.audio_kept = o.report_valid = false;
        o.coil_valid = false;
        o.sent[0] = o.sent[1] = 0;
      }
    }
    if (own) {
      o.owned_ds = ds;
      o.mo_ticks += !ds;
      ++o.owned_ticks;
      // Coils (USB).
      bool kept = false;
      if (ds) {
        float gain[pgr4_csp::kFams];
        Families(bike, gain);
        pgr4_csp::SetPopCeiling(float(REXCVAR_GET(pgr4_haptics_coil_pop_ceiling)));
        pgr4_csp::SetCoilRoadScale(float(REXCVAR_GET(pgr4_haptics_coil_road_scale)));
        pgr4_csp::SetCoilWheelSides(REXCVAR_GET(pgr4_haptics_coil_wheel_sides));
        const float eng_full = gain[pgr4_csp::kEngine];
        float eng_share = 1.0f;
        if (bike) {  // the bike's engine gain dosed by its mixer's share (the game's)
          const float full = gain[pgr4_csp::kEngine];
          gain[pgr4_csp::kEngine] = full * (f.valid ? Unit(f.engine_mix) : 0.0f);
          ++o.eng_mix_ticks;
          const float share = full > 0.0f ? gain[pgr4_csp::kEngine] / full : 0.0f;
          eng_share = share;
          o.eng_mix_min = std::min(o.eng_mix_min, share);
          o.eng_mix_max = std::max(o.eng_mix_max, share);
        }
        if (bike) {
          // pgr4_haptics_bike_coil_engine_scale: Tazz's scale on the bike's engine.
          ++o.bike_coil_ticks;
          const double k = REXCVAR_GET(pgr4_haptics_bike_coil_engine_scale);
          const float scale = std::isfinite(k) ? std::max(0.0f, float(k)) : 1.0f;
          gain[pgr4_csp::kEngine] *= scale;
          ++o.eng_scale_ticks;
          o.eng_scale = scale;
          if (eng_full > 0.0f) {
            const float sent = gain[pgr4_csp::kEngine] / eng_full;
            o.bk_sent_min = std::min(o.bk_sent_min, sent);
            o.bk_sent_max = std::max(o.bk_sent_max, sent);
            o.eng_scale_bad += std::fabs(sent - eng_share * scale) > 1e-5f;
          }
        }
        pgr4_pad_audio::Want(pad, gain, now);
        ++o.coil_ticks;
        kept = pgr4_pad_audio::Live(pad);
      }
      if (kept != o.audio_kept) {  // before the levels, so they go out the kept way
        rex_input_title_audio_haptics(uint32_t(pad), kept);
        o.audio_kept = kept;
      }
      o.kept_ticks += kept;
      // Body: the game's levels, the front tyres' chatter on the light actuator.
      uint16_t glo = 0, ghi = 0;
      // Each profile its own (Tazz, 08/12/2026): a DualSense's body has the game's levels and the
      // engine layer, no road oscillation (06/12/2026 20:45, « Oui, coupe-la »); an Xbox or other
      // pad's has the road oscillation with the wheel sound's knocks and the engine layer, not the
      // game's levels (13:10, his hot test of 12:18).
      if (ds) rex_input_title_game_levels(uint32_t(pad), &glo, &ghi);
      o.glo_max = std::max(o.glo_max, glo);
      o.ghi_max = std::max(o.ghi_max, ghi);
      float low = float(glo) / 65535.0f, high = float(ghi) / 65535.0f;
      int road_byte = 0, eng_byte = 0;  // the probe's: each part's report byte alone
      if (!ds && f.valid && !bike) {
        road_byte = int(std::lround(Unit(f.road) * 65535.0f)) >> 8;
        // The wheel sound's knocks with it (an Xbox or other pad has no coils).
        high = Comb(high, f.road_surf);
        o.surf_sent += f.road_surf > f.road;
      }
      // The engine layer, eased by real time, on both motors alike.
      {
        const float target =
            f.valid && !bike
                ? f.engine_body * (ds ? 1.0f : Unit(float(REXCVAR_GET(pgr4_haptics_motors_engine_scale))))
                : 0.0f;
        const double dt = o.eng_t > 0.0 && now > o.eng_t ? std::min(now - o.eng_t, 0.1) : 0.0;
        o.eng_t = now;
        const float up = float(1.0 - std::exp(-dt * 60.0)), down = float(1.0 - std::exp(-dt * 25.0));
        o.eng_ease += (target - o.eng_ease) * (target > o.eng_ease ? up : down);
        const float e = Unit(o.eng_ease);
        if (target > 0.0f) o.eng_on_t = now;
        if (e > 0.0f) {
          low = Comb(low, e);
          high = Comb(high, e);
          eng_byte = int(std::lround(e * 65535.0f)) >> 8;
          o.eng_ticks += eng_byte >= 1;
          o.eng_sent_max = std::max(o.eng_sent_max, e);
        }
        // The layer's fade: from its largest (engineVibrationScale 0.55 x 0.5 + engineResonanceScale
        // 0.55 x 0.4, the 115 cars' tops) under the report's byte 1 at 25 / s: ln(0.495 x 256) / 25
        // = 0.194 s; still at a byte past that with no target is a fault.
        static const double kFade = std::log(0.495 * 256.0) / 25.0;
        o.eng_late += eng_byte >= 1 && target <= 0.0f && now - o.eng_on_t > kFade + 0.008;
      }
      // pgr4_haptics_xbox_bike_engine_scale: a bike's engine as its mixer sends it (not a DualSense).
      if (!ds && bike && f.valid) {
        const double k = REXCVAR_GET(pgr4_haptics_xbox_bike_engine_scale);
        const float s = std::isfinite(k) ? std::max(0.0f, float(k)) : 0.0f;
        const float e = Unit(f.engine_mix), b = f.engine_bal;
        const float eh = Unit(e * (1.0f - b) * s), el = Unit(e * b * s);
        low = Comb(low, eh);
        high = Comb(high, el);
        o.xbe_ticks += std::lround(std::max(eh, el) * 255.0f) >= 1;
        o.xbe_heavy = std::max(o.xbe_heavy, eh);
        o.xbe_light = std::max(o.xbe_light, el);
        o.xbe_share = std::max(o.xbe_share, e);
        o.xbe_bal_min = std::min(o.xbe_bal_min, b);
        o.xbe_bal_max = std::max(o.xbe_bal_max, b);
      }
      // pgr4_haptics_motors: the triggers' effects a motor carries (not a DualSense).
      float lay_lo = 0.0f, lay_hi = 0.0f;
      float mo_pop_now = 0.0f;  // the pop's level on the motors this tick (pgr4_haptics_xbox_trigger_events)
      if (!ds && f.valid) {
        const float lk = Unit(f.lock_xb);  // the lock, on the light motor
        const float sp = Unit(f.spin);     // the wheelspin, on the light motor
        const float lm = f.limiter_xb ? Top(REXCVAR_GET(pgr4_haptics_xbox_limiter_level))
                                      : 0.0f;  // the limiter, on both motors
        if (lk > 0.0f) {
          high = Comb(high, lk);
          ++o.mo_lock;
          o.mo_lock_max = std::max(o.mo_lock_max, lk);
        }
        if (sp > 0.0f) {
          high = Comb(high, sp);
          ++o.mo_spin;
          o.mo_spin_max = std::max(o.mo_spin_max, sp);
        }
        if (lm > 0.0f) {
          low = Comb(low, lm);
          high = Comb(high, lm);
          ++o.mo_lim;
          o.mo_lim_max = std::max(o.mo_lim_max, lm);
        }
        lay_lo = lm;
        lay_hi = std::max({lk, sp, lm});
        // pgr4_haptics_motor_sounds: the game's sounds on the motors, every class.
        {
          mo_any = true;
          ++o.ms_ticks;
          o.ms_reads += mo_read;
          if (mo_read) o.ms_gap_max_ms = std::max(o.ms_gap_max_ms, mo_gap_ms);
          {
            using namespace pgr4_csp;
            float v[kMos];
            for (int c = 0; c < kMos; ++c) {
              v[c] = Unit(mo_lvl[c] / kFilterLimiterKnee);
              if (c == kMoPop) {  // a kick at the level's strength while R2's reading has a step
                const float top = Top(REXCVAR_GET(pgr4_haptics_xbox_pop_level));
                const float kick = Level(v[c] * top) >= 1 ? top : 0.0f;
                // pgr4_haptics_motor_pop_falloff: then falling as the game's knock falls.
                float fell = 0.0f;
                const float fo = f.collision_falloff;
                if (fo >= 0.0f && fo < 1.0f && o.mo_pop_t > 0.0 && now > o.mo_pop_t) {
                  fell = o.mo_pop_hold * float(std::pow(double(fo), kMixerPasses * (now - o.mo_pop_t)));
                  o.ms_pop_fo_min = std::min(o.ms_pop_fo_min, fo);
                  o.ms_pop_fo_max = std::max(o.ms_pop_fo_max, fo);
                }
                v[c] = std::max(kick, fell);
                mo_pop_now = v[c];
                o.ms_pop_fell += fell > kick && std::lround(fell * 255.0f) >= 1;
                o.mo_pop_hold = v[c];
                o.mo_pop_t = now;
              }
              if (c == kMoRough) {  // pgr4_haptics_motor_rough_scale
                v[c] *= Unit(float(REXCVAR_GET(pgr4_haptics_motor_rough_scale)));
                o.ms_rough_scaled += std::lround(v[c] * 255.0f) >= 1;
              }
              if (c == kMoRoad) {  // pgr4_haptics_motor_road_scale
                v[c] *= Unit(float(REXCVAR_GET(pgr4_haptics_motor_road_scale)));
                o.ms_road_scaled += std::lround(v[c] * 255.0f) >= 1;
              }
              if (c == kMoSkidFront || c == kMoSkidRear) {  // pgr4_haptics_motor_skid_scale
                const float k = Unit(float(REXCVAR_GET(pgr4_haptics_motor_skid_scale)));
                o.ms_skid_before_max = std::max(o.ms_skid_before_max, v[c]);
                v[c] *= k;
                o.ms_skid_scale = k;
                o.ms_skid_after_max = std::max(o.ms_skid_after_max, v[c]);
                o.ms_skid_scaled += std::lround(v[c] * 255.0f) >= 1;
                o.ms_skid_over += v[c] > k + 1e-6f;
              }
              o.ms_raw_max[c] = std::max(o.ms_raw_max[c], mo_lvl[c]);
            }
            // pgr4_haptics_motor_pops_idle_only: the pops x the idle weight.
            if (std::lround(v[kMoPop] * 255.0f) >= 1) {
              const float w = Unit(f.idle_w);
              ++o.pw_on;
              o.pw_whole += w >= 1.0f;
              o.pw_part += w > 0.0f && w < 1.0f;
              o.pw_cut += w <= 0.0f;
              o.pw_min = std::min(o.pw_min, w);
              o.pw_max = std::max(o.pw_max, w);
              v[kMoPop] *= w;
              o.pw_sent_max = std::max(o.pw_sent_max, v[kMoPop]);
              o.pw_bad += w <= 0.0f && std::lround(v[kMoPop] * 255.0f) >= 1;
            }
            const float wh = bike ? 0.0f : Unit(f.skid_heavy), wl = bike ? 1.0f : Unit(f.skid_light);
            const float rh = v[kMoSkidRear] * wh, rl = v[kMoSkidRear] * wl;
            for (const float x : {v[kMoCrash], v[kMoScrape], v[kMoLanding], rh}) {
              low = Comb(low, x);
              lay_lo = std::max(lay_lo, x);
            }
            for (const float x : {v[kMoSurface], v[kMoSkidFront], rl, v[kMoStrip]}) {
              high = Comb(high, x);
              lay_hi = std::max(lay_hi, x);
            }
            // pgr4_haptics_motor_strips_heavy: the strips' sound on the heavy motor too.
            if (std::lround(v[kMoStrip] * 255.0f) >= 1) {
              const float before = low;
              low = Comb(low, v[kMoStrip]);
              lay_lo = std::max(lay_lo, v[kMoStrip]);
              ++o.sh_ticks;
              o.sh_max = std::max(o.sh_max, v[kMoStrip]);
              o.sh_low_before_max = std::max(o.sh_low_before_max, before);
              o.sh_low_max = std::max(o.sh_low_max, low);
            }
            for (const float x : {v[kMoPop], v[kMoRough]}) {  // both motors
              low = Comb(low, x);
              high = Comb(high, x);
              lay_lo = std::max(lay_lo, x);
              lay_hi = std::max(lay_hi, x);
            }
            {  // the roads' rolling: the light motor alone (pgr4_haptics_motor_road_light)
              const float x = v[kMoRoad];
              high = Comb(high, x);
              lay_hi = std::max(lay_hi, x);
              if (std::lround(x * 255.0f) >= 1) {
                ++o.rd_light;
                o.rd_low_max = std::max(o.rd_low_max, low);
              }
            }
            for (int c = 0; c < kMos; ++c) {
              const float sent = c == kMoSkidRear ? std::max(rh, rl) : v[c];
              o.ms_on[c] += std::lround(sent * 255.0f) >= 1;
              o.ms_full[c] += sent >= 1.0f;
              o.ms_lvl_max[c] = std::max(o.ms_lvl_max[c], sent);
              // An event: from a report byte up to back under it, its peak.
              MoEvent& ev = g_mo_ev[pad];
              if (std::lround(sent * 255.0f) >= 1) {
                ev.peak[c] = ev.on[c] ? std::max(ev.peak[c], sent) : sent;
                ev.on[c] = true;
              } else if (ev.on[c]) {
                ev.on[c] = false;
                ++o.ms_events[c];
                o.ms_ev_peak_sum[c] += ev.peak[c];
                o.ms_ev_peak_min[c] = std::min(o.ms_ev_peak_min[c], ev.peak[c]);
              }
            }
            if (std::lround(v[kMoSkidRear] * 255.0f) >= 1) {
              o.ms_wh_min = std::min(o.ms_wh_min, wh);
              o.ms_wh_max = std::max(o.ms_wh_max, wh);
              o.ms_wl_min = std::min(o.ms_wl_min, wl);
              o.ms_wl_max = std::max(o.ms_wl_max, wl);
            }
          }
        }
      }
      const uint16_t lo = uint16_t(std::lround(Unit(low) * 65535.0f));
      const uint16_t hi = uint16_t(std::lround(Unit(high) * 65535.0f));
      o.mo_under += lo < uint16_t(std::lround(lay_lo * 65535.0f)) ||
                    hi < uint16_t(std::lround(lay_hi * 65535.0f));
      // On USB the pad ignores these levels while its coils play (work/rumblekept_1940.log): the
      // coils play them as its own emulation (pgr4_pad_audio.cpp).
      // pgr4_haptics_ds_pace: a DualSense's one slot for this tick, used by its motors, its trigger
      // report and its coils' body levels: 30 the game called SetState since the last slot, 60 the
      // game ran a physics step since the last slot (the step the feel is from).
      {
        const int32_t cp = ds ? DsPace() : 0;
        const bool cpace = cp == 30 || cp == 60;
        bool c_new = false;
        if (cp == 30) {
          uint16_t cc_lo = 0, cc_hi = 0;
          const uint32_t cn = rex_input_title_game_levels(uint32_t(pad), &cc_lo, &cc_hi);
          c_new = cn != o.ds_calls;
          o.ds_calls = cn;
        } else if (cp == 60) {
          c_new = step_n != o.ds_step;
          if (c_new && step_n != INT32_MIN && o.ds_step != INT32_MIN && step_n > o.ds_step) {
            const uint32_t jump = uint32_t(step_n - o.ds_step);
            o.ds_steps += jump;
            o.ds_step_jumps += jump > 1;
            o.ds_step_jump_max = std::max(o.ds_step_jump_max, jump);
          }
          o.ds_step = step_n;
        }
        o.ds_slot_new = c_new;
        if (c_new) {
          o.cc_in_slot = 0;
          o.pr_in_call = 0;
        }
        if (o.coil_ticks) {
          const bool cchanged = !o.coil_valid || lo != o.coil_sent[0] || hi != o.coil_sent[1];
          if (cpace && o.coil_valid && cchanged && !c_new) {
            ++o.cc_held;
            if (!(o.cc_wait_t > 0.0)) o.cc_wait_t = now;
          }
          if (!cpace || !o.coil_valid || (cchanged && c_new)) {
            if (cpace) {
              o.cc_double += o.coil_valid && o.cc_in_slot >= 1;
              ++o.cc_in_slot;
            }
            if (o.cc_wait_t > 0.0) {
              o.cc_wait_max = std::max(o.cc_wait_max, (now - o.cc_wait_t) * 1000.0);
              o.cc_wait_t = 0.0;
            }
            pgr4_pad_audio::Motors(pad, lo, hi);
            o.coil_sent[0] = lo;
            o.coil_sent[1] = hi;
            o.coil_valid = true;
            o.cc_updates += cchanged;
          }
        }
      }
      // Over Bluetooth the coils play only while the pad's rumble emulation is off: enable bits
      // 0x01 (the kept packet) with levels 0 (work/btcoils_2107.log); not after the game's 0x03.
      // The levels then go to the coils alone (pgr4_pad_audio.cpp).
      const bool bt_coils = kept && pgr4_pad_audio::Bluetooth(pad);
      const uint16_t slo = bt_coils ? 0 : lo, shi = bt_coils ? 0 : hi;
      o.bt_ticks += bt_coils;
      o.bt_levels += bt_coils && ((lo >> 8) || (hi >> 8));
      // pgr4_haptics_xbox_triggers: an Xbox or other pad's impulse triggers, as a7-impulse makes them.
      uint16_t tl = 0, tr = 0;
      if (f.valid && !ds) {
        constexpr float kMin = 0.1f, kMaxSlip = 1000.0f, kAbs = 0.5f;  // xbox_trigger.lua
        const auto curve = [&](float nd) {  // log(nd, MAX_SLIP) x (1 - MIN) + MIN
          return std::log(nd) / std::log(kMaxSlip) * (1.0f - kMin) + kMin;
        };
        const float nd[2] = {Fin(f.nd_brake), Fin(f.nd_drive)};
        // a7's absInAction: the ABS's cut (OnBrake), its level 0.5 on LT (the ABS kept on LT, Tazz
        // 08/12/2026 13:10; the game's law in force not used, 13:17 « c'est parfait comme ça »).
        const bool abs_flag = f.abs_on;
        const float a7[2] = {bike ? 0.0f
                                  : std::min(nd[0] > 1.0f ? curve(nd[0]) : (abs_flag ? kAbs : 0.0f), 1.0f),
                             bike ? 0.0f : std::min(nd[1] > 1.0f ? curve(nd[1]) : 0.0f, 1.0f)};
        // pgr4_haptics_xbox_trigger_events: the five events, each steady or falling.
        float ev[5] = {};
        {
          ev[0] = f.limiter_run_xb ? Top(REXCVAR_GET(pgr4_haptics_xbox_limiter_level)) : 0.0f;
          ev[1] = Unit(mo_pop_now);
          ev[2] = Unit(f.gear);
          ev[3] = !bike ? Unit(f.knock) : 0.0f;
          ev[4] = Unit(f.kerb_steady);
          // pgr4_haptics_xbox_trigger_grip_only: a car's triggers, the tyres' grip; the limiter and
          // pops only standing still.
          if (!bike) {
            for (int k = 0; k < 5; ++k) {
              const bool keep = (k == 0 || k == 1) && f.still;
              o.go_cut[k] += ev[k] > 0.0f && !keep;
              o.go_kept[k] += ev[k] > 0.0f && keep;
              if (!keep) ev[k] = 0.0f;
            }
          }
        }
        const float both = std::max(ev[3], ev[4]);
        // pgr4_haptics_xbox_trigger_side: the rear's sideways slide through a7's curve.
        const float nds = Fin(f.nd_side);
        const float side = !bike && nds > 1.0f ? std::min(curve(nds), 1.0f) : 0.0f;
        // The spin and the sideways slide on RT, reversing too (13:10, his hot test of 12:52).
        const float power = std::max(a7[1], side);
        float imp[2] = {std::max(a7[0], both), std::max({power, ev[0], ev[1], ev[2], both})};
        o.still_ticks += !bike && f.still;
        o.sd_on += side > 0.0f;
        o.sd_won += side > 0.0f && side == imp[1];
        o.sd_x_max = std::max(o.sd_x_max, nds);
        o.sd_lvl_max = std::max(o.sd_lvl_max, side);
        // pgr4_haptics_xbox_trigger_min: 0 or a7's least (TRIGGER_RUMBLE_MIN), never between.
        {
          constexpr float kLeast = 0.1f;  // xbox_trigger.lua: TRIGGER_RUMBLE_MIN
          for (int i = 0; i < 2; ++i) {
            if (imp[i] >= kLeast) {
              ++o.mn_on[i];
            } else if (imp[i] > 0.0f) {
              ++o.mn_under[i];
              imp[i] = 0.0f;
            }
          }
        }
        const float srcv[7] = {a7[0], a7[1], ev[0], ev[1], ev[2], ev[3], ev[4]};
        for (int k = 0; k < 7; ++k) {
          const bool on_l = k == 0 || k >= 5, on_r = k >= 1;
          o.it_src[k] += srcv[k] > 0.0f && ((on_l && srcv[k] == imp[0]) || (on_r && srcv[k] == imp[1]));
          o.it_src_max[k] = std::max(o.it_src_max[k], srcv[k]);
        }
        const float scale = Unit(float(REXCVAR_GET(pgr4_haptics_xbox_trigger_scale)));
        // Steady levels (the taps turned down, 07/12/2026 17:40).
        uint16_t want[2];
        for (int i = 0; i < 2; ++i) {
          want[i] = uint16_t(std::lround(Unit(imp[i] * scale) * 65535.0f));  // math.saturate
          o.it_nd_max[i] = std::max(o.it_nd_max[i], nd[i]);
          o.it_imp_max[i] = std::max(o.it_imp_max[i], imp[i]);
          o.it_on[i] += want[i] != 0;
          o.it_over += float(want[i]) > scale * 65535.0f + 0.5f;
        }
        o.it_abs += f.abs_on;
        o.it_abs_starts += f.abs_on && !o.it_abs_prev;
        o.it_abs_prev = f.abs_on;
        // SimpleImpulseH2's rule: a change of 1 % (0.01) or more goes out; an exact 0 always does.
        const int kStep = int(std::lround(0.01 * 65535.0));
        bool moved = false;
        for (int i = 0; i < 2; ++i)
          moved = moved || std::abs(int(want[i]) - int(o.tsent[i])) >= kStep || (want[i] == 0 && o.tsent[i] != 0);
        tl = moved ? want[0] : o.tsent[0];
        tr = moved ? want[1] : o.tsent[1];
        o.it_held += !moved && (want[0] != o.tsent[0] || want[1] != o.tsent[1]);
        {
          const float least = 0.1f * scale * 65535.0f - 0.5f;
          o.mn_sent_under[0] += tl && float(tl) < least;
          o.mn_sent_under[1] += tr && float(tr) < least;
        }
        ++o.it_ticks;
        o.it_out_max[0] = std::max(o.it_out_max[0], float(tl) / 65535.0f);
        o.it_out_max[1] = std::max(o.it_out_max[1], float(tr) / 65535.0f);
      }
      // pgr4_haptics_xbox_game_pace: a pad that is not a DualSense gets its state at the game's own
      // pace, a send at most for each of the game's XInputSetState calls (title_game_calls_).
      uint16_t pc_lo = 0, pc_hi = 0;
      const uint32_t pc_calls = rex_input_title_game_levels(uint32_t(pad), &pc_lo, &pc_hi);
      // pgr4_haptics_ds_pace: a DualSense's motors in its one slot (above).
      const int32_t ds_pace = ds ? DsPace() : 0;
      // pgr4_haptics_xbox_game_pace, pgr4_haptics_xbox_motors_paced: an Xbox or other pad's motors
      // and triggers together at the game's pace.
      const bool pace = ds ? (ds_pace == 30 || ds_pace == 60) : true;
      bool game_new = pc_calls != o.pc_calls;
      if (game_new) o.pc_calls = pc_calls;
      if (ds) game_new = o.ds_slot_new;
      if (game_new) {
        ++o.pc_slots;
        o.pc_in_call = 0;
      }
      const bool mchanged = slo != o.sent[0] || shi != o.sent[1];
      const bool tchanged = tl != o.tsent[0] || tr != o.tsent[1];
      const bool m_go = mchanged && (!pace || game_new);
      const bool t_go = tchanged && (!pace || game_new);
      if (o.body_owned && ((pace && mchanged && !game_new) || (pace && tchanged && !game_new))) {
        ++o.pc_held;
        if (!(o.pc_wait_t > 0.0)) o.pc_wait_t = now;
      }
      if (!o.body_owned || m_go || t_go) {
        // The triggers sent: the new ones when they may go, else the ones last sent.
        const bool t_new = !o.body_owned || t_go;
        const uint16_t otl = t_new ? tl : o.tsent[0];
        const uint16_t otr = t_new ? tr : o.tsent[1];
        const uint16_t olo = !o.body_owned || !pace || game_new ? slo : o.sent[0];
        const uint16_t ohi = !o.body_owned || !pace || game_new ? shi : o.sent[1];
        if (pace) {
          o.pc_double += o.body_owned && o.pc_in_call >= 1;
          ++o.pc_in_call;
        }
        if (o.pc_wait_t > 0.0 && (!tchanged || t_new) && (!mchanged || olo == slo)) {
          o.pc_wait_max = std::max(o.pc_wait_max, (now - o.pc_wait_t) * 1000.0);
          o.pc_wait_t = 0.0;
        }
        rex_input_title_haptics(uint32_t(pad), true, olo, ohi, otl, otr);
        o.it_sends += otl != o.tsent[0] || otr != o.tsent[1];
        o.it_starts[0] += otl != 0 && o.tsent[0] == 0;
        o.it_starts[1] += otr != 0 && o.tsent[1] == 0;
        o.sent[0] = olo;
        o.sent[1] = ohi;
        o.tsent[0] = otl;
        o.tsent[1] = otr;
        o.body_owned = true;
        ++o.sends;
      }
      o.lo_max = std::max(o.lo_max, lo);
      o.hi_max = std::max(o.hi_max, hi);
      if (f.valid && !bike && f.speed > 2.0f) {  // the probe's driving ticks
        ++o.mv_ticks;
        o.mv_sent += (lo >> 8) || (hi >> 8);
        o.mv_game += (glo >> 8) || (ghi >> 8);
        o.mv_road += road_byte >= 1;
        o.mv_engine += eng_byte >= 1;
        o.mv_sum[0] += lo >> 8;
        o.mv_sum[1] += hi >> 8;
      }
      // pgr4_haptics_r2_pop_kick: the pops as this pad's coils render them, each peak held for the
      // time rendered with it. The pops and the triggers: a DualSense's alone.
      if (ds) {
      float pop = 0.0f;
      {
        PopHold& ph = g_pop_hold[pad];
        if (!kept) {
          ++o.pop_no_sound;
          ph = PopHold{};
        } else {
          float p = 0.0f;
          double span = 0.0;
          if (pgr4_csp::TakePop(p, span)) {
            if (ph.read_t > 0.0)
              o.pop_gap_max_ms = std::max(o.pop_gap_max_ms, float((now - ph.read_t) * 1000.0));
            ph.peak = std::isfinite(p) ? std::max(p, 0.0f) : 0.0f;
            ph.read_t = now;
            ph.until = now + span;
            ++o.pop_reads;
          } else if (now <= ph.until) {
            ++o.pop_held;
          } else {
            o.pop_lapsed += ph.peak > 0.0f;
            ph.peak = 0.0f;
          }
          o.pop_raw_max = std::max(o.pop_raw_max, ph.peak);
          pop = Unit(ph.peak / pgr4_csp::kFilterLimiterKnee) * Top(REXCVAR_GET(pgr4_haptics_r2_pop_level));
        }
        const uint8_t pl = f.valid ? Level(pop) : 0;
        o.pop_ticks += pl >= 1;
        o.pop_lvl_max = std::max(o.pop_lvl_max, pl);
        if (pl >= 1 && !ph.kicking) {
          ph.kicking = true;
          ph.kick_t = now;
          ++o.pop_kicks;
        } else if (pl == 0 && ph.kicking) {
          ph.kicking = false;
          const float ms = float((now - ph.kick_t) * 1000.0);
          o.pop_len_min_ms = std::min(o.pop_len_min_ms, ms);
          o.pop_len_max_ms = std::max(o.pop_len_max_ms, ms);
        }
      }
      // Triggers (a car's).
      Report rep = Release();
      if (f.valid) {
        const uint8_t lock = Level(f.lock);  // pgr4_haptics_l2_lock
        // pgr4_haptics_slide: the tyre marks' strength, in R2 alone (pgr4_haptics_slide_r2_only,
        // 06/12/2026 23:55 « que dans la gâchette de droite »).
        const uint8_t slide = !bike ? Level(f.mark) : 0;
        if (lock) {
          Vibrate(rep.data() + kL2, lock, Hz(f.lock_hz));
          ++o.l2_vib;
        } else {  // pgr4_haptics_l2_torque
          Zones(rep.data() + kL2, 0x21, f.l2, 0);
          if (rep[kL2] == 0x21) ++o.l2_resist;
          const uint8_t lt = uint8_t(std::clamp<int32_t>(
              TopSteps(bike, false), 0, 8));
          for (int z = 0; z < 10; ++z) o.l2_over += f.l2[z] > lt;
        }
        const uint8_t spin = Level(f.spin);  // pgr4_haptics_r2_spin
        // A car: the limiter for its run of cuts at their rate (pgr4_haptics_r2_limiter_rhythm), the
        // gear kick (pgr4_haptics_r2_gear_kick; a bike's: pgr4_haptics_bike_gear_kick), the slide
        // softening (pgr4_haptics_r2_slide_soft). No engine on R2 (06/12/2026 19:06: R2 went soft).
        const bool rhythm = !bike;
        const uint8_t lim_lvl =
            uint8_t(std::clamp<int32_t>(REXCVAR_GET(pgr4_haptics_r2_limiter_level), 0, 8));
        const bool limiter = lim_lvl > 0 && (rhythm ? f.limiter_run : f.limiter);  // pgr4_haptics_r2_limiter
        const float lim_hz = rhythm && f.limiter_rate > 0.0f ? f.limiter_rate : f.limiter_hz;
        const float gear = f.gear;
        const bool gear_kick = Level(gear) >= 1, pop_kick = Level(pop) >= 1;
        const bool kick = gear_kick || pop_kick;
        const float kick_amt = std::max(gear, pop);  // a gear kick and a pop at once: the larger
        const bool soft = !bike;
        const bool r2_mark = slide && f.throttle > 0.0f;
        // The softening's weight (pgr4_haptics_r2_slide_pulse_mark_scale: named after the pulses, which
        // the softening replaced on 08/12/2026 09:30).
        const float pulse_scale =
            std::max(0.0f, Fin(float(REXCVAR_GET(pgr4_haptics_r2_slide_pulse_mark_scale))));
        const uint8_t grip_lvl = uint8_t(std::clamp<int32_t>(REXCVAR_GET(pgr4_haptics_r2_grip_level), 0, 8));
        // pgr4_haptics_r2_grip, by the rear tyres' marks (pgr4_haptics_r2_grip_by_marks).
        const uint8_t grip_now = Level(f.grip_mark * Top(grip_lvl));
        const bool past = grip_now > 0;
        const bool grip = !bike && past && f.throttle > 0.0f && grip_now > 0;
        // The slide first (pgr4_haptics_r2_slide_pulse_first): the softening over the wheelspin and
        // the rear's grip.
        const bool pulse_first = soft && r2_mark;
        // The softening's share kept (pgr4_haptics_r2_slide_soft_weighted).
        const float slide_keep = r2_mark && soft ? 1.0f - Unit(f.mark * pulse_scale) : 1.0f;
        // pgr4_haptics_r2_slide_soft_steps_down / _up: each zone's softening depth (its own step - the
        // softened step) moved toward the one due by at most one a physics step elapsed: deeper (R2
        // softening) always, shallower (R2 firming back) by its own choice.
        const bool step_up = REXCVAR_GET(pgr4_haptics_r2_slide_soft_steps_up);
        const int32_t elapsed = o.st_n == INT32_MIN || step_n == INT32_MIN || step_n < o.st_n
                                    ? 8
                                    : std::min<int32_t>(step_n - o.st_n, 8);
        uint8_t r2_soft_lv[10];
        bool st_apart[10];
        for (int z = 0; z < 10; ++z) {
          const int full = Level(f.r2[z]);
          const int due = full - std::min<int>(full, Level(f.r2[z] * slide_keep));
          const int prev = std::min<int>(o.st_loss[z], full);
          int next = due;
          if (prev < due) next = std::min(due, prev + elapsed);
          else if (prev > due && step_up) next = std::max(due, prev - elapsed);
          const int move = std::abs(next - prev);
          o.st_move_max = std::max(o.st_move_max, elapsed > 0 ? move : 0);
          o.st_over += ((next > prev) || (next < prev && step_up)) &&
                       move > std::max<int32_t>(elapsed, 0) && o.st_n != INT32_MIN;
          o.st_down += next > prev ? next - prev : 0;
          o.st_up += prev > next ? prev - next : 0;
          o.st_loss[z] = uint8_t(next);
          st_apart[z] = next != due;
          r2_soft_lv[z] = uint8_t(full - next);
        }
        if (step_n != INT32_MIN) o.st_n = step_n;  // a new race starts its count afresh
        bool softened = false;
        if (limiter && !kick) {
          Vibrate(rep.data() + kR2, lim_lvl, Hz(lim_hz));
          o.r2_lim_lvl = lim_lvl;
          ++o.r2_limiter;
          o.r2_rate += rhythm && f.limiter_rate > 0.0f;
        } else if (spin && !kick && !pulse_first) {
          Vibrate(rep.data() + kR2, spin, Hz(f.spin_hz));
          ++o.r2_spin;
        } else if (grip && !kick && !pulse_first) {
          Vibrate(rep.data() + kR2, grip_now, Hz(f.mark_hz));
          ++o.r2_grip;
          o.r2_grip_lvl = std::max(o.r2_grip_lvl, grip_now);
          o.r2_grip_hz_min = std::min(o.r2_grip_hz_min, f.mark_hz);
          o.r2_grip_hz_max = std::max(o.r2_grip_hz_max, f.mark_hz);
        } else {
          // Its own shape (pgr4_haptics_r2_resist), x (1 - the mark) while sliding with the throttle
          // pressed, + the game's gear kick.
          const float keep = slide_keep;
          uint8_t lv[10];
          bool held = false;
          for (int z = 0; z < 10; ++z) {
            float s = f.r2[z] * keep;
            if (st_apart[z]) {  // pgr4_haptics_r2_slide_soft_steps_down / _up
              s = Top(r2_soft_lv[z]);
              held = true;
            }
            lv[z] = Level(f.gear_comb ? Comb(s, kick_amt) : s + kick_amt);
            if (!bike)
              o.r2_over += Level(s) > TopSteps(false, true);
          }
          Zones(rep.data() + kR2, 0x21, lv, 0);
          o.st_held += held;
          // Softened by a mark to nothing at all, R2 is free (0x05): the mark carried still.
          softened = r2_mark && soft;
          if (softened) {
            // At the finger (the throttle's zone): R2's own step, then as sent.
            const int fz = std::clamp(int(f.throttle * 10.0f), 0, 9);
            const int own = Level(f.r2[fz]), sent = lv[fz];
            ++o.so_ticks;
            o.so_free += rep[kR2] != 0x21;
            o.so_lost_max = std::max(o.so_lost_max, own - std::min(own, sent));
            o.so_lost_sum += own - std::min(own, sent);
            o.so_keep_min = std::min(o.so_keep_min, keep);
            o.so_mark_min = std::min(o.so_mark_min, f.mark);
            o.so_mark_max = std::max(o.so_mark_max, f.mark);
            o.so_scale = pulse_scale;
            o.so_finger_own = uint8_t(own);
            o.so_finger_sent = uint8_t(sent);
          }
          if (rep[kR2] == 0x21) {
            ++o.r2_resist;
            if (r2_mark && soft) {
              ++o.r2_slide;
              ++o.r2_soft;
              for (int z = 0; z < 10; ++z) {
                o.r2_soft_full[z] = Level(f.r2[z]);
                o.r2_soft_sent[z] = lv[z];
              }
              o.r2_soft_mark = f.mark;
            }
            if (gear_kick) {
              ++o.r2_gear;
              o.r2_gear_lvl_max = std::max<uint8_t>(o.r2_gear_lvl_max, Level(gear));
            }
            if (pop_kick) {
              ++o.r2_pop;
              ++(f.limiter ? o.pop_cut : o.pop_free);
            }
          }
        }
        // The probe: a mark at a step or more with the throttle pressed that R2 carries neither by
        // its softening nor by an effect placed before it.
        if (r2_mark && !limiter && !spin && !kick && !grip && (soft ? !softened : rep[kR2] != 0x26))
          ++o.slide_missed;
        o.r2_grip_missed += grip && !limiter && !spin && !kick && !pulse_first && rep[kR2] != 0x26;
        if (pulse_first && !(limiter && !kick)) {
          o.pl_over_spin += spin != 0 && !kick;
          o.pl_over_grip += grip && !kick && !spin;
          // A softening tick that did not reach R2's resistance branch was lost.
          o.pl_first_missed += !softened;
        }
        o.pop_missed += pop_kick && rep[kR2] != 0x21;
        // pgr4_haptics_knock: over everything, both triggers harden at once. The rumble strips never
        // harden a DualSense's triggers (Tazz, 08/12/2026 10:03 « non plus de vibreurs qui durcisse la
        // manette !!! »).
        const uint8_t knock = !bike ? Level(f.knock) : 0;
        if (knock) {
          uint8_t all[10];
          std::fill(std::begin(all), std::end(all), knock);
          Zones(rep.data() + kL2, 0x21, all, 0);
          Zones(rep.data() + kR2, 0x21, all, 0);
          o.knock_ticks += knock != 0;
          o.knock_lvl_max = std::max(o.knock_lvl_max, knock);
        }
      }
      // pgr4_haptics_ds_off_free_triggers: DUALSENSE EFFECTS OFF, both triggers free (no impulse
      // levels either: 08/12/2026 17:09 « non bah a off pas de vibration tant pis »).
      if (!REXCVAR_GET(pgr4_rumble_pad_dualsense)) {
        ++o.ds_off_ticks;
        const Report freed = Release();
        o.ds_off_cut += rep != freed;
        rep = freed;
      }
      // pgr4_haptics_ds_pace: the report at most once in the DualSense's one slot.
      const int32_t rp = DsPace();
      const bool rpace = rp == 30 || rp == 60;
      const bool r_new = o.ds_slot_new;
      const bool rchanged = !o.report_valid || rep != o.report;
      if (rpace && o.report_valid && rchanged && !r_new) {
        ++o.pr_held;
        if (!(o.pr_wait_t > 0.0)) o.pr_wait_t = now;
      }
      if (!o.report_valid || (rchanged && (!rpace || r_new))) {
        if (rpace) {
          o.pr_double += o.report_valid && o.pr_in_call >= 1;
          ++o.pr_in_call;
        }
        if (o.pr_wait_t > 0.0) {
          o.pr_wait_max = std::max(o.pr_wait_max, (now - o.pr_wait_t) * 1000.0);
          o.pr_wait_t = 0.0;
        }
        rex_input_title_trigger_effect(uint32_t(pad), rep.data(), Release().data(), kReport);
        o.report = rep;
        o.report_valid = true;
        ++o.reports;
      }
      }  // a DualSense's
      o.owned = true;
    }
    if (now - o.probe_t >= 1.0) {
      if (probe && (o.owned || linked)) {
        ProbeLine(pad, o, now);
      } else {  // nothing to report: the window restarts
        uint16_t a, b;
        o = NextWindow(o, now, rex_input_title_game_levels(uint32_t(pad), &a, &b));
      }
    }
  }
  // pgr4_haptics_motor_sounds: the sounds read while a pad uses them.
  pgr4_csp::SetMotorTap(mo_any);
}

void ThreadMain() {
  HANDLE timer = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
                                        TIMER_ALL_ACCESS);
  REXLOG_INFO("PGR4 haptics: the haptic thread runs every 4 ms ({})",
              timer ? "high-resolution timer" : "no high-resolution timer: Sleep(1) steps");
  double next = Now();
  for (;;) {
    next += 0.004;
    double now = Now();
    if (next < now - 0.05) next = now;  // stalled: no catch-up burst
    if (next > now) {
      if (timer) {
        LARGE_INTEGER due;
        due.QuadPart = -LONGLONG((next - now) * 1e7);
        SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE);
        WaitForSingleObject(timer, 20);
      }
      while ((now = Now()) < next) Sleep(timer ? 0 : 1);
    }
    Tick(now);
  }
}

void StartThread() {
  bool expected = false;
  if (!g_thread_started.compare_exchange_strong(expected, true)) return;
  std::thread(ThreadMain).detach();
}

}  // namespace

void OnStep(PPCContext& ctx, uint8_t* base) {
  const int32_t n = StepNow(base);
  std::lock_guard lock(g_mutex);
  ReadConsts(base);
  bool any = false;
  for (int pad = 0; pad < 4; ++pad) {
    Capture& c = g_cap[pad];
    if (!c.link.vehicle) continue;
    if (g_gone[pad] == c.link.vehicle) {
      REXLOG_WARN("PGR4 haptics: pad {}: FAULT, step {} reads vehicle {:08X} after its end", pad, n, c.link.vehicle);
      g_gone[pad] = 0;
    }
    if (c.vehicle != c.link.vehicle || c.bike != c.link.bike)
      ResetCapture(c, c.link.vehicle, c.link.bike);
    if (c.last_n != INT32_MIN && n == c.last_n) continue;  // the same step again (the menus' loop)
    if (c.last_n != INT32_MIN && (n < c.last_n || n - c.last_n > 600))  // a new race, a long load
      ResetCapture(c, c.vehicle, c.bike);
    const int32_t gap = c.last_n == INT32_MIN ? 0 : n - c.last_n;
    if (!c.bike) CaptureCar(base, c, n, gap);
    else CaptureBike(ctx, base, c, n);
    c.last_n = n;
    any = true;
  }
  if (any) StartThread();
}

void WheelFeels(int place, uint32_t vehicle) {
  if (place < 0 || place >= int(g_wheel_ear.size()) || !vehicle) return;
  WheelEar& ear = g_wheel_ear[size_t(place)];
  ear.vehicle.store(vehicle, std::memory_order_relaxed);
  ear.told.store(Now(), std::memory_order_release);
  StartThread();
}

bool WheelSounds(int place, float (&level)[kWheelSounds]) {
  std::fill(std::begin(level), std::end(level), 0.0f);
  if (place < 0 || place >= int(g_wheel_ear.size())) return false;
  const WheelEar& ear = g_wheel_ear[size_t(place)];
  if (Now() - ear.read.load(std::memory_order_acquire) > 0.1) return false;
  for (size_t c = 0; c < ear.level.size(); ++c) level[c] = ear.level[c].load(std::memory_order_relaxed);
  return true;
}

void OnVehicleGone(uint32_t vehicle, bool forget) {
  for (WheelEar& ear : g_wheel_ear)
    if (vehicle && ear.vehicle.load(std::memory_order_relaxed) == vehicle) ear.told.store(-1.0, std::memory_order_release);
  std::lock_guard lock(g_mutex);
  for (int pad = 0; pad < 4; ++pad) {
    Capture& c = g_cap[pad];
    if (!vehicle || c.link.vehicle != vehicle) continue;
    REXLOG_INFO("PGR4 haptics: pad {}: vehicle {:08X} is gone while linked{}", pad, vehicle, forget ? ", let go" : "");
    if (forget) c.link = Link{};
    g_gone[pad] = forget ? 0 : vehicle;
  }
}

void OnCarMixer(const uint8_t* base, uint32_t state, bool active, bool before_start) {
  const uint32_t car = state - 0x32C;
  const int8_t pad = int8_t(G(base, car)[0x24]);
  if (pad < 0 || pad > 3) return;  // an AI car (the game sends nothing for a pad over 3)
  const uint32_t cmd = U32(G(base, car) + 0x328);
  const bool driving = active && Guest(cmd) && (before_start || G(base, cmd)[0x16] != 0);
  const int32_t n = StepNow(base);
  std::lock_guard lock(g_mutex);
  Capture& c = g_cap[pad];
  ++c.q.mixer_calls;
  c.q.mixer_active += active;
  c.q.mixer_driving += driving;
  if (driving) c.link = {car, false, n}, g_gone[pad] = 0;
  else if (c.link.vehicle == car) c.link = Link{};
}

// Local addition (10/12/2026, Tazz: « ce qui fait vibrer les moteurs quasiment en permanence »,
// « sonde-le »): the probe (development) of the car mixer sub_822DEF08 (read in full; the rough
// ground and the puddles read instruction by instruction in the recompiled code), source by
// source. Each source recomputed after a pass from the fields and constants the game reads (its
// constants read from memory at each pass), in its order and float steps; their sum, bounded as the
// game bounds it, checked against the [0] [1] the game wrote. Nothing written by the probe.
// pgr4_haptics_ds_body_no_gear (below) uses the same sum to take the gear change out.
bool CarMixerProbeWanted() {
  return g_pgr4_dev.load(std::memory_order_relaxed) || REXCVAR_GET(pgr4_haptics_ds_body_no_gear);
}
void CarMixerBefore(const uint8_t* base, uint32_t state, float& knock, float& gear) {
  knock = F32(G(base, state + 8));
  gear = F32(G(base, state + 12));
}
void OnCarMixerRun(const uint8_t* base, uint32_t state, float knock_before, float gear_before) {
  const uint8_t* s = G(base, state);
  const uint32_t car = U32(s + 16);  // [4]
  if (!Guest(car) || car != state - 0x32C) return;
  const uint8_t* v = G(base, car);
  const int8_t pad = int8_t(v[0x24]);
  if (pad < 0 || pad > 3) return;  // an AI car
  const uint32_t cd = U32(v + 0x324);  // the car's data (CarRumble at +0x1E8)
  if (!Guest(cd)) return;
  const uint8_t* d = G(base, cd);
  const auto K = [&](uint32_t a) { return F32(G(base, a)); };
  const auto f = [&](uint32_t o) { return F32(v + o); };
  const float zero = K(0x82258A0C), one = K(0x82258A24), two = K(0x821B5D88);
  const float k68 = K(0x82258A68), a18 = K(0x82258A18), a20 = K(0x82258A20);
  // A balance's shares: the light motor min(2 - b, 1), the heavy motor max(b - 1, 0).
  const auto light = [&](float b) { return std::min(two - b, one); };
  const auto heavy = [&](float b) { return std::max(b - one, zero); };
  float src[kMxSrc][2] = {};  // [source][0 heavy, 1 light]
  // 1. The suspension's force, bounded 0-1.
  {
    float sf = ((f(0x9E0) + f(0x870) + f(0x700) + f(0x590)) * k68 - F32(d + 0x208)) / F32(d + 0x20C) *
               K(0x82A81964);
    sf = std::max(std::min(sf, one), zero);
    const float b = K(0x82A81998);
    src[kMxForce][1] = light(b) * sf;
    src[kMxForce][0] = heavy(b) * sf;
  }
  // 2. The suspension's springs, at least 0.
  {
    float sp = -((f(0x92C) + f(0x7BC) + f(0x64C) + f(0x4DC)) * k68 * K(0x82A819CC));
    if (sp < 0.0f) sp = zero;
    const float b = K(0x82A81A00);
    src[kMxSpring][1] = light(b) * sp;
    src[kMxSpring][0] = heavy(b) * sp;
  }
  // 3. The rear wheels' slide, while either's flag is up.
  if (v[0x7C8] || v[0x938]) {
    float acc = zero;
    if (U32(v + 0x890) != 3) acc = f(0x7C0) * a18;
    if (U32(v + 0xA00) != 3) acc = f(0x930) * a18 + acc;
    float sh = acc / K(0x82A81BC4);
    if (one < sh) sh = one;
    if (G(base, 0x82A81C2C)[0]) sh = one - sh;
    const float c98 = K(0x82A81C98);
    const float ph = c98 * sh, pl = (one - sh) * c98;
    float hs = ph - one < 0.0f ? ph : one, ls = pl - one < 0.0f ? pl : one;
    if (G(base, 0x82A81C50)[0]) ls = one;
    if (G(base, 0x82A81C74)[0]) hs = one;
    const auto z = [&](uint32_t x, uint32_t zo) {
      const float n = std::sqrt(f(x) * f(x) + f(zo) * f(zo));
      return one <= n ? f(zo) / n : f(zo);
    };
    const float g = float(std::pow(double((z(0x9E4, 0xA60) + z(0x874, 0x8F0)) * a18), double(K(0x82A81BF8))));
    src[kMxSlide][1] = K(0x82A81B90) * g * ls;
    src[kMxSlide][0] = K(0x82A81B90) * g * hs;
  }
  // 4. A rumble strip: a wheel on code 6 and the pulse [5] up after the pass.
  const auto code = [&](uint32_t o) { return v[o] & 0x1F; };
  if ((code(0x5C4) == 6 || code(0x734) == 6 || code(0x8A4) == 6 || code(0xA14) == 6) && s[20]) {
    const float b = K(0x82A81B04), a34 = K(0x82A81A34);
    src[kMxStrip][1] = light(b) * a34;
    src[kMxStrip][0] = heavy(b) * a34;
  }
  // The sums so far, as the game holds them.
  float h = 0.0f, l = 0.0f;
  for (int i = kMxForce; i <= kMxStrip; ++i) {
    h += src[i][0];
    l += src[i][1];
  }
  // 5. Rough ground under the front wheels: the front left adds to the heavy motor, the front
  // right sets it (the game's own store), what it held erased.
  float speed = std::fabs(f(0x1D0)) * a20;
  if (one < speed) speed = one;
  const float rough = F32(d + 0x1EC) * speed;
  const auto rough_code = [](uint32_t c) { return c == 1 || c == 2 || c == 15; };
  float erased = -1.0f;
  if (rough_code(code(0x5C4))) {
    src[kMxRough][0] = rough;
    h = rough + h;
  }
  if (rough_code(code(0x734))) {
    erased = h;
    for (int i = kMxForce; i <= kMxStrip; ++i) src[i][0] = 0.0f;
    src[kMxRough][0] = rough;
    h = rough;
  }
  // 6. The crash ([2] before the pass) and 7. the gear change ([3] before it, both motors).
  {
    const float c = knock_before * K(0x82A81870), b = K(0x82A818A4);
    src[kMxKnock][1] = light(b) * c;
    src[kMxKnock][0] = heavy(b) * c;
    l = light(b) * c + l;
    h = heavy(b) * c + h;
    src[kMxGear][0] = src[kMxGear][1] = gear_before;
    l = gear_before + l;
    h = gear_before + h;
  }
  // 8. Puddles under any wheel: shallow (1), deep (2).
  const auto puddle = [&](int kind) {
    return int32_t(U32(v + 0x5B0)) == kind || int32_t(U32(v + 0x720)) == kind ||
           int32_t(U32(v + 0x890)) == kind || int32_t(U32(v + 0xA00)) == kind;
  };
  if (puddle(1)) {
    const float b = K(0x82A81D24), sc = K(0x82A81CF0);
    src[kMxShallow][1] = (one - b) * sc * speed;
    src[kMxShallow][0] = b * sc * speed;
    l += src[kMxShallow][1];
    h += src[kMxShallow][0];
  }
  if (puddle(2)) {
    const float b = K(0x82A81D8C), sc = K(0x82A81D58);
    src[kMxDeep][1] = (one - b) * sc * speed;
    src[kMxDeep][0] = b * sc * speed;
    l += src[kMxDeep][1];
    h += src[kMxDeep][0];
  }
  // 9. The debug levels, 10. the bound.
  const bool debug = G(base, 0x82A818D8)[0] != 0;
  if (debug) {
    l = float(int32_t(U32(G(base, 0x82A818FC)))) * K(0x82002094);
    h = float(int32_t(U32(G(base, 0x82A81930)))) * K(0x82002094);
  }
  const float raw[2] = {h, l};
  const float want[2] = {std::max(std::min(h, one), zero), std::max(std::min(l, one), zero)};
  const float game[2] = {F32(s), F32(s + 4)};
  const float gap = std::max(std::fabs(want[0] - game[0]), std::fabs(want[1] - game[1]));
  // pgr4_haptics_ds_body_no_gear (10/12/2026, Tazz: « ok prépare la piste 1 »): a DualSense our
  // haptics drive (g_ds_owned, each tick) gets its body's levels without the gear change. The game
  // adds [3] to both motors before its bound (sub_822DEF08 l.197-198) and only its send sub_822DC7B0
  // reads [0] [1] after the pass (sub_822E2880, 822cf1a8.c:4976-4977), the next pass starting them
  // at 0 again; Custom Shaders Patch 0.3.1 puts no gear change on a DualSense's motors (its pads'
  // vibrationLeft / vibrationRight, set by gyro/mode_dualsense.lua and gamepad-force/modes/race.lua,
  // none from the gear), its gear only a sound in the coils (gear_int), as our coils play the game's.
  // Written: the sum of the other sources, bounded as the game bounds it; only when the sum found
  // the game's own [0] [1] (else the game's left as it is) and no debug levels forced.
  const bool no_gear = REXCVAR_GET(pgr4_haptics_ds_body_no_gear);
  const bool ds_owned = g_ds_owned[pad].load(std::memory_order_relaxed);
  int ng = 0;  // the probe's: 0 key off, 1 not a driven DualSense, 2 no gear, 3 left (gap), 4 debug, 5 taken out
  float sent[2] = {game[0], game[1]};
  if (no_gear) {
    if (!ds_owned) ng = 1;
    else if (!(gear_before > 0.0f)) ng = 2;
    else if (!(gap <= 1e-4f)) ng = 3;
    else if (debug) ng = 4;
    else {
      ng = 5;
      for (int m = 0; m < 2; ++m) {
        sent[m] = std::max(std::min(raw[m] - gear_before, one), zero);
        uint32_t u;
        std::memcpy(&u, &sent[m], 4);
        uint8_t* w = const_cast<uint8_t*>(s) + 4 * m;
        w[0] = uint8_t(u >> 24);
        w[1] = uint8_t(u >> 16);
        w[2] = uint8_t(u >> 8);
        w[3] = uint8_t(u);
      }
    }
  }
  if (!g_pgr4_dev.load(std::memory_order_relaxed)) return;
  std::lock_guard lock(g_mutex);
  Capture::Q& q = g_cap[pad].q;
  ++q.ng_why[ng];
  if (ng == 5) {
    q.ng_gear_max = std::max(q.ng_gear_max, gear_before);
    for (int m = 0; m < 2; ++m) {
      q.ng_game_max[m] = std::max(q.ng_game_max[m], game[m]);
      q.ng_sent_max[m] = std::max(q.ng_sent_max[m], sent[m]);
      q.ng_over += sent[m] > game[m];
    }
  }
  ++q.mx_runs;
  for (int m = 0; m < 2; ++m) {
    int top = -1;
    float top_v = 0.0f;
    for (int i = 0; i < kMxSrc; ++i) {
      const float x = src[i][m];
      if (!std::isfinite(x) || x == 0.0f) continue;
      ++q.mx_on[i][m];
      q.mx_sum[i][m] += x;
      q.mx_max[i][m] = std::max(q.mx_max[i][m], x);
      if (x > top_v) {
        top_v = x;
        top = i;
      }
    }
    if (top >= 0) ++q.mx_top[top][m];
    q.mx_out_sum[m] += game[m];
    q.mx_out_max[m] = std::max(q.mx_out_max[m], game[m]);
    q.mx_over[m] += raw[m] > one;
  }
  if (erased >= 0.0f) {
    ++q.mx_erased;
    q.mx_erased_max = std::max(q.mx_erased_max, erased);
  }
  q.mx_debug += debug;
  if (!(gap <= 1e-4f)) {
    ++q.mx_differ;
    q.mx_gap_max = std::max(q.mx_gap_max, std::isfinite(gap) ? gap : 1e9f);
    if (q.mx_first.empty()) {
      q.mx_first = fmt::format("game heavy {:.5f} light {:.5f}, recomputed {:.5f} {:.5f}, by source", game[0],
                               game[1], want[0], want[1]);
      for (int i = 0; i < kMxSrc; ++i)
        q.mx_first += fmt::format("{} {} {:.4f}/{:.4f}", i ? "," : "", kMxName[i], src[i][0], src[i][1]);
    }
  }
}

void OnBikeMixer(const uint8_t* base, uint32_t state, bool active) {
  const uint32_t bike = state - 3520;
  const int32_t pad = int32_t(U32(G(base, bike) + 3904));
  if (pad < 0 || pad > 3) return;
  const bool driving = active && Guest(U32(G(base, state) + 16));
  const int32_t n = StepNow(base);
  std::lock_guard lock(g_mutex);
  Capture& c = g_cap[pad];
  ++c.q.mixer_calls;
  c.q.mixer_active += active;
  c.q.mixer_driving += driving;
  if (driving) c.link = {bike, true, n}, g_gone[pad] = 0;
  else if (c.link.vehicle == bike) c.link = Link{};
}

void OnBrake(const uint8_t* base, uint32_t car, int /*wheel*/, bool abs, float used, float pedal,
             float /*slip*/) {
  if (!Guest(car)) return;
  const int8_t pad = int8_t(G(base, car)[0x24]);
  if (pad < 0 || pad > 3) return;
  const int32_t n = StepNow(base);  // the step under way (the counter rises before the physics)
  std::lock_guard lock(g_mutex);
  Capture& c = g_cap[pad];
  if (c.vehicle != car || c.bike) return;
  if (c.calls_n != n) {
    c.calls_n = n;
    c.ncalls = 0;
  }
  if (!std::isfinite(used) || !std::isfinite(pedal)) {
    ++c.q.bad_calls;
    return;
  }
  if (c.ncalls >= kMaxCalls) {
    ++c.q.overflow;
    return;
  }
  c.calls[c.ncalls++] = {used, pedal, abs};
}

PadState StateOf(uint32_t pad) {
  if (pad >= 4) return {};
  const uint32_t s = g_pad_state[pad].load(std::memory_order_relaxed);
  return {(s & 1) != 0, (s & 2) != 0, int(s >> 2)};
}

void OnSend(uint32_t pad, bool gate_open, bool enhanced) {
  if (pad >= 4) return;
  Gate& g = g_gate[pad];
  g.enhanced.store(enhanced, std::memory_order_relaxed);
  g.calls.fetch_add(1, std::memory_order_relaxed);
  if (gate_open) g.open_calls.fetch_add(1, std::memory_order_relaxed);
}

// The tyre marks are always read while the haptics run (pgr4_haptics_slide, 06/12/2026 21:50).
bool WheelTracksWanted() { return REXCVAR_GET(pgr4_haptics); }

TrackCurves* WheelTracksCalls(TrackCurves* calls) {
  TrackCurves* const outer = t_curves;
  t_curves = calls;
  return outer;
}

void OnTrackCurve(uint32_t curve, float y) {
  TrackCurves* const calls = t_curves;
  if (!calls || calls->n >= TrackCurves::kMax) return;
  calls->curve[calls->n] = curve;
  calls->y[calls->n] = y;
  ++calls->n;
}

// The mark is the game's formula at the wheel's input (pgr4_haptics_slide_formula, 08/12/2026), not
// the laid tracks' curve calls: the calls captured by the hook (OnTrackCurve) are not read here.
void OnWheelTracks(const uint8_t* base, uint32_t object, const TrackCurves& /*calls*/) {
  if (!Guest(object)) return;
  const uint8_t* w = G(base, object);
  const uint32_t vehicle = U32(w + 748), index = U32(w + 740);
  if (!Guest(vehicle) || index > 3) return;  // a bike's wheels (4, 5) are not read
  WheelMark m;
  {
    // sub_82445480(vehicle + 736, index): the physics wheel.
    const uint32_t p = vehicle + 736;
    const uint32_t wb = U32(G(base, p) + 960);
    const bool two = G(base, p)[421] != 0;
    const uint32_t pw = index == 0 ? wb : index == 1 ? wb + 160 : index == 2 ? (two ? wb + 160 : wb + 320)
                                                                             : (two ? wb + 160 : wb + 480);
    // The game goes on only with 0x82B58478 +788, the vehicle's +1156 and its +12864 set.
    const bool on = U32(G(base, 0x82B58478) + 788) != 0 && G(base, vehicle)[1156] != 0 &&
                    U32(G(base, vehicle) + 12864) != 0;
    if (on && Guest(wb) && Guest(pw)) {
      const uint8_t* ph = G(base, pw);
      // As the game bounds it: min with 0x82258A24, then 0x82258A0C at or under 0.
      const float hi = F32(G(base, 0x82258A24)), lo = F32(G(base, 0x82258A0C));
      float x = F32(ph + 92) * F32(G(base, 0x82AABE7C));
      x = hi - x >= 0.0f ? x : hi;
      x = -x >= 0.0f ? lo : x;
      m.sf_in = Fin(x);
      m.b109 = ph[109];
      int32_t surface = int32_t(U32(ph + 116));
      const int32_t variant = int32_t(U32(ph + 120));
      const uint8_t* tbl = G(base, 0x82B58478);
      if (int32_t(U32(G(base, 0x82A2D220) + 264)) == 2004) surface = 7;
      else if (surface == -1) surface = 6;
      m.surface = surface;
      if (surface >= 0 && surface < 8) {
        // The track tables (the effects' are +792, +780): +848 the surface's type, +836 the types.
        m.type = int32_t(U32(tbl + 848 + 4 * surface));
        const uint32_t types = U32(tbl + 836);
        // A type's sets: the first with a SlideFactor event read into the mark (pgr4_haptics_slide_
        // formula), its index; -1 if none.
        float v = 0.0f;
        uint32_t curve_def = 0;
        SfCurve c;
        const auto type_sets = [&](int32_t type, int32_t only) {
          if (type < 0 || !Guest(types)) return -1;
          const uint32_t ty = U32(G(base, types + 4u * uint32_t(type)));
          if (!Guest(ty)) return -1;
          const uint32_t sets = U32(G(base, ty) + 20);
          const int32_t n = int32_t(U32(G(base, ty) + 24));
          for (int32_t s = only >= 0 ? only : 0; Guest(sets) && s < n && s < 64; ++s) {
            const int k = SetSlideCurves(base, sets + 12u * uint32_t(s), m.sf_in, v, curve_def, c);
            if (only >= 0) return k ? s : -1;
            if (k) return s;
          }
          return -1;
        };
        if (m.type > -1 && Guest(types) && variant >= -7 && variant < 64) {
          const uint32_t ty = U32(G(base, types + 4u * uint32_t(m.type)));
          if (Guest(ty)) {
            m.set = int32_t(U32(G(base, ty + 4u * uint32_t(variant + 7))));
            const uint32_t sets = U32(G(base, ty) + 20);
            if (m.set > -1 && m.set < int32_t(U32(G(base, ty) + 24)) && Guest(sets)) {
              if (type_sets(m.type, m.set) >= 0) m.curve_from = 0;
            }
          }
        }
        if (m.curve_from < 0 && m.type > -1) {
          if (type_sets(m.type, -1) >= 0) m.curve_from = 1;
        }
        for (int k = 0; m.curve_from < 0 && k < 8; ++k) {
          const int32_t other = int32_t(U32(tbl + 848 + 4 * k));
          if (other == m.type) continue;
          if (type_sets(other, -1) >= 0) m.curve_from = 2;
        }
        if (m.curve_from >= 0) m.formula = m.b109 ? v : 0.0f;
      }
    }
  }
  // The vehicle's physics, the pad's car (sub_82437AA8's pairs); else keyed by the vehicle.
  uint32_t physics = 0;
  const uint32_t vehicles = std::min<uint32_t>(U32(G(base, 0x82AAB008)), 10u);
  const uint32_t pairs = U32(G(base, 0x82A84478));
  for (uint32_t i = 0; Guest(pairs) && i < vehicles; ++i)
    if (U32(G(base, 0x82AAAFE0 + 4 * i)) == vehicle) physics = U32(G(base, pairs + 8 * i + 4));
  std::lock_guard lock(g_marks_mutex);
  if (g_marks.size() > 64) g_marks.clear();  // cars gone
  CarMarks& cm = g_marks[physics ? physics : vehicle];
  if (cm.vehicle != vehicle) cm = CarMarks{};  // another vehicle on this physics: its marks anew
  cm.vehicle = vehicle;
  cm.wheel[index] = m;
  ++cm.updates;
}

}  // namespace pgr4_haptics
