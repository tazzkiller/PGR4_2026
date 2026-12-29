// levels.h.
#include "levels.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <bcrypt.h>

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <deque>
#include <mutex>
#include <optional>
#include <set>
#include <thread>
#include <utility>

namespace pgr4::online {

namespace {

using nlohmann::json;
using Clock = std::chrono::steady_clock;
using Seconds = std::chrono::duration<double>;

// The other PCs' reports: waited for this long after the last one came, as any answer from the server
// (firestore.cpp, kAnswerWait).
constexpr double kReportsWait = 15, kReportsAsked = 1;
// The host waits 10 s for the others to be registered (OnlineCareer\\Matching.lua): no use later.
constexpr double kEnterWait = 10;
constexpr double kProofWait = 15;
// A championship nobody reported, all having left it: given up after a day, no game lasts as long. The
// rules want the same.
constexpr int64_t kNoResult = 24ll * 3600 * 1000;
// After a failure, as friends.cpp's.
constexpr double kFirstWait = 1, kWaitFactor = 1.5, kLongestWait = 60;
constexpr double kProofGood = 3600, kProofRenewed = kProofGood - 300;
constexpr auto kGoodbye = std::chrono::seconds(5);
constexpr int kTriesMost = 6;  // of a write another PC's came before

constexpr uint64_t kBits = 0xFFFFFFFFFFFFull;
std::string RaceName(uint64_t race) {
  char text[20];
  std::snprintf(text, sizeof(text), "%016llx", static_cast<unsigned long long>(race));
  return text;
}
std::string ModeName(int mode) { return "m" + std::to_string(mode); }
int ModeOf(const std::string& name) {
  if (name.size() != 2 || name[0] != 'm') return 0;
  const int mode = name[1] - '0';
  return mode >= kModeFirst && mode <= kModeLast ? mode : 0;
}

// "<weight>|<player>:<score>:<team>|...": the same words on every PC that saw the same result, so in the
// players' order, a team being called by the first of its players.
std::string Written(const Ranking& ranking) {
  std::vector<Ranking::Place> places = ranking.places;
  std::sort(places.begin(), places.end(), [](const auto& a, const auto& b) { return a.player < b.player; });
  std::map<int64_t, uint64_t> teams;
  for (const auto& place : places) teams.try_emplace(place.team, place.player);
  std::string text = std::to_string(ranking.weight);
  for (const auto& place : places)
    text += "|" + CalledOf(place.player) + ":" + std::to_string(place.score) + ":" +
            CalledOf(teams[place.team]);
  return text;
}

struct Placed {
  std::string player;
  int64_t score = 0;
  std::string team;
};
// False: not one of ours.
bool ReadWritten(const std::string& text, int& weight, std::vector<Placed>& places) {
  size_t at = text.find('|');
  weight = std::atoi(text.substr(0, at).c_str());
  places.clear();
  while (at != std::string::npos) {
    const size_t next = text.find('|', at + 1);
    const std::string one = text.substr(at + 1, next == std::string::npos ? next : next - at - 1);
    const size_t first = one.find(':'), second = one.find(':', first + 1);
    if (first == std::string::npos || second == std::string::npos) return false;
    places.push_back({one.substr(0, first), std::strtoll(one.c_str() + first + 1, nullptr, 10),
                      one.substr(second + 1)});
    at = next;
  }
  return weight > 0 && weight <= 100 && !places.empty();
}

Level LevelIn(const json& fields, const std::string& mode) {
  Level level;
  const json& at = MapOf(fields, mode);
  if (at.empty()) return level;
  level.skill = {DoubleOf(at, "mu"), DoubleOf(at, "sigma")};
  level.games = NumberOf(at, "games");
  return level;
}
PlayerLevels LevelsIn(const json& fields) {
  PlayerLevels levels;
  for (int mode = kModeFirst; mode <= kModeLast; ++mode)
    if (const Level level = LevelIn(fields, ModeName(mode)); level.games) levels[mode] = level;
  return levels;
}

struct Job {
  std::vector<uint64_t> players;  // to read
  Levels::ReadTold read;
  uint64_t race = 0;              // to enter
  int mode = 0;
  bool host = false;
  Levels::EnterTold entered;
  Clock::time_point since = Clock::now();
};

// A championship seen to its end here: its report to send, then its result to count.
struct Ended {
  std::string race, report;
  std::set<std::string> waited;
  bool sent = false;
  double wait = 0;
  Clock::time_point again{};
};

}  // namespace

struct Levels::Inside {
  explicit Inside(LevelsSetup s) : setup(std::move(s)), store(setup.server) {}

  const LevelsSetup setup;
  Store store;
  mutable std::mutex mutex;  // the rest
  std::condition_variable changed;
  bool stopping = false, running = true;
  std::string number, proof;
  uint64_t bits = 0;
  Clock::time_point proof_since;
  bool renewing = false;
  uint32_t account = 0;  // another number each time the account is another one
  std::deque<Job> jobs;
  std::deque<Ended> ended;
  std::map<uint64_t, PlayerLevels> known;

  using Lock = std::unique_lock<std::mutex>;

  // The thread's own, without the lock.
  struct Me {
    uint32_t account = 0;
    std::string player, bad;  // the name of the document; the proof the server no longer took
  };

  void Say(const std::string& line, bool error = false) const {
    if (setup.log) setup.log("levels: " + line, error);
  }
  auto Span(double seconds) const {
    return std::chrono::duration_cast<Clock::duration>(Seconds(seconds / setup.haste));
  }
  double Age(Clock::time_point since) const {
    return Seconds(Clock::now() - since).count() * setup.haste;
  }
  bool Gone(const Me& me) const { return stopping || account != me.account || number.empty(); }  // locked
  // False: no use going on.
  bool Rest(const Me& me, double seconds) {
    Lock lock(mutex);
    changed.wait_for(lock, Span(seconds), [&] { return Gone(me); });
    return !Gone(me);
  }

  // A proof still good, another than the one refused. False: none came in time.
  bool Proof(Me& me, std::string& with, bool wait = true) {
    Lock lock(mutex);
    const Clock::time_point until = Clock::now() + Span(wait ? kProofWait : 0);
    for (;;) {
      if (account != me.account || number.empty()) return false;
      if (!proof.empty() && proof != me.bad && Age(proof_since) < kProofRenewed) {
        with = proof;
        return true;
      }
      if (stopping || Clock::now() >= until) {
        renewing = false;
        return false;
      }
      if (!renewing) {
        renewing = true;
        lock.unlock();
        if (setup.renew) setup.renew();
        lock.lock();
        continue;
      }
      changed.wait_until(lock, until);
    }
  }

  // `ask` with a good proof, and once more with a newer one when the server wants it.
  template <typename Ask>
  StoreResult With(Me& me, Ask ask, bool wait = true) {
    StoreResult result = StoreResult::kProof;
    for (int i = 0; i < 2; ++i) {
      std::string with;
      if (!Proof(me, with, wait)) return StoreResult::kUnreachable;
      result = ask(with);
      if (result != StoreResult::kProof) return result;
      me.bad = with;
    }
    return result;
  }

  // --- A championship's result ---------------------------------------------------------------------

  enum class Count { kDone, kNoReport, kWaiting, kFailed };

  // The report most PCs sent; as many for several: the host's, or else the first player's by number.
  static std::string Agreed(const json& said, const json& who, size_t& agreed, size_t& others) {
    std::map<std::string, std::vector<std::string>> by_report;
    for (const auto& [player, one] : said.items())
      by_report[TextOf({{"v", one}}, "v")].push_back(player);
    std::string best;
    agreed = others = 0;
    bool best_host = false;
    std::string best_first;
    for (auto& [report, players] : by_report) {
      const bool host = std::any_of(players.begin(), players.end(), [&](const std::string& player) {
        return YesOf(MapOf(who, player), "host");
      });
      const std::string first = *std::min_element(players.begin(), players.end());
      others += players.size();
      if (players.size() > agreed ||
          (players.size() == agreed && (host > best_host || (host == best_host && first < best_first)))) {
        agreed = players.size();
        best = report;
        best_host = host;
        best_first = first;
      }
    }
    others -= agreed;
    return best;
  }

  // Counts that championship in this player's level, or takes it off their list when it has no result for
  // them. `mine`: the player's document as read; read again before the next one.
  Count CountRace(Me& me, const std::string& race, const StoreDocument& mine,
                  const std::set<std::string>* waited, StoreResult& failed) {
    std::vector<StoreDocument> read;
    failed = With(me, [&](const std::string& with) { return store.GetAll({"races/" + race}, with, read); });
    if (failed != StoreResult::kDone) return Count::kFailed;
    const json& fields = read.front().fields;
    const json &who = MapOf(fields, "who"), &said = MapOf(fields, "said");
    const int64_t now = int64_t(GetTickCount64()) + store.clock();
    const std::string mode = TextOf(fields, "mode");

    std::vector<std::string> open = TextsOf(mine.fields, "open");
    std::erase(open, race);
    json write = {{"open", StoreTexts(open)}};
    std::vector<std::string> mask = {"open"};
    std::string line;
    Level counted;
    if (!read.front().there) {
      line = "a championship that is no more: not counted";
    } else if (said.empty()) {
      if (now - DateOf(fields, "at") <= kNoResult) return Count::kNoReport;
      line = "a championship nobody saw the end of: not counted";
    } else {
      const bool all = said.size() >= who.size() ||
                       (waited && std::all_of(waited->begin(), waited->end(), [&](const std::string& one) {
                          return said.contains(one) || !who.contains(one);
                        }));
      // By the server's own clock on both sides.
      if (!all && double(now - DateOf(fields, "ended")) * setup.haste < kReportsWait * 1000)
        return Count::kWaiting;
      size_t agreed, others;
      const std::string report = Agreed(said, who, agreed, others);
      int weight = 0;
      std::vector<Placed> places;
      const bool good = ReadWritten(report, weight, places) && ModeOf(mode);
      const std::string votes = std::to_string(agreed) + " of " + std::to_string(agreed + others) +
                                " reports agree, " + std::to_string(who.size()) + " registered";
      if (!good || std::none_of(places.begin(), places.end(),
                                [&](const auto& place) { return place.player == me.player; })) {
        // Registered, but not in the race: the host's PC went without this one.
        line = "a championship without this player in its result: not counted, " + votes;
      } else {
        const Level old = LevelIn(mine.fields, mode);
        std::vector<SkillTeam> teams;
        std::vector<std::string> names;
        size_t my_team = 0, my_place = 0, strangers = 0;
        for (const auto& place : places) {
          size_t i = size_t(std::find(names.begin(), names.end(), place.team) - names.begin());
          if (i == names.size()) {
            names.push_back(place.team);
            teams.emplace_back();
          }
          // The others at the level they registered with, this player at theirs of today.
          Skill skill = old.skill;
          if (place.player != me.player) {
            const json& at = MapOf(who, place.player);
            strangers += at.empty();
            skill = at.empty() ? Skill{} : Skill{DoubleOf(at, "mu"), DoubleOf(at, "sigma")};
            if (!(skill.sigma > 0)) skill = {};
          } else {
            my_team = i;
            my_place = teams[i].players.size();
          }
          // In teams, 1 for each player of the winning one: above 0 for it alone.
          teams[i].score += place.score;
          teams[i].players.push_back(skill);
        }
        const Skill now_is = Rated(teams, weight / 100.0)[my_team][my_place];
        counted = {now_is, old.games + 1};
        write[mode] = StoreMap({{"mu", StoreDouble(now_is.mu)},
                                {"sigma", StoreDouble(now_is.sigma)},
                                {"games", StoreNumber(old.games + 1)}});
        mask.push_back(mode);
        size_t before = 0;
        for (const SkillTeam& team : teams) before += team.score > teams[my_team].score;
        char text[240];
        std::snprintf(text, sizeof(text),
                      "discipline %s, championship %lld: place %zu of %zu %s, level %d -> %d (mu %.3f -> "
                      "%.3f, sigma %.3f -> %.3f), %s",
                      mode.c_str(), static_cast<long long>(old.games + 1), before + 1, teams.size(),
                      teams.size() == places.size() ? "players" : "teams",
                      old.games ? LevelOf(old.skill) : 0, LevelOf(now_is), old.skill.mu, now_is.mu,
                      old.skill.sigma, now_is.sigma, votes.c_str());
        line = text;
        if (others) Say("FAULT: the PCs do not agree on a championship's result, " + votes, true);
        if (strangers)
          Say("FAULT: " + std::to_string(strangers) + " in a championship's result were not registered", true);
      }
    }
    failed = With(me, [&](const std::string& with) {
      return store.Commit({store.Change("levels/" + me.player, write, &mask, {}, -1, mine.version)}, with);
    });
    if (failed != StoreResult::kDone) return Count::kFailed;
    Say(line);
    if (counted.games && setup.mine) {
      PlayerLevels levels = LevelsIn(mine.fields);
      levels[ModeOf(mode)] = counted;
      setup.mine(levels);
    }
    return Count::kDone;
  }

  // Seen to its end on this PC: whose reports are to come.
  std::optional<std::set<std::string>> Waited(const std::string& race) const {
    std::lock_guard lock(mutex);
    for (const Ended& one : ended)
      if (one.race == race) return one.waited;
    return {};
  }

  // This player's own document, with every championship that has ended counted.
  StoreResult Own(Me& me, StoreDocument& mine) {
    std::set<std::string> left;  // nothing to count yet
    int tries = 0;
    const std::string document = "levels/" + me.player;
    for (;;) {
      std::vector<StoreDocument> read;
      const StoreResult result =
          With(me, [&](const std::string& with) { return store.GetAll({document}, with, read); });
      if (result != StoreResult::kDone) return result;
      mine = std::move(read.front());
      std::string race;
      for (const std::string& one : TextsOf(mine.fields, "open"))
        if (!left.contains(one)) {
          race = one;
          break;
        }
      if (race.empty()) {
        if (setup.mine) setup.mine(LevelsIn(mine.fields));
        return StoreResult::kDone;
      }
      Count count;
      StoreResult failed = StoreResult::kDone;
      const std::optional<std::set<std::string>> waited = Waited(race);
      while ((count = CountRace(me, race, mine, waited ? &*waited : nullptr, failed)) == Count::kWaiting)
        if (!Rest(me, kReportsAsked)) return StoreResult::kUnreachable;
      if (count == Count::kNoReport) left.insert(race);
      if (count == Count::kFailed) {
        // Changed by another PC with the same account: read again.
        if (failed == StoreResult::kConflict && ++tries < kTriesMost) continue;
        if (failed == StoreResult::kUnreachable || failed == StoreResult::kProof) return failed;
        Say(std::string("FAULT: a championship not counted: ") + NameOf(failed), true);
        left.insert(race);
        tries = 0;
      }
    }
  }

  // --- The questions -------------------------------------------------------------------------------

  void Read(Me& me, const Job& job) {
    std::map<uint64_t, PlayerLevels> levels;
    StoreResult result = StoreResult::kDone;
    std::vector<uint64_t> others;
    std::vector<std::string> documents;
    for (const uint64_t player : job.players) {
      if (CalledOf(player) == me.player) {
        // A report of this PC's not sent yet is part of it.
        SendReports(me, false);
        StoreDocument mine;
        result = Own(me, mine);
        if (result != StoreResult::kDone) break;
        levels[player] = LevelsIn(mine.fields);
      } else {
        others.push_back(player);
        documents.push_back("levels/" + CalledOf(player));
      }
    }
    if (result == StoreResult::kDone && !documents.empty()) {
      std::vector<StoreDocument> read;
      result = With(me, [&](const std::string& with) { return store.GetAll(documents, with, read); });
      if (result == StoreResult::kDone)
        for (size_t i = 0; i < others.size(); ++i) levels[others[i]] = LevelsIn(read[i].fields);
    }
    if (result == StoreResult::kDone) {
      std::lock_guard lock(mutex);
      if (account == me.account)
        for (const auto& [player, one] : levels) known[player & kBits] = one;
    } else {
      levels.clear();
      Trouble("not read", result);
    }
    if (job.read) job.read(result, levels);
  }

  void Trouble(const std::string& what, StoreResult result) const {
    Say(what + ": " + NameOf(result) + " (" + store.Last() + ")" +
            (result == StoreResult::kRefused ? ", are the server's rules published?" : ""),
        true);
  }

  StoreResult EnterRace(Me& me, const Job& job) {
    const std::string document = "levels/" + me.player, race = RaceName(job.race);
    double wait = 0.1;
    for (;;) {
      StoreDocument mine;
      std::vector<StoreDocument> read;
      StoreResult result =
          With(me, [&](const std::string& with) { return store.GetAll({document}, with, read); });
      if (result == StoreResult::kDone) {
        mine = std::move(read.front());
        std::vector<std::string> open = TextsOf(mine.fields, "open");
        // The answer of a try before was lost, not its write.
        if (std::find(open.begin(), open.end(), race) != open.end()) return StoreResult::kDone;
        open.push_back(race);
        const Skill skill = LevelIn(mine.fields, ModeName(job.mode)).skill;
        const std::vector<std::string> open_only = {"open"}, entry = {"mode", "who." + me.player};
        const std::vector<json> writes = {
            store.Change("races/" + race,
                         {{"mode", StoreText(ModeName(job.mode))},
                          {"who", StoreMap({{me.player, StoreMap({{"mu", StoreDouble(skill.mu)},
                                                                  {"sigma", StoreDouble(skill.sigma)},
                                                                  {"host", StoreYes(job.host)}})}})}},
                         &entry, {"at"}, -1),
            store.Change(document, {{"open", StoreTexts(open)}}, &open_only, {}, mine.there ? 1 : 0,
                         mine.version)};
        result = With(me, [&](const std::string& with) { return store.Commit(writes, with); });
        if (result == StoreResult::kDone) return result;
      }
      // The others register at the same moment, in the same document.
      if (result != StoreResult::kConflict && result != StoreResult::kUnreachable) return result;
      if (Age(job.since) + wait > kEnterWait || !Rest(me, wait)) return result;
      wait *= kWaitFactor;
    }
  }

  uint64_t CurrentBits(const Me& me) const { return std::strtoull(me.player.c_str() + 1, nullptr, 16); }

  void Enter(Me& me, const Job& job) {
    StoreResult result = EnterRace(me, job);
    char text[80];
    std::snprintf(text, sizeof(text), "registered in a championship, discipline m%d, in %.1f s", job.mode,
                  Age(job.since));
    std::vector<uint64_t> registered;
    // Who is in it: the host's PC sends the others away from the race by this list (sub_82661B00). Not
    // known: not registered, never a list without them.
    if (result == StoreResult::kDone && job.host) {
      const Clock::time_point since = Clock::now();
      double wait = 0.1;
      for (;;) {
        std::vector<StoreDocument> read;
        result = With(me, [&](const std::string& with) {
          return store.GetAll({"races/" + RaceName(job.race)}, with, read);
        });
        if (result == StoreResult::kDone) {
          for (const auto& [player, one] : MapOf(read.front().fields, "who").items())
            registered.push_back(std::strtoull(player.c_str() + 1, nullptr, 16));
          break;
        }
        if (result != StoreResult::kUnreachable || Age(since) + wait > kEnterWait || !Rest(me, wait)) break;
        wait *= kWaitFactor;
      }
    } else if (result == StoreResult::kDone) {
      registered.push_back(CurrentBits(me));
    }
    if (result == StoreResult::kDone) {
      Say(text + (job.host ? ", the host, " + std::to_string(registered.size()) + " in it" : std::string()));
    } else {
      Trouble("not registered in a championship", result);
    }
    if (job.entered) job.entered(result, registered);
  }

  // The reports still to send, those due or all of them. Kept until the server has them.
  void SendReports(Me& me, bool due_only) {
    for (size_t i = 0;; ++i) {
      Ended one;
      {
        std::lock_guard lock(mutex);
        if (account != me.account || i >= ended.size()) return;
        one = ended[i];
      }
      if (one.sent || (due_only && Clock::now() < one.again)) continue;
      const std::vector<std::string> mask = {"said." + me.player};
      const StoreResult result = With(
          me,
          [&](const std::string& with) {
            return store.Write("races/" + one.race, with,
                               {{"said", StoreMap({{me.player, StoreText(one.report)}})}}, &mask, {"ended"},
                               1);
          },
          !Stopping());
      const bool later = result == StoreResult::kUnreachable || result == StoreResult::kConflict ||
                         result == StoreResult::kQuota || result == StoreResult::kProof;
      if (result == StoreResult::kDone) Say("a championship's result sent");
      else if (result == StoreResult::kRefused)
        Say("a championship's result not taken: sent before, or this player was not registered", true);
      else if (!one.wait || !later) Trouble("a championship's result not sent", result);
      std::lock_guard lock(mutex);
      if (account != me.account) return;
      for (Ended& kept : ended) {
        if (kept.race != one.race) continue;
        // Refused: it is there already (the answer of a try before was lost), or this player was never
        // registered. The result is still counted.
        kept.sent = !later;
        kept.wait = kept.sent ? 0 : kept.wait ? std::min(kept.wait * kWaitFactor, kLongestWait) : kFirstWait;
        kept.again = Clock::now() + Span(kept.wait);
      }
    }
  }
  bool Stopping() const {
    std::lock_guard lock(mutex);
    return stopping;
  }

  // The first championship whose report is sent and whose turn has come: counted, or later.
  void CountEnded(Me& me) {
    Ended one;
    {
      std::lock_guard lock(mutex);
      const auto at = std::find_if(ended.begin(), ended.end(), [](const Ended& e) {
        return e.sent && Clock::now() >= e.again;
      });
      if (at == ended.end()) return;
      one = *at;
    }
    std::vector<StoreDocument> read;
    StoreResult failed = With(
        me, [&](const std::string& with) { return store.GetAll({"levels/" + me.player}, with, read); });
    Count count = Count::kFailed;
    if (failed == StoreResult::kDone) {
      const std::vector<std::string> open = TextsOf(read.front().fields, "open");
      // Counted already: this player's level was read meanwhile.
      count = std::find(open.begin(), open.end(), one.race) == open.end()
                  ? Count::kDone
                  : CountRace(me, one.race, read.front(), &one.waited, failed);
    }
    const bool over = count == Count::kDone || count == Count::kNoReport ||
                      (count == Count::kFailed && failed == StoreResult::kRefused);
    if (count == Count::kFailed && (over || !one.wait)) Trouble("a championship not counted", failed);
    std::lock_guard lock(mutex);
    if (account != me.account) return;
    if (over) {
      std::erase_if(ended, [&](const Ended& kept) { return kept.race == one.race; });
      return;
    }
    for (Ended& kept : ended) {
      if (kept.race != one.race) continue;
      const bool soon = count == Count::kWaiting || failed == StoreResult::kConflict;
      kept.wait = soon ? 0 : kept.wait ? std::min(kept.wait * kWaitFactor, kLongestWait) : kFirstWait;
      kept.again = Clock::now() + Span(soon ? kReportsAsked : kept.wait);
    }
  }

  void Work() {
    Me me;
    Lock lock(mutex);
    while (!stopping) {
      if (me.account != account) me = {account, number.empty() ? "" : CalledOf(bits), {}};
      if (!jobs.empty()) {
        const Job job = std::move(jobs.front());
        jobs.pop_front();
        lock.unlock();
        if (me.player.empty()) {
          if (job.read) job.read(StoreResult::kUnreachable, {});
          if (job.entered) job.entered(StoreResult::kUnreachable, {});
        } else if (job.race) {
          Enter(me, job);
        } else {
          Read(me, job);
        }
        lock.lock();
        continue;
      }
      if (ended.empty() || me.player.empty()) {
        changed.wait(lock);
        continue;
      }
      Clock::time_point due = ended.front().again;
      for (const Ended& one : ended) due = std::min(due, one.again);
      if (Clock::now() < due) {
        changed.wait_until(lock, due);
        continue;
      }
      lock.unlock();
      SendReports(me, true);
      CountEnded(me);
      lock.lock();
    }
    // The other PCs need this one's word; its own level can wait for the next time.
    const bool owed = std::any_of(ended.begin(), ended.end(), [](const Ended& one) { return !one.sent; });
    std::deque<Job> unanswered = std::exchange(jobs, {});
    lock.unlock();
    for (const Job& job : unanswered) {
      if (job.read) job.read(StoreResult::kUnreachable, {});
      if (job.entered) job.entered(StoreResult::kUnreachable, {});
    }
    if (owed && me.account == account) SendReports(me, false);
    lock.lock();
    running = false;
    changed.notify_all();
  }
};

Levels::Levels(LevelsSetup setup) : in_(std::make_shared<Inside>(std::move(setup))) {
  // The thread keeps it alive: a server that does not answer does not keep the program.
  std::thread([in = in_] { in->Work(); }).detach();
}

Levels::~Levels() {
  Inside::Lock lock(in_->mutex);
  in_->stopping = true;
  in_->changed.notify_all();
  if (in_->changed.wait_for(lock, kGoodbye, [&] { return !in_->running; })) return;
  in_->store.Stop();
  in_->changed.wait_for(lock, kGoodbye, [&] { return !in_->running; });
}

void Levels::SetAccount(const std::string& number, const std::string& proof) {
  std::deque<Job> unanswered;
  {
    std::lock_guard lock(in_->mutex);
    Inside& in = *in_;
    if (in.number != number) {
      ++in.account;
      in.number = number;
      in.bits = PlayerBits(number);
      unanswered = std::exchange(in.jobs, {});
      in.ended.clear();
      in.known.clear();
      // The leaderboards show a level as soon as it is counted. What ended while this PC was off, or before
      // they were served, is counted now rather than at the next visit to the ranked races.
      if (in.setup.mine && !number.empty()) {
        Job job;
        job.players = {in.bits};
        in.jobs.push_back(std::move(job));
      }
    }
    in.proof = proof;
    in.proof_since = Clock::now();
    in.renewing = false;
    in.changed.notify_all();
  }
  for (const Job& job : unanswered) {
    if (job.read) job.read(StoreResult::kUnreachable, {});
    if (job.entered) job.entered(StoreResult::kUnreachable, {});
  }
}

void Levels::Read(std::vector<uint64_t> players, ReadTold told) {
  std::lock_guard lock(in_->mutex);
  Job job;
  job.players = std::move(players);
  job.read = std::move(told);
  in_->jobs.push_back(std::move(job));
  in_->changed.notify_all();
}

void Levels::Enter(uint64_t race, int mode, bool host, EnterTold told) {
  std::lock_guard lock(in_->mutex);
  Job job;
  job.race = race;
  job.mode = mode;
  job.host = host;
  job.entered = std::move(told);
  in_->jobs.push_back(std::move(job));
  in_->changed.notify_all();
}

void Levels::End(uint64_t race, Ranking ranking, std::vector<uint64_t> waited) {
  std::lock_guard lock(in_->mutex);
  Ended one;
  one.race = RaceName(race);
  one.report = Written(ranking);
  for (const uint64_t player : waited) one.waited.insert(CalledOf(player));
  for (const Ranking::Place& place : ranking.places) in_->known.erase(place.player & kBits);
  in_->ended.push_back(std::move(one));
  in_->changed.notify_all();
}

bool Levels::Known(uint64_t player, PlayerLevels& levels) const {
  std::lock_guard lock(in_->mutex);
  const auto at = in_->known.find(player & kBits);
  if (at == in_->known.end()) return false;
  levels = at->second;
  return true;
}

void Levels::Forget() {
  std::lock_guard lock(in_->mutex);
  in_->known.clear();
}

std::string CalledOf(uint64_t player) {
  char text[16];
  std::snprintf(text, sizeof(text), "p%012llx",
                static_cast<unsigned long long>(player & kBits));
  return text;
}

uint64_t PlayerBits(const std::string& number) {
  uint8_t digest[32] = {};
  if (BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0,
                 reinterpret_cast<PUCHAR>(const_cast<char*>(number.data())), ULONG(number.size()), digest,
                 sizeof(digest)) != 0)
    return 0;
  uint64_t bits = 0;
  for (int i = 0; i < 6; ++i) bits = bits << 8 | digest[i];
  return bits;
}

StoreResult ForgetLevels(const StoreServer& server, const std::string& number, const std::string& proof) {
  Store store(server);
  const StoreResult result = store.Delete("levels/" + CalledOf(PlayerBits(number)), proof);
  return result == StoreResult::kMissing ? StoreResult::kDone : result;
}

}  // namespace pgr4::online
