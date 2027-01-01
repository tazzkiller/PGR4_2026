// Racing wheels read through DirectInput: src/wheel_input.h.
#include "wheel_input.h"

#include <dbt.h>

#include <charconv>
#include <fstream>
#include <iterator>
#include <string_view>

namespace pgr4::wheel {
namespace {
double MsSince(Clock::time_point from) {
  return std::chrono::duration<double, std::milli>(Clock::now() - from).count();
}

constexpr uint16_t kLogitech = 0x046D;

std::string Utf8(const wchar_t* text) {
  const int size = WideCharToMultiByte(CP_UTF8, 0, text, -1, nullptr, 0, nullptr, nullptr);
  std::string out(size > 0 ? size_t(size) : 1, '\0');
  if (size > 0) WideCharToMultiByte(CP_UTF8, 0, text, -1, out.data(), size, nullptr, nullptr);
  out.pop_back();
  return out;
}
bool SameText(const wchar_t* a, const wchar_t* b) {
  return CompareStringOrdinal(a, -1, b, -1, TRUE) == CSTR_EQUAL;
}

// The names Logitech's driver gives, and the console's buttons they stand for (a PlayStation pad's
// Cross where the Xbox's A is, and so on). The lever's two: Wheel::Read.
struct Named {
  const wchar_t* name;
  uint32_t button;
};
constexpr Named kNames[] = {
    {L"Cross", kA},
    {L"Circle", kB},
    {L"Square", kX},
    {L"Triangle", kY},
    {L"Right Paddle (R1)", kRightShoulder},
    {L"Left Paddle (L1)", kLeftShoulder},
    {L"Select", kBack},
    {L"Start", kStart},
    {L"Horn", kB},  // the game's own wheel has there what its code calls Horn: the taunt
    {L"Shifter Backwards", kLeverBack},
    {L"Shifter Forwards", kLeverForward},
    {L"PS Button", kGuide},
};

BOOL CALLBACK AddInstance(const DIDEVICEINSTANCEW* found, void* list) {
  static_cast<std::vector<DIDEVICEINSTANCEW>*>(list)->push_back(*found);
  return DIENUM_CONTINUE;
}
BOOL CALLBACK AddControl(const DIDEVICEOBJECTINSTANCEW* found, void* wheel) {
  Wheel& w = *static_cast<Wheel*>(wheel);
  if (found->dwType & DIDFT_NODATA) return DIENUM_CONTINUE;
  Control c;
  c.type = found->dwType;
  c.name = found->tszName;
  c.page = found->wUsagePage;
  c.usage = found->wUsage;
  if (found->dwType & DIDFT_ABSAXIS) {
    w.axes.push_back(std::move(c));
  } else if (found->dwType & DIDFT_BUTTON) {
    for (const Named& n : kNames)
      if (SameText(n.name, c.name.c_str())) c.button = n.button;
    w.buttons.push_back(std::move(c));
  } else if (found->dwType & DIDFT_POV) {
    w.hats.push_back(std::move(c));
  }
  return DIENUM_CONTINUE;
}

// `object` 0: the whole device.
HRESULT SetRange(IDirectInputDevice8W* device, DWORD object, LONG low, LONG high) {
  DIPROPRANGE p = {};
  p.diph = {sizeof(p), sizeof(DIPROPHEADER), object, DIPH_BYID};
  p.lMin = low;
  p.lMax = high;
  return device->SetProperty(DIPROP_RANGE, &p.diph);
}

// ---------------------------------------------------------------------------------------------
// The settings' file: a part for each model, a line for each role.
//   ["046D:C29A"]
//   name = "Logitech Driving Force GT USB"
//   menus = "pad"                                   or "wheel": what leads the menus
//   steering = "axis 0 1:30 -32768 32767"           number, HID page:usage, full left, full right
//   accelerator = "axis 2 1:32 32767 -32768"        let go, pressed to the end
//   gear_up = "button 4 9:5"
//   pad_up = "hat 0 1:39 up"
//   menu_a = "button 0 9:1"                         the menus' own keys; none of them: the driving's do both
//   handbrake = "044F:B687 axis 1 1:31 -32768 32767"    another device's
constexpr const char* kRoleNames[kRoles] = {"steering", "accelerator", "brake",      "gear_up",  "gear_down",
                                            "handbrake", "horn",       "camera",     "look_back", "cockpit_gauge",
                                            "pause",     "car_names",  "pad_up",     "pad_down", "pad_left",
                                            "pad_right", "options",    "menu_a",     "menu_b",   "menu_x",
                                            "menu_y",    "menu_lb",    "menu_rb",    "clutch",   "gear_1",
                                            "gear_2",    "gear_3",     "gear_4",     "gear_5",   "gear_6",
                                            "gear_7",    "gear_reverse"};
constexpr const char* kKindNames[] = {"", "axis", "button", "hat"};
constexpr std::pair<const char*, uint32_t> kWays[] = {{"up", kUp}, {"down", kDown}, {"left", kLeft}, {"right", kRight}};

std::string_view Trimmed(std::string_view s) {
  const auto blank = [](char c) { return c == ' ' || c == '\t' || c == '\r'; };
  while (!s.empty() && blank(s.front())) s.remove_prefix(1);
  while (!s.empty() && blank(s.back())) s.remove_suffix(1);
  return s;
}
template <typename T>
bool Number(std::string_view s, T& out, int base = 10) {
  const auto end = std::from_chars(s.data(), s.data() + s.size(), out, base);
  return !s.empty() && end.ec == std::errc() && end.ptr == s.data() + s.size();
}
// "046D:C29A"
bool Pair(std::string_view s, uint16_t& a, uint16_t& b) {
  const size_t at = s.find(':');
  return at != std::string_view::npos && Number(s.substr(0, at), a, 16) && Number(s.substr(at + 1), b, 16);
}
// A text between quotes, then nothing but a comment.
bool Quoted(std::string_view s, std::string& out) {
  if (s.empty() || s.front() != '"') return false;
  out.clear();
  for (size_t i = 1; i < s.size(); ++i) {
    if (s[i] == '"') {
      const std::string_view rest = Trimmed(s.substr(i + 1));
      return rest.empty() || rest.front() == '#';
    }
    if (s[i] == '\\' && ++i == s.size()) return false;
    out += s[i];
  }
  return false;
}
bool ReadSource(std::string_view text, int role, Source& out) {
  std::vector<std::string_view> words;
  for (size_t at = 0; at < text.size();) {
    const size_t end = std::min(text.find(' ', at), text.size());
    if (end > at) words.push_back(text.substr(at, end - at));
    at = end + 1;
  }
  Source s;
  size_t i = 0;
  uint16_t vendor = 0, product = 0;
  if (!words.empty() && Pair(words[0], vendor, product)) {
    s.device = ModelOf(vendor, product);
    ++i;
  }
  if (words.size() < i + 3) return false;
  for (const Source::Kind kind : {Source::kAxis, Source::kButton, Source::kHat})
    if (words[i] == kKindNames[kind]) s.kind = kind;
  if (!s.kind || !Number(words[i + 1], s.number) || !Pair(words[i + 2], s.page, s.usage)) return false;
  i += 3;
  const auto on_axis = [](int32_t v) { return v >= kAxisLow && v <= kAxisHigh; };
  if (s.kind == Source::kAxis) {
    if (words.size() != i + 2 || !Number(words[i], s.from) || !Number(words[i + 1], s.to)) return false;
    if (!on_axis(s.from) || !on_axis(s.to) || s.from == s.to) return false;
  } else if (s.kind == Source::kHat) {
    if (words.size() != i + 1) return false;
    for (const auto& [name, way] : kWays)
      if (words[i] == name) s.from = int32_t(way);
    if (!s.from) return false;
  } else if (words.size() != i) {
    return false;
  }
  // The steering: an axis, its two ends on each side of its centre.
  if (role == kSteering && (s.kind != Source::kAxis || (s.from < 0) == (s.to < 0) || !s.from || !s.to)) return false;
  out = s;
  return true;
}
std::string WriteSource(const Source& s) {
  std::string out;
  if (s.device) out = std::format("{:04X}:{:04X} ", s.device >> 16, s.device & 0xFFFF);
  out += std::format("{} {} {:X}:{:X}", kKindNames[s.kind], s.number, s.page, s.usage);
  if (s.kind == Source::kAxis) out += std::format(" {} {}", s.from, s.to);
  for (const auto& [name, way] : kWays)
    if (s.kind == Source::kHat && uint32_t(s.from) == way) out += std::format(" {}", name);
  return out;
}
}  // namespace

Settings ReadSettings(const std::filesystem::path& file, std::string* problem) {
  if (problem) problem->clear();
  Settings out;
  std::error_code ec;
  if (!std::filesystem::exists(file, ec)) return out;
  std::ifstream in(file, std::ios::binary);
  if (!in) {
    if (problem) *problem = "it could not be read";
    return out;
  }
  const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
  const std::string_view all = std::string_view(text).starts_with("\xEF\xBB\xBF") ? std::string_view(text).substr(3) : text;
  Setting* part = nullptr;
  int number = 0;
  for (size_t at = 0; at < all.size();) {
    const size_t end = std::min(all.find('\n', at), all.size());
    const std::string_view line = Trimmed(all.substr(at, end - at));
    at = end + 1;
    ++number;
    if (line.empty() || line.front() == '#') continue;
    bool good = false;
    if (line.front() == '[') {
      part = nullptr;
      const size_t close = line.find(']');
      std::string_view name = close == std::string_view::npos ? std::string_view() : Trimmed(line.substr(1, close - 1));
      if (name.size() > 2 && name.front() == '"' && name.back() == '"') name = name.substr(1, name.size() - 2);
      uint16_t vendor = 0, product = 0;
      if (Pair(name, vendor, product)) {
        part = &out[ModelOf(vendor, product)];
        good = true;
      }
    } else if (const size_t equal = line.find('='); part && equal != std::string_view::npos) {
      const std::string_view key = Trimmed(line.substr(0, equal));
      std::string value;
      if (Quoted(Trimmed(line.substr(equal + 1)), value)) {
        if (key == "name") {
          part->name = value;
          good = true;
        }
        if (key == "menus") {
          part->menus = value == "pad" ? Setting::kByPad : value == "wheel" ? Setting::kByWheel : Setting::kNotSaid;
          good = part->menus != Setting::kNotSaid;
        }
        for (int role = 0; role < kRoles; ++role)
          if (key == kRoleNames[role]) good = ReadSource(value, role, part->roles[size_t(role)]);
        if (key == "unused") {
          good = true;
          for (size_t from = 0; from <= value.size();) {
            const size_t comma = std::min(value.find(',', from), value.size());
            Source one;
            if (ReadSource(std::string_view(value).substr(from, comma - from), kRoles, one)) {
              part->unused.push_back(one);
            } else {
              good = false;
            }
            from = comma + 1;
          }
        }
      }
    }
    if (!good && problem && problem->empty()) *problem = std::format("line {}: \"{}\"", number, line);
  }
  return out;
}

// Written aside then put in place: never half of one.
bool WriteSettings(const std::filesystem::path& file, const Settings& settings, std::string* problem) {
  std::string text =
      "# PROJECT GOTHAM RACING 4: what each control of a wheel is for, as PGR4Launcher's WHEEL wrote it.\n"
      "# A part for each model, by its USB vendor and product. A part taken away: that wheel as it was before.\n";
  for (const auto& [model, setting] : settings) {
    text += std::format("\n[\"{:04X}:{:04X}\"]\nname = \"", model >> 16, model & 0xFFFF);
    for (const char c : setting.name) {
      if (static_cast<unsigned char>(c) < 0x20) continue;
      if (c == '"' || c == '\\') text += '\\';
      text += c;
    }
    text += "\"\n";
    if (setting.menus != Setting::kNotSaid) text += std::format("menus = \"{}\"\n", setting.menus == Setting::kByPad ? "pad" : "wheel");
    for (int role = 0; role < kRoles; ++role)
      if (const Source& s = setting.roles[size_t(role)]; s.kind)
        text += std::format("{} = \"{}\"\n", kRoleNames[role], WriteSource(s));
    std::string unused;
    for (const Source& s : setting.unused) unused += (unused.empty() ? "" : ", ") + WriteSource(s);
    if (!unused.empty()) text += std::format("unused = \"{}\"\n", unused);
  }
  std::filesystem::path part = file;
  part += L".part";
  {
    std::ofstream out(part, std::ios::binary | std::ios::trunc);
    out << text;
    out.close();
    if (!out) {
      if (problem) *problem = std::format("it could not be written (error {})", GetLastError());
      return false;
    }
  }
  if (!MoveFileExW(part.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
    if (problem) *problem = std::format("it could not be put in place (error {})", GetLastError());
    DeleteFileW(part.c_str());
    return false;
  }
  return true;
}

// ---------------------------------------------------------------------------------------------

uint32_t Wheel::NamedDown() const {
  uint32_t down = 0;
  for (const Control& b : buttons)
    if (b.button && !b.taken && Down(b.offset)) down |= b.button;
  if (!hats.empty() && !hats[0].taken) down |= Hat(hats[0].offset);
  return down;
}

bool Wheel::Steers(size_t axis) const {
  const Bound& b = bound[kSteering];
  return int(axis) == steering || (b.kind == Source::kAxis && !b.device && b.offset == axes[axis].offset);
}

Pad Wheel::Read(bool lever_back_up, bool driving, uint32_t* all) const {
  Pad out;
  if (all) *all = 0;
  uint32_t down = 0;
  std::array<Bound, kRoles> from;
  const auto take = [&](int role, const Wheel& d) {
    if (role > kBrake && (driving ? IsMenuKey(role) : IsDrivingKey(role))) return;
    const Bound& b = from[size_t(role)];
    // An axis its device has said nothing of yet: as let go.
    double way = 0.0;
    if (b.kind == Source::kAxis) {
      if (role != kSteering && d.Sent(b.offset)) way = Way(d.Axis(b.offset), b.from, b.to);
    } else if (b.kind == Source::kButton) {
      way = d.Down(b.offset) ? 1.0 : 0.0;
    } else if (b.kind == Source::kHat) {
      way = d.Hat(b.offset) & uint32_t(b.from) ? 1.0 : 0.0;
    } else {
      return;
    }
    if (role == kSteering) {
      // Each side of the centre over its own travel, as Windows' calibration does (centre, two ends).
      const LONG v = d.Axis(b.offset);
      const bool right = (v > 0) == (b.to > 0);
      const double share = std::min(double(v) / (right ? b.to : b.from), 1.0);
      out.steering = int16_t(std::lround(share * (right ? 32767.0 : -32768.0)));
    } else if (role == kAccelerator || role == kBrake) {
      (role == kBrake ? out.brake : out.accelerator) = uint8_t(std::lround(way * 255.0));
    } else if (role == kClutch) {
      out.clutch = uint8_t(std::lround(way * 255.0));
    } else if (IsGear(role)) {
      if (out.gear == Pad::kNoLever) out.gear = 0;  // it is there
      if (way > 0.5) out.gear = role == kGearReverse ? int8_t(-1) : int8_t(role - kGear1 + 1);
    } else {
      if (role == kHandbrake && b.kind == Source::kAxis) out.handbrake = uint8_t(std::lround(way * 255.0));
      if (way > 0.5) down |= kRoleButton[role];  // an axis for a button: past its middle (SDL_gamepad.c)
    }
  };
  {
    std::lock_guard lock(mutex);
    if (!readable) return out;
    from = bound;
    down = NamedDown();
    for (int role = 0; role < kRoles; ++role)
      if (!from[size_t(role)].device) take(role, *this);
  }
  for (int role = 0; role < kRoles; ++role) {
    const Wheel* const d = from[size_t(role)].device.get();
    if (!d || d->gone) continue;
    std::lock_guard lock(d->mutex);
    if (d->readable) take(role, *d);
  }
  if (down & (lever_back_up ? kLeverBack : kLeverForward)) down |= kRightShoulder;
  if (down & (lever_back_up ? kLeverForward : kLeverBack)) down |= kLeftShoulder;
  out.buttons = uint16_t(down);
  if (all) *all = down;
  return out;
}

// ---------------------------------------------------------------------------------------------

Wheels::~Wheels() {
  if (stop_) SetEvent(stop_);
  if (finder_.joinable()) finder_.join();
  if (reader_.joinable()) reader_.join();
  for (const WheelPtr& w : wheels_) w->bound = {};
  wheels_.clear();
  if (input_) input_->Release();
  for (HANDLE h : {stop_, looked_, changed_, asked_})
    if (h) CloseHandle(h);
}

bool Wheels::Start(uint32_t wait_ms) {
  stop_ = CreateEventW(nullptr, TRUE, FALSE, nullptr);
  looked_ = CreateEventW(nullptr, TRUE, FALSE, nullptr);
  changed_ = CreateEventW(nullptr, FALSE, FALSE, nullptr);
  asked_ = CreateEventW(nullptr, FALSE, FALSE, nullptr);
  if (!stop_ || !looked_ || !changed_ || !asked_) return false;
  const auto from = Clock::now();
  finder_ = std::thread(&Wheels::FinderThread, this);
  reader_ = std::thread(&Wheels::ReaderThread, this);
  if (!wait_ms) return true;
  if (WaitForSingleObject(looked_, wait_ms) != WAIT_OBJECT_0)
    Say(true, "PGR4 wheel: DirectInput is still looking for the devices after {} ms: not waited for", wait_ms);
  else
    Say(false, "PGR4 wheel: devices looked for in {:.0f} ms, {} used", MsSince(from), Given().size());
  return true;
}

WheelPtr Wheels::Find(uint64_t id) const {
  if (!count_.load(std::memory_order_acquire)) return nullptr;
  std::lock_guard lock(mutex_);
  for (const WheelPtr& w : wheels_)
    if (w->id == id && w->given && !w->gone) return w;
  return nullptr;
}

bool PlayStationKeys(const std::vector<WheelPtr>& wheels) {
  for (const WheelPtr& w : wheels)
    for (const Control& b : w->buttons)
      if (b.button) return true;
  return false;
}

std::vector<WheelPtr> Wheels::Given() const {
  std::vector<WheelPtr> out;
  if (!count_.load(std::memory_order_acquire)) return out;
  std::lock_guard lock(mutex_);
  for (const WheelPtr& w : wheels_)
    if (w->given && !w->gone) out.push_back(w);
  return out;
}

std::vector<WheelPtr> Wheels::Opened() const {
  std::vector<WheelPtr> out;
  std::lock_guard lock(mutex_);
  for (const WheelPtr& w : wheels_)
    if (w->open && !w->gone) out.push_back(w);
  return out;
}

std::vector<WheelPtr> Wheels::Plugged() const {
  std::vector<WheelPtr> out;
  if (!count_.load(std::memory_order_acquire)) return out;
  std::lock_guard lock(mutex_);
  for (const WheelPtr& w : wheels_)
    if (w->open && !w->gone && (w->driving || w->listed || settings_.contains(w->Model()))) out.push_back(w);
  return out;
}

std::vector<WheelPtr> Wheels::Others() const {
  std::vector<WheelPtr> out;
  if (!count_.load(std::memory_order_acquire)) return out;
  std::lock_guard lock(mutex_);
  for (const WheelPtr& w : wheels_)
    if (w->unknown && !w->gone && !w->axes.empty() && w->buttons.size() >= 5) out.push_back(w);
  return out;
}

Setting Wheels::Kept(const Wheel& wheel) const {
  std::lock_guard lock(mutex_);
  const auto at = settings_.find(wheel.Model());
  return at != settings_.end() ? at->second : Setting();
}

Setting Wheels::Of(const Wheel& wheel) const {
  Setting out = Kept(wheel);
  out.name = wheel.name;
  if (!wheel.known) return out;
  // What is known without one, where it says nothing.
  const auto own = [](Source::Kind kind, const Control& c, int32_t from, int32_t to) {
    return Source{kind, 0, c.Number(), c.page, c.usage, from, to};
  };
  const auto fill = [&](Role role, const Source& s) {
    if (!out.roles[role].kind) out.roles[role] = s;
  };
  fill(kSteering, own(Source::kAxis, wheel.axes[size_t(wheel.steering)], kAxisLow, kAxisHigh));
  fill(kAccelerator, own(Source::kAxis, wheel.axes[size_t(wheel.pedals[0])], kAxisHigh, kAxisLow));
  fill(kBrake, own(Source::kAxis, wheel.axes[size_t(wheel.pedals[1])], kAxisHigh, kAxisLow));
  for (int role = kGearUp; role <= kMenuRight; ++role) {
    for (const Control& b : wheel.buttons)
      if (b.button == kRoleButton[role]) fill(Role(role), own(Source::kButton, b, 0, 0));
    if (IsPad(role) && !wheel.hats.empty())
      fill(Role(role), own(Source::kHat, wheel.hats[0], int32_t(kRoleButton[role]), 0));
  }
  return out;
}

Extras Wheels::ExtrasOf(const Wheel& wheel) const {
  Extras out;
  const Setting set = Of(wheel);
  out.lever = out.lever_set = HasLever(set);
  out.clutch = out.clutch_set = set.roles[kClutch].kind != Source::kNone;
  out.handbrake = set.roles[kHandbrake].kind == Source::kAxis;
  const auto used = [&](const Wheel& d, const Control& a) {
    return std::any_of(set.roles.begin(), set.roles.end(), [&](const Source& s) {
      return s.kind == Source::kAxis && (s.device ? s.device : wheel.Model()) == d.Model() && s.number == a.Number();
    });
  };
  for (const WheelPtr& d : Opened()) {
    const bool own = d.get() == &wheel;
    if (!own && !d->pedals_apart && !d->lever_apart) continue;
    if (d->lever || d->lever_seen) out.lever = true, out.gears = d->gears;
    out.clutch |= d->clutch;
    if (d->lever_apart) continue;
    // A pedal nothing uses: once it has been pressed and let go, it is there.
    std::lock_guard lock(d->mutex);
    out.clutch |= std::any_of(d->axes.begin(), d->axes.end(),
                              [&](const Control& a) { return a.pressed && !a.unfit && !used(*d, a); });
  }
  return out;
}

void Wheels::Use(uint32_t model, const Setting& setting) {
  {
    std::lock_guard lock(mutex_);
    settings_[model] = setting;
    Bind();
  }
  changes_.fetch_add(1, std::memory_order_release);
}

void Wheels::Watch(std::function<void(const Wheel&)> watch) {
  std::lock_guard lock(watch_mutex_);
  watch_ = std::move(watch);
}

void Wheels::ReadAgain() {
  if (const HWND window = window_) PostMessageW(window, WM_APP, 0, 0);
}

void Wheels::SeeAll(bool on) {
  all_ = on;
  if (!on) {
    LoadSettings();
    {
      std::lock_guard lock(mutex_);
      Bind();
    }
    changes_.fetch_add(1, std::memory_order_release);
  }
  if (const HWND window = window_) PostMessageW(window, WM_APP, 1, 0);
}

// A wheel that SDL takes for a gamepad as well (a mapping of the player's, a PlayStation mode) would
// be two controllers for the game. SDL's own list of the devices it leaves alone (SDL_hints.h,
// SDL_HINT_GAMECONTROLLER_IGNORE_DEVICES), read as it starts; Steam's, if any, is kept.
void Wheels::KeepFromSdl() const {
  constexpr wchar_t kList[] = L"SDL_GAMECONTROLLER_IGNORE_DEVICES";
  std::wstring list;
  if (const DWORD size = GetEnvironmentVariableW(kList, nullptr, 0)) {
    list.resize(size);
    list.resize(GetEnvironmentVariableW(kList, list.data(), size));
  }
  if (!list.empty() && list[0] == L'@') return;  // a file's name
  const size_t before = list.size();
  const auto add = [&list](const Wheel& w) {
    wchar_t device[24];
    swprintf_s(device, L"%ls0x%04x/0x%04x", list.empty() ? L"" : L",", w.vendor, w.product);
    list += device;
  };
  for (const WheelPtr& w : each_ ? Plugged() : Given()) {  // as one is set, none is in use
    add(*w);
    std::lock_guard lock(w->mutex);
    for (const Wheel::Bound& b : w->bound)
      if (b.device) add(*b.device);
  }
  if (list.size() != before) SetEnvironmentVariableW(kList, list.c_str());
}

LRESULT CALLBACK Wheels::WindowProc(HWND window, UINT message, WPARAM wide, LPARAM data) {
  auto* self = reinterpret_cast<Wheels*>(GetWindowLongPtrW(window, GWLP_USERDATA));
  if (message == WM_DEVICECHANGE && self && data &&
      (wide == DBT_DEVICEARRIVAL || wide == DBT_DEVICEREMOVECOMPLETE)) {
    const auto* header = reinterpret_cast<const DEV_BROADCAST_HDR*>(data);
    if (header->dbch_devicetype == DBT_DEVTYP_DEVICEINTERFACE) {
      if (wide == DBT_DEVICEREMOVECOMPLETE)
        self->Removed(reinterpret_cast<const DEV_BROADCAST_DEVICEINTERFACE_W*>(data)->dbcc_name);
      // Windows' interfaces do not all know the device at once: looked for 300 ms and 2 s later, as
      // SDL does (SDL_windowsjoystick.c, SDL_PrivateJoystickDetectProc).
      SetTimer(window, 1, 300, nullptr);
      SetTimer(window, 2, 2000, nullptr);
    }
    return TRUE;
  }
  if (message == WM_TIMER && self) {
    KillTimer(window, wide);
    self->Look();
    return 0;
  }
  if (message == WM_APP && self) {  // ReadAgain; 1: SeeAll
    if (!wide) self->LoadSettings();
    self->Look(true);
    return 0;
  }
  return DefWindowProcW(window, message, wide, data);
}

void Wheels::Removed(const wchar_t* path) {
  std::lock_guard lock(mutex_);
  for (const WheelPtr& w : wheels_)
    if (SameText(path, w->path.c_str())) {
      w->gone = true;
      changes_.fetch_add(1, std::memory_order_release);
    }
}

void Wheels::FinderThread() {
  SetThreadDescription(GetCurrentThread(), L"PGR4 wheels: plugged");
  const HINSTANCE module = GetModuleHandleW(nullptr);
  const HRESULT made = DirectInput8Create(module, DIRECTINPUT_VERSION, IID_IDirectInput8W,
                                          reinterpret_cast<void**>(&input_), nullptr);
  WNDCLASSEXW kind = {sizeof(kind)};
  kind.lpfnWndProc = WindowProc;
  kind.hInstance = module;
  kind.lpszClassName = L"PGR4 wheels";
  RegisterClassExW(&kind);
  HWND window = nullptr;
  if (SUCCEEDED(made))
    window = CreateWindowExW(0, kind.lpszClassName, L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, module, nullptr);
  if (!window) {
    Say(true, "PGR4 wheel: no DirectInput ({:08X}) or no window ({}): no wheel", uint32_t(made), GetLastError());
    SetEvent(looked_);
    return;
  }
  SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
  window_ = window;
  DEV_BROADCAST_DEVICEINTERFACE_W filter = {};
  filter.dbcc_size = sizeof(filter);
  filter.dbcc_devicetype = DBT_DEVTYP_DEVICEINTERFACE;
  filter.dbcc_classguid = {0x4D1E55B2, 0xF16F, 0x11CF, {0x88, 0xCB, 0x00, 0x11, 0x11, 0x00, 0x00, 0x30}};  // HID's
  const HDEVNOTIFY notices = RegisterDeviceNotificationW(window, &filter, DEVICE_NOTIFY_WINDOW_HANDLE);
  if (!notices) Say(true, "PGR4 wheel: Windows will not tell what is plugged ({})", GetLastError());
  LoadSettings();
  Look();
  SetEvent(looked_);
  while (MsgWaitForMultipleObjects(1, &stop_, FALSE, INFINITE, QS_ALLINPUT) == WAIT_OBJECT_0 + 1) {
    MSG message;
    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&message);
  }
  window_ = nullptr;
  if (notices) UnregisterDeviceNotification(notices);
  DestroyWindow(window);
  UnregisterClassW(kind.lpszClassName, module);
}

void Wheels::LoadSettings() {
  if (file_.empty()) return;
  std::string problem;
  Settings read = ReadSettings(file_, &problem);
  if (!problem.empty())
    Say(true, "PGR4 wheel: {}: {}: left out", Utf8(file_.filename().c_str()), problem);
  if (!read.empty())
    Say(false, "PGR4 wheel: {}: {} wheel(s) set by the player", Utf8(file_.filename().c_str()), read.size());
  std::lock_guard lock(mutex_);
  settings_ = std::move(read);
}

// The wheels SDL knows as such by their USB vendor and product (SDL3, src/joystick/SDL_joystick.c,
// initial_wheel_devices, zlib licence, its main branch of 30/12/2026): some do not tell DirectInput they are one. And
// one it does not have: 044F:B689, Thrustmaster's TS-PC Racer (Linux's hid-tmff2, TMTS_PC_RACER_ID; Oversteer, TS_PC).
bool IsListedWheel(uint32_t model) {
  static constexpr uint32_t kListed[] = {
      0x00791864, 0x044FB655, 0x044FB65D, 0x044FB65E, 0x044FB664, 0x044FB669, 0x044FB66D, 0x044FB66E, 0x044FB66F,
      0x044FB677, 0x044FB67F, 0x044FB689, 0x044FB691, 0x044FB692, 0x044FB696, 0x045E02A2, 0x046DC24F, 0x046DC260, 0x046DC261, 0x046DC262, 0x046DC266,
      0x046DC267, 0x046DC268, 0x046DC269, 0x046DC26D, 0x046DC26E, 0x046DC272, 0x046DC294, 0x046DC295, 0x046DC298,
      0x046DC299, 0x046DC29A, 0x046DC29B, 0x046DCA03, 0x04830522, 0x0483A355, 0x0583A132, 0x0583A133, 0x0583A202,
      0x0583B002, 0x0583B005, 0x0583B008, 0x0583B009, 0x0583B018, 0x0EB70001, 0x0EB70004, 0x0EB70005, 0x0EB70006,
      0x0EB70007, 0x0EB70011, 0x0EB70020, 0x0EB70197, 0x0EB7038E, 0x0EB70E03, 0x11FF0511, 0x1209FFB0, 0x16D00D5A,
      0x16D00D5F, 0x16D00D60, 0x16D00D61, 0x2433F300, 0x2433F301, 0x2433F303, 0x2433F306, 0x34160301, 0x34160302,
      0x346E0000, 0x346E0002, 0x346E0004, 0x346E0005, 0x346E0006, 0x36E6400F,
  };
  return std::find(std::begin(kListed), std::end(kListed), model) != std::end(kListed);
}

// What a device has beside the console's wheel's, by its USB identity or its name. The identities, the numbers of the
// levers' buttons and the names are from PGR4-ReGPU's src/input/wheel_devices.h, which has them from the wheels' driver of
// Forza Horizon 1: ReImagined (BSD 3-Clause: cmake/licenses/ForzaHorizon1-ReImagined.txt). Nothing is set from them: they
// say what to offer, and the player's own moves say which control it is.
struct Beside {
  uint32_t model;
  bool clutch;         // its pedals always have one
  int gears;           // of an H-pattern lever
  int first, reverse;  // ... its buttons, on a wheel sold without it; -1: always there
};
const Beside* BesideOf(uint32_t model) {
  static constexpr Beside kWheels[] = {
      {0x046DC299, true, 6, -1, -1},  // G25, G27: the lever is a part of them
      {0x046DC29B, true, 6, -1, -1},
      {0x046DC24F, true, 6, 12, 18},  // G29, G923: the Driving Force Shifter is sold apart
      {0x046DC266, true, 6, 12, 18},
      {0x046DC267, true, 6, 12, 18},
      {0x046DC262, true, 6, 12, 11},  // G920, G923 for the Xbox
      {0x046DC26D, true, 6, 12, 11},
      {0x046DC26E, true, 6, 12, 11},
  };
  const auto at = std::find_if(std::begin(kWheels), std::end(kWheels), [&](const Beside& b) { return b.model == model; });
  return at == std::end(kWheels) ? nullptr : at;
}
bool Says(std::string name, std::initializer_list<std::string_view> words) {
  for (char& c : name) c = c >= 'A' && c <= 'Z' ? char(c + 32) : c;
  return std::any_of(words.begin(), words.end(), [&](std::string_view w) { return name.find(w) != std::string::npos; });
}
bool ArePedals(uint32_t model, const std::string& name) {
  static constexpr uint32_t kPedals[] = {
      0x04830525, 0x04830524, 0x36700902, 0x36700903, 0x36700905, 0x0EB76204, 0x0EB76205, 0x0EB76206, 0x0EB7183B, 0x044FB371,
      0x046DC26A, 0x046DC277, 0x30B71001, 0x30B71003, 0x30B71004, 0x10C48B02, 0x346E0003, 0x346E0001, 0x346E0008, 0x346E0013,
  };
  return std::find(std::begin(kPedals), std::end(kPedals), model) != std::end(kPedals) ||
         (Says(name, {"pedal"}) && !Says(name, {"wheel"}));
}
// An H-pattern lever's gears; 0: none, or one that only goes back and forth, whose two ways are the paddles'.
int LeverGears(uint32_t model, const std::string& name) {
  static constexpr std::pair<uint32_t, int> kLevers[] = {
      {0x04830531, 7}, {0x0EB71A92, 7}, {0x044FB660, 7}, {0x346E001E, 7}, {0x046DC273, 6}};
  static constexpr uint32_t kBackAndForth[] = {0x346E0023, 0xA0203142, 0x30B71005, 0x30B71006, 0x046DC278};
  for (const auto& [lever, gears] : kLevers)
    if (lever == model) return gears;
  if (std::find(std::begin(kBackAndForth), std::end(kBackAndForth), model) != std::end(kBackAndForth)) return 0;
  return Says(name, {"shifter", "th8a", "th8 rs", "gear shift"}) && !Says(name, {"wheel", "sequential", "handbrake"}) ? 7 : 0;
}

// What is plugged now: the devices gone let go, the new ones opened: the wheels, those the player has set, and
// those a setting takes something from. `bind`: the settings have changed.
void Wheels::Look(bool bind) {
  std::vector<DIDEVICEINSTANCEW> found;
  const HRESULT looked = input_->EnumDevices(DI8DEVCLASS_GAMECTRL, AddInstance, &found, DIEDFL_ATTACHEDONLY);
  if (FAILED(looked)) {
    Say(true, "PGR4 wheel: the devices could not be listed ({:08X})", uint32_t(looked));
    return;
  }
  std::vector<WheelPtr> kept;
  std::vector<uint32_t> set;
  bool changed = false;
  {
    std::lock_guard lock(mutex_);
    kept = wheels_;
    for (const auto& [model, setting] : settings_) {
      set.push_back(model);
      for (const Source& s : setting.roles)
        if (s.kind && s.device) set.push_back(s.device);
    }
  }
  const auto is_set = [&set](uint32_t model) { return std::find(set.begin(), set.end(), model) != set.end(); };
  std::erase_if(kept, [&](const WheelPtr& w) {
    if (w->unknown && is_set(w->Model())) return changed = true;  // the player has set it since: opened below
    w->aside = w->aside && !is_set(w->Model());
    if (w->aside && !all_) {  // no more read with the others
      w->gone = true;
      return changed = true;
    }
    const bool there = std::any_of(found.begin(), found.end(), [&](const DIDEVICEINSTANCEW& d) {
      return d.guidInstance == w->instance;
    });
    if (there && !w->gone) return false;
    w->gone = true;
    changed = true;
    Say(false, "PGR4 wheel: \"{}\" unplugged", w->name);
    return true;
  });
  for (const DIDEVICEINSTANCEW& d : found) {
    // DirectInput's product GUID: the USB product in the high word of its first part, the vendor below.
    const uint32_t model = ModelOf(LOWORD(d.guidProduct.Data1), HIWORD(d.guidProduct.Data1));
    const BYTE type = GET_DIDEVICE_TYPE(d.dwDevType);
    const std::string name = Utf8(d.tszProductName);
    const bool own = type == DI8DEVTYPE_DRIVING || each_ || IsListedWheel(model) || is_set(model) ||
                     ArePedals(model, name) || LeverGears(model, name);
    const bool read = own || all_;
    // A stick, a pad or nothing in particular is what DirectInput calls a device only its own description speaks for,
    // a wheel's among them; a flight stick, a first person's controller, a supplement are said to be that.
    const bool other = others_ && (type == DI8DEVTYPE_JOYSTICK || type == DI8DEVTYPE_GAMEPAD || type == DI8DEVTYPE_DEVICE);
    if (!read && !other) continue;
    if (std::any_of(kept.begin(), kept.end(),
                    [&](const WheelPtr& w) { return w->instance == d.guidInstance; }))
      continue;
    if (WheelPtr w = Open(d, read)) {
      w->aside = read && !own;
      kept.push_back(std::move(w));
      changed = true;
    }
  }
  if (!changed && !bind) return;
  {
    std::lock_guard lock(mutex_);
    wheels_ = std::move(kept);
    count_.store(wheels_.size(), std::memory_order_release);
    Bind();
  }
  changes_.fetch_add(1, std::memory_order_release);
  SetEvent(changed_);
}

// Where each role of each wheel is read, by its setting or by what is known of it, and which wheels are in
// use. mutex_ held.
void Wheels::Bind() {
  const auto find = [&](uint32_t model) -> WheelPtr {
    for (const WheelPtr& w : wheels_)
      if (w->Model() == model && w->open && !w->gone) return w;
    return nullptr;
  };
  // By DirectInput's number and its HID usage; numbered otherwise by another driver, by its usage alone.
  const auto control = [](Wheel& d, const Source& s) -> Control* {
    std::vector<Control>& list = s.kind == Source::kAxis ? d.axes : s.kind == Source::kHat ? d.hats : d.buttons;
    for (Control& c : list)
      if (!c.unfit && c.Number() == s.number && c.page == s.page && c.usage == s.usage) return &c;
    Control* only = nullptr;
    for (Control& c : list) {
      if (c.unfit || !s.usage || c.page != s.page || c.usage != s.usage) continue;
      if (only) return nullptr;
      only = &c;
    }
    return only;
  };
  for (const WheelPtr& w : wheels_) {
    if (!w->open || w->gone) {
      w->given = false;
      continue;
    }
    const auto at = settings_.find(w->Model());
    const bool set = at != settings_.end();
    std::array<Wheel::Bound, kRoles> bound;
    std::vector<Control*> taken;
    std::string said, missing;
    if (w->known) {
      bound[kSteering] = {Source::kAxis, nullptr, w->axes[size_t(w->steering)].offset, kAxisLow, kAxisHigh};
      for (const int p : {0, 1})  // let go at the high end: Logitech's
        bound[size_t(kAccelerator + p)] = {Source::kAxis, nullptr, w->axes[size_t(w->pedals[p])].offset, kAxisHigh,
                                           kAxisLow};
    }
    for (int role = 0; set && role < kRoles; ++role) {
      const Source& s = at->second.roles[size_t(role)];
      if (!s.kind) continue;
      Wheel::Bound& b = bound[size_t(role)];
      b = {};
      const WheelPtr other = s.device && s.device != w->Model() ? find(s.device) : nullptr;
      Wheel* const d = !s.device || s.device == w->Model() ? w.get() : other.get();
      Control* const c = d ? control(*d, s) : nullptr;
      if (!c) {
        missing += std::format("{}{} ({})", missing.empty() ? "" : ", ", kRoleNames[role], WriteSource(s));
        continue;
      }
      b = {s.kind, other, c->offset, s.from, s.to};
      if (d == w.get()) taken.push_back(c);
      said += std::format("{}{} = {}", said.empty() ? "" : ", ", kRoleNames[role], WriteSource(s));
    }
    if (set)
      for (const Source& s : at->second.unused)
        if (!s.device || s.device == w->Model())
          if (Control* const c = control(*w, s)) taken.push_back(c);
    if (set && !HasMenuKeys(at->second) && at->second.menus != Setting::kByPad)
      for (int role = kMenuA; role <= kMenuRight; ++role) bound[size_t(role)] = bound[size_t(DrivingKeyOf(role))];
    {
      std::lock_guard lock(w->mutex);
      for (std::vector<Control>* const list : {&w->axes, &w->buttons, &w->hats})
        for (Control& c : *list) c.taken = std::find(taken.begin(), taken.end(), &c) != taken.end();
      w->bound = bound;
    }
    const bool given = !each_ && bound[kSteering].kind != Source::kNone;
    w->given = given;
    if (each_ || (!given && !w->driving)) continue;
    if (!missing.empty())
      Say(true, "PGR4 wheel: \"{}\": not plugged, or not there: {}", w->name, missing);
    Say(false, "PGR4 wheel: \"{}\" {}{}", w->name,
        given ? set ? "is used as the player set it: " : "is used by its driver's names" : "waits for the player's setting",
        said);
  }
}

// `read`: false for one of the others (SeeOthers), read only if its controls say it is a wheel.
WheelPtr Wheels::Open(const DIDEVICEINSTANCEW& found, bool read) {
  auto w = std::make_shared<Wheel>();
  w->instance = found.guidInstance;
  w->name = Utf8(found.tszProductName);
  w->vendor = LOWORD(found.guidProduct.Data1);
  w->product = HIWORD(found.guidProduct.Data1);
  w->guid = std::format("dinput-{:04x}-{:04x}", w->vendor, w->product);
  w->driving = GET_DIDEVICE_TYPE(found.dwDevType) == DI8DEVTYPE_DRIVING;
  w->listed = IsListedWheel(w->Model());
  const auto failed = [&](const char* what, HRESULT result) -> WheelPtr {
    Say(true, "PGR4 wheel: \"{}\" ({:04X}:{:04X}) not opened: {} ({:08X})", w->name, w->vendor, w->product,
                what, uint32_t(result));
    return nullptr;
  };
  HRESULT hr = input_->CreateDevice(found.guidInstance, &w->device, nullptr);
  if (FAILED(hr)) return failed("the device", hr);
  IDirectInputDevice8W* const device = w->device;

  DIPROPGUIDANDPATH path = {};
  path.diph = {sizeof(path), sizeof(DIPROPHEADER), 0, DIPH_DEVICE};
  if (SUCCEEDED(device->GetProperty(DIPROP_GUIDANDPATH, &path.diph))) w->path = path.wszPath;
  // XInput's devices have "IG_" in their id (Microsoft, "Checking for XInput-compatible devices").
  std::wstring upper = w->path;
  CharUpperBuffW(upper.data(), DWORD(upper.size()));
  if (upper.find(L"IG_") != std::wstring::npos) {
    Say(false, "PGR4 wheel: \"{}\" ({:04X}:{:04X}) is an XInput device: left to the controllers' driver",
                w->name, w->vendor, w->product);
    return w;  // kept, not read: it is not opened again at each look
  }

  hr = device->EnumObjects(AddControl, w.get(), DIDFT_ALL);
  if (FAILED(hr)) return failed("its controls", hr);
  // USB's own word for a wheel's steering: HID Usage Tables, Simulation Controls Page (0x02), usage 0xC8.
  w->listed |= std::any_of(w->axes.begin(), w->axes.end(),
                           [](const Control& a) { return a.page == 0x02 && a.usage == 0xC8; });
  if (!read && !w->listed) {
    w->unknown = true;
    Say(false, "PGR4 wheel: \"{}\" ({:04X}:{:04X}): nothing says it is a wheel: not read; type {:X}, axes {}, buttons {}, "
               "hats {}", w->name, w->vendor, w->product, found.dwDevType & 0xFFFF, w->axes.size(), w->buttons.size(),
        w->hats.size());
    return w;
  }

  // What it has beside the console's (Extras). A clutch is one by USB's own word for it (the same page, usage 0xC6) or by
  // its driver's; an H-pattern lever has a button for each gear, five and the reverse at the least.
  if (const Beside* const b = BesideOf(w->Model())) {
    w->clutch = b->clutch;
    w->gears = b->gears;
    w->lever = b->first < 0;
    w->lever_first = b->first, w->lever_reverse = b->reverse;
  } else if (!w->driving && !w->listed) {
    w->pedals_apart = ArePedals(w->Model(), w->name);
    if (const int gears = LeverGears(w->Model(), w->name); gears && w->buttons.size() >= 6)
      w->lever = w->lever_apart = true, w->gears = gears;
  }
  w->clutch |= std::any_of(w->axes.begin(), w->axes.end(), [](const Control& a) {
    return (a.page == 0x02 && a.usage == 0xC6) || Says(Utf8(a.name.c_str()), {"clutch"});
  });

  // The maker's or DirectInput's own answer to "which axis steers, accelerates, brakes in a race".
  DIACTIONW actions[3] = {};
  constexpr DWORD kActions[3] = {DIAXIS_DRIVINGR_STEER, DIAXIS_DRIVINGR_ACCELERATE, DIAXIS_DRIVINGR_BRAKE};
  constexpr const wchar_t* kActionNames[3] = {L"steer", L"accelerate", L"brake"};
  for (int i = 0; i < 3; ++i) {
    actions[i].uAppData = UINT_PTR(i);
    actions[i].dwSemantic = kActions[i];
    actions[i].lptszActionName = kActionNames[i];
  }
  DIACTIONFORMATW map = {};
  map.dwSize = sizeof(map);
  map.dwActionSize = sizeof(DIACTIONW);
  map.dwNumActions = 3;
  map.dwDataSize = 3 * sizeof(DWORD);
  map.rgoAction = actions;
  map.guidActionMap = {0x8E0A3C52, 0x6F1B, 0x4D27, {0x9B, 0x35, 0x1C, 0x60, 0x7E, 0xD2, 0x44, 0xA9}};  // ours
  map.dwGenre = DIVIRTUAL_DRIVING_RACE;
  map.lAxisMin = -1000;
  map.lAxisMax = 1000;
  wcscpy_s(map.tszActionMap, L"PGR4");
  const HRESULT mapped = w->driving ? device->BuildActionMap(&map, nullptr, DIDBAM_HWDEFAULTS) : DIERR_UNSUPPORTED;
  constexpr DWORD kObject = 0x00FFFFFF;  // a control's kind and instance, without its attributes
  const auto axis_of = [&](const DIACTIONW& action) {
    if (FAILED(mapped) || action.dwHow == DIAH_UNMAPPED || (action.dwHow & DIAH_ERROR)) return -1;
    for (size_t i = 0; i < w->axes.size(); ++i)
      if ((w->axes[i].type & kObject) == (action.dwObjID & kObject)) return int(i);
    return -1;
  };
  w->steering = axis_of(actions[0]);
  w->pedals[0] = axis_of(actions[1]);
  w->pedals[1] = axis_of(actions[2]);

  uint32_t known = 0;
  std::string used, unused, axes;
  for (const Control& b : w->buttons) {
    known |= b.button;
    std::string& list = b.button ? used : unused;
    list += (list.empty() ? "" : ", ") + Utf8(b.name.c_str());
  }
  for (size_t i = 0; i < w->axes.size(); ++i) {
    const Control& a = w->axes[i];
    axes += std::format("{}{} ({:X}:{:X}{}){}", i ? ", " : "", Utf8(a.name.c_str()), a.page, a.usage,
                        a.type & DIDFT_FFACTUATOR ? ", motor" : "",
                        int(i) == w->steering    ? " = steering"
                        : int(i) == w->pedals[0] ? " = accelerator"
                        : int(i) == w->pedals[1] ? " = brake"
                                                 : "");
  }
  const bool axes_known = w->steering >= 0 && w->pedals[0] >= 0 && w->pedals[1] >= 0 &&
                          w->steering != w->pedals[0] && w->steering != w->pedals[1] &&
                          w->pedals[0] != w->pedals[1];
  const bool buttons_known = (known & kA) && (known & kStart);
  const bool rest_known = w->vendor == kLogitech;
  w->known = axes_known && buttons_known && rest_known;
  DIDEVCAPS caps = {};
  caps.dwSize = sizeof(caps);
  device->GetCapabilities(&caps);
  Say(false, "PGR4 wheel: \"{}\" ({:04X}:{:04X}), {}, force feedback {}, driver {:08X}; axes: {} (action map "
              "{:08X}, how {:X} {:X} {:X}); buttons known by name: {}; others: {}; hats {}; {}",
              w->name, w->vendor, w->product, w->driving ? "a wheel" : "another controller",
              caps.dwFlags & DIDC_FORCEFEEDBACK ? "yes" : "no", caps.dwFFDriverVersion, axes, uint32_t(mapped),
              actions[0].dwHow, actions[1].dwHow, actions[2].dwHow, used.empty() ? "none" : used,
              unused.empty() ? "none" : unused, w->hats.size(),
              w->known         ? "all known"
              : !axes_known    ? "its steering and pedals are not told apart"
              : !buttons_known ? "its buttons bear no name known here"
                               : "the end its pedals rest at is not known");

  // Every control of this device, each at its place in the data read.
  std::vector<DIOBJECTDATAFORMAT> controls;
  const auto lay = [&](std::vector<Control>& list, DWORD bytes) {
    for (Control& c : list) {
      c.offset = w->size;
      controls.push_back({nullptr, c.offset, c.type & kObject, 0});
      w->size += bytes;
    }
  };
  lay(w->axes, sizeof(LONG));
  lay(w->hats, sizeof(DWORD));
  lay(w->buttons, 1);
  w->size = (w->size + 3) & ~3u;
  if (!w->size) return w;  // nothing to read on it
  DIDATAFORMAT format = {sizeof(format), sizeof(DIOBJECTDATAFORMAT), DIDF_ABSAXIS, w->size,
                         DWORD(controls.size()), controls.data()};
  hr = device->SetDataFormat(&format);
  if (FAILED(hr)) return failed("its data", hr);
  // Shared, and read whatever window is in front: the game is told of the focus as for the
  // controllers (GetDeviceState). The force feedback will ask for more (step 2).
  hr = device->SetCooperativeLevel(window_, DISCL_BACKGROUND | DISCL_NONEXCLUSIVE);
  if (FAILED(hr)) return failed("its sharing", hr);
  // DirectInput scales each axis over the range asked for, from the travel Windows calibrates. No dead zone,
  // the whole travel (the game's own dead zone for a wheel is 0).
  for (size_t i = 0; i < w->axes.size(); ++i) {
    Control& a = w->axes[i];
    hr = SetRange(device, a.type, kAxisLow, kAxisHigh);
    if (SUCCEEDED(hr)) continue;
    const bool needed = w->known && (int(i) == w->steering || int(i) == w->pedals[0] || int(i) == w->pedals[1]);
    if (needed) return failed("its ranges", hr);
    a.unfit = true;
    Say(true, "PGR4 wheel: \"{}\": its axis {:X}:{:X} is not used: no range ({:08X})", w->name, a.page, a.usage,
        uint32_t(hr));
  }
  DIPROPDWORD number = {};
  number.diph = {sizeof(number), sizeof(DIPROPHEADER), 0, DIPH_DEVICE};
  number.dwData = 0;
  const HRESULT dead = device->SetProperty(DIPROP_DEADZONE, &number.diph);
  number.dwData = 10000;
  const HRESULT whole = device->SetProperty(DIPROP_SATURATION, &number.diph);
  if (FAILED(dead) || FAILED(whole))
    Say(true, "PGR4 wheel: \"{}\": its dead zone ({:08X}) or its travel ({:08X}) stay the system's", w->name,
                uint32_t(dead), uint32_t(whole));
  w->report = CreateEventW(nullptr, FALSE, FALSE, nullptr);
  hr = w->report ? device->SetEventNotification(w->report) : E_OUTOFMEMORY;
  if (FAILED(hr)) return failed("its signal", hr);
  w->data.assign(w->size, 0);
  w->scratch.assign(w->size, 0);
  hr = device->Acquire();
  if (SUCCEEDED(hr)) hr = device->GetDeviceState(w->size, w->data.data());
  if (FAILED(hr)) return failed("its state", hr);
  w->first = w->data;
  w->readable = true;
  w->id = ++next_;
  w->open = true;
  return w;
}

void Wheels::ReaderThread() {
  SetThreadDescription(GetCurrentThread(), L"PGR4 wheels: read");
  // The wheel is read when it moves, not at the frames' pace.
  SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_ABOVE_NORMAL);
  std::vector<WheelPtr> list;
  while (true) {
    HANDLE handles[MAXIMUM_WAIT_OBJECTS] = {stop_, changed_, asked_};
    DWORD count = 3;
    for (const WheelPtr& w : list)
      if (count < MAXIMUM_WAIT_OBJECTS) handles[count++] = w->report;
    const DWORD woken = WaitForMultipleObjects(count, handles, FALSE, INFINITE);
    if (woken == WAIT_OBJECT_0 || woken >= WAIT_OBJECT_0 + count) return;
    if (woken == WAIT_OBJECT_0 + 1) {
      std::lock_guard lock(mutex_);
      list.clear();
      for (const WheelPtr& w : wheels_)
        if (w->open) list.push_back(w);
    } else if (woken == WAIT_OBJECT_0 + 2) {
      // The game read it: a wheel that has to be asked, or that was lost, is read again.
      for (const WheelPtr& w : list) ReadWheel(*w, false);
    } else {
      ReadWheel(*list[woken - WAIT_OBJECT_0 - 3], true);
    }
  }
}

namespace {
// Where its pedals rest, which were pressed and let go, and whether a gear of a lever is in. Its mutex held.
//
// Some wheels have an axis more for two pedals together: it never goes but with one of them, and is no pedal.
void SeeExtras(Wheel& w) {
  int away = 0;
  for (size_t i = 0; i < w.axes.size(); ++i) {
    Control& a = w.axes[i];
    if (!a.sent || a.unfit || w.Steers(i)) continue;
    const LONG v = w.Axis(a.offset);
    if (!a.rested || (std::abs(a.rest) > kMiddle && (v > 0) == (a.rest > 0) && std::abs(v) > std::abs(a.rest))) a.rest = v;
    a.rested = true;
    if (std::abs(a.rest) > kMiddle) a.away = std::abs(v - a.rest) >= kMoved || (a.away && std::abs(v - a.rest) > kNear);
    away += a.away;
  }
  for (Control& a : w.axes) {
    const bool was = std::exchange(a.was_away, a.away);
    if (a.away)
      a.with_another = (was && a.with_another) || away > 1;
    else if (was)
      a.pressed |= !a.with_another;
  }
  if (w.lever_first < 0 || w.lever_seen) return;
  for (const Control& b : w.buttons) {
    const int n = b.Number();
    if (((n >= w.lever_first && n < w.lever_first + w.gears) || n == w.lever_reverse) && w.Down(b.offset)) w.lever_seen = true;
  }
}
}  // namespace

void Wheels::ReadWheel(Wheel& w, bool signalled) {
  if (w.gone) return;
  w.device->Poll();  // does nothing on a wheel that signals its changes
  HRESULT hr = w.device->GetDeviceState(w.size, w.scratch.data());
  bool again = false, moved = false;
  if (hr == DIERR_INPUTLOST || hr == DIERR_NOTACQUIRED) {
    hr = w.device->Acquire();
    again = SUCCEEDED(hr);
    if (again) hr = w.device->GetDeviceState(w.size, w.scratch.data());
  }
  std::string text;
  {
    std::lock_guard lock(w.mutex);
    w.acquired_again += again;
    w.signals += signalled;
    if (FAILED(hr)) {
      if (w.readable)
        text = std::format("\"{}\" does not answer ({:08X}): centred, its pedals let go", w.name, uint32_t(hr));
      w.readable = false;
      ++w.failures;
    } else {
      if (!w.readable) text = std::format("\"{}\" answers again", w.name);
      w.readable = true;
      if (again) {
        w.first = w.scratch;
        w.reported = false;
        for (Control& a : w.axes) a.sent = false;
      }
      if (w.scratch != w.data) {
        w.data = w.scratch;
        w.moved_at = Clock::now();
        w.fresh = moved = true;
      }
      // The steering, the accelerator and the brake, where they are this device's own axes.
      const auto axis = [&w](int role) {
        const Wheel::Bound& b = w.bound[size_t(role)];
        return b.kind == Source::kAxis && !b.device ? &b : nullptr;
      };
      if (!w.reported && w.data != w.first) {
        w.reported = true;
        text = std::format("\"{}\": its first report:", w.name);
        for (const Control& a : w.axes) text += std::format(" {:X}:{:X} {}", a.page, a.usage, w.Axis(a.offset));
      }
      const bool later = w.reported && text.empty();  // than the first report
      for (Control& a : w.axes) {
        LONG before = 0;
        std::memcpy(&before, w.first.data() + a.offset, sizeof(before));
        if (a.sent || w.Axis(a.offset) == before) continue;
        a.sent = true;
        if (later)
          text += std::format("{} {:X}:{:X} {}", text.empty() ? std::format("\"{}\": sent for the first time:", w.name) : "",
                              a.page, a.usage, w.Axis(a.offset));
      }
      SeeExtras(w);
      const bool guide = (w.NamedDown() & kGuide) != 0;
      if (guide && !w.guide_down && w.active) ++w.guide_presses;
      w.guide_down = guide;
      for (int i = 0; i < 3; ++i) {
        const Wheel::Bound* const b = axis(i);
        const LONG value = b ? w.Axis(b->offset) : 0;
        w.low[i] = std::min(w.low[i], value);
        w.high[i] = std::max(w.high[i], value);
        if (i && w.reported)
          w.seen_released[i - 1] |= !b || !w.Sent(b->offset) || Way(value, b->from, b->to) < 0.5;
      }
    }
  }
  if (!text.empty()) Say(false, "PGR4 wheel: {}", text);
  if (!moved) return;
  if (each_) each_(w);
  std::lock_guard lock(watch_mutex_);
  if (watch_) watch_(w);
}
}  // namespace pgr4::wheel
