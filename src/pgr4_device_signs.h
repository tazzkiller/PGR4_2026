// What a player plays with (01/01/2027): a controller, a wheel, a keyboard, and the signs that say it before their
// nickname, in the friends' window (pgr4_online_friends.cpp) and in the online lobbies, the party's and the race's.
// One more texture for the game's screens, as the picture of an achievement is (pgr4_achievement_notice.h).
#pragma once

#include <cstdint>

#include <rex/ppc/func.h>

// The texture of this name in the game's scripts: a quarter for each of pgr4::online::Device, in its order, by
// lines of two.
constexpr int kDeviceSigns = -9394;
// Asked for by a window that shows them; made by Pgr4DrawDeviceSigns, once, on the game's thread.
void Pgr4WantDeviceSigns();
void Pgr4DrawDeviceSigns(PPCContext& ctx, uint8_t* base);
bool Pgr4DeviceSignsReady();
uint32_t Pgr4DeviceSignsTexture();  // 0: none

// From the thread that reads the controllers, at each reading: once a second, what this PC's two players play with.
void Pgr4ReadDevices(const uint8_t* base);
// The first player (0) or the second (1): a pgr4::online::Device, or -1 without one.
int Pgr4PlayerDevice(int player);
// The signs a lobby was last drawn with, for the tests: two bits a line, the first line's lowest, 0 none, else a
// Device + 1; then 1 for the party's lobby, 2 for a race's, 3 for a ranked race's.
double Pgr4LobbySigns();
