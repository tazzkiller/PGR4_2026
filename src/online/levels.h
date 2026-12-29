// The players' levels in the ranked matches (27/12/2026, docs/plan_en_ligne.md, step 7), which Xbox LIVE
// kept and worked out for the game. In the account's own Firebase project (firestore.h); who may read or
// write what is config/firestore.rules' business:
//
//   levels/<player>  { open, m3 to m7 }: the championships entered and not counted yet; by discipline,
//                    { mu, sigma, games }, from the first result on
//   races/<number>   { mode, at, who, said, ended }: a championship; each registered player with their
//                    level then, and each one's report of the result
//
// Every PC registers its player before the first event and reports the ranking at the end; the report the
// most PCs agree on counts. Each works out its own player's new level only. One who left is still
// registered: counted the next time their own level is read. On a thread of its own: nothing here makes
// the game wait.
#pragma once

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "firestore.h"
#include "skill.h"

namespace pgr4::online {

// The five ranked disciplines by the game's own number, its context 0x800B: solo event, solo
// championship, team event, team championship, simulation.
constexpr int kModeFirst = 3, kModeLast = 7;

// A player's number in the game: 48 bits made from the account's, always the same; and what their
// documents are called by it.
uint64_t PlayerBits(const std::string& number);
std::string CalledOf(uint64_t player);

struct Level {
  Skill skill;
  int64_t games = 0;  // counted; 0: no level yet
};
using PlayerLevels = std::map<int, Level>;  // by discipline, those with a result only

// How a championship ended, as the game gives it for its leaderboard.
struct Ranking {
  struct Place {
    uint64_t player = 0;
    int64_t score = 0;  // the greater the better; in teams, 1 for each player of the winning one
    int64_t team = 0;  // each their own when there are none
  };
  int weight = 0;  // in 100
  std::vector<Place> places;
};

struct LevelsSetup {
  StoreServer server;
  std::function<void()> renew;  // a newer proof is wanted: Levels::SetAccount comes
  // Never a nickname, a number or a proof.
  std::function<void(const std::string& line, bool error)> log;
  // This player's own as they are now, each time they were read or changed: for the leaderboards.
  std::function<void(const PlayerLevels& levels)> mine;
  double haste = 1;  // a trial's: every wait this many times shorter
};

class Levels {
 public:
  explicit Levels(LevelsSetup setup);
  ~Levels();  // a report not sent yet is sent first: a few seconds at most

  // The account as its server just confirmed it (link.h); no number: none any more.
  void SetAccount(const std::string& number, const std::string& proof);

  // Each is answered once, from the thread, which must not wait; nothing after the end of ~Levels.
  using EnterTold = std::function<void(StoreResult result, const std::vector<uint64_t>& registered)>;
  using ReadTold = std::function<void(StoreResult result, const std::map<uint64_t, PlayerLevels>& levels)>;
  // This player's own is up to date: championships that ended meanwhile are counted first.
  void Read(std::vector<uint64_t> players, ReadTold told);
  // Registers this player in the championship with that number, at the level they have. The host, which the
  // game makes the last, is told who is in it then; the others, only that they are.
  void Enter(uint64_t race, int mode, bool host, EnterTold told);
  // Its end, seen from this PC. `waited`: whose reports are still to come, from PCs still there.
  void End(uint64_t race, Ranking ranking, std::vector<uint64_t> waited);

  // What was last read of that player; false: nothing yet, or they have raced since.
  bool Known(uint64_t player, PlayerLevels& levels) const;
  void Forget();  // all that Known has

 private:
  struct Inside;
  std::shared_ptr<Inside> in_;
};

// The levels of an account about to be deleted. For a thread that may wait.
StoreResult ForgetLevels(const StoreServer& server, const std::string& number, const std::string& proof);

}  // namespace pgr4::online
