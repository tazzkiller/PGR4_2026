// pgr4_online.h.
#include "pgr4_online.h"

#include <windows.h>

#include <bcrypt.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <string_view>
#include <vector>

#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/logging.h>
#include <rex/runtime.h>
#include <rex/system/kernel_state.h>
#include <rex/system/xam/user_profile.h>
#include <rex/system/xmemory.h>

#include "online/epic_service.h"
#include "online/levels.h"
#include "online/link.h"
#include "pgr4_online_boards.h"
#include "pgr4_online_friends.h"
#include "pgr4_online_ids.h"  // made by CMakeLists.txt in the build folder
#include "pgr4_online_sessions.h"

REXCVAR_DECLARE(bool, pgr4_online);          // src/pgr4_profile.cpp
REXCVAR_DECLARE(int32_t, pgr4_online_test);  // src/pgr4_profile.cpp
REXCVAR_DECLARE(std::string, pgr4_online_service);  // src/pgr4_profile.cpp
REXCVAR_DEFINE_BOOL(pgr4_online_any_port, true, "PGR4",
                    "Online, a port of the game held by another program is replaced by any free one");
bool Pgr4P2Probe();                  // src/pgr4_profile.cpp: development, pgr4_native_capture_dir set

REX_EXTERN(sub_828A1A90);  // (accounts, flags): the signed-in users read into the game's table
REX_EXTERN(sub_82652DB0);  // (player): Profile.Setup, a new profile
REX_EXTERN(sub_826504C8);  // (player): Profile.AddGameDefaults, from the user's own settings
REX_EXTERN(sub_826568A0);  // (player): ... and what every new profile owns
REX_EXTERN(sub_82650118);  // (player, wheel): the controller layout chosen
REX_EXTERN(sub_82311C20);  // (input, index, layout)
REX_EXTERN(sub_8230FE08);  // (input, index, vibration)
REX_EXTERN(sub_828A2690);  // (network, wait): this console's address read again

namespace {

// The game's table of the signed-in users: 4 entries of 0x48 bytes at *(kAccounts + 0x14).
constexpr uint32_t kAccounts = 0x82A7E7A8, kAccountBytes = 0x48;
constexpr uint32_t kSerial = 0x30, kState = 0x3C, kGuest = 0x41, kPrivileges = 0x28;
// The game's players, each with a copy of its user's entry at kHeader and its whole profile.
constexpr uint32_t kPlayers = 0x82BFE2B0, kPlayerBytes = 0x22AA0, kHeader = 0x10;
// In a player: the achievements' state (sub_8264DC20, sub_8264E018), which an asynchronous read may
// still be writing: left alone. Its last field used is at +0x3B0.
constexpr uint32_t kAchievements = 0x21150, kAchievementsEnd = kAchievements + 0x3B4;
constexpr uint32_t kSecondPlayer = 0x82C88E54;  // the index of the split screen's player 2, or -1
constexpr uint32_t kInput = 0x82A90680, kInputBytes = 0x760;
// sub_828A27D8 and XboxLive.HasNetworkConnection (sub_825ECB68): an address, a cable.
constexpr uint32_t kNetwork = 0x82A7E7D0, kHasAddress = 0x82A7E7D9, kHasCable = 0x82A7E7DA;

uint32_t Be32(const uint8_t* base, uint32_t a) {
  return rex::memory::load_and_swap<uint32_t>(base + a);
}
uint64_t Be64(const uint8_t* base, uint32_t a) {
  return rex::memory::load_and_swap<uint64_t>(base + a);
}
uint32_t Player(uint32_t index) { return kPlayers + index * kPlayerBytes; }

rex::system::KernelState* Kernel() {
  rex::Runtime* runtime = rex::Runtime::instance();
  return runtime ? runtime->kernel_state() : nullptr;
}

bool g_offered = false;
int32_t g_test = 0;                  // development: pgr4_online_test's made-up account
bool g_line = false;                 // Pgr4OnlineLine
std::atomic<bool> g_boards{false};   // Pgr4OnlineBoards
std::filesystem::path g_user_folder;  // development: the saves looked at

// A player other than player 1 who was signed in with a profile of their own when the game went
// online: put back when it goes offline.
struct Kept {
  uint64_t serial = 0;  // of the sign-in it belongs to
  std::vector<uint8_t> player;
  uint64_t save = 0;  // development: the save files' hash
};
Kept g_kept[4];

uint64_t Hash(const void* data, size_t size, uint64_t h = 0xCBF29CE484222325ull) {
  for (size_t i = 0; i < size; ++i)
    h = (h ^ static_cast<const uint8_t*>(data)[i]) * 0x100000001B3ull;
  return h;
}

// Development: every file of the user's save folder, names and contents.
uint64_t SaveHash(uint32_t index) {
  const auto* profile = Kernel()->user_profile(index);
  if (!profile) return 0;
  char xuid[17];
  std::snprintf(xuid, sizeof(xuid), "%016llX", static_cast<unsigned long long>(profile->xuid()));
  uint64_t h = 0;
  std::error_code ec;
  for (auto it = std::filesystem::recursive_directory_iterator(g_user_folder / xuid, ec);
       !ec && it != std::filesystem::recursive_directory_iterator(); it.increment(ec)) {
    std::error_code file_ec;
    if (!it->is_regular_file(file_ec)) continue;
    std::ifstream in(it->path(), std::ios::binary);
    const std::string bytes((std::istreambuf_iterator<char>(in)), {});
    const std::u8string name = it->path().u8string();
    h += Hash(bytes.data(), bytes.size(), Hash(name.data(), name.size()));  // in any order
  }
  return h;
}

// Development: each player as the game has it. Never a name or an identifier, only its kind.
void LogPlayers(const uint8_t* base, const char* when) {
  if (!Pgr4P2Probe()) return;
  for (uint32_t i = 0; i < 4; ++i) {
    const uint32_t entry = Be32(base, kAccounts + 0x14) + i * kAccountBytes;
    const uint32_t header = Player(i) + kHeader;
    if (!Be32(base, entry + kState) && !Be32(base, header + kState)) continue;
    REXLOG_INFO("PGR4 online probe: {}: player {}: state {} (user {}), identifier kind {:04X} (user "
                "{:04X}), guest {} (user {}), privileges {:04X}, sign-in {} (user {}), profile {:016X}",
                when, i + 1, Be32(base, header + kState), Be32(base, entry + kState),
                uint32_t(Be64(base, header) >> 48), uint32_t(Be64(base, entry) >> 48),
                base[header + kGuest], base[entry + kGuest],
                rex::memory::load_and_swap<uint16_t>(base + header + kPrivileges),
                Be64(base, header + kSerial), Be64(base, entry + kSerial),
                Hash(base + header + kAccountBytes,
                     kAchievements - kHeader - kAccountBytes));
  }
}

// The users read again by the game's own function, then each player's entry copied as sub_826559A0
// does each frame on a silent change of state (Profile.IgnoreGamerProfileStateChanges): the same
// sign-in only. Without it, the game takes the change for a lost connection and goes to its title.
// Somebody who has signed in since the game's own last look is put back unseen: only the first look at them
// says so (sub_828A1A90, 0x80), and it is on that word that sub_826559A0 goes back to the title.
void ReadUsersAgain(PPCContext& ctx, uint8_t* base) {
  static uint32_t flags = 0;
  if (!flags) flags = rex::system::kernel_memory()->SystemHeapAlloc(0x20);
  if (!flags) return;
  std::memset(base + flags, 0, 0x20);
  const uint32_t entries = Be32(base, kAccounts + 0x14);
  const std::vector<uint8_t> seen(base + entries, base + entries + 4 * kAccountBytes);
  const PPCContext saved = ctx;
  ctx.r3.u64 = kAccounts;
  ctx.r4.u64 = flags;
  sub_828A1A90(ctx, base);
  ctx = saved;
  for (uint32_t i = 0; i < 4; ++i) {
    const uint32_t entry = entries + i * kAccountBytes;
    if (!Be32(seen.data(), i * kAccountBytes + kState) && Be32(base, entry + kState)) {
      std::memcpy(base + entry, seen.data() + i * kAccountBytes, kAccountBytes);
      REXLOG_INFO("PGR4 online: player {} has just signed in: the game's to notice", i + 1);
      continue;
    }
    const uint32_t header = Player(i) + kHeader;
    const uint32_t state = Be32(base, header + kState);
    if ((state == 1 || state == 2) && Be32(base, entry + kState) &&
        Be64(base, header + kSerial) == Be64(base, entry + kSerial))
      std::memcpy(base + header, base + entry, kAccountBytes);
  }
}

// What the player's profile sets on the controllers, as Profile.SetCoop (sub_825E2010) does.
void ApplyController(PPCContext& ctx, uint8_t* base, uint32_t index) {
  if (Be32(base, kSecondPlayer) != index) return;
  const PPCContext saved = ctx;
  ctx.r3.u64 = Player(index);
  ctx.r4.u64 = base[kInput + 0x699 + index * kInputBytes] == 2 ? 1 : 0;
  sub_82650118(ctx, base);
  const uint64_t layout = ctx.r3.u64;
  ctx = saved;
  ctx.r3.u64 = kInput;
  ctx.r4.u64 = index;
  ctx.r5.u64 = layout;
  sub_82311C20(ctx, base);
  ctx = saved;
  ctx.r3.u64 = kInput;
  ctx.r4.u64 = index;
  ctx.r5.u64 = base[Player(index) + 0x2054F];
  sub_8230FE08(ctx, base);
  ctx = saved;
}

// A guest of player 1, as the game makes one (Profile.Setup, Intro\ProfileLoad.lua, then
// Profile.AddGameDefaults, Intro\ProfileChooseHelmet.lua): nothing read from the save, nothing written to it.
void MakeGuest(PPCContext& ctx, uint8_t* base, uint32_t index) {
  Kept& kept = g_kept[index];
  const uint8_t* player = base + Player(index);
  kept.serial = Be64(base, Player(index) + kHeader + kSerial);
  kept.player.assign(player, player + kPlayerBytes);
  kept.save = Pgr4P2Probe() ? SaveHash(index) : 0;
  const PPCContext saved = ctx;
  for (PPCFunc* step : {&sub_82652DB0, &sub_826504C8, &sub_826568A0}) {
    ctx = saved;
    ctx.r3.u64 = Player(index);
    step(ctx, base);
  }
  ctx = saved;
  ApplyController(ctx, base, index);
}

void PutBack(PPCContext& ctx, uint8_t* base, uint32_t index) {
  Kept kept = std::exchange(g_kept[index], {});
  if (kept.player.empty()) return;
  const uint32_t player = Player(index), header = player + kHeader;
  if (!Be32(base, header + kState) || Be64(base, header + kSerial) != kept.serial) {
    REXLOG_INFO("PGR4 online: player {} signed out or in again since: their profile is the game's to load",
                index + 1);
    return;
  }
  const auto put = [&](uint32_t from, uint32_t to) {
    std::memcpy(base + player + from, kept.player.data() + from, to - from);
  };
  put(0, kHeader);
  put(kHeader + kAccountBytes, kAchievements);
  put(kAchievementsEnd, kPlayerBytes);
  ApplyController(ctx, base, index);
  if (Pgr4P2Probe()) {
    const uint64_t save = SaveHash(index);
    REXLOG_INFO("PGR4 online probe: player {}'s save {:016X} -> {:016X}{}", index + 1, kept.save, save,
                save == kept.save ? "" : ": FAULT, changed while a guest");
  }
}

// 0x0009 marks an online account's identifier (KernelState::UserIdentity); then 48 bits of the
// SHA-256 of the account's number, the same on every PC.
uint64_t IdentifierOf(const std::string& number) {
  const uint64_t bits = pgr4::online::PlayerBits(number);  // what the levels are kept by too
  return bits ? 0x0009ull << 48 | bits : 0;
}

pgr4::online::Account AccountNow() {
  if (!g_test) return pgr4::online::LinkedAccount();
  pgr4::online::Account account;
  account.number = "test " + std::to_string(g_test);
  account.name = "Test" + std::to_string(g_test);  // a nickname has no space
  return account;
}
const char* LinkName() {
  return g_test ? "made up (pgr4_online_test)" : NameOf(pgr4::online::CurrentLink());
}

// The game keeps the console's address: online, the one the other players reach it by.
void ReadAddressAgain(PPCContext& ctx, uint8_t* base) {
  const PPCContext saved = ctx;
  ctx.r3.u64 = kNetwork;
  ctx.r4.u64 = 1;
  sub_828A2690(ctx, base);
  ctx = saved;
}

void LeaveBoards(PPCContext& ctx, uint8_t* base, const std::string& name) {
  if (!g_boards) return;
  Kernel()->SetOnlineAccount(0, {});
  g_boards = false;
  ReadUsersAgain(ctx, base);
  Pgr4FriendsJoinReader(base);
  REXLOG_INFO("PGR4 online: the leaderboards left at {}", name);
  LogPlayers(base, "leaderboards left");
}

// Player 1 becomes who they are for the others, their name aside: the solo modes show it, and name the
// ghosts' files by it.
void EnterBoards(PPCContext& ctx, uint8_t* base, const std::string& name) {
  uint32_t players = 0;
  for (uint32_t i = 0; i < 4; ++i) players += Be32(base, Player(i) + kHeader + kState) != 0;
  const auto* profile = Kernel()->user_profile(0);
  if (!Pgr4BoardsReady() || players != 1 || !profile || !Be32(base, Player(0) + kHeader + kState)) {
    LeaveBoards(ctx, base, name);
    if (Pgr4BoardsServed())
      REXLOG_INFO("PGR4 online: without the leaderboards at {}: the account {}, {} players signed in", name,
                  LinkName(), players);
    return;
  }
  const uint64_t identifier = IdentifierOf(AccountNow().number);
  if (Kernel()->online_account() || !identifier) return;
  g_boards = true;
  Kernel()->SetOnlineAccount(identifier, profile->name());
  ReadUsersAgain(ctx, base);
  Pgr4FriendsJoinReader(base);
  const uint32_t first = Player(0) + kHeader;
  if (Be32(base, first + kState) != 2 || Be64(base, first) != identifier) {
    REXLOG_WARN("PGR4 online: player 1 not taken as online (state {}): without the leaderboards",
                Be32(base, first + kState));
    LeaveBoards(ctx, base, name);
    return;
  }
  REXLOG_INFO("PGR4 online: the leaderboards from {} on", name);
  LogPlayers(base, "leaderboards");
}

void GoOffline(PPCContext& ctx, uint8_t* base, const std::string& name) {
  LeaveBoards(ctx, base, name);
  if (!Kernel()->online_account()) return;
  LogPlayers(base, "before offline");
  Kernel()->SetOnlineAccount(0, {});
  Pgr4OnlineSessionsClose();
  ReadAddressAgain(ctx, base);
  ReadUsersAgain(ctx, base);
  Pgr4FriendsJoinReader(base);
  for (uint32_t i = 1; i < 4; ++i) PutBack(ctx, base, i);
  REXLOG_INFO("PGR4 online: offline at {}", name);
  LogPlayers(base, "offline");
}

bool GoOnline(PPCContext& ctx, uint8_t* base, const std::string& name) {
  LeaveBoards(ctx, base, name);
  if (Kernel()->online_account()) return true;  // back from one of its pages
  const pgr4::online::Account account = AccountNow();
  const uint64_t identifier = Pgr4OnlineReady(base) ? IdentifierOf(account.number) : 0;
  if (!identifier || account.number.empty()) {
    REXLOG_INFO("PGR4 online: not ready any more at {}: the account {}, the service {}, address {}, "
                "cable {}",
                name, LinkName(), Pgr4OnlineServiceReady(), base[kHasAddress], base[kHasCable]);
    return false;
  }
  if (!Pgr4OnlineSessionsOpen(account.number)) return false;
  LogPlayers(base, "before online");
  Kernel()->SetOnlineAccount(identifier, account.name);
  ReadAddressAgain(ctx, base);
  ReadUsersAgain(ctx, base);
  Pgr4FriendsJoinReader(base);
  const uint32_t first = Player(0) + kHeader;
  if (Be32(base, first + kState) != 2 || Be64(base, first) != identifier) {
    REXLOG_WARN("PGR4 online: player 1 not taken as online (state {}): offline again",
                Be32(base, first + kState));
    GoOffline(ctx, base, name);
    return false;
  }
  for (uint32_t i = 1; i < 4; ++i)
    if (Be32(base, Player(i) + kHeader + kState) == 2) MakeGuest(ctx, base, i);
  REXLOG_INFO("PGR4 online: online at {}", name);
  LogPlayers(base, "online");
  return true;
}

bool EndsWith(const std::string& s, std::string_view end) {
  if (s.size() < end.size()) return false;
  for (size_t i = 0; i < end.size(); ++i)
    if (std::tolower(static_cast<unsigned char>(s[s.size() - end.size() + i])) !=
        std::tolower(static_cast<unsigned char>(end[i])))
      return false;
  return true;
}

// Whether `name` is a page of one of the solo events that have leaderboards, or one that is not (the others
// stay as the page before: a race, its loading, its results, a popup). The ghosts' own pages, which those
// events lead to, are without them when the ghosts are not served.
enum class BoardsPage { kOther, kIn, kOut };
BoardsPage BoardsPageOf(const std::string& name) {
  const auto has = [&](std::string_view part) {
    return std::search(name.begin(), name.end(), part.begin(), part.end(), [](char a, char b) {
             return std::tolower(static_cast<unsigned char>(a)) == std::tolower(static_cast<unsigned char>(b));
           }) != name.end();
  };
  if (has("PostRaceLeaderboard")) return BoardsPage::kOther;  // over a race
  if (Pgr4GhostsServed() && has("GhostManager\\")) return BoardsPage::kIn;
  for (const char* in : {"PlayTime\\TimeAttack\\", "PGRArcade\\", "WorldChallenge\\", "CareerMode\\TestTrack\\"})
    if (has(in)) return BoardsPage::kIn;
  for (const char* out : {"Intro\\", "CareerMode\\", "GhostManager\\"})
    if (has(out)) return BoardsPage::kOut;
  return BoardsPage::kOther;
}

// Development: the pages where the game must never be online.
void WatchScreen(const uint8_t* base, const std::string& name) {
  if (!Pgr4P2Probe()) return;
  const bool online = Pgr4Online();
  if (g_boards) {
    const uint32_t first = Player(0) + kHeader;
    const bool as_said = BoardsPageOf(name) != BoardsPage::kOut && Be32(base, first + kState) == 2 &&
                         Be64(base, first) == Kernel()->online_account();
    REXLOG_INFO("PGR4 online probe: the leaderboards', script {}{}", name, as_said ? "" : ": FAULT");
  }
  bool local = false;
  for (const char* part : {"SinglePlayerMenu.lua", "SystemLinkMenu.lua", "ProfileLoad.lua",
                           "CareerMode\\", "Arcade\\", "WorldChallenge\\"})
    if (name.find(part) != std::string::npos) local = true;
  if (online && local) REXLOG_WARN("PGR4 online probe: FAULT: online at {}", name);
  if (online) REXLOG_INFO("PGR4 online probe: online, script {}", name);
  // Profile.GamerProfileChanged and Profile.LostXblConnection, which send the game to its title.
  static uint16_t before = 0;
  const uint16_t now = uint16_t(base[0x82C88E5C] << 8 | base[0x82C88E5D]);
  if (now != before)
    REXLOG_INFO("PGR4 online probe: profile changed {}, connection lost {}, {}, at {}", now >> 8,
                now & 0xFF, online ? "online" : "offline", name);
  before = now;
}

}  // namespace

bool Pgr4OnlineOffered() { return g_offered; }
bool Pgr4OnlineBoards() { return g_boards; }

bool Pgr4OnlineReady(const uint8_t* base) {
  return g_offered &&
         (g_test || pgr4::online::CurrentLink() == pgr4::online::LinkState::kConnected) &&
         Pgr4OnlineServiceReady() && base[kHasAddress] && base[kHasCable];
}

bool Pgr4OnlineLine() { return g_line; }

bool Pgr4OnlineTest() { return g_test != 0; }

bool Pgr4OnlineLineChanged(const uint8_t* base) {
  return g_offered && Pgr4OnlineReady(base) != g_line;
}

// bind(socket, address, size). The game asks for its three ports (1000, 1001, 2000) once, as it starts
// (sub_8266A948, sub_826730C0): one held by another program and its network is never made, a party then
// waits without end (27/12/2026). Any free one instead: online, no packet goes through them; the local
// network had none either way, and does not hear the other games through another port.
REX_EXTERN(__imp__sub_8272D488);
REX_HOOK_RAW(sub_8272D488) {
  const PPCContext saved = ctx;
  __imp__sub_8272D488(ctx, base);
  const uint32_t name = saved.r4.u32;
  if (!g_offered || ctx.r3.s32 == 0 || !name || (g_test < 2 && !REXCVAR_GET(pgr4_online_any_port))) return;
  const uint32_t port = base[name + 2] << 8 | base[name + 3];
  ctx = saved;
  base[name + 2] = base[name + 3] = 0;
  __imp__sub_8272D488(ctx, base);
  REXLOG_WARN("PGR4 online: port {} taken by another program: any free one{}", port,
              ctx.r3.s32 ? ", FAULT: none" : " (nobody found on the local network)");
}

void Pgr4StartOnline(rex::Runtime* runtime) {
  if (!runtime || !runtime->kernel_state() || !REXCVAR_GET(pgr4_online)) return;
  // The trials' settings, a made-up account and the test service: in a build folder only, a player's
  // pgr4.toml naming one changes nothing.
  wchar_t path[MAX_PATH * 4] = {};
  GetModuleFileNameW(nullptr, path, DWORD(std::size(path)));
  std::error_code ec;
  const bool build = std::filesystem::exists(std::filesystem::path(path).parent_path() / L"build.ninja", ec);
  if (!pgr4::online::kReleased && !build) return;
  if (build) g_test = std::clamp(REXCVAR_GET(pgr4_online_test), 0, 16);
  if (!g_test && !pgr4::online::kFirebaseApiKey[0]) return;
  g_offered = true;
  g_user_folder = runtime->user_data_root();
  // Development: the other service than the account's own (src/pgr4_profile.cpp).
  const std::string service = build ? REXCVAR_GET(pgr4_online_service) : "";
  const bool epic = service == "epic" || (service != "test" && !g_test);
  if (epic) {
    pgr4::online::EpicSetup ids;
    ids.product = pgr4::online::kEpicProduct;
    ids.sandbox = pgr4::online::kEpicSandbox;
    ids.deployment = pgr4::online::kEpicDeployment;
    ids.client = pgr4::online::kEpicClient;
    ids.secret = pgr4::online::kEpicSecret;
    // A made-up account has nobody's word for it: Epic itself refuses it, a trial's stand-in takes it.
    ids.renew = g_test ? [] { Pgr4OnlineAccount(AccountNow().number, AccountNow().number); }
                       : std::function<void()>(pgr4::online::RenewLink);
    Pgr4OnlineUseEpic(ids);
  }
  REXLOG_INFO("PGR4 online: the service: {}", epic ? "Epic" : "the test one, on this PC alone");
  if (g_test) {
    REXLOG_INFO("PGR4 online: a made-up account, number {} (pgr4_online_test)", g_test);
    if (epic) Pgr4OnlineAccount(AccountNow().number, AccountNow().number);
    return;
  }
  pgr4::online::AccountServer server;
  server.api_key = pgr4::online::kFirebaseApiKey;
  server.log = [](const std::string& line, bool error) {
    if (error)
      REXLOG_WARN("PGR4 online: {}", line);
    else
      REXLOG_INFO("PGR4 online: {}", line);
  };
  pgr4::online::StoreServer friends;
  friends.project = pgr4::online::kFirebaseProject;
  Pgr4FriendsStart(friends, pgr4::online::RenewLink);
  Pgr4BoardsStart(friends, g_user_folder, pgr4::online::RenewLink);
  Pgr4OnlineLevelsStart(friends, pgr4::online::RenewLink);
  pgr4::online::StartLink(g_user_folder, server,
                          [](const pgr4::online::Account& account, const std::string& proof) {
                            Pgr4OnlineAccount(account.number, proof);
                            Pgr4FriendsAccount(account.number, account.name, proof);
                            Pgr4BoardsAccount(account.number, account.name, proof);
                            Pgr4OnlineLevelsAccount(account.number, proof);
                          });
}

bool Pgr4OnlineScreen(PPCContext& ctx, uint8_t* base, const std::string& name) {
  if (!g_offered || !Kernel()) return true;
  bool there = true;
  if (EndsWith(name, "Intro\\XboxLiveMenu.lua")) {
    there = GoOnline(ctx, base, name);
    g_line = there;
  } else if (EndsWith(name, "Shared\\ProcessGameInvite.lua") && Pgr4FriendsJoining(base)) {
    there = GoOnline(ctx, base, name);  // an invitation, from wherever the player was
    if (!there) Pgr4FriendsJoinLost(base);
  } else if (EndsWith(name, "Intro\\MultiPlayerMenu.lua")) {
    GoOffline(ctx, base, name);
    if (!g_test) pgr4::online::AskLinkAgain();
    g_line = Pgr4OnlineReady(base);
    REXLOG_INFO("PGR4 online: PLAY ONLINE {} (the account {}, the service {}, address {}, cable {})",
                g_line ? "shown" : "left out", LinkName(), Pgr4OnlineServiceReady(), base[kHasAddress],
                base[kHasCable]);
  } else if (EndsWith(name, "Intro\\MainMenu.lua") || EndsWith(name, "Intro\\StartScreen.lua")) {
    GoOffline(ctx, base, name);
  } else if (const BoardsPage page = BoardsPageOf(name); page == BoardsPage::kIn) {
    if (!Pgr4Online()) EnterBoards(ctx, base, name);
  } else if (page == BoardsPage::kOut) {
    LeaveBoards(ctx, base, name);
  }
  WatchScreen(base, name);
  return there;
}

// XamUserGetSigninState as the game calls it. Online (2) only for its table of the signed-in users
// (sub_828A1A90, called from 0x828A1B28), which all the rest reads, and for its sessions (sub_828A4360,
// sub_828A44D0 and sub_828A45B0, one after the other). The services it also asks this for (telemetry,
// online storage, friends...) are gone or not served yet: as before for them.
REX_EXTERN(__imp__sub_826B0AE0);
REX_HOOK_RAW(sub_826B0AE0) {
  const uint32_t user = ctx.r3.u32;
  const uint32_t from = uint32_t(ctx.lr);
  __imp__sub_826B0AE0(ctx, base);
  if (from != 0x828A1B2C && from - 0x828A4360u >= 0x308u) return;
  if (!ctx.r3.u32 || user >= 4 || !g_offered) return;
  if (Kernel()->online_account()) ctx.r3.u64 = Kernel()->user_identity(user).signin_state;
}

// (user, privilege, answer): on this system version the game first asks XamUserGetSigninState, and
// says ERROR_NOT_LOGGED_ON for a user who is not online; then XamUserCheckPrivilege. The same table
// alone (0x828A1A90 to 0x828A20D4) goes straight to the second while online.
REX_EXTERN(__imp__sub_826B0AE8);
REX_EXTERN(__imp__XamUserCheckPrivilege);
REX_HOOK_RAW(sub_826B0AE8) {
  if (g_offered && uint32_t(ctx.lr) - 0x828A1A90u < 1604u && Kernel()->online_account()) {
    __imp__XamUserCheckPrivilege(ctx, base);
    return;
  }
  __imp__sub_826B0AE8(ctx, base);
}
