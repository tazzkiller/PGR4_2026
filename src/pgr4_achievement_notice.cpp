// pgr4_achievement_notice.h: what the notice of an achievement needs, but for its window: which ones, and
// their picture given to the game's screens as one more texture.
#include "pgr4_achievement_notice.h"

#include <algorithm>
#include <atomic>
#include <cstring>
#include <iterator>
#include <mutex>
#include <random>

#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/logging.h>
#include <rex/memory/utils.h>
#include <rex/runtime.h>
#include <rex/system/kernel_state.h>
#include <rex/system/util/xdbf_utils.h>
#include <rex/system/xmemory.h>
#include <rex/ui/image_decode.h>

#include "pgr4_device_signs.h"

bool Pgr4P2Probe();  // src/pgr4_profile.cpp

REX_EXTERN(sub_822B3238);  // (width, height, levels, format): a texture's bytes
REX_EXTERN(sub_8230BEB0);  // (bytes, alignment, protection): memory the GPU reads
REX_EXTERN(sub_822B3FC8);  // (width, height, levels, usage, format, memory): the texture
REX_EXTERN(sub_826C87A0);  // (a texture, level): its surface
REX_EXTERN(sub_826C8CD8);  // LockRect(surface, rect, area, flags)
REX_EXTERN(sub_826C6BA8);  // UnlockRect(surface)
REX_EXTERN(sub_826CF670);  // the surface released

REXCVAR_DEFINE_BOOL(pgr4_achievement_notice, true, "PGR4",
                    "A notice when an achievement unlocks, in the window of the friends' notices (read when the "
                    "game starts)");
// The friends' notices stay 7 s; these 4 (Tazz, 29/12/2026).
REXCVAR_DEFINE_DOUBLE(pgr4_achievement_notice_seconds, 4, "PGR4",
                      "How long the notice of an achievement stays, in seconds (1 at least)");

namespace {

std::mutex g_mutex;
std::vector<uint32_t> g_unlocked;

// The picture, on the game's thread but for these, which its drawing reads too.
constexpr uint32_t kSide = 64;
std::atomic<uint32_t> g_texture{0};
std::atomic<uint32_t> g_wanted{0}, g_drawn{0};  // achievements, 0: none
uint32_t g_failed = 0;

// The PNG of an achievement (64 x 64 in the game's file), as red, green, blue, alpha.
std::vector<uint8_t> Picture(uint32_t image) {
  auto* kernel = rex::system::kernel_state();
  if (!kernel) return {};
  const auto block = kernel->title_xdbf().GetEntry(rex::system::util::XdbfSection::kImage, image);
  if (!block) return {};
  int width = 0, height = 0;
  std::vector<uint8_t> all = rex::ui::DecodeImageRGBA(block.buffer, block.size, width, height);
  if (width != int(kSide) || height != int(kSide) || all.size() < size_t(kSide) * kSide * 4) return {};
  return all;
}

}  // namespace

// Made once, as the game makes the photos' (sub_824B8200, 0x824B8268 to 0x824B82E0: the same calls and
// format). Its fetch constant reads the alpha as one, for photos: here the texels'
// (src/pgr4_menu.cpp, SetPhotoTextureAlpha).
uint32_t Pgr4MakePicture(PPCContext& ctx, uint8_t* base, uint32_t side) {
  constexpr uint32_t kFormat = 0x28280106, kWord3 = 0x1C + 12, kAlphaMask = 7u << 10;
  constexpr uint32_t kOne = 5u << 10, kTexels = 3u << 10;
  const PPCContext saved = ctx;
  ctx.r3.u64 = side;
  ctx.r4.u64 = side;
  ctx.r5.u64 = 1;
  ctx.r6.u64 = kFormat;
  sub_822B3238(ctx, base);
  const uint32_t bytes = ctx.r3.u32;
  ctx = saved;
  ctx.r3.u64 = bytes;
  ctx.r4.u64 = 0x1000;
  ctx.r5.u64 = 4;
  sub_8230BEB0(ctx, base);
  const uint32_t memory = ctx.r3.u32;
  ctx = saved;
  if (!memory) {
    REXLOG_WARN("PGR4 pictures: no memory for a picture ({} bytes)", bytes);
    return 0;
  }
  ctx.r3.u64 = side;
  ctx.r4.u64 = side;
  ctx.r5.u64 = 1;
  ctx.r6.u64 = 0;
  ctx.r7.u64 = kFormat;
  ctx.r8.u64 = memory;
  sub_822B3FC8(ctx, base);
  const uint32_t texture = ctx.r3.u32;
  ctx = saved;
  if (!texture) return 0;
  const uint32_t found = rex::memory::load_and_swap<uint32_t>(base + texture + kWord3);
  if ((found & kAlphaMask) == kOne)
    rex::memory::store_and_swap<uint32_t>(base + texture + kWord3, (found & ~kAlphaMask) | kTexels);
  else
    REXLOG_WARN("PGR4 pictures: the texture's fetch word 3 is {:08X}: its corners stay black", found);
  if (Pgr4P2Probe())
    REXLOG_INFO("PGR4 achievements probe: a picture's texture made: {:08X}, {} x {}, {} bytes at {:08X}, fetch "
                "{:08X} {:08X}, word 3 {:08X} -> {:08X}",
                texture, side, side, bytes, memory, rex::memory::load_and_swap<uint32_t>(base + texture + 0x1C),
                rex::memory::load_and_swap<uint32_t>(base + texture + 0x20), found,
                rex::memory::load_and_swap<uint32_t>(base + texture + kWord3));
  return texture;
}

// As the achievements' screen writes its own (WriteAchievementAtlas): locked by the game's function, for the
// renderer to know that it changes.
bool Pgr4WritePicture(PPCContext& ctx, uint8_t* base, uint32_t texture, uint32_t side,
                      const std::vector<uint8_t>& picture) {
  static uint32_t rect = 0;  // the lock's answer: the pitch, then the texels
  if (!rect) rect = rex::system::kernel_memory()->SystemHeapAlloc(16);
  if (!rect) return false;
  std::memset(base + rect, 0, 16);
  const PPCContext saved = ctx;
  ctx.r3.u64 = texture;
  ctx.r4.u64 = 0;
  sub_826C87A0(ctx, base);
  const uint32_t surface = ctx.r3.u32;
  ctx = saved;
  if (!surface) return false;
  ctx.r3.u64 = surface;
  ctx.r4.u64 = rect;
  ctx.r5.u64 = 0;
  ctx.r6.u64 = 0;
  sub_826C8CD8(ctx, base);
  ctx = saved;
  const uint32_t texels = rex::memory::load_and_swap<uint32_t>(base + rect + 4);
  if (texels) {
    uint8_t* const to = rex::memory::GuestPtr(base, texels);
    for (uint32_t y = 0; y < side; ++y)
      for (uint32_t x = 0; x < side; ++x) {
        const uint8_t* from = picture.data() + (size_t(y) * side + x) * 4;
        uint8_t* one = to + Pgr4PictureTexel(x, y, side);
        one[0] = from[2];
        one[1] = from[1];
        one[2] = from[0];
        one[3] = from[3];
      }
    ctx.r3.u64 = surface;
    sub_826C6BA8(ctx, base);
    ctx = saved;
  }
  ctx.r3.u64 = surface;
  sub_826CF670(ctx, base);
  ctx = saved;
  return texels != 0;
}

bool Pgr4AchievementNotices() {
  static const bool on = REXCVAR_GET(pgr4_achievement_notice);
  return on;
}

double Pgr4AchievementNoticeSeconds() { return std::max(1.0, REXCVAR_GET(pgr4_achievement_notice_seconds)); }

void Pgr4StartAchievementNotices(rex::Runtime* runtime) {
  if (!Pgr4AchievementNotices() || !runtime || !runtime->kernel_state()) return;
  // On the thread that unlocks it, or the F1 window's; it only waits here for the game's scripts.
  runtime->kernel_state()->achievements().RegisterNotificationCallback(
      [](const rex::system::AchievementEvent& event) {
        std::lock_guard lock(g_mutex);
        g_unlocked.push_back(event.achievement.id);
      });
}

std::vector<uint32_t> Pgr4UnlockedAchievements() {
  std::lock_guard lock(g_mutex);
  return std::exchange(g_unlocked, {});
}

void Pgr4WantAchievementPicture(uint32_t id) { g_wanted = id; }

bool Pgr4AchievementPictureReady(uint32_t id) { return id && g_texture && g_drawn == id; }

void Pgr4DrawAchievementPicture(PPCContext& ctx, uint8_t* base) {
  const uint32_t id = g_wanted;
  if (!id || g_drawn == id || g_failed == id) return;
  std::u16string name;
  uint32_t image = 0;
  std::vector<uint8_t> picture;
  if (Pgr4AchievementOf(id, 0, name, image)) picture = Picture(image);
  uint32_t texture = g_texture;
  if (!picture.empty() && !texture) texture = Pgr4MakePicture(ctx, base, kSide);
  if (picture.empty() || !texture || !Pgr4WritePicture(ctx, base, texture, kSide, picture)) {
    REXLOG_WARN("PGR4 achievements: the notice of {} is without its picture ({}, {} bytes, texture {:08X})", id,
                image, picture.size(), texture);
    g_failed = id;
    return;
  }
  g_drawn = id;
  g_texture = texture;
}

void Pgr4SimulateAchievement() {
  auto* kernel = rex::system::kernel_state();
  const std::vector<uint32_t> all = Pgr4AchievementsListed();
  if (!kernel || all.empty() || !Pgr4AchievementNotices()) {
    REXLOG_WARN("PGR4 achievements: none to simulate ({} listed, notices {})", all.size(),
                Pgr4AchievementNotices());
    return;
  }
  static std::mt19937 random{std::random_device{}()};
  const uint32_t id = all[std::uniform_int_distribution<size_t>(0, all.size() - 1)(random)];
  REXLOG_INFO("PGR4 achievements: the notice of {} simulated, nothing unlocked", id);
  kernel->achievements().ShowAchievementNotification(id);
}

// (the game's textures, a name): the texture. The screens' own drawing asks it for every name that is not one
// of its special ones (UI.Render, sub_824D0840).
REX_EXTERN(__imp__sub_82881EE0);
REX_HOOK_RAW(sub_82881EE0) {
  if (ctx.r4.s32 == kAchievementPicture)
    if (const uint32_t texture = g_texture) {
      ctx.r3.u64 = texture;
      return;
    }
  if (ctx.r4.s32 == kDeviceSigns)
    if (const uint32_t texture = Pgr4DeviceSignsTexture()) {
      ctx.r3.u64 = texture;
      return;
    }
  __imp__sub_82881EE0(ctx, base);
}
