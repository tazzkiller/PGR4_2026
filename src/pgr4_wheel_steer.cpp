// How far a wheel turns and how the front wheels follow it (30/12/2026, branch steering_wheel, docs/plan_volants.md; Tazz,
// of what PGR4-ReGPU's launcher offers for the wheels: « tu mets tout ce qu'il propose dans notre menu options »). The
// settings and their sums are its own (MIT, https://github.com/zer0ducksgiven/PGR4-ReGPU, 715ac0d0: src/input/wheel.cpp,
// SteerScale and LinearScale; src/hooks/steering_linear.cpp); each is what the game has always had until it is chosen.
//
// - The wheel's own way, in degrees, as its driver has it: the console's wheel turns 270, so on one that turns 900 the
//   steering is at its end 135 degrees from the middle. A bike and, with the linear steering, a car each have theirs.
// - The linear steering, ENHANCED's (Pgr4WheelLinear). The game has a curve between a wheel and the front wheels (sub_822E3DA8: the angle is the
//   largest one by the wheel's place to the power 1.75, three of its last steps ahead, and no farther than the tyres'
//   grip). Linear, it is the largest one by the wheel's place.
//
// A replay and a ghost are the player's commands played again through the same physics, set right every 45 steps
// (sub_824E76F0). They are kept with eight flags a step, seven of them the game's (sub_824E2660, read by sub_824E2A40): the
// eighth says the steering was linear, so that a race is played as it was driven whatever the setting is by then. The game
// without this has no use for it.
//
// In an online race the other players' games have the car steer by the curve, between two of its places. They are sent the
// place of the wheel that has it at the same angle.
#include "pgr4_wheel_steer.h"

#include "pgr4_wheel_drive.h"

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
#include <rex/hook.h>
#include <rex/logging.h>
#include <rex/ppc/context.h>
#include <rex/system/xmemory.h>

REXCVAR_DEFINE_INT32(pgr4_wheel_rotation, 0, "PGR4",
                     "How far the wheel turns from one end to the other, in degrees, as its own driver has it; the console's "
                     "wheel turns 270 (0: the whole of the wheel's way is the steering's, whatever it is)");
REXCVAR_DEFINE_BOOL(pgr4_wheel_linear, false, "PGR4",
                    "A car's front wheels turn as the wheel does (off: by the game's curve, no farther than the tyres' "
                    "grip); of its own only with pgr4_wheel_linear_with_enhanced off");
// Tazz (31/12/2026), who drove it: « on ne va plus proposer original ou linéaire, notre mode linéaire est top, donc il
// s'active dès qu'on passe en amélioré ».
REXCVAR_DEFINE_BOOL(pgr4_wheel_linear_with_enhanced, true, "PGR4",
                    "The steering goes with the force feedback: linear with ENHANCED, the game's with ORIGINAL, and has no "
                    "line in the options (off: pgr4_wheel_linear and its line)");
REXCVAR_DECLARE(bool, pgr4_wheel_ffb_enhanced);
REXCVAR_DEFINE_INT32(pgr4_wheel_car_rotation, 0, "PGR4",
                     "With the linear steering: how far the wheel turns for a car's whole steering, in degrees (0: the "
                     "whole of its way)");
REXCVAR_DEFINE_INT32(pgr4_wheel_bike_rotation, 0, "PGR4",
                     "How far the wheel turns for a bike's whole steering, in degrees (0: 270, as the console's wheel)");

bool Pgr4P2Probe();  // src/pgr4_profile.cpp: development, with a capture folder
using pgr4::wheel::Reach;

namespace {
using Clock = std::chrono::steady_clock;
constexpr uint32_t kPlaces = 0x82A90680 + 0x14, kPlaceBytes = 0x760, kStored = 0x424;  // src/pgr4_wheel.cpp's
constexpr uint32_t kPower = 0x82A82094, kInputScale = 0x82A820C8;  // the curve's (sub_822E3DA8): 1.75 and 1
constexpr uint32_t kKind = 0x10, kDriver = 0x14, kData = 0x324, kControls = 0x328;  // a car's
constexpr uint32_t kSteer = 0xC, kIsWheel = 0x14;                                   // its commands'
constexpr uint32_t kLargest = 0x124, kModel = 0x128;                                // its data's
constexpr uint8_t kLinearFlag = 0x80;

uint32_t Be32(const uint8_t* base, uint32_t a) { return rex::memory::load_and_swap<uint32_t>(base + a); }
float BeF(const uint8_t* base, uint32_t a) { return std::bit_cast<float>(Be32(base, a)); }
void Put32(uint8_t* base, uint32_t a, uint32_t v) { rex::memory::store_and_swap<uint32_t>(base + a, v); }

std::atomic<bool> g_bike[4];

// The commands steered the linear way, by their place in memory: from the player's hands (`direct`), or played again.
struct Linear {
  bool direct = false;
  uint32_t place = 0;
  uint32_t steps = 0;  // since they were last taken or played
};
std::mutex g_mutex;
std::unordered_map<uint32_t, Linear> g_linear;
std::atomic<bool> g_any{false};
thread_local uint32_t g_recording = 0;  // the commands sub_824E2EE8 keeps: it reads them back as they will be played

void Steered(uint32_t controls, bool linear, const Linear& how) {
  if (!linear && !g_any.load(std::memory_order_acquire)) return;
  std::lock_guard lock(g_mutex);
  if (linear) {
    g_linear[controls] = how;
  } else {
    g_linear.erase(controls);
  }
  g_any.store(!g_linear.empty(), std::memory_order_release);
}
bool IsLinear(uint32_t controls) {
  if (!g_any.load(std::memory_order_acquire)) return false;
  std::lock_guard lock(g_mutex);
  return g_linear.contains(controls);
}

// Development: what the front wheels were given, against the wheel and against what the game would have given them.
struct Probe {
  uint32_t car = 0, steps = 0, whole = 0, played = 0, undone = 0, flags = 0, flags_lost = 0, sent = 0, sent_unlike = 0;
  float written = 0, low = 1e9f, high = -1e9f, apart = 0, sent_off = 0;
  bool wrote = false;
  Clock::time_point said{};
};
std::mutex g_probe_mutex;
std::unordered_map<uint32_t, Probe> g_probes;  // by car

void ProbeLine(Probe& q) {
  const auto now = Clock::now();
  if (now - q.said < std::chrono::seconds(1)) return;
  std::string faults;
  if (q.undone) faults += fmt::format(" its angle changed by something else in {} steps;", q.undone);
  if (q.flags_lost) faults += fmt::format(" kept without its flag in {} steps;", q.flags_lost);
  if (q.sent_unlike) faults += fmt::format(" the game's own word not understood in {} sent;", q.sent_unlike);
  REXLOG_INFO("PGR4 wheel linear probe: car {:08X}: {} steps ({} with all the wheel's digits, {} played again), its front "
              "wheels at {:+.3f}..{:+.3f} of their largest angle, up to {:.3f} from the game's own; {} steps kept with the "
              "flag; {} sent to the others (within {:.4f}):{}",
              q.car, q.steps, q.whole, q.played, q.low, q.high, q.apart, q.flags, q.sent, q.sent_off,
              faults.empty() ? " OK" : " FAULT:" + faults);
  q = {.car = q.car, .written = q.written, .wrote = q.wrote, .said = now};
}
}  // namespace

bool Pgr4WheelLinear() {
  return REXCVAR_GET(pgr4_wheel_linear_with_enhanced) ? REXCVAR_GET(pgr4_wheel_ffb_enhanced) : REXCVAR_GET(pgr4_wheel_linear);
}

Pgr4Turn Pgr4WheelTurn(uint32_t place, bool racing) {
  const auto degrees = [](int32_t v) { return float(std::clamp(v, 0, 3600)); };
  const float whole = degrees(REXCVAR_GET(pgr4_wheel_rotation)), car = degrees(REXCVAR_GET(pgr4_wheel_car_rotation)),
              bike = degrees(REXCVAR_GET(pgr4_wheel_bike_rotation));
  const bool linear = Pgr4WheelLinear();
  Pgr4Turn out;
  out.reach.whole = whole > 0 ? whole : Reach::kConsole;
  out.reach.car = linear ? car : Reach::kConsole;
  out.reach.bike = bike > 0 ? bike : Reach::kConsole;
  out.scale = out.reach.whole / Reach::kConsole;
  if (!racing || place >= 4) return out;
  if (g_bike[place].load(std::memory_order_relaxed)) {
    out.scale = out.reach.whole / out.reach.bike;
  } else if (linear) {
    out.linear = true;
    out.scale = car > 0 ? out.reach.whole / car : 1.0f;
  }
  return out;
}

int16_t Pgr4WheelScaled(int16_t steering, float scale) {
  if (scale == 1.0f) return steering;
  return int16_t(std::clamp(std::lround(steering * scale), -32768L, 32767L));
}

void Pgr4WheelRides(uint32_t place, bool bike) {
  if (place >= 4 || g_bike[place].exchange(bike, std::memory_order_relaxed) == bike) return;
  REXLOG_INFO("PGR4 wheel: place {} drives a {} now: the steering goes {:.2f} times as far as the wheel", place + 1,
              bike ? "bike" : "car", Pgr4WheelTurn(place, true).scale);
}

void Pgr4WheelSteers(const uint8_t* base, uint32_t controls, uint32_t place) {
  Steered(controls, Pgr4WheelLinear() && base[controls + kIsWheel], {.direct = true, .place = place});
}

void Pgr4WheelSteersBefore(const uint8_t* base, uint32_t steering) {
  if (!g_any.load(std::memory_order_acquire) || !Pgr4P2Probe()) return;
  std::lock_guard lock(g_probe_mutex);
  const auto q = g_probes.find(Be32(base, steering));
  if (q == g_probes.end() || !q->second.wrote) return;
  q->second.undone += std::fabs(BeF(base, steering + 4) - q->second.written) > 1e-5f;
  q->second.wrote = false;
}

void Pgr4WheelSteersAfter(uint8_t* base, uint32_t steering) {
  if (!g_any.load(std::memory_order_acquire)) return;
  const uint32_t car = Be32(base, steering);
  if (!car || Be32(base, car + kKind) != 0) return;
  const uint32_t controls = Be32(base, car + kControls), data = Be32(base, car + kData);
  // The third kind of steering is none (sub_822E3DA8 leaves the angle as it is).
  if (!controls || !data || !base[controls + kIsWheel] || Be32(base, data + kModel) == 2) return;
  Linear how;
  {
    std::lock_guard lock(g_mutex);
    const auto at = g_linear.find(controls);
    if (at == g_linear.end()) return;
    // A second of the race without a word of them: another race's.
    if (++at->second.steps > 60) {
      g_linear.erase(at);
      g_any.store(!g_linear.empty(), std::memory_order_release);
      return;
    }
    how = at->second;
  }
  if (how.direct && Be32(base, car + kDriver) != 0) return;  // the game drives it by now
  const float largest = BeF(base, data + kLargest), command = BeF(base, controls + kSteer);
  if (!(largest > 0) || !(std::fabs(command) <= 1.001f)) return;
  // The game has the wheel as a byte each way, left positive, then as one as it keeps it for the replay: the same with all
  // its digits while the place still has it.
  float place = -command;
  bool whole = false;
  if (how.direct && how.place < 4) {
    const float stored = BeF(base, kPlaces + how.place * kPlaceBytes + kStored);
    whole = std::fabs(stored - place) <= 1.0f / 127 + 1.01f / 255;
    if (whole) place = stored;
  }
  const float angle = std::clamp(place, -1.0f, 1.0f) * largest, was = BeF(base, steering + 4);
  Put32(base, steering + 4, std::bit_cast<uint32_t>(angle));
  if (!Pgr4P2Probe()) return;
  std::lock_guard lock(g_probe_mutex);
  if (g_probes.size() > 32) g_probes.clear();
  Probe& q = g_probes[car];
  q.car = car;
  ++q.steps;
  q.whole += whole, q.played += !how.direct;
  q.low = std::min(q.low, angle / largest), q.high = std::max(q.high, angle / largest);
  q.apart = std::max(q.apart, std::fabs(angle - was) / largest);
  q.written = angle, q.wrote = true;
  ProbeLine(q);
}

// (the recording, a car, whether it is its first step): its commands kept, then read back from what is kept, so that the
// race goes on with what will be played. One the game drives is steered its way.
REX_EXTERN(__imp__sub_824E2EE8);
REX_HOOK_RAW(sub_824E2EE8) {
  const uint32_t car = ctx.r4.u32, controls = car ? Be32(base, car + kControls) : 0;
  if (controls && Be32(base, car + kDriver) != 0) Steered(controls, false, {});
  g_recording = controls;
  __imp__sub_824E2EE8(ctx, base);
  g_recording = 0;
}
// (the recording, a car's commands, ..., where the flags go).
REX_EXTERN(__imp__sub_824E2660);
REX_HOOK_RAW(sub_824E2660) {
  const uint32_t controls = ctx.r4.u32, flags = ctx.r9.u32;
  __imp__sub_824E2660(ctx, base);
  if (IsLinear(controls)) base[flags] |= kLinearFlag;
  Pgr4WheelKeeps(base, controls, flags);
}
// (the recording, a car's commands, ..., where the flags are).
REX_EXTERN(__imp__sub_824E2A40);
REX_HOOK_RAW(sub_824E2A40) {
  const uint32_t controls = ctx.r4.u32;
  const uint8_t flags = base[ctx.r9.u32];
  const bool linear = (flags & kLinearFlag) != 0, back = g_recording == controls;
  __imp__sub_824E2A40(ctx, base);
  Pgr4WheelPlays(base, controls, flags, back);
  if (!back) return Steered(controls, linear, {});
  if (!g_any.load(std::memory_order_acquire) || !Pgr4P2Probe()) return;
  const bool wanted = IsLinear(controls);
  std::lock_guard lock(g_probe_mutex);
  for (auto& [car, q] : g_probes)
    if (Be32(base, car + kControls) == controls) q.flags += linear, q.flags_lost += linear != wanted;
}

// A bike's: the same two, its commands at +0xC88 (sub_824E2768 keeps them, sub_824E2B60 has them back).
REX_EXTERN(__imp__sub_824E3068);
REX_HOOK_RAW(sub_824E3068) {
  const uint32_t bike = ctx.r4.u32;
  g_recording = bike + 0xC88;
  __imp__sub_824E3068(ctx, base);
  g_recording = 0;
}
REX_EXTERN(__imp__sub_824E2B60);
REX_HOOK_RAW(sub_824E2B60) {
  const uint32_t controls = ctx.r4.u32;
  __imp__sub_824E2B60(ctx, base);
  if (g_recording != controls) Pgr4WheelPlaysBike(controls - 0xC88);
}

// (a car, the word its player's commands are sent as): the steering is its bits 9 to 16, 254 the whole to the left (the
// double at 82002490; read back by sub_822DFCF0, a 127th each, less 1).
REX_EXTERN(__imp__sub_822DFB50);
REX_HOOK_RAW(sub_822DFB50) {
  const uint32_t car = ctx.r3.u32, word = ctx.r4.u32;
  __imp__sub_822DFB50(ctx, base);
  const uint32_t controls = car ? Be32(base, car + kControls) : 0;
  if (!controls || !IsLinear(controls)) return;
  const auto bits = [](float v) { return uint32_t(std::floor(double(v + 1.0f) * 254.0 * 0.5 + 0.5)) & 0xFF; };
  const float command = BeF(base, controls + kSteer), power = BeF(base, kPower), scale = BeF(base, kInputScale);
  const uint32_t own = Be32(base, word);
  const bool like = (own >> 9 & 0xFF) == bits(command);  // nothing touched where the word is not what it is taken for
  if (like && power > 0 && scale > 0) {
    const float curved = std::copysign(std::min(1.0f, std::pow(std::fabs(command) / scale, 1.0f / power)), command);
    Put32(base, word, (own & ~(0xFFu << 9)) | bits(curved) << 9);
  }
  if (!Pgr4P2Probe()) return;
  std::lock_guard lock(g_probe_mutex);
  const auto q = g_probes.find(car);
  if (q == g_probes.end()) return;
  ++q->second.sent, q->second.sent_unlike += !like;
  // What the others' curve makes of it, against the wheel.
  const double back = (Be32(base, word) >> 9 & 0xFF) / 127.0 - 1.0;
  q->second.sent_off = std::max(q->second.sent_off,
                                float(std::fabs(std::pow(std::fabs(back), double(power)) * scale - std::fabs(command))));
}
