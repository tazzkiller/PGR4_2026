// The force feedback made from the vehicle's handling, ENHANCED where the game's own is ORIGINAL (src/pgr4_wheel_force.cpp).
// Tazz, 31/12/2026: « je voulais rien perdre de tout ce qu'un volant doit faire, juste que ce soit bien fait »; 01/01/2027: « tu
// mets tout direct en place », each number the game's own or a published one, and what is a choice of ours said to be one.
//
// Two halves: what each physics step says, a sixtieth of a second each whatever the frame rate (CarFeel, BikeFeel, GroundFeel,
// PuddleFeel, RubFeel), and what the motor's thread makes of it every two milliseconds with the wheel's own place and speed
// (MotorFeel). 1 is the whole of the motor.
//
// Published, by the names used below:
// - Chalmers: J. Bergstrom, D. Jansson, "Development and Implementation of Torque Feedback for Steer-by-wire systems", Chalmers
//   University of Technology, 2023: a wheel's torque measured in a production car and made again by a motor of 8 N m. Their
//   torques are here over these 8 N m;
// - Laws: Laws, Gadda, Kohn, Yih, Gerdes, Milroy, "Steer-by-wire suspension and steering design for controllability and
//   observability", IFAC 2005, table 2 and section 2: the front tyres' trails of a measured car;
// - Hsu: Y. Hsu, "Estimation and control of lateral tire forces using steering torque", Stanford, 2009, eq. 2.12 to 2.15;
// - Linux: drivers/input/ff-core.c, compat_effect(): a pad's vibration on a device that has only a wave to give.
//
// What pulls:
// - a car's front tyres (FrontPull). A tyre turns the wheel by its side force times its trail. The force is the game's own law for
//   its tyres with the car's own numbers (TyreCurve), for this moment and for where the wheel is now: the force the game keeps of a
//   tyre is a mean of the last tenth of a second, and against a wall 2 to 4 times what the tyre makes. The trail is the tyre's own,
//   gone at its limit (Hsu), and the steering's, which stays: 22.5 mm (the middle of 20 to 25) and 28 mm (Laws). At the limit of
//   both tyres, under what the front bears at rest, it is what the game lets its own spring for a wheel pull at most
//   (CentreSaturation, 220 of 255); the load the car puts on them and the air's push on it make it heavier, as they do there;
// - the front sliding alone: the tyres' pull falls from the limit on, slowly at first, to nothing at 1.5 times it (Chalmers, 4.6:
//   a parabola level at the limit; their text says 1.5 twice, their figure 4.4 shows 2.5: the text's). As it goes, the game's own
//   springs for a wheel come in its place (FrontPull::Back; Tazz: « c'est normal le volant qui revient plus au centre ? »): one
//   to where the front rolls straight, 64 of 127 for the whole of the way, its place there by CentreOffsetScale, 0.75; and past
//   the limit one of 20 of 127 against it. In the game a front that slides never leaves the wheel without a pull. That they come
//   as the other goes, and not beside it, is ours;
// - a slide of the rear: as its tyres go past their limit the front ones keep the steering's trail, and the pull is to where the
//   front rolls straight: it steers into the slide by itself. How far the rear has let go is from its limit to twice it, a half for
//   each wheel, as the game has a front tyre's own chatter fade (0x821B5D88, sub_822E2880). That it is by the rear is ours;
// - a bike's handlebar: the game's own spring to the centre (sub_823105F0: CentreCoefficient 64 of 127, CentreSaturation 220 of
//   255, whole from FeedbackSpeed, 10 m/s), by the load of its tyres in a bend, sqrt(1 + g^2). The game itself puts its physics'
//   torque on the handlebar there, 1 to 1700 N m and back from a step to the next: not kept (Tazz: « garder le nôtre »);
// - a vehicle the game drives: that same spring alone;
// - at rest and to 36 km/h: the game's friction (src/pgr4_wheel_force.cpp), a bike's too (ours: the game gives it to cars alone);
// - what holds the wheel's own movement back: 12.5 mN m s/rad for each km/h from 40 to 120, less the further the wheel is from
//   where nothing pulls it, by exp(-0.2 x^2), x in radians (Chalmers, 4.12 and 4.13: the least that keeps it from overshooting);
// - the end of the steering, on a wheel that turns further: a parabola to the whole motor over 15 degrees, and what damps it, 700
//   mN m tanh(2 x) by the square of the speed (Chalmers, 4.8 and figure 4.5). Beside the strength, so that it always holds.
//
// What pushes to a side:
// - a knock: the impulse of the contact, as the game takes it for its pad and its wheel: 0x82258A40 of it, the whole at 10000 N s,
//   halved at each pass of its mixer, two steps (0x82A8183C). With its side, which the game leaves out. Another vehicle's by the
//   same measure is ours, and a bike's: the game has that one for its pad alone, whole from 10 N s, without a side: a wall it rests
//   against would throw its handlebar from a side to the other;
// - a front wheel over a bump or a kerb: how fast the game moves its suspension, by the scale the game's wave for the ground has for
//   it. That one wheel less the other pulls is ours: the game makes a vibration of them.
//
// What vibrates:
// - the ground: the game's own wave for a wheel, kerbs, grass, gravel, the road's small bumps (GroundFeel);
// - the tyres near their limit and past it: in that wave, the game's chatter for the front ones, from 0.75 of their limit to the
//   whole at it (sub_822E2880). It goes there as they slide on; here it stays, and comes for the rear and for a bike's tyres too, by
//   the game's word for each (its slip, along and across, over its limit). That is ours, at the game's own strength;
// - what the game has for a pad's two motors (contacts, puddles, cobbles, a bike's bumps, the gears) and the ABS: one wave of 50 ms,
//   two thirds of the motor for the slow one and a third for the fast one (Linux). The gears at half of that, the cobbles at what
//   Tazz has settled on (« c'est bien »), the rest whole;
// - the ABS: what the game's own keeps from the front brakes (sub_822E63C0: over 1 m/s a wheel's brake is the torque that takes its
//   tyre to its most grip, not the pedal's), of all the pedal asks of them; 4 times that share, 0.75 at most: Tazz's own for a
//   DualSense's brake. It beats at each turn of the front wheels, within the 2 to 15 times a second of a real one (BMW's training,
//   ST056, ABS Fundamentals, page 4);
// - the engine near its limit: the vehicle's own vibration in the game's data (a car's engineVibrationScale; a bike's source in its
//   pad's mixer, sub_822F79D8), on the fast motor's third, from where the game lets the engine go again after a cut
//   (powerCutFraction) to its limit; once for each cycle of the engine, two turns. At its limit, a jolt of the same strength at each
//   cut of the game's, a step long, one way then the other.
//
// What the motor cannot give: what pulls is bent from CentreSaturation on, never cut flat, and what vibrates comes after it, so that
// a wheel at its most still tells the ground. The shape of that bend is ours.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace pgr4::wheel {
// How much of each effect, 0 to 2, 1 as made: the lines of the menu.
struct Gains {
  float aligning = 1, oversteer = 1;              // a car's
  float stop = 1;                                 // the end of the steering
  float scrub = 1, texture = 1, impact = 1;       // the tyres past their limit; the ground; the contacts
  float damping = 1;                              // the game's friction too
  float spring = 1;                               // what pulls to the centre, under FeedbackSpeed
  float engine = 1, limiter = 1, shift = 1;
  bool air = true;  // the front tyres' pull grows with the air's push on the car
  bool back = true;  // a front that slides leaves the wheel to the game's springs, not to nothing
  float abs = 4;    // times the share of the brakes it keeps; 0: not felt
  bool operator==(const Gains&) const = default;
};
// From one end to the other, in degrees: the wheel's own way, and the steering's: a car's (0: the wheel's), a bike's. The
// console's wheel turned 270, and so does one whose way is not said.
struct Reach {
  static constexpr float kConsole = 270;
  float whole = kConsole, car = kConsole, bike = kConsole;
  bool operator==(const Reach&) const = default;
};

// The side force of a tyre by its slip, the game's own (sub_822E6938, sub_822E8810), its numbers the car's. A slip is a speed
// across over the one along, by the car's own unit; the force is the slip by Share, by what does not depend on it.
struct TyreCurve {
  uint32_t kind = 0;                      // +0x74: 0 for all of the game's 115 cars
  float peak = 0, past = 0;               // +0x54: the slip of the most grip; +0x58: past which it is all lost, of it
  float falloff = 1, falloff_braked = 1;  // what is left of it then: +0x40; +0x3C, a front tyre braked
  float unit = 0, least = 0;              // +0x60 by +0x5C; 0x82258A54, m/s
  float Slip(float along, float across) const { return across / (std::fabs(along) + least) / unit; }
  float Share(float slip, float left) const;
  // The slip the law goes by, for one across and one along (below 0: braked), and that slip by its share.
  float Whole(float across, float along, bool apart) const {
    return apart && along < 0 ? std::fabs(across) : std::hypot(across, along);
  }
  float Of(float across, float along, bool apart) const {
    return across * Share(Whole(across, along, apart), apart && along < 0 ? falloff_braked : falloff);
  }
  bool operator==(const TyreCurve&) const = default;
};
// The two front tyres' pull on the wheel at a step, with the front wheels turned any further than they were.
struct FrontPull {
  struct Tyre {
    float along[2] = {}, across[2] = {};  // the ground's speed on its axes, then on them a quarter of a turn further, m/s
    float force = 0;                      // what its slip is multiplied by, N; 0: it bears nothing
    float slip_along = 0;
    bool apart = false;
    bool operator==(const Tyre&) const = default;
  };
  TyreCurve curve;
  Tyre tyres[2];
  float let_go = 0, kept = 1;  // how far the rear has let go, 0 to 1; how much of the steering's trail is kept for it
  float scale = 0;             // of the motor, for a newton at the limit's trail
  float steered = 0, largest = 0;  // the steering it was made with, -1 to 1; the angle at its end, rad. 0: there is none
  // The game's springs, for a front that slides: of the motor for the whole of the steering's half, the one to the centre and the
  // one against it past the limit; what each pulls at most; the wheel's place then, the one they go to, and the front's limit from
  // there on, all -1 to 1.
  float spring = 0, loose = 0, spring_most = 0, loose_most = 0;
  float place = 0, centre = 0, edge = 0;
  float Trail(float over) const;   // for a slip over its limit; 1 at the limit
  float Lost(float over) const;    // of a tyre's pull, what its slide has taken: the springs' share, 0 to 1
  float Back(float angle) const;   // the two springs together, right positive
  float Turned(float angle) const;  // rad, right positive
  float At(float steering) const { return Turned((steering - steered) * largest); }
  bool operator==(const FrontPull&) const = default;
};

// A physics step's, for the motor's thread: 1 the whole of the motor, positive turning the wheel right.
struct Layers {
  static constexpr float kMost = 220.0f / 255.0f;  // CentreSaturation as the game starts with it
  bool bike = false;
  bool control = true;  // the player's; else the spring alone
  bool sound = true;    // false: made from a number that is none, not to be felt
  float speed = 0;      // m/s
  // What pulls.
  float aligning = 0;       // the front tyres' pull with the front wheels as they were in this step
  FrontPull front;          // ... and for any place of the wheel; `largest` 0 without the linear steering
  float steered = 0;        // the steering this step was made with, -1 to 1
  float straight = 0;       // ... the one with which nothing would pull
  float centring = 0;       // the spring to the centre, for the whole of the steering's half
  float most = kMost;       // what pulls is bent from there on, and the spring pulls no more
  // What pushes to a side.
  float knock = 0, tug = 0;
  // What vibrates.
  float ground = 0, ground_period = 0, chatter = 0;  // the ground's wave, seconds; of it, the tyres'
  float heavy = 0, light = 0;                        // a pad's slow and fast motors: contacts, puddles, cobbles
  float kick[2] = {}, bumps[2] = {};                 // ... a change of gear, a bike's suspensions
  float abs = 0, abs_period = 0;                     // ... on the slow one, seconds
  float hum = 0, hum_hz = 0;                         // the engine
  float cut = 0;                                     // a cut's jolt
  uint32_t cuts = 0;                                 // counted: one is felt as it moves
  // The probe's.
  float revs = 0;  // over the limit
  bool limiter = false, shift_down = false;
  uint32_t shifts = 0;
  bool Finite() const;
};
// A pad's two motors on a wheel (Linux): one wave, two thirds of it for the slow one and a third for the fast one.
constexpr float kPadWave = 0.05f;  // s
constexpr float kPadShare[2] = {2.0f / 3.0f, 1.0f / 3.0f};

// What the player's wheel gives the game at that moment.
struct Given {
  float steering = 0;    // -1 to 1, right positive
  float largest = 0;     // with the linear steering, the front wheels' angle at its end, rad; 0 without
  bool to_line = false;  // the game drives, to the line of a rolling start: it is the player's from there
};

// The gears: their changes counted.
struct GearFeel {
  int gear = 0;
  uint32_t shifts = 0;
  bool down = false;
  bool Step(int now) {
    const bool changed = now != gear && gear != 0;
    if (changed && now != 0) ++shifts, down = now < gear;
    gear = now;
    return changed;
  }
};
// The engine at its limit, by the game's flag: its cuts counted.
struct LimiterFeel {
  bool was = false, on = false;
  uint32_t cuts = 0;
  // `cut`: the flag; `limit`: rising now, it is for the engine's speed; `other`: it is for something else from here.
  void Step(bool cut, bool limit, bool other) {
    if (cut && !was) on = limit, cuts += limit;
    if (!cut || other) on = false;
    was = cut;
  }
};

// `base`: the game's memory. Each is made anew for another vehicle.
class CarFeel {
 public:
  // After the gearbox's step (sub_822DE628). `player`: the game's own word that the player drives it.
  Layers Step(const uint8_t* base, uint32_t car, const Given& given, bool player, const Gains& gains = {});
  // A contact of its body in the physics' step before that: the impulse it gives the body, N s. The largest to a side is kept.
  void Knocked(const uint8_t* base, uint32_t car, const float (&push)[3]);
  // One call of the game's brake for a front wheel on the ground, its ABS on, since the step before: the torque the pedal asks,
  // the one that takes its tyre to its most grip, N m.
  void Braked(float asked, float most);
  struct Seen {  // the last step's, for the probe
    bool known = false;                // the tyres' law is one the game has
    float load = 0;                    // N, what the front bears
    float reference = 0, still = 0;    // ... what the game has it bear straight on at a steady speed, and at rest; 0: not known
    float asked = 0, kept = 0;         // the torque asked of the front brakes, their calls together, N m; the share the ABS keeps
    // The tyres' law against the game's own: the slip it is given, and the side force it makes of it, over the load; how far the
    // force the game keeps is from it, the same way.
    float slip_apart = 0, law_apart = 0, late = 0;
    float past_front = 0, past_rear = 0;  // the game's slip of the tyre furthest past its limit, over it; 0: none is
    float along = 0;                      // of that tyre's, its share along: a wheel that spins or is locked
    float share = 0;                      // the front's slip across over its limit, the most of the two
    float push = 0;                       // the knock of this very step, before its gain
    // A slide: the rear's slip across over its limit, the most of the two, and how far it has let go; the front's slip over its
    // limit, a way or the other (positive: to be steered right); the angle at which the game has its front rolling straight and the
    // one it is at, rad.
    float rear = 0, let_go = 0, front = 0, straight = 0, angle = 0;
    // The front sliding: the game's springs' share of the pull and what they give of it; how far the wheel is from where they go,
    // of the steering's half; what they give there at the least, whole: the one past the limit counted from the centre on.
    float lost = 0, back = 0, off = 0, least = 0;
  };
  const Seen& Last() const { return seen_; }

 private:
  Layers Made(const uint8_t* base, uint32_t car, const Given& given, bool player, const Gains& gains);
  GearFeel gears_;
  LimiterFeel limiter_;
  float knock_ = 0, knocked_ = 0;  // the knock as it falls; the largest since the last step
  float asked_ = 0, over_ = 0;     // of the front brakes since the last step: the torque asked; of it, past what the tyres take
  Seen seen_;
};
class BikeFeel {
 public:
  // After the gearbox's step (sub_822FB680). `rpm`: sub_822FAEB8's; `suspensions`: sub_822F1168's for each wheel, m/s.
  Layers Step(const uint8_t* base, uint32_t bike, uint32_t gearbox, float rpm, const float (&suspensions)[2], bool player,
              const Gains& gains = {});
  void Knocked(const uint8_t* base, uint32_t bike, const float (&push)[3]);  // as a car's

 private:
  GearFeel gears_;
  LimiterFeel limiter_;
  float knock_ = 0, knocked_ = 0;  // as a car's
  int32_t step_ = 0;               // the game's count of its steps then: a bike makes up to four in each
};

// The game's own wave for the ground under the wheels, as it gives it to the console's wheel (a car: sub_822E2880, 0x822E2A5C to
// 0x822E2C20; a bike: sub_822F9D70, then sub_823105F0), its numbers read where the game keeps them, its knocks left out (they are
// felt on their own); with the tyres past their limit in it.
class GroundFeel {
 public:
  struct Wave {
    float level = 0, period = 0;  // 0 to 1 of the motor, seconds
    float rough = 0;              // of that level, what grass, gravel and sticky ground bring; the rest is the kerbs' and ...
    float springs = 0;            // ... the suspensions': the road's small bumps, a car's
    float chatter = 0;            // beside that level, the tyres near their limit and past it
    float fastest = 0;            // of the suspensions, m/s
    float over = 0;               // the slip of the tyre furthest past its limit, over it; 0: none is
    float along = 0;              // ... of it, its share along
    uint32_t codes = 0;           // the surfaces under the wheels, a bit each
    uint8_t kerbs = 0, down = 0;  // the wheels on a kerb; the ones that steer, for a bike both, on the ground
  };
  // After a physics step. `springs`: how much of the suspensions, 1 as the game has them, 0 none of them.
  Wave Step(const uint8_t* base, uint32_t vehicle, bool bike, float springs);
  // The probe's: the whole of a car's oscillation as the game makes it, over its magnitude, its own chatter and the knock too.
  static float Whole(const uint8_t* base, uint32_t car);

 private:
  uint32_t random_ = 0x2F6E2B1;
  int32_t drawn_at_ = -1;
  float drawn_ = 0;
};

// The puddles under the wheels, as the game has them for a pad's two motors (a car: sub_822DEF08, a bike: sub_822F79D8), which it
// drives on a wheel too (sub_822E2880, before its forces: those know nothing of the water). A wheel's +0x100, a bike's +0xA38: 1 a
// shallow one, 2 a deep one.
struct PuddleFeel {
  float slow = 0, fast = 0;  // 0 to 1 of each motor
  bool shallow = false, deep = false;
  static PuddleFeel Now(const uint8_t* base, uint32_t vehicle, bool bike);
};

// The body rubbing against a wall or another vehicle: the force the game gives the sound it has for it (sub_82415808, one
// call for each point that touches), made into a level by that sound's own numbers.
class RubFeel {
 public:
  // `step`: the game's count of its physics steps, sixty a second; `speed`: of the rubbing, m/s.
  void Touch(float force, float speed, int32_t step);
  float Level(int32_t step) const;

 private:
  bool any_ = false;
  float force_ = 0, speed_ = 0;
  int32_t step_ = 0;
};

// The motor's half, on its thread.
class MotorFeel {
 public:
  static constexpr double kStaleSeconds = 0.25;  // no step for this long: a pause, a loading
  // `fresh`: the layers are not stale; `live`: they are to be felt; `place`: where the wheel is, -1 to 1 over its whole
  // way, right positive; `strength`: 0 to 1; `dt`: since the last time, in seconds. The force, -1 to 1, right positive.
  float Level(const Layers& p, bool fresh, bool live, float place, float strength, float dt, const Gains& gains = {},
              const Reach& reach = {});
  bool Silent() const { return fade_ <= 0; }
  struct Parts {
    float tyres = 0, spring = 0, damping = 0;  // what pulls, before the strength, and all of it
    float pulls = 0;
    float push = 0, ground = 0, pads = 0, contact = 0, kick = 0, bumps = 0, abs = 0, hum = 0, cut = 0;  // what comes after its limit
    float shakes = 0, kept = 0;  // all of that, as asked and as the motor's end leaves it
    float lost = 0, over = 0;    // what the motor's limit takes of what pulls; what its end takes of the whole
    float stop = 0;              // the stop's, beside the strength
    float ahead = 0, turned = 0;  // the steering beyond the one of the step, and what the tyres' pull gains for it
    float turning = 0;           // the wheel's speed, rad/s
    float fade = 0;
    bool none = false;  // it was no number: begun again
  };
  const Parts& Last() const { return parts_; }

 private:
  Parts parts_;
  float fade_ = 0, place_ = 0, turning_ = 0;
  FrontPull front_;  // the last step's law, or what it said without one; what is left to ease of its change
  float held_ = 0, eased_ = 0;
  float centring_ = 0, push_ = 0, ground_ = 0, abs_ = 0, hum_ = 0;
  float contact_[2] = {}, kick_[2] = {}, bumps_[2] = {};
  float ground_phase_ = 0, pad_phase_ = 0, abs_phase_ = 0, hum_phase_ = 0;
  float cut_time_ = 1, cut_sign_ = 1;
  uint32_t cuts_seen_ = 0;
  bool place_known_ = false;
};
}  // namespace pgr4::wheel
