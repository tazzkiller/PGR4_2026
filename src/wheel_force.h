// The motor of a racing wheel, through DirectInput (30/12/2026, branch steering_wheel, docs/plan_volants.md step 2).
// Nothing here knows the game: src/pgr4_wheel_force.cpp gives it the four effects the game makes, already in
// DirectInput's units; here they are made on the wheel, kept as they are asked, and taken off it.
//
// - A device object of its own, taken exclusively as an effect asks for (IDirectInputEffect::Start), in the
//   background, as SDL's (SDL_dinputhaptic.c): the one the wheel is read by stays shared.
// - A thread of its own: the game never waits for the wheel's driver, and only the last values asked count.
// - The motor is let go (every effect stopped, the device given back) as the order says (`off`), when the wheel is no
//   longer given, when the game says nothing for a second (it is stuck: DirectInput's effects have no end of their
//   own), when it closes, and when it crashes.
// - The effects do not outlive a loss of the device: they are made again with it.
// - In place of the game's four, one constant force made here every two milliseconds from the vehicle's handling
//   (Order::feel, src/wheel_feel.h), and beside it the game's friction.
#pragma once

#include "wheel_feel.h"
#include "wheel_input.h"

namespace pgr4::wheel {
// An effect, in DirectInput's units (10000: the whole) and the steering's way as the game has it (right positive).
struct Force {
  enum Kind : uint8_t { kNone, kSine, kSpring, kFriction, kConstant };
  Kind kind = kNone;
  bool running = false;
  int32_t gain = DI_FFNOMINALMAX;
  // A spring's, a friction's (DICONDITION).
  int32_t centre = 0, right = 0, left = 0, right_most = 0, left_most = 0, dead = 0;
  // A sine's (DIPERIODIC), its period in microseconds. A constant's (DICONSTANTFORCE): its magnitude, signed.
  int32_t height = 0, period = 0;
  bool operator==(const Force&) const = default;
  bool Felt() const {
    return running && (kind == kSine || kind == kConstant ? height != 0 : kind != kNone && (right || left));
  }
};
constexpr int kForces = 4;  // the game's
using ForceSet = std::array<Force, kForces>;

// `strength`: a share of what the game asks, 1 the whole of it, 2 at most. `reversed`: the steering's axis grows to the left.
Force Scaled(const Force& f, double strength, bool reversed);

class Forces {
 public:
  static constexpr int kPlaces = 4;
  // The game changes the oscillation at each of its frames, 30 a second on the console: no oftener here, or a wheel
  // that begins its wave again at each change would never get far into one at 144 a second. The springs have no such
  // beginning: they go as they come.
  static constexpr std::chrono::microseconds kSinePace{1000000 / 30};
  static constexpr std::chrono::milliseconds kStuck{1000}, kAgain{1000};
  // Ours: 500 times a second, 4 times or more in each wave made here (117 a second at most: an engine at 14000 rpm).
  static constexpr std::chrono::microseconds kFeelPace{2000};

  struct Order {
    WheelPtr wheel;  // null: none at this place
    HWND window = nullptr;
    bool on = false;
    const char* off = "no force is wanted";  // why, not on: the motor is let go
    bool reversed = false;
    double strength = 1.0;
    ForceSet forces;
    // The force made from the handling, in place of these four, from what Feel is told. `live`: to be felt; without it
    // the force fades out and the motor stays ours.
    bool feel = false, live = false;
    // ... and of these four the friction beside it: what holds a wheel whose vehicle stands still.
    bool holds = false;
    Gains gains;
    Reach reach;
    bool operator==(const Order& o) const {  // but for the words of `off`
      return wheel == o.wheel && window == o.window && on == o.on && reversed == o.reversed && strength == o.strength &&
             forces == o.forces && feel == o.feel && live == o.live && holds == o.holds && gains == o.gains && reach == o.reach;
    }
  };
  enum class State { kNone, kReady, kWithout };  // kWithout: no motor to be had on this wheel
  struct Seen {  // since the last look
    State state = State::kNone;
    bool taken = false;
    ForceSet sent;  // as the wheel has them
    uint32_t orders = 0, changes = 0, restarts = 0, failures = 0, takes = 0, given_back = 0;
    double late_max_ms = 0.0;  // from an order to the wheel
    std::string missing;       // effects the wheel does not have
    // The force made from the handling.
    struct Felt {
      uint32_t passes = 0, steps = 0, stale = 0;  // the thread's, the physics', the passes without a recent step
      double pass_max_ms = 0, gap_max_ms = 0;     // a pass' own time, the longest between two
      float low = 0, high = 0;                    // what was made: -1 to 1, right positive
      MotorFeel::Parts most;                      // the most of each, either way
      float place_low = 1, place_high = -1;
      double asked = 0, kept = 0;  // what vibrates, added up: as asked, as the limit leaves it
      uint32_t none = 0;           // the passes whose force was no number
      uint32_t bent = 0, cut = 0;  // ... at the motor's limit: what pulls bent by it, the whole cut at its end
      // What pulls against how the wheel's speed changes from a pass to the next, added up, where it pulls by a fifth of the motor or
      // more: above 0, the motor turns the wheel the way it is meant to (a hand on it holds it, and does not turn that over).
      double answer = 0;
      uint32_t answers = 0;
      // The times what pulls went from half the motor one way to half of it the other way, at the whole strength; and the
      // times the force itself did, with what vibrates: off the track that is the game's own wave, meant to be felt.
      uint32_t swings = 0, shaken = 0;
      void Add(const Felt& o);
    } feel;
  };

  // Never destroyed: its thread may outlast End, behind a driver that does not answer.
  explicit Forces(Wheels::Log log) : log_(std::move(log)) {}
  Forces(const Forces&) = delete;

  // Once a frame for each place, on the game's thread: never waits for the wheel. The thread starts with the first wheel.
  void Give(int place, const Order& order);
  // After each of its vehicle's physics steps, from any thread: what the force is made of (Order::feel).
  void Feel(int place, const Layers& layers);
  State Of(int place) const;
  Seen Look(int place);
  // The motors let go for good, in `wait_ms` at most.
  void End(uint32_t wait_ms);

 private:
  struct Motor;
  template <typename... Args>
  void Say(bool warning, std::format_string<Args...> text, Args&&... args) const {
    log_(warning, std::format(text, std::forward<Args>(args)...));
  }
  void Thread();
  void Open(Motor& m, const Order& order);
  bool Take(Motor& m);
  void GiveBack(Motor& m, const char* why);
  void Send(Motor& m, const Order& order, DWORD& wait_ms);
  bool SendOne(Motor& m, int i, const Force& f, DWORD& wait_ms);
  Force Felt(Motor& m, const Order& order, const Layers& layers, Clock::time_point stepped);
  bool Failed(Motor& m, HRESULT hr, const char* what, int effect);

  const Wheels::Log log_;
  mutable std::mutex mutex_;  // over all that follows
  std::array<Order, kPlaces> orders_;
  std::array<Clock::time_point, kPlaces> said_at_{}, changed_at_{};  // the last word, the oldest change not sent
  std::array<Layers, kPlaces> layers_;
  std::array<Clock::time_point, kPlaces> stepped_at_{};
  std::array<Seen, kPlaces> seen_;
  HANDLE wake_ = nullptr, ended_ = nullptr;
  bool started_ = false;
  std::atomic<bool> stop_{false};
};
}  // namespace pgr4::wheel
