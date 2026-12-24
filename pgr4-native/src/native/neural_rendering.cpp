// pgr4-native PGR4 native renderer, local addition (pgr4 project, 20/12/2026): see
// neural_rendering.h.
#include "neural_rendering.h"

#include "d3d12_device.h"
#include "gpu_timer.h"
#include "streamline.h"
#include "upscaler.h"
#include "volumetrics.h"  // g_pgr4_scene_view, g_pgr4_split_rows

#include <nvsdk_ngx_defs.h>
#include <nvsdk_ngx_params.h>

#include <nvapi.h>

#include <rex/cvar.h>
#include <rex/graphics/registers.h>
#include <rex/graphics/xenos.h>
#include <rex/logging.h>

#include <d3dcompiler.h>
#include <dxgi1_4.h>

#include <algorithm>
#include <atomic>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <initializer_list>

// On by default: Tazz's recorded choice of 20/12/2026, as the style; nothing without the player's
// file.
// Off until the player chooses it (Tazz, 20/12/2026).
REXCVAR_DEFINE_BOOL(pgr4_native_dlss5, false, "PGR4 native",
                    "DLSS 5's Neural Rendering over the finished image, under the HUD, with DLSS as "
                    "the upscaler and nvngx_dlssnr.dll beside the game; read at each frame");
// The settings, their ranges and defaults: the public integration's (neural_rendering.h), but for
// Tazz's own values (21/12/2026, « enregistre-les comme valeurs par défaut »): guard 4.5, preset 1,
// style 0, tone 1, and look darken 0.7, hue 0.5, shadows 0.5. A pgr4.toml with the former ones is
// brought up to date by Pgr4MigrateSettings (src/pgr4_profile.cpp, version 18); the overlay's button
// sets the same.
REXCVAR_DEFINE_INT32(pgr4_native_dlss5_resolution, 100, "PGR4 native",
                     "DLSS 5: the size the model works at, in percent of the image's")
    .range(25, 100);
REXCVAR_DEFINE_INT32(pgr4_native_dlss5_enlarge, 1, "PGR4 native",
                     "DLSS 5: below 100 %, the model's answer enlarged (0) or only what it changed, "
                     "put over the full image (1)")
    .range(0, 1);
REXCVAR_DEFINE_DOUBLE(pgr4_native_dlss5_detail, 1.0, "PGR4 native",
                      "DLSS 5: how much of the model's light and detail is put over the image")
    .range(0.0, 2.0);
REXCVAR_DEFINE_DOUBLE(pgr4_native_dlss5_colour, 0.0, "PGR4 native",
                      "DLSS 5: how much of the model's colour is kept (0: its light only)")
    .range(0.0, 1.0);
REXCVAR_DEFINE_DOUBLE(pgr4_native_dlss5_guard, 2.0, "PGR4 native",
                      "DLSS 5: the most a pixel is brightened or darkened, as a ratio")
    .range(1.0, 8.0);
REXCVAR_DEFINE_INT32(pgr4_native_dlss5_preset, 1, "PGR4 native",
                     "DLSS 5: the model's preset (0: its own default, the light one; 1: the full one)")
    .range(0, 3);
REXCVAR_DEFINE_INT32(pgr4_native_dlss5_style, 0, "PGR4 native",
                     "DLSS 5: the model's style (0 default, 1 natural, 2 cinematic)")
    .range(0, 2);
REXCVAR_DEFINE_DOUBLE(pgr4_native_dlss5_intensity, 2.0, "PGR4 native", "DLSS 5: Intensity")
    .range(0.0, 2.0);
REXCVAR_DEFINE_DOUBLE(pgr4_native_dlss5_structure, 1.15, "PGR4 native",
                      "DLSS 5: LocalStructureStrength")
    .range(0.0, 2.0);
// 0 on 20/12/2026 (at 1 the model darkened the fog and the road by moments, the image by 4 % on the
// whole; 0.3 % at 0, the same race); 1 then 1.35 with the look's darken below 1 (Tazz's settings,
// 21/12/2026).
REXCVAR_DEFINE_DOUBLE(pgr4_native_dlss5_tone, 1.35, "PGR4 native", "DLSS 5: LocalToneStrength")
    .range(0.0, 2.0);
REXCVAR_DEFINE_DOUBLE(pgr4_native_dlss5_skin, -1.0, "PGR4 native",
                      "DLSS 5: SkinStructureStrength (-1: as the local structure)")
    .range(-1.0, 2.0);
REXCVAR_DEFINE_BOOL(pgr4_native_dlss5_skin_mask, true, "PGR4 native",
                    "DLSS 5: UseAutoMask, the model finds the skin by itself");
REXCVAR_DEFINE_DOUBLE(pgr4_native_dlss5_motion, 1.0, "PGR4 native",
                      "DLSS 5: the motion vectors given to the model times this (1: as DLSS gets "
                      "them)")
    .range(0.0, 2.0);
REXCVAR_DEFINE_BOOL(pgr4_native_dlss5_alone, true, "PGR4 native",
                    "While DLSS 5 runs, no ambient occlusion (GTAO) nor sharpening (but for "
                    "pgr4_native_dlss5_sharpen), whatever their settings, which are not changed; "
                    "read at each frame");
REXCVAR_DEFINE_BOOL(pgr4_native_dlss5_sharpen, true, "PGR4 native",
                    "While DLSS 5 runs, the upscaler's sharpening stays, at its own setting "
                    "(pgr4_native_sharpen_dlss); read at each frame");
REXCVAR_DEFINE_BOOL(pgr4_native_dlss5_menus, true, "PGR4 native",
                    "DLSS 5 over the menus' 3D scene too, under their text; read at each frame");
// On (21/12/2026, Tazz: « tu l'actives de base »); the public integration's (RunBeforeSR) is off.
REXCVAR_DEFINE_BOOL(pgr4_native_dlss5_before_upscale, true, "PGR4 native",
                    "DLSS 5 on the scene at its render size, before DLSS enlarges it (cheaper with "
                    "DLSS below its native mode; what the game draws after its scene is not in it), "
                    "not on the finished image; read at each frame");
// Local change (23/12/2026, Tazz: the photo mode's focus looking odd): on the finished image the model
// comes after the photo mode's own effects (its motion blur 27A3898925DDCAF7, its focus
// 63995FAA5051473E, its grain and tunnel 9EC24A9798A62466) and draws detail again where they had
// blurred. In the photo mode only, it goes before the upscale, so before all of them; the player's
// choice above everywhere else. Read at each frame.
REXCVAR_DEFINE_BOOL(pgr4_native_dlss5_photo_before, true, "PGR4 native",
                    "DLSS 5 in the photo mode: always on the scene before the upscale, so before "
                    "the photo's blur, focus and grain, whatever pgr4_native_dlss5_before_upscale "
                    "says (off: that setting there too)");
// The game's view mode (its view camera's +496, pgr4_hooks.cpp sub_827D4688): 513 (0x201) from the
// photo mode's start (PhotoMode.Start, sub_825DF530) to its end (sub_825DF6C8), its shutter's 36
// sub-images included, where that camera is not updated. From the cockpit the photo mode has another
// view (260): since 24/12/2026 the photo mode is the game's own mark (pgr4_native_photo_any_view,
// src/pgr4_hooks.cpp Pgr4PhotoModeActive), which holds in the shutter too.
extern std::atomic<uint32_t> g_pgr4_view_mode;  // draw.cpp
constexpr uint32_t kPhotoViewMode = 513;
REXCVAR_DECLARE(bool, pgr4_native_photo_any_view);  // draw.cpp
bool Pgr4PhotoModeActive();
// What the model changed, reshaped (21/12/2026, Tazz: RenoDX's options, « Oui, ajoute-les »): RenoDX's
// look stage (MIT, its look_common.hlsli), its gains and ranges (its defaults: 1); all at 1, the pass
// is not run. Not its bands, limits, halo suppression nor stabilizer. Read at each frame.
REXCVAR_DEFINE_BOOL(pgr4_native_dlss5_look, true, "PGR4 native",
                    "DLSS 5: what the model changed reshaped by the settings below (off, or all at "
                    "1: its answer as it is); read at each frame");
REXCVAR_DEFINE_DOUBLE(pgr4_native_dlss5_look_strength, 1.0, "PGR4 native",
                      "DLSS 5: the whole change the model made, in stops (0 takes it away)")
    .range(0.0, 2.0);
REXCVAR_DEFINE_DOUBLE(pgr4_native_dlss5_look_brighten, 1.0, "PGR4 native",
                      "DLSS 5: how much of what the model brightened is kept")
    .range(0.0, 2.0);
REXCVAR_DEFINE_DOUBLE(pgr4_native_dlss5_look_darken, 0.8, "PGR4 native",
                      "DLSS 5: how much of what the model darkened is kept")
    .range(0.0, 2.0);
REXCVAR_DEFINE_DOUBLE(pgr4_native_dlss5_look_saturation, 1.0, "PGR4 native",
                      "DLSS 5: how far the model moves a colour toward or from grey")
    .range(0.0, 2.0);
REXCVAR_DEFINE_DOUBLE(pgr4_native_dlss5_look_hue, 0.5, "PGR4 native",
                      "DLSS 5: how far the model turns the hues")
    .range(0.0, 2.0);
REXCVAR_DEFINE_DOUBLE(pgr4_native_dlss5_look_shadows, 1.0, "PGR4 native",
                      "DLSS 5: the change where the game's image is dark")
    .range(0.0, 2.0);
REXCVAR_DEFINE_DOUBLE(pgr4_native_dlss5_look_midtones, 1.0, "PGR4 native",
                      "DLSS 5: the change in the game's midtones")
    .range(0.0, 2.0);
REXCVAR_DEFINE_DOUBLE(pgr4_native_dlss5_look_highlights, 1.0, "PGR4 native",
                      "DLSS 5: the change where the game's image is bright")
    .range(0.0, 2.0);
REXCVAR_DEFINE_INT32(pgr4_native_dlss5_view, 0, "PGR4 native",
                     "DLSS 5: show (1) what the model gets, (2) its answer alone, (3) what it "
                     "changed, times 20 around grey")
    .range(0, 3);
REXCVAR_DEFINE_INT32(pgr4_native_dlss5_compare, 0, "PGR4 native",
                     "DLSS 5: compare without and with it: 1 side by side, 2 one image cut in two")
    .range(0, 2);
REXCVAR_DEFINE_DOUBLE(pgr4_native_dlss5_split, 0.5, "PGR4 native",
                      "DLSS 5: where the compared image is cut")
    .range(0.0, 1.0);
REXCVAR_DEFINE_BOOL(pgr4_native_dlss5_probe, true, "PGR4 native",
                    "Development: what the model did, in values, every 2 s (the capture dir set "
                    "only)");
REXCVAR_DECLARE(int32_t, pgr4_native_dlss_mvec_sign_x);  // upscaler.cpp
REXCVAR_DECLARE(int32_t, pgr4_native_dlss_mvec_sign_y);

bool Pgr4GtaoScreen();                // src/pgr4_menu.cpp: a race's, a replay's or photo screen
extern std::atomic<bool> g_pgr4_dev;  // draw.cpp: the development build's probes

namespace pgr4::native {

bool OriginalLook();

namespace {

constexpr int kFeature = 18;  // NGX's id of Neural Rendering
// Streamline's own temporary application id (its internal.h, kTemporaryAppId).
constexpr unsigned long long kAppId = 100721531ull;
constexpr uint32_t kSrvs = 4, kUavs = 1, kViews = kSrvs + kUavs, kPasses = 7;
constexpr uint32_t kZonesX = 32, kZonesY = 18, kZones = kZonesX * kZonesY;  // the shader's too
constexpr uint32_t kBeforeWord = 16 + kZones * 2;  // after each zone's light, in and out
constexpr uint32_t kLookWord = kBeforeWord + 16;    // after PROBE_BEFORE's, PROBE_LOOK's
constexpr uint32_t kProbeWords = kLookWord + 16;
// The input pass of the upscaler (upscaler.cpp) holds the scene's light to this.
constexpr float kSceneMost = 31.875f;
// The game's final composites with its exposure, read in full (work\shaders\*.ps.txt): both show
// the scene (tf0) times c35.y x c154.x / (epsilon + tf1.x), the bloom and the grain added after.
constexpr uint64_t kToneMap = 0x6B06B8CDADD9CCBFull, kToneMapFilter = 0x9EC24A9798A62466ull;
constexpr DXGI_FORMAT kFormat = DXGI_FORMAT_R16G16B16A16_FLOAT;
constexpr D3D12_RESOURCE_STATES kRead = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE,
                                kReadAll = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE |
                                           D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE,
                                kWrite = D3D12_RESOURCE_STATE_UNORDERED_ACCESS;

constexpr char kHlsl[] = R"(
cbuffer C : register(b0) {
  uint2 size; uint2 source_size;
  float detail, colour, guard, split_at;
  uint view, compare, enlarge, small_model;
  float exposure, epsilon, most, unused;
  float look_strength, look_brighten, look_darken, look_saturation;
  float look_hue, look_shadows, look_midtones, look_highlights;
};
Texture2D<float4> t0 : register(t0);  // the image as the model got it
Texture2D<float4> t1 : register(t1);  // the model's answer
Texture2D<float4> t2 : register(t2);  // the whole finished image
Texture2D<float4> t3 : register(t3);  // before the upscale: the game's adapted luminance
SamplerState smooth : register(s0);
static const float3 kLuma = float3(0.2126, 0.7152, 0.0722);

// Before the upscale: the scene's units to what the game's tone map shows; 0: no exposure to go by.
float Gain() {
  float g = exposure / (epsilon + t3.Load(int3(0, 0, 0)).r);
  return g > 1e-6 && g < 1e6 ? g : 0.0;
}
// The highlights rolled off above 0.75 by their luminance, then by their highest channel, so that
// a color keeps its hue (the public integration's soft knee for a linear image).
float3 SoftKnee(float3 c) {
  float l = dot(c, kLuma);
  if (l > 0.75) c *= (0.75 + 0.25 * (1.0 - exp(-(l - 0.75) / 0.25))) / l;
  return c / max(max(c.r, max(c.g, c.b)), 1.0);
}
// The model's answer over the untouched image `whole` (both as shown), what the model got being
// `got`: RenoDX's rule, darker than the model's input, its light in proportion; brighter, what the
// input had not added on top of the model's.
float3 Over(float3 whole, float3 got, float3 model) {
  model = max(model, 0.0);
  float l = dot(whole, kLuma), l_got = dot(got, kLuma), l_model = dot(model, kLuma);
  float3 with = whole;
  if (l_model > 1e-5) {
    float k = l < l_got ? l / max(l_got, 1e-6) : (l_model + (l - l_got)) / l_model;
    with = lerp(whole, model * k, saturate(detail));
  }
  float ratio = (dot(with, kLuma) + 1.0 / 512.0) / (l + 1.0 / 512.0);
  float wanted = detail > 1.0 ? pow(max(ratio, 1e-6), detail) : ratio;
  float held = clamp(wanted, 1.0 / max(guard, 1.0), max(guard, 1.0));
  with *= held / max(ratio, 1e-6);
  return lerp(whole * held, with, colour);
}

#if defined(LOOK) || defined(PROBE_LOOK)
// RenoDX's look stage (MIT, Copyright (c) 2025 Carlos Lopez Jr.: codec_math.hlsli, look_common.hlsli,
// look_compose), without its bands, limits, halo and history, which are the identity at its defaults:
// the model's edit in stops, its light and its colour apart, each times its gain.
static const float3 kW = float3(0.212639, 0.715169, 0.072192);
static const float kRatioFloor = 1.0 / 1024.0;
static const float kLog2Grey = -2.4739312;  // log2(0.18)
float3 SrgbEncode(float3 c) {
  c = saturate(c);
  return c <= 0.0031308 ? c * 12.92 : 1.055 * pow(c, 1.0 / 2.4) - 0.055;
}
float3 SrgbDecode(float3 c) {
  c = saturate(c);
  return c <= 0.04045 ? c / 12.92 : pow((c + 0.055) / 1.055, 2.4);
}
struct Edit {
  float3 n, lp, e;  // the answer, linear; log2 of what the model got; the edit
  float a;          // its light
  float3 c;         // its colour, dot(kW, c) = 0
  float i, t;       // log2 of the input's luminance; the trust near black
};
Edit ReadEdit(float3 got, float3 answer) {
  Edit x;
  const float3 p = SrgbDecode(got);
  x.n = SrgbDecode(answer);
  x.lp = log2(max(p, kRatioFloor));
  x.e = log2(max(x.n, kRatioFloor)) - x.lp;
  x.a = dot(kW, x.e);
  x.c = x.e - x.a;
  x.i = log2(max(dot(kW, p), kRatioFloor));
  x.t = smoothstep(1.0 / 1024.0, 1.0 / 64.0, max(p.x, max(p.y, p.z)));
  return x;
}
float2 Zones(float i) {  // the shadows' part and the highlights'
  const float l = i - kLog2Grey;
  return float2(1.0 - smoothstep(-3.5, -1.5, l), smoothstep(0.5, 2.5, l));
}
float3 Shape(Edit x) {
  float a = look_brighten * max(x.a, 0.0) + look_darken * min(x.a, 0.0);
  const float3 o = x.lp - dot(kW, x.lp);
  const float oo = dot(kW, o * o);
  const float3 c_r = (dot(kW, x.c * o) / max(oo, 1e-6)) * o, c_t = x.c - c_r;
  const float s = smoothstep(0.05, 0.25, sqrt(oo));
  const float3 c = s * (look_saturation * c_r + look_hue * c_t) + (1.0 - s) * look_saturation * x.c;
  const float2 z = Zones(x.i);
  const float g = look_strength * (z.x * look_shadows + (1.0 - z.x - z.y) * look_midtones +
                                   z.y * look_highlights);
  return (a + c) * g;
}
float3 Look(Edit x) { return SrgbEncode(x.n * exp2(x.t * (Shape(x) - x.e))); }
#endif

#ifdef LOOK
RWTexture2D<float4> o : register(u0);
[numthreads(8, 8, 1)] void main(uint2 p : SV_DispatchThreadID) {
  if (any(p >= size)) return;
  o[p] = float4(Look(ReadEdit(t0.Load(int3(p, 0)).rgb, t1.Load(int3(p, 0)).rgb)), 1.0);
}
#endif

#ifdef PROBE_LOOK
// t0 what the model got, t1 its answer, t2 the reshaped one.
RWByteAddressBuffer sums : register(u1);
uint Stops(float v) { return uint(min(abs(v), 8.0) * 256.0); }
[numthreads(8, 8, 1)] void main(uint2 id : SV_DispatchThreadID) {
  uint2 p = id * 4;
  if (any(p >= size)) return;
  const uint at = (32 + 32 * 18 * 2) * 4;
  float3 got = t0.Load(int3(p, 0)).rgb, answer = t1.Load(int3(p, 0)).rgb;
  float3 shown = t2.Load(int3(p, 0)).rgb;
  sums.InterlockedAdd(at, 1);
  if (any((asuint(shown) & 0x7F800000) == 0x7F800000)) { sums.InterlockedAdd(at + 4, 1); return; }
  Edit x = ReadEdit(got, answer), y = ReadEdit(got, shown);
  if (any(abs(shown - Look(x)) > 1.0 / 512.0)) sums.InterlockedAdd(at + 8, 1);
  sums.InterlockedAdd(at + (x.a > 0.0 ? 12 : 20), Stops(x.a));
  sums.InterlockedAdd(at + (y.a > 0.0 ? 16 : 24), Stops(y.a));
  sums.InterlockedAdd(at + 28, Stops(sqrt(dot(kW, x.c * x.c))));
  sums.InterlockedAdd(at + 32, Stops(sqrt(dot(kW, y.c * y.c))));
  float2 z = Zones(x.i);
  sums.InterlockedAdd(at + 36, uint(z.x * 256.0));
  sums.InterlockedAdd(at + 40, uint(z.y * 256.0));
  if (any(shown >= 1.0) && all(answer < 1.0)) sums.InterlockedAdd(at + 44, 1);
}
#endif

#ifdef COPY
RWTexture2D<float4> o : register(u0);
[numthreads(8, 8, 1)] void main(uint2 p : SV_DispatchThreadID) {
  if (all(p < size)) o[p] = float4(saturate(t0.Load(int3(p, 0)).rgb), 1.0);
}
#endif

#ifdef COPY_BEFORE
RWTexture2D<float4> o : register(u0);
[numthreads(8, 8, 1)] void main(uint2 p : SV_DispatchThreadID) {
  if (any(p >= size)) return;
  float g = Gain();
  o[p] = float4(SoftKnee(max(t0.Load(int3(p, 0)).rgb, 0.0) * (g > 0.0 ? g : 1.0)), 1.0);
}
#endif

#ifdef COMPOSE
// t2: the scene, in its own units; the result in them too.
RWTexture2D<float4> o : register(u0);
[numthreads(8, 8, 1)] void main(uint2 p : SV_DispatchThreadID) {
  if (any(p >= size)) return;
  float4 scene = t2.Load(int3(p, 0));
  float g = Gain();
  o[p] = scene;
  float2 uv = (float2(p) + 0.5) / float2(size);
  if (g <= 0.0 || (compare != 0 && uv.x < split_at)) return;
  float3 whole = max(scene.rgb, 0.0) * g, got, model;
  if (small_model) {
    got = t0.SampleLevel(smooth, uv, 0).rgb;
    model = t1.SampleLevel(smooth, uv, 0).rgb;
  } else {
    got = t0.Load(int3(p, 0)).rgb;
    model = t1.Load(int3(p, 0)).rgb;
  }
  float3 edit = model - got, c;
  if (view == 1) c = got;
  else if (view == 2) c = model;
  else if (view == 3) c = saturate(0.5 + edit * 20.0);
  else {
    // The model at a smaller size: what it changed, over the whole image's own detail.
    if (small_model && enlarge == 1) {
      got = SoftKnee(whole);
      model = got + edit;
    }
    c = Over(whole, got, model);
  }
  if (compare != 0 && abs(float(p.x) + 0.5 - split_at * size.x) < 1.0) c = 1.0;
  if (any((asuint(c) & 0x7F800000) == 0x7F800000)) return;
  o[p] = float4(clamp(c / g, 0.0, most), scene.a);
}
#endif

#ifdef PROBE_BEFORE
// t0 the scene, t1 the result, in the scene's units.
RWByteAddressBuffer sums : register(u1);
[numthreads(8, 8, 1)] void main(uint2 id : SV_DispatchThreadID) {
  uint2 p = id * 4;
  if (any(p >= size)) return;
  const uint at = (16 + 32 * 18 * 2) * 4;
  float g = Gain();
  float3 before = t0.Load(int3(p, 0)).rgb, after = t1.Load(int3(p, 0)).rgb;
  sums.InterlockedAdd(at, 1);
  if (g <= 0.0) { sums.InterlockedAdd(at + 4, 1); return; }
  sums.InterlockedMax(at + 24, asuint(g));
  sums.InterlockedMax(at + 28, asuint(max(t3.Load(int3(0, 0, 0)).r, 0.0)));
  if (any((asuint(after) & 0x7F800000) == 0x7F800000)) { sums.InterlockedAdd(at + 8, 1); return; }
  float l = dot(before, kLuma) * g, m = dot(after, kLuma) * g;
  sums.InterlockedAdd(at + 12, uint(clamp(l, 0.0, 4.0) * 1023.0));
  sums.InterlockedAdd(at + 16, uint(clamp(m, 0.0, 4.0) * 1023.0));
  if (max(before.r, max(before.g, before.b)) * g > 1.0) sums.InterlockedAdd(at + 20, 1);
  // Brighter than Over can make it (the guard, plus the 1 / 512 near black, and what 16 bits of
  // float round): never. Darker than one over the guard: a model's answer near black.
  float ratio = (m + 1.0 / 512.0) / (l + 1.0 / 512.0), hold = max(guard, 1.0);
  if (ratio > (hold + 1.0) * 1.02) sums.InterlockedAdd(at + 32, 1);
  if (ratio < 1.0 / (hold * 1.02)) sums.InterlockedAdd(at + 44, 1);
  sums.InterlockedMax(at + 36, asuint(max(max(after.r, after.g), max(after.b, 0.0))));
  sums.InterlockedMax(at + 40, asuint(max(max(before.r, before.g), max(before.b, 0.0))));
}
#endif

#ifdef SHRINK
// The mean of what each texel covers, its borders' texels by the part covered.
RWTexture2D<float4> o : register(u0);
[numthreads(8, 8, 1)] void main(uint2 p : SV_DispatchThreadID) {
  if (any(p >= size)) return;
  float2 scale = float2(source_size) / float2(size);
  float2 a = float2(p) * scale, b = float2(p + 1) * scale;
  int2 first = int2(floor(a)), last = int2(ceil(b)) - 1;
  float3 sum = 0.0;
  float weight = 0.0;
  for (int y = first.y; y <= last.y; ++y)
    for (int x = first.x; x <= last.x; ++x) {
      float2 covered = max(min(b, float2(x, y) + 1.0) - max(a, float2(x, y)), 0.0);
      float w = covered.x * covered.y;
      sum += t0.Load(int3(min(int2(x, y), int2(source_size) - 1), 0)).rgb * w;
      weight += w;
    }
  o[p] = float4(sum / max(weight, 1e-6), 1.0);
}
#endif

#ifdef PROBE
RWByteAddressBuffer sums : register(u1);
[numthreads(8, 8, 1)] void main(uint2 id : SV_DispatchThreadID) {
  uint2 p = id * 4;  // one texel in 16
  if (any(p >= size)) return;
  float3 got = t0.Load(int3(p, 0)).rgb, gave = t1.Load(int3(p, 0)).rgb;
  uint3 bits = asuint(gave) & 0x7F800000;
  sums.InterlockedAdd(0, 1);
  if (any(bits == 0x7F800000)) { sums.InterlockedAdd(4, 1); return; }
  float a = dot(got, kLuma), b = dot(gave, kLuma), d = dot(abs(gave - got), 1.0 / 3.0);
  sums.InterlockedAdd(8, uint(saturate(a) * 1023.0));
  sums.InterlockedAdd(12, uint(clamp(b, 0.0, 4.0) * 1023.0));
  sums.InterlockedAdd(16, uint(min(d, 4.0) * 1023.0));
  if (d > 0.004) sums.InterlockedAdd(20, 1);
  if (d > 0.02) sums.InterlockedAdd(24, 1);
  if (d > 0.1) sums.InterlockedAdd(28, 1);
  if (b < 0.001 && a > 0.02) sums.InterlockedAdd(32, 1);
  float3 high = float3(max(got.r, max(got.g, got.b)), max(gave.r, max(gave.g, gave.b)), 0.0);
  sums.InterlockedAdd(44, uint((high.x - min(got.r, min(got.g, got.b))) * 1023.0));
  sums.InterlockedAdd(48, uint(clamp(high.y - min(gave.r, min(gave.g, gave.b)), 0.0, 4.0) * 1023.0));
  if (high.x >= 1.0) sums.InterlockedAdd(52, 1);
  uint2 z = min(p * uint2(32, 18) / size, uint2(31, 17));
  uint at = 64 + (z.y * 32 + z.x) * 8;
  sums.InterlockedAdd(at, uint(saturate(a) * 1023.0));
  sums.InterlockedAdd(at + 4, uint(clamp(b, 0.0, 4.0) * 1023.0));
  sums.InterlockedMax(36, asuint(max(d, 0.0)));
  sums.InterlockedMax(40, asuint(max(max(gave.r, gave.g), max(gave.b, 0.0))));
}
#endif

#ifdef DRAW
float4 vs(uint id : SV_VertexID) : SV_Position {
  return float4(id == 1 ? 3.0 : -1.0, id == 2 ? -3.0 : 1.0, 0.0, 1.0);
}
float4 ps(float4 pos : SV_Position) : SV_Target {
  float2 uv = pos.xy / float2(size);
  bool without = false, line_here = false;
  if (compare == 1) {
    // Each half shows the whole image, at half its size.
    without = uv.x < 0.5;
    line_here = abs(pos.x - 0.5 * size.x) < 1.0;
    uv = float2(frac(uv.x * 2.0), (uv.y - 0.5) * 2.0 + 0.5);
    if (uv.y < 0.0 || uv.y > 1.0) return 0.0;
  } else if (compare == 2) {
    without = uv.x < split_at;
    line_here = abs(pos.x - split_at * size.x) < 1.0;
  }
  if (line_here) return 1.0;
  float3 whole = compare == 1 ? t2.SampleLevel(smooth, uv, 0).rgb : t2.Load(int3(pos.xy, 0)).rgb;
  if (without) return float4(whole, 1.0);
  float3 got = t0.SampleLevel(smooth, uv, 0).rgb;
  float3 model = t1.SampleLevel(smooth, uv, 0).rgb;
  float3 edit = model - got;
  if (view == 1) return float4(got, 1.0);
  if (view == 2) return float4(model, 1.0);
  if (view == 3) return float4(saturate(0.5 + edit * 20.0), 1.0);
  // The model at a smaller size: what it changed, over the whole image's own detail.
  if (small_model && enlarge == 1) {
    got = whole;
    model = whole + edit;
  }
  return float4(saturate(Over(whole, got, model)), 1.0);
}
#endif
)";

using LoadFn = unsigned long (*)(const wchar_t*);
using InitFn = int (*)(unsigned long long, const wchar_t*, ID3D12Device*, int, const void*);
using CreateFn = int (*)(ID3D12GraphicsCommandList*, int, void*, void**);
using EvaluateFn = int (*)(ID3D12GraphicsCommandList*, void*, void*);
using ReleaseFn = int (*)(void*);

// The model's library, loaded once for the process's life.
struct Model {
  bool loaded = false;
  InitFn init = nullptr;
  CreateFn create = nullptr;
  EvaluateFn evaluate = nullptr;
  ReleaseFn release = nullptr;
  NVSDK_NGX_Parameter* params = nullptr;  // the driver core's own block
} g_model;

NeuralRendering::Status g_status;
std::atomic<bool> g_retry{false};
std::atomic<bool> g_right_gpu{false};
std::atomic<uint64_t> g_ran_frame{UINT64_MAX};  // RanFrame
std::atomic<bool> g_shown{false};             // the model's image is the one shown (Alone)
std::atomic<uint32_t> g_others[2] = {};       // CountOther: occlusion, sharpening

const std::filesystem::path& Folder() {
  static const std::filesystem::path folder = [] {
    wchar_t exe[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    return std::filesystem::path(exe).parent_path();
  }();
  return folder;
}
constexpr wchar_t kModelFile[] = L"nvngx_dlssnr.dll", kRelayFile[] = L"nvngx.dll_pgr4.dll";

uint64_t Now() {
  return uint64_t(std::chrono::duration_cast<std::chrono::nanoseconds>(
                      std::chrono::steady_clock::now().time_since_epoch())
                      .count());
}

// The bytes of video memory this process uses on the device's adapter.
uint64_t VideoMemory(ID3D12Device* device) {
  Microsoft::WRL::ComPtr<IDXGIFactory4> factory;
  Microsoft::WRL::ComPtr<IDXGIAdapter3> adapter;
  DXGI_QUERY_VIDEO_MEMORY_INFO info = {};
  if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory))) ||
      FAILED(factory->EnumAdapterByLuid(device->GetAdapterLuid(), IID_PPV_ARGS(&adapter))) ||
      FAILED(adapter->QueryVideoMemoryInfo(0, DXGI_MEMORY_SEGMENT_GROUP_LOCAL, &info)))
    return 0;
  return info.CurrentUsage;
}

void SetUint(const char* name, uint32_t v) { g_model.params->Set(name, int(v)); }
void SetFloat(const char* name, float v) { g_model.params->Set(name, v); }
void SetResource(const char* name, ID3D12Resource* r) {
  g_model.params->Set(name, static_cast<void*>(r));
}

// NVAPI's architecture of the adapter (nvapi.h's NV_GPU_ARCHITECTURE_ID), 0 without: another maker's,
// or a driver without it. The functions by their ids in NVIDIA's nvapi_interface.h.
uint32_t GpuArchitecture(const LUID& adapter) {
  const HMODULE dll = LoadLibraryExW(L"nvapi64.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
  using QueryFn = void* (*)(unsigned int);
  const auto query =
      dll ? reinterpret_cast<QueryFn>(GetProcAddress(dll, "nvapi_QueryInterface")) : nullptr;
  if (!query) return 0;
  const auto initialize = reinterpret_cast<decltype(&NvAPI_Initialize)>(query(0x0150e828));
  const auto list = reinterpret_cast<decltype(&NvAPI_EnumPhysicalGPUs)>(query(0xe5ac921f));
  const auto logical =
      reinterpret_cast<decltype(&NvAPI_GetLogicalGPUFromPhysicalGPU)>(query(0xadd604d1));
  const auto logical_info =
      reinterpret_cast<decltype(&NvAPI_GPU_GetLogicalGpuInfo)>(query(0x842b066e));
  const auto arch = reinterpret_cast<decltype(&NvAPI_GPU_GetArchInfo)>(query(0xd8265d24));
  if (!initialize || !list || !logical || !logical_info || !arch || initialize() != NVAPI_OK)
    return 0;
  NvPhysicalGpuHandle gpus[NVAPI_MAX_PHYSICAL_GPUS] = {};
  NvU32 count = 0;
  if (list(gpus, &count) != NVAPI_OK) return 0;
  for (NvU32 i = 0; i < count; ++i) {
    NvLogicalGpuHandle handle = nullptr;
    LUID luid = {};
    NV_LOGICAL_GPU_DATA data = {};
    data.version = NV_LOGICAL_GPU_DATA_VER;
    data.pOSAdapterId = &luid;
    if (logical(gpus[i], &handle) != NVAPI_OK || logical_info(handle, &data) != NVAPI_OK ||
        std::memcmp(&luid, &adapter, sizeof(luid)))
      continue;
    NV_GPU_ARCH_INFO info = {};
    info.version = NV_GPU_ARCH_INFO_VER;
    return arch(gpus[i], &info) == NVAPI_OK ? uint32_t(info.architecture_id) : 0;
  }
  return 0;
}

uint32_t ColorStorage(uint32_t color_info) {
  namespace xenos = rex::graphics::xenos;
  const auto format = xenos::ColorRenderTargetFormat((color_info >> 16) & 0xF);
  return (color_info & 0xFFF) | uint32_t(xenos::GetStorageColorFormat(format)) << 16;
}

}  // namespace

// The shaders' b0.
struct NeuralRendering::Constants {
  uint32_t size[2];  // the pass's output
  uint32_t source[2];
  float detail, colour, guard, split;
  uint32_t view, compare, enlarge, small_model;
  float exposure, epsilon, most, unused;  // before the upscale
  float look[8];                          // strength to highlights, the shader's order
};

const NeuralRendering::Status& NeuralRendering::status() { return g_status; }
void NeuralRendering::Retry() { g_retry.store(true, std::memory_order_relaxed); }

bool NeuralRendering::Available() {
  static const bool there = [] {
    std::error_code ec;
    return std::filesystem::is_regular_file(Folder() / kModelFile, ec) &&
           std::filesystem::is_regular_file(Folder() / kRelayFile, ec);
  }();
  return there && RightGpu();
}

bool NeuralRendering::Alone() {
  return g_shown.load(std::memory_order_relaxed) && REXCVAR_GET(pgr4_native_dlss5_alone);
}

uint64_t NeuralRendering::RanFrame() { return g_ran_frame.load(std::memory_order_relaxed); }

bool NeuralRendering::Shown() { return g_shown.load(std::memory_order_relaxed); }

bool NeuralRendering::SharpeningOut() {
  return Alone() && !REXCVAR_GET(pgr4_native_dlss5_sharpen);
}

void NeuralRendering::CountOther(bool sharpening) {
  if (g_shown.load(std::memory_order_relaxed))
    g_others[sharpening ? 1 : 0].fetch_add(1, std::memory_order_relaxed);
}

bool NeuralRendering::RightGpu() { return g_right_gpu.load(std::memory_order_relaxed); }

void NeuralRendering::Detect(ID3D12Device* device) {
  static bool done = false;
  if (done) return;
  done = true;
  const uint32_t arch = GpuArchitecture(device->GetAdapterLuid());
  // Ada: RTX 40; Blackwell's GB20x: RTX 50.
  const bool forty = arch == uint32_t(NV_GPU_ARCHITECTURE_AD100),
             fifty = arch == uint32_t(NV_GPU_ARCHITECTURE_GB200);
  g_right_gpu.store(forty || fifty, std::memory_order_relaxed);
  std::error_code ec;
  const bool model = std::filesystem::is_regular_file(Folder() / kModelFile, ec),
             relay = std::filesystem::is_regular_file(Folder() / kRelayFile, ec);
  REXLOG_INFO("PGR4 DLSS 5: GPU architecture 0x{:X} ({}), nvngx_dlssnr.dll {}, relay {}: {}", arch,
              forty ? "RTX 40" : fifty ? "RTX 50" : "neither an RTX 40 nor 50",
              model ? "there" : "absent", relay ? "there" : "absent",
              Available() ? "offered in the menu" : "not offered");
}

NeuralRendering::~NeuralRendering() {
  g_shown.store(false, std::memory_order_relaxed);
  ReleaseFeature();
}

void NeuralRendering::Fail(std::string why) {
  REXLOG_ERROR("PGR4 DLSS 5: {}; off until the overlay's retry or the next start", why);
  g_status.failed = true;
  g_status.running = false;
  g_status.text = std::move(why);
}

void NeuralRendering::BeginFrame(uint64_t frame, const Upscaler* upscaler,
                                 const Resolver* resolver) {
  frame_ = frame;
  resolver_ = resolver;
  photo_ = (REXCVAR_GET(pgr4_native_photo_any_view)
                ? ::Pgr4PhotoModeActive()
                : g_pgr4_view_mode.load(std::memory_order_relaxed) == kPhotoViewMode) &&
           REXCVAR_GET(pgr4_native_dlss5_photo_before);
  before_ = photo_ || REXCVAR_GET(pgr4_native_dlss5_before_upscale);
  pass_ = 0;
  done_ = false;
  if (g_retry.exchange(false, std::memory_order_relaxed)) {
    g_status.failed = false;
    g_status.text.clear();
  }
  if (!retired_.empty())
    std::erase_if(retired_, [&](const auto& x) {
      return x.first + D3D12Device::kFramesInFlight + 1 <= frame;
    });
  const bool chosen = REXCVAR_GET(pgr4_native_dlss5) && Available() && upscaler && upscaler->dlss();
  if (!chosen && handle_) {  // switched off: the model's memory given back
    WaitQueue();
    ReleaseFeature();
    for (Texture* t : {&image_, &small_, &answer_, &looked_, &result_}) *t = {};
    REXLOG_INFO("PGR4 DLSS 5: off, its memory given back");
  }
  if (!chosen) g_status.running = false;
  active_ = chosen && !g_status.failed && g_pgr4_split_rows == 0 && g_pgr4_scene_view == 0 &&
            !OriginalLook();
  race_ = ::Pgr4GtaoScreen();
  if (!race_ && !REXCVAR_GET(pgr4_native_dlss5_menus)) active_ = false;
  scene_.reset();
  order_.clear();
  // From its first image on, and no longer on a screen where it found nothing to do.
  g_shown.store(active_ && applied_frame_ + 1 == frame_, std::memory_order_relaxed);
  if (active_) ++active_frames_;
}

bool NeuralRendering::IsFront(const uint32_t* regs) const {
  using enum rex::graphics::Register;
  if (!front_) return false;
  const SurfaceRegs& f = front_->regs;
  return regs[XE_GPU_REG_RB_SURFACE_INFO] == f.surface_info &&
         ColorStorage(regs[XE_GPU_REG_RB_COLOR_INFO]) == ColorStorage(f.color_info[front_->source]);
}

// C a composite (its pixel shader), b blended draws, R a color copy (its destination's format), M the
// model.
void NeuralRendering::Note(char what, uint64_t value) {
  if (!g_pgr4_dev.load(std::memory_order_relaxed) || order_.size() > 400) return;
  if (what == 'b' && !order_.empty() && order_.back() == 'b') return;
  if (!order_.empty()) order_ += ' ';
  order_ += what;
  if (what == 'C') order_ += fmt::format("{:016X}", value);
  if (what == 'R') order_ += std::to_string(value);
}

// The next frames' ApplyBefore's: the scene is upscaled before its tone map is drawn.
void NeuralRendering::ReadExposure(const uint32_t* regs, uint64_t ps) {
  using enum rex::graphics::Register;
  if (ps != kToneMap && ps != kToneMapFilter) return;
  const auto pixel = [&](uint32_t n, uint32_t k) {
    return std::bit_cast<float>(regs[XE_GPU_REG_SHADER_CONSTANT_256_X + n * 4 + k]);
  };
  const auto fetch = [&](uint32_t n) {
    rex::graphics::xenos::xe_gpu_texture_fetch_t f;
    std::memcpy(&f, regs + XE_GPU_REG_SHADER_CONSTANT_FETCH_00_0 + n * (sizeof(f) / 4), sizeof(f));
    return f;
  };
  const auto scene = fetch(0), luminance = fetch(1);
  const float unit = std::exp2(float(-int32_t(luminance.exp_adjust)));
  exposure_ = {pixel(35, 1) * pixel(154, 0) * std::exp2(float(int32_t(scene.exp_adjust))) * unit,
               (ps == kToneMap ? pixel(255, 2) : pixel(253, 3)) * unit,
               uint32_t(luminance.base_address) << 12, uint32_t(scene.base_address) << 12, frame_};
}

bool NeuralRendering::AtDraw(const uint32_t* regs, uint64_t ps) {
  using enum rex::graphics::Register;
  if (!active_) [[likely]]
    return false;
  if (!IsFront(regs) || !(regs[XE_GPU_REG_RB_COLOR_MASK] & 0x7)) return false;
  if ((regs[XE_GPU_REG_RB_BLENDCONTROL0] & 0x1FFF) == 0x0001) {  // an opaque composite
    ++composites_;
    if (done_ && race_ && !before_) ++late_composites_;  // a menu is drawn after it
    ReadExposure(regs, ps);
    Note('C', ps);
    return false;
  }
  Note('b', 0);
  return race_ && !done_ && !before_ && Composed();
}

// The frame's last opaque composite is in: as many as the frame before's. A race has two, the scene
// (27A3898925DDCAF7) then, after a copy of it for the bloom, the tone map (6B06B8CDADD9CCBF).
// Nothing on a frame after one without any (the model just switched on): it would be the first's.
bool NeuralRendering::Composed() const {
  return composites_last_ > 0 && composites_ >= composites_last_;
}

// The front buffer's own resolve, not the copy of the scene the game makes from the same surface and
// rectangle before its tone map (k_16_16_16_16_FLOAT at 0B838000 against k_2_10_10_10: draws-f28845
// and Tazz's race of 20/12/2026, 13949 frames of 13962 taken there, dull: values over 1 cut).
bool NeuralRendering::AtResolve(const ResolveParams& p) {
  last_resolve_ = p;
  if (active_ && p.source < 4 && p.x1 == 1280) Note('R', p.dest_format);
  // The probe's: the scene copied for the tone map times a power of two, which Gain leaves out.
  if (active_ && p.source < 4 && exposure_.scene && p.dest_base == exposure_.scene && p.exp_bias)
    ++scene_bias_;
  if (!active_ || done_ || !front_ || before_) return false;
  if (!race_) {
    // The menus' scene, tone mapped, into the texture their background is (span 171 of the main
    // menu's GPU timing, run_avant_fiche76.log: after the tone map 169, before the menu's draws).
    constexpr uint32_t k_8_8_8_8 = uint32_t(rex::graphics::xenos::TextureFormat::k_8_8_8_8);
    if (!composites_ || p.source >= 4 || p.dest_format != k_8_8_8_8 ||
        p.regs.surface_info != front_->regs.surface_info ||
        ColorStorage(p.regs.color_info[p.source]) !=
            ColorStorage(front_->regs.color_info[front_->source]) ||
        p.x0 != front_->x0 || p.y0 != front_->y0 || p.x1 != front_->x1 || p.y1 != front_->y1)
      return false;
    scene_ = p;
    ++at_resolve_;
    return true;
  }
  if (!Composed()) return false;
  if (p.source >= 4 || p.dest_format != front_->dest_format || p.regs.surface_info != front_->regs.surface_info ||
      ColorStorage(p.regs.color_info[p.source]) !=
          ColorStorage(front_->regs.color_info[front_->source]) ||
      p.x0 != front_->x0 || p.y0 != front_->y0 || p.x1 != front_->x1 || p.y1 != front_->y1)
    return false;
  ++at_resolve_;
  return true;
}

void NeuralRendering::OnSwap(uint32_t front_base) {
  if (last_resolve_.source < 4 && last_resolve_.dest_base == front_base)
    front_ = last_resolve_;
  else
    front_.reset();
  composites_last_ = composites_;
  composites_ = 0;
  if (std::string& last = order_logged_[race_ ? 1 : 0];
      !order_.empty() && order_ != last && orders_logged_ < 60) {
    last = order_;
    ++orders_logged_;
    REXLOG_INFO("PGR4 DLSS 5 order, {}: {}", race_ ? "race" : "menu", order_);
  }
}

bool NeuralRendering::CreatePasses() {
  if (passes_ready_ || passes_failed_) return passes_ready_;
  passes_failed_ = true;
  ID3D12Device* const device = device_.device();
  const pD3DCompile compile = D3DCompiler();
  if (!compile) return false;
  const D3D12_DESCRIPTOR_RANGE ranges[2] = {
      {D3D12_DESCRIPTOR_RANGE_TYPE_SRV, kSrvs, 0, 0, 0},
      {D3D12_DESCRIPTOR_RANGE_TYPE_UAV, kUavs, 0, 0, kSrvs},
  };
  D3D12_ROOT_PARAMETER params[3] = {};
  params[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
  params[0].DescriptorTable = {2, ranges};
  params[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
  params[1].Constants = {0, 0, sizeof(Constants) / 4};
  params[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_UAV;  // the probe's u1
  params[2].Descriptor = {1, 0};
  D3D12_STATIC_SAMPLER_DESC sampler = {};
  sampler.Filter = D3D12_FILTER_MIN_MAG_LINEAR_MIP_POINT;
  sampler.AddressU = sampler.AddressV = sampler.AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
  sampler.ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
  const auto signature = [&](uint32_t count, ComPtr<ID3D12RootSignature>& out) {
    const D3D12_ROOT_SIGNATURE_DESC d = {count, params, 1, &sampler, D3D12_ROOT_SIGNATURE_FLAG_NONE};
    ComPtr<ID3DBlob> blob, error;
    return !Failed(D3D12SerializeRootSignature(&d, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &error),
                   "DLSS 5 root signature") &&
           !Failed(device->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(),
                                               IID_PPV_ARGS(&out)),
                   "DLSS 5 root signature");
  };
  if (!signature(3, compute_signature_) || !signature(2, draw_signature_)) return false;
  const auto build = [&](const char* pass, const char* entry, const char* target,
                         ComPtr<ID3DBlob>& out) {
    const D3D_SHADER_MACRO macros[] = {{pass, "1"}, {}};
    ComPtr<ID3DBlob> err;
    if (SUCCEEDED(compile(kHlsl, sizeof(kHlsl) - 1, "pgr4_dlss5.hlsl", macros, nullptr, entry, target,
                          D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &out, &err)))
      return true;
    REXLOG_ERROR("PGR4 DLSS 5: {}: {}", pass,
                 err ? static_cast<const char*>(err->GetBufferPointer()) : "?");
    return false;
  };
  const auto compute = [&](const char* pass, ComPtr<ID3D12PipelineState>& out) {
    ComPtr<ID3DBlob> code;
    if (!build(pass, "main", "cs_5_0", code)) return false;
    D3D12_COMPUTE_PIPELINE_STATE_DESC d = {};
    d.pRootSignature = compute_signature_.Get();
    d.CS = {code->GetBufferPointer(), code->GetBufferSize()};
    return !Failed(device->CreateComputePipelineState(&d, IID_PPV_ARGS(&out)), pass);
  };
  if (!compute("COPY", copy_pso_) || !compute("SHRINK", shrink_pso_) ||
      !compute("PROBE", probe_pso_) || !compute("COPY_BEFORE", copy_before_pso_) ||
      !compute("COMPOSE", compose_pso_) || !compute("PROBE_BEFORE", probe_before_pso_) ||
      !compute("LOOK", look_pso_) || !compute("PROBE_LOOK", probe_look_pso_) ||
      !build("DRAW", "vs", "vs_5_0", draw_vs_) ||
      !build("DRAW", "ps", "ps_5_0", draw_ps_))
    return false;
  D3D12_DESCRIPTOR_HEAP_DESC hd = {};
  hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
  hd.NumDescriptors = kPasses * kViews * D3D12Device::kFramesInFlight;
  hd.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
  if (Failed(device->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&heap_)), "DLSS 5 heap")) return false;
  stride_ = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
  passes_failed_ = false;
  return passes_ready_ = true;
}

bool NeuralRendering::Ensure(Texture& t, uint32_t width, uint32_t height) {
  if (t.resource && t.width == width && t.height == height) return true;
  if (t.resource) retired_.emplace_back(frame_, t.resource);
  t = {};
  D3D12_HEAP_PROPERTIES hp = {};
  hp.Type = D3D12_HEAP_TYPE_DEFAULT;
  D3D12_RESOURCE_DESC d = {};
  d.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
  d.Width = width;
  d.Height = height;
  d.DepthOrArraySize = d.MipLevels = 1;
  d.Format = kFormat;
  d.SampleDesc.Count = 1;
  d.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
  if (Failed(device_.device()->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &d, kWrite, nullptr,
                                                       IID_PPV_ARGS(&t.resource)),
             "DLSS 5 texture"))
    return false;
  t.width = width;
  t.height = height;
  return true;
}

void NeuralRendering::To(ID3D12GraphicsCommandList* list, Texture& t, D3D12_RESOURCE_STATES after) {
  if (t.state == after) return;
  const D3D12_RESOURCE_BARRIER b = TransitionBarrier(t.resource.Get(), t.state, after);
  list->ResourceBarrier(1, &b);
  t.state = after;
}

ID3D12PipelineState* NeuralRendering::ApplyPipeline(DXGI_FORMAT format) {
  if (auto it = draw_psos_.find(format); it != draw_psos_.end()) return it->second.Get();
  D3D12_GRAPHICS_PIPELINE_STATE_DESC d = {};
  d.pRootSignature = draw_signature_.Get();
  d.VS = {draw_vs_->GetBufferPointer(), draw_vs_->GetBufferSize()};
  d.PS = {draw_ps_->GetBufferPointer(), draw_ps_->GetBufferSize()};
  D3D12_RENDER_TARGET_BLEND_DESC& b = d.BlendState.RenderTarget[0];
  b.SrcBlend = b.SrcBlendAlpha = D3D12_BLEND_ONE;
  b.DestBlend = b.DestBlendAlpha = D3D12_BLEND_ZERO;
  b.BlendOp = b.BlendOpAlpha = D3D12_BLEND_OP_ADD;
  b.LogicOp = D3D12_LOGIC_OP_NOOP;
  b.RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_RED | D3D12_COLOR_WRITE_ENABLE_GREEN |
                            D3D12_COLOR_WRITE_ENABLE_BLUE;  // the game's alpha kept
  d.SampleMask = UINT_MAX;
  d.RasterizerState.FillMode = D3D12_FILL_MODE_SOLID;
  d.RasterizerState.CullMode = D3D12_CULL_MODE_NONE;
  d.RasterizerState.DepthClipEnable = TRUE;
  d.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
  d.NumRenderTargets = 1;
  d.RTVFormats[0] = format;
  d.SampleDesc.Count = 1;
  ComPtr<ID3D12PipelineState> pso;
  if (Failed(device_.device()->CreateGraphicsPipelineState(&d, IID_PPV_ARGS(&pso)), "DLSS 5 draw"))
    pso = nullptr;
  draw_psos_[format] = pso;
  return pso.Get();
}

bool NeuralRendering::LoadModel() {
  if (g_model.loaded) return true;
  // The NGX core, which Streamline started for DLSS.
  const HMODULE core = GetModuleHandleW(L"_nvngx.dll");
  using GetParamsFn = NVSDK_NGX_Result (*)(NVSDK_NGX_Parameter**);
  const auto get_params = core ? reinterpret_cast<GetParamsFn>(GetProcAddress(
                                     core, "NVSDK_NGX_D3D12_GetCapabilityParameters"))
                               : nullptr;
  if (!get_params) {
    Fail(core ? "the driver's NGX core has no capability parameters"
              : "the driver's NGX core is not loaded");
    return false;
  }
  if (!g_model.params) {
    const NVSDK_NGX_Result r = get_params(&g_model.params);
    if (r != NVSDK_NGX_Result_Success || !g_model.params) {
      g_model.params = nullptr;
      Fail(fmt::format("the NGX core gave no parameters (0x{:08X})", uint32_t(r)));
      return false;
    }
  }
  const std::filesystem::path path = Folder() / kModelFile;
  const HMODULE relay = LoadLibraryW((Folder() / kRelayFile).c_str());
  if (!relay) {
    Fail(fmt::format("the relay did not load (error {})", GetLastError()));
    return false;
  }
  const auto load = reinterpret_cast<LoadFn>(GetProcAddress(relay, "pgr4_nr_load"));
  g_model.init = reinterpret_cast<InitFn>(GetProcAddress(relay, "pgr4_nr_init"));
  g_model.create = reinterpret_cast<CreateFn>(GetProcAddress(relay, "pgr4_nr_create"));
  g_model.evaluate = reinterpret_cast<EvaluateFn>(GetProcAddress(relay, "pgr4_nr_evaluate"));
  g_model.release = reinterpret_cast<ReleaseFn>(GetProcAddress(relay, "pgr4_nr_release"));
  if (!load || !g_model.init || !g_model.create || !g_model.evaluate || !g_model.release) {
    Fail("the relay is another version's");
    return false;
  }
  std::error_code ec;
  REXLOG_INFO("PGR4 DLSS 5: loading nvngx_dlssnr.dll ({} bytes)",
              uint64_t(std::filesystem::file_size(path, ec)));
  if (const unsigned long e = load(path.c_str())) {
    Fail(fmt::format("nvngx_dlssnr.dll did not load (error {})", e));
    return false;
  }
  ID3D12Device* const device =
      static_cast<ID3D12Device*>(streamline::NativeInterface(device_.device()));
  const int r = g_model.init(kAppId, Folder().c_str(), device, NVSDK_NGX_Version_API, g_model.params);
  REXLOG_INFO("PGR4 DLSS 5: the model's start: 0x{:08X}", uint32_t(r));
  if (r != int(NVSDK_NGX_Result_Success)) {
    Fail(fmt::format("the model refused to start (0x{:08X})", uint32_t(r)));
    return false;
  }
  return g_model.loaded = true;
}

// What was submitted done on the GPU (this frame's own list, still open, holds none of the model's
// work yet).
void NeuralRendering::WaitQueue() {
  if (!fence_ && Failed(device_.device()->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence_)),
                        "DLSS 5 fence"))
    return;
  if (FAILED(device_.command_queue()->Signal(fence_.Get(), ++fence_value_))) return;
  if (fence_->GetCompletedValue() < fence_value_) fence_->SetEventOnCompletion(fence_value_, nullptr);
}

void NeuralRendering::ReleaseFeature() {
  if (handle_ && g_model.release) {
    const int r = g_model.release(handle_);
    if (r != int(NVSDK_NGX_Result_Success))
      REXLOG_WARN("PGR4 DLSS 5: the model's release: 0x{:08X}", uint32_t(r));
  }
  handle_ = nullptr;
}

void NeuralRendering::SetTuning(const Build& b) {
  SetUint("DLSSNR.Enabled", 1);
  SetUint("DLSSNR.Width", b.width);
  SetUint("DLSSNR.Height", b.height);
  SetFloat("DLSSNR.Intensity", b.intensity);
  SetUint("DLSSNR.Style", uint32_t(b.style));
  SetFloat("DLSSNR.LocalStructureStrength", b.structure);
  SetFloat("DLSSNR.LocalToneStrength", b.tone);
  SetFloat("DLSSNR.SkinStructureStrength", b.skin);
  SetUint("DLSSNR.UseAutoMask", uint32_t(b.skin_mask));
}

bool NeuralRendering::CreateFeature(const Build& want) {
  const uint64_t t0 = Now();
  ID3D12Device* const device =
      static_cast<ID3D12Device*>(streamline::NativeInterface(device_.device()));
  WaitQueue();
  ReleaseFeature();
  const uint64_t memory = VideoMemory(device);
  SetUint("CreationNodeMask", 1);
  SetUint("VisibilityNodeMask", 1);
  SetUint("DLSSNR.Hint.Render.Preset", uint32_t(want.preset));
  SetUint("DLSSNR.UICorrection", 1);
  SetTuning(want);
  // On a queue of its own, done before the frame goes on: the work it records (the model's weights
  // uploaded) is never in the list that runs the model first.
  ComPtr<ID3D12CommandQueue> queue;
  ComPtr<ID3D12CommandAllocator> allocator;
  ComPtr<ID3D12GraphicsCommandList> list;
  ComPtr<ID3D12Fence> fence;
  const D3D12_COMMAND_QUEUE_DESC qd = {D3D12_COMMAND_LIST_TYPE_DIRECT};
  if (Failed(device->CreateCommandQueue(&qd, IID_PPV_ARGS(&queue)), "DLSS 5 queue") ||
      Failed(device->CreateCommandAllocator(qd.Type, IID_PPV_ARGS(&allocator)), "DLSS 5 list") ||
      Failed(device->CreateCommandList(0, qd.Type, allocator.Get(), nullptr, IID_PPV_ARGS(&list)),
             "DLSS 5 list") ||
      Failed(device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence)), "DLSS 5 fence")) {
    Fail("no Direct3D objects for its creation");
    return false;
  }
  const int r = g_model.create(list.Get(), kFeature, g_model.params, &handle_);
  if (SUCCEEDED(list->Close())) {
    ID3D12CommandList* const lists[] = {list.Get()};
    queue->ExecuteCommandLists(1, lists);
  }
  if (SUCCEEDED(queue->Signal(fence.Get(), 1))) fence->SetEventOnCompletion(1, nullptr);
  const uint64_t after = VideoMemory(device);
  g_status.create_ms = double(Now() - t0) / 1e6;
  g_status.memory_mb = uint32_t((after > memory ? after - memory : 0) >> 20);
  if (r != int(NVSDK_NGX_Result_Success) || !handle_) {
    handle_ = nullptr;
    Fail(fmt::format("the model was not created (0x{:08X})", uint32_t(r)));
    return false;
  }
  // The block's values read back: what the model was really given.
  float intensity = -9.0f;
  int preset = -9;
  g_model.params->Get("DLSSNR.Intensity", &intensity);
  g_model.params->Get("DLSSNR.Hint.Render.Preset", &preset);
  built_ = want;
  reset_ = true;
  REXLOG_INFO(
      "PGR4 DLSS 5: model made for {}x{} in {:.0f} ms, {} MB: preset {} (read back {}) style {} "
      "intensity {:.2f} (read back {:.2f}) structure {:.2f} tone {:.2f} skin {:.2f} skin mask {}",
      want.width, want.height, g_status.create_ms, g_status.memory_mb, want.preset, preset,
      want.style, want.intensity, intensity, want.structure, want.tone, want.skin, want.skin_mask);
  return true;
}

bool NeuralRendering::Prepare(uint32_t w, uint32_t h) {
  const float part = float(std::clamp(REXCVAR_GET(pgr4_native_dlss5_resolution), 25, 100)) / 100.0f;
  Build want;
  want.width = uint32_t(float(w) * part + 0.5f);
  want.height = uint32_t(float(h) * part + 0.5f);
  want.preset = REXCVAR_GET(pgr4_native_dlss5_preset);
  want.style = REXCVAR_GET(pgr4_native_dlss5_style);
  want.skin_mask = REXCVAR_GET(pgr4_native_dlss5_skin_mask) ? 1 : 0;
  want.intensity = float(REXCVAR_GET(pgr4_native_dlss5_intensity));
  want.structure = float(REXCVAR_GET(pgr4_native_dlss5_structure));
  want.tone = float(REXCVAR_GET(pgr4_native_dlss5_tone));
  want.skin = float(REXCVAR_GET(pgr4_native_dlss5_skin));
  want.before = before_;
  if (!handle_ || !(want == built_)) {
    // A setting once it has stopped moving for half a second, the model as it was meanwhile (its
    // answer is put over the image at any size). Another place: at once.
    const uint64_t now = Now();
    if (!(want == wanted_)) {
      wanted_ = want;
      wanted_since_ns_ = now;
    }
    if ((!handle_ || built_.before != want.before || now - wanted_since_ns_ > 500'000'000ull) &&
        (!LoadModel() || !CreateFeature(want)))
      return false;
  }
  reduced_ = built_.width != w || built_.height != h;
  if (!Ensure(image_, w, h) || !Ensure(answer_, built_.width, built_.height) ||
      (reduced_ && !Ensure(small_, built_.width, built_.height)) ||
      (before_ && !Ensure(result_, w, h))) {
    Fail("its textures were not made");
    return false;
  }
  return true;
}

NeuralRendering::Constants NeuralRendering::Settings() const {
  Constants c = {};
  c.detail = float(REXCVAR_GET(pgr4_native_dlss5_detail));
  c.colour = float(REXCVAR_GET(pgr4_native_dlss5_colour));
  c.guard = float(REXCVAR_GET(pgr4_native_dlss5_guard));
  c.split = float(REXCVAR_GET(pgr4_native_dlss5_split));
  c.view = uint32_t(REXCVAR_GET(pgr4_native_dlss5_view));
  c.compare = uint32_t(REXCVAR_GET(pgr4_native_dlss5_compare));
  c.enlarge = uint32_t(REXCVAR_GET(pgr4_native_dlss5_enlarge));
  c.small_model = reduced_ ? 1 : 0;
  c.exposure = exposure_.gain;
  c.epsilon = exposure_.epsilon;
  c.most = kSceneMost;
  const float look[] = {
      float(REXCVAR_GET(pgr4_native_dlss5_look_strength)),
      float(REXCVAR_GET(pgr4_native_dlss5_look_brighten)),
      float(REXCVAR_GET(pgr4_native_dlss5_look_darken)),
      float(REXCVAR_GET(pgr4_native_dlss5_look_saturation)),
      float(REXCVAR_GET(pgr4_native_dlss5_look_hue)),
      float(REXCVAR_GET(pgr4_native_dlss5_look_shadows)),
      float(REXCVAR_GET(pgr4_native_dlss5_look_midtones)),
      float(REXCVAR_GET(pgr4_native_dlss5_look_highlights)),
  };
  static_assert(sizeof(look) == sizeof(c.look));
  std::memcpy(c.look, look, sizeof(look));
  return c;
}

D3D12_GPU_DESCRIPTOR_HANDLE NeuralRendering::Views(std::initializer_list<View> srvs,
                                                   ID3D12Resource* uav) {
  ID3D12Device* const device = device_.device();
  const uint32_t slot = uint32_t(frame_ % D3D12Device::kFramesInFlight);
  const uint32_t first = (slot * kPasses + pass_++ % kPasses) * kViews;
  D3D12_CPU_DESCRIPTOR_HANDLE cpu = heap_->GetCPUDescriptorHandleForHeapStart();
  cpu.ptr += size_t(first) * stride_;
  uint32_t i = 0;
  D3D12_SHADER_RESOURCE_VIEW_DESC s = {};
  s.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
  s.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
  s.Texture2D.MipLevels = 1;
  for (const View& v : srvs) {
    s.Format = v.first ? v.second : kFormat;
    device->CreateShaderResourceView(v.first, &s, cpu);
    cpu.ptr += stride_;
    ++i;
  }
  s.Format = kFormat;
  for (; i < kSrvs; ++i, cpu.ptr += stride_) device->CreateShaderResourceView(nullptr, &s, cpu);
  D3D12_UNORDERED_ACCESS_VIEW_DESC u = {};
  u.Format = kFormat;
  u.ViewDimension = D3D12_UAV_DIMENSION_TEXTURE2D;
  device->CreateUnorderedAccessView(uav, nullptr, &u, cpu);
  D3D12_GPU_DESCRIPTOR_HANDLE gpu = heap_->GetGPUDescriptorHandleForHeapStart();
  gpu.ptr += uint64_t(first) * stride_;
  return gpu;
}

void NeuralRendering::Bind(ID3D12GraphicsCommandList* list) {
  ID3D12DescriptorHeap* heaps[] = {heap_.Get()};
  list->SetDescriptorHeaps(1, heaps);
  list->SetComputeRootSignature(compute_signature_.Get());
}

void NeuralRendering::Dispatch(ID3D12GraphicsCommandList* list, ID3D12PipelineState* pso,
                               D3D12_GPU_DESCRIPTOR_HANDLE table, Constants& c, uint32_t dw,
                               uint32_t dh, uint32_t group) {
  c.size[0] = dw;
  c.size[1] = dh;
  c.source[0] = image_.width;
  c.source[1] = image_.height;
  list->SetPipelineState(pso);
  list->SetComputeRootDescriptorTable(0, table);
  list->SetComputeRoot32BitConstants(1, sizeof(c) / 4, &c, 0);
  list->Dispatch((dw + group - 1) / group, (dh + group - 1) / group, 1);
}

bool NeuralRendering::RunModel(ID3D12GraphicsCommandList* list, const Job& job, Constants& c,
                               GpuTimer* timer) {
  const uint32_t w = job.width, h = job.height;
  const uint32_t slot = uint32_t(frame_ % D3D12Device::kFramesInFlight);
  Bind(list);
  To(list, image_, kWrite);
  Dispatch(list, before_ ? copy_before_pso_.Get() : copy_pso_.Get(),
           Views({job.source, {}, {}, job.luminance}, image_.resource.Get()), c, w, h, 8);
  To(list, image_, kReadAll);
  if (reduced_) {
    To(list, small_, kWrite);
    Dispatch(list, shrink_pso_.Get(),
             Views({{image_.resource.Get(), kFormat}}, small_.resource.Get()), c, built_.width,
             built_.height, 8);
    To(list, small_, kReadAll);
  }
  Texture& got = Got();
  To(list, answer_, kWrite);

  if (timer) timer->Pass(list, GpuTimer::KeyEffects(9));
  const bool reset = reset_ || job.reset || applied_frame_ + 1 != frame_;
  const uint32_t gw = job.guide_width, gh = job.guide_height;
  SetTuning(built_);
  SetResource("DLSSNR.Color", got.resource.Get());
  SetResource("DLSSNR.Depth", job.depth);
  SetResource("DLSSNR.MVec", job.motion);
  SetResource("DLSSNR.Output", answer_.resource.Get());
  SetUint("DLSSNR.DepthInverted", 1);
  SetUint("DLSSNR.Reset", reset ? 1 : 0);
  const auto subrect = [](const std::string& name, uint32_t width, uint32_t height) {
    SetUint((name + "SubrectBaseX").c_str(), 0);
    SetUint((name + "SubrectBaseY").c_str(), 0);
    SetUint((name + "SubrectWidth").c_str(), width);
    SetUint((name + "SubrectHeight").c_str(), height);
  };
  subrect("DLSSNR.Color", built_.width, built_.height);
  subrect("DLSSNR.Output", built_.width, built_.height);
  subrect("DLSSNR.Depth", gw, gh);
  subrect("DLSSNR.MVec", gw, gh);
  for (const char* none : {"DLSSNR.UI", "DLSSNR.UIAlpha", "DLSSNR.Backbuffer"}) {
    SetResource(none, nullptr);
    subrect(none, 0, 0);
  }
  // DLSS's own scale (Streamline's: the sign times the render size, our vectors being in parts of
  // the image), brought to the model's size as the public integration does. Before the upscale: in
  // texels of the vectors given, whatever the model's size (its fork that runs there).
  const float motion = float(REXCVAR_GET(pgr4_native_dlss5_motion));
  const float to_model_x = before_ ? 1.0f : float(built_.width) / float(w),
              to_model_y = before_ ? 1.0f : float(built_.height) / float(h);
  SetFloat("DLSSNR.MVecScaleX", (REXCVAR_GET(pgr4_native_dlss_mvec_sign_x) < 0 ? -1.0f : 1.0f) *
                                    motion * float(gw) * to_model_x);
  SetFloat("DLSSNR.MVecScaleY", (REXCVAR_GET(pgr4_native_dlss_mvec_sign_y) < 0 ? -1.0f : 1.0f) *
                                    motion * float(gh) * to_model_y);
  const int r = g_model.evaluate(
      static_cast<ID3D12GraphicsCommandList*>(streamline::NativeInterface(list)), handle_,
      g_model.params);
  if (r != int(NVSDK_NGX_Result_Success)) {
    Fail(fmt::format("the model did not run (0x{:08X})", uint32_t(r)));
    return false;  // the image untouched
  }
  reset_ = false;
  applied_frame_ = frame_;
  g_ran_frame.store(frame_, std::memory_order_relaxed);
  ++ran_;
  Note('M', 0);
  To(list, answer_, kReadAll);

  // What the model changed, reshaped (pgr4_native_dlss5_look): at its size, before it is put over
  // the image. Every gain at 1, or without its texture: its answer itself.
  look_ = REXCVAR_GET(pgr4_native_dlss5_look) &&
          std::any_of(std::begin(c.look), std::end(c.look), [](float g) { return g != 1.0f; }) &&
          Ensure(looked_, built_.width, built_.height);
  if (look_) {
    if (timer) timer->Pass(list, GpuTimer::KeyEffects(12));
    Bind(list);
    To(list, looked_, kWrite);
    Dispatch(list, look_pso_.Get(),
             Views({{got.resource.Get(), kFormat}, {answer_.resource.Get(), kFormat}},
                   looked_.resource.Get()),
             c, built_.width, built_.height, 8);
    To(list, looked_, kReadAll);
    ++looked_frames_;
  }

  if (timer) timer->Pass(list, GpuTimer::KeyEffects(10));
  Bind(list);
  if (before_) {
    To(list, result_, kWrite);
    Dispatch(list, compose_pso_.Get(),
             Views({{got.resource.Get(), kFormat}, {Answer().resource.Get(), kFormat}, job.source,
                    job.luminance},
                   result_.resource.Get()),
             c, w, h, 8);
    To(list, result_, kReadAll);
  }
  if (g_pgr4_dev.load(std::memory_order_relaxed) && REXCVAR_GET(pgr4_native_dlss5_probe) &&
      EnsureProbe()) {
    ReadProbe(slot);
    const auto move = [&](D3D12_RESOURCE_STATES from, D3D12_RESOURCE_STATES to) {
      const D3D12_RESOURCE_BARRIER b = TransitionBarrier(probe_.Get(), from, to);
      list->ResourceBarrier(1, &b);
    };
    move(D3D12_RESOURCE_STATE_COMMON, D3D12_RESOURCE_STATE_COPY_DEST);
    list->CopyBufferRegion(probe_.Get(), 0, probe_zero_.Get(), 0, kProbeWords * 4);
    move(D3D12_RESOURCE_STATE_COPY_DEST, kWrite);
    list->SetComputeRootUnorderedAccessView(2, probe_->GetGPUVirtualAddress());
    Dispatch(list, probe_pso_.Get(),
             Views({{got.resource.Get(), kFormat}, {answer_.resource.Get(), kFormat}}, nullptr), c,
             built_.width, built_.height, 32);
    if (before_) {
      const D3D12_GPU_DESCRIPTOR_HANDLE table =
          Views({job.source, {result_.resource.Get(), kFormat}, {}, job.luminance}, nullptr);
      Dispatch(list, probe_before_pso_.Get(), table, c, w, h, 32);
    }
    if (look_)
      Dispatch(list, probe_look_pso_.Get(),
               Views({{got.resource.Get(), kFormat},
                      {answer_.resource.Get(), kFormat},
                      {looked_.resource.Get(), kFormat}},
                     nullptr),
               c, built_.width, built_.height, 32);
    move(kWrite, D3D12_RESOURCE_STATE_COPY_SOURCE);
    list->CopyBufferRegion(probe_read_.Get(), slot * uint64_t(kProbeWords) * 4, probe_.Get(), 0,
                           kProbeWords * 4);
    move(D3D12_RESOURCE_STATE_COPY_SOURCE, D3D12_RESOURCE_STATE_COMMON);
    probe_pending_[slot] = true;
    probe_frame_[slot] = frame_;
    probe_reset_[slot] = reset;
  }
  return true;
}

void NeuralRendering::ApplyBefore(ID3D12GraphicsCommandList* list, ID3D12Resource* scene,
                                  ID3D12Resource* depth, ID3D12Resource* motion, uint32_t width,
                                  uint32_t height, bool reset, GpuTimer* timer) {
  done_ = true;
  ++frames_;
  if (!depth || !motion || !width || !height) return;
  // The game's exposure: before its first tone map, none; the scene left as it is.
  const ResolvedImage* const luminance =
      resolver_ && exposure_.luminance ? resolver_->Find(exposure_.luminance) : nullptr;
  const DXGI_FORMAT format = luminance && luminance->texture ? luminance->texture->GetDesc().Format
                                                             : DXGI_FORMAT_UNKNOWN;
  if ((format != DXGI_FORMAT_R32_TYPELESS && format != DXGI_FORMAT_R32_FLOAT) ||
      !std::isfinite(exposure_.gain) || !std::isfinite(exposure_.epsilon) ||
      exposure_.gain <= 0.0f) {
    ++no_exposure_;
    return;
  }
  if (exposure_.frame + 1 != frame_) ++stale_exposure_;
  if (luminance->seq == luminance_seq_) ++still_luminance_;
  luminance_seq_ = luminance->seq;
  if (!CreatePasses()) {
    Fail("its passes were not made");
    return;
  }
  if (!Prepare(width, height)) return;
  if (timer) timer->Pass(list, GpuTimer::KeyEffects(8));
  Constants c = Settings();
  Job job;
  job.source = {scene, kFormat};
  job.luminance = {luminance->texture, DXGI_FORMAT_R32_FLOAT};
  job.width = width;
  job.height = height;
  job.depth = depth;
  job.motion = motion;
  job.guide_width = width;
  job.guide_height = height;
  job.reset = reset;
  if (!RunModel(list, job, c, timer)) return;
  // Over the scene DLSS takes.
  To(list, result_, D3D12_RESOURCE_STATE_COPY_SOURCE);
  D3D12_RESOURCE_BARRIER b = TransitionBarrier(scene, kRead, D3D12_RESOURCE_STATE_COPY_DEST);
  list->ResourceBarrier(1, &b);
  D3D12_TEXTURE_COPY_LOCATION to = {}, from = {};
  to.pResource = scene;
  from.pResource = result_.resource.Get();
  to.Type = from.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
  const D3D12_BOX box = {0, 0, 0, width, height, 1};
  list->CopyTextureRegion(&to, 0, 0, 0, &from, &box);
  b = TransitionBarrier(scene, D3D12_RESOURCE_STATE_COPY_DEST, kRead);
  list->ResourceBarrier(1, &b);
  if (timer) timer->Pass(list, GpuTimer::KeyEffects(11));
  Running(job, int(kFormat));
}

void NeuralRendering::Apply(ID3D12GraphicsCommandList* list, RenderTargets& targets,
                            Upscaler& upscaler, GpuTimer* timer) {
  done_ = true;
  ++frames_;
  const ResolveParams& f = scene_ ? *scene_ : *front_;
  const Upscaler::FrameGuides guides = upscaler.frame_guides();
  // A screen whose scene was not upscaled this frame has no guides: the image left as it is.
  if (!guides.depth || !guides.motion || f.x0 || f.y0 || f.x1 <= 0 || f.y1 <= 0) return;
  if (!CreatePasses()) {
    Fail("its passes were not made");
    return;
  }
  RenderTarget* const color = targets.GetColor(f.regs, f.source, uint32_t(f.y1));
  if (!color || color->samples != 1) return;
  const uint32_t w = color->scale.Extent(uint32_t(f.x1), 0), h = color->scale.Extent(uint32_t(f.y1), 1);
  if (!Prepare(w, h)) return;
  ID3D12PipelineState* const draw = ApplyPipeline(color->view_format);
  if (!draw) {
    Fail("its draw was not made");
    return;
  }

  if (timer) timer->Pass(list, GpuTimer::KeyEffects(8));
  targets.PrepareRead(list, color, {0, 0, f.x1, f.y1});
  RenderTargets::Transition(list, color, kRead);
  Constants c = Settings();
  Job job;
  job.source = {color->resource.Get(), color->srv_format};
  job.width = w;
  job.height = h;
  job.depth = guides.depth;
  job.motion = guides.motion;
  job.guide_width = guides.width;
  job.guide_height = guides.height;
  job.reset = guides.reset;
  if (!RunModel(list, job, c, timer)) return;

  Texture& got = Got();
  const D3D12_GPU_DESCRIPTOR_HANDLE table = Views({{got.resource.Get(), kFormat},
                                                   {Answer().resource.Get(), kFormat},
                                                   {image_.resource.Get(), kFormat}},
                                                  nullptr);
  RenderTargets::Transition(list, color, D3D12_RESOURCE_STATE_RENDER_TARGET);
  list->OMSetRenderTargets(1, &color->view, FALSE, nullptr);
  const D3D12_VIEWPORT vp = {0.0f, 0.0f, float(w), float(h), 0.0f, 1.0f};
  const D3D12_RECT scissor = {0, 0, LONG(w), LONG(h)};
  list->RSSetViewports(1, &vp);
  list->RSSetScissorRects(1, &scissor);
  c.size[0] = w;
  c.size[1] = h;
  list->SetGraphicsRootSignature(draw_signature_.Get());
  list->SetPipelineState(draw);
  list->SetGraphicsRootDescriptorTable(0, table);
  list->SetGraphicsRoot32BitConstants(1, sizeof(c) / 4, &c, 0);
  list->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
  list->DrawInstanced(3, 1, 0, 0);

  Running(job, int(color->view_format));
}

void NeuralRendering::Running(const Job& job, int format) {
  const uint32_t gw = job.guide_width, gh = job.guide_height;
  if (!g_status.running || g_status.before != before_)
    REXLOG_INFO("PGR4 DLSS 5: running {}, image {}x{}, model {}x{}, guides {}x{}, front format {}",
                photo_    ? "before the upscale (the photo mode's place)"
                : before_ ? "before the upscale"
                          : "on the finished image",
                job.width, job.height,
                built_.width, built_.height, gw, gh, format);
  g_status.running = true;
  g_status.before = before_;
  g_status.width = job.width;
  g_status.height = job.height;
  g_status.work_width = built_.width;
  g_status.work_height = built_.height;
  g_status.guide_width = gw;
  g_status.guide_height = gh;
}

bool NeuralRendering::EnsureProbe() {
  if (probe_) return true;
  const auto buffer = [&](D3D12_HEAP_TYPE type, uint64_t size, D3D12_RESOURCE_FLAGS flags,
                          D3D12_RESOURCE_STATES state, ComPtr<ID3D12Resource>& out) {
    D3D12_HEAP_PROPERTIES hp = {};
    hp.Type = type;
    D3D12_RESOURCE_DESC d = {};
    d.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    d.Width = size;
    d.Height = d.DepthOrArraySize = d.MipLevels = 1;
    d.SampleDesc.Count = 1;
    d.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    d.Flags = flags;
    return !Failed(device_.device()->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &d, state,
                                                             nullptr, IID_PPV_ARGS(&out)),
                   "DLSS 5 probe");
  };
  constexpr uint64_t size = kProbeWords * 4;
  if (!buffer(D3D12_HEAP_TYPE_UPLOAD, size, D3D12_RESOURCE_FLAG_NONE,
              D3D12_RESOURCE_STATE_GENERIC_READ, probe_zero_) ||
      !buffer(D3D12_HEAP_TYPE_READBACK, size * D3D12Device::kFramesInFlight,
              D3D12_RESOURCE_FLAG_NONE, D3D12_RESOURCE_STATE_COPY_DEST, probe_read_) ||
      !buffer(D3D12_HEAP_TYPE_DEFAULT, size, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS,
              D3D12_RESOURCE_STATE_COMMON, probe_))
    return false;
  void* data = nullptr;
  if (FAILED(probe_zero_->Map(0, nullptr, &data))) return false;
  std::memset(data, 0, size);
  probe_zero_->Unmap(0, nullptr);
  return true;
}

void NeuralRendering::Dips(const uint32_t* zones, uint64_t frame, bool reset, double texels) {
  constexpr int kSide = 8, kSpan = kSide * 2 + 1;
  struct Line {
    float in[kZones], out[kZones];
    uint64_t frame;
    bool reset;
  };
  static std::vector<Line> ring;  // the last kSpan frames in a row, the oldest first
  struct Worst {
    float over = 0, in = 0, out = 0;
    int zone = 0;
    uint64_t frame = 0;
    std::string lights;
  };
  static Worst worst;
  static uint64_t looked = 0, in5 = 0, out5 = 0, over2 = 0, over5 = 0, over10 = 0, frames = 0,
                  frames_over = 0, resets = 0, breaks = 0;
  static uint64_t last = Now();
  if (!ring.empty() && ring.back().frame + 1 != frame) {
    ring.clear();
    ++breaks;
  }
  if (ring.size() == size_t(kSpan)) ring.erase(ring.begin());
  Line line = {};
  const float unit = float(double(kZones) / std::max(texels, 1.0) / 1023.0);
  for (uint32_t z = 0; z < kZones; ++z) {
    line.in[z] = float(zones[z * 2]) * unit;
    line.out[z] = float(zones[z * 2 + 1]) * unit;
  }
  line.frame = frame;
  line.reset = reset;
  resets += reset;
  ring.push_back(line);
  if (ring.size() == size_t(kSpan)) {
    ++frames;
    bool any = false;
    const Line& mid = ring[kSide];
    for (uint32_t z = 0; z < kZones; ++z) {
      if (mid.in[z] < 0.02f && mid.out[z] < 0.02f) continue;
      // How much darker than the brightest before and the brightest after, the lower of the two.
      const auto dip = [&](const float (Line::*v)[kZones]) {
        float before = 0, after = 0;
        for (int i = 0; i < kSide; ++i) {
          before = std::max(before, (ring[i].*v)[z]);
          after = std::max(after, (ring[kSide + 1 + i].*v)[z]);
        }
        const float around = std::min(before, after);
        return around > 0.0f ? std::max(1.0f - (mid.*v)[z] / around, 0.0f) : 0.0f;
      };
      const float in = dip(&Line::in), got = dip(&Line::out), over = got - in;
      ++looked;
      in5 += in > 0.05f;
      out5 += got > 0.05f;
      over2 += over > 0.02f;
      over5 += over > 0.05f;
      over10 += over > 0.10f;
      any |= over > 0.05f;
      if (over > worst.over) {
        worst = {over, in, got, int(z), mid.frame, {}};
        for (const Line& l : ring)
          worst.lights += fmt::format(" {:.3f}>{:.3f}{}", l.in[z], l.out[z], l.reset ? "R" : "");
      }
    }
    frames_over += any;
  }
  const uint64_t now = Now();
  if (now - last < 2'000'000'000ull) return;
  last = now;
  const double n = double(std::max<uint64_t>(looked, 1)) / 100.0;
  REXLOG_INFO(
      "PGR4 DLSS 5 dips{}, {}: {} frames, {} with a zone darkened by the model alone; zones over 5 % "
      "darker for a moment: in its input {:.3f} %, in its answer {:.3f} %; by the model alone over 2 "
      "% {:.3f} %, 5 % {:.3f} %, 10 % {:.3f} %; its history dropped {} times, {} gaps; the worst: "
      "frame {} zone {},{} of 32x18, {:.1f} % in, {:.1f} % out, light in>out:{}",
      frames_over ? " FAULT" : "", race_ ? "race" : "menu", frames, frames_over, double(in5) / n,
      double(out5) / n, double(over2) / n, double(over5) / n, double(over10) / n, resets, breaks,
      worst.frame, worst.zone % int(kZonesX), worst.zone / int(kZonesX), worst.in * 100.0f,
      worst.out * 100.0f, worst.lights);
  looked = in5 = out5 = over2 = over5 = over10 = frames = frames_over = resets = breaks = 0;
  worst = {};
}

void NeuralRendering::ReadProbe(uint32_t slot) {
  if (!probe_pending_[slot]) return;
  probe_pending_[slot] = false;
  uint32_t v[kProbeWords] = {};
  const D3D12_RANGE range = {slot * sizeof(v), (slot + 1) * sizeof(v)}, none = {0, 0};
  uint8_t* data = nullptr;
  if (FAILED(probe_read_->Map(0, &range, reinterpret_cast<void**>(&data)))) return;
  std::memcpy(v, data + range.Begin, sizeof(v));
  probe_read_->Unmap(0, &none);
  struct Sum {
    uint64_t w[kProbeWords] = {};
    float most = 0, brightest = 0, change_most = 0;
  };
  static Sum s;
  static float gain_least = 0, gain_most = 0, luminance_most = 0, result_most = 0, scene_most = 0;
  static uint64_t last = Now();
  for (uint32_t k = kBeforeWord; k < kProbeWords; ++k) s.w[k] += v[k];
  if (const float g = std::bit_cast<float>(v[kBeforeWord + 6]); g > 0.0f) {
    gain_least = gain_least > 0.0f ? std::min(gain_least, g) : g;
    gain_most = std::max(gain_most, g);
    luminance_most = std::max(luminance_most, std::bit_cast<float>(v[kBeforeWord + 7]));
    result_most = std::max(result_most, std::bit_cast<float>(v[kBeforeWord + 9]));
    scene_most = std::max(scene_most, std::bit_cast<float>(v[kBeforeWord + 10]));
  }
  for (int k = 0; k <= 8; ++k) s.w[k] += v[k];
  for (int k = 11; k <= 13; ++k) s.w[k] += v[k];
  s.most = std::max(s.most, std::bit_cast<float>(v[9]));
  s.brightest = std::max(s.brightest, std::bit_cast<float>(v[10]));
  if (v[0]) Dips(v + 16, probe_frame_[slot], probe_reset_[slot], double(v[0]));
  if (v[0]) s.change_most = std::max(s.change_most, float(v[4] / 1023.0 / v[0]));
  const uint64_t now = Now();
  if (now - last < 2'000'000'000ull) return;
  last = now;
  const double n = double(std::max<uint64_t>(s.w[0], 1));
  const double got = double(s.w[2]) / 1023.0 / n, gave = double(s.w[3]) / 1023.0 / n;
  const auto percent = [&](int k) { return 100.0 * double(s.w[k]) / n; };
  // At fault: not numbers, texels gone black, a light unlike the image's, composites after it.
  const uint32_t occlusion = g_others[0].exchange(0, std::memory_order_relaxed),
                 sharpening = g_others[1].exchange(0, std::memory_order_relaxed);
  const bool fault = (REXCVAR_GET(pgr4_native_dlss5_alone) &&
                      (occlusion || (sharpening && !REXCVAR_GET(pgr4_native_dlss5_sharpen)))) ||
                     s.w[1] || percent(8) > 1.0 ||
                     (got > 0.02 && (gave < got * 0.5 || gave > got * 2.0)) || late_composites_;
  REXLOG_INFO(
      "PGR4 DLSS 5 probe{}, {} {}: {} frames of {}, occlusion on {}, sharpening on {}; the model ran on {} ({} at the resolve, {} composites after "
      "it, a frame has {}); light in {:.4f}, out {:.4f}; colour (highest less lowest channel) in {:.4f}, "
      "out {:.4f}; at 1 in the input {:.2f} %; front format {} bias {}; change mean {:.4f} (a frame's most {:.4f}), most {:.2f}; "
      "over 0.4 % {:.1f} %, 2 % {:.1f}, 10 % {:.1f} of the texels; gone black {:.2f} %; not numbers "
      "{}; brightest {:.2f}; model {}x{}, guides {}x{}",
      fault ? " FAULT" : "", race_ ? "race" : "menu",
      before_ ? "before the upscale" : "on the finished image", frames_, active_frames_, occlusion, sharpening, ran_, at_resolve_, late_composites_, composites_last_, got, gave,
      double(s.w[11]) / 1023.0 / n, double(s.w[12]) / 1023.0 / n, percent(13),
      scene_ ? scene_->dest_format : front_ ? front_->dest_format : 0,
      scene_ ? scene_->exp_bias : front_ ? front_->exp_bias : 0,
      double(s.w[4]) / 1023.0 / n, s.change_most, s.most, percent(5), percent(6), percent(7),
      percent(8), s.w[1], s.brightest, built_.width, built_.height, g_status.guide_width,
      g_status.guide_height);
  // Before the upscale, over the whole scene: its light as the tone map shows it and the result's
  // (at the model's sizes above, with the highlights rolled off). At fault: texels without a gain,
  // not numbers, past the guard; a scene copied with an exponent; frames left as they were.
  if (const double m = double(s.w[kBeforeWord]); m > 0 || no_exposure_) {
    const uint64_t* const b = s.w + kBeforeWord;
    const double k = std::max(m, 1.0);
    REXLOG_INFO(
        "PGR4 DLSS 5 before the upscale{}, {}: exposure {:.4f} / ({:.4f} + luminance), the most "
        "{:.4f}, gain {:.4f} to {:.4f}; frames without it {}, with an older frame's {}, luminance "
        "not written since {}, scene copies with an exponent {}; scene's light {:.4f}, with the "
        "model {:.4f}; over 1 as shown {:.2f} %; highest channel {:.2f}, with it {:.2f}; without a "
        "gain {}, brighter than the guard {}, darker {:.3f} %, not numbers {}",
        b[1] || b[2] || b[8] || scene_bias_ || (race_ && no_exposure_ > 1)
            ? " FAULT"
            : "",
        race_ ? "race" : "menu", exposure_.gain, exposure_.epsilon, luminance_most, gain_least,
        gain_most, no_exposure_, stale_exposure_, still_luminance_, scene_bias_,
        double(b[3]) / 1023.0 / k, double(b[4]) / 1023.0 / k, 100.0 * double(b[5]) / k, scene_most,
        result_most, b[1], b[8], 100.0 * double(b[11]) / k, b[2]);
  }
  // What the settings kept of the model's change, in stops of mean per texel. At fault: not numbers,
  // texels unlike the formula.
  if (const double m = double(s.w[kLookWord]); m > 0) {
    const uint64_t* const b = s.w + kLookWord;
    const auto stops = [&](int k) { return double(b[k]) / 256.0 / m; };
    const Constants c = Settings();
    REXLOG_INFO(
        "PGR4 DLSS 5 look{}, {}: {} frames; strength {:.2f} brighten {:.2f} darken {:.2f} saturation "
        "{:.2f} hue {:.2f} shadows {:.2f} midtones {:.2f} highlights {:.2f}; brightened {:.4f} to "
        "{:.4f} stops, darkened {:.4f} to {:.4f}, colour {:.4f} to {:.4f}; in the shadows {:.1f} %, "
        "highlights {:.1f} %; newly at white {:.3f} %; unlike the formula {}, not numbers {}",
        b[1] || double(b[2]) > m * 0.001 ? " FAULT" : "", race_ ? "race" : "menu", looked_frames_,
        c.look[0], c.look[1], c.look[2], c.look[3], c.look[4], c.look[5], c.look[6], c.look[7],
        stops(3), stops(4), stops(5), stops(6), stops(7), stops(8), 100.0 * stops(9),
        100.0 * stops(10), 100.0 * double(b[11]) / m, b[2], b[1]);
  }
  looked_frames_ = 0;
  gain_least = gain_most = luminance_most = result_most = scene_most = 0;
  no_exposure_ = stale_exposure_ = still_luminance_ = scene_bias_ = 0;
  active_frames_ = frames_ = ran_ = at_resolve_ = late_composites_ = 0;
  s = {};
}

}  // namespace pgr4::native
