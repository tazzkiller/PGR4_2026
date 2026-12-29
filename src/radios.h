// Local change (28/12/2026, Tazz: « dans le launcher un menu Mes Radios qui permet de créer une station et
// d'ajouter ses fichiers […] puis en jeu ça ajoute une nouvelle radio »): the player's own radios. Their
// list, radios.json beside the executables: written by PGR4Launcher alone, read by both. The music is not
// copied (Tazz: « il doive pas être copié mais lu de leur chemin original »): a track is its file's path and
// what the file says of itself. Limits: the game's own (docs/plan_mes_radios.md): 32 radios and 256 tracks in
// a save's flags, 8 radios (0 to 7) and 66 numbers of tracks (0 to 65) taken, 40 tracks in a radio.
#pragma once

#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include <nlohmann/json.hpp>

namespace pgr4 {

constexpr int kFirstRadio = 8, kRadioEnd = 32;    // the numbers of ours
constexpr int kFirstTrack = 66, kTrackEnd = 256;
constexpr int kMostStations = kRadioEnd - kFirstRadio, kMostTracks = kTrackEnd - kFirstTrack;
constexpr size_t kMostInStation = 40;
constexpr size_t kStationName = 34;  // letters, the longest of the game's radios

struct RadioTrack {
  int id = 0;
  std::string uid;  // another one for each track added: a number is given again, this never is
  std::wstring path;
  uint32_t volume = 0;  // the drive's serial number, 0 unknown
  std::string mount;    // under Proton, the place of its disk (RadioMounts), empty unknown
  uint64_t bytes = 0;
  int64_t time = 0;  // last write
  std::wstring title, artist, album, label;  // the file's own, empty without
  int year = 0, seconds = 0;
};
struct RadioStation {
  int id = 0;
  std::string uid;
  std::wstring name;
  std::vector<RadioTrack> tracks;
};
struct RadioList {
  std::vector<RadioStation> stations;
  int next_radio = kFirstRadio, next_track = kFirstTrack;  // the numbers given out next
  size_t Tracks() const {
    size_t n = 0;
    for (const RadioStation& s : stations) n += s.tracks.size();
    return n;
  }
};
enum class RadioFile { kRead, kNone, kDamaged, kClosed };  // the last: there, not opened (held by another program)

// Unpaired surrogates (possible in a Windows file name): not text, empty.
inline std::string RadioUtf8(std::wstring_view w) {
  if (w.empty()) return {};
  const int n = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, w.data(), int(w.size()), nullptr, 0,
                                    nullptr, nullptr);
  std::string s(size_t(std::max(n, 0)), '\0');
  if (n > 0)
    WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, w.data(), int(w.size()), s.data(), n, nullptr, nullptr);
  return s;
}
// A tag's text: UTF-8, else the PC's own code page (WAV's, old MP3's).
inline std::wstring RadioWide(std::string_view s) {
  if (s.empty()) return {};
  for (const auto& [page, flags] : {std::pair<UINT, DWORD>{CP_UTF8, MB_ERR_INVALID_CHARS}, {CP_ACP, 0}}) {
    const int n = MultiByteToWideChar(page, flags, s.data(), int(s.size()), nullptr, 0);
    if (n <= 0) continue;
    std::wstring w(size_t(n), L'\0');
    MultiByteToWideChar(page, flags, s.data(), int(s.size()), w.data(), n);
    return w;
  }
  return {};
}

inline std::filesystem::path RadioListPath() {
  std::wstring exe(32768, L'\0');
  exe.resize(GetModuleFileNameW(nullptr, exe.data(), DWORD(exe.size())));
  return std::filesystem::path(exe).parent_path() / L"radios.json";
}

inline RadioFile ReadRadios(const std::filesystem::path& file, RadioList& list) {
  list = {};
  std::ifstream in(file, std::ios::binary);
  if (!in) {
    std::error_code ec;
    return std::filesystem::exists(file, ec) ? RadioFile::kClosed : RadioFile::kNone;
  }
  const std::string text((std::istreambuf_iterator<char>(in)), {});
  try {
    const nlohmann::json all = nlohmann::json::parse(text);
    std::set<int> radios, tracks;
    std::set<std::string> uids;
    for (const auto& s : all.at("stations")) {
      RadioStation station;
      station.id = s.at("id").get<int>();
      station.uid = s.at("uid").get<std::string>();
      station.name = RadioWide(s.at("name").get<std::string>());
      if (station.id < kFirstRadio || station.id >= kRadioEnd || !radios.insert(station.id).second ||
          !uids.insert(station.uid).second)
        return list = {}, RadioFile::kDamaged;
      for (const auto& t : s.at("tracks")) {
        RadioTrack track;
        track.id = t.at("id").get<int>();
        track.uid = t.at("uid").get<std::string>();
        track.path = RadioWide(t.at("path").get<std::string>());
        track.volume = t.value("volume", 0u);
        track.mount = t.value("mount", "");
        track.bytes = t.value("bytes", uint64_t(0));
        track.time = t.value("time", int64_t(0));
        track.title = RadioWide(t.value("title", ""));
        track.artist = RadioWide(t.value("artist", ""));
        track.album = RadioWide(t.value("album", ""));
        track.label = RadioWide(t.value("label", ""));
        track.year = std::clamp(t.value("year", 0), 0, 9999);
        track.seconds = std::clamp(t.value("seconds", 0), 0, 359999);
        if (track.id < kFirstTrack || track.id >= kTrackEnd || !tracks.insert(track.id).second ||
            !uids.insert(track.uid).second || track.path.empty() ||
            station.tracks.size() >= kMostInStation)
          return list = {}, RadioFile::kDamaged;
        station.tracks.push_back(std::move(track));
      }
      list.stations.push_back(std::move(station));
    }
    list.next_radio = std::clamp(all.value("next_radio", kFirstRadio), kFirstRadio, kRadioEnd - 1);
    list.next_track = std::clamp(all.value("next_track", kFirstTrack), kFirstTrack, kTrackEnd - 1);
    return RadioFile::kRead;
  } catch (const nlohmann::json::exception&) {
    list = {};
    return RadioFile::kDamaged;
  }
}

// Written whole beside it, then put in its place: a PC that stops meanwhile keeps the one before.
inline bool WriteRadios(const std::filesystem::path& file, const RadioList& list) {
  nlohmann::ordered_json all;
  all["next_radio"] = list.next_radio;
  all["next_track"] = list.next_track;
  all["stations"] = nlohmann::ordered_json::array();
  for (const RadioStation& s : list.stations) {
    nlohmann::ordered_json station;
    station["id"] = s.id;
    station["uid"] = s.uid;
    station["name"] = RadioUtf8(s.name);
    station["tracks"] = nlohmann::ordered_json::array();
    for (const RadioTrack& t : s.tracks) {
      nlohmann::ordered_json track;
      track["id"] = t.id;
      track["uid"] = t.uid;
      track["path"] = RadioUtf8(t.path);
      track["volume"] = t.volume;
      if (!t.mount.empty()) track["mount"] = t.mount;
      track["bytes"] = t.bytes;
      track["time"] = t.time;
      track["title"] = RadioUtf8(t.title);
      track["artist"] = RadioUtf8(t.artist);
      track["album"] = RadioUtf8(t.album);
      track["label"] = RadioUtf8(t.label);
      track["year"] = t.year;
      track["seconds"] = t.seconds;
      station["tracks"].push_back(std::move(track));
    }
    all["stations"].push_back(std::move(station));
  }
  std::filesystem::path fresh = file;
  fresh += L".new";
  {
    std::ofstream out(fresh, std::ios::binary | std::ios::trunc);
    out << all.dump(1) << '\n';
    out.flush();
    if (!out) return false;
  }
  return MoveFileExW(fresh.c_str(), file.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
}

// A number never given yet first, then the one given back the longest ago: the save's flag of a track taken
// away is not the next one's at once. 0: none left.
inline int GiveNumber(int& next, int first, int end, const std::set<int>& taken) {
  for (int i = 0; i < end - first; ++i) {
    const int id = first + (next - first + i) % (end - first);
    if (taken.count(id)) continue;
    next = id + 1 < end ? id + 1 : first;
    return id;
  }
  return 0;
}
inline int NewRadioNumber(RadioList& list) {
  std::set<int> taken;
  for (const RadioStation& s : list.stations) taken.insert(s.id);
  return GiveNumber(list.next_radio, kFirstRadio, kRadioEnd, taken);
}
inline int NewTrackNumber(RadioList& list) {
  std::set<int> taken;
  for (const RadioStation& s : list.stations)
    for (const RadioTrack& t : s.tracks) taken.insert(t.id);
  return GiveNumber(list.next_track, kFirstTrack, kTrackEnd, taken);
}
inline std::string NewRadioUid() {
  static uint64_t last = 0;
  FILETIME now;
  GetSystemTimePreciseAsFileTime(&now);
  last = std::max(last + 1, uint64_t(now.dwHighDateTime) << 32 | now.dwLowDateTime);
  char text[17];
  std::snprintf(text, sizeof(text), "%016llx", static_cast<unsigned long long>(last));
  return text;
}

// Where a path is: "D:\" or "\\server\share\".
inline std::wstring RadioRoot(const std::wstring& path) {
  std::wstring root = std::filesystem::path(path).root_path().wstring();
  if (path.size() > 2 && path[0] == L'\\' && path[1] == L'\\') {
    const size_t server = path.find(L'\\', 2);
    if (server == std::wstring::npos) return root;
    const size_t share = path.find(L'\\', server + 1);
    root = path.substr(0, share) + L"\\";
  }
  return root;
}
// Windows' prefix for a path longer than its old limit.
inline std::wstring RadioLongPath(const std::wstring& path) {
  if (path.size() < MAX_PATH - 12 || path.rfind(L"\\\\?\\", 0) == 0) return path;
  return path.rfind(L"\\\\", 0) == 0 ? L"\\\\?\\UNC" + path.substr(1) : L"\\\\?\\" + path;
}

// Another PC's folder: asking it may take long when that PC is not there.
inline bool RadioRootFar(const std::wstring& root) {
  return root.rfind(L"\\\\", 0) == 0 || GetDriveTypeW(root.c_str()) == DRIVE_REMOTE;
}

// Under Proton (Steam Deck) every disk is a folder of the same letter, Z:, a memory card too
// (/run/media/deck/its name): the letter always answers, whether the card is in or not. What tells is the
// system's own list of what is mounted (/proc/self/mounts).
class RadioMounts {
 public:
  RadioMounts() {
    const HMODULE ntdll = GetModuleHandleW(L"ntdll.dll");
    proton_ = ntdll && GetProcAddress(ntdll, "wine_get_version");
    if (!proton_) return;
    for (const wchar_t* path : {L"\\\\?\\unix\\proc\\self\\mounts", L"Z:\\proc\\self\\mounts"}) {
      const HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                                      OPEN_EXISTING, 0, nullptr);
      if (file == INVALID_HANDLE_VALUE) continue;
      std::string all;
      char part[4096];
      for (DWORD got = 0; ReadFile(file, part, sizeof(part), &got, nullptr) && got;) all.append(part, got);
      CloseHandle(file);
      Read(all);
      if (!mounts_.empty()) return;
    }
  }
  RadioMounts(bool proton, std::string_view mounts) : proton_(proton) { Read(mounts); }

  bool proton() const { return proton_; }
  bool Has(const std::string& mount) const { return !mount.empty() && mounts_.count(mount) != 0; }
  // Where the disk of a file is mounted. Empty when it cannot be known: in the folders for what is plugged in,
  // with nothing mounted there of its own.
  std::string Of(const std::string& file) const {
    std::string found;
    for (const std::string& mount : mounts_)
      if (mount.size() > found.size() && Under(file, mount)) found = mount;
    for (const char* plugged : {"/run/media", "/media", "/mnt"})
      if (Under(file, plugged) && (found == plugged || !Under(found, plugged))) return {};
    return found;
  }
  std::string OfWindowsPath(const std::wstring& path) const {
    using UnixName = char*(__cdecl*)(const wchar_t*);
    const auto name = proton_ ? reinterpret_cast<UnixName>(reinterpret_cast<void*>(GetProcAddress(
                                    GetModuleHandleW(L"kernel32.dll"), "wine_get_unix_file_name")))
                              : nullptr;
    char* const at = name ? name(path.c_str()) : nullptr;
    if (!at) return {};
    const std::string file = at;
    HeapFree(GetProcessHeap(), 0, at);
    // Through the folder of the letters (…/dosdevices/z:/…) when it does not follow the link itself.
    const size_t letter = file.find("/dosdevices/z:/");
    return Of(letter == std::string::npos ? file : file.substr(letter + 14));
  }

 private:
  static bool Under(const std::string& file, const std::string& folder) {
    if (folder == "/") return !file.empty() && file[0] == '/';
    return file.compare(0, folder.size(), folder) == 0 &&
           (file.size() == folder.size() || file[folder.size()] == '/');
  }
  // A line each: what, where, how…; a space in a name is "\040".
  void Read(std::string_view all) {
    while (!all.empty()) {
      const size_t end = std::min(all.find('\n'), all.size());
      const std::string_view line = all.substr(0, end);
      all.remove_prefix(std::min(end + 1, all.size()));
      const size_t from = line.find(' '), to = from == line.npos ? from : line.find(' ', from + 1);
      if (to == line.npos) continue;
      std::string where;
      for (size_t i = from + 1; i < to; ++i) {
        const auto digit = [&](size_t at) { return at < to && line[at] >= '0' && line[at] <= '7'; };
        if (line[i] == '\\' && digit(i + 1) && digit(i + 2) && digit(i + 3)) {
          where += char((line[i + 1] - '0') << 6 | (line[i + 2] - '0') << 3 | (line[i + 3] - '0'));
          i += 3;
        } else {
          where += line[i];
        }
      }
      if (!where.empty() && where[0] == '/') mounts_.insert(where);
    }
  }
  bool proton_ = false;
  std::set<std::string> mounts_;
};

// A track's file. kGone: its disk is here, known for the same, and the file is not on it any more (Tazz: « si des
// fichiers ont disparu ils doivent disparaître de la radio »). kAway: the disk, or the other PC, is not here,
// another one has its letter, or nothing tells: it may come back.
enum class RadioPresence { kThere, kGone, kAway };
class RadioLook {  // one drive asked once
 public:
  RadioLook() = default;
  explicit RadioLook(RadioMounts mounts) : mounts_(std::move(mounts)) {}

  RadioPresence At(const RadioTrack& track, uint64_t* bytes = nullptr, int64_t* time = nullptr) {
    const Drive& drive = DriveOf(track.path);
    const bool proton = mounts_.proton();
    if (!drive.there || (!proton && track.volume && drive.serial && drive.serial != track.volume))
      return RadioPresence::kAway;
    WIN32_FILE_ATTRIBUTE_DATA data = {};
    if (GetFileAttributesExW(RadioLongPath(track.path).c_str(), GetFileExInfoStandard, &data)) {
      if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) return RadioPresence::kGone;
      if (bytes) *bytes = uint64_t(data.nFileSizeHigh) << 32 | data.nFileSizeLow;
      if (time)
        *time = int64_t(uint64_t(data.ftLastWriteTime.dwHighDateTime) << 32 | data.ftLastWriteTime.dwLowDateTime);
      return RadioPresence::kThere;
    }
    const DWORD error = GetLastError();
    const bool same = proton ? mounts_.Has(track.mount) : track.volume && drive.serial == track.volume;
    return same && (error == ERROR_FILE_NOT_FOUND || error == ERROR_PATH_NOT_FOUND) ? RadioPresence::kGone
                                                                                    : RadioPresence::kAway;
  }
  // The disk a track being added is on.
  void Place(RadioTrack& track) {
    track.volume = mounts_.proton() ? 0 : DriveOf(track.path).serial;
    track.mount = mounts_.OfWindowsPath(track.path);
  }

 private:
  struct Drive {
    bool there = false;
    uint32_t serial = 0;
  };
  const Drive& DriveOf(const std::wstring& path) {
    const std::wstring root = RadioRoot(path);
    const auto [it, fresh] = drives_.try_emplace(root);
    if (fresh) {
      DWORD before = 0;
      SetThreadErrorMode(SEM_FAILCRITICALERRORS, &before);  // no window about an empty card reader
      DWORD serial = 0;
      it->second.there = GetVolumeInformationW(root.c_str(), nullptr, 0, &serial, nullptr, nullptr, nullptr, 0) ||
                         GetFileAttributesW(root.c_str()) != INVALID_FILE_ATTRIBUTES;
      it->second.serial = serial;
      SetThreadErrorMode(before, nullptr);
    }
    return it->second;
  }
  RadioMounts mounts_;
  std::map<std::wstring, Drive> drives_;
};

}  // namespace pgr4
