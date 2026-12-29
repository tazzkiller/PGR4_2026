// The sound of a notice of the online mode (27/12/2026): two short notes an octave apart and their
// echoes, computed (no recording), through an output of its own opened by the SDK's audio system, with
// the same mute setting. Nothing here makes a frame wait.
#pragma once

#include <cstddef>
#include <vector>

// One channel at `rate` samples a second.
std::vector<float> Pgr4NoticeTone(unsigned rate);

// Starts it, at pgr4_online_notice_sound's level. Nothing while the one before still starts.
void Pgr4NoticeSound();
// Before the audio system ends; none is played any more.
void Pgr4NoticeSoundStop();
