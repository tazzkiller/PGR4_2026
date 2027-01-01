// The game's button icons as the keys of the player's own keyboard (01/01/2027, Tazz: « remplacer par les touches clavier
// choisies pour les icônes », « des icônes, pas du texte », « toutes les touches du clavier azerty/qwerty car ça doit suivre
// le bind fait par le joueur »). Drawn from the keys the player chose, each as it is engraved on that keyboard: the keyboard's
// own layout says it, so nothing here is made for one language. Windows' own drawing, for Wine to have it as well.
// Nothing of the game here: pgr4_key_icons.cpp puts these in its texture.
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include <windows.h>

namespace pgr4::key_icons {

// A controller's buttons, in the order of Keys.
enum Button : int {
  kA, kB, kX, kY, kLB, kRB, kLT, kRT, kBack, kStart, kGuide, kL3, kR3,
  kLeftUp, kLeftDown, kLeftLeft, kLeftRight,
  kRightUp, kRightDown, kRightLeft, kRightRight,
  kPadUp, kPadDown, kPadLeft, kPadRight,
  kButtons
};
using Keys = std::array<std::string, kButtons>;  // each as pgr4.toml's keybind_ has it: "Quote,Backspace", "Shift+Up"

// The game's picture of its buttons (UIFontSequences.lua's xbox360_buttons): 8 by 8 icons.
inline constexpr uint64_t kTexture = 0xCB9C371CA8213F81ull;
inline constexpr uint32_t kAcross = 8;
inline constexpr uint32_t kSide = 256;  // an icon as drawn here: the HD version's; the game's own are of 64

struct Icon {
  int row = 0, column = 0;
  std::string shows;                         // for the log: "Space", "W S A D"
  std::vector<uint32_t> picture;             // kSide by kSide, R G B A by bytes
  std::vector<std::vector<uint8_t>> levels;  // BC3 blocks: kSide, its half, ... 4
};
std::vector<Icon> Draw(const Keys& keys, HKL layout);

// One key of a name the game takes ("Semicolon"), for the sheets of every key.
std::vector<uint32_t> DrawKey(std::string_view token, HKL layout);

// Puts the icons over one level of the texture, `width` texels wide, of BC3 blocks, `pitch` bytes a row of them. False: no
// icon of that size.
bool PutOver(const std::vector<Icon>& icons, uint8_t* blocks, size_t pitch, uint32_t width);
// ... and over all those of a DDS file of it. False: not one of BC3, or of a size there is no icon for.
bool PutOverDds(const std::vector<Icon>& icons, std::vector<uint8_t>& file);

}  // namespace pgr4::key_icons
