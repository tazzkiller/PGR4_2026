// The force feedback made from the vehicle's handling: src/wheel_feel.h, where each number comes from.
#include "wheel_feel.h"

#include <cstring>
#include <initializer_list>

namespace pgr4::wheel {
namespace {
constexpr float kStep = 1.0f / 60.0f;  // the game's own (sub_822E52C0 gives it to the steering, 0x82002638)
constexpr float kPi = 3.1415927f;

// Where the game keeps them. A car's wheels are at its +0x4B0, 0x170 apart, the front ones first (sub_822E52C0); here from that
// place. A bike has the same body.
constexpr uint32_t kVelocity = 0x60, kSpin = 0x70, kYawRate = 0x74, kSide = 0x80, kUpward = 0x90, kPosition = 0xB0,
                   kSpeed = 0xC0;
constexpr uint32_t kGearbox = 0xA70, kData = 0x324, kRevLimit = 0x198;
constexpr uint32_t kWheels = 0x4B0, kWheelBytes = 0x170;
constexpr uint32_t kLoad = 0x34, kWheelPosition = 0x40, kLateral = 0x60, kTyreForce = 0x140;
constexpr uint32_t kAcross = 0x80, kAlong = 0x90, kMade = 0x150, kApart = 0x131;  // along the ground, as its law has them (sub_822E8810)
constexpr uint32_t kPastSlip = 0x30, kPast = 0x38, kSlipAcross = 0xE4, kSlipAlong = 0xEC;  // sub_822E6938, sub_822E8810
constexpr uint32_t kTurns = 0x3C, kRadius = 0x12C;  // rad/s; m (sub_822E63C0)
constexpr uint32_t kOnGround = 0xFC, kSurface = 0x114;
constexpr uint32_t kSuspension = 0x2C;  // how fast it moves, what the damper is given (sub_822E95C8), m/s
constexpr uint32_t kAngle = 0xA9C, kStraight = 0x160;  // the front wheels', right positive (sub_822E3DA8); the one they roll straight at
// What a wheel bears straight on at a steady speed (sub_822E2EB8): the car's middle along it, its mass, its speed forward; a
// wheel's place along it; the data's push of the air, at any speed and by its square; 9.81 m/s^2, 1 / 14000.
constexpr uint32_t kMiddleAlong = 0x418, kMass = 0x420, kForwardSpeed = 0x1D0, kWheelAlong = 8;
constexpr uint32_t kDownforceAlways = 0xB0, kDownforce = 0x94, kAirFriction = 0x88;
constexpr uint32_t kGravity = 0x8200263C, kAirScale = 0x82002658;
// Wheel.DrivingEffects.Feedback: CentreCoefficient, ScaleSprings, CentreSaturation, OscillationMagnitude, OscillationPeriod (ms).
constexpr uint32_t kCentreCoefficient = 0x82A924F8, kScaleSprings = 0x82A92490, kCentreSaturation = 0x82A92594,
                   kOscillation = 0x82A92734, kOscillationPeriod = 0x82A92768;
// ... CentreOffsetScale; the spring against it past the tyres' limit: EdgeCoefficient, EdgeSaturation, EdgeOffsetScale. The power
// and the scale of the game's curve between a wheel and the front wheels (sub_822E3DA8), as it has the two springs' places.
constexpr uint32_t kCentreOffset = 0x82A9252C, kEdgeCoefficient = 0x82A925C8, kEdgeSaturation = 0x82A92630, kEdgeOffset = 0x82A925FC;
constexpr uint32_t kCurvePower = 0x82A82094, kCurveScale = 0x82A820C8;
// ... .Physics: FeedbackSpeed, RoughGroundOscillationScale, RumbleStripOscillationScale, RumbleStripOscillationPeriod, a
// suspension's scale for each m/s, ChatterOscillationScale, ChatterOscillationPeriod.
constexpr uint32_t kFullSpeed = 0x82A81F28, kRoughScale = 0x82A81FF8, kStripScale = 0x82A81FC4, kStripPeriod = 0x82A8202C,
                   kSpringsScale = 0x82A82060, kChatterScale = 0x82A81F5C, kChatterPeriod = 0x82A81F90;
constexpr float kEachWheel = 0.25f, kEachDown = 0.5f;  // 0x82258A68, 0x82258A18 (sub_822E2880)
constexpr uint32_t kKnockScale = 0x82258A40, kKnockFall = 0x82A8183C, kStepCount = 0x82A17644;  // its knock for each N s; Rumble.CollisionFallOff
constexpr uint32_t kLetGo = 0x821B5D88;  // how many times its limit a tyre slips when it has wholly let go
constexpr uint32_t kCarKick = 0x338, kBikeKick = 0xDCC;  // in their pad's mixers (sub_822DEF08, sub_822F79D8)
constexpr uint32_t kCarAgain = 0x164, kCarVibration = 0x1FC;  // the data's powerCutFraction, engineVibrationScale
// A bike: its data, its gearbox's gear and flag; its wheels, 0x1E0 apart: which one (0: the front), its slips along and across over
// the whole step, on the ground; its data's scales, each by the front's or the rear's (sub_822FA910, sub_822FA8E0), and what its
// slip along adds to the speed (sub_822FBD08).
constexpr uint32_t kBikeData = 0xC80, kBikeRevLimit = 0x15C, kBikeAgain = 0x168, kBikeClutch = 0xC60, kBikeGear = 12, kBikeCut = 28;
constexpr uint32_t kBikeWheels = 0x890, kBikeWheelBytes = 0x1E0, kBikeWhich = 4, kBikeAlong = 0x180, kBikeAcross = 0x188,
                   kBikeDown = 0x1AC;
constexpr uint32_t kBikeAcrossScale = 0x1E4, kBikeAlongScale = 0x1E8, kBikeFrontScale = 0x200, kBikeRearScale = 0x204,
                   kBikeLeast = 0x22C;

// Published (src/wheel_feel.h): the tyre's own trail over the steering's; how far past its limit the front has nothing left.
constexpr float kTyreTrail = 22.5f / 28.0f, kNothingLeft = 1.5f;
// The ABS: how often a real one lets the wheel go, a second; the most of it, Tazz's.
constexpr float kAbsLeast = 2.0f, kAbsMost = 15.0f, kAbsTop = 0.75f;
constexpr float kShift = 0.5f;  // of a pad's motors for a change of gear: as strong as he has driven with

struct Vec {
  float x, y, z;
  Vec operator+(Vec o) const { return {x + o.x, y + o.y, z + o.z}; }
  Vec operator-(Vec o) const { return {x - o.x, y - o.y, z - o.z}; }
  float Dot(Vec o) const { return x * o.x + y * o.y + z * o.z; }
  Vec Cross(Vec o) const { return {y * o.z - z * o.y, z * o.x - x * o.z, x * o.y - y * o.x}; }
  float Length() const { return std::sqrt(Dot(*this)); }
};

// The game's memory, its high byte first.
struct Memory {
  const uint8_t* base;
  uint32_t U(uint32_t a) const {
    return uint32_t(base[a]) << 24 | uint32_t(base[a + 1]) << 16 | uint32_t(base[a + 2]) << 8 | base[a + 3];
  }
  float F(uint32_t a) const {
    const uint32_t v = U(a);
    float f;
    std::memcpy(&f, &v, 4);
    return std::isfinite(f) ? f : 0.0f;
  }
  Vec V(uint32_t a) const { return {F(a), F(a + 4), F(a + 8)}; }
};

// The game's own law for a tyre (TyreCurve), its numbers the car's, with what does not depend on its slip: the load, the grip
// of the tyre, of the ground and of the weather (Strength).
struct TyreLaw : TyreCurve {
  float grip = 0;  // of a front tyre on a dry road, over its load: the car's own scales
  explicit TyreLaw(const Memory& m, uint32_t data)
      : TyreCurve{m.U(data + 0x74), m.F(data + 0x54), m.F(data + 0x58), m.F(data + 0x40), m.F(data + 0x3C),
                  m.F(data + 0x60) * m.F(data + 0x5C), m.F(0x82258A54)},
        grip(m.F(data + 0x2C) * m.F(data + 0x4C) * m.F(data + 0x28) * m.F(data + 0x44)) {}
  // Of a front tyre, over its load: the car's own scales, then the ground's (sub_82301070, of wet, snow or the like: codes
  // 1, 2 and 15), else the weather's (sub_82301320), then the one of what lies on it (sub_82301268: by the speed).
  float Strength(const Memory& m, uint32_t car, uint32_t wheel) const {
    const float upright = m.V(wheel + 0x50).Dot(m.V(car + 0x360));
    float out = grip * upright;
    const uint32_t code = m.base[wheel + 0x114] & 0x1F, ground = code == 1 ? 1 : code == 2 ? 2 : code == 15 ? 3 : 0;
    if (ground) {
      out *= m.F(0x82A82848 + 36 * (12 * ground + 7));
    } else if (m.U(car + 0x14) != 1) {
      out *= m.F(0x82A8434C + 8 * m.U(car + 0x34));
    }
    const int32_t on_it = int32_t(m.U(wheel + 0x100));
    if (on_it != -1) {
      const uint32_t row = 0x82A83C88 + 24 * (12 * uint32_t(on_it) + 7);
      const float full = m.F(row + 16) * m.F(0x82003CB4), slow = m.F(row + 8);
      const float share = full > 0 ? std::min(std::fabs(m.F(car + 0x1D0)) / full, 1.0f) : 0.0f;
      out *= m.F(row + 12) * share + slow * (1 - share);
    }
    return out;
  }
  bool Known() const { return kind < 3 && peak > 0 && unit > 0 && grip > 0; }
};

// What the two front wheels bear straight on at a steady speed, N: the game's own (sub_822E2EB8), its two halves together; or
// at rest (`air` false). 0: not known.
float FrontReference(const Memory& m, uint32_t car, uint32_t data, bool air) {
  if (!data) return 0.0f;
  const float middle = m.F(car + kMiddleAlong), speed = m.F(car + kForwardSpeed);
  const float front = std::fabs(m.F(car + kWheels + kWheelAlong) - middle);
  const float rear = std::fabs(m.F(car + kWheels + 2 * kWheelBytes + kWheelAlong) - middle);
  if (!(front + rear > 0)) return 0.0f;
  const float push = air ? m.F(data + kDownforce) * m.F(data + kAirFriction) * speed * speed * m.F(kAirScale) : 0.0f;
  const float bears = m.F(car + kMass) * m.F(kGravity) * (rear / (front + rear)) * (1.0f + m.F(data + kDownforceAlways) + push);
  return std::isfinite(bears) ? std::max(bears, 0.0f) : 0.0f;
}

// The game's spring to the centre for a wheel, for the whole of its way: CentreCoefficient of 127, whole from FeedbackSpeed on
// (sub_822E2880, sub_823105F0); what it pulls at most.
float Driven(const Memory& m, float speed) {
  const float full = m.F(kFullSpeed);
  return full > 0 ? std::min(std::fabs(speed) / full, 1.0f) : 1.0f;
}
float CentreSpring(const Memory& m, float speed) {
  return float(int32_t(m.U(kCentreCoefficient))) / 127.0f * m.F(kScaleSprings) * Driven(m, speed);
}
float Saturation(const Memory& m) {
  const float most = float(int32_t(m.U(kCentreSaturation))) / 255.0f;
  return most > 0 && most <= 1 ? most : Layers::kMost;
}
// The place of a wheel for an angle of the front wheels: by the linear steering's largest one, or by the game's curve.
float PlaceOf(const Memory& m, float angle, float largest) {
  if (largest > 0) return angle / largest;
  const float power = m.F(kCurvePower), scale = m.F(kCurveScale);
  return power > 0 && scale > 0 ? std::copysign(std::pow(std::fabs(angle) / scale, 1.0f / power), angle) : 0.0f;
}
float Magnitude(const Memory& m) { return float(int32_t(m.U(kOscillation))) / 255.0f; }
// The menu's line for low speeds, then the one for all the others, from FeedbackSpeed on.
float Below(const Memory& m, float speed, float low, float gain) { return low + (gain - low) * Driven(m, speed); }
float Part(float v) { return std::isfinite(v) ? std::clamp(v, 0.0f, 1.0f) : 0.0f; }
// The engine near its limit and at it. `again`: of its limit, where the game lets it go again after a cut; `vibration`: of the
// motor, at the limit.
void Engine(Layers& out, float revolutions, float again, float vibration, const Gains& gains) {
  const float close = again < 1 ? std::clamp((out.revs - again) / (1.0f - again), 0.0f, 1.0f) : out.revs >= 1 ? 1.0f : 0.0f;
  out.hum = vibration * (out.limiter ? gains.limiter : close * gains.engine);
  out.hum_hz = revolutions / 120.0f;
  out.cut = vibration * gains.limiter;
}
bool AllFinite(std::initializer_list<float> values) {
  return std::all_of(values.begin(), values.end(), [](float v) { return std::isfinite(v); });
}
}  // namespace

float TyreCurve::Share(float s, float left) const {
  constexpr float kLeast = 0.01f, kMost = 0.99f, kPi = 3.1415927f;  // 0x82258A4C, 0x82002674, 0x82002B04
  if (kind == 2) {  // the "magic formula": its peak at `peak`, `left` of it far past
    if (s < kLeast) return 1 / peak;
    if (s > peak && left >= 1) return 1 / s;
    const float c = (kPi - std::asin(std::min(left, kMost))) * (2 / kPi);
    const float b = std::tan(kPi / (2 * c)) / peak;
    return std::sin(c * std::atan(b * s)) / s;
  }
  if (s <= peak) return kind == 1 ? s / (peak * peak) : 1 / peak;
  if (past <= 1) return left / s;
  const float lost = std::clamp((s - peak) / (past * peak - peak), 0.0f, 1.0f);
  return (lost * left + 1 - lost) / s;
}
// Of a tyre's pull at its limit, what is left past it.
static float LeftPast(float over) {
  const float past = (over - 1.0f) / (kNothingLeft - 1.0f);
  return past <= 0 ? 1.0f : std::max(1.0f - past * past, 0.0f);
}
float FrontPull::Trail(float over) const {
  const float left = LeftPast(over);
  return kTyreTrail * std::max(1.0f - over, 0.0f) + left + (kept - left) * let_go;
}
float FrontPull::Lost(float over) const { return (1.0f - LeftPast(over)) * (1.0f - let_go); }
float FrontPull::Back(float angle) const {
  const float away = (largest > 0 ? place + angle / largest : place) - centre, far = std::fabs(away);
  const float pull = std::min(spring * far, spring_most) - std::min(loose * std::max(far - edge, 0.0f), loose_most);
  return away > 0 ? -pull : pull;
}
// The wheels' own axes turned about the car's upward one, as the steering turns them: right for a steering to the right.
float FrontPull::Turned(float angle) const {
  const float c = std::cos(angle), s = std::sin(angle);
  float sum = 0, lost = 0;
  for (const Tyre& t : tyres) {
    if (t.force == 0) continue;
    const float across = curve.Slip(t.along[0] * c + t.along[1] * s, t.across[0] * c + t.across[1] * s);
    const float over = curve.Whole(across, t.slip_along, t.apart) / curve.peak;
    sum += t.force * curve.Of(across, t.slip_along, t.apart) * Trail(over);
    lost += kEachDown * Lost(over);
  }
  return lost > 0 ? sum * scale + lost * Back(angle) : sum * scale;
}

bool Layers::Finite() const {
  bool all = AllFinite({speed, aligning, steered, straight, centring, most, knock, tug, ground, ground_period, chatter, heavy, light,
                        kick[0], kick[1], bumps[0], bumps[1], abs, abs_period, hum, hum_hz, cut, revs, front.curve.peak,
                        front.curve.past, front.curve.falloff, front.curve.falloff_braked, front.curve.unit, front.curve.least,
                        front.let_go, front.kept, front.scale, front.steered, front.largest, front.spring, front.loose,
                        front.spring_most, front.loose_most, front.place, front.centre, front.edge});
  for (const FrontPull::Tyre& t : front.tyres)
    all &= AllFinite({t.along[0], t.along[1], t.across[0], t.across[1], t.force, t.slip_along});
  return all;
}

namespace {
// The side's share of a contact's impulse, N s: the largest since the last step.
void Aside(const uint8_t* base, uint32_t vehicle, const float (&push)[3], float& most) {
  const float aside = Vec{push[0], push[1], push[2]}.Dot(Memory{base}.V(vehicle + kSide));
  if (std::isfinite(aside) && std::fabs(aside) > std::fabs(most)) most = aside;
}
}  // namespace
void CarFeel::Knocked(const uint8_t* base, uint32_t car, const float (&push)[3]) { Aside(base, car, push, knocked_); }
void BikeFeel::Knocked(const uint8_t* base, uint32_t bike, const float (&push)[3]) { Aside(base, bike, push, knocked_); }
void CarFeel::Braked(float asked, float most) {
  if (!std::isfinite(asked) || !std::isfinite(most) || !(asked > 0)) return;
  asked_ += asked, over_ += std::clamp(asked - most, 0.0f, asked);
}

// What the game has for it may be any number, and what is made of some is none: such a step is left out, and nothing is
// kept of it.
Layers CarFeel::Step(const uint8_t* base, uint32_t car, const Given& given, bool player, const Gains& gains) {
  const CarFeel was = *this;
  Layers out = Made(base, car, given, player, gains);
  if (!(std::isfinite(knock_) && out.Finite())) *this = was, out = {}, out.sound = false;
  return out;
}

Layers CarFeel::Made(const uint8_t* base, uint32_t car, const Given& given, bool player, const Gains& gains) {
  const Memory m{base};
  const uint32_t data = m.U(car + kData), gearbox = car + kGearbox;
  Layers out;
  out.control = player, out.speed = m.F(car + kSpeed), out.most = Saturation(m);
  seen_ = {};
  seen_.straight = m.F(car + kStraight), seen_.angle = m.F(car + kAngle);
  seen_.reference = FrontReference(m, car, data, true), seen_.still = FrontReference(m, car, data, false);
  seen_.asked = asked_, seen_.kept = asked_ > 0 ? over_ / asked_ : 0.0f;
  asked_ = over_ = 0;

  // The knock, as it falls between two contacts: by CollisionFallOff at each pass of the mixer, two steps.
  seen_.push = knocked_ * m.F(kKnockScale);
  knock_ *= std::sqrt(std::clamp(m.F(kKnockFall), 0.0f, 1.0f));
  if (std::fabs(seen_.push) > std::fabs(knock_)) knock_ = seen_.push;
  knocked_ = 0;

  // The engine and the gears.
  gears_.Step(int8_t(m.base[gearbox + 30]));
  limiter_.Step(m.base[gearbox + 0x20] != 0, true, false);
  const float limit = data ? m.F(data + kRevLimit) : 0.0f, revolutions = std::fabs(m.F(gearbox)) / (2 * kPi) * 60;
  out.revs = limit > 0 ? revolutions / limit : 0.0f;
  out.limiter = limiter_.on, out.cuts = limiter_.cuts;
  out.shifts = gears_.shifts, out.shift_down = gears_.down;

  // The tyres. `share`, `front`, `rear` and the law against the game's own are the probe's.
  const TyreLaw law(m, data);
  seen_.known = data && law.Known();
  const Vec velocity = m.V(car + kVelocity), spin = m.V(car + kSpin), position = m.V(car + kPosition), up = m.V(car + kUpward);
  FrontPull front;
  front.curve = law;
  for (uint32_t k = 0; seen_.known && k < 4; ++k) {
    const uint32_t w = car + kWheels + k * kWheelBytes;
    const float past = m.base[w + kPast] ? m.F(w + kPastSlip) : 0.0f, slip_along = m.F(w + kSlipAlong);
    if (past > std::max(seen_.past_front, seen_.past_rear)) {
      const float whole = std::hypot(slip_along, m.F(w + kSlipAcross));
      seen_.along = whole > 0 ? std::fabs(slip_along) / whole : 0.0f;
    }
    (k < 2 ? seen_.past_front : seen_.past_rear) = std::max(k < 2 ? seen_.past_front : seen_.past_rear, past);
    if (k >= 2) {
      if (!m.base[w + kOnGround]) continue;
      const float over = std::fabs(m.F(w + kSlipAcross)) / law.peak, whole = m.F(kLetGo);
      seen_.rear = std::max(seen_.rear, over);
      if (whole > 1) front.let_go += 0.5f * std::clamp((over - 1.0f) / (whole - 1.0f), 0.0f, 1.0f);
      continue;
    }
    const float load = std::max(m.F(w + kLoad), 0.0f);
    seen_.load += load;
    if (load <= 0) continue;
    const Vec lateral = m.V(w + kAcross), forward = m.V(w + kAlong), axis = m.V(w + kLateral);
    const Vec contact = velocity + spin.Cross(m.V(w + kWheelPosition) - position);
    const float along = contact.Dot(forward), across = contact.Dot(lateral), slip = law.Slip(along, across);
    const bool apart = m.base[w + kApart] == 0;
    const float force = -law.Strength(m, car, w) * load * lateral.Dot(axis);  // against the slip
    front.tyres[k] = {{along, contact.Dot(up.Cross(forward))}, {across, contact.Dot(up.Cross(lateral))}, force, slip_along, apart};
    seen_.share = std::max(seen_.share, std::fabs(slip) / law.peak);
    seen_.front += 0.5f * slip / law.peak * lateral.Dot(axis);
    // Against the game's own of this step (+0x150): it adds the four parts of a step there, and more against a wall.
    const float here = force * law.Of(slip, slip_along, apart);
    seen_.slip_apart = std::max(seen_.slip_apart, std::fabs(slip - m.F(w + kSlipAcross)));
    seen_.law_apart = std::max(seen_.law_apart, std::fabs(m.V(w + kMade).Dot(axis) - here) / load);
    seen_.late = std::max(seen_.late, std::fabs(m.V(w + kTyreForce).Dot(axis) - here) / load);
  }

  seen_.let_go = front.let_go;
  if (!player) {
    out.centring = CentreSpring(m, out.speed) * gains.spring;
    return out;
  }

  // What pulls: CentreSaturation at the limit of both, under what they bear at rest (or straight on, the air's push left out of it);
  // past it, the game's springs.
  const float bears = gains.air ? seen_.still : seen_.reference;
  if (seen_.known && bears > 0) {
    const float gain = Below(m, out.speed, gains.spring, gains.aligning);
    front.scale = out.most / (law.grip * bears) * gain;
    front.kept = gains.oversteer;
    front.place = given.to_line ? std::clamp(PlaceOf(m, seen_.angle, given.largest), -1.0f, 1.0f) : given.steering;
    front.centre = m.F(kCentreOffset) * std::clamp(PlaceOf(m, seen_.straight, given.largest), -1.0f, 1.0f);
    front.edge = m.F(kEdgeOffset) * PlaceOf(m, law.peak * law.unit, given.largest);
    if (gains.back) {
      front.spring = CentreSpring(m, out.speed) * gain, front.spring_most = out.most * gain;
      front.loose = float(int32_t(m.U(kEdgeCoefficient))) / 127.0f * m.F(kScaleSprings) * Driven(m, out.speed) * gain;
      front.loose_most = float(int32_t(m.U(kEdgeSaturation))) / 255.0f * gain;
    }
    out.aligning = front.Turned(0);
    for (const FrontPull::Tyre& t : front.tyres)
      if (t.force != 0)
        seen_.lost += kEachDown * front.Lost(law.Whole(law.Slip(t.along[0], t.across[0]), t.slip_along, t.apart) / law.peak);
    seen_.back = seen_.lost * front.Back(0), seen_.off = front.place - front.centre;
    const float far = std::fabs(seen_.off);
    seen_.least = std::max(std::min(front.spring * far, front.spring_most) - front.loose * far, 0.0f);
  }
  out.steered = given.steering;
  if (given.largest > 0) {
    if (given.to_line) out.steered = std::clamp(seen_.angle / given.largest, -1.0f, 1.0f);
    out.straight = std::clamp(seen_.straight / given.largest, -1.0f, 1.0f);
    if (front.scale > 0) front.steered = out.steered, front.largest = given.largest, out.front = front;
  }

  // What pushes to a side.
  out.knock = std::clamp(knock_ * gains.impact, -1.0f, 1.0f);
  float tug = 0;
  for (uint32_t k = 0; k < 2; ++k) {
    const uint32_t w = car + kWheels + k * kWheelBytes;
    if (m.base[w + kOnGround]) tug += (k ? -1.0f : 1.0f) * m.F(w + kSuspension) * m.F(kSpringsScale) * kEachWheel;
  }
  out.tug = std::clamp(tug * Driven(m, m.F(car + kForwardSpeed)) * Magnitude(m) * gains.texture, -1.0f, 1.0f);

  // What vibrates, but for the ground and the contacts (src/pgr4_wheel_force.cpp adds them).
  out.kick[0] = out.kick[1] = Part(m.F(car + kCarKick)) * kShift * gains.shift;
  const float radius = m.F(car + kWheels + kRadius);
  if (seen_.kept > 0 && gains.abs > 0 && radius > 0) {
    out.abs = std::min(seen_.kept * gains.abs, kAbsTop);
    out.abs_period = 1.0f / std::clamp(std::fabs(m.F(car + kForwardSpeed)) / (2 * kPi * radius), kAbsLeast, kAbsMost);
  }
  if (data) Engine(out, revolutions, m.F(data + kCarAgain), Part(m.F(data + kCarVibration)) * kPadShare[1], gains);
  return out;
}

Layers BikeFeel::Step(const uint8_t* base, uint32_t bike, uint32_t gearbox, float rpm, const float (&suspensions)[2],
                      bool player, const Gains& gains) {
  const BikeFeel was = *this;
  const Memory m{base};
  const uint32_t data = m.U(bike + kBikeData);
  Layers out;
  out.bike = true, out.control = player, out.speed = m.F(bike + kSpeed), out.most = Saturation(m);

  const float limit = data ? m.F(data + kBikeRevLimit) : 0.0f, revolutions = std::isfinite(rpm) ? std::fabs(rpm) : 0.0f;
  out.revs = limit > 0 ? revolutions / limit : 0.0f;
  // Its flag goes up at a change of gear too: the limiter's cuts are those that begin at the limit, the gear held.
  const bool shifted = gears_.Step(int32_t(m.U(gearbox + kBikeGear)));
  limiter_.Step(m.base[gearbox + kBikeCut] != 0, out.revs >= 1.0f && !shifted, shifted);
  out.limiter = limiter_.on, out.cuts = limiter_.cuts;
  out.shifts = gears_.shifts, out.shift_down = gears_.down;

  // The knock, as a car's, by the game's own steps.
  const int32_t step = int32_t(m.U(kStepCount)), since = std::clamp(step - step_, 0, 60);
  step_ = step;
  knock_ *= std::pow(std::clamp(m.F(kKnockFall), 0.0f, 1.0f), 0.5f * float(since));
  if (const float push = knocked_ * m.F(kKnockScale); std::fabs(push) > std::fabs(knock_)) knock_ = push;
  knocked_ = 0;
  if (player) out.knock = std::clamp(knock_ * gains.impact, -1.0f, 1.0f);

  const float g = std::fabs(out.speed * m.F(bike + kYawRate)) / std::max(m.F(kGravity), 1.0f);
  out.centring = CentreSpring(m, out.speed) * std::hypot(1.0f, g) * (player ? Below(m, out.speed, gains.spring, 1.0f) : gains.spring);
  if (player && data) {
    // Of the pad's mixer (sub_822F79D8): the data's +0x2C4 keeps one of its sources alone, -1 all of them.
    const int32_t alone = int32_t(m.U(data + 0x2C4));
    const auto has = [&](int32_t source) { return alone == -1 || alone == source; };
    const auto on = [&](float (&motors)[2], float level, float fast) {  // one over another: a + b - ab
      const float parts[2] = {(1.0f - fast) * level, fast * level};
      for (int i = 0; i < 2; ++i) motors[i] += parts[i] - motors[i] * parts[i];
    };
    if (has(0))
      for (const float suspension : suspensions)
        on(out.bumps, Part((std::fabs(suspension) - m.F(data + 0x250)) * m.F(data + 0x254)), m.F(data + 0x258));
    if (has(5)) on(out.kick, Part(m.F(bike + kBikeKick) * m.F(data + 0x2A8)), m.F(data + 0x2A4));
    for (float& one : out.bumps) one *= gains.texture;
    for (float& one : out.kick) one *= kShift * gains.shift;
    if (has(2)) {
      const float level = Part(((1.0f - m.F(bike + kBikeClutch) * m.F(data + 0x274)) * out.revs - m.F(data + 0x268)) * m.F(data + 0x26C));
      const float fast = std::clamp(m.F(data + 0x270), 0.0f, 1.0f);
      Engine(out, revolutions, m.F(data + kBikeAgain), level * ((1.0f - fast) * kPadShare[0] + fast * kPadShare[1]), gains);
    }
  }
  if (!(out.Finite() && std::isfinite(knock_))) *this = was, out = {}, out.bike = true, out.sound = false;
  return out;
}

PuddleFeel PuddleFeel::Now(const uint8_t* base, uint32_t vehicle, bool bike) {
  const Memory m{base};
  PuddleFeel out;
  const auto part = [](float v) { return std::isfinite(v) ? std::clamp(v, 0.0f, 1.0f) : 0.0f; };
  if (bike) {
    // MotorbikeRumble: by each wheel on the ground, one over another (a + b - ab); +0x2C4 keeps a source alone, -1 all.
    const uint32_t data = m.U(vehicle + 0xC80);
    const int32_t alone = data ? int32_t(m.U(data + 0x2C4)) : 0;
    if (!data || (alone != -1 && alone != 3)) return out;
    const float speed = std::max(m.F(data + 0x27C) * m.V(vehicle + 0x1D0).Length(), 0.0f);
    for (uint32_t w = vehicle; w < vehicle + 2 * 0x1E0; w += 0x1E0) {
      const uint32_t on = m.U(w + 0xA38);
      if (!base[w + 0xA3C] || (on != 1 && on != 2)) continue;
      (on == 1 ? out.shallow : out.deep) = true;
      const float level = part(speed * m.F(data + (on == 1 ? 0x2AC : 0x2B4))), light = m.F(data + (on == 1 ? 0x2B0 : 0x2B8));
      const float slow = (1.0f - light) * level, fast = light * level;
      out.slow += slow - out.slow * slow, out.fast += fast - out.fast * fast;
    }
  } else {
    // Rumble.Puddles: Scale and Balance (the fast motor's share), whole from 10 m/s; one wheel is enough, the game does not
    // ask whether it is on the ground.
    const float speed = std::min(std::fabs(m.F(vehicle + 0x1D0)) * m.F(0x82258A20), 1.0f);
    for (uint32_t i = 0; i < 4; ++i) {
      const uint32_t on = m.U(vehicle + kWheels + i * kWheelBytes + 0x100);
      out.shallow |= on == 1, out.deep |= on == 2;
    }
    const auto add = [&](uint32_t scale, uint32_t balance) {
      const float level = m.F(scale) * speed, light = m.F(balance);
      out.slow += (1.0f - light) * level, out.fast += light * level;
    };
    if (out.shallow) add(0x82A81CF0, 0x82A81D24);
    if (out.deep) add(0x82A81D58, 0x82A81D8C);
  }
  out.slow = part(out.slow), out.fast = part(out.fast);
  return out;
}

namespace {
// A front tyre's chatter (sub_822E2880): its slip across over the car's +0x5C by its +0x54, from 0.75 of it, the most at 1, gone at 2.
float Grain(const Memory& m, uint32_t wheel, float limit) {
  if (!(limit > 0)) return 0.0f;
  const float slip = std::fabs(m.F(wheel + kSlipAcross) / limit);
  return (slip >= 1.0f ? std::max(2.0f - slip, 0.0f) * 0.5f : std::max(slip - 0.75f, 0.0f) * 2.0f) * m.F(kChatterScale);
}
float GrainLimit(const Memory& m, uint32_t car) {
  const uint32_t data = m.U(car + kData);
  return data ? m.F(data + 0x5C) * m.F(data + 0x54) : 0.0f;
}
}  // namespace

GroundFeel::Wave GroundFeel::Step(const uint8_t* base, uint32_t vehicle, bool bike, float springs) {
  const Memory m{base};
  constexpr float kSlower = 0.1f, kLeast = 0.01f;  // 0x82258A20, 0x82258A4C
  Wave out;
  float rough = 0, surface = 0, down = 0, moving = 0, grains[2] = {};  // the tyres in front, the ones behind
  const auto on = [&](uint32_t code) {
    if (code < 32) out.codes |= 1u << code;
    if (code == 1 || code == 2 || code == 15) rough += kEachWheel, surface += m.F(kRoughScale) * kEachWheel;
    if (code == 6) surface += m.F(kStripScale) * kEachWheel, ++out.kerbs;
  };
  // A tyre past its limit: as much as the game's chatter has at the limit, whole at twice it. `rim`: how fast its tread goes.
  const float whole = m.F(kChatterScale) * 0.5f;
  float speed, treads = 0;
  const auto past = [&](float over, float along, float rim) {
    if (over > out.over) out.over = over, out.along = along;
    if (over > 1) treads = std::max(treads, std::fabs(rim));
    return std::clamp(over - 1.0f, 0.0f, 1.0f) * whole;
  };
  if (bike) {
    const uint32_t data = m.U(vehicle + kBikeData);
    speed = -m.V(vehicle + 0x1D0).Dot(m.V(vehicle + 0x190));
    for (uint32_t i = 0; i < 2; ++i) {
      const uint32_t w = vehicle + kBikeWheels + i * kBikeWheelBytes;
      if (!m.base[w + kBikeDown]) continue;
      on(m.U(w + 0x1A4));
      down += kEachDown, ++out.down;
      // Its slips over its limit, as the game puts them to its own law (sub_822FC5E8).
      const float scale = data ? m.F(data + (m.U(w + kBikeWhich) == 0 ? kBikeFrontScale : kBikeRearScale)) : 0.0f;
      const float across_by = data ? m.F(data + kBikeAcrossScale) * scale : 0.0f, along_by = data ? m.F(data + kBikeAlongScale) * scale : 0.0f;
      if (!(across_by > 0) || !(along_by > 0)) continue;
      const float slip = m.F(w + kBikeAlong), along = slip / along_by, over = std::hypot(along, m.F(w + kBikeAcross) / across_by);
      grains[i] = past(over > 1 ? over : 0.0f, over > 0 ? std::fabs(along) / over : 0.0f, std::fabs(speed) + slip * (std::fabs(speed) + m.F(data + kBikeLeast)));
    }
  } else {
    speed = m.F(vehicle + kForwardSpeed);
    const float limit = GrainLimit(m, vehicle);
    for (uint32_t i = 0; i < 4; ++i) {
      const uint32_t w = vehicle + kWheels + i * kWheelBytes;
      on(m.base[w + kSurface] & 0x1F);
      const bool here = m.base[w + kOnGround] != 0;
      if (i < 2 && here) down += kEachDown, ++out.down;
      const float fast = std::fabs(m.F(w + kSuspension));
      moving += fast * m.F(kSpringsScale) * kEachWheel * springs, out.fastest = std::max(out.fastest, fast);
      if (!here) continue;
      const float along = std::fabs(m.F(w + kSlipAlong)), all = std::hypot(along, m.F(w + kSlipAcross));
      const float slides = past(m.base[w + kPast] ? m.F(w + kPastSlip) : 0.0f, all > 0 ? along / all : 0.0f, m.F(w + kTurns) * m.F(w + kRadius));
      grains[i / 2] += std::min((i < 2 ? Grain(m, w, limit) : 0.0f) + slides, whole);
    }
  }
  surface += moving;
  const float grain = std::max(grains[0], grains[1]);
  if (surface + grain <= 0 || down <= 0) return out;
  // On rough ground its pace is drawn again at each of the game's frames, two steps on the console.
  const int32_t frame = int32_t(m.U(0x82A17644)) >> 1;
  if (frame != drawn_at_) {
    drawn_at_ = frame;
    random_ ^= random_ << 13, random_ ^= random_ >> 17, random_ ^= random_ << 5;
    drawn_ = float(random_ >> 17) / 32767.0f;  // sub_822E2038(1): 15 bits, 0 to 1
  }
  rough = std::clamp(rough, 0.0f, 1.0f);
  const float uneven = std::clamp(rough + moving, 0.0f, 1.0f);  // the suspensions are rough ground too, for the pace
  // The faster, the shorter: the ground's part by the vehicle's speed, the tyres' by their tread's where one spins.
  const float tread = std::max(treads, std::fabs(speed));
  const float share = (drawn_ + kEachWheel) * uneven +
                      (m.F(kStripPeriod) * surface / std::fabs(speed * kSlower + 1.0f) + m.F(kChatterPeriod) * grain / (tread * kSlower + 1.0f)) /
                          (surface + grain + kLeast) * (1.0f - uneven);
  out.period = share * float(int32_t(m.U(kOscillationPeriod))) / 1000.0f;
  out.level = std::clamp(surface * down * Driven(m, speed) * Magnitude(m), 0.0f, 1.0f);
  out.chatter = std::clamp(grain * down * Driven(m, tread) * Magnitude(m), 0.0f, 1.0f);
  if (!std::isfinite(out.period) || !(out.period > 0)) out.level = out.chatter = out.period = 0;
  if (surface > 0) out.rough = out.level * (m.F(kRoughScale) * rough / surface), out.springs = out.level * (moving / surface);
  return out;
}

float GroundFeel::Whole(const uint8_t* base, uint32_t car) {
  const Memory m{base};
  const float limit = GrainLimit(m, car);
  float all = Grain(m, car + kWheels, limit) + Grain(m, car + kWheels + kWheelBytes, limit), down = 0;
  for (uint32_t i = 0; i < 4; ++i) {
    const uint32_t w = car + kWheels + i * kWheelBytes, code = m.base[w + kSurface] & 0x1F;
    if (code == 1 || code == 2 || code == 15) all += m.F(kRoughScale) * kEachWheel;
    if (code == 6) all += m.F(kStripScale) * kEachWheel;
    all += std::fabs(m.F(w + kSuspension)) * m.F(kSpringsScale) * kEachWheel;
    if (i < 2 && m.base[w + kOnGround]) down += kEachDown;
  }
  return all * down * Driven(m, m.F(car + kForwardSpeed)) + m.F(car + 0x334);
}

// The sound's (audio/Collision.dat): Scrape_RumbleVolume, by the force (BikeScrape_RumbleVolume is the same);
// WorldScrapeEnvelope, by the time since the last contact; ScrapeSpeedTurnoff, by the speed; the mix's own 1.5
// (WorldSurroundMixer); its wave's most, -1.75 dB (CollisionBank.baf, Scrape_Rumble). Over the game's limit for a sound
// (FilterLimiter, 0.5), as every sound a pad's motors have (src/pgr4_haptics.cpp).
// A body touches at several points in a step, and the sound has the last one's force, often none on a bike: here the most.
void RubFeel::Touch(float force, float speed, int32_t step) {
  if (!std::isfinite(force) || !std::isfinite(speed)) return;
  if (!any_ || step != step_ || force > force_) force_ = force, speed_ = speed;
  any_ = true, step_ = step;
}
float RubFeel::Level(int32_t step) const {
  if (!any_ || step < step_) return 0.0f;
  struct Point {
    float x, y;
  };
  const auto at = [](float x, std::initializer_list<Point> line) {
    const Point* was = line.begin();
    if (x <= was->x) return was->y;
    for (const Point* p = was + 1; p != line.end(); was = p++)
      if (x <= p->x) return was->y + (p->y - was->y) * (x - was->x) / (p->x - was->x);
    return was->y;
  };
  const float volume = at(force_, {{0, 0}, {7, 0.05f}, {20, 0.1f}, {100, 0.45f}, {300, 0.75f}});
  const float envelope = at(float(step - step_) * kStep, {{0, 0.45f}, {0.1f, 0.45f}, {0.4f, 0}});
  const float moving = at(std::fabs(speed_), {{0, 0}, {0.07f, 0}, {0.15f, 1.5f}});
  constexpr float kMix = 1.5f, kWave = 0.8175f, kLimit = 0.5f;
  return std::min(volume * envelope * moving * kMix * kWave / kLimit, 1.0f);
}

namespace {
// Chalmers, over their motor's 8 N m: what holds the wheel back, for each km/h from the first on, no more from the second; how it
// goes with the place, by the square of the radians; the end of the steering, rad, and what damps it.
constexpr float kDampPerKmh = 12.5f / 8000.0f, kDampFrom = 40.0f, kDampTo = 120.0f, kDampPlace = 0.2f;
constexpr float kStopWidth = 0.2617f, kStopDamping = 700.0f / 8000.0f;
// Ours: a step's length for what a step changes, half of it for the wheel's own speed, as long as a stale step for the whole.
constexpr float kEase = kStep, kSpeedEase = 0.5f * kStep, kFade = float(MotorFeel::kStaleSeconds);
constexpr float kRadiansPerDegree = kPi / 180.0f;

// What pulls, from `most` on, comes nearer the whole of the motor and never to it.
float Limited(float v, float most) {
  const float room = 1.0f - most, past = std::fabs(v) - most;
  if (past <= 0) return v;
  return std::copysign(room > 0 ? most + room * std::tanh(past / room) : 1.0f, v);
}
float Wave(float phase) { return std::sin(phase * 2 * kPi); }
void Turn(float& phase, float turns) { phase = std::fmod(phase + turns, 1.0f); }
}  // namespace

float MotorFeel::Level(const Layers& p, bool fresh, bool live, float place, float strength, float dt, const Gains& gains,
                       const Reach& reach) {
  if (!(dt > 0)) return 0.0f;
  const float eased = std::min(1.0f, dt / kEase);
  const auto ease = [&](float& v, float to) { v += (to - v) * eased; };
  fade_ = std::clamp(fade_ + (live && fresh ? dt : -dt) / kFade, 0.0f, 1.0f);
  // The wheel from its middle to its end, and the steering, in radians.
  const float own = p.bike ? reach.bike : reach.car, half = reach.whole * 0.5f * kRadiansPerDegree;
  const float ends = own > 0 ? own * 0.5f * kRadiansPerDegree : half;
  if (place_known_) turning_ += ((place - place_) * half / dt - turning_) * std::min(1.0f, dt / kSpeedEase);
  place_ = place, place_known_ = true;
  const float steering = std::clamp(place * half / ends, -1.0f, 1.0f);
  const bool on = p.control && fresh;

  // The tyres' pull for where the wheel is now. What a step changes of it, the wheel left where it is, is eased; what the wheel's
  // own way changes is not.
  const FrontPull front = on ? p.front : FrontPull();
  const float held = on ? p.aligning : 0.0f;
  const auto pull = [&](const FrontPull& f, float without) { return f.largest > 0 ? f.At(steering) : without; };
  const float direct = pull(front, held);
  if (held != held_ || !(front == front_)) eased_ += pull(front_, held_) - direct, front_ = front, held_ = held;
  eased_ -= eased_ * eased;

  Parts out;
  out.turning = turning_;
  out.tyres = direct + eased_, out.turned = direct - held, out.ahead = front.largest > 0 ? steering - front.steered : 0.0f;
  ease(centring_, fresh ? p.centring : 0.0f);
  out.spring = -std::copysign(std::min(centring_ * std::fabs(steering), p.most), steering);
  const float away = place * half - p.straight * ends;
  if (fresh)
    out.damping = -kDampPerKmh * (std::clamp(p.speed * 3.6f, kDampFrom, kDampTo) - kDampFrom) * std::exp(-kDampPlace * away * away) *
                  turning_ * gains.damping;
  out.pulls = out.tyres + out.spring + out.damping;

  // What pushes to a side.
  ease(push_, on ? p.knock + p.tug : 0.0f);
  out.push = push_;

  // What vibrates: the ground, the engine and its cuts, a pad's motors, the ABS.
  ease(ground_, on ? p.ground : 0.0f);
  if (p.ground_period > 0) Turn(ground_phase_, dt / p.ground_period);
  out.ground = Wave(ground_phase_) * ground_;
  ease(hum_, on ? p.hum : 0.0f);
  Turn(hum_phase_, dt * p.hum_hz);
  out.hum = Wave(hum_phase_) * hum_;
  if (p.cuts > cuts_seen_ && on) cut_time_ = 0, cut_sign_ = -cut_sign_;
  cuts_seen_ = p.cuts;
  if (cut_time_ < kStep && on) out.cut = cut_sign_ * p.cut;
  cut_time_ = std::min(cut_time_ + dt, 1.0f);
  Turn(pad_phase_, dt / kPadWave);
  for (int i = 0; i < 2; ++i) {
    ease(contact_[i], on ? (i ? p.light : p.heavy) : 0.0f);
    ease(kick_[i], on ? p.kick[i] : 0.0f);
    ease(bumps_[i], on ? p.bumps[i] : 0.0f);
    // Together as the game has them on a pad's motor, no more than the whole of it: a car's added, a bike's one over another
    // (a + b - ab). One alone past it by its own gain stays as it is.
    const float parts[3] = {contact_[i], kick_[i], bumps_[i]};
    float sum = 0, together = 0, largest = 0;
    for (const float one : parts) {
      sum += one, largest = std::max(largest, one);
      together += p.bike ? one * std::max(0.0f, 1.0f - together) : one;
    }
    const float wave = sum > 0 ? Wave(pad_phase_) * kPadShare[i] * std::max(std::min(together, 1.0f), largest) / sum : 0.0f;
    out.contact += wave * parts[0], out.kick += wave * parts[1], out.bumps += wave * parts[2];
  }
  out.pads = out.contact + out.kick + out.bumps;
  ease(abs_, on ? p.abs : 0.0f);
  if (p.abs_period > 0) Turn(abs_phase_, dt / p.abs_period);
  out.abs = Wave(abs_phase_) * abs_ * kPadShare[0];

  // The strength, then what the motor has.
  const float asked = out.pulls * strength, limited = Limited(asked, p.most);
  out.shakes = (out.push + out.ground + out.hum + out.cut + out.pads + out.abs) * strength;
  const float total = std::clamp(limited + out.shakes, -1.0f, 1.0f);
  out.kept = total - limited, out.lost = asked - limited, out.over = limited + out.shakes - total;

  // Where the steering ends, when the wheel turns further. Beside the strength.
  if (const float past = std::fabs(place) * half - ends; fresh && own > 0 && past > 0) {
    const float deep = std::min(past / kStopWidth, 1.0f);
    const float damps = kStopDamping * std::tanh(2 * past) * turning_ * turning_;
    out.stop = std::clamp(-std::copysign(deep * deep, place) - std::copysign(damps, turning_), -1.0f, 1.0f) * gains.stop;
  }
  out.fade = fade_;
  const float force = std::clamp((total + out.stop) * fade_, -1.0f, 1.0f);
  parts_ = out;
  if (std::isfinite(force)) return force;
  *this = {};
  parts_.none = true;
  return 0.0f;
}
}  // namespace pgr4::wheel
