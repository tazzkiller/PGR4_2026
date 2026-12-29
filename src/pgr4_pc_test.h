// The PC's test (pgr4_pc_test.cpp): PGR4Launcher's GRAPHICS OPTIONS, TEST THIS PC.
#pragma once
#include <cstdint>
#include <string>
#include <string_view>

// The game started by the launcher for its test: hidden, with no sound, profile, account nor settings written.
bool Pgr4PcTest();
// It starts: no window of Windows' own about a crash.
void Pgr4PcTestStarts();
// Too much for this card (its memory full, or Windows started it again): ended at once, the launcher tries lighter.
void Pgr4PcTestLost(const char* what);
// The game asks for its script `name`: true with ours in `script` during the test.
bool Pgr4PcTestScript(const uint8_t* base, std::string_view name, std::string* script);
