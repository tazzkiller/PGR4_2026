// Player 1's friends (27/12/2026, docs/plan_en_ligne.md, step 6), which the console kept on Xbox LIVE:
// requests, who is there and what they are playing, blocks, and invitations into a party or a race. In
// the account's own Firebase project (firestore.h); who may read or write what is config/firestore.rules'
// business. On threads of its own: nothing here makes the game wait.
//
// And everybody who is online (01/01/2027): those who chose to be shown to all, their invitations to
// players who are not their friends, and this player's own choice.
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
// What a player plays with; -1: not said, by an older version.
enum Device { kPad, kWheel, kKeyboard };
// The most players read at a time: each one counts in the project's free quota.
constexpr int kOnlineMost = 100;

// To whom this player is there: their own choice.
enum class Standing { kEverybody, kFriends, kNobody };

enum class Tie {
  kAsksMe,   // they asked
  kFriend,
  kAsked,    // this player asked
  kBlocked,  // by this player. Blocked by the other: never said
  kStranger,  // of Players() alone
};

struct Friend {
  std::string number, name;
  Tie tie = Tie::kFriend;
  bool here = false;
  int doing = 0;
  bool net = false;      // their custom race is online
  int device = -1;       // Device
  RoomId playing = 0;    // where they are, when this player may enter it uninvited; 0: no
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
  // Everybody online, the invitations of those who are not friends and the standing. Off: the friends alone,
  // shown there as before.
  bool everybody = true;
  Standing standing = Standing::kEverybody;
  // Who accepted a request while this player was away, or while the changes did not come, is news too. Off:
  // only when the request was seen waiting first, in this same session.
  bool accepted_away = true;
};

class Friends {
 public:
  explicit Friends(FriendsSetup setup);
  ~Friends();  // says goodbye first: a few seconds at most

  // The account as its server just confirmed it (link.h); no number: none any more.
  void SetAccount(const std::string& number, const std::string& name, const std::string& proof);
  void SetDoing(int doing, bool net);
  void SetDevice(int device);
  // Where the friends may enter from their list, and anybody from theirs; 0: nowhere.
  void SetPlaying(RoomId room, bool party, bool open_to_all);
  void SetStanding(Standing standing);
  Standing standing() const;
  // The rooms this player is in, for the invitations into them to end with them.
  void SetRooms(const std::vector<RoomId>& rooms);

  FriendsState state() const;
  // Requests received first, then friends (those there first), requests sent, blocks; by nickname.
  std::vector<Friend> List() const;
  // The players online are on the screen: read from then on, until they no longer are.
  void Watch(bool watching);
  // They, without this player nor the blocks, either side's: friends there first, then the others, by
  // nickname. And who is not there but invites this player.
  std::vector<Friend> Players() const;
  FriendsState players_state() const;
  std::vector<FriendNews> News();
  // A kAccepted taken from News that was never on the screen, as the program ends: the next session's.
  void NotTold(const std::string& number);
  std::optional<FriendAnswer> Answer();

  // `name` for kAdd, `number` for the others. Of a player who is not a friend: kInvite, kAnswerInvite.
  void Ask(FriendAsk ask, const std::string& who, RoomId room = 0, bool party = false);
  bool Asking() const;  // one is not answered yet

 private:
  struct Inside;
  std::shared_ptr<Inside> in_;
};

}  // namespace pgr4::online
