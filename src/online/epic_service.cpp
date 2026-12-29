// epic_service.h.
#include "epic_service.h"

#ifdef PGR4_EPIC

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
#include <cstdio>
#include <cstring>
#include <mutex>
#include <optional>
#include <regex>
#include <set>
#include <string_view>
#include <thread>
#include <utility>
#include <variant>

#include <eos_connect.h>
#include <eos_init.h>
#include <eos_lobby.h>
#include <eos_logging.h>
#include <eos_p2p.h>
#include <eos_sdk.h>
#include <eos_version.h>

namespace pgr4::online {

namespace {

using Clock = std::chrono::steady_clock;
using Time = Clock::time_point;
using std::chrono::milliseconds;
using std::chrono::seconds;

constexpr wchar_t kLibrary[] = L"EOSSDK-Win64-Shipping.dll";
constexpr char kBucket[] = "pgr4";

// The thread's rest when nothing calls it: with other PCs, how late one of their packets can be read.
constexpr DWORD kRestNear = 1, kRest = 30;
// What Epic refused is tried again after this long, twice as long each time (RFC 6298, 2.1 and 2.4).
constexpr seconds kFirstRetry{1}, kLastRetry{60};
// The longest the game itself waits for a player it had heard from (sub_82669FE8): packets still pass this long
// after a PC has left, and a host found by a search has this long to answer.
constexpr milliseconds kSilence{6000};
constexpr milliseconds kHeard{4000};       // the same for the game's host
constexpr int kAsks = 4;                   // of each host, the best kept
constexpr milliseconds kAskAgain{1000};    // without any answer (RFC 6298, 2.1), then twice as long
constexpr seconds kLongestStop{5};         // Windows's own patience for a closing window (HungAppTimeout)
constexpr seconds kFaulty{15};             // the game gives up entering a session (0x82002E60)

// The packets' channels: the game's, as they are, and this file's.
constexpr uint8_t kGame = 0, kControl = 1;
enum Control : uint8_t { kAsk = 1, kAnswer = 2, kGive = 3, kKept = 4 };
// A link's name says what it is for; a new one each time: Epic's news of an old link may come late.
constexpr std::string_view kGameLink = "PGR4G", kAskLink = "PGR4Q";
constexpr size_t kStrangersMost = 64;  // EOS_LOBBY_MAX_LOBBY_MEMBERS

bool Ok(EOS_EResult result) { return result == EOS_EResult::EOS_Success; }
template <typename Info>
EOS_EResult ResultOf(const Info* info) {
  return info ? info->ResultCode : EOS_EResult::EOS_Canceled;  // the game closed before Epic answered
}
int64_t Since(Time then) {
  return std::chrono::duration_cast<milliseconds>(Clock::now() - then).count();
}

struct Retry {
  seconds wait = kFirstRetry;
  std::optional<Time> at;
  bool Waiting() const { return at && Clock::now() < *at; }
  void Later() {
    at = Clock::now() + wait;
    wait = std::min(wait * 2, kLastRetry);
  }
  void Reset() { *this = {}; }
};

// ---- Epic's texts. A player's (EOS_ProductUserId) is 32 hexadecimal digits.

int Digit(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  return -1;
}
std::string TextOf(const PeerId& peer) {
  static constexpr char kDigits[] = "0123456789abcdef";
  std::string text;
  for (const uint8_t b : peer.bytes) {
    text += kDigits[b >> 4];
    text += kDigits[b & 15];
  }
  return text;
}
PeerId PeerOf(EOS_ProductUserId user) {
  char text[EOS_PRODUCTUSERID_MAX_LENGTH + 1] = {};
  int32_t size = sizeof(text);
  PeerId peer;
  if (!user || !Ok(EOS_ProductUserId_ToString(user, text, &size)) ||
      std::strlen(text) != 2 * peer.bytes.size())
    return {};
  for (size_t i = 0; i < peer.bytes.size(); ++i) {
    const int high = Digit(text[2 * i]), low = Digit(text[2 * i + 1]);
    if (high < 0 || low < 0) return {};
    peer.bytes[i] = uint8_t(high << 4 | low);
  }
  return peer;
}
EOS_ProductUserId UserOf(const PeerId& peer) {
  return EOS_ProductUserId_FromString(TextOf(peer).c_str());
}

std::string LobbyOf(RoomId id) {
  char text[32];
  std::snprintf(text, sizeof(text), "pgr4%016llx", static_cast<unsigned long long>(id));
  return text;
}
RoomId RoomOf(const char* lobby) {
  if (!lobby || std::strlen(lobby) != 20 || std::strncmp(lobby, "pgr4", 4) != 0) return 0;
  RoomId id = 0;
  for (const char* c = lobby + 4; *c; ++c) {
    const int digit = Digit(*c);
    if (digit < 0) return 0;
    id = id << 4 | RoomId(digit);
  }
  return id;
}

std::string NewLinkName(std::string_view kind) {
  uint64_t number[2] = {};
  BCryptGenRandom(nullptr, reinterpret_cast<PUCHAR>(number), sizeof(number),
                  BCRYPT_USE_SYSTEM_PREFERRED_RNG);
  char text[EOS_P2P_SOCKETID_SOCKETNAME_SIZE];
  std::snprintf(text, sizeof(text), "%s%016llx", std::string(kind).c_str(),
                static_cast<unsigned long long>(number[0]));
  return text;
}
EOS_P2P_SocketId SocketOf(const std::string& name) {
  EOS_P2P_SocketId socket = {};
  socket.ApiVersion = EOS_P2P_SOCKETID_API_LATEST;
  std::snprintf(socket.SocketName, sizeof(socket.SocketName), "%s", name.c_str());
  return socket;
}

// Epic's own messages: identifiers and addresses taken out.
std::string Masked(const char* text) {
  static const std::regex kAddress(
      R"((\d{1,3}(\.\d{1,3}){3}(:\d+)?)|([0-9A-Fa-f]{0,4}(:[0-9A-Fa-f]{0,4}){3,}))");
  static const std::regex kIdentifier(R"([0-9A-Za-z_\-]*\d[0-9A-Za-z_\-]*)");
  const std::string line = std::regex_replace(std::string(text ? text : ""), kAddress, "<address>");
  std::string out;
  size_t at = 0;
  for (auto it = std::sregex_iterator(line.begin(), line.end(), kIdentifier);
       it != std::sregex_iterator(); ++it) {
    out.append(line, at, size_t(it->position()) - at);
    out += it->length() >= 16 ? std::string("<identifier>") : it->str();
    at = size_t(it->position() + it->length());
  }
  return out.append(line, at, std::string::npos);
}

// ---- A room's settings as a lobby's attributes. Epic writes their names in capitals.

using Value = std::variant<int64_t, std::string>;
using Values = std::map<std::string, Value>;
constexpr char kOpen[] = "OPEN", kListed[] = "LISTED", kData[] = "DATA", kVersion[] = "PROTOCOL";

std::string KeyOf(uint32_t key) {
  char text[16];
  std::snprintf(text, sizeof(text), "K%08X", key);
  return text;
}

constexpr char kLetters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
std::string ToBase64(const std::vector<uint8_t>& data) {
  std::string text;
  uint32_t bits = 0;
  int count = 0;
  for (const uint8_t b : data) {
    bits = bits << 8 | b;
    for (count += 8; count >= 6; count -= 6) text += kLetters[bits >> (count - 6) & 63];
  }
  if (count) text += kLetters[bits << (6 - count) & 63];
  return text;
}
bool FromBase64(const std::string& text, std::vector<uint8_t>& data) {
  uint32_t bits = 0;
  int count = 0;
  for (const char c : text) {
    const char* letter = c ? std::strchr(kLetters, c) : nullptr;
    if (!letter) return false;
    bits = bits << 6 | uint32_t(letter - kLetters);
    if ((count += 6) >= 8) {
      count -= 8;
      data.push_back(uint8_t(bits >> count));
    }
  }
  return data.size() <= kRoomDataMax;
}

Values ValuesOf(const RoomSettings& settings) {
  Values values;
  values[kOpen] = int64_t(settings.open);
  values[kListed] = int64_t(settings.listed);
  values[kData] = ToBase64(settings.data);
  values[kVersion] = int64_t(settings.protocol);
  for (const auto& [key, value] : settings.keys) values[KeyOf(key)] = int64_t(value);
  return values;
}
// Written by another PC: what makes no sense is left out.
RoomSettings SettingsOf(const Values& values) {
  RoomSettings settings;
  settings.protocol = 0;
  for (const auto& [name, value] : values) {
    const int64_t* number = std::get_if<int64_t>(&value);
    if (name == kData) {
      const std::string* text = std::get_if<std::string>(&value);
      if (!text || !FromBase64(*text, settings.data)) settings.data.clear();
    } else if (!number) {
      continue;
    } else if (name == kOpen) {
      settings.open = uint32_t(std::clamp<int64_t>(*number, 0, UINT32_MAX));
    } else if (name == kVersion) {
      settings.protocol = uint32_t(std::clamp<int64_t>(*number, 0, UINT32_MAX));
    } else if (name == kListed) {
      settings.listed = *number != 0;
    } else if (unsigned key = 0; name.size() == 9 && std::sscanf(name.c_str(), "K%8X", &key) == 1) {
      settings.keys[key] = uint64_t(*number);
    }
  }
  return settings;
}

struct ReleaseDetails {
  void operator()(EOS_HLobbyDetails details) const { EOS_LobbyDetails_Release(details); }
};
using Details = std::shared_ptr<std::remove_pointer_t<EOS_HLobbyDetails>>;

// ---- The service.

class Epic final : public EpicService {
 public:
  explicit Epic(EpicSetup setup) : setup_(std::move(setup)) {
    wake_ = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    // Precise whatever else runs on this PC (Windows 10 1803); otherwise an ordinary one.
    timer_ = CreateWaitableTimerExW(nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
                                    TIMER_ALL_ACCESS);
    if (!timer_) timer_ = CreateWaitableTimerW(nullptr, FALSE, nullptr);
    thread_ = std::thread([this] { Run(); });
  }
  ~Epic() override {
    {
      std::lock_guard lock(mutex_);
      stop_ = true;
    }
    SetEvent(wake_);
    thread_.join();
    CloseHandle(timer_);
    CloseHandle(wake_);
  }

  PeerId Self() const override {
    std::lock_guard lock(mutex_);
    return self_shown_;
  }
  void SetAccount(const std::string& number, const std::string& proof) override {
    Later([this, number, proof] { DoSetAccount(number, proof); });
  }
  void Create(RoomId id, const RoomSettings& settings, std::function<void(bool)> done) override {
    Later([this, id, settings, done] { DoCreate(id, settings, done); });
  }
  void Join(RoomId id, std::function<void(bool)> done) override {
    Later([this, id, done] { DoJoin(id, done); });
  }
  void Leave(RoomId id, std::function<void()> done) override {
    Later([this, id, done] { DoLeave(id, done); });
  }
  void Update(RoomId id, const RoomSettings& settings) override {
    Later([this, id, settings] { DoUpdate(id, settings); });
  }
  void Claim(RoomId id, std::function<void(std::vector<Room>)> done) override {
    Later([this, id, done] { DoClaim(id, done); });
  }
  void SendOut(RoomId id, const PeerId& peer) override {
    Later([this, id, peer] { DoSendOut(id, peer); });
  }
  void Search(const std::map<uint32_t, uint64_t>& keys, uint32_t open, size_t most,
              Looked done) override {
    Later([this, keys, open, most, done] { DoSearch(keys, open, most, done); });
  }
  void Find(RoomId id, Looked done) override {
    Later([this, id, done] { DoFind(id, done); });
  }
  void Measure(const std::vector<PeerId>& peers, std::function<void(std::vector<int>)> done) override {
    Later([this, peers, done] { DoMeasure(peers, done); });
  }
  bool Near(const PeerId& peer) const override {
    std::lock_guard lock(mutex_);
    return near_shown_.count(peer) != 0;
  }
  void Send(const PeerId& peer, const uint8_t* data, size_t size) override {
    if (!size || size > kPacketMax) return;
    {
      std::lock_guard lock(mutex_);
      if (!near_shown_.count(peer)) return;
      packets_.push_back({peer, {data, data + size}});
    }
    SetEvent(wake_);
  }

 private:
  struct Packet {
    PeerId to;
    std::vector<uint8_t> data;
  };

  void Later(std::function<void()> what) {
    {
      std::lock_guard lock(mutex_);
      asked_.push_back(std::move(what));
    }
    SetEvent(wake_);
  }

  // ---- Epic's thread: all that follows. Nothing is called with mutex_ held.

  struct Link {
    std::string name;
    bool up = false;
    Time since = Clock::now();  // asked for, then up
  };
  // A PC in a room with this one, or that was moments ago.
  struct Other {
    int number = 0;  // in the log
    EOS_ProductUserId user = nullptr;
    std::vector<Link> links;
    Retry again;  // a link that closed: `at` empty while none is to be opened from here
    std::optional<Time> until;  // no longer in a room with this one
    Time alone = Clock::now();  // since when without a link that is up
    std::optional<Time> heard;  // the game's last packet from there
    bool told = false;
  };
  struct Mine {
    PeerId owner;
    std::set<PeerId> peers;  // the others
    std::set<PeerId> lost;   // of these: Epic lost them, which their link may not have
    RoomSettings settings;   // as last read
    bool claimed = false;    // this PC is to be its owner
    bool listed = false;     // it answers those who found it
    Values written;          // by the owner: what the lobby has
    std::optional<RoomSettings> to_write;
    Time to_write_since;
    bool told = false;
    bool writing = false, giving = false;
    std::optional<PeerId> give_to;
    std::map<PeerId, Time> send_out;  // still in the lobby, since when
    bool sending_out = false;
    Retry again;
    std::optional<Time> refused, ask_at;  // claimed: since when its owner keeps it, asked again then
    bool out = false;                     // of the lobby, without having asked
  };
  struct Target {
    PeerId id;
    std::string link;  // its own; empty: the one with a PC that is near
    bool up = false, over = false;
    int best = -1, answers = 0;
    Time sent;
    milliseconds wait = kAskAgain;
  };
  struct Measured {
    std::vector<Target> targets;
    std::function<void(std::vector<int>)> done;
    Time until;
  };
  // What Epic was asked: every one is answered, by Epic or at the end.
  struct Pending {
    virtual ~Pending() = default;
    virtual void Unanswered() = 0;
    Epic* self = nullptr;
    const char* what = "";
    Time since = Clock::now();
  };
  template <typename Info>
  struct Call final : Pending {
    std::function<void(const Info*)> then;
    void Unanswered() override { then(nullptr); }
  };
  template <typename Info>
  void* On(const char* what, std::function<void(const Info*)> then) {
    auto* call = new Call<Info>;
    call->self = this;
    call->what = what;
    call->then = std::move(then);
    pending_.insert(call);
    return call;
  }
  template <typename Info>
  static void EOS_CALL Answered(const Info* info) {
    if (!EOS_EResult_IsOperationComplete(info->ResultCode)) return;  // Epic tries again by itself
    const std::unique_ptr<Call<Info>> call(static_cast<Call<Info>*>(info->ClientData));
    call->self->pending_.erase(call.get());
    const bool fine = Ok(info->ResultCode) || info->ResultCode == EOS_EResult::EOS_NotFound ||
                      info->ResultCode == EOS_EResult::EOS_InvalidUser;
    call->self->Say(std::string(call->what) + ": " + EOS_EResult_ToString(info->ResultCode) + " (" +
                        std::to_string(Since(call->since)) + " ms)",
                    !fine);
    call->then(info);
  }

  void Say(const std::string& line, bool error = false) const {
    if (setup_.log) setup_.log("Epic: " + line, error);
  }
  bool Good(const char* what, EOS_EResult result) const {
    if (Ok(result)) return true;
    Say(std::string(what) + ": " + EOS_EResult_ToString(result), true);
    return false;
  }

  static void EOS_CALL Logged(const EOS_LogMessage* message) {
    if (logged_by_)
      logged_by_->Say(std::string("its ") + message->Category + ": " + Masked(message->Message),
                      message->Level <= EOS_ELogLevel::EOS_LOG_Error);
  }

  bool Start() {
    const Time since = Clock::now();
    EOS_InitializeOptions start = {};
    start.ApiVersion = EOS_INITIALIZE_API_LATEST;
    start.ProductName = "PGR4";
    start.ProductVersion = "1";
    if (!Good("its SDK does not start", EOS_Initialize(&start))) return false;
    logged_by_ = this;
    EOS_Logging_SetCallback(&Logged);
    EOS_Logging_SetLogLevel(EOS_ELogCategory::EOS_LC_ALL_CATEGORIES, EOS_ELogLevel::EOS_LOG_Warning);

    EOS_Platform_Options options = {};
    options.ApiVersion = EOS_PLATFORM_OPTIONS_API_LATEST;
    options.ProductId = setup_.product.c_str();
    options.SandboxId = setup_.sandbox.c_str();
    options.DeploymentId = setup_.deployment.c_str();
    options.ClientCredentials.ClientId = setup_.client.c_str();
    options.ClientCredentials.ClientSecret = setup_.secret.c_str();
    options.bIsServer = EOS_FALSE;
    options.Flags = EOS_PF_DISABLE_OVERLAY | EOS_PF_DISABLE_SOCIAL_OVERLAY;
    platform_ = EOS_Platform_Create(&options);
    if (!platform_) {
      Say("its SDK does not take the identifiers", true);
      EOS_Shutdown();
      return false;
    }
    connect_ = EOS_Platform_GetConnectInterface(platform_);
    lobby_ = EOS_Platform_GetLobbyInterface(platform_);
    p2p_ = EOS_Platform_GetP2PInterface(platform_);
    EOS_P2P_SetRelayControlOptions relay = {};
    relay.ApiVersion = EOS_P2P_SETRELAYCONTROL_API_LATEST;
    relay.RelayControl = EOS_ERelayControl::EOS_RC_AllowRelays;
    Good("the relays in reserve", EOS_P2P_SetRelayControl(p2p_, &relay));
    ListenToAll();
    Say(std::string("SDK ") + EOS_GetVersion() + " ready (" + std::to_string(Since(since)) + " ms)");
    return true;
  }

  void Rest(DWORD ms) {
    LARGE_INTEGER due;
    due.QuadPart = -10000ll * ms;
    if (!timer_ || !SetWaitableTimer(timer_, &due, 0, nullptr, nullptr, FALSE)) {
      WaitForSingleObject(wake_, ms);
      return;
    }
    const HANDLE both[] = {wake_, timer_};
    WaitForMultipleObjects(2, both, FALSE, INFINITE);
  }

  void Run() {
    const bool ready = Start();
    std::optional<Time> stop_by;
    for (;;) {
      if (!ready) {
        WaitForSingleObject(wake_, INFINITE);
      } else {
        const bool busy = !rooms_.empty() || !others_.empty() || !measures_.empty() ||
                          !answered_links_.empty() || stop_by;
        Rest(busy ? kRestNear : kRest);
      }
      std::vector<std::function<void()>> asked;
      std::vector<Packet> packets;
      bool stop;
      {
        std::lock_guard lock(mutex_);
        asked.swap(asked_);
        packets.swap(packets_);
        stop = stop_;
      }
      for (const auto& what : asked) what();  // without Epic or signed out, each says no by itself
      if (!ready) {
        if (stop) return;
        continue;
      }
      if (!stop) SignInWhenDue();
      for (const Packet& packet : packets) SendGame(packet);
      EOS_Platform_Tick(platform_);
      Receive();
      SettleRooms();
      SettleOthers();
      SettleMeasures(stop);
      Show();
      if (setup_.probe) Probe();
      if (!stop) continue;
      if (!stop_by) stop_by = Clock::now() + kLongestStop;
      while (!rooms_.empty()) DoLeave(rooms_.begin()->first, [] {});
      if ((leaving_.empty() && !entering_) || Clock::now() >= *stop_by) break;
    }
    if (!leaving_.empty() || entering_) Say("closed before every room was left", true);
    for (auto& [id, other] : others_) CloseLinks(other);
    found_.clear();
    EOS_Platform_Release(platform_);
    // Whatever Epic has not answered by now, it never will.
    user_ = nullptr;
    while (!pending_.empty()) {
      const std::unique_ptr<Pending> call(*pending_.begin());
      pending_.erase(pending_.begin());
      call->Unanswered();
    }
    EOS_Shutdown();
    logged_by_ = nullptr;
    Say("closed");
  }

  // What the other threads see.
  void Show() {
    if (!shown_changed_) return;
    shown_changed_ = false;
    std::set<PeerId> around;
    for (const auto& [id, other] : others_) around.insert(id);
    std::lock_guard lock(mutex_);
    self_shown_ = user_ ? self_ : PeerId{};
    near_shown_ = std::move(around);
  }

  // ---- Who plays.

  void DoSetAccount(const std::string& number, const std::string& proof) {
    const bool asked = std::exchange(asked_proof_, false);
    if (number != number_) {
      number_ = number;
      if (user_) SignOut();
      wanted_ = !number.empty();
      sign_in_.Reset();
    }
    proof_ = proof;
    if (number.empty() || user_) return;  // in already: kept for when Epic asks for a newer one
    wanted_ = true;
    if (!asked) sign_in_.Reset();  // the server is there again, or the player is back in the menu
  }

  void SignInWhenDue() {
    if (!wanted_ || signing_in_ || sign_in_.Waiting()) return;
    if (!proof_.empty()) {
      SignIn();
    } else if (!asked_proof_) {
      asked_proof_ = true;
      if (setup_.renew) setup_.renew();
    }
  }

  // A proof serves once: the next time asks for a newer one.
  void SignIn() {
    signing_in_ = true;
    const std::string proof = std::exchange(proof_, {});
    EOS_Connect_Credentials credentials = {};
    credentials.ApiVersion = EOS_CONNECT_CREDENTIALS_API_LATEST;
    credentials.Token = proof.c_str();
    credentials.Type = EOS_EExternalCredentialType::EOS_ECT_OPENID_ACCESS_TOKEN;
    EOS_Connect_LoginOptions options = {};
    options.ApiVersion = EOS_CONNECT_LOGIN_API_LATEST;
    options.Credentials = &credentials;
    using Info = EOS_Connect_LoginCallbackInfo;
    EOS_Connect_Login(connect_, &options, On<Info>("sign-in", [this, number = number_](const Info* i) {
      const EOS_EResult result = ResultOf(i);
      if (Ok(result)) return SignedIn(i->LocalUserId, number);
      if (result == EOS_EResult::EOS_InvalidUser && i->ContinuanceToken && number == number_)
        return NewPlayer(i->ContinuanceToken, number);
      if (result == EOS_EResult::EOS_Connect_ExternalTokenValidationFailed ||
          result == EOS_EResult::EOS_Connect_InvalidToken ||
          result == EOS_EResult::EOS_Connect_UnsupportedTokenType ||
          result == EOS_EResult::EOS_Connect_ExternalServiceConfigurationFailure)
        Say("it does not take the account's proof: is the sandbox's OpenID provider the Firebase "
            "project?",
            true);
      SignInLater();
    }), &Answered<Info>);
  }

  // The account's first time: Epic gives it a number of its own.
  void NewPlayer(EOS_ContinuanceToken token, const std::string& number) {
    EOS_Connect_CreateUserOptions options = {};
    options.ApiVersion = EOS_CONNECT_CREATEUSER_API_LATEST;
    options.ContinuanceToken = token;
    using Info = EOS_Connect_CreateUserCallbackInfo;
    EOS_Connect_CreateUser(connect_, &options, On<Info>("a new player", [this, number](const Info* i) {
      if (Ok(ResultOf(i))) return SignedIn(i->LocalUserId, number);
      SignInLater();
    }), &Answered<Info>);
  }

  void SignInLater() {
    signing_in_ = false;
    if (!wanted_) return;
    sign_in_.Later();
  }

  void SignedIn(EOS_ProductUserId user, const std::string& number) {
    signing_in_ = false;
    if (number != number_) {  // another account since
      LogOut(user);
      return;
    }
    wanted_ = false;
    sign_in_.Reset();
    const PeerId self = PeerOf(user);
    if (!self) {
      Say("FAULT: a player's identifier is not what is expected", true);
      LogOut(user);
      return;
    }
    if (user_ && self == self_) {
      Say("signed in for longer");
      return;
    }
    if (user_) SignOut();
    user_ = user;
    self_ = self;
    shown_changed_ = true;
    ListenToLinks();
    Say("signed in");
    EOS_P2P_QueryNATTypeOptions options = {};
    options.ApiVersion = EOS_P2P_QUERYNATTYPE_API_LATEST;
    using Info = EOS_P2P_OnQueryNATTypeCompleteInfo;
    EOS_P2P_QueryNATType(p2p_, &options, On<Info>("the router's kind", [this](const Info* i) {
      if (!Ok(ResultOf(i))) return;
      static constexpr const char* kKinds[] = {"unknown", "open", "moderate", "strict"};
      const auto kind = size_t(i->NATType);
      Say(std::string("the router: ") + (kind < std::size(kKinds) ? kKinds[kind] : "?"));
    }), &Answered<Info>);
  }

  void LogOut(EOS_ProductUserId user) {
    EOS_Connect_LogoutOptions options = {};
    options.ApiVersion = EOS_CONNECT_LOGOUT_API_LATEST;
    options.LocalUserId = user;
    using Info = EOS_Connect_LogoutCallbackInfo;
    EOS_Connect_Logout(connect_, &options, On<Info>("sign-out", [](const Info*) {}), &Answered<Info>);
  }
  void SignOut() {
    const EOS_ProductUserId user = user_;
    while (!rooms_.empty()) DoLeave(rooms_.begin()->first, [] {});
    SignedOut();
    LogOut(user);
  }
  // Every room goes with it.
  void SignedOut() {
    if (user_ && setup_.gone) setup_.gone();
    for (auto& [id, other] : others_) CloseLinks(other);
    others_.clear();
    rooms_.clear();
    found_.clear();
    early_gives_.clear();
    answered_links_.clear();
    held_.clear();
    for (const auto& [remove, id] : heard_) remove(p2p_, id);
    heard_.clear();
    user_ = nullptr;
    self_ = {};
    ++times_in_;
    shown_changed_ = true;
  }

  void ListenToAll() {
    EOS_Connect_AddNotifyAuthExpirationOptions expiration = {};
    expiration.ApiVersion = EOS_CONNECT_ADDNOTIFYAUTHEXPIRATION_API_LATEST;
    EOS_Connect_AddNotifyAuthExpiration(
        connect_, &expiration, this, [](const EOS_Connect_AuthExpirationCallbackInfo* i) {
          auto* const self = static_cast<Epic*>(i->ClientData);
          if (!self->user_ || PeerOf(i->LocalUserId) != self->self_) return;
          self->Say("signing in for longer");
          self->proof_.clear();  // as old as the sign-in that ends
          self->wanted_ = true;
        });
    EOS_Connect_AddNotifyLoginStatusChangedOptions status = {};
    status.ApiVersion = EOS_CONNECT_ADDNOTIFYLOGINSTATUSCHANGED_API_LATEST;
    EOS_Connect_AddNotifyLoginStatusChanged(
        connect_, &status, this, [](const EOS_Connect_LoginStatusChangedCallbackInfo* i) {
          auto* const self = static_cast<Epic*>(i->ClientData);
          if (i->CurrentStatus != EOS_ELoginStatus::EOS_LS_NotLoggedIn || !self->user_ ||
              PeerOf(i->LocalUserId) != self->self_)
            return;
          self->Say("signed out by Epic", true);
          self->SignedOut();
          self->proof_.clear();
          self->wanted_ = !self->number_.empty();
        });
    EOS_Lobby_AddNotifyLobbyMemberStatusReceivedOptions member = {};
    member.ApiVersion = EOS_LOBBY_ADDNOTIFYLOBBYMEMBERSTATUSRECEIVED_API_LATEST;
    EOS_Lobby_AddNotifyLobbyMemberStatusReceived(
        lobby_, &member, this, [](const EOS_Lobby_LobbyMemberStatusReceivedCallbackInfo* i) {
          static_cast<Epic*>(i->ClientData)->Member(*i);
        });
    EOS_Lobby_AddNotifyLobbyUpdateReceivedOptions update = {};
    update.ApiVersion = EOS_LOBBY_ADDNOTIFYLOBBYUPDATERECEIVED_API_LATEST;
    EOS_Lobby_AddNotifyLobbyUpdateReceived(
        lobby_, &update, this, [](const EOS_Lobby_LobbyUpdateReceivedCallbackInfo* i) {
          auto* const self = static_cast<Epic*>(i->ClientData);
          const auto room = self->rooms_.find(RoomOf(i->LobbyId));
          if (room == self->rooms_.end() || room->second.owner == self->self_) return;
          if (const Details details = self->Live(room->first))
            room->second.settings = SettingsOf(ReadValues(details.get()));
        });
    EOS_P2P_AddNotifyIncomingPacketQueueFullOptions full = {};
    full.ApiVersion = EOS_P2P_ADDNOTIFYINCOMINGPACKETQUEUEFULL_API_LATEST;
    EOS_P2P_AddNotifyIncomingPacketQueueFull(
        p2p_, &full, this, [](const EOS_P2P_OnIncomingPacketQueueFullInfo* i) {
          static_cast<Epic*>(i->ClientData)->Say("FAULT: no room left for the packets received", true);
        });
  }

  void ListenToLinks() {
    const auto heard = [this](auto* remove, EOS_NotificationId id) {
      if (id == EOS_INVALID_NOTIFICATIONID) Say("FAULT: a link's news cannot be heard", true);
      heard_.emplace_back(remove, id);
    };
    EOS_P2P_AddNotifyPeerConnectionRequestOptions request = {};
    request.ApiVersion = EOS_P2P_ADDNOTIFYPEERCONNECTIONREQUEST_API_LATEST;
    request.LocalUserId = user_;
    heard(&EOS_P2P_RemoveNotifyPeerConnectionRequest,
          EOS_P2P_AddNotifyPeerConnectionRequest(
              p2p_, &request, this, [](const EOS_P2P_OnIncomingConnectionRequestInfo* i) {
                static_cast<Epic*>(i->ClientData)->Requested(*i);
              }));
    EOS_P2P_AddNotifyPeerConnectionEstablishedOptions up = {};
    up.ApiVersion = EOS_P2P_ADDNOTIFYPEERCONNECTIONESTABLISHED_API_LATEST;
    up.LocalUserId = user_;
    heard(&EOS_P2P_RemoveNotifyPeerConnectionEstablished,
          EOS_P2P_AddNotifyPeerConnectionEstablished(
              p2p_, &up, this, [](const EOS_P2P_OnPeerConnectionEstablishedInfo* i) {
                static_cast<Epic*>(i->ClientData)->Up(*i);
              }));
    EOS_P2P_AddNotifyPeerConnectionInterruptedOptions down = {};
    down.ApiVersion = EOS_P2P_ADDNOTIFYPEERCONNECTIONINTERRUPTED_API_LATEST;
    down.LocalUserId = user_;
    heard(&EOS_P2P_RemoveNotifyPeerConnectionInterrupted,
          EOS_P2P_AddNotifyPeerConnectionInterrupted(
              p2p_, &down, this, [](const EOS_P2P_OnPeerConnectionInterruptedInfo* i) {
                static_cast<Epic*>(i->ClientData)->Down(*i);
              }));
    EOS_P2P_AddNotifyPeerConnectionClosedOptions closed = {};
    closed.ApiVersion = EOS_P2P_ADDNOTIFYPEERCONNECTIONCLOSED_API_LATEST;
    closed.LocalUserId = user_;
    heard(&EOS_P2P_RemoveNotifyPeerConnectionClosed,
          EOS_P2P_AddNotifyPeerConnectionClosed(
              p2p_, &closed, this, [](const EOS_P2P_OnRemoteConnectionClosedInfo* i) {
                static_cast<Epic*>(i->ClientData)->Closed(*i);
              }));
  }

  // ---- The rooms.

  Details Live(RoomId id) {
    const std::string lobby = LobbyOf(id);
    EOS_Lobby_CopyLobbyDetailsHandleOptions options = {};
    options.ApiVersion = EOS_LOBBY_COPYLOBBYDETAILSHANDLE_API_LATEST;
    options.LobbyId = lobby.c_str();
    options.LocalUserId = user_;
    EOS_HLobbyDetails details = nullptr;
    if (!Good("a room's details", EOS_Lobby_CopyLobbyDetailsHandle(lobby_, &options, &details)))
      return {};
    return {details, ReleaseDetails{}};
  }
  static Values ReadValues(EOS_HLobbyDetails details) {
    Values values;
    EOS_LobbyDetails_GetAttributeCountOptions count = {};
    count.ApiVersion = EOS_LOBBYDETAILS_GETATTRIBUTECOUNT_API_LATEST;
    const uint32_t n = EOS_LobbyDetails_GetAttributeCount(details, &count);
    for (uint32_t i = 0; i < n; ++i) {
      EOS_LobbyDetails_CopyAttributeByIndexOptions options = {};
      options.ApiVersion = EOS_LOBBYDETAILS_COPYATTRIBUTEBYINDEX_API_LATEST;
      options.AttrIndex = i;
      EOS_Lobby_Attribute* attribute = nullptr;
      if (!Ok(EOS_LobbyDetails_CopyAttributeByIndex(details, &options, &attribute)) || !attribute)
        continue;
      if (const EOS_Lobby_AttributeData* data = attribute->Data; data && data->Key) {
        if (data->ValueType == EOS_ELobbyAttributeType::EOS_AT_INT64)
          values[data->Key] = int64_t(data->Value.AsInt64);
        else if (data->ValueType == EOS_ELobbyAttributeType::EOS_AT_STRING && data->Value.AsUtf8)
          values[data->Key] = std::string(data->Value.AsUtf8);
      }
      EOS_Lobby_Attribute_Release(attribute);
    }
    return values;
  }
  static PeerId OwnerIn(EOS_HLobbyDetails details) {
    EOS_LobbyDetails_GetLobbyOwnerOptions options = {};
    options.ApiVersion = EOS_LOBBYDETAILS_GETLOBBYOWNER_API_LATEST;
    return PeerOf(EOS_LobbyDetails_GetLobbyOwner(details, &options));
  }
  static std::vector<PeerId> PeersIn(EOS_HLobbyDetails details) {
    std::vector<PeerId> peers;
    EOS_LobbyDetails_GetMemberCountOptions count = {};
    count.ApiVersion = EOS_LOBBYDETAILS_GETMEMBERCOUNT_API_LATEST;
    const uint32_t n = EOS_LobbyDetails_GetMemberCount(details, &count);
    for (uint32_t i = 0; i < n; ++i) {
      EOS_LobbyDetails_GetMemberByIndexOptions options = {};
      options.ApiVersion = EOS_LOBBYDETAILS_GETMEMBERBYINDEX_API_LATEST;
      options.MemberIndex = i;
      if (const PeerId peer = PeerOf(EOS_LobbyDetails_GetMemberByIndex(details, &options)))
        peers.push_back(peer);
    }
    return peers;
  }
  Room RoomIn(RoomId id, const Mine& mine) const {
    Room room{id, mine.owner, {mine.peers.begin(), mine.peers.end()}, mine.settings};
    room.peers.push_back(self_);
    return room;
  }

  void DoCreate(RoomId id, const RoomSettings& settings, const std::function<void(bool)>& done) {
    if (!user_ || !id || rooms_.count(id) || leaving_.count(id)) return done(false);
    const std::string lobby = LobbyOf(id);
    EOS_Lobby_CreateLobbyOptions options = {};
    options.ApiVersion = EOS_LOBBY_CREATELOBBY_API_LATEST;
    options.LocalUserId = user_;
    options.MaxLobbyMembers = kRoomPeersMax;
    // Anyone who knows its identifier can enter, as a session of the console's; a search has kOpen.
    options.PermissionLevel = EOS_ELobbyPermissionLevel::EOS_LPL_PUBLICADVERTISED;
    options.bPresenceEnabled = EOS_FALSE;
    options.bAllowInvites = EOS_FALSE;
    options.BucketId = kBucket;
    options.bDisableHostMigration = EOS_FALSE;
    options.bEnableRTCRoom = EOS_FALSE;
    options.LobbyId = lobby.c_str();
    options.bEnableJoinById = EOS_FALSE;
    options.bCrossplayOptOut = EOS_FALSE;
    ++entering_;
    using Info = EOS_Lobby_CreateLobbyCallbackInfo;
    EOS_Lobby_CreateLobby(lobby_, &options, On<Info>("room made", [this, id, settings, done,
                                                                   times = times_in_](const Info* i) {
      --entering_;
      if (!Ok(ResultOf(i)) || times != times_in_) return done(false);
      if (RoomOf(i->LobbyId) != id) Say("FAULT: a room has not the identifier it was given", true);
      Mine& mine = rooms_[id];
      mine.owner = self_;
      mine.claimed = true;
      Write(mine, settings);
      done(true);
    }), &Answered<Info>);
  }

  void DoJoin(RoomId id, const std::function<void(bool)>& done) {
    if (!user_ || !id) return done(false);
    if (rooms_.count(id)) return done(true);
    if (const auto leaving = leaving_.find(id); leaving != leaving_.end()) {
      leaving->second.push_back([this, id, done] { DoJoin(id, done); });
      return;
    }
    if (found_.count(id)) return Enter(id, done);
    // Told by another player, not found by a search.
    Look("room to enter", id, {}, 1, [this, id, done](const std::vector<Room>&, bool) {
      if (!user_ || !found_.count(id)) return done(false);
      Enter(id, done);
    });
  }

  void Enter(RoomId id, const std::function<void(bool)>& done) {
    const Details details = found_[id];
    EOS_Lobby_JoinLobbyOptions options = {};
    options.ApiVersion = EOS_LOBBY_JOINLOBBY_API_LATEST;
    options.LobbyDetailsHandle = details.get();
    options.LocalUserId = user_;
    options.bPresenceEnabled = EOS_FALSE;
    ++entering_;
    using Info = EOS_Lobby_JoinLobbyCallbackInfo;
    EOS_Lobby_JoinLobby(lobby_, &options, On<Info>("room entered", [this, id, done, details,
                                                                   times = times_in_](const Info* i) {
      --entering_;
      if (!Ok(ResultOf(i)) || times != times_in_) return done(false);
      Mine& mine = rooms_[id];
      const Details live = Live(id);
      if (!live) return DoLeave(id, [done] { done(false); });
      mine.owner = OwnerIn(live.get());
      mine.settings = SettingsOf(ReadValues(live.get()));
      for (const PeerId& peer : PeersIn(live.get()))
        if (peer != self_) mine.peers.insert(peer);
      if (const auto early = early_gives_.extract(id)) mine.give_to = early.mapped();
      if (!entering_) early_gives_.clear();
      // The one who enters opens the links: those who are in see them come.
      for (const PeerId& peer : mine.peers) Meet(peer, true);
      Say("in a room with " + std::to_string(mine.peers.size()) + " other PCs");
      Show();  // the game sends to them at once
      done(true);
    }), &Answered<Info>);
  }

  void DoLeave(RoomId id, const std::function<void()>& done) {
    if (const auto leaving = leaving_.find(id); leaving != leaving_.end()) {
      leaving->second.push_back(done);
      return;
    }
    const auto room = rooms_.find(id);
    if (room == rooms_.end()) return done();
    rooms_.erase(room);  // its other PCs: SettleOthers
    leaving_[id].push_back(done);
    const std::string lobby = LobbyOf(id);
    EOS_Lobby_LeaveLobbyOptions options = {};
    options.ApiVersion = EOS_LOBBY_LEAVELOBBY_API_LATEST;
    options.LocalUserId = user_;
    options.LobbyId = lobby.c_str();
    using Info = EOS_Lobby_LeaveLobbyCallbackInfo;
    EOS_Lobby_LeaveLobby(lobby_, &options, On<Info>("room left", [this, id](const Info*) {
      const auto after = std::move(leaving_[id]);
      leaving_.erase(id);
      for (const auto& what : after) what();
    }), &Answered<Info>);
  }

  void Write(Mine& mine, const RoomSettings& settings) {
    if (!mine.to_write) mine.to_write_since = Clock::now();
    mine.to_write = settings;
    mine.listed = settings.listed;
    mine.settings = settings;
  }
  void DoUpdate(RoomId id, const RoomSettings& settings) {
    const auto room = rooms_.find(id);
    if (room != rooms_.end() && room->second.claimed) Write(room->second, settings);
  }

  // The game's new host has the room's settings at once; Epic's owner is made to follow.
  void DoClaim(RoomId id, const std::function<void(std::vector<Room>)>& done) {
    const auto it = rooms_.find(id);
    if (it == rooms_.end()) return done({});
    Mine& mine = it->second;
    mine.claimed = true;
    mine.give_to.reset();
    mine.refused.reset();
    mine.ask_at.reset();
    if (mine.owner == self_) TakeOver(id, mine);
    Room room = RoomIn(id, mine);
    room.owner = self_;
    done({std::move(room)});
    if (const auto still = rooms_.find(id); still != rooms_.end()) AskOwner(id, still->second);
  }
  void TakeOver(RoomId id, Mine& mine) {
    mine.refused.reset();
    mine.ask_at.reset();
    if (const Details live = Live(id)) mine.written = ReadValues(live.get());
    if (!mine.to_write) mine.settings = SettingsOf(mine.written);
  }
  // Epic made another PC the owner: that one gives the room over. Asked again on each news of who owns it
  // and of the link with them, and every second while they keep it.
  void AskOwner(RoomId id, const Mine& mine) {
    if (!mine.claimed || mine.owner == self_) return;
    uint8_t packet[1 + sizeof(id)] = {kGive};
    std::memcpy(packet + 1, &id, sizeof(id));
    if (const auto other = others_.find(mine.owner); other != others_.end())
      SendOn(other->second, kControl, packet, sizeof(packet), true);
  }

  // Kept until it is done: Epic takes it from the lobby's owner alone, which this PC may be only later.
  void DoSendOut(RoomId id, const PeerId& peer) {
    const auto room = rooms_.find(id);
    if (room == rooms_.end() || !room->second.claimed || peer == self_ || !room->second.peers.count(peer)) {
      Say("to send out of a room: gone already, or the room is another's");
      return;
    }
    room->second.send_out.try_emplace(peer, Clock::now());
  }

  void Member(const EOS_Lobby_LobbyMemberStatusReceivedCallbackInfo& info) {
    using Status = EOS_ELobbyMemberStatus;
    const auto it = rooms_.find(RoomOf(info.LobbyId));
    if (it == rooms_.end()) return;  // left since, or not entered yet: its members are read then
    Mine& mine = it->second;
    const PeerId who = PeerOf(info.TargetUserId);
    if (!who) return;
    const bool self = who == self_;
    static constexpr const char* kWhat[] = {"in",       "out",                "lost by Epic",
                                            "sent out", "the owner for Epic", "the room is closed"};
    const auto status = size_t(info.CurrentStatus);
    const char* what = status < std::size(kWhat) ? kWhat[status] : "?";
    switch (info.CurrentStatus) {
      case Status::EOS_LMS_PROMOTED:
        Say(std::string(self ? "this PC" : NameOf(who)) + ": " + what);
        mine.owner = who;
        mine.again.Reset();
        if (self) TakeOver(it->first, mine);
        AskOwner(it->first, mine);
        return;
      case Status::EOS_LMS_JOINED:
        if (self) return;
        mine.peers.insert(who);
        mine.lost.erase(who);
        Meet(who, false);
        break;
      case Status::EOS_LMS_CLOSED:
        break;
      case Status::EOS_LMS_KICKED:
        if (self) {
          // Not `out`: Epic did what the room's owner asked. The links stay a moment, as after leaving.
          const RoomId id = it->first;
          Say("this PC: sent out of a room by its owner");
          rooms_.erase(it);
          if (setup_.sent_out) setup_.sent_out(id);
          return;
        }
        Say(NameOf(who) + ": " + what);
        mine.peers.erase(who);
        mine.lost.erase(who);
        mine.send_out.erase(who);
        return;
      case Status::EOS_LMS_DISCONNECTED:
        if (!self && mine.peers.count(who)) mine.lost.insert(who);
        break;
      default:
        if (self && info.CurrentStatus == Status::EOS_LMS_LEFT) return;  // as asked
        if (!self) {
          mine.peers.erase(who);
          mine.lost.erase(who);
          mine.send_out.erase(who);
        }
    }
    // This PC out without having asked: nobody can enter any more, but the links do not need the lobby.
    // Without any of them left: SettleRooms.
    if (self) mine.out = true;
    Say(std::string(self ? "this PC" : NameOf(who)) + ": " + what, self);
  }

  // The game's host still, for others than `asking`: the game itself holds a PC for lost after 4 s of
  // silence, and those who follow a new host send nothing more to the one before.
  bool HostsOthers(const Mine& mine, const PeerId& asking) const {
    if (!setup_.keep_rooms || !mine.claimed) return false;
    const Time now = Clock::now();
    return std::any_of(mine.peers.begin(), mine.peers.end(), [&](const PeerId& peer) {
      const auto other = others_.find(peer);
      return peer != asking && other != others_.end() && other->second.heard &&
             now - *other->second.heard <= kHeard;
    });
  }
  // Its owner keeps the room this PC claims. A host whose game was only held up lets go once it has seen
  // the others gone; after as long as the game waits to enter a session, it is this PC that is out.
  void Refused(Mine& mine) {
    if (!mine.claimed || mine.owner == self_) return;
    if (!mine.refused) mine.refused = Clock::now();
    mine.ask_at = Clock::now() + kAskAgain;
  }

  void SettleRooms() {
    std::vector<RoomId> kept;
    bool out = false, reached = false;
    for (auto& [id, mine] : rooms_) {
      if (mine.ask_at && Clock::now() >= *mine.ask_at) {
        mine.ask_at.reset();
        if (Clock::now() - *mine.refused > kFaulty) {
          mine.claimed = false;
          mine.refused.reset();
          kept.push_back(id);
        } else {
          AskOwner(id, mine);
        }
      }
      out |= mine.out;
      reached |= std::any_of(mine.peers.begin(), mine.peers.end(), [&](const PeerId& peer) {
        const auto other = others_.find(peer);
        return other != others_.end() && LinkUp(other->second);
      });
      for (auto it = mine.lost.begin(); it != mine.lost.end();) {
        const auto other = others_.find(*it);
        if (other != others_.end() && LinkUp(other->second)) {
          ++it;
          continue;
        }
        mine.peers.erase(*it);
        mine.send_out.erase(*it);
        it = mine.lost.erase(it);
      }
      if (mine.give_to && !mine.peers.count(*mine.give_to)) mine.give_to.reset();
      if (mine.owner != self_ || mine.again.Waiting()) continue;
      if (!mine.send_out.empty() && !mine.sending_out && !mine.give_to) SendOutNow(id, mine);
      if (mine.give_to && !mine.giving) GiveOver(id, mine);
      if (mine.to_write && !mine.writing && !mine.give_to) WriteNow(id, mine);
    }
    for (const RoomId id : kept) {
      Say("a room kept by its host, who goes on with the others: this PC is out of it", true);
      if (setup_.kept) setup_.kept(id);
    }
    // Of all the rooms: a player is alone in its own party while it races with others.
    if (out && !reached) {
      for (auto& [id, mine] : rooms_) mine.out = false;
      Say("out of a room, and nobody left in reach", true);
      if (setup_.gone) setup_.gone();
    }
  }

  void GiveOver(RoomId id, Mine& mine) {
    const std::string lobby = LobbyOf(id);
    const PeerId to = *mine.give_to;
    EOS_Lobby_PromoteMemberOptions options = {};
    options.ApiVersion = EOS_LOBBY_PROMOTEMEMBER_API_LATEST;
    options.LobbyId = lobby.c_str();
    options.LocalUserId = user_;
    options.TargetUserId = UserOf(to);
    mine.giving = true;
    using Info = EOS_Lobby_PromoteMemberCallbackInfo;
    EOS_Lobby_PromoteMember(lobby_, &options, On<Info>("room given over", [this, id, to](const Info* i) {
      const auto room = rooms_.find(id);
      if (room == rooms_.end()) return;
      Mine& mine = room->second;
      mine.giving = false;
      if (!Ok(ResultOf(i))) return mine.again.Later();
      if (mine.give_to == to) mine.give_to.reset();
      if (mine.owner == self_) mine.owner = to;
    }), &Answered<Info>);
  }

  void SendOutNow(RoomId id, Mine& mine) {
    const std::string lobby = LobbyOf(id);
    const auto [who, since] = *mine.send_out.begin();
    EOS_Lobby_KickMemberOptions options = {};
    options.ApiVersion = EOS_LOBBY_KICKMEMBER_API_LATEST;
    options.LobbyId = lobby.c_str();
    options.LocalUserId = user_;
    options.TargetUserId = UserOf(who);
    mine.sending_out = true;
    using Info = EOS_Lobby_KickMemberCallbackInfo;
    EOS_Lobby_KickMember(lobby_, &options, On<Info>("a player sent out", [this, id, who = who,
                                                                            since = since](const Info* i) {
      const auto room = rooms_.find(id);
      if (room == rooms_.end()) return;
      Mine& mine = room->second;
      mine.sending_out = false;
      if (!Ok(ResultOf(i))) {
        if (mine.send_out.count(who)) mine.again.Later();  // or gone by themself meanwhile
        return;
      }
      mine.send_out.erase(who);
      if (setup_.probe)
        Say("probe: " + NameOf(who) + " sent out of a room in " +
            std::to_string(std::chrono::duration_cast<milliseconds>(Clock::now() - since).count()) + " ms");
    }), &Answered<Info>);
  }

  // Only what changed. One at a time: what came meanwhile goes with the next.
  void WriteNow(RoomId id, Mine& mine) {
    const Values values = ValuesOf(*mine.to_write);
    if (values == mine.written) {
      mine.to_write.reset();
      mine.told = false;
      return;
    }
    const std::string lobby = LobbyOf(id);
    EOS_Lobby_UpdateLobbyModificationOptions options = {};
    options.ApiVersion = EOS_LOBBY_UPDATELOBBYMODIFICATION_API_LATEST;
    options.LocalUserId = user_;
    options.LobbyId = lobby.c_str();
    EOS_HLobbyModification change = nullptr;
    if (!Good("a room to change", EOS_Lobby_UpdateLobbyModification(lobby_, &options, &change)))
      return mine.again.Later();
    for (const auto& [name, value] : values) {
      if (const auto had = mine.written.find(name); had != mine.written.end() && had->second == value)
        continue;
      EOS_Lobby_AttributeData data = Attribute(name.c_str(), value);
      EOS_LobbyModification_AddAttributeOptions add = {};
      add.ApiVersion = EOS_LOBBYMODIFICATION_ADDATTRIBUTE_API_LATEST;
      add.Attribute = &data;
      add.Visibility = EOS_ELobbyAttributeVisibility::EOS_LAT_PUBLIC;
      Good("a room's setting", EOS_LobbyModification_AddAttribute(change, &add));
    }
    for (const auto& [name, value] : mine.written) {
      if (values.count(name)) continue;
      EOS_LobbyModification_RemoveAttributeOptions remove = {};
      remove.ApiVersion = EOS_LOBBYMODIFICATION_REMOVEATTRIBUTE_API_LATEST;
      remove.Key = name.c_str();
      Good("a room's setting no more", EOS_LobbyModification_RemoveAttribute(change, &remove));
    }
    EOS_Lobby_UpdateLobbyOptions update = {};
    update.ApiVersion = EOS_LOBBY_UPDATELOBBY_API_LATEST;
    update.LobbyModificationHandle = change;
    mine.writing = true;
    using Info = EOS_Lobby_UpdateLobbyCallbackInfo;
    EOS_Lobby_UpdateLobby(lobby_, &update, On<Info>("room told", [this, id, values](const Info* i) {
      const auto room = rooms_.find(id);
      if (room == rooms_.end()) return;
      Mine& mine = room->second;
      mine.writing = false;
      const EOS_EResult result = ResultOf(i);
      if (Ok(result) || result == EOS_EResult::EOS_NoChange) {
        mine.written = values;
        mine.again.Reset();
        return;
      }
      if (result == EOS_EResult::EOS_Lobby_NotOwner)
        if (const Details live = Live(id)) mine.owner = OwnerIn(live.get());
      mine.again.Later();
    }), &Answered<Info>);
    EOS_LobbyModification_Release(change);
  }
  static EOS_Lobby_AttributeData Attribute(const char* name, const Value& value) {
    EOS_Lobby_AttributeData data = {};
    data.ApiVersion = EOS_LOBBY_ATTRIBUTEDATA_API_LATEST;
    data.Key = name;
    if (const int64_t* number = std::get_if<int64_t>(&value)) {
      data.Value.AsInt64 = *number;
      data.ValueType = EOS_ELobbyAttributeType::EOS_AT_INT64;
    } else {
      data.Value.AsUtf8 = std::get<std::string>(value).c_str();
      data.ValueType = EOS_ELobbyAttributeType::EOS_AT_STRING;
    }
    return data;
  }

  // ---- The search.

  void DoSearch(const std::map<uint32_t, uint64_t>& keys, uint32_t open, size_t most,
                const Looked& done) {
    found_.clear();
    Values wanted;
    for (const auto& [key, value] : keys) wanted[KeyOf(key)] = int64_t(value);
    wanted[kOpen] = int64_t(std::max(open, 1u));
    wanted[kVersion] = int64_t(setup_.protocol);
    Look("search", 0, wanted, most, [this, wanted, done](std::vector<Room> rooms, bool answered) {
      if (!answered || !rooms.empty()) return done(std::move(rooms), answered);
      Look("search of another version", 0, wanted, 1, done, EOS_EComparisonOp::EOS_CO_NOTEQUAL);
    });
  }
  void DoFind(RoomId id, const Looked& done) {
    if (const auto room = rooms_.find(id); room != rooms_.end())
      return done({RoomIn(id, room->second)}, true);
    Look("search of one room", id, {}, 1, done);
  }

  // By its identifier, or by what it is. Those found can be entered.
  void Look(const char* what, RoomId only, const Values& wanted, size_t most, const Looked& done,
            EOS_EComparisonOp version = EOS_EComparisonOp::EOS_CO_EQUAL) {
    if (!user_) return done({}, false);
    EOS_Lobby_CreateLobbySearchOptions options = {};
    options.ApiVersion = EOS_LOBBY_CREATELOBBYSEARCH_API_LATEST;
    // This PC's own are among them.
    options.MaxResults =
        uint32_t(std::clamp<size_t>(most + rooms_.size(), 1, EOS_LOBBY_MAX_SEARCH_RESULTS));
    EOS_HLobbySearch search = nullptr;
    if (!Good(what, EOS_Lobby_CreateLobbySearch(lobby_, &options, &search))) return done({}, false);
    const auto compare = [&](const char* name, const Value& value, EOS_EComparisonOp how) {
      const EOS_Lobby_AttributeData data = Attribute(name, value);
      EOS_LobbySearch_SetParameterOptions parameter = {};
      parameter.ApiVersion = EOS_LOBBYSEARCH_SETPARAMETER_API_LATEST;
      parameter.Parameter = &data;
      parameter.ComparisonOp = how;
      Good("what to search", EOS_LobbySearch_SetParameter(search, &parameter));
    };
    if (only) {
      const std::string lobby = LobbyOf(only);
      EOS_LobbySearch_SetLobbyIdOptions id = {};
      id.ApiVersion = EOS_LOBBYSEARCH_SETLOBBYID_API_LATEST;
      id.LobbyId = lobby.c_str();
      Good("what to search", EOS_LobbySearch_SetLobbyId(search, &id));
    } else {
      compare(EOS_LOBBY_SEARCH_BUCKET_ID, std::string(kBucket), EOS_EComparisonOp::EOS_CO_EQUAL);
      for (const auto& [name, value] : wanted)
        compare(name.c_str(), value,
                name == kOpen      ? EOS_EComparisonOp::EOS_CO_GREATERTHANOREQUAL
                : name == kVersion ? version
                                   : EOS_EComparisonOp::EOS_CO_EQUAL);
    }
    EOS_LobbySearch_FindOptions find = {};
    find.ApiVersion = EOS_LOBBYSEARCH_FIND_API_LATEST;
    find.LocalUserId = user_;
    using Info = EOS_LobbySearch_FindCallbackInfo;
    EOS_LobbySearch_Find(search, &find, On<Info>(what, [this, search, most, done,
                                                        times = times_in_](const Info* i) {
      std::vector<Room> rooms;
      const EOS_EResult result = ResultOf(i);
      const bool answered = times == times_in_ && (Ok(result) || result == EOS_EResult::EOS_NotFound);
      if (answered && Ok(result)) rooms = Results(search, most);
      if (i) EOS_LobbySearch_Release(search);  // otherwise gone with the platform
      done(std::move(rooms), answered);
    }), &Answered<Info>);
  }

  std::vector<Room> Results(EOS_HLobbySearch search, size_t most) {
    std::vector<Room> rooms;
    EOS_LobbySearch_GetSearchResultCountOptions count = {};
    count.ApiVersion = EOS_LOBBYSEARCH_GETSEARCHRESULTCOUNT_API_LATEST;
    const uint32_t n = EOS_LobbySearch_GetSearchResultCount(search, &count);
    for (uint32_t index = 0; index < n && rooms.size() < most; ++index) {
      EOS_LobbySearch_CopySearchResultByIndexOptions copy = {};
      copy.ApiVersion = EOS_LOBBYSEARCH_COPYSEARCHRESULTBYINDEX_API_LATEST;
      copy.LobbyIndex = index;
      EOS_HLobbyDetails handle = nullptr;
      if (!Good("a room found", EOS_LobbySearch_CopySearchResultByIndex(search, &copy, &handle)))
        continue;
      const Details details(handle, ReleaseDetails{});
      EOS_LobbyDetails_CopyInfoOptions options = {};
      options.ApiVersion = EOS_LOBBYDETAILS_COPYINFO_API_LATEST;
      EOS_LobbyDetails_Info* info = nullptr;
      if (!Good("a room found", EOS_LobbyDetails_CopyInfo(handle, &options, &info))) continue;
      Room room;
      room.id = RoomOf(info->LobbyId);
      room.owner = PeerOf(info->LobbyOwnerUserId);
      EOS_LobbyDetails_Info_Release(info);
      if (!room.id || rooms_.count(room.id)) continue;
      room.peers = PeersIn(handle);
      room.settings = SettingsOf(ReadValues(handle));
      found_[room.id] = details;
      rooms.push_back(std::move(room));
    }
    return rooms;
  }

  // ---- The links with the other PCs.

  std::string NameOf(const PeerId& peer) {
    int& number = numbers_[peer];
    if (!number) number = int(numbers_.size());
    return "PC " + std::to_string(number);
  }
  bool InRoomWith(const PeerId& peer) const {
    return std::any_of(rooms_.begin(), rooms_.end(),
                       [&](const auto& room) { return room.second.peers.count(peer) != 0; });
  }
  static bool LinkUp(const Other& other) {
    return std::any_of(other.links.begin(), other.links.end(), [](const Link& l) { return l.up; });
  }

  // In a room with this PC from now on.
  void Meet(const PeerId& peer, bool open) {
    const auto [it, first] = others_.try_emplace(peer);
    Other& other = it->second;
    if (first) {
      NameOf(peer);
      other.number = numbers_[peer];
      other.user = UserOf(peer);
      shown_changed_ = true;
    } else if (other.until) {
      other.alone = Clock::now();
    }
    other.until.reset();
    other.told = false;
    if (const auto held = held_.extract(peer)) Accept(other, held.mapped());
    if (open && other.links.empty()) Open(other);
  }

  bool AcceptLink(EOS_ProductUserId user, const std::string& name) {
    const EOS_P2P_SocketId socket = SocketOf(name);
    EOS_P2P_AcceptConnectionOptions options = {};
    options.ApiVersion = EOS_P2P_ACCEPTCONNECTION_API_LATEST;
    options.LocalUserId = user_;
    options.RemoteUserId = user;
    options.SocketId = &socket;
    return Good("a link", EOS_P2P_AcceptConnection(p2p_, &options));
  }
  void CloseLink(EOS_ProductUserId user, const std::string& name) {
    const EOS_P2P_SocketId socket = SocketOf(name);
    EOS_P2P_CloseConnectionOptions options = {};
    options.ApiVersion = EOS_P2P_CLOSECONNECTION_API_LATEST;
    options.LocalUserId = user_;
    options.RemoteUserId = user;
    options.SocketId = &socket;
    Good("a link closed", EOS_P2P_CloseConnection(p2p_, &options));
  }
  void CloseLinks(Other& other) {
    for (const Link& link : other.links) CloseLink(other.user, link.name);
    other.links.clear();
  }
  void Accept(Other& other, const std::string& name) {
    if (std::any_of(other.links.begin(), other.links.end(),
                    [&](const Link& link) { return link.name == name; }))
      return;
    if (AcceptLink(other.user, name)) other.links.push_back({name});
  }
  void Open(Other& other) {
    const std::string name = NewLinkName(kGameLink);
    if (AcceptLink(other.user, name))
      other.links.push_back({name});
    else
      other.again.Later();
  }

  // A link tells a PC this one's address: only who is in a room with it, or looks for a race while this
  // PC offers one. Their link can ask before Epic says that they are in.
  void Requested(const EOS_P2P_OnIncomingConnectionRequestInfo& info) {
    const PeerId who = PeerOf(info.RemoteUserId);
    const std::string name = info.SocketId->SocketName;
    if (!who) return;
    if (name.starts_with(kAskLink)) {
      const bool offers = std::any_of(rooms_.begin(), rooms_.end(), [](const auto& room) {
        return room.second.claimed && room.second.listed;
      });
      if (offers && answered_links_.size() < kStrangersMost && AcceptLink(info.RemoteUserId, name))
        answered_links_.insert(name);
      return;
    }
    if (!name.starts_with(kGameLink)) return;
    if (const auto other = others_.find(who); other != others_.end()) return Accept(other->second, name);
    if (rooms_.empty() && !entering_) return;
    if (held_.size() >= kStrangersMost) held_.clear();
    held_[who] = name;
  }

  struct Which {
    Other* other = nullptr;
    size_t link = 0;
  };
  std::optional<Which> LinkOf(const PeerId& who, const std::string& name) {
    const auto it = others_.find(who);
    if (it == others_.end()) return {};
    for (size_t i = 0; i < it->second.links.size(); ++i)
      if (it->second.links[i].name == name) return Which{&it->second, i};
    return {};
  }

  void Up(const EOS_P2P_OnPeerConnectionEstablishedInfo& info) {
    const PeerId who = PeerOf(info.RemoteUserId);
    const std::string name = info.SocketId->SocketName;
    if (name.starts_with(kAskLink)) {
      for (auto& [number, measured] : measures_)
        for (size_t i = 0; i < measured.targets.size(); ++i)
          if (Target& target = measured.targets[i]; target.link == name && !target.up) {
            target.up = true;
            Ask(number, i, target);
          }
      return;
    }
    const auto which = LinkOf(who, name);
    if (!which) return;
    Other& other = *which->other;
    Link link = other.links[which->link];
    const int64_t ms = Since(link.since);
    link.up = true;
    link.since = Clock::now();
    // The newest last: that is the one that sends.
    other.links.erase(other.links.begin() + ptrdiff_t(which->link));
    other.links.push_back(std::move(link));
    other.again.Reset();
    other.told = false;
    Say(NameOf(who) + ": link up, " +
        (info.NetworkType == EOS_ENetworkConnectionType::EOS_NCT_RelayedConnection
             ? "through Epic's relay"
             : "direct") +
        (info.ConnectionType == EOS_EConnectionEstablishedType::EOS_CET_Reconnection ? ", again" : "") +
        " (" + std::to_string(ms) + " ms)");
    for (const auto& [id, mine] : rooms_)
      if (mine.owner == who) AskOwner(id, mine);
  }
  void Down(const EOS_P2P_OnPeerConnectionInterruptedInfo& info) {
    const PeerId who = PeerOf(info.RemoteUserId);
    const auto which = LinkOf(who, info.SocketId->SocketName);
    if (!which) return;
    Link& link = which->other->links[which->link];
    link.up = false;
    link.since = Clock::now();
    if (!LinkUp(*which->other)) which->other->alone = Clock::now();
    Say(NameOf(who) + ": link interrupted", true);
  }
  void Closed(const EOS_P2P_OnRemoteConnectionClosedInfo& info) {
    const PeerId who = PeerOf(info.RemoteUserId);
    const std::string name = info.SocketId->SocketName;
    if (name.starts_with(kAskLink)) {
      answered_links_.erase(name);
      for (auto& [number, measured] : measures_)
        for (Target& target : measured.targets)
          if (target.link == name) {
            target.link.clear();
            target.over = true;  // Epic knows of no way to it
          }
      return;
    }
    const auto which = LinkOf(who, name);
    if (!which) return;  // closed from here
    Other& other = *which->other;
    if (other.links[which->link].up) other.alone = Clock::now();
    other.links.erase(other.links.begin() + ptrdiff_t(which->link));
    static constexpr const char* kWhy[] = {"no reason given",
                                           "by this PC",
                                           "by the other",
                                           "not taken in time",
                                           "too many links",
                                           "an invalid message",
                                           "invalid data",
                                           "no way between the two PCs",
                                           "the other is gone",
                                           "no agreement on it",
                                           "an error of the SDK",
                                           "nobody listens"};
    const auto why = size_t(info.Reason);
    const bool wanted = InRoomWith(who);
    Say(NameOf(who) + ": link closed, " + (why < std::size(kWhy) ? kWhy[why] : "?"), wanted);
    if (!wanted || !other.links.empty()) return;
    if (other.again.at)
      other.again.Later();
    else
      other.again.at = Clock::now();
  }

  void SettleOthers() {
    const Time now = Clock::now();
    for (auto it = others_.begin(); it != others_.end();) {
      Other& other = it->second;
      if (InRoomWith(it->first)) {
        if (other.links.empty() && other.again.at && now >= *other.again.at) Open(other);
        if (!other.told && !LinkUp(other) && now - other.alone > kFaulty) {
          other.told = true;
          Say("FAULT: " + NameOf(it->first) + " in a room with this one, and no link for " +
                  std::to_string(kFaulty.count()) + " s",
              true);
        }
        ++it;
        continue;
      }
      if (!other.until) other.until = now + kSilence;
      if (now < *other.until) {
        ++it;
        continue;
      }
      CloseLinks(other);
      it = others_.erase(it);
      shown_changed_ = true;
    }
  }

  // ---- The packets.

  EOS_EResult SendPacket(EOS_ProductUserId user, const std::string& link, uint8_t channel,
                         const uint8_t* data, size_t size, bool sure) {
    const EOS_P2P_SocketId socket = SocketOf(link);
    EOS_P2P_SendPacketOptions options = {};
    options.ApiVersion = EOS_P2P_SENDPACKET_API_LATEST;
    options.LocalUserId = user_;
    options.RemoteUserId = user;
    options.SocketId = &socket;
    options.Channel = channel;
    options.DataLengthBytes = uint32_t(size);
    options.Data = data;
    options.bAllowDelayedDelivery = EOS_FALSE;
    options.Reliability = sure ? EOS_EPacketReliability::EOS_PR_ReliableOrdered
                               : EOS_EPacketReliability::EOS_PR_UnreliableUnordered;
    options.bDisableAutoAcceptConnection = EOS_TRUE;
    return EOS_P2P_SendPacket(p2p_, &options);
  }
  // False: no link that is up. The game sends again what it must.
  bool SendOn(Other& other, uint8_t channel, const uint8_t* data, size_t size, bool sure) {
    for (auto link = other.links.rbegin(); link != other.links.rend(); ++link) {
      if (!link->up) continue;
      const EOS_EResult result = SendPacket(other.user, link->name, channel, data, size, sure);
      if (result == EOS_EResult::EOS_LimitExceeded)
        ++counters_.full;
      else if (!Ok(result) && result != std::exchange(sending_, result))
        Good("sending", result);
      return true;
    }
    return false;
  }
  void SendGame(const Packet& packet) {
    const auto other = others_.find(packet.to);
    if (other == others_.end() || !SendOn(other->second, kGame, packet.data.data(), packet.data.size(), false)) {
      ++counters_.no_link;
      return;
    }
    ++counters_.sent;
  }

  void Receive() {
    while (user_) {
      EOS_P2P_GetNextReceivedPacketSizeOptions next = {};
      next.ApiVersion = EOS_P2P_GETNEXTRECEIVEDPACKETSIZE_API_LATEST;
      next.LocalUserId = user_;
      uint32_t size = 0;
      if (!Received(EOS_P2P_GetNextReceivedPacketSize(p2p_, &next, &size))) return;
      packet_.resize(std::max<uint32_t>(size, 1));
      EOS_P2P_ReceivePacketOptions options = {};
      options.ApiVersion = EOS_P2P_RECEIVEPACKET_API_LATEST;
      options.LocalUserId = user_;
      options.MaxDataSizeBytes = size;
      EOS_ProductUserId user = nullptr;
      EOS_P2P_SocketId socket = {};
      socket.ApiVersion = EOS_P2P_SOCKETID_API_LATEST;
      uint8_t channel = 0;
      if (!Received(EOS_P2P_ReceivePacket(p2p_, &options, &user, &socket, &channel, packet_.data(), &size)))
        return;
      const PeerId from = PeerOf(user);
      if (!from) continue;
      const auto other = others_.find(from);
      if (channel == kControl) {
        Told(from, user, socket.SocketName, packet_.data(), size);
      } else if (channel == kGame && other != others_.end() &&
                 std::string_view(socket.SocketName).starts_with(kGameLink)) {
        ++counters_.received;
        other->second.heard = Clock::now();
        if (setup_.packet) setup_.packet(from, packet_.data(), size);
      } else {
        ++counters_.strange;
      }
    }
  }
  // Nothing there is no fault. One that stays is told once.
  bool Received(EOS_EResult result) {
    if (result == EOS_EResult::EOS_NotFound) return false;
    if (!Ok(result) && result != receiving_) Good("receiving", result);
    receiving_ = result;
    return Ok(result);
  }

  struct Question {
    uint32_t number, target;
    int64_t at;
  };
  void Told(const PeerId& from, EOS_ProductUserId user, const std::string& link, const uint8_t* data,
            size_t size) {
    Question question;
    if (size == 1 + sizeof(question) && data[0] == kAsk) {
      std::vector<uint8_t> answer(data, data + size);
      answer[0] = kAnswer;
      SendPacket(user, link, kControl, answer.data(), answer.size(), false);
    } else if (size == 1 + sizeof(question) && data[0] == kAnswer) {
      std::memcpy(&question, data + 1, sizeof(question));
      const auto it = measures_.find(question.number);
      if (it == measures_.end() || question.target >= it->second.targets.size()) return;
      Target& target = it->second.targets[question.target];
      const int64_t us = Now() - question.at;
      if (target.id != from || target.over || us < 0) return;
      const int ms = int(std::min<int64_t>(us / 1000, kSilence.count()));
      if (target.best < 0 || ms < target.best) target.best = ms;
      if (++target.answers >= kAsks) target.over = true;
    } else if (RoomId id; size == 1 + sizeof(id) && data[0] == kGive) {
      std::memcpy(&id, data + 1, sizeof(id));
      const auto it = rooms_.find(id);
      if (it == rooms_.end()) {
        if (entering_) early_gives_[id] = from;  // told by a link they already had
        return;
      }
      if (!it->second.peers.count(from)) return;
      Mine& mine = it->second;
      if (HostsOthers(mine, from)) {
        uint8_t packet[1 + sizeof(id)] = {kKept};
        std::memcpy(packet + 1, &id, sizeof(id));
        if (const auto other = others_.find(from); other != others_.end())
          SendOn(other->second, kControl, packet, sizeof(packet), true);
        return;
      }
      // The game's new host: this PC no longer is, or never was. It may be asked before Epic tells it
      // that it is the owner: it gives then.
      mine.claimed = mine.listed = false;
      mine.to_write.reset();
      mine.give_to = from;
    } else if (size == 1 + sizeof(RoomId) && data[0] == kKept) {
      std::memcpy(&id, data + 1, sizeof(id));
      if (const auto it = rooms_.find(id); it != rooms_.end() && it->second.owner == from)
        Refused(it->second);
    } else {
      ++counters_.strange;
    }
  }

  // ---- The time to each host.

  static int64_t Now() {
    return std::chrono::duration_cast<std::chrono::microseconds>(Clock::now().time_since_epoch()).count();
  }

  void DoMeasure(const std::vector<PeerId>& peers, const std::function<void(std::vector<int>)>& done) {
    const uint32_t number = ++measured_;
    Measured& measured = measures_[number];
    measured.done = done;
    measured.until = Clock::now() + kSilence;
    measured.targets.resize(peers.size());
    for (size_t i = 0; i < peers.size(); ++i) {
      Target& target = measured.targets[i];
      target.id = peers[i];
      if (!user_ || !target.id || target.id == self_) {
        target.over = true;
      } else if (const auto other = others_.find(target.id);
                 other != others_.end() && LinkUp(other->second)) {
        target.up = true;
        Ask(number, i, target);
      } else {
        target.link = NewLinkName(kAskLink);
        if (!AcceptLink(UserOf(target.id), target.link)) {
          target.link.clear();
          target.over = true;
        }
      }
    }
  }
  void Ask(uint32_t number, size_t index, Target& target) {
    target.sent = Clock::now();
    for (int i = 0; i < kAsks; ++i) {
      const Question question{number, uint32_t(index), Now()};
      uint8_t packet[1 + sizeof(question)] = {kAsk};
      std::memcpy(packet + 1, &question, sizeof(question));
      if (!target.link.empty())
        SendPacket(UserOf(target.id), target.link, kControl, packet, sizeof(packet), false);
      else if (const auto other = others_.find(target.id); other != others_.end())
        SendOn(other->second, kControl, packet, sizeof(packet), false);
    }
  }
  void SettleMeasures(bool stop) {
    const Time now = Clock::now();
    for (auto it = measures_.begin(); it != measures_.end();) {
      Measured& measured = it->second;
      bool over = stop || !user_ || now >= measured.until;
      bool all = true;
      for (size_t i = 0; i < measured.targets.size(); ++i) {
        Target& target = measured.targets[i];
        if (!target.over && target.up) {
          // Some were lost: three times the first answer (RFC 6298, 2.2), and the other PC's own rest.
          if (target.best >= 0)
            target.over = now >= target.sent + milliseconds(3 * target.best + int(kRest));
          else if (now >= target.sent + target.wait) {
            target.wait *= 2;
            Ask(it->first, i, target);
          }
        }
        all &= target.over;
      }
      if (!over && !all) {
        ++it;
        continue;
      }
      std::vector<int> times;
      for (const Target& target : measured.targets) {
        times.push_back(target.best);
        if (!target.link.empty() && user_) CloseLink(UserOf(target.id), target.link);
      }
      const auto done = std::move(measured.done);
      it = measures_.erase(it);
      done(std::move(times));
    }
  }

  // ---- Development.

  void Probe() {
    const Time now = Clock::now();
    for (auto& [id, mine] : rooms_)
      if (mine.to_write && !mine.told && now - mine.to_write_since > kFaulty) {
        mine.told = true;
        Say(std::string("FAULT: a room's settings not told for ") + std::to_string(kFaulty.count()) +
                " s (" + (mine.owner == self_ ? "its owner" : "not its owner") + ")",
            true);
      }
    ++counters_.turns;
    if (now < probe_at_) return;
    probe_at_ = now + seconds(5);
    for (const auto& [id, mine] : rooms_)
      for (const auto& [peer, asked] : mine.send_out)
        if (now - asked > seconds(10))
          Say("probe: FAULT: " + NameOf(peer) + " not sent out of a room yet, owned by " +
                  (mine.owner == self_ ? "this PC" : NameOf(mine.owner)),
              true);
    if (!others_.empty() || counters_.sent || counters_.received) {
      size_t up = 0;
      for (const auto& [id, other] : others_) up += LinkUp(other);
      Say("probe, 5 s: " + std::to_string(rooms_.size()) + " rooms, " + std::to_string(others_.size()) +
          " PCs near, " + std::to_string(up) + " with a link; packets sent " +
          std::to_string(counters_.sent) + ", received " + std::to_string(counters_.received) +
          ", without a link " + std::to_string(counters_.no_link) + ", nobody's " +
          std::to_string(counters_.strange) + "; the thread's turns " + std::to_string(counters_.turns) +
          (counters_.full ? "; FAULT: no room to send " + std::to_string(counters_.full) : ""));
    }
    counters_ = {};
  }

  struct Counters {
    uint64_t sent = 0, received = 0, no_link = 0, full = 0, strange = 0, turns = 0;
  };

  const EpicSetup setup_;
  HANDLE wake_ = nullptr, timer_ = nullptr;

  mutable std::mutex mutex_;  // down to near_shown_
  bool stop_ = false;
  std::vector<std::function<void()>> asked_;
  std::vector<Packet> packets_;
  PeerId self_shown_;
  std::set<PeerId> near_shown_;

  // Epic's thread's own.
  static inline Epic* logged_by_ = nullptr;
  EOS_HPlatform platform_ = nullptr;
  EOS_HConnect connect_ = nullptr;
  EOS_HLobby lobby_ = nullptr;
  EOS_HP2P p2p_ = nullptr;
  std::set<Pending*> pending_;
  bool shown_changed_ = false;

  std::string number_, proof_;  // the account's
  bool wanted_ = false, signing_in_ = false, asked_proof_ = false;
  Retry sign_in_;
  EOS_ProductUserId user_ = nullptr;  // signed in
  PeerId self_;
  uint32_t times_in_ = 0;
  std::vector<std::pair<void (*)(EOS_HP2P, EOS_NotificationId), EOS_NotificationId>> heard_;

  std::map<RoomId, Mine> rooms_;
  std::map<RoomId, std::vector<std::function<void()>>> leaving_;  // and what is done once it is left
  int entering_ = 0;
  std::map<RoomId, PeerId> early_gives_;  // asked for a room that is being entered
  std::map<RoomId, Details> found_;

  std::map<PeerId, Other> others_;
  std::map<PeerId, int> numbers_;
  std::map<PeerId, std::string> held_;     // links asked for by who is in no room with this PC, yet
  std::set<std::string> answered_links_;   // of those who look for a race
  std::map<uint32_t, Measured> measures_;
  uint32_t measured_ = 0;
  std::vector<uint8_t> packet_;
  EOS_EResult sending_ = EOS_EResult::EOS_Success, receiving_ = EOS_EResult::EOS_Success;
  Counters counters_;
  Time probe_at_;

  std::thread thread_;  // last: all the rest is there when it starts
};

}  // namespace

std::unique_ptr<EpicService> MakeEpicService(EpicSetup setup) {
  // Beside the executable and nowhere else.
  std::wstring path(32768, L'\0');
  path.resize(GetModuleFileNameW(nullptr, path.data(), DWORD(path.size())));
  path.resize(path.find_last_of(L"\\/") + 1);
  if (!LoadLibraryExW((path + kLibrary).c_str(), nullptr, LOAD_WITH_ALTERED_SEARCH_PATH)) {
    if (setup.log)
      setup.log("Epic: its DLL is not there or does not load (error " + std::to_string(GetLastError()) +
                    "): no online mode",
                true);
    return nullptr;
  }
  return std::make_unique<Epic>(std::move(setup));
}

}  // namespace pgr4::online

#else  // built without Epic's SDK or its identifiers

namespace pgr4::online {
std::unique_ptr<EpicService> MakeEpicService(EpicSetup setup) {
  if (setup.log) setup.log("Epic: not in this build: no online mode", true);
  return nullptr;
}
}  // namespace pgr4::online

#endif
