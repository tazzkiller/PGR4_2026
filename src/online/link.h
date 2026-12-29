// Player 1's account in the game (27/12/2026, docs/plan_en_ligne.md, step 2): the one PGR4Launcher
// keeps on this PC (account.h), shown to its server on a thread of its own. The server's answer is the
// only proof used: that the account still is one, and that the Internet is there. Windows only says
// when to ask again.
#pragma once

#include <filesystem>
#include <functional>
#include <string>

#include "account.h"

namespace pgr4::online {

enum class LinkState {
  kOff,          // never started
  kNone,         // no account on this PC
  kAsking,       // the first answer is awaited
  kConnected,
  kUnreachable,  // asked again by itself
  kPassword,     // the launcher needs its password again
  kBlocked,      // closed by the online mode's owner
};
const char* NameOf(LinkState state);

// Each time the server has confirmed the account, with its proof (AccountReply); an empty account: there
// is none any more. Nothing while the server only cannot be reached. From the link's thread.
using AccountTold = std::function<void(const Account& account, const std::string& proof)>;

// Once. `server.log` is called from the thread.
void StartLink(const std::filesystem::path& folder, const AccountServer& server, AccountTold told);

LinkState CurrentLink();
// Empty unless connected.
Account LinkedAccount();
// The menu that needs it opens: asked now when not connected (the account may have been opened since
// in the launcher), or when the last answer is old.
void AskLinkAgain();
// A newer proof is wanted, however recent the last answer: `told` comes.
void RenewLink();

}  // namespace pgr4::online
