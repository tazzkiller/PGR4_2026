// firestore.h.
//
// The channel: Google's WebChannel, version 8, as its closure-library has it (webchannelbase.js,
// channelrequest.js, wire.js) and as the Firestore web SDK sets it (webchannel_connection.ts): a first
// POST gives the session's names, each later POST sends messages, one GET at a time brings the server's,
// numbered. Both are open source (Apache 2.0); only the exchange itself is taken from them.
#include "firestore.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <bcrypt.h>
#include <wincrypt.h>

#include <chrono>
#include <cstdio>
#include <utility>
#include <vector>

namespace pgr4::online {

namespace {

using nlohmann::json;

constexpr char kHost[] = "firestore.googleapis.com";
constexpr char kJson[] = "Content-Type: application/json\r\n";
constexpr char kForm[] = "Content-Type: application/x-www-form-urlencoded\r\n";
constexpr uint32_t kAnswerWait = 15000;  // as account.cpp's
// ChannelRequest.TIMEOUT_MS_: the longest silence, until the server gives its own rhythm.
constexpr uint32_t kSilence = 45000;

const json kNothing = json::object();

json Parsed(const std::string& text) { return json::parse(text, nullptr, false); }

const json& Field(const json& from, std::string_view name) {
  if (!from.is_object()) return kNothing;
  const auto at = from.find(std::string(name));
  return at != from.end() ? *at : kNothing;
}
std::string Text(const json& from, std::string_view name) {
  const json& at = Field(from, name);
  return at.is_string() ? at.get<std::string>() : std::string();
}

// google.rpc.Code's names, or the HTTP status when there is none.
StoreResult ResultOf(const std::string& code, uint32_t status) {
  if (code == "NOT_FOUND") return StoreResult::kMissing;
  if (code == "ALREADY_EXISTS" || code == "FAILED_PRECONDITION" || code == "ABORTED")
    return StoreResult::kConflict;
  if (code == "PERMISSION_DENIED") return StoreResult::kRefused;
  if (code == "UNAUTHENTICATED") return StoreResult::kProof;
  if (code == "RESOURCE_EXHAUSTED") return StoreResult::kQuota;
  if (code == "UNAVAILABLE" || code == "INTERNAL" || code == "DEADLINE_EXCEEDED")
    return StoreResult::kUnreachable;
  switch (status) {
    case 401: return StoreResult::kProof;
    case 403: return StoreResult::kRefused;
    case 404: return StoreResult::kMissing;
    case 409: return StoreResult::kConflict;
    case 429: return StoreResult::kQuota;
  }
  return !status || status >= 500 ? StoreResult::kUnreachable : StoreResult::kFailed;
}

// The same from a gRPC number (a target's cause, an error in the stream).
StoreResult ResultOf(int64_t code) {
  switch (code) {
    case 5: case 404: return StoreResult::kMissing;
    case 6: case 9: case 10: case 409: return StoreResult::kConflict;
    case 7: case 403: return StoreResult::kRefused;
    case 8: case 429: return StoreResult::kQuota;
    case 16: case 401: return StoreResult::kProof;
    case 4: case 13: case 14: case 500: case 503: case 504: return StoreResult::kUnreachable;
  }
  return StoreResult::kFailed;
}

StoreResult ResultOf(const WebReply& reply, json& said) {
  said = Parsed(reply.body);
  if (reply.status == 200) return said.is_discarded() ? StoreResult::kUnreachable : StoreResult::kDone;
  const json& error = Field(said.is_array() && !said.empty() ? said[0] : said, "error");
  return ResultOf(Text(error, "status"), reply.status);
}

std::string Authorization(const std::string& proof) {
  return proof.empty() ? std::string() : "Authorization: Bearer " + proof + "\r\n";
}

std::string Random() {
  uint8_t bytes[8] = {};
  BCryptGenRandom(nullptr, bytes, sizeof(bytes), BCRYPT_USE_SYSTEM_PREFERRED_RNG);
  std::string text;
  for (const uint8_t b : bytes) text += char('a' + b % 26);
  return text;
}

// An error said in the stream: {"error": ...} itself, or in lists, or as the server's front says that
// of the whole stream, {"__sm__": {"status": [[{"error": ...}]]}}. Null: none.
const json* ErrorIn(const json& said) {
  if (said.is_array()) {
    for (const json& one : said)
      if (const json* error = ErrorIn(one)) return error;
    return nullptr;
  }
  if (!said.is_object()) return nullptr;
  if (const auto at = said.find("error"); at != said.end()) return &*at;
  if (const auto at = said.find("__sm__"); at != said.end()) return ErrorIn(Field(*at, "status"));
  return nullptr;
}

// The UTF-8 bytes of `count` characters as JavaScript counts them (UTF-16) from `at` on.
size_t BytesOf(const std::string& text, size_t at, size_t count) {
  size_t to = at;
  while (count && to < text.size()) {
    const uint8_t c = uint8_t(text[to]);
    const size_t bytes = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
    to += bytes;
    count -= bytes == 4 && count > 1 ? 2 : 1;
  }
  return std::min(to, text.size()) - at;
}

}  // namespace

const char* NameOf(StoreResult result) {
  switch (result) {
    case StoreResult::kDone: return "done";
    case StoreResult::kMissing: return "no such document";
    case StoreResult::kConflict: return "not as expected there";
    case StoreResult::kRefused: return "refused by the rules";
    case StoreResult::kProof: return "a newer proof wanted";
    case StoreResult::kQuota: return "the day's share used up";
    case StoreResult::kUnreachable: return "unreachable";
    case StoreResult::kFailed: return "failed";
  }
  return "?";
}

json StoreText(std::string_view text) { return {{"stringValue", std::string(text)}}; }
json StoreNumber(int64_t number) { return {{"integerValue", std::to_string(number)}}; }
json StoreYes(bool yes) { return {{"booleanValue", yes}}; }
json StoreMap(json fields) { return {{"mapValue", {{"fields", std::move(fields)}}}}; }
json StoreDouble(double number) { return {{"doubleValue", number}}; }
json StoreTexts(const std::vector<std::string>& texts) {
  json values = json::array();
  for (const std::string& text : texts) values.push_back(StoreText(text));
  return {{"arrayValue", {{"values", std::move(values)}}}};
}
json StoreBytes(std::string_view bytes) {
  constexpr DWORD kKind = CRYPT_STRING_BASE64 | CRYPT_STRING_NOCRLF;
  const BYTE* from = reinterpret_cast<const BYTE*>(bytes.data());
  DWORD size = 0;
  std::string text;
  if (!bytes.empty() && CryptBinaryToStringA(from, DWORD(bytes.size()), kKind, nullptr, &size)) {
    text.resize(size);
    if (!CryptBinaryToStringA(from, DWORD(bytes.size()), kKind, text.data(), &size)) size = 0;
    text.resize(size);
  }
  return {{"bytesValue", std::move(text)}};
}

std::string TextOf(const json& fields, std::string_view name) {
  return Text(Field(fields, name), "stringValue");
}
std::string RawOf(const json& fields, std::string_view name) {
  const std::string text = Text(Field(fields, name), "bytesValue");
  DWORD size = 0;
  if (text.empty() || !CryptStringToBinaryA(text.data(), DWORD(text.size()), CRYPT_STRING_BASE64, nullptr,
                                            &size, nullptr, nullptr))
    return {};
  std::string bytes(size, '\0');
  if (!CryptStringToBinaryA(text.data(), DWORD(text.size()), CRYPT_STRING_BASE64,
                            reinterpret_cast<BYTE*>(bytes.data()), &size, nullptr, nullptr))
    return {};
  bytes.resize(size);
  return bytes;
}
int64_t NumberOf(const json& fields, std::string_view name) {
  return std::strtoll(Text(Field(fields, name), "integerValue").c_str(), nullptr, 10);
}
bool YesOf(const json& fields, std::string_view name) {
  const json& at = Field(Field(fields, name), "booleanValue");
  return at.is_boolean() && at.get<bool>();
}
int64_t DateOf(const json& fields, std::string_view name) {
  return DateFrom(Text(Field(fields, name), "timestampValue"));
}
const json& MapOf(const json& fields, std::string_view name) {
  return Field(Field(Field(fields, name), "mapValue"), "fields");
}

double DoubleOf(const json& fields, std::string_view name) {
  const json& at = Field(Field(fields, name), "doubleValue");
  return at.is_number() ? at.get<double>() : double(NumberOf(fields, name));
}
std::vector<std::string> TextsOf(const json& fields, std::string_view name) {
  std::vector<std::string> texts;
  const json& values = Field(Field(Field(fields, name), "arrayValue"), "values");
  if (values.is_array())
    for (const json& one : values) texts.push_back(Text(one, "stringValue"));
  return texts;
}

int64_t DateFrom(std::string_view text) {
  int year = 0, month = 0, day = 0, hour = 0, minute = 0;
  double second = 0;
  if (std::sscanf(std::string(text).c_str(), "%d-%d-%dT%d:%d:%lfZ", &year, &month, &day, &hour, &minute,
                  &second) != 6)
    return 0;
  const std::chrono::year_month_day date{std::chrono::year(year), std::chrono::month(unsigned(month)),
                                         std::chrono::day(unsigned(day))};
  if (!date.ok()) return 0;
  return int64_t(std::chrono::sys_days(date).time_since_epoch().count()) * 86400000 +
         int64_t(hour) * 3600000 + int64_t(minute) * 60000 + int64_t(second * 1000);
}

Store::Store(const StoreServer& server) : server_(server), web_(kHost, server.test_port) {}

std::string Store::FullName(std::string_view document) const {
  return "projects/" + server_.project + "/databases/(default)/documents/" + std::string(document);
}

void Store::SetClock(int64_t server_ms) {
  if (server_ms) clock_ = server_ms - int64_t(GetTickCount64());
}

StoreResult Store::Get(std::string_view document, const std::string& proof, json& fields) {
  json said;
  const StoreResult result = ResultOf(
      web_.Ask(L"GET", "/v1/" + FullName(document), Authorization(proof), {}, kAnswerWait), said);
  fields = result == StoreResult::kDone ? Field(said, "fields") : kNothing;
  return result;
}

StoreResult Store::Write(std::string_view document, const std::string& proof, json fields,
                         const std::vector<std::string>* mask, const std::vector<std::string>& dates,
                         int exists) {
  return Commit({Change(document, std::move(fields), mask, dates, exists)}, proof);
}

json Store::Change(std::string_view document, json fields, const std::vector<std::string>* mask,
                   const std::vector<std::string>& dates, int exists, const std::string& version) const {
  json write = {{"update", {{"name", FullName(document)}, {"fields", std::move(fields)}}}};
  if (mask) write["updateMask"] = {{"fieldPaths", *mask}};
  for (const std::string& date : dates)
    write["updateTransforms"].push_back({{"fieldPath", date}, {"setToServerValue", "REQUEST_TIME"}});
  if (!version.empty()) write["currentDocument"] = {{"updateTime", version}};
  else if (exists >= 0) write["currentDocument"] = {{"exists", exists != 0}};
  return write;
}

StoreResult Store::Delete(std::string_view document, const std::string& proof) {
  json write = json::object();
  write["delete"] = FullName(document);
  return Commit({std::move(write)}, proof);
}

StoreResult Store::GetAll(const std::vector<std::string>& documents, const std::string& proof,
                          std::vector<StoreDocument>& read) {
  json names = json::array();
  for (const std::string& document : documents) names.push_back(FullName(document));
  const std::string page = "/v1/projects/" + server_.project + "/databases/(default)/documents:batchGet";
  json said, body = json::object();
  body["documents"] = std::move(names);
  read.assign(documents.size(), {});
  const StoreResult result =
      ResultOf(web_.Ask(L"POST", page, Authorization(proof) + kJson, body.dump(), kAnswerWait), said);
  if (result != StoreResult::kDone) return result;
  if (!said.is_array()) return StoreResult::kFailed;
  size_t answered = 0;
  for (const json& one : said) {
    // The server answers in the order it likes.
    const json& found = Field(one, "found");
    const std::string name = found.empty() ? Text(one, "missing") : Text(found, "name");
    for (size_t i = 0; i < documents.size(); ++i) {
      if (name != FullName(documents[i])) continue;
      ++answered;
      read[i].there = !found.empty();
      read[i].fields = Field(found, "fields");
      read[i].version = Text(found, "updateTime");
    }
    SetClock(DateFrom(Text(one, "readTime")));
  }
  return answered == documents.size() ? result : StoreResult::kFailed;
}

StoreResult Store::With(const std::string& collection, const std::string& field, const std::string& value,
                        const std::string& proof, std::vector<std::string>& documents) {
  const json filter = {{"fieldFilter",
                        {{"field", {{"fieldPath", field}}},
                         {"op", "ARRAY_CONTAINS"},
                         {"value", StoreText(value)}}}};
  const json query = {
      {"structuredQuery", {{"from", {{{"collectionId", collection}}}}, {"where", filter}}}};
  const std::string page = "/v1/projects/" + server_.project + "/databases/(default)/documents:runQuery";
  json said;
  const StoreResult result =
      ResultOf(web_.Ask(L"POST", page, Authorization(proof) + kJson, query.dump(), kAnswerWait), said);
  if (result != StoreResult::kDone) return result;
  if (!said.is_array()) return StoreResult::kFailed;
  const std::string before = FullName("");
  for (const json& one : said) {
    const std::string name = Text(Field(one, "document"), "name");
    if (name.starts_with(before)) documents.push_back(name.substr(before.size()));
  }
  return result;
}

std::string Store::Asked(const std::string& collection, const char* question, json& query) const {
  const size_t last = collection.rfind('/');
  json one = json::object();
  one["collectionId"] = collection.substr(last + 1);
  query["from"] = json::array({std::move(one)});
  return "/v1/" + FullName(collection.substr(0, last)) + question;
}

StoreResult Store::Sorted(const std::string& collection, const std::string& field, bool greatest_first,
                          const From* from, int most, const std::string& proof, std::vector<Listed>& read) {
  json query = json::object();
  const std::string page = Asked(collection, ":runQuery", query);
  const char* const way = greatest_first ? "DESCENDING" : "ASCENDING";
  for (const std::string& by : {field, std::string("__name__")}) {
    json one = json::object();
    one["field"]["fieldPath"] = by;
    one["direction"] = way;
    query["orderBy"].push_back(std::move(one));
  }
  if (from) {
    json name = json::object();
    name["referenceValue"] = FullName(from->document);
    query["startAt"]["values"] = json::array({from->value, std::move(name)});
    query["startAt"]["before"] = from->itself;
  }
  query["limit"] = most;
  json body = json::object(), said;
  body["structuredQuery"] = std::move(query);
  const StoreResult result =
      ResultOf(web_.Ask(L"POST", page, Authorization(proof) + kJson, body.dump(), kAnswerWait), said);
  if (result != StoreResult::kDone) return result;
  if (!said.is_array()) return StoreResult::kFailed;
  const std::string before = FullName("");
  for (const json& one : said) {
    const json& document = Field(one, "document");
    const std::string name = Text(document, "name");
    if (name.starts_with(before)) read.push_back({name.substr(before.size()), Field(document, "fields")});
    SetClock(DateFrom(Text(one, "readTime")));
  }
  return result;
}

StoreResult Store::Count(const std::string& collection, const std::string& field, const json& above,
                         bool or_equal, const std::string& proof, int64_t& count) {
  json query = json::object();
  const std::string page = Asked(collection, ":runAggregationQuery", query);
  if (!above.is_null()) {
    json& filter = query["where"]["fieldFilter"];
    filter["field"]["fieldPath"] = field;
    filter["op"] = or_equal ? "GREATER_THAN_OR_EQUAL" : "GREATER_THAN";
    filter["value"] = above;
  }
  json one = json::object(), body = json::object(), said;
  one["alias"] = "n";
  one["count"] = json::object();
  body["structuredAggregationQuery"]["structuredQuery"] = std::move(query);
  body["structuredAggregationQuery"]["aggregations"] = json::array({std::move(one)});
  const StoreResult result =
      ResultOf(web_.Ask(L"POST", page, Authorization(proof) + kJson, body.dump(), kAnswerWait), said);
  if (result != StoreResult::kDone) return result;
  if (!said.is_array() || said.empty()) return StoreResult::kFailed;
  const json& fields = Field(Field(said[0], "result"), "aggregateFields");
  if (!Field(fields, "n").contains("integerValue")) return StoreResult::kFailed;
  count = NumberOf(fields, "n");
  return result;
}

StoreResult Store::Commit(std::vector<json> writes, const std::string& proof) {
  const std::string page = "/v1/projects/" + server_.project + "/databases/(default)/documents:commit";
  json all = json::object();
  all["writes"] = std::move(writes);
  const std::string body = all.dump();
  json said;
  const StoreResult result =
      ResultOf(web_.Ask(L"POST", page, Authorization(proof) + kJson, body, kAnswerWait), said);
  if (result == StoreResult::kDone) SetClock(DateFrom(Text(said, "commitTime")));
  return result;
}

StoreChannel::StoreChannel(const StoreServer& server, std::string proof,
                           std::function<void(const json&)> heard)
    : server_(server),
      proof_(std::move(proof)),
      heard_(std::move(heard)),
      web_(kHost, server.test_channel),
      silence_ms_(kSilence) {}

std::string StoreChannel::Page(const std::string& more) const {
  std::string page = "/google.firestore.v1.Firestore/Listen/channel?VER=8&database=" +
                     WebEscaped("projects/" + server_.project + "/databases/(default)");
  if (!session_.empty()) page += "&gsessionid=" + WebEscaped(session_);
  if (!sid_.empty()) page += "&SID=" + WebEscaped(sid_);
  return page + more + "&zx=" + Random() + "&t=1";
}

StoreResult StoreChannel::Open(json first) {
  first["database"] = "projects/" + server_.project + "/databases/(default)";
  // The first question's number is any one; the next ones follow it.
  question_ = 10000 + uint32_t(GetTickCount64() % 80000);
  const std::string body =
      "headers=" + WebEscaped(Authorization(proof_) + "Content-Type:text/plain\r\n") +
      "&count=1&ofs=0&req0___data__=" + WebEscaped(first.dump());
  sent_ = 1;
  const WebReply reply =
      web_.Ask(L"POST", Page("&RID=" + std::to_string(question_++) + "&CVER=22&X-HTTP-Session-Id=gsessionid"),
               kForm, body, kAnswerWait);
  if (reply.status != 200) {
    json said;
    return ResultOf(reply, said);
  }
  session_ = reply.session;
  const StoreResult result = Hear(reply.body);
  return result != StoreResult::kDone ? result
         : sid_.empty()               ? StoreResult::kUnreachable
                                      : StoreResult::kDone;
}

StoreResult StoreChannel::Send(json request) {
  request["database"] = "projects/" + server_.project + "/databases/(default)";
  const std::string body = "count=1&ofs=" + std::to_string(sent_) +
                           "&req0___data__=" + WebEscaped(request.dump());
  const WebReply reply = web_.Ask(
      L"POST", Page("&RID=" + std::to_string(question_++) + "&AID=" + std::to_string(last_)), kForm,
      body, kAnswerWait);
  ++sent_;
  return reply.status == 200 ? StoreResult::kDone : StoreResult::kUnreachable;
}

StoreResult StoreChannel::Listen() {
  const WebReply reply = web_.Ask(
      L"GET", Page("&RID=rpc&AID=" + std::to_string(last_) + "&CI=1&TYPE=xmlhttp"), {}, {}, silence_ms_);
  if (reply.status != 200) return StoreResult::kUnreachable;  // a session it no longer knows too (400)
  return Hear(reply.body);
}

// "<characters>\n<json>", as many times as there is something: arrays of [number, message].
StoreResult StoreChannel::Hear(const std::string& body) {
  size_t at = 0;
  while (at < body.size()) {
    if (uint8_t(body[at]) <= ' ') {
      ++at;
      continue;
    }
    char* end = nullptr;
    const unsigned long count = std::strtoul(body.c_str() + at, &end, 10);
    const size_t from = size_t(end - body.c_str()) + 1;
    if (!count || *end != '\n' || from >= body.size()) return StoreResult::kUnreachable;
    const size_t bytes = BytesOf(body, from, count);
    const json arrays = Parsed(body.substr(from, bytes));
    if (!arrays.is_array()) return StoreResult::kUnreachable;
    at = from + bytes;
    for (const json& one : arrays) {
      if (!one.is_array() || one.size() < 2 || !one[0].is_number_integer()) continue;
      const int64_t number = one[0].get<int64_t>();
      const json& message = one[1];
      const std::string kind =
          message.is_array() && !message.empty() && message[0].is_string() ? message[0].get<std::string>() : std::string();
      if (kind == "c") {
        if (message.size() > 1 && message[1].is_string()) sid_ = message[1].get<std::string>();
        // The server's rhythm, and the same half more before it is taken as lost.
        if (message.size() > 5 && message[5].is_number_integer() && message[5].get<int64_t>() > 0)
          silence_ms_ = uint32_t(message[5].get<int64_t>() * 3 / 2);
        last_ = number;
        continue;
      }
      if (number <= last_) continue;  // said again
      last_ = number;
      if (kind == "noop") continue;
      if (kind == "stop" || kind == "close") return StoreResult::kUnreachable;
      if (const json* error = ErrorIn(message)) {
        const json& code = Field(*error, "code");
        const std::string name = Text(*error, "status");
        return !name.empty() ? ResultOf(name, 0)
               : code.is_number_integer() ? ResultOf(code.get<int64_t>())
                                          : StoreResult::kUnreachable;
      }
      if (!message.is_array()) continue;
      for (const json& said : message)
        if (said.is_object()) heard_(said);
    }
  }
  return StoreResult::kDone;
}

}  // namespace pgr4::online
