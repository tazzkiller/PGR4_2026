// The game's leaderboards (28/12/2026, docs/plan_en_ligne.md, step 8), over src/online/boards.h. Two sides:
//
// - reading: every one of the game's screens does it in one place (sub_8263DF38), for the friends, the
//   best or this player's surroundings; what it asks of Xbox LIVE there is answered here.
// - ghosts: the 100 best results' replays, which the game itself makes, stores and puts in its ghosts'
//   manager; only the storage is ours.
// - results: a solo event (time attack, arcade, world challenge, test track) writes its own only if the
//   player is online as it begins, in a session made for the statistics alone. Pgr4OnlineScreen puts the
//   game online for those four modes' pages, without a word to anybody: no room, no service of the rooms.
//
// Without an account, without the Internet or with two players on this PC: as before, nothing is asked and
// nothing is sent. The game's own waits never last longer for it.
#pragma once

#include <filesystem>
#include <functional>
#include <string>

#include <rex/ppc/func.h>

#include "online/firestore.h"
#include "online/levels.h"

// Once, before the account is known; `folder`: the account's own. Nothing without pgr4_online_leaderboards.
void Pgr4BoardsStart(const pgr4::online::StoreServer& server, const std::filesystem::path& folder,
                     std::function<void()> renew, double haste = 1);
// From the account's thread: as its server just confirmed it; empty: none any more.
void Pgr4BoardsAccount(const std::string& number, const std::string& name, const std::string& proof);
// The program ends: at once, what was not sent is kept.
void Pgr4BoardsStop();
bool Pgr4BoardsServed();
bool Pgr4GhostsServed();  // the same, with their ghosts: pgr4_online_ghosts
// Served, the account known and its server reached at last word.
bool Pgr4BoardsReady();
// This player's ranked levels, as they are now.
void Pgr4BoardsLevels(const pgr4::online::PlayerLevels& levels);

// XUserReadStats and XSessionWriteStats, their registers as the game gives them. False: not the
// leaderboards', nothing done.
bool Pgr4BoardsReadStats(PPCContext& ctx, uint8_t* base);
bool Pgr4BoardsWriteStats(PPCContext& ctx, uint8_t* base);
