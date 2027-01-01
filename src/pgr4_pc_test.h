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
// A race started with no menu, by the authors' own way, once the game's texts and pictures are loaded: the script put
// in the place of Intro\TitleMovies.lua. The PC's test's, and the wheel's setting's (src/pgr4_wheel_setup.cpp).
struct Pgr4StartRace {
  int city = 0, route = 0, lighting = 0, cars = 1, player = 0;
  int laps = 3;  // -1: no limit
  int car = 0;  // the first place's vehicle, by its number; 0, or none has it: the first of the game's list
  bool started = false;  // false: it waits at its start
  std::string at_start;  // a line of the script's, run with the player there, before the race is made
};
std::string Pgr4StartRaceScript(const uint8_t* base, const Pgr4StartRace& race);
// A script's PGR4_TEST_CARS: eight of the game's vehicles, { its number, its maker's }, `first` in front (Pgr4StartRace::car).
std::string Pgr4TestCars(const uint8_t* base, int first);
// The game asks for its script `name`: true with ours in `script` during the test.
bool Pgr4PcTestScript(const uint8_t* base, std::string_view name, std::string* script);
