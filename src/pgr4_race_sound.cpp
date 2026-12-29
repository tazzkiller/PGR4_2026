// The game's sound after a race (local change, 29/12/2026).
//
// At every cut of a television camera (after the finish, in a replay) the game silences its whole
// output for 5 updates of the race's sound: sub_82689A60's event 3 (TVInstantCutActionIn) raises a
// flag (0x82C89A48); the race's sound update (sub_8268BA78) then starts a countdown (0x82C89AA0,
// from 0x82A638B8: 5), puts the output's gain at 0 while it runs (the sound system's method +28,
// sub_827E3018: the output ring's +28, by which sub_8280E918 multiplies everything the game plays)
// and at 1 once it is over. Nothing else in the game writes that gain.
//
// The update stops with the race (sub_824C6580 -> sub_8269C6A0, event 5). A race closed within those
// 5 updates left the gain at 0: no sound at all in the menus, music and clicks included, until the
// next race's sound started. Seen on 29/12/2026 (Tazz, back in the party's lobby after an online
// race): countdown 1, gain 0, the music still arriving at the ring. Online, the player who has
// finished watches the television cameras until the session closes the race: a cut every 494 frames
// on average on 28/12/2026, so one race in a hundred.
//
// The same update leaves both alone while the finish's music plays (sub_826A03A8, PostRaceWinStart
// and PostRaceLoseStart: byte +0xAB28 of the sound's object): begun within the 5 updates, that music
// could not be heard.
//
// So the silence ends with the race, and with the finish's music. In every other case the game's 5
// updates run as they did.
#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/logging.h>
#include <rex/ppc/context.h>
#include <rex/ppc/func.h>

#include <bit>
#include <chrono>
#include <cstdint>
#include <cstring>

REXCVAR_DEFINE_BOOL(pgr4_race_silence_ends, true, "PGR4",
                    "The short silence at a television camera's cut ends when the race closes during it "
                    "(false: as the original game, no sound in the menus until the next race)");
REXCVAR_DEFINE_BOOL(pgr4_race_silence_test, false, "PGR4",
                    "Development: every race closes within a camera cut's silence");

bool Pgr4P2Probe();  // src/pgr4_profile.cpp: development, pgr4_native_capture_dir set

REX_EXTERN(__imp__sub_8268BA78);
REX_EXTERN(__imp__sub_8269C6A0);
REX_EXTERN(sub_827E3018);

namespace {

constexpr uint32_t kSoundSystem = 0x82C89A4C;  // a pointer to it
constexpr uint32_t kOutput = 4508;             // in it: a pointer to the output ring
constexpr uint32_t kGain = 28;                 // in the ring
constexpr uint32_t kCutFlag = 0x82C89A48;
constexpr uint32_t kCountdown = 0x82C89AA0;
constexpr uint32_t kOne = 0x82258A24;     // the 1.0 the game's update gives the gain
constexpr uint32_t kFinishMusic = 0xAB28;  // in the race's sound object
constexpr uint32_t kRaceClosed = 5;       // sub_8269C6A0's event

uint32_t Load(const uint8_t* base, uint32_t a) {
  uint32_t v;
  std::memcpy(&v, base + a, 4);
  return __builtin_bswap32(v);
}
void Store(uint8_t* base, uint32_t a, uint32_t v) {
  v = __builtin_bswap32(v);
  std::memcpy(base + a, &v, 4);
}

// The output ring; 0 before the game's sound has started.
uint32_t Output(const uint8_t* base) {
  const uint32_t system = Load(base, kSoundSystem);
  return system ? Load(base, system + kOutput) : 0;
}
float Gain(const uint8_t* base, uint32_t output) {
  return std::bit_cast<float>(Load(base, output + kGain));
}

// The gain given back as the game's own update does at its countdown's end.
void EndSilence(PPCContext& ctx, uint8_t* base, const char* why) {
  const uint32_t output = Output(base);
  if (!output) return;
  const uint32_t left = Load(base, kCountdown);
  const float gain = Gain(base, output);
  if (!left && gain != 0.0f) return;
  const PPCContext saved = ctx;
  Store(base, kCountdown, 0);
  ctx.r3.u64 = Load(base, kSoundSystem);
  ctx.f1.f64 = double(std::bit_cast<float>(Load(base, kOne)));
  sub_827E3018(ctx, base);
  ctx = saved;
  REXLOG_INFO("PGR4 race sound: the silence of a camera's cut ended with {} ({} updates left, output's "
              "gain {:.1f} -> {:.1f})",
              why, left, gain, Gain(base, output));
}

}  // namespace

// The race's sound, each frame of a race: r3 its object, r4 the number of views.
REX_HOOK_RAW(sub_8268BA78) {
  const uint32_t sound = ctx.r3.u32;
  if (base[sound + kFinishMusic] && REXCVAR_GET(pgr4_race_silence_ends))
    EndSilence(ctx, base, "the finish's music");
  __imp__sub_8268BA78(ctx, base);
  // Development: each silence, its updates and its length.
  if (!Pgr4P2Probe()) return;
  static bool silent = false;
  static int updates = 0;
  static std::chrono::steady_clock::time_point since;
  const uint32_t output = Output(base);
  if (!output) return;
  const bool now = Gain(base, output) == 0.0f;
  if (now && !silent) {
    updates = 0;
    since = std::chrono::steady_clock::now();
  }
  if (now) ++updates;
  if (!now && silent)
    REXLOG_INFO("PGR4 race sound: a camera's cut, silent for {} updates, {:.0f} ms", updates,
                std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - since).count());
  silent = now;
}

// The race's sound told of the race: r4 0 made, 1 the menus, 3 the race starts, 5 it closes (its
// update stops there).
REX_HOOK_RAW(sub_8269C6A0) {
  const uint32_t event = ctx.r4.u32;
  __imp__sub_8269C6A0(ctx, base);
  if (event != kRaceClosed) return;
  if (REXCVAR_GET(pgr4_race_silence_test) && Pgr4P2Probe()) {
    if (const uint32_t output = Output(base)) {
      // As read in the faulty game: the countdown at 1, the gain at 0.
      Store(base, kCountdown, 1);
      Store(base, output + kGain, 0);
      REXLOG_INFO("PGR4 race sound: test, the race closes within a camera cut's silence");
    }
  }
  if (REXCVAR_GET(pgr4_race_silence_ends)) EndSilence(ctx, base, "the race");
}

// Each game frame (sub_824C6FD8), races and menus alike: an output left at 0 for a second, which no
// cut does (5 updates), in the log with all that decides it.
void Pgr4RaceSoundWatch(const uint8_t* base) {
  static bool silent = false, told = false;
  static std::chrono::steady_clock::time_point since;
  const uint32_t output = Output(base);
  if (!output) return;
  if (Gain(base, output) != 0.0f) {
    if (told) REXLOG_INFO("PGR4 race sound: the game's output is back");
    silent = told = false;
    return;
  }
  const auto now = std::chrono::steady_clock::now();
  if (!silent) {
    silent = true;
    since = now;
  } else if (!told && now - since > std::chrono::seconds(1)) {
    told = true;
    REXLOG_WARN("PGR4 race sound: FAULT, the game's output silent for a second (flag {}, countdown {})",
                base[kCutFlag], Load(base, kCountdown));
  }
}
