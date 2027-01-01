// Racing wheels (30/12/2026, branch steering_wheel): src/pgr4_wheel.cpp.
#pragma once

#include <cstdint>
#include <filesystem>
#include <memory>

#include <rex/input/input_system.h>

// The game's input system: the SDK's own, with the racing wheels DirectInput finds beside it.
std::unique_ptr<rex::system::IInputSystem> Pgr4MakeInput(bool tool_mode);
// Our wheels' devices in the SDK, apart from its drivers' (SDL counts from 1, 0x4D4E4B00, 0x4E4F5000, 0x5849....): this, then
// each one's own count from 1.
constexpr uint64_t kPgr4WheelIds = 0x57484C0000ull;
bool Pgr4WheelsInFront();  // the game's window is, as the SDK tells its drivers
// The program ends (src/pgr4_app.h): at its window's closing nothing is destroyed, the process stops there.
void Pgr4WheelsClose();
// Where the wheels' settings are kept: beside pgr4.exe (src/wheel_input.h).
std::filesystem::path Pgr4WheelsFile();
// Whether the game took the controller at this place (0-3) as a wheel, at its last plugging.
bool Pgr4PlaceIsWheel(int place);
// The PlayStation's button icons rather than the Xbox's: the first controller is a PlayStation one, as the SDK
// says, or a wheel whose buttons have its names (pgr4-native's textures ask as well).
bool Pgr4PlayStationIcons();
// The drawn vehicles (src/pgr4_hooks.cpp): a pose was taken from this physics; a driver's body is this vehicle's.
void Pgr4WheelNotesVehicle(const uint8_t* base, uint32_t vehicle, uint32_t physics);
void Pgr4WheelNotesDriver(uint32_t body, uint32_t vehicle);
// A car whose controls the game is about to put to zero at the frame's start, once it has read the player's
// (src/pgr4_hooks.cpp, sub_822E5BF8): `steps`, the frame has a step of the physics; `kept`, they are not put to zero.
void Pgr4WheelNotesClear(const uint8_t* base, uint32_t physics, bool steps, bool kept);
// The gears chosen on the wheel's test track, for the player's profile: as the main menu opens; what is left to write.
void Pgr4GiveWheelGears(uint8_t* base);
void Pgr4KeepWheelGears();
// The game's wheels (null: none looked for), and the player whose controller is at a place (-1).
namespace pgr4::wheel {
class Wheels;
}
pgr4::wheel::Wheels* Pgr4Wheels();
int Pgr4PlayerAt(const uint8_t* base, uint32_t place);
// Development: whether the game stored at this place this state of a controller, by its own formulas; and the
// keys (layout) this place has.
bool Pgr4PlaceHas(const uint8_t* base, uint32_t place, int16_t steering, uint8_t accelerator, uint8_t brake);
int Pgr4PlaceKeys(int place);
// Development: what a bike's controls took from its place, for the probe (src/pgr4_hooks.cpp).
void Pgr4WheelBikeStep(const uint8_t* base, uint32_t bike, int32_t place);
