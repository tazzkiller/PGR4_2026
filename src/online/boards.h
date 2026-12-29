// The leaderboards (28/12/2026, docs/plan_en_ligne.md, step 8), which Xbox LIVE kept for the game. In the
// account's own Firebase project (firestore.h); who may read or write what is config/firestore.rules'
// business:
//
//   boards/<number>/scores/<player>  { note, name, what, at }: a player's best on a leaderboard of the game's;
//                                    what: its columns, "3|61250|..."
//   boards/m3 to m7/scores/<player>  { note, name, at }: a player's level in a ranked discipline (levels.h)
//   boards/<number>/ghosts/<player>  { note, file, at }: how they drove it, the game's own file, one each and
//                                    only for the best (kGhostRanks)
//
// A result counts when the account was online as it was made (Tazz, 28/12/2026). One the server could not
// take then is kept on this PC, the best on each leaderboard, and sent as soon as it can, by the account
// that made it alone. On a thread of its own: nothing here makes the game wait.
#pragma once

#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "firestore.h"
#include "levels.h"

namespace pgr4::online {

// The game's own leaderboards by their number (its definition, default.xex, section XLAST: 927 of them).
// Not served, as no screen of the game reads them: 1 (every player's statistics), 766 to 790 (those of each
// country), 791 to 793 (the events two play together), 795 (Geometry Wars). 794 is the tournaments', later.
enum class BoardKind {
  kNone,
  kTimeAttack,  // 2 to 596, 796 to 907
  kEvent,       // the arcade's and the world challenge's: 597 to 716, 908 to 927
  kTestPoints,  // the test track's speed and drift: 717 to 730
  kTestTime,    // its timed tracks: 731 to 765
  kRanked,      // 0xFFFF0003 to 0xFFFF0007: the ranked disciplines' levels
};
BoardKind KindOf(uint32_t board);

// Its columns, numbered from 1 on, each with the game's number for what it holds (whose first digit says
// how large: 1, 32 bits; 2, 64 bits). Without the nationality and the gender: always 0 here.
const std::vector<uint32_t>& ColumnsOf(BoardKind kind);
constexpr uint32_t kColumnNationality = 0x1000000E, kColumnGender = 0x1000000F;

struct BoardResult {
  int64_t note = 0;           // what the leaderboard is sorted by, the greatest first
  std::vector<int64_t> what;  // its columns; the ranked ones have none
};
// A ranked leaderboard's note is a level's own number (skill.h), mu less three sigma, in millionths.
int64_t NoteOf(const Skill& skill);
int LevelOfNote(int64_t note);
// Whether the note is the one the game makes of that result (sub_825477C8, sub_825359C8, sub_825451A0,
// sub_82546030, sub_82546BE8). The rules want the same. A sixth, sub_8254CD30, is the online medal pursuit's
// (mode 7): no menu leads there (Party\PartyMenu.lua has it, and does not list it).
bool Fits(BoardKind kind, const BoardResult& result);

struct BoardRow {
  uint64_t player = 0;  // PlayerBits
  std::string name;
  int64_t rank = 0;  // one more than those with a better note: equals have the same
  BoardResult result;
};
struct BoardPage {
  int64_t total = 0;  // on the whole leaderboard; the friends' view: in it
  std::vector<BoardRow> rows;
};
enum class BoardView { kThese, kBest, kAround };

struct BoardsSetup {
  StoreServer server;
  // The account's (account.h): the results kept, online_results.json, and the ghosts, online_ghosts\.
  std::filesystem::path folder;
  std::function<void()> renew;   // a newer proof is wanted: Boards::SetAccount comes
  // Never a nickname, a number or a proof.
  std::function<void(const std::string& line, bool error)> log;
  double haste = 1;  // a trial's: every wait this many times shorter
};

// As the game has it: it only sends a ghost of a rank from 1 to 100 (sub_82533030), and takes none larger than
// its room for one (sub_8263DD00, sub_825ED890).
constexpr int64_t kGhostRanks = 100;
constexpr size_t kGhostMost = 0x80000;

class Boards {
 public:
  explicit Boards(BoardsSetup setup);
  ~Boards();  // at once, or nearly: what was not sent is kept

  // The account as its server just confirmed it (link.h); no number: none any more.
  void SetAccount(const std::string& number, const std::string& name, const std::string& proof);

  // This player's, made while they were online. Only a better one than theirs there is written.
  void Result(uint32_t board, BoardResult result);
  // How they drove that result, said after it. Sent after it too, only as long as it is their best there and
  // among the first kGhostRanks; kept on this PC until then as the results are.
  void Ghost(uint32_t board, int64_t note, std::string file);
  // This player's levels: always as they are, better or not.
  void SetLevels(const PlayerLevels& levels);
  // Their note there, as last read or written; 0: not known, or none.
  int64_t Known(uint32_t board) const;

  // A page: of these players, of the best, of those around this one (none when they have no result there).
  // `wanted`: false once nobody waits for it any more, asked from the thread: answered without asking the
  // server then. Answered once, from the thread, which must not wait; nothing after the end of ~Boards.
  using ReadTold = std::function<void(StoreResult result, const BoardPage& page)>;
  void Read(uint32_t board, BoardView view, std::vector<uint64_t> players, int most,
            std::function<bool()> wanted, ReadTold told);
  // That player's ghost there, answered in the same way; kMissing: none.
  using GhostTold = std::function<void(StoreResult result, const std::string& file)>;
  void ReadGhost(uint32_t board, uint64_t player, std::function<bool()> wanted, GhostTold told);

 private:
  struct Inside;
  std::shared_ptr<Inside> in_;
};

// The results and ghosts of an account about to be deleted: there, and those kept on this PC. For a thread that may
// wait; again after a failure.
StoreResult ForgetBoards(const StoreServer& server, const std::filesystem::path& folder,
                         const std::string& number, const std::string& proof);

}  // namespace pgr4::online
