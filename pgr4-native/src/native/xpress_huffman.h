// The HD pack's entries unpacked by the game itself (local addition, pgr4 project, 28/12/2026).
//
// Until now Windows did it (Cabinet.dll's CreateDecompressor and Decompress). Proton has neither (its
// Cabinet.dll stops at export 24; they are 40 and 43): the game ended at the first entry read, on a
// Steam Deck, and only with the pack.
//
// The data: [MS-XCA] "Xpress Compression Algorithm", 2.2 "LZ77+Huffman Decompression Algorithm
// Details". Around it, what Compress writes in its buffer mode, read in the 8 533 entries of the
// pack: a header of 24 bytes (0xC0E5510A, the header's size (u16), its check (u8:
// the low byte of the header's CRC-32 with that byte 0, from 0 and not inverted), the algorithm (u8),
// the size unpacked (u64), a block's (u64)), then each block's packed size (u32) and data; a block of
// its unpacked size is stored as it is.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>

namespace pgr4::xpress {

constexpr uint32_t kMagic = 0xC0E5510A;
constexpr uint8_t kXpressHuffman = 4;  // COMPRESS_ALGORITHM_XPRESS_HUFF

// Where the data stopped making sense, for the log.
struct Fault {
  const char* what = nullptr;
  size_t in = 0, out = 0;  // bytes read and written by then
};

namespace detail {

inline uint16_t Read16(const uint8_t* p) {
  uint16_t v;
  std::memcpy(&v, p, 2);
  return v;
}
inline uint32_t Read32(const uint8_t* p) {
  uint32_t v;
  std::memcpy(&v, p, 4);
  return v;
}
inline uint64_t Read64(const uint8_t* p) {
  uint64_t v;
  std::memcpy(&v, p, 8);
  return v;
}

constexpr int kSymbols = 512, kMaxLength = 15, kTableBytes = 256;
constexpr int kFastBits = 11;  // the codes a look-up finds at once; the longer ones by their length

// The canonical codes of a 256-byte table of lengths: by length, then by symbol.
struct Codes {
  uint16_t fast[1 << kFastBits];  // symbol << 4 | length, 0: a longer code
  uint16_t sorted[kSymbols];
  uint32_t first[kMaxLength + 2];  // the first code of each length, on 15 bits
  uint32_t index[kMaxLength + 2];  // and its place in `sorted`

  bool Build(const uint8_t* table) {
    uint32_t count[16] = {};
    for (int i = 0; i < kTableBytes; ++i) {
      ++count[table[i] & 15];
      ++count[table[i] >> 4];
    }
    uint32_t code = 0, place = 0;
    uint32_t next[16];
    for (int length = 1; length <= kMaxLength; ++length) {
      first[length] = code;
      index[length] = next[length] = place;
      code += count[length] << (kMaxLength - length);
      place += count[length];
    }
    first[kMaxLength + 1] = code;
    // A table is full ([MS-XCA] refuses any other), but for one which Windows writes and reads: a
    // single symbol, of length 1, where one match covers the whole 64 KB (5 of the pack's entries).
    // Either value of its bit is that symbol, as Windows' Decompress reads it; it refuses every other
    // table that is not full.
    const bool alone = place == 1 && count[1] == 1;
    if (code != 1u << kMaxLength && !alone) return false;
    for (int symbol = 0; symbol < kSymbols; ++symbol) {
      const uint32_t length = table[symbol >> 1] >> ((symbol & 1) * 4) & 15;
      if (length) sorted[next[length]++] = uint16_t(symbol);
    }
    if (alone) {
      std::fill_n(fast, 1 << kFastBits, uint16_t(sorted[0] << 4 | 1));
      return true;
    }
    uint32_t at = 0;
    for (int length = 1; length <= kFastBits; ++length) {
      const uint32_t entries = 1u << (kFastBits - length);
      for (uint32_t i = 0; i < count[length]; ++i) {
        const uint16_t entry = uint16_t(sorted[index[length] + i] << 4 | length);
        std::fill_n(fast + at, entries, entry);
        at += entries;
      }
    }
    std::fill(fast + at, fast + (1 << kFastBits), uint16_t(0));
    return true;
  }
  // The code at the top of `bits`: symbol << 4 | length.
  uint32_t Find(uint32_t bits) const {
    const uint32_t entry = fast[bits >> (32 - kFastBits)];
    if (entry) [[likely]] return entry;
    const uint32_t code = bits >> (32 - kMaxLength);
    int length = kFastBits + 1;
    while (code >= first[length + 1]) ++length;
    const uint32_t symbol = sorted[index[length] + ((code - first[length]) >> (kMaxLength - length))];
    return symbol << 4 | uint32_t(length);
  }
};

// One of the container's blocks ([MS-XCA]'s whole data: a table of lengths, then 64 KB, again).
inline bool Block(const uint8_t* const in, const size_t in_size, uint8_t* const out,
                  const size_t out_size, Fault* fault) {
  const uint8_t* p = in;
  const uint8_t* const in_end = in + in_size;
  uint8_t* o = out;
  uint8_t* const out_end = out + out_size;
  const auto bad = [&](const char* what) {
    *fault = {what, size_t(p - in), size_t(o - out)};
    return false;
  };
  Codes codes;
  while (o < out_end) {
    if (in_end - p < kTableBytes + 4) return bad("no table");
    if (!codes.Build(p)) return bad("table");
    p += kTableBytes;
    // At least the next 16 bits of the stream at the top of `bits`; `extra`: those past the 16. Words
    // are read only as they run out: a long match's length bytes are the next ones by then.
    uint32_t bits = uint32_t(Read16(p)) << 16 | Read16(p + 2);
    p += 4;
    int extra = 16;
    // What a symbol and its match read at most: 2 words and 7 bytes of length.
    constexpr ptrdiff_t kInMargin = 16;
    // Takes `count` bits (0 to 15), a word read when fewer than 16 are left.
    const auto take = [&](uint32_t count, bool near_end) {
      bits <<= count;
      extra -= int(count);
      if (!near_end) [[likely]] {
        const int32_t need = extra >> 31;
        bits |= (uint32_t(Read16(p)) << (uint32_t(-extra) & 15)) & uint32_t(need);
        p += need & 2;
        extra += need & 16;
      } else if (extra < 0) {
        if (in_end - p < 2) return false;
        bits |= uint32_t(Read16(p)) << -extra;
        p += 2;
        extra += 16;
      }
      return true;
    };
    // A match may go past the 64 KB: the next table comes after it.
    uint8_t* const block_end = o + std::min<size_t>(65536, size_t(out_end - o));
    while (o < block_end) {
      const bool near_end = in_end - p < kInMargin;
      const uint32_t found = codes.Find(bits);
      if (!take(found & 15, near_end)) return bad("end of the data");
      uint32_t symbol = found >> 4;
      if (symbol < 256) {
        *o++ = uint8_t(symbol);
        continue;
      }
      symbol -= 256;
      size_t length = symbol & 15;
      const uint32_t offset_bits = symbol >> 4;
      if (length == 15) {
        if (near_end && in_end - p < 1) return bad("end of the data (a length)");
        length = *p++;
        if (length == 255) {
          if (near_end && in_end - p < 2) return bad("end of the data (a length)");
          length = Read16(p);
          p += 2;
          if (!length) {
            if (near_end && in_end - p < 4) return bad("end of the data (a length)");
            length = Read32(p);
            p += 4;
          }
          if (length < 15) return bad("a length");
          length -= 15;
        }
        length += 15;
      }
      length += 3;
      // The offset's bits under its highest one (bits >> 1 >> 31: none for 0 bits).
      const size_t offset = (size_t(1) << offset_bits) + (bits >> 1 >> (31 - offset_bits));
      if (!take(offset_bits, near_end)) return bad("end of the data (an offset)");
      if (offset > size_t(o - out)) return bad("an offset before the start");
      if (length > size_t(out_end - o)) return bad("a match past the end");
      const uint8_t* from = o - offset;
      uint8_t* const to_end = o + length;
      if (offset >= 8 && size_t(out_end - o) >= length + 8) [[likely]] {
        do {
          const uint64_t v = Read64(from);
          std::memcpy(o, &v, 8);
          from += 8;
          o += 8;
        } while (o < to_end);
      } else if (offset == 1) {
        std::memset(o, *from, length);
      } else {
        while (o < to_end) *o++ = *from++;
      }
      o = to_end;
    }
  }
  // [MS-XCA]: at the end of the output, room for another table is not the end of the data.
  if (in_end - p >= kTableBytes + 4) return bad("data left after the end");
  return true;
}

// The header's check, as Windows' Decompress verifies it.
inline uint8_t HeaderCheck(const uint8_t* header, size_t size) {
  uint32_t crc = 0;
  for (size_t i = 0; i < size; ++i) {
    crc ^= i == 6 ? 0 : header[i];
    for (int bit = 0; bit < 8; ++bit) crc = crc >> 1 ^ (crc & 1 ? 0xEDB88320u : 0);
  }
  return uint8_t(crc);
}

}  // namespace detail

// A whole entry of the pack into `out`, which has its unpacked size. False with where it stopped.
inline bool Unpack(const uint8_t* in, size_t in_size, uint8_t* out, size_t out_size, Fault* fault) {
  using namespace detail;
  constexpr size_t kHeader = 24;
  if (in_size < kHeader || Read32(in) != kMagic || Read16(in + 4) != kHeader ||
      in[7] != kXpressHuffman || in[6] != HeaderCheck(in, kHeader)) {
    *fault = {"header", 0, 0};
    return false;
  }
  const uint64_t total = Read64(in + 8), block = Read64(in + 16);
  if (total != out_size || (!block && total)) {
    *fault = {"sizes", 8, 0};
    return false;
  }
  size_t at = kHeader, done = 0;
  while (done < out_size) {
    if (in_size - at < 4) {
      *fault = {"no block", at, done};
      return false;
    }
    const size_t packed = Read32(in + at);
    at += 4;
    const size_t size = size_t(std::min<uint64_t>(block, out_size - done));
    if (packed > in_size - at) {
      *fault = {"a block past the end", at, done};
      return false;
    }
    if (packed > size) {  // Windows refuses it too: it stores such a block
      *fault = {"a block larger than its data", at, done};
      return false;
    }
    if (packed == size) {
      std::memcpy(out + done, in + at, size);
    } else if (!Block(in + at, packed, out + done, size, fault)) {
      fault->in += at;
      fault->out += done;
      return false;
    }
    at += packed;
    done += size;
  }
  return true;
}

}  // namespace pgr4::xpress
