// Local addition (pgr4 project, 29/12/2026): each frame as PGR4Launcher's test of the PC takes it
// (src/pgr4_pc_test.cpp), given by NativeRenderer::ExecuteSwap on its thread. Null: no test.
#pragma once
#include <cstdint>

namespace pgr4::native {

struct TestFrame {
  uint64_t frame = 0;
  uint64_t frame_ns = 0;     // from the end of the frame before to this one's
  uint64_t gpu_ns = 0;       // the last frame read back: the GPU at work on it
  uint64_t draws = 0;
  bool shown = false;        // not held back for its pipelines
  uint64_t pipelines = 0;    // made or awaited in this frame
  uint64_t textures = 0;     // HD versions still to come (TextureCache::HdToCome)
  uint64_t created = 0;      // textures created in this frame
  uint64_t video_used = 0, video_budget = 0;  // the card's memory, bytes (0: unknown)
};
extern void (*g_test_frame)(const TestFrame&);

}  // namespace pgr4::native
