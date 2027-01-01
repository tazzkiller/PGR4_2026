// The stunt on a bike on the left stick's click (01/01/2027, Tazz: « quand une manette a LEFT_THUMB, il faut que figure à moto
// soit mappé dessus et plus sur B (là je ne parle pas pour le cas du volant mais bien quand on joue à la manette) », « il faut
// bien que ce soit le clic, pas juste le joystick »).
//
// The game has one command for it, 18 of the 29 a place has (its data calls it Horn, its texts IDS_TAUNT): a stunt on a bike, a
// gesture in a car (sub_82478B98, sub_82479270). Its key is the layout's (ControllerConfig, pgr4.bin: B in most, RB or X in the
// others, the left stick's click for nothing in any), copied for each place at + 0x1EC (sub_82311C20), 8 bytes a command: its
// key, then a second one. A key is its bit of the XInput buttons (ControllerButtons: LTHUMB 6, B 13; the stick's ways are 18 to
// 21). Every reader goes by that table, so the key is changed there before the game reads its places, and given back as soon as
// it is not to be: whatever plugs the controllers, moves them or chooses another layout.
//
// A wheel keeps its own (2000), with the controller beside it (src/pgr4_wheel_menus.cpp). So does the keyboard, which is none of
// the controllers counted here.
#include "pgr4_pad_taunt.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <filesystem>
#include <mutex>
#include <string>
#include <string_view>
#include <utility>

#include <SDL3/SDL_gamepad.h>

#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/input/flags.h>
#include <rex/logging.h>
#include <rex/system/xmemory.h>

REXCVAR_DEFINE_BOOL(pgr4_pad_taunt_l3, true, "PGR4",
                    "With a controller, the stunt on a bike (the gesture in a car) is on the left stick's click, where it has one, "
                    "instead of the game's own key (B, or what the chosen layout has)");

bool Pgr4P2Probe();  // src/pgr4_profile.cpp: development, with a capture folder

// SDL's own (SDL_gamepad.c), which its start calls: the mappings it knows, without opening any controller.
extern "C" bool SDL_InitGamepadMappings(void);

namespace {
constexpr uint32_t kPlaces = 0x82A90680 + 0x14, kPlaceBytes = 0x760, kKind = 0x685, kKeyValues = 0x6A8;
constexpr uint32_t kCommands = 0x1EC, kTaunt = 18, kLastCommand = 28;
constexpr uint32_t kNoKey = 0x1A, kStickClick = 6, kB = 13;
constexpr uint32_t kLayouts = 0x82B5886C, kLayoutCount = 0x82B58874;
constexpr int32_t kWheelLayout = 2000;
constexpr uint32_t kPlayers = 0x82BFE2B0, kPlayerBytes = 0x22AA0, kPlayerPlace = 0x50, kProfile = 0x82C88E58;
constexpr uint8_t kGamepad = 1, kWheel = 2;  // XINPUT_DEVSUBTYPE_*

uint32_t Be32(const uint8_t* base, uint32_t a) { return rex::memory::load_and_swap<uint32_t>(base + a); }

std::atomic<uint32_t> g_clicks{0};
struct Given {
  bool ours = false;
  uint32_t game = kNoKey;  // the layout's own key
};
std::array<Given, 4> g_given;  // of the thread the game reads its places on

bool OnClick(const uint8_t* base, uint32_t place) {
  return REXCVAR_GET(pgr4_pad_taunt_l3) && (g_clicks.load(std::memory_order_relaxed) >> place & 1) &&
         base[kPlaces + place * kPlaceBytes + kKind] != kWheel;
}
}  // namespace

// Microsoft, "XINPUT and controller subtypes": a gamepad includes LSB; it is optional on the others, or not theirs. SDL reads as
// gamepads some controllers that have none (a GameCube's): its mapping says so, by the binding SDL_GamepadHasButton looks for.
bool Pgr4PadStickClicks(const rex::input::DeviceInfo& pad) {
  static std::once_flag once;
  std::call_once(once, [] {
    SDL_LockJoysticks();
    SDL_InitGamepadMappings();
    SDL_UnlockJoysticks();
    // The player's own, as the SDK reads them (sdl_input_driver.cpp).
    const std::string file = REXCVAR_GET(hid_mappings_file);
    std::error_code none;
    if (!file.empty() && std::filesystem::exists(file, none)) SDL_AddGamepadMappingsFromFile(file.c_str());
  });
  std::string said = "SDL has no mapping of it";
  bool has = pad.subtype == kGamepad;
  if (char* const mapping = SDL_GetGamepadMappingForGUID(SDL_StringToGUID(pad.guid.c_str()))) {
    const std::string_view text = mapping;
    const size_t at = text.find(",leftstick:");
    said = at == std::string_view::npos ? "no leftstick in SDL's mapping of it"
                                        : "SDL: " + std::string(text.substr(at + 1, text.find(',', at + 1) - at - 1));
    has = has && at != std::string_view::npos;
    SDL_free(mapping);
  }
  REXLOG_INFO("PGR4 pad: \"{}\" ({}, subtype {}): {} ({})", pad.name, pad.guid, pad.subtype,
              has ? "the left stick clicks" : "no click of the left stick", said);
  return has;
}

void Pgr4PadTauntPlaces(uint32_t places) { g_clicks.store(places, std::memory_order_relaxed); }

void Pgr4PadTauntFrame(uint8_t* base) {
  for (uint32_t p = 0; p < 4; ++p) {
    const uint32_t at = kPlaces + p * kPlaceBytes + kCommands + kTaunt * 8, key = Be32(base, at);
    const bool now = OnClick(base, p);
    Given& given = g_given[p];
    if (key != kStickClick) given = {false, key};  // given, or given again, by the game
    if (now == (key == kStickClick)) continue;
    if (now) {
      given.ours = true;
      rex::memory::store_and_swap<uint32_t>(base + at, kStickClick);
      REXLOG_INFO("PGR4 pad: place {}: the stunt on the left stick's click (the layout's key: {})", p + 1, given.game);
    } else if (given.ours) {
      given.ours = false;
      rex::memory::store_and_swap<uint32_t>(base + at, given.game);
      REXLOG_INFO("PGR4 pad: place {}: the stunt on the layout's key again, {}", p + 1, given.game);
    }
  }
}

bool Pgr4PadTauntShown(const uint8_t* base) {
  const uint32_t player = Be32(base, kProfile);
  const uint32_t place = player < 4 ? base[kPlayers + player * kPlayerBytes + kPlayerPlace] : 4;
  return place < 4 && OnClick(base, place);
}

// (_, a layout, a key): the text of what it does, for the options' screen of the controls (sub_8259A4F8) alone. A key that did
// the stunt and nothing else does nothing any more: that screen leaves those out.
REX_EXTERN(__imp__sub_824FEF70);
REX_HOOK_RAW(sub_824FEF70) {
  const int32_t asked = ctx.r4.s32;
  if (asked != kWheelLayout && Pgr4PadTauntShown(base)) {
    const uint32_t list = Be32(base, kLayouts), count = Be32(base, kLayoutCount);
    for (uint32_t i = 0; list && i < count; ++i) {
      const uint32_t layout = Be32(base, list + 4 * i);
      if (int32_t(Be32(base, layout + 4)) != asked) continue;
      const auto on = [&](uint32_t command) { return Be32(base, Be32(base, layout + 0x10 + 8 * command)) == ctx.r5.u32; };
      bool alone = on(kTaunt);
      for (uint32_t c = 6; alone && c <= kLastCommand; ++c) alone = c == kTaunt || !on(c);  // the menus' six are not said
      if (alone) ctx.r5.u64 = kNoKey;
      break;
    }
  }
  __imp__sub_824FEF70(ctx, base);
}

// Development: the stunt from the button to the vehicle, in values, each time one of them changes.
void Pgr4PadTauntProbe(const uint8_t* base) {
  if (!Pgr4P2Probe()) return;
  static std::array<uint32_t, 4> keys{};
  for (uint32_t p = 0; p < 4; ++p) {
    const uint32_t pad = kPlaces + p * kPlaceBytes, key = Be32(base, pad + kCommands + kTaunt * 8);
    const auto held = [&](uint32_t k) { return uint32_t(k < kNoKey && base[pad + kKeyValues + k] > 127); };
    const uint32_t now = held(key) | held(kStickClick) << 1 | held(kB) << 2 | key << 3;
    const uint32_t was = std::exchange(keys[p], now);
    if (now == was || !((now | was) & 7)) continue;
    REXLOG_INFO("PGR4 pad probe: place {}: the stunt's key {}: {}; the left stick's click {}, B {}", p + 1, key,
                now & 1 ? "held" : "up", now & 2 ? "held" : "up", now & 4 ? "held" : "up");
  }
  // What sub_82478B98 reads of each vehicle.
  static std::array<uint8_t, 8> vehicles{};
  const uint32_t list = Be32(base, 0x82A84478), count = std::min<uint32_t>(Be32(base, 0x82A84480), 8);
  for (uint32_t i = 0; list && i < count; ++i) {
    const uint32_t v = Be32(base, list + 8 * i + 4);
    if (!v || !base[v + 0x19]) continue;
    const uint32_t kind = Be32(base, v + 0x10), car = kind == 0 ? Be32(base, v + 0x328) : 0;
    const uint8_t now = kind == 1 ? base[v + 0xCA1] : car ? base[car + 0x17] : 0;
    if (std::exchange(vehicles[i], now) != now)
      REXLOG_INFO("PGR4 pad probe: vehicle {} ({}, driver {}): the stunt {}", i, kind == 1 ? "bike" : "car", Be32(base, v + 0x14),
                  now ? "asked for" : "let go");
  }
}
