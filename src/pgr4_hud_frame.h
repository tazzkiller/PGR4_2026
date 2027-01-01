// The race's HUD at the edges of the whole frame, whatever its shape: src/pgr4_hud_frame.cpp.
#pragma once

#include <string>

// The frame in the interface's units (640x480 at its middle): the game's 16:9 is -106.67, 0, 853.33, 480.
struct Pgr4HudFrame {
  float left, top, width, height;
};
Pgr4HudFrame Pgr4HudWholeFrame();
// Whether the race's HUD is placed by it: a frame that is not 16:9, and pgr4_hud_whole_frame.
bool Pgr4HudIsWhole();
// SetScissorRect's rectangle {x1, y1, x2, y2}: a window of the interface partly out of the 16:9 placed in the whole frame
// (true: changed).
bool Pgr4HudWindow(int32_t at[4]);
// Added to GUIBank.lua: the race's views, and pgr4_hud_edges for the scripts below. Empty in 16:9.
std::string Pgr4HudFrameLua();
// Around a script of the game whose places are made from the screen's edges (HudHelper.lua, 321Go.lua,
// RollingStart.lua): before it, after it. Empty in 16:9.
std::string Pgr4HudEdgesBefore();
std::string Pgr4HudEdgesAfter(bool its_init);
// The race's own screen shown or left (src/pgr4_menu.cpp).
void Pgr4HudScreen(bool shown);
