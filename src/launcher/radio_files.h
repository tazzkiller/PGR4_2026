// Local change (28/12/2026): the files of the launcher's MY RADIOS page, asked on a thread, never the window's:
// a sleeping drive or another PC's folder may take its time. Which songs are still there (Tazz: « il faut que le
// launcher vérifie que les fichiers sont bien dispo, si des fichiers ont disparu ils doivent disparaître de la
// radio »), and what the ones being added say of themselves, by the game's own reader (rex/audio/song_file.h):
// what is taken here is what the game can play. Everything used here is Wine's too (Proton, Steam Deck).
#pragma once

#include <rex/audio/song_file.h>

#include <algorithm>
#include <atomic>
#include <functional>
#include <memory>
#include <mutex>
#include <set>
#include <string>
#include <vector>

#include "../radios.h"

namespace pgr4 {

// The kinds asked for in the dialog and taken from a folder. A file chosen by itself may have any name.
constexpr const wchar_t* kSongKinds[] = {L".mp3", L".wma",  L".m4a", L".aac", L".flac", L".ogg",
                                         L".oga", L".opus", L".wav", L".aif", L".aiff", L".aifc"};

inline std::wstring RadioFolded(std::wstring text) {
  CharLowerBuffW(text.data(), DWORD(text.size()));
  return text;
}
inline bool SongKind(const std::wstring& name) {
  const std::wstring kind = RadioFolded(std::filesystem::path(name).extension().wstring());
  return std::find(std::begin(kSongKinds), std::end(kSongKinds), kind) != std::end(kSongKinds);
}

// Paths in the order the Explorer shows them: "2" before "10", a folder's songs together.
inline bool SongBefore(const std::wstring& a, const std::wstring& b) {
  const auto digit = [](wchar_t c) { return c >= L'0' && c <= L'9'; };
  const auto weight = [](wchar_t c) { return c == L'\\' || c == L'/' ? wchar_t(1) : c; };
  const std::wstring x = RadioFolded(a), y = RadioFolded(b);
  size_t i = 0, k = 0;
  while (i < x.size() && k < y.size()) {
    if (digit(x[i]) && digit(y[k])) {
      while (i < x.size() && x[i] == L'0') ++i;
      while (k < y.size() && y[k] == L'0') ++k;
      size_t n = 0, m = 0;
      while (i + n < x.size() && digit(x[i + n])) ++n;
      while (k + m < y.size() && digit(y[k + m])) ++m;
      if (n != m) return n < m;
      if (const int order = x.compare(i, n, y, k, m)) return order < 0;
      i += n;
      k += m;
    } else {
      if (x[i] != y[k]) return weight(x[i]) < weight(y[k]);
      ++i;
      ++k;
    }
  }
  if (x.size() - i != y.size() - k) return x.size() - i < y.size() - k;
  return a < b;
}

// A tag's text on one line, its ends trimmed; 256 letters at most (some files hold whole pages there).
inline std::wstring SongText(const std::string& tag) {
  std::wstring out;
  for (const wchar_t c : RadioWide(tag)) {
    if (c <= L' ' || (c >= 0x7F && c <= 0xA0) || c == 0x2028 || c == 0x2029) {
      if (!out.empty() && out.back() != L' ') out += L' ';
    } else {
      out += c;
    }
    if (out.size() > 256) break;
  }
  if (out.size() > 256) out.resize(out[255] >= 0xD800 && out[255] < 0xDC00 ? 255 : 256);
  while (!out.empty() && out.back() == L' ') out.pop_back();
  return out;
}
// "2004", "2004-05-01", "01/05/2004": the first four digits together.
inline int SongYear(const std::string& date) {
  for (size_t i = 0, n = 0; i < date.size(); ++i) {
    n = date[i] >= '0' && date[i] <= '9' ? n + 1 : 0;
    if (n == 4 && (i + 1 == date.size() || date[i + 1] < '0' || date[i + 1] > '9'))
      return std::stoi(date.substr(i - 3, 4));
  }
  return 0;
}

using SongError = rex::audio::SongFile::Error;

// What a song says of itself, into the track. Not kNone: the game cannot play it, the track is untouched.
inline SongError ReadSong(RadioTrack& track, std::function<bool()> stopped) {
  rex::audio::SongFile song;
  if (const SongError error = song.Open(track.path, std::move(stopped)); error != SongError::kNone) return error;
  if (!song.Decodes()) return SongError::kNotMusic;
  track.title = SongText(song.Tag({"title"}));
  track.artist = SongText(song.Tag({"artist", "album_artist"}));
  track.album = SongText(song.Tag({"album"}));
  track.label = SongText(song.Tag({"publisher", "label", "organization"}));
  track.year = SongYear(song.Tag({"date", "year"}));
  track.seconds = song.Seconds();
  return SongError::kNone;
}

// Which songs of the list are still there, and what the changed files say now. This PC's own drives first, then the
// network's.
struct RadioCheck {
  struct Found {
    std::string uid;
    RadioPresence presence = RadioPresence::kThere;
    bool read_again = false;
    RadioTrack now;  // read again: its new information
  };
  std::vector<RadioTrack> songs;  // asked
  std::atomic<bool> stop{false};
  std::mutex mutex;
  std::vector<Found> found;  // not taken by the window yet
  bool near_done = false, done = false;

  void Run() {
    const auto others = std::stable_partition(songs.begin(), songs.end(), [](const RadioTrack& t) {
      return !RadioRootFar(RadioRoot(t.path));
    });
    RadioLook look;
    const auto ask = [&](auto from, auto to) {
      std::vector<RadioTrack> changed;
      for (auto t = from; t != to && !stop; ++t) {
        RadioTrack now = *t;
        const RadioPresence presence = look.At(*t, &now.bytes, &now.time);
        if (presence == RadioPresence::kThere && (now.bytes != t->bytes || now.time != t->time))
          changed.push_back(std::move(now));
        std::lock_guard lock(mutex);
        found.push_back({t->uid, presence, false, {}});
      }
      for (RadioTrack& t : changed) {
        // Another file in its place that the game cannot play, or one still being written: as before, asked again
        // the next time.
        if (stop || ReadSong(t, [this] { return stop.load(); }) != SongError::kNone) continue;
        std::lock_guard lock(mutex);
        const std::string uid = t.uid;
        found.push_back({uid, RadioPresence::kThere, true, std::move(t)});
      }
    };
    ask(songs.begin(), others);
    {
      std::lock_guard lock(mutex);
      near_done = true;
    }
    ask(others, songs.end());
    std::lock_guard lock(mutex);
    done = true;
  }
};

// Songs being added to a station: files, or a folder with all that is in it.
struct RadioAdding {
  std::string station;              // its uid
  std::vector<std::wstring> files;  // chosen
  std::wstring folder;              // or this
  std::set<std::wstring> had;       // the station's paths (RadioFolded)
  int room = 0;                     // how many more fit
  std::atomic<bool> stop{false};
  std::atomic<int> read{0}, total{0};
  std::atomic<bool> done{false};
  // The answer, once done.
  std::vector<RadioTrack> songs;
  int left = 0, locked = 0, not_music = 0, twice = 0;  // no room for them, protected…

  void Run() {
    if (!folder.empty()) Walk(folder, 0);
    std::sort(files.begin(), files.end(), SongBefore);
    total = int(files.size());
    RadioLook look;
    for (const std::wstring& path : files) {
      if (stop) break;
      if (!had.insert(RadioFolded(path)).second) {
        ++twice;
      } else if (int(songs.size()) >= room) {
        ++left;
      } else {
        RadioTrack t;
        t.path = path;
        // A name that is not text (half a sign) cannot be written in the list.
        const SongError error =
            RadioUtf8(path).empty() ? SongError::kMissing : ReadSong(t, [this] { return stop.load(); });
        if (error == SongError::kNone && look.At(t, &t.bytes, &t.time) == RadioPresence::kThere) {
          look.Place(t);
          songs.push_back(std::move(t));
        } else {
          ++(error == SongError::kProtected ? locked : not_music);
        }
      }
      ++read;
    }
    done = true;
  }

 private:
  void Walk(const std::wstring& in, int depth) {
    const std::wstring at = in.back() == L'\\' ? in : in + L"\\";
    WIN32_FIND_DATAW data;
    const HANDLE find = FindFirstFileW(RadioLongPath(at + L"*").c_str(), &data);
    if (find == INVALID_HANDLE_VALUE) return;
    std::vector<std::wstring> folders;
    do {
      const std::wstring name = data.cFileName;
      if (name == L"." || name == L"..") continue;
      if (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
        // Not through links to other folders, which may lead back here.
        if (!(data.dwFileAttributes & (FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_SYSTEM)))
          folders.push_back(at + name);
      } else if (SongKind(name) && name.rfind(L"._", 0) != 0) {  // macOS' companions of a copied file
        files.push_back(at + name);
        total = int(files.size());
      }
    } while (!stop && FindNextFileW(find, &data));
    FindClose(find);
    for (const std::wstring& next : folders)
      if (!stop && depth < 16) Walk(next, depth + 1);
  }
};

}  // namespace pgr4
