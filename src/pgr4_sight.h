#pragma once
// Ultra+: the scenery in sight of the camera along the streets (pgr4_hooks.cpp, pgr4_scenery_in_sight).
//
// The game draws what the PVS cell of the camera lists, a list made beforehand. An object in plain
// sight down a straight can be missing from it and shows at once when the camera enters the first cell
// listing it. The cells are boxes over everything the camera can drive through, so they are the streets'
// plan: an object is in sight when a straight line from the camera reaches its box without leaving them.
// Everything here comes from the city's data (the cells' boxes, the objects' boxes, the lists).
// No distance, no route, nothing per frame: one list a cell, as the game's.
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <vector>

namespace pgr4::sight {

struct Box {
  float cx, cy, cz, hx, hy, hz, r;  // centre, half sizes, the bounding sphere's radius
};
constexpr int kLists = 2;  // the first list (buildings, road), the second (lamps, banners, props)
using Masks = std::array<std::vector<uint8_t>, kLists>;  // one bit an object, 8 a group, as the game's

struct Scene {
  float x0 = 0, z0 = 0;  // the streets' plan, one bit a square metre
  int w = 0, h = 0;
  std::vector<uint64_t> plan;
  std::array<std::vector<Box>, kLists> box;
  Masks listed;  // the objects at least one cell lists
  bool Street(int x, int z) const {
    if (uint32_t(x) >= uint32_t(w) || uint32_t(z) >= uint32_t(h)) return false;
    const size_t i = size_t(z) * size_t(w) + size_t(x);
    return plan[i >> 6] >> (i & 63) & 1;
  }
};
struct Cell {
  float lo[3], hi[3];
};
// The plan from the cells' boxes (false: not usable).
inline bool MakePlan(Scene& s, const std::vector<Cell>& cells) {
  float x0 = 1e30f, z0 = 1e30f, x1 = -1e30f, z1 = -1e30f;
  for (const Cell& c : cells) {
    if (!(c.lo[0] <= c.hi[0]) || !(c.lo[2] <= c.hi[2]) ||
        !std::isfinite(c.lo[0] + c.hi[0] + c.lo[2] + c.hi[2]))
      return false;
    x0 = std::min(x0, c.lo[0]), x1 = std::max(x1, c.hi[0]);
    z0 = std::min(z0, c.lo[2]), z1 = std::max(z1, c.hi[2]);
  }
  if (cells.empty() || !(x1 - x0 < 30000.0f) || !(z1 - z0 < 30000.0f)) return false;
  s.x0 = std::floor(x0), s.z0 = std::floor(z0);
  s.w = int(std::ceil(x1) - s.x0) + 1, s.h = int(std::ceil(z1) - s.z0) + 1;
  s.plan.assign((size_t(s.w) * size_t(s.h) + 63) / 64, 0);
  for (const Cell& c : cells)
    for (int z = int(std::floor(c.lo[2] - s.z0)); z < int(std::ceil(c.hi[2] - s.z0)); ++z)
      for (int x = int(std::floor(c.lo[0] - s.x0)); x < int(std::ceil(c.hi[0] - s.x0)); ++x) {
        const size_t i = size_t(z) * size_t(s.w) + size_t(x);
        s.plan[i >> 6] |= 1ull << (i & 63);
      }
  return true;
}

constexpr int kRays = 4096, kBlock = 64;
// An angle without trigonometry, 0 to 4 around the circle, always growing with it.
inline float Turn(float x, float z) {
  const float s = std::fabs(x) + std::fabs(z);
  if (!(s > 0.0f)) return 0.0f;
  return z >= 0.0f ? (x >= 0.0f ? z / s : 1.0f - x / s) : (x < 0.0f ? 2.0f - z / s : 3.0f + x / s);
}
struct Dirs {
  float c[kRays], s[kRays];
  Dirs() {
    for (int i = 0; i < kRays; ++i) {
      const float t = (float(i) + 0.5f) * 4.0f / float(kRays);
      const int q = int(t);
      const float f = t - float(q);
      const float x = q == 0 ? 1.0f - f : q == 1 ? -f : q == 2 ? f - 1.0f : f;
      const float z = q == 0 ? f : q == 1 ? 1.0f - f : q == 2 ? -f : f - 1.0f;
      const float l = std::sqrt(x * x + z * z);
      c[i] = x / l, s[i] = z / l;
    }
  }
};
inline bool InView(const float plane[6][4], const Box& b) {  // inside when n.p + d >= 0
  for (int p = 0; p < 6; ++p) {
    const float* f = plane[p];
    if (f[0] * b.cx + f[1] * b.cy + f[2] * b.cz + f[3] + std::fabs(f[0]) * b.hx +
            std::fabs(f[1]) * b.hy + std::fabs(f[2]) * b.hz < 0.0f)
      return false;
  }
  return true;
}
// The objects in sight from one point, added to out.
inline void Look(const Scene& s, float eye_x, float eye_z, Masks& out) {
  static const Dirs dirs;
  static thread_local std::array<float, kRays> open;
  static thread_local std::array<float, kRays / kBlock> most;
  most.fill(0.0f);
  const float ex = eye_x - s.x0, ez = eye_z - s.z0;
  for (int i = 0; i < kRays; ++i) {
    const float c = dirs.c[i], d = dirs.s[i];
    float x = ex, z = ez;
    int n = 0;
    while (x >= 0.0f && z >= 0.0f && s.Street(int(x), int(z))) x += c, z += d, ++n;
    open[size_t(i)] = float(n);
    most[size_t(i / kBlock)] = std::max(most[size_t(i / kBlock)], float(n));
  }
  const float street = *std::max_element(most.begin(), most.end());
  for (size_t l = 0; l < kLists; ++l) {
    const std::vector<Box>& boxes = s.box[l];
    const std::vector<uint8_t>& listed = s.listed[l];
    std::vector<uint8_t>& o = out[l];
    for (size_t g = 0; g < listed.size(); ++g) {
      for (uint32_t left = uint32_t(listed[g]) & ~uint32_t(o[g]); left; left &= left - 1) {
        const int k = std::countr_zero(left);
        const size_t n = g * 8 + size_t(k);
        if (n >= boxes.size()) break;
        const Box& b = boxes[n];
        const float dx = b.cx - eye_x, dz = b.cz - eye_z;
        const float nx = std::max(std::fabs(dx) - b.hx, 0.0f), nz = std::max(std::fabs(dz) - b.hz, 0.0f);
        const float near2 = nx * nx + nz * nz;
        if (near2 > street * street) continue;
        bool see = near2 <= 0.0f;
        if (!see) {
          // The rays over the box: from one end of its corners to the other.
          const float mid = Turn(dx, dz);
          float lo = 0.0f, hi = 0.0f;
          for (int c = 0; c < 4; ++c) {
            float t = Turn(dx + (c & 1 ? b.hx : -b.hx), dz + (c & 2 ? b.hz : -b.hz)) - mid;
            t += t < -2.0f ? 4.0f : t > 2.0f ? -4.0f : 0.0f;
            lo = std::min(lo, t), hi = std::max(hi, t);
          }
          const int a = int(std::floor((mid + lo) * (float(kRays) / 4.0f)));
          const int e = int(std::floor((mid + hi) * (float(kRays) / 4.0f)));
          const float nearest = std::sqrt(near2);
          for (int i = a; i <= e && !see; ++i) {
            const size_t r = size_t(uint32_t(i) & uint32_t(kRays - 1));
            if (most[r / kBlock] < nearest) {  // nothing that far in this block
              i += kBlock - 1 - int(r % kBlock);
              continue;
            }
            if (open[r] < nearest) continue;
            if (e - a <= 1) {  // narrower than the rays' spacing
              see = true;
              break;
            }
            const float c = dirs.c[r], d = dirs.s[r];
            const float ic = std::fabs(c) > 1e-6f ? 1.0f / c : std::copysign(1e6f, c);
            const float id = std::fabs(d) > 1e-6f ? 1.0f / d : std::copysign(1e6f, d);
            const float x1 = (dx - b.hx) * ic, x2 = (dx + b.hx) * ic;
            const float z1 = (dz - b.hz) * id, z2 = (dz + b.hz) * id;
            const float in = std::max(std::min(x1, x2), std::min(z1, z2));
            const float past = std::min(std::max(x1, x2), std::max(z1, z2));
            see = in <= past && open[r] >= in;
          }
        }
        if (see) o[g] |= uint8_t(1u << k);
      }
    }
  }
}
// The objects in sight from a cell, as the game's lists are for the whole of a cell: looked for from its
// corners, the middles of its sides and its centre.
inline void LookFromCell(const Scene& s, const Cell& c, Masks& out) {
  for (size_t l = 0; l < kLists; ++l) out[l].assign(s.listed[l].size(), 0);
  const float x0 = c.lo[0] + 0.5f, x1 = std::max(c.hi[0] - 0.5f, x0);
  const float z0 = c.lo[2] + 0.5f, z1 = std::max(c.hi[2] - 0.5f, z0);
  for (int i = 0; i < 9; ++i)
    Look(s, x0 + (x1 - x0) * 0.5f * float(i % 3), z0 + (z1 - z0) * 0.5f * float(i / 3), out);
}

}  // namespace pgr4::sight
