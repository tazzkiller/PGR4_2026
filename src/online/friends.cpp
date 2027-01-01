// friends.h.
//
// Three threads. The writer: this player's nickname and presence, and what the player asks. The listener:
// the server's changes, for as long as there is an account. The watcher: the players online, while the
// player looks at them.
#include "friends.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <algorithm>
#include <cctype>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <deque>
#include <map>
#include <mutex>
#include <set>
#include <thread>
#include <utility>

namespace pgr4::online {

namespace {

using nlohmann::json;
using Clock = std::chrono::steady_clock;
using Seconds = std::chrono::duration<double>;

// This player's presence, written again this often. Firebase gives 20 000 writes a day for nothing
// (firebase.google.com/docs/firestore/quotas): 30 an hour make 666 hours of play a day.
constexpr double kPresence = 120;
// The player's doing changed: written at once, but not more than once in that time.
constexpr double kPresenceLeast = 30;
// A presence this old is of a game that stopped without saying so: two of its writes missed.
constexpr int64_t kGone = 300000;
// Asked again after a failure: Firestore's own web SDK (backoff.ts: 1 s, half as much more each time,
// a minute at most).
constexpr double kFirstWait = 1, kWaitFactor = 1.5, kLongestWait = 60;
// A proof is good for an hour (Firebase Authentication), and asked for again five minutes before its
// end, as Firebase's own web SDK does.
constexpr double kProofGood = 3600, kProofRenewed = kProofGood - 300;
// The goodbye: past it, the friends see this player leave with kGone.
constexpr auto kGoodbye = std::chrono::seconds(5);
// Shown to everybody: written half as often, for the same quota (45 an hour with the presence's, 444 hours
// of play a day), and gone as late.
constexpr double kShown = 2 * kPresence, kShownLeast = 2 * kPresenceLeast;
constexpr int64_t kShownGone = 2 * kGone;
// The standing is changed by a button pressed again and again: written once it rests. Firestore takes one
// write a second of a same document (firebase.google.com/docs/firestore/quotas).
constexpr double kStandingRest = 1;
// Between two invitations of the same player to the same one (config/firestore.rules), by the server's clock.
constexpr int64_t kInviteRest = 25000;
// The listener's targets: the links, the invitations between players who are not friends, then each friend's.
constexpr int kLinks = 1, kInvites = 2;

std::string Small(std::string_view name) {
  std::string small;
  for (const char c : name) small += char(std::tolower(static_cast<unsigned char>(c)));
  return small;
}
std::string Pair(const std::string& a, const std::string& b) { return a < b ? a + "_" + b : b + "_" + a; }
// A field of a map by a player's number, whatever characters that has.
std::string InviteOf(const std::string& number) { return "invites.`" + number + "`"; }
std::string Hex(RoomId room) {
  char text[17];
  std::snprintf(text, sizeof(text), "%016llX", static_cast<unsigned long long>(room));
  return text;
}

json StoreDate(int64_t ms) {  // since 1970
  const auto at = std::chrono::sys_time<std::chrono::milliseconds>(std::chrono::milliseconds(ms));
  const auto day = std::chrono::floor<std::chrono::days>(at);
  const std::chrono::year_month_day date(day);
  const std::chrono::hh_mm_ss time(at - day);
  char text[40];
  std::snprintf(text, sizeof(text), "%04d-%02u-%02uT%02d:%02d:%02d.%03dZ", int(date.year()), unsigned(date.month()),
                unsigned(date.day()), int(time.hours().count()), int(time.minutes().count()),
                int(time.seconds().count()), int(time.subseconds().count()));
  return {{"timestampValue", text}};
}

struct Invite {
  RoomId room = 0;
  bool party = false;
  int64_t at = 0;
  bool operator==(const Invite&) const = default;
};
struct Link {
  std::string name;  // the other's
  Tie tie = Tie::kFriend;
  bool hidden = false;  // the other blocks this player
  bool by_me = false;   // who asked: kept once they are friends
  int64_t at = 0;       // when it became what it is: for friends, the yes
  Invite theirs, mine;
};
struct Playing {
  RoomId room = 0;
  bool party = false;
  bool operator==(const Playing&) const = default;
};
struct Doing {
  int what = 0;
  bool net = false;
  int device = 0;
  bool operator==(const Doing&) const = default;
};
struct Seen {
  bool here = false;
  Doing doing;
  int64_t at = 0;
  Playing playing;
  std::string name;  // of those shown to everybody
};
// An invitation between two players who are not friends, by the name of its document.
struct Given {
  std::string from, to, name;  // the nickname of who sent it
  Invite invite;
  bool old = false;  // found as this session came, from before it
};
struct Asked {
  FriendAsk ask;
  std::string who;
  RoomId room = 0;
  bool party = false;
};

}  // namespace

struct Friends::Inside {
  explicit Inside(FriendsSetup s)
      : setup(std::move(s)), store(setup.server), standing(setup.everybody ? setup.standing : Standing::kFriends) {}

  const FriendsSetup setup;
  Store store;
  mutable std::mutex mutex;  // the rest
  std::condition_variable changed;
  bool stopping = false, said_goodbye = false;
  int running = 0;  // threads

  std::string number, name, proof;
  Clock::time_point proof_since;
  bool renewing = false;
  uint32_t account = 0;  // another number each time the account is another one
  FriendsState state = FriendsState::kOff;

  Doing doing;
  Playing playing;
  bool open_to_all = false;  // `playing`, to those who are not friends as well
  Standing standing;
  Clock::time_point standing_since{};
  std::vector<RoomId> rooms;
  std::deque<Asked> asks;
  bool asking = false;
  std::deque<FriendAnswer> answers;

  std::map<std::string, Link> links;    // by the other's number
  std::map<std::string, Seen> players;  // the same
  std::shared_ptr<StoreChannel> channel;
  std::map<std::string, Given> given;   // by its document, this player's and the others'
  // Everybody online, while watched.
  bool watching = false;
  FriendsState shown_state = FriendsState::kOpening;
  std::map<std::string, Seen> shown;
  std::shared_ptr<StoreChannel> shown_channel;
  std::map<std::string, Invite> told_given;
  int64_t came = 0;  // when this session had its whole list, by the server's clock
  // What the player was told of already.
  bool told_first = false;
  std::set<std::string> told_requests, waiting;
  // When this player was last there, before this session, by the server's clock: the presence it finds as it
  // comes. Unknown until the writer has read it. Then, by the other's number, the yes told already, and whose.
  std::optional<int64_t> last_there;
  std::map<std::string, int64_t> told_accepted;
  std::string told_accepted_to;
  // Up to when every change has come, by the server's clock: not while the changes are silent. The goodbye
  // keeps it for the next session, with the yes that were not told after all.
  int64_t heard_to = 0;
  std::set<std::string> not_told;
  std::map<std::string, Invite> told_invites;
  std::vector<FriendNews> news;

  using Lock = std::unique_lock<std::mutex>;

  void Say(const std::string& line, bool error = false) const {
    if (setup.log) setup.log("friends: " + line, error);
  }
  auto Span(double seconds) const {
    return std::chrono::duration_cast<Clock::duration>(Seconds(seconds / setup.haste));
  }
  double Age(Clock::time_point since) const {
    return Seconds(Clock::now() - since).count() * setup.haste;
  }
  int64_t Now() const { return int64_t(GetTickCount64()) + store.clock(); }  // the server's, once it has answered

  void SetState(FriendsState now) {  // locked
    if (state == now) return;
    state = now;
    Say(now == FriendsState::kThere         ? "there, " + std::to_string(links.size()) + " in the list"
        : now == FriendsState::kUnreachable ? "unreachable: asked again by itself"
        : now == FriendsState::kRefused     ? "refused by the server's rules: are they published?"
        : now == FriendsState::kOpening     ? "opening"
                                            : "off",
        now == FriendsState::kRefused);
  }

  // Waits for a proof that is still good, another one than `bad`. False: stopping, the account changed,
  // or `enough`: for the writer, the player asks for something; for the watcher, looks elsewhere.
  template <typename Enough>
  bool Proof(Lock& lock, uint32_t of, std::string& mine, const std::string& bad, Enough enough) {
    for (;;) {
      if (stopping || account != of || number.empty() || enough()) return false;
      if (!proof.empty() && proof != bad && Age(proof_since) < kProofRenewed) {
        mine = proof;
        return true;
      }
      if (!renewing) {
        renewing = true;
        lock.unlock();
        if (setup.renew) setup.renew();
        lock.lock();
        continue;
      }
      // The account's own link asks again by itself until the server answers.
      if (changed.wait_for(lock, Span(kLongestWait)) == std::cv_status::timeout) renewing = false;
    }
  }

  // --- The writer ---------------------------------------------------------------------------------

  bool old_rules = false;  // the writer's own

  StoreResult Claim(const std::string& me, const std::string& called, const std::string& with) {
    json fields;
    const std::string document = "names/" + Small(called);
    const StoreResult read = store.Get(document, with, fields);
    if (read == StoreResult::kDone && TextOf(fields, "uid") == me && TextOf(fields, "name") == called)
      return read;
    if (read != StoreResult::kDone && read != StoreResult::kMissing) return read;
    return store.Write(document, with, {{"uid", StoreText(me)}, {"name", StoreText(called)}}, nullptr,
                       {}, -1);
  }

  // The presence found as this session comes. A goodbye has no room to enter: its number is ToldTo.
  static int64_t LastThere(const json& fields) {
    const int64_t at = DateOf(fields, "at");
    const int64_t told = YesOf(fields, "here") ? 0 : std::strtoll(TextOf(fields, "room").c_str(), nullptr, 16);
    return told > 0 ? std::min(at, told) : at;
  }

  StoreResult Presence(const std::string& me, bool here, const Doing& what, const Playing& where,
                       const std::string& with) {
    json fields = {{"here", StoreYes(here)}, {"doing", StoreNumber(what.what)}};
    if (where.room) {
      fields["room"] = StoreText(Hex(where.room));
      fields["party"] = StoreYes(where.party);
    }
    if (setup.everybody && here && !old_rules) {
      json more = fields;
      more["net"] = StoreYes(what.net);
      more["device"] = StoreNumber(what.device);
      const StoreResult told = store.Write("players/" + me, with, std::move(more), nullptr, {"at"}, -1);
      if (told != StoreResult::kRefused) return told;
      // Rules that do not know these two yet: the friends have the rest, as before.
      const StoreResult less = store.Write("players/" + me, with, fields, nullptr, {"at"}, -1);
      if (less != StoreResult::kDone) return less;
      old_rules = true;
      Say("the server's rules are an older version's: what this player plays with is not told", true);
      return less;
    }
    return store.Write("players/" + me, with, fields, nullptr, {"at"}, -1);
  }

  StoreResult Show(const std::string& me, const std::string& called, const Doing& what, RoomId where,
                   const std::string& with) {
    json fields = {{"name", StoreText(called)},
                   {"doing", StoreNumber(what.what)},
                   {"net", StoreYes(what.net)},
                   {"device", StoreNumber(what.device)}};
    if (where) fields["room"] = StoreText(Hex(where));
    return store.Write("online/" + me, with, std::move(fields), nullptr, {"at"}, -1);
  }

  // From when a yes is news for the next session: what came to this one was told.
  int64_t ToldTo() const {  // locked
    int64_t to = std::max(*last_there, heard_to);
    const auto untold = [&](const std::string& other) {
      if (const auto at = links.find(other); at != links.end() && at->second.by_me)
        to = std::min(to, at->second.at - 1);
    };
    for (const std::string& other : not_told) untold(other);
    for (const FriendNews& one : news)
      if (one.kind == FriendNews::kAccepted) untold(one.number);
    return std::max<int64_t>(to, 1);
  }

  // `whose` invitation with this friend answered or taken back.
  StoreResult EndInvite(const std::string& me, const std::string& other, const std::string& whose,
                        const std::string& with) {
    const std::vector<std::string> mask = {InviteOf(whose) + ".room"};
    return store.Write("links/" + Pair(me, other), with,
                       {{"invites", StoreMap({{whose, StoreMap({{"room", StoreText("")}})}})}}, &mask, {},
                       1);
  }

  static FriendOutcome OutcomeOf(StoreResult result) {
    switch (result) {
      case StoreResult::kDone: return FriendOutcome::kDone;
      case StoreResult::kUnreachable:
      case StoreResult::kQuota:
      case StoreResult::kProof: return FriendOutcome::kUnreachable;
      default: return FriendOutcome::kCannot;
    }
  }

  FriendOutcome Accept(const std::string& me, const std::string& other, const std::string& with) {
    if (Friendly() >= kFriendsMost) return FriendOutcome::kFull;
    const std::vector<std::string> mask = {"state"};
    return OutcomeOf(store.Write("links/" + Pair(me, other), with, {{"state", StoreText("friends")}},
                                 &mask, {"at"}, 1));
  }

  size_t Friendly() const {
    std::lock_guard lock(mutex);
    return size_t(std::count_if(links.begin(), links.end(), [](const auto& one) {
      return !one.second.hidden && (one.second.tie == Tie::kFriend || one.second.tie == Tie::kAsked);
    }));
  }

  FriendOutcome Do(const Asked& what, const std::string& me, const std::string& called,
                   const std::string& with, std::string& who) {
    Link link;
    std::string other = what.who;
    const auto find = [&] {
      std::lock_guard lock(mutex);
      const auto at = links.find(other);
      if (at == links.end()) return false;
      link = at->second;
      return true;
    };
    const bool inviting = what.ask == FriendAsk::kInvite || what.ask == FriendAsk::kAnswerInvite;
    if (what.ask != FriendAsk::kAdd) {
      const bool linked = find();
      if (setup.everybody && inviting && (!linked || link.tie != Tie::kFriend))
        return DoStranger(what, me, called, with, who, linked && (link.hidden || link.tie == Tie::kBlocked));
      if (!linked) return FriendOutcome::kCannot;
      who = link.name;
    }
    const std::string document = "links/" + Pair(me, other);
    switch (what.ask) {
      case FriendAsk::kAdd: {
        json fields;
        const StoreResult found = store.Get("names/" + Small(what.who), with, fields);
        other = TextOf(fields, "uid");
        const std::string name = TextOf(fields, "name");
        if (found == StoreResult::kMissing || (found == StoreResult::kDone && other.empty()))
          return FriendOutcome::kNobody;
        if (found != StoreResult::kDone) return OutcomeOf(found);
        who = name;
        if (other == me) return FriendOutcome::kYourself;
        if (find()) {
          if (link.hidden) return FriendOutcome::kCannot;
          if (link.tie == Tie::kFriend) return FriendOutcome::kAlready;
          if (link.tie == Tie::kAsked) return FriendOutcome::kAlreadyAsked;
          if (link.tie == Tie::kBlocked) return FriendOutcome::kBlockedByMe;
          const FriendOutcome accepted = Accept(me, other, with);
          return accepted == FriendOutcome::kDone ? FriendOutcome::kAccepted : accepted;
        }
        if (Friendly() >= kFriendsMost) return FriendOutcome::kFull;
        const bool first = me < other;
        return OutcomeOf(store.Write(
            "links/" + Pair(me, other), with,
            {{"of", {{"arrayValue", {{"values", {StoreText(first ? me : other), StoreText(first ? other : me)}}}}}},
             {"names", StoreMap({{me, StoreText(called)}, {other, StoreText(name)}})},
             {"state", StoreText("asked")},
             {"by", StoreText(me)}},
            nullptr, {"at"}, 0));
      }
      case FriendAsk::kAccept: return Accept(me, other, with);
      case FriendAsk::kRemove: return OutcomeOf(store.Delete(document, with));
      case FriendAsk::kBlock: {
        const std::vector<std::string> mask = {"state", "by", "invites"};
        return OutcomeOf(store.Write(document, with,
                                     {{"state", StoreText("blocked")}, {"by", StoreText(me)}}, &mask,
                                     {"at"}, 1));
      }
      case FriendAsk::kInvite: {
        const std::vector<std::string> mask = {InviteOf(me)};
        return OutcomeOf(store.Write(
            document, with,
            {{"invites", StoreMap({{me, StoreMap({{"room", StoreText(Hex(what.room))},
                                                  {"party", StoreYes(what.party)}})}})}},
            &mask, {InviteOf(me) + ".at"}, 1));
      }
      case FriendAsk::kAnswerInvite: return OutcomeOf(EndInvite(me, other, other, with));
    }
    return FriendOutcome::kCannot;
  }

  FriendOutcome DoStranger(const Asked& what, const std::string& me, const std::string& called,
                           const std::string& with, std::string& who, bool blocked) {
    {
      std::lock_guard lock(mutex);
      if (const auto at = shown.find(what.who); at != shown.end()) who = at->second.name;
      if (const auto at = given.find(what.who + "_" + me); who.empty() && at != given.end()) who = at->second.name;
      if (const auto at = links.find(what.who); who.empty() && at != links.end()) who = at->second.name;
    }
    if (what.ask == FriendAsk::kAnswerInvite) return OutcomeOf(store.Delete("invites/" + what.who + "_" + me, with));
    if (blocked) return FriendOutcome::kCannot;
    return OutcomeOf(store.Write(
        "invites/" + me + "_" + what.who, with,
        {{"of", {{"arrayValue", {{"values", {StoreText(me), StoreText(what.who)}}}}}},
         {"name", StoreText(called)},
         {"room", StoreText(Hex(what.room))},
         {"party", StoreYes(what.party)}},
        nullptr, {"at"}, -1));
  }

  // What is to be done about an invitation between two players who are not friends, and from when by the
  // server's clock. 0: nothing.
  enum class Tidy { kNothing, kTakeBack, kDelete };
  Tidy ToTidy(const Given& one, int64_t& from) const {  // locked
    from = one.invite.at + kInviteRest;  // who sent it, or the other after them: not sooner
    if (one.from == number) {
      if (!one.invite.room) return Tidy::kDelete;
      if (!stopping && std::find(rooms.begin(), rooms.end(), one.invite.room) != rooms.end()) return Tidy::kNothing;
      from = 0;
      return Tidy::kTakeBack;
    }
    const auto link = links.find(one.from);
    const bool blocked = link != links.end() && (link->second.hidden || link->second.tie == Tie::kBlocked);
    return !one.invite.room || one.old || blocked ? Tidy::kDelete : Tidy::kNothing;
  }
  StoreResult Do(Tidy what, const std::string& document, const std::string& with) {
    const std::vector<std::string> mask = {"room"};
    return what == Tidy::kDelete
               ? store.Delete("invites/" + document, with)
               : store.Write("invites/" + document, with, {{"room", StoreText("")}}, &mask, {}, 1);
  }

  // The friends invited into a room this player has left.
  std::vector<std::string> Over() const {  // locked
    std::vector<std::string> over;
    for (const auto& [other, link] : links)
      if (link.tie == Tie::kFriend && !link.hidden && link.mine.room &&
          (stopping || std::find(rooms.begin(), rooms.end(), link.mine.room) == rooms.end()))
        over.push_back(other);
    return over;
  }

  void Writer() {
    Lock lock(mutex);
    uint32_t of = 0;
    bool claimed = false, written = false;
    bool last_here = false;
    Doing last_doing;
    Playing last_playing;
    Clock::time_point last{}, again{};
    // Shown to everybody: what was written of it. Not known as the session comes: another one may have left it.
    enum { kUnknown, kHidden, kShownThere } shown_there = kUnknown;
    Doing shown_doing;
    RoomId shown_room = 0;
    Clock::time_point shown_last{}, shown_again{};
    bool shown_refused = false;
    std::map<std::string, Clock::time_point> tidied;  // not tried again before
    double wait = 0;
    std::string bad;  // the proof the server no longer took
    std::map<std::string, RoomId> ended;  // asked for already
    while (!stopping) {
      if (number.empty()) {
        changed.wait(lock);
        continue;
      }
      if (of != account) {
        of = account;
        claimed = written = false;
        wait = 0;
        again = {};
        ended.clear();
        old_rules = shown_refused = false;
        shown_there = kUnknown;
        shown_again = {};
        tidied.clear();
      }
      // What is due, or how long until it is.
      const Clock::time_point now = Clock::now();
      const bool may = now >= again;
      // A room entered or left is told at once: the friends' button hangs on it, and the game itself takes
      // seconds between two.
      // The standing too, once its button rests. Not there: said once, and no more than that.
      const bool here = standing != Standing::kNobody;
      const Playing at_now = here ? playing : Playing();
      const Clock::time_point rested = standing_since + Span(kStandingRest);
      const Clock::time_point due = !written || here != last_here ? std::max(now, rested)
                                    : !here                       ? Clock::time_point::max()
                                    : at_now != last_playing
                                        ? now
                                        : last + Span(doing != last_doing ? kPresenceLeast : kPresence);
      // The same for everybody, where the player is shown to them.
      const bool show = standing == Standing::kEverybody;
      const RoomId open_room = show && open_to_all && !playing.party ? playing.room : 0;
      Clock::time_point show_due = Clock::time_point::max();
      if (setup.everybody && written) {
        if (show)
          show_due = shown_there != kShownThere ? std::max(now, rested)
                     : open_room != shown_room  ? now
                                                : shown_last + Span(doing != shown_doing ? kShownLeast : kShown);
        else if (shown_there != kHidden)
          show_due = std::max(now, rested);
        show_due = std::max(show_due, shown_again);
      }
      // And what is left of the invitations between players who are not friends.
      Clock::time_point tidy_due = Clock::time_point::max();
      std::string tidy_document;
      Tidy tidy = Tidy::kNothing;
      if (setup.everybody && written && store.clock())
        for (const auto& [document, one] : given) {
          int64_t from = 0;
          const Tidy what = ToTidy(one, from);
          if (what == Tidy::kNothing) continue;
          Clock::time_point at = now + std::chrono::milliseconds(std::max<int64_t>(0, from ? from - Now() + 1 : 0));
          if (const auto tried = tidied.find(document); tried != tidied.end()) at = std::max(at, tried->second);
          if (at < tidy_due) tidy_due = at, tidy_document = document, tidy = what;
        }
      std::vector<std::string> over;
      for (const std::string& other : Over())
        if (ended[other] != links[other].mine.room) over.push_back(other);
      const Clock::time_point more = std::min(show_due, tidy_due);
      if (asks.empty() && !(may && (!claimed || now >= due || !over.empty() || now >= more))) {
        const bool pending = !claimed || !over.empty() || now >= due || now >= more;
        const Clock::time_point next = pending ? again : std::max(std::min(due, more), again);
        // wait_until's own sums do not take the end of time.
        changed.wait_until(lock, std::min(next, now + std::chrono::hours(1)));
        continue;
      }
      const std::string me = number, called = name;
      std::string with;
      if (!asks.empty()) {
        const Asked what = asks.front();
        FriendOutcome outcome = FriendOutcome::kUnreachable;
        std::string who = what.ask == FriendAsk::kAdd ? what.who : std::string();
        // A player who asks is answered now, one way or another.
        if (!proof.empty() && Age(proof_since) < kProofGood) {
          with = proof;
          lock.unlock();
          StoreResult ready = StoreResult::kDone;
          if (!claimed) ready = Claim(me, called, with);
          outcome = ready == StoreResult::kDone ? Do(what, me, called, with, who) : OutcomeOf(ready);
          lock.lock();
          claimed = claimed || ready == StoreResult::kDone;
        }
        Say("asked " + std::to_string(int(what.ask)) + ": " + std::to_string(int(outcome)) +
            (outcome == FriendOutcome::kUnreachable ? " (" + store.Last() + ")" : ""));
        if (of == account) {
          if (what.ask != FriendAsk::kAnswerInvite) answers.push_back({what.ask, outcome, who});
          if (!asks.empty()) asks.pop_front();
        }
        asking = !asks.empty();
        continue;
      }
      if (!Proof(lock, of, with, bad, [&] { return !asks.empty(); })) continue;
      // A player who is not there says nothing more.
      const Doing what = here ? doing : Doing();
      const Playing where = at_now;
      const bool claim = !claimed, tell = Clock::now() >= due;
      const bool look = setup.accepted_away && !last_there;
      const RoomId room = over.empty() ? 0 : links[over.front()].mine.room;
      if (claimed && !tell && !room) {
        // Everybody's share: a refusal there is not the friends'.
        const bool shows = Clock::now() >= show_due;
        if (!shows && Clock::now() < tidy_due) continue;
        lock.unlock();
        const StoreResult result = !shows ? Do(tidy, tidy_document, with)
                                   : show ? Show(me, called, what, open_room, with)
                                          : store.Delete("online/" + me, with);
        lock.lock();
        if (of != account) continue;
        if (result == StoreResult::kUnreachable || result == StoreResult::kProof) {
          wait = wait ? std::min(wait * kWaitFactor, kLongestWait) : kFirstWait;
          again = Clock::now() + Span(wait);
          if (wait == kFirstWait)
            Say(std::string("everybody: not written: ") + NameOf(result) + " (" + store.Last() + ")", true);
          if (result == StoreResult::kProof) bad = with;
          continue;
        }
        wait = 0;
        again = {};
        if (!shows) {
          tidied[tidy_document] = Clock::now() + std::chrono::milliseconds(kInviteRest);
          continue;
        }
        const bool done = result == StoreResult::kDone || (!show && result != StoreResult::kQuota);
        if (!done) {
          shown_again = Clock::now() + Span(kShown);
          if (!std::exchange(shown_refused, true))
            Say(std::string("everybody: not shown: ") + NameOf(result) +
                    (result == StoreResult::kRefused ? ": are the rules published?" : ""),
                true);
          continue;
        }
        if (std::exchange(shown_there, show ? kShownThere : kHidden) != (show ? kShownThere : kHidden))
          Say(show ? "everybody: shown" : "everybody: not shown, as the player wants");
        shown_last = Clock::now();
        shown_doing = what;
        shown_room = open_room;
        shown_refused = false;
        continue;
      }
      lock.unlock();
      StoreResult result = claim ? Claim(me, called, with) : StoreResult::kDone;
      const bool named = result == StoreResult::kDone;
      // Before this session writes over it.
      std::optional<int64_t> before;
      if (named && look) {
        json fields;
        const StoreResult read = store.Get("players/" + me, with, fields);
        if (read == StoreResult::kUnreachable || read == StoreResult::kProof)
          result = read;  // asked again
        else if (read == StoreResult::kDone)
          before = LastThere(fields);
        else if (read == StoreResult::kMissing || !store.clock())
          before = 0;  // never there: a new account, that nobody answered yet
        else
          before = int64_t(GetTickCount64()) + store.clock();  // cannot be known: from here on only
      }
      const bool known = result == StoreResult::kDone;
      if (known && tell) result = Presence(me, here, what, where, with);
      const bool told = known && tell && result == StoreResult::kDone;
      if (named && !tell && room) {
        // Ended by the other meanwhile, or no longer a friend: over all the same.
        const StoreResult end = EndInvite(me, over.front(), me, with);
        if (end == StoreResult::kUnreachable || end == StoreResult::kProof) result = end;
      }
      lock.lock();
      if (of != account) continue;
      claimed = claimed || named;
      if (before) {
        last_there = before;
        if (told_first) FindAccepted();  // the list came first
      }
      if (told) {
        if (!written || here != last_here) Say(here ? "here" : "not here, as the player wants");
        written = true;
        last = Clock::now();
        last_here = here;
        last_doing = what;
        last_playing = where;
      }
      if (result == StoreResult::kDone) {
        if (named && !tell && room) ended[over.front()] = room;
        wait = 0;
        again = {};
        continue;
      }
      wait = wait ? std::min(wait * kWaitFactor, kLongestWait) : kFirstWait;
      again = Clock::now() + Span(wait);
      if (wait == kFirstWait) Say(std::string("not written: ") + NameOf(result) + " (" + store.Last() + ")", true);
      if (result == StoreResult::kRefused) SetState(FriendsState::kRefused);
      if (result == StoreResult::kProof) bad = with;
    }
    // The goodbye: nobody sees this player there any more, nor is invited where nobody waits.
    if (!number.empty() && written && !proof.empty() && Age(proof_since) < kProofGood) {
      const std::string me = number, with = proof;
      const std::vector<std::string> over = Over();
      std::vector<std::string> back;
      for (const auto& [document, one] : given)
        if (int64_t from = 0; ToTidy(one, from) == Tidy::kTakeBack) back.push_back(document);
      const Doing what = doing;
      Playing told;
      if (setup.accepted_away && last_there) told.room = RoomId(ToldTo());
      lock.unlock();
      const StoreResult gone = Presence(me, false, what, told, with);
      if (gone == StoreResult::kDone) {
        if (setup.everybody && shown_there != kHidden) store.Delete("online/" + me, with);
        for (const std::string& other : over) EndInvite(me, other, me, with);
        for (const std::string& document : back) Do(Tidy::kTakeBack, document, with);
      }
      Say(std::string("goodbye: ") + NameOf(gone));
      lock.lock();
    }
    said_goodbye = true;
    --running;
    changed.notify_all();
  }

  // --- The listener -------------------------------------------------------------------------------

  void ReadLink(const std::string& me, const std::string& document, const json& fields) {  // locked
    const json& of = fields.contains("of") ? fields["of"] : json();
    std::string other;
    if (of.contains("arrayValue") && of["arrayValue"].contains("values"))
      for (const json& one : of["arrayValue"]["values"])
        if (const std::string who = TextOf({{"v", one}}, "v"); !who.empty() && who != me) other = who;
    if (other.empty() || document != Pair(me, other)) return;
    Link link;
    link.name = TextOf(MapOf(fields, "names"), other);
    const std::string kind = TextOf(fields, "state");
    const bool by_me = TextOf(fields, "by") == me;
    link.by_me = by_me;
    link.at = DateOf(fields, "at");
    if (kind == "friends") link.tie = Tie::kFriend;
    else if (kind == "asked") link.tie = by_me ? Tie::kAsked : Tie::kAsksMe;
    else if (kind == "blocked") link.tie = Tie::kBlocked, link.hidden = !by_me;
    else return;
    const auto invite = [&](const std::string& whose) {
      const json& one = MapOf(MapOf(fields, "invites"), whose);
      Invite read;
      read.room = std::strtoull(TextOf(one, "room").c_str(), nullptr, 16);
      read.party = YesOf(one, "party");
      read.at = DateOf(one, "at");
      return read;
    };
    if (link.tie == Tie::kFriend) {
      link.theirs = invite(other);
      link.mine = invite(me);
    } else {
      players.erase(other);
    }
    links[other] = std::move(link);
  }

  void ReadGiven(const std::string& me, const std::string& document, const json& fields) {  // locked
    Given one;
    const json& of = fields.contains("of") ? fields["of"] : json();
    if (of.contains("arrayValue") && of["arrayValue"].contains("values") && of["arrayValue"]["values"].size() == 2) {
      one.from = TextOf({{"v", of["arrayValue"]["values"][0]}}, "v");
      one.to = TextOf({{"v", of["arrayValue"]["values"][1]}}, "v");
    }
    if (one.from.empty() || document != one.from + "_" + one.to || (me != one.from && me != one.to)) return;
    one.name = TextOf(fields, "name");
    one.invite.room = std::strtoull(TextOf(fields, "room").c_str(), nullptr, 16);
    one.invite.party = YesOf(fields, "party");
    one.invite.at = DateOf(fields, "at");
    // Of a game that stopped without taking it back, before this one came.
    one.old = store.clock() && (came ? came : Now()) - one.invite.at > kGone;
    given[document] = std::move(one);
  }

  void FindGiven() {  // locked
    for (const auto& [document, one] : given) {
      if (one.to != number) continue;
      const auto link = links.find(one.from);
      const bool blocked = link != links.end() && (link->second.hidden || link->second.tie == Tie::kBlocked);
      Invite& told = told_given[document];
      if (one.invite.room && !one.old && !blocked && !(told == one.invite))
        news.push_back({FriendNews::kInvite, one.from, one.name, 1, one.invite.room, one.invite.party});
      told = one.invite;
    }
  }

  // Those this player asked who said yes since they were last there. Whoever sees it first, this session or
  // the next one, tells it: the server keeps who asked and when the yes came.
  void FindAccepted() {  // locked, once the whole list is there
    if (!setup.accepted_away || !last_there) return;
    std::vector<std::pair<int64_t, std::string>> yes;  // the first one first: those not told are the last
    for (const auto& [other, link] : links) {
      if (link.tie != Tie::kFriend || link.hidden || !link.by_me || link.at <= *last_there) continue;
      if (std::exchange(told_accepted[other], link.at) != link.at) yes.emplace_back(link.at, other);
    }
    std::sort(yes.begin(), yes.end());
    for (const auto& [at, other] : yes) {
      heard_to = std::max(heard_to, at);
      news.push_back({FriendNews::kAccepted, other, links[other].name});
    }
  }

  void FindNews() {  // locked, once the whole list is there
    FindAccepted();
    std::vector<std::string> asked;
    for (auto it = told_requests.begin(); it != told_requests.end();) {
      const auto at = links.find(*it);
      it = at == links.end() || at->second.tie != Tie::kAsksMe ? told_requests.erase(it) : std::next(it);
    }
    for (const auto& [other, link] : links) {
      if (link.tie == Tie::kAsksMe && told_requests.insert(other).second) asked.push_back(other);
      if (link.tie == Tie::kAsked) waiting.insert(other);
      if (link.tie == Tie::kFriend && waiting.erase(other) && !setup.accepted_away)
        news.push_back({FriendNews::kAccepted, other, link.name});
      if (link.tie != Tie::kFriend) continue;
      Invite& told = told_invites[other];
      if (link.theirs.room && !(told == link.theirs))
        news.push_back({FriendNews::kInvite, other, link.name, 1, link.theirs.room, link.theirs.party});
      told = link.theirs;
    }
    for (auto it = waiting.begin(); it != waiting.end();)
      it = links.contains(*it) ? std::next(it) : waiting.erase(it);
    // Those that waited for this player to be there, together; later, one at a time.
    if (!told_first && asked.size() > 1) {
      news.push_back({FriendNews::kRequests, {}, {}, int(asked.size())});
    } else {
      for (const std::string& other : asked)
        news.push_back({FriendNews::kRequests, other, links[other].name});
    }
    if (!told_first && store.clock()) came = Now();
    told_first = true;
  }

  static Seen ReadSeen(const json& fields, bool here) {
    Seen one;
    one.here = here;
    one.doing = {std::clamp(int(NumberOf(fields, "doing")), 0, kDoingMost), YesOf(fields, "net"),
                 fields.contains("device") ? std::clamp(int(NumberOf(fields, "device")), int(kPad), int(kKeyboard))
                                           : -1};
    one.at = DateOf(fields, "at");
    one.playing = {std::strtoull(TextOf(fields, "room").c_str(), nullptr, 16), YesOf(fields, "party")};
    one.name = TextOf(fields, "name");
    return one;
  }

  void Listener() {
    Lock lock(mutex);
    double wait = 0;
    std::string bad;
    while (!stopping) {
      if (number.empty()) {
        changed.wait(lock);
        continue;
      }
      const uint32_t of = account;
      std::string with;
      if (!Proof(lock, of, with, bad, [] { return false; })) continue;
      const std::string me = number;

      std::set<std::string> found;      // the links this session has given
      bool whole = false;               // all of them
      std::map<std::string, int> targets;  // a friend's
      std::map<int, std::string> whose;
      int next = kInvites + 1;
      bool asked_given = !setup.everybody;
      std::set<std::string> found_given;  // as `found`, of the invitations between those who are not friends
      bool whole_given = false;
      StoreResult over = StoreResult::kDone;
      const auto last_part = [](const std::string& path) { return path.substr(path.rfind('/') + 1); };
      const auto forget = [&](const std::string& path) {  // locked
        const std::string document = last_part(path);
        if (path.find("/invites/") != std::string::npos) {
          found_given.erase(document);
          given.erase(document);
          return;
        }
        if (path.find("/links/") == std::string::npos) {
          players.erase(document);
          return;
        }
        found.erase(document);
        std::erase_if(links, [&](const auto& one) { return Pair(me, one.first) == document; });
      };
      const auto heard = [&](const json& said) {
        std::lock_guard inside(mutex);
        if (account != of) return;
        if (const auto change = said.find("targetChange"); change != said.end()) {
          const std::string kind = change->value("targetChangeType", "NO_CHANGE");
          const json ids = change->value("targetIds", json::array());
          if (const int64_t at = DateFrom(change->value("readTime", ""))) {
            store.SetClock(at);
            // Of no target: all of them are whole up to then.
            if (whole && ids.empty()) heard_to = std::max(heard_to, at);
          }
          for (const json& id : ids) {
            if (!id.is_number_integer()) continue;
            const int target = id.get<int>();
            if (target == kLinks) {
              if (kind == "CURRENT" && !whole) {
                whole = true;
                std::erase_if(links, [&](const auto& one) { return !found.contains(Pair(me, one.first)); });
              }
              if (kind == "RESET") found.clear(), whole = false;
            }
            if (target == kInvites) {
              if (kind == "CURRENT" && !whole_given) {
                whole_given = true;
                std::erase_if(given, [&](const auto& one) { return !found_given.contains(one.first); });
              }
              if (kind == "RESET") found_given.clear(), whole_given = false;
            }
            if (kind != "REMOVE") continue;
            const json cause = change->value("cause", json::object());
            const int code = cause.value("code", 0);
            if (target == kLinks)
              over = code == 7 ? StoreResult::kRefused : code == 16 ? StoreResult::kProof
                                                                    : StoreResult::kUnreachable;
            else if (target == kInvites) {
              // Refused: rules that do not know them yet. The friends go on without.
              given.clear();
              if (code == 7) Say("the invitations of other players are refused: are the rules published?", true);
              else over = code == 16 ? StoreResult::kProof : StoreResult::kUnreachable;
            } else if (const auto at = whose.find(target); at != whose.end()) {
              // No longer a friend, by the time it was asked: the link says so too. Another reason: the
              // whole is opened again.
              players.erase(at->second);
              targets.erase(at->second);
              whose.erase(at);
              if (code && code != 7) over = code == 16 ? StoreResult::kProof : StoreResult::kUnreachable;
            }
          }
        } else if (const auto change = said.find("documentChange"); change != said.end()) {
          const json document = change->value("document", json::object());
          const std::string path = document.value("name", "");
          const json fields = document.value("fields", json::object());
          if (change->contains("removedTargetIds") && !change->contains("targetIds")) {
            forget(path);
          } else if (path.find("/links/") != std::string::npos) {
            found.insert(last_part(path));
            ReadLink(me, last_part(path), fields);
          } else if (path.find("/invites/") != std::string::npos) {
            found_given.insert(last_part(path));
            ReadGiven(me, last_part(path), fields);
          } else {
            players[last_part(path)] = ReadSeen(fields, YesOf(fields, "here"));
          }
        } else if (const auto gone = said.find("documentDelete"); gone != said.end()) {
          forget(gone->value("document", ""));
        } else if (const auto gone = said.find("documentRemove"); gone != said.end()) {
          forget(gone->value("document", ""));
        }
      };

      const auto live = std::make_shared<StoreChannel>(setup.server, with, heard);
      channel = live;
      lock.unlock();
      const json mine = {{"fieldFilter",
                          {{"field", {{"fieldPath", "of"}}},
                           {"op", "ARRAY_CONTAINS"},
                           {"value", StoreText(me)}}}};
      std::string parent = store.FullName("");
      parent.pop_back();
      StoreResult result = live->Open(
          {{"addTarget",
            {{"query",
              {{"parent", parent},
               {"structuredQuery", {{"from", {{{"collectionId", "links"}}}}, {"where", mine}}}}},
             {"targetId", kLinks}}}});
      const Clock::time_point since = Clock::now();
      while (result == StoreResult::kDone) {
        // Who is to be listened to, now that the links are known.
        std::vector<json> requests;
        lock.lock();
        if (stopping || account != of) {
          lock.unlock();
          break;
        }
        if (over != StoreResult::kDone) result = over;
        if (whole) {
          wait = 0;
          SetState(FriendsState::kThere);
          FindNews();
          if (whole_given) FindGiven();
          if (!asked_given) {
            asked_given = true;
            requests.push_back({{"addTarget",
                                 {{"query",
                                   {{"parent", parent},
                                    {"structuredQuery", {{"from", {{{"collectionId", "invites"}}}}, {"where", mine}}}}},
                                  {"targetId", kInvites}}}});
          }
          for (const auto& [other, link] : links) {
            if (link.tie != Tie::kFriend || link.hidden || targets.contains(other)) continue;
            targets[other] = next;
            whose[next] = other;
            requests.push_back({{"addTarget",
                                 {{"documents", {{"documents", {store.FullName("players/" + other)}}}},
                                  {"targetId", next}}}});
            ++next;
          }
          for (auto it = targets.begin(); it != targets.end();) {
            const auto at = links.find(it->first);
            if (at != links.end() && at->second.tie == Tie::kFriend && !at->second.hidden) {
              ++it;
              continue;
            }
            requests.push_back({{"removeTarget", it->second}});
            players.erase(it->first);
            whose.erase(it->second);
            it = targets.erase(it);
          }
        }
        lock.unlock();
        for (json& request : requests)
          if (result == StoreResult::kDone) result = live->Send(std::move(request));
        if (result == StoreResult::kDone) result = live->Listen();
      }
      live->Stop();
      lock.lock();
      channel = nullptr;
      if (stopping || account != of) continue;
      if (result == StoreResult::kProof) {
        bad = with;
      } else {
        // A long stream that ends is the server's own way: opened again at once, once.
        const bool at_once = !wait && Age(since) > kLongestWait;
        wait = wait ? std::min(wait * kWaitFactor, kLongestWait) : kFirstWait;
        if (wait == kFirstWait) Say(std::string("the changes stopped: ") + NameOf(result) + " (" + live->Last() + ")");
        if (result == StoreResult::kRefused) SetState(FriendsState::kRefused);
        else if (!at_once) SetState(FriendsState::kUnreachable);
        if (!at_once)
          changed.wait_for(lock, Span(wait), [&] { return stopping || account != of; });
      }
    }
    --running;
    changed.notify_all();
  }

  // --- The watcher --------------------------------------------------------------------------------

  void SetShown(FriendsState now) {  // locked
    if (shown_state == now) return;
    shown_state = now;
    Say(now == FriendsState::kThere         ? "everybody: there, " + std::to_string(shown.size()) + " in the list"
        : now == FriendsState::kUnreachable ? "everybody: unreachable: asked again by itself"
        : now == FriendsState::kRefused     ? "everybody: refused by the server's rules: are they published?"
                                            : "everybody: opening",
        now == FriendsState::kRefused);
  }

  void Watcher() {
    Lock lock(mutex);
    double wait = 0;
    std::string bad;
    while (!stopping) {
      // The list begins from a date of the server's: the writer's first answer gives its clock.
      if (number.empty() || !watching || !store.clock()) {
        if (!watching) wait = 0;
        changed.wait_for(lock, Span(watching && !number.empty() ? kFirstWait : kLongestWait));
        continue;
      }
      const uint32_t of = account;
      const auto elsewhere = [&] { return stopping || account != of || !watching; };
      std::string with;
      if (!Proof(lock, of, with, bad, elsewhere)) continue;

      std::set<std::string> found;
      bool whole = false;
      StoreResult over = StoreResult::kDone;
      const auto last_part = [](const std::string& path) { return path.substr(path.rfind('/') + 1); };
      const auto forget = [&](const std::string& path) {  // locked
        found.erase(last_part(path));
        shown.erase(last_part(path));
      };
      const auto heard = [&](const json& said) {
        std::lock_guard inside(mutex);
        if (elsewhere()) return;
        if (const auto change = said.find("targetChange"); change != said.end()) {
          const std::string kind = change->value("targetChangeType", "NO_CHANGE");
          if (const int64_t at = DateFrom(change->value("readTime", ""))) store.SetClock(at);
          if (kind == "CURRENT" && !whole) {
            whole = true;
            std::erase_if(shown, [&](const auto& one) { return !found.contains(one.first); });
          }
          if (kind == "RESET") found.clear(), whole = false;
          if (kind != "REMOVE") return;
          const int code = change->value("cause", json::object()).value("code", 0);
          over = code == 7 ? StoreResult::kRefused : code == 16 ? StoreResult::kProof
                                                                : StoreResult::kUnreachable;
        } else if (const auto change = said.find("documentChange"); change != said.end()) {
          const json document = change->value("document", json::object());
          const std::string path = document.value("name", "");
          if (change->contains("removedTargetIds") && !change->contains("targetIds")) {
            forget(path);
          } else {
            found.insert(last_part(path));
            shown[last_part(path)] = ReadSeen(document.value("fields", json::object()), true);
          }
        } else if (const auto gone = said.find("documentDelete"); gone != said.end()) {
          forget(gone->value("document", ""));
        } else if (const auto gone = said.find("documentRemove"); gone != said.end()) {
          forget(gone->value("document", ""));
        }
      };

      const auto live = std::make_shared<StoreChannel>(setup.server, with, heard);
      shown_channel = live;
      const json since = {{"fieldFilter",
                           {{"field", {{"fieldPath", "at"}}},
                            {"op", "GREATER_THAN"},
                            {"value", StoreDate(Now() - kShownGone)}}}};
      lock.unlock();
      std::string parent = store.FullName("");
      parent.pop_back();
      StoreResult result = live->Open(
          {{"addTarget",
            {{"query",
              {{"parent", parent},
               {"structuredQuery",
                {{"from", {{{"collectionId", "online"}}}},
                 {"where", since},
                 {"orderBy", {{{"field", {{"fieldPath", "at"}}}, {"direction", "DESCENDING"}}}},
                 {"limit", kOnlineMost}}}}},
             {"targetId", 1}}}});
      while (result == StoreResult::kDone) {
        lock.lock();
        if (elsewhere()) {
          lock.unlock();
          break;
        }
        if (over != StoreResult::kDone) result = over;
        if (whole && result == StoreResult::kDone) {
          wait = 0;
          SetShown(FriendsState::kThere);
        }
        lock.unlock();
        if (result == StoreResult::kDone) result = live->Listen();
      }
      live->Stop();
      lock.lock();
      shown_channel = nullptr;
      if (elsewhere()) continue;
      if (result == StoreResult::kProof) {
        bad = with;
        continue;
      }
      wait = wait ? std::min(wait * kWaitFactor, kLongestWait) : kFirstWait;
      if (wait == kFirstWait)
        Say(std::string("everybody: the changes stopped: ") + NameOf(result) + " (" + live->Last() + ")");
      if (result == StoreResult::kRefused) SetShown(FriendsState::kRefused);
      else if (!whole) SetShown(FriendsState::kUnreachable);
      changed.wait_for(lock, Span(wait), elsewhere);
    }
    --running;
    changed.notify_all();
  }

  // --- Told to the game ---------------------------------------------------------------------------

  Friend Of(const std::string& other, const Link& link, int64_t clock, int64_t now) const {  // locked
    Friend one;
    one.number = other;
    one.name = link.name;
    one.tie = link.tie;
    if (const auto at = players.find(other); link.tie == Tie::kFriend && at != players.end()) {
      one.here = at->second.here && clock && now - at->second.at < int64_t(kGone / setup.haste);
      one.doing = at->second.doing.what;
      if (one.here) {
        one.playing = at->second.playing.room, one.playing_party = at->second.playing.party;
        one.net = at->second.doing.net, one.device = at->second.doing.device;
      }
    }
    one.room = link.theirs.room;
    one.party = link.theirs.party;
    one.invited = link.theirs.at;
    one.invited_by_me = link.mine.room != 0;
    return one;
  }
};

Friends::Friends(FriendsSetup setup) : in_(std::make_shared<Inside>(std::move(setup))) {
  in_->running = in_->setup.everybody ? 3 : 2;
  // The threads keep it alive: a server that does not answer does not keep the program.
  std::thread([in = in_] { in->Writer(); }).detach();
  std::thread([in = in_] { in->Listener(); }).detach();
  if (in_->setup.everybody) std::thread([in = in_] { in->Watcher(); }).detach();
}

Friends::~Friends() {
  Inside::Lock lock(in_->mutex);
  in_->stopping = true;
  if (in_->channel) in_->channel->Stop();
  if (in_->shown_channel) in_->shown_channel->Stop();
  in_->changed.notify_all();
  in_->changed.wait_for(lock, kGoodbye, [&] { return in_->said_goodbye; });
  in_->store.Stop();
  in_->changed.wait_for(lock, kGoodbye, [&] { return in_->running == 0; });
}

void Friends::SetAccount(const std::string& number, const std::string& name, const std::string& proof) {
  std::lock_guard lock(in_->mutex);
  Inside& in = *in_;
  if (in.number != number) {
    ++in.account;
    in.number = number;
    in.told_first = false;
    in.links.clear();
    in.players.clear();
    in.asks.clear();
    in.answers.clear();
    in.asking = false;
    in.told_requests.clear();
    in.waiting.clear();
    in.told_invites.clear();
    in.last_there.reset();
    in.heard_to = 0;
    in.not_told.clear();
    // Kept while the same account comes and goes.
    if (!number.empty() && std::exchange(in.told_accepted_to, number) != number) in.told_accepted.clear();
    in.news.clear();
    in.given.clear();
    in.told_given.clear();
    in.came = 0;
    in.shown.clear();
    in.shown_state = FriendsState::kOpening;
    if (in.channel) in.channel->Stop();
    if (in.shown_channel) in.shown_channel->Stop();
    in.SetState(number.empty() ? FriendsState::kOff : FriendsState::kOpening);
  }
  in.name = name;
  in.proof = proof;
  in.proof_since = Clock::now();
  in.renewing = false;
  in.changed.notify_all();
}

void Friends::SetDoing(int doing, bool net) {
  std::lock_guard lock(in_->mutex);
  if (doing < 0 || doing > kDoingMost || (in_->doing.what == doing && in_->doing.net == net)) return;
  in_->doing.what = doing;
  in_->doing.net = net;
  in_->changed.notify_all();
}

void Friends::SetDevice(int device) {
  std::lock_guard lock(in_->mutex);
  if (device < kPad || device > kKeyboard || in_->doing.device == device) return;
  in_->doing.device = device;
  in_->changed.notify_all();
}

void Friends::SetPlaying(RoomId room, bool party, bool open_to_all) {
  std::lock_guard lock(in_->mutex);
  const Playing now{room, room && party};
  open_to_all = open_to_all && room;
  if (in_->playing == now && in_->open_to_all == open_to_all) return;
  in_->playing = now;
  in_->open_to_all = open_to_all;
  in_->changed.notify_all();
}

void Friends::SetStanding(Standing standing) {
  std::lock_guard lock(in_->mutex);
  if (!in_->setup.everybody || in_->standing == standing) return;
  in_->standing = standing;
  in_->standing_since = Clock::now();
  in_->changed.notify_all();
}

Standing Friends::standing() const {
  std::lock_guard lock(in_->mutex);
  return in_->standing;
}

void Friends::Watch(bool watching) {
  std::lock_guard lock(in_->mutex);
  if (!in_->setup.everybody || in_->watching == watching) return;
  in_->watching = watching;
  if (!watching) {
    in_->shown.clear();
    in_->shown_state = FriendsState::kOpening;
    if (in_->shown_channel) in_->shown_channel->Stop();
  }
  in_->changed.notify_all();
}

FriendsState Friends::players_state() const {
  std::lock_guard lock(in_->mutex);
  return in_->number.empty() ? FriendsState::kOff : in_->shown_state;
}

void Friends::SetRooms(const std::vector<RoomId>& rooms) {
  std::lock_guard lock(in_->mutex);
  if (in_->rooms == rooms) return;
  in_->rooms = rooms;
  in_->changed.notify_all();
}

FriendsState Friends::state() const {
  std::lock_guard lock(in_->mutex);
  return in_->state;
}

std::vector<Friend> Friends::List() const {
  std::vector<Friend> list;
  std::lock_guard lock(in_->mutex);
  const int64_t clock = in_->store.clock(), now = int64_t(GetTickCount64()) + clock;
  for (const auto& [other, link] : in_->links) {
    if (link.hidden) continue;
    list.push_back(in_->Of(other, link, clock, now));
  }
  std::sort(list.begin(), list.end(), [](const Friend& a, const Friend& b) {
    if (a.tie != b.tie) return a.tie < b.tie;
    if (a.here != b.here) return a.here;
    return Small(a.name) < Small(b.name);
  });
  return list;
}

std::vector<Friend> Friends::Players() const {
  std::vector<Friend> list;
  std::lock_guard lock(in_->mutex);
  const Inside& in = *in_;
  const int64_t clock = in.store.clock(), now = in.Now();
  std::map<std::string, Friend> others;
  for (const auto& [other, seen] : in.shown) {
    if (other == in.number || !clock || now - seen.at >= int64_t(kShownGone / in.setup.haste)) continue;
    Friend one;
    one.number = other;
    one.name = seen.name;
    one.tie = Tie::kStranger;
    one.here = true;
    one.doing = seen.doing.what;
    one.net = seen.doing.net;
    one.device = seen.doing.device;
    one.playing = seen.playing.room;
    others[other] = std::move(one);
  }
  for (const auto& [document, one] : in.given) {
    if (one.to == in.number && one.invite.room && !one.old) {
      Friend& who = others[one.from];
      if (who.number.empty()) who.number = one.from, who.name = one.name, who.tie = Tie::kStranger;
      who.room = one.invite.room;
      who.party = one.invite.party;
      who.invited = one.invite.at;
    } else if (one.from == in.number && one.invite.room) {
      if (const auto at = others.find(one.to); at != others.end()) at->second.invited_by_me = true;
    }
  }
  for (const auto& [other, link] : in.links) {
    const auto at = others.find(other);
    if (link.hidden || link.tie == Tie::kBlocked) {
      if (at != others.end()) others.erase(at);
    } else if (link.tie != Tie::kFriend) {
      if (at != others.end()) at->second.tie = link.tie;
    } else {
      // A friend, as the friends' list has them.
      Friend one = in.Of(other, link, clock, now);
      if (at != others.end()) {
        if (!one.room) one.room = at->second.room, one.party = at->second.party, one.invited = at->second.invited;
        others.erase(at);
      }
      if (one.here) list.push_back(std::move(one));
    }
  }
  for (auto& [other, one] : others) list.push_back(std::move(one));
  std::sort(list.begin(), list.end(), [](const Friend& a, const Friend& b) {
    if ((a.tie == Tie::kFriend) != (b.tie == Tie::kFriend)) return a.tie == Tie::kFriend;
    return Small(a.name) < Small(b.name);
  });
  return list;
}

std::vector<FriendNews> Friends::News() {
  std::lock_guard lock(in_->mutex);
  return std::exchange(in_->news, {});
}

void Friends::NotTold(const std::string& number) {
  std::lock_guard lock(in_->mutex);
  in_->not_told.insert(number);
}

std::optional<FriendAnswer> Friends::Answer() {
  std::lock_guard lock(in_->mutex);
  if (in_->answers.empty()) return {};
  FriendAnswer answer = std::move(in_->answers.front());
  in_->answers.pop_front();
  return answer;
}

void Friends::Ask(FriendAsk ask, const std::string& who, RoomId room, bool party) {
  std::lock_guard lock(in_->mutex);
  if (in_->number.empty()) return;
  in_->asks.push_back({ask, who, room, party});
  in_->asking = true;
  in_->changed.notify_all();
}

StoreResult ForgetFriends(const StoreServer& server, const std::string& number, const std::string& name,
                          const std::string& proof) {
  Store store(server);
  std::vector<std::string> documents;
  StoreResult result = store.With("links", "of", number, proof, documents);
  if (result != StoreResult::kDone) return result;
  // Rules that do not know these two yet refuse them: nothing is there then.
  std::vector<std::string> given;
  result = store.With("invites", "of", number, proof, given);
  if (result != StoreResult::kDone && result != StoreResult::kRefused) return result;
  documents.insert(documents.end(), given.begin(), given.end());
  documents.push_back("online/" + number);
  documents.push_back("players/" + number);
  documents.push_back("names/" + Small(name));
  for (const std::string& document : documents) {
    result = store.Delete(document, proof);
    const bool theirs = result == StoreResult::kRefused && !document.starts_with("players/") &&
                        !document.starts_with("names/");
    if (result != StoreResult::kDone && result != StoreResult::kMissing && !theirs) return result;
  }
  return StoreResult::kDone;
}

bool Friends::Asking() const {
  std::lock_guard lock(in_->mutex);
  return in_->asking;
}

}  // namespace pgr4::online
