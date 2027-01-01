// The notice of an achievement just unlocked (29/12/2026), in the window of the friends' notices
// (pgr4_online_friends.cpp), which shows it: with or without an online account, in the menus and in a race.
// The console's own Guide showed it; the port showed nothing.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <rex/ppc/func.h>

namespace rex {
class Runtime;
}

// Told of each achievement from then on (pgr4_app.h).
void Pgr4StartAchievementNotices(rex::Runtime* runtime);
// pgr4_achievement_notice.
bool Pgr4AchievementNotices();
// Those unlocked since the last call, the oldest first.
std::vector<uint32_t> Pgr4UnlockedAchievements();
// How long each notice stays, in seconds.
double Pgr4AchievementNoticeSeconds();

// Its picture: the texture of this name in the game's scripts, as the game's own -98 is its photo.
constexpr int kAchievementPicture = -9393;
// The one to show next; drawn by Pgr4DrawAchievementPicture, on the game's thread.
void Pgr4WantAchievementPicture(uint32_t id);
void Pgr4DrawAchievementPicture(PPCContext& ctx, uint8_t* base);
bool Pgr4AchievementPictureReady(uint32_t id);

// The F1 window's button: the notice of any one of them, nothing unlocked nor saved.
void Pgr4SimulateAchievement();

// src/pgr4_menu.cpp, which has the achievements' own screen: its list, a name as the font of `language` shows
// it (its index in kTexts) with the picture's number, and where a texel is in a picture `width` wide.
std::vector<uint32_t> Pgr4AchievementsListed();
bool Pgr4AchievementOf(uint32_t id, int language, std::u16string& name, uint32_t& image);
uint32_t Pgr4PictureTexel(uint32_t x, uint32_t y, uint32_t width);

// A picture of ours for the game's screens, `side` x `side`: its texture, 0 for none, and its pixels (red, green,
// blue, alpha). On the game's thread.
uint32_t Pgr4MakePicture(PPCContext& ctx, uint8_t* base, uint32_t side);
bool Pgr4WritePicture(PPCContext& ctx, uint8_t* base, uint32_t texture, uint32_t side,
                      const std::vector<uint8_t>& picture);
