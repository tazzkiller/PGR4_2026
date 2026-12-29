// The player's online account (27/12/2026, docs/plan_en_ligne.md, step 1): a nickname nobody else
// has and a password, at Firebase Authentication by its REST interface, and the file that keeps the
// account on this PC. Player 1's alone: the other players of the same PC are their guests.
//
// No SDK here: PGR4Launcher makes and opens the account, the game renews what is kept (link.h).
//
// Firebase wants an e-mail address: the nickname makes one (AddressOf) that nobody has, the player
// gives none and none is ever written to. So a forgotten password cannot be sent again.
#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <string>
#include <string_view>

namespace pgr4::online {

// The account offered by every build with the identifiers, the launcher and the game (29/12/2026, Tazz: « la
// sortie publique est décidée »). False: in a build folder only (build.ninja beside the executable), as before.
inline constexpr bool kReleased = true;

// The game's own limit for a player's name (an Xbox 360 gamertag).
inline constexpr size_t kLongestName = 15;
// Firebase's own least (firebase.google.com/docs/reference/rest/auth, WEAK_PASSWORD).
inline constexpr size_t kShortestPassword = 6;

enum class AccountResult {
  kDone,
  kFree,         // nobody has that nickname
  kNameTaken,
  kNoAccount,    // nobody has it, and an account was needed
  kWrong,        // the password (or either, when the server does not say which)
  kWeak,         // too short a password
  kTooMany,      // tries: later
  kBlocked,      // closed by the online mode's owner
  kUnreachable,  // no answer, or not the server's
  kFailed,
};

struct Account {
  std::string name;    // as its owner wrote it
  std::string number;  // the account's own, the same for good
  std::string key;     // for a proof of who they are, without the password. Never in a log
};

struct AccountReply {
  AccountResult result = AccountResult::kFailed;
  Account account;  // kDone: what is to be kept
  // RenewAccount: the server's signed word on who they are, for the other services (Epic), good for an
  // hour. Never kept, never in a log.
  std::string proof;
};

struct AccountServer {
  std::string api_key;     // the Firebase project's, public: it names the project, no more
  uint16_t test_port = 0;  // something on this PC answering in Google's place; 0: Google's servers
  // What was asked, what came back and how long it took. Never a nickname, a password or a key.
  std::function<void(const std::string& line, bool error)> log;
};

// 1 to 15 letters and digits, a letter first, no space: player 2 is "<name> 2".
bool ValidName(std::string_view name);
// The same for the same name in other capitals.
std::string AddressOf(std::string_view name);

// Each waits for the server's answer: for a thread that may.
AccountReply CheckName(const AccountServer& server, const std::string& name);  // kFree or kNameTaken
AccountReply CreateAccount(const AccountServer& server, const std::string& name,
                           const std::string& password);
AccountReply OpenAccount(const AccountServer& server, const std::string& name,
                         const std::string& password);
AccountReply ChangePassword(const AccountServer& server, const std::string& name,
                            const std::string& password, const std::string& new_password);
// `first`, once the password is right: what else is kept of that player. False: no answer there, and the
// account stays.
AccountReply DeleteAccount(
    const AccountServer& server, const std::string& name, const std::string& password,
    const std::function<bool(const Account& account, const std::string& proof)>& first = {});
// The kept account shown to the server again, without its password: kDone, with its key as it is from
// now on. kWrong or kNoAccount: that key ended (password changed on another PC, account deleted).
AccountReply RenewAccount(const AccountServer& server, const Account& account);

// The file: online_account.dat in the player's folder (the game's user_data_root). The nickname as
// it is, the rest ciphered by Windows for this Windows user: a player who sends their folder gives
// nothing away. Never in pgr4.toml, which two programs write and players send.
struct KeptAccount {
  Account account;     // no name: none kept
  bool again = false;  // only the nickname could be read (another PC or Windows user): the password is needed
};
KeptAccount ReadAccount(const std::filesystem::path& folder, uint32_t* error);
// Whole or not at all, whenever the program or the PC stops. Windows's error, 0: none.
uint32_t KeepAccount(const std::filesystem::path& folder, const Account& account);
uint32_t ForgetAccount(const std::filesystem::path& folder);

}  // namespace pgr4::online
