// web.h.
#include "web.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <winhttp.h>

#include <utility>

namespace pgr4::online {

namespace {

constexpr size_t kLongestAnswer = 4 << 20;

std::wstring Wide(std::string_view text) { return std::wstring(text.begin(), text.end()); }

}  // namespace

std::string WebEscaped(std::string_view text) {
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

Web::Web(std::string host, uint16_t test_port) : host_(std::move(host)), test_port_(test_port) {
  // The system's proxy settings; the older kind where unknown (Wine).
  session_ = WinHttpOpen(L"PGR4", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME,
                         WINHTTP_NO_PROXY_BYPASS, 0);
  if (!session_)
    session_ = WinHttpOpen(L"PGR4", WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME,
                           WINHTTP_NO_PROXY_BYPASS, 0);
  if (session_)
    connection_ = WinHttpConnect(session_, test_port ? L"127.0.0.1" : Wide(host_).c_str(),
                                 test_port ? test_port : INTERNET_DEFAULT_HTTPS_PORT, 0);
}

Web::~Web() {
  if (connection_) WinHttpCloseHandle(connection_);
  if (session_) WinHttpCloseHandle(session_);
}

void Web::Stop() {
  std::lock_guard lock(mutex_);
  stopped_ = true;
  // Its thread is told ERROR_WINHTTP_OPERATION_CANCELLED.
  if (request_) WinHttpCloseHandle(std::exchange(request_, nullptr));
}

WebReply Web::Ask(const wchar_t* method, const std::string& page, const std::string& headers,
                  const std::string& body, uint32_t wait_ms) {
  WebReply reply = AskOnce(method, page, headers, body, wait_ms);
  // The server closed the connection it had kept just as the question left: asked again on another one,
  // once, as browsers do (Chromium, HttpNetworkTransaction::ShouldResendRequest).
  // Cut, or closed without a byte.
  if ((reply.error == ERROR_WINHTTP_CONNECTION_ERROR ||
       reply.error == ERROR_WINHTTP_INVALID_SERVER_RESPONSE) &&
      kept_)
    reply = AskOnce(method, page, headers, body, wait_ms);
  kept_ = !reply.error;
  status_ = reply.status;
  error_ = reply.error;
  return reply;
}

WebReply Web::AskOnce(const wchar_t* method, const std::string& page, const std::string& headers,
                      const std::string& body, uint32_t wait_ms) {
  WebReply reply;
  HINTERNET request = nullptr;
  {
    std::lock_guard lock(mutex_);
    if (stopped_ || !connection_) {
      reply.error = stopped_ ? ERROR_CANCELLED : ERROR_NOT_READY;
      return reply;
    }
    request = WinHttpOpenRequest(connection_, method, Wide(page).c_str(), nullptr, WINHTTP_NO_REFERER,
                                 WINHTTP_DEFAULT_ACCEPT_TYPES, test_port_ ? 0 : WINHTTP_FLAG_SECURE);
    if (!request) {
      reply.error = GetLastError();
      return reply;
    }
    request_ = request;
  }
  // What comes with a question goes to that server and to no other.
  DWORD never = WINHTTP_OPTION_REDIRECT_POLICY_NEVER;
  WinHttpSetOption(request, WINHTTP_OPTION_REDIRECT_POLICY, &never, sizeof(never));
  // As account.cpp's: name, connection, sending; then the caller's own.
  WinHttpSetTimeouts(request, 5000, 5000, 10000, int(wait_ms));
  const auto asked = [&]() -> bool {
    const std::wstring head = Wide(headers);
    if (!WinHttpSendRequest(request, head.empty() ? WINHTTP_NO_ADDITIONAL_HEADERS : head.c_str(),
                            DWORD(-1), const_cast<char*>(body.data()), DWORD(body.size()),
                            DWORD(body.size()), 0) ||
        !WinHttpReceiveResponse(request, nullptr))
      return false;
    DWORD status = 0, size = sizeof(status);
    if (!WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                             WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX))
      return false;
    wchar_t session[512];
    size = sizeof(session);
    if (WinHttpQueryHeaders(request, WINHTTP_QUERY_CUSTOM, L"X-HTTP-Session-Id", session, &size,
                            WINHTTP_NO_HEADER_INDEX))
      for (DWORD i = 0; i < size / sizeof(wchar_t); ++i) reply.session += char(session[i]);
    char part[8192];
    for (;;) {
      DWORD read = 0;
      if (!WinHttpReadData(request, part, sizeof(part), &read)) return false;
      if (!read) break;
      if (reply.body.size() + read > kLongestAnswer) {
        SetLastError(ERROR_INVALID_DATA);
        return false;
      }
      reply.body.append(part, read);
    }
    reply.status = status;
    return true;
  };
  if (!asked()) {
    const DWORD error = GetLastError();
    reply = {};
    reply.error = error;
  }
  std::lock_guard lock(mutex_);
  if (request_) WinHttpCloseHandle(std::exchange(request_, nullptr));
  return reply;
}

}  // namespace pgr4::online
