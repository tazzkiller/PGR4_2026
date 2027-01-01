// While player 1 plays with the keyboard, the game's button icons are its keys (key_icons.h), as chosen in the launcher and as
// they are on that keyboard (01/01/2027). One picture has all of them, for every screen: src/native/textures.cpp puts these
// over it, the game's own or a PlayStation controller's, and again at each change of Pgr4KeyIcons.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

// On the thread that reads the controllers, at each reading of player 1's: who plays, with which keys.
void Pgr4KeyIconsFrame();
// 0: the controller's icons. Else which drawing of the keys is shown: another one each time they change.
uint32_t Pgr4KeyIcons();
// Over the picture's blocks (BC3, `pitch` bytes a row of them), and over its HD version, a DDS file.
bool Pgr4KeyIconsOver(uint8_t* blocks, size_t pitch, uint32_t width);
bool Pgr4KeyIconsOverDds(std::vector<uint8_t>& file);
