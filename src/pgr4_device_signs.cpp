// pgr4_device_signs.h.
#include "pgr4_device_signs.h"

#include <atomic>
#include <chrono>
#include <cstring>
#include <utility>
#include <vector>

#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/input/input_system.h>
#include <rex/logging.h>
#include <rex/runtime.h>
#include <rex/system/xmemory.h>
#include <rex/ui/image_decode.h>

#include "online/friends.h"
#include "pgr4_achievement_notice.h"
#include "pgr4_online_sessions.h"
#include "pgr4_wheel.h"

REXCVAR_DECLARE(bool, mnk_mode);  // the SDK's: the keyboard, and the player it is
REXCVAR_DECLARE(int32_t, mnk_player);
REXCVAR_DECLARE(bool, pgr4_online_device_signs);       // src/pgr4_online_friends.cpp
REXCVAR_DECLARE(int32_t, pgr4_online_test_device);     // src/pgr4_profile.cpp
bool Pgr4P2Probe();  // src/pgr4_profile.cpp: development, pgr4_native_capture_dir set

REX_EXTERN(sub_82880358);  // (x, y, width, height, pictures, layer, ..., colours, justification): one more picture
REX_EXTERN(sub_8287F850);  // (u, v, width, height, pictures, 0, texture's name): what the last one shows

namespace {
constexpr uint8_t kPicture[] = {
#include "pgr4_device_signs.inc"
};
constexpr uint32_t kSide = 128;
std::atomic<bool> g_wanted{false};
std::atomic<uint32_t> g_texture{0};

constexpr uint32_t kPlayers = 0x82BFE2B0, kPlayerBytes = 0x22AA0, kPlayerPlace = 0x50;
constexpr uint32_t kLocal[2] = {0x82C88E50, 0x82C88E54};  // this PC's two players: indexes, -1 without
std::atomic<int> g_playing[2] = {-1, -1};

uint32_t Be32(const uint8_t* base, uint32_t a) { return rex::memory::load_and_swap<uint32_t>(base + a); }
void Put32(uint8_t* base, uint32_t a, uint32_t v) { rex::memory::store_and_swap<uint32_t>(base + a, v); }
float Real(const uint8_t* base, uint32_t a) { return rex::memory::load_and_swap<float>(base + a); }
void PutReal(uint8_t* base, uint32_t a, float v) { rex::memory::store_and_swap<float>(base + a, v); }

// The device last used at a place, as the SDK chose it (InputSystem::ChooseDeviceForUser): it says no device's name, but the
// keyboard answers every button (0xFFFF, mnk_input_driver.cpp), which no controller does (0xF3FF,
// sdl_input_driver.cpp, ReadCapabilities). The place's silent device answers as the keyboard: it counts for it only
// where the keyboard is that player's.
int DeviceAt(int place) {
  using namespace pgr4::online;
  if (Pgr4PlaceIsWheel(place)) return kWheel;
  if (!REXCVAR_GET(mnk_mode) || REXCVAR_GET(mnk_player) != place + 1) return kPad;
  const rex::Runtime* const runtime = rex::Runtime::instance();
  auto* const input = runtime ? static_cast<rex::input::InputSystem*>(runtime->input_system()) : nullptr;
  rex::input::X_INPUT_CAPABILITIES caps = {};
  if (!input || input->GetCapabilities(uint32_t(place), 0, &caps) != rex::X_RESULT(0)) return kPad;
  return uint16_t(caps.gamepad.buttons) == 0xFFFF ? kKeyboard : kPad;
}
}  // namespace

void Pgr4ReadDevices(const uint8_t* base) {
  using Clock = std::chrono::steady_clock;
  static Clock::time_point looked{};
  const Clock::time_point now = Clock::now();
  if (looked != Clock::time_point{} && now - looked < std::chrono::seconds(1)) return;
  looked = now;
  // Player 1 is controller 1's place even before the game has made it a player of the race.
  const uint32_t second = Be32(base, kLocal[1]);
  const int place = second < 4 ? base[kPlayers + second * kPlayerBytes + kPlayerPlace] : 4;
  int device[2] = {DeviceAt(0), place < 4 ? DeviceAt(place) : -1};
  if (const int told = Pgr4P2Probe() ? REXCVAR_GET(pgr4_online_test_device) : -1; told >= 0) {
    device[0] = told % 10 % 3;
    if (device[1] >= 0) device[1] = told / 10 % 3;
  }
  for (int i = 0; i < 2; ++i)
    if (g_playing[i].exchange(device[i]) != device[i] && Pgr4P2Probe())
      REXLOG_INFO("PGR4 online probe: player {} plays with {}", i + 1,
                  device[i] == pgr4::online::kWheel      ? "a wheel"
                  : device[i] == pgr4::online::kKeyboard ? "the keyboard"
                  : device[i] == pgr4::online::kPad      ? "a controller"
                                                         : "nothing: nobody");
}
int Pgr4PlayerDevice(int player) { return g_playing[player ? 1 : 0]; }

void Pgr4WantDeviceSigns() { g_wanted = true; }
bool Pgr4DeviceSignsReady() { return g_texture != 0; }
uint32_t Pgr4DeviceSignsTexture() { return g_texture; }

void Pgr4DrawDeviceSigns(PPCContext& ctx, uint8_t* base) {
  static bool tried = false;
  if (!g_wanted || std::exchange(tried, true)) return;
  int width = 0, height = 0;
  const std::vector<uint8_t> all = rex::ui::DecodeImageRGBA(kPicture, sizeof(kPicture), width, height);
  const bool read = width == int(kSide) && height == int(kSide) && all.size() == size_t(kSide) * kSide * 4;
  const uint32_t texture = read ? Pgr4MakePicture(ctx, base, kSide) : 0;
  if (!texture || !Pgr4WritePicture(ctx, base, texture, kSide, all)) {
    REXLOG_WARN("PGR4 online: the players are without the sign of what they play with (picture {} x {}, texture {:08X})",
                width, height, texture);
    return;
  }
  g_texture = texture;
  REXLOG_INFO("PGR4 online: the signs of the controller, the wheel and the keyboard are ready");
}

// ---- The lobbies' lines, the party's and the races', drawn by the game's own four functions: a flag, a bar with
// the nickname in it, then more columns. A column has its text's place and its bar's, from that one. Online, the
// nickname alone moves, by the sign's width, its bar where it was; the sign then goes where it began. The sign
// keeps the gap it has in the friends' window, and its share of the bar as in the drawing Tazz was shown.
namespace {
constexpr uint32_t kColumn = 0x8F98;  // the nicknames': x, y, the bar's width, height, and its place from there
constexpr uint32_t kBarHeight = kColumn + 0x0C, kBarX = kColumn + 0x10, kBarY = kColumn + 0x14;
constexpr uint32_t kLeft = 0x24, kTop = 0x28, kLayer = 0x1C, kJustify = 0x21;  // in any panel of the game's
constexpr uint32_t kPictures = 0x82C9B4F0, kPicturesMade = 0x50, kPlain = 0x82C9B4E0;
constexpr uint32_t kUser = 0xE0;  // in a player of either list: the identifier
constexpr float kShare = 61.0f / 72.0f, kGap = 4.0f;
constexpr int kLinesMost = 8;
std::atomic<uint32_t> g_lobby_signs{0};

struct Lines {
  float side, x, first, step;  // the sign's, and the first line's top
  int devices[kLinesMost];
  int count = 0;
};

bool InLobbies() {
  if (!Pgr4Online() || !REXCVAR_GET(pgr4_online_device_signs)) return false;
  Pgr4WantDeviceSigns();
  return Pgr4DeviceSignsReady();
}

enum Lobby : uint32_t { kPartyLobby = 1, kRaceLobby, kRankedLobby };
void DrawLines(PPCContext& ctx, uint8_t* base, uint32_t panel, const Lines& lines, Lobby lobby) {
  const PPCContext saved = ctx;
  // A caller's frame: where the game's own calls put their last two arguments, then the four corners' colour.
  const uint32_t stack = saved.r1.u32 - 0x100, colours = stack + 0x70;
  uint32_t all = lobby;
  for (int i = lines.count; i < kLinesMost; ++i) all *= 4;
  for (int i = lines.count - 1; i >= 0; --i) all = all * 4 + uint32_t(lines.devices[i] + 1);
  for (int i = 0; i < lines.count; ++i) {
    const int device = lines.devices[i];
    if (device < 0) continue;
    Put32(base, stack, saved.r1.u32);
    Put32(base, stack + 84, 0);
    Put32(base, stack + 92, kPlain);
    std::memset(base + colours, 0xFF, 16);
    const uint32_t made = Be32(base, kPictures + kPicturesMade);
    ctx.r1.u64 = stack;
    ctx.f1.f64 = lines.x;
    ctx.f2.f64 = lines.first + lines.step * float(i);
    ctx.f3.f64 = ctx.f4.f64 = lines.side;
    ctx.r3.u64 = kPictures;
    ctx.r4.s64 = int8_t(Be32(base, panel + kLayer));
    ctx.r9.u64 = colours;
    ctx.r10.s64 = int8_t(base[panel + kJustify]);
    sub_82880358(ctx, base);
    ctx = saved;
    if (Be32(base, kPictures + kPicturesMade) == made) break;  // the screen's list is full
    ctx.r1.u64 = stack;
    ctx.f1.f64 = device & 1 ? 0.5 : 0;
    ctx.f2.f64 = device & 2 ? 0.5 : 0;
    ctx.f3.f64 = ctx.f4.f64 = 0.5;
    ctx.r3.u64 = kPictures;
    ctx.r4.u64 = 0;
    ctx.r5.s64 = kDeviceSigns;
    sub_8287F850(ctx, base);
    ctx = saved;
  }
  if (g_lobby_signs.exchange(all) != all && Pgr4P2Probe())
    REXLOG_INFO("PGR4 online probe: the {}'s lobby: {} lines, signs {:05X}, {:.2f} wide at {:.2f}, {:.2f} then each {:.2f}",
                lobby == kPartyLobby ? "party" : lobby == kRaceLobby ? "race" : "ranked race", lines.count, all, lines.side, lines.x, lines.first, lines.step);
}

// The nicknames moved for the time of the game's own drawing.
class Moved {
 public:
  Moved(uint8_t* base, uint32_t panel, float by)
      : base_(base), column_(panel + kColumn), bar_(panel + kBarX), x_(Real(base, column_)), ox_(Real(base, bar_)) {
    PutReal(base_, column_, x_ + by);
    PutReal(base_, bar_, ox_ - by);
  }
  ~Moved() {
    PutReal(base_, column_, x_);
    PutReal(base_, bar_, ox_);
  }

 private:
  uint8_t* base_;
  uint32_t column_, bar_;
  float x_, ox_;
};

Lines LinesOf(const uint8_t* base, uint32_t panel, float top, uint32_t step_at) {
  Lines lines;
  const float bar = Real(base, panel + kBarHeight);
  lines.side = bar * kShare;
  lines.x = Real(base, panel + kLeft) + Real(base, panel + kColumn);
  lines.first = top + Real(base, panel + kColumn + 4) + Real(base, panel + kBarY) + (bar - lines.side) / 2;
  lines.step = Real(base, panel + step_at);
  return lines;
}
int DeviceOf(const uint8_t* base, uint32_t player) {
  return Pgr4OnlineDeviceOf(base, rex::memory::load_and_swap<uint64_t>(base + player + kUser));
}
}  // namespace

double Pgr4LobbySigns() { return g_lobby_signs; }

namespace {
// The party's list, a line for each PC in the list's order (sub_82674328), drawn by `draw`.
template <typename F>
void PartyLines(PPCContext& ctx, uint8_t* base, uint32_t step_at, F draw) {
  const uint32_t panel = ctx.r3.u32, party = Be32(base, 0x82A42C40);
  if (!party || !InLobbies()) return draw(ctx, base);
  Lines lines = LinesOf(base, panel, Real(base, panel + kTop), step_at);
  {
    const Moved moved(base, panel, lines.side + kGap);
    draw(ctx, base);
  }
  const uint32_t count = Be32(base, party + 0x1EB68);
  uint32_t player = Be32(base, party + 0x1EB60);
  for (; player && lines.count < kLinesMost && uint32_t(lines.count) < count; player = Be32(base, player + 4))
    lines.devices[lines.count++] = DeviceOf(base, player);
  DrawLines(ctx, base, panel, lines, kPartyLobby);
}
}  // namespace

// (panel): the party's lobby.
REX_EXTERN(__imp__sub_82622208);
REX_HOOK_RAW(sub_82622208) {
  if (!base[ctx.r3.u32 + 0x90E4]) return __imp__sub_82622208(ctx, base);
  PartyLines(ctx, base, 0x9150, __imp__sub_82622208);
}
// (panel): the party again, on the screen that looks for a ranked race.
REX_EXTERN(__imp__sub_82620BF8);
REX_HOOK_RAW(sub_82620BF8) {
  if (!base[0x82A42C31]) return __imp__sub_82620BF8(ctx, base);
  PartyLines(ctx, base, 0x9160, __imp__sub_82620BF8);
}

namespace {
// The player with that number in the race's list, as sub_8266C398 finds it; 0 if none. Then whether it is a person.
uint32_t RacePlayer(const uint8_t* base, uint32_t race, uint8_t number) {
  uint32_t player = Be32(base, race + 0x21920);
  while (player && base[player + 0x0C] != number) player = Be32(base, player + 4);
  return player;
}
bool Person(PPCContext& ctx, uint8_t* base, uint32_t player) {
  const PPCContext saved = ctx;
  ctx.r1.u64 = saved.r1.u32 - 0x100;
  Put32(base, ctx.r1.u32, saved.r1.u32);
  ctx.r3.u64 = player;
  rex::runtime::ResolveIndirectFunction(Be32(base, Be32(base, player) + 4))(ctx, base);
  const bool person = ctx.r3.u32 == 1;
  ctx = saved;
  return person;
}
}  // namespace

// (panel): a race's own lobby, of a custom match; the same panel is drawn for the races offline. Eight places there,
// taken or not: a person's has the state 2 or 3, a driver of the game's 4.
REX_EXTERN(__imp__sub_82610650);
REX_HOOK_RAW(sub_82610650) {
  const uint32_t panel = ctx.r3.u32, race = Be32(base, 0x82A42B28);
  if (!race || !base[panel + 0x90EF] || !InLobbies()) return __imp__sub_82610650(ctx, base);
  Lines lines = LinesOf(base, panel, Real(base, panel + kTop), 0x91A0);
  {
    const Moved moved(base, panel, lines.side + kGap);
    __imp__sub_82610650(ctx, base);
  }
  constexpr uint32_t kPlaces = 0x82B5DD98, kPlaceBytes = 0x48, kNumber = 0x3B;
  for (; lines.count < kLinesMost; ++lines.count) {
    const uint32_t place = kPlaces + uint32_t(lines.count) * kPlaceBytes, state = Be32(base, place);
    const uint32_t player = state == 2 || state == 3 ? RacePlayer(base, race, base[place + kNumber]) : 0;
    lines.devices[lines.count] = player && Person(ctx, base, player) ? DeviceOf(base, player) : -1;
  }
  DrawLines(ctx, base, panel, lines, kRaceLobby);
}

// (top, panel): the lines of a ranked race's lobby. Each has a player's number; only a person's takes a line.
REX_EXTERN(__imp__sub_8261D7C8);
REX_HOOK_RAW(sub_8261D7C8) {
  const uint32_t panel = ctx.r3.u32, race = Be32(base, 0x82A42B28);
  if (!race || !InLobbies()) return __imp__sub_8261D7C8(ctx, base);
  Lines lines = LinesOf(base, panel, float(ctx.f1.f64), 0x9270);
  {
    const Moved moved(base, panel, lines.side + kGap);
    __imp__sub_8261D7C8(ctx, base);
  }
  const int count = int(Be32(base, panel + 0x9110));
  for (int i = 0; i < count && i < kLinesMost; ++i) {
    const uint32_t player = RacePlayer(base, race, base[panel + 0x9108 + uint32_t(i)]);
    if (player && Person(ctx, base, player)) lines.devices[lines.count++] = DeviceOf(base, player);
  }
  DrawLines(ctx, base, panel, lines, kRankedLobby);
}
