// What the game asked of Xbox LIVE for its parties and races (27/12/2026, docs/plan_en_ligne.md, step
// 3), given by src/online/service.h: the sessions and their search, the time to each host, the players'
// addresses and their packets. Everything above stays the game's own: party, lobby, race, results, loss
// of the host. Only while the game is online (pgr4_online.h): split screen, system link and the solo
// modes go through the game's own functions, as before.
#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include <rex/ppc/func.h>

namespace pgr4::online {
struct EpicSetup;
struct StoreServer;
}

// Before anything else (docs/plan_en_ligne.md, step 4): Epic carries the rooms, from the first account
// given on. `ids` has the identifiers and `renew` alone. Without this call: the test service, whose
// players are all on this PC.
void Pgr4OnlineUseEpic(const pgr4::online::EpicSetup& ids);
// Epic's: the player's account as its server just confirmed it, with its proof; empty: none any more.
void Pgr4OnlineAccount(const std::string& number, const std::string& proof);
// The players' levels in the ranked races (step 7), kept with the friends: `renew` as theirs, then the same
// account and proof. `haste`: a trial's.
void Pgr4OnlineLevelsStart(const pgr4::online::StoreServer& server, std::function<void()> renew,
                           double haste = 1);
void Pgr4OnlineLevelsAccount(const std::string& number, const std::string& proof);
// Whether the ranked races are served.
bool Pgr4OnlineRanked();
// The service is there, and knows the player.
bool Pgr4OnlineServiceReady();
// The program ends: the rooms are left, so that nobody waits for this PC. Nothing is online after it.
void Pgr4OnlineStop();

// The party and the race this PC is in, as the service of the rooms names them (step 6).
struct Pgr4Room {
  uint64_t id = 0;
  bool party = false;
  bool friends_enter = false;  // from their list, without being invited
  bool open = false;           // anybody too: the game's own search finds it, and it has public places
};
std::vector<Pgr4Room> Pgr4OnlineRooms(const uint8_t* base);
// Whether that room is still there, the places left in it (-1: not known) and those of them for anybody, from
// another thread. False: nobody to ask yet, and no answer comes.
bool Pgr4OnlineFindRoom(uint64_t id, std::function<void(bool there, bool answered, int places, int open)> done);

// The leader of a party sends a player out of it (27/12/2026), with the PC they play on and its guests: the
// game takes them off as those who say goodbye, and the service tells them. `id`: the game's own of the
// player. They are not let in again, into this party or a race of it, until they are invited (LetBack).
bool Pgr4OnlineCanSendOut(const uint8_t* base, uint64_t id);
bool Pgr4OnlineSendOut(uint8_t* base, uint64_t id, const std::string& nickname);
void Pgr4OnlineLetBack(const std::string& nickname);
// The party its leader has just sent this PC out of, once; 0: none. The game does not know yet.
uint64_t Pgr4OnlineSentOut(const uint8_t* base);

// Whether the game is online now, with the others: Pgr4OnlineBoards (pgr4_online.h) is not.
bool Pgr4Online();
// Before the game goes online; `account` is the player's own number. False: nobody can be reached.
bool Pgr4OnlineSessionsOpen(const std::string& account);
// After it went offline.
void Pgr4OnlineSessionsClose();

// ---- A question of the game's answered later (pgr4_online_boards.h): its XOVERLAPPED stays pending from
// Begin to End, unless the game stops waiting for it (it cancels it, or has waited for too long).
uint64_t Pgr4OnlineBegin(uint8_t* base, uint32_t overlapped, const char* what);
bool Pgr4OnlineWaited(uint64_t request);
// `write` fills what the game gave to be filled, only while it is still waited for.
void Pgr4OnlineEnd(uint8_t* base, uint64_t request, uint32_t error, const std::function<void()>& write = {});

// ---- What the console's own service did when something went wrong (step 5). Each does nothing offline.

// What a player of the session plays with, this PC's or another's: a pgr4::online::Device (online/friends.h), -1
// while it is not known, as with a PC whose version does not say it.
int Pgr4OnlineDeviceOf(const uint8_t* base, uint64_t user);

// In a party or a race of the online mode.
bool Pgr4OnlineInSession();
// The game's text that says what happened in place of the game's `asked`, or `asked`.
uint32_t Pgr4OnlineText(uint32_t asked);
// The race's settings are the host's: development's own are left out.
bool Pgr4OnlineSameRace();
// The session chosen in the search's list is the one whose content is checked.
bool Pgr4OnlineCheckChosen();
// After "is everybody ready?" (sub_8265C268), `core` its first argument, its answer in ctx.r3.
void Pgr4OnlineStartWait(PPCContext& ctx, uint8_t* base, uint32_t core);
