// The motor of a racing wheel, through DirectInput: src/wheel_force.h.
#include "wheel_force.h"

namespace pgr4::wheel {
namespace {
constexpr const char* kForceNames[] = {"none", "oscillation", "spring", "friction", "constant"};
constexpr DWORD kObject = 0x00FFFFFF;  // a control's kind and instance, without its attributes
constexpr int kMade = kForces;         // the effect made here, after the game's

// The device is no longer ours: another program's, unplugged, asleep.
bool IsLost(HRESULT hr) {
  return hr == DIERR_INPUTLOST || hr == DIERR_NOTACQUIRED || hr == DIERR_NOTEXCLUSIVEACQUIRED;
}
const GUID& GuidOf(Force::Kind kind) {
  return kind == Force::kSine       ? GUID_Sine
         : kind == Force::kSpring   ? GUID_Spring
         : kind == Force::kConstant ? GUID_ConstantForce
                                    : GUID_Friction;
}
// DirectInput's own description of it. A single axis: its direction is 0 (Microsoft's FFConst sample).
struct Described {
  DICONDITION condition = {};
  DIPERIODIC wave = {};
  DICONSTANTFORCE constant = {};
  DWORD axis = 0;
  LONG direction = 0;
  DIEFFECT effect = {};
  Described(const Force& f, DWORD motor) : axis(motor) {
    condition = {f.centre, f.right, f.left, DWORD(f.right_most), DWORD(f.left_most), f.dead};
    wave = {DWORD(f.height), 0, 0, DWORD(f.period)};
    constant = {f.height};
    effect.dwSize = sizeof(effect);
    effect.dwFlags = DIEFF_CARTESIAN | DIEFF_OBJECTIDS;
    effect.dwDuration = INFINITE;
    effect.dwGain = DWORD(f.gain);
    effect.dwTriggerButton = DIEB_NOTRIGGER;
    effect.cAxes = 1;
    effect.rgdwAxes = &axis;
    effect.rglDirection = &direction;
    const auto of_kind = [&](auto& values) {
      effect.cbTypeSpecificParams = sizeof(values);
      effect.lpvTypeSpecificParams = &values;
    };
    if (f.kind == Force::kSine) {
      of_kind(wave);
    } else if (f.kind == Force::kConstant) {
      of_kind(constant);
    } else {
      of_kind(condition);
    }
  }
  Described(const Described&) = delete;
};
bool SameValues(Force a, Force b) {
  a.running = b.running = false;
  return a == b;
}
}  // namespace

Force Scaled(const Force& f, double strength, bool reversed) {
  Force out = f;
  const double share = std::clamp(strength, 0.0, 2.0);
  for (int32_t* const v : {&out.right, &out.left, &out.right_most, &out.left_most, &out.height})
    *v = std::clamp(int32_t(std::lround(*v * share)), -DI_FFNOMINALMAX, DI_FFNOMINALMAX);
  if (reversed) {
    out.centre = -out.centre;
    std::swap(out.right, out.left);
    std::swap(out.right_most, out.left_most);
  }
  return out;
}

void Forces::Seen::Felt::Add(const Felt& o) {
  if (o.passes) {
    low = passes ? std::min(low, o.low) : o.low;
    high = passes ? std::max(high, o.high) : o.high;
    for (float MotorFeel::Parts::* const one :
         {&MotorFeel::Parts::tyres, &MotorFeel::Parts::spring, &MotorFeel::Parts::damping, &MotorFeel::Parts::pulls,
          &MotorFeel::Parts::push, &MotorFeel::Parts::ground, &MotorFeel::Parts::pads, &MotorFeel::Parts::contact,
          &MotorFeel::Parts::kick, &MotorFeel::Parts::bumps, &MotorFeel::Parts::abs, &MotorFeel::Parts::hum,
          &MotorFeel::Parts::cut, &MotorFeel::Parts::shakes, &MotorFeel::Parts::lost, &MotorFeel::Parts::over,
          &MotorFeel::Parts::stop, &MotorFeel::Parts::ahead, &MotorFeel::Parts::turned, &MotorFeel::Parts::turning,
          &MotorFeel::Parts::fade})
      if (std::fabs(o.most.*one) > std::fabs(most.*one)) most.*one = o.most.*one;
    asked += o.asked, kept += o.kept, none += o.none;
    place_low = std::min(place_low, o.place_low), place_high = std::max(place_high, o.place_high);
  }
  passes += o.passes, steps += o.steps, stale += o.stale;
  pass_max_ms = std::max(pass_max_ms, o.pass_max_ms), gap_max_ms = std::max(gap_max_ms, o.gap_max_ms);
  answer += o.answer, answers += o.answers, swings += o.swings, shaken += o.shaken, bent += o.bent, cut += o.cut;
}

// On the thread's own.
struct Forces::Motor {
  struct Effect {
    IDirectInputEffect* effect = nullptr;
    Force has;  // as the wheel was last told
    Force::Kind refused = Force::kNone;
    Clock::time_point at{};
  };
  WheelPtr wheel;
  IDirectInput8W* input = nullptr;
  IDirectInputDevice8W* device = nullptr;
  DWORD axis = 0;
  bool open = false, without = false, taken = false;
  std::array<Effect, kForces + 1> effects;  // the game's, then the one made here
  MotorFeel feel;
  Clock::time_point feel_at{};  // its last pass; none: it begins
  float swing = 0, shake = 0;  // the last pull, the last force past half the motor
  float turned = 0;            // the wheel's speed a pass before
  Seen::Felt felt;
  Clock::time_point tried{};
  std::string said, missing;
  uint32_t changes = 0, restarts = 0, failures = 0, takes = 0, given_back = 0;

  // All of them are to be made again.
  void Forget() {
    for (Effect& e : effects) {
      if (e.effect) e.effect->Release();
      e.effect = nullptr;
      e.has = {};
    }
  }
  void Close() {
    Forget();
    if (device) {
      device->Unacquire();
      device->Release();
    }
    if (input) input->Release();
    *this = Motor();
  }
};

void Forces::Give(int place, const Order& order) {
  if (place < 0 || place >= kPlaces) return;
  const size_t p = size_t(place);
  bool wake = false;
  {
    std::lock_guard lock(mutex_);
    if (!started_) {
      if (!order.wheel || stop_) return;
      wake_ = CreateEventW(nullptr, FALSE, FALSE, nullptr);
      ended_ = CreateEventW(nullptr, TRUE, FALSE, nullptr);
      if (!wake_ || !ended_) return;
      started_ = true;
      std::thread(&Forces::Thread, this).detach();  // End waits for it
    }
    Order& has = orders_[p];
    const auto now = Clock::now();
    said_at_[p] = now;
    wake = !(has == order);
    if (wake) {
      if (changed_at_[p] == Clock::time_point{}) changed_at_[p] = now;
      ++seen_[p].orders;
      has = order;
    }
  }
  if (wake) SetEvent(wake_);
}

void Forces::Feel(int place, const Layers& layers) {
  if (place < 0 || place >= kPlaces) return;
  std::lock_guard lock(mutex_);
  layers_[size_t(place)] = layers;
  stepped_at_[size_t(place)] = Clock::now();
  ++seen_[size_t(place)].feel.steps;
}

Forces::State Forces::Of(int place) const {
  std::lock_guard lock(mutex_);
  return place < 0 || place >= kPlaces ? State::kNone : seen_[size_t(place)].state;
}

Forces::Seen Forces::Look(int place) {
  std::lock_guard lock(mutex_);
  Seen& s = seen_[size_t(place)];
  const Seen out = s;
  s.orders = s.changes = s.restarts = s.failures = s.takes = s.given_back = 0;
  s.late_max_ms = 0.0;
  s.feel = {};
  return out;
}

void Forces::End(uint32_t wait_ms) {
  {
    std::lock_guard lock(mutex_);
    stop_ = true;
    if (!started_) return;
  }
  SetEvent(wake_);
  if (WaitForSingleObject(ended_, wait_ms) != WAIT_OBJECT_0)
    Say(true, "PGR4 wheel forces: the wheel's driver does not answer after {} ms: left behind", wait_ms);
}

// The device again, for its motor. Its axis: the one that steers if it has the motor, else the wheel's first that has
// (one has a second axis called X, which its driver refuses: the MOZA R9).
void Forces::Open(Motor& m, const Order& order) {
  m.wheel = order.wheel;
  m.open = true;
  m.without = true;  // until all of this is done
  const Wheel& w = *order.wheel;
  DWORD steering = 0;
  {
    std::lock_guard lock(w.mutex);
    const Wheel::Bound& b = w.bound[kSteering];
    if (b.kind == Source::kAxis && !b.device)
      for (const Control& a : w.axes)
        if (a.offset == b.offset) steering = a.type & kObject;
  }
  for (const Control& a : w.axes)
    if (a.type & DIDFT_FFACTUATOR && (!m.axis || (a.type & kObject) == steering)) m.axis = a.type & kObject;
  const auto failed = [&](const char* what, HRESULT hr) {
    Say(true, "PGR4 wheel forces: \"{}\": no force feedback: {} ({:08X})", w.name, what, uint32_t(hr));
  };
  if (!m.axis) {
    Say(false, "PGR4 wheel forces: \"{}\" has no motor on any axis: no force feedback", w.name);
    return;
  }
  HRESULT hr = DirectInput8Create(GetModuleHandleW(nullptr), DIRECTINPUT_VERSION, IID_IDirectInput8W,
                                  reinterpret_cast<void**>(&m.input), nullptr);
  if (FAILED(hr)) return failed("DirectInput", hr);
  hr = m.input->CreateDevice(w.instance, &m.device, nullptr);
  if (FAILED(hr)) return failed("the device", hr);
  DIDEVCAPS caps = {};
  caps.dwSize = sizeof(caps);
  hr = m.device->GetCapabilities(&caps);
  if (FAILED(hr) || !(caps.dwFlags & DIDC_FORCEFEEDBACK)) return failed("its driver has none", hr);
  DIOBJECTDATAFORMAT axis = {nullptr, 0, m.axis, 0};
  DIDATAFORMAT format = {sizeof(format), sizeof(axis), DIDF_ABSAXIS, sizeof(LONG), 1, &axis};
  hr = m.device->SetDataFormat(&format);
  if (FAILED(hr)) return failed("its data", hr);
  hr = m.device->SetCooperativeLevel(order.window, DISCL_BACKGROUND | DISCL_EXCLUSIVE);
  if (FAILED(hr)) return failed("its use alone", hr);
  // The wheel's own centring spring would add to the game's.
  DIPROPDWORD number = {};
  number.diph = {sizeof(number), sizeof(DIPROPHEADER), 0, DIPH_DEVICE};
  number.dwData = DIPROPAUTOCENTER_OFF;
  const HRESULT centring = m.device->SetProperty(DIPROP_AUTOCENTER, &number.diph);
  Say(false, "PGR4 wheel forces: \"{}\": its motor is on the axis {:X}{}, driver {:08X}, its own centring {} ({:08X})",
      w.name, m.axis, m.axis == steering ? ", the steering's" : ", NOT the steering's", caps.dwFFDriverVersion,
      SUCCEEDED(centring) ? "off" : "left as it is", uint32_t(centring));
  m.without = false;
}

// Once a second at most while another program has it.
bool Forces::Take(Motor& m) {
  const auto now = Clock::now();
  if (m.tried != Clock::time_point{} && now - m.tried < kAgain) return false;
  m.tried = now;
  const HRESULT hr = m.device->Acquire();
  if (FAILED(hr)) {
    const std::string text = std::format("PGR4 wheel forces: \"{}\": its motor is not to be had ({:08X}){}", m.wheel->name,
                                         uint32_t(hr), hr == DIERR_OTHERAPPHASPRIO ? ": another program has it" : "");
    if (text != m.said) Say(true, "{}", text);
    m.said = text;
    return false;
  }
  // As SDL begins: nothing left on it by anyone, the motor on.
  const HRESULT reset = m.device->SendForceFeedbackCommand(DISFFC_RESET);
  const HRESULT on = m.device->SendForceFeedbackCommand(DISFFC_SETACTUATORSON);
  const std::string text = std::format("PGR4 wheel forces: \"{}\": its motor is ours (emptied {:08X}, on {:08X})",
                                       m.wheel->name, uint32_t(reset), uint32_t(on));
  if (text != m.said) Say(false, "{}", text);
  m.said = text;
  m.taken = true;
  m.tried = {};
  ++m.takes;
  m.Forget();
  return true;
}

void Forces::GiveBack(Motor& m, const char* why) {
  if (!m.taken) return;
  for (Motor::Effect& e : m.effects) {
    if (e.effect && e.has.running) e.effect->Stop();
    e.has.running = false;
  }
  m.feel_at = {};
  m.device->SendForceFeedbackCommand(DISFFC_STOPALL);
  m.device->Unacquire();
  m.taken = false;
  m.tried = {};
  ++m.given_back;
  const std::string text = std::format("PGR4 wheel forces: \"{}\": its motor is let go: {}", m.wheel->name, why);
  if (text != m.said) Say(false, "{}", text);
  m.said = text;
}

// Whether the device is lost: the rest waits.
bool Forces::Failed(Motor& m, HRESULT hr, const char* what, int effect) {
  // Kept by DirectInput but not sent, for want of the device: lost, unless it is still ours (S_FALSE).
  const bool kept_only = hr == DI_DOWNLOADSKIPPED && m.device->Acquire() != S_FALSE;
  if (SUCCEEDED(hr) && !kept_only) {
    m.restarts += hr == DI_EFFECTRESTARTED || hr == DI_TRUNCATEDANDRESTARTED;
    return false;
  }
  const bool lost = kept_only || IsLost(hr);
  m.failures += !lost;
  const std::string text = std::format("PGR4 wheel forces: \"{}\": effect {} not {} ({:08X}){}", m.wheel->name, effect + 1,
                                       what, uint32_t(hr), lost ? ": the motor is to be taken again" : "");
  if (text != m.said) Say(true, "{}", text);
  m.said = text;
  if (lost) {
    m.taken = false;
    m.feel_at = {};
    for (Motor::Effect& e : m.effects) e.has.running = false;
  }
  return lost;
}

void Forces::Send(Motor& m, const Order& order, DWORD& wait_ms) {
  // One of the two alone is on the wheel, but for the game's friction: the other's effects are taken off it.
  for (int i = 0; i < kForces; ++i) {
    Force f;
    if (!order.feel) {
      f = Scaled(order.forces[size_t(i)], order.strength, order.reversed);
    } else if (order.holds && order.forces[size_t(i)].kind == Force::kFriction) {
      f = Scaled(order.forces[size_t(i)], order.strength * order.gains.damping, order.reversed);
      f.running = f.running && order.live;
    }
    if (!SendOne(m, i, f, wait_ms)) return;
  }
  if (order.feel) return;
  m.feel_at = {};
  for (int i = kMade; i < int(m.effects.size()); ++i)
    if (!SendOne(m, i, Force(), wait_ms)) return;
}

// Whether the device is still ours.
bool Forces::SendOne(Motor& m, int i, const Force& f, DWORD& wait_ms) {
  Motor::Effect& e = m.effects[size_t(i)];
  if (e.effect && e.has.kind != f.kind) {
    if (e.has.running) e.effect->Stop();
    e.effect->Release();
    e = {};
  }
  if (f.kind == Force::kNone || f.kind == e.refused) return true;
  const auto now = Clock::now();
  if (!e.effect) {
    Described d(f, m.axis);
    const HRESULT hr = m.device->CreateEffect(GuidOf(f.kind), &d.effect, &e.effect, nullptr);
    if (FAILED(hr)) {
      e.effect = nullptr;
      if (Failed(m, hr, "made", i)) return false;
      // Never made up with another one: the wheel does without.
      e.refused = f.kind;
      m.missing += std::format("{}{} ({})", m.missing.empty() ? "" : ", ", i + 1, kForceNames[f.kind]);
      return true;
    }
    e.has = f;
    e.has.running = false;
    e.at = now;
    ++m.changes;
  } else if (!SameValues(e.has, f)) {
    const auto since = now - e.at;
    if (f.kind == Force::kSine && e.has.running && f.running && since < kSinePace) {
      const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(kSinePace - since).count() + 1;
      wait_ms = std::min(wait_ms, DWORD(left));
      return true;
    }
    Described d(f, m.axis);
    const DWORD what = DIEP_TYPESPECIFICPARAMS | (e.has.gain != f.gain ? DIEP_GAIN : 0);
    if (Failed(m, e.effect->SetParameters(&d.effect, what), "changed", i)) return false;
    const bool running = e.has.running;
    e.has = f;  // refused as well: not asked again until it changes
    e.has.running = running;
    e.at = now;
    ++m.changes;
  }
  if (e.has.running == f.running) return true;
  if (Failed(m, f.running ? e.effect->Start(1, 0) : e.effect->Stop(), f.running ? "started" : "stopped", i)) return false;
  e.has.running = f.running;
  ++m.changes;
  return true;
}

// A pass of the force made from the handling (src/wheel_feel.h): what the wheel is to have now. Its sign: DirectInput's
// constant force of a direction 0 turns the wheel left when positive (Microsoft, DIEFFECT, rglDirection: the direction an effect
// comes from).
Force Forces::Felt(Motor& m, const Order& order, const Layers& layers, Clock::time_point stepped) {
  const auto now = Clock::now();
  if (m.feel_at == Clock::time_point{}) {
    m.feel = {};
    m.turned = 0;
  }
  const double dt = m.feel_at == Clock::time_point{} ? std::chrono::duration<double>(kFeelPace).count()
                                                     : std::chrono::duration<double>(now - m.feel_at).count();
  m.feel_at = now;
  // Where the wheel is from where the player's setting has its middle, over the whole of its axis.
  float place = 0;
  {
    Wheel::Bound b;
    {
      std::lock_guard lock(m.wheel->mutex);
      b = m.wheel->bound[kSteering];
    }
    if (b.kind == Source::kAxis) {
      const Wheel& w = b.device ? *b.device : *m.wheel;
      std::lock_guard lock(w.mutex);
      if (w.readable) place = float((w.Axis(b.offset) - (double(b.from) + b.to) / 2) / 32767.0);
      if (b.from > b.to) place = -place;
    }
  }
  const bool fresh = stepped != Clock::time_point{} && std::chrono::duration<double>(now - stepped).count() < MotorFeel::kStaleSeconds;
  const float level = m.feel.Level(layers, fresh, order.live, place, float(std::clamp(order.strength, 0.0, 1.0)), float(dt),
                                   order.gains, order.reach);

  Seen::Felt& s = m.felt;
  const MotorFeel::Parts& p = m.feel.Last();
  s = {.passes = 1, .stale = !fresh, .gap_max_ms = dt * 1000.0, .low = level, .high = level, .most = p,
       .place_low = place, .place_high = place, .asked = std::fabs(p.shakes), .kept = std::fabs(p.kept),
       .none = p.none, .bent = p.lost != 0, .cut = std::fabs(p.over) > 1e-6f};
  if (std::fabs(level) > 0.2f) ++s.answers, s.answer += double(level) * (p.turning - m.turned);
  m.turned = p.turning;
  const auto swung = [](float force, float& last) {
    return std::fabs(force) > 0.5f && std::exchange(last, force) * force < 0;
  };
  s.swings = swung(p.pulls * p.fade, m.swing);
  s.shaken = swung(level, m.shake);

  Force f{.kind = Force::kConstant, .running = !m.feel.Silent()};
  f.height = int32_t(std::lround((order.reversed ? level : -level) * float(DI_FFNOMINALMAX)));
  return f;
}

void Forces::Thread() {
  SetThreadDescription(GetCurrentThread(), L"PGR4 wheels: forces");
  SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);
  std::array<Motor, kPlaces> motors;
  DWORD wait_ms = 0;
  // Windows' waits are as long as its clock's tick, 15.6 ms unless a program asks for less: this timer is not.
  const HANDLE pace = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
  bool feeling = false;  // a force is made here: every kFeelPace
  auto pass_at = Clock::now();
  while (!stop_) {
    const auto left = kFeelPace - std::chrono::duration_cast<std::chrono::microseconds>(Clock::now() - pass_at);
    LARGE_INTEGER due;
    due.QuadPart = -10 * std::max<int64_t>(left.count(), 1);
    if (feeling && pace && SetWaitableTimer(pace, &due, 0, nullptr, nullptr, FALSE)) {
      const HANDLE any[] = {wake_, pace};
      WaitForMultipleObjects(2, any, FALSE, wait_ms);
    } else {
      WaitForSingleObject(wake_, feeling ? std::min<DWORD>(wait_ms, 2) : wait_ms);
    }
    if (stop_) break;
    pass_at = Clock::now();
    std::array<Order, kPlaces> orders;
    std::array<Clock::time_point, kPlaces> said_at, changed_at, stepped_at;
    std::array<Layers, kPlaces> layers;
    {
      std::lock_guard lock(mutex_);
      orders = orders_;
      said_at = said_at_;
      changed_at = std::exchange(changed_at_, {});
      layers = layers_;
      stepped_at = stepped_at_;
    }
    wait_ms = INFINITE;
    feeling = false;
    // Before any is taken: a wheel may have gone from one place to another.
    for (size_t p = 0; p < kPlaces; ++p) {
      Motor& m = motors[p];
      if (!m.open || (m.wheel == orders[p].wheel && !m.wheel->gone)) continue;
      GiveBack(m, m.wheel->gone ? "unplugged" : "it is no longer given");
      m.Close();
    }
    for (size_t p = 0; p < kPlaces; ++p) {
      Motor& m = motors[p];
      const Order& order = orders[p];
      bool done = false;
      if (order.wheel && !order.wheel->gone) {
        if (!m.open) Open(m, order);
        if (!m.without) {
          wait_ms = std::min(wait_ms, DWORD(100));
          const bool stuck = Clock::now() - said_at[p] > kStuck;
          if (!order.on || stuck) {
            GiveBack(m, stuck ? "the game has said nothing for a second" : order.off);
          } else if (m.taken || Take(m)) {
            Send(m, order, wait_ms);
            if (m.taken && order.feel) {
              const bool sent = SendOne(m, kMade, Felt(m, order, layers[p], stepped_at[p]), wait_ms);
              m.felt.pass_max_ms = std::max(
                  m.felt.pass_max_ms, std::chrono::duration<double, std::milli>(Clock::now() - m.feel_at).count());
              // Faded out, with nothing to be felt: until it is told otherwise.
              if (!sent || (!order.live && m.feel.Silent())) {
                m.feel_at = {};
              } else {
                feeling = true;
              }
            }
            done = m.taken;
            if (!done) wait_ms = 0;  // lost meanwhile: asked for again at once, then once a second
          }
        }
      }
      std::lock_guard lock(mutex_);
      Seen& s = seen_[p];
      s.state = !m.open ? State::kNone : m.without ? State::kWithout : State::kReady;
      s.taken = m.taken;
      s.missing = m.missing;
      s.changes += std::exchange(m.changes, 0);
      s.restarts += std::exchange(m.restarts, 0);
      s.failures += std::exchange(m.failures, 0);
      s.takes += std::exchange(m.takes, 0);
      s.given_back += std::exchange(m.given_back, 0);
      for (size_t i = 0; i < s.sent.size(); ++i) s.sent[i] = m.effects[i].has;
      s.feel.Add(std::exchange(m.felt, {}));
      if (done && changed_at[p] != Clock::time_point{})
        s.late_max_ms = std::max(s.late_max_ms,
                                 std::chrono::duration<double, std::milli>(Clock::now() - changed_at[p]).count());
    }
  }
  for (Motor& m : motors) {
    if (!m.open) continue;
    GiveBack(m, "the game ends");
    m.Close();
  }
  if (pace) CloseHandle(pace);
  SetEvent(ended_);
}
}  // namespace pgr4::wheel
