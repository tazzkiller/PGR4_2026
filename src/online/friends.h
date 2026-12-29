// Player 1's friends (27/12/2026, docs/plan_en_ligne.md, step 6), which the console kept on Xbox LIVE:
// requests, who is there and what they are playing, blocks, and invitations into a party or a race. In
// the account's own Firebase project (firestore.h); who may read or write what is config/firestore.rules'
// business. On threads of its own: nothing here makes the game wait.
#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "firestore.h"
#include "service.h"

namespace pgr4::online {

// Xbox LIVE's own limit on Xbox 360.
constexpr size_t kFriendsMost = 100;
// The game's own values (its UIEnums.Presence): 0 the menus, up to 12.
constexpr int kDoingMost = 12;

enum class Tie {
  kAsksMe,   // they asked
  kFriend,
  kAsked,    // this player asked
  kBlocked,  // by this player. Blocked by the other: never said
};

struct Friend {
  std::string number, name;
  Tie tie = Tie::kFriend;
  bool here = false;
  int doing = 0;
  RoomId playing = 0;    // where they are, when friends may enter it uninvited; 0: no
  bool playing_party = false;
  RoomId room = 0;       // they invite this player there; 0: no
  bool party = false;    // a party, or a race
  int64_t invited = 0;   // when, on the server's clock
  bool invited_by_me = false;  // and not answered
};

enum class FriendsState {
  kOff,          // no account
  kOpening,
  kThere,
  kUnreachable,  // asked again by itself
  kRefused,      // by the server's rules: not published, or another version of the game wrote them
};

// To be told to the player, once.
struct FriendNews {
  enum Kind { kRequests, kAccepted, kInvite } kind;
  std::string number, name;
  int count = 1;  // kRequests: how many together, `name` empty from two on
  RoomId room = 0;
  bool party = false;
};

enum class FriendAsk { kAdd, kAccept, kRemove, kBlock, kInvite, kAnswerInvite };
enum class FriendOutcome {
  kDone,
  kAccepted,      // kAdd: they had asked too, friends now
  kNobody,        // kAdd: no such nickname
  kYourself,
  kAlready,       // a friend already
  kAlreadyAsked,
  kBlockedByMe,
  kCannot,        // refused; why is not said
  kFull,          // kFriendsMost
  kUnreachable,
};
struct FriendAnswer {
  FriendAsk ask;
  FriendOutcome outcome;
  std::string name;
};

// Everything kept of an account about to be deleted: its links with others, its presence, its nickname.
// What another player blocked stays theirs. For a thread that may wait; again after a failure.
StoreResult ForgetFriends(const StoreServer& server, const std::string& number, const std::string& name,
                          const std::string& proof);

struct FriendsSetup {
  StoreServer server;
  std::function<void()> renew;  // a newer proof is wanted: Friends::SetAccount comes
  // Never a nickname, a number or a proof.
  std::function<void(const std::string& line, bool error)> log;
  double haste = 1;  // a trial's: every wait of the list below this many times shorter
};

class Friends {
 public:
  explicit Friends(FriendsSetup setup);
  ~Friends();  // says goodbye first: a few seconds at most

  // The account as its server just confirmed it (link.h); no number: none any more.
  void SetAccount(const std::string& number, const std::string& name, const std::string& proof);
  void SetDoing(int doing);
  // Where the friends may enter from their list; 0: nowhere.
  void SetPlaying(RoomId room, bool party);
  // The rooms this player is in, for the invitations into them to end with them.
  void SetRooms(const std::vector<RoomId>& rooms);

  FriendsState state() const;
  // Requests received first, then friends (those there first), requests sent, blocks; by nickname.
  std::vector<Friend> List() const;
  std::vector<FriendNews> News();
  std::optional<FriendAnswer> Answer();

  // `name` for kAdd, `number` for the others.
  void Ask(FriendAsk ask, const std::string& who, RoomId room = 0, bool party = false);
  bool Asking() const;  // one is not answered yet

 private:
  struct Inside;
  std::shared_ptr<Inside> in_;
};

}  // namespace pgr4::online
