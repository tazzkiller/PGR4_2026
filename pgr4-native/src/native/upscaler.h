// pgr4-native PGR4 native renderer: temporal upscaling of the 3D scene with AMD FidelityFX Super
// Resolution, through the FidelityFX API (fidelityfx.h), which OptiScaler hooks to put other
// upscalers such as FSR 4 in its place.
//
// The scene is PGR4's 1280x720 2x MSAA surface: RB_SURFACE_INFO pitch 1280 with 2x MSAA, the
// only surface of that pitch and MSAA in the race and the menus (draw logs of td-265). With
// --pgr4_native_upscaler its host targets are single-sampled and of the render size
// (--pgr4_native_upscaler_width/height, RenderTargets::OverrideScene: the draws' viewports,
// scissors and clears scale with them; with --pgr4_native_upscaler_target_fps a size up to that
// chosen each frame, DynamicResolution and RenderTargets::SetSceneScale), every draw into it is
// offset by the frame's sub-pixel jitter and samples its mipmapped textures with AMD's LOD bias for
// the render size (DrawRenderer, the jitter through the system constants' NDC offset), the draws
// that write depth also write their motion into MotionTarget (vertex shaders that run again with
// the previous frame's constants, DxbcShaderTranslator's motion_vectors), and the first resolve out
// of it in a frame (EndTiling's depth resolve, before its color resolves clear the surface)
// upscales its color, depth and motion into the output, which the color resolves copy from instead
// of the target. FSR reads the color clamped to the range of its 7e3 EDRAM format, as the resolves
// do, and the output then takes the scene's alpha, which FSR does not upscale: the motion blur's
// mask, which keeps the player's car sharp. With frame generation (frame_generation.h) the same
// depth and motion are its inputs.
//
// Threading: everything on the thread that records the frames (NativeRenderer::Execute*).
#pragma once

#include "d3d12_device.h"
#include "dynamic_resolution.h"
#include "fidelityfx.h"
#include "render_targets.h"

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <optional>
#include <utility>
#include <vector>
#include <string>

namespace pgr4::native {

class FrameGeneration;
class GpuTimer;
class NeuralRendering;

class Upscaler {
 public:
  // Whether --pgr4_native_upscaler asks for the upscaler.
  static bool Requested();

  // The scene surface, from its RB_SURFACE_INFO (pitch and MSAA; the guest's value whatever the
  // host targets' sample count).
  static constexpr uint32_t kSceneSurfaceMask = 0x33FFF;
  static constexpr uint32_t kSceneSurface = 0x10500;  // pitch 1280, 2x MSAA
  // Local change (25/11/2026, pgr4_native_side_by_side_views): the game's side by side split
  // screen draws each view (640x720) on a surface of its own width: pitch 640, 2x MSAA. Taken as
  // the scene's while that layout is chosen (renderer.cpp SwitchUpscaler sets it); 0 otherwise.
  static constexpr uint32_t kSideSceneSurface = 0x10280;
  static inline std::atomic<uint32_t> side_scene_surface{0};
  static uint32_t SideSceneSurface() { return side_scene_surface.load(std::memory_order_relaxed); }
  static bool IsScene(uint32_t surface_info) {
    const uint32_t v = surface_info & kSceneSurfaceMask;
    return v == kSceneSurface || (v == SideSceneSurface() && v != 0);
  }
  // The least viewport half width of a main view's draws (not the rear-view mirror's, 212): 400,
  // or 300 with the side by side views (320).
  static float MainViewHalfWidth() { return SideSceneSurface() ? 300.0f : 400.0f; }
  static constexpr uint32_t kSceneWidth = kFfxSceneWidth;
  static uint32_t SceneHeight() { return FfxSceneHeight(); }
  // Whether a span of the scene surface (a resolve's, a viewport's) is the scene's width: the
  // scene resolves in tiles of its whole width, while the rear-view mirror renders into a corner
  // of the scene surface and resolves that corner on its own (neither upscaled nor jittered).
  // Local change (25/11/2026): a side by side view's whole width, 640, with those views.
  static bool IsSceneWidth(int32_t x0, int32_t x1) {
    return x0 <= 0 && x1 >= int32_t(SideSceneSurface() ? kSceneWidth / 2 : kSceneWidth);
  }

  Upscaler() = default;
  ~Upscaler();
  Upscaler(const Upscaler&) = delete;
  Upscaler& operator=(const Upscaler&) = delete;

  // Loads the FidelityFX API and creates the upscaling context; false (logged) when either fails.
  bool Initialize(ID3D12Device* device);

  // Once per frame before recording it: the frame's jitter, and with
  // --pgr4_native_upscaler_target_fps its render size from the GPU's time (D3D12Device::
  // gpu_busy_ns). True when the render size changed: the scene's targets take the new scale()
  // (RenderTargets::SetSceneScale) before the frame's draws.
  bool BeginFrame(uint64_t frame, uint64_t gpu_busy_ns);
  // The history is not this scene's (the upscaler was off): the next upscaling starts over.
  void Reset() {
    reset_ = true;
    last_ns_ = 0;
  }
  // FSR's debug view in place of the upscaled scene: its inputs (color, depth, motion vectors,
  // reactiveness) and what it made of them, in a grid. The first use creates the context again
  // with debug visualization (more memory), which then stays: between frames, with the GPU idle
  // when debug_context() is false. False (logged) when that failed.
  bool debug_view() const { return debug_view_; }
  bool debug_context() const { return debug_context_; }
  bool SetDebugView(bool on);
  // This frame's sub-pixel jitter in render pixels (x right, y down), for the scene's draws.
  float jitter_x() const { return jitter_[0]; }
  float jitter_y() const { return jitter_[1]; }
  // The scene's render size this frame on its guest size, and its largest
  // (--pgr4_native_upscaler_width/height: the size of the scene's targets).
  RenderScale scale() const {
    return {{render_width_, render_height_}, {kSceneWidth, SceneHeight()}};
  }
  RenderScale max_scale() const {
    return {{max_width_, max_height_}, {kSceneWidth, SceneHeight()}};
  }
  uint32_t render_height() const { return render_height_; }
  // Local change (pgr4 project): the overlay's (overlay.h).
  uint32_t render_width() const { return render_width_; }
  bool dlss() const { return dlss_; }
  // Local change (23/12/2026, pgr4_native_dlss_failure_fallback): whether DLSS has run with its present
  // options, or NGX failed to make it with them (then not asked again until they change: the
  // renderer goes back to the last ones that ran); and the quality mode and preset they came from.
  bool dlss_made() const { return dlss_made_; }
  bool dlss_failed() const { return dlss_failed_; }
  const std::string& dlss_mode() const { return dlss_mode_; }
  const std::string& dlss_preset() const { return dlss_preset_; }
  // Local addition (11/12/2026, branch xe): Intel XeSS Super Resolution in place of FSR and DLSS
  // (--pgr4_native_xess, xess.h).
  bool xess() const { return xess_; }
  // The upscaled scene's size: the guest's times the draw resolution scale (local change, pgr4
  // project: the output is at the scale every other target renders at).
  static uint32_t OutputWidth() { return kSceneWidth * DrawResolutionScale(); }
  static uint32_t OutputHeight() { return SceneHeight() * DrawResolutionScale(); }
  // The scene's texture LOD bias, in negative quarter levels (SamplerKey::lod_bias).
  // Local change: plus pgr4_native_upscaler_lod_offset (read at each call, so it applies at once).
  uint32_t mip_bias_quarters() const;

  // The motion vector target of the scene's draws at the largest render size
  // (DxbcShaderTranslator's kMotionVectorRenderTarget, kMotionFormat), cleared to no motion at the
  // first call of a frame.
  static constexpr DXGI_FORMAT kMotionFormat = DXGI_FORMAT_R16G16_FLOAT;
  D3D12_CPU_DESCRIPTOR_HANDLE MotionTarget(ID3D12GraphicsCommandList* list);

  // The upscaled scene color of this frame: at the first call of a frame (a resolve out of the
  // scene surface `regs`), records the upscaling of the surface's color and depth into `list`.
  // nullptr (logged once) when that failed; the resolves then copy the target as it is.
  // Local change: whether Upscale ran in this frame (the color resolves after the depth's copy
  // its output; resolve.cpp).
  bool upscaled_this_frame() const { return upscaled_frame_ == frame_; }
  RenderTarget* Upscale(ID3D12GraphicsCommandList* list, RenderTargets& targets,
                        const SurfaceRegs& regs);
  // Local change (20/12/2026, neural_rendering.h): what DLSS was given this frame, still readable
  // (NON_PIXEL_SHADER_RESOURCE): the depth (R32_FLOAT, inverted) and the motion vectors (in parts
  // of the image), the render size they cover from (0, 0), and whether the history started over.
  // Null pointers on a frame DLSS did not upscale.
  struct FrameGuides {
    ID3D12Resource* depth = nullptr;
    ID3D12Resource* motion = nullptr;
    uint32_t width = 0, height = 0;
    bool reset = false;
  };
  FrameGuides frame_guides() const;
  // Local change (pgr4 project): the reactive mask of the scene's transparent draws (smoke,
  // sparks, glass), which keep the motion and depth of what is behind them. Before the first of
  // a run of blended draws without depth writes, the scene's color is copied (SnapshotOpaque);
  // a draw that writes depth after it drops the copy (DropOpaque). Upscale makes the mask from
  // the difference between that copy and the finished scene, for DLSS (its bias towards the
  // current color) and FSR (its reactive mask).
  bool wants_opaque() const;
  void SnapshotOpaque(ID3D12GraphicsCommandList* list, RenderTarget* color);
  void DropOpaque() { opaque_frame_ = UINT64_MAX; }
  // Frame generation's inputs, recorded by each Upscale; nullptr: none.
  void set_frame_generation(FrameGeneration* fg) { frame_generation_ = fg; }
  // Local change (21/12/2026, pgr4_native_dlss5_before_upscale): DLSS 5 on the scene before DLSS, when
  // it asks (NeuralRendering::Before); nullptr: none. Given at each frame's start.
  void set_neural(NeuralRendering* neural, GpuTimer* timer) {
    neural_ = neural;
    neural_timer_ = timer;
  }
  // Local change (28/11/2026, pgr4_native_fg_mirror_mask): called in Upscale with the scene's
  // final depth readable (NON_PIXEL_SHADER_RESOURCE) and its render size; the list's compute state
  // may change.
  using SceneDepthHook = void (*)(void* ctx, ID3D12GraphicsCommandList* list,
                                  const RenderTarget& depth, uint32_t width, uint32_t height);
  void set_scene_depth_hook(SceneDepthHook hook, void* ctx) {
    scene_depth_hook_ = hook;
    scene_depth_ctx_ = ctx;
  }
  // The scene's camera, the renderer's, read at each Upscale.
  void set_camera(const FfxCamera* camera) { camera_ = camera; }
  // Local change (pgr4 project): frame `frame`'s world-to-clip transform, the four rows of c4-c7
  // of the scene's vertex shaders (one per frame for all its draws: NativeRenderer::FindCamera),
  // for DLSS's camera matrices and the camera motion between frames.
  void SetViewProjection(const float* rows, uint64_t frame) {
    std::copy(rows, rows + 16, view_projection_);
    view_projection_frame_ = frame;
  }

 private:
  // The upscaling context, with debug visualization or not; false (logged) on failure.
  bool CreateContext(bool debug);
  bool CreateTargets();
  // The render size, LOD bias and jitter phases of a DynamicResolution level; false (logged)
  // without a phase count.
  bool SetLevel(uint32_t level);
  // The compute passes around FSR: the clamp of its input (kInputHlsl), and the alpha of the
  // output (kAlphaHlsl), left out (logged) without typed UAV loads of the output. False (logged)
  // on failure.
  bool CreatePasses();
  // Local change (pgr4 project): DLSS Super Resolution through Streamline (streamline.h) in place
  // of FSR, with --pgr4_native_dlss: records the evaluation of the frame's upscaling into `list`
  // from input_ (clamped color), `depth` and motion_ into output_; false (logged once) on failure.
  bool EvaluateDlss(ID3D12GraphicsCommandList* list, RenderTarget* depth);
  // Local addition (branch xe): XeSS Super Resolution's context, with the largest render size from
  // its quality mode (--pgr4_native_xess_mode); and the frame's execution from the same inputs as
  // DLSS's, then XeSS-FG's tags of the scene (xess.h). False (logged) on failure.
  bool CreateXess();
  bool EvaluateXess(ID3D12GraphicsCommandList* list, RenderTarget* depth);
  // The scene's depth as R32_FLOAT (dlss_depth_, recorded into `list`), or the scene's own
  // without the copy's pass.
  ID3D12Resource* FloatDepth(ID3D12GraphicsCommandList* list, RenderTarget* depth);
  // Local change: the frame's camera from SetViewProjection (row vectors, as Streamline's): the
  // view-to-clip transform and its inverse, the clip-to-previous-clip transform (identity without
  // this frame's or the last one's transform), and the camera's position and axes.
  void UpdateCamera();
  // Local change: the scene's pixels no draw wrote motion for (the sky, and the draws without depth
  // writes: shadows, decals) take the camera's motion from their depth (kFillMotionHlsl);
  // MotionTarget clears to kNoMotion for it.
  void FillMotion(ID3D12GraphicsCommandList* list, RenderTarget* depth, ID3D12Resource* target,
                  ID3D12PipelineState* pso, uint32_t slot,
                  DXGI_FORMAT target_format = kMotionFormat);
  // Local diagnostic (--pgr4_native_motion_dump=N): every N frames, the motion target as DLSS gets
  // it and the camera's motion of every pixel, read back to motion_dump_<frame>.bin beside the exe.
  void DumpMotion(ID3D12GraphicsCommandList* list, RenderTarget* depth);
  // Records a pass that reads `src` and writes `dst` over a width x height grid, with the views in
  // the frame's slot `slot` (of kViewsPerFrame / 2).
  void RunPass(ID3D12GraphicsCommandList* list, ID3D12PipelineState* pso, ID3D12Resource* src,
               ID3D12Resource* dst, uint32_t slot, float scale_x, float scale_y, uint32_t width,
               uint32_t height);

  ID3D12Device* device_ = nullptr;
  const FfxApi* api_ = nullptr;
  FrameGeneration* frame_generation_ = nullptr;
  NeuralRendering* neural_ = nullptr;  // local change (21/12/2026)
  GpuTimer* neural_timer_ = nullptr;
  SceneDepthHook scene_depth_hook_ = nullptr;  // local change (pgr4_native_fg_mirror_mask)
  void* scene_depth_ctx_ = nullptr;
  const FfxCamera* camera_ = nullptr;  // the renderer's
  void* context_ = nullptr;            // ffxContext
  // The upscaled color (an R16G16B16A16_FLOAT UAV: the scene's host format), in the fields the
  // resolve reads; and the motion vectors.
  RenderTarget output_;
  ComPtr<ID3D12Resource> motion_;
  ComPtr<ID3D12DescriptorHeap> motion_rtv_;
  D3D12_RESOURCE_STATES motion_state_ = D3D12_RESOURCE_STATE_RENDER_TARGET;
  uint64_t motion_frame_ = UINT64_MAX;  // the frame motion_ was cleared for
  // FSR's color input: the scene's color clamped, at the largest render size.
  ComPtr<ID3D12Resource> input_;
  D3D12_RESOURCE_STATES input_state_ = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
  ComPtr<ID3D12RootSignature> pass_signature_;
  ComPtr<ID3D12PipelineState> input_pso_;
  ComPtr<ID3D12PipelineState> alpha_pso_;  // null without typed UAV loads
  // Local change (pgr4 project): the sharpening of the upscaled scene (pgr4_native_sharpen_dlss, _fsr) and
  // the copy of the scene it reads.
  void Sharpen(ID3D12GraphicsCommandList* list);
  ComPtr<ID3D12PipelineState> sharpen_pso_;
  ComPtr<ID3D12Resource> sharpen_src_;
  D3D12_RESOURCE_STATES sharpen_src_state_ = D3D12_RESOURCE_STATE_COPY_DEST;
  ComPtr<ID3D12DescriptorHeap> pass_heap_;
  uint32_t pass_stride_ = 0;
  uint32_t max_width_ = kSceneWidth, max_height_ = 0;  // Initialize's, from the render height
  uint32_t render_width_ = kSceneWidth, render_height_ = 0;
  std::optional<DynamicResolution> dynamic_;  // with --pgr4_native_upscaler_target_fps
  uint32_t mip_bias_quarters_ = 0;
  uint64_t frame_ = 0;
  uint64_t upscaled_frame_ = UINT64_MAX;
  bool upscaled_ = false;  // the frame's Upscale succeeded
  uint64_t last_ns_ = 0;
  float frame_ms_ = 0.0f;
  int32_t phase_count_ = 0;
  float jitter_[2] = {};
  bool reset_ = true;
  bool upscaled_reset_ = false;  // reset_ as the frame's Upscale used it (FrameGuides)
  bool debug_view_ = false;
  bool debug_context_ = false;  // context_ has debug visualization
  // DLSS in place of FSR (local change): the options last given to Streamline, as their render
  // and output sizes; 0 none yet.
  bool dlss_ = false;
  uint64_t dlss_options_ = 0;
  uint64_t DlssOptionsKey() const;
  bool dlss_made_ = false, dlss_failed_ = false;  // dlss_made(), dlss_failed()
  std::string dlss_mode_, dlss_preset_;
  // XeSS in place of FSR (local addition, branch xe): its context (xess_context_handle_t), quality
  // mode (xess_quality_settings_t), init flags, the velocity scale last set, the least render
  // height of its range, and a zero responsive mask for the frames without the reactive mask.
  bool xess_ = false;
  void* xess_context_ = nullptr;
  int xess_quality_ = 0;
  uint32_t xess_flags_ = 0;
  uint32_t xess_velocity_[2] = {};
  uint32_t xess_min_height_ = 0;
  ComPtr<ID3D12Resource> xess_zero_mask_;
  // SetViewProjection's rows (column vectors: clip = rows . world), and the last ones DLSS used.
  float view_projection_[16] = {};
  uint64_t view_projection_frame_ = UINT64_MAX;
  float previous_view_projection_[16] = {};
  bool has_previous_view_projection_ = false;
  // UpdateCamera's results (row-major, row vectors).
  float view_to_clip_[16] = {}, clip_to_view_[16] = {};
  float world_to_view_[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};  // branch xe
  float clip_to_prev_clip_[16] = {}, prev_clip_to_clip_[16] = {};
  float camera_pos_[3] = {}, camera_right_[3] = {1, 0, 0}, camera_up_[3] = {0, 1, 0},
        camera_fwd_[3] = {0, 0, 1};
  // FillMotion's pass (null without typed UAV loads of kMotionFormat: no fill, motion cleared to 0).
  ComPtr<ID3D12RootSignature> fill_signature_;
  ComPtr<ID3D12PipelineState> fill_pso_;
  // DLSS's depth (local change): the scene's as R32_FLOAT, not the typeless depth-stencil format.
  ComPtr<ID3D12PipelineState> depth_copy_pso_;
  ComPtr<ID3D12Resource> dlss_depth_;
  D3D12_RESOURCE_STATES dlss_depth_state_ = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
  // The reactive mask (local change): the scene's color before its transparents
  // (SnapshotOpaque), then the mask in its channels (reactive_pso_, at the render size).
  ComPtr<ID3D12PipelineState> reactive_pso_, reactive_show_pso_;
  ComPtr<ID3D12Resource> opaque_;
  D3D12_RESOURCE_STATES opaque_state_ = D3D12_RESOURCE_STATE_COPY_DEST;
  uint64_t opaque_frame_ = UINT64_MAX;  // the frame of the copy; UINT64_MAX: none
  bool reactive_ = false;               // this frame's Upscale made the mask
  // Local change (pgr4 project): FSR's frame generation from a render size above the screen's
  // (a draw resolution scale past it), which it is not made for (its generated frames came out
  // wrong, blurred, as the camera moved): the depth and motion reduced to a size within the
  // screen's for it (kFgReduceHlsl), at fg_size_; the replaced ones kept until the GPU is past them.
  // Returns false (Prepare given the full size) without the pass.
  bool ReduceForFrameGeneration(ID3D12GraphicsCommandList* list, RenderTarget* depth,
                                uint32_t width, uint32_t height);
  ComPtr<ID3D12RootSignature> fg_reduce_signature_;
  ComPtr<ID3D12PipelineState> fg_reduce_pso_;
  ComPtr<ID3D12Resource> fg_depth_, fg_motion_;
  D3D12_RESOURCE_STATES fg_state_ = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
  uint32_t fg_size_[2] = {};
  std::vector<std::pair<uint64_t, ComPtr<ID3D12Resource>>> fg_retired_;
  // DumpMotion's.
  ComPtr<ID3D12PipelineState> camera_motion_pso_;
  ComPtr<ID3D12Resource> dump_camera_, dump_readback_[2];
  D3D12_RESOURCE_STATES dump_camera_state_ = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
  D3D12_PLACED_SUBRESOURCE_FOOTPRINT dump_layout_ = {};
  uint64_t dump_pending_ = UINT64_MAX;
  uint32_t dump_width_ = 0, dump_height_ = 0, dumps_ = 0;
  float dump_matrix_[16] = {};
};

// A camera cut the game made (--pgr4_native_game_camera_cuts), from its camera's update (the
// game's thread): the first frame drawn from that eye (world, within 25 cm) restarts DLSS, FSR and
// frame generation's history. why: a few words for the log. again: the camera updated again in
// the frame of the last cut noted, whose eye becomes this one (the frame is drawn from the last).
void NoteGameCameraCut(const float eye[3], const char* why, bool again = false);

}  // namespace pgr4::native
