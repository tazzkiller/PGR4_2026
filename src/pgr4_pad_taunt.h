// The stunt on the left stick's click (01/01/2027): src/pgr4_pad_taunt.cpp.
#pragma once

#include <cstdint>

#include <rex/input/device.h>

// Whether this controller has the left stick's click (asked as the controllers change).
bool Pgr4PadStickClicks(const rex::input::DeviceInfo& pad);
// The places whose controller has it, a bit each.
void Pgr4PadTauntPlaces(uint32_t places);
// Before the game reads its four places, and after.
void Pgr4PadTauntFrame(uint8_t* base);
void Pgr4PadTauntProbe(const uint8_t* base);
// The player whose options are shown has it there.
bool Pgr4PadTauntShown(const uint8_t* base);
