// Player 1's friends in the game (27/12/2026, docs/plan_en_ligne.md, step 6), over src/online/friends.h:
// the FRIENDS window, the notice at the bottom of the screen, the invitations sent and received, and what
// this player is doing. The console's own Guide did all of it: the game only told it the player's activity
// (XboxLive.SetPresence), opened it to invite (NetParty.ShowInviteHUD) and took the invitation it was
// given (the record at 0x82C88E5F). Those three are kept. The game's scripts only draw and forward the
// buttons; everything is decided here.
#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include <rex/ppc/func.h>

#include "online/firestore.h"

// Once, before the account is known. Nothing without pgr4_online_friends.
void Pgr4FriendsStart(const pgr4::online::StoreServer& server, std::function<void()> renew,
                      double haste = 1);
// From the account's thread: as its server just confirmed it; empty: none any more.
void Pgr4FriendsAccount(const std::string& number, const std::string& name, const std::string& proof);
// The program ends: the friends are told. A few seconds at most.
void Pgr4FriendsStop();
bool Pgr4FriendsOn();
// The accounts' numbers of this player's friends, as last read.
std::vector<std::string> Pgr4FriendsNumbers();
// The nickname of the friend with these PlayerBits (online/levels.h), as last read; empty: not a friend.
std::string Pgr4FriendsNickname(uint64_t player);

// What the game says the player is doing (XboxLive.SetPresence: its UIEnums.Presence).
void Pgr4FriendsDoing(int doing);
// Every script the game loads.
void Pgr4FriendsScreen(const std::string& name);
// The invitation accepted is the game's to take now (sub_82650FD0's answer).
bool Pgr4FriendsJoining(const uint8_t* base);
// It could not go online for it.
void Pgr4FriendsJoinLost(uint8_t* base);
// Player 1's identifier has changed, online or offline: the invitation given to the game is still theirs.
void Pgr4FriendsJoinReader(uint8_t* base);

// The scripts' texts: those of kFriendsText, in the menus' language.
constexpr uint32_t kFriendsText = 0x7F5E5000;
bool Pgr4FriendsHasText(uint32_t id);
uint32_t Pgr4FriendsText(uint8_t* base, uint32_t id, int language);

// PhotoMode.EnumeratePhotos(what, kFriendsKind, a): what the scripts ask.
constexpr double kFriendsKind = 93;
double Pgr4FriendsCall(uint8_t* base, double what, double a);
// Player 1's Guide button (Xbox, PS), just pressed: true when it opens or closes the FRIENDS window.
bool Pgr4FriendsGuide(const uint8_t* base);
// Whether the Guide button, whoever presses it, is to be left alone: the game is loading (pgr4_guide_not_loading).
bool Pgr4GuideWaitsForLoading();
std::string Pgr4LoadingLua();  // ... added to GUIBank.lua, which says so
// Controller 1, just read by the game.
void Pgr4FriendsPad(uint8_t* base, uint32_t state);

constexpr const char* kFriendsScript = "PGR4_Friends.lua";
std::string Pgr4FriendsWindowLua();
// Run after the game's own: the online page, the main menu, the party's lobby, the race's, and GUIBank
// (GlobalUpdate).
std::string Pgr4FriendsPageLua();
std::string Pgr4FriendsMainMenuLua();
std::string Pgr4FriendsPartyLua();
std::string Pgr4FriendsLobbyLua();
std::string Pgr4FriendsNoticeLua();
