// The online mode in the game (27/12/2026, docs/plan_en_ligne.md, step 2): player 1 is the account
// PGR4Launcher keeps (src/online/link.h), the others are the guests the game already knows of on Xbox
// LIVE. Everything stays as without it until the player opens "PLAY ONLINE" in the MULTIPLAYER menu:
// the game is online from that page on, and no longer once back in the MULTIPLAYER menu, the main menu
// or the title screen. Split screen and system link never see any of it, nor do the solo modes, but for
// the leaderboards (Pgr4OnlineBoards).
#pragma once

#include <cstdint>
#include <string>

#include <rex/ppc/func.h>

namespace rex {
class Runtime;
}

// Before the game's first instruction (Pgr4App::OnPreLaunchModule).
void Pgr4StartOnline(rex::Runtime* runtime);
// pgr4_online, with the identifiers built in, where the online mode is offered (account.h, kReleased).
bool Pgr4OnlineOffered();
// The account connected and the network there: "PLAY ONLINE" can be opened.
bool Pgr4OnlineReady(const uint8_t* base);
// "PLAY ONLINE" in the MULTIPLAYER menu now shown, as decided when it was loaded.
bool Pgr4OnlineLine();
// A made-up account plays (pgr4_online_test), in a build folder only.
bool Pgr4OnlineTest();
// Pgr4OnlineReady is no longer what the menu shown was made with.
bool Pgr4OnlineLineChanged(const uint8_t* base);
// Player 1 alone is online for the leaderboards of the solo events (28/12/2026, step 8, pgr4_online_boards.h):
// on the pages of the time attack, the arcade, the world challenge and the test track, and in their races.
// Everything else is as offline there, player 1's name included.
bool Pgr4OnlineBoards();
// Every script the game loads, before its Init: goes online or offline where it should. False: `name`
// is the online page, and the game could not go online.
bool Pgr4OnlineScreen(PPCContext& ctx, uint8_t* base, const std::string& name);
