// boards.h.
#include "boards.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <deque>
#include <map>
#include <mutex>
#include <set>
#include <thread>
#include <tuple>
#include <utility>

namespace pgr4::online {

namespace {

using nlohmann::json;
using Clock = std::chrono::steady_clock;
using Seconds = std::chrono::duration<double>;

constexpr wchar_t kFile[] = L"online_results.json";
constexpr wchar_t kNewFile[] = L"online_results.new";
constexpr wchar_t kGhosts[] = L"online_ghosts", kNewGhost[] = L"new";

constexpr double kPageGood = 300;  // a page read is shown again this long
constexpr size_t kPagesMost = 32;
constexpr size_t kAskersMost = 8;  // asking at once for the friends' ranks
constexpr size_t kReadAtOnce = 100;
constexpr double kProofWait = 15;
constexpr double kProofGood = 3600, kProofRenewed = kProofGood - 300;
// After a failure, as friends.cpp's.
constexpr double kFirstWait = 1, kWaitFactor = 1.5, kLongestWait = 60;
constexpr double kClosedWait = 600;  // the server takes no ghost: its rules are not published yet
constexpr auto kGoodbye = std::chrono::seconds(2);

constexpr int64_t kNoteOfNoTime = 0x7FFFFFFFFFFFFFFF;  // what the game takes a time from
constexpr int64_t kMedalMost = 4;  // steel, bronze, silver, gold, platinum
constexpr uint32_t kVehicle = 0x10000009, kResult = 0x1000000A, kDate = 0x2000000B, kMedal = 0x10000007;
constexpr uint32_t kGear = 0x10000012, kEnvironment = 0x10000010, kSurface = 0x10000011;

std::string NumberName(uint32_t board) {
  return KindOf(board) == BoardKind::kRanked ? "m" + std::to_string(board & 0xF) : std::to_string(board);
}
std::string ScoresOf(uint32_t board) { return "boards/" + NumberName(board) + "/scores"; }
std::string RowName(uint32_t board, const std::string& player) { return ScoresOf(board) + "/" + player; }
std::string GhostName(uint32_t board, const std::string& player) {
  return "boards/" + NumberName(board) + "/ghosts/" + player;
}
uint64_t BitsIn(const std::string& document) {
  return std::strtoull(document.c_str() + document.rfind('/') + 2, nullptr, 16);
}

std::string Packed(const std::vector<int64_t>& what) {
  std::string text;
  for (const int64_t one : what) text += (text.empty() ? "" : "|") + std::to_string(one);
  return text;
}
bool Unpacked(const std::string& text, size_t count, std::vector<int64_t>& what) {
  what.clear();
  if (text.empty()) return count == 0;
  for (const char* at = text.c_str();;) {
    char* end = nullptr;
    what.push_back(std::strtoll(at, &end, 10));
    if (end == at) return false;
    if (!*end) return what.size() == count;
    if (*end != '|') return false;
    at = end + 1;
  }
}

// False: not a row of ours.
bool RowIn(uint32_t board, const std::string& document, const json& fields, BoardRow& row) {
  row.player = BitsIn(document);
  row.name = TextOf(fields, "name");
  row.result.note = NumberOf(fields, "note");
  return !row.name.empty() &&
         Unpacked(TextOf(fields, "what"), ColumnsOf(KindOf(board)).size(), row.result.what);
}

// The results kept, by player and leaderboard.
using KeptBoards = std::map<uint32_t, BoardResult>;
using KeptAll = std::map<std::string, KeptBoards>;

// 0, or Windows's error.
DWORD ReadKept(const std::filesystem::path& folder, KeptAll& kept) {
  const HANDLE file = CreateFileW((folder / kFile).c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE,
                                  nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (file == INVALID_HANDLE_VALUE) {
    const DWORD error = GetLastError();
    return error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND ? 0 : error;
  }
  std::string text;
  LARGE_INTEGER size = {};
  DWORD read = 0, error = 0;
  if (!GetFileSizeEx(file, &size)) error = GetLastError();
  if (!error && size.QuadPart > (4 << 20)) error = ERROR_INVALID_DATA;
  if (!error) {
    text.resize(size_t(size.QuadPart));
    if (!ReadFile(file, text.data(), DWORD(text.size()), &read, nullptr)) error = GetLastError();
    text.resize(read);
  }
  CloseHandle(file);
  if (error) return error;
  const json said = json::parse(text, nullptr, false);
  if (!said.is_object()) return ERROR_INVALID_DATA;
  for (const auto& [player, boards] : said.items()) {
    if (!boards.is_object()) continue;
    for (const auto& [number, one] : boards.items()) {
      const uint32_t board = uint32_t(std::strtoul(number.c_str(), nullptr, 10));
      BoardResult result;
      if (!one.is_object() || !one.contains("note") || !one["note"].is_number_integer() ||
          !one.contains("what") || !one["what"].is_string())
        continue;
      result.note = one["note"].get<int64_t>();
      if (Unpacked(one["what"].get<std::string>(), ColumnsOf(KindOf(board)).size(), result.what) &&
          Fits(KindOf(board), result))
        kept[player][board] = std::move(result);
    }
  }
  return 0;
}

// 0, or Windows's error: the whole file, or the one before.
DWORD WriteWhole(const std::filesystem::path& fresh, const std::filesystem::path& name, const std::string& bytes) {
  const HANDLE file =
      CreateFileW(fresh.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (file == INVALID_HANDLE_VALUE) return GetLastError();
  DWORD written = 0, error = 0;
  if (!WriteFile(file, bytes.data(), DWORD(bytes.size()), &written, nullptr) || !FlushFileBuffers(file))
    error = GetLastError();
  CloseHandle(file);
  if (!error && !MoveFileExW(fresh.c_str(), name.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
    error = GetLastError();
  if (error) DeleteFileW(fresh.c_str());
  return error;
}

DWORD WriteKept(const std::filesystem::path& folder, const KeptAll& kept) {
  json all = json::object();
  for (const auto& [player, boards] : kept)
    for (const auto& [board, result] : boards) {
      json one = json::object();
      one["note"] = result.note;
      one["what"] = Packed(result.what);
      all[player][std::to_string(board)] = std::move(one);
    }
  if (all.empty()) {
    if (DeleteFileW((folder / kFile).c_str())) return 0;
    const DWORD error = GetLastError();
    return error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND ? 0 : error;
  }
  return WriteWhole(folder / kNewFile, folder / kFile, all.dump(1) + "\n");
}

// The ghosts kept, by player and leaderboard: one each, in a file "<player>_<board>_<note>".
struct KeptGhost {
  int64_t note = 0;
  std::shared_ptr<const std::string> file;  // null: on the disk alone
};
using KeptGhosts = std::map<uint32_t, KeptGhost>;
using KeptGhostsAll = std::map<std::string, KeptGhosts>;

std::filesystem::path GhostFile(const std::filesystem::path& folder, const std::string& player, uint32_t board,
                                int64_t note) {
  return folder / kGhosts / (player + "_" + std::to_string(board) + "_" + std::to_string(note));
}

// Those of the folder; of two on the same leaderboard, the best, and the other goes.
void ReadGhosts(const std::filesystem::path& folder, KeptGhostsAll& kept) {
  std::error_code none;
  std::vector<std::string> names;
  for (std::filesystem::directory_iterator at(folder / kGhosts, none), end; !none && at != end; at.increment(none))
    if (const std::wstring name = at->path().filename().wstring();
        std::all_of(name.begin(), name.end(), [](wchar_t one) { return one > 0 && one < 0x80; })) {
      names.emplace_back();
      for (const wchar_t one : name) names.back() += char(one);
    }
  for (const std::string& name : names) {
    const size_t first = name.find('_'), last = name.rfind('_');
    if (first == std::string::npos || first == last) continue;
    const std::string player = name.substr(0, first);
    const uint32_t board = uint32_t(std::strtoul(name.c_str() + first + 1, nullptr, 10));
    const int64_t note = std::strtoll(name.c_str() + last + 1, nullptr, 10);
    if (GhostFile(folder, player, board, note).filename().string() != name || note <= 0 ||
        KindOf(board) == BoardKind::kNone)
      continue;
    KeptGhost& one = kept[player][board];
    if (one.note) DeleteFileW(GhostFile(folder, player, board, std::min(one.note, note)).c_str());
    one.note = std::max(one.note, note);
  }
}

// Null: not to be read.
std::shared_ptr<const std::string> GhostIn(const std::filesystem::path& name) {
  const HANDLE file = CreateFileW(name.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr,
                                  OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
  if (file == INVALID_HANDLE_VALUE) return nullptr;
  auto bytes = std::make_shared<std::string>();
  LARGE_INTEGER size = {};
  DWORD read = 0;
  bool good = GetFileSizeEx(file, &size) && size.QuadPart > 0 && size.QuadPart <= LONGLONG(kGhostMost);
  if (good) {
    bytes->resize(size_t(size.QuadPart));
    good = ReadFile(file, bytes->data(), DWORD(bytes->size()), &read, nullptr) && read == bytes->size();
  }
  CloseHandle(file);
  if (!good) return nullptr;
  return bytes;
}

// Worth another try later: nothing says the result itself is wrong.
bool Later(StoreResult result) {
  return result == StoreResult::kUnreachable || result == StoreResult::kQuota ||
         result == StoreResult::kProof || result == StoreResult::kConflict;
}

struct Job {
  uint32_t board = 0;
  BoardView view = BoardView::kBest;
  std::vector<uint64_t> players;
  int most = 0;
  uint64_t ghost = 0;  // that player's ghost instead
  std::function<bool()> wanted;
  Boards::ReadTold told;
  Boards::GhostTold ghost_told;
  Clock::time_point since = Clock::now();
  void Unanswered() const {
    if (told) told(StoreResult::kUnreachable, {});
    if (ghost_told) ghost_told(StoreResult::kUnreachable, {});
  }
};

}  // namespace

BoardKind KindOf(uint32_t board) {
  if (board >= 0xFFFF0000u + kModeFirst && board <= 0xFFFF0000u + kModeLast) return BoardKind::kRanked;
  if ((board >= 2 && board <= 596) || (board >= 796 && board <= 907)) return BoardKind::kTimeAttack;
  if ((board >= 597 && board <= 716) || (board >= 908 && board <= 927)) return BoardKind::kEvent;
  if (board >= 717 && board <= 730) return BoardKind::kTestPoints;
  if (board >= 731 && board <= 765) return BoardKind::kTestTime;
  return BoardKind::kNone;
}

const std::vector<uint32_t>& ColumnsOf(BoardKind kind) {
  static const std::vector<uint32_t> none, attack = {kVehicle,           kResult,       kDate,    kEnvironment,
                                                     kColumnNationality, kColumnGender, kSurface, kGear},
                                           event = {kColumnNationality, kColumnGender, kDate, kResult,
                                                    kMedal,             kVehicle,      kGear},
                                           track = {kColumnNationality, kColumnGender, kDate,
                                                    kResult,            kVehicle,      kGear};
  switch (kind) {
    case BoardKind::kTimeAttack: return attack;
    case BoardKind::kEvent: return event;
    case BoardKind::kTestPoints:
    case BoardKind::kTestTime: return track;
    default: return none;
  }
}

bool Fits(BoardKind kind, const BoardResult& result) {
  const std::vector<uint32_t>& columns = ColumnsOf(kind);
  if (columns.empty() || result.what.size() != columns.size()) return false;
  const auto value = [&](uint32_t column) {
    return result.what[size_t(std::find(columns.begin(), columns.end(), column) - columns.begin())];
  };
  const int64_t made = value(kResult);
  if (made < 0 || made > 0x7FFFFFFF) return false;
  switch (kind) {
    case BoardKind::kTimeAttack:
    case BoardKind::kTestTime: return made > 0 && result.note == kNoteOfNoTime - made;
    case BoardKind::kTestPoints: return made > 0 && result.note == made;
    case BoardKind::kEvent:
      return value(kMedal) >= 0 && value(kMedal) <= kMedalMost &&
             result.note == ((int64_t(1) << (32 + value(kMedal))) | made);
    default: return false;
  }
}

int64_t NoteOf(const Skill& skill) { return std::llround((skill.mu - 3 * skill.sigma) * 1e6); }
int LevelOfNote(int64_t note) { return LevelOf({double(note) / 1e6, 0}); }

struct Boards::Inside {
  explicit Inside(BoardsSetup s) : setup(std::move(s)), store(setup.server) {
    if (const DWORD error = ReadKept(setup.folder, kept))
      Say("FAULT: the results kept on this PC cannot be read, error " + std::to_string(error), true);
    ReadGhosts(setup.folder, ghosts);
  }

  const BoardsSetup setup;
  Store store;
  mutable std::mutex mutex;  // the rest
  std::condition_variable changed;
  bool stopping = false, running = true;
  std::string player, name, proof;  // player: as its documents are called; empty: no account
  Clock::time_point proof_since;
  bool renewing = false;
  uint32_t account = 0;  // another number each time the account is another one
  std::deque<Job> jobs;

  KeptAll kept;  // to send, this player's and those of others who play on this PC
  bool to_write = false;     // their file
  std::set<uint32_t> fresh;  // never tried yet: before any reading, which then shows them
  std::map<int, int64_t> levels;  // to send
  double wait = 0;
  Clock::time_point again{};
  std::map<uint32_t, int64_t> known;  // this player's notes; no entry: not read yet; 0: none there
  KeptGhostsAll ghosts;               // to send, as `kept`
  std::deque<std::pair<std::string, uint32_t>> ghosts_to_write;  // player and leaderboard
  double ghost_wait = 0;
  Clock::time_point ghost_again{};

  struct Page {
    uint32_t board;
    BoardView view;
    std::vector<uint64_t> players;
    int most;
    Clock::time_point since;
    BoardPage page;
  };
  std::deque<Page> pages;
  std::vector<std::shared_ptr<Store>> askers;

  using Lock = std::unique_lock<std::mutex>;

  // The thread's own, without the lock.
  struct Me {
    uint32_t account = 0;
    std::string player, name, bad;  // the proof the server no longer took
  };

  void Say(const std::string& line, bool error = false) const {
    if (setup.log) setup.log("leaderboards: " + line, error);
  }
  void Trouble(const std::string& what, StoreResult result) const {
    Say(what + ": " + NameOf(result) + " (" + store.Last() + ")" +
            (result == StoreResult::kRefused ? ", are the server's rules published?" : ""),
        true);
  }
  auto Span(double seconds) const {
    return std::chrono::duration_cast<Clock::duration>(Seconds(seconds / setup.haste));
  }
  double Age(Clock::time_point since) const {
    return Seconds(Clock::now() - since).count() * setup.haste;
  }

  // A proof still good, another than the one refused. False: none came in time.
  bool Proof(Me& me, std::string& with) {
    Lock lock(mutex);
    const Clock::time_point until = Clock::now() + Span(kProofWait);
    for (;;) {
      if (account != me.account || player.empty()) return false;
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
  StoreResult With(Me& me, Ask ask) {
    StoreResult result = StoreResult::kProof;
    for (int i = 0; i < 2; ++i) {
      std::string with;
      if (!Proof(me, with)) return StoreResult::kUnreachable;
      result = ask(with);
      if (result != StoreResult::kProof) return result;
      me.bad = with;
    }
    return result;
  }

  // --- What this player has to send ----------------------------------------------------------------

  // Their row there; no `there`: none.
  StoreResult Own(Me& me, uint32_t board, StoreDocument& row) {
    std::vector<StoreDocument> read;
    const StoreResult result = With(
        me, [&](const std::string& with) { return store.GetAll({RowName(board, me.player)}, with, read); });
    if (result != StoreResult::kDone) return result;
    row = std::move(read.front());
    std::lock_guard lock(mutex);
    if (account == me.account) known[board] = row.there ? NumberOf(row.fields, "note") : 0;
    return result;
  }
  void Written(const Me& me, uint32_t board, int64_t note) {
    std::lock_guard lock(mutex);
    if (account != me.account) return;
    known[board] = note;
    std::erase_if(pages, [&](const Page& page) { return page.board == board; });
  }

  // kDone: there, or theirs there was as good. `closed`: not even read, as before the rules are published.
  StoreResult SendResult(Me& me, uint32_t board, const BoardResult& mine, bool& closed) {
    StoreDocument row;
    StoreResult result = Own(me, board, row);
    closed = result == StoreResult::kRefused;
    if (result != StoreResult::kDone) return result;
    const std::string where = "leaderboard " + NumberName(board) + ": ";
    const auto told = [&](const char* how, int64_t there) {
      Say(where + how + ", note " + std::to_string(mine.note) + ", result " + Packed(mine.what) +
          (there ? ", the one there " + std::to_string(there) : std::string(", the first")));
    };
    const int64_t there = row.there ? NumberOf(row.fields, "note") : 0;
    if (row.there && there >= mine.note) {
      told("not better, not sent", there);
      return result;
    }
    json fields = json::object();
    fields["note"] = StoreNumber(mine.note);
    fields["name"] = StoreText(me.name);
    fields["what"] = StoreText(Packed(mine.what));
    result = With(me, [&](const std::string& with) {
      return store.Write(RowName(board, me.player), with, fields, nullptr, {"at"}, -1);
    });
    if (result == StoreResult::kRefused) {
      // A better one from another PC with this account came in between?
      if (Own(me, board, row) == StoreResult::kDone && row.there &&
          NumberOf(row.fields, "note") >= mine.note) {
        told("another PC's is as good", NumberOf(row.fields, "note"));
        return StoreResult::kDone;
      }
    }
    if (result == StoreResult::kDone) {
      told("sent", there);
      Written(me, board, mine.note);
    }
    return result;
  }

  StoreResult SendLevel(Me& me, int mode, int64_t note, bool& closed) {
    const uint32_t board = 0xFFFF0000u + uint32_t(mode);
    StoreDocument row;
    StoreResult result = Own(me, board, row);
    closed = result == StoreResult::kRefused;
    if (result != StoreResult::kDone) return result;
    if (row.there && NumberOf(row.fields, "note") == note) return result;
    json fields = json::object();
    fields["note"] = StoreNumber(note);
    fields["name"] = StoreText(me.name);
    result = With(me, [&](const std::string& with) {
      return store.Write(RowName(board, me.player), with, fields, nullptr, {"at"}, -1);
    });
    if (result == StoreResult::kDone) {
      Say("leaderboard " + NumberName(board) + ": this player's level sent, " +
          std::to_string(LevelOfNote(note)));
      Written(me, board, note);
    }
    return result;
  }

  bool SomethingToSend() const {  // locked
    const auto mine = kept.find(player);
    return !player.empty() && ((mine != kept.end() && !mine->second.empty()) || !levels.empty());
  }

  // One after the other until the server has trouble: they all wait then.
  void SendAll(Me& me, bool fresh_only) {
    for (;;) {
      uint32_t board = 0;
      BoardResult result;
      int mode = 0;
      int64_t note = 0;
      {
        std::lock_guard lock(mutex);
        if (stopping || account != me.account) return;
        KeptBoards& mine = kept[me.player];
        for (const auto& [number, one] : mine)
          if (!fresh_only || fresh.contains(number)) {
            board = number;
            result = one;
            break;
          }
        if (!board && !fresh_only && !levels.empty()) std::tie(mode, note) = *levels.begin();
        if (!board && !mode) {
          if (!fresh_only) wait = 0;
          return;
        }
      }
      bool closed = false;
      const StoreResult sent =
          board ? SendResult(me, board, result, closed) : SendLevel(me, mode, note, closed);
      std::lock_guard lock(mutex);
      if (account != me.account) return;
      if (closed || Later(sent)) {
        if (!stopping && !wait)
          Trouble(board ? "leaderboard " + NumberName(board) + ": a result kept for later" : "a level kept for later",
                  sent);
        fresh.clear();
        wait = wait ? std::min(wait * kWaitFactor, kLongestWait) : kFirstWait;
        again = Clock::now() + Span(wait);
        return;
      }
      if (sent != StoreResult::kDone)
        Trouble("FAULT: leaderboard " + (board ? NumberName(board) : "m" + std::to_string(mode)) + ": not taken",
                sent);
      if (board) {
        KeptBoards& mine = kept[me.player];
        // A better one may have been made meanwhile.
        if (const auto at = mine.find(board); at != mine.end() && at->second.note <= result.note) {
          mine.erase(at);
          fresh.erase(board);
          to_write = true;
        }
      } else if (const auto at = levels.find(mode); at != levels.end() && at->second == note) {
        levels.erase(at);
      }
    }
  }

  // This player's next ghost to send; 0: none. The result it is of goes first.
  uint32_t GhostToSend() const {  // locked
    const auto mine = ghosts.find(player);
    if (player.empty() || mine == ghosts.end()) return 0;
    const auto results = kept.find(player);
    for (const auto& [board, ghost] : mine->second)
      if (results == kept.end() || !results->second.contains(board)) return board;
    return 0;
  }

  // kDone: there, or not to be sent any more. `closed`: the server takes nobody's yet.
  StoreResult SendGhost(Me& me, uint32_t board, const KeptGhost& mine, bool& closed) {
    const Clock::time_point since = Clock::now();
    const std::string where = "leaderboard " + NumberName(board) + ": ";
    const std::shared_ptr<const std::string> file =
        mine.file ? mine.file : GhostIn(GhostFile(setup.folder, me.player, board, mine.note));
    if (!file) {
      Say("FAULT: " + where + "a ghost kept on this PC cannot be read", true);
      return StoreResult::kDone;
    }
    int64_t there = 0;
    {
      std::lock_guard lock(mutex);
      if (const auto at = known.find(board); at != known.end()) there = at->second;
    }
    const auto look = [&] {
      StoreDocument row;
      const StoreResult result = Own(me, board, row);
      there = result == StoreResult::kDone && row.there ? NumberOf(row.fields, "note") : 0;
      return result;
    };
    StoreResult result = StoreResult::kDone;
    if (there != mine.note && (result = look()) != StoreResult::kDone) {
      closed = result == StoreResult::kRefused;
      return result;
    }
    const auto dropped = [&] {
      Say(where + "a ghost not of this player's best, not sent: note " + std::to_string(mine.note) +
          ", the one there " + std::to_string(there));
      return StoreResult::kDone;
    };
    if (there != mine.note) return dropped();
    int64_t better = 0;
    result = With(me, [&](const std::string& with) { return Better(store, with, board, mine.note, false, better); });
    if (result != StoreResult::kDone) return result;
    if (better >= kGhostRanks) {
      Say(where + "a ghost of rank " + std::to_string(better + 1) + ", not sent");
      return result;
    }
    json fields = json::object();
    fields["note"] = StoreNumber(mine.note);
    fields["file"] = StoreBytes(*file);
    result = With(me, [&](const std::string& with) {
      return store.Write(GhostName(board, me.player), with, fields, nullptr, {"at"}, -1);
    });
    if (result == StoreResult::kDone) {
      char text[128];
      std::snprintf(text, sizeof(text), "a ghost sent, note %lld, rank %lld, %zu bytes, in %.2f s",
                    static_cast<long long>(mine.note), static_cast<long long>(better + 1), file->size(), Age(since));
      Say(where + text);
    }
    if (result == StoreResult::kRefused) {
      // Another PC's better one with this account in between? Or no ghost taken from anybody?
      if (look() == StoreResult::kDone && there != mine.note) return dropped();
      std::vector<StoreDocument> read;
      closed = With(me, [&](const std::string& with) {
                 return store.GetAll({GhostName(board, me.player)}, with, read);
               }) == StoreResult::kRefused;
    }
    return result;
  }

  void SendNextGhost(Me& me) {
    uint32_t board = 0;
    KeptGhost ghost;
    {
      std::lock_guard lock(mutex);
      if (stopping || account != me.account || !(board = GhostToSend())) return;
      ghost = ghosts[me.player][board];
    }
    bool closed = false;
    const StoreResult sent = SendGhost(me, board, ghost, closed);
    {
      std::lock_guard lock(mutex);
      if (account != me.account) return;
      if (closed || Later(sent)) {
        if (!stopping && !ghost_wait) Trouble("leaderboard " + NumberName(board) + ": a ghost kept for later", sent);
        ghost_wait = closed       ? kClosedWait
                     : ghost_wait ? std::min(ghost_wait * kWaitFactor, kLongestWait)
                                  : kFirstWait;
        ghost_again = Clock::now() + Span(ghost_wait);
        return;
      }
      if (sent != StoreResult::kDone)
        Trouble("FAULT: leaderboard " + NumberName(board) + ": a ghost not taken", sent);
      ghost_wait = 0;
      KeptGhosts& mine = ghosts[me.player];
      // A better one may have come meanwhile.
      if (const auto at = mine.find(board); at != mine.end() && at->second.note == ghost.note) mine.erase(at);
    }
    DeleteFileW(GhostFile(setup.folder, me.player, board, ghost.note).c_str());
  }

  // On the disk before it is sent; should that fail, sent all the same as long as the program runs.
  void WriteNextGhost(Lock& lock) {
    const auto [whose, board] = ghosts_to_write.front();
    ghosts_to_write.pop_front();
    const auto theirs = ghosts.find(whose);
    if (theirs == ghosts.end() || !theirs->second.contains(board)) return;
    const KeptGhost ghost = theirs->second[board];
    if (!ghost.file) return;
    lock.unlock();
    std::error_code none;
    std::filesystem::create_directories(setup.folder / kGhosts, none);
    if (const DWORD error = WriteWhole(setup.folder / kGhosts / kNewGhost,
                                       GhostFile(setup.folder, whose, board, ghost.note), *ghost.file))
      Say("FAULT: a ghost to send is not kept on this PC, error " + std::to_string(error), true);
    KeptGhostsAll there;
    ReadGhosts(setup.folder, there);  // the one it replaces goes
    lock.lock();
  }

  void WriteThem(Lock& lock) {
    to_write = false;
    std::erase_if(kept, [](const auto& one) { return one.second.empty(); });
    const KeptAll all = kept;
    lock.unlock();
    if (const DWORD error = WriteKept(setup.folder, all))
      Say("FAULT: the results to send are not kept on this PC, error " + std::to_string(error), true);
    lock.lock();
  }

  // --- The pages -----------------------------------------------------------------------------------

  // How many there have a better note, or as good a one too.
  static StoreResult Better(Store& asker, const std::string& with, uint32_t board, int64_t note,
                            bool or_equal, int64_t& count) {
    return asker.Count(ScoresOf(board), "note", StoreNumber(note), or_equal, with, count);
  }

  // Everybody's best, ranked from the first on.
  StoreResult Best(Me& me, const Job& job, BoardPage& page) {
    std::vector<Store::Listed> read;
    StoreResult result = With(me, [&](const std::string& with) {
      read.clear();
      return store.Sorted(ScoresOf(job.board), "note", true, nullptr, job.most, with, read);
    });
    if (result != StoreResult::kDone) return result;
    int64_t last = 0;
    for (size_t i = 0; i < read.size(); ++i) {
      BoardRow row;
      const bool good = RowIn(job.board, read[i].document, read[i].fields, row);
      const bool equal = i && NumberOf(read[i - 1].fields, "note") == row.result.note;
      if (!equal) last = int64_t(i + 1);
      row.rank = last;
      if (good) page.rows.push_back(std::move(row));
    }
    return Total(me, job, int64_t(read.size()), read.size() >= size_t(job.most), page);
  }

  // `seen` rows down to the last one read; `more`: there may be others below.
  StoreResult Total(Me& me, const Job& job, int64_t seen, bool more, BoardPage& page) {
    page.total = seen;
    if (!more) return StoreResult::kDone;
    return With(me, [&](const std::string& with) {
      return store.Count(ScoresOf(job.board), "note", nullptr, false, with, page.total);
    });
  }

  // This player's row, up to half a page of those just above it, then those below.
  StoreResult Around(Me& me, const Job& job, BoardPage& page) {
    StoreDocument mine;
    StoreResult result = Own(me, job.board, mine);
    if (result != StoreResult::kDone || !mine.there) return result;
    const int64_t note = NumberOf(mine.fields, "note");
    const int half = (job.most - 1) / 2;
    std::vector<Store::Listed> above, below;
    int64_t better = 0;
    result = With(me, [&](const std::string& with) {
      above.clear();
      below.clear();
      const std::string own = RowName(job.board, me.player);
      const Store::From next = {StoreNumber(note), own, false}, from = {StoreNumber(note), own, true};
      StoreResult one = Better(store, with, job.board, note, false, better);
      if (one == StoreResult::kDone)
        one = store.Sorted(ScoresOf(job.board), "note", false, &next, half, with, above);
      if (one == StoreResult::kDone)
        one = store.Sorted(ScoresOf(job.board), "note", true, &from, job.most - int(above.size()), with, below);
      return one;
    });
    if (result != StoreResult::kDone) return result;
    std::reverse(above.begin(), above.end());

    const auto note_of = [](const Store::Listed& one) { return NumberOf(one.fields, "note"); };
    const int64_t rank = better + 1;
    // Those with a better note are the first of `above`, just before the rank's own.
    const int64_t ahead = std::count_if(above.begin(), above.end(),
                                        [&](const Store::Listed& one) { return note_of(one) > note; });
    // Equals above the page would give its first group another rank than its place.
    int64_t first = 0;
    if (ahead && better > ahead) {
      result = With(me, [&](const std::string& with) {
        return Better(store, with, job.board, note_of(above.front()), false, first);
      });
      if (result != StoreResult::kDone) return result;
    }
    // Or more equals of this player's than the page shows: those below come after them all.
    int64_t equals = 0;
    for (const auto* list : {&above, &below})
      equals += std::count_if(list->begin(), list->end(),
                              [&](const Store::Listed& one) { return note_of(one) == note; });
    int64_t down_to = better + equals;
    const bool lower = !below.empty() && note_of(below.back()) < note;
    if (!ahead && int(above.size()) == half) {
      result = With(me, [&](const std::string& with) {
        return Better(store, with, job.board, note, true, down_to);
      });
      if (result != StoreResult::kDone) return result;
    }

    int64_t place = better - ahead, last = 0, last_note = 0;
    bool any = false;
    const auto add = [&](const Store::Listed& one) {
      BoardRow row;
      const bool good = RowIn(job.board, one.document, one.fields, row);
      const int64_t its = row.result.note;
      if (its == note) {
        row.rank = rank;
      } else {
        if (its < note && (!any || last_note >= note)) place = down_to;
        ++place;
        row.rank = any && last_note == its ? last : !any && ahead && better > ahead ? first + 1 : place;
      }
      any = true;
      last = row.rank;
      last_note = its;
      if (good) page.rows.push_back(std::move(row));
    };
    for (const auto& one : above) add(one);
    for (const auto& one : below) add(one);
    return Total(me, job, lower ? place : down_to, above.size() + below.size() >= size_t(job.most), page);
  }

  // Those players', each with the rank they have among everybody.
  StoreResult These(Me& me, const Job& job, BoardPage& page) {
    std::vector<std::string> documents;
    for (const uint64_t one : job.players) documents.push_back(RowName(job.board, CalledOf(one)));
    std::sort(documents.begin(), documents.end());
    documents.erase(std::unique(documents.begin(), documents.end()), documents.end());
    std::vector<BoardRow> rows;
    for (size_t at = 0; at < documents.size(); at += kReadAtOnce) {
      const std::vector<std::string> some(documents.begin() + at,
                                          documents.begin() + std::min(at + kReadAtOnce, documents.size()));
      std::vector<StoreDocument> read;
      const StoreResult result =
          With(me, [&](const std::string& with) { return store.GetAll(some, with, read); });
      if (result != StoreResult::kDone) return result;
      for (size_t i = 0; i < read.size(); ++i) {
        BoardRow row;
        if (read[i].there && RowIn(job.board, some[i], read[i].fields, row)) rows.push_back(std::move(row));
        if (some[i].ends_with("/" + me.player)) {
          std::lock_guard lock(mutex);
          if (account == me.account)
            known[job.board] = read[i].there ? NumberOf(read[i].fields, "note") : 0;
        }
      }
    }
    std::map<int64_t, int64_t> better;  // by note, asked once each
    for (const BoardRow& row : rows) better[row.result.note] = 0;
    const StoreResult result = With(me, [&](const std::string& with) { return CountEach(job, with, better); });
    if (result != StoreResult::kDone) return result;
    for (BoardRow& row : rows) row.rank = better[row.result.note] + 1;
    std::stable_sort(rows.begin(), rows.end(),
                     [](const BoardRow& a, const BoardRow& b) { return a.result.note > b.result.note; });
    if (rows.size() > size_t(job.most)) rows.resize(size_t(job.most));
    page.total = int64_t(rows.size());
    page.rows = std::move(rows);
    return StoreResult::kDone;
  }

  // One question for each: several asked at once.
  StoreResult CountEach(const Job& job, const std::string& with, std::map<int64_t, int64_t>& better) {
    std::vector<std::pair<const int64_t, int64_t>*> all;
    for (auto& one : better) all.push_back(&one);
    const size_t askers_wanted = std::min(kAskersMost, all.size());
    std::vector<std::shared_ptr<Store>> stores;
    {
      std::lock_guard lock(mutex);
      while (!stopping && askers.size() + 1 < askers_wanted)
        askers.push_back(std::make_shared<Store>(setup.server));
      stores = askers;
    }
    std::atomic<size_t> next{0};
    std::atomic<StoreResult> worst{StoreResult::kDone};
    const auto ask = [&](Store& asker) {
      for (size_t i; worst == StoreResult::kDone && (i = next++) < all.size();)
        if (const StoreResult one = Better(asker, with, job.board, all[i]->first, false, all[i]->second);
            one != StoreResult::kDone)
          worst = one;
    };
    std::vector<std::thread> threads;
    for (size_t i = 0; i < stores.size() && i + 1 < askers_wanted; ++i)
      threads.emplace_back([&, i] { ask(*stores[i]); });
    ask(store);
    for (std::thread& thread : threads) thread.join();
    return worst;
  }

  void ReadGhost(Me& me, const Job& job) {
    std::string file;
    std::vector<StoreDocument> read;
    StoreResult result = StoreResult::kUnreachable;
    if (!job.wanted || job.wanted()) {
      result = With(me, [&](const std::string& with) {
        return store.GetAll({GhostName(job.board, CalledOf(job.ghost))}, with, read);
      });
      const std::string where = "leaderboard " + NumberName(job.board) + ": ";
      if (result != StoreResult::kDone) {
        Trouble(where + "a ghost not read", result);
      } else if (!read.front().there) {
        result = StoreResult::kMissing;
        Say(where + "no ghost of that player");
      } else {
        file = RawOf(read.front().fields, "file");
        char text[96];
        std::snprintf(text, sizeof(text), "a ghost read, note %lld, %zu bytes, in %.2f s",
                      static_cast<long long>(NumberOf(read.front().fields, "note")), file.size(), Age(job.since));
        Say(where + text);
        if (file.empty() || file.size() > kGhostMost) {
          result = StoreResult::kFailed;
          file.clear();
        }
      }
    }
    if (job.ghost_told) job.ghost_told(result, file);
  }

  void Read(Me& me, const Job& job) {
    BoardPage page;
    if (job.wanted && !job.wanted()) {
      if (job.told) job.told(StoreResult::kUnreachable, page);
      return;
    }
    bool kept_page = false;
    {
      std::lock_guard lock(mutex);
      std::erase_if(pages, [&](const Page& one) { return Age(one.since) >= kPageGood; });
      for (const Page& one : pages)
        if (one.board == job.board && one.view == job.view && one.players == job.players &&
            one.most == job.most) {
          page = one.page;
          kept_page = true;
        }
    }
    StoreResult result = StoreResult::kDone;
    if (!kept_page) {
      if (KindOf(job.board) == BoardKind::kNone || job.most < 1) result = StoreResult::kFailed;
      else if (job.view == BoardView::kBest) result = Best(me, job, page);
      else if (job.view == BoardView::kAround) result = Around(me, job, page);
      else result = These(me, job, page);
    }
    static constexpr const char* kNames[] = {"friends", "best", "around this player"};
    const std::string what = "leaderboard " + NumberName(job.board) + ", " + kNames[int(job.view)];
    if (result == StoreResult::kDone) {
      char text[96];
      std::snprintf(text, sizeof(text), ": %zu of %lld, ranks %lld to %lld, in %.2f s%s", page.rows.size(),
                    static_cast<long long>(page.total),
                    static_cast<long long>(page.rows.empty() ? 0 : page.rows.front().rank),
                    static_cast<long long>(page.rows.empty() ? 0 : page.rows.back().rank), Age(job.since),
                    kept_page ? ", read before" : "");
      Say(what + text);
      for (size_t i = 1; i < page.rows.size(); ++i) {
        const BoardRow &a = page.rows[i - 1], &b = page.rows[i];
        if (a.result.note < b.result.note || a.rank > b.rank ||
            (a.result.note == b.result.note) != (a.rank == b.rank)) {
          Say("FAULT: " + what + ": ranks out of order at row " + std::to_string(i + 1) + ", " +
                  std::to_string(a.rank) + " then " + std::to_string(b.rank),
              true);
          break;
        }
      }
      if (!kept_page) {
        std::lock_guard lock(mutex);
        if (account == me.account) {
          pages.push_back({job.board, job.view, job.players, job.most, Clock::now(), page});
          if (pages.size() > kPagesMost) pages.pop_front();
        }
      }
    } else {
      page = {};
      Trouble(what + " not read", result);
    }
    {
      std::lock_guard lock(mutex);
      if (account == me.account)
        for (const BoardRow& row : page.rows)
          if (CalledOf(row.player) == me.player) known[job.board] = row.result.note;
    }
    if (job.told) job.told(result, page);
  }

  // --- The thread ----------------------------------------------------------------------------------

  void Work() {
    Me me;
    Lock lock(mutex);
    while (!stopping) {
      if (me.account != account) me = {account, player, name, {}};
      if (to_write) {
        WriteThem(lock);
        continue;
      }
      if (!ghosts_to_write.empty()) {
        WriteNextGhost(lock);
        continue;
      }
      if (!fresh.empty() && !me.player.empty()) {
        lock.unlock();
        SendAll(me, true);
        lock.lock();
        // Of another account, or gone meanwhile.
        const auto mine = kept.find(player);
        std::erase_if(fresh, [&](uint32_t board) {
          return mine == kept.end() || !mine->second.contains(board);
        });
        continue;
      }
      if (!jobs.empty()) {
        const Job job = std::move(jobs.front());
        jobs.pop_front();
        lock.unlock();
        if (me.player.empty())
          job.Unanswered();
        else if (job.ghost)
          ReadGhost(me, job);
        else
          Read(me, job);
        lock.lock();
        continue;
      }
      const bool results = SomethingToSend(), ghost = GhostToSend() != 0;
      if (!results && !ghost) {
        changed.wait(lock);
        continue;
      }
      const Clock::time_point now = Clock::now();
      const bool results_now = results && now >= again;
      if (!results_now && !(ghost && now >= ghost_again)) {
        changed.wait_until(lock, !ghost ? again : !results ? ghost_again : std::min(again, ghost_again));
        continue;
      }
      lock.unlock();
      if (results_now)
        SendAll(me, false);
      else
        SendNextGhost(me);
      lock.lock();
    }
    if (to_write) WriteThem(lock);
    while (!ghosts_to_write.empty()) WriteNextGhost(lock);
    const std::deque<Job> unanswered = std::exchange(jobs, {});
    lock.unlock();
    for (const Job& job : unanswered) job.Unanswered();
    lock.lock();
    running = false;
    changed.notify_all();
  }
};

Boards::Boards(BoardsSetup setup) : in_(std::make_shared<Inside>(std::move(setup))) {
  // The thread keeps it alive: a server that does not answer does not keep the program.
  std::thread([in = in_] { in->Work(); }).detach();
}

Boards::~Boards() {
  Inside::Lock lock(in_->mutex);
  in_->stopping = true;
  in_->store.Stop();
  for (const auto& asker : in_->askers) asker->Stop();
  in_->changed.notify_all();
  in_->changed.wait_for(lock, kGoodbye, [&] { return !in_->running; });
}

void Boards::SetAccount(const std::string& number, const std::string& name, const std::string& proof) {
  std::deque<Job> unanswered;
  {
    std::lock_guard lock(in_->mutex);
    Inside& in = *in_;
    const std::string player = number.empty() ? "" : CalledOf(PlayerBits(number));
    if (in.player != player) {
      ++in.account;
      in.player = player;
      unanswered = std::exchange(in.jobs, {});
      in.known.clear();
      in.pages.clear();
      in.levels.clear();
      in.fresh.clear();
      in.wait = 0;
      in.again = {};
      in.ghost_wait = 0;
      in.ghost_again = {};
      if (const auto mine = in.kept.find(player); mine != in.kept.end() && !mine->second.empty())
        in.Say(std::to_string(mine->second.size()) + " results kept on this PC still to send");
      if (const auto mine = in.ghosts.find(player); mine != in.ghosts.end() && !mine->second.empty())
        in.Say(std::to_string(mine->second.size()) + " ghosts kept on this PC still to send");
    }
    in.name = name;
    in.proof = proof;
    in.proof_since = Clock::now();
    in.renewing = false;
    in.changed.notify_all();
  }
  for (const Job& job : unanswered) job.Unanswered();
}

void Boards::Result(uint32_t board, BoardResult result) {
  if (!Fits(KindOf(board), result)) {
    in_->Say("FAULT: leaderboard " + NumberName(board) + ": not what the game makes of a result, note " +
                 std::to_string(result.note) + ", " + Packed(result.what),
             true);
    return;
  }
  std::lock_guard lock(in_->mutex);
  Inside& in = *in_;
  if (in.player.empty()) return;
  KeptBoards& mine = in.kept[in.player];
  if (const auto at = mine.find(board); at != mine.end() && at->second.note >= result.note) return;
  mine[board] = std::move(result);
  in.fresh.insert(board);
  // What was read before is without it: the next reading asks again, or says that it cannot.
  std::erase_if(in.pages, [&](const Inside::Page& page) { return page.board == board; });
  in.to_write = true;
  in.changed.notify_all();
}

void Boards::Ghost(uint32_t board, int64_t note, std::string file) {
  const BoardKind kind = KindOf(board);
  if (kind == BoardKind::kNone || kind == BoardKind::kRanked || note <= 0 || file.empty() ||
      file.size() > kGhostMost) {
    in_->Say("FAULT: leaderboard " + NumberName(board) + ": not a ghost to keep, " + std::to_string(file.size()) +
                 " bytes, note " + std::to_string(note),
             true);
    return;
  }
  std::lock_guard lock(in_->mutex);
  Inside& in = *in_;
  if (in.player.empty()) return;
  KeptGhosts& mine = in.ghosts[in.player];
  if (const auto at = mine.find(board); at != mine.end() && at->second.note >= note) return;
  mine[board] = {note, std::make_shared<const std::string>(std::move(file))};
  in.ghosts_to_write.emplace_back(in.player, board);
  in.changed.notify_all();
}

void Boards::SetLevels(const PlayerLevels& levels) {
  std::lock_guard lock(in_->mutex);
  Inside& in = *in_;
  if (in.player.empty()) return;
  for (const auto& [mode, level] : levels) {
    const int64_t note = NoteOf(level.skill);
    const auto known = in.known.find(0xFFFF0000u + uint32_t(mode));
    if (known != in.known.end() && known->second == note && !in.levels.contains(mode)) continue;
    in.levels[mode] = note;
  }
  in.changed.notify_all();
}

int64_t Boards::Known(uint32_t board) const {
  std::lock_guard lock(in_->mutex);
  int64_t note = 0;
  if (const auto at = in_->known.find(board); at != in_->known.end()) note = at->second;
  if (const auto mine = in_->kept.find(in_->player); mine != in_->kept.end())
    if (const auto at = mine->second.find(board); at != mine->second.end())
      note = std::max(note, at->second.note);
  return note;
}

void Boards::Read(uint32_t board, BoardView view, std::vector<uint64_t> players, int most,
                  std::function<bool()> wanted, ReadTold told) {
  Job job;
  job.board = board;
  job.view = view;
  job.players = std::move(players);
  std::sort(job.players.begin(), job.players.end());
  job.most = most;
  job.wanted = std::move(wanted);
  job.told = std::move(told);
  std::lock_guard lock(in_->mutex);
  in_->jobs.push_back(std::move(job));
  in_->changed.notify_all();
}

void Boards::ReadGhost(uint32_t board, uint64_t player, std::function<bool()> wanted, GhostTold told) {
  Job job;
  job.board = board;
  job.ghost = player;
  job.wanted = std::move(wanted);
  job.ghost_told = std::move(told);
  std::lock_guard lock(in_->mutex);
  in_->jobs.push_back(std::move(job));
  in_->changed.notify_all();
}

StoreResult ForgetBoards(const StoreServer& server, const std::filesystem::path& folder,
                         const std::string& number, const std::string& proof) {
  const std::string player = CalledOf(PlayerBits(number));
  std::vector<std::string> rows, its_ghosts;  // the ranked ones, last, have no ghost
  for (uint32_t board = 1; board <= 927; ++board)
    if (KindOf(board) != BoardKind::kNone) {
      rows.push_back(RowName(board, player));
      its_ghosts.push_back(GhostName(board, player));
    }
  for (int mode = kModeFirst; mode <= kModeLast; ++mode)
    rows.push_back(RowName(0xFFFF0000u + uint32_t(mode), player));
  const auto there = [&]() -> StoreResult {
    Store store(server);
    // Reading them all costs the day's share less than deleting blindly.
    for (size_t at = 0; at < rows.size(); at += kReadAtOnce) {
      const std::vector<std::string> some(rows.begin() + at,
                                          rows.begin() + std::min(at + kReadAtOnce, rows.size()));
      std::vector<StoreDocument> read;
      StoreResult result = store.GetAll(some, proof, read);
      if (result != StoreResult::kDone) return result;
      for (size_t i = 0; i < read.size(); ++i) {
        if (!read[i].there) continue;
        // Its ghost first: there is none without a result, and what is left is found again by it. Refused:
        // no ghost was ever taken there.
        if (at + i < its_ghosts.size()) {
          result = store.Delete(its_ghosts[at + i], proof);
          if (result != StoreResult::kDone && result != StoreResult::kMissing && result != StoreResult::kRefused)
            return result;
        }
        result = store.Delete(some[i], proof);
        if (result != StoreResult::kDone && result != StoreResult::kMissing) return result;
      }
    }
    return StoreResult::kDone;
  };
  const StoreResult result = there();
  // Refused: the rules are not published, so nothing was ever written there, but some may be kept here.
  if (result != StoreResult::kDone && result != StoreResult::kRefused) return result;
  KeptAll kept;
  if (!ReadKept(folder, kept) && kept.erase(player)) WriteKept(folder, kept);
  KeptGhostsAll ghosts;
  ReadGhosts(folder, ghosts);
  for (const auto& [board, ghost] : ghosts[player])
    DeleteFileW(GhostFile(folder, player, board, ghost.note).c_str());
  return result;
}

}  // namespace pgr4::online
