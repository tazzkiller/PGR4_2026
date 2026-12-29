// The sound of a notice (pgr4_notice_sound.h).
//
// note     starts   frequency   level   falls to 1/e in
// first     0 ms      571 Hz     0.11     22 ms (cut at 45 ms)
// its echo 55 ms      571 Hz     0.02     (until the second note)
// second   85 ms     1142 Hz     0.31     28 ms
// its echo 183 ms    1142 Hz     0.024    28 ms
// silence from 290 ms
#include "pgr4_notice_sound.h"

#include <rex/audio/audio_driver.h>
#include <rex/audio/audio_system.h>
#include <rex/cvar.h>
#include <rex/logging.h>
#include <rex/runtime.h>
#include <rex/thread.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <future>
#include <memory>
#include <mutex>
#include <numbers>

REXCVAR_DEFINE_INT32(pgr4_online_notice_sound, 100, "PGR4",
                     "The sound of the online mode's notices, in percent (0: none)");

namespace {

using rex::audio::AudioDriver;

constexpr double kSeconds = 0.290;
constexpr uint32_t kRate = AudioDriver::kFrameFrequencyDefault;
constexpr uint32_t kChannels = 2;
// What one SubmitFrame takes, in samples of each channel.
constexpr uint32_t kFrame = AudioDriver::kFrameSamplesMax / kChannels;
// Room for the whole sound at once: submitting it never waits.
constexpr int kSlots = int(kSeconds * kRate / kFrame) + 2;

std::mutex g_mutex;  // g_stopped, g_playing
bool g_stopped = false;
std::future<void> g_playing;
// Its thread's alone, one at a time; the queue outlives the driver.
std::unique_ptr<rex::thread::Semaphore> g_slots;
std::unique_ptr<AudioDriver> g_driver;
bool g_failed = false;

bool Open() {
  if (g_failed) return false;
  const auto start = std::chrono::steady_clock::now();
  rex::Runtime* const runtime = rex::Runtime::instance();
  auto* const system = runtime ? static_cast<rex::audio::AudioSystem*>(runtime->audio_system()) : nullptr;
  g_slots = rex::thread::Semaphore::Create(kSlots, kSlots);
  if (system && g_slots) g_driver.reset(system->CreateDriver(g_slots.get(), kRate, kChannels, false));
  if (g_driver && !g_driver->Initialize()) {
    g_driver->Shutdown();
    g_driver.reset();
  }
  g_failed = !g_driver;
  if (g_failed)
    REXLOG_WARN("PGR4 online: no output for the notices' sound");
  else
    REXLOG_INFO("PGR4 online: the notices' sound has its output, opened in {:.1f} ms",
                std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count());
  return !g_failed;
}

void Submit(float level) {
  static const std::vector<float> tone = Pgr4NoticeTone(kRate);
  g_driver->SetVolume(level);
  uint32_t blocks = 0;
  for (size_t at = 0; at < tone.size(); at += kFrame, ++blocks) {
    // A slot is free but when the output has stopped pulling: then the sound is dropped, not kept.
    if (rex::thread::Wait(g_slots.get(), false, std::chrono::milliseconds(0)) !=
        rex::thread::WaitResult::kSuccess) {
      REXLOG_WARN("PGR4 online: the notice's sound is cut, its output does not play");
      return;
    }
    std::array<float, AudioDriver::kFrameSamplesMax> samples = {};
    for (size_t i = 0; i < kFrame && at + i < tone.size(); ++i)
      samples[2 * i] = samples[2 * i + 1] = tone[at + i];
    g_driver->SubmitFrame(samples.data());
  }
  REXLOG_INFO("PGR4 online: the notice's sound, {} blocks, level {:.0f} %", blocks, level * 100.0f);
}

}  // namespace

std::vector<float> Pgr4NoticeTone(unsigned rate) {
  struct Note {
    double start, end, hertz, level, fall;
  };
  static constexpr Note kNotes[] = {
      {0.000, 0.045, 571.0, 0.11, 0.022},
      {0.055, 0.085, 571.0, 0.02, 0.200},
      {0.085, kSeconds, 1142.0, 0.31, 0.028},
      {0.183, kSeconds, 1142.0, 0.024, 0.028},
  };
  // A note cut before it is silent ends over this long, not on a step that would click.
  constexpr double kRelease = 0.005;
  std::vector<float> tone(size_t(std::ceil(kSeconds * rate)));
  for (size_t i = 0; i < tone.size(); ++i) {
    const double t = double(i) / rate;
    double sum = 0.0;
    for (const Note& n : kNotes) {
      if (t < n.start || t >= n.end) continue;
      const double age = t - n.start;
      const double release = std::fmin(1.0, (n.end - t) / kRelease);
      // The level is that of the first crest, a quarter of a period in.
      const double level = n.level * std::exp(-(age - 0.25 / n.hertz) / n.fall);
      sum += level * release * std::sin(2.0 * std::numbers::pi * n.hertz * age);
    }
    tone[i] = float(sum);
  }
  return tone;
}

void Pgr4NoticeSound() {
  const float level = float(std::clamp(REXCVAR_GET(pgr4_online_notice_sound), 0, 100)) / 100.0f;
  std::lock_guard lock(g_mutex);
  if (g_stopped || level <= 0.0f) return;
  if (g_playing.valid() && g_playing.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
  g_playing = std::async(std::launch::async, [level] {
    if (g_driver || Open()) Submit(level);
  });
}

void Pgr4NoticeSoundStop() {
  std::lock_guard lock(g_mutex);
  g_stopped = true;
  if (g_playing.valid()) g_playing.wait();
  if (g_driver) g_driver->Shutdown();  // before the semaphore its callback releases
  g_driver.reset();
  g_slots.reset();
}
