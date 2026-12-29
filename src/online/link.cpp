// link.h.
#include "link.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <windows.h>

#include <ws2ipdef.h>

#include <iphlpapi.h>
#include <netioapi.h>

#include <algorithm>
#include <mutex>
#include <thread>
#include <utility>

namespace pgr4::online {

namespace {

// Not connected: asked again after 5 s, then twice as long each time, a minute at most.
constexpr DWORD kFirstWait = 5000, kLongestWait = 60000;
// Windows reports a change of network several times over: asked once it has been quiet for this long.
constexpr DWORD kQuiet = 1000;
// An answer this old is asked for again when the menu opens.
constexpr ULONGLONG kOld = 5 * 60 * 1000;

// Never destroyed: its thread lives as long as the program.
struct Link {
  std::filesystem::path folder;
  AccountServer server;
  AccountTold told;
  HANDLE network = nullptr;  // the network changed
  HANDLE menu = nullptr;     // the menu opened
  std::mutex mutex;          // the rest
  LinkState state = LinkState::kOff;
  Account account;
  ULONGLONG answered = 0;
};
Link* g_link = nullptr;

void Say(const std::string& line, bool error = false) {
  if (g_link->server.log) g_link->server.log(line, error);
}

void SetState(LinkState state, const Account& account = {}) {
  LinkState before;
  {
    std::lock_guard lock(g_link->mutex);
    before = g_link->state;
    g_link->state = state;
    g_link->account = account;
    g_link->answered = GetTickCount64();
  }
  if (before != state) Say(std::string("account: ") + NameOf(before) + " -> " + NameOf(state));
}

void Tell(const Account& account = {}, const std::string& proof = {}) {
  if (g_link->told) g_link->told(account, proof);
}

void WINAPI NetworkChanged(void*, MIB_IPINTERFACE_ROW*, MIB_NOTIFICATION_TYPE) {
  SetEvent(g_link->network);
}
void WINAPI ConnectivityChanged(void*, NL_NETWORK_CONNECTIVITY_HINT) {
  SetEvent(g_link->network);
}

// Windows 10 2004's own word on the Internet; the network cards' changes where it is not known.
const char* WatchNetwork() {
  using Watch = decltype(&NotifyNetworkConnectivityHintChange);
  HANDLE handle = nullptr;
  if (const HMODULE library = LoadLibraryExW(L"iphlpapi.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32)) {
    const auto watch =
        reinterpret_cast<Watch>(GetProcAddress(library, "NotifyNetworkConnectivityHintChange"));
    if (watch && watch(ConnectivityChanged, nullptr, FALSE, &handle) == NO_ERROR)
      return "Windows's connectivity";
  }
  if (NotifyIpInterfaceChange(AF_UNSPEC, NetworkChanged, nullptr, FALSE, &handle) == NO_ERROR)
    return "the network cards";
  return "nothing";
}

bool SameAccount(const Account& a, const Account& b) {
  return a.name == b.name && a.number == b.number && a.key == b.key;
}

// The launcher may have changed it while the server was asked: then what it wrote stays.
void Keep(const Account& asked, const Account& now) {
  uint32_t error = 0;
  if (!SameAccount(ReadAccount(g_link->folder, &error).account, asked)) return;
  if (const uint32_t failed = KeepAccount(g_link->folder, now))
    Say("account: not written (error " + std::to_string(failed) + ")", true);
}

// Whether to ask again later without being told to.
bool AskOnce() {
  uint32_t error = 0;
  const KeptAccount kept = ReadAccount(g_link->folder, &error);
  if (error) Say("account: not read (error " + std::to_string(error) + ")", true);
  if (kept.account.name.empty()) {
    SetState(LinkState::kNone);
    Tell();
    return false;
  }
  if (kept.again) {
    SetState(LinkState::kPassword);
    Tell();
    return false;
  }
  if (CurrentLink() != LinkState::kConnected) SetState(LinkState::kAsking);
  const AccountReply reply = RenewAccount(g_link->server, kept.account);
  switch (reply.result) {
    case AccountResult::kDone:
      if (!SameAccount(kept.account, reply.account)) Keep(kept.account, reply.account);
      SetState(LinkState::kConnected, reply.account);
      Tell(reply.account, reply.proof);
      return false;
    case AccountResult::kWrong:
    case AccountResult::kNoAccount:
      // Its key ended: without one, the launcher asks for the password.
      Keep(kept.account, {kept.account.name, kept.account.number, {}});
      SetState(LinkState::kPassword);
      Tell();
      return false;
    case AccountResult::kBlocked:
      SetState(LinkState::kBlocked);
      Tell();
      return false;
    default:
      SetState(LinkState::kUnreachable);
      return true;
  }
}

void Run() {
  Say(std::string("account: the network watched by ") + WatchNetwork());
  DWORD wait = kFirstWait;
  for (;;) {
    const bool later = AskOnce();
    const HANDLE events[] = {g_link->network, g_link->menu};
    const DWORD why = WaitForMultipleObjects(2, events, FALSE, later ? wait : INFINITE);
    if (why == WAIT_FAILED) {
      Say("account: no longer watched (error " + std::to_string(GetLastError()) + ")", true);
      return;
    }
    wait = later && why == WAIT_TIMEOUT ? std::min(wait * 2, kLongestWait) : kFirstWait;
    if (why == WAIT_OBJECT_0)
      while (WaitForSingleObject(g_link->network, kQuiet) == WAIT_OBJECT_0) {
      }
  }
}

}  // namespace

const char* NameOf(LinkState state) {
  switch (state) {
    case LinkState::kOff: return "off";
    case LinkState::kNone: return "none on this PC";
    case LinkState::kAsking: return "asking";
    case LinkState::kConnected: return "connected";
    case LinkState::kUnreachable: return "unreachable";
    case LinkState::kPassword: return "its password needed";
    case LinkState::kBlocked: return "blocked";
  }
  return "?";
}

void StartLink(const std::filesystem::path& folder, const AccountServer& server, AccountTold told) {
  if (g_link) return;
  auto* link = new Link;
  link->folder = folder;
  link->server = server;
  link->told = std::move(told);
  link->network = CreateEventW(nullptr, FALSE, FALSE, nullptr);
  link->menu = CreateEventW(nullptr, FALSE, FALSE, nullptr);
  g_link = link;
  std::thread(Run).detach();
}

LinkState CurrentLink() {
  if (!g_link) return LinkState::kOff;
  std::lock_guard lock(g_link->mutex);
  return g_link->state;
}

Account LinkedAccount() {
  if (!g_link) return {};
  std::lock_guard lock(g_link->mutex);
  return g_link->state == LinkState::kConnected ? g_link->account : Account{};
}

void AskLinkAgain() {
  if (!g_link) return;
  {
    std::lock_guard lock(g_link->mutex);
    if (g_link->state == LinkState::kAsking) return;
    if (g_link->state == LinkState::kConnected && GetTickCount64() - g_link->answered < kOld)
      return;
  }
  SetEvent(g_link->menu);
}

void RenewLink() {
  if (g_link) SetEvent(g_link->menu);
}

}  // namespace pgr4::online
