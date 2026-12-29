// account.h, by Windows's own WinHTTP and data protection.
//
// Addresses, fields and errors: firebase.google.com/docs/reference/rest/auth; accounts.signUp's
// "displayName": docs.cloud.google.com/identity-platform/docs/reference/rest/v1/accounts/signUp.
// The key's renewal: the same first page, "Exchange a refresh token for an ID token".
#include "account.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <wincrypt.h>
#include <winhttp.h>

#include <dpapi.h>

#include <chrono>
#include <system_error>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

namespace pgr4::online {

namespace {

using nlohmann::json;

constexpr char kAccounts[] = "identitytoolkit.googleapis.com";
constexpr char kTokens[] = "securetoken.googleapis.com";
constexpr wchar_t kFile[] = L"online_account.dat";
constexpr wchar_t kNewFile[] = L"online_account.new";
constexpr int kFormat = 1;
constexpr size_t kLongestAnswer = 1 << 20;

// ---- The server ---------------------------------------------------------------------------------

struct Handle {
  HINTERNET h = nullptr;
  ~Handle() {
    if (h) WinHttpCloseHandle(h);
  }
};

struct WebAnswer {
  DWORD status = 0;  // 0: none, or it was cut
  DWORD error = 0;   // Windows's, then
  std::string body;
};

// ASCII: an address.
std::wstring Wide(std::string_view text) { return std::wstring(text.begin(), text.end()); }

std::string Escaped(std::string_view text) {
  constexpr char kHex[] = "0123456789ABCDEF";
  std::string out;
  for (const char c : text) {
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' ||
        c == '.' || c == '_' || c == '~') {
      out += c;
      continue;
    }
    out += '%';
    out += kHex[uint8_t(c) >> 4];
    out += kHex[uint8_t(c) & 15];
  }
  return out;
}

WebAnswer Post(const AccountServer& server, const char* host, const std::string& page,
               const wchar_t* kind, const std::string& body) {
  const auto lost = [] {
    WebAnswer none;
    none.error = GetLastError();
    return none;
  };
  Handle session, connection, request;
  // The system's proxy settings; the older kind where unknown (Wine).
  session.h = WinHttpOpen(L"PGR4", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME,
                          WINHTTP_NO_PROXY_BYPASS, 0);
  if (!session.h)
    session.h = WinHttpOpen(L"PGR4", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME,
                            WINHTTP_NO_PROXY_BYPASS, 0);
  if (!session.h) return lost();
  // As the launcher's update check: name, connection, sending, each read.
  WinHttpSetTimeouts(session.h, 5000, 5000, 10000, 15000);
  const uint16_t port = server.test_port;
  connection.h = WinHttpConnect(session.h, port ? L"127.0.0.1" : Wide(host).c_str(),
                                port ? port : INTERNET_DEFAULT_HTTPS_PORT, 0);
  if (!connection.h) return lost();
  // Firebase's own emulator has its servers one beside the other, by their names.
  const std::wstring path =
      Wide((port ? "/" + std::string(host) : std::string()) + page + "?key=" +
           Escaped(server.api_key));
  request.h = WinHttpOpenRequest(connection.h, L"POST", path.c_str(), nullptr, WINHTTP_NO_REFERER,
                                 WINHTTP_DEFAULT_ACCEPT_TYPES, port ? 0 : WINHTTP_FLAG_SECURE);
  if (!request.h) return lost();
  // A password goes to that server and to no other.
  DWORD never = WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
  WinHttpSetOption(request.h, WINHTTP_OPTION_REDIRECT_POLICY, &never, sizeof(never));
  if (!WinHttpSendRequest(request.h, kind, DWORD(-1),
                          const_cast<char*>(body.data()), DWORD(body.size()), DWORD(body.size()),
                          0) ||
      !WinHttpReceiveResponse(request.h, nullptr))
    return lost();
  DWORD status = 0, size = sizeof(status);
  if (!WinHttpQueryHeaders(request.h, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                           WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX))
    return lost();
  WebAnswer answer;
  char part[8192];
  for (;;) {
    DWORD read = 0;
    if (!WinHttpReadData(request.h, part, sizeof(part), &read)) return lost();
    if (!read) break;
    if (answer.body.size() + read > kLongestAnswer) {
      SetLastError(ERROR_INVALID_DATA);
      return lost();
    }
    answer.body.append(part, read);
  }
  answer.status = status;
  return answer;
}

std::string Text(const json& from, const char* key) {
  const auto at = from.is_object() ? from.find(key) : from.end();
  return at != from.end() && at->is_string() ? at->get<std::string>() : std::string();
}

struct Answered {
  AccountResult result = AccountResult::kFailed;
  json said;
};

AccountResult ResultOf(const std::string& code, DWORD status) {
  if (code == "EMAIL_EXISTS") return AccountResult::kNameTaken;
  if (code == "WEAK_PASSWORD") return AccountResult::kWeak;
  if (code == "TOO_MANY_ATTEMPTS_TRY_LATER" || status == 429) return AccountResult::kTooMany;
  if (code == "EMAIL_NOT_FOUND" || code == "USER_NOT_FOUND") return AccountResult::kNoAccount;
  // The last one: with the project's "email enumeration protection" on.
  if (code == "INVALID_PASSWORD" || code == "INVALID_LOGIN_CREDENTIALS")
    return AccountResult::kWrong;
  // The key kept: ended by a new password, or not one.
  if (code == "TOKEN_EXPIRED" || code == "INVALID_REFRESH_TOKEN") return AccountResult::kWrong;
  if (code == "USER_DISABLED") return AccountResult::kBlocked;
  return AccountResult::kFailed;
}

// A question, its answer and their line in the log. `body` is wiped.
Answered AskAt(const AccountServer& server, const char* what, const char* host,
               const std::string& address, const wchar_t* kind, std::string& body) {
  const auto since = std::chrono::steady_clock::now();
  const WebAnswer page = Post(server, host, address, kind, body);
  SecureZeroMemory(body.data(), body.size());
  Answered answer;
  answer.said = json::parse(page.body, nullptr, false);
  const bool readable = answer.said.is_object();
  // One code, sometimes with more after it.
  std::string code =
      readable && answer.said.contains("error") ? Text(answer.said["error"], "message") : "";
  code = code.substr(0, code.find(' '));
  // Half an answer, or somebody else's (a hotel's network asking to sign in), is none.
  if (!page.status || page.status >= 500 || !readable) {
    answer.result = AccountResult::kUnreachable;
  } else {
    answer.result = page.status == 200 ? AccountResult::kDone : ResultOf(code, page.status);
  }
  if (server.log) {
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                        std::chrono::steady_clock::now() - since)
                        .count();
    std::string line = std::string("account: ") + what + ": ";
    if (!page.status) {
      line += "no answer (error " + std::to_string(page.error) + ")";
    } else {
      line += std::to_string(page.status);
      if (!readable) line += ", not the accounts' server";
      if (!code.empty()) line += " " + code;
    }
    // What a player meets every day (a nickname taken, a wrong password) is no error.
    const bool error = answer.result == AccountResult::kUnreachable ||
                       answer.result == AccountResult::kFailed;
    server.log(line + ", " + std::to_string(ms) + " ms", error);
  }
  return answer;
}

Answered Ask(const AccountServer& server, const char* what, const json& question) {
  std::string body = question.dump();
  return AskAt(server, what, kAccounts, std::string("/v1/accounts:") + what,
               L"Content-Type: application/json\r\n", body);
}

// An account's answer: what is to be kept, and the proof that the next question needs.
struct Opened {
  AccountReply reply;
  std::string proof;
};

// The nickname is in the proof (Epic gets it from there): given again when the account has none, or
// another than its own address's.
void GiveName(const AccountServer& server, Opened& opened, const std::string& name) {
  Account& account = opened.reply.account;
  if (AddressOf(account.name) == AddressOf(name)) return;
  account.name = name;
  const Answered answer = Ask(
      server, "update",
      {{"idToken", opened.proof}, {"displayName", name}, {"returnSecureToken", true}});
  if (answer.result != AccountResult::kDone) return;  // the next time it is opened
  if (const std::string proof = Text(answer.said, "idToken"); !proof.empty()) opened.proof = proof;
  if (const std::string key = Text(answer.said, "refreshToken"); !key.empty()) account.key = key;
}

Opened Enter(const AccountServer& server, const char* what, const std::string& name,
             const std::string& password) {
  json question = {
      {"email", AddressOf(name)}, {"password", password}, {"returnSecureToken", true}};
  if (std::string_view(what) == "signUp") question["displayName"] = name;
  const Answered answer = Ask(server, what, question);
  Opened opened;
  opened.reply.result = answer.result;
  if (answer.result != AccountResult::kDone) return opened;
  opened.reply.account = {Text(answer.said, "displayName"), Text(answer.said, "localId"),
                          Text(answer.said, "refreshToken")};
  opened.proof = Text(answer.said, "idToken");
  if (opened.proof.empty() || opened.reply.account.key.empty()) {
    if (server.log)
      server.log(std::string("account: ") + what + ": an answer without what it should have", true);
    opened.reply = {};
    return opened;
  }
  GiveName(server, opened, name);
  return opened;
}

// ---- The file -----------------------------------------------------------------------------------

using Bytes = std::vector<BYTE>;

std::string Base64(const Bytes& bytes) {
  constexpr DWORD kKind = CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF;
  DWORD size = 0;
  if (!CryptBinaryToStringA(bytes.data(), DWORD(bytes.size()), kKind, nullptr, &size)) return {};
  std::string text(size, '\0');
  if (!CryptBinaryToStringA(bytes.data(), DWORD(bytes.size()), kKind, text.data(), &size))
    return {};
  text.resize(size);
  return text;
}

Bytes FromBase64(const std::string& text) {
  DWORD size = 0;
  if (text.empty() || !CryptStringToBinaryA(text.data(), DWORD(text.size()), CRYPT_STRING_BASE64,
                                            nullptr, &size, nullptr, nullptr))
    return {};
  Bytes bytes(size);
  if (!CryptStringToBinaryA(text.data(), DWORD(text.size()), CRYPT_STRING_BASE64, bytes.data(),
                            &size, nullptr, nullptr))
    return {};
  bytes.resize(size);
  return bytes;
}

// For this Windows user alone, and never with a window of Windows's own.
DWORD Cipher(std::string text, Bytes& out) {
  DATA_BLOB in = {DWORD(text.size()), reinterpret_cast<BYTE*>(text.data())}, made = {};
  const BOOL ok = CryptProtectData(&in, L"PGR4", nullptr, nullptr, nullptr,
                                   CRYPTPROTECT_UI_FORBIDDEN, &made);
  const DWORD error = ok ? 0 : GetLastError();
  SecureZeroMemory(text.data(), text.size());
  if (!ok) return error ? error : ERROR_ENCRYPTION_FAILED;
  out.assign(made.pbData, made.pbData + made.cbData);
  LocalFree(made.pbData);
  return 0;
}

DWORD Decipher(Bytes bytes, std::string& out) {
  if (bytes.empty()) return ERROR_INVALID_DATA;
  DATA_BLOB in = {DWORD(bytes.size()), bytes.data()}, made = {};
  if (!CryptUnprotectData(&in, nullptr, nullptr, nullptr, nullptr, CRYPTPROTECT_UI_FORBIDDEN,
                          &made)) {
    const DWORD error = GetLastError();
    return error ? error : ERROR_DECRYPTION_FAILED;
  }
  out.assign(reinterpret_cast<const char*>(made.pbData), made.cbData);
  SecureZeroMemory(made.pbData, made.cbData);
  LocalFree(made.pbData);
  return 0;
}

DWORD WriteWhole(const std::filesystem::path& folder, const std::string& text) {
  const std::filesystem::path fresh = folder / kNewFile;
  const HANDLE file = CreateFileW(fresh.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                                  FILE_ATTRIBUTE_NORMAL, nullptr);
  if (file == INVALID_HANDLE_VALUE) return GetLastError();
  DWORD written = 0, error = 0;
  if (!WriteFile(file, text.data(), DWORD(text.size()), &written, nullptr) ||
      !FlushFileBuffers(file))
    error = GetLastError();
  CloseHandle(file);
  if (!error && !MoveFileExW(fresh.c_str(), (folder / kFile).c_str(),
                             MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
    error = GetLastError();
  if (error) DeleteFileW(fresh.c_str());
  return error;
}

}  // namespace

bool ValidName(std::string_view name) {
  const auto letter = [](char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); };
  if (name.empty() || name.size() > kLongestName || !letter(name[0])) return false;
  for (const char c : name)
    if (!letter(c) && !(c >= '0' && c <= '9')) return false;
  return true;
}

std::string AddressOf(std::string_view name) {
  std::string address;
  for (const char c : name) address += c >= 'A' && c <= 'Z' ? char(c - 'A' + 'a') : c;
  return address + "@pgr4.local";
}

// "Fetch providers for email": Firebase says it only with the project's "email enumeration
// protection" off (docs/guide_epic_firebase.md). Not said: free as far as is known, making the
// account will tell.
AccountReply CheckName(const AccountServer& server, const std::string& name) {
  // The page it would come back to from another provider: none is asked for, but it wants one.
  const Answered answer =
      Ask(server, "createAuthUri",
          {{"identifier", AddressOf(name)}, {"continueUri", "http://localhost"}});
  AccountReply reply;
  reply.result = answer.result;
  if (answer.result != AccountResult::kDone) return reply;
  const auto known = answer.said.find("registered");
  if (known == answer.said.end() || !known->is_boolean()) {
    if (server.log)
      server.log("account: whether a nickname is taken is not said: the project's email "
                 "enumeration protection is on",
                 true);
    reply.result = AccountResult::kFree;
    return reply;
  }
  reply.result = known->get<bool>() ? AccountResult::kNameTaken : AccountResult::kFree;
  return reply;
}

AccountReply CreateAccount(const AccountServer& server, const std::string& name,
                           const std::string& password) {
  const Opened made = Enter(server, "signUp", name, password);
  if (made.reply.result != AccountResult::kNameTaken) return made.reply;
  // Theirs when that password opens it: it was made, and the answer never came.
  const AccountReply theirs = OpenAccount(server, name, password);
  return theirs.result == AccountResult::kDone || theirs.result == AccountResult::kUnreachable
             ? theirs
             : made.reply;
}

AccountReply OpenAccount(const AccountServer& server, const std::string& name,
                         const std::string& password) {
  return Enter(server, "signInWithPassword", name, password).reply;
}

AccountReply ChangePassword(const AccountServer& server, const std::string& name,
                            const std::string& password, const std::string& new_password) {
  Opened opened = Enter(server, "signInWithPassword", name, password);
  // The account opened with the new password: it was changed, and the answer never came (or came
  // without its key). Otherwise what went wrong before.
  const auto changed = [&](AccountResult otherwise) {
    AccountReply reply = OpenAccount(server, name, new_password);
    if (reply.result != AccountResult::kDone) {
      reply = {};
      reply.result = otherwise;
    }
    return reply;
  };
  if (opened.reply.result == AccountResult::kWrong) return changed(AccountResult::kWrong);
  if (opened.reply.result != AccountResult::kDone) return opened.reply;
  const Answered answer = Ask(
      server, "update",
      {{"idToken", opened.proof}, {"password", new_password}, {"returnSecureToken", true}});
  if (answer.result == AccountResult::kUnreachable) return changed(AccountResult::kUnreachable);
  if (answer.result != AccountResult::kDone) {
    AccountReply reply;
    reply.result = answer.result;
    return reply;
  }
  // The key from before ends with the old password.
  const std::string key = Text(answer.said, "refreshToken");
  if (key.empty()) return changed(AccountResult::kFailed);
  opened.reply.account.key = key;
  return opened.reply;
}

AccountReply DeleteAccount(
    const AccountServer& server, const std::string& name, const std::string& password,
    const std::function<bool(const Account& account, const std::string& proof)>& first) {
  const Opened opened = Enter(server, "signInWithPassword", name, password);
  AccountReply reply;
  reply.result = opened.reply.result;
  if (reply.result == AccountResult::kDone && first && !first(opened.reply.account, opened.proof))
    reply.result = AccountResult::kUnreachable;
  if (reply.result == AccountResult::kDone) {
    json question;
    question["idToken"] = opened.proof;
    reply.result = Ask(server, "delete", question).result;
  }
  // Nobody has that nickname any more: it was deleted, and the answer never came.
  if (reply.result == AccountResult::kNoAccount) reply.result = AccountResult::kDone;
  return reply;
}

AccountReply RenewAccount(const AccountServer& server, const Account& account) {
  std::string body = "grant_type=refresh_token&refresh_token=" + Escaped(account.key);
  const Answered answer =
      AskAt(server, "token", kTokens, "/v1/token",
            L"Content-Type: application/x-www-form-urlencoded\r\n", body);
  AccountReply reply;
  reply.result = answer.result;
  if (answer.result != AccountResult::kDone) return reply;
  const std::string key = Text(answer.said, "refresh_token");
  if (key.empty() || Text(answer.said, "id_token").empty() ||
      Text(answer.said, "user_id") != account.number) {
    if (server.log) server.log("account: token: an answer without what it should have", true);
    reply.result = AccountResult::kFailed;
    return reply;
  }
  reply.account = {account.name, account.number, key};
  reply.proof = Text(answer.said, "id_token");
  return reply;
}

KeptAccount ReadAccount(const std::filesystem::path& folder, uint32_t* error) {
  *error = 0;
  KeptAccount kept;
  if (folder.empty()) return kept;
  const HANDLE file = CreateFileW((folder / kFile).c_str(), GENERIC_READ,
                                  FILE_SHARE_READ | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING,
                                  FILE_ATTRIBUTE_NORMAL, nullptr);
  if (file == INVALID_HANDLE_VALUE) {
    const DWORD why = GetLastError();
    if (why != ERROR_FILE_NOT_FOUND && why != ERROR_PATH_NOT_FOUND) *error = why;
    return kept;
  }
  std::string text(1 << 16, '\0');
  DWORD read = 0;
  if (!ReadFile(file, text.data(), DWORD(text.size()), &read, nullptr)) *error = GetLastError();
  CloseHandle(file);
  if (*error) return kept;
  text.resize(read);
  const json said = json::parse(text, nullptr, false);
  const std::string name = Text(said, "name");
  if (!ValidName(name)) {
    *error = ERROR_INVALID_DATA;
    return kept;
  }
  kept.account.name = name;
  std::string secret;
  *error = Decipher(FromBase64(Text(said, "secret")), secret);
  const json inside = json::parse(secret, nullptr, false);
  SecureZeroMemory(secret.data(), secret.size());
  kept.account.number = Text(inside, "number");
  kept.account.key = Text(inside, "key");
  kept.again = kept.account.key.empty();
  return kept;
}

uint32_t KeepAccount(const std::filesystem::path& folder, const Account& account) {
  if (folder.empty()) return ERROR_PATH_NOT_FOUND;
  const json inside = {{"number", account.number}, {"key", account.key}};
  Bytes secret;
  if (const DWORD error = Cipher(inside.dump(), secret)) return error;
  // Before the game's first start there is no folder yet.
  std::error_code ec;
  std::filesystem::create_directories(folder, ec);
  const json file = {{"format", kFormat}, {"name", account.name}, {"secret", Base64(secret)}};
  return WriteWhole(folder, file.dump(2) + "\n");
}

uint32_t ForgetAccount(const std::filesystem::path& folder) {
  if (folder.empty()) return 0;
  if (DeleteFileW((folder / kFile).c_str())) return 0;
  const DWORD error = GetLastError();
  return error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND ? 0 : error;
}

}  // namespace pgr4::online
