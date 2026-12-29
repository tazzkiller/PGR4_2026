// Local change (28/12/2026, Tazz: « puis en jeu ça ajoute une nouvelle radio qui pourra être utilisée par le
// jeu (on peut comme les autres l'activer/désactiver dans les menus du jeu, et les écouter comme le jeu le
// propose) »): the player's own radios (radios.h, made in PGR4Launcher), added to the game's.
//
// The game keeps two lists (0x82BFDE20: the tracks, +24 the radios) and everything reads them: the menus
// (sub_825B21F8), the playlists (sub_8269DFD0), the listening from the menu (sub_8269E668), a race's banner
// (sub_8261B090). Right after it has loaded its own (sub_82641C70, UI\GameData\musicpack1.bin), ours are
// appended to both with its own function (sub_82502408): the rest is its code, unchanged. A track's file name
// is one the music player knows (rex/audio/audio_media_player.h, SetHostSongs): it opens the player's file
// there. What the game's code does not hold by itself:
// - more than 10 radios on: its table has 10 places and no check, the 11th writes over what follows. Those
//   from the 11th on are in a table of ours (Pgr4MusicSlotHook, sub_8269DFD0, sub_8269CC40), filled and
//   emptied by its own functions. Up to 10, nothing changes;
// - a save's flags are by number (32 radios, 256 tracks, all on in a new save): a number given again must not
//   take the choice made for what had it before (radios_seen.json, beside the saves);
// - tracks without an artist, an album, a label or a year: the game's formats would show a lone "-" or "0".

#include <windows.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <condition_variable>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include <fmt/format.h>
#include <fmt/xchar.h>
#include <rex/audio/audio_media_player.h>
#include <rex/cvar.h>
#include <rex/hook.h>
#include <rex/logging.h>
#include <rex/runtime.h>
#include <rex/system/kernel_state.h>
#include <rex/system/xmemory.h>

#include "pgr4_radios.h"
#include "radio_latin.inc"
#include "radios.h"

// Read once, when the game loads its radios.
REXCVAR_DEFINE_BOOL(pgr4_custom_radios, true, "PGR4",
                    "The player's own radios, made in PGR4Launcher's MY RADIOS page, with the game's (read at "
                    "the start)");

namespace {
using pgr4::RadioList;
using pgr4::RadioPresence;

uint16_t Be16(const uint8_t* base, uint32_t a) { return rex::memory::load_and_swap<uint16_t>(base + a); }
uint32_t Be32(const uint8_t* base, uint32_t a) { return rex::memory::load_and_swap<uint32_t>(base + a); }
void Put16(uint8_t* base, uint32_t a, uint16_t v) { rex::memory::store_and_swap<uint16_t>(base + a, v); }
void Put32(uint8_t* base, uint32_t a, uint32_t v) { rex::memory::store_and_swap<uint32_t>(base + a, v); }

constexpr uint32_t kTracks = 0x82BFDE20, kRadios = kTracks + 24;  // the lists: +12 the table, +20 the count
constexpr uint32_t kTrackBytes = 0x24, kRadioBytes = 0x1C;        // MusicTrack, Playlist (0x82A427D4, ..28C4)
constexpr uint32_t kProfiles = 0x82BFE2A8, kProfileBytes = 0x22AA0;
constexpr uint32_t kProfileInUse = 0x82C88E50, kProfileEdited = 0x82C88E58;  // the options' (TogglePlayList)
constexpr uint32_t kRadioFlags = 0x2042C, kTrackFlags = 0x2044C;             // a byte per number
constexpr uint32_t kFonts = 0x82C99668;
// A radio on in the game's music object: its place, and what the object's fields used below are.
constexpr uint32_t kSlots = 10, kSlotBytes = 0x648, kSlot = 0x8A0, kSlotSongs = 0xE44, kSlotPaths = 0xE48;
constexpr uint32_t kOn = 0x82C, kFolder = 0x874;
constexpr uint32_t kMoreSlots = uint32_t(pgr4::kRadioEnd) - kSlots;

// ---- the list, read and its files looked for from the program's start -----------------------------------------
struct Found {
  std::mutex mutex;
  std::condition_variable changed;
  bool read = false, done = false;
  pgr4::RadioFile state = pgr4::RadioFile::kNone;
  RadioList list;
  std::map<int, RadioPresence> files;  // by track, as they are found
};
std::shared_ptr<Found> g_found;
std::filesystem::path g_seen_path;

// ---- what was added -------------------------------------------------------------------------------------------
struct Text {
  std::wstring said, instead, last;  // the file's, and what to show when none of it can be
  uint32_t guest = 0;                // kTextRoom characters
  size_t most = 0;                   // without the end
  bool made = false;
};
constexpr uint32_t kTextRoom = 128;
// The most of each: the game's lines are "title", "artist - album", "label year", 127 characters at most
// (sub_825B21F8), a radio's name 63.
constexpr size_t kMostTitle = 100, kMostArtist = 60, kMostLabel = 100, kMostName = 60;
std::vector<Text> g_texts;  // by text id - kRadioText
std::mutex g_text_mutex;
std::array<uint32_t, 6> g_fonts{};  // the fonts g_letters is from
std::unordered_set<char16_t> g_letters;

uint32_t g_more = 0;               // the slots from the 11th on, as in the game's object
uint32_t g_all = 0, g_number = 0;  // L"%s %s %s", L"%d"
std::map<int, std::string> g_radio_uids, g_track_uids;  // ours, by number

// ---- the numbers' flags ---------------------------------------------------------------------------------------
struct Seen {
  std::map<int, std::string> radios, tracks;         // number -> the uid its flag is known to be of
  std::map<int, bool> forced_radios, forced_tracks;  // switched on by us since the start
} g_seen;

void ReadSeen() {
  std::ifstream in(g_seen_path, std::ios::binary);
  if (!in) return;
  try {
    const nlohmann::json all = nlohmann::json::parse(in);
    for (const auto& [name, into] : {std::pair{"radios", &g_seen.radios}, {"tracks", &g_seen.tracks}})
      for (const auto& [number, uid] : all.at(name).items()) (*into)[std::stoi(number)] = uid.get<std::string>();
  } catch (const std::exception&) {  // damaged: as if never written, the flags come from the save
    g_seen.radios.clear();
    g_seen.tracks.clear();
    REXLOG_WARN("PGR4 radios: radios_seen.json unreadable, made again");
  }
}
void WriteSeen() {
  nlohmann::json all = {{"radios", nlohmann::json::object()}, {"tracks", nlohmann::json::object()}};
  for (const auto& [number, uid] : g_seen.radios) all["radios"][std::to_string(number)] = uid;
  for (const auto& [number, uid] : g_seen.tracks) all["tracks"][std::to_string(number)] = uid;
  std::filesystem::path fresh = g_seen_path;
  fresh += L".new";
  bool ok = false;
  {
    std::ofstream out(fresh, std::ios::binary | std::ios::trunc);
    out << all.dump() << '\n';
    out.flush();
    ok = bool(out);
  }
  if (!ok || !MoveFileExW(fresh.c_str(), g_seen_path.c_str(), MOVEFILE_REPLACE_EXISTING))
    REXLOG_WARN("PGR4 radios: radios_seen.json not written (error {})", GetLastError());
}

// The save in use has just been read, or the menu's choice is over (sub_8269E9B8, before it reads the flags):
// what is new under its number is on, as all is in a new save, until the player says otherwise.
void SettleFlags(uint8_t* base, uint32_t profile) {
  bool wrote = false;
  uint32_t on = 0;
  const auto settle = [&](const std::map<int, std::string>& ours, std::map<int, std::string>& seen,
                          std::map<int, bool>& forced, uint32_t flags) {
    for (const auto& [number, uid] : ours) {
      const auto it = seen.find(number);
      if (it != seen.end() && it->second == uid) continue;
      uint8_t& flag = base[flags + uint32_t(number)];
      if (flag == 1 && !forced[number]) {  // the save has it on by itself
        seen[number] = uid;
        wrote = true;
      } else if (flag != 1) {  // the choice made for what had this number before
        flag = 1;
        forced[number] = true;
        ++on;
      }
    }
  };
  settle(g_radio_uids, g_seen.radios, g_seen.forced_radios, profile + kRadioFlags);
  settle(g_track_uids, g_seen.tracks, g_seen.forced_tracks, profile + kTrackFlags);
  if (wrote) WriteSeen();
  if (on) REXLOG_INFO("PGR4 radios: {} new under a number switched off in the save, on again", on);
}

// The player's own choice in the menu (TogglePlayList, ToggleTrack): the flag is that one's from now on.
void Toggled(PPCContext& ctx, uint8_t* base, PPCFunc* original, uint32_t flags, int first, int end,
             const std::map<int, std::string>& ours, std::map<int, std::string>& seen, const char* what) {
  const uint32_t edited = Be32(base, kProfileEdited);
  if (ours.empty() || edited != Be32(base, kProfileInUse) || edited > 16) return original(ctx, base);
  const uint8_t* at = base + kProfiles + edited * kProfileBytes + flags;
  std::array<uint8_t, 256> before;
  std::memcpy(before.data(), at, size_t(end));
  original(ctx, base);
  for (int number = first; number < end; ++number) {
    if (at[number] == before[size_t(number)]) continue;
    REXLOG_INFO("PGR4 radios: {} {} switched {}", what, number, at[number] ? "on" : "off");
    const auto it = ours.find(number);
    if (it == ours.end() || seen[number] == it->second) continue;
    seen[number] = it->second;
    WriteSeen();
  }
}

// ---- the texts ------------------------------------------------------------------------------------------------
// The letters the game can draw: its first font's, and those of the language's own two (sub_8287A670: the font
// asked, then +4, then +0xF0; a font's glyphs +0xA8, 28 bytes each, their count +0x90). One it lacks is drawn
// as its first glyph.
void ReadLetters(const uint8_t* base) {
  std::array<uint32_t, 6> now{};
  const uint32_t fonts[3] = {Be32(base, kFonts) ? kFonts + 0x1E8 : 0, kFonts + 4, kFonts + 0xF0};
  for (size_t f = 0; f < 3; ++f) {
    if (!fonts[f]) continue;
    now[2 * f] = Be32(base, fonts[f] + 0xA8);
    now[2 * f + 1] = now[2 * f] ? Be32(base, fonts[f] + 0x90) : 0;
  }
  if (now == g_fonts) return;
  g_fonts = now;
  g_letters.clear();
  for (size_t f = 0; f < 3; ++f)
    for (uint32_t i = 0; i < std::min(now[2 * f + 1], 65536u); ++i)
      g_letters.insert(char16_t(Be16(base, now[2 * f] + 28 * i)));
  for (Text& text : g_texts) text.made = false;
  REXLOG_INFO("PGR4 radios: the game's fonts have {} characters", g_letters.size());
}
std::wstring Normal(NORM_FORM form, const std::wstring& text) {
  if (text.empty()) return text;
  std::wstring out(text.size() * 18 + 8, L'\0');  // the most a character can become (UAX #15)
  const int n = NormalizeString(form, text.data(), int(text.size()), out.data(), int(out.size()));
  if (n <= 0) return text;  // not text: as it is
  out.resize(size_t(n));
  return out;
}
// The other alphabets in Latin letters, by Unicode's own rules (radio_latin.inc).
const std::unordered_map<wchar_t, std::string>& LatinOnes() {
  static const auto* const ones = [] {
    auto* const map = new std::unordered_map<wchar_t, std::string>;
    for (const pgr4::LatinRun& run : pgr4::kLatinRuns) {
      wchar_t c = run.first;
      for (std::string_view rest = run.texts; !rest.empty(); ++c) {
        const size_t end = rest.find('\n');
        (*map)[c] = rest.substr(0, end);
        rest.remove_prefix(end + 1);
      }
    }
    return map;
  }();
  return *ones;
}
bool Korean(wchar_t c) { return c >= 0xAC00 && c < 0xD7A4; }
// A word in them. What they do not have is left out.
std::wstring LatinWord(const std::wstring& word) {
  const auto& ones = LatinOnes();
  const auto chinese = [](wchar_t c) { return (c >= 0x3400 && c < 0xA000) || (c >= 0xF900 && c < 0xFB00); };
  std::string out, piece;
  for (size_t i = 0; i < word.size(); ++i) {
    const wchar_t c = word[i], after = i + 1 < word.size() ? word[i + 1] : 0;
    const auto* const pair = std::lower_bound(
        std::begin(pgr4::kLatinPairs), std::end(pgr4::kLatinPairs), std::pair{c, after},
        [](const pgr4::LatinPair& p, const std::pair<wchar_t, wchar_t>& two) {
          return std::pair<wchar_t, wchar_t>{p.first, p.second} < two;
        });
    if (after && pair != std::end(pgr4::kLatinPairs) && pair->first == c && pair->second == after) {
      piece = pair->text;
      ++i;
    } else {
      if (chinese(c) && i && chinese(word[i - 1])) out += ' ';
      const auto one = ones.find(c);
      if (Korean(c)) {
        const int k = c - 0xAC00;
        piece = std::string(pgr4::kKoreanLead[k / 588]) + pgr4::kKoreanVowel[k % 588 / 28] + pgr4::kKoreanTail[k % 28];
      } else if (one == ones.end()) {
        piece = c > 0x20 && c < 0x7F ? std::string(1, char(c)) : std::string();
      } else if (one->second[0] == '\1') {
        if (piece.size() > 1 && piece.back() == 'a') out.pop_back();
        piece = one->second.substr(1);
      } else {
        piece = one->second;
      }
    }
    out += piece;
  }
  return std::wstring(out.begin(), out.end());
}
// What the game can show of a text, word by word: a character its fonts lack as what Unicode says it is made of
// ("ō" an o); a word of another alphabet in Latin letters; without what is left. Nor "~~", which begins a
// command in the game's texts.
std::wstring Shown(const std::wstring& said, size_t most) {
  const auto has = [](wchar_t c) { return g_letters.empty() || g_letters.count(c) != 0; };
  const auto all = [&has](const std::wstring& s) { return std::all_of(s.begin(), s.end(), has); };
  std::wstring out, word;
  const auto end_word = [&] {
    if (word.empty()) return;
    if (!all(word)) {
      std::wstring made;
      for (size_t i = 0; i < word.size(); ++i) {
        const size_t length = IS_HIGH_SURROGATE(word[i]) && i + 1 < word.size() ? 2 : 1;
        made += length == 1 && has(word[i]) ? word.substr(i, 1) : Normal(NormalizationKD, word.substr(i, length));
        i += length - 1;
      }
      // An accent taken off its letter, a drawing: gone. Another alphabet's letter: the whole word in Latin ones.
      std::erase_if(made, [&has](wchar_t c) { return !has(c) && !Korean(c) && !LatinOnes().count(c); });
      if (!all(made)) made = LatinWord(word);
      std::erase_if(made, [&has](wchar_t c) { return c != L' ' && !has(c); });
      word = std::any_of(made.begin(), made.end(), [](wchar_t c) { return c != L' '; }) ? made : std::wstring();
    }
    if (!word.empty() && !out.empty()) out += L' ';
    for (const wchar_t c : word)
      if (c != L'~' || out.empty() || out.back() != L'~') out += c;
    word.clear();
  };
  for (const wchar_t c : Normal(NormalizationC, said.substr(0, 1024))) {
    const bool space = c <= 0x20 || (c >= 0x7F && c <= 0xA0) || c == 0x3000 || (c >= 0x2000 && c <= 0x200B) ||
                       (c >= 0x2028 && c <= 0x202F);
    if (space) end_word();
    else word += c;
  }
  end_word();
  if (out.size() > most) {
    out.resize(most - 3);
    while (!out.empty() && out.back() == L' ') out.pop_back();
    out += L"...";
  }
  return out;
}

// ---- added to the game's --------------------------------------------------------------------------------------
bool Has(const uint8_t* base, uint32_t list, uint32_t number) {
  const uint32_t table = Be32(base, list + 12), count = Be32(base, list + 20);
  for (uint32_t i = 0; i < count; ++i)
    if (Be32(base, Be32(base, table + 4 * i) + 4) == number) return true;
  return false;
}
bool Empty(const uint8_t* base, const PPCRegister& text) { return !text.u32 || !Be16(base, text.u32); }
}  // namespace

REX_EXTERN(__imp__sub_82502408);  // (a list, an object): appended

static void AddRadios(PPCContext& ctx, uint8_t* base) {
  if (!g_found || g_more) return;
  // The stations with what is there of their files. Most often done long ago; a drive waking up is given 3 s,
  // then taken as there (the music player passes over a file it cannot open), another PC as not.
  RadioList list;
  uint32_t absent = 0;
  {
    std::unique_lock<std::mutex> lock(g_found->mutex);
    const bool done = g_found->changed.wait_for(lock, std::chrono::seconds(3), [] { return g_found->done; });
    if (!g_found->read) {
      REXLOG_WARN("PGR4 radios: the list could not be read in time, none added");
      return;
    }
    if (g_found->state == pgr4::RadioFile::kDamaged)
      REXLOG_WARN("PGR4 radios: radios.json is damaged, none added");
    if (g_found->state == pgr4::RadioFile::kClosed)
      REXLOG_WARN("PGR4 radios: radios.json cannot be opened, none added");
    if (!done) REXLOG_WARN("PGR4 radios: files not all looked for yet, a drive is slow to answer");
    for (const pgr4::RadioStation& from : g_found->list.stations) {
      pgr4::RadioStation station = from;
      std::erase_if(station.tracks, [&](const pgr4::RadioTrack& t) {
        const auto it = g_found->files.find(t.id);
        const bool there = it != g_found->files.end() ? it->second == RadioPresence::kThere
                                                      : !pgr4::RadioRootFar(pgr4::RadioRoot(t.path));
        absent += !there;
        return !there;
      });
      if (!station.tracks.empty()) list.stations.push_back(std::move(station));
    }
  }
  if (list.stations.empty()) {
    if (absent) REXLOG_INFO("PGR4 radios: none added, {} files not there", absent);
    return;
  }

  const uint32_t tracks = uint32_t(list.Tracks()), radios = uint32_t(list.stations.size());
  const uint32_t texts = radios + 4 * tracks;
  // In one piece: the objects, the references to the tracks and what they point to (a number the reference
  // must have too, the object), the names of 16 letters, the texts, the more slots.
  const uint32_t bytes = tracks * (kTrackBytes + 8 + 8 + 16) + radios * (kRadioBytes + 16) + 64 +
                         texts * kTextRoom * 2 + kSlot + kMoreSlots * kSlotBytes;
  const uint32_t all = rex::system::kernel_memory()->SystemHeapAlloc(bytes);
  if (!all) {
    REXLOG_ERROR("PGR4 radios: no memory for {} bytes, none added", bytes);
    return;
  }
  std::memset(base + all, 0, bytes);
  uint32_t next = all;
  const auto take = [&next](uint32_t size) { return std::exchange(next, next + size); };
  const uint32_t more = take(kSlot + kMoreSlots * kSlotBytes);
  const auto wide = [&](const wchar_t* text) {
    const uint32_t at = take(32);
    for (uint32_t i = 0; text[i]; ++i) Put16(base, at + 2 * i, uint16_t(text[i]));
    return at;
  };
  g_all = wide(L"%s %s %s");
  g_number = wide(L"%d");
  const auto name = [&](const std::string& text) {
    const uint32_t at = take(16);
    std::memcpy(base + at, text.c_str(), std::min<size_t>(text.size(), 15));
    return at;
  };
  std::lock_guard<std::mutex> lock(g_text_mutex);
  g_texts.reserve(texts);
  const auto text = [&](const std::wstring& said, const std::wstring& instead, const std::wstring& last, size_t most) {
    g_texts.push_back({said, instead, last, take(kTextRoom * 2), most});
    return pgr4::kRadioText + uint32_t(g_texts.size()) - 1;
  };
  const auto append = [&](uint32_t to, uint32_t object) {
    ctx.r3.u64 = to;
    ctx.r4.u64 = object;
    __imp__sub_82502408(ctx, base);
  };

  const PPCContext saved = ctx;
  std::vector<rex::audio::HostSong> songs;
  uint32_t failed = 0;
  for (const pgr4::RadioStation& station : list.stations) {
    const uint32_t references = take(uint32_t(station.tracks.size()) * 8);
    uint32_t place = 0;
    for (const pgr4::RadioTrack& t : station.tracks) {
      const std::string file = fmt::format("~radio{:03}", t.id);
      const uint32_t object = take(kTrackBytes), record = take(8);
      const std::wstring stem = std::filesystem::path(t.path).stem().wstring();
      Put32(base, object, name(file));
      Put32(base, object + 4, uint32_t(t.id));
      Put32(base, object + 8, text(t.title, stem, std::to_wstring(place + 1), kMostTitle));
      Put32(base, object + 0x10, text(t.artist, {}, {}, kMostArtist));
      Put32(base, object + 0x14, text(t.album, {}, {}, kMostArtist));
      Put32(base, object + 0x18, text(t.label, {}, {}, kMostLabel));
      Put32(base, object + 0x1C, uint32_t(t.year));  // +0x20 the genre: shown nowhere
      Put16(base, record, 1);
      Put32(base, record + 4, object);
      Put32(base, references + 8 * place, record);
      Put16(base, references + 8 * place + 4, 1);
      ++place;
      if (Has(base, kTracks, uint32_t(t.id))) ++failed;  // never: another content's number
      append(kTracks, object);
      if (!Has(base, kTracks, uint32_t(t.id))) ++failed;
      songs.push_back({std::u16string(file.begin(), file.end()), t.path});
      g_track_uids[t.id] = t.uid;
    }
    const uint32_t object = take(kRadioBytes);
    Put32(base, object, name(fmt::format("~radio{}", station.id)));
    Put32(base, object + 4, uint32_t(station.id));
    Put32(base, object + 8, text(station.name, {}, fmt::format(L"RADIO {}", station.id + 1), kMostName));
    Put32(base, object + 0x14, references);  // +0x10 the content pack: 0, the disc
    Put32(base, object + 0x18, place);
    if (Has(base, kRadios, uint32_t(station.id))) ++failed;
    append(kRadios, object);
    if (!Has(base, kRadios, uint32_t(station.id))) ++failed;
    g_radio_uids[station.id] = station.uid;
  }
  ctx = saved;
  rex::audio::SetHostSongs(std::move(songs));
  ReadSeen();
  g_more = more;
  REXLOG_INFO("PGR4 radios: {} of the player's added with {} tracks ({} files not there): {} radios and {} tracks "
              "in the game's lists, {} bytes{}", radios, tracks, absent, Be32(base, kRadios + 20),
              Be32(base, kTracks + 20), next - all,
              failed || next > all + bytes ? fmt::format(", FAULT: {} clashes, {} bytes made", failed, bytes) : "");
}

void Pgr4StartRadios(rex::Runtime* runtime) {
  if (!runtime || !REXCVAR_GET(pgr4_custom_radios)) return;
  g_seen_path = runtime->user_data_root() / L"radios_seen.json";
  g_found = std::make_shared<Found>();
  // Its own thread, never waited for longer than AddRadios does.
  std::thread([found = g_found] {
    RadioList list;
    const pgr4::RadioFile state = pgr4::ReadRadios(pgr4::RadioListPath(), list);
    {
      std::lock_guard<std::mutex> lock(found->mutex);
      found->list = list;
      found->state = state;
      found->read = true;
    }
    pgr4::RadioLook look;
    for (const bool other_pc : {false, true})  // this PC's drives first
      for (const pgr4::RadioStation& station : list.stations)
        for (const pgr4::RadioTrack& t : station.tracks) {
          if (pgr4::RadioRootFar(pgr4::RadioRoot(t.path)) != other_pc) continue;
          const RadioPresence at = look.At(t);
          std::lock_guard<std::mutex> lock(found->mutex);
          found->files[t.id] = at;
        }
    std::lock_guard<std::mutex> lock(found->mutex);
    found->done = true;
    found->changed.notify_all();
  }).detach();
}

bool Pgr4RadiosHasText(uint32_t id) {
  return id >= pgr4::kRadioText && id - pgr4::kRadioText < g_texts.size();
}
uint32_t Pgr4RadiosText(uint8_t* base, uint32_t id) {
  std::lock_guard<std::mutex> lock(g_text_mutex);
  ReadLetters(base);
  Text& text = g_texts[id - pgr4::kRadioText];
  if (!std::exchange(text.made, true)) {
    std::wstring shown = Shown(text.said, text.most);
    if (shown.empty()) shown = Shown(text.instead, text.most);
    if (shown.empty()) shown = text.last;
    for (size_t i = 0; i <= shown.size(); ++i)
      Put16(base, text.guest + 2 * uint32_t(i), i < shown.size() ? uint16_t(shown[i]) : 0);
  }
  return text.guest;
}

REX_EXTERN(__imp__sub_82641C70);
REX_HOOK_RAW(sub_82641C70) {
  __imp__sub_82641C70(ctx, base);
  AddRadios(ctx, base);
}

// ---- more than 10 radios on -----------------------------------------------------------------------------------
// A slot's offset (its number x 1608) in the game's music object, before the object is added (5 places): from
// the 11th on, the same slot in ours. Its number can be that of any radio, on or not (sub_8269D788 draws it
// among them all): a slot not in use is empty, as in the game's.
void Pgr4MusicSlotHook(PPCRegister& offset, PPCRegister& music) {
  const uint32_t past = offset.u32 - kSlots * kSlotBytes;
  if (g_more && past < kMoreSlots * kSlotBytes) offset.u64 = g_more - music.u32 + past;
}
// sub_8269DFD0(music, a radio's number): the slot music +0x82C filled. It reads nothing else of the object but
// the folder's number (+0x874): given ours, with its own count.
REX_EXTERN(__imp__sub_8269DFD0);
REX_HOOK_RAW(sub_8269DFD0) {
  const uint32_t music = ctx.r3.u32, slot = Be32(base, music + kOn);
  if (slot >= kSlots && g_more) {
    Put32(base, g_more + kOn, slot - kSlots);
    base[g_more + kFolder] = base[music + kFolder];
    ctx.r3.u64 = g_more;
  }
  __imp__sub_8269DFD0(ctx, base);
}
// sub_8269CC40(music): the slots emptied; then ours, the same way.
REX_EXTERN(__imp__sub_8269CC40);
REX_EXTERN(__imp__sub_8272F238);  // a playlist deleted
REX_EXTERN(__imp__sub_8230BCE0);  // memory freed
REX_HOOK_RAW(sub_8269CC40) {
  __imp__sub_8269CC40(ctx, base);
  if (!g_more) return;
  for (uint32_t i = 0; i < kMoreSlots; ++i) {
    const uint32_t slot = g_more + i * kSlotBytes;
    const uint32_t playlist = Be32(base, slot + kSlot);
    if (!playlist) continue;
    ctx.r3.u64 = playlist;
    __imp__sub_8272F238(ctx, base);
    Put32(base, slot + kSlot, 0);
    for (uint32_t s = 0; s < uint32_t(pgr4::kMostInStation); ++s) {
      ctx.r3.u64 = Be32(base, slot + kSlotPaths + 4 * s);
      __imp__sub_8230BCE0(ctx, base);
      Put32(base, slot + kSlotPaths + 4 * s, 0);
    }
    Put32(base, slot + kSlotSongs, 0);
  }
}
// sub_8269E9B8(music): the slots filled again with the radios on (the save read, or the menu left).
REX_EXTERN(__imp__sub_8269E9B8);
REX_HOOK_RAW(sub_8269E9B8) {
  const uint32_t music = ctx.r3.u32, profile = Be32(base, kProfileInUse);
  if (g_more && profile <= 16) SettleFlags(base, kProfiles + profile * kProfileBytes);
  __imp__sub_8269E9B8(ctx, base);
  if (!g_more) return;
  std::string songs;
  const uint32_t on = Be32(base, music + kOn);
  for (uint32_t i = 0; i < std::min(on, kSlots + kMoreSlots); ++i)
    songs += fmt::format(" {}", Be32(base, (i < kSlots ? music + i * kSlotBytes
                                                       : g_more + (i - kSlots) * kSlotBytes) + kSlotSongs));
  REXLOG_INFO("PGR4 radios: {} on of {}, songs:{}", on, Be32(base, kRadios + 20), songs);
}

// ---- the player's choices ---------------------------------------------------------------------------------------
// The music's frame. Not a song of the current radio can be played any more (its disk taken out while playing):
// the game's own way on to the next radio, all of its songs passed over (sub_8269DE10 itself, next frame); no
// more than once each when none of the radios on can.
REX_EXTERN(__imp__sub_8269DE10);
REX_HOOK_RAW(sub_8269DE10) {
  const uint32_t music = ctx.r3.u32;
  __imp__sub_8269DE10(ctx, base);
  static uint32_t before = 0;
  const uint32_t failed = g_more ? rex::audio::HostListsFailed() : 0;
  if (failed == std::exchange(before, failed) || !failed || base[music + 0x4834]) return;  // listening in the menu
  const uint32_t on = Be32(base, music + kOn), slot = Be32(base, music + 0x860);
  const bool next = failed < on && slot < on;
  REXLOG_WARN("PGR4 radios: no song of the radio in place {} can be played, {}", slot,
              next ? "on to the next" : "nor of the others on");
  if (next) Put32(base, music + 0x483C, Be32(base, music + slot * kSlotBytes + kSlotSongs));
}

REX_EXTERN(__imp__sub_825E3E28);
REX_HOOK_RAW(sub_825E3E28) {  // TogglePlayList(number)
  Toggled(ctx, base, __imp__sub_825E3E28, kRadioFlags, pgr4::kFirstRadio, pgr4::kRadioEnd, g_radio_uids,
          g_seen.radios, "radio");
}
REX_EXTERN(__imp__sub_825E3ED8);
REX_HOOK_RAW(sub_825E3ED8) {  // ToggleTrack(number)
  Toggled(ctx, base, __imp__sub_825E3ED8, kTrackFlags, pgr4::kFirstTrack, pgr4::kTrackEnd, g_track_uids,
          g_seen.tracks, "track");
}

// ---- lines with something missing, for our tracks only ----------------------------------------------------------
// The menu's second line, "%s - %s" (sub_825B21F8, 0x825B3330: r5 the format, r6 the artist, r7 the album, r25
// "%s", r31 the track): the one there is.
void Pgr4TrackArtistHook(PPCRegister& format, PPCRegister& artist, PPCRegister& album, PPCRegister& single,
                         PPCRegister& track) {
  if (track.u32 < uint32_t(pgr4::kFirstTrack) || !g_more) return;
  const uint8_t* base = rex::system::kernel_memory()->virtual_membase();
  const bool no_artist = Empty(base, artist);
  if (!no_artist && !Empty(base, album)) return;
  format.u64 = single.u64;
  if (no_artist) artist.u64 = album.u64;
}
// Its third, "%s %d" (0x825B33A0: r6 the label, r7 the year).
void Pgr4TrackLabelHook(PPCRegister& format, PPCRegister& label, PPCRegister& year, PPCRegister& single,
                        PPCRegister& track) {
  if (track.u32 < uint32_t(pgr4::kFirstTrack) || !g_more) return;
  const uint8_t* base = rex::system::kernel_memory()->virtual_membase();
  if (!year.u32) {
    format.u64 = single.u64;
  } else if (Empty(base, label)) {
    format.u64 = g_number;
    label.u64 = year.u64;
  }
}
// A race's banner, "%s %s %s %s %s" (sub_8261B090, 0x8261B6B4: r6 the artist, r7 and r9 the game's "-", r8 the
// title, r10 the album; the track at the banner's +0x1724).
void Pgr4SongBannerHook(PPCRegister& format, PPCRegister& artist, PPCRegister& dash, PPCRegister& title,
                        PPCRegister& album, PPCRegister& banner) {
  const uint8_t* base = rex::system::kernel_memory()->virtual_membase();
  if (!g_more || Be32(base, banner.u32 + 0x1724) < uint32_t(pgr4::kFirstTrack)) return;
  const bool no_artist = Empty(base, artist), no_album = Empty(base, album);
  if (!no_artist && !no_album) return;
  if (no_artist && no_album) {
    format.u64 = 0x8200431C;  // the game's L"%s"
    artist.u64 = title.u64;
    return;
  }
  format.u64 = g_all;
  if (!no_artist) return;  // artist - title
  artist.u64 = title.u64;  // title - album
  title.u64 = album.u64;
}
