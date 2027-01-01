// key_icons.h.
#include "key_icons.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <cwctype>
#include <initializer_list>
#include <optional>
#include <utility>

namespace pgr4::key_icons {
namespace {
// Everything is laid out in the texels of the game's own icons (64 by 64), and drawn kDrawn times larger.
constexpr int kDrawn = 16, kCanvas = 64 * kDrawn, kOver = kCanvas / int(kSide);
constexpr COLORREF kNothing = RGB(255, 0, 255);
// The game's own outline and letters (tools/ps_buttons/make_ps_buttons.py), its white; the front edge of a key, and a key
// that is not the one meant.
constexpr COLORREF kInk = RGB(46, 45, 46), kWhite = RGB(255, 255, 255), kEdge = RGB(176, 178, 182), kAside = RGB(150, 152, 156);

struct Point {
  float x, y;
};

enum class Sign : uint8_t {
  kNone, kText, kLeft, kRight, kUp, kDown, kSpace, kBackspace, kEnter, kTab, kShift, kCaps, kHome, kPageUp, kPageDown, kDelete,
  kPrint, kNumLock, kScrollLock, kMouseLeft, kMouseRight, kMouseMiddle
};
// What is on a key.
struct Cap {
  Sign sign = Sign::kNone;
  std::wstring text;  // kText: a letter, a digit, a mark, or a short name
  bool numpad = false;
};

// ---- What is engraved on a key.

// The places of the keys (Windows' scan codes, 0x80 added for an extended one) whose character depends on the keyboard.
struct Place {
  const char* name;
  uint8_t scan;
};
constexpr Place kPlaces[] = {
    {"1", 0x02}, {"2", 0x03}, {"3", 0x04}, {"4", 0x05}, {"5", 0x06}, {"6", 0x07}, {"7", 0x08}, {"8", 0x09}, {"9", 0x0A}, {"0", 0x0B},
    {"Minus", 0x0C}, {"Plus", 0x0D},
    {"Q", 0x10}, {"W", 0x11}, {"E", 0x12}, {"R", 0x13}, {"T", 0x14}, {"Y", 0x15}, {"U", 0x16}, {"I", 0x17}, {"O", 0x18}, {"P", 0x19},
    {"LBracket", 0x1A}, {"RBracket", 0x1B},
    {"A", 0x1E}, {"S", 0x1F}, {"D", 0x20}, {"F", 0x21}, {"G", 0x22}, {"H", 0x23}, {"J", 0x24}, {"K", 0x25}, {"L", 0x26},
    {"Semicolon", 0x27}, {"Quote", 0x28}, {"Backtick", 0x29}, {"Backslash", 0x2B},
    {"Z", 0x2C}, {"X", 0x2D}, {"C", 0x2E}, {"V", 0x2F}, {"B", 0x30}, {"N", 0x31}, {"M", 0x32},
    {"Comma", 0x33}, {"Period", 0x34}, {"Slash", 0x35},
};
// Those with a name, which the keyboard's layout gives in its language: as it is where it is short, else the short name or
// the sign keyboards have for it.
struct Named {
  const char* name;
  uint8_t scan;
  Sign sign;
  const wchar_t* brief;
};
constexpr Named kNamed[] = {
    {"Escape", 0x01, Sign::kText, L"Esc"}, {"Control", 0x1D, Sign::kText, L"Ctrl"}, {"Alt", 0x38, Sign::kText, L"Alt"},
    {"Insert", 0xD2, Sign::kText, L"Ins"}, {"End", 0xCF, Sign::kText, L"End"}, {"Pause", 0xC6, Sign::kText, L"Pause"},
    {"Home", 0xC7, Sign::kHome, nullptr}, {"Delete", 0xD3, Sign::kDelete, nullptr},
};
struct Signed {
  const char* name;
  Sign sign;
};
constexpr Signed kSigned[] = {
    {"Left", Sign::kLeft}, {"Right", Sign::kRight}, {"Up", Sign::kUp}, {"Down", Sign::kDown}, {"Space", Sign::kSpace},
    {"Backspace", Sign::kBackspace}, {"Return", Sign::kEnter}, {"NumpadEnter", Sign::kEnter}, {"Tab", Sign::kTab},
    {"Shift", Sign::kShift}, {"CapsLock", Sign::kCaps}, {"PageUp", Sign::kPageUp}, {"PageDown", Sign::kPageDown},
    {"PrintScreen", Sign::kPrint}, {"NumLock", Sign::kNumLock}, {"ScrollLock", Sign::kScrollLock},
    {"LMB", Sign::kMouseLeft}, {"RMB", Sign::kMouseRight}, {"MMB", Sign::kMouseMiddle},
};

std::wstring NameOf(uint8_t scan) {  // the layout's, this thread's being the player's (Draw)
  LONG at = LONG(scan & 0x7F) << 16 | (scan & 0x80 ? 1 << 24 : 0);
  if (scan == 0xC6) at = 0x45 << 16;  // Pause is there without being an extended key
  wchar_t name[64] = {};
  return GetKeyNameTextW(at, name, 64) > 0 ? name : std::wstring();
}

Cap CapOf(std::string_view name, HKL layout) {
  Cap cap;
  for (const Signed& one : kSigned)
    if (name == one.name) {
      cap.sign = one.sign;
      cap.numpad = name == "NumpadEnter";
      return cap;
    }
  if (name.starts_with("Numpad") && name.size() > 6) {
    const std::string_view what = name.substr(6);
    cap.text = what == "Plus"    ? L"+"
               : what == "Minus" ? L"-"
               : what == "Star"  ? L"\u00D7"
               : what == "Slash" ? L"/"
               : what.size() == 1 && what[0] >= '0' && what[0] <= '9' ? std::wstring(1, wchar_t(what[0])) : L"";
    cap.numpad = !cap.text.empty();
    cap.sign = cap.numpad ? Sign::kText : Sign::kNone;
    return cap;
  }
  if (name.size() >= 2 && name.size() <= 3 && name[0] == 'F') {
    cap.sign = Sign::kText;
    cap.text.assign(name.begin(), name.end());
    return cap;
  }
  for (const Named& one : kNamed)
    if (name == one.name) {
      std::wstring own = NameOf(one.scan);
      if (own.empty() || own.size() > 5) own = one.brief ? one.brief : L"";
      if (own.empty()) {
        cap.sign = one.sign;
        return cap;
      }
      CharLowerW(own.data());  // with its first letter a capital, as it is engraved
      CharUpperBuffW(own.data(), 1);
      cap.sign = Sign::kText;
      cap.text = own;
      return cap;
    }
  for (const Place& one : kPlaces)
    if (name == one.name) {
      const UINT key = MapVirtualKeyExW(one.scan, MAPVK_VSC_TO_VK, layout);
      // The digits' row: the digit, on the key whatever it types without Shift. Else what it types, a dead key's mark too.
      wchar_t c = key >= '0' && key <= '9' ? wchar_t(key) : wchar_t(MapVirtualKeyExW(key, MAPVK_VK_TO_CHAR, layout) & 0xFFFF);
      // None, or Windows' own code for several at once: the key's name in the game where it is a character.
      if (c < 0x21 || (c >= 0xD800 && c < 0xF900)) c = name.size() == 1 ? wchar_t(name[0]) : 0;
      if (!c) return cap;
      cap.sign = Sign::kText;
      cap.text.assign(1, c);
      CharUpperBuffW(cap.text.data(), 1);
      return cap;
    }
  return cap;
}

struct Key {
  bool shift = false, ctrl = false, alt = false;
  Cap cap;
  std::string name;  // as in pgr4.toml, for the log
  bool Held() const { return shift || ctrl || alt; }
  bool SameHeld(const Key& o) const { return shift == o.shift && ctrl == o.ctrl && alt == o.alt; }
};
Key KeyOf(std::string_view token, HKL layout) {
  Key key;
  while (!token.empty() && token.front() == ' ') token.remove_prefix(1);
  while (!token.empty() && token.back() == ' ') token.remove_suffix(1);
  key.name = token;
  for (size_t plus = token.find('+'); plus != std::string_view::npos && plus; plus = token.find('+')) {
    const std::string_view head = token.substr(0, plus);
    bool* const one = head == "Shift" ? &key.shift : head == "Ctrl" || head == "Control" ? &key.ctrl : head == "Alt" ? &key.alt : nullptr;
    if (!one) break;
    *one = true;
    token.remove_prefix(plus + 1);
  }
  key.cap = CapOf(token, layout);
  return key;
}
// A button's: of two keys, the one with a sign of its own (Space rather than M, as Tazz was shown), else the first.
Key Chosen(const std::string& keys, HKL layout) {
  std::optional<Key> first;
  std::string_view rest = keys;
  while (!rest.empty()) {
    const size_t comma = rest.find(',');
    const Key one = KeyOf(rest.substr(0, comma), layout);
    rest = comma == std::string_view::npos ? std::string_view() : rest.substr(comma + 1);
    if (one.cap.sign == Sign::kNone) continue;
    if (one.cap.sign != Sign::kText && !one.Held()) return one;
    if (!first) first = one;
  }
  return first.value_or(Key());
}
Key First(const std::string& keys, HKL layout) { return KeyOf(std::string_view(keys).substr(0, keys.find(',')), layout); }

// ---- The drawing.

class Canvas {
 public:
  Canvas() : dc_(CreateCompatibleDC(nullptr)) {
    BITMAPINFO info = {};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = kCanvas;
    info.bmiHeader.biHeight = -kCanvas;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    bitmap_ = CreateDIBSection(dc_, &info, DIB_RGB_COLORS, reinterpret_cast<void**>(&pixels_), nullptr, 0);
    was_ = SelectObject(dc_, bitmap_);
    SelectObject(dc_, GetStockObject(NULL_PEN));
    SelectObject(dc_, GetStockObject(DC_BRUSH));
    SetPolyFillMode(dc_, WINDING);
    SetBkMode(dc_, TRANSPARENT);
    SetTextAlign(dc_, TA_BASELINE | TA_LEFT);
    // The mock-up's: bold, a little narrow, as the game's own LB and RB. Without it (not Windows), Arial so narrowed.
    for (const wchar_t* family : {L"Bahnschrift SemiCondensed", L"Arial"}) {
      LOGFONTW want = {};
      want.lfHeight = -kEm;
      want.lfWeight = FW_BOLD;
      want.lfCharSet = DEFAULT_CHARSET;
      want.lfOutPrecision = OUT_TT_ONLY_PRECIS;
      wcscpy_s(want.lfFaceName, family);
      const HFONT font = CreateFontIndirectW(&want);
      SelectObject(dc_, font);
      if (font_) DeleteObject(font_);
      font_ = font;
      wchar_t got[LF_FACESIZE] = {};
      GetTextFaceW(dc_, LF_FACESIZE, got);
      narrow_ = _wcsicmp(family, L"Arial") ? 1.0f : 0.87f;
      if (!_wcsicmp(got, family)) break;
    }
    capital_ = -Outline(L"H").top;
  }
  ~Canvas() {
    SelectObject(dc_, was_);
    DeleteObject(bitmap_);
    SelectObject(dc_, GetStockObject(SYSTEM_FONT));
    DeleteObject(font_);
    DeleteDC(dc_);
  }
  Canvas(const Canvas&) = delete;
  Canvas& operator=(const Canvas&) = delete;
  bool Good() const { return pixels_ && capital_ > 0.0f; }

  void Clear() {
    GdiFlush();
    std::fill_n(pixels_, size_t(kCanvas) * kCanvas, Raw(kNothing));
  }
  void Box(float x, float y, float w, float h, float r, COLORREF colour) {
    SetDCBrushColor(dc_, colour);
    // With no pen, a rectangle of GDI's stops one short on the right and below.
    RoundRect(dc_, At(x), At(y), At(x + w) + 1, At(y + h) + 1, At(2 * r), At(2 * r));
  }
  void Poly(const std::vector<Point>& points, COLORREF colour) {
    std::vector<POINT> p;
    for (const Point& one : points) p.push_back({At(one.x), At(one.y)});
    SetDCBrushColor(dc_, colour);
    Polygon(dc_, p.data(), int(p.size()));
  }
  void Line(const std::vector<Point>& points, float width, COLORREF colour) {
    const LOGBRUSH brush = {BS_SOLID, colour, 0};
    const HPEN pen = ExtCreatePen(PS_GEOMETRIC | PS_SOLID | PS_ENDCAP_FLAT | PS_JOIN_MITER, DWORD(std::max(1, At(width))), &brush, 0, nullptr);
    const HGDIOBJ old = SelectObject(dc_, pen);
    std::vector<POINT> p;
    for (const Point& one : points) p.push_back({At(one.x), At(one.y)});
    Polyline(dc_, p.data(), int(p.size()));
    SelectObject(dc_, old);
    DeleteObject(pen);
  }
  // Its capitals `high`, less where it would be wider than `most`; in the middle of (x, y), a capital's middle being its own.
  void Text(const std::wstring& text, float x, float y, float high, float most, COLORREF colour) {
    const Shape shape = Outline(text);
    if (shape.points.empty()) return;
    float scale = high / capital_;
    const float wide = (shape.right - shape.left) * narrow_;
    if (wide * scale > most) scale = most / wide;
    // A small mark (' ` ^ * .) larger, for it to be told from the others.
    if (std::max(shape.right - shape.left, shape.bottom - shape.top) < capital_ * 0.6f) scale *= 1.5f;
    const float middle = (shape.left + shape.right) / 2;
    // A mark keeps its height on the line, high or low, but stays on the key: what the tallest letters take (an accent's).
    float base = y + capital_ * scale / 2;
    const float room = high * 0.68f;
    base += std::max(0.0f, (y - room) - (base + shape.top * scale)) - std::max(0.0f, (base + shape.bottom * scale) - (y + room));
    std::vector<POINT> p;
    for (const Point& one : shape.points) p.push_back({At(x + (one.x - middle) * narrow_ * scale), At(base + one.y * scale)});
    SetDCBrushColor(dc_, colour);
    PolyPolygon(dc_, p.data(), shape.counts.data(), int(shape.counts.size()));
  }

  std::vector<uint32_t> Taken() const {
    GdiFlush();
    std::vector<uint32_t> out(size_t(kSide) * kSide);
    for (uint32_t y = 0; y < kSide; ++y)
      for (uint32_t x = 0; x < kSide; ++x) {
        uint32_t r = 0, g = 0, b = 0, n = 0;
        for (uint32_t i = 0; i < uint32_t(kOver * kOver); ++i) {
          const uint32_t c = pixels_[size_t(y * kOver + i / kOver) * kCanvas + x * kOver + i % kOver] & 0xFFFFFF;
          if (c == Raw(kNothing)) continue;
          r += c >> 16 & 0xFF, g += c >> 8 & 0xFF, b += c & 0xFF, ++n;
        }
        // Without anything there, the outline's own colour: what is around an edge is what it blends with.
        out[size_t(y) * kSide + x] = n ? r / n | g / n << 8 | b / n << 16 | (n * 255 / (kOver * kOver)) << 24
                                       : uint32_t(GetRValue(kInk)) | uint32_t(GetGValue(kInk)) << 8 | uint32_t(GetBValue(kInk)) << 16;
      }
    return out;
  }

 private:
  static constexpr int kEm = 2048;
  struct Shape {
    std::vector<Point> points;
    std::vector<INT> counts;
    float left = 0, top = 0, right = 0, bottom = 0;
  };
  static int At(float v) { return int(std::lround(v * kDrawn)); }
  static uint32_t Raw(COLORREF c) { return uint32_t(GetRValue(c)) << 16 | uint32_t(GetGValue(c)) << 8 | GetBValue(c); }
  Shape Outline(const std::wstring& text) {
    Shape s;
    BeginPath(dc_);
    TextOutW(dc_, 0, 0, text.data(), int(text.size()));
    EndPath(dc_);
    FlattenPath(dc_);
    const int n = GetPath(dc_, nullptr, nullptr, 0);
    std::vector<POINT> p(size_t(std::max(0, n)), POINT{});
    std::vector<BYTE> types(p.size(), 0);
    const bool got = n > 0 && GetPath(dc_, p.data(), types.data(), n) == n;
    AbortPath(dc_);
    if (!got) return s;
    s.left = s.top = 1e9f, s.right = s.bottom = -1e9f;
    for (size_t i = 0; i < p.size(); ++i) {
      if (types[i] == PT_MOVETO) s.counts.push_back(0);
      if (s.counts.empty()) return {};
      ++s.counts.back();
      const Point at = {float(p[i].x), float(p[i].y)};
      s.points.push_back(at);
      s.left = std::min(s.left, at.x), s.right = std::max(s.right, at.x);
      s.top = std::min(s.top, at.y), s.bottom = std::max(s.bottom, at.y);
    }
    return s;
  }

  HDC dc_;
  HBITMAP bitmap_ = nullptr;
  HGDIOBJ was_ = nullptr;
  HFONT font_ = nullptr;
  uint32_t* pixels_ = nullptr;
  float capital_ = 0.0f, narrow_ = 1.0f;
};

// A sign in the middle of (x, y), `h` its height (the mock-up's own shapes, work\icones_clavier\dessine.py).
void DrawSign(Canvas& c, Sign sign, float x, float y, float h, COLORREF face) {
  const float w = h * 0.15f;
  const auto at = [&](std::initializer_list<Point> points) {
    std::vector<Point> out;
    for (const Point& p : points) out.push_back({x + p.x * h, y + p.y * h});
    return out;
  };
  const auto bar = [&](float across, float from, float to, float thick) { c.Line(at({{from, across}, {to, across}}), h * thick, kInk); };
  const auto lock = [&] {  // the lock keys' own
    c.Line(at({{-0.66f, 0.02f}, {-0.66f, -0.3f}, {-0.56f, -0.42f}, {-0.3f, -0.42f}, {-0.2f, -0.3f}, {-0.2f, 0.02f}}), h * 0.11f, kInk);
    c.Box(x - 0.82f * h, y - 0.04f * h, 0.78f * h, 0.56f * h, 0.08f * h, kInk);
  };
  switch (sign) {
    case Sign::kLeft: c.Poly(at({{-0.46f, 0}, {0.3f, -0.48f}, {0.3f, 0.48f}}), kInk); break;
    case Sign::kRight: c.Poly(at({{0.46f, 0}, {-0.3f, -0.48f}, {-0.3f, 0.48f}}), kInk); break;
    case Sign::kUp: c.Poly(at({{0, -0.46f}, {-0.48f, 0.3f}, {0.48f, 0.3f}}), kInk); break;
    case Sign::kDown: c.Poly(at({{0, 0.46f}, {-0.48f, -0.3f}, {0.48f, -0.3f}}), kInk); break;
    case Sign::kSpace: c.Line(at({{-0.7f, 0}, {-0.7f, 0.36f}, {0.7f, 0.36f}, {0.7f, 0}}), w * 1.1f, kInk); break;
    case Sign::kBackspace:
      c.Poly(at({{-0.8f, 0}, {-0.32f, -0.5f}, {0.75f, -0.5f}, {0.75f, 0.5f}, {-0.32f, 0.5f}}), kInk);
      c.Line(at({{-0.02f, -0.22f}, {0.42f, 0.22f}}), w * 0.95f, face);
      c.Line(at({{-0.02f, 0.22f}, {0.42f, -0.22f}}), w * 0.95f, face);
      break;
    case Sign::kDelete:
      c.Poly(at({{0.8f, 0}, {0.32f, -0.5f}, {-0.75f, -0.5f}, {-0.75f, 0.5f}, {0.32f, 0.5f}}), kInk);
      c.Line(at({{0.02f, -0.22f}, {-0.42f, 0.22f}}), w * 0.95f, face);
      c.Line(at({{0.02f, 0.22f}, {-0.42f, -0.22f}}), w * 0.95f, face);
      break;
    case Sign::kEnter:
      c.Line(at({{0.62f, -0.5f}, {0.62f, 0.14f}, {-0.3f, 0.14f}}), w * 1.25f, kInk);
      c.Poly(at({{-0.75f, 0.14f}, {-0.22f, -0.24f}, {-0.22f, 0.52f}}), kInk);
      break;
    case Sign::kTab:
      bar(0, -0.7f, 0.2f, 0.19f);
      c.Poly(at({{0.5f, 0}, {0.02f, -0.36f}, {0.02f, 0.36f}}), kInk);
      c.Line(at({{0.64f, -0.42f}, {0.64f, 0.42f}}), w * 1.1f, kInk);
      break;
    case Sign::kShift:
      c.Poly(at({{0, -0.58f}, {0.56f, 0.02f}, {0.26f, 0.02f}, {0.26f, 0.5f}, {-0.26f, 0.5f}, {-0.26f, 0.02f}, {-0.56f, 0.02f}}), kInk);
      break;
    case Sign::kCaps:
      c.Poly(at({{0, -0.62f}, {0.56f, -0.06f}, {0.26f, -0.06f}, {0.26f, 0.26f}, {-0.26f, 0.26f}, {-0.26f, -0.06f}, {-0.56f, -0.06f}}), kInk);
      bar(0.47f, -0.26f, 0.26f, 0.17f);
      break;
    case Sign::kHome:
      c.Poly(at({{-0.5f, -0.5f}, {0.2f, -0.5f}, {-0.5f, 0.2f}}), kInk);
      c.Line(at({{-0.24f, -0.24f}, {0.46f, 0.46f}}), w * 1.35f, kInk);
      break;
    case Sign::kPageUp:
      c.Poly(at({{0, -0.62f}, {-0.46f, -0.08f}, {0.46f, -0.08f}}), kInk);
      c.Line(at({{0, -0.2f}, {0, 0.6f}}), w * 1.2f, kInk);
      bar(0.14f, -0.36f, 0.36f, 0.13f);
      bar(0.38f, -0.36f, 0.36f, 0.13f);
      break;
    case Sign::kPageDown:
      c.Poly(at({{0, 0.62f}, {-0.46f, 0.08f}, {0.46f, 0.08f}}), kInk);
      c.Line(at({{0, 0.2f}, {0, -0.6f}}), w * 1.2f, kInk);
      bar(-0.14f, -0.36f, 0.36f, 0.13f);
      bar(-0.38f, -0.36f, 0.36f, 0.13f);
      break;
    case Sign::kPrint:  // a picture taken
      c.Box(x - 0.8f * h, y - 0.34f * h, 1.6f * h, 0.88f * h, 0.12f * h, kInk);
      c.Poly(at({{-0.34f, -0.3f}, {-0.2f, -0.54f}, {0.2f, -0.54f}, {0.34f, -0.3f}}), kInk);
      c.Box(x - 0.28f * h, y - 0.18f * h, 0.56f * h, 0.56f * h, 0.28f * h, face);
      c.Box(x - 0.15f * h, y - 0.05f * h, 0.3f * h, 0.3f * h, 0.15f * h, kInk);
      break;
    case Sign::kNumLock:
      lock();
      c.Text(L"1", x + 0.42f * h, y + 0.04f * h, h * 0.9f, h, kInk);
      break;
    case Sign::kScrollLock:
      lock();
      c.Poly(at({{0.46f, -0.56f}, {0.14f, -0.2f}, {0.78f, -0.2f}}), kInk);
      c.Line(at({{0.46f, -0.3f}, {0.46f, 0.34f}}), w, kInk);
      c.Poly(at({{0.46f, 0.6f}, {0.14f, 0.24f}, {0.78f, 0.24f}}), kInk);
      break;
    default: break;
  }
}

float SignHigh(Sign sign) {  // on a key of a whole icon
  switch (sign) {
    case Sign::kBackspace:
    case Sign::kDelete:
    case Sign::kPrint: return 18.0f;
    case Sign::kEnter:
    case Sign::kNumLock:
    case Sign::kScrollLock: return 19.0f;
    default: return 20.0f;
  }
}
float KeyWide(const Cap& cap) {
  switch (cap.sign) {
    case Sign::kSpace: return 58.0f;
    case Sign::kBackspace:
    case Sign::kDelete:
    case Sign::kPrint:
    case Sign::kNumLock:
    case Sign::kScrollLock: return 54.0f;
    case Sign::kEnter: return cap.numpad ? 60.0f : 54.0f;
    case Sign::kTab: return 50.0f;
    case Sign::kText: return cap.numpad || cap.text.size() > 2 ? 56.0f : 46.0f;
    default: return 46.0f;
  }
}

// A key: the dark outline, its top, its front edge below.
void DrawCap(Canvas& c, const Cap& cap, float x, float y, float w, float h, float rim, bool lit, float high) {
  const float r = std::min(w, h) * 0.2f, lip = h * 0.13f;
  const COLORREF face = lit ? kWhite : kAside;
  c.Box(x, y, w, h, r, kInk);
  c.Box(x + rim, y + rim, w - 2 * rim, h - 2 * rim, r * 0.72f, kEdge);
  c.Box(x + rim, y + rim, w - 2 * rim, h - 2 * rim - lip, r * 0.72f, face);
  float middle = x + w / 2, most = w - 2 * rim - std::max(2.0f, w * 0.1f);
  const float across = y + rim + (h - 2 * rim - lip) / 2;
  const bool pad = cap.numpad && h >= 30.0f;
  if (pad) {  // the number pad's own: its keys, small, before what is on this one
    constexpr float one = 3.6f, step = 5.2f;
    const float left = x + rim + 5.0f, top = across - step - one / 2;
    for (int i = 0; i < 9; ++i) c.Box(left + float(i % 3) * step, top + float(i / 3) * step, one, one, 0.6f, kInk);
    const float from = left + 2 * step + one;
    middle = (from + x + w - rim) / 2;
    most = x + w - rim - from - 5.0f;
  }
  if (cap.sign != Sign::kText) return DrawSign(c, cap.sign, middle, across, pad ? high * 0.8f : high, face);
  const size_t n = cap.text.size();
  const bool mark = n == 1 && !IsCharAlphaNumericW(cap.text[0]);
  c.Text(cap.text, middle, across, high * (n == 1 ? mark ? 1.15f : 0.95f : n < 4 ? 0.7f : 0.6f), most, kInk);
}

void DrawMouse(Canvas& c, Sign sign) {
  c.Box(14, 5, 36, 54, 17, kInk);
  c.Box(16.6f, 7.6f, 30.8f, 48.8f, 14.4f, kWhite);
  c.Line({{16.6f, 29}, {47.4f, 29}}, 2.6f, kInk);
  c.Line({{32, 7.6f}, {32, 29}}, 2.6f, kInk);
  if (sign == Sign::kMouseLeft) c.Poly({{32, 7.6f}, {26, 8.4f}, {20.6f, 12}, {17.2f, 17.4f}, {16.6f, 23}, {16.6f, 29}, {32, 29}}, kInk);
  if (sign == Sign::kMouseRight) c.Poly({{32, 7.6f}, {38, 8.4f}, {43.4f, 12}, {46.8f, 17.4f}, {47.4f, 23}, {47.4f, 29}, {32, 29}}, kInk);
  c.Box(28, 12, 8, 13, 4, kInk);
  if (sign != Sign::kMouseMiddle) c.Box(30.2f, 14.2f, 3.6f, 8.6f, 1.8f, kWhite);
}

std::vector<Cap> HeldCaps(const Key& key, HKL layout) {
  std::vector<Cap> held;
  if (key.ctrl) held.push_back(CapOf("Control", layout));
  if (key.alt) held.push_back(CapOf("Alt", layout));
  if (key.shift) held.push_back(CapOf("Shift", layout));
  return held;
}

void DrawOne(Canvas& c, const Key& key, HKL layout) {
  c.Clear();
  const Cap& cap = key.cap;
  if (cap.sign == Sign::kMouseLeft || cap.sign == Sign::kMouseRight || cap.sign == Sign::kMouseMiddle) return DrawMouse(c, cap.sign);
  const std::vector<Cap> held = HeldCaps(key, layout);
  if (held.empty()) {
    const float w = KeyWide(cap);
    return DrawCap(c, cap, (64 - w) / 2, 9, w, 46, 2.6f, cap.sign != Sign::kNone, SignHigh(cap.sign));
  }
  // The ones held with it on its left, smaller.
  constexpr float side = 20.0f, w = 37.0f, h = 42.0f, top = (64 - h) / 2, step = side - 1.5f;
  const float from = std::max(2.0f, top + h - side - step * float(held.size() - 1));
  for (size_t i = 0; i < held.size(); ++i) DrawCap(c, held[i], 2, from + step * float(i), 24.5f, side, 2.0f, true, 11.0f);
  const bool wide = cap.sign == Sign::kSpace || cap.sign == Sign::kBackspace || cap.sign == Sign::kDelete || cap.sign == Sign::kEnter ||
                    cap.sign == Sign::kPrint || cap.sign == Sign::kNumLock || cap.sign == Sign::kScrollLock || cap.sign == Sign::kTab;
  DrawCap(c, cap, 64 - 2 - w, top, w, h, 2.5f, true, SignHigh(cap.sign) * (wide ? 0.72f : 0.86f));
}

// Four keys as they are under the fingers, the one held with them above on the left. `lit`: a bit for each that is meant.
void DrawFour(Canvas& c, const std::array<Key, 4>& keys, uint32_t lit, HKL layout) {
  c.Clear();
  constexpr float side = 21.0f, step = side - 1.5f;
  constexpr float left = (64 - side - 2 * step) / 2, top = (64 - side - step) / 2;
  constexpr int column[4] = {1, 1, 0, 2}, row[4] = {0, 1, 1, 1};  // up, down, left, right
  for (size_t i = 0; i < 4; ++i)
    DrawCap(c, keys[i].cap, left + float(column[i]) * step, top + float(row[i]) * step, side, side, 1.9f, lit >> i & 1, 11.6f);
  const bool same = std::all_of(keys.begin(), keys.end(), [&](const Key& k) { return k.SameHeld(keys[0]); });
  const std::vector<Cap> held = same ? HeldCaps(keys[0], layout) : std::vector<Cap>();
  for (size_t i = 0; i < held.size() && i < 2; ++i) DrawCap(c, held[i], left + (i ? 2.0f : 0.0f) * step, top, side, side, 1.9f, true, 11.6f);
}

// ---- The game's format.

struct Texel {
  int r, g, b, a;
};
uint16_t To565(const Texel& t) {
  return uint16_t((t.r * 31 + 127) / 255 << 11 | (t.g * 63 + 127) / 255 << 5 | (t.b * 31 + 127) / 255);
}
Texel From565(uint16_t c) {
  const int r = c >> 11, g = c >> 5 & 63, b = c & 31;
  return {r << 3 | r >> 2, g << 2 | g >> 4, b << 3 | b >> 2, 255};
}
void Block(const Texel (&t)[16], uint8_t* out) {
  int high = 0, low = 255;
  for (const Texel& one : t) high = std::max(high, one.a), low = std::min(low, one.a);
  out[0] = uint8_t(high), out[1] = uint8_t(low);
  uint64_t bits = 0;
  if (high > low)
    for (int i = 0; i < 16; ++i) {
      const int step = ((high - t[i].a) * 14 + (high - low)) / (2 * (high - low));  // 0: the high one, 7: the low one
      bits |= uint64_t(step == 0 ? 0 : step == 7 ? 1 : step + 1) << (3 * i);
    }
  for (int i = 0; i < 6; ++i) out[2 + i] = uint8_t(bits >> (8 * i));
  // Greys, all of them: from the lightest that is seen to the darkest.
  const auto light = [](const Texel& one) { return one.r + one.g + one.b; };
  const Texel* most = nullptr;
  const Texel* least = nullptr;
  for (const Texel& one : t) {
    if (!one.a && high) continue;
    if (!most || light(one) > light(*most)) most = &one;
    if (!least || light(one) < light(*least)) least = &one;
  }
  const uint16_t c0 = To565(*most), c1 = To565(*least);
  const Texel e0 = From565(c0), e1 = From565(c1);
  const int span = light(e0) - light(e1);
  uint32_t picks = 0;
  for (int i = 0; i < 16; ++i) {
    const int past = span > 0 ? std::clamp(((light(e0) - light(t[i])) * 6 + span) / (2 * span), 0, 3) : 0;
    picks |= uint32_t(past == 0 ? 0 : past == 3 ? 1 : past + 1) << (2 * i);
  }
  const uint8_t colour[8] = {uint8_t(c0),    uint8_t(c0 >> 8),    uint8_t(c1),          uint8_t(c1 >> 8),
                             uint8_t(picks), uint8_t(picks >> 8), uint8_t(picks >> 16), uint8_t(picks >> 24)};
  std::memcpy(out + 8, colour, 8);
}

Texel Of(uint32_t c) { return {int(c & 0xFF), int(c >> 8 & 0xFF), int(c >> 16 & 0xFF), int(c >> 24)}; }
std::vector<uint8_t> Blocks(const std::vector<uint32_t>& picture, uint32_t side) {
  std::vector<uint8_t> out(size_t(side / 4) * (side / 4) * 16);
  for (uint32_t y = 0; y < side; y += 4)
    for (uint32_t x = 0; x < side; x += 4) {
      Texel t[16];
      for (uint32_t i = 0; i < 16; ++i) t[i] = Of(picture[size_t(y + i / 4) * side + x + i % 4]);
      Block(t, &out[(size_t(y / 4) * (side / 4) + x / 4) * 16]);
    }
  return out;
}
std::vector<uint32_t> Halved(const std::vector<uint32_t>& picture, uint32_t side) {
  const uint32_t half = side / 2;
  std::vector<uint32_t> out(size_t(half) * half);
  for (uint32_t y = 0; y < half; ++y)
    for (uint32_t x = 0; x < half; ++x) {
      int r = 0, g = 0, b = 0, a = 0;
      for (uint32_t i = 0; i < 4; ++i) {
        const Texel t = Of(picture[size_t(y * 2 + i / 2) * side + x * 2 + i % 2]);
        r += t.r * t.a, g += t.g * t.a, b += t.b * t.a, a += t.a;
      }
      out[size_t(y) * half + x] = a ? uint32_t(r / a) | uint32_t(g / a) << 8 | uint32_t(b / a) << 16 | uint32_t((a + 2) / 4) << 24
                                    : picture[size_t(y * 2) * side + x * 2] & 0xFFFFFF;
    }
  return out;
}

Icon Made(const Canvas& c, int row, int column, std::string shows) {
  Icon icon;
  icon.row = row, icon.column = column;
  icon.shows = std::move(shows);
  icon.picture = c.Taken();
  std::vector<uint32_t> picture = icon.picture;
  for (uint32_t side = kSide; side >= 4; side /= 2) {
    icon.levels.push_back(Blocks(picture, side));
    if (side > 4) picture = Halved(picture, side);
  }
  return icon;
}

// This thread's keyboard the player's, for its names.
struct Layout {
  explicit Layout(HKL now) : was(ActivateKeyboardLayout(now, 0)) {}
  ~Layout() {
    if (was) ActivateKeyboardLayout(was, 0);
  }
  Layout(const Layout&) = delete;
  Layout& operator=(const Layout&) = delete;
  HKL was;
};
}  // namespace

std::vector<Icon> Draw(const Keys& keys, HKL layout) {
  const Layout now(layout);
  Canvas c;
  std::vector<Icon> out;
  if (!c.Good()) return out;
  struct Single {
    Button button;
    int row, column;
  };
  constexpr Single kSingles[] = {{kA, 7, 4},  {kB, 7, 5},  {kX, 7, 6},  {kY, 7, 7},  {kLT, 1, 0},   {kRT, 1, 1},   {kLB, 1, 2},
                                 {kRB, 1, 3}, {kR3, 1, 4}, {kL3, 1, 6}, {kBack, 0, 2}, {kStart, 0, 3}, {kGuide, 6, 5}};
  for (const Single& one : kSingles) {
    const Key key = Chosen(keys[one.button], layout);
    DrawOne(c, key, layout);
    out.push_back(Made(c, one.row, one.column, key.name.empty() ? "none" : key.name));
  }
  // A stick moved (two icons for each, round and from its side), the cross, and the cross one way: clockwise from up.
  struct Four {
    Button first;
    int row, column;
    uint32_t lit;
  };
  constexpr Four kFours[] = {{kLeftUp, 6, 2, 15}, {kLeftUp, 1, 7, 15}, {kRightUp, 6, 3, 15}, {kRightUp, 1, 5, 15},
                             {kPadUp, 2, 0, 15},  {kPadUp, 2, 1, 1},   {kPadUp, 2, 2, 1 | 8}, {kPadUp, 2, 3, 8},
                             {kPadUp, 2, 4, 2 | 8}, {kPadUp, 2, 5, 2}, {kPadUp, 2, 6, 2 | 4}, {kPadUp, 2, 7, 4}};
  for (const Four& one : kFours) {
    std::array<Key, 4> four;
    std::string shows;
    for (size_t i = 0; i < 4; ++i) {
      four[i] = First(keys[size_t(one.first) + i], layout);
      shows += (i ? " " : "") + (four[i].name.empty() ? std::string("none") : four[i].name);
    }
    DrawFour(c, four, one.lit, layout);
    out.push_back(Made(c, one.row, one.column, std::move(shows)));
  }
  return out;
}

std::vector<uint32_t> DrawKey(std::string_view token, HKL layout) {
  const Layout now(layout);
  Canvas c;
  if (!c.Good()) return {};
  DrawOne(c, KeyOf(token, layout), layout);
  return c.Taken();
}

bool PutOver(const std::vector<Icon>& icons, uint8_t* blocks, size_t pitch, uint32_t width) {
  const uint32_t side = width / kAcross;
  size_t level = 0;
  while (level < 8 && (kSide >> level) > side) ++level;
  if (side < 4 || width % kAcross || (kSide >> level) != side) return false;
  const size_t across = side / 4, row_bytes = across * 16;
  for (const Icon& icon : icons) {
    if (level >= icon.levels.size()) return false;
    for (size_t y = 0; y < across; ++y)
      std::memcpy(blocks + (size_t(icon.row) * across + y) * pitch + size_t(icon.column) * row_bytes, &icon.levels[level][y * row_bytes],
                  row_bytes);
  }
  return true;
}

bool PutOverDds(const std::vector<Icon>& icons, std::vector<uint8_t>& file) {
  const auto u32 = [&](size_t at) {
    uint32_t v = 0;
    std::memcpy(&v, file.data() + at, 4);
    return v;
  };
  constexpr uint32_t kDxt5 = 0x35545844;
  if (file.size() < 128 || std::memcmp(file.data(), "DDS ", 4) || u32(84) != kDxt5 || u32(12) != u32(16)) return false;
  size_t at = 128;
  uint32_t side = u32(16);
  const uint32_t levels = std::max(1u, u32(28));
  for (uint32_t level = 0; level < levels; ++level, side = std::max(1u, side / 2)) {
    const size_t across = (side + 3) / 4, bytes = across * across * 16;
    if (at + bytes > file.size()) return false;
    // Under 4 texels an icon, several are in one block: left as they are, smaller than any is ever shown.
    if (!PutOver(icons, file.data() + at, across * 16, side) && side >= 4 * kAcross) return false;
    at += bytes;
  }
  return true;
}

}  // namespace pgr4::key_icons
