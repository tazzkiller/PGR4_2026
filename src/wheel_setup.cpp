// A wheel set by its player: src/wheel_setup.h.
#include "wheel_setup.h"

#include <bit>
#include <cstdlib>

namespace pgr4::wheel {
namespace {
// SDL's (test/testcontroller.c, SDL_EVENT_JOYSTICK_AXIS_MOTION): how far an axis goes to be the one meant, and
// how near it comes back for that to be over.
// kMoved and kNear (src/wheel_input.h). Its (the same places, MAX_ALLOWED_JITTER) a move no hand made.
constexpr LONG kJitter = 32767 / 80;
// A wheel's own steering (HID Usage Tables: Generic Desktop's X, Simulation Controls' Steering).
bool IsWheel(const Wheel& w, const Control& c) {
  return w.driving && ((c.page == 0x01 && c.usage == 0x30) || (c.page == 0x02 && c.usage == 0xC8));
}
// Further out than where it rests, on the same side.
bool Beyond(LONG v, LONG start) { return start < 0 ? v < start - kJitter : v > start + kJitter; }

constexpr const char* kRoleTexts[kRoles] = {
    "steering", "accelerator", "brake",      "gear up",    "gear down",   "handbrake", "horn",   "camera", "look back", "cockpit's gauge", "START",
    "BACK",     "d-pad up",    "d-pad down", "d-pad left", "d-pad right", "options in a race", "menus' A",  "menus' B", "menus' X", "menus' Y",
    "menus' LB", "menus' RB", "clutch",      "1st gear",   "2nd gear",    "3rd gear",  "4th gear", "5th gear", "6th gear", "7th gear",
    "reverse gear"};
// The order they are asked in.
constexpr int kAsked[] = {kMenuA,     kMenuB,       kMenuX,    kMenuY,   kPause,    kCarNames,     kMenuLeft,
                          kMenuRight, kPadUp,       kPadDown,  kPadLeft, kPadRight, kSteering,     kAccelerator,
                          kBrake,     kGearUp,      kGearDown, kHandbrake, kHorn,   kCamera,       kLookBack, kGauge};
constexpr size_t kQuestions = std::size(kAsked);
// But for the options' key (Setup::KeyIs) and what the console's wheel has not (Teach).
static_assert(kQuestions == kRoles - 1 - (kGearReverse - kClutch + 1));
// Both of the menus or both of the driving; some are of both.
bool OfBoth(int role) { return !IsMenuKey(role) && !IsDrivingKey(role); }
bool Together(int a, int b) {
  return (!IsMenuKey(a) && !IsMenuKey(b)) || (!IsDrivingKey(a) && !IsDrivingKey(b));
}
bool IsPedal(int role) { return role == kAccelerator || role == kBrake; }
// The same control, pressed the same way.
bool OneWay(const Source& a, const Source& b) {
  return a.kind && a.Same(b) && (a.kind != Source::kAxis || (a.to > a.from) == (b.to > b.from));
}
// Whether these two cannot be so at once. Two pedals may be one axis, each its own way, as two ways of a stick are.
bool Clash(int a, const Source& of_a, int b, const Source& of_b) {
  if (a == b || !of_a.kind || !of_a.Same(of_b) || !Together(a, b)) return false;
  return OneWay(of_a, of_b) || !((IsPad(a) && IsPad(b)) || (IsPedal(a) && IsPedal(b)));
}
// Whether a role may be given a control that another one had: only what its own question takes. `pedal`: it was the
// steering's or a pedal's.
bool MayHave(int role, const Source& s, const Source& had, bool pedal) {
  if (role == kSteering || IsGear(role) || !s.kind) return false;
  if (IsPad(role)) return s.kind == Source::kButton && had.kind == Source::kButton;  // its four ways are alike
  if (s.kind == Source::kButton) return role != kClutch;
  if (s.kind == Source::kHat) return IsDrivingKey(role) && role > kBrake && !IsExtra(role);
  return IsPedal(role) || role == kClutch || role == kHandbrake || (IsDrivingKey(role) && !pedal);
}
std::string Text(const Source& s) {
  if (!s.kind) return "nothing";
  std::string out = s.device ? std::format("{:04X}:{:04X} ", s.device >> 16, s.device & 0xFFFF) : "";
  out += s.kind == Source::kAxis ? "axis" : s.kind == Source::kHat ? "hat" : "button";
  out += std::format(" {} ({:X}:{:X})", s.number, s.page, s.usage);
  if (s.kind == Source::kAxis) out += std::format(" from {} to {}", s.from, s.to);
  if (s.kind == Source::kHat) out += std::format(" way {:X}", s.from);
  return out;
}

// As it is now: the question's beginning. The device's mutex held, or on the thread that reads it.
Track TrackOf(const Wheel& w) {
  Track t;
  const size_t axes = w.axes.size();
  t.side.assign(axes, 0);
  t.held.assign(axes, false);
  t.pressed.assign(w.buttons.size(), false);
  t.moving.assign(w.buttons.size(), false);
  t.way.assign(w.hats.size(), 0);
  for (const Control& c : w.axes) {
    t.started.push_back(w.readable && w.Sent(c.offset));
    t.start.push_back(t.started.back() ? w.Axis(c.offset) : 0);
  }
  t.now = t.low = t.high = t.still_low = t.still_high = t.press_low = t.press_high = t.start;
  for (const Control& c : w.buttons) t.down.push_back(w.readable && w.Down(c.offset));
  for (const Control& c : w.hats) t.hat.push_back(w.readable ? w.Hat(c.offset) : 0);
  return t;
}

// Whether one of its axes moves with a button: some pedals have a button of their own, down at some point of their
// way. A pedal, or a lever, away from where it was when the question began; the wheel turned while the button is
// held. One left there, which has not moved since a button was refused for it, does not refuse a second one.
bool MovesAlong(const Wheel& w, Track& t, bool press) {
  bool out = false;
  for (size_t i = 0; i < w.axes.size(); ++i) {
    if (!t.started[i]) continue;
    const LONG v = w.Axis(w.axes[i].offset);
    t.still_low[i] = std::min(t.still_low[i], v), t.still_high[i] = std::max(t.still_high[i], v);
    t.press_low[i] = press ? v : std::min(t.press_low[i], v), t.press_high[i] = press ? v : std::max(t.press_high[i], v);
    out |= t.press_high[i] - t.press_low[i] >= kMoved;
    if (!IsWheel(w, w.axes[i]) && std::abs(v - t.start[i]) > kNear)
      out |= !t.refused || t.still_high[i] - t.still_low[i] > kNear;
  }
  return out;
}

// The button just let go; the first one of several.
const Control* LetGo(const Wheel& w, Track& t, const Wheels::Log& log) {
  const Control* released = nullptr;
  bool press = false;
  for (size_t i = 0; i < w.buttons.size(); ++i) press |= !t.down[i] && w.Down(w.buttons[i].offset);
  const bool moving = MovesAlong(w, t, press);
  for (size_t i = 0; i < w.buttons.size(); ++i) {
    const bool down = w.Down(w.buttons[i].offset);
    if (down && !t.down[i]) {
      t.pressed[i] = true;  // in its very first report as well: a wheel nobody touches says nothing (a real one, 7 s)
      t.moving[i] = false;
    }
    if (t.pressed[i]) t.moving[i] = t.moving[i] || moving;
    if (!down && t.pressed[i]) {
      t.pressed[i] = false;
      if (t.moving[i]) {
        log(false, std::format("PGR4 wheel setup: button {} goes with an axis: no answer", w.buttons[i].Number()));
        t.refused = true;
        for (size_t a = 0; a < w.axes.size(); ++a) t.still_low[a] = t.still_high[a] = w.Axis(w.axes[a].offset);
      } else if (!released) {
        released = &w.buttons[i];
      }
    }
    t.down[i] = down;
  }
  return released;
}
}  // namespace

// ---------------------------------------------------------------------------------------------
// The options, and their key's button.

void Pick::Begin(const std::vector<WheelPtr>& devices, uint32_t main, const Setting& setting) {
  tracks_.clear();
  for (const WheelPtr& w : devices) {
    std::lock_guard lock(w->mutex);
    Track t = TrackOf(*w);
    // A pedal's rest is known: one held down as this begins is not where it is let go.
    for (size_t i = 0; i < w->axes.size(); ++i)
      for (int r = kAccelerator; r < kRoles; ++r) {
        const Source& s = setting.roles[size_t(r)];
        if (s.kind == Source::kAxis && s.number == w->axes[i].Number() && (s.device ? s.device : main) == w->Model())
          t.start[i] = s.from;
      }
    tracks_.emplace(w->id, std::move(t));
  }
}

const Control* Pick::Follow(const Wheel& w, const Wheels::Log& log) {
  if (!w.readable) return nullptr;
  const auto [at, plugged] = tracks_.try_emplace(w.id);
  Track& t = at->second;
  if (plugged) {  // since this began: its first report may be the press
    t = TrackOf(w);
    t.started.assign(w.axes.size(), false);
    t.down.assign(w.buttons.size(), false);
  }
  const Control* const released = LetGo(w, t, log);
  for (size_t i = 0; i < w.axes.size(); ++i) {
    if (t.started[i] || !w.Sent(w.axes[i].offset)) continue;
    const LONG v = w.Axis(w.axes[i].offset);
    if (!t.start[i]) t.start[i] = v;
    t.still_low[i] = t.still_high[i] = t.press_low[i] = t.press_high[i] = v;
    t.started[i] = true;
  }
  return released;
}

// ---------------------------------------------------------------------------------------------
// A lever's gears, a clutch.

Teach::Seen Teach::SeenNow(const Wheel& w, bool all) const {
  Seen t;
  for (const Control& b : w.buttons) {
    const bool down = all && w.readable && w.Down(b.offset);
    t.down.push_back(down);
    t.held.push_back(down && UsedFor(From(w, Source::kButton, b, 0, 0), b) < 0);
  }
  t.known.assign(w.axes.size(), false);
  t.last.assign(w.axes.size(), 0);
  t.rest = t.farthest = t.last;
  return t;
}

Source Teach::From(const Wheel& w, Source::Kind kind, const Control& c, LONG from, LONG to) const {
  return {kind, w.Model() == main_ ? 0 : w.Model(), c.Number(), c.page, c.usage, int32_t(from), int32_t(to)};
}

int Teach::UsedFor(const Source& s, const Control& c) const { return UsedBy(setting_, s, c, lever_back_up_, -1); }

void Teach::Begin(Kind kind, const std::vector<WheelPtr>& devices, uint32_t main, const Setting& setting, int gears,
                  bool lever_back_up) {
  kind_ = kind;
  main_ = main;
  setting_ = setting;
  lever_back_up_ = lever_back_up;
  found_.clear();
  seen_.clear();
  by_ = -1;
  role_ = kind == kPedal ? int(kClutch) : int(kGear1);
  last_ = kGear1 + std::clamp(gears, 1, 7) - 1;
  if (kind == kPedal) {
    found_[role_] = {};
  } else {
    for (int r = kGear1; r <= kGearReverse; ++r) found_[r] = {};
  }
  for (const auto& [role, source] : found_) setting_.roles[size_t(role)] = {};
  for (const WheelPtr& w : devices) {
    std::lock_guard lock(w->mutex);
    seen_.emplace(w->id, SeenNow(*w, true));
  }
}

bool Teach::Neutral() const {
  return kind_ == kLever && std::any_of(seen_.begin(), seen_.end(), [](const auto& one) {
           return std::find(one.second.held.begin(), one.second.held.end(), true) != one.second.held.end();
         });
}

void Teach::Accept() {
  for (auto& [id, t] : seen_) t.held.assign(t.held.size(), false);
}

bool Teach::Next() {
  by_ = -1;
  if (role_ == kGearReverse || kind_ == kPedal) return true;
  role_ = role_ == last_ ? int(kGearReverse) : role_ + 1;
  return false;
}

bool Teach::Pass() { return kind_ == kLever && !Neutral() && Next(); }

bool Teach::Follow(const Wheel& w, const Wheels::Log& log) {
  if (!w.readable) return false;
  const auto now = Clock::now();
  const auto [at, plugged] = seen_.try_emplace(w.id);
  Seen& t = at->second;
  if (plugged) t = SeenNow(w, false);  // since this began: its first report may be the answer
  bool pressed = false, away = false;
  int used = -1;
  size_t best = 0;
  LONG went = 0;
  for (size_t i = 0; i < w.axes.size(); ++i) {
    const Control& a = w.axes[i];
    if (!w.Sent(a.offset) || a.unfit || w.Steers(i)) continue;
    const LONG v = w.Axis(a.offset);
    if (!t.known[i]) {
      t.known[i] = true;
      t.last[i] = v;
      t.rest[i] = t.farthest[i] = a.rested ? a.rest : v;
    }
    if (std::abs(v - t.last[i]) > kJitter) t.last[i] = v, t.moved = now;
    if (std::abs(t.rest[i]) <= kMiddle) continue;  // no pedal
    if (std::abs(v - t.rest[i]) > std::abs(t.farthest[i] - t.rest[i])) t.farthest[i] = v;
    away |= std::abs(v - t.rest[i]) > kNear;
    const LONG travel = std::abs(t.farthest[i] - t.rest[i]);
    if (travel < kMoved) continue;
    pressed = true;
    if (const int by = UsedFor(From(w, Source::kAxis, a, 0, 0), a); by >= 0)
      used = by;
    else if (travel > went)
      best = i, went = travel;
  }
  if (kind_ == kPedal) {
    if (!pressed || away) return false;
    const LONG rest = t.rest[best], farthest = t.farthest[best];
    t.farthest = t.rest;  // the next one
    by_ = used;
    // One that is known went too: a pedal, and what moves with it.
    if (used >= 0) {
      log(false, std::format("PGR4 wheel: a clutch: the {} moved", kRoleTexts[used]));
      return false;
    }
    found_[role_] = From(w, Source::kAxis, w.axes[best], rest, farthest);
    log(false, std::format("PGR4 wheel: \"{}\": {} = {}", w.name, kRoleTexts[role_], Text(found_[role_])));
    return Next();
  }
  const bool neutral = Neutral();
  for (size_t i = 0; i < w.buttons.size(); ++i) {
    const bool down = w.Down(w.buttons[i].offset), was = t.down[i];
    t.down[i] = down;
    if (!down) t.held[i] = false;
    if (!down || was || neutral) continue;
    const Source s = From(w, Source::kButton, w.buttons[i], 0, 0);
    if (std::any_of(found_.begin(), found_.end(), [&](const auto& one) { return one.second.kind && one.second.Same(s); })) continue;
    const int by = UsedFor(s, w.buttons[i]);
    if (by == kPause || by == kCarNames) continue;  // START and BACK have their own answers
    if (by >= 0) {
      by_ = by;
      log(false, std::format("PGR4 wheel: {}: {} is the {} already", kRoleTexts[role_], Text(s), kRoleTexts[by]));
      continue;
    }
    if (now - t.moved < std::chrono::milliseconds(100)) {
      log(false, std::format("PGR4 wheel: {}: {} goes with an axis: no answer", kRoleTexts[role_], Text(s)));
      continue;
    }
    found_[role_] = s;
    log(false, std::format("PGR4 wheel: \"{}\": {} = {}", w.name, kRoleTexts[role_], Text(s)));
    return Next();
  }
  return false;
}

void Options::Know(const Extras& has) {
  gears = has.gears;
  for (Choice& c : all) {
    if (c.extra == kNoExtra) continue;
    c.there = c.extra == kHLever ? has.lever : c.extra == kClutchPedal ? has.clutch : has.handbrake;
    if (c.extra != kHandbrakeWay) c.set = c.extra == kHLever ? has.lever_set : has.clutch_set;
  }
  if (at >= int(all.size()) || There(at)) return;
  asking = false;
  way = 0;
  while (at > 0 && !There(at)) --at;
}

void Options::Teaches(const Teach& teach, bool known) {
  taken_by = teach.TakenBy();
  asked = teach.Role();
  neutral = teach.Neutral();
  if (!known) return;
  asking = false;
  const auto& found = teach.Found();
  if (std::none_of(found.begin(), found.end(), [](const auto& one) { return one.second.kind != Source::kNone; })) return;
  all[size_t(at)].set = true;
  all[size_t(at)].value = 1;
}

void Options::To(int page_now, int line) {
  page = page_now;
  at = line;
  while (at + 1 < int(all.size()) && !There(at)) ++at;
  way = 0;
}

void Options::Open() {
  To(0, 0);
  asking = false;
  taken_by = -1;
  saved = true;
}

void Options::Step(int by) {
  Choice& c = all[size_t(at)];
  c.value = std::clamp(c.value + by, 0, c.count - 1);
}

void Options::Hold(uint32_t down, Clock::time_point now) {
  const uint32_t ways = down & (kUp | kDown | kLeft | kRight);
  if (!way || asking || ways != uint32_t(way > 0 ? kRight : kLeft)) {
    way = 0;
    return;
  }
  if (now < next) return;
  Step(way);
  const double held = std::chrono::duration<double>(now - since).count();
  const double pace = kSlowest + (kQuickest - kSlowest) * std::min(1.0, held / kQuicker);
  const auto gap = std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(1 / pace));
  next = now - next > gap ? now + gap : next + gap;  // late by more than a step: not caught up
}

Options::Did Options::Keys(uint32_t pressed, uint32_t down, Clock::time_point now) {
  if (asking) {
    if (pressed & kBack) {
      asking = false;
      return Did::kNothing;
    }
    if (Asking() == kNoExtra) return Did::kNothing;
    return pressed & kStart ? Did::kPasses : pressed & kA ? Did::kAccepts : Did::kNothing;
  }
  if (pressed & (kBack | kOpenOptions)) {
    way = 0;
    return Did::kClosed;
  }
  if (std::popcount(down & (kUp | kDown | kLeft | kRight)) > 1) return Did::kNothing;  // between two ways: neither
  const int move = (pressed & kDown ? 1 : 0) - (pressed & kUp ? 1 : 0);
  for (int to = at + move; move && to >= 0 && to < int(all.size()); to += move) {
    if (!There(to)) continue;
    at = to;
    way = 0;
    break;
  }
  if (at >= int(all.size())) return Did::kNothing;
  if (pressed & kB && page) {
    To(0, from);
    return Did::kNothing;
  }
  const Choice& c = all[size_t(at)];
  // One whose controls are not known asks for them as it is turned on; known, A asks again.
  const bool asks = c.Asks() && (pressed & kA || (!c.set && pressed & kRight));
  if (c.kind == kValue && !asks) {
    if (!c.set) return Did::kNothing;
    if (const int by = (pressed & kRight ? 1 : 0) - (pressed & kLeft ? 1 : 0)) {
      Step(by);
      way = by, since = now;
      next = now + std::chrono::duration_cast<Clock::duration>(std::chrono::duration<double>(1 / kSlowest));
    }
    return Did::kNothing;
  }
  if (!asks && !(pressed & kA)) return Did::kNothing;
  if (c.kind == kMore) {
    from = at;
    To(1, 0);
    return Did::kNothing;
  }
  if (c.kind == kList) return Did::kOpens;
  asking = true;
  taken_by = -1;
  saved = true;
  return Did::kAsks;
}

// Whatever the setting has it for, in the race or in the menus: the options' key is read in both.
int UsedBy(const Setting& setting, const Source& s, int but) {
  for (int r = 0; r < kRoles; ++r)
    if (r != but && setting.roles[size_t(r)].kind && setting.roles[size_t(r)].Same(s)) return r;
  return -1;
}

int UsedBy(const Setting& setting, const Source& s, const Control& c, bool lever_back_up, int but) {
  if (const int r = UsedBy(setting, s, but); r >= 0) return r;
  // Its name still does what it says where the setting has nothing for it (Wheel::NamedDown).
  if (!c.button || c.taken) return -1;
  if (c.button == kGuide) return kPause;  // it pauses the race as well
  if (c.button == kLeverBack) return lever_back_up ? kGearUp : kGearDown;
  if (c.button == kLeverForward) return lever_back_up ? kGearDown : kGearUp;
  for (int r = kGearUp; r < kRoles; ++r)
    if (kRoleButton[r] == c.button) return r;
  return -1;
}

bool KeepRoles(const std::filesystem::path& file, uint32_t main, const std::map<int, Source>& roles, std::string* problem) {
  std::string wrong;
  Settings all = ReadSettings(file, &wrong);
  problem->clear();
  const auto at = all.find(main);
  if (at == all.end() || !Whole(at->second)) return false;
  Setting set = at->second;
  for (const auto& [role, s] : roles) set.roles[size_t(role)] = {};
  for (const auto& [role, s] : roles)
    if (s.kind && UsedBy(set, s, -1) >= 0) return false;
  for (const auto& [role, s] : roles) set.roles[size_t(role)] = s;
  at->second = set;
  return WriteSettings(file, all, problem);
}

const Control* ControlOf(const std::vector<WheelPtr>& devices, uint32_t main, const Source& s, WheelPtr* device) {
  if (!s.kind) return nullptr;
  const uint32_t model = s.device ? s.device : main;
  for (const WheelPtr& w : devices) {
    if (w->Model() != model) continue;
    for (const Control& c : s.kind == Source::kAxis ? w->axes : s.kind == Source::kHat ? w->hats : w->buttons)
      if (c.Number() == s.number) {
        if (device) *device = w;
        return &c;
      }
  }
  return nullptr;
}

Setup::Setup(Wheels::Log log, std::filesystem::path file, Wheels* theirs)
    : log_(log),
      file_(std::move(file)),
      own_(theirs ? std::unique_ptr<Wheels>() : std::make_unique<Wheels>(std::move(log))),
      wheels_(theirs ? *theirs : *own_) {
  theirs_ = theirs != nullptr;
  if (theirs_) return;
  wheels_.SettingsIn(file_);
  wheels_.ReadAll([this](const Wheel& w) { Report(w); });
}
Setup::~Setup() {
  if (!theirs_) return;
  wheels_.Watch({});
  if (edits_ && (again_ || menus_only_)) wheels_.Use(main_, before_);  // the race over before the answer
}

bool Setup::Start(uint32_t wait_ms) {
  if (!wheels_.Start(wait_ms)) return false;
  std::lock_guard lock(mutex_);
  if (step_ == Step::kMenus && asks_ && untouched_) step_ = Step::kWho;
  if (!Resume() && tracks_.empty()) Begin();
  return true;
}

void Setup::Begins(uint32_t first) {
  {
    std::lock_guard lock(mutex_);
    first_ = first;
    if (step_ == Step::kMenus && asks_ && untouched_) step_ = Step::kWho;
    if (!Resume() && tracks_.empty()) Begin();
  }
  wheels_.Watch([this](const Wheel& w) { Report(w); });
}

void Setup::Leave() {
  log_(false, "PGR4 wheel setup: left by Escape, nothing more kept");
  left_ = true;
}

void Setup::Edit(const WheelPtr& wheel, bool race) {
  {
    std::lock_guard lock(mutex_);
    edits_ = true;
    main_ = wheel->Model();
    const Setting kept = wheels_.Kept(*wheel);
    set_ = Whole(kept) ? kept : wheels_.Of(*wheel);  // one used by its driver's names alone has no setting yet
    set_.name = wheel->name;
    base_ = set_;
    lists_ = true, untouched_ = false;
    line_ = int(race ? Line::kRaceKeys : Line::kMenusKeys);
    at_ = kQuestions, role_ = kRoles;
    step_ = Step::kMenu;
    keys_ = KeysHeld(false), drive_ = KeysHeld(true);
    Leads(kA);
  }
  wheels_.Watch([this](const Wheel& w) { Report(w); });
}

// ---------------------------------------------------------------------------------------------
// What leads the menus.

void Setup::Led(uint32_t down, bool any, const std::set<uint32_t>& models) {
  std::lock_guard lock(mutex_);
  const uint32_t was = std::exchange(pad_, down), pressed = down & ~was;
  if (pads_ != models) pads_ = models;
  if (theirs_ && left_) return;
  // What is let go is noted as well, with the window behind too: held still, it would say nothing when pressed again.
  if (!in_front_) {
    if (down != was && Hears() && Tried()) MenuKeys();
    return;
  }
  // No wheel there, in the game itself: theirs is the only way back to it, with Escape.
  if (theirs_ && !edits_ && pressed & (kB | kBack) && !(main_ ? Main() != nullptr : Something())) {
    log_(false, "PGR4 wheel setup: left by a controller or the keyboard, no wheel there");
    left_ = true;
    return;
  }
  if (step_ == Step::kWho) {
    if (any && shown_) Who(Setting::kByPad);
    return;
  }
  if (step_ == Step::kWait || !(Hears() || menus_only_)) return;
  if (pressed && !ByPad() && !menus_only_ && !std::exchange(heard_, true))
    log_(false, std::format("PGR4 wheel setup: a controller or the keyboard leads this window, off in the menus; the wheel has {} its "
                            "menus' keys", Theirs() ? "not all" : Tried() || again_ ? "all" : "yet to be asked for"));
  if (Tried()) {
    if (down != was) MenuKeys();
    return;
  }
  if (!pressed) return;
  if (pressed & kStart && CanPass()) return Pass();
  if (!(pressed & kBack)) return;
  if (again_) return EndAgain(false);
  if (menus_only_) return LeaveMenus();
  log_(false, "PGR4 wheel setup: left by a controller's or the keyboard's BACK, nothing kept");
  left_ = true;
}

void Setup::Who(Setting::Menus by) {
  const auto named = [](Setting::Menus m) {
    return m == Setting::kByPad ? "a controller and the keyboard" : m == Setting::kByWheel ? "the wheel" : "nothing said";
  };
  log_(false, std::format("PGR4 wheel setup: the menus are led by {} (before: {})", named(by), named(set_.menus)));
  asks_ = false;
  untouched_ = false;
  before_ = set_;
  set_.menus = by;
  note_ = Note::kNone;
  Said();
}

void Setup::Said() {
  // The menus' keys are the first questions, up to the steering. A wheel set already has what it has.
  if (ByPad() && !main_) at_ = size_t(std::find(std::begin(kAsked), std::end(kAsked), int(kSteering)) - std::begin(kAsked));
  if (main_) wheels_.Use(main_, set_);
  Question();
}

bool Setup::Theirs() const {
  if (ByPad()) return true;
  if (!Hears() || !(Tried() || again_)) return false;
  Setting own = again_ ? before_ : set_;  // what is asked for again has nothing yet
  own.menus = Setting::kByWheel;
  return !Whole(own);
}

// The menu's line of them. Tazz (01/01/2027): « l'option manette/keyboard pour le menu on/off, avec confirmation [...] car sinon un
// volant sans menus sera bloqué pour naviguer », « juste quand on met off ». Off, a wheel that lacks a key the menus need is asked
// for all of them first; BACK there leaves the controller and the keyboard as they were.
void Setup::Pads(bool lead) {
  log_(false, std::format("PGR4 wheel setup: a controller and the keyboard in the menus: {} (before: {})", lead ? "on" : "off",
                          ByPad() ? "on" : "off"));
  untouched_ = false;
  before_ = set_;
  set_.menus = lead ? Setting::kByPad : Setting::kByWheel;
  note_ = Note::kNone;
  wheels_.Use(main_, set_);
  if (!lead && !Whole(set_)) {
    menus_only_ = true;
    base_ = before_;
    for (const int r : kAsked) {
      if (r == kSteering) break;
      set_.roles[size_t(r)] = {};
    }
    at_ = 0;
    return Question();
  }
  step_ = Step::kMenu;
  keys_ = KeysHeld(false), drive_ = KeysHeld(true);
  Begin();
}

void Setup::Question() {
  role_ = at_ < kQuestions ? kAsked[at_] : int(kRoles);
  step_ = StepOf(role_);
  if (step_ == Step::kTry) step_ = Arrived();
  keys_ = KeysHeld(false), drive_ = KeysHeld(true);
  Begin();
}

void Setup::MenusAsked() {
  log_(false, "PGR4 wheel setup: the menus' keys are all asked");
  menus_only_ = false;
  wheels_.Use(main_, set_);
  race_ = false;
  at_line_ = 0;
  at_ = kQuestions, role_ = kRoles;
  step_ = Step::kList;
  Kept();
  keys_ = KeysHeld(false), drive_ = KeysHeld(true);
  Begin();
}

void Setup::LeaveMenus() {
  log_(false, "PGR4 wheel setup: the menus' keys left as they were, by BACK");
  menus_only_ = false;
  set_ = before_;
  wheels_.Use(main_, set_);
  note_ = Note::kNone;
  at_ = kQuestions, role_ = kRoles;
  step_ = Step::kMenu;
  if (edits_) left_ = true;
  keys_ = KeysHeld(false), drive_ = KeysHeld(true);
  Begin();
}

void Setup::Kept() {
  if (edits_) Save();
}

// ---------------------------------------------------------------------------------------------
// The controls told apart.

bool Setup::LeftTurned(const Wheel& w, const Track& t, size_t axis) {
  return IsWheel(w, w.axes[axis]) && t.started[axis] && !t.side[axis] && std::abs(t.start[axis]) > kMiddle;
}

// Before the first question. Counted once its window is seen and there is something to read, by the time, not the frames.
void Setup::Wait() {
  const auto now = Clock::now();
  if (!shown_ || !in_front_ || !Something()) {
    still_ = {};
  } else if (still_ == Clock::time_point{}) {
    log_(false, "PGR4 wheel setup: nothing to be touched for 5 s");
    StillFrom(now);
  } else if (now - still_ >= kStill) {
    waits_ = false;
    step_ = asks_ ? Step::kWho : StepOf(role_);
    Begin();
    std::string rests;
    for (const auto& [axis, rest] : rests_)
      rests += std::format(" {:04X}:{:04X} axis {} {}", axis.first >> 16, axis.first & 0xFFFF, axis.second, rest);
    log_(false, std::format("PGR4 wheel setup: nothing touched for {:.2f} s, the questions begin; at rest:{}",
                            std::chrono::duration<double>(now - still_).count(), rests.empty() ? " nothing said yet" : rests));
  }
}

void Setup::StillFrom(Clock::time_point now) {
  still_ = now;
  tracks_.clear();
  for (const WheelPtr& w : wheels_.Opened()) {
    std::lock_guard lock(w->mutex);
    tracks_.emplace(w->id, TrackOf(*w));
  }
}

void Setup::Touched(const Wheel& w) {
  std::string moved;
  {
    std::lock_guard lock(w.mutex);
    const auto [at, added] = tracks_.try_emplace(w.id);
    Track& t = at->second;
    if (added) t = TrackOf(w), moved = "plugged";
    for (size_t i = 0; i < w.axes.size(); ++i) {
      const DWORD place = w.axes[i].offset;
      if (!w.Sent(place)) {
        if (w.reported) silent_.insert({w.Model(), w.axes[i].Number()});  // as Follow has it
      } else if (!t.started[i]) {
        // Its first value, each axis' once: a wheel nobody touches says nothing, a pedal's may be one pressed already.
        t.started[i] = true, t.start[i] = w.Axis(place);
        moved = std::format("axis {} first at {}", w.axes[i].Number(), t.start[i]);
      } else if (std::abs(w.Axis(place) - t.start[i]) >= kMoved) {
        moved = std::format("axis {} from {} to {}", w.axes[i].Number(), t.start[i], w.Axis(place));
      }
    }
    for (size_t i = 0; i < w.buttons.size(); ++i) {
      const bool down = w.Down(w.buttons[i].offset);
      if (down && !t.down[i]) moved = std::format("button {}", w.buttons[i].Number());
      t.down[i] = down;
    }
    for (size_t i = 0; i < w.hats.size(); ++i) {
      const uint32_t hat = w.Hat(w.hats[i].offset);
      if (hat & ~t.hat[i]) moved = std::format("hat {} way {:X}", w.hats[i].Number(), hat);
      t.hat[i] = hat;
    }
  }
  if (moved.empty() || still_ == Clock::time_point{}) return;
  const auto now = Clock::now();
  log_(false, std::format("PGR4 wheel setup: \"{}\" touched after {:.2f} s ({}): 5 s again", w.name,
                          std::chrono::duration<double>(now - still_).count(), moved));
  StillFrom(now);
}

void Setup::Rest(const Wheel& w, Track& t, size_t axis) {
  const LONG v = t.now[axis];
  LONG rest = rests_.try_emplace({w.Model(), w.axes[axis].Number()}, v).first->second;
  if (IsPad(role_) && std::abs(rest) <= kNear) rest = 0;  // a stick's, as SDL has it (StandardizeAxisValue)
  t.held[axis] = role_ != kSteering && std::abs(v - rest) > kNear;
  t.start[axis] = role_ == kSteering || t.held[axis] ? v : rest;
  t.low[axis] = std::min(v, t.start[axis]);
  t.high[axis] = std::max(v, t.start[axis]);
}

std::optional<Source> Setup::Follow(const Wheel& w, Track& t) {
  std::optional<Source> released;
  // Some switches are pushed, pressed and turned (a « funky switch »: a hat, and three buttons): what clicks while it is
  // pushed one way is not the answer to the d-pad's question, that way is.
  const bool pushed = IsPad(role_) && std::any_of(t.way.begin(), t.way.end(), [](uint32_t way) { return way != 0; });
  if (const Control* const c = LetGo(w, t, log_); c && !pushed) released = From(w, Source::kButton, *c, 0, 0);
  for (size_t i = 0; i < w.hats.size(); ++i) {
    const uint32_t hat = w.Hat(w.hats[i].offset);
    if (hat == t.hat[i]) continue;
    t.hat[i] = hat;
    if (hat && !(hat & (hat - 1))) t.way[i] = hat;  // one way, not between two
    if (hat || !t.way[i]) continue;
    if (!released) released = From(w, Source::kHat, w.hats[i], int32_t(t.way[i]), 0);
    t.way[i] = 0;
  }
  const bool first = step_ == Step::kMenus || step_ == Step::kWho;  // before the steering's question
  for (size_t i = 0; i < w.axes.size(); ++i) {
    const std::pair key(w.Model(), w.axes[i].Number());
    if (!w.Sent(w.axes[i].offset)) {  // its value is not the wheel's yet
      if (w.reported) silent_.insert(key);
      continue;
    }
    const LONG v = w.Axis(w.axes[i].offset), before = t.now[i];
    t.now[i] = v;
    // Still at DirectInput's own middle while its device spoke, then seen on this side of a half: already on its way.
    if (!t.started[i] && first && silent_.contains(key) && std::abs(v) <= kMiddle) rests_.try_emplace(key, 0);
    const auto at = rests_.find(key);
    // SDL's (SDL_SendJoystickAxis): the first value is an end of it, the second within a quarter of the middle: it is
    // there that it rests. A stick nobody had touched, pushed at once to its end; no pedal goes half its way in one report.
    if (at != rests_.end() && t.started[i] && v != before && silent_.erase(key) && first &&
        (at->second <= -kAxisHigh || at->second == kAxisHigh) && std::abs(v) < kAxisHigh / 4) {
      at->second = v;
      t.start[i] = 0;
      t.held[i] = false;
    }
    if (at != rests_.end() && std::abs(at->second) > kMiddle && (v > 0) == (at->second > 0) &&
        std::abs(v) > std::abs(at->second)) {  // barely pressed at first: this is its rest
      const Source axis = From(w, Source::kAxis, w.axes[i], 0, 0);
      for (const int pedal : {kAccelerator, kBrake})  // ... and where the one just set is let go
        if (Source& s = set_.roles[size_t(pedal)]; s.Same(axis) && s.from == at->second) s.from = v;
      at->second = v;
    }
    if (!t.started[i]) t.still_low[i] = t.still_high[i] = t.press_low[i] = t.press_high[i] = v;
    const LONG rest = at == rests_.end() || (IsPad(role_) && std::abs(at->second) <= kNear) ? 0 : at->second;
    if (!t.started[i] || (t.held[i] && std::abs(v - rest) <= kNear))
      Rest(w, t, i);
    else if (role_ == kSteering && std::abs(v) <= kNear && LeftTurned(w, t, i))
      t.start[i] = t.low[i] = t.high[i] = v;
    t.low[i] = std::min(t.low[i], v);
    t.high[i] = std::max(t.high[i], v);
    // Left turned when the question began: the end it is near counts once it goes on toward it, not on its way back.
    const bool outward = (v > 0) == (v > t.start[i]);
    if (!t.side[i] && std::abs(v) >= kMoved && outward && (std::abs(v - t.start[i]) >= kMoved || Beyond(v, t.start[i])))
      t.side[i] = v > 0 ? 1 : -1;
    t.started[i] = true;
  }
  return released;
}

// What moves with the driving is no stick (Tazz, 30/12/2026: the pedals and the steering, « pour tous les volants »):
// the steering, by USB's own word for it, else a wheel's X, also of one Windows announces as a joystick, and of anything
// where no other device is known to be a wheel; both pedals on one axis; and what the setting there was, the driver's
// names or an answer just given say of these three.
bool Setup::Drives(const Wheel& w, size_t axis) const {
  const Control& c = w.axes[axis];
  const auto steers = [](const Control& a) { return a.page == 0x02 && a.usage == 0xC8; };
  if (steers(c) || int(axis) == w.steering) return true;
  if (c.page == 0x01 && c.usage == 0x30 && std::none_of(w.axes.begin(), w.axes.end(), steers)) {
    const auto wheel = [](const Wheel& d) { return d.driving || d.listed; };
    const std::vector<WheelPtr> all = wheels_.Opened();
    if (wheel(w) || std::none_of(all.begin(), all.end(), [&](const WheelPtr& d) { return wheel(*d); })) return true;
  }
  if (int(axis) == w.pedals[0] && w.pedals[0] == w.pedals[1]) return true;
  const Setting had = wheels_.Of(w);
  for (const int r : {kSteering, kAccelerator, kBrake}) {
    const Source &was = had.roles[size_t(r)], &is = set_.roles[size_t(r)];
    if (was.kind == Source::kAxis && (!was.device || was.device == w.Model()) && was.number == c.Number()) return true;
    if (is.kind == Source::kAxis && (is.device ? is.device : main_) == w.Model() && is.number == c.Number()) return true;
  }
  return false;
}

// Tazz (30/12/2026): « pour la config du d-pad, autorise aussi les joysticks »: a wheel may have one instead of a d-pad.
// It rests at its middle; a pedal, at an end. From there to the end it was pushed to, as SDL writes such a half of an
// axis (testcontroller.c); it is then pressed past the middle of that way (Wheel::Read). A wheel may also have an axis
// more for both its pedals, which rests at its middle too (a Driving Force GT's « Combined Pedals »): it never moves but
// with one of them.
std::optional<Source> Setup::Stick(const Wheel& w, Track& t) {
  if (!g_stick_pad.load(std::memory_order_relaxed)) return std::nullopt;
  size_t farthest = 0;
  LONG went = 0;
  bool away = false, pedal = false;
  for (size_t i = 0; i < w.axes.size(); ++i) {
    const Control& c = w.axes[i];
    const auto at = rests_.find({w.Model(), c.Number()});
    if (!t.started[i] || c.unfit || at == rests_.end()) continue;
    if (std::abs(at->second) > kMiddle) {
      pedal |= t.high[i] - t.low[i] > kNear;
      continue;
    }
    if (std::abs(at->second) > kNear || Drives(w, i)) continue;
    away |= std::abs(t.now[i]) > kNear;
    const LONG to = t.high[i] > -t.low[i] ? t.high[i] : t.low[i];
    if (!t.held[i] && std::abs(to) > std::abs(went)) farthest = i, went = to;
  }
  if (away) return std::nullopt;  // not let go yet
  std::optional<Source> out;
  if (std::abs(went) >= kMoved) {
    log_(false, std::format("PGR4 wheel setup: axis {} went to {} and is back at {}: {}", w.axes[farthest].Number(), went,
                            t.now[farthest], pedal ? "with a pedal, no answer" : "a stick's"));
    if (!pedal) out = From(w, Source::kAxis, w.axes[farthest], 0, went > 0 ? kAxisHigh : kAxisLow);
  }
  t.low = t.high = t.now;  // the next push
  return out;
}

// Of those the question may be answered with.
std::optional<Setup::Moving> Setup::Farthest(const Wheel& w, const Track& t) const {
  std::optional<Moving> out;
  for (size_t i = 0; i < w.axes.size(); ++i) {
    const Control& c = w.axes[i];
    if (!t.started[i] || c.unfit || t.held[i]) continue;
    const Source s = From(w, Source::kAxis, c, 0, 0);
    if (role_ != kSteering && set_.roles[kSteering].Same(s)) continue;
    // A pedal, not the wheel: it rests at an end and never goes further out. (A wheel left turned does.)
    if (role_ == kSteering && !IsWheel(w, c) && std::abs(t.start[i]) > kMiddle &&
        !Beyond(t.start[i] < 0 ? t.low[i] : t.high[i], t.start[i]))
      continue;
    if (role_ > kBrake && moved_.contains({w.Model(), c.Number()})) continue;
    bool set = false;  // asked again, one that something has is exchanged; what moves with a pedal is no answer (Report)
    for (int r = 0; role_ > kBrake && !again_ && r < kRoles; ++r) set |= set_.roles[size_t(r)].Same(s);
    if (set) continue;
    const Moving m = {&w, i, t.start[i], t.now[i], t.low[i], t.high[i], t.side[i]};
    if (!out || m.Travel() > out->Travel()) out = m;
  }
  return out;
}

void Setup::Report(const Wheel& w) {
  std::lock_guard lock(mutex_);
  if (theirs_ && left_) return;
  if (untouched_ && (step_ == Step::kMenus || ((step_ == Step::kWait || step_ == Step::kWho) && !main_)) && Resume()) return;
  // A controller, seen by DirectInput as well: it answers by Led alone. Unless the wheel has something of it.
  if (step_ != Step::kWait && pads_.contains(w.Model()) && !w.driving && !w.listed && w.Model() != main_ &&
      std::none_of(set_.roles.begin(), set_.roles.end(), [&](const Source& s) { return s.kind && s.device == w.Model(); }))
    return;
  if (step_ == Step::kWait) return Touched(w);
  if (Tried()) {
    if (options_.Asking() != Options::kNoExtra && in_front_) {
      bool known = false;
      {
        std::lock_guard one(w.mutex);
        known = teach_.Follow(w, log_);
      }
      Taught(known);
    } else if (options_.asking && in_front_) {
      if (const Control* const c = pick_.Follow(w, log_)) KeyIs(w, *c);
    }
    return MenuKeys();
  }
  auto at = tracks_.find(w.id);
  if (at == tracks_.end()) {  // plugged since the question began
    Track t = TrackOf(w);
    t.started.assign(w.axes.size(), false);
    t.down.assign(w.buttons.size(), false);
    t.hat.assign(w.hats.size(), 0);
    at = tracks_.emplace(w.id, std::move(t)).first;
  }
  const std::optional<Source> released = Follow(w, at->second);
  if (step_ == Step::kWho) {
    if (released && in_front_ && shown_) Who(Setting::kByWheel);
    return;
  }
  if (released && released->Same(set_.roles[kPause]) && CanPass()) return Pass();
  if (again_ && released && released->Same(before_.roles[kCarNames])) return EndAgain(false);
  if (menus_only_ && released && released->Same(set_.roles[kCarNames])) return LeaveMenus();
  if (released && released->Same(set_.roles[kCarNames])) {
    log_(false, "PGR4 wheel setup: left by BACK, nothing kept");
    left_ = true;
    return;
  }
  if (step_ == Step::kMenus) {  // buttons alone (Tazz, 30/12/2026: « on prend que des boutons »); a hat is the d-pad
    if (released && (released->kind == Source::kButton || IsPad(role_))) return Set(*released);
    if (IsPad(role_))
      if (const std::optional<Source> stick = Stick(w, at->second)) Set(*stick);
    return;
  }
  // Asked again, a driving's key: the steering or a pedal is no answer, nor what moves with it, until all is let go.
  Track& track = at->second;
  const bool pedal = again_ && step_ == Step::kButtons && PedalMoved(w, track);
  if (pedal) {
    bool back = true;
    for (size_t i = 0; i < w.axes.size(); ++i)
      back &= !track.started[i] || w.Steers(i) || std::abs(track.now[i] - track.start[i]) <= kNear;
    if (back) {
      track.low = track.high = track.now;
      for (size_t i = 0; i < w.axes.size(); ++i)
        if (w.Steers(i)) track.start[i] = track.now[i];
    }
  }
  const std::optional<Moving> m = pedal ? std::nullopt : Farthest(w, track);
  const bool moved = m && m->Travel() >= kMoved;
  if (step_ == Step::kSteering) {
    if (!moved || !m->side || std::abs(m->now) > kNear) return;
    const bool left_low = m->side < 0;
    if (left_low ? m->high < kMoved : m->low > -kMoved) return;  // the other side is still to come
    if (again_ && w.Model() != main_) return;                    // the setting is this wheel's
    if (!again_) MainIs(w);
    log_(false, std::format("PGR4 wheel setup: turned from {} to {}", m->low, m->high));
    Set(From(w, Source::kAxis, w.axes[m->axis], left_low ? kAxisLow : kAxisHigh, left_low ? kAxisHigh : kAxisLow));
    return;
  }
  if (moved) {
    if (std::abs(m->now - m->start) <= kNear)
      return Set(From(w, Source::kAxis, w.axes[m->axis], m->start, m->high - m->start > m->start - m->low ? m->high : m->low));
    if (step_ != Step::kButtons) return;  // a pedal's own button, pressed with it, is not the pedal
  }
  if (released && (step_ == Step::kButtons || released->kind == Source::kButton)) Set(*released);  // no pedal is a hat
}

// The wheel is this one: what the menus' keys took from it is its own.
void Setup::MainIs(const Wheel& w) {
  main_ = w.Model();
  base_ = wheels_.Of(w);
  set_.name = w.name;
  for (Source& s : set_.roles)
    if (s.device == main_) s.device = 0;
}

Source Setup::From(const Wheel& w, Source::Kind kind, const Control& c, int32_t from, int32_t to) const {
  return {kind, w.Model() == main_ ? 0 : w.Model(), c.Number(), c.page, c.usage, from, to};
}

int Setup::TakenBy(const Source& s) const {
  for (int r = 0; r < kRoles; ++r) {
    if (Clash(r, set_.roles[size_t(r)], role_, s)) return r;
  }
  return -1;
}

// Up and down are the two ways of one axis of a stick, left and right of its other one. One way alone is something else
// that moved: a pedal set whose two pedals are one axis, at rest at its middle, and of which nothing says so.
bool Setup::Unpaired(const Source& s) const {
  if (role_ != kPadDown && role_ != kPadRight) return false;
  const Source& other = set_.roles[size_t(kAsked[at_ - 1])];
  return (other.kind == Source::kAxis || s.kind == Source::kAxis) && !other.Same(s);
}

void Setup::Set(const Source& s) {
  if (again_) return SetAgain(s);
  untouched_ = false;
  if (const int by = TakenBy(s); by >= 0) {
    // The steering or a pedal, answered a second time with an axis the d-pad has: it is the d-pad that is wrong. This one
    // is known from here on (Drives), and the d-pad is asked again, then these.
    if (s.kind == Source::kAxis && IsPad(by) && role_ <= kBrake && note_ == Note::kTaken && note_role_ == by) {
      log_(false, std::format("PGR4 wheel setup: {} is {}, twice: the d-pad is asked again", Text(s), kRoleTexts[role_]));
      set_.roles[size_t(role_)] = s;
      for (int r = kPadUp; r <= kPadRight; ++r) set_.roles[size_t(r)] = {};
      at_ = size_t(std::find(std::begin(kAsked), std::end(kAsked), int(kPadUp)) - std::begin(kAsked));
      role_ = kPadUp;
      step_ = Step::kMenus;
      note_ = Note::kNone;
      return Begin();
    }
    log_(false, std::format("PGR4 wheel setup: {}: {} is the {} already", kRoleTexts[role_], Text(s), kRoleTexts[by]));
    note_ = Note::kTaken;
    note_role_ = by;
    return Begin();
  }
  if (Unpaired(s)) {
    log_(false, std::format("PGR4 wheel setup: {} = {}: not the axis of {} ({}), which is asked again", kRoleTexts[role_],
                            Text(s), kRoleTexts[kAsked[at_ - 1]], Text(set_.roles[size_t(kAsked[at_ - 1])])));
    role_ = kAsked[--at_];
    set_.roles[size_t(role_)] = {};
    note_ = Note::kNone;
    return Begin();
  }
  set_.roles[size_t(role_)] = s;
  if (role_ == kPadUp && s.kind == Source::kHat)  // a hat: its four ways at once
    for (;; role_ = kAsked[++at_]) {
      Source way = s;
      way.from = int32_t(kRoleButton[role_]);
      set_.roles[size_t(role_)] = way;
      if (role_ == kPadRight) break;
    }
  log_(false, std::format("PGR4 wheel setup: {} = {}", kRoleTexts[role_], Text(set_.roles[size_t(role_)])));
  Next();
}

void Setup::Moved() {
  for (const WheelPtr& w : wheels_.Opened()) {
    const auto at = tracks_.find(w->id);
    if (at == tracks_.end()) continue;
    const Track& t = at->second;
    for (size_t i = 0; i < w->axes.size(); ++i)
      if (t.started[i] && std::max(t.high[i] - t.start[i], t.start[i] - t.low[i]) >= kMoved)
        moved_.insert({w->Model(), w->axes[i].Number()});
  }
}

Setup::Step Setup::StepOf(int role) {
  return role == kSteering      ? Step::kSteering
         : role == kAccelerator ? Step::kAccelerator
         : role == kBrake       ? Step::kBrake
         : role == kRoles       ? Step::kTry
         : IsDrivingKey(role)   ? Step::kButtons
                                : Step::kMenus;
}

void Setup::Next() {
  note_ = Note::kNone;
  if (role_ <= kBrake) Moved();
  ++at_;
  role_ = at_ < kQuestions ? kAsked[at_] : int(kRoles);
  if (menus_only_ && role_ == kSteering) return MenusAsked();
  step_ = StepOf(role_);
  if (step_ == Step::kTry) {
    step_ = Arrived();
    // The options' key, not asked for: as it was, unless its button has just been given to something.
    // The lever's gears and the clutch too.
    for (int r = kOptionsKey; r < kRoles; ++r)
      if (const Source& had = base_.roles[size_t(r)];
          (r == kOptionsKey || IsExtra(r)) && had.kind && !set_.roles[size_t(r)].kind && UsedBy(set_, had, r) < 0)
        set_.roles[size_t(r)] = had;
    // The menus' keys as well, not asked for with a controller or the keyboard: those its player had given this wheel.
    const Setting kept = ByPad() ? SettingOf(main_) : Setting();
    for (int r = kPause; r <= kMenuRight; ++r) {
      const Source& had = kept.roles[size_t(r)];
      if (r == kOptionsKey || !had.kind || set_.roles[size_t(r)].kind) continue;
      bool clash = false;
      for (int o = 0; o < kRoles; ++o) clash |= Clash(o, set_.roles[size_t(o)], r, had);
      if (!clash) set_.roles[size_t(r)] = had;
    }
    wheels_.Use(main_, set_);
    keys_ = KeysHeld(false), drive_ = KeysHeld(true);
    log_(false, std::format("PGR4 wheel setup: \"{}\" ({:04X}:{:04X}): all asked, to be tried", set_.name, main_ >> 16,
                            main_ & 0xFFFF));
  }
  Begin();
}

void Setup::Begin() {
  tracks_.clear();
  if (Tried() || step_ == Step::kWait) return;
  for (const WheelPtr& w : wheels_.Opened()) {
    std::lock_guard lock(w->mutex);
    Track t = TrackOf(*w);
    for (size_t i = 0; i < t.now.size(); ++i)
      if (t.started[i]) Rest(*w, t, i);
    tracks_.emplace(w->id, std::move(t));
  }
}

// ---------------------------------------------------------------------------------------------
// One of a list asked for again.

void Setup::AskAgain(int role) {
  untouched_ = false;
  before_ = set_;
  again_ = true;
  role_ = role;
  at_ = size_t(std::find(std::begin(kAsked), std::end(kAsked), role) - std::begin(kAsked));
  step_ = StepOf(role);
  note_ = Note::kNone;
  // Where a pedal is let go is known: one held as this begins is not there.
  for (const int r : {kAccelerator, kBrake, kHandbrake, kClutch})
    if (const Source& s = set_.roles[size_t(r)]; s.kind == Source::kAxis)
      rests_.insert_or_assign({s.device ? s.device : main_, s.number}, s.from);
  if (IsPad(role))
    for (int r = kPadUp; r <= kPadRight; ++r) set_.roles[size_t(r)] = {};
  log_(false, std::format("PGR4 wheel setup: {} asked again, it was {}", kRoleTexts[role], Text(before_.roles[size_t(role)])));
  Begin();
}

bool Setup::PedalMoved(const Wheel& w, const Track& t) const {
  for (const int r : {kSteering, kAccelerator, kBrake, kClutch}) {
    const Source& s = set_.roles[size_t(r)];
    if (s.kind != Source::kAxis || (s.device ? s.device : main_) != w.Model()) continue;
    for (size_t i = 0; i < w.axes.size(); ++i)
      if (t.started[i] && w.axes[i].Number() == s.number && std::max(t.high[i] - t.start[i], t.start[i] - t.low[i]) > kNear)
        return true;
  }
  return false;
}

void Setup::SetAgain(const Source& s) {
  if (IsPad(role_)) {  // as the first time: a hat's four ways at once, else one after the other
    for (int r = kPadUp; r < role_; ++r)
      if (Clash(r, set_.roles[size_t(r)], role_, s)) {
        note_ = Note::kTaken, note_role_ = r;
        return Begin();
      }
    if (Unpaired(s)) {
      role_ = kAsked[--at_];
      set_.roles[size_t(role_)] = {};
      note_ = Note::kNone;
      return Begin();
    }
  }
  set_.roles[size_t(role_)] = s;
  if (role_ == kPadUp && s.kind == Source::kHat) {
    for (int r = kPadUp; r <= kPadRight; ++r) {
      set_.roles[size_t(r)] = s;
      set_.roles[size_t(r)].from = int32_t(kRoleButton[r]);
    }
  } else if (IsPad(role_) && role_ != kPadRight) {
    role_ = kAsked[++at_];
    note_ = Note::kNone;
    return Begin();
  }
  const int by = Exchange();
  if (by == -2) {  // what has it cannot do with what this one had: as it was, asked again
    log_(false, std::format("PGR4 wheel setup: {}: {} is the {} already, which cannot have {}", kRoleTexts[role_], Text(s),
                            kRoleTexts[note_role_], Text(before_.roles[size_t(role_)])));
    set_ = before_;
    note_ = Note::kTaken;
    if (IsPad(role_)) {
      role_ = kPadUp;
      at_ = size_t(std::find(std::begin(kAsked), std::end(kAsked), role_) - std::begin(kAsked));
      for (int r = kPadUp; r <= kPadRight; ++r) set_.roles[size_t(r)] = {};
    }
    return Begin();
  }
  note_ = by < 0 ? Note::kNone : Note::kSwapped;
  if (by >= 0) note_role_ = by;
  std::string others;
  if (by >= 0) others = std::format(", exchanged: {} = {}", kRoleTexts[by], Text(set_.roles[size_t(by)]));
  for (const int r : also_) others += std::format(", {} = {}", kRoleTexts[r], Text(set_.roles[size_t(r)]));
  log_(false, std::format("PGR4 wheel setup: {} = {}{}", kRoleTexts[role_], Text(set_.roles[size_t(role_)]), others));
  EndAgain(true);
}

int Setup::Exchange() {
  const int first = IsPad(role_) ? int(kPadUp) : role_, last = IsPad(role_) ? int(kPadRight) : role_;
  const auto asked = [&](int r) { return r >= first && r <= last; };
  const auto& was = before_.roles;
  auto& now = set_.roles;
  // What it has and had not, what it had and has not: one for the other.
  const auto among = [&](const auto& roles, const Source& s) {
    return std::any_of(roles.begin() + first, roles.begin() + last + 1, [&](const Source& one) { return OneWay(one, s); });
  };
  std::vector<Source> given, spare;
  for (int r = first; r <= last; ++r) {
    if (!among(was, now[size_t(r)])) given.push_back(now[size_t(r)]);
    if (was[size_t(r)].kind && !among(now, was[size_t(r)])) spare.push_back(was[size_t(r)]);
  }
  const auto pedals = [&](const Source& s) {
    return was[kSteering].Same(s) || was[kAccelerator].Same(s) || was[kBrake].Same(s) || was[kClutch].Same(s);
  };
  // One of them of both the menus and the driving: what has the two controls in either is concerned.
  bool all = OfBoth(role_);
  for (int r = 0; r < kRoles; ++r)
    for (const Source& s : given) all |= !asked(r) && OfBoth(r) && OneWay(was[size_t(r)], s);
  const std::span<const int> list = List();
  const auto listed = [&](int r) { return std::find(list.begin(), list.end(), IsPad(r) ? int(kPadUp) : r) != list.end(); };
  std::vector<std::pair<int, int>> changed;  // what had it before what had the other one, those of the list first
  also_.clear();
  for (int r = 0; r < kRoles; ++r) {
    const Source& had = was[size_t(r)];
    if (asked(r) || !had.kind || !(all || Together(r, role_))) continue;
    for (size_t i = 0; i < given.size(); ++i) {
      const bool gives = OneWay(had, given[i]), takes = i < spare.size() && OneWay(had, spare[i]);
      if (!gives && !takes) continue;
      const Source to = takes ? given[i] : i < spare.size() ? spare[i] : Source();
      if (role_ == kSteering || !MayHave(r, to, had, pedals(to))) return note_role_ = r, -2;
      now[size_t(r)] = to;
      changed.push_back({(gives ? 0 : 2) + (listed(r) ? 0 : 1), r});
      break;
    }
  }
  for (int a = 0; a < kRoles; ++a)  // nothing for two of them that was not
    for (int b = 0; b < kRoles; ++b)
      if (Clash(a, now[size_t(a)], b, now[size_t(b)]) && !Clash(a, was[size_t(a)], b, was[size_t(b)]))
        return note_role_ = asked(a) ? b : a, -2;
  // What nothing has any more would still do what its driver's name says.
  std::vector<Source> unused;
  for (const std::vector<Source>* const from : {&before_.unused, &spare})
    for (const Source& s : *from) {
      const auto same = [&](const Source& one) { return one.kind && one.Same(s); };
      if (std::none_of(now.begin(), now.end(), same) && std::none_of(unused.begin(), unused.end(), same)) unused.push_back(s);
    }
  set_.unused = std::move(unused);
  if (changed.empty()) return -1;
  std::sort(changed.begin(), changed.end());
  for (size_t i = 1; i < changed.size(); ++i) also_.push_back(changed[i].second);
  return changed[0].second;
}

void Setup::EndAgain(bool changed) {
  if (!changed) {
    log_(false, std::format("PGR4 wheel setup: {} left as it was, by BACK", kRoleTexts[role_]));
    set_ = before_;
    note_ = Note::kNone;
  } else if (role_ <= kBrake) {
    Moved();
  }
  again_ = false;
  step_ = Step::kList;
  at_ = kQuestions;
  role_ = kRoles;
  detected_ = -1;
  wheels_.Use(main_, set_);
  if (changed) Kept();
  keys_ = KeysHeld(false), drive_ = KeysHeld(true);
  Begin();
}

// ---------------------------------------------------------------------------------------------
// The player's keys.

bool Setup::Resume() {
  std::vector<WheelPtr> all = wheels_.Opened();
  std::stable_partition(all.begin(), all.end(), [&](const WheelPtr& w) { return first_ && w->Model() == first_; });
  for (const WheelPtr& w : all) {
    const Setting kept = wheels_.Kept(*w);
    if (!Whole(kept)) continue;
    main_ = w->Model();
    base_ = set_ = kept;
    set_.name = w->name;
    const bool gauge = kept.roles[kGauge].kind != Source::kNone;
    at_ = gauge ? kQuestions : size_t(std::find(std::begin(kAsked), std::end(kAsked), int(kGauge)) - std::begin(kAsked));
    role_ = gauge ? int(kRoles) : int(kGauge);
    if (kept.menus != Setting::kNotSaid) asks_ = false;  // said already
    step_ = waits_ && (asks_ || !gauge) ? Step::kWait : asks_ ? Step::kWho : gauge ? Arrived() : Step::kButtons;
    keys_ = KeysHeld(false), drive_ = KeysHeld(true);
    log_(false, std::format("PGR4 wheel setup: \"{}\" ({:04X}:{:04X}) is set already, {}", w->name, main_ >> 16,
                            main_ & 0xFFFF, asks_ ? "but for what leads the menus" : gauge ? "to be tried" : "but for the cockpit's gauge"));
    Begin();
    return true;
  }
  return false;
}

// Those that do not count until they are let go.
uint32_t Setup::KeysHeld(bool driving) const {
  const WheelPtr w = Main();
  return (w ? w->Read(!driving || lever_back_up_, driving).buttons : 0) | (!driving && Hears() ? pad_ : 0);
}

// The menu and its lists: a line picked by the d-pad, done by A. START closes the menu, B as well, and goes back from a list.
void Setup::Leads(uint32_t pressed) {
  const int move = (pressed & kDown ? 1 : 0) - (pressed & kUp ? 1 : 0);
  int& line = step_ == Step::kMenu ? line_ : at_line_;
  const std::span<const Line> menu = Menu();
  const int lines = step_ == Step::kMenu ? int(menu.size()) : int(List().size());
  if (const int to = std::clamp(line + move, 0, lines - 1); to != line) line = to, note_ = Note::kNone;
  if (step_ == Step::kList) {
    if (pressed & kB) {
      step_ = Step::kMenu;
      note_ = Note::kNone;
      if (edits_) left_ = true;  // the game's options are behind
    } else if (pressed & kA) {
      AskAgain(List()[size_t(at_line_)]);
    }
    return;
  }
  const Line picked = menu[size_t(line_)];
  if (pressed & (kStart | kB) || (pressed & kA && picked == Line::kGoOn)) {
    step_ = Step::kTry;
    note_ = Note::kNone;
    log_(false, "PGR4 wheel setup: the trial goes on");
  } else if (pressed & kA && picked == Line::kKeep) {
    if (Save()) left_ = true;
  } else if (pressed & (kA | kLeft | kRight) && picked == Line::kPads) {
    if (!ByPad()) return Pads(true);
    step_ = Step::kSure;
    note_ = Note::kNone;
    log_(false, "PGR4 wheel setup: a controller and the keyboard out of the menus, to be confirmed");
  } else if (pressed & kA) {
    race_ = picked == Line::kRaceKeys;
    at_line_ = 0;
    step_ = Step::kList;
    note_ = Note::kNone;
    log_(false, std::format("PGR4 wheel setup: the list of the {} keys", race_ ? "driving's" : "menus'"));
  }
}

// While it is tried: as each goes down, as the game takes its own.
void Setup::MenuKeys() {
  const uint32_t down = KeysHeld(false), drive = KeysHeld(true);
  // Its window asks for the wheel alone while there is none (a race has its own end for its lists).
  uint32_t pressed = in_front_ && (edits_ || Main()) ? down & ~keys_ : 0;
  const uint32_t driven = in_front_ ? drive & ~drive_ : 0;
  keys_ = down;
  drive_ = drive;
  if (lists_ && (step_ == Step::kMenu || step_ == Step::kList)) return Leads(pressed);
  if (step_ == Step::kSure) {  // as the game's own: A yes, B no
    if (pressed & kA) return Pads(false);
    if (!(pressed & (kB | kBack | kStart))) return;
    step_ = Step::kMenu;
    return log_(false, "PGR4 wheel setup: a controller and the keyboard stay in the menus");
  }
  if (step_ == Step::kWelcome) {
    if (!shown_ || !(pressed & kA)) return;
    step_ = Step::kTry;
    return log_(false, "PGR4 wheel setup: the welcome closed, by A");
  }
  if (step_ == Step::kTry) {
    // START and BACK have the window's own answers.
    for (int r = kGearUp; r <= kPadRight; ++r)
      if (r != kPause && r != kCarNames && driven & kRoleButton[r]) detected_ = r;
    const WheelPtr w = in_front_ ? Main() : nullptr;
    const Pad pad = w ? w->Read(lever_back_up_, true) : Pad();
    if (pad.gear != Pad::kNoLever) {
      if (const int was = std::exchange(gear_, pad.gear); gear_ != was && gear_) detected_ = gear_ < 0 ? int(kGearReverse) : kGear1 + gear_ - 1;
    }
    if (const bool was = std::exchange(clutch_, pad.clutch > 127); clutch_ && !was) detected_ = kClutch;
    if (pressed & kStart) {
      step_ = Step::kMenu;
      line_ = 0;
      note_ = Note::kNone;
      log_(false, "PGR4 wheel setup: the menu, by START");
    } else if (pressed & (kBack | kOpenOptions) && !options_.all.empty()) {
      step_ = Step::kOptions;
      KnowExtras();
      options_.Open();
      log_(false, std::format("PGR4 wheel setup: the options, by {}", pressed & kBack ? "BACK" : "their key"));
    }
  } else if (step_ == Step::kOptions) {
    const Options::Did did = options_.Keys(pressed, keys_, Clock::now());
    if (did == Options::Did::kAsks && options_.Asking() == Options::kNoExtra) {
      log_(false, "PGR4 wheel setup: a button for the options in a race");
      pick_.Begin(wheels_.Opened(), main_, set_);
    } else if (did == Options::Did::kAsks) {
      const bool lever = options_.Asking() == Options::kHLever;
      log_(false, lever ? "PGR4 wheel setup: the gears of a lever" : "PGR4 wheel setup: a clutch");
      teach_.Begin(lever ? Teach::kLever : Teach::kPedal, wheels_.Opened(), main_, set_, options_.gears, lever_back_up_);
      Taught(false);
    } else if (did == Options::Did::kPasses) {
      Taught(teach_.Pass());
    } else if (did == Options::Did::kAccepts) {
      teach_.Accept();
      Taught(false);
    } else if (did == Options::Did::kClosed) {
      step_ = Step::kTry;
      std::string values;
      for (const Options::Choice& one : options_.all) values += std::format(" {}", one.value);
      log_(false, std::format("PGR4 wheel setup: the options closed, by {}:{}", pressed & kBack ? "BACK" : "their key", values));
    }
  } else if (pressed & kStart) {
    step_ = Step::kTry;
    log_(false, "PGR4 wheel setup: the trial goes on");
  } else if (pressed & kA) {
    if (Save()) left_ = true;
  } else if (pressed & kY) {
    Again();
  } else if (pressed & kB) {
    log_(false, "PGR4 wheel setup: left by B, nothing kept");
    left_ = true;
  }
}

void Setup::KeyIs(const Wheel& w, const Control& c) {
  const Source s = From(w, Source::kButton, c, 0, 0);
  {
    std::lock_guard lock(w.mutex);
    options_.taken_by = UsedBy(set_, s, c, lever_back_up_);
  }
  if (options_.taken_by >= 0) {
    log_(false, std::format("PGR4 wheel setup: options in a race: {} is the {} already", Text(s), kRoleTexts[options_.taken_by]));
    return;
  }
  set_.roles[kOptionsKey] = s;
  wheels_.Use(main_, set_);
  keys_ = KeysHeld(false), drive_ = KeysHeld(true);
  options_.asking = false;
  std::string problem;
  const bool kept = KeepRoles(file_, main_, {{int(kOptionsKey), s}}, &problem);
  options_.saved = problem.empty();
  log_(!problem.empty(), std::format("PGR4 wheel setup: options in a race = {}, {}", Text(s),
                                     kept ? "kept" : problem.empty() ? "to be kept with the rest" : "not kept: " + problem));
}

void Setup::Taught(bool known) {
  options_.Teaches(teach_, known);
  if (!known || !options_.all[size_t(options_.at)].set) return;
  for (const auto& [role, s] : teach_.Found()) set_.roles[size_t(role)] = s;
  wheels_.Use(main_, set_);
  keys_ = KeysHeld(false), drive_ = KeysHeld(true);
  std::string problem;
  const bool kept = KeepRoles(file_, main_, teach_.Found(), &problem);
  options_.saved = problem.empty();
  log_(!problem.empty(), std::format("PGR4 wheel setup: these are {}",
                                     kept ? "kept" : problem.empty() ? "to be kept with the rest" : "not kept: " + problem));
}

void Setup::KnowExtras() {
  if (const WheelPtr w = Main()) options_.Know(wheels_.ExtrasOf(*w));
}

bool Setup::CanPass() const {
  if (Tried() || again_ || step_ == Step::kWait || step_ == Step::kWho) return false;
  if (!set_.roles[kPause].kind && !ByPad() && !menus_only_) return false;
  return step_ != Step::kSteering || Default();
}

void Setup::Pass() {
  untouched_ = false;
  if (step_ == Step::kSteering) MainIs(*Default());
  if (!main_) {  // the menus' keys: which wheel is not said yet
    const WheelPtr w = Default();
    base_ = w ? wheels_.Of(*w) : Setting();
    for (Source& s : base_.roles)
      if (s.kind && !s.device) s.device = w->Model();
  }
  if (Unpaired({})) role_ = kAsked[--at_];  // one way of an axis alone: as it was as well
  // The d-pad is one line: what is left of it at once.
  for (const int last = IsPad(role_) ? int(kPadRight) : role_;; role_ = kAsked[++at_]) {
    const Source& s = base_.roles[size_t(role_)];
    if (set_.roles[size_t(role_)].kind) set_.roles[size_t(role_)] = {};
    if (TakenBy(s) < 0) set_.roles[size_t(role_)] = s;
    log_(false, std::format("PGR4 wheel setup: {} passed: {}", kRoleTexts[role_], Text(set_.roles[size_t(role_)])));
    if (role_ == last) break;
  }
  Next();
}

void Setup::Again() {
  log_(false, "PGR4 wheel setup: again from the first question");
  untouched_ = false;
  asks_ = g_asks_who.load(std::memory_order_relaxed);
  step_ = asks_ ? Step::kWho : Step::kMenus;
  at_ = 0;
  role_ = kAsked[0];
  note_ = Note::kNone;
  main_ = 0;
  base_ = set_ = {};
  moved_.clear();
  rests_.clear();
  Begin();
}

bool Setup::Save() {
  std::string problem;
  Settings all = ReadSettings(file_, &problem);  // the other wheels'
  if (!problem.empty()) log_(true, std::format("PGR4 wheel setup: the file as it was: {}: left out", problem));
  all[main_] = set_;
  const bool written = WriteSettings(file_, all, &problem);
  if (written) {
    keeps_ = true;
    log_(false, std::format("PGR4 wheel setup: \"{}\" ({:04X}:{:04X}) kept", set_.name, main_ >> 16, main_ & 0xFFFF));
  } else {
    log_(true, std::format("PGR4 wheel setup: not kept: {}", problem));
    note_ = Note::kNotSaved;
  }
  return written;
}

// ---------------------------------------------------------------------------------------------
// What is shown and given.

Setting Setup::SettingOf(uint32_t model) const {
  for (const WheelPtr& w : wheels_.Opened())
    if (w->Model() == model) return wheels_.Kept(*w);
  return {};
}

WheelPtr Setup::Main() const {
  for (const WheelPtr& w : wheels_.Opened())
    if (w->Model() == main_) return w;
  return nullptr;
}

bool Setup::Something() const {
  const std::vector<WheelPtr> all = wheels_.Opened();
  return std::any_of(all.begin(), all.end(),
                     [&](const WheelPtr& w) { return w->driving || w->listed || !pads_.contains(w->Model()); });
}

WheelPtr Setup::Default() const {
  for (const WheelPtr& w : wheels_.Opened())
    if (wheels_.Of(*w).roles[kSteering].kind) return w;
  return nullptr;
}

WheelPtr Setup::Driven() const {
  std::lock_guard lock(mutex_);
  return Tried() || again_ ? Main() : nullptr;
}

const Control* Setup::Find(const Source& s, WheelPtr& device) const {
  return ControlOf(wheels_.Opened(), main_, s, &device);
}

double Setup::Level(const Source& s) const {
  WheelPtr device;
  const Control* const c = Find(s, device);
  if (!c) return 0.0;
  std::lock_guard lock(device->mutex);
  if (!device->readable) return 0.0;
  if (s.kind == Source::kAxis) return device->Sent(c->offset) ? Way(device->Axis(c->offset), s.from, s.to) : 0.0;
  if (s.kind == Source::kHat) return device->Hat(c->offset) & uint32_t(s.from) ? 1.0 : 0.0;
  return device->Down(c->offset) ? 1.0 : 0.0;
}

Source Setup::Has(int role) const {
  std::lock_guard lock(mutex_);
  return set_.roles[size_t(role)];
}

std::wstring Setup::NamedAs(const Source& source) const {
  std::lock_guard lock(mutex_);
  WheelPtr device;
  const Control* const c = Find(source, device);
  return c ? c->name : std::wstring();
}

bool Setup::PlayStation() const {
  std::lock_guard lock(mutex_);
  if (!main_) return PlayStationKeys(wheels_.Opened());
  const WheelPtr w = Main();
  return w && PlayStationKeys({w});
}

Setup::View Setup::Look(bool lever_back_up) {
  std::lock_guard lock(mutex_);
  if (step_ == Step::kWait) Wait();
  View v;
  v.step = step_;
  v.role = role_;
  v.note = note_;
  v.note_role = note_role_;
  if (note_ == Note::kSwapped) v.also = also_;
  v.lists = lists_;
  v.race = race_;
  v.again = again_;
  v.line = step_ == Step::kList || again_ ? at_line_ : line_;
  const std::vector<WheelPtr> all = wheels_.Opened();
  v.plugged = main_ ? Main() != nullptr : Something();
  v.can_pass = CanPass();
  v.by_pad = ByPad();
  v.pads_too = Hears();
  {
    Setting own = set_;
    own.menus = Setting::kByWheel;
    v.menus_known = Whole(own);
  }
  v.menus_only = menus_only_;
  v.can_leave = !Tried() && step_ != Step::kWait && step_ != Step::kWho &&
                (Theirs() || menus_only_ || (again_ ? before_ : set_).roles[kCarNames].kind);
  if (step_ == Step::kWait) {
    const auto left = still_ == Clock::time_point{} ? kStill : kStill - (Clock::now() - still_);
    v.seconds = std::clamp(int(std::chrono::ceil<std::chrono::seconds>(left).count()), 1, int(kStill.count()));
  }
  if (step_ == Step::kMenus || step_ == Step::kWait || step_ == Step::kWho) return v;
  if (Tried()) {
    const WheelPtr w = Main();
    if (step_ == Step::kOptions) KnowExtras();
    // A key held says nothing more: here, each frame. The wheel gone or the game's window behind: let go.
    if (step_ == Step::kOptions) options_.Hold(w && in_front_ ? keys_ : 0, Clock::now());
    v.options = options_;
    if (!w) return v;
    const Pad pad = w->Read(lever_back_up, true);
    v.steering = pad.steering / 32768.0;
    v.pedals[0] = pad.accelerator / 255.0;
    v.pedals[1] = pad.brake / 255.0;
    for (int r = kGearUp; r <= kPadRight; ++r)
      if (pad.buttons & kRoleButton[r]) v.pressed |= 1u << r;
    if (step_ == Step::kTry) {
      v.detected = detected_;
      v.held = detected_ == kClutch       ? pad.clutch > 127
               : detected_ == kGearReverse ? pad.gear == -1
               : detected_ >= kGear1       ? pad.gear == detected_ - kGear1 + 1
                                           : detected_ >= 0 && v.pressed & 1u << detected_;
    }
    return v;
  }
  // The axis that moves, over the way to the end of its values it went toward.
  std::optional<Moving> best;
  for (const WheelPtr& w : all) {
    const auto at = tracks_.find(w->id);
    if (at == tracks_.end()) continue;
    const std::optional<Moving> m = Farthest(*w, at->second);
    if (m && (!best || m->Travel() > best->Travel())) best = m;
  }
  if (step_ == Step::kSteering && best) {
    v.steering = best->now / 32768.0 * (best->side > 0 ? -1.0 : 1.0);
    v.left = best->side != 0;
    v.right = best->side < 0 ? best->high >= kMoved : best->side > 0 && best->low <= -kMoved;
  }
  if (step_ == Step::kSteering && (!best || best->Travel() < kMoved))
    for (const WheelPtr& w : all) {
      const auto at = tracks_.find(w->id);
      for (size_t i = 0; at != tracks_.end() && i < w->axes.size(); ++i) v.centre |= LeftTurned(*w, at->second, i);
    }
  if (step_ == Step::kBrake) v.pedals[0] = Level(set_.roles[kAccelerator]);
  if ((step_ == Step::kAccelerator || step_ == Step::kBrake) && best) {
    const bool up = best->high - best->start > best->start - best->low;
    v.pedals[step_ == Step::kBrake] = Way(best->now, best->start, up ? kAxisHigh : kAxisLow);
  }
  return v;
}

Pad Setup::Read(bool lever_back_up) {
  lever_back_up_ = lever_back_up;
  std::lock_guard lock(mutex_);
  const bool driving = step_ == Step::kTry;
  const WheelPtr w = driving ? Main() : nullptr;
  Pad out = w ? w->Read(lever_back_up, true) : Pad();
  out.buttons = uint16_t(turn_.Of(out.buttons, driving));
  return out;
}
}  // namespace pgr4::wheel
