// Local addition (06/12/2026, issue 43, haptics from scratch): a DualSense's voice coils over USB
// (pgr4_pad_audio.cpp). Plumbing only.
#pragma once

#include <cstdint>
#include <string>

namespace pgr4_pad_audio {
// From the haptics' thread at each tick: this pad's coils play the copy of the game's sounds, each
// family (pgr4_csp::Fam) at its gain. Not called for 0.25 s: the endpoint is closed.
void Want(int pad, const float* gain, double now);
// From the game's loop, each frame, menus too: a DualSense come over USB has its Bluetooth link
// dropped at once (pgr4_haptics_native_bt_drop), on the coils' thread, started for it.
void Watch();
// From the haptics' thread at each tick: the body's motor levels (0-65535, low = left/heavy, high =
// right/light), played on the coils as the pad's own rumble emulation.
void Motors(int pad, uint16_t low, uint16_t high);
// The pad's endpoint plays (USB), or its report 0x32 (Bluetooth).
bool Live(int pad);
// The pad's coils play over Bluetooth: its rumble emulation must stay off (levels 0).
bool Bluetooth(int pad);
// The coils' probe text (dev), its counts restarted; FAULTs appended to faults.
std::string Probe(int pad, std::string& faults);
}  // namespace pgr4_pad_audio
