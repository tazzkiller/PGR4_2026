// The player's own radios in the game (pgr4_radios.cpp).
#pragma once

#include <cstdint>

namespace rex {
class Runtime;
}
namespace pgr4 {
constexpr uint32_t kRadioText = 0x7F5E6000;  // text ids: ours, after the friends' (pgr4_online_friends.h)
}

// The list and its files looked for, at the program's start (pgr4_app.h).
void Pgr4StartRadios(rex::Runtime* runtime);
// Their texts (src/pgr4_menu.cpp, sub_8289B1D0).
bool Pgr4RadiosHasText(uint32_t id);
uint32_t Pgr4RadiosText(uint8_t* base, uint32_t id);
