// Development (08/12/2026, Tazz: the picture frozen 15 to 21 s each time the anisotropy changed in
// game, run.log "pipeline made again ... in 20941 ms"): each step of NativeRenderer::RebuildPipeline
// timed. The destructors below fill g_rebuild_times on the thread that runs RebuildPipeline (the
// game's, after the render thread ran its queued frames); RebuildPipeline logs it, development only
// (g_pgr4_dev). The clock reads cost nothing beside a rebuild.
#pragma once

#include <cstdint>

namespace pgr4::native {

struct RebuildTimes {
  // DrawRenderer::Impl's destructor body (ns) and what it held when it started.
  uint64_t encode_ns = 0, freeze_ns = 0, prewarm_ns = 0, pso_ns = 0, save_ns = 0, arm_ns = 0;
  uint64_t draw_body_ns = 0, pipelines = 0, pso_jobs = 0, prewarm_jobs = 0, prewarm_ready = 0;
  // TextureCache's destructor body (ns) and what it held when it started.
  uint64_t untile_ns = 0, release_ns = 0, textures_body_ns = 0;
  uint64_t textures = 0, untile_jobs = 0, release_queue = 0;
};

inline RebuildTimes g_rebuild_times;

}  // namespace pgr4::native
