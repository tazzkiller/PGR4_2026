// Questions to one server over HTTPS, by Windows's own WinHTTP (27/12/2026, docs/plan_en_ligne.md, step
// 6). The connection is kept from one question to the next. account.cpp has its own, older one.
#pragma once

#include <cstdint>
#include <mutex>
#include <string>
#include <string_view>

namespace pgr4::online {

struct WebReply {
  uint32_t status = 0;  // 0: no answer, or it was cut
  uint32_t error = 0;   // Windows's, then
  std::string body;
  std::string session;  // the header X-HTTP-Session-Id, where there is one
};

// ASCII and what has to be escaped in an address or a form.
std::string WebEscaped(std::string_view text);

class Web {
 public:
  // `test_port`: something on this PC answering in that server's place; 0: the server itself.
  Web(std::string host, uint16_t test_port);
  ~Web();
  Web(const Web&) = delete;
  Web& operator=(const Web&) = delete;

  // One at a time. `page` from its "/" on; `headers` each ended by "\r\n"; `wait_ms`: the longest silence
  // of the server before and inside its answer.
  WebReply Ask(const wchar_t* method, const std::string& page, const std::string& headers,
               const std::string& body, uint32_t wait_ms);
  // The last answer's status and Windows's error, for the log. From the thread that asks.
  std::string Last() const { return std::to_string(status_) + ", " + std::to_string(error_); }
  // From any thread, for good: the question being asked ends now, those to come at once.
  void Stop();

 private:
  WebReply AskOnce(const wchar_t* method, const std::string& page, const std::string& headers,
                   const std::string& body, uint32_t wait_ms);
  const std::string host_;
  const uint16_t test_port_;
  void* session_ = nullptr;
  void* connection_ = nullptr;
  uint32_t status_ = 0, error_ = 0;
  bool kept_ = false;  // the last question was answered: its connection may serve again
  std::mutex mutex_;  // the rest
  void* request_ = nullptr;
  bool stopped_ = false;
};

}  // namespace pgr4::online
