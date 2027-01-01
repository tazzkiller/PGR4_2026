// The force feedback of the racing wheels (30/12/2026, branch steering_wheel, docs/plan_volants.md step 2).
//
// The game has all of it for the console's wheel, and none of it is made up here. At each of its frames it turns the
// physics into six values (sub_822E2880 for a car, sub_822F9D70 for a bike), 0 while it is paused, in a replay or when
// its scripts have them off (EnableFFBAndRumble: sub_822DCB18), and those into four effects it keeps in its place's data (sub_823105F0):
// an oscillation (kerbs, rough ground, knocks, the tyres' chatter), a spring to the centre, a spring from the edge of
// the grip, a friction. It gives them to the console's own library by seven functions, which want the console's wheel:
// for a place that has a wheel of ours with a motor, those seven are answered here, and what they are given goes to the
// wheel (src/wheel_force.h). Every other place goes through the game's code alone.
//
// The library's answers (sub_82310C78, the one that calls them): each is taken as begun by 0x3E5, and done when its
// overlapped's first word is no longer that, 0 for no error, the second the count of effects done. Done at once here:
// the game then goes on at its next frame, as it does on the console at best.
//
// The units: the game speaks the language of USB's force feedback norm (Device Class Definition for Physical Interface
// Devices 1.0: the effects' kinds 4, 8 and 11 and the condition's six fields in its order), on 8 bits, and DirectInput
// has the same formula (DICONDITION) over 10000: 127 is the whole of what is signed (centre, strengths), 255 of what is
// not (limits, dead zone, amplitude, gain), a period is in milliseconds. Its friction has a centre of 127
// (Wheel.DrivingEffects.Feedback.FrictionCentre): a friction has none in the norm's text, it is not passed on.
//
// The player may have another one in its place, ENHANCED where the game's is ORIGINAL (Tazz, the same day: « oui,
// ajoute-le », « tu appelles celui du jeu original, enfin le même nom qu'on a mis pour les vibrations »), made from the vehicle's
// handling at each of its physics steps by the game's own numbers (src/wheel_feel.h). The game's own word on whether there is
// anything to feel holds for both.
//
// The game's are made for a wheel that turns as the console's and for its own steering: where the player has another angle,
// or the linear steering (src/pgr4_wheel_steer.h), they are put where the wheel is (AsItTurns).
#include "pgr4_wheel_force.h"

#include "pgr4_wheel_setup.h"
#include "pgr4_haptics.h"
#include "pgr4_wheel_steer.h"
#include "wheel_force.h"

#include <array>
#include <atomic>
#include <bit>
#include <cmath>
#include <cstring>
#include <mutex>
#include <string>

#include <fmt/format.h>
#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/logging.h>
#include <rex/system/xmemory.h>

REXCVAR_DEFINE_BOOL(pgr4_wheel_ffb, true, "PGR4",
                    "The game's force feedback, played by a racing wheel that has a motor (off: its motor is let go)");
REXCVAR_DEFINE_DOUBLE(pgr4_wheel_force, 1.0, "PGR4",
                      "The force feedback's strength, 0 to 1: 1 is the whole of what the game asks");
REXCVAR_DEFINE_BOOL(pgr4_wheel_ffb_enhanced, true, "PGR4",  // Tazz (30/12/2026): « mets amélioré par défaut »
                    "The force feedback made from the vehicle's handling: the tyres' own pull, slides, the ground, knocks, the "
                    "ABS, the engine, in place of the game's (off: ORIGINAL)");
// Tazz (01/01/2027), after driving with them: « enregistre comme valeur par défaut ma config ». What a wheel starts with, this
// strength, its effects under it and the ABS off. How far the wheel turns stays each player's own, and the gears their profile's.
REXCVAR_DEFINE_DOUBLE(pgr4_wheel_force_enhanced, 0.7, "PGR4", "The strength of that one, 0 to 1 of the motor's");
// ... and each of its effects, a line each in the wheel's options, read at each step.
#define PGR4_WHEEL_GAIN(name, start, text) \
  REXCVAR_DEFINE_DOUBLE(pgr4_wheel_feel_##name, start, "PGR4", "ENHANCED force feedback, 0 to 2, 1 as made: " text)
PGR4_WHEEL_GAIN(aligning, 1.0, "the front tyres' pull to the centre in a bend, gone as they slide");
PGR4_WHEEL_GAIN(oversteer, 0.5, "in a slide of the rear, what the front tyres keep to steer into it");
PGR4_WHEEL_GAIN(stop, 1.0, "the stop at the end of the steering, on a wheel that turns further");
PGR4_WHEEL_GAIN(scrub, 0.75, "the tyres' vibration near their grip and past it");
PGR4_WHEEL_GAIN(texture, 1.0, "kerbs, rough ground, cobbles and bumps");
PGR4_WHEEL_GAIN(impact, 1.0, "knocks, landings, a wall or a vehicle rubbed against");
PGR4_WHEEL_GAIN(damping, 0.5, "what holds the wheel's own movement back, the game's friction at a standstill too");
PGR4_WHEEL_GAIN(spring, 1.0, "what pulls to the centre under 36 km/h");
PGR4_WHEEL_GAIN(engine, 0.0, "the engine's hum near its limit");
PGR4_WHEEL_GAIN(limiter, 0.0, "the engine at its limit");
PGR4_WHEEL_GAIN(shift, 0.0, "the kick of a change of gear");
#undef PGR4_WHEEL_GAIN
// What it is made of beside, read at each step.
REXCVAR_DEFINE_BOOL(pgr4_wheel_feel_ground, true, "PGR4",
                    "ENHANCED force feedback: the game's own wave for a wheel, kerbs, rough ground and the road's bumps (off: none "
                    "of them)");
// Tazz (31/12/2026): « en debut de course et en depart lancé le volant est mou », then, on a bike: « frotter un mur faisait
// rien ».
REXCVAR_DEFINE_BOOL(pgr4_wheel_feel_before_start, true, "PGR4",
                    "ENHANCED force feedback: all of it from the end of the load, in a rolling start while the game drives to the "
                    "line (off: the spring to the centre alone until the line)");
REXCVAR_DEFINE_BOOL(pgr4_wheel_feel_friction, true, "PGR4",
                    "ENHANCED force feedback: the game's own friction for a car that stands still or crawls, gone at 36 km/h, a "
                    "bike's too (off: none)");
REXCVAR_DEFINE_BOOL(pgr4_wheel_feel_contacts, true, "PGR4",
                    "ENHANCED force feedback: the body's knocks, landings and rubbing, by the game's own sounds and force for "
                    "them, as the pads' with VIBRATION ENHANCED, the cobbles and the puddles (off: the knocks' pull alone)");
// Tazz (31/12/2026): « je ressens aucune surface de route », « ajoute les pavés au volant », and what the pads had besides. The
// game's own wheel tells grass, gravel, sticky and kerbs from the road, and nothing more; these are as a pad has them, each by
// the game's own level times this, then times pgr4_wheel_feel_texture. The cobbles are at what he has settled on, on his wheel
// (« augmente de 25% », « c'est bien »): 0.309 of the motor in the wave they have now, the same work as in the two they had. The
// roads' rolling at none (told to Tazz: the asphalt stays smooth). The puddles are the game's, which drives a pad's motors on a
// wheel too, and no setting of the menu's effects changes them (Tazz: « tu mets la valeur de base et tu l'intègres pas dans les
// réglages, elle garde toujours son comportement original »): not pgr4_wheel_feel_texture either. The wheel goes light there
// besides, by the tyres' grip.
REXCVAR_DEFINE_DOUBLE(pgr4_wheel_feel_cobbles, 0.309, "PGR4",
                      "ENHANCED force feedback, 0 to 2: the cobbles, by the game's own sound of the wheels on them, on a pad's two "
                      "motors (0: none, as the game's own wheel)");
REXCVAR_DEFINE_DOUBLE(pgr4_wheel_feel_puddles, 1.0, "PGR4",
                      "ENHANCED force feedback, 0 to 2: the vibration in the puddles, the game's own at 1, whatever the menu's "
                      "effects are at (0: none)");
REXCVAR_DEFINE_DOUBLE(pgr4_wheel_feel_road, 0.0, "PGR4",
                      "ENHANCED force feedback, 0 to 2: the roads' rolling, by the game's own sound of it, on the fast motor as "
                      "on a pad (0: a smooth road)");
// Tazz (31/12/2026): « augmente de 25% pour les surface hors piste ( herbes,gravier,etc etc ) ».
REXCVAR_DEFINE_DOUBLE(pgr4_wheel_feel_rough, 1.25, "PGR4",
                      "ENHANCED force feedback, 0 to 2: grass, gravel and sticky ground, times the game's own wave for them, the "
                      "kerbs' part and the pace left as they are (1: as the game has it, 0: none)");
// Tazz (31/12/2026): « Les petites bosses de la route, juste ça ».
REXCVAR_DEFINE_DOUBLE(pgr4_wheel_feel_springs, 1.0, "PGR4",
                      "ENHANCED force feedback in a car, 0 to 2: the road's small bumps, how fast its suspensions move, in the "
                      "game's own wave for the ground (1: as the game has them, 0: none)");
// Tazz (01/01/2027), of his list of what a wheel is to tell: « tu mets tous ce qui manque en place direct », and of the second: « tu
// mettras une option pour l'activer désactiver dans le menu ».
REXCVAR_DEFINE_BOOL(pgr4_wheel_feel_air, true, "PGR4",
                    "ENHANCED force feedback in a car: the front tyres' pull grows with the air's push on the car, as the game has "
                    "it (off: that push is taken out of it)");
// Tazz (01/01/2027): « c'est normal le volant qui revient plus au centre ? »
REXCVAR_DEFINE_BOOL(pgr4_wheel_feel_back, true, "PGR4",
                    "ENHANCED force feedback in a car: as its front slides, the game's own springs for a wheel bring it back, lighter "
                    "than the tyres did (off: nothing does)");
REXCVAR_DEFINE_BOOL(pgr4_wheel_feel_abs, false, "PGR4",
                    "ENHANCED force feedback in a car: the ABS is felt as it works, by the torque the game's own keeps from the "
                    "front wheels (the wheel's options; off: nothing of it)");
REXCVAR_DEFINE_DOUBLE(pgr4_wheel_feel_abs_level, 4.0, "PGR4",
                      "ENHANCED force feedback: how strong the ABS is, 0 to 8: times the share of the brake it keeps, 0.75 of a "
                      "pad's slow motor at most (4: Tazz's for a DualSense's brake)");
REXCVAR_DEFINE_BOOL(pgr4_wheel_bike_period, true, "PGR4",
                    "The force feedback on a bike: a knock does not stretch the oscillation's period, as it does not on a "
                    "car (off: as the game, minutes long)");

bool Pgr4P2Probe();  // src/pgr4_profile.cpp: development, with a capture folder
bool Pgr4PcTest();   // src/pgr4_pc_test.cpp
bool Pgr4DrivenToTheLine(const uint8_t* base, uint32_t vehicle);  // src/pgr4_hooks.cpp

using pgr4::wheel::Clock;
using pgr4::wheel::Force;
using pgr4::wheel::Forces;
using pgr4::wheel::ForceSet;
using pgr4::wheel::Layers;

namespace {
constexpr uint32_t kPlaces = 0x82A90680 + 0x14, kPlaceBytes = 0x760;  // src/pgr4_wheel.cpp's
constexpr uint32_t kKind = 0x685, kFlags = 0xD8, kTries = 0xDC, kStep = 0x420, kEffects = 0x440, kEffectBytes = 0x74;
constexpr uint8_t kPlugged = 0x20, kHasForces = 0x10;
constexpr uint32_t kBegun = 0x3E5;

uint32_t Be32(const uint8_t* base, uint32_t a) { return rex::memory::load_and_swap<uint32_t>(base + a); }
float BeF(const uint8_t* base, uint32_t a) { return std::bit_cast<float>(Be32(base, a)); }
int32_t BeI(const uint8_t* base, uint32_t a) { return int32_t(Be32(base, a)); }
void Put32(uint8_t* base, uint32_t a, uint32_t v) { rex::memory::store_and_swap<uint32_t>(base + a, v); }

// Never destroyed (src/wheel_force.h).
Forces& Motors() {
  static Forces& forces = *new Forces([](bool warning, const std::string& line) {
    if (warning) {
      REXLOG_WARN("{}", line);
    } else {
      REXLOG_INFO("{}", line);
    }
  });
  return forces;
}

// How long the forces the game last asked for are kept without it working them out again. It does so at each of its
// frames as long as there is a vehicle, 0 while it is paused (sub_82303818) and once the race is over (the game drives
// then: sub_822E2880, its driver state 1); without one, in its menus and as it loads, what was left on would stay.
constexpr std::chrono::milliseconds kForgotten{1000};

// The game's, one place each.
struct Place {
  bool ours = false;  // its library's calls are answered here
  ForceSet forces;
  Clock::time_point told{};  // when the game last worked its forces out
  uint32_t created = 0, changed = 0, operated = 0, rumbles = 0;  // the probe's
};
std::mutex g_mutex;  // over them: the game's controllers and its probe
std::array<Place, Forces::kPlaces> g_places;

Place* Ours(uint32_t place) {
  return place < g_places.size() && g_places[place].ours ? &g_places[place] : nullptr;
}
void Done(uint8_t* base, uint32_t overlapped, uint32_t count) {
  if (!overlapped) return;
  Put32(base, overlapped + 4, count);
  Put32(base, overlapped, 0);
}

int32_t Whole(int32_t value, int32_t whole) {
  const int64_t v = int64_t(value) * DI_FFNOMINALMAX;
  return std::clamp(int32_t((v + (v < 0 ? -whole : whole) / 2) / whole), -DI_FFNOMINALMAX, DI_FFNOMINALMAX);
}
// One of the game's (sub_82310A08, sub_823105F0), in DirectInput's units.
Force FromGame(const uint8_t* base, uint32_t at) {
  Force f;
  const uint32_t kind = Be32(base, at + 4);
  f.kind = kind == 4 ? Force::kSine : kind == 8 ? Force::kSpring : kind == 11 ? Force::kFriction : Force::kNone;
  f.gain = Whole(BeI(base, at + 0xC), 255);
  if (f.kind == Force::kSine) {
    f.height = Whole(BeI(base, at + 0x2C), 255);
    f.period = int32_t(std::min<int64_t>(int64_t(BeI(base, at + 0x38)) * 1000, INT32_MAX));
  } else if (f.kind != Force::kNone) {
    if (f.kind == Force::kSpring) f.centre = Whole(BeI(base, at + 0x2C), 127);
    f.right = Whole(BeI(base, at + 0x30), 127);
    f.left = Whole(BeI(base, at + 0x34), 127);
    f.right_most = Whole(BeI(base, at + 0x38), 255);
    f.left_most = Whole(BeI(base, at + 0x3C), 255);
    f.dead = Whole(BeI(base, at + 0x40), 255);
  }
  return f;
}
// ... over what the wheel had of it. Paused, the game's oscillation has no strength and a period of 0, which DirectInput
// refuses, with the strength it had left on: no wave then, and the period stays.
Force FromGame(const uint8_t* base, uint32_t at, const Force& was) {
  Force f = FromGame(base, at);
  f.running = was.running;
  if (f.kind == Force::kSine && f.period <= 0) f.height = 0, f.period = was.period;
  return f;
}
// The one of this id, from 1.
Force* ForceOf(Place& p, uint32_t id) { return id >= 1 && id <= p.forces.size() ? &p.forces[id - 1] : nullptr; }
}  // namespace

// (place, information, 16 bytes): what the wheel can do. The game goes on with bits 4 of the third word and 0x20 of the
// fourth (sub_82310F60), and looks at nothing else in it.
REX_EXTERN(__imp__sub_826A4500);
REX_HOOK_RAW(sub_826A4500) {
  const uint32_t place = ctx.r3.u32, information = ctx.r4.u32;
  if (place < g_places.size() && information && REXCVAR_GET(pgr4_wheel_ffb) &&
      Motors().Of(int(place)) == Forces::State::kReady) {
    std::lock_guard lock(g_mutex);
    g_places[place] = {.ours = true, .told = g_places[place].told};
    for (uint32_t i = 0; i < 4; ++i) Put32(base, information + 4 * i, i == 2 ? 4 : i == 3 ? 0x20 : 0);
    REXLOG_INFO("PGR4 wheel forces: place {}: the game has a wheel with a motor", place + 1);
    ctx.r3.u64 = 0;
    return;
  }
  __imp__sub_826A4500(ctx, base);
}

// (place, overlapped): all emptied.
REX_EXTERN(__imp__sub_826A4688);
REX_HOOK_RAW(sub_826A4688) {
  {
    std::lock_guard lock(g_mutex);
    if (Place* const p = Ours(ctx.r3.u32)) {
      p->forces = {};
      Done(base, ctx.r4.u32, 0);
      ctx.r3.u64 = kBegun;
      return;
    }
  }
  __imp__sub_826A4688(ctx, base);
}

// (place, effects, count, overlapped): made, not started.
REX_EXTERN(__imp__sub_826A4560);
REX_HOOK_RAW(sub_826A4560) {
  {
    std::lock_guard lock(g_mutex);
    if (Place* const p = Ours(ctx.r3.u32)) {
      const uint32_t effects = ctx.r4.u32, count = ctx.r5.u32;
      for (uint32_t i = 0; i < count; ++i) {
        const uint32_t at = effects + i * kEffectBytes;
        Force* const f = ForceOf(*p, Be32(base, at));
        if (f) *f = FromGame(base, at);
      }
      ++p->created;
      Done(base, ctx.r6.u32, count);
      ctx.r3.u64 = kBegun;
      return;
    }
  }
  __imp__sub_826A4560(ctx, base);
}

// (place, an effect, what changes, overlapped): its values, all of them: the ones that do not change are the same.
REX_EXTERN(__imp__sub_826A45C0);
REX_HOOK_RAW(sub_826A45C0) {
  {
    std::lock_guard lock(g_mutex);
    if (Place* const p = Ours(ctx.r3.u32)) {
      const uint32_t at = ctx.r4.u32;
      if (Force* const f = ForceOf(*p, Be32(base, at))) *f = FromGame(base, at, *f);
      ++p->changed;
      Done(base, ctx.r6.u32, 1);
      ctx.r3.u64 = kBegun;
      return;
    }
  }
  __imp__sub_826A45C0(ctx, base);
}

// (place, {an effect's id, 2 started or 1 stopped} each, their count, the device's own, overlapped). Without any (the
// game's second step, as it begins): nothing runs by then.
REX_EXTERN(__imp__sub_826A4620);
REX_HOOK_RAW(sub_826A4620) {
  {
    std::lock_guard lock(g_mutex);
    if (Place* const p = Ours(ctx.r3.u32)) {
      const uint32_t operations = ctx.r4.u32, count = operations ? ctx.r5.u32 : 0;
      for (uint32_t i = 0; i < count; ++i)
        if (Force* const f = ForceOf(*p, Be32(base, operations + 8 * i))) f->running = Be32(base, operations + 8 * i + 4) == 2;
      ++p->operated;
      Done(base, ctx.r7.u32, count);
      ctx.r3.u64 = kBegun;
      return;
    }
  }
  __imp__sub_826A4620(ctx, base);
}

// (place, 0, 0): what was begun is given up, its controller unplugged.
REX_EXTERN(__imp__sub_826A46F0);
REX_HOOK_RAW(sub_826A46F0) {
  {
    std::lock_guard lock(g_mutex);
    if (Place* const p = Ours(ctx.r3.u32)) {
      *p = {.told = p->told};
      REXLOG_INFO("PGR4 wheel forces: place {}: the game's wheel is unplugged", ctx.r3.u32 + 1);
      ctx.r3.u64 = 0;
      return;
    }
  }
  __imp__sub_826A46F0(ctx, base);
}

// (place, the two motors' speeds, overlapped): a pad's vibration, by the way it has beside the forces. A wheel has no such
// motors: it goes without, as without forces (WheelDriver::SetDeviceVibration). ENHANCED has what is worth of it by itself.
REX_EXTERN(__imp__sub_826A4760);
REX_HOOK_RAW(sub_826A4760) {
  {
    std::lock_guard lock(g_mutex);
    if (Place* const p = Ours(ctx.r3.u32)) {
      ++p->rumbles;
      Done(base, ctx.r5.u32, 0);
      ctx.r3.u64 = kBegun;
      return;
    }
  }
  __imp__sub_826A4760(ctx, base);
}

// A bike's six values (sub_822F9D70), its oscillation's period: a car's own formula (sub_822E2880, 0x822E2BA0), but for
// the knock added over the surfaces' part (0x822FA378), as its physics has it, its scale (its record's +0x29C, the one
// the strength has) forgotten: 65.7 of strength for 1 at most, once it hit a wall of the skid pan, made 65 minutes of a
// period made for 5 to 320 ms. A wave that long is no wave: the whole of the motor to one side, for seconds. Taken out: a
// car's, term for term. The strength keeps its knock.
void Pgr4WheelBikePeriodHook(PPCRegister& knock) {
  if (REXCVAR_GET(pgr4_wheel_bike_period)) knock.f64 = 0.0;
}

namespace {
void SeenWhole(const uint8_t* base, uint32_t place, uint32_t values);  // the probe's
}
// (a place's data, the six values): made into the four effects.
REX_EXTERN(__imp__sub_823105F0);
REX_HOOK_RAW(sub_823105F0) {
  const uint32_t place = (ctx.r3.u32 - kPlaces) / kPlaceBytes;
  if (Pgr4P2Probe() && place < g_places.size()) SeenWhole(base, place, ctx.r4.u32);
  __imp__sub_823105F0(ctx, base);
  if (place >= g_places.size()) return;
  std::lock_guard lock(g_mutex);
  g_places[place].told = Clock::now();
}

// ---------------------------------------------------------------------------------------------------
// The one made from the handling.
namespace {
std::atomic<uint32_t> g_feeling{0};  // the places it is played at, a bit each

struct Followed {
  uint32_t vehicle = 0, data = 0;  // whose
  pgr4::wheel::CarFeel car;
  pgr4::wheel::BikeFeel bike;
  bool bikes = false;  // of the two, the bike's
  pgr4::wheel::GroundFeel ground;
  pgr4::wheel::RubFeel rub;
  float still = -1;            // the game's friction where the game gives none: a car driven to the line, a bike; 0 to 1
  Clock::time_point driven{};  // when the player last drove it
  uint32_t shifts = 0, cuts = 0;  // the probe's: as they were a step before
};
// The probe's, since its last line.
struct Steps {
  uint32_t count = 0, driven = 0, limiter = 0, other = 0;  // other: a second vehicle for this place
  uint32_t none = 0;                                       // the steps left out: a number of theirs is none
  bool bike = false;
  Clock::time_point last{};
  double gap_max_ms = 0;
  Layers low, high;
  // What is read of the body against what it does: its place a step before, its velocity from it.
  uint32_t vehicle = 0, moved = 0, unlike = 0;
  float x = 0, y = 0, z = 0, apart = 0, speed_apart = 0, speed_most = 0;
  uint32_t to_line = 0, waits = 0;  // the steps before the line of a rolling start, a standing one's
  // The front tyres' law against the game's own: the steps without a law, those where it is not the game's force.
  uint32_t lawless = 0, law_off = 0;
  float slip_apart = 0, law_apart = 0, late = 0;
  // What the front bears, straight on and in all, over the same at rest; not known in `unknown` steps.
  uint32_t weighed = 0, unknown = 0;
  float load = 0, still = 0, air_low = 0, air_high = 0, bears_low = 0, bears_high = 0, pull = 0;
  // The tyres past their limit: the steps with one, those where it is felt, how far, how much of it is along; the front's slip.
  uint32_t past = 0, shudders = 0;
  float past_most = 0, along = 0, share = 0, grain = 0;
  double grain_sum = 0;
  // A slide: the steps with the rear past its limit, how far at most and how much let go in all; the front's slip over its limit at
  // most; the pull in them, at most and in all. Of them, the steps with the front wheels a limit or more from where the game has them
  // rolling straight, and those the pull goes the other way; the front alone past its limit, and what is left of the pull there.
  // Of these: with nothing of the tyres' own pull left, what the game's springs give, at most and in all, how far the wheel is from
  // where they go; the steps they owe a pull (a tenth of the way off, over the speed of their whole), and those without it.
  uint32_t slid = 0, aimed = 0, away = 0, plough = 0, gone = 0, owed_back = 0, no_back = 0;
  float back = 0, off = 0, least_back = 0;
  double backs = 0;
  float rear = 0, front = 0, slide_pull = 0, straight = 0, plough_most = 0;
  double let_go = 0, slide_pulls = 0, ploughs = 0;
  // The ground: the surfaces seen, the steps with a wheel on a kerb and the ones where its wave was owed (one that steers
  // on the ground, over the speed of its whole strength), the wave.
  uint32_t codes = 0, kerbs = 0, owed = 0;
  float ground = 0, rough = 0, rough_owed = 0, level = 0, period_low = 0, period_high = 0;  // the wave given; the game's: grass and the like, whole
  // ... of it the suspensions' part, at most and in all, the fastest of them; the game's own whole oscillation, how many
  // times seen, and how far what is read of it here is from it at most, with the two then.
  float springs = 0, fastest = 0, whole_apart = 0, whole_game = 0, whole_ours = 0;
  double springs_sum = 0;
  uint32_t wholes = 0;
  // The body's contacts: the game's own knock (its pad mixer's [2]) and what its wheel's oscillation has of it, the
  // body's acceleration and its part to a side, the vehicle's sounds by class (pgr4_csp::Mo).
  float knock = 0, knock_wheel = 0, hit = 0, hit_side = 0;
  std::array<float, pgr4_haptics::kWheelSounds> sounds{};
  uint32_t heard = 0, knocks = 0;
  // ... its rubbing: its points, the most force, its level; the steps where the body touches anything.
  uint32_t rubs = 0, touched = 0;
  float rub = 0, rub_level = 0;
  // The ground as a pad has it: the steps with a wheel on cobbles, with half of them or more and no sound of it, with a wheel in
  // a puddle, shallow or deep; what each gives at most, the steps where it is to be felt, those with less than the puddle's own.
  uint32_t cobbled = 0, silent = 0, shallow = 0, deep = 0, grounds = 0, dry = 0;
  float cobbles = 0, water_slow = 0, water_fast = 0, rolling = 0;
  // What pushes to a side. The body's contacts: its points against the scenery and against vehicles, the largest and its part to a
  // side, N s; the game's own word for the first (sub_822E3960) against what is read of them, how many times, how far at most and
  // the two then.
  uint32_t walls = 0, bodies = 0, told = 0;
  float push = 0, push_side = 0, told_apart = 0, told_game = 0, told_read = 0;
  // ... the knocks at most, right then left; those a step after their contact against the body's own acceleration to a side by then
  // (past 40 m/s2, more than driving makes), the ones the other way; what is kept from a step to the next for it.
  float jolt[2] = {}, due = 0, was_aside = 0;
  uint32_t knocked = 0, unlike_knock = 0;
  // ... the front suspensions' pull at most and in all, the same with one front wheel alone on a kerb.
  float tug = 0;
  double tugs = 0, kerb_tugs = 0;
  uint32_t kerb = 0;
  // The engine and the gears: the steps the game's flag is up, those of the limiter, its cuts; the gears gone up and down, the
  // game's kick at most, the steps with one; a bike's suspensions' speeds and what is made of them.
  uint32_t flag = 0, limit = 0, cuts = 0, up = 0, down = 0, kicks = 0;
  float kick = 0, suspension[2] = {}, bump = 0;
  // The front brakes: their calls; the torque asked, what the ABS lets through, what the game made, at most in one; how much less that is
  // than the law read here, and how much more (the rolling's), at most; the tyres' slip along over the one of their most grip.
  uint32_t brakes = 0, unlike_brakes = 0;
  float asked = 0, most_low = 0, most_high = 0, made = 0, made_less = 0, made_more = 0, slip_along = 0;
  // ... the steps with the ABS at work, those with the pedal's part times the law under the pedal's own and the tyres short of their
  // most; the share kept at most and in all; what is given of it at most, and how often it beats, seconds.
  uint32_t braked = 0, kept = 0, short_of = 0;
  float kept_most = 0, abs = 0, abs_low = 0, abs_high = 0;
  double kept_sum = 0;
  bool eased = false;  // since the step before: the law under the pedal's own
  std::string furthest;  // the furthest of the brakes that are not as read, in values
};
constexpr uint32_t kStepCount = 0x82A17644;  // the game's physics steps
std::mutex g_feel_mutex;  // over them: the physics' thread, the probe
std::array<Followed, Forces::kPlaces> g_followed;
std::array<Steps, Forces::kPlaces> g_steps;

// The place's vehicle, or none: the player's own, or the one the game drives for the player (0x14: 0 the player, 1 the
// game, 2 and more another machine's or none).
Followed* Follow(uint32_t place, uint32_t vehicle, uint32_t data, bool player) {
  Followed& f = g_followed[place];
  const auto now = Clock::now();
  if (f.vehicle != vehicle || f.data != data) {
    if (!player && now - f.driven < std::chrono::seconds(1)) {
      ++g_steps[place].other;
      return nullptr;
    }
    f = {.vehicle = vehicle, .data = data};
  }
  if (player) f.driven = now;
  return &f;
}

void Note(const uint8_t* base, uint32_t place, uint32_t vehicle, const Layers& layers, bool player) {
  Steps& s = g_steps[place];
  const auto now = Clock::now();
  if (s.count) {
    s.gap_max_ms = std::max(s.gap_max_ms, std::chrono::duration<double, std::milli>(now - s.last).count());
  } else {
    s.low = s.high = layers;
  }
  s.last = now;
  ++s.count;
  s.driven += player && layers.control;
  s.limiter += layers.limiter;
  s.bike = layers.bike;
  s.speed_most = std::max(s.speed_most, std::fabs(layers.speed));
  for (float Layers::* const one : {&Layers::aligning, &Layers::knock, &Layers::tug, &Layers::centring, &Layers::revs,
                                    &Layers::speed, &Layers::heavy, &Layers::light, &Layers::hum, &Layers::hum_hz}) {
    s.low.*one = std::min(s.low.*one, layers.*one);
    s.high.*one = std::max(s.high.*one, layers.*one);
  }
  s.high.shifts = layers.shifts, s.high.cut = std::max(s.high.cut, layers.cut);
  for (int i = 0; i < 2; ++i) s.high.kick[i] = std::max(s.high.kick[i], layers.kick[i]);
  // Sixty steps a second: a velocity is sixty times the way between two (0.5 m/s of play for what is done to it in between).
  const float x = BeF(base, vehicle + 0xB0), y = BeF(base, vehicle + 0xB4), z = BeF(base, vehicle + 0xB8);
  const float vx = BeF(base, vehicle + 0x60), vy = BeF(base, vehicle + 0x64), vz = BeF(base, vehicle + 0x68);
  if (s.vehicle == vehicle) {
    // A bike makes one, two or four of them in a sixtieth of a second, the more the slower it goes.
    float apart = std::hypot((x - s.x) * 60 - vx, (y - s.y) * 60 - vy, (z - s.z) * 60 - vz);
    for (const float rate : {120.0f, 240.0f})
      if (layers.bike) apart = std::min(apart, std::hypot((x - s.x) * rate - vx, (y - s.y) * rate - vy, (z - s.z) * rate - vz));
    // The game's own speed is the velocity's and what the body's turning adds (2.1 to 3.7 m/s for a yaw of 1 rad/s,
    // measured step by step on a Ferrari Enzo the 30/12/2026): never less than the velocity.
    const float speed_apart = BeF(base, vehicle + 0xC0) - std::hypot(vx, vy, vz);
    // What the step did to it (+0x40, its acceleration) is in the velocity and may not be in its way; against a wall the
    // game moves it out as well: these steps do not count.
    const float pushed = std::hypot(BeF(base, vehicle + 0x40), BeF(base, vehicle + 0x44), BeF(base, vehicle + 0x48)) / 60;
    if (pushed < 1.0f) {
      ++s.moved;
      s.unlike += apart > 0.5f + 0.05f * layers.speed + pushed || speed_apart < -0.1f;
    }
    s.apart = std::max(s.apart, apart), s.speed_apart = std::max(s.speed_apart, speed_apart);
  }
  s.vehicle = vehicle, s.x = x, s.y = y, s.z = z;
}
bool FeelsAt(uint32_t place) {
  return place < Forces::kPlaces && (g_feeling.load(std::memory_order_relaxed) >> place & 1);
}
using pgr4::wheel::Gains;
#define PGR4_WHEEL_GAIN(name)                                                       \
  {"pgr4_wheel_feel_" #name, &Gains::name, [] { return double(REXCVAR_GET(pgr4_wheel_feel_##name)); }, \
   [](double v) { REXCVAR_SET(pgr4_wheel_feel_##name, v); }}
constexpr Pgr4WheelGain kGains[] = {
    PGR4_WHEEL_GAIN(aligning), PGR4_WHEEL_GAIN(oversteer), PGR4_WHEEL_GAIN(stop),   PGR4_WHEEL_GAIN(scrub),
    PGR4_WHEEL_GAIN(texture),  PGR4_WHEEL_GAIN(impact),    PGR4_WHEEL_GAIN(damping), PGR4_WHEEL_GAIN(spring),
    PGR4_WHEEL_GAIN(engine),   PGR4_WHEEL_GAIN(limiter),   PGR4_WHEEL_GAIN(shift)};
#undef PGR4_WHEEL_GAIN
Gains GainsNow() {
  Gains out;
  for (const Pgr4WheelGain& one : kGains) out.*one.gain = float(std::clamp(one.get(), 0.0, 2.0));
  out.air = REXCVAR_GET(pgr4_wheel_feel_air);
  out.back = REXCVAR_GET(pgr4_wheel_feel_back);
  out.abs = REXCVAR_GET(pgr4_wheel_feel_abs) ? float(std::clamp(REXCVAR_GET(pgr4_wheel_feel_abs_level), 0.0, 8.0)) : 0.0f;
  return out;
}
// The probe's: a car's tyres, what they bear, its brakes.
void Tyres(Steps& s, const pgr4::wheel::CarFeel::Seen& c, const Layers& layers) {
  s.lawless += !c.known, s.law_off += c.law_apart > 0.1f;
  s.slip_apart = std::max(s.slip_apart, c.slip_apart), s.law_apart = std::max(s.law_apart, c.law_apart), s.late = std::max(s.late, c.late);
  s.share = std::max(s.share, c.share);
  s.pull = std::max(s.pull, std::fabs(layers.aligning));
  s.braked += c.asked > 0;
  if (c.kept > 0) ++s.kept, s.kept_sum += c.kept, s.kept_most = std::max(s.kept_most, c.kept);
  s.short_of += std::exchange(s.eased, false) && !(c.kept > 0);
  if (layers.abs > 0) {
    s.abs_low = s.abs > 0 ? std::min(s.abs_low, layers.abs_period) : layers.abs_period;
    s.abs_high = std::max(s.abs_high, layers.abs_period), s.abs = std::max(s.abs, layers.abs);
  }
  s.load = c.load;
  if (!(c.still > 0)) return void(++s.unknown);
  const bool first = !s.weighed++;
  const auto keep = [first](float& low, float& high, float v) {
    low = first ? v : std::min(low, v), high = first ? v : std::max(high, v);
  };
  s.still = c.still;
  keep(s.air_low, s.air_high, c.reference / c.still);
  keep(s.bears_low, s.bears_high, c.load / c.still);
}
// The probe's: what pushes a car's wheel to a side.
void Sides(const uint8_t* base, Steps& s, uint32_t car, const pgr4::wheel::CarFeel::Seen& c, const Layers& layers) {
  if (!layers.control) return;
  s.jolt[layers.knock < 0] = std::max(s.jolt[layers.knock < 0], std::fabs(layers.knock));
  float aside = 0;
  for (uint32_t i = 0; i < 12; i += 4) aside += BeF(base, car + 0x40 + i) * BeF(base, car + 0x80 + i);
  const float most = std::fabs(aside) > std::fabs(s.was_aside) ? aside : s.was_aside;
  if (std::fabs(s.due) > 0.05f && std::fabs(most) > 40.0f) ++s.knocked, s.unlike_knock += most * s.due < 0;
  s.due = c.push, s.was_aside = aside;
  const float tug = std::fabs(layers.tug);
  s.tug = std::max(s.tug, tug), s.tugs += tug;
  if (((base[car + 0x4B0 + 0x114] & 0x1F) == 6) == ((base[car + 0x4B0 + 0x170 + 0x114] & 0x1F) == 6)) return;
  ++s.kerb, s.kerb_tugs += tug;
}
// The probe's: what turns a car's wheel in a slide of its rear; and one line for each slide: how long the front takes to roll
// within its limit again, the wheel left to its motor or not.
// `ahead`: the car goes forward; past a half spin the game's angle and the tyres' may be to one side and the other.
void Slide(Steps& s, uint32_t place, const pgr4::wheel::CarFeel::Seen& c, const Layers& layers, bool ahead) {
  struct One {
    bool on = false;
    uint32_t steps = 0, held = 0, caught = 0;
    float front = 0, from = 0, to = 0, most = 0, speed = 0, rear = 0;
  };
  static One ones[Forces::kPlaces];
  One& o = ones[place];
  if (!layers.control) return void(o = {});
  const float pull = std::fabs(layers.aligning);
  if (c.let_go > 0) {
    ++s.slid, s.let_go += c.let_go;
    s.rear = std::max(s.rear, c.rear), s.front = std::max(s.front, std::fabs(c.front));
    s.slide_pull = std::max(s.slide_pull, pull), s.slide_pulls += pull;
    const float gap = c.straight - c.angle;
    s.straight = std::max(s.straight, std::fabs(gap));
    if (ahead && std::fabs(c.front) > 1) ++s.aimed, s.away += layers.aligning * gap < 0;
    if (!o.on) o = {true, 0, 0, 0, c.front, layers.steered, layers.steered, 0, layers.speed, 0};
    o.held = 0;
  } else {
    if (std::fabs(c.front) > 1.0f) ++s.plough, s.ploughs += pull, s.plough_most = std::max(s.plough_most, std::fabs(c.front));
    if (c.lost > 0.99f) {
      ++s.gone, s.back = std::max(s.back, std::fabs(c.back)), s.backs += std::fabs(c.back), s.off = std::max(s.off, std::fabs(c.off));
      if (std::fabs(c.off) > 0.1f && layers.speed > 10.0f && c.least > 0.005f) {
        if (!s.owed_back++ || pull < s.least_back) s.least_back = pull;
        s.no_back += layers.aligning * c.off >= 0 || pull < 0.9f * c.least;
      }
    }
    if (o.on && ++o.held > 15) {
      if (o.steps > 30)
        REXLOG_INFO("PGR4 wheel slide: place {}: {:.2f} s from {:.0f} km/h, the rear {:.1f} times its limit at most; the front at {:+.2f} of its "
                    "own, within it after {}, the wheel from {:+.2f} to {:+.2f} by then; its pull {:.2f} at most",
                    place + 1, float(o.steps) / 60, o.speed * 3.6f, o.rear, o.front,
                    o.caught ? fmt::format("{:.2f} s", float(o.caught) / 60) : "never", o.from, o.to, o.most);
      o = {};
    }
  }
  if (!o.on) return;
  ++o.steps, o.rear = std::max(o.rear, c.rear), o.most = std::max(o.most, pull);
  if (std::fabs(o.front) < 1 && !o.caught && std::fabs(c.front) > std::fabs(o.front)) o.front = c.front;
  if (!o.caught && std::fabs(o.front) >= 1) {
    o.to = layers.steered;
    if (std::fabs(c.front) < 1) o.caught = o.steps;
  }
}
// The game's friction (sub_822E2880's fourth value): less the faster, over Wheel.DrivingEffects.Physics.FeedbackSpeed, by the
// front wheels on the ground. It gives 0 in its place for a car it drives, to the line of a rolling start too, and none for a bike:
// the same here, by its speed and both its wheels.
float Still(const uint8_t* base, uint32_t vehicle, bool bike) {
  const float full = BeF(base, 0x82A81F28), speed = BeF(base, vehicle + (bike ? 0xC0 : 0x1D0));
  const uint32_t down = vehicle + (bike ? 0xA3C : 0x4B0 + 0xFC), apart = bike ? 0x1E0 : 0x170;
  return full > 0 ? (1.0f - std::min(std::fabs(speed) / full, 1.0f)) * 0.5f * float((base[down] != 0) + (base[down + apart] != 0)) : 0.0f;
}
// ... as sub_823105F0 has it: Wheel.DrivingEffects.Feedback's FrictionMagnitude, FrictionSaturation, FrictionDeadZone.
void Hold(const uint8_t* base, float still, Force& f) {
  if (f.kind != Force::kFriction || !(still >= 0)) return;
  f.right = f.left = Whole(int32_t(float(BeI(base, 0x82A92664)) * still), 127);
  f.right_most = f.left_most = Whole(BeI(base, 0x82A926CC), 255);
  f.dead = Whole(BeI(base, 0x82A92698), 255);
}
// The probe's: a rolling start's way to the line, a standing one's countdown.
void BeforeLine(const uint8_t* base, uint32_t place, uint32_t vehicle, const Layers& layers) {
  const bool waits = Be32(base, vehicle + 0x14) == 0 && Pgr4HeldForTheStart(base, vehicle);
  if (!waits && !Pgr4DrivenToTheLine(base, vehicle)) return;
  if (layers.control) ++(waits ? g_steps[place].waits : g_steps[place].to_line);
}
// The body's contacts in values, for the probe.
void Contacts(const uint8_t* base, uint32_t place, uint32_t vehicle, bool bike) {
  Steps& s = g_steps[place];
  const float knock = BeF(base, vehicle + (bike ? 0xDC8 : 0x334));
  const uint32_t data = Be32(base, vehicle + (bike ? 0xC80 : 0x324));
  s.knock = std::max(s.knock, knock);
  s.knock_wheel = std::max(s.knock_wheel, knock * (bike && data ? BeF(base, data + 0x29C) : 1.0f));
  s.knocks += knock > 0.01f;
  const float x = BeF(base, vehicle + 0x40), y = BeF(base, vehicle + 0x44), z = BeF(base, vehicle + 0x48);
  const float a = std::sqrt(x * x + y * y + z * z);
  if (a > s.hit) {
    s.hit = a;
    s.hit_side = x * BeF(base, vehicle + 0x80) + y * BeF(base, vehicle + 0x84) + z * BeF(base, vehicle + 0x88);
  }
  float level[pgr4_haptics::kWheelSounds];
  s.heard += pgr4_haptics::WheelSounds(int(place), level);
  for (size_t c = 0; c < s.sounds.size(); ++c) s.sounds[c] = std::max(s.sounds[c], level[c]);
}
// The engine, the gears and what a bike has of its own, in values, for the probe.
void Driven(const uint8_t* base, Steps& s, uint32_t vehicle, const Layers& layers, Followed& f, const float* suspensions) {
  s.flag += base[vehicle + (layers.bike ? 0xC50 + 28 : 0xA90)] != 0;
  s.limit += layers.limiter;
  s.cuts += layers.cuts - f.cuts;
  if (layers.shifts != f.shifts) ++(layers.shift_down ? s.down : s.up);
  f.shifts = layers.shifts, f.cuts = layers.cuts;
  const float kick = BeF(base, vehicle + (layers.bike ? 0xDCC : 0x338));
  s.kick = std::max(s.kick, kick), s.kicks += kick > 0.01f;
  if (!layers.bike) return;
  s.jolt[layers.knock < 0] = std::max(s.jolt[layers.knock < 0], std::fabs(layers.knock));
  for (int i = 0; i < 2; ++i)
    s.suspension[i] = std::max(s.suspension[i], std::fabs(suspensions[i])), s.bump = std::max(s.bump, layers.bumps[i]);
}
// The wheels on cobbles, the surfaces' code 3, of those on the ground.
int OnCobbles(const uint8_t* base, uint32_t vehicle, bool bike) {
  int on = 0;
  for (uint32_t i = 0; i < (bike ? 2u : 4u); ++i) {
    const uint32_t w = vehicle + (bike ? i * 0x1E0 : 0x4B0 + i * 0x170);
    on += bike ? base[w + 0xA3C] && Be32(base, w + 0xA34) == 3 : base[w + 0xFC] && (base[w + 0x114] & 0x1F) == 3;
  }
  return on;
}
// The body's contacts and the ground, in this step's layers: on each motor as src/pgr4_haptics.cpp places them for a pad (its
// mix: a + b - a b). Not its other sounds: the skids, the kerbs, grass and gravel, the engine and the gears are felt here on
// their own. Under g_feel_mutex.
void Touched(const uint8_t* base, uint32_t place, uint32_t vehicle, const Followed& f, Layers& layers) {
  const float rub = f.rub.Level(BeI(base, kStepCount));
  float level[pgr4_haptics::kWheelSounds] = {};
  pgr4_haptics::WheelSounds(int(place), level);
  const auto with = [](float a, float b) { return a + b - a * b; };
  const float heavy = with(with(level[pgr4_haptics::kWheelCrash], level[pgr4_haptics::kWheelLanding]), rub);
  const auto of = [](double gain, float v) { return std::min(v * float(std::clamp(gain, 0.0, 2.0)), 1.0f); };
  const pgr4::wheel::PuddleFeel water = pgr4::wheel::PuddleFeel::Now(base, vehicle, layers.bike);
  const float cobbles = of(REXCVAR_GET(pgr4_wheel_feel_cobbles), level[pgr4_haptics::kWheelCobbles]);
  const float rolling = of(REXCVAR_GET(pgr4_wheel_feel_road), level[pgr4_haptics::kWheelRoad]);
  const float wet[2] = {of(REXCVAR_GET(pgr4_wheel_feel_puddles), water.slow), of(REXCVAR_GET(pgr4_wheel_feel_puddles), water.fast)};
  const float texture = float(std::clamp(REXCVAR_GET(pgr4_wheel_feel_texture), 0.0, 2.0));
  if (layers.control && REXCVAR_GET(pgr4_wheel_feel_contacts)) {
    // Each with its own gain: their mix up to the whole of the motor, no less than the larger past it.
    const auto mixed = [&](float a, float b) { return std::max({with(std::min(a, 1.0f), std::min(b, 1.0f)), a, b}); };
    const float knocks = heavy * float(std::clamp(REXCVAR_GET(pgr4_wheel_feel_impact), 0.0, 2.0));
    layers.heavy = mixed(mixed(knocks, cobbles * texture), wet[0]);
    layers.light = mixed(with(level[pgr4_haptics::kWheelSurface], with(cobbles, rolling)) * texture, wet[1]);
  }
  if (!Pgr4P2Probe()) return;
  Steps& s = g_steps[place];
  s.rub_level = std::max(s.rub_level, rub);
  s.touched += heavy > 0.1f;
  const int on = OnCobbles(base, vehicle, layers.bike);
  s.cobbled += on > 0;
  s.silent += on * 2 >= (layers.bike ? 2 : 4) && layers.speed > 10.0f && !(level[pgr4_haptics::kWheelCobbles] > 0);
  s.shallow += water.shallow, s.deep += water.deep;
  s.grounds += layers.control && std::max({cobbles * texture, rolling * texture, wet[0], wet[1]}) > 0.1f;
  if (layers.control && REXCVAR_GET(pgr4_wheel_feel_contacts))
    s.dry += layers.heavy < 0.99f * wet[0] || layers.light < 0.99f * wet[1];
  s.cobbles = std::max(s.cobbles, cobbles), s.rolling = std::max(s.rolling, rolling);
  s.water_slow = std::max(s.water_slow, water.slow), s.water_fast = std::max(s.water_fast, water.fast);
}
// Whether a step's layers are to be felt. None for 0.25 s: the motor's half fades out, as for a pause.
bool Sound(uint32_t place, const Layers& layers) {
  if (layers.sound && layers.Finite()) return true;
  ++g_steps[place].none;
  return false;
}
// The game's wave for the ground, in this step's layers. Under g_feel_mutex.
void Ground(const uint8_t* base, uint32_t place, uint32_t vehicle, Followed& f, Layers& layers, const Gains& gains) {
  const pgr4::wheel::GroundFeel::Wave wave =
      f.ground.Step(base, vehicle, layers.bike, float(std::clamp(REXCVAR_GET(pgr4_wheel_feel_springs), 0.0, 2.0)));
  float owed = 0;  // of grass and the like, of the suspensions and of the tyres, by the settings of this very step
  if (layers.control && REXCVAR_GET(pgr4_wheel_feel_ground)) {
    const float gain = float(std::clamp(REXCVAR_GET(pgr4_wheel_feel_rough), 0.0, 2.0));
    const float texture = float(std::clamp(REXCVAR_GET(pgr4_wheel_feel_texture), 0.0, 2.0));
    layers.ground = std::clamp((wave.level + wave.rough * (gain - 1.0f)) * texture, 0.0f, 1.0f);
    owed = std::min((wave.rough * gain + wave.springs) * texture, 1.0f);
    layers.ground_period = wave.period;
  }
  // The tyres' part of that wave has their own gain, not the ground's.
  const float grain = layers.chatter = layers.control ? wave.chatter * gains.scrub : 0.0f;
  if (grain > 0) {
    layers.ground = std::min(layers.ground + grain, 1.0f), owed = std::min(owed + grain, 1.0f);
    layers.ground_period = wave.period;
  }
  if (!Pgr4P2Probe()) return;
  Steps& s = g_steps[place];
  s.codes |= wave.codes;
  s.kerbs += wave.kerbs != 0;
  s.owed += wave.kerbs && wave.down && layers.control && layers.speed > 10.0f;
  s.ground = std::max(s.ground, layers.ground);
  s.past += wave.over > 1, s.shudders += grain > 0.001f, s.grain_sum += grain, s.grain = std::max(s.grain, grain);
  if (wave.over > s.past_most) s.past_most = wave.over, s.along = wave.along;
  s.rough = std::max(s.rough, wave.rough), s.rough_owed = std::max(s.rough_owed, owed), s.level = std::max(s.level, wave.level);
  s.springs = std::max(s.springs, wave.springs), s.springs_sum += wave.springs, s.fastest = std::max(s.fastest, wave.fastest);
  if (layers.ground > 0) {
    s.period_low = s.period_high > 0 ? std::min(s.period_low, wave.period) : wave.period;
    s.period_high = std::max(s.period_high, wave.period);
  }
}
}  // namespace

std::span<const Pgr4WheelGain> Pgr4WheelGains() { return kGains; }

namespace {
// The game's own whole wave for a car, as it is about to make its effects of it, against what is read of the same memory here:
// that the suspensions, the surfaces and their scales are the game's. (sub_822E2880's fifth value; its second is never 0 but
// where the game gives none: paused, a replay, its scripts.) A bike's is another function's.
void SeenWhole(const uint8_t* base, uint32_t place, uint32_t values) {
  std::lock_guard lock(g_feel_mutex);
  const uint32_t car = g_steps[place].vehicle;
  if (!car || g_steps[place].bike || Be32(base, car + 0x10) != 0 || !(BeF(base, values + 4) > 0)) return;
  Steps& s = g_steps[place];
  const float game = BeF(base, values + 16), ours = pgr4::wheel::GroundFeel::Whole(base, car), apart = std::fabs(game - ours);
  ++s.wholes;
  if (!(apart <= s.whole_apart)) s.whole_apart = apart, s.whole_game = game, s.whole_ours = ours;
}
}  // namespace

// Through the countdown of a standing start the game holds its vehicles: at each step (sub_82303370: +0x3C, then the method at
// +0x18) it puts zeros for the steering and the brake, and the handbrake; the accelerator stays the player's (sub_822DC398). A
// replay's are held the same way, for its own commands; it has no forces (sub_822DCB18).
bool Pgr4HeldForTheStart(const uint8_t* base, uint32_t vehicle) {
  return base[vehicle + 0x3C] != 0 && !(Be32(base, 0x82A23610) && base[0x82A23615]);
}

bool Pgr4WheelFeels() { return g_feeling.load(std::memory_order_relaxed) != 0; }

void Pgr4WheelFeelCar(const uint8_t* base, uint32_t car) {
  if (!car || Be32(base, car + 0x10) != 0) return;
  const uint32_t place = base[car + 0x24], driver = Be32(base, car + 0x14);
  if (!FeelsAt(place) || driver > 1 || !Be32(base, car + 0x328)) return;
  pgr4_haptics::WheelFeels(int(place), car);
  const uint32_t pad = kPlaces + place * kPlaceBytes;
  Layers layers;
  {
    std::lock_guard lock(g_feel_mutex);
    const bool to_line = driver == 1 && REXCVAR_GET(pgr4_wheel_feel_before_start) && Pgr4DrivenToTheLine(base, car);
    const bool player = driver == 0 || to_line;
    Followed* const f = Follow(place, car, Be32(base, car + 0x324), player);
    if (!f) return;
    // The linear steering's end, as it has it (src/pgr4_wheel_steer.cpp): +0x124 of the car's data, none of its third kind.
    const uint32_t data = Be32(base, car + 0x324);
    const float largest = data && Be32(base, data + 0x128) != 2 && Pgr4WheelTurn(place, true).linear ? BeF(base, data + 0x124) : 0.0f;
    const Gains gains = GainsNow();
    layers = f->car.Step(base, car, {BeF(base, pad + 0x424), largest, to_line}, player, gains);
    Ground(base, place, car, *f, layers, gains);
    Touched(base, place, car, *f, layers);
    if (!Sound(place, layers)) return;
    f->still = to_line ? Still(base, car, false) : -1.0f;
    if (Pgr4P2Probe()) {
      Note(base, place, car, layers, player);
      BeforeLine(base, place, car, layers);
      Contacts(base, place, car, false);
      Steps& s = g_steps[place];
      const pgr4::wheel::CarFeel::Seen& c = f->car.Last();
      Tyres(s, c, layers);
      Sides(base, s, car, c, layers);
      Slide(s, place, c, layers, BeF(base, car + 0x1D0) > 0);
      Driven(base, s, car, layers, *f, nullptr);
    }
  }
  Motors().Feel(int(place), layers);
}

void Pgr4WheelFeelBike(const uint8_t* base, uint32_t bike, uint32_t gearbox, float rpm, const float (&suspensions)[2]) {
  const uint32_t place = Be32(base, bike + 0xF40), driver = Be32(base, bike + 0x14);
  if (!FeelsAt(place) || driver > 1) return;
  pgr4_haptics::WheelFeels(int(place), bike);
  Layers layers;
  {
    std::lock_guard lock(g_feel_mutex);
    const bool player = driver == 0 || (REXCVAR_GET(pgr4_wheel_feel_before_start) && Pgr4DrivenToTheLine(base, bike));
    Followed* const f = Follow(place, bike, Be32(base, bike + 0xC80), player);
    if (!f) return;
    const Gains gains = GainsNow();
    f->bikes = true;
    layers = f->bike.Step(base, bike, gearbox, rpm, suspensions, player, gains);
    Ground(base, place, bike, *f, layers, gains);
    Touched(base, place, bike, *f, layers);
    if (!Sound(place, layers)) return;
    f->still = player ? Still(base, bike, true) : -1.0f;
    if (Pgr4P2Probe()) {
      Note(base, place, bike, layers, player);
      BeforeLine(base, place, bike, layers);
      Contacts(base, place, bike, true);
      Driven(base, g_steps[place], bike, layers, *f, suspensions);
    }
  }
  Motors().Feel(int(place), layers);
}

void Pgr4WheelBraked(const uint8_t* base, const Pgr4WheelBrake& b) {
  const uint32_t place = b.car ? base[b.car + 0x24] : Forces::kPlaces;
  if (!b.front || !FeelsAt(place)) return;
  std::lock_guard lock(g_feel_mutex);
  Followed& f = g_followed[place];
  if (f.vehicle != b.car) return;
  const bool down = base[b.wheel + 0xFC] != 0;
  if (b.abs && down) f.car.Braked(b.asked, b.most);
  if (!Pgr4P2Probe() || !(b.asked > 0)) return;
  Steps& s = g_steps[place];
  s.asked = std::max(s.asked, b.asked), s.made = std::max(s.made, std::fabs(b.made));
  if (b.abs && down) {
    s.most_low = s.brakes ? std::min(s.most_low, b.most) : b.most, s.most_high = std::max(s.most_high, b.most);
    ++s.brakes;
    s.eased |= b.law < 0.95f * b.asked;
    const uint32_t data = Be32(base, b.car + 0x324);
    if (const float peak = data ? BeF(base, data + 0x54) : 0; peak > 0) s.slip_along = std::max(s.slip_along, std::fabs(BeF(base, b.wheel + 0xEC)) / peak);
  }
  // The game's own, against the law read here: its rolling's more, or what stops the wheel. (+0x3C: how fast it turns; under 1 the
  // game gives a part of it, and none to a car under 1 m/s: sub_822E63C0's 0x82258A24.)
  if (!(std::fabs(BeF(base, b.wheel + 0x3C)) >= 1.0f) || !(std::fabs(BeF(base, b.car + 0x1D0)) >= 1.0f)) return;
  const float least = std::min(b.law, b.stops), less = least - std::fabs(b.made);
  s.unlike_brakes += less > 1.0f + 0.01f * least;
  if (less > 1.0f + 0.01f * least && less > s.made_less) {
    const uint32_t steering = Be32(base, b.car + 0x328);
    s.furthest = fmt::format("wheel {}: law {:.1f}, stops {:.1f}, made {:.1f}, asked {:.1f}, at the most {:.1f}, pressed {:.3f}, turns {:.2f}, speed {:.2f}, "
                           "steered {:+.3f} (x {:+.2f}, {:.3f}), load {:.0f}, slip along {:+.4f}, surface {}, on it {}, rolling {:.4f}",
                           (b.wheel - b.car - 0x4B0) / 0x170, b.law, b.stops, b.made, b.asked, b.most, BeF(base, b.car + 0xB40), BeF(base, b.wheel + 0x3C),
                           BeF(base, b.car + 0x1D0), steering ? BeF(base, steering + 0xC) : 0.0f, BeF(base, b.wheel), BeF(base, Be32(base, b.car + 0x324) + 0x138),
                           BeF(base, b.wheel + 0xE0), BeF(base, b.wheel + 0xEC), base[b.wheel + 0x114] & 0x1F, BeI(base, b.wheel + 0x100),
                           BeF(base, Be32(base, b.car + 0x324) + 0x8C));
  }
  s.made_less = std::max(s.made_less, less), s.made_more = std::max(s.made_more, -less);
}

// (a vehicle of the race's list, the force, the speed, where, its axes, what it touches, ...): one point of a contact, for its
// sparks and its sound (sub_82697D78). The physics' vehicle is at the same place in its own list (sub_82437AA8 goes along both).
REX_EXTERN(__imp__sub_82415808);
REX_HOOK_RAW(sub_82415808) {
  const uint32_t thing = ctx.r3.u32;
  const float force = float(ctx.f1.f64), speed = float(ctx.f2.f64);
  __imp__sub_82415808(ctx, base);
  if (!Pgr4WheelFeels() || !thing) return;
  const uint32_t vehicles = Be32(base, 0x82A84478), count = std::min(Be32(base, 0x82AAB008), 10u);
  for (uint32_t i = 0; vehicles && i < count; ++i) {
    if (Be32(base, 0x82AAAFE0 + 4 * i) != thing) continue;
    const uint32_t vehicle = Be32(base, vehicles + 8 * i + 4);
    if (!vehicle) return;
    std::lock_guard lock(g_feel_mutex);
    for (uint32_t p = 0; p < Forces::kPlaces; ++p) {
      if (g_followed[p].vehicle != vehicle || !FeelsAt(p)) continue;
      g_followed[p].rub.Touch(force, speed, BeI(base, kStepCount));
      ++g_steps[p].rubs;
      g_steps[p].rub = std::max(g_steps[p].rub, force);
    }
    return;
  }
}

// (a contact of a vehicle's body, as the physics' solver has it at the end of its step, sub_823042D8: with the scenery, 0, once;
// with another vehicle, 1, once for each of the two): kept for its sound and its sparks. +4 the vehicle, its place in the
// solver's list (0x82A84450, +0x28); +0x60 the way it pushes it; +0x80 how much, N s times 1000
// (0x82002B34) over what it has at +0xD0 of its body.
namespace {
struct Told {
  uint32_t vehicle = 0;
  float push = 0;
};
thread_local Told t_told;  // the probe's: the last one, for the game's own word of it just after
}  // namespace
REX_EXTERN(__imp__sub_8243B190);
REX_HOOK_RAW(sub_8243B190) {
  const uint32_t contact = ctx.r3.u32, vehicles = Be32(base, 0x82A84478);
  t_told = {};
  if (Pgr4WheelFeels() && contact && vehicles && Be32(base, contact) < 2) {
    const uint32_t vehicle = Be32(base, vehicles + 8 * Be32(base, contact + 4) + 4);
    std::lock_guard lock(g_feel_mutex);
    for (uint32_t p = 0; vehicle && p < Forces::kPlaces; ++p) {
      if (g_followed[p].vehicle != vehicle || !FeelsAt(p)) continue;
      const float whole = BeF(base, contact + 0x80) * BeF(base, Be32(base, vehicle + 0xCC) + 0xD0) / BeF(base, 0x82002B34);
      const float push[3] = {BeF(base, contact + 0x60) * whole, BeF(base, contact + 0x64) * whole, BeF(base, contact + 0x68) * whole};
      g_followed[p].bikes ? g_followed[p].bike.Knocked(base, vehicle, push) : g_followed[p].car.Knocked(base, vehicle, push);
      if (!Pgr4P2Probe()) continue;
      Steps& s = g_steps[p];
      const float length = std::hypot(push[0], push[1], push[2]);
      ++(Be32(base, contact) ? s.bodies : s.walls);
      t_told = {vehicle, length};
      if (!(length > s.push)) continue;
      s.push = length;
      s.push_side = push[0] * BeF(base, vehicle + 0x80) + push[1] * BeF(base, vehicle + 0x84) + push[2] * BeF(base, vehicle + 0x88);
    }
  }
  __imp__sub_8243B190(ctx, base);
}
// (a car, where, the impulse): the game's own knock for its pad and its wheel. The probe's: that what is read above is it.
REX_EXTERN(__imp__sub_822E3960);
REX_HOOK_RAW(sub_822E3960) {
  if (t_told.vehicle && t_told.vehicle == ctx.r3.u32) {
    const uint32_t at = ctx.r5.u32;
    const float game = std::hypot(BeF(base, at), BeF(base, at + 4), BeF(base, at + 8)), apart = std::fabs(game - t_told.push);
    std::lock_guard lock(g_feel_mutex);
    for (uint32_t p = 0; p < Forces::kPlaces; ++p) {
      if (g_followed[p].vehicle != t_told.vehicle) continue;
      Steps& s = g_steps[p];
      ++s.told;
      if (!(apart <= s.told_apart)) s.told_apart = apart, s.told_game = game, s.told_read = t_told.push;
    }
  }
  t_told = {};
  __imp__sub_822E3960(ctx, base);
}

// ---------------------------------------------------------------------------------------------------
// The game's springs on a wheel that turns another way than the console's: the steering is `scale` times the wheel's place,
// so they have their centre and their dead zone that much nearer the middle, and pull that much more for the same way.
// `linear`: the game has them where its curve needs the wheel for an angle (sub_822E2880: the angle's share to the power
// 1 / 1.75); without the curve, they are at that share.
namespace {
Force AsItTurns(const uint8_t* base, Force f, const Pgr4Turn& turn) {
  if (f.kind != Force::kSpring || (turn.scale == 1.0f && !turn.linear)) return f;
  const auto whole = [](double v) {
    return int32_t(std::lround(std::clamp(v, -double(DI_FFNOMINALMAX), double(DI_FFNOMINALMAX))));
  };
  const double power = turn.linear ? BeF(base, 0x82A82094) : 1.0;
  for (int32_t* const at : {&f.centre, &f.dead})
    *at = whole(std::copysign(std::pow(std::abs(*at) / double(DI_FFNOMINALMAX), power), double(*at)) * DI_FFNOMINALMAX /
                turn.scale);
  for (int32_t* const pull : {&f.right, &f.left}) *pull = whole(double(*pull) * turn.scale);
  return f;
}
}  // namespace

// ---------------------------------------------------------------------------------------------------
// Development: the whole way in values, once a second while anything is felt and at each fault: the game's effects as
// they are in its memory, what was taken from its calls, what the wheel has, computed again on its own from the first.
namespace {
struct Probe {
  uint32_t frames = 0, felt = 0, felt_paused = 0, unlike = 0, unlike_row = 0, unlike_row_max = 0;
  int32_t low[8], high[8];  // the game's: amplitude, period, centre, spring, edge's spring, its dead zone, friction, gain
};
// How far the wheel turns there, in the lines below.
std::string TurnText(uint32_t place) {
  const Pgr4Turn t = Pgr4WheelTurn(place, true);
  return fmt::format("turns {:.0f}, {:.2f} of it steers{}, ends at {:.0f} (bike {:.0f})", t.reach.whole, 1.0f / t.scale,
                     t.linear ? " linearly" : "", t.reach.car, t.reach.bike);
}
std::array<Probe, Forces::kPlaces> g_probe;
Clock::time_point g_probe_at{};
constexpr uint32_t kNotPaused = 0x82A235D8 + 0x3E;  // src/pgr4_wheel.cpp

std::string Text(const Force& f) {
  if (f.kind == Force::kNone) return "none";
  std::string text = f.kind == Force::kSine
                         ? fmt::format("oscillation {} every {} us", f.height, f.period)
                         : fmt::format("{} {}/{} from {} (dead {}), at most {}/{}",
                                       f.kind == Force::kSpring ? "spring" : "friction", f.right, f.left, f.centre, f.dead,
                                       f.right_most, f.left_most);
  if (f.gain != DI_FFNOMINALMAX) text += fmt::format(", gain {}", f.gain);
  return text + (f.running ? "" : ", stopped");
}

// The one made from the handling, once a second: what its steps say, what is made of it, what the wheel does.
void ProbeFeel(const uint8_t* base, uint32_t p, const Forces::Order& order, bool paused) {
  const Forces::Seen seen = Motors().Look(int(p));
  Steps s;
  {
    std::lock_guard lock(g_feel_mutex);
    s = g_steps[p];
    g_steps[p] = {.last = s.last, .vehicle = s.vehicle, .x = s.x, .y = s.y, .z = s.z};
  }
  const Forces::Seen::Felt& f = seen.feel;
  static std::array<uint32_t, Forces::kPlaces> live_for{}, dead_for{};
  live_for[p] = order.on && order.live && !paused ? live_for[p] + 1 : 0;
  dead_for[p] = !order.live || paused ? dead_for[p] + 1 : 0;
  std::string faults;
  const auto fault = [&](const std::string& what) { faults += (faults.empty() ? "" : "; ") + what; };
  if (s.unlike * 4 > s.moved * 3) fault(fmt::format("its body is not what it does in {} steps of {}", s.unlike, s.moved));
  if (s.other) fault(fmt::format("{} steps of a second vehicle", s.other));
  if (s.none || f.none) fault(fmt::format("no number in {} steps, left out, and in {} passes", s.none, f.none));
  // A bike's steps are 1, 2 or 4 of the game's by 1/60 s, the more the slower it goes (seen: 240 a second at rest, 122 to
  // 71 km/h, 60 above).
  if (live_for[p] > 1 && s.count > (s.bike ? 300u : 75u)) fault(fmt::format("{} physics steps in a second", s.count));
  if (order.on && !seen.taken) fault("its motor is not ours");
  if (!order.on && seen.taken && seen.orders == 0) fault("its motor is not let go");
  if (seen.failures) fault(fmt::format("{} calls refused by its driver", seen.failures));
  if (live_for[p] > 2 && f.passes < 250) fault(fmt::format("only {} passes", f.passes));
  if (f.gap_max_ms > 20.0) fault(fmt::format("{:.0f} ms between two passes", f.gap_max_ms));
  if (dead_for[p] > 2 && f.passes && (f.low != 0 || f.high != 0)) fault("felt while there is nothing to feel");
  if (live_for[p] > 2 && s.count && f.most.fade < 1.0f) fault("not faded in");
  if (f.low < -1.0f || f.high > 1.0f) fault("out of bounds");
  // Every vibration, asked against felt: a kerb with no wave, and what vibrates lost to the limit.
  const Gains& gains = order.gains;
  const bool felt_whole = live_for[p] > 2 && f.passes >= 250, driven = felt_whole && s.count && s.driven == s.count;
  const bool contacts = REXCVAR_GET(pgr4_wheel_feel_contacts);
  if (s.count && s.driven == s.count && s.ground < 0.99f * s.rough_owed)
    fault(fmt::format("grass, gravel, bumps or tyres owed {:.3f}, and no more than {:.3f} given", s.rough_owed, s.ground));
  if (s.whole_apart > 0.002f) fault(fmt::format("the game's whole wave of {:.4f} read as {:.4f}", s.whole_game, s.whole_ours));
  if (s.told_apart > 1.0f + 0.001f * s.told_game) fault(fmt::format("the game's knock of {:.1f} N s read as {:.1f}", s.told_game, s.told_read));
  if (s.knocked > 1 && s.unlike_knock * 2 > s.knocked)
    fault(fmt::format("{} knocks of {} the other way than the body goes", s.unlike_knock, s.knocked));
  if (s.aimed > 10 && s.away * 2 > s.aimed)
    fault(fmt::format("in a slide the wheel is pulled away from where the front rolls straight in {} steps of {}", s.away, s.aimed));
  if (gains.back && s.no_back)
    fault(fmt::format("its front slides and the wheel is left without the game's pull back in {} steps of {}, {:.3f} at the least", s.no_back,
                      s.owed_back, s.least_back));
  if (felt_whole && REXCVAR_GET(pgr4_wheel_feel_ground) && gains.texture > 0 && s.owed > 30 && std::fabs(f.most.ground) < 0.2f * gains.texture)
    fault(fmt::format("on a kerb for {} steps, its wave no more than {:.3f}", s.owed, f.most.ground));
  if (felt_whole && f.asked > 0.01 * f.passes && f.kept < 0.4 * f.asked) fault(fmt::format("{:.0f}% of what vibrates is kept", 100 * f.kept / f.asked));
  if (driven && gains.scrub > 0 && s.past > 20 && s.past_most > 1.5f && s.low.speed > 3.0f && !s.shudders)
    fault(fmt::format("a tyre past its limit in {} steps, up to {:.2f} times it, and nothing of it", s.past, s.past_most));
  if (driven && contacts && gains.impact > 0 && s.touched > 10 && std::fabs(f.most.contact) < 0.02f * gains.impact)
    fault(fmt::format("its body touches in {} steps, and no more than {:.3f} of it is felt", s.touched, f.most.contact));
  if (driven && contacts && s.grounds > 10 && std::fabs(f.most.contact) < 0.01f)
    fault(fmt::format("cobbles, water or a road to feel in {} steps, and no more than {:.3f} of it felt", s.grounds, f.most.contact));
  if (s.dry) fault(fmt::format("less than the puddle's own {:.3f} and {:.3f} given in {} steps", s.water_slow, s.water_fast, s.dry));
  if (s.count && s.silent * 2 > s.count) fault(fmt::format("half its wheels on cobbles in {} steps, and no sound of them", s.silent));
  // The engine and the gears: said by the game, and nothing of it on the wheel; a gear changed with no kick of the game's.
  if (driven && gains.limiter > 0 && s.cuts > 1 && s.high.cut > 0 && f.most.cut == 0) fault(fmt::format("the game cuts the engine {} times, and no jolt of it", s.cuts));
  if (driven && gains.shift > 0 && s.kick > 0.2f && s.high.kick[0] + s.high.kick[1] > 0.1f * gains.shift && std::fabs(f.most.kick) < 0.01f * gains.shift)
    fault(fmt::format("the game kicks for a gear ({:.2f}), and no more than {:.3f} of it is felt", s.kick, f.most.kick));
  // Its kick comes with the pad's mixer's next pass: for a gear changed at the end of this second, it is in the next one.
  static std::array<uint32_t, Forces::kPlaces> unkicked{};
  if (driven && unkicked[p] && !s.kicks) fault(fmt::format("{} gears changed, and no kick of the game's", unkicked[p]));
  unkicked[p] = driven && !s.kicks ? s.up + s.down : 0;
  // The tyres, and what they bear: at rest, on its wheels and still, what the game has for it, but for a slope, a wall it leans on or
  // wheels that spin.
  if (s.lawless) fault(fmt::format("no law for its tyres in {} steps", s.lawless));
  if (!s.bike && s.unknown) fault(fmt::format("what its front bears at rest not known in {} steps", s.unknown));
  if (driven && !s.bike && s.weighed && s.speed_most < 0.5f && !s.past && !s.walls && !s.bodies && s.bears_high - s.bears_low < 0.02f && std::fabs(s.bears_high - 1) > 0.1f)
    fault(fmt::format("at rest its front bears {:.2f} of what the game has for it", s.bears_high));
  const float place_most = std::max(std::fabs(f.place_low), std::fabs(f.place_high));
  if (driven && s.bike && s.low.speed > 10.0f && place_most > 0.3f && std::fabs(f.most.spring) < 0.05f)
    fault(fmt::format("a bike's pull to the centre of {:.2f} at least, and {:.3f} of it felt", s.low.centring, f.most.spring));
  // At rest the game's friction holds the wheel.
  const Force &friction = seen.sent[3], &wanted = order.forces[3];
  const bool held = friction.kind == Force::kFriction && friction.running && friction.right > 0;
  // (two lines in a row: what is asked may have come as this one is written, the car just under the speed where it begins)
  static bool unheld[Forces::kPlaces] = {};
  const bool owed = live_for[p] > 2 && order.holds && gains.damping > 0 && order.strength > 0 && !held && seen.missing.empty() &&
                    ((wanted.running && wanted.right > 100) || (driven && s.high.speed < 1.0f));
  if (owed && unheld[p]) fault("the game's friction is not on the wheel");
  unheld[p] = owed;
  if (f.swings > 2) fault(fmt::format("the wheel is thrown from one side to the other {} times", f.swings));
  if (s.unlike_brakes) fault(fmt::format("the game's brake is up to {:.0f} N m less than read, {} times ({})", s.made_less, s.unlike_brakes, s.furthest));
  static std::array<bool, Forces::kPlaces> pulsed{};  // the ABS given in the second before: what is left of it may be in this one
  const bool pulses = s.abs > 0;
  if (driven && s.kept > 20 && s.kept_sum > 0.05 * s.kept && gains.abs > 0.5f && std::fabs(f.most.abs) < 0.1f * pgr4::wheel::kPadShare[0] * s.abs)
    fault(fmt::format("the ABS works in {} steps, up to {:.2f} given, and no more than {:.3f} of it felt", s.kept, s.abs, f.most.abs));
  if (driven && !pulses && !pulsed[p] && std::fabs(f.most.abs) > 0.002f) fault(fmt::format("an ABS of {:.3f} felt and none at work", f.most.abs));
  pulsed[p] = pulses;
  if (!s.count && !f.passes && !seen.changes && faults.empty()) return;

  std::string set;  // the effects that are not as made
  static const Gains kStart;
  for (const Pgr4WheelGain& one : kGains)
    if (gains.*one.gain != kStart.*one.gain) set += fmt::format(" {} {:.2f}", one.name + sizeof("pgr4_wheel_feel_") - 1, gains.*one.gain);
  if (set.empty()) set = " as made";
  const Layers &a = s.low, &b = s.high;
  const float slow = a.speed * 3.6f, fast = b.speed * 3.6f;
  std::string surfaces;
  for (int code = 0; code < 32; ++code)
    if (s.codes >> code & 1) surfaces += fmt::format("{}{}", surfaces.empty() ? "" : " ", code);
  // The game's own oscillation at this moment, whole (the tyres' chatter, the springs and the knocks in it too).
  const Force& game = order.forces[0];
  if (s.count) {
    REXLOG_INFO("PGR4 wheel ground probe: place {}: {:.0f}..{:.0f} km/h, surfaces {}, on a kerb in {} steps, its wave up to {:.2f} every {:.0f}..{:.0f} ms "
                "(the game's {:.2f} every {:.0f} ms), of the game's {:.3f} with {:.3f} of grass, gravel or sticky and {:.4f} of bumps ({:.4f} on "
                "average, a suspension at {:.2f} m/s at most; the game's whole wave seen {} times, read {:.6f} from it at most); a tyre past its "
                "limit in {} steps, up to {:.2f} times it ({:.0f}% of it along), felt in {} up to {:.3f}, {:.3f} on average, in the motor {:.3f} of all",
                p + 1, slow, fast, surfaces.empty() ? "none" : surfaces, s.kerbs, s.ground, s.period_low * 1000, s.period_high * 1000,
                game.kind == Force::kSine && game.running ? game.height / 10000.0 : 0.0, game.kind == Force::kSine ? double(game.period) / 1000.0 : 0.0,
                s.level, s.rough, s.springs, s.springs_sum / s.count, s.fastest, s.wholes, s.whole_apart, s.past, s.past_most, 100 * s.along,
                s.shudders, s.grain, s.grain_sum / s.count, f.most.ground);
    constexpr const char* kSounds[] = {"crash", "scrape", "landing", "surface", "skid front", "skid rear", "pop", "rough", "strip", "road",
                                       "cobbles"};
    static_assert(std::size(kSounds) == pgr4_haptics::kWheelSounds);
    std::string heard;
    for (size_t c = 0; c < s.sounds.size(); ++c)
      if (s.sounds[c] > 0) heard += fmt::format("{}{} {:.3f}", heard.empty() ? "" : ", ", kSounds[c], s.sounds[c]);
    REXLOG_INFO("PGR4 wheel contacts probe: place {}: {}, {:.0f}..{:.0f} km/h, driven {} of {}; the game's knock {:.4f} at most, in {} steps, "
                "{:.3f} of its wheel's oscillation; the body {:.1f} m/s2 at most, {:+.1f} to a side; its sounds in {} steps: {}; it rubs at {} points, {:.1f} at most: {:.3f}; the wheel is "
                "given {:.3f} slow and {:.3f} fast, felt {:.3f}; on cobbles in {} steps: {:.3f}; in a puddle, shallow in {}, deep in {}: the game's "
                "{:.3f} slow and {:.3f} fast; the road's rolling {:.3f}; before the line in {} steps, before the start in {}; friction asked {}, on the wheel {}",
                p + 1, s.bike ? "bike" : "car", slow, fast, s.driven, s.count, s.knock, s.knocks, s.knock_wheel,
                s.hit, s.hit_side, s.heard, heard.empty() ? "none" : heard, s.rubs, s.rub, s.rub_level, b.heavy, b.light,
                f.most.contact, s.cobbled, s.cobbles, s.shallow, s.deep, s.water_slow, s.water_fast, s.rolling, s.to_line, s.waits,
                wanted.running ? wanted.right : 0, held ? friction.right : 0);
    REXLOG_INFO("PGR4 wheel sides probe: place {}: {:.0f}..{:.0f} km/h; touched at {} points of the scenery and {} of vehicles, {:.0f} N s at most, "
                "{:+.0f} to a side (the game's own seen {} times, {:.3f} from it at most); the knocks {:.3f} right and {:.3f} left; {} knocks of {} the "
                "other way than the body goes; the front suspensions' pull {:.3f} at most and {:.4f} on average, one wheel alone on a kerb in {} "
                "steps: {:.4f}; all of it in the motor {:.3f}",
                p + 1, slow, fast, s.walls, s.bodies, s.push, s.push_side, s.told, s.told_apart, s.jolt[0], s.jolt[1], s.unlike_knock, s.knocked,
                s.tug, s.tugs / s.count, s.kerb, s.kerb ? s.kerb_tugs / s.kerb : 0.0, f.most.push);
    REXLOG_INFO("PGR4 wheel engine probe: place {}: {}, {:.0f}..{:.0f} km/h, revs {:.3f}..{:.3f} of the limit; its hum up to {:.3f} at {:.0f}..{:.0f} Hz, felt "
                "{:.3f}; the game's flag up in {} steps of {}, the limiter's {} in {} cuts, a jolt {:.3f}; gears up {}, down {}, the game's kick {:.3f} at "
                "most in {} steps: {:.3f} slow and {:.3f} fast, felt {:.3f}{}",
                p + 1, s.bike ? "bike" : "car", slow, fast, a.revs, b.revs, b.hum, a.hum_hz, b.hum_hz, f.most.hum, s.flag, s.count, s.limit, s.cuts,
                f.most.cut, s.up, s.down, s.kick, s.kicks, b.kick[0], b.kick[1], f.most.kick,
                s.bike ? fmt::format("; its suspensions {:.2f} and {:.2f} m/s: {:.3f}, felt {:.3f}", s.suspension[0], s.suspension[1], s.bump, f.most.bumps) : "");
  }
  if (s.count && !s.bike) {
    REXLOG_INFO("PGR4 wheel tyres probe: place {}: {:.0f}..{:.0f} km/h; the front bears {:.0f} N at rest, {:.2f}..{:.2f} of it now, the air has it {:.3f}..{:.3f} "
                "straight on; its slip {:.2f} of its limit at most, its pull {:.3f} at most{}; the law {:.4f} from the game's slip, {:.3f} from its force in {} "
                "steps, what the game keeps {:.3f} from it; the front alone past its limit in {} steps, up to {:.2f} times, {:.3f} left of its pull{}",
                p + 1, slow, fast, s.still, s.bears_low, s.bears_high, s.air_low, s.air_high, s.share, s.pull, gains.air ? "" : " (the air's push out of it)",
                s.slip_apart, s.law_apart, s.law_off, s.late, s.plough, s.plough_most, s.plough ? s.ploughs / s.plough : 0.0,
                s.gone ? fmt::format("; nothing left of the tyres' own in {}: the game's springs {:.3f} at most, {:.3f} on average, the wheel {:.2f} from where "
                                     "they go at most; owed in {}, {:.3f} at the least, not there in {}",
                                     s.gone, s.back, s.backs / s.gone, s.off, s.owed_back, s.least_back, s.no_back)
                       : "");
    if (s.slid)
      REXLOG_INFO("PGR4 wheel slide probe: place {}: {:.0f}..{:.0f} km/h; the rear past its limit in {} steps of {}, {:.2f} times it at most, let go {:.2f} on "
                  "average, the front {:.2f} times its own; its pull then {:.3f} at most and {:.3f} on average, to where the front rolls straight, {:.3f} rad "
                  "away at most: {} steps looked at, the other way {}",
                  p + 1, slow, fast, s.slid, s.count, s.rear, s.let_go / s.slid, s.front, s.slide_pull, s.slide_pulls / s.slid, s.straight, s.aimed, s.away);
    if (s.braked || s.asked > 0)
      REXLOG_INFO("PGR4 wheel brakes probe: place {}: {:.0f}..{:.0f} km/h; its front brakes in {} steps of {}, {} calls: the pedal asks {:.0f} N m at most, "
                  "the ABS lets {:.0f}..{:.0f} through, the game made {:.0f} at most ({:.1f} less than read at most, {:.0f} more, {} calls apart); the slip along "
                  "{:.2f} of the one of the most grip; it works in {} steps, {:.3f} kept at most and {:.3f} on average (in {} more the game's law is under "
                  "the pedal and the tyres short of their most); given (x {:.1f}) {:.3f} at most every {:.0f}..{:.0f} ms, felt {:.3f}",
                  p + 1, slow, fast, s.braked, s.count, s.brakes, s.asked, s.most_low, s.most_high, s.made, s.made_less,
                  s.made_more, s.unlike_brakes, s.slip_along, s.kept, s.kept_most, s.kept ? s.kept_sum / s.kept : 0.0, s.short_of, gains.abs, s.abs,
                  s.abs_low * 1000, s.abs_high * 1000, f.most.abs);
  }
  if (f.passes)
    REXLOG_INFO("PGR4 wheel limit probe: place {}: {:.0f}..{:.0f} km/h at {:.0f}%: what pulls {:.3f} of the motor at most before the strength, bent by its limit in {} "
                "passes of {} by {:.3f} at most ({}); the whole cut at the motor's end in {} by {:.3f}; {:.0f}% of what vibrates kept: the ground {:.3f}, a "
                "side {:.3f}, contacts {:.3f}, gears {:.3f}, the ABS {:.3f}, the engine {:.3f} and {:.3f}",
                p + 1, slow, fast, order.strength * 100, std::fabs(f.most.pulls), f.bent, f.passes, f.most.lost,
                std::fabs(f.most.pulls) > 0 ? fmt::format("none under {:.0f}%", std::min(100 * Layers::kMost / std::fabs(f.most.pulls), 100.0f)) : "none", f.cut,
                f.most.over, f.asked > 0 ? 100 * f.kept / f.asked : 100.0, f.most.ground, f.most.push, f.most.contact, f.most.kick, f.most.abs, f.most.hum,
                f.most.cut);
  REXLOG_INFO("PGR4 wheel feel probe: place {}: {}{}, {} steps ({:.0f} ms apart at most), driven {}, {:.0f}..{:.0f} km/h, revs {:.2f}..{:.2f}, limiter {}, "
              "gears changed {}; velocity {:.2f} m/s from its way, its turning adds up to {:.2f}; the wheel ({:.0f}%{}, {}, {}; gains{}): force "
              "{:+.3f}..{:+.3f}, the tyres {:+.3f}, the spring {:+.3f}, held back {:+.3f}, the stop {:+.3f}, fade {:.2f}, at {:+.3f}..{:+.3f}, {:+.2f} rad/s, {:+.3f} from "
              "where the step was, which gains {:+.3f}, from one side to the other {} times ({} with what vibrates), answered {:+.2f}; {} passes "
              "({:.1f} ms apart at most, {:.2f} ms each), {} without a step, {} changes ({} began again), taken {}, let go {}{}: {}",
              p + 1, s.bike ? "bike" : "car", paused ? ", paused" : order.live ? "" : ", nothing to feel", s.count, s.gap_max_ms, s.driven, slow, fast,
              a.revs, b.revs, s.limiter, b.shifts, s.apart, s.speed_apart, order.strength * 100, order.reversed ? ", its steering the other way" : "",
              seen.taken ? "ours" : "let go", TurnText(p), set, f.low, f.high, f.most.tyres, f.most.spring, f.most.damping, f.most.stop, f.most.fade,
              f.place_low, f.place_high, f.most.turning, f.most.ahead, f.most.turned, f.swings, f.shaken, f.answers ? f.answer : 0.0, f.passes, f.gap_max_ms,
              f.pass_max_ms, f.stale, seen.changes, seen.restarts, seen.takes, seen.given_back,
              seen.missing.empty() ? "" : ", without " + seen.missing, faults.empty() ? "OK" : "FAULT: " + faults);
}

// On the game's thread, once the frame's calls are made.
void ProbeForces(const uint8_t* base, const std::array<Forces::Order, Forces::kPlaces>& orders,
                 const std::array<ForceSet, Forces::kPlaces>& given) {
  const bool paused = base[kNotPaused] == 0;
  for (uint32_t p = 0; p < Forces::kPlaces; ++p) {
    Probe& q = g_probe[p];
    const uint32_t pad = kPlaces + p * kPlaceBytes;
    if (!orders[p].wheel || orders[p].feel || !(base[pad + kFlags] & kHasForces) || Be32(base, pad + kStep) != 4) {
      q = {};
      continue;
    }
    const uint32_t e = pad + kEffects;
    const int32_t now[8] = {BeI(base, e + 0x2C),  BeI(base, e + 0x38),  BeI(base, e + 0xA0),  BeI(base, e + 0xA4),
                            BeI(base, e + 0x118), BeI(base, e + 0x128), BeI(base, e + 0x18C), BeI(base, e + 0x80)};
    for (int i = 0; i < 8; ++i) {
      q.low[i] = q.frames ? std::min(q.low[i], now[i]) : now[i];
      q.high[i] = q.frames ? std::max(q.high[i], now[i]) : now[i];
    }
    ++q.frames;
    const ForceSet& f = given[p];
    const bool felt = std::any_of(f.begin(), f.end(), [](const Force& one) { return one.Felt(); });
    q.felt += felt;
    q.felt_paused += felt && paused;
    // Each effect the game does not have to send any more (its flags) is the one in its memory.
    bool like = true;
    for (uint32_t i = 0; i < f.size(); ++i) {
      const uint8_t flags = base[pad + 0x74F + 4 * i];
      if (flags & 0xE0) continue;
      Force own = FromGame(base, e + i * kEffectBytes, f[i]);
      own.running = (flags & 0x10) != 0;
      like &= own == f[i];
    }
    q.unlike += !like;
    q.unlike_row = like ? 0 : q.unlike_row + 1;
    q.unlike_row_max = std::max(q.unlike_row_max, q.unlike_row);
  }
  const auto now = Clock::now();
  if (now - g_probe_at < std::chrono::seconds(1)) return;
  g_probe_at = now;
  for (uint32_t p = 0; p < Forces::kPlaces; ++p) {
    Probe& q = g_probe[p];
    if (orders[p].wheel && orders[p].feel) ProbeFeel(base, p, orders[p], paused);
    if (!q.frames) continue;
    const Forces::Seen seen = Motors().Look(int(p));
    const Forces::Order& order = orders[p];
    std::string faults;
    const auto fault = [&](const std::string& what) { faults += (faults.empty() ? "" : "; ") + what; };
    std::string wheel;
    for (size_t i = 0; i < seen.sent.size(); ++i) {
      const Force& has = seen.sent[i];
      wheel += (i ? " | " : "") + Text(has);
      if (has.kind == Force::kNone) continue;
      for (const int32_t v : {has.centre, has.right, has.left})
        if (std::abs(v) > DI_FFNOMINALMAX) fault(fmt::format("effect {}: {} is out of DirectInput's bounds", i + 1, v));
      for (const int32_t v : {has.right_most, has.left_most, has.dead, has.height, has.gain})
        if (v < 0 || v > DI_FFNOMINALMAX) fault(fmt::format("effect {}: {} is out of DirectInput's bounds", i + 1, v));
      if (has.kind == Force::kSine && has.period <= 0) fault("the oscillation has no period");
      if (has.kind == Force::kSine && has.height && has.period > 1000000) fault("the oscillation is no wave");
    }
    if (q.unlike_row_max > 2) fault(fmt::format("not the game's own effects in {} frames in a row", q.unlike_row_max));
    if (q.felt_paused > 4) fault(fmt::format("felt in {} frames while paused", q.felt_paused));
    if (seen.failures) fault(fmt::format("{} calls refused by its driver", seen.failures));
    if (order.on && !seen.taken) fault("its motor is not ours");
    if (!order.on && seen.taken && seen.orders == 0) fault("its motor is not let go");
    if (seen.late_max_ms > 50.0) fault(fmt::format("late by {:.0f} ms", seen.late_max_ms));
    if (q.felt || seen.changes || !faults.empty()) {
      Place counts;
      {
        std::lock_guard lock(g_mutex);
        Place& g = g_places[p];
        counts.created = std::exchange(g.created, 0), counts.changed = std::exchange(g.changed, 0);
        counts.operated = std::exchange(g.operated, 0), counts.rumbles = std::exchange(g.rumbles, 0);
      }
      REXLOG_INFO("PGR4 wheel forces probe: place {}: {} frames, felt in {}{}; the game's: oscillation {}..{} every {}..{} "
                  "ms, centre {}..{}, spring {}..{}, edge {}..{} past {}..{}, friction {}..{}, gain {}..{}; its calls: made "
                  "{}, changed {}, started or stopped {}, vibration {}; the wheel ({:.0f}%{}, {}, {}): {}; {} orders, {} "
                  "changes ({} began again), late by {:.1f} ms at most, taken {}, let go {}{}: {}",
                  p + 1, q.frames, q.felt, paused ? ", paused" : "", q.low[0], q.high[0], q.low[1], q.high[1], q.low[2],
                  q.high[2], q.low[3], q.high[3], q.low[4], q.high[4], q.low[5], q.high[5], q.low[6], q.high[6], q.low[7],
                  q.high[7], counts.created, counts.changed, counts.operated, counts.rumbles, order.strength * 100,
                  order.reversed ? ", its steering the other way" : "", seen.taken ? "ours" : "let go", TurnText(p), wheel,
                  seen.orders,
                  seen.changes, seen.restarts, seen.late_max_ms, seen.takes, seen.given_back,
                  seen.missing.empty() ? "" : ", without " + seen.missing, faults.empty() ? "OK" : "FAULT: " + faults);
    }
    q = {};
  }
}

// A crash leaves a wheel pulling: its motor is let go first.
LPTOP_LEVEL_EXCEPTION_FILTER g_crash_before = nullptr;
LONG WINAPI LetGoAtCrash(EXCEPTION_POINTERS* e) {
  Motors().End(300);
  return g_crash_before ? g_crash_before(e) : EXCEPTION_CONTINUE_SEARCH;
}
}  // namespace

void Pgr4WheelForcesFrame(uint8_t* base) {
  static bool any = false;
  const bool wanted = REXCVAR_GET(pgr4_wheel_ffb) && !Pgr4PcTest(), feel = REXCVAR_GET(pgr4_wheel_ffb_enhanced);
  // As the game itself has its forces, or 0 in their place (sub_822DCB18): its scripts want them, no replay, no pause.
  const bool live = (base[0x82A92415] & 0xC0) == 0x40 && !(Be32(base, 0x82A23610) && base[0x82A23615]) && base[kNotPaused] != 0;
  uint32_t feeling = 0;
  const Gains gains = GainsNow();
  std::array<Forces::Order, Forces::kPlaces> orders;
  std::array<ForceSet, Forces::kPlaces> given;  // the game's own
  for (uint32_t p = 0; p < Forces::kPlaces; ++p) {
    const uint32_t pad = kPlaces + p * kPlaceBytes;
    Forces::Order& order = orders[p];
    if (wanted && base[pad + kKind] == 2 && base[pad + kFlags] & kPlugged) {
      const Pgr4ForceWheel at = Pgr4WheelSetup() || Pgr4WheelTrack() ? (p == 0 ? Pgr4WheelSetupDriven() : Pgr4ForceWheel()) : Pgr4WheelAt(p);
      order.wheel = at.wheel;
      order.window = at.window;
      order.on = at.in_front;
      order.off = "the game's window is not in front";
      if (order.wheel) {
        std::lock_guard lock(order.wheel->mutex);
        const pgr4::wheel::Wheel::Bound& steering = order.wheel->bound[pgr4::wheel::kSteering];
        order.reversed = steering.from > steering.to;
      }
    }
    order.strength = std::clamp(feel ? REXCVAR_GET(pgr4_wheel_force_enhanced) : REXCVAR_GET(pgr4_wheel_force), 0.0, 1.0);
    order.feel = feel;
    order.live = live;
    order.holds = feel && REXCVAR_GET(pgr4_wheel_feel_friction);
    const Pgr4Turn turn = Pgr4WheelTurn(p, true);
    order.gains = gains;
    order.reach = turn.reach;
    if (feel && order.wheel) feeling |= 1u << p;
    if (order.wheel && !any) {
      any = true;
      g_crash_before = SetUnhandledExceptionFilter(LetGoAtCrash);
    }
    if (!any) continue;
    {
      std::lock_guard lock(g_mutex);
      given[p] = g_places[p].forces;
      for (size_t i = 0; i < given[p].size(); ++i) order.forces[i] = AsItTurns(base, given[p][i], turn);
      if (order.on && Clock::now() - g_places[p].told > kForgotten) order.on = false, order.off = "no vehicle to feel";
    }
    if (order.holds) {
      std::lock_guard lock(g_feel_mutex);
      Hold(base, g_followed[p].still, order.forces[3]);
    }
    Motors().Give(int(p), order);
    // The game asks a wheel for its forces a hundred times, once a frame, from its plugging: one whose motor was ready
    // later (0.7 s at 144 images a second) is asked again, by its own count.
    if (order.wheel && !(base[pad + kFlags] & kHasForces) && Be32(base, pad + kTries) == 0 &&
        Motors().Of(int(p)) == Forces::State::kReady)
      Put32(base, pad + kTries, 100);
  }
  g_feeling.store(feeling, std::memory_order_relaxed);
  if (any && Pgr4P2Probe()) ProbeForces(base, orders, given);
}

void Pgr4WheelForcesEnd() { Motors().End(2000); }
