// pgr4_online_boards.h.
#include "pgr4_online_boards.h"

#include <algorithm>
#include <atomic>
#include <cstring>
#include <iterator>
#include <map>
#include <memory>
#include <mutex>
#include <utility>
#include <vector>

#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/logging.h>
#include <rex/runtime.h>
#include <rex/system/kernel_state.h>
#include <rex/system/xevent.h>
#include <rex/system/xmemory.h>

#include "online/boards.h"
#include "online/link.h"
#include "pgr4_online.h"
#include "pgr4_online_friends.h"
#include "pgr4_online_sessions.h"

REXCVAR_DEFINE_BOOL(pgr4_online_leaderboards, true, "PGR4",
                    "The game's leaderboards are kept online with the account. Off: neither read nor sent");
REXCVAR_DEFINE_BOOL(pgr4_online_unranked_dash, true, "PGR4",
                    "Online leaderboards: a dash instead of the rank 0 of a player without a result");
REXCVAR_DEFINE_BOOL(pgr4_online_ghosts, true, "PGR4",
                    "Online leaderboards: the ghosts of the 100 best are sent and can be raced. Off: no ghosts");
bool Pgr4P2Probe();  // src/pgr4_profile.cpp: development, pgr4_native_capture_dir set

namespace {

using pgr4::online::BoardKind;
using pgr4::online::BoardPage;
using pgr4::online::BoardResult;
using pgr4::online::BoardRow;
using pgr4::online::Boards;
using pgr4::online::BoardView;
using pgr4::online::StoreResult;

// The screens' reader (sub_8263DF38): its rows, then what became of the question (1 rows, 2 refused, 3
// none), the board, how many rows, how many on the whole board.
constexpr uint32_t kReader = 0x82BE17D0, kRowBytesThere = 0x440;
constexpr uint32_t kReaderStep = kReader + 0x1AEDC, kReaderBecame = kReader + 0x1AEE0,
                   kReaderBoard = kReader + 0x1AEE4, kReaderCount = kReader + 0x1AEE8,
                   kReaderTotal = kReader + 0x1AEEC;
// The game's players: the identifier, and whether one is signed in (sub_82651040).
constexpr uint32_t kPlayers = 0x82BFE2B0, kPlayerBytes = 0x22AA0, kSignedIn = 0x4C;
constexpr uint32_t kFirstUser = kPlayers + 0x10;
constexpr uint32_t kPending = 0x3E5, kFailed = 0x65B, kTooSmall = 0x7A, kInvalid = 0x57;
// XUSER_STATS_SPEC, _READ_RESULTS, _VIEW, _ROW, _COLUMN; XSESSION_VIEW_PROPERTIES, XUSER_PROPERTY.
constexpr uint32_t kSpecBytes = 0x88, kHeadBytes = 8, kViewBytes = 0x10, kRowBytes = 0x30, kColumnBytes = 0x18;
constexpr uint32_t kWrittenBytes = 0xC, kPropertyBytes = 0x18;
constexpr uint32_t kNameMost = 15;  // in a row, without its end
constexpr uint8_t kInt32 = 1, kInt64 = 2;
constexpr uint32_t kRating = 0x20000006;   // the property a board is sorted by
constexpr uint16_t kColumnLevel = 61;      // a ranked board's
constexpr uint64_t kAccountKind = 0x0009;  // above the 48 bits of an account's identifier
constexpr uint64_t kPlayerMask = 0xFFFFFFFFFFFFull;

uint16_t Be16(const uint8_t* base, uint32_t a) { return rex::memory::load_and_swap<uint16_t>(base + a); }
uint32_t Be32(const uint8_t* base, uint32_t a) { return rex::memory::load_and_swap<uint32_t>(base + a); }
uint64_t Be64(const uint8_t* base, uint32_t a) { return rex::memory::load_and_swap<uint64_t>(base + a); }
void Put16(uint8_t* base, uint32_t a, uint16_t v) { rex::memory::store_and_swap<uint16_t>(base + a, v); }
void Put32(uint8_t* base, uint32_t a, uint32_t v) { rex::memory::store_and_swap<uint32_t>(base + a, v); }
void Put64(uint8_t* base, uint32_t a, uint64_t v) { rex::memory::store_and_swap<uint64_t>(base + a, v); }

std::mutex g_mutex;
std::shared_ptr<Boards> g_boards;
bool g_stopped = false, g_account = false;
BoardRow g_me;  // this player and their nickname

thread_local bool g_reading = false;  // in sub_8263DF38
struct Asked {  // of XUserCreateStatsEnumerator*, until the XEnumerate right after it
  uint32_t handle = 0, board = 0, rows = 0;
  BoardView view = BoardView::kBest;
  std::vector<uint16_t> columns;
};
thread_local Asked g_asked;

std::shared_ptr<Boards> Served() {
  std::lock_guard lock(g_mutex);
  return g_boards;
}

void Say(const std::string& line, bool error) {
  if (error)
    REXLOG_WARN("PGR4 online: {}", line);
  else
    REXLOG_INFO("PGR4 online: {}", line);
}

std::string NumberName(uint32_t board) {
  return board >= 0xFFFF0000 ? fmt::format("ranked {}", board & 0xFFFF) : std::to_string(board);
}

// A board and the columns wanted of it: this game asks for one board at a time.
bool ReadSpec(const uint8_t* base, uint32_t count, uint32_t spec, uint32_t& board,
              std::vector<uint16_t>& columns) {
  if (count != 1 || !spec) return false;
  const uint32_t wanted = Be32(base, spec + 4);
  if (wanted > (kSpecBytes - 8) / 2) return false;
  board = Be32(base, spec);
  columns.clear();
  for (uint32_t i = 0; i < wanted; ++i) columns.push_back(Be16(base, spec + 8 + 2 * i));
  return true;
}

uint32_t RoomFor(uint32_t rows, size_t columns) {
  return kHeadBytes + kViewBytes + rows * (kRowBytes + uint32_t(columns) * kColumnBytes);
}

// A row's columns among those wanted, in the board's order. Those it does not have (the screens always ask
// for ten) are left out: the game passes over a column without a value, and takes the next for it.
uint32_t PutColumns(uint8_t* base, uint32_t at, uint32_t board, const std::vector<uint16_t>& wanted,
                    const BoardResult& result) {
  const BoardKind kind = pgr4::online::KindOf(board);
  uint32_t count = 0;
  const auto put = [&](uint16_t column, uint8_t type, int64_t value) {
    const uint32_t cell = at + count++ * kColumnBytes;
    Put16(base, cell, column);
    base[cell + 8] = type;
    if (type == kInt32)
      Put32(base, cell + 0x10, uint32_t(int32_t(value)));
    else
      Put64(base, cell + 0x10, uint64_t(value));
  };
  if (kind == BoardKind::kRanked) {
    for (const uint16_t column : wanted)
      if (column == kColumnLevel) put(column, kInt64, pgr4::online::LevelOfNote(result.note));
    return count;
  }
  const std::vector<uint32_t>& has = pgr4::online::ColumnsOf(kind);
  for (const uint16_t column : wanted)
    if (column >= 1 && column <= has.size() && column <= result.what.size())
      put(column, has[column - 1] >> 28 == 1 ? kInt32 : kInt64, result.what[column - 1]);
  return count;
}

void PutPage(uint8_t* base, uint32_t at, uint32_t size, uint32_t board, const std::vector<uint16_t>& wanted,
             const BoardPage& page, uint32_t most) {
  std::memset(base + at, 0, size);
  const uint32_t rows = std::min(uint32_t(page.rows.size()), most);
  const uint32_t view = at + kHeadBytes, first = view + kViewBytes;
  Put32(base, at, 1);
  Put32(base, at + 4, view);
  Put32(base, view, board);
  Put32(base, view + 4, uint32_t(page.total));
  Put32(base, view + 8, rows);
  Put32(base, view + 0xC, first);
  uint32_t cells = first + rows * kRowBytes;
  for (uint32_t i = 0; i < rows; ++i) {
    const BoardRow& one = page.rows[i];
    const uint32_t row = first + i * kRowBytes;
    Put64(base, row, kAccountKind << 48 | one.player);
    Put32(base, row + 8, uint32_t(one.rank));
    Put64(base, row + 0x10, uint64_t(one.result.note));
    one.name.copy(reinterpret_cast<char*>(base + row + 0x18), kNameMost);
    const uint32_t count = PutColumns(base, cells, board, wanted, one.result);
    Put32(base, row + 0x28, count);
    Put32(base, row + 0x2C, cells);
    cells += count * kColumnBytes;
  }
}

// The answer to `overlapped`, from the leaderboards' thread, unless the game no longer waits for it.
void Read(uint8_t* base, const std::shared_ptr<Boards>& boards, uint32_t overlapped, uint32_t at,
          uint32_t size, uint32_t board, BoardView view, std::vector<BoardRow> asked,
          std::vector<uint16_t> columns, uint32_t most) {
  const uint64_t request = Pgr4OnlineBegin(base, overlapped, "leaderboard");
  std::vector<uint64_t> players;
  for (const BoardRow& one : asked) players.push_back(one.player);
  boards->Read(board, view, std::move(players), int(most), [request] { return Pgr4OnlineWaited(request); },
               [=, asked = std::move(asked), columns = std::move(columns)](StoreResult result,
                                                                           const BoardPage& page) {
                 const bool done = result == StoreResult::kDone;
                 BoardPage whole = page;
                 // Whoever was asked for has a row, of rank 0 without a result. The screens' lists show
                 // these after the others, by their nickname, with dashes (sub_825B21F8 goes twice over
                 // the rows: those with a rank, those without). The time attack's targets leave them out;
                 // with no row at all, sub_8257A5B0 would read on far past the last one.
                 for (const BoardRow& one : asked)
                   if (std::ranges::none_of(page.rows, [&](const BoardRow& row) { return row.player == one.player; }))
                     whole.rows.push_back(one);
                 Pgr4OnlineEnd(base, request, done ? 0 : kFailed, [&] {
                   if (done) PutPage(base, at, size, board, columns, whole, most);
                 });
               });
}

// XUserCreateStatsEnumeratorByRank and ByXuid: how much room the rows take, and a handle the game closes
// itself. The rows are asked for by the XEnumerate that follows.
uint32_t Enumerate(uint8_t* base, BoardView view, uint32_t rows, uint32_t spec_count, uint32_t spec,
                   uint32_t size_at, uint32_t handle_at) {
  Asked asked;
  if (!rows || rows > 100 || !size_at || !handle_at ||
      !ReadSpec(base, spec_count, spec, asked.board, asked.columns))
    return kInvalid;
  if (pgr4::online::KindOf(asked.board) == BoardKind::kNone) {
    REXLOG_INFO("PGR4 online: leaderboard {}: not kept, refused", NumberName(asked.board));
    return kFailed;
  }
  rex::system::KernelState* kernel = rex::Runtime::instance()->kernel_state();
  auto object = rex::system::object_ref<rex::system::XEvent>(new rex::system::XEvent(kernel));
  object->Initialize(true, false);
  asked.handle = object->handle();
  asked.view = view;
  asked.rows = rows;
  Put32(base, size_at, RoomFor(rows, asked.columns.size()));
  Put32(base, handle_at, asked.handle);
  g_asked = std::move(asked);
  return 0;
}

// Development: what became of each question on the screens, in values; never a name or an identifier.
void Watch(const uint8_t* base) {
  static uint32_t before = 0, before_board = 0;
  const uint32_t became = Be32(base, kReaderBecame), board = Be32(base, kReaderBoard);
  if (became == before && board == before_board) return;
  // The reader turns 2 into 1 itself once it has told the screens LEADERBOARD_ERROR, so their message only
  // shows for a frame, and the rows are still those of the last answer: as on the console.
  const bool told = before == 2 && became == 1 && board == before_board && !Be32(base, kReaderStep);
  before = became;
  before_board = board;
  if (!became || told) return;
  const uint32_t count = Be32(base, kReaderCount), total = Be32(base, kReaderTotal);
  std::string text;
  uint32_t mine = 0, last = 0, ranked = 0;
  bool order = true, named = true;
  for (uint32_t i = 0; became == 1 && i < std::min(count, 101u); ++i) {
    const uint32_t row = kReader + i * kRowBytesThere;
    const uint32_t rank = Be32(base, row + 0x2C);
    if (Be64(base, row) == Be64(base, kFirstUser)) mine = i + 1;
    if (!base[row + 8] && !base[row + 9]) named = false;  // in 16 bits
    if (!rank) continue;  // without a result: shown after the others
    ++ranked;
    if (rank < last) order = false;
    last = rank;
    if (text.size() < 120) text += fmt::format(" [{}: rank {}, note {}]", i + 1, rank, int64_t(Be64(base, row + 0x30)));
  }
  static constexpr const char* kBecame[] = {"asked", "rows", "refused", "none"};
  REXLOG_INFO("PGR4 online probe: the screen: leaderboard {}: {}, {} rows of {}, {} with a result, this player's row {}{}{}{}",
              NumberName(board), became < 4 ? kBecame[became] : "?", count, total, ranked, mine, text,
              order ? "" : ", FAULT: ranks out of order", named ? "" : ", FAULT: a row without a name");
}

}  // namespace

void Pgr4BoardsStart(const pgr4::online::StoreServer& server, const std::filesystem::path& folder,
                     std::function<void()> renew, double haste) {
  if (!REXCVAR_GET(pgr4_online_leaderboards)) {
    REXLOG_INFO("PGR4 online: without the leaderboards (pgr4_online_leaderboards)");
    return;
  }
  if (server.project.empty()) return;
  pgr4::online::BoardsSetup setup;
  setup.server = server;
  setup.folder = folder;
  setup.renew = std::move(renew);
  setup.log = Say;
  setup.haste = haste;
  auto boards = std::make_shared<Boards>(std::move(setup));
  std::lock_guard lock(g_mutex);
  if (!g_stopped) g_boards = std::move(boards);
}

void Pgr4BoardsAccount(const std::string& number, const std::string& name, const std::string& proof) {
  std::shared_ptr<Boards> boards;
  {
    std::lock_guard lock(g_mutex);
    g_account = !number.empty();
    g_me = {.player = pgr4::online::PlayerBits(number), .name = name};
    boards = g_boards;
  }
  if (boards) boards->SetAccount(number, name, proof);  // outside the lock: what waits is answered here
}

void Pgr4BoardsStop() {
  std::shared_ptr<Boards> boards;
  {
    std::lock_guard lock(g_mutex);
    g_stopped = true;
    boards = std::move(g_boards);
  }
}  // it ends here, outside the lock

bool Pgr4BoardsServed() { return Served() != nullptr; }
bool Pgr4GhostsServed() { return REXCVAR_GET(pgr4_online_ghosts) && Pgr4BoardsServed(); }

bool Pgr4BoardsReady() {
  std::lock_guard lock(g_mutex);
  // A made-up account has no link: whoever made it up says whether it is there.
  return g_boards && g_account &&
         (Pgr4OnlineTest() || pgr4::online::CurrentLink() == pgr4::online::LinkState::kConnected);
}

void Pgr4BoardsLevels(const pgr4::online::PlayerLevels& levels) {
  if (const auto boards = Served()) boards->SetLevels(levels);
}

// (title, players, identifiers, boards, which, size, buffer, overlapped).
bool Pgr4BoardsReadStats(PPCContext& ctx, uint8_t* base) {
  if (!g_reading && !Pgr4OnlineBoards()) return false;
  const auto boards = Served();
  const uint32_t count = ctx.r4.u32, users = ctx.r5.u32, size_at = ctx.r8.u32, at = ctx.r9.u32,
                 overlapped = ctx.r10.u32;
  uint32_t board;
  std::vector<uint16_t> columns;
  if (!boards || !count || count > 101 || !users || !size_at ||
      !ReadSpec(base, ctx.r6.u32, ctx.r7.u32, board, columns))
    return false;
  const uint32_t size = RoomFor(count, columns.size());
  if (!at || Be32(base, size_at) < size) {
    Put32(base, size_at, size);
    ctx.r3.u64 = kTooSmall;
    return true;
  }
  if (!overlapped) {
    ctx.r3.u64 = kInvalid;
    return true;
  }
  ctx.r3.u64 = kPending;
  if (g_reading) {
    BoardRow me;
    {
      std::lock_guard lock(g_mutex);
      me = g_me;
    }
    std::vector<BoardRow> players;
    for (uint32_t i = 0; i < count; ++i) {
      const uint64_t player = Be64(base, users + 8 * i) & kPlayerMask;
      players.push_back(player == me.player ? me : BoardRow{.player = player, .name = Pgr4FriendsNickname(player)});
    }
    if (Pgr4P2Probe())
      REXLOG_INFO("PGR4 online probe: leaderboard {}: asked for {} players, {} columns", NumberName(board),
                  count, columns.size());
    Read(base, boards, overlapped, at, size, board, BoardView::kThese, std::move(players), std::move(columns),
         count);
    return true;
  }
  // Before a solo event (sub_824C47E8), whose loading waits for the answer: this player's own note, as
  // known without asking. The game writes no result without a row here, nor one that is not better than its
  // note: a note not known is 0, and the leaderboard is looked at again before anything is written there.
  BoardPage page;
  for (uint32_t i = 0; i < count; ++i) {
    const uint64_t user = Be64(base, users + 8 * i);
    BoardRow row;
    row.player = user & kPlayerMask;
    if (user == Be64(base, kFirstUser)) row.result.note = boards->Known(board);
    page.rows.push_back(std::move(row));
  }
  REXLOG_INFO("PGR4 online: leaderboard {}: an event begins, this player's note {}", NumberName(board),
              page.rows.front().result.note);
  const uint64_t request = Pgr4OnlineBegin(base, overlapped, "leaderboard before an event");
  Pgr4OnlineEnd(base, request, 0, [&] {
    PutPage(base, at, size, board, {}, page, count);
    // As they were asked, a guest's too.
    for (uint32_t i = 0; i < count; ++i)
      Put64(base, at + kHeadBytes + kViewBytes + i * kRowBytes, Be64(base, users + 8 * i));
  });
  return true;
}

// How many play on this PC.
static uint32_t PlayersHere(const uint8_t* base) {
  uint32_t players = 0;
  for (uint32_t i = 0; i < 4; ++i) players += Be32(base, kPlayers + i * kPlayerBytes + kSignedIn) != 0;
  return players;
}

// (session, player, boards, which, overlapped).
bool Pgr4BoardsWriteStats(PPCContext& ctx, uint8_t* base) {
  const auto boards = Served();
  if (!Pgr4OnlineBoards() || !boards || ctx.r4.u64 != Be64(base, kFirstUser)) return false;
  const uint32_t players = PlayersHere(base);
  const bool ready = Pgr4BoardsReady();
  const uint32_t count = ctx.r5.u32, views = ctx.r6.u32, overlapped = ctx.r7.u32;
  for (uint32_t i = 0; i < std::min(count, 5u); ++i) {
    const uint32_t view = views + i * kWrittenBytes, board = Be32(base, view),
                   given = Be32(base, view + 4), first = Be32(base, view + 8);
    const BoardKind kind = pgr4::online::KindOf(board);
    std::map<uint32_t, int64_t> values;
    for (uint32_t j = 0; j < std::min(given, 64u); ++j) {
      const uint32_t at = first + j * kPropertyBytes;
      values[Be32(base, at)] = base[at + 8] == kInt32 ? int64_t(int32_t(Be32(base, at + 0x10)))
                                                      : int64_t(Be64(base, at + 0x10));
    }
    if (Pgr4P2Probe()) {
      std::string text;
      for (const auto& [id, value] : values) text += fmt::format(" {:X}={}", id, value);
      REXLOG_INFO("PGR4 online probe: leaderboard {}: the game's result:{}", NumberName(board), text);
    }
    if (kind == BoardKind::kNone || kind == BoardKind::kRanked) {
      REXLOG_INFO("PGR4 online: leaderboard {}: not kept", NumberName(board));
      continue;
    }
    BoardResult result;
    bool whole = values.contains(kRating);
    if (whole) result.note = values[kRating];
    for (const uint32_t column : pgr4::online::ColumnsOf(kind)) {
      const bool ours = column != pgr4::online::kColumnNationality && column != pgr4::online::kColumnGender;
      const auto value = values.find(column);
      if (ours && value == values.end()) whole = false;
      result.what.push_back(ours && value != values.end() ? value->second : 0);
    }
    if (!whole) {
      REXLOG_WARN("PGR4 online: FAULT: leaderboard {}: a result without all its columns: not sent",
                  NumberName(board));
      continue;
    }
    if (!ready || players != 1) {
      // As the original (Tazz, 28/12/2026): made without the Internet, a result stays on this PC.
      REXLOG_INFO("PGR4 online: leaderboard {}: note {}: not sent, {}", NumberName(board), result.note,
                  ready ? "another player is signed in" : "the account is not connected");
      continue;
    }
    REXLOG_INFO("PGR4 online: leaderboard {}: note {}", NumberName(board), result.note);
    boards->Result(board, std::move(result));
  }
  if (!overlapped) {
    ctx.r3.u64 = 0;
    return true;
  }
  Pgr4OnlineEnd(base, Pgr4OnlineBegin(base, overlapped, "results"), 0);
  ctx.r3.u64 = kPending;
  return true;
}

// The screens' reader, each frame: what it asks is the leaderboards' business, not the ranked races'.
REX_EXTERN(__imp__sub_8263DF38);
REX_HOOK_RAW(sub_8263DF38) {
  g_reading = Pgr4BoardsServed();
  __imp__sub_8263DF38(ctx, base);
  g_reading = false;
  if (Pgr4P2Probe()) Watch(base);
}

// (friends, identifiers, how many at most, ...): the console's own friends, whom the reader adds to player 1.
REX_EXTERN(__imp__sub_828A6F98);
REX_HOOK_RAW(sub_828A6F98) {
  if (!g_reading) return __imp__sub_828A6F98(ctx, base);
  const uint32_t at = ctx.r4.u32, most = ctx.r5.u32;
  uint32_t count = 0;
  for (const std::string& number : Pgr4FriendsNumbers()) {
    if (count == most) break;
    if (const uint64_t player = pgr4::online::PlayerBits(number))
      Put64(base, at + 8 * count++, kAccountKind << 48 | player);
  }
  ctx.r3.u64 = count;
}

// XUserCreateStatsEnumeratorByRank(title, first rank, rows, boards, which, size, handle). The screens only
// ever begin at the first: the middle and the last (sub_8263DF38, steps 5 and 6) are for a view none asks for.
REX_EXTERN(__imp__sub_826B0C60);
REX_HOOK_RAW(sub_826B0C60) {
  if (!g_reading) return __imp__sub_826B0C60(ctx, base);
  if (ctx.r4.u32 > 1) {
    REXLOG_WARN("PGR4 online: FAULT: a leaderboard asked from rank {}", ctx.r4.u32);
    ctx.r3.u64 = kFailed;
    return;
  }
  ctx.r3.u64 = Enumerate(base, BoardView::kBest, ctx.r5.u32, ctx.r6.u32, ctx.r7.u32, ctx.r8.u32, ctx.r9.u32);
}

// XUserCreateStatsEnumeratorByXuid(title, player, rows, boards, which, size, handle): player 1 alone.
REX_EXTERN(__imp__sub_826B0CC0);
REX_HOOK_RAW(sub_826B0CC0) {
  if (!g_reading) return __imp__sub_826B0CC0(ctx, base);
  ctx.r3.u64 = Enumerate(base, BoardView::kAround, ctx.r5.u32, ctx.r6.u32, ctx.r7.u32, ctx.r8.u32, ctx.r9.u32);
}

// XEnumerate(handle, buffer, size, how many, overlapped).
REX_EXTERN(__imp__sub_826B1810);
REX_HOOK_RAW(sub_826B1810) {
  const auto boards = g_reading ? Served() : nullptr;
  if (!boards || !ctx.r3.u32 || ctx.r3.u32 != g_asked.handle) return __imp__sub_826B1810(ctx, base);
  Asked asked = std::exchange(g_asked, {});
  const uint32_t at = ctx.r4.u32, size = ctx.r5.u32, overlapped = ctx.r7.u32;
  if (!at || !overlapped || size < RoomFor(asked.rows, asked.columns.size())) {
    ctx.r3.u64 = kInvalid;
    return;
  }
  if (Pgr4P2Probe())
    REXLOG_INFO("PGR4 online probe: leaderboard {}: asked for {}, {} rows, {} columns", NumberName(asked.board),
                asked.view == BoardView::kBest ? "the best" : "this player's surroundings", asked.rows,
                asked.columns.size());
  Read(base, boards, overlapped, at, size, asked.board, asked.view, {}, std::move(asked.columns), asked.rows);
  ctx.r3.u64 = kPending;
}

// --- The ghosts (step 8b) --------------------------------------------------------------------------------
//
// The game's own way, from end to end: at a solo event's end, a result better than the player's note has its
// rank asked for (sub_825338A8), and from 1 to 100 its replay is made into a file (sub_82533B28) and stored
// under the leaderboard's number (sub_828A73A8); the ghosts' manager reads it back from there by the player
// (sub_825ED890, sub_828AA040, then sub_825ECFD8). Only what XStorage did is ours.
namespace {
constexpr uint32_t kGhostPlace = 0x50344748;  // "P4GH": a server path of ours, then the board and the player
constexpr uint32_t kLeaderboardFacility = 1;  // XSTORAGE_FACILITY_GAME_CLIP
constexpr uint32_t kPathMost = 0x104;
constexpr uint32_t kReplays = 0x82AEA980, kCars = 0x82B584A8;
constexpr uint32_t kDownload = 0x82A42AB0, kGhostBuffer = 0x82BFC6C0;
std::atomic<uint32_t> g_ghost_board{0};  // of the last result whose rank was asked for, and its note
std::atomic<int64_t> g_ghost_note{0};
thread_local bool t_ghost_asked = false;  // in the ghosts' screens' own questions

// A path the game only hands back.
void PutPlace(uint8_t* base, uint32_t path, uint32_t board, uint64_t player) {
  Put32(base, path, kGhostPlace);
  Put32(base, path + 4, board);
  Put64(base, path + 8, player);
}
bool IsPlace(const uint8_t* base, uint32_t path) { return path && Be32(base, path) == kGhostPlace; }
}  // namespace

// XUserEstimateRankForRating(count, what, size, answer, overlapped). The game waits for the answer, then only
// looks whether the rank is worth a ghost. Answered at once with the first: the result and its ghost go
// through the leaderboards' thread, which sees the true rank as it sends it (Boards::Ghost).
REX_EXTERN(__imp__sub_8272C230);
REX_HOOK_RAW(sub_8272C230) {
  if (!Pgr4OnlineBoards()) return __imp__sub_8272C230(ctx, base);
  const uint32_t what = ctx.r4.u32, answer = ctx.r6.u32, overlapped = ctx.r7.u32;
  const bool one = ctx.r3.u32 == 1 && ctx.r5.u32 >= 12 && what && answer && overlapped;
  if (!one || !Pgr4GhostsServed() || !Pgr4BoardsReady() || PlayersHere(base) != 1) {
    g_ghost_board = 0;
    ctx.r3.u64 = kFailed;  // the game goes on at once without a ghost
    return;
  }
  g_ghost_board = Be32(base, what);
  g_ghost_note = int64_t(Be64(base, what + 4));
  if (Pgr4P2Probe())
    REXLOG_INFO("PGR4 online probe: leaderboard {}: a ghost to make of note {}", NumberName(g_ghost_board),
                g_ghost_note.load());
  Pgr4OnlineEnd(base, Pgr4OnlineBegin(base, overlapped, "a ghost's rank"), 0, [&] {
    Put32(base, answer, 1);
    Put32(base, answer + 4, answer + 8);
    Put32(base, answer + 8, 1);
  });
  ctx.r3.u64 = kPending;
}

// XStorageBuildServerPath(user, facility, information, its size, name, path, its size).
REX_EXTERN(__imp__sub_8272CA08);
REX_HOOK_RAW(sub_8272CA08) {
  if (!Pgr4OnlineBoards() || !Pgr4GhostsServed() || ctx.r4.u32 != kLeaderboardFacility || !ctx.r5.u32 ||
      !ctx.r8.u32 || !ctx.r9.u32 || Be32(base, ctx.r9.u32) < kPathMost)
    return __imp__sub_8272CA08(ctx, base);
  PutPlace(base, ctx.r8.u32, Be32(base, ctx.r5.u32), 0);
  ctx.r3.u64 = 0;
}

// XStorageBuildServerPathByXuid(player, facility, information, its size, name, path, its size).
REX_EXTERN(__imp__sub_8272CAC0);
REX_HOOK_RAW(sub_8272CAC0) {
  if (!Pgr4OnlineBoards() || !Pgr4GhostsServed() || ctx.r4.u32 != kLeaderboardFacility || !ctx.r5.u32 ||
      !ctx.r8.u32 || !ctx.r9.u32 || Be32(base, ctx.r9.u32) < kPathMost)
    return __imp__sub_8272CAC0(ctx, base);
  PutPlace(base, ctx.r8.u32, Be32(base, ctx.r5.u32), ctx.r3.u64 & kPlayerMask);
  ctx.r3.u64 = 0;
}

// XStorageUploadFromMemory(user, path, size, bytes, overlapped): the game frees its bytes once answered.
REX_EXTERN(__imp__sub_8272BF98);
REX_HOOK_RAW(sub_8272BF98) {
  const uint32_t path = ctx.r4.u32, size = ctx.r5.u32, from = ctx.r6.u32, overlapped = ctx.r7.u32;
  if (!IsPlace(base, path)) return __imp__sub_8272BF98(ctx, base);
  const uint32_t board = Be32(base, path + 4), asked = g_ghost_board.exchange(0);
  const auto boards = Served();
  if (!boards || !from || !size || !overlapped || board != asked) {
    REXLOG_WARN("PGR4 online: FAULT: leaderboard {}: a ghost of {} bytes not taken, asked for {}",
                NumberName(board), size, NumberName(asked));
    ctx.r3.u64 = kFailed;
    return;
  }
  REXLOG_INFO("PGR4 online: leaderboard {}: a ghost of {} bytes, note {}", NumberName(board), size,
              g_ghost_note.load());
  boards->Ghost(board, g_ghost_note, std::string(reinterpret_cast<const char*>(base + from), size));
  Pgr4OnlineEnd(base, Pgr4OnlineBegin(base, overlapped, "a ghost"), 0);
  ctx.r3.u64 = kPending;
}

// XStorageDownloadToMemory(user, path, room, bytes, results' size, results, overlapped). Results: how many
// bytes, whose, when; the game reads the first alone.
REX_EXTERN(__imp__sub_8272BA28);
REX_HOOK_RAW(sub_8272BA28) {
  const uint32_t path = ctx.r4.u32, room = ctx.r5.u32, to = ctx.r6.u32, results = ctx.r8.u32,
                 overlapped = ctx.r9.u32;
  if (!IsPlace(base, path)) return __imp__sub_8272BA28(ctx, base);
  const uint32_t board = Be32(base, path + 4);
  const uint64_t player = Be64(base, path + 8);
  const auto boards = Served();
  if (!boards || !player || !to || !results || !overlapped || ctx.r7.u32 < 0x14) {
    ctx.r3.u64 = kFailed;
    return;
  }
  if (Pgr4P2Probe())
    REXLOG_INFO("PGR4 online probe: leaderboard {}: a ghost asked for, room for {} bytes", NumberName(board), room);
  const uint64_t request = Pgr4OnlineBegin(base, overlapped, "a ghost");
  boards->ReadGhost(board, player, [request] { return Pgr4OnlineWaited(request); },
                    [=](StoreResult result, const std::string& file) {
                      const bool good = result == StoreResult::kDone && file.size() <= room;
                      Pgr4OnlineEnd(base, request, good ? 0 : kFailed, [&] {
                        if (!good) return;
                        std::memcpy(base + to, file.data(), file.size());
                        Put32(base, results, uint32_t(file.size()));
                        Put64(base, results + 4, kAccountKind << 48 | player);
                      });
                    });
  ctx.r3.u64 = kPending;
}

// Whether a user has a right (sub_82651748, 0: they have it): player-made content, 0x200, which PGR on Demand
// asks for too (sub_82651178, sub_8263CE34). Given to the two questions of the ghosts' screens alone.
REX_EXTERN(__imp__sub_82651748);
REX_HOOK_RAW(sub_82651748) {
  if (!t_ghost_asked) return __imp__sub_82651748(ctx, base);
  ctx.r3.u64 = 0;
}
REX_EXTERN(__imp__sub_825ED890);  // XboxLive.StartGameClipDownload
REX_HOOK_RAW(sub_825ED890) {
  t_ghost_asked = Pgr4OnlineBoards() && Pgr4GhostsServed();
  __imp__sub_825ED890(ctx, base);
  t_ghost_asked = false;
}
REX_EXTERN(__imp__sub_825E15C0);  // Profile.CanViewUserCreatedContent
REX_HOOK_RAW(sub_825E15C0) {
  t_ghost_asked = Pgr4OnlineBoards() && Pgr4GhostsServed();
  __imp__sub_825E15C0(ctx, base);
  t_ghost_asked = false;
}

// A ghost's file as the game will read it (sub_824EED88, sub_824E8330, sub_824EB020, sub_824E1838,
// sub_824E1EB0). It takes the sizes in there at their word and steps from one packet to the next by its kind,
// 0 bytes for one it does not know: a file from another player is looked through before it gets that far.
REX_EXTERN(sub_829482E0);  // (inflater, 1): made ready
REX_EXTERN(sub_82948358);  // (inflater, from, its size, to, its size): as the game inflates a block
REX_EXTERN(sub_829482C8);  // (inflater): over
REX_EXTERN(sub_8231B498);  // (cars, number): that car, 0 without it
namespace {
class GhostReader {
 public:
  GhostReader(PPCContext& ctx, uint8_t* base, uint32_t from, uint32_t size)
      : ctx_(ctx), saved_(ctx), base_(base), at_(from), end_(from + size), size_(size) {}
  ~GhostReader() {
    if (room_) rex::system::kernel_memory()->SystemHeapFree(room_);
    ctx_ = saved_;
  }

  // What is wrong with it; empty: nothing.
  std::string Fault() {
    if (size_ < 0x14 + kHead + kCar) return "too short";
    if (const uint32_t version = Be32(base_, at_); version != kVersion) return fmt::format("version {}", version);
    at_ += 0x14;
    const uint32_t said = Be32(base_, at_) & 0xFFFFFFF, cars = Be32(base_, at_ + 0xC) >> 5 & 0xF;
    packed_ = Be32(base_, at_ + 0x10) >> 30 & 1;
    if (said != size_) return fmt::format("{} bytes, not {}", size_, said);
    if (cars != 1) return fmt::format("{} cars", cars);
    at_ += kHead;
    const uint32_t car = Be32(base_, at_ + 4);
    if (!Call(sub_8231B498, kCars, car)) return fmt::format("car {} is not here", car);
    at_ += kCar;
    room_ = rex::system::kernel_memory()->SystemHeapAlloc(kInflater + kPackets);
    if (!room_) return "no memory";
    uint32_t packets = 0, kind = 0;
    if (!Word(frames_) || !Word(packets) || !packets || packets > kPackets || !Block(packets)) return "its packets";
    if (!Walk(packets)) return "a packet";
    if (!Word(kind) || kind > 1) return "its kind";
    uint32_t streams = 0;
    for (uint32_t i = 0; i < (kind ? 7u : 4u); ++i) {
      uint32_t first = 0, second = 0;
      // Without one of the two, the game makes no room for either; the first kind always has both.
      if (!Word(first) || !Word(second) || !first != !second || (!kind && !first)) return "a stream's size";
      if (first > kStreams || second > kStreams || (streams += first + second) > kStreams) return "its streams";
      if (first && (!Block(first) || !Block(second))) return "a stream";
    }
    if (at_ != end_) return fmt::format("{} bytes too many", end_ - at_);
    streams_ = streams;
    packets_ = packets;
    return {};
  }
  std::string Seen() const {
    return fmt::format("{} bytes, {} ticks, packets of {}, streams of {}", size_, frames_, packets_, streams_);
  }

 private:
  static constexpr uint32_t kVersion = 15, kHead = 0x138, kCar = 0x78;  // as this game writes them
  // Its own room for them as it records (ReplaySystem.MemoryAllocation.TotalPacketStreamSizeInKB and
  // TotalControlStreamSizeInKB).
  static constexpr uint32_t kPackets = 256 << 10, kStreams = 128 << 10;
  static constexpr uint32_t kInflater = 0x80;  // sub_824FC880 has 112 bytes of its stack for it

  bool Word(uint32_t& value) {
    if (end_ - at_ < 4) return false;
    value = Be32(base_, at_);
    at_ += 4;
    return true;
  }
  template <typename... Args>
  uint32_t Call(PPCFunc* function, Args... args) {
    ctx_ = saved_;
    PPCRegister* const into[] = {&ctx_.r3, &ctx_.r4, &ctx_.r5, &ctx_.r6, &ctx_.r7};
    size_t i = 0;
    ((into[i++]->u64 = args), ...);
    function(ctx_, base_);
    return ctx_.r3.u32;
  }
  // The next block, of `size` bytes once inflated: into the room.
  bool Block(uint32_t size) {
    uint32_t bytes = size;
    bool inflate = false;
    if (packed_) {
      if (end_ - at_ < 5) return false;
      inflate = base_[at_] != 0;
      bytes = Be32(base_, at_ + 1);
      at_ += 5;
      if (!inflate && bytes != size) return false;
    }
    if (end_ - at_ < bytes) return false;
    const uint32_t from = at_, to = room_ + kInflater;
    at_ += bytes;
    if (!inflate) {
      std::memcpy(base_ + to, base_ + from, size);
      return true;
    }
    Call(sub_829482E0, room_, 1);
    const bool good = Call(sub_82948358, room_, from, bytes, to, size) & 0xFF;
    Call(sub_829482C8, room_);
    return good;
  }
  bool Walk(uint32_t packets) const {  // sub_824ECCE0; the first kind is only in files older than ours
    uint32_t at = 0;
    while (at < packets) {
      const uint8_t kind = base_[room_ + kInflater + at];
      if (kind == 1 || kind > 13) return false;
      at += kind == 0 || kind == 13 ? 0x20 : 8;
    }
    return at == packets;
  }

  PPCContext& ctx_;
  const PPCContext saved_;
  uint8_t* const base_;
  uint32_t at_, end_, size_, room_ = 0, frames_ = 0, packets_ = 0, streams_ = 0;
  bool packed_ = false;
};
}  // namespace

// XboxLive.ContinueGameClipDownload: a file that is not a ghost is one of no size, which it refuses.
REX_EXTERN(__imp__sub_825ECFD8);
REX_HOOK_RAW(sub_825ECFD8) {
  const uint32_t download = Be32(base, kDownload), buffer = Be32(base, kGhostBuffer);
  if (download && base[download + 5] && buffer && Be32(base, Be32(base, download + 0xC) + 4) == 0) {
    if (const uint32_t size = Be32(base, download + 0x14); size && size <= pgr4::online::kGhostMost) {
      std::string fault, seen;
      {
        GhostReader reader(ctx, base, buffer, size);
        fault = reader.Fault();
        seen = reader.Seen();
      }
      if (fault.empty()) {
        REXLOG_INFO("PGR4 online: a ghost is here: {}", seen);
      } else {
        REXLOG_WARN("PGR4 online: a ghost not taken: {} ({})", fault, seen);
        Put32(base, download + 0x14, 0);
      }
    }
  }
  __imp__sub_825ECFD8(ctx, base);
}

// Local change (28/12/2026): a leaderboard's rank is drawn as a number, 0 for a friend without a result there,
// whom the friends' view names all the same: the game's own dash instead (IDS_NA, "-" in its 13 languages). The
// rank is the only number of these lists (GUIBank.lua and ChooseFromLeaderboard.lua: the first column a NUMBER,
// the others texts), and sub_825BE190 (buffer, number) is how the list writes one.
namespace {
constexpr uint32_t kListName = 0x90D0, kLocManager = 0x82CA178C, kIdsNa = 0xA863E0A6;
constexpr const char* kRankLists[] = {"0.TIMEATTACK.LEADERBOARD", "0.PGR_ARCADE.LEADERBOARD",
                                      "0.WORLD_CHALLENGE.LEADERBOARD", "0.TESTTRACK.LEADERBOARD",
                                      "0.ONLINE_CAREER.LEADERBOARD"};
thread_local bool t_ranks = false;           // a list of ranks is being drawn
thread_local int t_dashes = 0, t_ranked = 0;  // its rows so far
}  // namespace
REX_EXTERN(sub_8289B1D0);          // (texts, identifier): a text of the game's
REX_EXTERN(__imp__sub_825BE190);
REX_HOOK_RAW(sub_825BE190) {
  if (!t_ranks) return __imp__sub_825BE190(ctx, base);
  if (ctx.r4.u32) {
    ++t_ranked;
    return __imp__sub_825BE190(ctx, base);
  }
  const PPCContext saved = ctx;
  ctx.r3.u64 = kLocManager;
  ctx.r4.u64 = kIdsNa;
  sub_8289B1D0(ctx, base);
  const uint32_t dash = ctx.r3.u32;
  ctx = saved;
  if (!dash) return __imp__sub_825BE190(ctx, base);
  ++t_dashes;
  ctx.r3.u64 = dash;
}

REX_EXTERN(__imp__sub_82898EA0);  // (list): drawn
REX_HOOK_RAW(sub_82898EA0) {
  const char* name = reinterpret_cast<const char*>(base + ctx.r3.u32 + kListName);
  const bool ranks = REXCVAR_GET(pgr4_online_unranked_dash) && (Pgr4Online() || Pgr4OnlineBoards()) &&
                     std::any_of(std::begin(kRankLists), std::end(kRankLists),
                                 [&](const char* list) { return std::strcmp(name, list) == 0; });
  if (!ranks) return __imp__sub_82898EA0(ctx, base);
  t_ranks = true;
  t_dashes = t_ranked = 0;
  __imp__sub_82898EA0(ctx, base);
  t_ranks = false;
  static int dashes = -1, ranked = -1;
  if (Pgr4P2Probe() && (std::exchange(dashes, t_dashes) != t_dashes || ranked != t_ranked))
    REXLOG_INFO("PGR4 online probe: {}: {} ranks drawn, {} dashes", name, ranked = t_ranked, t_dashes);
}
