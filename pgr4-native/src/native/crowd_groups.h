// Development (23/12/2026): the probe of the crowd's 3D spectators drawn in groups (pgr4_crowd_groups,
// src/pgr4_hooks.cpp). A group writes shader constants no draw of the crowd wrote before; the hook puts
// them back when the crowd is drawn, and the state tracker (d3d_state.cpp, the same thread) compares each
// with what the next draw has. Filled and read on the thread that makes the game's draws only.
#pragma once

#include <cstdint>

namespace pgr4::native {

struct CrowdRegsCheck {
  static constexpr uint32_t kMax = 64;
  bool armed = false;           // the next draw is the first after the crowd's
  uint32_t count = 0;           // the constants put back:
  uint32_t reg[kMax] = {};      // their first register (0x4000 the vertex shader's c0.x, 0x4400 the pixel's)
  uint32_t want[kMax][4] = {};  // their value before the crowd
  uint32_t left[kMax][4] = {};  // the value the crowd left
  // The results, taken by the probe's summary.
  uint64_t draws = 0, same = 0, rewritten = 0, wrong = 0;
  uint32_t wrong_reg = 0;
};
extern CrowdRegsCheck g_crowd_regs_check;

// The registers as the last draw had them (host order, the register number the index).
const uint32_t* TrackedRegs();

}  // namespace pgr4::native
