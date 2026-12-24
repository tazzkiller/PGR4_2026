// pgr4-native PGR4 native renderer, local addition (pgr4 project, 20/12/2026, Tazz: « implémente-le
// et ajoute l'option »): DLSS 5's Neural Rendering (--pgr4_native_dlss5), with DLSS as the upscaler.
//
// Where: on the finished image, after the game's last opaque composite into the front buffer's
// surface (its tone map, 6B06B8CDADD9CCBF) and before the HUD's first blended draw (hudless.h sees
// the same place), so the model gets a display image without HUD, and frame generation's HUD-less
// image has its result. A frame without HUD: at the front buffer's resolve. The menus' 3D scene
// (20/12/2026, Tazz: « Oui, au menu aussi », pgr4_native_dlss5_menus): the game copies its tone
// mapped image into a k_8_8_8_8 texture and draws the menu over it (a race copies no color there):
// before that copy, so never over the menu's text. The model's guides are
// the upscaler's motion vectors and depth of the frame (Upscaler::frame_guides).
//
// Or before the upscale (pgr4_native_dlss5_before_upscale, 21/12/2026, Tazz: « Neural Rendering
// before Upscale faudrait aussi que tu implementes ca »): on the scene at its render size, DLSS then
// enlarging the result (ApplyBefore, from Upscaler::Upscale). The scene is linear there: the model
// gets it as the game's own tone map shows it (its light times c35.y x c154.x / (epsilon + the
// adapted luminance), read off that shader's draw), its highlights rolled off, and its answer goes
// back to the scene's units over the untouched scene, highlights kept.
//
// The model: nvngx_dlssnr.dll beside the executable, put there by the player; nothing of it is
// shipped. Offered on an RTX 40 or 50 only (NVAPI's architecture). NVIDIA published no header for it (Streamline 2.14.16 only names the feature), so the
// parameters' names, the settings, their ranges and defaults, and the way its answer is put over
// the image are those of the public integration, OptiScaler's pull request 1116, read for its facts;
// the luminance rule is RenoDX's (MIT, Copyright (c) 2025 Carlos Lopez Jr., licenses\).
//
// Threading: the thread that records the frames (NativeRenderer::Execute*).
#pragma once

#include "render_targets.h"
#include "resolve.h"

#include <d3d12.h>
#include <wrl/client.h>

#include <cstdint>
#include <initializer_list>
#include <map>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace pgr4::native {

class D3D12Device;
class GpuTimer;
class Upscaler;

class NeuralRendering {
 public:
  explicit NeuralRendering(D3D12Device& device) : device_(device) {}
  ~NeuralRendering();
  NeuralRendering(const NeuralRendering&) = delete;
  NeuralRendering& operator=(const NeuralRendering&) = delete;

  // At the renderer's start, before Available: whether its adapter is an RTX 40 or 50.
  static void Detect(ID3D12Device* device);
  // An RTX 40 or 50 (Tazz, 20/12/2026), and both files beside the executable (looked for once).
  static bool Available();
  static bool RightGpu();

  // Once a frame, before its draws: whether it runs on this one; the model's memory given back
  // once it is switched off.
  // `resolver`: where the game's adapted luminance is (ApplyBefore).
  void BeginFrame(uint64_t frame, const Upscaler* upscaler, const Resolver* resolver);
  // Every draw: true at the first blended one into the front buffer's surface after the frame's
  // last opaque composite, where Apply goes (before it).
  // `ps`: its pixel shader's hash (the probe's).
  bool AtDraw(const uint32_t* regs, uint64_t ps);
  // A draw into the front buffer's surface.
  bool IsFront(const uint32_t* regs) const;
  // Every resolve, before it: true at the front buffer's when no HUD was drawn, and at a menu's
  // copy of its finished scene (Apply then).
  bool AtResolve(const ResolveParams& p);
  void OnSwap(uint32_t front_base);
  // Records the model's pass over the front buffer's surface into `list` (the real command list,
  // not the recorder). The caller forgets the list's state after it.
  void Apply(ID3D12GraphicsCommandList* list, RenderTargets& targets, Upscaler& upscaler,
             GpuTimer* timer);

  // Whether this frame's scene goes through the model before DLSS (pgr4_native_dlss5_before_upscale).
  // In the photo mode always (pgr4_native_dlss5_photo_before, local change, 23/12/2026).
  bool Before() const { return active_ && before_; }
  // The last frame (NativeRenderer::frame_index) the model ran on: the photo effects' probe (draw.cpp).
  static uint64_t RanFrame();
  // The model's pass over the scene DLSS is about to take, `scene` (RGBA16F, linear, `width` x
  // `height` texels of it; NON_PIXEL_SHADER_RESOURCE in and out), with DLSS's own depth and motion.
  // Whatever fails, the scene is left as it is. The list's compute state changes.
  void ApplyBefore(ID3D12GraphicsCommandList* list, ID3D12Resource* scene, ID3D12Resource* depth,
                   ID3D12Resource* motion, uint32_t width, uint32_t height, bool reset,
                   GpuTimer* timer);

  // Whether the model's image is the one shown, the occlusion (SceneEffects) then left out
  // whatever its setting, which stays as it is (pgr4_native_dlss5_alone; Tazz, 20/12/2026). From
  // its first image to the frame it is off for.
  static bool Alone();
  // Whether the model's image is the one shown, whatever that setting (23/12/2026, the cars' flares
  // of their own under it: shader_replace.cpp pgr4_native_tune_flare_car_dlss5).
  static bool Shown();
  // The sharpening (Upscaler::Sharpen) left out too: no longer (Tazz, 21/12/2026), only with
  // pgr4_native_dlss5_sharpen off.
  static bool SharpeningOut();
  // The probe's: one of the two ran.
  static void CountOther(bool sharpening);

  // For the overlay.
  struct Status {
    bool running = false, failed = false, before = false;
    uint32_t width = 0, height = 0, work_width = 0, work_height = 0;
    uint32_t guide_width = 0, guide_height = 0;
    double create_ms = 0.0;
    uint32_t memory_mb = 0;  // the video memory its creation took
    std::string text;        // why it failed
  };
  static const Status& status();
  static void Retry();  // after a failure

 private:
  template <typename T>
  using ComPtr = Microsoft::WRL::ComPtr<T>;

  // What the model is built for: another value, built again.
  struct Build {
    uint32_t width = 0, height = 0;
    int32_t preset = 0, style = 0, skin_mask = 1;
    float intensity = 1.0f, structure = 1.0f, tone = 1.0f, skin = -1.0f;
    bool before = false;  // where it runs: its history is of another image
    bool operator==(const Build&) const = default;
  };
  struct Texture {
    ComPtr<ID3D12Resource> resource;
    D3D12_RESOURCE_STATES state = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;
    uint32_t width = 0, height = 0;
  };

  // The game's exposure, off its last tone map (6B06B8CDADD9CCBF, 9EC24A9798A62466).
  struct Exposure {
    float gain = 0.0f, epsilon = 0.0f;  // c35.y x c154.x; c255.z or c253.w
    uint32_t luminance = 0, scene = 0;  // guest addresses: the adapted luminance (tf1), tf0
    uint64_t frame = UINT64_MAX;
  };
  struct Constants;
  using View = std::pair<ID3D12Resource*, DXGI_FORMAT>;
  // What the model runs on.
  struct Job {
    View source;                      // the image, readable
    View luminance = {};              // before the upscale: the adapted luminance
    uint32_t width = 0, height = 0;   // the image's
    ID3D12Resource *depth = nullptr, *motion = nullptr;
    uint32_t guide_width = 0, guide_height = 0;
    bool reset = false;
  };

  void ReadExposure(const uint32_t* regs, uint64_t ps);
  // The model as the settings ask for an image of this size, and its textures; false: not now.
  bool Prepare(uint32_t width, uint32_t height);
  Constants Settings() const;
  // The image copied, brought to the model's size, the model run, its probe; false: failed.
  bool RunModel(ID3D12GraphicsCommandList* list, const Job& job, Constants& c, GpuTimer* timer);
  Texture& Got() { return reduced_ ? small_ : image_; }
  void Bind(ID3D12GraphicsCommandList* list);
  D3D12_GPU_DESCRIPTOR_HANDLE Views(std::initializer_list<View> srvs, ID3D12Resource* uav);
  void Dispatch(ID3D12GraphicsCommandList* list, ID3D12PipelineState* pso,
                D3D12_GPU_DESCRIPTOR_HANDLE table, Constants& c, uint32_t width, uint32_t height,
                uint32_t group);
  void Running(const Job& job, int format);
  void Note(char what, uint64_t value);  // the probe's order of the frame
  bool Composed() const;
  bool CreatePasses();
  bool Ensure(Texture& t, uint32_t width, uint32_t height);
  void To(ID3D12GraphicsCommandList* list, Texture& t, D3D12_RESOURCE_STATES after);
  ID3D12PipelineState* ApplyPipeline(DXGI_FORMAT format);
  bool LoadModel();
  bool CreateFeature(const Build& want);
  void ReleaseFeature();
  void WaitQueue();
  void Fail(std::string why);
  void SetTuning(const Build& b);
  void ReadProbe(uint32_t slot);
  // The probe's dips in time: each zone's light before and after the model, a frame darker than
  // both the eight before it and the eight after.
  void Dips(const uint32_t* zones, uint64_t frame, bool reset, double texels);
  bool EnsureProbe();

  D3D12Device& device_;
  const Resolver* resolver_ = nullptr;
  bool before_ = false;   // this frame's place: before the upscale
  bool photo_ = false;    // this frame's place is the photo mode's (pgr4_native_dlss5_photo_before)
  bool reduced_ = false;  // the model at another size than the image
  uint32_t pass_ = 0;     // Views: the frame's next descriptors
  Exposure exposure_;
  uint64_t luminance_seq_ = 0;  // the probe's: the luminance image's last write seen
  uint32_t no_exposure_ = 0, stale_exposure_ = 0, still_luminance_ = 0, scene_bias_ = 0;
  bool active_ = false, passes_ready_ = false, passes_failed_ = false;
  uint64_t frame_ = 0;
  uint64_t applied_frame_ = UINT64_MAX;  // the model ran (its history is the frame before's)
  bool done_ = false;                    // this frame's place was reached
  bool race_ = false;  // a race's, the garage's, a replay's or photo screen (else a menu's)
  std::optional<ResolveParams> front_;   // the last frame's resolve into its front buffer
  std::optional<ResolveParams> scene_;   // a menu's copy of its scene, this frame: Apply's surface
  std::string order_, order_logged_[2];  // Note, the last one logged for a menu and a race
  uint32_t orders_logged_ = 0;
  ResolveParams last_resolve_;
  uint32_t composites_ = 0, composites_last_ = 0;
  uint32_t late_composites_ = 0, at_resolve_ = 0, frames_ = 0, ran_ = 0, active_frames_ = 0;  // the probe's

  void* handle_ = nullptr;
  Build built_, wanted_;
  uint64_t wanted_since_ns_ = 0;
  bool reset_ = true;

  ComPtr<ID3D12RootSignature> compute_signature_, draw_signature_;
  ComPtr<ID3D12PipelineState> copy_pso_, shrink_pso_, probe_pso_, copy_before_pso_,
      compose_pso_, probe_before_pso_, look_pso_, probe_look_pso_;
  ComPtr<ID3DBlob> draw_vs_, draw_ps_;
  std::map<DXGI_FORMAT, ComPtr<ID3D12PipelineState>> draw_psos_;
  ComPtr<ID3D12DescriptorHeap> heap_;
  uint32_t stride_ = 0;
  Texture image_, small_, answer_;  // the finished image, at the model's size if smaller; its answer
  Texture result_;                  // before the upscale: the scene with it
  // Its answer with what it changed reshaped (pgr4_native_dlss5_look_*), and whether this frame's is.
  Texture looked_;
  bool look_ = false;
  uint64_t looked_frames_ = 0;  // the probe's
  Texture& Answer() { return look_ ? looked_ : answer_; }
  std::vector<std::pair<uint64_t, ComPtr<ID3D12Resource>>> retired_;
  ComPtr<ID3D12Fence> fence_;
  uint64_t fence_value_ = 0;

  ComPtr<ID3D12Resource> probe_, probe_zero_, probe_read_;
  bool probe_pending_[4] = {};
  uint64_t probe_frame_[4] = {};
  bool probe_reset_[4] = {};
};

}  // namespace pgr4::native
