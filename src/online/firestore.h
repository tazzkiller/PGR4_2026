// Cloud Firestore for the friends and the ranked levels (friends.h, levels.h; 27/12/2026,
// docs/plan_en_ligne.md, steps 6 and 7), without
// Google's SDK: documents read and written by its REST interface
// (firebase.google.com/docs/firestore/reference/rest), and their changes told as they happen by its
// "Listen" stream, over the channel Google's own web SDK uses where nothing better goes through (long
// polling: each question waits at the server until there is something to say).
#pragma once

#include <atomic>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include <nlohmann/json.hpp>

#include "web.h"

namespace pgr4::online {

struct StoreServer {
  std::string project;       // the Firebase project's name, public
  uint16_t test_port = 0;    // something on this PC in Google's place; 0: Google's servers
  uint16_t test_channel = 0;  // the same for the changes
};

enum class StoreResult {
  kDone,
  kMissing,      // no such document
  kConflict,     // not as the write wanted it (it exists already, or no longer)
  kRefused,      // by the rules (config/firestore.rules)
  kProof,        // the player's proof is no longer good
  kQuota,        // the day's free share is used up
  kUnreachable,  // no answer, or the server is in trouble
  kFailed,
};
const char* NameOf(StoreResult result);

// A document's fields, and how they are written.
nlohmann::json StoreText(std::string_view text);
nlohmann::json StoreNumber(int64_t number);
nlohmann::json StoreYes(bool yes);
nlohmann::json StoreMap(nlohmann::json fields);
nlohmann::json StoreDouble(double number);
nlohmann::json StoreTexts(const std::vector<std::string>& texts);
nlohmann::json StoreBytes(std::string_view bytes);
// What a field holds; empty, 0, false when it is another thing.
std::string TextOf(const nlohmann::json& fields, std::string_view name);
int64_t NumberOf(const nlohmann::json& fields, std::string_view name);
bool YesOf(const nlohmann::json& fields, std::string_view name);
int64_t DateOf(const nlohmann::json& fields, std::string_view name);  // ms since 1970
const nlohmann::json& MapOf(const nlohmann::json& fields, std::string_view name);
double DoubleOf(const nlohmann::json& fields, std::string_view name);  // a whole number too
std::vector<std::string> TextsOf(const nlohmann::json& fields, std::string_view name);
std::string RawOf(const nlohmann::json& fields, std::string_view name);  // of StoreBytes
int64_t DateFrom(std::string_view text);  // "2026-12-27T09:02:11.123456Z"; 0: not one

struct StoreDocument {
  bool there = false;
  nlohmann::json fields;
  std::string version;  // for a write that wants it unchanged since
};

class Store {
 public:
  explicit Store(const StoreServer& server);

  // "links/x" as the server names it.
  std::string FullName(std::string_view document) const;
  StoreResult Get(std::string_view document, const std::string& proof, nlohmann::json& fields);
  // One write: `fields` alone where `mask` is given, dates set by the server in `dates`, and only if the
  // document exists (1), or does not (0); -1: either way.
  StoreResult Write(std::string_view document, const std::string& proof, nlohmann::json fields,
                    const std::vector<std::string>* mask, const std::vector<std::string>& dates,
                    int exists);
  StoreResult Delete(std::string_view document, const std::string& proof);
  // Several at once, in the same order; refused if one of them is.
  StoreResult GetAll(const std::vector<std::string>& documents, const std::string& proof,
                     std::vector<StoreDocument>& read);
  // As Write's, for Commit: all of them, or none. `version`: only if unchanged since it was read.
  nlohmann::json Change(std::string_view document, nlohmann::json fields,
                        const std::vector<std::string>* mask, const std::vector<std::string>& dates,
                        int exists, const std::string& version = {}) const;
  StoreResult Commit(std::vector<nlohmann::json> writes, const std::string& proof);
  // The names, as Delete wants them, of the collection's documents whose list `field` has `value`.
  StoreResult With(const std::string& collection, const std::string& field, const std::string& value,
                   const std::string& proof, std::vector<std::string>& documents);
  // The first `most` documents of a collection, "boards/12/scores", in the order of their field `field`,
  // the greatest first or last, and among equals in that of their names, the same way. `from`: from that
  // place on, a value and a document's name as in Delete, itself in it or not.
  struct From {
    nlohmann::json value;
    std::string document;
    bool itself = false;
  };
  struct Listed {
    std::string document;
    nlohmann::json fields;
  };
  StoreResult Sorted(const std::string& collection, const std::string& field, bool greatest_first,
                     const From* from, int most, const std::string& proof, std::vector<Listed>& read);
  // How many of its documents have `field` above that value, or at it too; null: all of them.
  StoreResult Count(const std::string& collection, const std::string& field, const nlohmann::json& above,
                    bool or_equal, const std::string& proof, int64_t& count);
  void Stop() { web_.Stop(); }  // from any thread, for good
  std::string Last() const { return web_.Last(); }

  // The server's clock less this PC's (GetTickCount64), by its last answer; 0: none yet.
  int64_t clock() const { return clock_; }
  void SetClock(int64_t server_ms);

 private:
  // The page of a question on a collection, and the collection as the question names it.
  std::string Asked(const std::string& collection, const char* question, nlohmann::json& query) const;
  const StoreServer server_;
  Web web_;
  std::atomic<int64_t> clock_{0};
};

// The changes: one thread opens it, sends and listens.
class StoreChannel {
 public:
  // `heard` has each ListenResponse, on that thread.
  StoreChannel(const StoreServer& server, std::string proof,
               std::function<void(const nlohmann::json&)> heard);
  // With its first ListenRequest, without "database".
  StoreResult Open(nlohmann::json first);
  StoreResult Send(nlohmann::json request);
  // Until the server says something, were it only that it is there. Anything but kDone: it is over.
  StoreResult Listen();
  std::string Last() const { return web_.Last(); }
  void Stop() { web_.Stop(); }  // from any thread, for good

 private:
  std::string Page(const std::string& more) const;
  StoreResult Hear(const std::string& body);
  const StoreServer server_;
  const std::string proof_;
  const std::function<void(const nlohmann::json&)> heard_;
  Web web_;
  std::string sid_, session_;
  uint32_t question_ = 0;  // RID
  int64_t last_ = 0;       // AID: the last array heard
  uint32_t sent_ = 0;      // the messages sent
  uint32_t silence_ms_;
};

}  // namespace pgr4::online
