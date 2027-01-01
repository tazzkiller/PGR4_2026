// An H-pattern gear lever, a clutch and a handbrake that brakes as far as it is pulled (30/12/2026, branch steering_wheel,
// docs/plan_volants.md; Tazz: « 1. Frein à main progressif [...] 2. Levier en H. 3. Embrayage »). The game was made for a
// wheel that has none of them; each is given to it through what it has:
//
// - The handbrake. The game's is a button: it adds a torque of the car's data (+0x13C) to the back wheels' brakes
//   (sub_822E63C0) and opens the clutch (sub_822DE7F0). Pulled by a part, the same torque by that part, and the clutch open
//   by it. Past its middle it is the game's button as well (src/wheel_input.cpp): what the engine does then, the replays and
//   the others in an online race have it so. A bike's goes up and down by (its command - 0.5) over a time of its data at each
//   step (+0xFC0, sub_822F5750), the button's command being 0 or 1: the one that leads it to where the player's is.
// - The lever. The game has one gear up or down a time (sub_822DDBE8, sub_822DE150): as many as it takes until the lever's
//   gear is in, each as if a paddle was pressed, so that a replay has them too: for one step, and the next one two steps
//   later, as the game takes one a frame and had two steps in each. The lever and the paddles both work: the last one
//   touched. In none of its gears, the clutch is open.
// - The clutch. The game has one, which it opens for a change of gear, a start, the handbrake or an engine too slow: the
//   car's gearbox + 0x10, 1 open, a coupling of (1 - that) squared (sub_822DDFF8); a bike's + 0x10, 1 engaged. The pedal
//   opens it at least as far as it is pressed. The game leads the engine to the next gear's speed while it changes
//   (+ 0x1C), as nobody has the pedal: not while the player's clutch is at least as open as its own.
//
// Gears by hand alone (+0x3D 0), and a player's car or bike alone (+0x14 0): automatic ones are the game's.
//
// A replay and a ghost are the commands played again through the same physics, set right every 45 steps (sub_824E76F0).
// They are kept with eight flags a step (src/pgr4_wheel_steer.cpp); one of them (0x08) is only the computer's, never set for a
// player's car (sub_822DC420 has it 0), and has no effect with gears by hand: with a wheel it says how far the clutch or the
// handbrake is, a bit a step, by the published adaptive delta modulation (Jayant, Bell System Technical Journal, 1970: the
// step is multiplied by 1.5 as a bit repeats, divided by it as it does not). A bike has no flag left: its clutch is not kept.
#include "pgr4_wheel_drive.h"

#include "wheel_input.h"

#include <algorithm>
#include <atomic>
#include <bit>
#include <chrono>
#include <cmath>
#include <mutex>
#include <string>
#include <unordered_map>

#include <fmt/format.h>
#include <rex/cvar.h>
#include <rex/logging.h>
#include <rex/system/xmemory.h>
#include <windows.h>

REXCVAR_DEFINE_BOOL(pgr4_wheel_h_lever, true, "PGR4",
                    "An H-pattern gear lever, once its gears are given on the wheel's test track: the car is in the gear the "
                    "lever is in (off: the paddles alone)");
REXCVAR_DEFINE_BOOL(pgr4_wheel_clutch, true, "PGR4",
                    "A clutch pedal, once given on the wheel's test track, opens the clutch as far as it is pressed (off: "
                    "the game's own alone)");
REXCVAR_DEFINE_BOOL(pgr4_wheel_handbrake_progressive, true, "PGR4",
                    "A handbrake that is an axis brakes as far as it is pulled (off: all or nothing, past its middle)");

bool Pgr4P2Probe();  // src/pgr4_profile.cpp: development, with a capture folder
using pgr4::wheel::Pad;

namespace {
using Clock = std::chrono::steady_clock;
constexpr uint32_t kDriver = 0x14, kAutomatic = 0x3D;                             // a vehicle's
constexpr uint32_t kData = 0x324, kControls = 0x328, kGearbox = 0xA70;            // a car's
constexpr uint32_t kUp = 0x10, kDown = 0x11, kHandbrake = 0x12, kIsWheel = 0x14;  // its commands'
constexpr uint32_t kComputers = 0x13;                                             // ... the computer's alone
constexpr uint32_t kOpen = 0x10, kChanging = 0x1C, kGear = 0x1E, kCarOf = 0x24;   // its gearbox's
constexpr uint32_t kBrakeTorque = 0x13C, kMostGear = 0x19C;                       // its data's
constexpr uint32_t kWheelsCar = 0x110, kBack = 8;                                 // a wheel's: over 0, a back one
constexpr uint32_t kBikeControls = 0xC88, kBikeRearBrake = 0xC98, kBikeTaken = 0xC9C, kBikeUp = 0xC9E, kBikeDown = 0xC9F;
constexpr uint32_t kBikeData = 0xC80, kBikeMostGear = 0x1B4, kBikeBrakeTime = 0x140, kBikeBrakeNow = 0xFC0, kBikeStep = 0x878;
constexpr uint32_t kBikeGearNext = 0xC5C, kBikeEngaged = 0xC60;
constexpr uint32_t kShownGear = 0x124;
constexpr uint8_t kHandbrakeFlag = 0x01, kSpareFlag = 0x08, kWheelFlag = 0x20;

uint32_t Be32(const uint8_t* base, uint32_t a) { return rex::memory::load_and_swap<uint32_t>(base + a); }
float BeF(const uint8_t* base, uint32_t a) { return std::bit_cast<float>(Be32(base, a)); }
void PutF(uint8_t* base, uint32_t a, float v) { rex::memory::store_and_swap<uint32_t>(base + a, std::bit_cast<uint32_t>(v)); }

// How far the clutch or the handbrake is, one of the two at a time, as a bit a step. At rest its bits are 0; a 1 begins it,
// the next one says which it is, those after that bring the value toward it. It is over as a 0 finds it at nothing, so that a
// replay begun anywhere is right again as soon as both are let go.
class Bits {
 public:
  bool Give(float clutch, float handbrake) {
    bool bit = false;
    switch (state_) {
      case kRest: bit = std::max(clutch, handbrake) > kLeast / 2; break;
      case kWhich: bit = handbrake > clutch; break;
      case kRuns: {
        const float wanted = brake_ ? handbrake : clutch;
        bit = wanted > value_ || (wanted == value_ && wanted > 0);
      }
    }
    Take(bit);
    return bit;
  }
  void Take(bool bit) {
    switch (state_) {
      case kRest:
        if (bit) state_ = kWhich;
        break;
      case kWhich:
        brake_ = bit;
        state_ = kRuns, value_ = 0, step_ = kLeast, last_ = true;
        break;
      case kRuns:
        step_ = std::clamp(bit == last_ ? step_ * kTimes : step_ / kTimes, kLeast, kMost);
        value_ = std::clamp(value_ + (bit ? step_ : -step_), 0.0f, 1.0f);
        last_ = bit;
        if (!bit && value_ == 0) state_ = kRest;
    }
  }
  bool Resting() const { return state_ == kRest; }
  float Clutch() const { return state_ == kRuns && !brake_ ? value_ : 0; }
  float Handbrake() const { return state_ == kRuns && brake_ ? value_ : 0; }
  bool IsHandbrake() const { return state_ == kRuns && brake_; }

 private:
  static constexpr float kTimes = 1.5f, kLeast = 1.0f / 16, kMost = 0.5f;
  enum State : uint8_t { kRest, kWhich, kRuns } state_ = kRest;
  bool brake_ = false, last_ = true;
  float value_ = 0, step_ = kLeast;
};

// A vehicle driven with one of these, by its commands' place in memory (a bike's: its own): from the player's hands
// (`direct`), or played again.
struct Drive {
  bool direct = false, bike = false;
  uint32_t place = 0, vehicle = 0;
  float clutch = 0, handbrake = 0;  // the pedal, the handbrake where it is an axis
  bool neutral = false, changing = false;
  uint32_t steps = 0;  // since they were last taken or played
  uint32_t apart = kApart;  // steps since the lever's last press was taken
  Bits bits;
  static constexpr uint32_t kApart = 2;

  float Pedal() const { return neutral ? 1.0f : clutch; }
  // How far the clutch is open; the game opens it for its own handbrake.
  float Open(bool pulled) const { return changing ? 1.0f : std::max(Pedal(), pulled ? 0.0f : handbrake); }
  bool Idle() const { return Pedal() == 0 && handbrake == 0 && !changing && bits.Resting(); }
};
std::mutex g_mutex;
std::unordered_map<uint32_t, Drive> g_drives;
std::atomic<bool> g_any{false};
thread_local uint32_t g_updated = 0;  // the car sub_822E2880 is at

// What each place's wheel says, and who has the gears there: the lever, from its last move on, or the paddles.
struct Hands {
  bool there = false;
  Pad pad;
  int lever = Pad::kNoLever;
  bool rules = false;
};
std::mutex g_hands_mutex;
Hands g_hands[4];

// Development.
struct Probe {
  bool bike = false;
  uint32_t steps = 0, frames = 0, played = 0, open_less = 0, led = 0, late = 0, braked = 0, off_thread = 0, pressed = 0;
  int lever = Pad::kNoLever, gear_low = 99, gear_high = -99;
  bool rules = false;
  float clutch = 0, handbrake = 0, open = 0, torque_low = 1e9f, torque_high = 0, bike_off = 0, kept_off = 0;
  double kept_sum = 0;
  uint32_t kept = 0;
  Clock::time_point said{}, unlike{};
  float brake_low = 9, brake_high = 0;  // a bike's, after its steps
  float pulled = 0;     // a bike's handbrake as the player has it, and since how many steps
  uint32_t still = 0;
};
std::mutex g_probe_mutex;
std::unordered_map<uint32_t, Probe> g_probes;  // by vehicle
std::atomic<uint32_t> g_brakes_thread{0};

// Within g_probe_mutex.
Probe& ProbeOf(uint32_t vehicle, bool bike) {
  if (g_probes.size() > 32) g_probes.clear();
  Probe& q = g_probes[vehicle];
  q.bike = bike;
  return q;
}
void ProbeLine(uint32_t vehicle, Probe& q) {
  const auto now = Clock::now();
  if (now - q.said < std::chrono::seconds(1)) return;
  std::string faults;
  if (q.open_less) faults += fmt::format(" a clutch less open than the player's in {} steps;", q.open_less);
  if (q.led) faults += fmt::format(" the engine led by the game under an open clutch in {} steps;", q.led);
  if (q.late) faults += fmt::format(" not in the lever's gear after half a second in {} frames;", q.late);
  if (q.off_thread) faults += fmt::format(" brakes on another thread {} times;", q.off_thread);
  if (q.bike_off > 0.02f) faults += fmt::format(" the bike's handbrake {:.2f} from the player's;", q.bike_off);
  std::string text = fmt::format("PGR4 wheel drive probe: {} {:08X}: {} steps ({} played again), {} frames; clutch up to {:.2f}, "
                                 "handbrake up to {:.2f}, the {}'s own clutch open up to {:.2f}",
                                 q.bike ? "bike" : "car", vehicle, q.steps, q.played, q.frames, q.clutch, q.handbrake,
                                 q.bike ? "bike" : "car", q.open);
  if (q.lever != Pad::kNoLever)
    text += fmt::format("; lever {} ({}), gears {}..{}, {} presses", q.lever, q.rules ? "it has them" : "the paddles have them",
                        q.gear_low, q.gear_high, q.pressed);
  if (q.braked && q.bike)
    text += fmt::format("; back brake {:.3f}..{:.3f} in {} steps", q.brake_low, q.brake_high, q.braked);
  else if (q.braked) text += fmt::format("; back brakes {} times at {:.3f}..{:.3f} of torque", q.braked, q.torque_low, q.torque_high);
  if (q.kept) text += fmt::format("; kept for the replay within {:.3f} ({:.3f} on the whole)", q.kept_off, q.kept_sum / q.kept);
  REXLOG_INFO("{}:{}", text, faults.empty() ? " OK" : " FAULT:" + faults);
  q = {.bike = q.bike, .said = now, .unlike = q.unlike, .pulled = q.pulled, .still = q.still};
}

// The one of these commands, if there is; a second of the race without a word of them: another race's.
bool Find(uint32_t at, Drive& out, bool step) {
  if (!g_any.load(std::memory_order_acquire)) return false;
  std::lock_guard lock(g_mutex);
  const auto d = g_drives.find(at);
  if (d == g_drives.end()) return false;
  if (step && ++d->second.steps > 60) {
    g_drives.erase(d);
    g_any.store(!g_drives.empty(), std::memory_order_release);
    return false;
  }
  out = d->second;
  return true;
}
// `how` in the place of what is known of these commands, its bits and its last press apart. Whether the lever may press now.
bool Put(uint32_t at, Drive how) {
  if (how.Idle() && !g_any.load(std::memory_order_acquire)) return true;
  std::lock_guard lock(g_mutex);
  const auto was = g_drives.find(at);
  if (was != g_drives.end()) how.bits = was->second.bits, how.apart = was->second.apart;
  if (!how.Idle()) {
    g_drives[at] = how;
  } else if (was != g_drives.end()) {
    g_drives.erase(was);
  }
  g_any.store(!g_drives.empty(), std::memory_order_release);
  return how.apart >= Drive::kApart;
}
// A step of its gearbox: `changed`, the lever's press was taken.
void Pressed(uint32_t at, bool changed) {
  std::lock_guard lock(g_mutex);
  if (const auto d = g_drives.find(at); d != g_drives.end())
    d->second.apart = changed ? 0 : std::min(d->second.apart + 1, Drive::kApart);
}

// Who has the gears of this place, this frame's paddles known. The first thing seen of a lever in none of its gears says
// nothing: the race begins as without it.
void LeverMoves(uint32_t place, Hands& h, bool paddles) {
  if (!REXCVAR_GET(pgr4_wheel_h_lever) || !h.there) {
    h.lever = Pad::kNoLever, h.rules = false;
    return;
  }
  const bool was = h.rules;
  if (const int now = h.pad.gear; now != Pad::kNoLever && now != h.lever) {
    if (now != 0 || h.lever != Pad::kNoLever) h.rules = true;
    h.lever = now;
  } else if (paddles) {
    h.rules = false;
  }
  if (h.rules != was && Pgr4P2Probe())
    REXLOG_INFO("PGR4 wheel drive probe: place {}: the {} the gears now (lever {})", place + 1, h.rules ? "lever has" : "paddles have",
                h.lever);
}
float Part(uint8_t v) { return float(v) / 255.0f; }

void ProbeFrame(uint32_t vehicle, const Hands& h, const Drive& d, int gear, bool pressed) {
  if (!Pgr4P2Probe() || (d.Idle() && h.lever == Pad::kNoLever && !h.pad.clutch && !h.pad.handbrake)) return;
  std::lock_guard lock(g_probe_mutex);
  Probe& q = ProbeOf(vehicle, d.bike);
  const auto now = Clock::now();
  ++q.frames;
  q.lever = h.lever, q.rules = h.rules;
  q.gear_low = std::min(q.gear_low, gear), q.gear_high = std::max(q.gear_high, gear);
  q.pressed += pressed;
  if (!d.changing) q.unlike = now;
  q.late += now - q.unlike > std::chrono::milliseconds(500);
  ProbeLine(vehicle, q);
}
}  // namespace

void Pgr4WheelHands(uint32_t place, const Pad* pad) {
  if (place >= 4) return;
  std::lock_guard lock(g_hands_mutex);
  g_hands[place].there = pad != nullptr;
  g_hands[place].pad = pad ? *pad : Pad{};
}

void Pgr4WheelUpdates(uint32_t car) { g_updated = car; }

void Pgr4WheelDrives(uint8_t* base, uint32_t controls, uint32_t place) {
  const uint32_t car = g_updated;
  if (place >= 4 || !car || Be32(base, car + kControls) != controls || Be32(base, car + kDriver) != 0) return;
  std::lock_guard lock(g_hands_mutex);
  Hands& h = g_hands[place];
  LeverMoves(place, h, base[controls + kUp] || base[controls + kDown]);
  const uint32_t data = Be32(base, car + kData);
  const int gear = int8_t(base[car + kGearbox + kGear]);
  Drive d{.direct = true, .place = place, .vehicle = car};
  int way = 0;
  if (h.there && data && base[controls + kIsWheel]) {
    if (REXCVAR_GET(pgr4_wheel_handbrake_progressive)) d.handbrake = Part(h.pad.handbrake);
    if (!base[car + kAutomatic]) {
      if (REXCVAR_GET(pgr4_wheel_clutch)) d.clutch = Part(h.pad.clutch);
      if (h.rules && h.lever == 0) {
        d.neutral = true;
      } else if (h.rules) {
        const int wanted = h.lever < 0 ? -1 : std::min(h.lever, int(Be32(base, data + kMostGear)));
        way = gear < wanted ? 1 : gear > wanted ? -1 : 0;
        d.changing = way != 0;
      }
    }
  }
  const bool now = Put(controls, d);
  if (way) base[controls + kUp] = now && way > 0, base[controls + kDown] = now && way < 0;
  ProbeFrame(car, h, d, gear, way && now);
}

void Pgr4WheelShifted(uint8_t* base, uint32_t gearbox, bool changed) {
  if (!g_any.load(std::memory_order_acquire)) return;
  const uint32_t car = Be32(base, gearbox + kCarOf), controls = car ? Be32(base, car + kControls) : 0;
  Drive d;
  if (!controls || !Find(controls, d, false)) return;
  if (d.direct && d.changing) {
    if (changed) base[controls + kUp] = base[controls + kDown] = 0;  // the frame's other steps do not have it
    Pressed(controls, changed);
  }
  const float open = d.Open(base[controls + kHandbrake] != 0);
  if (open > 0 && open >= std::min(BeF(base, gearbox + kOpen), 1.0f)) base[gearbox + kChanging] = 0;
}

void Pgr4WheelDeclutches(uint8_t* base, uint32_t gearbox) {
  if (!g_any.load(std::memory_order_acquire)) return;
  const uint32_t car = Be32(base, gearbox + kCarOf), controls = car ? Be32(base, car + kControls) : 0;
  Drive d;
  if (!controls || !Find(controls, d, true)) return;
  if (d.direct && Be32(base, car + kDriver) != 0) return;  // the game drives it by now
  const float open = d.Open(base[controls + kHandbrake] != 0), was = BeF(base, gearbox + kOpen);
  if (open > 0 && open >= std::min(was, 1.0f)) {
    if (open > was) PutF(base, gearbox + kOpen, open);
    base[gearbox + kChanging] = 0;
  }
  if (!Pgr4P2Probe()) return;
  std::lock_guard lock(g_probe_mutex);
  Probe& q = ProbeOf(car, false);
  const float now = BeF(base, gearbox + kOpen);
  ++q.steps, q.played += !d.direct;
  q.clutch = std::max(q.clutch, d.Pedal()), q.handbrake = std::max(q.handbrake, d.handbrake), q.open = std::max(q.open, now);
  q.open_less += now < open;
  q.led += base[gearbox + kChanging] && open >= 1.0f;
  ProbeLine(car, q);
}

Pgr4HandbrakeSwap Pgr4WheelHandbrakes(uint8_t* base, uint32_t wheel) {
  Pgr4HandbrakeSwap swap;
  if (!g_any.load(std::memory_order_acquire) || !(BeF(base, wheel + kBack) > 0)) return swap;
  const uint32_t car = Be32(base, wheel + kWheelsCar), controls = car ? Be32(base, car + kControls) : 0;
  const uint32_t data = car ? Be32(base, car + kData) : 0;
  Drive d;
  if (!controls || !data || !Find(controls, d, false) || d.handbrake <= 0 || d.handbrake >= 1) return swap;
  if (d.direct && Be32(base, car + kDriver) != 0) return swap;
  swap = {.pulled = controls + kHandbrake, .strength = data + kBrakeTorque, .was_pulled = base[controls + kHandbrake],
          .was_strength = Be32(base, data + kBrakeTorque)};
  const float whole = BeF(base, swap.strength), part = whole * d.handbrake;
  base[swap.pulled] = 1;
  PutF(base, swap.strength, part);
  if (!Pgr4P2Probe()) return swap;
  // The data is every car's of this model: nobody else may be at it meanwhile.
  const uint32_t here = GetCurrentThreadId();
  uint32_t first = 0;
  const bool other = !g_brakes_thread.compare_exchange_strong(first, here) && first != here;
  std::lock_guard lock(g_probe_mutex);
  Probe& q = ProbeOf(car, false);
  ++q.braked, q.off_thread += other;
  q.torque_low = std::min(q.torque_low, part), q.torque_high = std::max(q.torque_high, part);
  return swap;
}
void Pgr4WheelHandbraked(uint8_t* base, const Pgr4HandbrakeSwap& swap) {
  if (!swap.pulled) return;
  base[swap.pulled] = swap.was_pulled;
  rex::memory::store_and_swap<uint32_t>(base + swap.strength, swap.was_strength);
}

void Pgr4WheelKeeps(uint8_t* base, uint32_t controls, uint32_t flags) {
  if (!g_any.load(std::memory_order_acquire) || !(base[flags] & kWheelFlag)) return;
  uint32_t vehicle = 0;
  float off = 0;
  {
    std::lock_guard lock(g_mutex);
    const auto at = g_drives.find(controls);
    if (at == g_drives.end()) return;
    Drive& d = at->second;
    if (d.bits.Give(d.Pedal(), d.handbrake)) base[flags] |= kSpareFlag;
    vehicle = d.vehicle;
    off = d.bits.IsHandbrake() ? std::fabs(d.bits.Handbrake() - d.handbrake) : std::fabs(d.bits.Clutch() - d.Pedal());
  }
  if (!Pgr4P2Probe()) return;
  std::lock_guard lock(g_probe_mutex);
  Probe& q = ProbeOf(vehicle, false);
  ++q.kept, q.kept_sum += off, q.kept_off = std::max(q.kept_off, off);
}

void Pgr4WheelPlays(uint8_t* base, uint32_t controls, uint8_t flags, bool back) {
  if (!(flags & kWheelFlag)) return;
  base[controls + kComputers] = 0;
  const bool bit = (flags & kSpareFlag) != 0;
  if (back || (!bit && !g_any.load(std::memory_order_acquire))) return;
  std::lock_guard lock(g_mutex);
  Drive d{.vehicle = 0};
  if (const auto was = g_drives.find(controls); was != g_drives.end()) d.bits = was->second.bits;
  d.bits.Take(bit);
  d.clutch = d.bits.Clutch(), d.handbrake = d.bits.Handbrake();
  if (d.Idle()) {
    g_drives.erase(controls);
  } else {
    g_drives[controls] = d;
  }
  g_any.store(!g_drives.empty(), std::memory_order_release);
}

void Pgr4WheelDrivesBike(uint8_t* base, uint32_t bike, uint32_t place) {
  if (place >= 4 || Be32(base, bike + kDriver) != 0) return;
  std::lock_guard lock(g_hands_mutex);
  Hands& h = g_hands[place];
  LeverMoves(place, h, base[bike + kBikeUp] || base[bike + kBikeDown]);
  const uint32_t data = Be32(base, bike + kBikeData);
  const int next = int32_t(Be32(base, bike + kBikeGearNext));
  Drive d{.direct = true, .bike = true, .place = place, .vehicle = bike};
  int way = 0;
  if (h.there && data && base[bike + kBikeTaken]) {  // else the game takes nothing from it: the start is not given
    if (REXCVAR_GET(pgr4_wheel_handbrake_progressive)) d.handbrake = Part(h.pad.handbrake);
    if (!base[bike + kAutomatic]) {
      if (REXCVAR_GET(pgr4_wheel_clutch)) d.clutch = Part(h.pad.clutch);
      if (h.rules && h.lever == 0) {
        d.neutral = true;
      } else if (h.rules && h.lever > 0) {  // it has no reverse
        const int wanted = std::min(h.lever, int(Be32(base, data + kBikeMostGear)));
        way = next < wanted ? 1 : next > wanted ? -1 : 0;
        d.changing = way != 0;
      }
    }
  }
  const bool now = Put(bike, d);
  if (way) base[bike + kBikeUp] = now && way > 0, base[bike + kBikeDown] = now && way < 0;
  ProbeFrame(bike, h, d, next, way && now);
}

bool Pgr4WheelHandbrakesBike(uint8_t* base, uint32_t bike, uint32_t* was) {
  Drive d;
  if (!Find(bike, d, false) || !d.direct || d.handbrake <= 0 || d.handbrake >= 1 || Be32(base, bike + kDriver) != 0) return false;
  const uint32_t data = Be32(base, bike + kBikeData);
  const float step = BeF(base, bike + kBikeStep), time = data ? BeF(base, data + kBikeBrakeTime) : 0;
  if (!(step > 0) || !(time > 0)) return false;
  *was = Be32(base, bike + kBikeRearBrake);
  PutF(base, bike + kBikeRearBrake, std::clamp(0.5f + (d.handbrake - BeF(base, bike + kBikeBrakeNow)) * time / (2.0f * step), 0.0f, 1.0f));
  return true;
}
void Pgr4WheelHandbrakedBike(uint8_t* base, uint32_t bike, uint32_t was) {
  rex::memory::store_and_swap<uint32_t>(base + bike + kBikeRearBrake, was);
  Drive d;
  if (!Pgr4P2Probe() || !Find(bike, d, false)) return;
  std::lock_guard lock(g_probe_mutex);
  Probe& q = ProbeOf(bike, true);
  if (std::fabs(q.pulled - d.handbrake) > 0.02f) q.pulled = d.handbrake, q.still = 0;
  const float now = BeF(base, bike + kBikeBrakeNow);
  q.brake_low = std::min(q.brake_low, now), q.brake_high = std::max(q.brake_high, now), ++q.braked;
  if (++q.still > 60) q.bike_off = std::max(q.bike_off, std::fabs(now - d.handbrake));
}

void Pgr4WheelPlaysBike(uint32_t bike) {
  if (!g_any.load(std::memory_order_acquire)) return;
  std::lock_guard lock(g_mutex);
  g_drives.erase(bike);
  g_any.store(!g_drives.empty(), std::memory_order_release);
}

void Pgr4WheelDeclutchesBike(uint8_t* base, uint32_t bike, bool changed) {
  Drive d;
  if (!Find(bike, d, true) || Be32(base, bike + kDriver) != 0) return;
  if (d.direct && d.changing) {
    if (changed) base[bike + kBikeUp] = base[bike + kBikeDown] = 0;
    Pressed(bike, changed);
  }
  // The handbrake has its own part of the bike's clutch (sub_822FB680, by +0xFC0).
  const float most = 1.0f - d.Pedal(), was = BeF(base, bike + kBikeEngaged);
  if (most < was) PutF(base, bike + kBikeEngaged, most);
  if (!Pgr4P2Probe()) return;
  std::lock_guard lock(g_probe_mutex);
  Probe& q = ProbeOf(bike, true);
  const float now = BeF(base, bike + kBikeEngaged);
  ++q.steps;
  q.clutch = std::max(q.clutch, d.Pedal()), q.handbrake = std::max(q.handbrake, d.handbrake);
  q.open = std::max(q.open, 1.0f - now);
  q.open_less += now > most;
  ProbeLine(bike, q);
}

void Pgr4WheelShowsGear(uint8_t* base, uint32_t shown, uint32_t vehicle) {
  if (!g_any.load(std::memory_order_acquire)) return;
  const bool bike = Be32(base, vehicle + 0x10) != 0;
  Drive d;
  if (Find(bike ? vehicle : Be32(base, vehicle + kControls), d, false) && d.neutral)
    rex::memory::store_and_swap<uint32_t>(base + shown + kShownGear, 0);
}
