// Local change (28/12/2026, Tazz: « pour textures HD il faut vérifier que le pack est présent et le
// signaler s'il n'est pas là », « en jeu l'option ne doit pas apparaître quand le pack n'est pas
// présent »): whether the HD textures' pack is there, one check for the launcher's OPTIONS page and the
// game's GRAPHICS page. Opened as the renderer does (pgr4-native textures.cpp Hd): "PGR4HDP1", the entry
// count, 0, then the entries; and whole: every entry within the file (tools/hd_pack.py writes the index
// first, so a pack half copied has a good one). The loose files of textures_hd\ are not it: two come
// with the game.
#pragma once

#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <vector>

namespace pgr4 {

struct HdPack {
  const char* state = "missing";  // "there", or what is wrong
  uint32_t entries = 0;
  uint64_t bytes = 0;
  bool there = false;
};

inline HdPack FindHdPack(const std::filesystem::path& path) {
  HdPack pack;
  std::ifstream in(path, std::ios::binary);
  if (!in) return pack;
  std::error_code ec;
  pack.bytes = uint64_t(std::filesystem::file_size(path, ec));
  if (ec) {
    pack.bytes = 0;
    return pack;
  }
  char magic[8] = {};
  uint32_t head[2] = {};
  in.read(magic, sizeof(magic));
  in.read(reinterpret_cast<char*>(head), sizeof(head));
  if (!in || std::memcmp(magic, "PGR4HDP1", 8) != 0) {
    pack.state = "not a pack";
    return pack;
  }
  struct Entry {
    uint64_t hash, offset;
    uint32_t packed, whole, kind, algorithm;
  };
  static_assert(sizeof(Entry) == 32);
  pack.entries = head[0];
  pack.state = "not whole";
  if (pack.entries == 0 || pack.entries > pack.bytes / sizeof(Entry)) return pack;
  std::vector<Entry> entries(pack.entries);
  in.read(reinterpret_cast<char*>(entries.data()),
          std::streamsize(entries.size() * sizeof(Entry)));
  if (!in) return pack;
  for (const Entry& e : entries)
    if (e.offset > pack.bytes || e.packed > pack.bytes - e.offset) return pack;
  pack.state = "there";
  pack.there = true;
  return pack;
}

}  // namespace pgr4
