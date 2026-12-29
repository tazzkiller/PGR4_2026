// friends.h.
//
// Two threads. The writer: this player's nickname and presence, and what the player asks. The listener:
// the server's changes, for as long as there is an account.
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
constexpr int kLinks = 1;  // the listener's target for them; each friend has its own, from 2 on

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
  Invite theirs, mine;
};
struct Playing {
  RoomId room = 0;
  bool party = false;
  bool operator==(const Playing&) const = default;
};
struct Seen {
  bool here = false;
  int doing = 0;
  int64_t at = 0;
  Playing playing;
};
struct Asked {
  FriendAsk ask;
  std::string who;
  RoomId room = 0;
  bool party = false;
};

}  // namespace

struct Friends::Inside {
  explicit Inside(FriendsSetup s) : setup(std::move(s)), store(setup.server) {}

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

  int doing = 0;
  Playing playing;
  std::vector<RoomId> rooms;
  std::deque<Asked> asks;
  bool asking = false;
  std::deque<FriendAnswer> answers;

  std::map<std::string, Link> links;    // by the other's number
  std::map<std::string, Seen> players;  // the same
  std::shared_ptr<StoreChannel> channel;
  // What the player was told of already.
  bool told_first = false;
  std::set<std::string> told_requests, waiting;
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
  // or, for the writer, the player asks for something.
  bool Proof(Lock& lock, uint32_t of, std::string& mine, bool writer, const std::string& bad) {
    for (;;) {
      if (stopping || account != of || number.empty() || (writer && !asks.empty())) return false;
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

  StoreResult Presence(const std::string& me, bool here, int what, const Playing& where,
                       const std::string& with) {
    json fields = {{"here", StoreYes(here)}, {"doing", StoreNumber(what)}};
    if (where.room) {
      fields["room"] = StoreText(Hex(where.room));
      fields["party"] = StoreYes(where.party);
    }
    return store.Write("players/" + me, with, fields, nullptr, {"at"}, -1);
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
    if (what.ask != FriendAsk::kAdd) {
      if (!find()) return FriendOutcome::kCannot;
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
    int last_doing = 0;
    Playing last_playing;
    Clock::time_point last{}, again{};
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
      }
      // What is due, or how long until it is.
      const Clock::time_point now = Clock::now();
      const bool may = now >= again;
      // A room entered or left is told at once: the friends' button hangs on it, and the game itself takes
      // seconds between two.
      const Clock::time_point due = !written || playing != last_playing
                                        ? now
                                        : last + Span(doing != last_doing ? kPresenceLeast : kPresence);
      std::vector<std::string> over;
      for (const std::string& other : Over())
        if (ended[other] != links[other].mine.room) over.push_back(other);
      if (asks.empty() && !(may && (!claimed || now >= due || !over.empty()))) {
        const bool pending = !claimed || !over.empty() || now >= due;
        changed.wait_until(lock, pending ? again : std::max(due, again));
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
      if (!Proof(lock, of, with, true, bad)) continue;
      const int what = doing;
      const Playing where = playing;
      const bool claim = !claimed, tell = !written || Clock::now() >= due;
      const RoomId room = over.empty() ? 0 : links[over.front()].mine.room;
      lock.unlock();
      StoreResult result = claim ? Claim(me, called, with) : StoreResult::kDone;
      const bool named = result == StoreResult::kDone;
      if (named && tell) result = Presence(me, true, what, where, with);
      const bool told = named && tell && result == StoreResult::kDone;
      if (named && !tell && room) {
        // Ended by the other meanwhile, or no longer a friend: over all the same.
        const StoreResult end = EndInvite(me, over.front(), me, with);
        if (end == StoreResult::kUnreachable || end == StoreResult::kProof) result = end;
      }
      lock.lock();
      if (of != account) continue;
      claimed = claimed || named;
      if (told) {
        written = true;
        last = Clock::now();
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
      const int what = doing;
      lock.unlock();
      const StoreResult gone = Presence(me, false, what, {}, with);
      if (gone == StoreResult::kDone)
        for (const std::string& other : over) EndInvite(me, other, me, with);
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

  void FindNews() {  // locked, once the whole list is there
    std::vector<std::string> asked;
    for (auto it = told_requests.begin(); it != told_requests.end();) {
      const auto at = links.find(*it);
      it = at == links.end() || at->second.tie != Tie::kAsksMe ? told_requests.erase(it) : std::next(it);
    }
    for (const auto& [other, link] : links) {
      if (link.tie == Tie::kAsksMe && told_requests.insert(other).second) asked.push_back(other);
      if (link.tie == Tie::kAsked) waiting.insert(other);
      if (link.tie == Tie::kFriend && waiting.erase(other))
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
    told_first = true;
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
      if (!Proof(lock, of, with, false, bad)) continue;
      const std::string me = number;

      std::set<std::string> found;      // the links this session has given
      bool whole = false;               // all of them
      std::map<std::string, int> targets;  // a friend's
      std::map<int, std::string> whose;
      int next = kLinks + 1;
      StoreResult over = StoreResult::kDone;
      const auto last_part = [](const std::string& path) { return path.substr(path.rfind('/') + 1); };
      const auto forget = [&](const std::string& path) {  // locked
        const std::string document = last_part(path);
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
          if (const int64_t at = DateFrom(change->value("readTime", ""))) store.SetClock(at);
          for (const json& id : change->value("targetIds", json::array())) {
            if (!id.is_number_integer()) continue;
            const int target = id.get<int>();
            if (target == kLinks) {
              if (kind == "CURRENT" && !whole) {
                whole = true;
                std::erase_if(links, [&](const auto& one) { return !found.contains(Pair(me, one.first)); });
              }
              if (kind == "RESET") found.clear(), whole = false;
            }
            if (kind != "REMOVE") continue;
            const json cause = change->value("cause", json::object());
            const int code = cause.value("code", 0);
            if (target == kLinks)
              over = code == 7 ? StoreResult::kRefused : code == 16 ? StoreResult::kProof
                                                                    : StoreResult::kUnreachable;
            else if (const auto at = whose.find(target); at != whose.end()) {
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
          } else {
            players[last_part(path)] = {YesOf(fields, "here"),
                                        std::clamp(int(NumberOf(fields, "doing")), 0, kDoingMost),
                                        DateOf(fields, "at"),
                                        {std::strtoull(TextOf(fields, "room").c_str(), nullptr, 16),
                                         YesOf(fields, "party")}};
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
};

Friends::Friends(FriendsSetup setup) : in_(std::make_shared<Inside>(std::move(setup))) {
  in_->running = 2;
  // The threads keep it alive: a server that does not answer does not keep the program.
  std::thread([in = in_] { in->Writer(); }).detach();
  std::thread([in = in_] { in->Listener(); }).detach();
}

Friends::~Friends() {
  Inside::Lock lock(in_->mutex);
  in_->stopping = true;
  if (in_->channel) in_->channel->Stop();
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
    in.news.clear();
    if (in.channel) in.channel->Stop();
    in.SetState(number.empty() ? FriendsState::kOff : FriendsState::kOpening);
  }
  in.name = name;
  in.proof = proof;
  in.proof_since = Clock::now();
  in.renewing = false;
  in.changed.notify_all();
}

void Friends::SetDoing(int doing) {
  std::lock_guard lock(in_->mutex);
  if (doing < 0 || doing > kDoingMost || in_->doing == doing) return;
  in_->doing = doing;
  in_->changed.notify_all();
}

void Friends::SetPlaying(RoomId room, bool party) {
  std::lock_guard lock(in_->mutex);
  const Playing now{room, room && party};
  if (in_->playing == now) return;
  in_->playing = now;
  in_->changed.notify_all();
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
    Friend one;
    one.number = other;
    one.name = link.name;
    one.tie = link.tie;
    if (const auto at = in_->players.find(other); link.tie == Tie::kFriend && at != in_->players.end()) {
      one.here = at->second.here && clock && now - at->second.at < int64_t(kGone / in_->setup.haste);
      one.doing = at->second.doing;
      if (one.here) one.playing = at->second.playing.room, one.playing_party = at->second.playing.party;
    }
    one.room = link.theirs.room;
    one.party = link.theirs.party;
    one.invited = link.theirs.at;
    one.invited_by_me = link.mine.room != 0;
    list.push_back(std::move(one));
  }
  std::sort(list.begin(), list.end(), [](const Friend& a, const Friend& b) {
    if (a.tie != b.tie) return a.tie < b.tie;
    if (a.here != b.here) return a.here;
    return Small(a.name) < Small(b.name);
  });
  return list;
}

std::vector<FriendNews> Friends::News() {
  std::lock_guard lock(in_->mutex);
  return std::exchange(in_->news, {});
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
  documents.push_back("players/" + number);
  documents.push_back("names/" + Small(name));
  for (const std::string& document : documents) {
    result = store.Delete(document, proof);
    const bool theirs = result == StoreResult::kRefused && document.starts_with("links/");
    if (result != StoreResult::kDone && result != StoreResult::kMissing && !theirs) return result;
  }
  return StoreResult::kDone;
}

bool Friends::Asking() const {
  std::lock_guard lock(in_->mutex);
  return in_->asking;
}

}  // namespace pgr4::online
