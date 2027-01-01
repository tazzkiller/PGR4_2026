// pgr4_online_sessions.h.
#include "pgr4_online_sessions.h"

#include <windows.h>

#include <bcrypt.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <cmath>
#include <cstring>
#include <deque>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <vector>

#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/logging.h>
#include <rex/runtime.h>
#include <rex/system/kernel_state.h>
#include <rex/system/xevent.h>
#include <rex/system/xmemory.h>

#include "online/epic_service.h"
#include "online/levels.h"
#include "online/service.h"
#include "online/test_service.h"
#include "pgr4_device_signs.h"
#include "pgr4_online.h"
#include "pgr4_online_boards.h"

REXCVAR_DECLARE(std::string, pgr4_online_test_network);  // src/pgr4_profile.cpp
REXCVAR_DECLARE(int32_t, pgr4_online_test_protocol);     // src/pgr4_profile.cpp
// Local change (27/12/2026, docs/plan_en_ligne.md, step 5).
REXCVAR_DEFINE_BOOL(pgr4_online_time_limits, true, "PGR4",
                    "Online, what the console's service always answered in the end: a request without "
                    "an answer for 15 s has failed, a player still not ready after 300 s is left behind");
REXCVAR_DEFINE_BOOL(pgr4_online_keep_room, true, "PGR4",
                    "Online, a player cut from the others does not take their session from its host");
REXCVAR_DEFINE_BOOL(pgr4_online_say_lost, true, "PGR4",
                    "Online, the service lost is told to the game, which goes back to its title screen");
REXCVAR_DEFINE_BOOL(pgr4_online_clear_texts, true, "PGR4",
                    "Online, the game's own texts that say why: other version, network, other players");
REXCVAR_DEFINE_BOOL(pgr4_online_check_chosen, true, "PGR4",
                    "Online, the downloaded content is checked for the session chosen in the list, not "
                    "for the one chosen before");
REXCVAR_DEFINE_BOOL(pgr4_online_same_race, true, "PGR4",
                    "Online, the pgr4_debug_ weather and lighting are left out");
REXCVAR_DEFINE_BOOL(pgr4_online_others_achievements, true, "PGR4",
                    "Online, the achievements won by beating a player who has them: theirs are read, "
                    "not this PC's");
REXCVAR_DEFINE_BOOL(pgr4_online_party_send_out, true, "PGR4",
                    "Online, the leader of a party can send a player out of it, from their card");
// Local change (27/12/2026, docs/plan_en_ligne.md, step 7).
REXCVAR_DEFINE_BOOL(pgr4_online_ranked, true, "PGR4",
                    "Online, the ranked races: the players' levels are kept, and their results counted");
bool Pgr4P2Probe();  // src/pgr4_profile.cpp: development, pgr4_native_capture_dir set

namespace {

using pgr4::online::Levels;
using pgr4::online::PeerId;
using pgr4::online::PlayerLevels;
using pgr4::online::Ranking;
using pgr4::online::Room;
using pgr4::online::RoomId;
using pgr4::online::RoomSettings;
using pgr4::online::Skill;
using pgr4::online::StoreResult;

// The game's own (sub_826590F0): its race session, its party session.
constexpr uint32_t kRaceSession = 0x82A42A90, kPartySession = 0x82A42A94;
// In a session object.
constexpr uint32_t kReady = 0x08, kState = 0x0C, kCreated = 0x2C, kInfoOf = 0x4C, kNonceOf = 0xC8;
// The race's sockets: *(kRaceNet + 0x24) looks for system link games (port 2000), 12 bytes further is
// the race's own (port 1000). The party's: *(kPartyNet + 4), port 1001.
constexpr uint32_t kRaceNet = 0x82A42AF8, kPartyNet = 0x82A42C30;
// XSESSION_INFO: the session's identifier (XNKID, 8), its host's address (XNADDR, 0x24), its key (0x10).
constexpr uint32_t kInfoBytes = 0x3C, kAddressAt = 8, kAddressBytes = 0x24, kKeyAt = 0x2C;
// The longest this game waits for a session it enters, then for the links with the others in it
// (0x82002E60: sub_825D6EA8, sub_825DC788), in ms, given to every answer: it has no limit for the others.
// And the longest the console's service took to register a ranked race (XSessionArbitrationRegister's own
// 300 s, sub_82932EE8), in ms: that request's, and the wait for all the players to be ready.
constexpr uint64_t kAnswerMost = 15000, kStartMost = 300000;
constexpr uint32_t kGivenUp = 4;  // kState: any request of the session failed
constexpr uint32_t kPending = 0x3E5, kFailed = 0x65B, kTooSmall = 0x7A, kInvalid = 0x57;
// XSessionCreate's flags.
constexpr uint32_t kHost = 0x1, kMatchmaking = 0x8, kArbitrated = 0x10, kNoJoinByPresence = 0x200,
                   kNoJoinInProgress = 0x400;
constexpr uint32_t kGameType = 0x800A, kGameMode = 0x800B;
constexpr uint32_t kHostName = 0x40008109, kHostUser = 0x20008107;
constexpr uint32_t kHostMu = 0x30008105, kHostSigma = 0x30008106;  // X_PROPERTY_GAMER_MU, _SIGMA
// A ranked discipline's own board, with its mode below, and what the game reads in it (sub_825E8120,
// sub_82670FA8): the level, the races counted, the mean, the doubt. The results go to 0xFFFF0000 itself:
// the board of the session's own mode.
constexpr uint32_t kBoards = 0xFFFF0000;
constexpr uint16_t kColumnLevel = 61, kColumnGames = 62, kColumnMu = 63, kColumnSigma = 64;
// What it writes there at a championship's end (sub_8254D758): how many are behind (sub_82567928: the same
// for equal points), team (or the player's own number when there are none), how much it counts.
constexpr uint32_t kScore = 0x1000800A, kTeam = 0x1000800B, kWeight = 0x1000800D;
constexpr uint32_t kNobody = 0xFE;  // XSessionMigrateHost on a PC that is not the new host

// What each of the game's searches compares, besides the type and the mode (default.xex, section XMAT:
// CustomRace, OnlineCareer, TournamentElimination).
const std::map<uint32_t, std::vector<uint32_t>> kQueries = {
    {1, {0x10000001, 0x10000002, 0x10000003}}, {2, {0x10000004}}, {3, {0x2000000C, 0x1000000D}}};

// A player's identifier that is a guest's (sub_828A1A90's own test).
bool Guest(uint64_t user) {
  const uint32_t kind = uint32_t(user >> 48);
  return (kind & 0xF) == 9 && (kind & 0xC0);
}

uint32_t Be32(const uint8_t* base, uint32_t a) {
  return rex::memory::load_and_swap<uint32_t>(base + a);
}
uint64_t Be64(const uint8_t* base, uint32_t a) {
  return rex::memory::load_and_swap<uint64_t>(base + a);
}
void Put16(uint8_t* base, uint32_t a, uint16_t v) { rex::memory::store_and_swap<uint16_t>(base + a, v); }
void Put32(uint8_t* base, uint32_t a, uint32_t v) { rex::memory::store_and_swap<uint32_t>(base + a, v); }
void Put64(uint8_t* base, uint32_t a, uint64_t v) { rex::memory::store_and_swap<uint64_t>(base + a, v); }

rex::system::KernelState* Kernel() {
  rex::Runtime* runtime = rex::Runtime::instance();
  return runtime ? runtime->kernel_state() : nullptr;
}

void Random(void* data, size_t size) {
  BCryptGenRandom(nullptr, static_cast<PUCHAR>(data), ULONG(size), BCRYPT_USE_SYSTEM_PREFERRED_RNG);
}

struct Session {
  uint32_t object = 0;  // the game's
  RoomId id = 0;
  uint8_t info[kInfoBytes] = {};
  uint32_t flags = 0, open_slots = 0, private_slots = 0;
  uint32_t user = 0;  // the controller it was made with
  bool ready = false, started = false, listening = false, closed = false;
  bool lost = false;  // its host goes on with the others, without this PC
  bool sent_out = false;  // this PC, by its host: not told to the game yet
  std::map<uint32_t, uint64_t> keys;     // contexts and numbers (sub_828A3748)
  std::vector<uint8_t> description;      // the game's own, 0x78 or 0x38 bytes (sub_828A3848)
  std::map<uint64_t, bool> players;      // whether in a private place
  std::optional<RoomSettings> published;
  // A ranked race's (step 7): its players' levels together, the number it is registered with, its result.
  Skill skill;
  uint64_t race = 0;
  size_t registered = 0;  // the host that registered last alone knows: 0 for the others
  Ranking ranking;
  uint64_t ranked_at = 0;  // the last place given
  bool host() const { return flags & kHost; }
};
using SessionPtr = std::shared_ptr<Session>;

// A request the game waits for: its XOVERLAPPED stays at ERROR_IO_PENDING until it is answered.
struct Request {
  uint32_t overlapped = 0;
  const char* what = "";
  uint32_t handle = 0;  // of the session being made or entered
  uint64_t since = 0;
  uint32_t results = 0;  // a search's
  bool leaving = false;
  uint64_t most = kAnswerMost;
};

struct Found {
  PeerId host;
  std::vector<uint8_t> description;
  bool listed = false;
};

std::mutex g_mutex;  // down to g_measures
std::unique_ptr<pgr4::online::Service> g_service;
std::optional<pgr4::online::EpicSetup> g_use_epic;
pgr4::online::EpicService* g_epic = nullptr;  // g_service, when it is Epic
bool g_test_service = true;  // until Pgr4OnlineUseEpic
bool g_stopped = false;
std::map<uint32_t, SessionPtr> g_sessions;              // by handle
std::map<uint32_t, std::map<uint32_t, uint64_t>> g_keys;  // by object, for a session to come
std::map<uint64_t, Request> g_requests;
uint64_t g_next_request = 1;
std::map<RoomId, Found> g_found;           // the last search's
std::map<uint32_t, uint64_t> g_measures;   // the results being waited for, by address
enum class Trouble { kNone, kNoAnswer, kOtherVersion };
Trouble g_trouble = Trouble::kNone;  // the last search's
bool g_room_kept = false;            // the last session given up: Session::lost
uint64_t g_start_since = 0;          // since when the race waits for a player
std::map<uint64_t, PeerId> g_others;  // each player's PC
uint64_t g_told_at = 0;               // when this PC last said what its players play with
uint8_t g_won = 0;                    // kWon*, this PC's player 1
struct Out {
  std::string nickname;
  uint64_t since = 0;
};
RoomId g_out_of = 0;          // the party this PC leads...
std::map<PeerId, Out> g_out;  // ...and whom it sent out (the game's number of a PC is another in each party)
std::atomic<bool> g_gone{false};     // the service lost, not told to the game yet
std::shared_ptr<Levels> g_levels;    // null: the ranked races are not served

// ---- The packets. The game's headers and its own numbering are left as they are.

// kSay is this program's own, apart from the game's two (01/01/2027): what the sender's first and second players
// play with, a byte each, a Device + 1, 0 without one. A version that does not know it leaves it, and says nothing.
enum Channel : uint8_t { kRace = 0, kParty = 1, kSay = 2 };
constexpr uint64_t kSayEach = 1000;  // ms: a packet may be lost, and a PC may just have come in
constexpr const char* kChannels[] = {"race", "party"};
// The first byte of a packet: its channel, and what its sender's player 1 has won.
constexpr uint8_t kChannelBits = 0x0F, kWon64 = 0x20, kWon65 = 0x40;  // achievements 64, 65
constexpr uint8_t kPart = 0x80;     // a piece: number (2), index, count
constexpr size_t kPartHeader = 5;
constexpr size_t kPieceMax = pgr4::online::kPacketMax - kPartHeader;
constexpr size_t kPartialMost = 32;
// A Windows socket's own receive buffer, which system link has today.
constexpr size_t kWaitingMost = 65536;

struct Packet {
  uint32_t address;
  std::vector<uint8_t> data;
};
struct Partial {
  uint64_t since = 0;
  size_t left = 0;
  std::vector<std::vector<uint8_t>> pieces;
};
struct Counters {
  uint64_t sent = 0, sent_bytes = 0, received = 0, received_bytes = 0, split = 0;
  uint64_t unknown = 0, dropped = 0, malformed = 0;
  size_t largest = 0, waiting = 0;
};
struct Packets {
  std::mutex mutex;
  std::map<PeerId, uint32_t> addresses;
  std::map<uint32_t, PeerId> peers;
  std::deque<Packet> queue[2];
  size_t bytes[2] = {};
  std::map<std::tuple<PeerId, uint8_t, uint16_t>, Partial> partial;
  uint16_t number = 0;
  Counters counters[2];
  std::map<PeerId, uint8_t> won;  // kWon*, from the last packet of each
  std::map<PeerId, std::array<uint8_t, 2>> playing;  // kSay, the last of each
};
Packets g_packets;

// Every PC has an address of its own for the game, in the range no network uses (240.0.0.0/4): the same
// for the packets it sends and those it gets. Under g_packets.mutex.
uint32_t AddressOf(const PeerId& peer) {
  if (const auto it = g_packets.addresses.find(peer); it != g_packets.addresses.end()) return it->second;
  uint32_t h = 2166136261u;
  for (const uint8_t b : peer.bytes) h = (h ^ b) * 16777619u;
  uint32_t address = 0xF0000000u | (h & 0x0FFFFFFFu);
  while (address == 0xF0000000u || address == 0xFFFFFFFFu || g_packets.peers.count(address))
    address = 0xF0000000u | ((address + 1) & 0x0FFFFFFFu);
  g_packets.addresses[peer] = address;
  g_packets.peers[address] = peer;
  return address;
}

// An online XNADDR: the PC's place in the service, and nothing of its network or its card. The game
// makes its machine number from abEnet when inaOnline is 0 (sub_828A2A60).
constexpr uint8_t kAddressMark[4] = {'P', 'G', 'R', '4'};
// This PC's own.
void WriteAddress(uint8_t* to, const PeerId& peer) {
  std::memset(to, 0, kAddressBytes);
  uint32_t address;
  {
    std::lock_guard lock(g_packets.mutex);
    address = AddressOf(peer);
  }
  rex::memory::store_and_swap<uint32_t>(to, address);  // ina
  std::memcpy(to + 10, peer.bytes.data(), 6);          // abEnet
  to[10] = uint8_t((to[10] & 0xFC) | 0x02);            // an address nobody's card has
  std::memcpy(to + 16, kAddressMark, 4);               // abOnline
  std::memcpy(to + 20, peer.bytes.data(), 16);
}
PeerId ReadAddress(const uint8_t* from) {
  PeerId peer;
  if (std::memcmp(from + 16, kAddressMark, 4) == 0) std::memcpy(peer.bytes.data(), from + 20, 16);
  return peer;
}

void Deliver(const PeerId& from, uint8_t channel, std::vector<uint8_t> data) {
  Counters& counters = g_packets.counters[channel];
  if (g_packets.bytes[channel] + data.size() > kWaitingMost) {
    ++counters.dropped;
    return;
  }
  ++counters.received;
  counters.received_bytes += data.size();
  counters.largest = std::max(counters.largest, data.size());
  g_packets.bytes[channel] += data.size();
  g_packets.queue[channel].push_back({AddressOf(from), std::move(data)});
  counters.waiting = std::max(counters.waiting, g_packets.queue[channel].size());
}

// From the service's thread.
void PacketFrom(const PeerId& from, const uint8_t* data, size_t size) {
  std::lock_guard lock(g_packets.mutex);
  const uint8_t channel = size ? data[0] & kChannelBits : 0xFF;
  if (channel == kSay && size >= 3) {
    const std::array<uint8_t, 2> said = {data[1], data[2]};
    auto& known = g_packets.playing[from];
    if (known != said && Pgr4P2Probe())
      REXLOG_INFO("PGR4 online probe: the PC {:08X} plays with {}, its guest {}", AddressOf(from), said[0], said[1]);
    known = said;
  }
  if (channel > kParty) return;
  g_packets.won[from] = data[0] & (kWon64 | kWon65);
  if (!(data[0] & kPart)) {
    if (size > 1) Deliver(from, channel, {data + 1, data + size});
    return;
  }
  const uint8_t index = size > kPartHeader ? data[3] : 0, count = size > kPartHeader ? data[4] : 0;
  if (index >= count || count < 2) {
    ++g_packets.counters[channel].malformed;
    return;
  }
  const uint16_t number = uint16_t(data[1] | data[2] << 8);
  auto& partial = g_packets.partial;
  Partial& whole = partial[{from, channel, number}];
  if (whole.pieces.size() != count) {
    whole = {};
    whole.pieces.resize(count);
    whole.left = count;
    whole.since = GetTickCount64();
  }
  if (!whole.pieces[index].empty()) return;  // repeated
  whole.pieces[index].assign(data + kPartHeader, data + size);
  if (--whole.left == 0) {
    std::vector<uint8_t> all;
    for (const auto& piece : whole.pieces) all.insert(all.end(), piece.begin(), piece.end());
    partial.erase({from, channel, number});
    Deliver(from, channel, std::move(all));
  } else if (partial.size() > kPartialMost) {
    // A piece of the oldest was lost: the packet is, and the game sends again what it must.
    partial.erase(std::min_element(partial.begin(), partial.end(), [](const auto& a, const auto& b) {
      return a.second.since < b.second.since;
    }));
  }
}

// What this PC's player 1 has won so far. Under g_mutex.
void ReadWon() {
  g_won = uint8_t((Kernel()->GetAchievementUnlockTime(64) ? kWon64 : 0) |
                  (Kernel()->GetAchievementUnlockTime(65) ? kWon65 : 0));
}

// The race's or the party's socket, or -1.
int ChannelOf(const uint8_t* base, uint32_t socket) {
  if (const uint32_t pair = Be32(base, kRaceNet + 0x24); pair && socket == pair + 12) return kRace;
  if (const uint32_t party = Be32(base, kPartyNet + 4); party && socket == party) return kParty;
  return -1;
}

// This PC's two players, the second a guest online, in the game's table: the identifier of each.
constexpr uint32_t kLocalPlayers[2] = {0x82C88E50, 0x82C88E54};
constexpr uint32_t kPlayerUsers = 0x82BFE2C0, kPlayerBytes = 0x22AA0;

// To each of the others' PCs, once a second: the lobbies show it on every player's line.
void SayDevices() {
  const uint64_t now = GetTickCount64();
  std::lock_guard lock(g_mutex);
  if (!g_service || (g_told_at && now - g_told_at < kSayEach)) return;
  g_told_at = now;
  const uint8_t packet[3] = {kSay, uint8_t(Pgr4PlayerDevice(0) + 1), uint8_t(Pgr4PlayerDevice(1) + 1)};
  std::vector<PeerId> told;
  for (const auto& [user, peer] : g_others) {
    if (!peer || peer == g_service->Self() || std::find(told.begin(), told.end(), peer) != told.end()) continue;
    told.push_back(peer);
    if (g_service->Near(peer)) g_service->Send(peer, packet, sizeof(packet));
  }
}

// ---- The sessions. All under g_mutex.

const char* NameOf(const uint8_t* base, uint32_t object) {
  if (object == Be32(base, kRaceSession)) return "race";
  if (object == Be32(base, kPartySession)) return "party";
  return "other";
}

SessionPtr SessionOf(uint32_t handle) {
  const auto it = g_sessions.find(handle);
  return it != g_sessions.end() ? it->second : nullptr;
}
SessionPtr SessionWith(RoomId id) {
  for (const auto& [handle, session] : g_sessions)
    if (session->id == id) return session;
  return nullptr;
}

uint64_t Begin(uint8_t* base, uint32_t overlapped, const char* what, uint32_t handle = 0,
               uint64_t most = kAnswerMost) {
  Put32(base, overlapped + 0x18, 0);
  Put32(base, overlapped + 4, 0);
  Put32(base, overlapped, kPending);
  const uint64_t request = g_next_request++;
  g_requests[request] = {
      .overlapped = overlapped, .what = what, .handle = handle, .since = GetTickCount64(), .most = most};
  return request;
}
// False: the game no longer waits for it, and its memory may be something else's by now.
bool Waited(uint64_t request) { return g_requests.count(request) != 0; }
void End(uint8_t* base, uint64_t request, uint32_t error) {
  const auto it = g_requests.find(request);
  if (it == g_requests.end()) return;
  const uint32_t overlapped = it->second.overlapped;
  if (error) REXLOG_WARN("PGR4 online: {}: refused ({:X})", it->second.what, error);
  g_requests.erase(it);
  Put32(base, overlapped + 0x18, error);
  std::atomic_thread_fence(std::memory_order_release);
  Put32(base, overlapped, error);  // last: the game reads the rest once this is no longer pending
}
uint32_t Answer(uint8_t* base, uint32_t overlapped, const char* what, uint32_t error = 0) {
  if (!overlapped) return error;
  End(base, Begin(base, overlapped, what), error);
  return kPending;
}

// kProtocol; development: pgr4_online_test_protocol, to be another version.
uint32_t Protocol() {
  static const int32_t other = REXCVAR_GET(pgr4_online_test_protocol);
  return Pgr4P2Probe() && other > 0 ? uint32_t(other) : pgr4::online::kProtocol;
}

// What the room carries for the others, read back by ReadRoom.
struct RoomHeader {
  uint8_t info[kInfoBytes];
  uint32_t open_slots, private_slots, open_filled, private_filled;
  uint64_t host_user;
  double mu, sigma;  // Session::skill
  char host_name[32];
  uint32_t description_size;
};
static_assert(sizeof(RoomHeader) + 0x78 <= pgr4::online::kRoomDataMax);

void Filled(const Session& session, uint32_t& open, uint32_t& reserved) {
  open = reserved = 0;
  for (const auto& [user, is_private] : session.players) ++(is_private ? reserved : open);
  if (reserved > session.private_slots) {  // the ones too many are in the public places
    open += reserved - session.private_slots;
    reserved = session.private_slots;
  }
}

RoomSettings SettingsOf(const Session& session) {
  RoomHeader header = {};
  std::memcpy(header.info, session.info, kInfoBytes);
  header.open_slots = session.open_slots;
  header.private_slots = session.private_slots;
  Filled(session, header.open_filled, header.private_filled);
  const auto who = Kernel()->user_identity(session.user);
  header.host_user = who.xuid;
  header.mu = session.skill.mu;
  header.sigma = session.skill.sigma;
  who.name.copy(header.host_name, sizeof(header.host_name) - 1);
  header.description_size = uint32_t(session.description.size());
  RoomSettings settings;
  settings.protocol = Protocol();
  settings.keys = session.keys;
  settings.data.resize(sizeof(header) + session.description.size());
  std::memcpy(settings.data.data(), &header, sizeof(header));
  std::copy(session.description.begin(), session.description.end(),
            settings.data.begin() + sizeof(header));
  settings.listed = session.listening;
  const bool closed = !(session.flags & kMatchmaking) ||
                      (session.started && (session.flags & kNoJoinInProgress));
  settings.open = closed ? 0 : session.open_slots - std::min(session.open_slots, header.open_filled);
  return settings;
}

bool ReadRoom(const Room& room, RoomHeader& header, std::vector<uint8_t>& description) {
  const std::vector<uint8_t>& data = room.settings.data;
  if (room.settings.protocol != Protocol() || data.size() < sizeof(header)) return false;
  std::memcpy(&header, data.data(), sizeof(header));
  header.host_name[sizeof(header.host_name) - 1] = 0;
  if (header.description_size != data.size() - sizeof(header) ||
      rex::memory::load_and_swap<uint64_t>(header.info) != room.id)
    return false;
  description.assign(data.begin() + sizeof(header), data.end());
  return true;
}

void Publish(Session& session) {
  if (!session.ready || !session.host() || session.closed || !g_service) return;
  RoomSettings settings = SettingsOf(session);
  if (session.published == settings) return;
  if (Pgr4P2Probe()) {
    std::string text;
    for (const auto& [id, value] : settings.keys) text += fmt::format(" {:X}={}", id, value);
    REXLOG_INFO("PGR4 online probe: a session told to the others: {} public places free, listed {},{} "
                "{} bytes",
                settings.open, settings.listed, text, settings.data.size());
  }
  g_service->Update(session.id, settings);
  session.published = std::move(settings);
}

// The answer to `overlapped`, if it has been waited for too long: the game itself waits for ever. What
// comes later is left alone (Waited).
void AnswerLate(uint8_t* base, uint32_t overlapped) {
  const uint64_t now = GetTickCount64();
  for (auto it = g_requests.begin(); it != g_requests.end(); ++it) {
    const auto [number, request] = *it;
    if (request.overlapped != overlapped) continue;
    if (now - request.since <= request.most) return;
    REXLOG_WARN("PGR4 online: {}: no answer for {} ms", request.what, now - request.since);
    if (request.handle) g_sessions.erase(request.handle);  // as after a refusal: only closed
    if (request.results) {
      g_trouble = Trouble::kNoAnswer;
      g_found.clear();
      Put32(base, request.results + 4, request.results + 8);
      Put32(base, request.results, 0);
    }
    End(base, number, request.results || request.leaving ? 0 : kFailed);
    return;
  }
}

// ---- The party's players: sub_82674328's list, +4 the next one. In each: its PC's address and number, its
// identifier, whether it leads, whether it said goodbye or is silent (its host takes it off then, with all
// those of its PC, and tells the others: sub_826725A8).

constexpr uint32_t kPlayerAddress = 0xAC, kPlayerId = 0xE0, kPlayerPc = 0x110, kPlayerLeads = 0x12A,
                   kPlayerGone = 0x131;
std::vector<uint32_t> PartyPlayers(const uint8_t* base) {
  std::vector<uint32_t> players;
  const uint32_t all = Be32(base, kPartyNet + 0x10);
  if (!all) return players;
  uint32_t left = std::min(Be32(base, all + 0x1EB68), 64u);
  for (uint32_t one = Be32(base, all + 0x1EB60); one && left; one = Be32(base, one + 4), --left)
    players.push_back(one);
  return players;
}
SessionPtr PartyOf(const uint8_t* base) {
  const uint32_t object = Be32(base, kPartySession);
  for (const auto& [handle, session] : g_sessions)
    if (object && session->object == object && session->ready && !session->closed) return session;
  return nullptr;
}
// The entry of player `id` when this PC can send it out, or 0.
uint32_t ToSendOut(const uint8_t* base, uint64_t id) {
  constexpr uint32_t kActive = 1, kChangingHost = 0x1E, kPartyState = 0x34, kIn = 6;
  if (!REXCVAR_GET(pgr4_online_party_send_out) || !g_service || !base[kPartyNet] || !base[kPartyNet + kActive] ||
      base[kPartyNet + kChangingHost] || Be32(base, kPartyNet + kPartyState) != kIn || !PartyOf(base))
    return 0;
  const PeerId self = g_service->Self();
  uint32_t leader = 0, player = 0;
  for (const uint32_t one : PartyPlayers(base)) {
    if (base[one + kPlayerLeads]) leader = one;
    if (Be64(base, one + kPlayerId) == id) player = one;
  }
  if (!leader || !player || base[player + kPlayerGone] || ReadAddress(base + leader + kPlayerAddress) != self)
    return 0;
  const PeerId peer = ReadAddress(base + player + kPlayerAddress);
  const bool other = peer && peer != self && Be64(base, player + kPlayerPc) != Be64(base, leader + kPlayerPc);
  return other ? player : 0;
}
// Whether the request to enter that a socket's `buffer` holds, from the PC at `address`, is of one sent out:
// the mark both functions look for (sub_82670870 and sub_826655C0).
bool SentOutAsks(const uint8_t* base, uint32_t buffer, uint32_t address, const char* what) {
  constexpr uint32_t kEnd = 0x7D8, kMark = 0xA000002F;
  if (Be32(base, buffer + kEnd) - buffer < 12 || Be32(base, buffer + 8) != kMark) return false;
  PeerId from;
  {
    std::lock_guard lock(g_packets.mutex);
    if (const auto it = g_packets.peers.find(address); it != g_packets.peers.end()) from = it->second;
  }
  std::lock_guard lock(g_mutex);
  if (!g_out.count(from)) return false;
  const SessionPtr party = PartyOf(base);
  if (!party || party->id != g_out_of) return false;
  REXLOG_INFO("PGR4 online: a player sent out of the party asks to enter {} without being invited: refused",
              what);
  return true;
}

// ---- The ranked races (step 7): what the console's service did for them, given by src/online/levels.h.

uint16_t Be16(const uint8_t* base, uint32_t a) { return rex::memory::load_and_swap<uint16_t>(base + a); }
void PutReal(uint8_t* base, uint32_t a, double v) { Put64(base, a, std::bit_cast<uint64_t>(v)); }

// The discipline of a ranked race, or 0.
int ModeOf(const Session& session) {
  if (!(session.flags & kArbitrated)) return 0;
  const auto it = session.keys.find(kGameMode);
  const int mode = it != session.keys.end() ? int(it->second) : 0;
  return mode >= pgr4::online::kModeFirst && mode <= pgr4::online::kModeLast ? mode : 0;
}
bool SamePlayer(uint64_t user, uint64_t other) { return ((user ^ other) << 16) == 0; }
constexpr uint64_t kOnlineKind = 0x0009ull << 48;  // of an account's own identifier (pgr4_online.cpp)

// XUserReadStats for the ranked boards. False: not those.
bool AskLevels(PPCContext& ctx, uint8_t* base) {
  constexpr uint32_t kSpecBytes = 0x88, kViewBytes = 0x10, kRowBytes = 0x30, kColumnBytes = 0x18;
  const uint32_t user_count = ctx.r4.u32, users_at = ctx.r5.u32, spec_count = ctx.r6.u32,
                 specs_at = ctx.r7.u32, size_at = ctx.r8.u32, results = ctx.r9.u32,
                 overlapped = ctx.r10.u32;
  if (!user_count || !users_at || !spec_count || !specs_at || !size_at) return false;
  struct Spec {
    uint32_t view;
    std::vector<uint16_t> columns;
  };
  std::vector<Spec> specs;
  uint32_t columns = 0;
  for (uint32_t i = 0; i < spec_count; ++i) {
    const uint32_t spec = specs_at + i * kSpecBytes, count = Be32(base, spec + 4);
    if ((Be32(base, spec) & kBoards) != kBoards || !count || count > 64) return false;
    specs.push_back({Be32(base, spec), {}});
    for (uint32_t j = 0; j < count; ++j) {
      const uint16_t column = Be16(base, spec + 8 + 2 * j);
      if (column < kColumnLevel || column > kColumnSigma) return false;
      specs.back().columns.push_back(column);
    }
    columns += count;
  }
  std::lock_guard lock(g_mutex);
  if (!g_levels) return false;
  const uint32_t size =
      8 + spec_count * (kViewBytes + user_count * kRowBytes) + user_count * columns * kColumnBytes;
  if (!results || Be32(base, size_at) < size) {
    Put32(base, size_at, size);
    ctx.r3.u64 = kTooSmall;
    return true;
  }
  if (!overlapped) {
    ctx.r3.u64 = kInvalid;
    return true;
  }
  std::vector<uint64_t> users, asked;
  for (uint32_t i = 0; i < user_count; ++i) {
    users.push_back(Be64(base, users_at + 8 * i));
    if (!Guest(users.back())) asked.push_back(users.back());  // a guest has the number of who brings them
  }
  std::memset(base + results, 0, size);
  const uint64_t request = Begin(base, overlapped, "levels");
  REXLOG_INFO("PGR4 online: the levels of {} players in {} disciplines: asked{}", user_count, spec_count,
              asked.size() == users.size() ? "" : fmt::format(", {} without an account", users.size() - asked.size()));
  if (Pgr4P2Probe())
    for (size_t i = 0; i < users.size(); ++i)
      REXLOG_INFO("PGR4 online probe: levels: player {}: kind {:04X}, this PC's own {}", i + 1, users[i] >> 48,
                  SamePlayer(users[i], Kernel()->user_identity(0).xuid));
  g_levels->Read(std::move(asked), [base, results, request, users, specs](
                                       StoreResult result, const std::map<uint64_t, PlayerLevels>& levels) {
    std::lock_guard lock(g_mutex);
    if (!Waited(request)) return;
    if (result != StoreResult::kDone) {
      End(base, request, kFailed);
      return;
    }
    uint32_t at = results + 8 + uint32_t(specs.size()) * kViewBytes;
    Put32(base, results, uint32_t(specs.size()));
    Put32(base, results + 4, results + 8);
    std::string text;
    for (size_t i = 0; i < specs.size(); ++i) {
      const uint32_t view = results + 8 + uint32_t(i) * kViewBytes, rows = at;
      at += uint32_t(users.size()) * kRowBytes;
      Put32(base, view, specs[i].view);
      Put32(base, view + 4, uint32_t(users.size()));
      Put32(base, view + 8, uint32_t(users.size()));
      Put32(base, view + 0xC, rows);
      for (size_t j = 0; j < users.size(); ++j) {
        const uint32_t row = rows + uint32_t(j) * kRowBytes;
        Put64(base, row, users[j]);
        // Without a result: a row without columns, and the game's own beginner.
        const auto player = levels.find(users[j]);
        if (player == levels.end()) continue;
        const auto level = player->second.find(int(specs[i].view & 0xFFFF));
        if (level == player->second.end()) continue;
        const pgr4::online::Level& now = level->second;
        text += fmt::format(" player {} in {:X}: {}", j + 1, specs[i].view & 0xFFFF, LevelOf(now.skill));
        Put32(base, row + 0x28, uint32_t(specs[i].columns.size()));
        Put32(base, row + 0x2C, at);
        for (const uint16_t column : specs[i].columns) {
          Put16(base, at, column);
          base[at + 8] = column < kColumnMu ? 2 : 3;  // XUSER_DATA_TYPE_INT64, _DOUBLE
          switch (column) {
            case kColumnLevel: Put64(base, at + 0x10, uint64_t(LevelOf(now.skill))); break;
            case kColumnGames: Put64(base, at + 0x10, uint64_t(now.games)); break;
            case kColumnMu: PutReal(base, at + 0x10, now.skill.mu); break;
            case kColumnSigma: PutReal(base, at + 0x10, now.skill.sigma); break;
          }
          at += kColumnBytes;
        }
      }
    }
    REXLOG_INFO("PGR4 online: levels:{}", text.empty() ? " none yet" : text);
    End(base, request, 0);
  });
  ctx.r3.u64 = kPending;
  return true;
}

// XSessionArbitrationRegister, before the first race: every PC in turn, its host last.
uint32_t EnterRanked(uint8_t* base, const SessionPtr& session, uint64_t race, uint32_t results,
                     uint32_t overlapped) {
  const int mode = ModeOf(*session);
  if (!g_levels || !mode || !race) {
    REXLOG_WARN("PGR4 online: FAULT: a ranked race that cannot be entered (levels {}, flags {:X}, "
                "discipline {}, number {})",
                g_levels != nullptr, session->flags, mode, race != 0);
    return kFailed;
  }
  const uint64_t request = Begin(base, overlapped, "ranked race entered", 0, kStartMost);
  g_levels->Enter(race, mode, session->host(), [base, session, race, results, request](
                                                   StoreResult result, const std::vector<uint64_t>& in) {
    std::lock_guard lock(g_mutex);
    if (result == StoreResult::kDone) {
      session->race = race;
      session->registered = session->host() ? in.size() : 0;
      if (session->host() && in.size() < session->players.size())
        REXLOG_WARN("PGR4 online: {} players in the ranked race, only {} registered in time: the others left out by the game", session->players.size(),
                    in.size());
    }
    if (!Waited(request)) return;
    if (result != StoreResult::kDone) {
      End(base, request, kFailed);
      return;
    }
    // XSESSION_REGISTRATION_RESULTS: a PC for each player, as only its first brings anybody to a ranked
    // race. The game looks for players in it by their identifier (sub_828A3A18): its own (sub_8265B4C0),
    // then, the host's, every one of the race (sub_82661B00). Those it does not find are sent away.
    std::vector<uint64_t> users;
    for (const uint64_t bits : in) users.push_back(kOnlineKind | (bits & ~(0xFFFFull << 48)));
    constexpr uint32_t kPcs = 64, kPcBytes = 0x18;
    const uint32_t count = std::min(uint32_t(users.size()), kPcs), list = results + 8 + kPcs * kPcBytes;
    std::memset(base + results, 0, 0xE08);
    Put32(base, results, count);
    Put32(base, results + 4, results + 8);
    for (uint32_t i = 0; i < count; ++i) {
      const uint32_t pc = results + 8 + i * kPcBytes;
      Put32(base, pc + 0xC, 1);
      Put32(base, pc + 0x10, list + 8 * i);
      Put64(base, list + 8 * i, users[i]);
    }
    End(base, request, 0);
  });
  return kPending;
}

// The players' levels together, as the console's own library has it (XSessionComputeSkill, sub_8272CB60),
// for those who search. One not known is a newcomer, as the game's own players without a level.
void Together(Session& session, const std::vector<uint64_t>& users, int mode) {
  double mu = 0, variance = 0;
  for (const uint64_t user : users) {
    PlayerLevels levels;
    Skill skill;
    if (g_levels->Known(user, levels))
      if (const auto it = levels.find(mode); it != levels.end()) skill = it->second.skill;
    mu += skill.mu;
    variance += skill.sigma * skill.sigma;
  }
  session.skill = {mu / double(users.size()), std::sqrt(variance / double(users.size()))};
  REXLOG_INFO("PGR4 online: the skill of {} players together: {:.3f}, {:.3f}", users.size(), session.skill.mu,
              session.skill.sigma);
  Publish(session);
}

// The championship's own table, the one sub_82567928 reads for the results' screens as for what is written:
// how many, then for each 0x30 bytes from +0x38: +1 their team, +4 their kudos.
constexpr uint32_t kChampionship = 0x82A3DB80, kChampionshipCount = 0x1B8;
constexpr uint32_t kRaceFormat = 0x82B5EDAC;  // 1: in teams

// The winning team as the game has it, where it writes the results (sub_8254D758, 8254E180) and on the
// screen (sub_825CF6E8): the one whose players have the most kudos together. 0: as many on both sides.
int WinningTeam(const uint8_t* base) {
  int64_t kudos[3] = {};
  const uint32_t count = std::min(Be32(base, kChampionship + kChampionshipCount), 8u);
  for (uint32_t i = 0; i < count; ++i) {
    const uint32_t one = kChampionship + 0x38 + 0x30 * i;
    if (const uint8_t team = base[one + 1]; team == 1 || team == 2) kudos[team] += int32_t(Be32(base, one + 4));
  }
  const int won = kudos[1] == kudos[2] ? 0 : kudos[1] > kudos[2] ? 1 : 2;
  static std::array<int64_t, 3> last;
  if (const std::array<int64_t, 3> now{kudos[1], kudos[2], count}; std::exchange(last, now) != now)
    REXLOG_INFO("PGR4 online: a championship in teams: {} players, {} kudos to {}, won by {}", count, kudos[1],
                kudos[2], won ? fmt::format("team {}", won) : "neither");
  return won;
}

// What XSessionWriteStats gives for the discipline's own board. False: nothing for it.
bool ReadPlace(const uint8_t* base, Session& session, uint64_t user, uint32_t view_count, uint32_t views) {
  const int mode = ModeOf(session);
  if (!mode || !g_levels) return false;
  for (uint32_t i = 0; i < view_count; ++i) {
    const uint32_t view = views + 12 * i;
    if ((Be32(base, view) & kBoards) != kBoards) continue;
    if (const int other = int(Be32(base, view) & ~kBoards); other && other != mode)
      REXLOG_WARN("PGR4 online: FAULT: a result for the discipline {:X} in a race of {:X}", other, mode);
    Ranking::Place place;
    place.player = user;
    int found = 0;
    for (uint32_t j = 0; j < std::min(Be32(base, view + 4), 64u); ++j) {
      const uint32_t property = Be32(base, view + 8) + 0x18 * j, id = Be32(base, property);
      const int64_t value = base[property + 8] == 2 ? int64_t(Be64(base, property + 0x10))
                                                    : int64_t(int32_t(Be32(base, property + 0x10)));
      if (id == kScore) place.score = value, found |= 1;
      if (id == kTeam) place.team = value, found |= 2;
      if (id == kWeight) session.ranking.weight = int(value), found |= 4;
    }
    if (found != 7) REXLOG_WARN("PGR4 online: FAULT: a player's result incomplete ({:X})", found);
    // In teams only the winning one counts, not each player's place: what a rating of teams is made from.
    if (Be32(base, kRaceFormat) == 1) place.score = place.team == WinningTeam(base);
    std::erase_if(session.ranking.places, [&](const auto& one) { return one.player == user; });
    session.ranking.places.push_back(place);
    session.ranked_at = GetTickCount64();
    return true;
  }
  return false;
}

// The whole ranking, once the game has given it: every player's in one go (sub_8254D758), then nothing for
// as long as this, or the race's end.
constexpr uint64_t kPlacesMost = 500;
void SendRanking(const uint8_t* base, Session& session) {
  if (session.ranking.places.empty()) return;
  Ranking ranking = std::exchange(session.ranking, {});
  const uint64_t race = std::exchange(session.race, 0);
  if (!race || !g_levels) {
    REXLOG_WARN("PGR4 online: FAULT: the result of a ranked race that was not entered");
    return;
  }
  std::string text;
  for (const Ranking::Place& place : ranking.places) text += fmt::format(" {} (team {})", place.score, place.team);
  REXLOG_INFO("PGR4 online: a ranked race's result:{}, counting for {} in 100", text, ranking.weight);
  if (session.registered && ranking.places.size() != session.registered)
    REXLOG_WARN("PGR4 online: FAULT: {} players in the result, {} registered", ranking.places.size(),
                session.registered);
  // From XSessionArbitrationRegister on, the game no longer says who leaves (sub_828A4A08 does nothing
  // while +0x2D is set): the race's own players are those still there. None: the race is closed already.
  std::vector<uint64_t> here, all;
  const uint32_t players = base[kRaceNet] ? Be32(base, kRaceNet + 0x30) : 0;
  for (const auto& [user, is_private] : session.players) all.push_back(user);
  for (uint32_t one = players ? Be32(base, players + 0x21920) : 0; one; one = Be32(base, one + 4))
    if (const uint64_t user = Be64(base, one + kPlayerId); session.players.count(user) && !base[one + 0x6B6])
      here.push_back(user);
  if (here.empty()) here = all;
  if (here.size() != all.size())
    REXLOG_INFO("PGR4 online: {} players of the ranked race left before its end", all.size() - here.size());
  g_levels->End(race, std::move(ranking), std::move(here));
}
void LeftRanked(const uint8_t* base, Session& session) {
  SendRanking(base, session);
  if (std::exchange(session.race, 0))
    REXLOG_INFO("PGR4 online: a ranked race left before its end: counted when its result is known");
}

// ---- Development: every 5 s online, and what should never happen.

void Watch(const uint8_t* base, uint32_t object) {
  static std::map<uint32_t, uint32_t> states;
  static uint64_t next = 0;
  std::lock_guard lock(g_mutex);
  const uint32_t state = Be32(base, object + kState);
  if (uint32_t& before = states[object]; before != state) {
    REXLOG_INFO("PGR4 online probe: {} session: state {} -> {}{}", NameOf(base, object), before, state,
                state == 4 ? ": FAULT, the game gives it up" : "");
    before = state;
  }
  const uint64_t now = GetTickCount64();
  if (now < next) return;
  next = now + 5000;
  if (const SessionPtr party = PartyOf(base); party && party->id == g_out_of)
    for (const auto& [peer, out] : g_out)
      for (const uint32_t one : PartyPlayers(base))
        if (ReadAddress(base + one + kPlayerAddress) == peer && now - out.since > 5000)
          REXLOG_WARN("PGR4 online probe: FAULT: a player sent out of the party {} ms ago still in it",
                      now - out.since);
  for (const auto& [number, request] : g_requests)
    if (now - request.since > request.most)
      REXLOG_WARN("PGR4 online probe: FAULT: {} not answered for {} ms", request.what,
                  now - request.since);
  std::lock_guard packets(g_packets.mutex);
  for (const uint8_t channel : {kRace, kParty}) {
    Counters& c = g_packets.counters[channel];
    if (c.sent || c.received || c.unknown || c.dropped || c.malformed)
      REXLOG_INFO("PGR4 online probe: {} packets in 5 s: sent {} ({} bytes, {} in pieces), received {} "
                  "({} bytes), largest {}, {} waiting at most, {} incomplete{}{}{}",
                  kChannels[channel], c.sent, c.sent_bytes, c.split, c.received, c.received_bytes,
                  c.largest, c.waiting, g_packets.partial.size(),
                  c.unknown ? ", FAULT: to nobody known: " + std::to_string(c.unknown) : "",
                  c.dropped ? ", FAULT: no room for " + std::to_string(c.dropped) : "",
                  c.malformed ? ", FAULT: malformed " + std::to_string(c.malformed) : "");
    c = {};
  }
}

uint32_t AskSearch(uint8_t* base, const char* what, uint32_t query, uint32_t most, uint32_t users,
                   uint32_t property_count, uint32_t context_count, uint32_t properties,
                   uint32_t contexts, uint32_t size_at, uint32_t results, uint32_t overlapped,
                   RoomId only);

}  // namespace

bool Pgr4Online() { return Kernel() && Kernel()->online_account() != 0 && !Pgr4OnlineBoards(); }

uint64_t Pgr4OnlineBegin(uint8_t* base, uint32_t overlapped, const char* what) {
  std::lock_guard lock(g_mutex);
  return Begin(base, overlapped, what);
}
bool Pgr4OnlineWaited(uint64_t request) {
  std::lock_guard lock(g_mutex);
  return Waited(request);
}
void Pgr4OnlineEnd(uint8_t* base, uint64_t request, uint32_t error, const std::function<void()>& write) {
  std::lock_guard lock(g_mutex);
  if (!Waited(request)) return;
  if (write) write();
  End(base, request, error);
}

namespace {
void Say(const std::string& line, bool error) {
  if (error)
    REXLOG_WARN("PGR4 online: {}", line);
  else
    REXLOG_INFO("PGR4 online: {}", line);
}
// From the service's thread.
void SentOutOf(RoomId id) {
  std::lock_guard lock(g_mutex);
  if (const SessionPtr session = SessionWith(id)) session->sent_out = true;
}
}  // namespace

void Pgr4OnlineUseEpic(const pgr4::online::EpicSetup& ids) {
  std::lock_guard lock(g_mutex);
  g_test_service = false;
  g_use_epic = ids;
  g_use_epic->packet = PacketFrom;
  g_use_epic->log = Say;
  g_use_epic->probe = Pgr4P2Probe();
  g_use_epic->protocol = Protocol();
  g_use_epic->keep_rooms = REXCVAR_GET(pgr4_online_keep_room);
  g_use_epic->kept = [](RoomId id) {
    std::lock_guard lock(g_mutex);
    if (const SessionPtr session = SessionWith(id)) session->lost = true;
  };
  g_use_epic->sent_out = SentOutOf;
  g_use_epic->gone = [] {
    if (Pgr4Online()) g_gone = true;
  };
}

// From the account's thread. Epic's DLL is loaded here, by the first account and never without one.
void Pgr4OnlineAccount(const std::string& number, const std::string& proof) {
  std::unique_lock lock(g_mutex);
  if (g_stopped || !g_use_epic) return;
  if (!g_epic) {
    if (number.empty()) return;
    const pgr4::online::EpicSetup setup = *g_use_epic;
    lock.unlock();
    auto epic = pgr4::online::MakeEpicService(setup);
    lock.lock();
    if (!epic) g_use_epic.reset();  // said in the log, once
    if (!epic || g_stopped) {
      lock.unlock();
      return;  // its end takes the lock
    }
    g_epic = epic.get();
    g_service = std::move(epic);
  }
  g_epic->SetAccount(number, proof);
}

void Pgr4OnlineLevelsStart(const pgr4::online::StoreServer& server, std::function<void()> renew,
                           double haste) {
  if (!REXCVAR_GET(pgr4_online_ranked)) {
    REXLOG_INFO("PGR4 online: without the ranked races (pgr4_online_ranked)");
    return;
  }
  if (server.project.empty()) return;
  pgr4::online::LevelsSetup setup;
  setup.server = server;
  setup.renew = std::move(renew);
  setup.log = Say;
  setup.mine = Pgr4BoardsLevels;
  setup.haste = haste;
  auto levels = std::make_shared<Levels>(std::move(setup));
  std::lock_guard lock(g_mutex);
  if (!g_stopped) g_levels = std::move(levels);
}

void Pgr4OnlineLevelsAccount(const std::string& number, const std::string& proof) {
  std::shared_ptr<Levels> levels;
  {
    std::lock_guard lock(g_mutex);
    levels = g_levels;
  }
  if (levels) levels->SetAccount(number, proof);  // outside the lock: what waits is answered here
}

bool Pgr4OnlineRanked() {
  std::lock_guard lock(g_mutex);
  return g_levels != nullptr;
}

bool Pgr4OnlineServiceReady() {
  std::lock_guard lock(g_mutex);
  if (g_stopped) return false;
  return g_test_service || (g_epic && g_epic->Self());
}

std::vector<Pgr4Room> Pgr4OnlineRooms(const uint8_t* base) {
  std::vector<Pgr4Room> rooms;
  std::lock_guard lock(g_mutex);
  for (const auto& [handle, session] : g_sessions) {
    if (!session->ready || session->closed) continue;
    const uint32_t object = session->object;
    // What the game itself made it with: a custom race and a party are open to the friends' list, medals,
    // ranked races and tournaments are not (sub_825D7140, sub_825DD5D0; sub_825D7448, sub_825D7680,
    // sub_825D79D8).
    const bool enter = !(session->flags & kNoJoinByPresence) &&
                       !(session->started && (session->flags & kNoJoinInProgress));
    const bool open = enter && (session->flags & kMatchmaking) && session->open_slots;
    if (object == Be32(base, kPartySession)) rooms.push_back({session->id, true, enter, false});
    if (object == Be32(base, kRaceSession)) rooms.push_back({session->id, false, enter, open});
  }
  return rooms;
}

bool Pgr4OnlineFindRoom(uint64_t id, std::function<void(bool, bool, int, int)> done) {
  std::lock_guard lock(g_mutex);
  if (g_stopped || !g_service || (g_epic && !g_epic->Self())) return false;
  g_service->Find(id, [done = std::move(done)](std::vector<Room> rooms, bool answered) {
    int places = -1, open = 0;
    RoomHeader header;
    std::vector<uint8_t> description;
    if (!rooms.empty() && ReadRoom(rooms.front(), header, description))
      places = int(header.open_slots + header.private_slots) - int(header.open_filled + header.private_filled);
    if (places >= 0) open = int(rooms.front().settings.open);  // none once started, if the race is closed then
    done(!rooms.empty(), answered, places, open);
  });
  return true;
}

bool Pgr4OnlineCanSendOut(const uint8_t* base, uint64_t id) {
  if (!Pgr4Online()) return false;
  std::lock_guard lock(g_mutex);
  return ToSendOut(base, id) != 0;
}

bool Pgr4OnlineSendOut(uint8_t* base, uint64_t id, const std::string& nickname) {
  if (!Pgr4Online()) return false;
  std::lock_guard lock(g_mutex);
  const uint32_t player = ToSendOut(base, id);
  if (!player) return false;
  const SessionPtr party = PartyOf(base);
  const uint64_t pc = Be64(base, player + kPlayerPc);
  const PeerId peer = ReadAddress(base + player + kPlayerAddress);
  g_service->SendOut(party->id, peer);
  int players = 0;
  for (const uint32_t one : PartyPlayers(base))
    if (Be64(base, one + kPlayerPc) == pc) {
      base[one + kPlayerGone] = 1;
      ++players;
    }
  if (std::exchange(g_out_of, party->id) != party->id) g_out.clear();
  g_out[peer] = {nickname, GetTickCount64()};
  REXLOG_INFO("PGR4 online: a player sent out of the party, {} on their PC", players);
  return true;
}

void Pgr4OnlineLetBack(const std::string& nickname) {
  std::lock_guard lock(g_mutex);
  if (std::erase_if(g_out, [&](const auto& one) {
        return _stricmp(one.second.nickname.c_str(), nickname.c_str()) == 0;
      }))
    REXLOG_INFO("PGR4 online: a player sent out of the party is invited again");
}

uint64_t Pgr4OnlineSentOut(const uint8_t* base) {
  std::lock_guard lock(g_mutex);
  RoomId out = 0;
  for (const auto& [handle, session] : g_sessions) {
    if (!std::exchange(session->sent_out, false) || session->closed) continue;
    if (session->object == Be32(base, kPartySession))
      out = session->id;
    else
      session->lost = true;
  }
  return out;
}

void Pgr4OnlineStop() {
  std::unique_ptr<pgr4::online::Service> service;
  std::shared_ptr<Levels> levels;
  {
    std::lock_guard lock(g_mutex);
    if (Kernel())
      for (const auto& [handle, session] : g_sessions)
        SendRanking(Kernel()->memory()->virtual_membase(), *session);
    levels = std::move(g_levels);
    g_stopped = true;
    g_epic = nullptr;
    service = std::move(g_service);
  }
}  // both end here, outside the lock: their threads take it

bool Pgr4OnlineSessionsOpen(const std::string& account) {
  {
    std::lock_guard lock(g_mutex);
    if (g_stopped) return false;
    g_gone = false;
    g_trouble = Trouble::kNone;
    g_room_kept = false;
    g_others.clear();
    ReadWon();
    if (!g_test_service) return g_epic && g_epic->Self();
  }
  const std::string text = "pgr4 peer " + account;
  uint8_t digest[32] = {};
  if (BCryptHash(BCRYPT_SHA256_ALG_HANDLE, nullptr, 0,
                 reinterpret_cast<PUCHAR>(const_cast<char*>(text.data())), ULONG(text.size()), digest,
                 sizeof(digest)) != 0)
    return false;
  PeerId self;
  std::memcpy(self.bytes.data(), digest, self.bytes.size());
  std::unique_ptr<pgr4::online::Service> before;  // ends outside the lock: its threads take it
  {
    std::lock_guard lock(g_mutex);
    if (g_service && g_service->Self() == self) return true;
    before = std::move(g_service);
  }
  before.reset();
  pgr4::online::TestServiceSetup setup;
  setup.self = self;
  // The whole text is also the name: only the games with the same see one another.
  setup.shared += "," + REXCVAR_GET(pgr4_online_test_network);
  setup.network = pgr4::online::ReadTestNetwork(REXCVAR_GET(pgr4_online_test_network));
  setup.protocol = Protocol();
  setup.packet = PacketFrom;
  setup.log = Say;
  setup.sent_out = SentOutOf;
  auto service = pgr4::online::MakeTestService(std::move(setup));
  std::lock_guard lock(g_mutex);
  if (g_stopped) return false;
  g_service = std::move(service);
  return g_service != nullptr;
}

void Pgr4OnlineSessionsClose() {
  std::lock_guard lock(g_mutex);
  // The game deletes its own first; whatever it left behind, the others must not wait for it.
  for (auto& [handle, session] : g_sessions) {
    if (session->closed) continue;
    REXLOG_WARN("PGR4 online: a session still open: left");
    session->closed = true;
    if (g_service && session->ready) g_service->Leave(session->id, [] {});
  }
  g_keys.clear();
  g_found.clear();
  g_others.clear();
  g_out.clear();
  g_out_of = 0;
  g_start_since = 0;
  g_gone = false;
  std::lock_guard packets(g_packets.mutex);
  for (const uint8_t channel : {kRace, kParty}) {
    g_packets.queue[channel].clear();
    g_packets.bytes[channel] = 0;
  }
  g_packets.partial.clear();
}

// ---- XSession*, as sub_828A3E28 calls them, one at a time for each session. All of them answer 0x3E5,
// then through the XOVERLAPPED; any error and the game gives the session up, one of XSessionDelete's apart.

// XSessionCreate(flags, user, public places, private places, nonce, info, overlapped, handle).
REX_EXTERN(__imp__sub_82932A90);
REX_HOOK_RAW(sub_82932A90) {
  if (!Pgr4Online()) return __imp__sub_82932A90(ctx, base);
  const uint32_t flags = ctx.r3.u32, nonce = ctx.r7.u32, info = ctx.r8.u32, overlapped = ctx.r9.u32;
  const uint32_t handle_at = ctx.r10.u32;
  if (!nonce || !info || !overlapped || !handle_at) {
    ctx.r3.u64 = kInvalid;
    return;
  }
  auto session = std::make_shared<Session>();
  session->object = nonce - kNonceOf;
  session->flags = flags;
  session->user = ctx.r4.u32;
  session->open_slots = ctx.r5.u32;
  session->private_slots = ctx.r6.u32;
  std::lock_guard lock(g_mutex);
  if (!g_service) {
    ctx.r3.u64 = kFailed;
    return;
  }
  // The game ends it with CloseHandle: a real handle of the kernel's.
  auto object = rex::system::object_ref<rex::system::XEvent>(new rex::system::XEvent(Kernel()));
  object->Initialize(true, false);
  const uint32_t handle = object->handle();
  Put32(base, handle_at, handle);
  const char* name = NameOf(base, session->object);
  if (session->host()) {
    uint8_t* const mine = session->info;
    Random(mine, 8);
    mine[0] = uint8_t(0x80 | (mine[0] & 0x0F));  // XNET_XNKID_ONLINE_PEER
    Random(mine + kKeyAt, 16);
    WriteAddress(mine + kAddressAt, g_service->Self());
  } else {
    std::memcpy(session->info, base + info, kInfoBytes);
  }
  session->id = rex::memory::load_and_swap<uint64_t>(session->info);
  // Whoever is met again may have raced elsewhere since.
  if ((flags & kArbitrated) && g_levels) g_levels->Forget();
  if (const auto keys = g_keys.find(session->object); keys != g_keys.end()) {
    session->keys = std::move(keys->second);
    g_keys.erase(keys);
  }
  g_sessions[handle] = session;
  g_room_kept = false;
  const uint64_t request =
      Begin(base, overlapped, session->host() ? "session made" : "session entered", handle);
  REXLOG_INFO("PGR4 online: {} session: {} (flags {:X}, {} public and {} private places)", name,
              session->host() ? "making it" : "entering it", flags, session->open_slots,
              session->private_slots);
  const auto done = [base, session, handle, request, info, nonce](bool ok) {
    std::lock_guard lock(g_mutex);
    if (!Waited(request)) {  // given up meanwhile: out of the room again, unless entered again since
      if (ok && g_service && !SessionWith(session->id)) g_service->Leave(session->id, [] {});
      return;
    }
    if (ok) {
      session->ready = true;
      if (session->host()) {
        std::memcpy(base + info, session->info, kInfoBytes);
        Random(base + nonce, 8);
        Publish(*session);
      }
    } else {
      g_sessions.erase(handle);
    }
    End(base, request, ok ? 0 : kFailed);
  };
  if (session->host()) {
    session->published = SettingsOf(*session);
    g_service->Create(session->id, *session->published, done);
  } else {
    g_service->Join(session->id, done);
  }
  ctx.r3.u64 = kPending;
}

// XSessionDelete(handle, overlapped).
REX_EXTERN(__imp__sub_82932CE8);
REX_HOOK_RAW(sub_82932CE8) {
  {
    std::lock_guard lock(g_mutex);
    if (const SessionPtr session = SessionOf(ctx.r3.u32)) {
      REXLOG_INFO("PGR4 online: {} session: leaving it", NameOf(base, session->object));
      LeftRanked(base, *session);
      g_sessions.erase(ctx.r3.u32);
      g_start_since = 0;
      if (session->closed || !session->ready || !g_service) {
        ctx.r3.u64 = Answer(base, ctx.r4.u32, "session left");
        return;
      }
      session->closed = true;
      const uint64_t request = Begin(base, ctx.r4.u32, "session left");
      g_requests[request].leaving = true;
      g_service->Leave(session->id, [base, request] {
        std::lock_guard lock(g_mutex);
        End(base, request, 0);
      });
      ctx.r3.u64 = kPending;
      return;
    }
  }
  __imp__sub_82932CE8(ctx, base);
}

// XSessionJoinRemote(handle, count, users, in private places, overlapped): a player taken in by the
// game, on every PC of the session.
REX_EXTERN(__imp__sub_82932D98);
REX_HOOK_RAW(sub_82932D98) {
  {
    std::lock_guard lock(g_mutex);
    if (const SessionPtr session = SessionOf(ctx.r3.u32)) {
      for (uint32_t i = 0; i < ctx.r4.u32; ++i)
        session->players[Be64(base, ctx.r5.u32 + 8 * i)] = Be32(base, ctx.r6.u32 + 4 * i) != 0;
      REXLOG_INFO("PGR4 online: {} session: a player in, {} now", NameOf(base, session->object),
                  session->players.size());
      Publish(*session);
      ctx.r3.u64 = Answer(base, ctx.r7.u32, "player in");
      return;
    }
  }
  __imp__sub_82932D98(ctx, base);
}

// XSessionLeaveRemote(handle, count, users, overlapped).
REX_EXTERN(__imp__sub_82932E40);
REX_HOOK_RAW(sub_82932E40) {
  {
    std::lock_guard lock(g_mutex);
    if (const SessionPtr session = SessionOf(ctx.r3.u32)) {
      for (uint32_t i = 0; i < ctx.r4.u32; ++i)
        session->players.erase(Be64(base, ctx.r5.u32 + 8 * i));
      REXLOG_INFO("PGR4 online: {} session: a player out, {} left", NameOf(base, session->object),
                  session->players.size());
      Publish(*session);
      ctx.r3.u64 = Answer(base, ctx.r6.u32, "player out");
      return;
    }
  }
  __imp__sub_82932E40(ctx, base);
}

// XSessionModify(handle, flags, public places, private places, overlapped).
REX_EXTERN(__imp__sub_82932C30);
REX_HOOK_RAW(sub_82932C30) {
  {
    std::lock_guard lock(g_mutex);
    if (const SessionPtr session = SessionOf(ctx.r3.u32)) {
      session->flags = ctx.r4.u32;
      session->open_slots = ctx.r5.u32;
      session->private_slots = ctx.r6.u32;
      REXLOG_INFO("PGR4 online: {} session: flags {:X}, {} public and {} private places",
                  NameOf(base, session->object), session->flags, session->open_slots,
                  session->private_slots);
      Publish(*session);
      ctx.r3.u64 = Answer(base, ctx.r7.u32, "session changed");
      return;
    }
  }
  __imp__sub_82932C30(ctx, base);
}

// XSessionStart(handle, 0, overlapped).
REX_EXTERN(__imp__sub_82932FC0);
REX_HOOK_RAW(sub_82932FC0) {
  {
    std::lock_guard lock(g_mutex);
    if (const SessionPtr session = SessionOf(ctx.r3.u32)) {
      session->started = true;
      g_start_since = 0;
      REXLOG_INFO("PGR4 online: {} session: playing", NameOf(base, session->object));
      Publish(*session);
      ctx.r3.u64 = Answer(base, ctx.r5.u32, "play started");
      return;
    }
  }
  __imp__sub_82932FC0(ctx, base);
}

// XSessionEnd(handle, overlapped).
REX_EXTERN(__imp__sub_82933058);
REX_HOOK_RAW(sub_82933058) {
  {
    std::lock_guard lock(g_mutex);
    if (const SessionPtr session = SessionOf(ctx.r3.u32)) {
      session->started = false;
      g_start_since = 0;
      REXLOG_INFO("PGR4 online: {} session: no longer playing", NameOf(base, session->object));
      SendRanking(base, *session);
      Publish(*session);
      ctx.r3.u64 = Answer(base, ctx.r4.u32, "play ended");
      return;
    }
  }
  __imp__sub_82933058(ctx, base);
}

// XSessionMigrateHost(handle, user or 0xFE, info, overlapped): the game chose its new host itself, who
// takes the room over and sends the others its new XSESSION_INFO; they give it here.
REX_EXTERN(__imp__sub_82933488);
REX_HOOK_RAW(sub_82933488) {
  {
    std::lock_guard lock(g_mutex);
    if (const SessionPtr session = SessionOf(ctx.r3.u32)) {
      const uint32_t user = ctx.r4.u32, info = ctx.r5.u32;
      const char* name = NameOf(base, session->object);
      if (user == kNobody) {
        const bool same = Be64(base, info) == session->id;
        REXLOG_INFO("PGR4 online: {} session: another host{}", name,
                    same ? "" : ": FAULT, of another session");
        if (same) std::memcpy(session->info, base + info, kInfoBytes);
        session->flags &= ~kHost;
        ctx.r3.u64 = Answer(base, ctx.r6.u32, "new host", same ? 0 : kFailed);
        return;
      }
      if (!g_service) {
        ctx.r3.u64 = kFailed;
        return;
      }
      REXLOG_INFO("PGR4 online: {} session: this PC becomes the host", name);
      const uint64_t request = Begin(base, ctx.r6.u32, "host taken over");
      session->user = user;
      g_service->Claim(session->id, [base, session, request, info](std::vector<Room> rooms) {
        std::lock_guard lock(g_mutex);
        const bool ok = !rooms.empty();
        if (ok) {
          // What the room is found by: this PC's own, as the console's (each gives its own as it enters:
          // sub_825D5E90, sub_825D6278); the rest from the host before. The game sets it again for the
          // next race (sub_826662E0).
          RoomHeader header;
          std::vector<uint8_t> description;
          session->keys.merge(rooms[0].settings.keys);
          if (session->description.empty() && ReadRoom(rooms[0], header, description))
            session->description = std::move(description);
          session->flags |= kHost;
          WriteAddress(session->info + kAddressAt, g_service->Self());
          session->published.reset();
          Publish(*session);
          if (Waited(request)) {
            std::memcpy(base + info, session->info, kInfoBytes);
            // The number a ranked race is entered with is its host's: only the host before had one.
            Random(base + session->object + kNonceOf, 8);
          }
        }
        End(base, request, ok ? 0 : kFailed);
      });
      ctx.r3.u64 = kPending;
      return;
    }
  }
  __imp__sub_82933488(ctx, base);
}

// XSessionArbitrationRegister(handle, 0, nonce, size, buffer, overlapped): ranked races only.
REX_EXTERN(__imp__sub_82932EE8);
REX_HOOK_RAW(sub_82932EE8) {
  {
    std::lock_guard lock(g_mutex);
    if (SessionOf(ctx.r3.u32)) {
      if (!ctx.r7.u32 || Be32(base, ctx.r6.u32) < 0xE08) {
        Put32(base, ctx.r6.u32, 0xE08);
        ctx.r3.u64 = kTooSmall;
        return;
      }
      ctx.r3.u64 = EnterRanked(base, SessionOf(ctx.r3.u32), ctx.r5.u64, ctx.r7.u32, ctx.r8.u32);
      return;
    }
  }
  __imp__sub_82932EE8(ctx, base);
}

// XSessionModifySkill(handle, count, users, overlapped): who the race's host has with it, each time that
// changes (sub_82660780). Only a ranked race is looked for by its level.
REX_EXTERN(__imp__sub_8272CBF0);
REX_HOOK_RAW(sub_8272CBF0) {
  {
    std::lock_guard lock(g_mutex);
    if (SessionOf(ctx.r3.u32)) {
      const SessionPtr session = SessionOf(ctx.r3.u32);
      const int mode = ModeOf(*session);
      std::vector<uint64_t> users, unknown;
      for (uint32_t i = 0; mode && g_levels && i < std::min(ctx.r4.u32, 64u); ++i) {
        const uint64_t user = Be64(base, ctx.r5.u32 + 8 * i);
        PlayerLevels levels;
        users.push_back(user);
        if (!g_levels->Known(user, levels)) unknown.push_back(user);
      }
      if (unknown.empty()) {
        if (!users.empty()) Together(*session, users, mode);
        ctx.r3.u64 = Answer(base, ctx.r6.u32, "skill");
        return;
      }
      const uint64_t request = Begin(base, ctx.r6.u32, "skill");
      g_levels->Read(std::move(unknown), [base, session, users, mode, request](
                                             StoreResult, const std::map<uint64_t, PlayerLevels>&) {
        std::lock_guard lock(g_mutex);
        if (!Waited(request) || !g_levels) return;
        // Not read: the race can still be found, and is not entered without the levels anyway.
        Together(*session, users, mode);
        End(base, request, 0);
      });
      ctx.r3.u64 = kPending;
      return;
    }
  }
  __imp__sub_8272CBF0(ctx, base);
}

// XUserReadStats(title, count, users, count, what, size, buffer, overlapped): the leaderboards (step 8), or
// the ranked levels.
REX_EXTERN(__imp__sub_826B0B78);
REX_HOOK_RAW(sub_826B0B78) {
  if (Pgr4BoardsReadStats(ctx, base)) return;
  if (!Pgr4Online() || !AskLevels(ctx, base)) __imp__sub_826B0B78(ctx, base);
}

// XSessionWriteStats(handle, user, count, views, overlapped): a ranked race's result, every player's on every
// PC (sub_8254D758), or a solo event's for its leaderboard (step 8), whose session is none of ours. Not kept:
// a custom race's result (sub_8254D0F0, from its leader's PC), a level of its own that no screen of the game
// reads (they are 0xFFFF0003 and after); and the counts by country (sub_82534C90, boards 766 to 790), none
// either.
// A guest's are never asked for, as in the original.
REX_EXTERN(__imp__sub_829333C8);
REX_HOOK_RAW(sub_829333C8) {
  {
    std::lock_guard lock(g_mutex);
    if (SessionOf(ctx.r3.u32)) {
      if (Guest(ctx.r4.u64)) {
        ctx.r3.u64 = 0;
        return;
      }
      if (!ReadPlace(base, *SessionOf(ctx.r3.u32), ctx.r4.u64, ctx.r5.u32, ctx.r6.u32))
        REXLOG_INFO("PGR4 online: {} statistics: not kept", ctx.r5.u32);
      ctx.r3.u64 = Answer(base, ctx.r7.u32, "statistics");
      return;
    }
  }
  if (Pgr4BoardsWriteStats(ctx, base)) return;
  __imp__sub_829333C8(ctx, base);
}

// XUserSetContext and XUserSetProperty for a session (session, user, item): what it is found by. The
// console gives them to the session its user makes next, then to the one they host.
REX_EXTERN(__imp__sub_828A3748);
REX_HOOK_RAW(sub_828A3748) {
  const uint32_t object = ctx.r3.u32, item = ctx.r5.u32;
  __imp__sub_828A3748(ctx, base);
  if (!ctx.r3.u32 || !Pgr4Online()) return;
  const uint32_t id = Be32(base, item + 8);
  uint64_t value;
  if (Be32(base, item) != 1) {
    value = Be32(base, item + 0xC);
  } else {
    switch (Be32(base, item + 0xC)) {
      case 0: value = Be32(base, item + 0x10); break;
      case 1: value = Be64(base, item + 0x10); break;
      default: return;  // nothing is found by a real number
    }
  }
  std::lock_guard lock(g_mutex);
  for (const auto& [handle, session] : g_sessions)
    if (session->object == object) {
      session->keys[id] = value;
      Publish(*session);
      return;
    }
  g_keys[object][id] = value;
}

// XMsgCancelIORequest(overlapped, wait): whatever comes of it later, the game's memory is left alone.
REX_EXTERN(__imp__sub_826B1AB8);
REX_HOOK_RAW(sub_826B1AB8) {
  {
    std::lock_guard lock(g_mutex);
    for (auto it = g_requests.begin(); it != g_requests.end(); ++it)
      if (it->second.overlapped == ctx.r3.u32) {
        REXLOG_INFO("PGR4 online: {}: no longer waited for", it->second.what);
        // A session given up before it was there is only closed, never deleted (sub_828A4760).
        if (it->second.handle) g_sessions.erase(it->second.handle);
        g_requests.erase(it);
        ctx.r3.u64 = 0;
        return;
      }
  }
  __imp__sub_826B1AB8(ctx, base);
}

// ---- The search. Its first call only asks for the room needed.

namespace {

// The game keeps 0x52E bytes for each: XSESSION_SEARCHRESULT (0x5C), then what it points to.
constexpr uint32_t kResultBytes = 0x52E, kEntryBytes = 0x5C;

void WriteResults(uint8_t* base, uint32_t results, const std::vector<Room>& rooms, uint32_t most) {
  uint32_t count = 0;
  bool other_version = false;
  g_found.clear();
  for (const Room& room : rooms) {
    if (count == most) break;
    RoomHeader header;
    Found found;
    if (!ReadRoom(room, header, found.description)) {
      other_version |= room.settings.protocol != Protocol();
      REXLOG_WARN("PGR4 online: a session of protocol {}, this game's {}: left out",
                  room.settings.protocol, Protocol());
      continue;
    }
    found.host = ReadAddress(header.info + kAddressAt);
    found.listed = room.settings.listed;
    const uint32_t entry = results + 8 + count * kEntryBytes;
    const uint32_t more = results + 8 + most * kEntryBytes + count * (kResultBytes - kEntryBytes);
    std::memset(base + entry, 0, kEntryBytes);
    std::memcpy(base + entry, header.info, kInfoBytes);
    Put32(base, entry + 0x3C, header.open_slots - std::min(header.open_slots, header.open_filled));
    Put32(base, entry + 0x40,
          header.private_slots - std::min(header.private_slots, header.private_filled));
    Put32(base, entry + 0x44, header.open_filled);
    Put32(base, entry + 0x48, header.private_filled);
    // Its host (sub_828A7D08), its players' level (sub_825DE130), its type and its mode.
    const uint32_t properties = (more + 7) & ~7u, contexts = properties + 0x60, name = contexts + 0x10;
    std::memset(base + properties, 0, 0x60);
    Put32(base, properties + 0x30, kHostMu);
    base[properties + 0x38] = 3;  // XUSER_DATA_TYPE_DOUBLE
    PutReal(base, properties + 0x40, header.mu);
    Put32(base, properties + 0x48, kHostSigma);
    base[properties + 0x50] = 3;
    PutReal(base, properties + 0x58, header.sigma);
    Put32(base, properties, kHostUser);
    base[properties + 8] = 2;  // XUSER_DATA_TYPE_INT64
    Put64(base, properties + 0x10, header.host_user);
    Put32(base, properties + 0x18, kHostName);
    base[properties + 0x20] = 4;  // XUSER_DATA_TYPE_UNICODE
    const uint32_t letters = uint32_t(std::strlen(header.host_name)) + 1;
    Put32(base, properties + 0x28, letters * 2);
    Put32(base, properties + 0x2C, name);
    for (uint32_t i = 0; i < letters; ++i)
      Put16(base, name + 2 * i, uint8_t(header.host_name[i]));
    uint32_t context_count = 0;
    for (const uint32_t id : {kGameType, kGameMode})
      if (const auto it = room.settings.keys.find(id); it != room.settings.keys.end()) {
        Put32(base, contexts + 8 * context_count, id);
        Put32(base, contexts + 8 * context_count++ + 4, uint32_t(it->second));
      }
    Put32(base, entry + 0x4C, 4);
    Put32(base, entry + 0x50, context_count);
    Put32(base, entry + 0x54, properties);
    Put32(base, entry + 0x58, contexts);
    g_found[room.id] = std::move(found);
    ++count;
  }
  Put32(base, results + 4, results + 8);
  Put32(base, results, count);
  if (!count && other_version) g_trouble = Trouble::kOtherVersion;
  REXLOG_INFO("PGR4 online: search: {} found", count);
}

uint32_t AskSearch(uint8_t* base, const char* what, uint32_t query, uint32_t most, uint32_t users,
                   uint32_t property_count, uint32_t context_count, uint32_t properties,
                   uint32_t contexts, uint32_t size_at, uint32_t results, uint32_t overlapped,
                   RoomId only) {
  const uint32_t size = most * kResultBytes + 8;
  if (!results || Be32(base, size_at) < size) {
    Put32(base, size_at, size);
    return kTooSmall;
  }
  if (!overlapped) return kInvalid;
  Put32(base, results, 0);
  Put32(base, results + 4, 0);
  std::lock_guard lock(g_mutex);
  if (!g_service) return kFailed;
  const uint64_t request = Begin(base, overlapped, what);
  g_requests[request].results = results;
  g_trouble = Trouble::kNone;
  const auto done = [base, results, most, request](std::vector<Room> rooms, bool answered) {
    std::lock_guard lock(g_mutex);
    if (Waited(request)) {
      if (!answered) {
        REXLOG_WARN("PGR4 online: search: the service did not answer");
        g_trouble = Trouble::kNoAnswer;
      }
      WriteResults(base, results, rooms, most);
    }
    End(base, request, 0);
  };
  if (only) {
    REXLOG_INFO("PGR4 online: search: one session");
    g_service->Find(only, done);
    return kPending;
  }
  std::map<uint32_t, uint64_t> keys;
  for (uint32_t i = 0; i < context_count; ++i)
    keys[Be32(base, contexts + 8 * i)] = Be32(base, contexts + 8 * i + 4);
  const auto compared = kQueries.find(query);
  for (uint32_t i = 0; i < property_count; ++i) {
    const uint32_t property = properties + 0x18 * i, id = Be32(base, property);
    if (compared == kQueries.end() ||
        std::find(compared->second.begin(), compared->second.end(), id) == compared->second.end())
      continue;
    keys[id] = base[property + 8] == 2 ? Be64(base, property + 0x10) : Be32(base, property + 0x10);
  }
  std::string text;
  for (const auto& [id, value] : keys) text += fmt::format(" {:X}={}", id, value);
  REXLOG_INFO("PGR4 online: search {}: {} players,{}", query, users, text);
  g_service->Search(keys, users, most, done);
  return kPending;
}

}  // namespace

// XSessionSearch(query, user, most, properties' count, contexts' count, properties, contexts, size,
// results, overlapped): the last two on the stack.
REX_EXTERN(__imp__sub_82933108);
REX_HOOK_RAW(sub_82933108) {
  if (!Pgr4Online()) return __imp__sub_82933108(ctx, base);
  ctx.r3.u64 = AskSearch(base, "search", ctx.r3.u32, ctx.r5.u32, 1, ctx.r6.u32 & 0xFFFF,
                         ctx.r7.u32 & 0xFFFF, ctx.r8.u32, ctx.r9.u32, ctx.r10.u32,
                         Be32(base, ctx.r1.u32 + 0x54), Be32(base, ctx.r1.u32 + 0x5C), 0);
}

// XSessionSearchEx: the same with the number of players who come together after `most`, so the size is
// on the stack too.
REX_EXTERN(__imp__sub_829331F8);
REX_HOOK_RAW(sub_829331F8) {
  if (!Pgr4Online()) return __imp__sub_829331F8(ctx, base);
  ctx.r3.u64 = AskSearch(base, "search", ctx.r3.u32, ctx.r5.u32, std::max(ctx.r6.u32, 1u),
                         ctx.r7.u32 & 0xFFFF, ctx.r8.u32 & 0xFFFF, ctx.r9.u32, ctx.r10.u32,
                         Be32(base, ctx.r1.u32 + 0x54), Be32(base, ctx.r1.u32 + 0x5C),
                         Be32(base, ctx.r1.u32 + 0x64), 0);
}

// XSessionSearchByID(identifier, user, size, results, overlapped).
REX_EXTERN(__imp__sub_829332E8);
REX_HOOK_RAW(sub_829332E8) {
  if (!Pgr4Online()) return __imp__sub_829332E8(ctx, base);
  ctx.r3.u64 = AskSearch(base, "search of one session", 0, 1, 1, 0, 0, 0, 0, ctx.r5.u32, ctx.r6.u32,
                         ctx.r7.u32, ctx.r3.u64);
}

// ---- XNetQos*: the host answers with its own description of the game and the time it takes.

// XNetQosListen(session, data, size, rate, flags): 1 answers, 2 no longer does, 4 with this data.
REX_EXTERN(__imp__sub_8272B6A8);
REX_HOOK_RAW(sub_8272B6A8) {
  {
    std::lock_guard lock(g_mutex);
    if (const SessionPtr session = g_sessions.empty() ? nullptr : SessionWith(Be64(base, ctx.r3.u32))) {
      const uint32_t flags = ctx.r7.u32;
      if (flags & 1) session->listening = true;
      if (flags & 2) session->listening = false;
      if ((flags & 4) && ctx.r4.u32) {
        const uint8_t* data = base + ctx.r4.u32;
        session->description.assign(
            data, data + std::min<size_t>(ctx.r5.u32, pgr4::online::kRoomDataMax - sizeof(RoomHeader)));
      }
      Publish(*session);
      ctx.r3.u64 = 0;
      return;
    }
  }
  __imp__sub_8272B6A8(ctx, base);
}

// XNetQosLookup(count, addresses, identifiers, keys, ..., result), the last at +0x6C of the stack.
REX_EXTERN(__imp__sub_8272B6C8);
REX_HOOK_RAW(sub_8272B6C8) {
  if (!Pgr4Online()) return __imp__sub_8272B6C8(ctx, base);
  const uint32_t count = ctx.r3.u32, identifiers = ctx.r5.u32, result_at = Be32(base, ctx.r1.u32 + 0x6C);
  std::lock_guard lock(g_mutex);
  if (!g_service || !count || !result_at) {
    ctx.r3.u64 = kInvalid;
    return;
  }
  std::vector<Found> asked;
  std::vector<PeerId> peers;
  uint32_t size = 8 + 0x18 * count;
  for (uint32_t i = 0; i < count; ++i) {
    const auto it = g_found.find(Be64(base, Be32(base, identifiers + 4 * i)));
    asked.push_back(it != g_found.end() ? it->second : Found{});
    peers.push_back(asked.back().host);
    size += (uint32_t(asked.back().description.size()) + 7) & ~7u;
  }
  const uint32_t result = rex::system::kernel_memory()->SystemHeapAlloc(size);
  if (!result) {
    ctx.r3.u64 = kInvalid;
    return;
  }
  Put32(base, result, count);
  Put32(base, result + 4, count);  // still waited for
  Put32(base, result_at, result);
  const uint64_t ticket = g_measures[result] = g_next_request++;
  g_service->Measure(peers, [base, result, ticket, asked](std::vector<int> times) {
    std::lock_guard lock(g_mutex);
    const auto it = g_measures.find(result);
    if (it == g_measures.end() || it->second != ticket) return;  // released meanwhile
    it->second = 0;
    uint32_t data = result + 8 + 0x18 * uint32_t(asked.size());
    for (uint32_t i = 0; i < asked.size(); ++i) {
      const uint32_t one = result + 8 + 0x18 * i;
      const std::vector<uint8_t>& description = asked[i].description;
      const bool there = asked[i].listed && times[i] >= 0;
      REXLOG_INFO("PGR4 online: search: session {}: {}", i + 1,
                  there ? std::to_string(times[i]) + " ms" : "no answer");
      base[one] = uint8_t(!there ? 1 : description.empty() ? 1 | 2 : 1 | 2 | 8);
      if (there && !description.empty()) {
        std::copy(description.begin(), description.end(), base + data);
        Put16(base, one + 6, uint16_t(description.size()));
        Put32(base, one + 8, data);
        data += (uint32_t(description.size()) + 7) & ~7u;
      }
      if (there) {
        Put16(base, one + 0xC, uint16_t(std::min(times[i], 0xFFFF)));
        Put16(base, one + 0xE, uint16_t(std::min(times[i], 0xFFFF)));
      }
    }
    std::atomic_thread_fence(std::memory_order_release);
    Put32(base, result + 4, 0);
  });
  ctx.r3.u64 = 0;
}

// XNetQosRelease(result).
REX_EXTERN(__imp__sub_8272B730);
REX_HOOK_RAW(sub_8272B730) {
  {
    std::lock_guard lock(g_mutex);
    if (g_measures.erase(ctx.r3.u32)) {
      rex::system::kernel_memory()->SystemHeapFree(ctx.r3.u32);
      ctx.r3.u64 = 0;
      return;
    }
  }
  __imp__sub_8272B730(ctx, base);
}

// ---- The addresses and the packets.

// XNetGetTitleXnAddr(address): online, this PC's own is its place in the service.
REX_EXTERN(__imp__sub_8272B740);
REX_HOOK_RAW(sub_8272B740) {
  const uint32_t to = ctx.r3.u32;
  __imp__sub_8272B740(ctx, base);
  if (!Pgr4Online() || ctx.r3.u32 <= 1) return;
  std::lock_guard lock(g_mutex);
  if (g_service) WriteAddress(base + to, g_service->Self());
}

// (session, a player's XNADDR, port, player, SOCKADDR): where to send to that player.
REX_EXTERN(__imp__sub_828A3AF8);
REX_HOOK_RAW(sub_828A3AF8) {
  if (!Pgr4Online()) return __imp__sub_828A3AF8(ctx, base);
  const uint32_t session = ctx.r3.u32, to = ctx.r7.u32;
  const PeerId peer = ReadAddress(base + ctx.r4.u32);
  Put16(base, to, 2);
  Put16(base, to + 2, uint16_t(ctx.r5.u32));
  ctx.r3.u64 = 0;
  if (!base[session + kReady] || !base[session + kCreated]) return;
  if (!peer) {
    REXLOG_WARN("PGR4 online: FAULT: the address of a player who is not online");
    return;
  }
  if (const uint32_t player = ctx.r6.u32) {
    std::lock_guard lock(g_mutex);
    g_others.insert_or_assign(Be64(base, player), peer);
  }
  std::lock_guard lock(g_packets.mutex);
  Put32(base, to + 4, AddressOf(peer));
  ctx.r3.u64 = 1;
}

// (session, SOCKADDR): no longer needed. An address stays its PC's: another may still use it.
REX_EXTERN(__imp__sub_828A3B68);
REX_HOOK_RAW(sub_828A3B68) {
  if (!Pgr4Online()) return __imp__sub_828A3B68(ctx, base);
  const uint32_t session = ctx.r3.u32;
  ctx.r3.u64 = base[session + kReady] && base[session + kCreated] ? 1 : 0;
}

// (socket, most, buffer, size, SOCKADDR): one packet, or a size of 0. Online, what reaches the PC's own
// ports 1000 and 1001 is nobody's in the session: read, so that it does not wait there, and left.
REX_EXTERN(__imp__sub_828AB320);
REX_HOOK_RAW(sub_828AB320) {
  const int channel = Pgr4Online() ? ChannelOf(base, ctx.r3.u32) : -1;
  if (channel < 0) return __imp__sub_828AB320(ctx, base);
  SayDevices();
  const PPCContext asked = ctx;
  const uint32_t most = asked.r4.u32, buffer = asked.r5.u32, size_at = asked.r6.u32, from = asked.r7.u32;
  for (int i = 0; i < 64; ++i) {
    ctx = asked;
    __imp__sub_828AB320(ctx, base);
    if (!ctx.r3.u32 || !Be32(base, size_at)) break;
  }
  ctx = asked;
  ctx.r3.u64 = 1;
  Put32(base, size_at, 0);
  std::lock_guard lock(g_packets.mutex);
  std::deque<Packet>& queue = g_packets.queue[channel];
  while (!queue.empty()) {
    const Packet packet = std::move(queue.front());
    queue.pop_front();
    g_packets.bytes[channel] -= packet.data.size();
    if (packet.data.size() > most) {
      ++g_packets.counters[channel].malformed;
      continue;
    }
    std::copy(packet.data.begin(), packet.data.end(), base + buffer);
    Put32(base, size_at, uint32_t(packet.data.size()));
    std::memset(base + from, 0, 16);
    Put16(base, from, 2);
    Put16(base, from + 2, channel == kRace ? 1000 : 1001);
    Put32(base, from + 4, packet.address);
    return;
  }
}

// (socket, data, size, SOCKADDR): true once sent, as a datagram is, whoever is there or not.
REX_EXTERN(__imp__sub_828AB3F8);
REX_HOOK_RAW(sub_828AB3F8) {
  const int channel = Pgr4Online() ? ChannelOf(base, ctx.r3.u32) : -1;
  if (channel < 0) return __imp__sub_828AB3F8(ctx, base);
  const uint8_t* data = base + ctx.r4.u32;
  const uint32_t size = ctx.r5.u32, address = Be32(base, ctx.r6.u32 + 4);
  if (!ctx.r4.u32 || !size) {
    ctx.r3.u64 = 0;
    return;
  }
  ctx.r3.u64 = 1;
  PeerId peer;
  uint16_t number = 0;
  const bool whole = size + 1 <= pgr4::online::kPacketMax;
  {
    std::lock_guard lock(g_packets.mutex);
    Counters& counters = g_packets.counters[channel];
    const auto it = g_packets.peers.find(address);
    if (it == g_packets.peers.end()) {
      ++counters.unknown;
      return;
    }
    peer = it->second;
    ++counters.sent;
    counters.sent_bytes += size;
    counters.largest = std::max<size_t>(counters.largest, size);
    if (!whole) {
      ++counters.split;
      number = ++g_packets.number;
    }
  }
  std::lock_guard lock(g_mutex);
  if (!g_service) return;
  std::vector<uint8_t> packet;
  if (whole) {
    packet.reserve(size + 1);
    packet.push_back(uint8_t(channel | g_won));
    packet.insert(packet.end(), data, data + size);
    g_service->Send(peer, packet.data(), packet.size());
    return;
  }
  const uint8_t count = uint8_t((size + kPieceMax - 1) / kPieceMax);
  for (uint8_t i = 0; i < count; ++i) {
    const size_t at = i * kPieceMax, length = std::min<size_t>(kPieceMax, size - at);
    packet = {uint8_t(channel | kPart | g_won), uint8_t(number), uint8_t(number >> 8), i, count};
    packet.insert(packet.end(), data + at, data + at + length);
    g_service->Send(peer, packet.data(), packet.size());
  }
}

// (socket, data, size, port): to every console of the local network, system link's way of being found.
// The game does not use it online: development says so if it ever does.
REX_EXTERN(__imp__sub_828AB478);
REX_HOOK_RAW(sub_828AB478) {
  if (Pgr4P2Probe() && Pgr4Online()) REXLOG_WARN("PGR4 online probe: FAULT: a local broadcast while online");
  __imp__sub_828AB478(ctx, base);
}

// ---- What went wrong, told to the game its own way (step 5).

// "Is this request over?" (its XOVERLAPPED at +4): the one question the game asks, for as long as it takes.
REX_EXTERN(__imp__sub_828ABD60);
REX_HOOK_RAW(sub_828ABD60) {
  if ((Pgr4Online() || Pgr4OnlineBoards()) && REXCVAR_GET(pgr4_online_time_limits)) {
    std::lock_guard lock(g_mutex);
    AnswerLate(base, ctx.r3.u32 + 4);
  }
  __imp__sub_828ABD60(ctx, base);
}

// Profile.LostXblConnection, asked by GUIBank on every frame where it can act on it: it then closes the
// party and the race, goes to the title screen and says so.
REX_EXTERN(__imp__sub_825E12B0);
REX_HOOK_RAW(sub_825E12B0) {
  if (Pgr4Online() && g_gone.exchange(false) && REXCVAR_GET(pgr4_online_say_lost)) {
    REXLOG_WARN("PGR4 online: the service is lost: told to the game");
    base[0x82C88E5D] = 1;
  }
  __imp__sub_825E12B0(ctx, base);
}

// (table, player, identifier) and (table, identifier): whether another player has achievement 65, 64. The
// table is read as each race loads (sub_824C8860 calls sub_8264DDD0) from XUserCreateAchievementEnumerator, which
// knows this PC's own player alone: at that same moment each PC reads its own player's, for the others. A
// championship is one session, begun once: its start is not the moment. Beating one who has 65 gives 65; one
// who has 64, 63 (sub_82534A38). The accounts sub_8264DF30 also counts are Xbox LIVE's: nobody's here.
REX_EXTERN(__imp__sub_8264DDD0);
REX_EXTERN(__imp__sub_8264DF30);
REX_EXTERN(__imp__sub_8264DEF0);
namespace {
bool OtherWon(uint64_t user, uint8_t which) {
  std::lock_guard lock(g_mutex);
  const auto it = g_others.find(user);
  bool won = false;
  if (it != g_others.end() && !Guest(user)) {  // what a PC says it has won is its player 1's: a guest has none
    std::lock_guard packets(g_packets.mutex);
    const auto told = g_packets.won.find(it->second);
    won = told != g_packets.won.end() && (told->second & which);
  }
  REXLOG_INFO("PGR4 online: a player beaten {} achievement {}{}", won ? "has" : "does not have",
              which == kWon64 ? 64 : 65, it == g_others.end() ? " (not one of the others)" : "");
  return won;
}
bool OthersAchievements() { return Pgr4Online() && REXCVAR_GET(pgr4_online_others_achievements); }
}  // namespace
REX_HOOK_RAW(sub_8264DDD0) {
  if (OthersAchievements()) {
    std::lock_guard lock(g_mutex);
    ReadWon();
    REXLOG_INFO("PGR4 online: a race loads: this player {} achievement 64, {} 65", g_won & kWon64 ? "has" : "does not have",
                g_won & kWon65 ? "has" : "does not have");
  }
  __imp__sub_8264DDD0(ctx, base);
}
REX_HOOK_RAW(sub_8264DF30) {
  if (!OthersAchievements()) return __imp__sub_8264DF30(ctx, base);
  ctx.r3.u64 = OtherWon(ctx.r5.u64, kWon65);
}
REX_HOOK_RAW(sub_8264DEF0) {
  if (!OthersAchievements()) return __imp__sub_8264DEF0(ctx, base);
  ctx.r3.u64 = OtherWon(ctx.r4.u64, kWon64);
}

int Pgr4OnlineDeviceOf(const uint8_t* base, uint64_t user) {
  for (int i = 0; i < 2; ++i)
    if (const uint32_t index = Be32(base, kLocalPlayers[i]);
        index < 4 && Be64(base, kPlayerUsers + index * kPlayerBytes) == user)
      return Pgr4PlayerDevice(i);
  std::lock_guard lock(g_mutex);
  const auto it = g_others.find(user);
  if (it == g_others.end()) return -1;
  std::lock_guard packets(g_packets.mutex);
  const auto said = g_packets.playing.find(it->second);
  if (said == g_packets.playing.end()) return -1;
  const int device = said->second[Guest(user) ? 1 : 0];
  return device <= 3 ? device - 1 : -1;  // a later version's own: no sign
}

bool Pgr4OnlineInSession() {
  if (!Pgr4Online()) return false;
  std::lock_guard lock(g_mutex);
  return !g_sessions.empty();
}
bool Pgr4OnlineSameRace() { return Pgr4Online() && REXCVAR_GET(pgr4_online_same_race); }
bool Pgr4OnlineCheckChosen() { return Pgr4Online() && REXCVAR_GET(pgr4_online_check_chosen); }

uint32_t Pgr4OnlineText(uint32_t asked) {
  constexpr uint32_t kNoneFound = 0xF9B5341C;     // IDS_NETWORK_NO_EXHIBITION_GAMES
  constexpr uint32_t kSessionError = 0x4D8F5F17;  // IDS_XBL_SESSION_ERROR
  constexpr uint32_t kWrongVersion = 4192;        // IDS_BS_NETWORK_WRONG_VERSION
  constexpr uint32_t kNetworkIssue = 4184;        // IDS_BS_ERROR_NETWORK_ISSUE
  constexpr uint32_t kNotWithAll = 0x6FEE9F3E;    // IDS_NETWORK_JOIN_FAILED_COMMUNICATION
  if ((asked != kNoneFound && asked != kSessionError) || !Pgr4Online() ||
      !REXCVAR_GET(pgr4_online_clear_texts))
    return asked;
  std::lock_guard lock(g_mutex);
  if (asked == kSessionError) return g_room_kept ? kNotWithAll : kNetworkIssue;
  return g_trouble == Trouble::kOtherVersion ? kWrongVersion
         : g_trouble == Trouble::kNoAnswer   ? kNetworkIssue
                                             : asked;
}

// The race waits for its players for ever (WaitingForOthers.lua). One who says nothing is left behind by
// the game itself after 4 or 6 s, 19 or 21 s when not heard yet (sub_82669FE8, which marks them at
// +0x6B6); one who is there but never
// ready is marked here the same way, and the game does the rest.
REX_EXTERN(sub_8266C398);  // (players, number)
void Pgr4OnlineStartWait(PPCContext& ctx, uint8_t* base, uint32_t core) {
  if (!Pgr4Online() || !REXCVAR_GET(pgr4_online_time_limits)) return;
  const uint64_t now = GetTickCount64();
  {
    std::lock_guard lock(g_mutex);
    if (ctx.r3.u32) {
      g_start_since = 0;
      return;
    }
    if (!g_start_since) g_start_since = now;
    if (now - g_start_since <= kStartMost) return;
    g_start_since = now;
  }
  const PPCContext saved = ctx;
  const uint32_t race = Be32(base, core + 0x40), count = Be32(base, race + 0x210);
  for (uint32_t i = 0; i < count && i < 8; ++i) {
    ctx = saved;
    ctx.r3.u64 = Be32(base, core + 0x30);
    ctx.r4.u64 = base[race + 0x208 + i];
    sub_8266C398(ctx, base);
    const uint32_t player = ctx.r3.u32;
    if (!player || int32_t(Be32(base, player + 0x10)) >= 0x11) continue;
    const auto ask = [&](uint32_t what) {
      ctx = saved;
      ctx.r3.u64 = player;
      rex::runtime::ResolveIndirectFunction(Be32(base, Be32(base, player) + what))(ctx, base);
      return ctx.r3.u32;
    };
    if (ask(4) != 1 || uint8_t(ask(8))) continue;  // sub_82669FE8's own test: a person, not on this PC
    REXLOG_WARN("PGR4 online: a player still not ready after {} s (state {:X}): left behind",
                kStartMost / 1000, Be32(base, player + 0x10));
    base[player + 0x6B6] = 1;
  }
  ctx = saved;
}

// (party, SOCKADDR) and (race, SOCKADDR by value): another PC asks to enter. One that was sent out has the
// game's own refusal, 3 (UIEnums.NetJoinErrors.BANNED): its screen says why.
REX_EXTERN(sub_8266F9B8);
REX_EXTERN(__imp__sub_82670870);
REX_HOOK_RAW(sub_82670870) {
  if (!Pgr4Online() || !SentOutAsks(base, Be32(base, ctx.r3.u32 + 8), Be32(base, ctx.r4.u32 + 4), "it"))
    return __imp__sub_82670870(ctx, base);
  ctx.r5.u64 = ctx.r4.u64;
  ctx.r4.u64 = 3;
  sub_8266F9B8(ctx, base);
}
REX_EXTERN(sub_8265D338);
REX_EXTERN(__imp__sub_826655C0);
REX_HOOK_RAW(sub_826655C0) {
  if (!Pgr4Online() || !SentOutAsks(base, Be32(base, ctx.r3.u32 + 0x3C), ctx.r4.u32, "its race"))
    return __imp__sub_826655C0(ctx, base);
  const PPCContext saved = ctx;
  const uint32_t stack = saved.r1.u32 - 0x100, address = stack + 0x60;
  Put64(base, address, saved.r4.u64);
  Put64(base, address + 8, saved.r5.u64);
  ctx.r1.u64 = stack;
  ctx.r4.u64 = 3;
  ctx.r5.u64 = address;
  sub_8265D338(ctx, base);
  ctx = saved;
}

// The session's own update, on every pass of the game's network code. A session its host keeps without
// this PC is given up as after any failed request; a race goes to its end first.
REX_EXTERN(__imp__sub_828A3E28);
REX_HOOK_RAW(sub_828A3E28) {
  const uint32_t object = ctx.r3.u32;
  if (Pgr4Online()) {
    std::lock_guard lock(g_mutex);
    for (const auto& [handle, session] : g_sessions)
      if (session->object == object && !session->ranking.places.empty() &&
          GetTickCount64() - session->ranked_at > kPlacesMost)
        SendRanking(base, *session);
    for (const auto& [handle, session] : g_sessions)
      if (session->object == object && session->lost && !session->started &&
          Be32(base, object + kState) != kGivenUp) {
        REXLOG_WARN("PGR4 online: {} session: its host goes on without this PC: given up",
                    NameOf(base, object));
        g_room_kept = true;
        Put32(base, object + kState, kGivenUp);
      }
  }
  __imp__sub_828A3E28(ctx, base);
  if (Pgr4P2Probe() && Pgr4Online()) Watch(base, object);
}
