// pgr4-native PGR4 native renderer: NativeRenderer host.
#include "renderer.h"
#include "hang_probe.h"  // local change: the freeze probe
#include "rebuild_probe.h"  // development (08/12/2026): the pipeline rebuild timed

#include "async_file.h"
#include "clock.h"
#include "d3d12_device.h"
#include "d3d_state.h"
#include "draw.h"
#include "frame_dump.h"
#include "frame_generation.h"
#include "fg_probe.h"  // development (28/11/2026)
#include "tunables.h"
#include "hudless.h"
#include "copy_probe.h"  // development (23/12/2026): the copies and the first draws after them
#include "road_probe.h"  // development (23/12/2026): the road's flicker with DLSS-G
#include "light_mask_pass.h"
#include "overlay.h"
#include "frame_pacer.h"
#include "gpu_timer.h"
#include "guest_memory.h"
#include "occlusion.h"
#include "present.h"
#include "present_debug.h"  // local change (02/12/2026): WritePng for the photo's PNG
#include "profile.h"
#include "render_targets.h"
#include "resolve.h"
#include "scene_effects.h"
#include "neural_rendering.h"
#include "volumetrics.h"
#include "test_frame.h"  // local change (29/12/2026): the launcher's test of the PC
#include "textures.h"
#include "upscaler.h"
#include "streamline.h"
#include "xess.h"  // local addition (11/12/2026, branch xe)

#include <rex/filesystem.h>
#include <rex/graphics/graphics_system.h>  // local change (23/12/2026): ClearCaches
#include <rex/graphics/registers.h>
#include <rex/kernel/xam/module.h>
#include <rex/logging.h>
#include <fmt/format.h>
#include <rex/system/xfile.h>
#include <rex/runtime.h>
#include <rex/system/interfaces/graphics.h>
#include <rex/system/kernel_state.h>
#include <rex/ui/keybinds.h>
#include <rex/ui/window.h>
#include <rex/ui/windowed_app_context.h>

#include <psapi.h>  // local change (23/12/2026): the process's memory (LogMemory)

#include <algorithm>
#include <atomic>
#include <bit>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <deque>
#include <chrono>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <span>
#include <string>
#include <thread>
#include <unordered_set>
#include <vector>

// patches/0025 (xam_input.cpp): what user 0's XamInputGetState calls returned
// since the last call, merged (bit layout there).
extern "C" uint64_t rex_xam_take_frame_pad();

namespace reg = rex::graphics::reg;

REXCVAR_DEFINE_BOOL(pgr4_native, false, "PGR4 native",
                    "Run the native D3D12 renderer beside the Xenos plugin (debug window)");
REXCVAR_DEFINE_BOOL(pgr4_native_primary, false, "PGR4 native",
                    "The native renderer is the game's output: it presents into the game window "
                    "and the Xenos plugin skips all draws, resolves and swaps (gpu_skip_draws, "
                    "patches/0031); implies --pgr4_native");
REXCVAR_DEFINE_INT32(pgr4_native_msaa, 2, "PGR4 native",
                     "Samples of the 3D scene's MSAA without the upscaler: 1, 2 (the game's), 4 "
                     "or 8 (fewer if the GPU lacks them)");
// Local change (08/12/2026, Tazz: the picture frozen ~20 s at each anisotropy change): the
// anisotropy changed in the samplers only, the pipeline kept (DrawRenderer::ApplyAnisotropy).
REXCVAR_DEFINE_BOOL(pgr4_native_aniso_live, true, "PGR4 native",
                    "An anisotropy change applied to the samplers only, between frames (false: the "
                    "whole pipeline made again, as before)");
// Local change (pgr4 project): Xenia's draw resolution scale for the native renderer.
REXCVAR_DEFINE_INT32(pgr4_native_resolution_scale, 1, "PGR4 native",
                     "Draw resolution scale: render targets and resolves at this many host pixels "
                     "per guest pixel on each axis (1-4; 2 renders 1280x720 at 2560x1440); the "
                     "upscaler then outputs at that size")
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);
// Local change (pgr4 project): resolves the game's CPU reads back (ReadBackResolve).
REXCVAR_DEFINE_BOOL(pgr4_native_resolve_readback, true, "PGR4 native",
                    "Write k_5_6_5 / k_6_5_5 resolves back into guest memory (the GPU waited "
                    "for at the resolve): the team logo on the suit and the liveries, which the "
                    "game composes on the GPU and compresses on the CPU");
// Local change (pgr4 project, 20/11/2026, issue #21: a custom paint's flag and number corrupted
// after 3 or 4 races, the AI cars' too). WantsReadBack wrote back the first two resolves into an
// address for the whole game: a livery the game composes again at the same address for a later
// race was no longer written back, and the CPU compressed what was left in guest memory.
// pgr4_native_resolve_readback_each_time counts the two per composition: an address not resolved
// for a second (a load in between) starts over. Resolves repeated at every frame (reflections)
// still stop after their second. Read at each resolve.
// Local change (02/12/2026, GitHub issue #41: the saved photos' JPEG black): at the game's texture
// lock, a resolve kept on the GPU written into the texture's memory first (BeforeTextureLock).
// Read at each lock.
// Local change (02/12/2026, Tazz: « la photo exacte »): SavePhotoPng from the save's lock. Read
// at each save.
REXCVAR_DEFINE_BOOL(pgr4_native_photo_png, true, "PGR4 native",
                    "A photo saved in the photo mode also goes to screenshots (beside the "
                    "executable) as a PNG at the render resolution");
// Local change (23/12/2026, Tazz: the PNG brighter than the photo mode's screen). Read at each save.
REXCVAR_DEFINE_BOOL(pgr4_native_photo_png_display, true, "PGR4 native",
                    "The photo's PNG as the screen shows it, through the game's gamma ramp and the "
                    "brightness, like the screenshot key's (false: the image before them, brighter)");
REXCVAR_DEFINE_BOOL(pgr4_native_lock_writeback, true, "PGR4 native",
                    "When the game locks a texture to read or write it on the CPU (a photo saved "
                    "as JPEG), a resolve into its memory is written there first, as on the console");
REXCVAR_DEFINE_BOOL(pgr4_native_resolve_readback_each_time, true, "PGR4 native",
                    "Write back the first two resolves of each composition (an address not "
                    "resolved for 1 s starts over), not only the first two of the game");
REXCVAR_DEFINE_INT32(pgr4_render_height, 0, "PGR4",
                     "The render height the patch gives every hooked 720 (720 disables it, 0: from the "
                     "screen's shape, 21:9 about 540)")
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);
REXCVAR_DEFINE_STRING(pgr4_native_csv, "", "PGR4 native",
                      "Per-frame CSV of the native path: counts and CPU time per hook class");
REXCVAR_DEFINE_INT32(pgr4_native_width, 1280, "PGR4 native", "Debug window width");
REXCVAR_DEFINE_INT32(pgr4_native_height, 720, "PGR4 native", "Debug window height");
// Development (23/11/2026, the capture dir only): the game's motion blur at each Swap
// (ApplyMotionBlurRule). Read at each frame.
REXCVAR_DEFINE_BOOL(pgr4_native_blur_probe, true, "PGR4 native",
                    "Development: the game's motion blur byte, the rule, the menu's choice, the "
                    "race, the pause, the photo mode and the game's blur pass, logged (the capture "
                    "dir only)");
REXCVAR_DECLARE(bool, pgr4_disable_motion_blur);  // src/pgr4_hooks.cpp
// Local change (23/12/2026, the photo mode's audit). Read at each Swap.
REXCVAR_DEFINE_BOOL(pgr4_native_photo_shutter_blur, true, "PGR4 native",
                    "The photo's 36 sub-images are drawn without the game's motion blur pass, as "
                    "its shutter asks (false: the blur added to their average)");
// Local change (24/12/2026, Tazz: the photo a little less sharp than the screen before it). The
// shutter (sub_824B86F8) moves the view by up to a pixel of the game's 1280x720 over its 6 x 6
// sub-images, 2 / 1280 of the clip space: its antialiasing, their mean covering one pixel of the
// image. At the resolution scale N that is N pixels of ours: at 2, the photo kept 57 % of the
// screen's fine detail (computed; 51 to 71 % on Tazz's pair of images, with the same loss at each
// fineness). Here one pixel of the image drawn, 1 / N of the game's; with an upscaler none, as its
// own jitter already moves each sub-image within a render pixel (draw.cpp, sys.ndc_offset) and its
// output is antialiased. The sub-images' own times (the photo's blurs) stay. Read at each sub-image.
REXCVAR_DEFINE_BOOL(pgr4_native_photo_pixel_offset, true, "PGR4 native",
                    "The photo's 36 sub-images are moved within one pixel of the image drawn, none "
                    "with an upscaler, which has its own jitter (false: within one pixel of the "
                    "game's 1280x720, softer the higher the resolution scale)");
REXCVAR_DEFINE_BOOL(pgr4_native_profile, false, "PGR4 native",
                    "Per-stage CPU time of the draw path (RDTSC), appended to the native CSV as "
                    "st_<stage>_us columns and to the stats log line");
REXCVAR_DEFINE_BOOL(pgr4_native_gpu_timing, false, "PGR4 native",
                    "GPU timestamps around every pass of the native frame (draws per render "
                    "target set, clears, resolves, present); the costliest passes are logged "
                    "every --pgr4_d3d_stats_frames frames");
REXCVAR_DEFINE_BOOL(pgr4_native_gpu_timing_shaders, false, "PGR4 native",
                    "With --pgr4_native_gpu_timing: time draws per vertex/pixel shader pair "
                    "instead of per render target set, and log the ucode of the costliest "
                    "shaders once (render thread mode)");
REXCVAR_DEFINE_BOOL(pgr4_native_texture_capture_order, true, "PGR4 native",
                    "Bind textures as they were when the game queued the draw: a texture the game "
                    "rewrites before the render thread reaches the draw keeps its older data for "
                    "it (TextureCache::MarkCapture)");
REXCVAR_DEFINE_BOOL(pgr4_native_render_thread, true, "PGR4 native",
                    "Record the native frames on their own thread (\"PGR4 native render\"): the "
                    "game thread only copies what each D3D call reads from guest memory and "
                    "queues it, at most one frame ahead of the render thread");
REXCVAR_DEFINE_INT32(pgr4_native_submit_draws, 256, "PGR4 native",
                     "Submit the frame's commands every this many draws, so the GPU starts on them "
                     "while the rest of the frame is recorded (0: one submission per frame, at the "
                     "Swap)");
REXCVAR_DEFINE_BOOL(pgr4_native_occlusion, true, "PGR4 native",
                    "With --pgr4_native_primary: count the samples of the game's occlusion "
                    "queries (the light flares) on the host, so lights behind walls and cars stay "
                    "hidden; off, every query reports its whole draw visible")
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);
REXCVAR_DEFINE_BOOL(pgr4_native_renderer_switch, true, "PGR4 native",
                    "With --pgr4_native_primary, the key bind_renderer_switch (F9) switches "
                    "between the native renderer and the Xenos plugin at the next Swap");
REXCVAR_DEFINE_INT32(pgr4_native_frame_latency, 3, "PGR4 native",
                     "With --pgr4_native_primary: pace the game's frames on the display, with at "
                     "most this many frames begun but not yet shown (1-3, frame_pacer.h; the game "
                     "thread, render thread and GPU each hold one at 90 fps); 0 leaves "
                     "the pacing to the game's vblank wait (with --pgr4_native_csv the shown "
                     "presents are still logged)")
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);
// Local change: off by default (31/10/2026). Its delay fed on itself: the GPU, idle while it
// waited, lowered its clocks, each frame took longer, and the delay grew (40-50 ms a frame in
// the menus, the GPU at its lowest clocks).
REXCVAR_DEFINE_BOOL(pgr4_native_low_latency, false, "PGR4 native",
                    "With the frames paced on the display: begin each frame as late as the "
                    "time the frames before it waited for the display allows (frame_pacer.h), "
                    "so a frame limit lowers the latency instead of raising it")
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);
REXCVAR_DEFINE_BOOL(pgr4_native_screenshot_textures, false, "PGR4 native",
                    "Development: a screenshot (bind_screenshot, F1) also lists the textures of "
                    "the frame's draws beside its PNG (.tsv: shader, slot, texture, size, format)");
REXCVAR_DEFINE_INT32(pgr4_native_latency_margin_us, 4000, "PGR4 native",
                     "With --pgr4_native_low_latency: how long before the display shows a frame "
                     "the GPU should have finished it, in microseconds")
    .lifecycle(rex::cvar::Lifecycle::kRequiresRestart);
REXCVAR_DEFINE_INT32(
    pgr4_native_mark_audit, 0, "PGR4 native",
    "Debug, render thread mode: a mark (F12 or <capture dir>/capture.request) also "
    "logs the draws of the next this many frames to <capture dir>/draws-f<frame>.txt "
    "and audits them: each shader against the guest's ucode, the render thread's "
    "registers against the game thread's, and the shared memory each draw reads "
    "against guest memory as it was when the draw was queued (0: off)");
REXCVAR_DECLARE(std::string, pgr4_native_capture_dir);
// Local change (22/11/2026): DLSS and FSR kept once made (the upscaler's recreate).
REXCVAR_DEFINE_BOOL(pgr4_native_upscaler_keep_other, true, "PGR4 native",
                    "DLSS and FSR kept once made: a switch between them takes the other back, no "
                    "wait for the GPU nor a new context (off: made again at each switch)");
// Local change (23/12/2026, fiche 131): a DLSS made again for other settings, Streamline kept the old
// feature three more frames while it made the new one (sl.dlss dlssEntry.cpp, "Delayed releaseFeature
// call by 3 frames"): both in memory at once. Read at each change.
REXCVAR_DEFINE_BOOL(pgr4_native_dlss_free_first, true, "PGR4 native",
                    "DLSS: the old one given back (slFreeResources, the GPU idle) before the new one is "
                    "made (off: both in memory for three frames)");
// Local change (23/12/2026, fiche 131): the Xenos plugin's textures, targets and upload buffers stayed in
// memory after a switch back to native (F9; 300 to 500 MB more each time). Read at each switch back.
REXCVAR_DEFINE_BOOL(pgr4_native_switch_free_xenos, true, "PGR4 native",
                    "Renderer switch: the Xenos plugin's caches given back when native draws again");
REXCVAR_DECLARE(bool, pgr4_native_dlss_failure_fallback);  // upscaler.cpp
REXCVAR_DECLARE(std::string, pgr4_native_dlss_preset);
REXCVAR_DECLARE(std::string, pgr4_native_dlss_mode);
REXCVAR_DECLARE(std::string, pgr4_native_fsr_mode);
REXCVAR_DECLARE(int32_t, pgr4_native_upscaler_width);
REXCVAR_DECLARE(int32_t, pgr4_native_upscaler_height);
REXCVAR_DECLARE(int32_t, pgr4_native_upscaler_target_fps);
REXCVAR_DECLARE(int32_t, pgr4_native_upscaler_min_height);
REXCVAR_DECLARE(bool, pgr4_native_volumetric_effects);  // volumetrics.cpp (local change, 22/11/2026)
// The last screen the game loaded was a race's (games/pgr4/src/pgr4_menu.cpp).
bool Pgr4InGameScreen();
// The photo mode's camera ran in the last frames (src/pgr4_hooks.cpp).
bool Pgr4PhotoModeActive();
// The photo mode's shutter (sub_824B86F8) running, and what its Swaps saw (src/pgr4_hooks.cpp).
extern std::atomic<bool> g_pgr4_photo_shutter;
extern uint32_t g_pgr4_photo_shutter_swaps, g_pgr4_photo_shutter_byte_on,
    g_pgr4_photo_shutter_blur_passes;
// The game's clock stands still (the pause, the photo mode; draw.cpp, set by src/pgr4_hooks.cpp).
extern bool g_pgr4_game_paused;
extern std::atomic<bool> g_pgr4_dev;  // draw.cpp: development (the capture dir set), never in the release
// Development (28/11/2026, fg_probe.h): the frame's game draws for the frame generation probe
// (draw.cpp), and the probe's switches.
pgr4::native::FgProbeDraws& Pgr4FgDraws(uint64_t frame);
// Local change (28/11/2026, Tazz: the road flickering yellow and black with FSR's frame generation and
// DLSS-G): the HUD-less copy taken after the frame's last opaque composite (the tone map, before the
// HUD), not its first (the scene's, before its shadows, flares, rain and tone map: the copy 0.66 of
// the image, so FidelityFX took most of the frame for HUD). Read at each draw.
// Local change (28/11/2026): off by default, the copy where v1.65 takes it. On, the generated
// frames ghosted around the cars and the HUD, and a dark frame showed around the minimap with FSR's
// frame generation, the camera moving (Tazz, the v1.68 release withdrawn): the shadows, flares and
// rain are then interpolated, not copied.
REXCVAR_DEFINE_BOOL(pgr4_native_hudless_last_composite, false, "PGR4 native",
                    "Frame generation (FSR's and DLSS-G): the HUD-less copy taken after the frame's "
                    "last opaque composite (the tone map), not its first (off: as in v1.65)");
// Local change (28/11/2026, Tazz: v1.65's frame generation kept, only the volumetric lights'
// flashes to fix): the HUD-less image given to FSR's frame generation and DLSS-G made unlike the
// frame's image where the volumetric pass added light (light_mask_pass.h). Read at each Swap.
REXCVAR_DEFINE_BOOL(pgr4_native_fg_light_mask, true, "PGR4 native",
                    "Frame generation: the volumetric lamps' and sun-lit air's light taken from the "
                    "frame's own image, not generated (off: as in v1.65)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_fg_light_mask_min, 0.002, "PGR4 native",
                      "Frame generation: the volumetric light (luminance, the scene's units) from "
                      "which a pixel is the frame's own");
// Local change (28/11/2026, Tazz: "ajoute les phares dans le masque", "retire le soleil pour
// voir"): the light flares (the street lamps' and the vehicles' headlights, psLightFlare) in the mask
// too, from where they lit; the sun-lit air's light out of it unless asked. Read at each draw and
// each Swap.
REXCVAR_DEFINE_BOOL(pgr4_native_fg_flare_mask, true, "PGR4 native",
                    "Frame generation: the light flares (lamps and headlights) taken from the "
                    "frame's own image too (off: not in the mask)");
// Local change (02/12/2026, Tazz: « ajoute-les »): the crowd's photo flashes in the flare layer
// too (draw.cpp, the flash's shader and texture). Read at each draw.
REXCVAR_DEFINE_BOOL(pgr4_native_fg_flash_mask, true, "PGR4 native",
                    "Frame generation: the crowd's photo flashes taken from the frame's own image "
                    "too (off: interpolated)");
// Local change (02/12/2026, Tazz: « pluie et neige du coup ! »): the falling rain and snow in the
// flare layer too (draw.cpp, kRainShader). Read at each draw.
REXCVAR_DEFINE_BOOL(pgr4_native_fg_rain_mask, true, "PGR4 native",
                    "Frame generation: the falling rain and snow taken from the frame's own image "
                    "too (off: interpolated)");
// Local change (02/12/2026, Tazz: « corrige les arbres »): the HUD-less copy (before the tone map,
// as in v1.65) differs from the frame's image almost everywhere, and the generation takes the
// frame there; where it equals the image only by chance (dark or saturated pixels: poles, cables,
// trees), the generation interpolated the copy and its colours from before the tone map: the
// electric dots (fg_check 11:57-12:11: the wrong pixels where |F - H| is 0, the generated frame
// the frame's own on 95 to 100 % of the rest). Those pixels made unlike the image too, within one
// step of the back buffer's format. Read at each Swap.
REXCVAR_DEFINE_BOOL(pgr4_native_fg_match_mask, true, "PGR4 native",
                    "Frame generation: the pixels where the HUD-less copy equals the frame's image "
                    "by chance taken from the frame too, as the rest (off: interpolated)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_fg_flare_mask_min, 0.02, "PGR4 native",
                      "Frame generation: the flares' light (red, added) from which a pixel is the "
                      "frame's own");
// Local change (28/11/2026, Tazz: the speedometers' trails, bonnet view, wet road): the HUD drawn
// after the frame's last opaque composite (the tone map) in the mask too, its coverage from its own
// draws. Read at each draw and each Swap.
REXCVAR_DEFINE_BOOL(pgr4_native_fg_hud_mask, true, "PGR4 native",
                    "Frame generation: the HUD's pixels taken from the frame's own image too (off: "
                    "the HUD-less copy alone tells them)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_fg_hud_mask_min, 0.02, "PGR4 native",
                      "Frame generation: the HUD's coverage (alpha) from which a pixel is the "
                      "frame's own");
// Local change (28/11/2026, Tazz: the wing mirrors' trails; "fais la version propre avec la
// profondeur"): the cars' wing mirrors still visible at the end of the scene in the mask too.
// Read at each draw and at the upscaler's scene depth.
REXCVAR_DEFINE_BOOL(pgr4_native_fg_mirror_mask, true, "PGR4 native",
                    "Frame generation: the cars' wing mirrors (their reflection) taken from the "
                    "frame's own image too (off: interpolated with the car's motion)");
REXCVAR_DEFINE_BOOL(pgr4_native_fg_light_mask_sun, false, "PGR4 native",
                    "Frame generation: the volumetric sun-lit air's light in the mask too");
REXCVAR_DEFINE_BOOL(pgr4_native_fg_probe, true, "PGR4 native",
                    "Development (the capture dir set): the frame generation probe (fg_probe.h), "
                    "each frame's image, generated frame and HUD-less copy against each other, "
                    "with the frame's rain and road draws and the memory; read at each frame");
REXCVAR_DEFINE_INT32(pgr4_native_fg_probe_dumps, 6, "PGR4 native",
                     "Development: the frame generation probe's whole-image dumps at most (two "
                     "frames after each fault, fgprobe_<frame>_<what>.bin beside the executable)");
// The game's blur pass run since the last Swap (pgr4_d3d_trace.cpp, its step hook; development).
extern std::atomic<uint32_t> g_pgr4_blur_pass_calls;
// A race's or its replay's screens shown (src/pgr4_menu.cpp), or a race loaded before its first
// screen (src/pgr4_autopilot.cpp); draw.cpp.
extern bool g_pgr4_race_screen;
extern bool g_pgr4_race_loaded;
REXCVAR_DECLARE(int32_t, pgr4_d3d_stats_frames);
REXCVAR_DECLARE(bool, pgr4_native_luma_probe);
REXCVAR_DECLARE(bool, pgr4_native_dlss);
REXCVAR_DECLARE(bool, pgr4_native_dlss_fg);
REXCVAR_DECLARE(bool, pgr4_native_xess);  // xess.cpp
// Local addition (12/12/2026, branch xe): AttachPacedSwapchain.
// (13/12/2026, Tazz: off by default. None of these four fixed the 41 frames a second after
// DLSS-G -> XeSS-FG, the relaunch does (pgr4_native_xess_fg_relaunch_after_dlss_g); unloaded at
// once after DLSS-G generated frames, the game stayed at 79 frames a second, the GPU idle.)
REXCVAR_DEFINE_BOOL(pgr4_native_xess_fg_no_frame_gate, false, "PGR4 native",
                    "XeSS-FG: no gate of ours before each frame (an earlier frame shown first), as "
                    "Intel's sample (xellSleep alone); off: the gate kept. Read at each swapchain");
// Local addition (12/12/2026, branch xe), development (the capture dir set): the upscaler chosen as
// the game's Graphics page does (0 none, 1 DLSS, 2 FSR, 3 XeSS; -1 nothing asked), through set.txt,
// to reproduce a change of upscaler without the menu (XeSS-FG's half rate after DLSS). Applied at
// the frame's start where the page's settings are (QueueSettings), by the same steps as its
// upscaler block (src/pgr4_menu.cpp, QueueSettings' closure); pgr4.toml not saved. Set back to -1.
REXCVAR_DEFINE_INT32(pgr4_native_dev_upscaler, -1, "PGR4 native",
                     "Development: choose the upscaler as the Graphics page does (0 none, 1 DLSS, "
                     "2 FSR, 3 XeSS), once; -1 nothing asked. Read at each frame");
// Local change (pgr4 project), debug: DLSS-G without its HUD-less image (hudless.h), to test what
// it changes (the cars' reflection cube's flicker with DLSS-G at a race's loading).
REXCVAR_DEFINE_BOOL(pgr4_native_dlss_fg_hudless, true, "PGR4 native",
                    "Debug: give DLSS-G the HUD-less image (hudless.h)");
REXCVAR_DECLARE(bool, pgr4_native_frame_generation);
REXCVAR_DECLARE(std::string, pgr4_native_xess_mode);  // upscaler.cpp (branch xe)
REXCVAR_DECLARE(bool, pgr4_native_xess_fg);           // xess.cpp
REXCVAR_DECLARE(bool, pgr4_native_xess_fg_hudless);
REXCVAR_DECLARE(bool, pgr4_native_xess_autoexposure);  // upscaler.cpp (branch xe)
REXCVAR_DEFINE_BOOL(pgr4_native_xess_render_thread, true, "PGR4 native",
                    "XeSS-SR made at the first frame on the render thread that runs it (its "
                    "guide's thread rule); off: made at the renderer's start as FSR and DLSS. Read "
                    "at the renderer's start");
// Local change (18/11/2026): LimitFrameRate by the upscaler running (else by the settings, as before).
REXCVAR_DEFINE_BOOL(pgr4_native_pace_by_upscaler, true, "PGR4 native",
                    "Frame generation's pacing by the upscaler running (DLSS or FSR), not by "
                    "the settings");
REXCVAR_DEFINE_INT32(pgr4_native_test_fps_cap, 0, "PGR4 native",
                     "Development: frames per second at most, by a sleep (0: none)");
// Local change (pgr4 project): the game's PC DISPLAY page's frame rate.
REXCVAR_DEFINE_INT32(pgr4_native_present_interval, 1, "PGR4 native",
                     "With vsync: the display's refreshes per frame shown (1-4: its rate over that); "
                     "with frame generation, presented each refresh and the game paced to match");
REXCVAR_DEFINE_INT32(pgr4_native_fps_limit, 0, "PGR4 native",
                     "Frames per second at most, by a sleep (0: none; PC DISPLAY's fixed limits, "
                     "with pgr4_native_present_interval 1)");
REXCVAR_DEFINE_BOOL(pgr4_native_camera_diag, false, "PGR4 native",
                    "Log the distinct c4-c7 matrices of the scene's depth draws every 120 frames "
                    "(local diagnostic for DLSS-G's camera)");
// Local change (25/11/2026, issue 29, Tundreq: "ghosting shadows of player 1 on player 2's
// screen" in split screen): the game draws each player's view as its own scene pass (its draws,
// then its depth and color resolves, both at 0,0-1280,360: run.log of 18-19/11/2026), each with
// its own camera and constants, so its fog in each shader and its effects are each view's. Ours
// were made once a frame, in player 1's pass: the volumetric fog's volume (with the cars'
// shadows), its lamps and history, and the ambient occlusion, which the deferred path multiplied
// into player 2's color resolve too. With this on, each view gets its own (volumetrics.h
// g_pgr4_scene_view), its camera found again at its first draws. Read at each scene draw.
REXCVAR_DEFINE_BOOL(pgr4_native_split_screen_views, true, "PGR4 native",
                    "Split screen: the volumetric fog and the ambient occlusion made for each "
                    "player's view (its camera, depth, lamps and history); off: once a frame, "
                    "player 1's for both halves");
// ... and over the rows a view's draws cover (its depth resolve's, 360), not the scene's 720 (the
// shaders read the volume by pixel, the occlusion takes its aspect from the size). Read at each
// frame's end.
REXCVAR_DEFINE_BOOL(pgr4_native_split_screen_view_rows, true, "PGR4 native",
                    "Split screen: the volumetric fog and the ambient occlusion over each view's "
                    "rows (360); off: over the scene's whole height");
REXCVAR_DECLARE(bool, pgr4_split_side_by_side);  // src/pgr4_hooks.cpp (25/11/2026, the test)
// Local change (25/11/2026, Tazz: our effects adapted to the side by side views): the game's side
// by side split screen draws each 640x720 view on a surface of that width (pitch 640, 2x MSAA:
// run.log of 25/11/2026, "0A010280"), which the scene's tests (Upscaler::IsScene, pitch 1280)
// did not take: no render scale or MSAA of ours, no ambient occlusion, volumetric fog or scene
// copies, no split screen seen (two passes of 640 columns). With this on and that layout chosen,
// it is the scene's (Upscaler::kSideSceneSurface), a pass's whole width 640 and a main view's
// viewport half width over 300 (320; the solo's rear-view mirror 212). Read at the start (and at
// each upscaler or MSAA change).
REXCVAR_DEFINE_BOOL(pgr4_native_side_by_side_views, true, "PGR4 native",
                    "Side by side split screen: the views' surfaces get the scene's render scale, "
                    "MSAA and effects; off: drawn as the game's other surfaces");
// Local change (26/11/2026, Tazz: the split screen's changes only ever in split screen): that
// surface (and the scene's tests that follow it: a pass's width 640, a main view's viewport half
// width over 300) only while the game lays two views out side by side (src/pgr4_hooks.cpp
// Pgr4SideBySideLaidOut: NumViewports 2 with the option), never in solo with the option chosen.
// Read at each frame's start (BeginFrameModules), the scene's targets set again when it changes
// (a race's load).
REXCVAR_DEFINE_BOOL(pgr4_native_side_by_side_live, true, "PGR4 native",
                    "Side by side split screen: the views' surface taken as the scene's only "
                    "while the game lays out two views side by side; off: whenever the option is "
                    "chosen, in solo too");
bool Pgr4SideBySideLaidOut();  // src/pgr4_hooks.cpp: two views, the option on
void Pgr4SimulateAchievement();  // src/pgr4_achievement_notice.cpp: a notice, nothing unlocked
int32_t Pgr4NumViewports();    // src/pgr4_hooks.cpp: the game's NumViewports (0x82B5EDD4)
bool Pgr4PcTest();             // src/pgr4_pc_test.cpp: the launcher's test of the PC
void Pgr4PcTestLost(const char* what);  // ... ended: too much for this card, the launcher tries lighter

REXCVAR_DEFINE_BOOL(pgr4_native_original_look, false, "PGR4 native",
                    "The game as it was, without this project's changes (the overlay's check "
                    "box): no replacement shaders, HD textures, scaled car reflections, GTAO, sky "
                    "or water plane changes; the other settings kept as they are");

namespace pgr4::native {
void (*g_test_frame)(const TestFrame&) = nullptr;  // test_frame.h

// Local change (25/11/2026): volumetrics.h (pgr4_native_split_screen_views, _view_rows).
uint32_t g_pgr4_scene_view = 0;
uint32_t g_pgr4_split_rows = 0;

namespace {
// The side by side views' surface the scene's now (pgr4_native_side_by_side_views, _live), or 0.
// (26/11/2026) With _live, the layout the game made at the race's load (an option changed from its
// pause applies from the next race, as the game's views do); without, the option alone.
uint32_t SideSceneWanted() {
  if (!REXCVAR_GET(pgr4_native_side_by_side_views)) return 0;
  const bool side = REXCVAR_GET(pgr4_native_side_by_side_live) ? ::Pgr4SideBySideLaidOut()
                                                                : REXCVAR_GET(pgr4_split_side_by_side);
  return side ? Upscaler::kSideSceneSurface : 0;
}
}  // namespace

bool OriginalLook() { return REXCVAR_GET(pgr4_native_original_look); }

namespace {
// 0 until first read: --pgr4_native_resolution_scale's, then the overlay's (RebuildPipeline).
std::atomic<uint32_t> g_draw_resolution_scale{0};
}  // namespace
uint32_t DrawResolutionScale() {
  uint32_t scale = g_draw_resolution_scale.load(std::memory_order_relaxed);
  if (!scale) {
    scale = uint32_t(std::clamp(REXCVAR_GET(pgr4_native_resolution_scale), 1, 4));
    g_draw_resolution_scale.store(scale, std::memory_order_relaxed);
  }
  return scale;
}
void SetDrawResolutionScale(uint32_t scale) {
  g_draw_resolution_scale.store(std::clamp(scale, 1u, 4u), std::memory_order_relaxed);
}

struct NativeRenderer::Csv {
  std::unique_ptr<AsyncFile> file;
  // Window for the log summary.
  uint64_t frames = 0, draws = 0, draw_ns = 0, swap_ns = 0, frame_ns = 0, hook_ns = 0,
           hook_wait_ns = 0;
  // Profile: the window's stage ticks.
  uint64_t stage_ticks[profile::kStageCount] = {}, track_calls = 0;
  TextureCache::Stats tex_prev;                  // texture counters at the previous CSV row
  uint64_t evicted_prev = 0, evict_ns_prev = 0;  // the same for every row (tex_prev: profile)
  uint64_t occ_unknown_prev = 0;                 // OcclusionQueries::unknown_pairs() likewise
  bool luma = false;                             // --pgr4_native_luma_probe columns
  std::string line;                              // the row being written
};

namespace {
// Set once the device or swapchain failed; the native path stops.
std::atomic<bool> g_failed{false};

// The game window (the SDK's display window), and ReXGlue's presenter, which presents into it
// unless the renderer does (OwnGameWindow).
rex::ui::Window* GameWindow() {
  rex::Runtime* runtime = rex::Runtime::instance();
  return runtime ? runtime->display_window() : nullptr;
}
rex::ui::Presenter* SdkPresenter() {
  rex::Runtime* runtime = rex::Runtime::instance();
  rex::system::IGraphicsSystem* graphics = runtime ? runtime->graphics_system() : nullptr;
  return graphics ? graphics->presenter() : nullptr;
}

// `path`, or the first of <stem>.1<ext>, <stem>.2<ext>... that does not exist: a title launched
// from this one gets this process's arguments (games/common/title_launch.cpp), and PGR4 started
// again after Geometry Wars must not overwrite the first run's files.
std::string UnusedPath(const std::string& path) {
  std::filesystem::path p(path);
  std::error_code ec;
  for (int i = 1; std::filesystem::exists(p, ec); ++i) {
    p = path;
    p.replace_filename(p.stem().string() + "." + std::to_string(i) + p.extension().string());
  }
  return p.string();
}

bool FlagOn(const char* name) {
  const std::string v = rex::cvar::GetFlagByName(name);
  return v == "true" || v == "1";
}

// One column of the frame CSV: its name in the header and its value in this frame's row, so
// that the header and the rows come from one list.
struct CsvCell {
  enum Format : uint8_t { kUnsigned, kSigned, kHex4, kFixed1, kFixed3, kFixed4 };
  const char* name;
  Format format;
  uint64_t u;  // kUnsigned, kSigned (two's complement), kHex4
  double d;    // kFixed*: digits after the point
};
CsvCell Uint(const char* name, uint64_t v) { return {name, CsvCell::kUnsigned, v, 0.0}; }
CsvCell Int(const char* name, int64_t v) { return {name, CsvCell::kSigned, uint64_t(v), 0.0}; }
CsvCell Hex4(const char* name, uint64_t v) { return {name, CsvCell::kHex4, v, 0.0}; }
CsvCell Fix1(const char* name, double v) { return {name, CsvCell::kFixed1, 0, v}; }
CsvCell Fix3(const char* name, double v) { return {name, CsvCell::kFixed3, 0, v}; }
CsvCell Fix4(const char* name, double v) { return {name, CsvCell::kFixed4, 0, v}; }

// The cell's name (header) or value, after a comma unless it is the line's first.
void AppendCsvCell(const CsvCell& c, bool header, bool comma, std::string* line) {
  if (comma) line->push_back(',');
  if (header) {
    line->append(c.name);
    return;
  }
  char text[64];
  int n = 0;
  switch (c.format) {
    case CsvCell::kUnsigned:
      n = std::snprintf(text, sizeof(text), "%llu", (unsigned long long)c.u);
      break;
    case CsvCell::kSigned:
      n = std::snprintf(text, sizeof(text), "%lld", (long long)int64_t(c.u));
      break;
    case CsvCell::kHex4:
      n = std::snprintf(text, sizeof(text), "%04llX", (unsigned long long)c.u);
      break;
    case CsvCell::kFixed1:
      n = std::snprintf(text, sizeof(text), "%.1f", c.d);
      break;
    case CsvCell::kFixed3:
      n = std::snprintf(text, sizeof(text), "%.3f", c.d);
      break;
    case CsvCell::kFixed4:
      n = std::snprintf(text, sizeof(text), "%.4f", c.d);
      break;
  }
  line->append(text, size_t(std::clamp(n, 0, int(sizeof(text)) - 1)));
}

void AppendCsvCells(std::span<const CsvCell> cells, bool header, bool leading_comma,
                    std::string* line) {
  for (size_t i = 0; i < cells.size(); ++i)
    AppendCsvCell(cells[i], header, i || leading_comma, line);
}

// The window's presenter belongs to the UI thread.
void ConnectSdkPresenter(bool connect) {
  rex::ui::Window* window = GameWindow();
  rex::ui::Presenter* presenter = SdkPresenter();
  if (window && presenter)
    window->app_context().CallInUIThreadSynchronous(
        [&] { window->SetPresenter(connect ? presenter : nullptr); });
}

}  // namespace

// ---------------------------------------------------------------------------------------------
// Render thread mode (renderer.h).

struct NativeRenderer::Queue {
  // Commands per batch before the guest thread hands it over (and at every Swap). Each
  // hand-over can wake the render thread (a syscall), so batches are large.
  static constexpr size_t kBatchCommands = 256;

  enum Kind : uint8_t { kDraw, kClear, kResolve, kSwap, kQuery, kWorldMarker };
  struct Cmd {
    Kind kind;
    uint32_t index;    // into the batch's vector of that kind
    uint32_t reg_end;  // Batch::regs up to here are applied before the command
  };
  struct DrawCmd {
    DrawState state;  // regs and immediate ucode pointers are filled in on the render thread
    DrawPrep prep;
    uint32_t copy_begin, copy_end;    // Batch::copies
    uint32_t audit_begin, audit_end;  // Batch::audits
  };
  struct SwapCmd {
    SwapCall call;
    // Guest-thread numbers of the frame, added to the render thread's before its CSV row.
    uint64_t hook_ns, hook_wait_ns, hook_max_ns, state_fail, track_calls, pad;
    uint64_t guest_begin_ns, guest_swap_ns, pace_wait_ns;
    DrawRenderer::PrepareCounters prep;
    uint64_t ticks[profile::kStageCount];
    uint32_t log_frames;  // a marked Swap with --pgr4_native_mark_audit: the frames to log
  };
  struct Batch {
    std::vector<Cmd> cmds;
    RegLog regs;
    std::vector<VertexCopy> copies;
    std::vector<uint32_t> segments;  // indices into copies where a copy segment starts
    std::vector<AuditRange> audits;
    std::vector<DrawCmd> draws;
    std::vector<ClearCall> clears;
    std::vector<ResolveParams> resolves;
    std::vector<SwapCmd> swaps;
    std::vector<QueryCall> queries;
    void Clear() {
      cmds.clear();
      regs.clear();
      copies.clear();
      segments.clear();
      audits.clear();
      draws.clear();
      clears.clear();
      resolves.clear();
      swaps.clear();
      queries.clear();
    }
  };

  std::mutex mutex;
  std::condition_variable work_cv, done_cv;
  std::deque<std::unique_ptr<Batch>> pending;  // guest -> render thread
  std::vector<std::unique_ptr<Batch>> spare;   // render -> guest thread
  uint64_t frames_done = 0;                    // Swaps the render thread finished (mutex)
  // Local change: resolves read back (ResolveParams::readback), queued (guest thread) and
  // written into guest memory (mutex, done_cv).
  uint64_t readbacks_queued = 0, readbacks_done = 0;
  // Local change (02/12/2026): write-backs asked at a texture lock (BeforeTextureLock, any guest
  // thread), served by the render thread once it has run their resolve (executed_order); `done`
  // under the mutex, done_cv.
  struct LockRequest {
    ResolveParams params;
    ReadBackStats stats;
    bool done = false;
    bool full_rgb = false;  // the photo's save: the whole image at its scale too (stats.rgb)
  };
  std::deque<LockRequest*> lock_requests;
  // The guest order of the last resolve the render thread ran (ExecuteResolve).
  std::atomic<uint64_t> executed_order{0};
  bool LockReady() const {  // under the mutex
    const uint64_t done = executed_order.load(std::memory_order_acquire);
    for (const LockRequest* r : lock_requests)
      if (r->params.order <= done) return true;
    return false;
  }
  // Frames whose fence the GPU reached (render thread writes; DrawRenderer::Prepare's tags).
  std::atomic<uint64_t> gpu_frames_done{0};
  std::thread thread;

  // Guest thread. The tracker records the register changes straight into the current batch.
  std::unique_ptr<Batch> current = std::make_unique<Batch>();
  Queue() { GuestState().RecordInto(&current->regs); }
  uint64_t frame = 0;  // Swaps queued
  bool capture_armed = false;
  // Time in the On* calls this frame: the Swap's in ns, the others' in ticks, summed per call
  // and converted at the Swap.
  uint64_t hook_ns = 0, hook_wait_ns = 0, hook_max_ns = 0, state_fail = 0;
  uint64_t hook_ticks = 0, hook_max_ticks = 0;
  uint64_t begin_ns = 0, pace_wait_ns = 0;  // the frame being captured (FrameStats)
  void AddHook(uint64_t ticks) {
    hook_ticks += ticks;
    hook_max_ticks = std::max(hook_max_ticks, ticks);
  }

  // Render thread.
  uint32_t regs[kGuestRegisterCount] = {};
  std::deque<std::pair<uint64_t, uint64_t>> frame_fences;  // (frames submitted, their fence)

  void Publish() {
    std::unique_ptr<Batch> next;
    {
      std::lock_guard<std::mutex> lock(mutex);
      pending.push_back(std::move(current));
      if (!spare.empty()) {
        next = std::move(spare.back());
        spare.pop_back();
      }
    }
    work_cv.notify_one();
    current = next ? std::move(next) : std::make_unique<Batch>();
    GuestState().RecordInto(&current->regs);
  }
  void Push(Kind kind, uint32_t index) {
    current->cmds.emplace_back(kind, index, uint32_t(current->regs.size()));
    if (kind != kSwap && current->cmds.size() >= kBatchCommands) Publish();
  }
  // Blocks the guest thread until the render thread finished `frames` Swaps; returns the ns.
  uint64_t WaitFrames(uint64_t frames) {
    std::unique_lock<std::mutex> lock(mutex);
    if (frames_done >= frames) return 0;
    const uint64_t t0 = NowNs();
    HangMark hang_mark(HangWhat::kGuestWaitFrames, frames);  // local change: the freeze probe
    done_cv.wait(lock, [&] { return frames_done >= frames; });
    return NowNs() - t0;
  }
};

// Local change (02/12/2026, GitHub issue #41): the last resolve into each destination, for the
// write-back at a texture lock (NoteResolve, BeforeTextureLock), and the probe's counts.
struct NativeRenderer::LockState {
  struct Entry {
    ResolveParams params;       // the last resolve into this destination
    uint64_t written_back = 0;  // the order of the last one written into guest memory
  };
  std::mutex mutex;
  std::unordered_map<uint32_t, Entry> resolves;  // by destination address
  std::atomic<std::thread::id> producer{};        // the guest thread that queues the frames
  std::atomic<uint64_t> locks{0}, on_resolve{0}, written{0}, wait_ns{0};
  uint64_t probe_ns = 0;  // the producer's
};

NativeRenderer* NativeRenderer::Get() {
  if (!(REXCVAR_GET(pgr4_native) || REXCVAR_GET(pgr4_native_primary)) || g_failed) return nullptr;
  // Never destroyed: the process exits with the game, and the guest thread may still be in a
  // hook during static destruction.
  static NativeRenderer* r = [] {
    auto* n = new NativeRenderer();
    if (!n->Initialize()) {
      REXLOG_ERROR("PGR4 native: initialization failed; native path off for this run");
      if (Pgr4PcTest()) Pgr4PcTestLost("the renderer's start");  // local change (29/12/2026)
      g_failed = true;
      delete n;
      return static_cast<NativeRenderer*>(nullptr);
    }
    live_.store(n, std::memory_order_release);
    return n;
  }();
  return g_failed ? nullptr : r;
}

// Local change (pgr4 project): bind_screenshot (F1). The next frame shown, as the game drew it
// (the front buffer at the render resolution: the draw resolution scale's, before the
// presentation's scaling to the window), to screenshots\PGR4_<date>_<time>.png beside the
// executable; with pgr4_native_screenshot_textures (development), the textures of the next
// frame's draws beside it (.tsv), to find a texture seen in the picture.
REXCVAR_DEFINE_INT32(pgr4_native_screenshot_burst, 0, "PGR4 native",
                     "Development: F1 takes this many frames in a row (0 or 1: one)");
// The screenshots' folder (created) and a file name PGR4_<date>_<time> there, without extension.
static std::filesystem::path ScreenshotPath() {
  wchar_t exe[MAX_PATH] = {};
  GetModuleFileNameW(nullptr, exe, MAX_PATH);
  const std::filesystem::path dir = std::filesystem::path(exe).parent_path() / "screenshots";
  std::error_code ec;
  std::filesystem::create_directories(dir, ec);
  const auto now = std::chrono::system_clock::now();
  const std::time_t t = std::chrono::system_clock::to_time_t(now);
  std::tm tm{};
  localtime_s(&tm, &t);
  char name[64];
  std::snprintf(name, sizeof(name), "PGR4_%04d-%02d-%02d_%02d-%02d-%02d-%03d", tm.tm_year + 1900,
                tm.tm_mon + 1, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec,
                int(std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch())
                        .count() %
                    1000));
  return dir / name;
}

void NativeRenderer::TakeScreenshot() {
  const std::filesystem::path path = ScreenshotPath();
  present_->RequestScreenshot(std::filesystem::path(path).concat(".png"));
  if (REXCVAR_GET(pgr4_native_screenshot_textures))
    draw_->RecordFrameTextures(std::filesystem::path(path).concat(".tsv"));
}

// Local change (02/12/2026, Tazz: « la photo exacte »): the photo mode's photo, as the game saves
// it (its JPEG is made from the same image at 1280x720), at the render scale, to
// screenshots/PGR4_<date>_<time>.png beside the executable, written on its own thread.
// The log line says what the photo was drawn at: the source target's pixels per guest pixel
// against the image's scale (below it: the upscaler's scene at its input size).
// Local change (23/12/2026): the photo is the mean of the shutter's front buffers (psScreenShot,
// EA7B1008C7F2D3F4: each times 1/n, added), so before the display's curve as they are; it takes
// that curve here (Presenter::DisplayTable), as the photo does when the game shows it. The JPEG
// stays the game's: it is loaded back and shown through the curve.
void NativeRenderer::SavePhotoPng(std::vector<uint8_t> rgb, uint32_t width, uint32_t height,
                                  uint64_t order, uint32_t scale, float src_x, float src_y) {
  const std::filesystem::path path = std::filesystem::path(ScreenshotPath()).concat(".png");
  std::vector<uint8_t> table;
  bool ramp = false;
  if (REXCVAR_GET(pgr4_native_photo_png_display)) {
    table.resize(Presenter::kDisplayTableSize);
    ramp = present_->DisplayTable(table.data());
  }
  std::thread([rgb = std::move(rgb), width, height, order, scale, src_x, src_y, path,
               table = std::move(table), ramp]() mutable {
    const auto t0 = std::chrono::steady_clock::now();
    if (g_pgr4_dev.load(std::memory_order_relaxed) && width > scale && height > scale &&
        rgb.size() >= size_t(width) * height * 3) {
      // Development (24/12/2026): the photo's first row and column against the first one its
      // rectangle covers (pgr4_native_photo_edge_fill), black against an image: at fault.
      const uint32_t first = scale >> 1;
      auto mean = [&](bool row, uint32_t at) {
        uint64_t sum = 0;
        const uint32_t n = row ? width : height;
        for (uint32_t i = 0; i < n; ++i) {
          const size_t t = (row ? size_t(at) * width + i : size_t(i) * width + at) * 3;
          sum += uint32_t(rgb[t]) + rgb[t + 1] + rgb[t + 2];
        }
        return double(sum) / (double(n) * 3.0);
      };
      const double r0 = mean(true, 0), r1 = mean(true, first), c0 = mean(false, 0),
                   c1 = mean(false, first);
      REXLOG_INFO("PGR4 native photo edge{}: row 0 mean {:.2f}, row {} {:.2f}; column 0 {:.2f}, column "
                  "{} {:.2f} (scale {})",
                  (r0 == 0.0 && r1 > 0.0) || (c0 == 0.0 && c1 > 0.0) ? " FAULT" : "", r0, first, r1,
                  c0, first, c1, scale);
    }
    uint64_t before = 0, after = 0;  // the log's means
    for (size_t i = 0; i < rgb.size(); ++i) {
      before += rgb[i];
      if (!table.empty()) rgb[i] = table[(i % 3) * 256 + rgb[i]];
      after += rgb[i];
    }
    const double n = double(std::max<size_t>(rgb.size(), 1));
    if (table.empty())
      REXLOG_INFO("PGR4 native photo: the PNG without the display's curve "
                  "(pgr4_native_photo_png_display off), mean {:.1f}", before / n);
    else
      REXLOG_INFO("PGR4 native photo: the PNG through the display's curve{}: 64/128/191 -> R {} {} "
                  "{}, G {} {} {}, B {} {} {}, mean {:.1f} -> {:.1f}",
                  ramp ? "" : " (NO GAMMA RAMP YET, the brightness alone)", table[64], table[128],
                  table[191], table[256 + 64], table[256 + 128], table[256 + 191], table[512 + 64],
                  table[512 + 128], table[512 + 191], before / n, after / n);
    const bool ok = present_debug::WritePng(path.c_str(), rgb, width, height);
    const double ms =
        std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
    if (ok)
      REXLOG_INFO("PGR4 native photo: saved at the render scale, {}x{} (scale {}; drawn at "
                  "{:.3f} x {:.3f} host pixels per guest pixel{}), to {} ({:.0f} ms, resolve "
                  "order {})",
                  width, height, scale, src_x, src_y,
                  src_x < float(scale) - 0.01f || src_y < float(scale) - 0.01f
                      ? ": the upscaler's input size, fewer pixels than the image"
                      : "",
                  rex::path_text(path), ms, order);
    else
      REXLOG_WARN("PGR4 native photo: the PNG at the render scale could not be written to {}",
                  rex::path_text(path));
  }).detach();
}

NativeRenderer::~NativeRenderer() {
  if (overlay_bound_) {
    rex::ui::UnregisterBind("bind_overlay");
    rex::ui::UnregisterBind("bind_original_look");
  }
  overlay_.reset();
  if (switch_bound_) rex::ui::UnregisterBind("bind_renderer_switch");
  if (upscaler_bound_) {
    rex::ui::UnregisterBind("bind_upscaler");
    rex::ui::UnregisterBind("bind_upscaler_debug");
    rex::ui::UnregisterBind("bind_screenshot");
  }
}

bool NativeRenderer::Initialize() {
  device_ = std::make_unique<D3D12Device>();
  uint32_t w = uint32_t(std::max(64, REXCVAR_GET(pgr4_native_width)));
  uint32_t h = uint32_t(std::max(64, REXCVAR_GET(pgr4_native_height)));
  const bool primary = primary_ = REXCVAR_GET(pgr4_native_primary);
  const bool paced = primary && REXCVAR_GET(pgr4_native_frame_latency) > 0;
  // The pacer, or with the CSV only its log of the presents shown.
  const bool pacer = paced || (primary && !REXCVAR_GET(pgr4_native_csv).empty());
  HWND game_window = nullptr;
  if (primary) {
    // The first D3D call comes after the SDK opened its window; wait briefly in case not.
    for (int i = 0; i < 100 && !game_window; ++i) {
      if (rex::ui::Window* window = GameWindow())
        game_window = static_cast<HWND>(window->GetNativeWindowHandle());
      if (!game_window) Sleep(50);
    }
    if (!game_window) {
      REXLOG_ERROR("PGR4 native: --pgr4_native_primary: no game window found");
      return false;
    }
    // The pacer needs FIFO: vkd3d-proton releases the frame latency waitable on the display's
    // present feedback only for capped present modes, and on the blit for the others. Without
    // the pacer, the same switch as the SDK presenter's.
    device_->set_vsync(paced || FlagOn("d3d12_present_vsync"));
    device_->set_frame_latency_waitable(pacer);
  }
  if (!device_->Initialize(w, h, primary ? L"PGR4 native" : L"PGR4 native (debug)", game_window))
    return false;
  if (REXCVAR_GET(pgr4_native_gpu_timing)) {
    if (device_->EnableGpuTimer()) {
      gpu_timer_ = device_->gpu_timer();
      gpu_timer_->set_per_shader(REXCVAR_GET(pgr4_native_gpu_timing_shaders));
    } else
      REXLOG_ERROR("PGR4 native: GPU timing unavailable");
  }
  // Local change: the in-game settings overlay (overlay.h).
  overlay_ = std::make_unique<Overlay>(*device_);
  if (primary) {
    rex::ui::RegisterBind("bind_overlay", "F2",
                          "PGR4 native: show or hide the settings overlay (DLSS, FSR, frame "
                          "generation, resolution)",
                          [this] {
                            if (overlay_) overlay_->Toggle();
                          });
    // Local change (pgr4 project): in a release (no settings overlay, its key empty in the toml), F2
    // switches between the game as it was and our version, live and not saved. The developer's F2
    // stays the overlay. Also on a toml made before this key existed.
    rex::ui::RegisterBind("bind_original_look", "",
                          "PGR4 native: switch between the game as it was and the enhanced version",
                          [] {
                            const bool original = !REXCVAR_GET(pgr4_native_original_look);
                            REXCVAR_SET(pgr4_native_original_look, original);
                            REXLOG_INFO("PGR4 native: {}", original ? "the game as it was" : "enhanced");
                          });
    if (rex::cvar::GetFlagByName("bind_overlay").empty() &&
        rex::cvar::GetFlagByName("bind_original_look").empty())
      rex::cvar::SetFlagByName("bind_original_look", "F2");
    // Local change (22/11/2026, settings version 6, src/pgr4_profile.cpp): the keys the game kept.
    REXLOG_INFO("PGR4 native: keys: bind_overlay '{}', bind_original_look '{}', bind_screenshot '{}', "
                "bind_settings '{}', bind_debug_overlay '{}', bind_achievements '{}', "
                "pgr4_free_camera {}",
                rex::cvar::GetFlagByName("bind_overlay"), rex::cvar::GetFlagByName("bind_original_look"),
                rex::cvar::GetFlagByName("bind_screenshot"), rex::cvar::GetFlagByName("bind_settings"),
                rex::cvar::GetFlagByName("bind_debug_overlay"),
                rex::cvar::GetFlagByName("bind_achievements"),
                rex::cvar::GetFlagByName("pgr4_free_camera"));
    overlay_bound_ = true;
  }
  paced_ = paced;
  if (!CreatePipeline()) return false;
  // Beside the Xenos plugin (debug window) the plugin's fake counts are the game's.
  if (primary && REXCVAR_GET(pgr4_native_occlusion)) {
    occlusion_ = std::make_unique<OcclusionQueries>();
    if (!occlusion_->Initialize(device_->device()) ||
        !rex::cvar::SetFlagByName("occlusion_query_external", "true")) {
      REXLOG_ERROR(
          "PGR4 native: occlusion queries unavailable (patches/0049 missing?); every query "
          "reports its draw visible");
      occlusion_.reset();
    }
  }
  // Only once native is up: from here the Xenos plugin does no draw, copy or swap work, and its
  // command processor only runs fences, write-backs and interrupts.
  if (primary && !rex::cvar::SetFlagByName("gpu_skip_draws", "true"))
    REXLOG_ERROR(
        "PGR4 native: could not set gpu_skip_draws (patches/0031 missing?); "
        "Xenos keeps drawing");
  // A handheld has no keyboard for the replay name prompt; the title's default name is what
  // confirming the dialog unchanged returns.
  if (primary && !rex::cvar::SetFlagByName("xam_keyboard_accept_default", "true"))
    REXLOG_ERROR(
        "PGR4 native: could not set xam_keyboard_accept_default "
        "(patches/0024 missing?)");
  if (primary && REXCVAR_GET(pgr4_native_renderer_switch)) {
    rex::ui::RegisterBind("bind_renderer_switch", "F9",
                          "PGR4 native: switch between the native renderer and the Xenos plugin",
                          [this] { switch_requested_.store(true, std::memory_order_relaxed); });
    switch_bound_ = true;
  }
  if (primary) {
    // Local change (pgr4 project): F7 and F8 are development keys, without a default (a release
    // has neither); the developer's pgr4.toml sets them (bind_upscaler = "F7",
    // bind_upscaler_debug = "F8").
    rex::ui::RegisterBind(
        "bind_upscaler", "",
        "PGR4 native: switch the 3D scene between MSAA and FidelityFX Super Resolution",
        [this] { upscaler_switch_requested_.store(true, std::memory_order_relaxed); });
    rex::ui::RegisterBind(
        "bind_upscaler_debug", "",
        "PGR4 native: show FidelityFX Super Resolution's debug view (its inputs and history)",
        [this] { upscaler_debug_requested_.store(true, std::memory_order_relaxed); });
    rex::ui::RegisterBind(
        "bind_screenshot", "F1",
        "PGR4: screenshot at the render resolution (screenshots\\ beside the executable)",
        [this] { screenshot_requested_.store(true, std::memory_order_relaxed); });
    upscaler_bound_ = true;
  }
  csv_ = std::make_unique<Csv>();
  profile::enabled.store(REXCVAR_GET(pgr4_native_profile), std::memory_order_relaxed);
  if (profile::On()) LoadShaderFamilies();  // local change
  const std::string path = REXCVAR_GET(pgr4_native_csv).empty()
                               ? std::string()
                               : UnusedPath(REXCVAR_GET(pgr4_native_csv));
  if (!path.empty()) {
    csv_->file = AsyncFile::Create(path);
    if (csv_->file) {
      csv_->luma = REXCVAR_GET(pgr4_native_luma_probe);
      std::string header;
      AppendCsvColumns(FrameStats{}, 0, true, &header);
      csv_profile_ = profile::On();  // local change
      if (csv_profile_) AppendCsvProfileColumns(true, &header);
      if (csv_->luma) AppendCsvLumaColumns(true, &header);
      header += '\n';
      csv_->file->Append(header);
    } else {
      REXLOG_ERROR("PGR4 native: cannot open {}", path);
    }
  }
  if (pacer) {
    std::unique_ptr<AsyncFile> log;
    if (!path.empty()) {
      const std::string log_path =
          path.substr(0, path.size() - (path.ends_with(".csv") ? 4 : 0)) + "-presents.csv";
      if (!(log = AsyncFile::Create(log_path)))
        REXLOG_ERROR("PGR4 native: cannot open {}", log_path);
    }
    pacer_ = std::make_unique<FramePacer>(FramePacer::Options{
        .frame_latency = uint32_t(std::max(0, REXCVAR_GET(pgr4_native_frame_latency))),
        .low_latency = REXCVAR_GET(pgr4_native_low_latency),
        .latency_margin_ns =
            uint64_t(std::max(0, REXCVAR_GET(pgr4_native_latency_margin_us))) * 1000,
        .log = std::move(log)});
    if (pacer_->frame_latency() > 0)
      REXLOG_INFO("PGR4 native: frames paced on the display, at most {} begun but not shown",
                  pacer_->frame_latency());
  }
  frame_start_ns_ = NowNs();
  locks_ = std::make_unique<LockState>();  // local change (02/12/2026)
  if (REXCVAR_GET(pgr4_native_render_thread)) {
    queue_ = std::make_unique<Queue>();
    queue_->thread = std::thread([this] { RenderThreadMain(); });
    REXLOG_INFO("PGR4 native: recording on the render thread");
  }
  return true;
}

// The pipeline from the render targets to the Presenter (Initialize's; local change: also
// RebuildPipeline's, for a new draw resolution scale or anisotropy). False (logged) on failure.
// Development (08/12/2026): CreatePipeline's steps' ends (NowNs), for the rebuild probe
// (RebuildPipeline logs them; rebuild_probe.h).
namespace {
uint64_t g_create_marks[9] = {};
}  // namespace

bool NativeRenderer::CreatePipeline() {
  uint64_t* const mark = g_create_marks;
  mark[0] = NowNs();
  rt_ = std::make_unique<RenderTargets>();
  if (!rt_->Initialize(device_->device())) return false;
  if (const int32_t msaa = REXCVAR_GET(pgr4_native_msaa);
      msaa == 1 || msaa == 2 || msaa == 4 || msaa == 8) {
    scene_msaa_ = rt_->SupportedSamples(uint32_t(msaa));
    if (scene_msaa_ != uint32_t(msaa))
      REXLOG_WARN("PGR4 native: {}x MSAA unsupported; the scene takes {}x", msaa, scene_msaa_);
  } else {
    REXLOG_ERROR("PGR4 native: --pgr4_native_msaa={} is not 1, 2, 4 or 8", msaa);
  }
  mark[1] = NowNs();
  resolver_ = std::make_unique<Resolver>();
  if (!resolver_->Initialize(device_->device(), rt_.get(), device_->command_queue())) return false;
  resolver_->set_gpu_timer(gpu_timer_);
  mark[2] = NowNs();
  scene_effects_ = std::make_unique<SceneEffects>();
  if (scene_effects_->Initialize(device_->device())) {
    scene_effects_->set_camera(&camera_);
    resolver_->set_scene_effects(scene_effects_.get());
  } else {
    REXLOG_ERROR("PGR4 native: scene effects (GTAO) unavailable");
    scene_effects_.reset();
  }
  // Local change (20/12/2026): DLSS 5 (neural_rendering.h), only on an RTX 40 or 50 with the model's
  // file there; it makes nothing before it is switched on.
  NeuralRendering::Detect(device_->device());
  if (NeuralRendering::Available()) neural_ = std::make_unique<NeuralRendering>(*device_);
  // Local change (20/11/2026): the volumetric light (volumetrics.h). Local change (22/11/2026):
  // only with the launcher's VOLUMETRIC EFFECTS on (pgr4_native_volumetric_effects); off, none made.
  mark[3] = NowNs();
  if (REXCVAR_GET(pgr4_native_volumetric_effects)) volumetrics_ = std::make_unique<Volumetrics>();
  if (!volumetrics_) {
    REXLOG_INFO("PGR4 native: volumetric effects off (the launcher's choice)");
  } else if (volumetrics_->Initialize(device_->device())) {
    volumetrics_->set_camera(&camera_, camera_clip_);
    resolver_->set_volumetrics(volumetrics_.get());
  } else {
    REXLOG_ERROR("PGR4 native: volumetric light unavailable");
    volumetrics_.reset();
  }
  mark[4] = NowNs();
  if (FrameGeneration::Requested() && !paced_)
    REXLOG_ERROR("PGR4 native: frame generation needs the frame pacer (--pgr4_native_primary)");
  // Local change: DLSS-G's HUD-less image, also beside FidelityFX's frame generation (the game's
  // Graphics page switches between them with the upscaler, pgr4_menu.cpp).
  // Local change (branch xe): for XeSS-FG too (its UI composed from it: xess.h).
  if ((streamline::FrameGenerationRequested() && REXCVAR_GET(pgr4_native_dlss_fg_hudless)) ||
      (xess::FgRequested() && REXCVAR_GET(pgr4_native_xess_fg_hudless)))
    hudless_capture_ = std::make_unique<HudlessCapture>(*device_, *resolver_);
  // Local change (11/12/2026, branch xe, pgr4_native_xess_render_thread): XeSS-SR made on the
  // thread that runs it (xess_sr_developer_guide, "Thread safety": "all calls to the XeSS-SR API
  // must be done from the same thread where XeSS-SR was initialized"): with XeSS asked, the
  // upscaler made at the first frame's BeginFrameModules (the render thread, as the menu's switch
  // and its recreations), not here (the thread starting the renderer: run.log 11/12/2026, XeSS-SR
  // made on t17568, run on t30356).
  if (Upscaler::Requested() && xess::SrRequested() && REXCVAR_GET(pgr4_native_xess_render_thread)) {
    SwitchUpscaler(false);
    RequestUpscaler(true);
  } else {
    SwitchUpscaler(Upscaler::Requested());
  }
  // (11/12/2026, branch xe: after the upscaler's request, which XessFgWanted reads: FidelityFX's frame
  // generation not made at the start beside XeSS-FG's proxy.)
  ApplyFsrFrameGeneration();
  mark[5] = NowNs();
  textures_ = std::make_unique<TextureCache>(device_->device(), rex::system::kernel_memory());
  textures_->SetResolvedLookup([this](uint32_t a) { return resolver_->Find(a); });
  textures_->SetGuestSize(
      [this](ID3D12GraphicsCommandList* list, const ResolvedImage& image, ID3D12Resource* source) {
        return resolver_->GuestSize(list, image, source);
      });
  textures_->SetCaptureOrder(REXCVAR_GET(pgr4_native_texture_capture_order));
  resolver_->SetChangedCallback([this](uint32_t a) { textures_->OnResolved(a); });
  mark[6] = NowNs();
  draw_ = std::make_unique<DrawRenderer>(*this);
  if (!draw_->Initialize()) return false;
  mark[7] = NowNs();
  // Local change (24/11/2026, branch cpu_thread): a pipeline rebuilt on the render thread.
  if (queue_) draw_->EnableEncodeFeed(true);
  resolver_->set_scene_end([this](ID3D12GraphicsCommandList* list, RenderTargets& targets,
                                  const SurfaceRegs& regs) {
    return draw_->OnSceneEnd(list, targets, regs);
  });
  present_ = std::make_unique<Presenter>(*this);
  if (!present_->Initialize()) return false;
  mark[8] = NowNs();
  return true;
}

// Local change (pgr4 project): the pipeline made again with the settings the overlay changed
// (overlay.h): draw resolution scale and anisotropy. The device, swapchain, Streamline and pacer
// stay; the textures and resolved images start over (each frame's are made again by its draws).
bool NativeRenderer::RebuildPipeline() {
  const bool made = MakePipelineAgain();
  if (!made && Pgr4PcTest()) Pgr4PcTestLost("the pipeline made again");  // local change (29/12/2026)
  return made;
}

bool NativeRenderer::MakePipelineAgain() {
  // Between frames (a Swap's end, the render thread idle): no recorded draw holds the old one.
  const uint64_t t0 = NowNs();
  aniso_requested_.store(false, std::memory_order_relaxed);  // the new draw renderer reads it
  // Development (08/12/2026, rebuild_probe.h): each step's end, logged below (dev only).
  uint64_t m[12] = {};
  int k = 0;
  upscaler_recreate_requested_.store(false, std::memory_order_relaxed);
  device_->WaitIdle();
  m[k++] = NowNs();  // 0 wait idle
  const bool on = upscaler_on_;
  const bool dlss_left =
      (upscaler_ && upscaler_->dlss()) || (parked_upscaler_ && parked_upscaler_->dlss());
  upscaler_.reset();
  parked_upscaler_.reset();  // local change: the one kept goes too (another scale)
  if (dlss_left && REXCVAR_GET(pgr4_native_dlss_free_first))
    streamline::FreeDlss("before the pipeline is made again");
  upscaler_on_ = false;
  m[k++] = NowNs();  // 1 upscalers
  neural_.reset();  // local change (20/12/2026), the GPU idle
  hudless_capture_.reset();
  frame_generation_.reset();
  m[k++] = NowNs();  // 2 hud-less image, frame generation
  present_.reset();
  m[k++] = NowNs();  // 3 presenter
  draw_.reset();
  m[k++] = NowNs();  // 4 draws
  textures_.reset();
  m[k++] = NowNs();  // 5 textures
  resolver_.reset();
  m[k++] = NowNs();  // 6 resolver
  rt_.reset();
  m[k++] = NowNs();  // 7 render targets
  SetDrawResolutionScale(uint32_t(REXCVAR_GET(pgr4_native_resolution_scale)));
  if (!CreatePipeline()) {
    REXLOG_ERROR("PGR4 native: the pipeline could not be made again");
    return false;
  }
  m[k++] = NowNs();  // 8 made again
  SwitchUpscaler(on);
  m[k++] = NowNs();  // 9 the upscaler back
  REXLOG_INFO("PGR4 native: pipeline made again at resolution scale {} in {} ms",
              DrawResolutionScale(), (NowNs() - t0) / 1000000);
  if (g_pgr4_dev.load(std::memory_order_relaxed)) {
    const auto ms = [](uint64_t a, uint64_t b) { return (b - a) / 1e6; };
    const RebuildTimes& r = g_rebuild_times;
    const uint64_t* c = g_create_marks;
    REXLOG_INFO(
        "PGR4 rebuild probe: wait idle {:.1f} ms, upscalers {:.1f}, hud-less and frame generation {:.1f}, "
        "presenter {:.1f}, draws {:.1f} (body {:.1f}: encode {:.1f}, freeze probe {:.1f}, prewarm {:.1f}, "
        "pipeline workers {:.1f}, library save {:.1f}, watch arming {:.1f}; then its members {:.1f}; "
        "{} pipelines, {} pipeline jobs and {} prewarm jobs queued, {} prewarm items ready), "
        "textures {:.1f} (body {:.1f}: untile workers {:.1f} with {} jobs queued, release thread {:.1f} "
        "with {} queued; then its members {:.1f}; {} textures), resolver {:.1f}, render targets {:.1f}; "
        "made again {:.1f} (render targets {:.1f}, resolver {:.1f}, scene effects {:.1f}, volumetrics {:.1f}, "
        "frame generation and upscaler {:.1f}, texture cache {:.1f}, draws {:.1f}, presenter {:.1f}), "
        "upscaler back {:.1f}; in all {:.1f} ms",
        ms(t0, m[0]), ms(m[0], m[1]), ms(m[1], m[2]), ms(m[2], m[3]), ms(m[3], m[4]),
        r.draw_body_ns / 1e6, r.encode_ns / 1e6, r.freeze_ns / 1e6, r.prewarm_ns / 1e6, r.pso_ns / 1e6,
        r.save_ns / 1e6, r.arm_ns / 1e6, (m[4] - m[3] - r.draw_body_ns) / 1e6, r.pipelines, r.pso_jobs,
        r.prewarm_jobs, r.prewarm_ready, ms(m[4], m[5]), r.textures_body_ns / 1e6, r.untile_ns / 1e6,
        r.untile_jobs, r.release_ns / 1e6, r.release_queue, (m[5] - m[4] - r.textures_body_ns) / 1e6,
        r.textures, ms(m[5], m[6]), ms(m[6], m[7]), ms(m[7], m[8]), ms(c[0], c[1]), ms(c[1], c[2]),
        ms(c[2], c[3]), ms(c[3], c[4]), ms(c[4], c[5]), ms(c[5], c[6]), ms(c[6], c[7]), ms(c[7], c[8]),
        ms(m[8], m[9]), ms(t0, m[9]));
  }
  return true;
}

// Local change (28/11/2026, pgr4_native_fg_light_mask): the light mask pass, made once (a failure
// logged once: the frame generation as in v1.65).
bool NativeRenderer::EnsureLightMask() {
  if (!light_mask_ && !light_mask_failed_) {
    light_mask_ = std::make_unique<LightMaskPass>(*device_);
    if (!light_mask_->Initialize()) {
      light_mask_.reset();
      light_mask_failed_ = true;
      REXLOG_WARN("PGR4 native: the frame generation's light mask pass failed; as in v1.65");
    }
  }
  return light_mask_ != nullptr;
}

// Local change (28/11/2026, pgr4_native_fg_mirror_mask): at the upscaler's scene depth, the wing
// mirrors' layer compared with it (light_mask_pass.h MirrorCompare).
void NativeRenderer::SceneDepthHook(void* ctx, ID3D12GraphicsCommandList* list,
                                    const RenderTarget& depth, uint32_t width, uint32_t height) {
  NativeRenderer& r = *static_cast<NativeRenderer*>(ctx);
  if (!REXCVAR_GET(pgr4_native_fg_light_mask) || !REXCVAR_GET(pgr4_native_fg_mirror_mask) ||
      !depth.resource)
    return;
  DXGI_FORMAT mirror_format = DXGI_FORMAT_UNKNOWN;
  bool reversed = false;
  ID3D12Resource* const mirrors =
      r.draw_->MirrorLayerToRead(list, r.frame_index_, &mirror_format, &reversed);
  if (!mirrors || !r.EnsureLightMask()) return;
  r.light_mask_->MirrorCompare(list, uint32_t(r.frame_index_ & 1), depth.resource.Get(),
                               depth.srv_format, mirrors, mirror_format, reversed, width, height,
                               r.frame_index_);
  r.draw_->InvalidateListState();
}

// (11/12/2026, branch xe: offered whichever frame generation runs now; made when chosen, XeSS-FG's
// proxy left first: FollowXessFgSwapchain. Before, never in a session started with XeSS-FG.)
bool NativeRenderer::CanFsrFrameGeneration() const { return paced_; }

// The upscaler chosen: on, or switched on at the next frame's start (CreatePipeline's request with
// XeSS, the menu's), or off for the split screen only (SplitScreenUpscaler: no swapchain change).
// Local addition (12/12/2026, branch xe, Tazz: as Intel's Unreal plugin): XeSS-FG chosen after
// DLSS-G generated frames in this session applies at the next launch. Intel's plugin (XeSS 3,
// GameTechDev/XeSSUnrealPlugin): "For XeSS-FG, only one plugin can take effect due to swap chain
// override being required", "Real-time switching between frame generation techniques is not
// supported", "restart the game to make another plugin work" (its "If Relaunch is Required by
// XeSS-FG"). Measured here (12/12): XeSS-FG's proxy made after DLSS-G held 41 drawn frames a second
// at 165 Hz (82 shown) with the GPU clocked down, whatever DLSS-G's guide and sample switch-off was
// followed. The menu asks for the restart (pgr4_menu.cpp PN_AskXefg); read at each frame.
REXCVAR_DEFINE_BOOL(pgr4_native_xess_fg_relaunch_after_dlss_g, true, "PGR4 native",
                    "XeSS-FG chosen after DLSS-G generated frames in this session: applied at the "
                    "next launch (Intel's plugin: no real-time switching); off: at once");

bool NativeRenderer::XessFgNeedsRelaunch() {
  return REXCVAR_GET(pgr4_native_xess_fg_relaunch_after_dlss_g) &&
         streamline::FrameGenerationRanThisSession() && !xess::Active();
}

bool NativeRenderer::XessFgWanted() const { return XessFgChosen() && !XessFgNeedsRelaunch(); }

bool NativeRenderer::XessFgChosen() const {
  const bool chosen =
      upscaler_on_ != upscaler_switch_requested_.load(std::memory_order_relaxed) ||
      upscaler_split_off_;
  return chosen && xess::SrRequested() && xess::SrAvailable() &&
         REXCVAR_GET(pgr4_native_xess_fg) && xess::FgAvailable();
}

// Local change (pgr4 project): FidelityFX's frame generation made or dropped to follow
// --pgr4_native_frame_generation (the game's Graphics page: RequestFsrFrameGeneration), with
// the frame pacer only. Between frames.
void NativeRenderer::ApplyFsrFrameGeneration() {
  // Local change (branch xe): never with XeSS-FG's proxy swapchain (xess.h: no other frame
  // generation with it). (11/12/2026: XeSS-FG chosen now, not asked at the start.)
  const bool want = FrameGeneration::Requested() && paced_ && !XessFgWanted();
  if (want && !frame_generation_) {
    frame_generation_ = std::make_unique<FrameGeneration>(*device_, *resolver_);
    if (!frame_generation_->Initialize()) {
      REXLOG_ERROR("PGR4 native: frame generation unavailable");
      frame_generation_.reset();
    }
  } else if (!want && frame_generation_) {
    device_->WaitIdle();
    frame_generation_.reset();
  }
  if (upscaler_) upscaler_->set_frame_generation(frame_generation_.get());
  if (parked_upscaler_) parked_upscaler_->set_frame_generation(frame_generation_.get());
}

// Local change (08/12/2026): --pgr4_native_anisotropy changed (the menu, overlay.h). Only the
// samplers hold it (draw.cpp GetSamplerKey; no pipeline key, shader or other pass reads it): with
// --pgr4_native_aniso_live, they alone are made again (DrawRenderer::ApplyAnisotropy), the GPU
// idle first since recorded frames read the sampler heap's slots; off, the whole pipeline.
void NativeRenderer::RequestAnisotropy() {
  (REXCVAR_GET(pgr4_native_aniso_live) ? aniso_requested_ : rebuild_requested_)
      .store(true, std::memory_order_relaxed);
}

void NativeRenderer::ApplyAnisotropy() {
  if (!draw_) return;
  const uint64_t t0 = NowNs();
  device_->WaitIdle();
  const uint64_t t1 = NowNs();
  draw_->ApplyAnisotropy();
  REXLOG_INFO("PGR4 native: anisotropy applied, the pipeline kept (wait idle {:.1f} ms, total {:.1f} ms)",
              (t1 - t0) / 1e6, (NowNs() - t0) / 1e6);
}

// Local change (pgr4 project): --pgr4_native_msaa changed (overlay.h): the scene's sample count
// from the next frame on.
void NativeRenderer::ApplyMsaa() {
  if (const int32_t msaa = REXCVAR_GET(pgr4_native_msaa);
      msaa == 1 || msaa == 2 || msaa == 4 || msaa == 8)
    scene_msaa_ = rt_->SupportedSamples(uint32_t(msaa));
  if (!upscaler_on_) SwitchUpscaler(false);
}

ID3D12Device* NativeRenderer::d3d12() const { return device_->device(); }
ID3D12CommandQueue* NativeRenderer::command_queue() const { return device_->command_queue(); }
ID3D12GraphicsCommandList* NativeRenderer::command_list() const { return device_->command_list(); }

namespace {
// Development (--pgr4_native_profile, 18/11/2026): the vertex shaders of the cars (names vsCar*)
// and of the animated characters (vsSkinnedModel*) from shaders\shader_names.tsv beside the
// executable (hash, stage, name...), for the CSV's draw_car / cap_car / draws_car columns (and
// _skin). Read-only once loaded: both threads look them up.
std::unordered_set<uint64_t> g_car_vs, g_skin_vs;
std::unordered_map<uint64_t, std::string> g_shader_names;  // every shader's (LogPasses)
}  // namespace

void NativeRenderer::LoadShaderFamilies() {
  wchar_t exe[MAX_PATH] = {};
  GetModuleFileNameW(nullptr, exe, MAX_PATH);
  const std::filesystem::path path =
      std::filesystem::path(exe).parent_path() / "shaders" / "shader_names.tsv";
  std::ifstream in(path);
  std::string line;
  while (std::getline(in, line)) {
    const size_t a = line.find('\t'), b = a == std::string::npos ? a : line.find('\t', a + 1);
    if (b == std::string::npos) continue;
    if (line.compare(a + 1, b - a - 1, "vs") != 0) {
      // The pixel shaders' names too (LogPasses).
      g_shader_names[std::strtoull(line.substr(0, a).c_str(), nullptr, 16)] =
          line.substr(b + 1, line.find('\t', b + 1) - b - 1);
      continue;
    }
    const std::string name = line.substr(b + 1, line.find('\t', b + 1) - b - 1);
    const uint64_t hash = std::strtoull(line.substr(0, a).c_str(), nullptr, 16);
    g_shader_names[hash] = name;
    if (name.rfind("vsCar", 0) == 0) g_car_vs.insert(hash);
    else if (name.rfind("vsSkinnedModel", 0) == 0) g_skin_vs.insert(hash);
  }
  REXLOG_INFO("PGR4 native profile: {} car and {} character vertex shaders from {}",
              g_car_vs.size(), g_skin_vs.size(), rex::path_text(path));
}

int NativeRenderer::VsFamily(const DrawPrep* prep) {
  if (!prep || !prep->vs) return 0;
  const uint64_t hash = DrawRenderer::ShaderHashes(*prep).first;
  return g_car_vs.count(hash) ? 1 : g_skin_vs.count(hash) ? 2 : 0;
}
ID3D12GraphicsCommandList* NativeRenderer::recording_list() const {
  return device_->recording_list();
}
uint64_t NativeRenderer::frame_fence() const { return device_->frame_fence(); }

// Local change (22/11/2026): the settings an upscaler is made with (Upscaler::Initialize): its own
// quality mode, the render size settings, the output's size; a kept one is taken back only with
// the same.
// Local change (11/12/2026, branch xe): by the upscaler's kind (UpscalerKind), XeSS's the third.
std::string UpscalerSettingsKey(int kind) {
  // (branch xe: XeSS's exposure choice too, an init flag.)
  return fmt::format("{}|{}|{}x{}|{}|{}|{}x{}", kind,
                     kind == 2   ? REXCVAR_GET(pgr4_native_xess_mode) +
                                     (REXCVAR_GET(pgr4_native_xess_autoexposure) ? "|auto" : "|1")
                     : kind == 1 ? REXCVAR_GET(pgr4_native_dlss_mode)
                                 : REXCVAR_GET(pgr4_native_fsr_mode),
                     REXCVAR_GET(pgr4_native_upscaler_width), REXCVAR_GET(pgr4_native_upscaler_height),
                     REXCVAR_GET(pgr4_native_upscaler_target_fps),
                     REXCVAR_GET(pgr4_native_upscaler_min_height), Upscaler::OutputWidth(),
                     Upscaler::OutputHeight());
}

// Local addition (11/12/2026, branch xe): an upscaler's kind, 0 FSR, 1 DLSS, 2 XeSS; and the kind
// wanted (Upscaler::Initialize's choice: XeSS when asked, else DLSS when asked and Streamline is
// up, else FSR).
int UpscalerKind(const Upscaler& u) { return u.xess() ? 2 : u.dlss() ? 1 : 0; }
int WantedUpscalerKind() {
  return xess::SrRequested() ? 2 : streamline::DlssRequested() && streamline::Active() ? 1 : 0;
}
const char* UpscalerKindName(int kind) { return kind == 2 ? "XeSS" : kind == 1 ? "DLSS" : "FSR"; }

void NativeRenderer::SwitchUpscaler(bool on) {
  if (on && !upscaler_) {
    const uint64_t video_before = textures_ ? textures_->video_usage_now() : 0;
    upscaler_ = std::make_unique<Upscaler>();
    const bool made = upscaler_->Initialize(device_->device());
    // Local change (22/11/2026): its video memory, the adapter's use before and after (approximate).
    if (const uint64_t video_after = textures_ ? textures_->video_usage_now() : 0;
        made && video_before && video_after)
      REXLOG_INFO("PGR4 native upscaler: {} made, video memory {:+.0f} MB",
                  UpscalerKindName(UpscalerKind(*upscaler_)),
                  (double(video_after) - double(video_before)) / (1024.0 * 1024.0));
    if (!made) {
      REXLOG_ERROR("PGR4 native: upscaler unavailable; the scene keeps its MSAA");
      upscaler_.reset();
      return;
    }
    upscaler_->set_frame_generation(frame_generation_.get());
    upscaler_->set_camera(&camera_);
    upscaler_->set_scene_depth_hook(&NativeRenderer::SceneDepthHook, this);
  }
  upscaler_on_ = on;
  // The scene's targets are keyed by their sample count: the next draws make the other ones,
  // and the unused ones age out (RenderTargets::BeginFrame).
  // Local change (25/11/2026, pgr4_native_side_by_side_views): the side by side split screen's
  // views' surface (Upscaler::kSideSceneSurface) the scene's too while that layout is chosen
  // (pgr4_split_side_by_side): its scale, its samples, our effects. Read here (at the start and
  // at each upscaler or MSAA change).
  // (26/11/2026: only while the game lays out two views side by side, SideSceneWanted.)
  const uint32_t side = SideSceneWanted();
  if (side != Upscaler::SideSceneSurface())
    REXLOG_INFO("PGR4 native: the side by side views' surface {} (the game's views {}, the option {}, "
                "{}, upscaler {})",
                side ? "taken as the scene's" : "not the scene's", ::Pgr4NumViewports(),
                REXCVAR_GET(pgr4_split_side_by_side) ? "vertical" : "horizontal",
                REXCVAR_GET(pgr4_native_side_by_side_live) ? "following the game's layout"
                                                           : "following the option alone",
                on ? "on" : "off");
  Upscaler::side_scene_surface.store(side, std::memory_order_relaxed);
  if (on) {
    rt_->OverrideScene(Upscaler::kSceneSurfaceMask, Upscaler::kSceneSurface, 1,
                       upscaler_->max_scale(), side);
    rt_->SetSceneScale(upscaler_->scale());
    upscaler_->Reset();
  } else if (scene_msaa_ != 2) {
    rt_->OverrideScene(Upscaler::kSceneSurfaceMask, Upscaler::kSceneSurface, scene_msaa_,
                       UniformScale(DrawResolutionScale()), side);
  } else {
    rt_->OverrideScene(0, 0, 1, {});
  }
  resolver_->set_upscaler(upscaler());
  if (on)
    // Local change (branch xe): the upscaler made, not always FidelityFX (run.log 11/12/2026: "by
    // FidelityFX" with XeSS).
    REXLOG_INFO("PGR4 native: the scene upscaled by {}", UpscalerKindName(UpscalerKind(*upscaler_)));
  else
    REXLOG_INFO("PGR4 native: the scene with {}x MSAA", scene_msaa_);
}

void NativeRenderer::LogMemory(const char* when) const {
  MEMORYSTATUSEX m = {};
  m.dwLength = sizeof(m);
  GlobalMemoryStatusEx(&m);
  PROCESS_MEMORY_COUNTERS_EX p = {};
  p.cb = sizeof(p);
  K32GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&p), sizeof(p));
  REXLOG_INFO("PGR4 native memory, {}: Windows can still give {} of {} MB, RAM free {} of {} MB, the "
              "process {} MB committed, {} MB in RAM, video memory {} of {} MB",
              when, m.ullAvailPageFile >> 20, m.ullTotalPageFile >> 20, m.ullAvailPhys >> 20,
              m.ullTotalPhys >> 20, uint64_t(p.PrivateUsage) >> 20, uint64_t(p.WorkingSetSize) >> 20,
              textures_ ? textures_->video_usage_now() >> 20 : 0,
              textures_ ? textures_->video_budget() >> 20 : 0);
}

void NativeRenderer::FollowDlssResult() {
  if (!REXCVAR_GET(pgr4_native_dlss_failure_fallback) || !upscaler_on_ || !upscaler_ ||
      !upscaler_->dlss())
    return;
  const std::string &mode = upscaler_->dlss_mode(), &preset = upscaler_->dlss_preset();
  if (upscaler_->dlss_made()) {
    if (!dlss_ran_ || dlss_ran_mode_ != mode || dlss_ran_preset_ != preset) {
      dlss_ran_ = true;
      dlss_ran_mode_ = mode;
      dlss_ran_preset_ = preset;
      LogMemory(fmt::format("DLSS runs (mode {}, preset {})", mode, preset).c_str());
    }
    return;
  }
  if (!upscaler_->dlss_failed()) return;
  LogMemory(fmt::format("DLSS failed (mode {}, preset {})", mode, preset).c_str());
  if (dlss_ran_ && (dlss_ran_mode_ != mode || dlss_ran_preset_ != preset)) {
    REXLOG_WARN("PGR4 native DLSS: could not be made with mode {}, preset {}: back to the last that ran, "
                "mode {}, preset {} (pgr4.toml as saved)",
                mode, preset, dlss_ran_mode_, dlss_ran_preset_);
    REXCVAR_SET(pgr4_native_dlss_mode, dlss_ran_mode_);
    REXCVAR_SET(pgr4_native_dlss_preset, dlss_ran_preset_);
  } else {
    REXLOG_WARN("PGR4 native DLSS: could not be made with mode {}, preset {}, and no other setting that "
                "ran: FSR in its place (pgr4.toml as saved)",
                mode, preset);
    REXCVAR_SET(pgr4_native_dlss, false);
  }
  upscaler_recreate_requested_.store(true, std::memory_order_relaxed);
}

void NativeRenderer::BeginFrameModules() {
  draw_->FlushEncode();  // local change (24/11/2026, branch cpu_thread): settings, rebuilds
  // Local addition (11/12/2026, branch xe): XeSS-FG chosen or left in the menu (the settings applied
  // at the frame before's start): the swapchain made again for it here, at the frame's start, before
  // any of its draws (FidelityFX's frame generation dropped or made, as ApplyFsrFrameGeneration
  // below) and before the frame's Reflex or XeLL sleep. A failure leaves no swapchain, made again at
  // the Swap (OwnGameWindow), which fails the native path if that fails too.
  if (primary_) FollowXessFgSwapchain();
  // Local addition (12/12/2026, branch xe): DLSS-G chosen or left (the frame before's settings): the
  // swapchain made again with DLSS-G loaded or unloaded, its guide's section 18.
  if (primary_) FollowDlssgSwapchain();
  // Local change (11/12/2026, branch xe): DLSS-G's HUD-less capture also when DLSS-G is chosen in a
  // session started without DLSS. CreatePipeline makes it only with DLSS asked at the start, and the
  // menu's switch to DLSS rebuilds nothing: DLSS-G got no HUD-less image until a restart (as in
  // 1.81). Made at the frame's start, before its draws, as FollowXessFgSwapchain's for XeSS-FG; not
  // before DLSS-G is chosen (its copy runs at each frame once made).
  if (!hudless_capture_ && REXCVAR_GET(pgr4_native_dlss_fg_hudless) &&
      streamline::FrameGenerationActive() && streamline::DlssRequested() &&
      REXCVAR_GET(pgr4_native_dlss_fg)) {
    hudless_capture_ = std::make_unique<HudlessCapture>(*device_, *resolver_);
    REXLOG_INFO("PGR4 native: HUD-less capture made for DLSS-G (chosen in the menu)");
  }
  // Local change: the frame's Streamline token, Reflex sleep and DLSS-G mode (streamline.h).
  streamline::BeginFrame(frame_index_);
  // Local addition (11/12/2026, branch xe): XeLL's sleep and markers (xess.h; with XeSS-FG, in
  // place of Reflex), a changed frame limit applied with the GPU idle first.
  // Local change (11/12/2026, branch xe): with the render thread, the frame's id its index among
  // the queued Swaps plus one (the Swaps it finished, plus one), as the game's thread names it
  // (QueueSwap: xess::GameFrameBegin and GameFrameEnd).
  xess::BeginFrame(queue_ ? queue_->frames_done + 1 : frame_index_,
                   [this] { device_->WaitIdle(); });
  FollowDlssResult();  // local change (23/12/2026): before the settings, which may ask for others
  if (const uint64_t left = xenos_left_ns_.load(std::memory_order_relaxed);
      left && NowNs() - left > 2'000'000'000ull) {
    xenos_left_ns_.store(0, std::memory_order_relaxed);
    LogMemory("2 s after the Xenos plugin was left");
  }
  {
    // Local change: QueueSettings' (the game's Graphics page), before the requests they make.
    std::vector<std::function<void()>> settings;
    {
      std::lock_guard<std::mutex> lock(settings_mutex_);
      settings.swap(queued_settings_);
    }
    // Local addition (12/12/2026, branch xe): pgr4_native_dev_upscaler, after the page's settings
    // of this frame, as one more of them (development only).
    if (const int want = REXCVAR_GET(pgr4_native_dev_upscaler);
        want >= 0 && g_pgr4_dev.load(std::memory_order_relaxed)) {
      REXCVAR_SET(pgr4_native_dev_upscaler, -1);
      const int opened = !upscaler_on_                      ? 0
                         : REXCVAR_GET(pgr4_native_xess)    ? 3
                         : REXCVAR_GET(pgr4_native_dlss)    ? 1
                                                            : 2;
      settings.push_back([this, want, opened] {
        // The page's upscaler block, line for line (src/pgr4_menu.cpp).
        bool recreate = false;
        if (want != opened) {
          if (want) {
            const bool dlss = want == 1;
            const bool xess = want == 3;
            if (dlss != REXCVAR_GET(pgr4_native_dlss) || xess != REXCVAR_GET(pgr4_native_xess))
              recreate = true;
            REXCVAR_SET(pgr4_native_dlss, dlss);
            REXCVAR_SET(pgr4_native_xess, xess);
          }
          RequestUpscaler(want != 0);
        }
        if (want && CanFsrFrameGeneration()) RequestFsrFrameGeneration();
        REXLOG_INFO("PGR4 native dev: upscaler {} -> {} as the Graphics page (made again: {})",
                    opened, want, recreate ? "yes" : "no");
        if (recreate) RequestUpscalerRecreate();
      });
    }
    for (auto& fn : settings) fn();
  }
  // Local addition (11/12/2026, branch xe): --pgr4_native_xess_autoexposure changed live: XeSS
  // made again (the flag is its initialization's), on this thread as its other recreations.
  {
    static int xess_autoexposure = -1;
    const int now = REXCVAR_GET(pgr4_native_xess_autoexposure) ? 1 : 0;
    if (xess_autoexposure >= 0 && now != xess_autoexposure && upscaler_ &&
        UpscalerKind(*upscaler_) == 2) {
      REXLOG_INFO("PGR4 native XeSS-SR: exposure {} asked; XeSS made again",
                  now ? "computed by XeSS" : "1 (as DLSS)");
      upscaler_recreate_requested_.store(true, std::memory_order_relaxed);
    }
    xess_autoexposure = now;
  }
  if (upscaler_switch_requested_.exchange(false, std::memory_order_relaxed))
    SwitchUpscaler(!upscaler_on_);
  // Local change (26/11/2026, pgr4_native_side_by_side_live): the side by side views' surface
  // taken or left as the game's layout changes (a race's load with two players side by side, or
  // back to one view): the scene's targets set again as an upscaler or MSAA switch does.
  if (SideSceneWanted() != Upscaler::SideSceneSurface()) SwitchUpscaler(upscaler_on_);
  // Local change (pgr4 project), debug: F1 takes pgr4_native_screenshot_burst frames in a row (each
  // once the previous one is copied), to see what changes from one frame to the next.
  // The burst's frames are raw files (present.cpp), screenshotsurst_<n>.raw.
  static int burst_left = 0, burst_index = 0;
  static uint32_t burst_after = 0;
  const auto burst_shot = [&] {
    wchar_t exe[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    present_->RequestScreenshot(std::filesystem::path(exe).parent_path() / "screenshots" /
                                ("burst_" + std::to_string(burst_index++) + ".raw"));
    burst_after = Presenter::ScreenshotsCopied() + 1;
  };
  if (screenshot_requested_.exchange(false, std::memory_order_relaxed)) {
    if (REXCVAR_GET(pgr4_native_screenshot_burst) > 1) {
      burst_index = 0;
      burst_left = int(REXCVAR_GET(pgr4_native_screenshot_burst)) - 1;
      burst_shot();
    } else {
      TakeScreenshot();
    }
  } else if (burst_left > 0 && Presenter::ScreenshotsCopied() >= burst_after) {
    --burst_left;
    burst_shot();
  }
  // Local change: the overlay's live changes (overlay.h): the scene's MSAA, the upscaler made
  // again for its new settings (the whole pipeline: at a Swap, RebuildPipeline).
  if (msaa_requested_.exchange(false, std::memory_order_relaxed)) ApplyMsaa();
  if (fsr_fg_requested_.exchange(false, std::memory_order_relaxed)) ApplyFsrFrameGeneration();
  if (upscaler_recreate_requested_.exchange(false, std::memory_order_relaxed) && upscaler_) {
    const bool on = upscaler_on_;
    // Local change (22/11/2026, pgr4_native_upscaler_keep_other): the upscaler wanted (DLSS when
    // asked and Streamline is up, as Upscaler::Initialize), the one kept taken back when it is that
    // one with the same settings: no wait, nothing made; the one left kept in turn.
    // Local change (11/12/2026, branch xe): by kind (FSR, DLSS, XeSS), not DLSS or not.
    // (23/12/2026: not a DLSS that failed, FollowDlssResult.)
    const bool keep = REXCVAR_GET(pgr4_native_upscaler_keep_other) &&
                      !(upscaler_->dlss() && upscaler_->dlss_failed());
    const int want = WantedUpscalerKind();
    const int current = UpscalerKind(*upscaler_);
    const std::string current_key = UpscalerSettingsKey(current);
    if (keep && current != want && parked_upscaler_ && UpscalerKind(*parked_upscaler_) == want &&
        parked_key_ == UpscalerSettingsKey(want)) {
      if (on) SwitchUpscaler(false);
      resolver_->set_upscaler(nullptr);
      std::swap(upscaler_, parked_upscaler_);
      parked_key_ = current_key;
      upscaler_->set_frame_generation(frame_generation_.get());
      upscaler_->set_camera(&camera_);
      upscaler_->set_scene_depth_hook(&NativeRenderer::SceneDepthHook, this);
      REXLOG_INFO("PGR4 native upscaler: {} taken back (kept since its last use), {} kept",
                  UpscalerKindName(want), UpscalerKindName(current));
      if (on) SwitchUpscaler(true);
    } else {
      LogMemory("before the upscaler's change");
      device_->WaitIdle();
      if (on) SwitchUpscaler(false);
      resolver_->set_upscaler(nullptr);
      bool dlss_left = false;  // local change (23/12/2026, pgr4_native_dlss_free_first)
      // The one kept, if it is the one now wanted but made with other settings: made again.
      if (parked_upscaler_ && UpscalerKind(*parked_upscaler_) == want) {
        dlss_left = parked_upscaler_->dlss();
        parked_upscaler_.reset();
      }
      if (keep && current != want) {
        parked_upscaler_ = std::move(upscaler_);
        parked_key_ = current_key;
      } else {
        dlss_left |= upscaler_->dlss();
        upscaler_.reset();
      }
      if (dlss_left && REXCVAR_GET(pgr4_native_dlss_free_first)) {
        streamline::FreeDlss("before the upscaler's change");
        LogMemory("the old DLSS given back");
      }
      if (on) SwitchUpscaler(true);
    }
  }
  if (upscaler_debug_requested_.exchange(false, std::memory_order_relaxed) && upscaler()) {
    // The context made again: its old resources may be in the lists still running.
    if (!upscaler_->debug_context()) device_->WaitIdle();
    if (!upscaler_->SetDebugView(!upscaler_->debug_view())) {
      REXLOG_ERROR("PGR4 native: upscaler unavailable; the scene keeps its MSAA");
      upscaler_.reset();
      SwitchUpscaler(false);
    }
  }
  const uint64_t fence = device_->frame_fence(), done = device_->completed_fence();
  if (primary_) RoadFlickerProbe::BeginFrame(device_->device(), frame_index_, fence, done);  // dev
  if (primary_) CopyProbe::BeginFrame(device_->device(), frame_index_, fence, done);         // dev
  rt_->BeginFrame(frame_index_, fence, done);
  resolver_->set_linear_output(device_->hdr());
  resolver_->BeginFrame(frame_index_, fence, done);
  if (Upscaler* u = upscaler(); u && u->BeginFrame(frame_index_, device_->gpu_busy_ns()))
    rt_->SetSceneScale(u->scale());
  if (neural_)  // local change (20/12/2026)
    neural_->BeginFrame(frame_index_, upscaler(), resolver_.get());
  if (Upscaler* u = upscaler()) u->set_neural(neural_.get(), gpu_timer_);  // (21/12/2026)
  frame_begun_ = true;
}

void NativeRenderer::RenderThreadMain() {
  SetThreadDescription(GetCurrentThread(), L"PGR4 native render");
  Queue& q = *queue_;
  draw_->EnableEncodeFeed(true);  // local change (24/11/2026, branch cpu_thread)
  std::vector<Queue::LockRequest*> ready_locks;
  for (;;) {
    std::unique_ptr<Queue::Batch> b;
    ready_locks.clear();
    {
      std::unique_lock<std::mutex> lock(q.mutex);
      HangMark hang_mark(HangWhat::kRenderWaitWork);  // local change: the freeze probe
      q.work_cv.wait(lock, [&] { return !q.pending.empty() || q.LockReady(); });
      // Local change (02/12/2026): the lock write-backs whose resolve has run, before the next
      // batch (BeforeTextureLock).
      const uint64_t done = q.executed_order.load(std::memory_order_acquire);
      std::erase_if(q.lock_requests, [&](Queue::LockRequest* r) {
        if (r->params.order > done) return false;
        ready_locks.push_back(r);
        return true;
      });
      if (!q.pending.empty()) {
        b = std::move(q.pending.front());
        q.pending.pop_front();
      }
    }
    if (!ready_locks.empty()) {
      for (Queue::LockRequest* r : ready_locks)
        if (!g_failed) r->stats = ReadBackResolve(r->params, r->full_rgb);
      {
        std::lock_guard<std::mutex> lock(q.mutex);
        for (Queue::LockRequest* r : ready_locks) r->done = true;
      }
      q.done_cv.notify_all();
    }
    if (!b) continue;
    size_t reg = 0;
    size_t encode_reg = 0;  // local change (24/11/2026, branch cpu_thread): the writes given to B
    uint32_t copies_issued = 0;
    size_t segment = 0;
    for (const Queue::Cmd& c : b->cmds) {
      stats_.reg_writes += c.reg_end - reg;
      for (; reg < c.reg_end; ++reg) q.regs[b->regs[reg].reg] = b->regs[reg].value;
      // Local change (24/11/2026, branch cpu_thread): the draws on two threads. A draw takes its
      // writes to B in its packet; anything else waits for B first (it goes past the draws), then
      // gives B its writes itself.
      {
        const uint32_t n = uint32_t(c.reg_end - encode_reg);
        const RegWrite* const writes = n ? &b->regs[encode_reg] : nullptr;
        encode_reg = c.reg_end;
        if (c.kind == Queue::kDraw && !g_failed) {
          // Local change (23/12/2026, pgr4_native_scenery_groups): a copy of the draw before it,
          // with nothing to copy into shared memory nor to check first.
          Queue::DrawCmd& d = b->draws[c.index];
          if (d.copy_end <= copies_issued && d.audit_begin == d.audit_end) {
            d.state.regs = q.regs;
            if (ExecuteCopy(d.state, d.prep, writes, n)) continue;
          }
          draw_->SetEncodeWrites(writes, n);
        } else {
          draw_->FlushEncode();
          draw_->ApplyEncodeWrites(writes, n);
        }
      }
      // A read-back resolve: the guest thread waits for it, also after a failure.
      if (c.kind == Queue::kResolve && b->resolves[c.index].readback) {
        if (!g_failed) {
          ExecuteResolve(b->resolves[c.index]);
          ReadBackResolve(b->resolves[c.index]);
        }
        q.executed_order.store(b->resolves[c.index].order, std::memory_order_release);
        {
          std::lock_guard<std::mutex> lock(q.mutex);
          ++q.readbacks_done;
        }
        q.done_cv.notify_all();
        continue;
      }
      if (g_failed && c.kind != Queue::kSwap) {
        // Local change (02/12/2026): a lock's write-back waits on its resolve's order, run or not.
        if (c.kind == Queue::kResolve)
          q.executed_order.store(b->resolves[c.index].order, std::memory_order_release);
        continue;
      }
      switch (c.kind) {
        case Queue::kDraw: {
          Queue::DrawCmd& d = b->draws[c.index];
          d.state.regs = q.regs;
          // A draw whose copies are not recorded yet is the first of its copy segment to
          // need any: it records the whole segment's (DrawRenderer::Prepare).
          uint32_t to = copies_issued;
          if (d.copy_end > copies_issued) {
            while (segment < b->segments.size() && b->segments[segment] <= copies_issued) ++segment;
            to = segment < b->segments.size() ? b->segments[segment] : uint32_t(b->copies.size());
            to = std::max(to, d.copy_end);
          }
          d.prep.copies = b->copies.data() + copies_issued;
          d.prep.copy_count = to - copies_issued;
          d.prep.audit = b->audits.data() + d.audit_begin;
          d.prep.audit_count = d.audit_end - d.audit_begin;
          copies_issued = to;
          ExecuteDraw(d.state, &d.prep);
          break;
        }
        case Queue::kClear:
          ExecuteClear(b->clears[c.index]);
          break;
        case Queue::kResolve:
          ExecuteResolve(b->resolves[c.index]);
          // Local change (02/12/2026): the lock write-backs waiting for it (BeforeTextureLock).
          q.executed_order.store(b->resolves[c.index].order, std::memory_order_release);
          break;
        case Queue::kQuery:
          ExecuteQuery(b->queries[c.index]);
          break;
        case Queue::kWorldMarker:
          WorldMarker(c.index);
          break;
        case Queue::kSwap: {
          const Queue::SwapCmd& s = b->swaps[c.index];
          if (!g_failed) {
            stats_.hook_ns = s.hook_ns;
            stats_.hook_wait_ns = s.hook_wait_ns;
            stats_.hook_max_ns = s.hook_max_ns;
            stats_.pad = s.pad;
            stats_.guest_begin_ns = s.guest_begin_ns;
            stats_.guest_swap_ns = s.guest_swap_ns;
            stats_.pace_wait_ns = s.pace_wait_ns;
            stats_.state_fail += s.state_fail;
            draw_->AddPrepareCounters(s.prep);
            if (s.log_frames) draw_->LogFrames(s.log_frames);
            if (profile::On()) {
              for (uint32_t i = 0; i < profile::kStageCount; ++i) profile::g.ticks[i] += s.ticks[i];
              profile::g.track_calls += s.track_calls;
            }
            ExecuteSwap(s.call);
          }
          {
            std::lock_guard<std::mutex> lock(q.mutex);
            ++q.frames_done;
          }
          q.done_cv.notify_all();
          break;
        }
      }
    }
    // Local change (24/11/2026, branch cpu_thread): B done with the batch's draws and writes.
    draw_->FlushEncode();
    b->Clear();
    std::lock_guard<std::mutex> lock(q.mutex);
    q.spare.push_back(std::move(b));
  }
}

void NativeRenderer::QueueDraw(const uint8_t* base, const HookArgs& args) {
  const uint64_t t0 = Ticks();
  profile::Begin();
  Queue& q = *queue_;
  Queue::Batch& b = *q.current;
  Queue::DrawCmd& d = b.draws.emplace_back();
  // The render thread wrote the next slot last (batches come back through `spare`): its cache
  // lines are fetched for writing while this draw is captured.
  for (size_t offset = 0; offset < sizeof(Queue::DrawCmd); offset += 64)
    __builtin_prefetch(reinterpret_cast<const char*>(&d + 1) + offset, 1);
  const bool ok = GuestState().ReadDrawState(base, args, &d.state);
  profile::Mark(profile::kReadState);
  if (!ok) {
    b.draws.pop_back();
    ++q.state_fail;
  } else {
    // The render thread records a batch's copies while it runs the batch: each batch starts
    // a copy segment.
    if (b.draws.size() == 1) draw_->BeginCopySegment();
    d.copy_begin = uint32_t(b.copies.size());
    d.audit_begin = uint32_t(b.audits.size());
    // Upload memory of frame F is tagged F + 1: free once F's fence completed.
    draw_->Prepare(d.state, q.frame + 1, &d.prep, &b.copies, &b.audits);
    d.copy_end = uint32_t(b.copies.size());
    d.audit_end = uint32_t(b.audits.size());
    if (d.prep.copy_segment) b.segments.push_back(d.copy_begin);
    d.state.regs = nullptr;
    d.state.vs.immediate = d.state.ps.immediate = nullptr;  // Prepare loaded the shaders
    q.Push(Queue::kDraw, uint32_t(b.draws.size() - 1));
    profile::Mark(profile::kCapRecord);
    // Development: the cars' and characters' share of the guest thread (profile.h kCapCar).
    if (profile::On()) [[unlikely]] {
      if (const int family = VsFamily(&d.prep))
        profile::g.ticks[family == 1 ? profile::kCapCar : profile::kCapSkin] += Ticks() - t0;
    }
  }
  q.AddHook(Ticks() - t0);
}

void NativeRenderer::QueueClear(const uint8_t* base, const HookArgs& args) {
  const uint64_t t0 = Ticks();
  profile::Scope scope(profile::kCapRecord);
  Queue& q = *queue_;
  Queue::Batch& b = *q.current;
  ClearCall& c = b.clears.emplace_back();
  if (RenderTargets::DecodeClear(base, args, &c))
    q.Push(Queue::kClear, uint32_t(b.clears.size() - 1));
  else
    b.clears.pop_back();
  q.AddHook(Ticks() - t0);
}

void NativeRenderer::QueueResolve(const uint8_t* base, const HookArgs& args) {
  const uint64_t t0 = Ticks();
  profile::Scope scope(profile::kCapRecord);
  Queue& q = *queue_;
  Queue::Batch& b = *q.current;
  ResolveParams& p = b.resolves.emplace_back();
  if (DecodeResolve(base, args, &p)) {
    p.readback = WantsReadBack(p);
    NoteResolve(p);  // local change (02/12/2026)
    const bool readback = p.readback;
    q.Push(Queue::kResolve, uint32_t(b.resolves.size() - 1));
    // The game reads it back from memory: the render thread runs it now, and the guest
    // continues once its texels are there.
    if (readback) {
      const uint64_t ticket = ++q.readbacks_queued;
      q.Publish();
      std::unique_lock<std::mutex> lock(q.mutex);
      HangMark hang_mark(HangWhat::kGuestReadback, ticket);  // local change: the freeze probe
      q.done_cv.wait(lock, [&] { return q.readbacks_done >= ticket; });
    }
  } else {
    b.resolves.pop_back();  // logged once per reason by DecodeResolve
  }
  q.AddHook(Ticks() - t0);
}

// Small color resolves into k_5_6_5, k_6_5_5 or k_8_8_8_8 (the team logo, liveries), the first
// two times into each address (each composition, pgr4_native_resolve_readback_each_time): those
// the game composes and then reads on the CPU. Resolves it repeats every frame (reflections) stop
// being read back after their second.
bool NativeRenderer::WantsReadBack(const ResolveParams& p) {
  using rex::graphics::xenos::TextureFormat;
  if (!REXCVAR_GET(pgr4_native_resolve_readback) || p.source == 4 || p.dest_width > 512 ||
      p.dest_height > 512)
    return false;
  if (p.dest_format != uint32_t(TextureFormat::k_5_6_5) &&
      p.dest_format != uint32_t(TextureFormat::k_6_5_5) &&
      p.dest_format != uint32_t(TextureFormat::k_8_8_8_8))
    return false;
  struct Seen {
    uint32_t count = 0;
    uint64_t last_ns = 0;
  };
  static std::unordered_map<uint32_t, Seen> seen;  // guest thread
  Seen& s = seen[p.dest_base];
  const uint64_t now = NowNs();
  if (REXCVAR_GET(pgr4_native_resolve_readback_each_time) && s.count &&
      now - s.last_ns > 1'000'000'000ull)
    s.count = 0;  // a new composition into this address
  s.last_ns = now;
  const bool wanted = ++s.count <= 2;
  // Each one waits for the GPU at the resolve: logged, to see when they happen (loads, not races).
  if (wanted)
    REXLOG_INFO("PGR4 native readback: {:08X} {}x{} format {}, time {} in this composition",
                p.dest_base, p.dest_width, p.dest_height, p.dest_format, s.count);
  return wanted;
}

ReadBackStats NativeRenderer::ReadBackResolve(const ResolveParams& p, bool full_rgb) {
  if (g_failed || !resolver_->RecordReadBack(device_->command_list(), p)) return {};
  // The texture copies recorded so far read upload memory the untile workers fill.
  while (!textures_->UploadsDone()) std::this_thread::yield();
  if (!CloseUploadLists() || !device_->Submit(upload_lists_)) {
    Fail();
    return {};
  }
  draw_->InvalidateListState(DrawRenderer::ListBreak::kSubmit);
  draws_submitted_ = stats_.draws;
  ++stats_.submits;
  device_->WaitIdle();
  return resolver_->WriteReadBack(p, full_rgb);
}

// Local change (02/12/2026, GitHub issue #41). Guest thread, after DecodeResolve.
void NativeRenderer::NoteResolve(ResolveParams& p) {
  p.order = g_resolve_order.fetch_add(1, std::memory_order_acq_rel) + 1;
  if (!locks_) return;
  std::lock_guard<std::mutex> lock(locks_->mutex);
  LockState::Entry& e = locks_->resolves[p.dest_base];
  e.params = p;
  // Read back at the resolve (WantsReadBack): its memory has the texels already.
  if (p.readback) e.written_back = p.order;
}

void NativeRenderer::BeforeTextureLock(const uint8_t* base, uint32_t texture, uint32_t level,
                                       uint32_t flags) {
  if (!locks_ || !texture) return;
  LockState& ls = *locks_;
  ls.locks.fetch_add(1, std::memory_order_relaxed);
  // Local change (02/12/2026, Tazz: « vu que ça ne sert qu'au mode photo, pourquoi tu ne le
  // limites pas juste pour ça ? »): the photo's texture only, the one the game names at
  // 0x82AB413C (made by sub_824B8200, locked by the save sub_825DE528 and the load sub_825DE820).
  // Every other lock left as before: of the others seen, the 256x256 ones at a race's load were
  // already read back at their resolve (WantsReadBack), and a 4x6 and a 64x64 got an older
  // resolve of their memory written over the data the game had put there (the bike's mesh broken).
  {
    uint32_t photo;
    std::memcpy(&photo, base + 0x82AB413Cu, 4);
    if (texture != std::byteswap(photo)) return;
  }
  // The texture's fetch constant (big-endian, after the 7-dword D3D resource header): its base
  // and mip memory, the ranges a resolve into it can fill.
  uint32_t fetch[6];
  for (int i = 0; i < 6; ++i) {
    uint32_t v;
    std::memcpy(&v, base + texture + 0x1C + 4 * i, 4);
    fetch[i] = std::byteswap(v);
  }
  TextureKey key;
  if (!TextureKeyFromFetch(fetch, &key)) return;
  uint32_t base_bytes = 0, mips_bytes = 0;
  GetGuestExtents(key, &base_bytes, &mips_bytes);
  const uint32_t base_start = key.base_page << 12, mip_start = key.mip_page << 12;
  // Local change (02/12/2026, the bike's mesh broken from the race's start, under Xenos too):
  // only a resolve whose destination is this texture's locked level, the same size. A resolve
  // found in its memory with another size is an older use of that memory: written back, a
  // 320x180 bloom image went over a 4x6 texture (a vehicle's deformation grid, 0A404000) and a
  // 200x200 one over a 64x64, after the game had filled them.
  const uint32_t level_width = std::max(key.width >> level, 1u);
  const uint32_t level_height = std::max(key.height >> level, 1u);
  auto inside = [&](uint32_t a, const ResolveParams& p) {
    if (p.dest_width != level_width || p.dest_height != level_height) return false;
    return (base_bytes && a >= base_start && a - base_start < base_bytes) ||
           (mips_bytes && a >= mip_start && a - mip_start < mips_bytes);
  };
  // The resolves queued so far are older than this lock.
  const uint64_t lock_order = g_resolve_order.load(std::memory_order_acquire);
  std::vector<ResolveParams> pending;
  std::vector<std::pair<uint32_t, uint32_t>> dests;  // address, extent
  {
    std::lock_guard<std::mutex> lock(ls.mutex);
    for (auto& [address, e] : ls.resolves) {
      if (!inside(address, e.params)) continue;
      dests.emplace_back(address, e.params.dest_extent_bytes);
      if (e.params.order > e.written_back) pending.push_back(e.params);
    }
  }
  // A lock without D3DLOCK_READONLY (0x10): if the game's CPU then writes that memory (a write
  // fault confirms it, TextureCache::MarkWriteLock), the texture shows it rather than the older
  // resolves. Marked after their texels are in it (below): the write-back's own faults come first.
  auto mark_written = [&] {
    if (flags & 0x10) return;
    for (const auto& [d, extent] : dests) textures_->MarkWriteLock(d, extent, lock_order);
  };
  if (pending.empty()) return mark_written();
  ls.on_resolve.fetch_add(1, std::memory_order_relaxed);
  const bool on = REXCVAR_GET(pgr4_native_lock_writeback);
  if (!on || !queue_) {
    mark_written();
    if (g_pgr4_dev.load(std::memory_order_relaxed))
      PGR4_LOG_FIRST(32, INFO,
                     "PGR4 native lock: texture {:08X} {}x{} fmt{} level {} flags {:X}: {} resolve(s) "
                     "kept on the GPU, NOT written back ({})",
                     base_start, key.width, key.height, uint32_t(key.format), level, flags,
                     pending.size(), on ? "no render thread" : "pgr4_native_lock_writeback off");
    return;
  }
  Queue& q = *queue_;
  const uint64_t t0 = NowNs();
  // The thread that queues the frames hands its batch over first: the resolve may be in it.
  if (std::this_thread::get_id() == ls.producer.load(std::memory_order_relaxed)) q.Publish();
  std::vector<Queue::LockRequest> requests(pending.size());
  // Local change (02/12/2026, Tazz: « la photo exacte »): the save's lock (sub_825DE528, read only),
  // which reads the photo the shutter resolved: that image at the render scale also goes to
  // screenshots (SavePhotoPng). Once per photo, its resolve written back only here.
  const bool photo_png = (flags & 0x10) && REXCVAR_GET(pgr4_native_photo_png);
  {
    std::lock_guard<std::mutex> lock(q.mutex);
    for (size_t i = 0; i < pending.size(); ++i) {
      requests[i].params = pending[i];
      requests[i].full_rgb = photo_png;
      q.lock_requests.push_back(&requests[i]);
    }
  }
  q.work_cv.notify_one();
  {
    std::unique_lock<std::mutex> lock(q.mutex);
    HangMark hang_mark(HangWhat::kGuestReadback, 0);  // the freeze probe
    q.done_cv.wait(lock, [&] {
      return std::all_of(requests.begin(), requests.end(),
                         [](const Queue::LockRequest& r) { return r.done; });
    });
  }
  const uint64_t waited = NowNs() - t0;
  ls.written.fetch_add(requests.size(), std::memory_order_relaxed);
  ls.wait_ns.fetch_add(waited, std::memory_order_relaxed);
  {
    std::lock_guard<std::mutex> lock(ls.mutex);
    for (const Queue::LockRequest& r : requests) {
      LockState::Entry& e = ls.resolves[r.params.dest_base];
      e.written_back = std::max(e.written_back, r.params.order);
    }
  }
  if (photo_png) {
    // The newest resolve there: the shutter's photo.
    Queue::LockRequest* newest = nullptr;
    for (Queue::LockRequest& r : requests)
      if (!r.stats.rgb.empty() && (!newest || r.params.order > newest->params.order)) newest = &r;
    if (newest) {
      SavePhotoPng(std::move(newest->stats.rgb), newest->stats.rgb_width,
                   newest->stats.rgb_height, newest->params.order, newest->stats.rgb_scale,
                   newest->stats.rgb_src_factor[0], newest->stats.rgb_src_factor[1]);
    } else {
      REXLOG_WARN("PGR4 native photo: the save's lock read no image at the render scale "
                  "({} resolve(s) written back): no PNG", requests.size());
    }
  }
  mark_written();
  // Development probe: what each write-back put into guest memory; EMPTY when every texel was
  // all zeros or all ones (the black or white picture of issue #41).
  if (g_pgr4_dev.load(std::memory_order_relaxed)) {
    for (const Queue::LockRequest& r : requests) {
      const ReadBackStats& s = r.stats;
      const double n = std::max<double>(s.written, 1);
      const bool empty = !s.written || s.zero == s.written || s.full == s.written;
      REXLOG_INFO("PGR4 native lock: texture {:08X} {}x{} fmt{} level {} flags {:X}: resolve "
                  "{:08X} {}x{} format {} (order {}) written back, {} texels, mean per byte "
                  "{:.1f} {:.1f} {:.1f} {:.1f}, {} zero, {} all ones, {:.2f} ms{}",
                  base_start, key.width, key.height, uint32_t(key.format), level, flags,
                  r.params.dest_base, s.width, s.height, r.params.dest_format, r.params.order,
                  s.written, s.sum[0] / n, s.sum[1] / n, s.sum[2] / n, s.sum[3] / n, s.zero,
                  s.full, waited / 1e6, empty ? " EMPTY" : "");
    }
  }
}

void NativeRenderer::QueueSwap(uint8_t* base, const HookArgs& args) {
  // The render thread failed a frame (Fail): what was queued since is dropped.
  if (g_failed) [[unlikely]]
    return HandOver(base, args.device);
  const uint64_t t0 = NowNs();
  Queue& q = *queue_;
  // Local change (02/12/2026): the thread that queues the frames (BeforeTextureLock publishes
  // its batch), and the lock probe's summary every 2 s (development).
  if (locks_) {
    LockState& ls = *locks_;
    ls.producer.store(std::this_thread::get_id(), std::memory_order_relaxed);
    if (g_pgr4_dev.load(std::memory_order_relaxed) && t0 - ls.probe_ns >= 2'000'000'000ull) {
      ls.probe_ns = t0;
      const uint64_t superseded = textures_->TakeSuperseded();
      const uint64_t confirmed = textures_->TakeConfirmed();
      const uint64_t locks = ls.locks.exchange(0, std::memory_order_relaxed);
      const uint64_t on = ls.on_resolve.exchange(0, std::memory_order_relaxed);
      const uint64_t written = ls.written.exchange(0, std::memory_order_relaxed);
      const uint64_t wait = ls.wait_ns.exchange(0, std::memory_order_relaxed);
      if (locks || superseded || confirmed)
        REXLOG_INFO("PGR4 native texture locks over 2 s: {}, {} on a resolve kept on the GPU, "
                    "{} written back ({:.2f} ms waited); write locks the game's CPU then wrote "
                    "into: {}; images left for that memory: {}",
                    locks, on, written, wait / 1e6, confirmed, superseded);
    }
  }
  // Local addition (11/12/2026, branch xe): XeLL's simulation end for this frame (xess.h).
  xess::GameFrameEnd(q.frame + 1);
  Queue::Batch& b = *q.current;
  Queue::SwapCmd& s = b.swaps.emplace_back();
  s.guest_begin_ns = q.begin_ns;
  s.guest_swap_ns = t0;
  s.pace_wait_ns = q.pace_wait_ns;
  Presenter::ReadSwap(base, args, &s.call);
  // Captures with the Xenos copy: from the Swap that arms one (HoldFullReadback) to the one
  // captured, the next shown (DrawRenderer::FrameIncomplete holds frames back), every Swap runs
  // before the guest continues, as without the render thread.
  bool sync = q.capture_armed, requested = false;
  if (sync) {
    s.call.capture_request = 0;
  } else {
    requested = present_->CaptureRequested(q.frame);
    s.call.capture_request = requested ? 1 : 0;
    sync = requested && present_->capture_holds_guest();
  }
  s.prep = draw_->EndFramePrepare(q.gpu_frames_done.load(std::memory_order_acquire));
  s.log_frames = requested ? uint32_t(std::max(0, REXCVAR_GET(pgr4_native_mark_audit))) : 0;
  if (s.log_frames) draw_->StartAudit(s.log_frames);
  // At most one frame ahead: frame F is queued once the render thread finished F - 1.
  const uint64_t wait = q.WaitFrames(q.frame);
  q.hook_wait_ns += wait;
  s.state_fail = q.state_fail;
  s.hook_wait_ns = q.hook_wait_ns;
  const uint64_t t1 = NowNs();
  s.hook_ns = q.hook_ns + TicksToNs(q.hook_ticks) + (t1 - t0);
  s.hook_max_ns = std::max({q.hook_max_ns, TicksToNs(q.hook_max_ticks), t1 - t0 - wait});
  s.track_calls = profile::g.track_calls;
  s.pad = rex_xam_take_frame_pad();
  const bool hand_over = s.call.hand_over = SwitchRequested();
  std::memcpy(s.ticks, profile::g.ticks, sizeof(s.ticks));
  for (uint64_t& t : profile::g.ticks) t = 0;
  profile::g.track_calls = 0;
  q.state_fail = q.hook_ns = q.hook_wait_ns = q.hook_ticks = q.hook_max_ticks = 0;
  q.Push(Queue::kSwap, uint32_t(b.swaps.size() - 1));
  q.Publish();
  ++q.frame;
  // Handing over and a capture's wait count towards the next frame.
  const uint64_t capture_wait = sync ? q.WaitFrames(q.frame) : 0;
  // The render thread has run this Swap: the capture is taken, or waits for a shown frame.
  if (sync) q.capture_armed = present_->capture_holding_guest();
  uint64_t pace_wait = pacer_ ? pacer_->WaitToBegin() + LimitFrameRate() : 0;
  // Local addition (11/12/2026, branch xe): XeLL's sleep for the frame beginning, after the
  // renderer's own waits (the XeLL guide: an application's own limiter "should happen before
  // xellSleep"), counted with them.
  {
    const uint64_t t_xell = NowNs();
    xess::GameFrameBegin(q.frame + 1);
    pace_wait += NowNs() - t_xell;
  }
  const uint64_t t2 = NowNs();
  // The pacer's wait is the gap between two frames, not time in the hook.
  const uint64_t tail = t2 - t1 - pace_wait;
  q.hook_wait_ns = capture_wait;
  q.hook_ns = tail;
  q.hook_max_ns = tail - capture_wait;
  q.begin_ns = t2;
  q.pace_wait_ns = pace_wait;
  // Local change: the overlay's pipeline rebuild (overlay.h) once the render thread ran every
  // queued frame: it then waits for the next batch, and DrawRenderer::Prepare (this thread's)
  // starts over with the new pipeline.
  if (rebuild_requested_.exchange(false, std::memory_order_relaxed)) {
    q.WaitFrames(q.frame);
    if (!RebuildPipeline()) g_failed = true;
  } else if (aniso_requested_.exchange(false, std::memory_order_relaxed)) {
    // Local change (08/12/2026): the anisotropy alone, at the same point (RequestAnisotropy).
    q.WaitFrames(q.frame);
    ApplyAnisotropy();
  }
  if (hand_over) HandOver(base, args.device);
}

// ---------------------------------------------------------------------------------------------
// Hook entry points.

void NativeRenderer::OnDraw(const uint8_t* base, const HookArgs& args) {
  if (queue_) return QueueDraw(base, args);
  if (g_failed) [[unlikely]]
    return;
  profile::Begin();
  DrawState state;
  const bool ok = GuestState().ReadDrawState(base, args, &state);
  profile::Mark(profile::kReadState);
  if (ok)
    ExecuteDraw(state, nullptr);
  else
    ++stats_.state_fail;
}

void NativeRenderer::OnClear(const uint8_t* base, const HookArgs& args) {
  if (queue_) return QueueClear(base, args);
  if (g_failed) [[unlikely]]
    return;
  if (ClearCall c; RenderTargets::DecodeClear(base, args, &c)) ExecuteClear(c);
}

void NativeRenderer::OnResolve(const uint8_t* base, const HookArgs& args) {
  if (queue_) return QueueResolve(base, args);
  if (g_failed) [[unlikely]]
    return;
  if (ResolveParams p; DecodeResolve(base, args, &p)) {
    p.readback = WantsReadBack(p);
    NoteResolve(p);  // local change (02/12/2026)
    ExecuteResolve(p);
    if (p.readback) ReadBackResolve(p);
  }
}

// The game's own switch, Render.PostProcess.MotionBlur.Enable (a byte at 0x82C98CA4, its engine
// variable: work/rea/variables_moteur.tsv), on by default, which its post-processing reads at each
// frame (sub_824C0870; sub_8285A848 runs its blur pass sub_82859FC0 if it and
// *(0x82A93A8C)+0x81 are set). The game itself only changes it in the photo mode's shutter
// (sub_824B86F8): saved, 0 for its 36 sub-images, put back. Each sub-image ends with a Swap
// (sub_822B3B08), so the rule below runs between them: local change (23/12/2026), it leaves the
// byte alone while the shutter runs (g_pgr4_photo_shutter, pgr4_native_photo_shutter_blur). Until
// then it put the byte back to 1 at the first Swap, and 35 sub-images got the blur pass on top of
// the blur their average makes.
//
// Local change (23/11/2026, Tazz: « ça doit bien suivre la logique du jeu qui le garde toujours
// actif dans le menu ou le mode photo »): the menu's FLOU DE MOUVEMENT (pgr4_disable_motion_blur)
// is for a race and its replay only, and applies at once (the game's start only before, through
// Pgr4MotionBlurFlagHook); the menus, the pause and the photo mode keep it on, as the game does.
// This replaces the rule of 18/11 (off while DLSS runs) and its switches. Guest thread, at the
// Swap, before the next frame's post-processing. A change is written as the shutter does: the
// value, its flags word (0x82C98C9C, big-endian: its low byte at +3) |= 4, and 0x82C91B9D = 1.
namespace {
// Development (pgr4_native_blur_probe, the capture dir only): at each Swap, in values, the byte
// the frame just drawn read (its post-processing runs before the Swap), the game's blur pass run
// in it (g_pgr4_blur_pass_calls), the rule's inputs and what it wrote. A line at each change of
// those, a summary every 2 s, with the faulty states flagged: the byte changed during the frame
// by someone else than the rule, the blur pass run with the byte at 0, the byte not the rule's.
struct BlurProbe {
  int left = -1;  // the byte as the last Swap left it
  uint32_t last_key = ~0u;
  uint64_t frames = 0, byte_on = 0, drawn = 0, calls = 0, race = 0, pause = 0, photo = 0,
           written = 0, changed_in_frame = 0, drawn_off = 0, not_rule = 0, on_no_pass = 0;
  uint64_t last_log_ns = 0;
};
BlurProbe g_blur_probe;
}  // namespace

void NativeRenderer::ApplyMotionBlurRule(uint8_t* base) {
  constexpr uint32_t kMotionBlurEnable = 0x82C98CA4;
  uint8_t& enable = base[kMotionBlurEnable];
  const uint8_t drew = enable;  // what the frame just drawn read
  const bool photo_mode = Pgr4PhotoModeActive();
  const bool paused = g_pgr4_game_paused;  // the pause and the photo mode: the game's clock still
  const bool race = (g_pgr4_race_screen || g_pgr4_race_loaded) && !paused && !photo_mode;
  const bool menu_on = !REXCVAR_GET(pgr4_disable_motion_blur);
  const bool shutter = g_pgr4_photo_shutter.load(std::memory_order_relaxed);
  const bool held = shutter && REXCVAR_GET(pgr4_native_photo_shutter_blur);
  const uint8_t want = held ? enable : race && !menu_on ? 0 : 1;
  const bool write = enable != want;
  if (write) {
    enable = want;
    base[0x82C98C9F] |= 4;
    base[0x82C91B9D] = 1;
  }
  const uint32_t calls = g_pgr4_blur_pass_calls.exchange(0, std::memory_order_relaxed);
  if (shutter) {
    ++g_pgr4_photo_shutter_swaps;
    g_pgr4_photo_shutter_byte_on += drew != 0;
    g_pgr4_photo_shutter_blur_passes += calls;
  }
  if (!g_pgr4_dev || !REXCVAR_GET(pgr4_native_blur_probe)) return;
  BlurProbe& p = g_blur_probe;
  if (!p.last_log_ns) p.last_log_ns = NowNs();
  const bool changed = p.left >= 0 && drew != p.left;
  const bool drawn_off = calls != 0 && drew == 0;
  const bool not_rule = !write && p.left >= 0 && drew != want;
  ++p.frames;
  p.byte_on += drew != 0;
  p.drawn += calls != 0;
  p.calls += calls;
  p.race += race;
  p.pause += paused;
  p.photo += photo_mode;
  p.written += write;
  p.changed_in_frame += changed;
  p.drawn_off += drawn_off;
  p.not_rule += not_rule;
  // The byte on in a 3D scene's frame without the blur pass (the game's other condition,
  // sub_8285A848: told, not a fault).
  p.on_no_pass += drew != 0 && calls == 0 && last_frame_scene_.load(std::memory_order_relaxed);
  p.left = enable;
  const uint32_t key = uint32_t(drew != 0) | uint32_t(want) << 1 | uint32_t(race) << 2 |
                       uint32_t(g_pgr4_race_screen) << 3 | uint32_t(g_pgr4_race_loaded) << 4 |
                       uint32_t(paused) << 5 | uint32_t(photo_mode) << 6 | uint32_t(menu_on) << 7;
  if (key != p.last_key || changed || drawn_off || not_rule) {
    REXLOG_INFO(
        "PGR4 blur probe change: frame {}: the byte drawn with {}, left for the next {}{}; the blur "
        "pass {} calls; the menu {}; the race {} (its screen {}, loaded {}), the pause {}, the "
        "photo mode {}{}{}{}",
        p.frames, drew, enable, write ? " (written)" : "", calls, menu_on ? "on" : "off", race,
        g_pgr4_race_screen, g_pgr4_race_loaded, paused, photo_mode,
        changed ? " CHANGED IN THE FRAME" : "", drawn_off ? " DRAWN WHILE OFF" : "",
        not_rule ? " NOT THE RULE'S" : "");
    p.last_key = key;
  }
  const uint64_t now = NowNs();
  if (now - p.last_log_ns < 2'000'000'000ull) return;
  REXLOG_INFO(
      "PGR4 blur probe: {} frames: the byte on in {}, the blur pass run in {} ({} calls), the byte "
      "on in a 3D frame without it {}; the race in {}, the pause in {}, the photo mode in {}; "
      "written {}; the menu {}{}{}{}",
      p.frames, p.byte_on, p.drawn, p.calls, p.on_no_pass, p.race, p.pause, p.photo, p.written,
      menu_on ? "on" : "off", p.changed_in_frame ? " CHANGED IN THE FRAME" : "",
      p.drawn_off ? " DRAWN WHILE OFF" : "", p.not_rule ? " NOT THE RULE'S" : "");
  const BlurProbe kept = p;
  p = BlurProbe{};
  p.left = kept.left;
  p.last_key = kept.last_key;
  p.last_log_ns = now;
}

void NativeRenderer::OnSwap(uint8_t* base, const HookArgs& args) {
  ApplyMotionBlurRule(base);  // local change
  if (queue_) return QueueSwap(base, args);
  if (g_failed) [[unlikely]]
    return HandOver(base, args.device);
  stats_.guest_swap_ns = NowNs();
  SwapCall swap;
  Presenter::ReadSwap(base, args, &swap);
  stats_.pad = rex_xam_take_frame_pad();
  swap.hand_over = SwitchRequested();
  ExecuteSwap(swap);
  // stats_ is the next frame's from here.
  stats_.pace_wait_ns = pacer_ ? pacer_->WaitToBegin() + LimitFrameRate() : 0;
  stats_.guest_begin_ns = NowNs();
  // Local change: the overlay's pipeline rebuild (overlay.h), between frames.
  if (rebuild_requested_.exchange(false, std::memory_order_relaxed)) {
    if (!RebuildPipeline()) g_failed = true;
  } else if (aniso_requested_.exchange(false, std::memory_order_relaxed)) {
    ApplyAnisotropy();  // local change (08/12/2026): the anisotropy alone (RequestAnisotropy)
  }
  if (swap.hand_over || g_failed) HandOver(base, args.device);
}

// The game's transparent world starts (1) or ends (2): the marker in the draws' order (draw.cpp,
// WorldMarker), queued as they are.
void NativeRenderer::OnWorldMarker(uint32_t id) {
  if (g_failed) return;
  if (!queue_) return WorldMarker(id);
  queue_->Push(Queue::kWorldMarker, id);
}

void NativeRenderer::OnQueryIssue(const uint8_t* base, const HookArgs& args) {
  // D3DQUERYTYPE_OCCLUSION at query+4, and D3DISSUE_END / D3DISSUE_BEGIN; QueryIssue takes BEGIN
  // when both are set.
  constexpr uint32_t kTypeOcclusion = 9, kIssueEnd = 1, kIssueBegin = 2;
  if (!occlusion_ || g_failed) return;
  const uint32_t query = args.r[0], flags = args.r[1];
  if (!query || Load32(base, query + 4) != kTypeOcclusion || !(flags & (kIssueBegin | kIssueEnd)))
    return;
  const QueryCall c = {query, !(flags & kIssueBegin)};
  if (!queue_) return ExecuteQuery(c);
  Queue::Batch& b = *queue_->current;
  b.queries.push_back(c);
  queue_->Push(Queue::kQuery, uint32_t(b.queries.size() - 1));
}

void NativeRenderer::OnQueryGetData(uint8_t* base, const HookArgs& args) {
  if (occlusion_) occlusion_->WriteResult(base, args.r[0], frame_index_);
}

void NativeRenderer::OnSwapSuspended() {
  if (SwitchRequested()) TakeBack();
}

// ---------------------------------------------------------------------------------------------
// Renderer switch (primary mode)

void NativeRenderer::HandOver(uint8_t* base, uint32_t device) {
  // Beside the Xenos plugin (debug window) it never stopped drawing; Fail cleared live_ already.
  if (!primary_) return;
  LogMemory("the Xenos plugin about to draw");
  // The replaced draws (guest_d3d.h) cleared dirty bits without writing the state to the
  // stream, and the plugin skipped the shader loads: it has neither. The next draw writes all
  // of it.
  MarkAllDirty(base, device);
  rex::cvar::SetFlagByName("gpu_skip_draws", "false");
  if (occlusion_) rex::cvar::SetFlagByName("occlusion_query_external", "false");
  // The plugin presents on its own: the game waits for its vblanks again.
  paces_frames_.store(false, std::memory_order_relaxed);
  live_.store(nullptr, std::memory_order_relaxed);
  if (g_failed)
    REXLOG_INFO("PGR4 native: the Xenos plugin draws for the rest of the run");
  else
    REXLOG_INFO("PGR4 native: renderer switch: the Xenos plugin draws");
}

void NativeRenderer::TakeBack() {
  // The tracker saw none of the calls the plugin drew. The next native frame's ExecuteSwap
  // takes the game window back (OwnGameWindow), and the pacing with it.
  GuestState().Resync();
  rex::cvar::SetFlagByName("gpu_skip_draws", "true");
  if (occlusion_) rex::cvar::SetFlagByName("occlusion_query_external", "true");
  live_.store(this, std::memory_order_release);
  REXLOG_INFO("PGR4 native: renderer switch: native draws");
  // Local change (23/12/2026, pgr4_native_switch_free_xenos): the plugin's caches cleared at the end of
  // its next frame, which it still ends without drawing (IssueSwap with gpu_skip_draws: EndSubmission
  // with cache_clear_requested_).
  LogMemory("the Xenos plugin left");
  if (REXCVAR_GET(pgr4_native_switch_free_xenos)) {
    rex::Runtime* const runtime = rex::Runtime::instance();
    // The plugin's is the only IGraphicsSystem this title runs with (present.cpp).
    if (auto* graphics =
            runtime ? static_cast<rex::graphics::GraphicsSystem*>(runtime->graphics_system()) : nullptr)
      graphics->ClearCaches();
  }
  xenos_left_ns_.store(NowNs(), std::memory_order_relaxed);
}

// ---------------------------------------------------------------------------------------------
// Recording (render thread, or the guest thread without it).

void NativeRenderer::ExecuteDraw(const DrawState& state, const DrawPrep* prep) {
  const uint64_t t0 = Ticks();
  profile::Begin();
  BeginFrame();
  // Local change (24/11/2026, branch cpu_thread): this draw's commands on the side (B splices
  // them before its own), until EndDrawSide; in line, nothing.
  draw_->BeginDrawSide(state.regs);
  ++stats_.draws;
  // Local change: the scene's passes (split screen, LimitFrameRate's neighbour below).
  if (Upscaler::IsScene(state.regs[rex::graphics::XE_GPU_REG_RB_SURFACE_INFO])) {
    scene_drawn_since_resolve_ = true;
    // Local change (25/11/2026, pgr4_native_split_screen_views): the scene's view these draws are
    // on, the scene passes before them (player 2's after player 1's resolves), while the frame
    // before had two (a split screen: one pass otherwise, its rear-view mirror after its resolves
    // staying the view's); the camera found again in the new view's first draws.
    const uint32_t view = split_last_frame_ && REXCVAR_GET(pgr4_native_split_screen_views)
                              ? std::min(scene_passes_, kPgr4MaxViews - 1)
                              : 0u;
    if (view != g_pgr4_scene_view) {
      g_pgr4_scene_view = view;
      if (view > 0 &&
          (upscaler_ || frame_generation_ || SceneEffects::Enabled() || Volumetrics::Enabled()))
        camera_scan_ = 8;
    }
  }
  if (gpu_timer_) {
    uint64_t key;
    if (gpu_timer_->per_shader() && prep && prep->vs) {
      const auto [vs, ps] = DrawRenderer::ShaderHashes(*prep);
      key = gpu_timer_->KeyDrawShaders(state.regs, vs, ps);
    } else {
      key = GpuTimer::KeyDraw(state.regs);
    }
    gpu_timer_->Pass(device_->recording_list(), key);
  }
  if (camera_scan_ &&
      (upscaler_ || frame_generation_ || SceneEffects::Enabled() || Volumetrics::Enabled()))
    FindCamera(state);
  if (REXCVAR_GET(pgr4_native_camera_diag)) DiagCamera(state);
  // Local change (20/12/2026): DLSS 5 over the finished image, before the HUD's first draw and
  // before the HUD-less copies below (neural_rendering.h).
  if (neural_ &&
      neural_->AtDraw(state.regs, prep ? DrawRenderer::ShaderHashes(*prep).second : 0)) {
    neural_->Apply(device_->command_list(), *rt_, *upscaler_, gpu_timer_);
    draw_->InvalidateListState();
  }
  bool hudless_copied = false;
  // Local change (28/11/2026): the HUD-less copy after the frame's last composite (frame_generation.h,
  // hudless.h), read at each draw.
  const bool last_composite = REXCVAR_GET(pgr4_native_hudless_last_composite);
  if (frame_generation_ && frame_generation_->BeforeDraw(device_->recording_list(), frame_index_,
                                                         state.regs, last_composite)) {
    draw_->InvalidateListState();
    hudless_copied = true;
  }
  // Local change (11/12/2026, branch xe): the HUD-less image for XeSS-FG too (xess.h), as at the
  // swap (ExecuteSwap); before, DLSS-G's only, and XeSS-FG got none: every frame refused (-12).
  // (11/12/2026: only with XeSS's upscaler running, the only one XeSS-FG generates from: under FSR
  // or none, the proxy only passes the frames on, and the generation's layers ran for nothing.)
  const bool hudless_fg =
      hudless_capture_ && (streamline::FrameGenerationActive() ||
                           (xess::Active() && upscaler_on_ && upscaler_ && upscaler_->xess()));
  if (hudless_fg &&
      hudless_capture_->BeforeDraw(device_->recording_list(), frame_index_, state.regs,
                                   last_composite)) {
    draw_->InvalidateListState();
    hudless_copied = true;
  }
  // Development (28/11/2026, fg_probe.h): the HUD-less copy's place among the frame's draws (the
  // last one taken: the draws before it are in it).
  if (hudless_copied && g_pgr4_dev.load(std::memory_order_relaxed)) {
    FgProbeDraws& fd = Pgr4FgDraws(frame_index_);
    fd.copy_draw = fd.draws;
    fd.rain_after = fd.road_after = 0;
  }
  // Local change (28/11/2026, pgr4_native_fg_flare_mask): the light flares drawn into the front
  // buffer while a generation runs, drawn again into the flare layer (draw.h).
  const bool front_draw =
      REXCVAR_GET(pgr4_native_fg_light_mask) &&
      ((frame_generation_ && frame_generation_->FrontDraw(frame_index_, state.regs)) ||
       (hudless_fg && hudless_capture_->FrontDraw(state.regs)));
  draw_->SetFlareLayer(front_draw && REXCVAR_GET(pgr4_native_fg_flare_mask));
  // Local change (28/11/2026, pgr4_native_fg_hud_mask): the HUD, the blended draws into the front
  // buffer after the frame's last opaque composite (as many composites as the last frame's: the
  // tone map, 6B06B8CD, draw log 83235), drawn again into the HUD layer (draw.h).
  {
    using enum rex::graphics::Register;
    if (hud_frame_ != frame_index_) {
      hud_composites_last_ = hud_composites_;
      hud_composites_ = 0;
      hud_frame_ = frame_index_;
    }
    bool hud = false;
    if (front_draw && REXCVAR_GET(pgr4_native_fg_hud_mask) &&
        (state.regs[XE_GPU_REG_RB_COLOR_MASK] & 0x7)) {
      if ((state.regs[XE_GPU_REG_RB_BLENDCONTROL0] & 0x1FFF) == 0x0001) {
        ++hud_composites_;
        ++hud_generation_;
      } else {
        hud = hud_composites_ > 0 && hud_composites_ >= hud_composites_last_;
      }
    }
    draw_->SetHudLayer(hud_generation_, hud);
  }
  // Local change (28/11/2026, pgr4_native_fg_mirror_mask): the wing mirrors drawn again into the
  // mirror layer while a generation runs (FSR's, made; or DLSS-G's).
  draw_->SetMirrorLayer(REXCVAR_GET(pgr4_native_fg_light_mask) &&
                        REXCVAR_GET(pgr4_native_fg_mirror_mask) &&
                        (frame_generation_ || hudless_fg));
  draw_->OnDraw(state, prep);
  // Local change (23/12/2026, pgr4_native_scenery_groups): the copies of this draw may skip all of
  // the above, which reads what they share: not while the frame's camera is looked for (c4-c7 of
  // each draw), nor into the front buffer (its composites are counted).
  const bool copies =
      draw_->CopiesMayFollow() && !camera_scan_ && !REXCVAR_GET(pgr4_native_camera_diag) &&
      !(frame_generation_ && frame_generation_->FrontDraw(frame_index_, state.regs)) &&
      !(hudless_capture_ && hudless_capture_->FrontDraw(state.regs)) &&
      !(neural_ && neural_->IsFront(state.regs));
  draw_->EndDrawSide(copies);  // local change (24/11/2026, branch cpu_thread)
  SubmitEarly();
  const uint64_t dt = Ticks() - t0;
  draw_ticks_ += dt;
  // Development: the cars' and characters' share (profile.h kDrawCar).
  if (profile::On()) [[unlikely]] {
    const int family = VsFamily(prep);
    if (family) {
      profile::g.ticks[family == 1 ? profile::kDrawCar : profile::kDrawSkin] += dt;
      profile::Count(family == 1 ? profile::kDrawsCar : profile::kDrawsSkin);
    }
    PassCount& p = passes_[state.regs[rex::graphics::XE_GPU_REG_RB_SURFACE_INFO]];
    ++p.draws;
    p.car += family == 1;
    p.ticks += dt;
    if (prep) {
      const auto [vs_hash, ps_hash] = DrawRenderer::ShaderHashes(*prep);
      ++p.vs[vs_hash];
      ++p.ps[ps_hash];
    }
  }
}

// Local change (23/12/2026, pgr4_native_scenery_groups): a draw that is a copy of the last one
// (DrawRenderer::AddCopy); false: not one.
bool NativeRenderer::ExecuteCopy(const DrawState& state, const DrawPrep& prep, const RegWrite* writes,
                                 uint32_t n) {
  const uint64_t t0 = Ticks();
  if (!draw_->AddCopy(state, prep, writes, n)) return false;
  ++stats_.draws;
  SubmitEarly();
  const uint64_t dt = Ticks() - t0;
  draw_ticks_ += dt;
  if (profile::On()) [[unlikely]] {
    PassCount& p = passes_[state.regs[rex::graphics::XE_GPU_REG_RB_SURFACE_INFO]];
    ++p.draws;
    p.ticks += dt;
  }
  return true;
}

void NativeRenderer::LogPasses() {
  if (!profile::On() || ++passes_frames_ < 300) return;
  std::vector<std::pair<uint32_t, PassCount>> v(passes_.begin(), passes_.end());
  std::sort(v.begin(), v.end(),
            [](const auto& a, const auto& b) { return a.second.ticks > b.second.ticks; });
  std::string s;
  const double n = double(passes_frames_);
  for (size_t i = 0; i < v.size() && i < 10; ++i) {
    const uint32_t info = v[i].first;
    s += fmt::format(" | {:08X} pitch {} x{}: {:.0f} draws ({:.0f} car) {:.0f} us", info,
                     info & 0x3FFF, 1u << ((info >> 16) & 3), double(v[i].second.draws) / n,
                     double(v[i].second.car) / n, TicksToNs(v[i].second.ticks) / 1000.0 / n);
  }
  REXLOG_INFO("PGR4 native passes (a frame, by render thread time):{}", s);
  // The four heaviest passes' most drawn shaders, by name (shaders\shader_names.tsv).
  auto top = [&](const std::unordered_map<uint64_t, uint32_t>& m) {
    std::vector<std::pair<uint64_t, uint32_t>> w(m.begin(), m.end());
    std::sort(w.begin(), w.end(), [](const auto& a, const auto& b) { return a.second > b.second; });
    std::string out;
    for (size_t i = 0; i < w.size() && i < 8; ++i) {
      const auto it = g_shader_names.find(w[i].first);
      out += fmt::format(" {} {:.0f},",
                         it != g_shader_names.end() ? it->second : fmt::format("{:016X}", w[i].first),
                         double(w[i].second) / n);
    }
    return out;
  };
  for (size_t i = 0; i < v.size() && i < 4; ++i)
    REXLOG_INFO("PGR4 native pass {:08X}: vs{} | ps{}", v[i].first, top(v[i].second.vs),
                top(v[i].second.ps));
  passes_.clear();
  passes_frames_ = 0;
}

void NativeRenderer::DiagCamera(const DrawState& state) {
  using enum rex::graphics::Register;
  const uint32_t* regs = state.regs;
  if (frame_index_ % 120 != 0 || !Upscaler::IsScene(regs[XE_GPU_REG_RB_SURFACE_INFO])) return;
  const reg::RB_DEPTHCONTROL depth{.value = regs[XE_GPU_REG_RB_DEPTHCONTROL]};
  if (!depth.z_enable || !depth.z_write_enable) return;
  static uint64_t frame = UINT64_MAX;
  static std::vector<std::array<float, 16>> seen;
  static std::vector<uint32_t> counts;
  static uint32_t draws = 0;
  if (frame != frame_index_) {
    frame = frame_index_;
    seen.clear();
    counts.clear();
    draws = 0;
  }
  const uint32_t* c = regs + XE_GPU_REG_SHADER_CONSTANT_000_X + 4 * 4;  // c4
  std::array<float, 16> m;
  for (uint32_t i = 0; i < 16; ++i) m[i] = std::bit_cast<float>(c[i]);
  ++draws;
  size_t k = 0;
  for (; k < seen.size(); ++k) {
    float d = 0.0f;
    for (uint32_t i = 0; i < 16; ++i) d = std::max(d, std::abs(seen[k][i] - m[i]));
    if (d < 1e-4f) break;
  }
  if (k == seen.size() && seen.size() < 8) {
    seen.push_back(m);
    counts.push_back(0);
    REXLOG_INFO(
        "PGR4 camera diag: frame {} draw {} new c4-c7 #{}: x({:.4f} {:.4f} {:.4f} {:.3f}) "
        "y({:.4f} {:.4f} {:.4f} {:.3f}) w({:.4f} {:.4f} {:.4f} {:.3f})",
        frame_index_, draws, k, m[0], m[1], m[2], m[3], m[4], m[5], m[6], m[7], m[12], m[13],
        m[14], m[15]);
  }
  if (k < counts.size()) ++counts[k];
}

void NativeRenderer::FindCamera(const DrawState& state) {
  using enum rex::graphics::Register;
  const uint32_t* regs = state.regs;
  if (!Upscaler::IsScene(regs[XE_GPU_REG_RB_SURFACE_INFO])) return;
  const reg::RB_DEPTHCONTROL depth{.value = regs[XE_GPU_REG_RB_DEPTHCONTROL]};
  if (!depth.z_enable || !depth.z_write_enable) return;
  // Local change (25/11/2026): player 2's camera from its main view's draws (the viewport's half
  // width over 400, as the volumetric fog's camera), none of a smaller view's.
  if (g_pgr4_scene_view > 0 &&
      !(std::abs(std::bit_cast<float>(regs[XE_GPU_REG_PA_CL_VPORT_XSCALE])) > Upscaler::MainViewHalfWidth()))
    return;
  --camera_scan_;
  // A perspective clip transform: four aligned constant registers whose z row is a multiple of
  // their w row (fidelityfx.cpp). The scene's vertex shaders keep it in c4-c7 (td-323).
  const uint32_t* c = regs + XE_GPU_REG_SHADER_CONSTANT_000_X;
  float m[16];
  for (uint32_t v = 0; v + 4 <= 256; v += 4) {
    for (uint32_t i = 0; i < 16; ++i) m[i] = std::bit_cast<float>(c[4 * v + i]);
    if (!CameraFromClipRows(m, camera_)) continue;
    camera_scan_ = 0;
    std::memcpy(camera_clip_, m, sizeof(camera_clip_));  // local change: the volumetric light's
    // Local change: the whole transform for DLSS's camera matrices (upscaler.h).
    if (Upscaler* u = upscaler()) u->SetViewProjection(m, frame_index_);
    if (!camera_logged_) {
      camera_logged_ = true;
      REXLOG_INFO(
          "PGR4 native: the scene's camera, from c{} of its vertex shaders: near {}, "
          "far {}, fov {:.1f} deg",
          v, camera_.near_plane, camera_.far_plane, camera_.fov_y * 57.2958f);
    }
    return;
  }
}

void NativeRenderer::ExecuteClear(const ClearCall& c) {
  const uint64_t t0 = Ticks();
  BeginFrame();
  ++stats_.clears;
  if (gpu_timer_) gpu_timer_->Pass(device_->command_list(), GpuTimer::KeyClear(c));
  draw_->LogClear(c);
  rt_->Clear(device_->command_list(), c.regs, c.bound_colors, c.depth_bound, c.height, c.p);
  clear_ticks_ += Ticks() - t0;
}

void NativeRenderer::ExecuteResolve(const ResolveParams& p) {
  const uint64_t t0 = Ticks();
  BeginFrame();
  ++stats_.resolves;
  // Local change: a resolve of the scene's whole depth after scene draws starts a pass (its color
  // tiles follow without draws between them; the mirror resolves a corner). Only depth: the
  // garage first draws and resolves the scene's color alone, then the car's view with its depth
  // into the same image, one view (draw logs of 30/10/2026); split screen resolves a depth per
  // player's view.
  // Development (26/11/2026, pgr4_native_side_by_side_live's probe): a depth resolve of the side
  // by side views' surface while it is not taken as the scene's (FAULT, counted at the frame's end).
  if (g_pgr4_dev && p.source == 4 && !Upscaler::SideSceneSurface() &&
      (p.regs.surface_info & Upscaler::kSceneSurfaceMask) == Upscaler::kSideSceneSurface)
    ++side_missed_;
  if (Upscaler::IsScene(p.regs.surface_info) && Upscaler::IsSceneWidth(p.x0, p.x1) &&
      p.source == 4 && std::exchange(scene_drawn_since_resolve_, false)) {
    ++scene_passes_;
    // Local change (25/11/2026, pgr4_native_split_screen_view_rows): the rows the pass's view
    // covers, from the top (0: another place, not taken).
    pass_rows_[std::min(scene_passes_ - 1, kPgr4MaxViews - 1)] =
        p.x0 == 0 && p.y0 == 0 && p.y1 > 0 ? uint32_t(p.y1) : 0u;
  }
  // Development (25/11/2026, pgr4_split_side_by_side's test): every resolve of the frame, its
  // surface, source, rect and destination, for the first frames with two depth resolves of a
  // view's 640 columns (the game's side by side views, on surfaces of their width).
  if (g_pgr4_dev && side_logs_ < 3 && REXCVAR_GET(pgr4_split_side_by_side)) {
    side_depth_resolves_ += p.source == 4 && p.x0 == 0 && p.x1 == 640;
    if (side_resolves_.size() < 4000)
      side_resolves_ += fmt::format(" [surface {:08X} src {} {},{}-{},{} -> {:08X} {}x{} fmt {}]",
                                    p.regs.surface_info, p.source, p.x0, p.y0, p.x1, p.y1,
                                    p.dest_base, p.dest_width, p.dest_height, p.dest_format);
  }
  if (Upscaler::IsScene(p.regs.surface_info) && scene_resolves_.size() < 2000)
    scene_resolves_ += fmt::format(" [pass {} src {} {},{}-{},{} -> {:08X} {}x{} fmt {}]",
                                   scene_passes_, p.source, p.x0, p.y0, p.x1, p.y1, p.dest_base,
                                   p.dest_width, p.dest_height, p.dest_format);
  // Local change (20/12/2026): DLSS 5 on a frame without HUD (neural_rendering.h).
  if (neural_ && neural_->AtResolve(p)) {
    neural_->Apply(device_->command_list(), *rt_, *upscaler_, gpu_timer_);
    draw_->InvalidateListState();
  }
  if (gpu_timer_) gpu_timer_->Pass(device_->command_list(), GpuTimer::KeyResolve(p));
  draw_->LogResolve(p);
  if (frame_generation_) frame_generation_->OnResolve(p);
  if (hudless_capture_) hudless_capture_->OnResolve(p);
  // Sets its own compute root signature, pipeline and descriptor heap on the list.
  const bool copied = resolver_->Resolve(device_->command_list(), p);
  if (copied && primary_ && CopyProbe::On()) [[unlikely]] {  // development (23/12/2026, copy_probe.h)
    if (const ResolvedImage* const image = resolver_->Find(p.dest_base)) {
      const HostFormat* const host = GetHostFormat(image->format);
      CopyProbe::OnCopy(device_->command_list(), p.dest_base, uint32_t(image->format), image->texture,
                        host ? host->unorm : DXGI_FORMAT_UNKNOWN);
    }
  }
  draw_->InvalidateListState();
  resolve_ticks_ += Ticks() - t0;
}

void NativeRenderer::ExecuteQuery(const QueryCall& q) {
  if (q.end)
    occlusion_->End(q.query, frame_index_, device_->frame_fence());
  else
    occlusion_->Begin(q.query);
}

// With one submission per frame the GPU idles from the end of a frame until the render thread
// has recorded all of the next one. Every --pgr4_native_submit_draws draws, the frame so far is
// submitted and recording goes on in a fresh list, where nothing bound carries over. The texture
// copies recorded so far read upload memory the untile workers fill: while untiles are still
// running, the next draw or resolve tries again.
void NativeRenderer::SubmitEarly() {
  const int32_t every = REXCVAR_GET(pgr4_native_submit_draws);
  if (every <= 0 || stats_.draws - draws_submitted_ < uint64_t(every) || !textures_->UploadsDone())
    return;
  profile::Scope scope(profile::kSubmit);
  draw_->FlushEncode();  // local change (24/11/2026, branch cpu_thread): the ring's producer A
  if (!CloseUploadLists() || !device_->Submit(upload_lists_)) return Fail();
  draw_->InvalidateListState(DrawRenderer::ListBreak::kSubmit);
  draws_submitted_ = stats_.draws;
  ++stats_.submits;
}

bool NativeRenderer::CloseUploadLists() {
  profile::Scope scope(profile::kUploadList);
  upload_lists_.clear();
  return textures_->CloseUploadLists(&upload_lists_);
}

void NativeRenderer::Fail() {
  g_failed = true;
  paces_frames_.store(false, std::memory_order_relaxed);
  if (pacer_) pacer_->Stop();
  REXLOG_ERROR("PGR4 native: frame {} failed; native path off for the rest of the run",
               frame_index_);
  if (Pgr4PcTest()) Pgr4PcTestLost("a frame");  // local change (29/12/2026): the old renderer would go on, unmeasured
  if (!primary_) {
    live_.store(nullptr, std::memory_order_relaxed);
    return;
  }
  // The Xenos plugin skips its draws until the guest thread's next Swap hands the game back
  // (HandOver: it needs the guest device, between two of the guest's D3D calls); live_ stays
  // set so that the hooks reach that Swap.
  ReleaseGameWindow();
}

void NativeRenderer::ReleaseGameWindow() {
  D3D12Device& d = *device_;
  paces_frames_.store(false, std::memory_order_relaxed);
  if (d.has_swapchain()) {
    d.DetachSwapchain();
    if (pacer_) pacer_->Detach();
  }
  if (window_taken_) {
    ConnectSdkPresenter(true);
    window_taken_ = false;
    REXLOG_INFO("PGR4 native: the game window shows ReXGlue's presenter");
  }
}

// Local addition (11/12/2026, branch xe): XeSS-FG chosen or left in the menu (XessFgWanted, read at
// each frame's start) while the window has a swapchain: made again for it, as the window's
// own handover does (OwnGameWindow and its release), without a restart (Tazz, 11/12/2026). The
// XeSS-FG guide ("Compatibility with Third-Party Frame Generation Software"): from XeSS-FG to another
// frame generation, XeSS-FG fully shut down; to XeSS-FG, any other shut down and the full
// initialization "starting from swap chain creation". So: entering, DLSS-G and Reflex off before
// Streamline's swapchain goes (streamline::Suspend) and FidelityFX's frame generation dropped
// (ApplyFsrFrameGeneration), then the proxy (D3D12Device::CreateSwapchain); leaving, the proxy
// destroyed (DetachSwapchain) and XeLL after it (xess::Shutdown, as the guide orders), then
// Streamline's swapchain with DLSS-G and Reflex back, FidelityFX's frame generation if chosen. The
// HUD-less capture made for XeSS-FG if this session had none (none asked at the start).
bool NativeRenderer::FollowXessFgSwapchain() {
  D3D12Device& d = *device_;
  const bool want = XessFgWanted();
  // Local addition (12/12/2026, branch xe): XeSS-FG chosen but held for the next launch, logged once.
  if (const bool held = XessFgChosen() && !want; held != xess_fg_held_logged_) {
    xess_fg_held_logged_ = held;
    if (held)
      REXLOG_INFO("PGR4 native XeSS-FG: chosen after DLSS-G generated frames in this session; "
                  "applied at the next launch (Intel's plugin: real-time switching between frame "
                  "generation techniques is not supported), XeSS without it until then");
  }
  if (!d.has_swapchain() || want == xess::Active()) return true;
  // Local addition (12/12/2026, branch xe): DLSS-G off in a presented frame first, the swapchain
  // made again at the next frame's start (NVIDIA's Streamline sample; streamline::CloseFrameGeneration).
  if (want && !streamline::CloseFrameGeneration()) return true;
  const uint64_t t0 = NowNs();
  if (want) {
    streamline::Suspend(true);
    if (!hudless_capture_ && REXCVAR_GET(pgr4_native_xess_fg_hudless)) {
      hudless_capture_ = std::make_unique<HudlessCapture>(*device_, *resolver_);
      REXLOG_INFO("PGR4 native: HUD-less capture made for XeSS-FG (chosen in the menu)");
    }
  }
  paces_frames_.store(false, std::memory_order_relaxed);
  d.DetachSwapchain();
  if (pacer_) pacer_->Detach();
  if (!want) xess::Shutdown();
  ApplyFsrFrameGeneration();
  const bool ok = AttachPacedSwapchain();
  // XeSS-FG failed here (logged; not offered again): FidelityFX's back if it is chosen.
  if (want && !xess::Active()) ApplyFsrFrameGeneration();
  REXLOG_INFO("PGR4 native: swapchain made again for {} ({:.1f} ms; XeSS-FG {}, DLSS-G {}, "
              "FidelityFX frame generation {})",
              want ? "XeSS-FG" : "leaving XeSS-FG", (NowNs() - t0) / 1e6,
              xess::Active() ? "on" : "off",
              streamline::FrameGenerationActive() ? "available" : "off",
              frame_generation_ ? "made" : "off");
  // The probe's fault: the swapchain not the one chosen (XeSS-FG failed: logged above by XeSS-FG, and
  // not offered again), or Streamline's frame generation left suspended without XeSS-FG's proxy.
  if (want != xess::Active() || streamline::Suspended() != xess::Active())
    REXLOG_WARN("PGR4 native: FAULT swapchain: XeSS-FG {} but its proxy {}, Streamline's frame "
                "generation {}",
                want ? "chosen" : "left", xess::Active() ? "presenting" : "absent",
                streamline::Suspended() ? "suspended" : "not suspended");
  return ok;
}

// Local addition (12/12/2026, branch xe, Tazz: the official implementation): DLSS-G's guide, section
// 18, "the swap chain must be torn down and recreated every time DLSS-G is switched on or off":
// switched off, DLSS-G shut down (6.4: eOff, then slFreeResources), the GPU idle, the back buffers
// and the swapchain released (DetachSwapchain), DLSS-G unloaded and the swapchain made again
// (CreateSwapchain: LoadFrameGeneration); switched on, the same with DLSS-G loaded before it. By the
// player's choice (streamline::FrameGenerationShouldLoad), XeSS-FG's swapchain aside (its own).
bool NativeRenderer::FollowDlssgSwapchain() {
  D3D12Device& d = *device_;
  if (!d.has_swapchain() || xess::Active() || XessFgWanted() ||
      !streamline::FrameGenerationLoadChange())
    return true;
  const uint64_t t0 = NowNs();
  const bool load = streamline::FrameGenerationShouldLoad(false);
  // Local addition (12/12/2026): DLSS-G off in a presented frame first (CloseFrameGeneration).
  if (!load && !streamline::CloseFrameGeneration()) return true;
  if (!load) streamline::ShutDownFrameGeneration("(not chosen)");
  paces_frames_.store(false, std::memory_order_relaxed);
  d.DetachSwapchain();
  if (pacer_) pacer_->Detach();
  const bool ok = AttachPacedSwapchain();
  REXLOG_INFO("PGR4 native: swapchain made again for DLSS-G {} ({:.1f} ms; DLSS-G's guide, section "
              "18; DLSS-G {}){}",
              load ? "chosen" : "not chosen", (NowNs() - t0) / 1e6,
              streamline::FrameGenerationActive() ? "loaded" : "unloaded", ok ? "" : " - FAILED");
  return ok;
}

bool NativeRenderer::OwnGameWindow(bool own) {
  D3D12Device& d = *device_;
  if (own == d.has_swapchain()) return true;
  if (!own) {
    ReleaseGameWindow();
    return true;
  }
  ConnectSdkPresenter(false);
  window_taken_ = true;
  return AttachPacedSwapchain();
}

bool NativeRenderer::AttachPacedSwapchain() {
  D3D12Device& d = *device_;
  d.set_xess_fg(XessFgWanted());  // local addition (11/12/2026, branch xe)
  if (!d.AttachSwapchain()) return false;
  if (pacer_) {
    // Local change (12/12/2026, branch xe): XeSS-FG's swapchain made as Intel's sample has no
    // waitable (pgr4_native_xess_fg_sample_swapchain): the frames then count as shown on the fence
    // alone, as they already did through its proxy.
    HANDLE waitable =
        d.swapchain_waitable()
            ? d.TakeFrameLatencyWaitable(FramePacer::kMaxFrameLatency * (frame_generation_ ? 2 : 1))
            : nullptr;
    if (!waitable && (d.swapchain_waitable() || !xess::Active())) return false;
    // Local change: through Streamline's swapchain the waitable is not one signal a present.
    // Local change (branch xe): nor through XeSS-FG's proxy, which presents its frames itself.
    // Local change (29/12/2026): nor in the launcher's test of the PC, whose frames are not presented at all
    // (D3D12Device::Present).
    pacer_->set_shown_on_fence(streamline::Active() || xess::Active() || Pgr4PcTest());
    // Local addition (12/12/2026, branch xe, Tazz: the official implementation): with XeSS-FG, no
    // gate of ours before a frame begins (WaitToBegin: an earlier frame shown first). Intel's
    // sample paces its frames with xellSleep alone (basic_sample.cpp:277-280; its waitable off by
    // default, DXSample.h:75). Our frame rate limits stay (the 2D screens', the videos', a fixed
    // limit without XeLL's: LimitFrameRate). Read at each swapchain's creation.
    const bool gate = !(xess::Active() && REXCVAR_GET(pgr4_native_xess_fg_no_frame_gate));
    pacer_->set_gate(gate);
    if (xess::Active())
      REXLOG_INFO("PGR4 native XeSS-FG: our gate before each frame {} (Intel's sample: none)",
                  gate ? "kept (pgr4_native_xess_fg_no_frame_gate off)" : "off");
    pacer_->Attach(waitable, d.fence());
    paces_frames_.store(pacer_->pacing(), std::memory_order_relaxed);
  }
  return true;
}

// Local change (pgr4 project): frames without the 3D scene (videos, loading and title screens)
// at most 60 a second with the frame rate unlocked: the intro videos, drawn at 160 FPS from
// frames decoded at 30, flashed black. The frame before's draw count tells (the render thread's
// ExecuteSwap sets it): the scene draws thousands, those screens a few hundred at most.
// Local change (pgr4 project): the upscaler upscales one scene a frame (Upscaler::Upscale, at
// its first resolve), so in split screen, whose frames draw and resolve the scene surface twice,
// both halves showed player 1's view. Off while a frame has two scene passes, on again after 120
// frames of one (bind_upscaler's switch, taken at the next frame's start).
void NativeRenderer::SplitScreenUpscaler() {
  const bool split = scene_passes_ >= 2;
  if (split && split_logs_ < 3) {
    ++split_logs_;
    REXLOG_INFO("PGR4 native: {} scene passes, resolves:{}", scene_passes_, scene_resolves_);
  }
  scene_resolves_.clear();
  if (side_depth_resolves_ >= 2) {  // development (25/11/2026): pgr4_split_side_by_side's test
    ++side_logs_;
    REXLOG_INFO("PGR4 native side by side test: {} depth resolves of 640 columns, {} scene passes, "
                "resolves:{}",
                side_depth_resolves_, scene_passes_, side_resolves_);
  }
  side_depth_resolves_ = 0;
  side_resolves_.clear();
  // Development (26/11/2026): pgr4_native_side_by_side_live's faults over 2 s, by themselves: the
  // side by side surface resolved while not taken, or taken while the game has not two views
  // (expected with pgr4_native_side_by_side_live off, the option alone deciding).
  if (g_pgr4_dev) {
    if (Upscaler::SideSceneSurface() && ::Pgr4NumViewports() != 2) ++side_without_two_;
    // ... and a frame taken as split screen's (two scene passes: player 2's view, its own effects)
    // while the game has not two views: the solo touched (FAULT).
    if (split && ::Pgr4NumViewports() != 2) ++split_without_two_;
    static auto side_last = std::chrono::steady_clock::now();
    if (const auto now = std::chrono::steady_clock::now(); now - side_last >= std::chrono::seconds(2)) {
      side_last = now;
      if (split_without_two_)
        REXLOG_INFO("PGR4 native split screen over 2 s: {} frames with two scene passes and the game's views {} "
                    "(FAULT: player 2's view without two views)", split_without_two_, ::Pgr4NumViewports());
      split_without_two_ = 0;
      if (side_missed_ || side_without_two_)
        REXLOG_INFO("PGR4 native side by side over 2 s: {} depth resolves of its surface while not "
                    "taken{}, {} frames with it taken and the game's views {}{}",
                    side_missed_, side_missed_ ? " (FAULT: side by side surface not taken)" : "",
                    side_without_two_, ::Pgr4NumViewports(),
                    side_without_two_ && REXCVAR_GET(pgr4_native_side_by_side_live)
                        ? " (FAULT: taken without two views)"
                        : "");
      side_missed_ = side_without_two_ = 0;
    }
  }
  // Local change (25/11/2026): the views of the next frame (pgr4_native_split_screen_views), and
  // the rows of each while both views covered the same from the top (pgr4_native_split_screen_
  // view_rows): the game's split screen, 0,0-1280,360 each (run.log of 18-19/11/2026).
  split_last_frame_ = split;
  const uint32_t rows = split && REXCVAR_GET(pgr4_native_split_screen_view_rows) &&
                                pass_rows_[0] == pass_rows_[1]
                            ? pass_rows_[0]
                            : 0u;
  if (rows != g_pgr4_split_rows)
    REXLOG_INFO("PGR4 native: split screen views over {} rows{}", rows,
                rows ? "" : " (none: the scene's whole height)");
  g_pgr4_split_rows = rows;
  g_pgr4_scene_view = 0;
  pass_rows_[0] = pass_rows_[1] = 0;
  scene_passes_ = 0;
  scene_drawn_since_resolve_ = false;
  if (split) {
    single_pass_frames_ = 0;
    if (upscaler_on_ && !upscaler_split_off_) {
      upscaler_split_off_ = true;
      upscaler_switch_requested_.store(true, std::memory_order_relaxed);
      REXLOG_INFO("PGR4 native: split screen, the upscaler off until it ends");
    }
  } else if (upscaler_split_off_ && ++single_pass_frames_ >= 120) {
    upscaler_split_off_ = false;
    if (!upscaler_on_) upscaler_switch_requested_.store(true, std::memory_order_relaxed);
    REXLOG_INFO("PGR4 native: split screen over, the upscaler on again");
  }
}

namespace {
// The refresh rate of the monitor showing `window` (its current mode), looked up once a second.
double DisplayHz(HWND window) {
  static double hz = 60;
  static uint64_t checked_ns = 0;
  const uint64_t now = NowNs();
  if (checked_ns && now - checked_ns < 1'000'000'000) return hz;
  checked_ns = now;
  MONITORINFOEXW info = {};
  info.cbSize = sizeof(info);
  DEVMODEW mode = {};
  mode.dmSize = sizeof(mode);
  if (GetMonitorInfoW(MonitorFromWindow(window, MONITOR_DEFAULTTOPRIMARY), &info) &&
      EnumDisplaySettingsW(info.szDevice, ENUM_CURRENT_SETTINGS, &mode) &&
      mode.dmDisplayFrequency >= 24) {
    hz = mode.dmDisplayFrequency;
  }
  return hz;
}
}  // namespace

uint64_t NativeRenderer::LimitFrameRate() {
  if (!pacer_ || pacer_->frame_latency() == 0) return 0;
  const bool scene = last_frame_scene_.load(std::memory_order_relaxed);
  uint64_t interval = scene ? 0 : 16'666'667;
  // The frame rate: N refreshes per frame. Presented with that sync interval (exact on any
  // screen); with frame generation, whose frames are presented each refresh, the game is paced
  // to one frame per (G+1)N refreshes instead, G the frames generated per drawn frame (DLSS-G's
  // Multi Frame Generation; 1 for FSR's).
  const uint32_t refreshes = uint32_t(std::clamp(REXCVAR_GET(pgr4_native_present_interval), 1, 4));
  // Not while the game plays a video: it has no frame generation then (upscaler.cpp, streamline.cpp).
  // Local change (18/11/2026, Tazz: each upscaler on its own): by the upscaler running, not by the
  // settings (with DLSS asked but unavailable FSR runs): DLSS-G with DLSS only, FSR's frame
  // generation with FSR only.
  const bool by_running = REXCVAR_GET(pgr4_native_pace_by_upscaler);
  const bool dlss_running = by_running ? upscaler_on_ && upscaler_ && upscaler_->dlss()
                                       : upscaler_on_ && REXCVAR_GET(pgr4_native_dlss);
  // Local addition (11/12/2026, branch xe): XeSS-FG with XeSS's upscaler, its proxy up.
  const bool xess_running = upscaler_on_ && upscaler_ && upscaler_->xess() && xess::Active();
  const bool fsr_running = by_running
                               ? upscaler_on_ && upscaler_ && !upscaler_->dlss() && !upscaler_->xess()
                               : upscaler_on_ && !REXCVAR_GET(pgr4_native_dlss);
  const bool generating =
      rex::system::XFile::OpenMovies() == 0 &&
      (dlss_running   ? REXCVAR_GET(pgr4_native_dlss_fg) && streamline::FrameGenerationActive()
       : xess_running ? REXCVAR_GET(pgr4_native_xess_fg)
                      : fsr_running && REXCVAR_GET(pgr4_native_frame_generation) &&
                            CanFsrFrameGeneration());
  device_->set_present_interval(generating ? 1 : refreshes);
  // Local change (pgr4 project): the display page's VSYNC row, read at each frame.
  device_->set_vsync(FlagOn("d3d12_present_vsync"));
  const double shown =
      !generating     ? 1.0
      : xess_running  ? 1.0 + xess::GeneratedFrames()
                      : 1.0 + (dlss_running ? streamline::GeneratedFrames() : 1u);
  // Local addition (11/12/2026, branch xe): with XeSS-FG's proxy, XeLL limits the frame rate
  // while frames are generated (the XeLL guide: "FPS Cap is controlled via xellSetSleepMode",
  // "Having both, application frame limiter and XeLL active at the same time is discouraged"), in
  // frames shown a second, generated ones included (its "XeSS-FG Support": 60 asked, 30 drawn, each
  // presented twice): the fixed limit, and with vsync the display's rate over the refreshes per
  // frame chosen (what the sync interval gave, which must be 1: "sync interval ... must always be
  // 1 when Low Latency is active"). Without generated frames XeLL limits nothing on a non-Intel GPU
  // (its "Cross-vendor support"): the renderer's own limiter then, at the same rate, and XeLL's off.
  // The renderer keeps what is not a frame rate choice (the 2D screens', the videos', below), its
  // wait before xellSleep as the guide asks (the game thread's, before the render thread's frame).
  if (xess::Active()) {
    const int32_t fixed = REXCVAR_GET(pgr4_native_fps_limit);
    double limit_fps = fixed > 0 ? double(fixed) : 0.0;
    if (refreshes > 1 && FlagOn("d3d12_present_vsync")) {
      const double hz = double(DisplayHz(device_->window())) / refreshes;
      limit_fps = limit_fps > 0.0 ? std::min(limit_fps, hz) : hz;
    }
    device_->set_present_interval(1);
    const bool xell_limits = xess::Generating();
    xess::SetFrameLimit(xell_limits ? limit_fps : 0.0);
    xess::NoteFrame(DisplayHz(device_->window()), FlagOn("d3d12_present_vsync"),
                    gpu_timer_ ? gpu_timer_->last_frame_ms() : -1.0,
                    gpu_timer_ ? gpu_timer_->last_idle_ms() : -1.0);
    if (!xell_limits && limit_fps > 0.0) interval = std::max(interval, uint64_t(1e9 / limit_fps));
  }
  // At the screen's own rate (one refresh), DLSS-G keeps to the refresh rate by itself; FSR's
  // frame generation went past it (its presents are not held to the vsync), so its game frames
  // are paced too.
  if (generating && !xess::Active() && (refreshes > 1 || !dlss_running)) {
    interval =
        std::max(interval, uint64_t(shown * 1e9 * refreshes / DisplayHz(device_->window())));
  }
  // A fixed limit (PC DISPLAY's, frames per second): the frames shown, the game's times the
  // frames shown for each with frame generation.
  // With vsync and FSR's frame generation, a limit that does not divide the refresh gives less than itself:
  // its two presents per frame each wait for a refresh (120 at 165 Hz: 2 refreshes each, about 82 frames a
  // second). The display page's VSYNC row is there for it.
  const int32_t limit = REXCVAR_GET(pgr4_native_fps_limit);
  if (limit > 0 && !xess::Active()) interval = std::max(interval, uint64_t(shown * 1e9 / limit));
  // Local change (pgr4 project): while the game plays a video (a Bink file open), its frames at
  // the videos' own rate: every Movies\*.bik is 29.97 (30000/1001) frames per second, and the game
  // steps the video once per frame (it ran at the 2D screens' 60).
  if (rex::system::XFile::OpenMovies() > 0)
    interval = std::max(interval, uint64_t(1e9 * 1001.0 / 30000.0));
  // FSR's generated frame and the drawn one, half the limit's interval apart (DLSS-G paces its
  // own); without a limit the game keeps to half the refresh rate and vsync spaces them.
  device_->set_generated_spacing(generating && limit > 0 && !dlss_running && !xess::Active()
                                     ? interval / 2
                                     : 0);
  // Development: a plain frame rate cap (frames per second, 0: none), for tests.
  if (const int32_t cap = REXCVAR_GET(pgr4_native_test_fps_cap); cap > 0)
    interval = std::max(interval, uint64_t(1e9 / cap));
  return pacer_->LimitBegin(interval);
}

void NativeRenderer::ExecuteSwap(const SwapCall& swap) {
  const uint64_t t0 = NowNs();
  TunablesApply();  // local change (development): the game's settings forced (tunables.h)
  // Local change (pgr4 project): a frame with a 3D scene (a pass of the scene's surface, counted
  // until SplitScreenUpscaler below), or a race's screen (the game's InGame\ scripts), is not
  // held to the 2D screens' 60 FPS (LimitFrameRate). By draw count alone (over 1000), close views
  // of a car (about 900 draws: the garage, some race views) were, and fell from 158 to 60.
  last_frame_scene_.store(stats_.draws > 1000 || scene_passes_ > 0 || Pgr4InGameScreen(),
                          std::memory_order_relaxed);
  // The HD textures' upload per frame is larger on screens without a 3D scene (textures.h).
  TextureCache::SetNoScene(stats_.draws <= 1000 && scene_passes_ == 0);
  SplitScreenUpscaler();
  BeginFrame();
  D3D12Device& d = *device_;
  if (gpu_timer_) gpu_timer_->Pass(d.command_list(), GpuTimer::KeyPresent());
  // A scene's first frame without the draws whose pipelines were compiling: the previous frame
  // stays on screen while the next one waits for them.
  const bool incomplete = draw_->FrameIncomplete();
  if (incomplete) ++stats_.frames_held;
  if (primary_ && !OwnGameWindow(!swap.hand_over && !rex::kernel::xam::xeXamIsUIActive()))
    return Fail();
  const bool shown = !incomplete && d.has_swapchain();
  FrameGeneration* const fg = frame_generation_.get();
  const bool generate = shown && fg && fg->prepared(frame_index_);
  // FindCamera's budget in the next frame's draws (also for the scene's effects: local change).
  camera_scan_ = (upscaler_ || fg || SceneEffects::Enabled() || Volumetrics::Enabled()) ? 8 : 0;
  SwapCopy hudless;
  if (generate) {
    d.SetFrameImage(fg->image(), fg->image_rtv());
    if (const ResolvedImage* source = fg->hudless_source(frame_index_))
      hudless = {source, fg->hudless(), fg->hudless_rtv()};
  } else if (shown && hudless_capture_ &&
             (streamline::FrameGenerationActive() || xess::Active())) {  // branch xe: XeSS-FG's too
    if (const ResolvedImage* source = hudless_capture_->source(frame_index_);
        source && hudless_capture_->Ensure())
      hudless = {source, hudless_capture_->image(), hudless_capture_->rtv()};
  }
  // The resolved front buffer into the back buffer (PRESENT in and out).
  present_->OnSwap(swap, shown, hudless.image ? &hudless : nullptr);
  ID3D12Resource* road_lamps = nullptr;  // development (23/12/2026, road_probe.h): our lamps' light
  uint32_t road_lamps_w = 0, road_lamps_h = 0;
  // Local change (28/11/2026, pgr4_native_fg_light_mask): the HUD-less image made unlike the
  // frame's image under the volumetric light, for FSR's generation (the frame's image) or DLSS-G
  // (the back buffer, copied).
  if (shown && hudless.drawn && hudless.target && REXCVAR_GET(pgr4_native_fg_light_mask)) {
    uint32_t mirrors_w = 0, mirrors_h = 0;
    ID3D12Resource* const mirrors = light_mask_ && REXCVAR_GET(pgr4_native_fg_mirror_mask)
                                        ? light_mask_->MirrorMask(frame_index_, &mirrors_w,
                                                                  &mirrors_h)
                                        : nullptr;
    ID3D12GraphicsCommandList* const list = d.command_list();
    uint32_t mw = 0, mh = 0;
    ID3D12Resource* const mask =
        volumetrics_ ? volumetrics_->LightMaskToRead(list, frame_index_, &mw, &mh) : nullptr;
    road_lamps = mask;
    road_lamps_w = mw;
    road_lamps_h = mh;
    ID3D12Resource* const flares =
        REXCVAR_GET(pgr4_native_fg_flare_mask) ? draw_->FlareLayerToRead(list, frame_index_) : nullptr;
    ID3D12Resource* const hud =
        REXCVAR_GET(pgr4_native_fg_hud_mask) ? draw_->HudLayerToRead(list, frame_index_) : nullptr;
    const ResolveParams* front = nullptr;
    ID3D12Resource* image = nullptr;
    // Local change (02/12/2026): with pgr4_native_fg_match_mask, the pass runs without the others.
    const bool match = REXCVAR_GET(pgr4_native_fg_match_mask);
    if ((mask || flares || hud || mirrors || match) && generate) {
      image = fg->image();
      front = fg->front();
    } else if ((mask || flares || hud || mirrors || match) && hudless_capture_ &&
               (streamline::FrameGenerationActive() || xess::Active()) &&
               hudless_capture_->shown()) {
      front = hudless_capture_->front();
      ID3D12Resource* const bb = d.back_buffer();
      D3D12_RESOURCE_BARRIER cb[2] = {
          TransitionBarrier(bb, D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_COPY_SOURCE),
          TransitionBarrier(hudless_capture_->shown(), D3D12_RESOURCE_STATE_PRESENT,
                            D3D12_RESOURCE_STATE_COPY_DEST)};
      list->ResourceBarrier(2, cb);
      list->CopyResource(hudless_capture_->shown(), bb);
      for (D3D12_RESOURCE_BARRIER& b : cb)
        std::swap(b.Transition.StateBefore, b.Transition.StateAfter);
      list->ResourceBarrier(2, cb);
      image = hudless_capture_->shown();
    }
    if (image) EnsureLightMask();
    if (image && light_mask_) {
      const ImageRect& r = present_->image_rect();
      const int32_t rect[4] = {r.left, r.top, r.width, r.height};
      // The flare layer's pixels: the front buffer's target's, the copy's size times its scale over
      // the image's rectangle, from the resolve's source corner.
      const uint32_t s = std::max(hudless.image->scale, 1u);
      const float to_flares[2] = {
          r.width > 0 ? float(hudless.image->width * s) / float(r.width) : 1.0f,
          r.height > 0 ? float(hudless.image->height * s) / float(r.height) : 1.0f};
      const int32_t flare_origin[2] = {front ? (front->x0 - front->dest_x) * int32_t(s) : 0,
                                       front ? (front->y0 - front->dest_y) * int32_t(s) : 0};
      light_mask_->Apply(list, uint32_t(frame_index_ & 1), image, hudless.target, mask, mw, mh,
                         rect, float(REXCVAR_GET(pgr4_native_fg_light_mask_min)), flares,
                         to_flares, flare_origin,
                         float(REXCVAR_GET(pgr4_native_fg_flare_mask_min)),
                         REXCVAR_GET(pgr4_native_fg_light_mask_sun), hud,
                         float(REXCVAR_GET(pgr4_native_fg_hud_mask_min)), mirrors, mirrors_w,
                         mirrors_h,
                         // One step of the back buffer's format (HDR10: 10 bits; else 8).
                         match ? (d.hdr() ? 1.0f / 1023.0f : 1.0f / 255.0f) : 0.0f);
      light_mask_mirrors_ += mirrors != nullptr;
      draw_->InvalidateListState();
      ++(generate ? light_mask_fsr_ : light_mask_dlssg_);
      light_mask_flares_ += flares != nullptr;
      light_mask_hud_ += hud != nullptr;
    } else {
      ++light_mask_none_;
    }
    if (g_pgr4_dev.load(std::memory_order_relaxed)) {
      static auto mask_last = std::chrono::steady_clock::now();
      if (const auto now = std::chrono::steady_clock::now(); now - mask_last >= std::chrono::seconds(2)) {
        mask_last = now;
        uint64_t fdraws = 0, fdrawn = 0, fskipped = 0;
        draw_->FlareLayerCounts(fdraws, fdrawn, fskipped);
        uint64_t hdraws = 0, hdrawn = 0, hskipped = 0, hadded = 0;
        draw_->HudLayerCounts(hdraws, hdrawn, hskipped, hadded);
        uint64_t mdraws = 0, mdrawn = 0, mskipped = 0;
        draw_->MirrorLayerCounts(mdraws, mdrawn, mskipped);
        REXLOG_INFO("PGR4 native frame generation mirror mask over 2 s: {} frames with it, {} "
                    "mirror draws, {} drawn again, {} missed{}",
                    light_mask_mirrors_, mdraws, mdrawn, mskipped, mskipped ? " MISSED" : "");
        light_mask_mirrors_ = 0;
        // Local change (02/12/2026): the crowd's photo flashes, a missed one told (MISSED: drawn
        // only where the flare layer is not, the scene before the upscale).
        uint64_t flash_front = 0, flash_other = 0;
        draw_->FlashCounts(flash_front, flash_other);
        if (flash_front || flash_other)
          REXLOG_INFO("PGR4 native frame generation flash mask over 2 s: {} photo flash draws "
                      "into the front target (in the flare layer: {}), {} elsewhere{}",
                      flash_front, REXCVAR_GET(pgr4_native_fg_flash_mask) ? "yes" : "no (off)",
                      flash_other, flash_other ? " MISSED" : "");
        // Local change (02/12/2026): why the flare and HUD layers missed draws.
        REXLOG_INFO("PGR4 native frame generation masks over 2 s: {}", draw_->MaskMisses());
        // Local change (02/12/2026): the falling rain and snow, likewise, and how many were drawn
        // again into the flare layer.
        uint64_t rain_front = 0, rain_other = 0, rain_drawn = 0;
        draw_->RainCounts(rain_front, rain_other, rain_drawn);
        if (rain_front || rain_other)
          REXLOG_INFO("PGR4 native frame generation rain mask over 2 s: {} rain or snow draws "
                      "into the front target (in the flare layer: {}, {} drawn again{}), {} "
                      "elsewhere{}",
                      rain_front, REXCVAR_GET(pgr4_native_fg_rain_mask) ? "yes" : "no (off)",
                      rain_drawn,
                      REXCVAR_GET(pgr4_native_fg_rain_mask) && rain_drawn < rain_front ? " MISSED"
                                                                                       : "",
                      rain_other, rain_other ? " MISSED" : "");
        REXLOG_INFO("PGR4 native frame generation light mask over 2 s: FSR {} frames, DLSS-G {}, "
                    "without the mask {} (no volumetric light nor flare this frame, or no "
                    "generation); with the flares {} ({} flare draws, {} drawn again, {} missed{}); "
                    "the sun-lit air {}; with the HUD {} ({} HUD draws, {} drawn again, {} missed{}, "
                    "{} added light; {} composites a frame)",
                    light_mask_fsr_, light_mask_dlssg_, light_mask_none_, light_mask_flares_, fdraws,
                    fdrawn, fskipped, fskipped ? " MISSED" : "",
                    REXCVAR_GET(pgr4_native_fg_light_mask_sun) ? "in" : "out", light_mask_hud_,
                    hdraws, hdrawn, hskipped, hskipped ? " MISSED" : "", hadded,
                    hud_composites_last_);
        // Local change (21/12/2026): what the HUD's mask covers (light_mask_pass.h).
        if (light_mask_)
          if (const std::string covered = light_mask_->HudProbeText(hdrawn); !covered.empty())
            REXLOG_INFO("PGR4 native frame generation HUD mask over 2 s: {}", covered);
        light_mask_fsr_ = light_mask_dlssg_ = light_mask_none_ = light_mask_flares_ = 0;
        light_mask_hud_ = 0;
      }
    }
  }
  // Local change: DLSS-G maps the scene's depth and motion onto the image's part of the back
  // buffer (streamline.h).
  ID3D12Resource* const dlss_hudless_tag = hudless.drawn && !generate ? hudless.target : nullptr;
  if (shown && streamline::FrameGenerationActive()) {
    const ImageRect& r = present_->image_rect();
    streamline::TagBackbuffer(r.left, r.top, r.width, r.height, dlss_hudless_tag);
  }
  // Development probe (11/12/2026, branch xe): DLSS-G's frames given the HUD-less image or not,
  // over 2 s of generation from its first frame. (12/12/2026: the window closed, and logged, at the
  // first shown frame without generation: run.log 12/12 20:07:58, "over 48.21 s", had counted
  // across 47 s of FSR and XeSS-FG.)
  if (shown && g_pgr4_dev.load(std::memory_order_relaxed)) {
    static uint32_t tags = 0, with_hudless = 0;
    static uint64_t since = 0;
    const bool on = streamline::FrameGenerationActive() && streamline::FrameGenerationOn();
    const uint64_t now = NowNs();
    if (on) {
      if (tags == 0) since = now;
      ++tags;
      with_hudless += dlss_hudless_tag != nullptr;
    }
    if (tags > 0 && (!on || now - since >= 2'000'000'000ull)) {
      REXLOG_INFO("PGR4 native DLSS-G over {:.2f} s: {} frames generated from, {} given the HUD-less "
                  "image{}{}",
                  (now - since) / 1e9, tags, with_hudless,
                  with_hudless < tags ? fmt::format(" (FAULT: {} without it{})", tags - with_hudless,
                                                    hudless_capture_ ? "" : ", no capture made")
                                      : "",
                  on ? "" : "; generation stopped");
      tags = with_hudless = 0;
    }
  }
  // Local addition (11/12/2026, branch xe): XeSS-FG likewise (xess.h), its interpolation area and
  // HUD-less image for this frame's present.
  if (shown && xess::Active()) {
    const ImageRect& r = present_->image_rect();
    xess::TagBackbuffer(r.left, r.top, r.width, r.height,
                        hudless.drawn ? hudless.target : nullptr);
  }
  // Local diagnostic (frame_dump.h): the back buffers after a motion dump.
  if (shown && frame_dump::armed_swaps > 0) {
    const int k = 3 - frame_dump::armed_swaps--;
    frame_dump::Capture(d.device(), d.command_list(), d.back_buffer(), D3D12_RESOURCE_STATE_PRESENT,
                        L"motion_dump_" + std::to_wstring(frame_dump::armed_id) + L"_bb" +
                            std::to_wstring(k));
  }
  // Local diagnostic: <capture dir>\screenshot.txt asks for the next shown back buffer, written
  // beside the executable as screenshot_<frame>.bin (frame_dump.h); the file is removed.
  if (shown && !REXCVAR_GET(pgr4_native_capture_dir).empty() && ++screenshot_poll_ >= 15) {
    screenshot_poll_ = 0;
    std::error_code ec;
    const std::filesystem::path ask =
        std::filesystem::path(REXCVAR_GET(pgr4_native_capture_dir)) / "screenshot.txt";
    if (std::filesystem::remove(ask, ec))
      frame_dump::Capture(d.device(), d.command_list(), d.back_buffer(),
                          D3D12_RESOURCE_STATE_PRESENT,
                          L"screenshot_" + std::to_wstring(frame_index_));
    // Local diagnostic: <capture dir>\cvars.txt, lines "name value", sets those cvars live
    // (rex::cvar::SetFlagByName) and is removed, so that renders can be compared from outside.
    const std::filesystem::path cvars =
        std::filesystem::path(REXCVAR_GET(pgr4_native_capture_dir)) / "cvars.txt";
    if (std::filesystem::exists(cvars, ec)) {
      std::ifstream in(cvars);
      std::string name, value;
      while (in >> name >> value)
        REXLOG_INFO("PGR4 native: cvar {} = {}{}", name, value,
                    rex::cvar::SetFlagByName(name, value) ? "" : " (failed)");
      in.close();
      std::filesystem::remove(cvars, ec);
    }
  }
  frame_dump::Poll();
  // Local change: the settings overlay over the frame (overlay.h).
  if (overlay_ && shown) {
    Overlay::Info info;
    info.upscaler_on = upscaler_on_ && upscaler_;
    info.dlss = info.upscaler_on && upscaler_->dlss();
    info.dlss_available = streamline::Active();
    info.fg_available = streamline::FrameGenerationActive();
    info.render_width = upscaler_ ? upscaler_->render_width() : 0;
    info.render_height = upscaler_ ? upscaler_->render_height() : 0;
    info.output_width = Upscaler::OutputWidth();
    info.output_height = Upscaler::OutputHeight();
    info.backbuffer_width = d.width();
    info.backbuffer_height = d.height();
    info.resolution_scale = DrawResolutionScale();
    ID3D12Resource* const target = d.back_buffer();
    const Overlay::Actions a =
        overlay_->Draw(d.command_list(), target, d.back_buffer_rtv(), target->GetDesc().Format, info);
    if (a.switch_upscaler) upscaler_switch_requested_.store(true, std::memory_order_relaxed);
    if (a.recreate_upscaler) upscaler_recreate_requested_.store(true, std::memory_order_relaxed);
    if (a.rebuild_pipeline) rebuild_requested_.store(true, std::memory_order_relaxed);
    if (a.apply_anisotropy) RequestAnisotropy();
    if (a.apply_msaa) msaa_requested_.store(true, std::memory_order_relaxed);
    if (a.simulate_achievement) Pgr4SimulateAchievement();
    if (overlay_->drew()) draw_->InvalidateListState();
  }
  if (fg) fg->OnSwap(present_->front_buffer_base());
  if (hudless_capture_) hudless_capture_->OnSwap(present_->front_buffer_base());
  if (neural_) neural_->OnSwap(present_->front_buffer_base());  // local change (20/12/2026)
  ID3D12Resource* generated = nullptr;
  if (generate) {
    const ImageRect& r = present_->image_rect();
    generated = fg->Generate(d.command_list(), frame_index_, {r.left, r.top, r.width, r.height},
                             hudless.image);
    d.SetGeneratedFrame(generated);
  }
  // Development (28/11/2026, fg_probe.h): the frame's image, FSR's generated frame and the HUD-less
  // copy, sampled for the frame generation probe, with the frame's draws and memory.
  if (g_pgr4_dev.load(std::memory_order_relaxed) && REXCVAR_GET(pgr4_native_fg_probe)) {
    if (!fg_probe_) fg_probe_ = std::make_unique<FgProbe>();
    if (shown) {
      FgProbe::Frame info;
      info.frame = frame_index_;
      info.generated = generated != nullptr;
      info.hudless = hudless.drawn;
      info.dlss_fg = streamline::FrameGenerationActive();
      info.draws = Pgr4FgDraws(frame_index_);
      if (++fg_probe_->memory_poll >= 30 || !fg_probe_->memory.local_budget) {
        fg_probe_->memory_poll = 0;
        FgProbeMemory& m = fg_probe_->memory;
        textures_->MemoryDev(m.local, m.local_budget, m.nonlocal, m.nonlocal_budget, m.hd, m.textures);
        m.private_bytes = FgProbePrivateBytes();
      }
      info.memory = fg_probe_->memory;
      info.gpu_busy_ms = double(d.gpu_busy_ns()) / 1e6;
      const ImageRect& r = present_->image_rect();
      fg_probe_->Sample(d.device(), d.command_list(), d.frame_fence(), info, d.back_buffer(),
                        generated, hudless.drawn ? hudless.target : nullptr, uint32_t(r.left),
                        uint32_t(r.top), uint32_t(r.width), uint32_t(r.height),
                        REXCVAR_GET(pgr4_native_fg_probe_dumps));
    }
    fg_probe_->Poll(d.completed_fence());
  }
  if (primary_ && CopyProbe::On()) CopyProbe::OnSwap(d.command_list());  // development (23/12/2026)
  // Development (23/12/2026, road_probe.h): the frame as it goes to the present, and to DLSS-G.
  if (RoadFlickerProbe* const rp = RoadFlickerProbe::Active(); rp && shown && primary_) {
    const ImageRect& ir = present_->image_rect();
    RoadFlickerProbe::Swap rs;
    rs.image = d.back_buffer();
    rs.hudless = hudless.drawn ? hudless.target : nullptr;
    rs.lamps = road_lamps;
    rs.lamps_w = road_lamps_w;
    rs.lamps_h = road_lamps_h;
    rs.rect[0] = ir.left;
    rs.rect[1] = ir.top;
    rs.rect[2] = ir.width;
    rs.rect[3] = ir.height;
    rs.dlssg_chosen = streamline::FrameGenerationChosen();
    rs.dlssg_on = streamline::FrameGenerationActive() && streamline::FrameGenerationOn();
    rs.hdr = d.hdr();
    rs.generated = streamline::GeneratedFrames();
    rs.gpu_busy_ms = double(d.gpu_busy_ns()) / 1e6;
    rs.draws = uint32_t(stats_.draws);
    rs.window = d.window();
    rp->OnSwap(d.command_list(), rs);
  }
  // The frame's texture copies read upload memory the untile workers fill.
  const uint64_t u0 = NowNs();
  textures_->FinishUploads();
  stats_.swap_untile_ns = NowNs() - u0;
  draw_->BeforeSubmit();
  const uint64_t fence = d.frame_fence();
  if (occlusion_) occlusion_->Resolve(d.command_list(), fence);
  if (!CloseUploadLists() || !d.EndFrame(shown, upload_lists_)) return Fail();
  const D3D12Device::EndFrameTimes& et = d.end_frame_times();
  stats_.swap_submit_ns = et.submit_ns;
  stats_.swap_present_ns = et.present_ns;
  stats_.swap_fence_ns = et.fence_ns;
  stats_.present = et.presented ? et.presents : 0;
  if (pacer_ && et.presented)
    pacer_->Presented(fence, et.frame_presents);
  else if (pacer_)
    pacer_->RetireUnshown();
  ++frame_index_;
  frame_begun_ = false;
  d.SetTitleFrame(frame_index_);
  const uint64_t completed = d.completed_fence();
  if (queue_) {
    // Frees the guest thread's vertex upload memory of finished frames (Prepare's tags).
    Queue& q = *queue_;
    q.frame_fences.emplace_back(frame_index_, fence);
    while (!q.frame_fences.empty() && q.frame_fences.front().second <= completed) {
      q.gpu_frames_done.store(q.frame_fences.front().first, std::memory_order_release);
      q.frame_fences.pop_front();
    }
  }
  textures_->Retire(completed);
  if (occlusion_) occlusion_->Retire(completed);
  draw_->EndFrame(completed);
  resolver_->AfterSwap();
  present_->AfterEndFrame();
  const uint64_t t1 = NowNs();
  stats_.swap_ns = t1 - t0;
  stats_.draw_ns = TicksToNs(draw_ticks_);
  stats_.clear_ns = TicksToNs(clear_ticks_);
  stats_.resolve_ns = TicksToNs(resolve_ticks_);
  draw_ticks_ = clear_ticks_ = resolve_ticks_ = 0;
  if (!queue_)
    stats_.hook_ns = stats_.draw_ns + stats_.clear_ns + stats_.resolve_ns + stats_.swap_ns;
  {
    // Local change: the command recorder's frame (command_recorder.h).
    const CommandRecorder::Stats rec = d.TakeRecorderStats();
    stats_.rec_on = d.recording() ? 1 : 0;
    stats_.rec_wait_ns = rec.wait_ns;
    stats_.rec_drains = rec.drains;
    stats_.rec_replay_ns = rec.replay_ns;
    stats_.rec_bytes = rec.bytes;
    stats_.rec_forwarded = rec.forwarded;
  }
  WriteCsvRow(stats_, t1 - frame_start_ns_);
  // Local change (29/12/2026): the launcher's test of the PC (test_frame.h).
  if (g_test_frame) {
    static uint64_t created = 0;
    TestFrame f;
    f.frame = frame_index_ - 1;
    f.frame_ns = t1 - frame_start_ns_;
    f.gpu_ns = d.gpu_busy_ns();
    f.draws = stats_.draws;
    f.shown = shown;
    f.pipelines = draw_->stats().pso_created + draw_->stats().pso_pending;
    f.textures = textures_->HdToCome();
    f.created = textures_->stats().created - std::exchange(created, textures_->stats().created);
    f.video_used = textures_->video_usage();
    f.video_budget = textures_->video_budget();
    g_test_frame(f);
  }
  LogPasses();  // local change, development
  AddToStatsLog(stats_, t1 - frame_start_ns_);
  ResetFrameCounters();
  frame_start_ns_ = t1;
  stats_ = FrameStats{};
  draws_submitted_ = 0;
}

void NativeRenderer::AppendCsvColumns(const FrameStats& s, uint64_t frame_ns, bool header,
                                      std::string* line) {
  const DrawRenderer::Stats& ds = draw_->stats();
  const TextureCache::Stats& ts = textures_->stats();
  const CsvCell cells[] = {
      Uint("frame", frame_index_ - 1),
      Uint("draws", s.draws),
      Uint("clears", s.clears),
      Uint("resolves", s.resolves),
      Uint("state_fail", s.state_fail),
      Fix1("draw_us", s.draw_ns / 1000.0),
      Fix1("clear_us", s.clear_ns / 1000.0),
      Fix1("resolve_us", s.resolve_ns / 1000.0),
      Fix1("swap_us", s.swap_ns / 1000.0),
      Fix4("us_per_draw", s.draws ? double(s.draw_ns) / 1000.0 / double(s.draws) : 0.0),
      Fix3("frame_ms", frame_ns / 1e6),
      Uint("host_draws", ds.draws),
      Uint("skipped", ds.skipped),
      Uint("unsupported", ds.unsupported),
      Uint("failed", ds.failed),
      Uint("pso_created", ds.pso_created),
      Fix1("upload_kb", ds.upload_bytes / 1024.0),
      Uint("textures", ds.textures),
      Uint("textures_missing", ds.textures_missing),
      Uint("front_buffer", present_->front_buffer_found() ? 1 : 0),
      Fix1("hook_us", s.hook_ns / 1000.0),
      Fix1("hook_wait_us", s.hook_wait_ns / 1000.0),
      Uint("reg_writes", s.reg_writes),
      Fix1("swap_untile_us", s.swap_untile_ns / 1000.0),
      Fix1("swap_submit_us", s.swap_submit_ns / 1000.0),
      Fix1("swap_present_us", s.swap_present_ns / 1000.0),
      Fix1("swap_fence_us", s.swap_fence_ns / 1000.0),
      Fix1("hook_max_us", s.hook_max_ns / 1000.0),
      Uint("watch_faults", ds.watch_faults),
      Fix3("gpu_prev_ms", gpu_timer_ ? gpu_timer_->last_frame_ms() : 0.0),
      Uint("copy_batches", ds.copy_batches),
      Uint("watch_arms", ds.watch_arms),
      Uint("watch_arm_pages", ds.watch_arm_pages),
      Uint("watch_arm_changed", ds.watch_arm_changed),
      Fix1("watch_arm_us", ds.watch_arm_ns / 1000.0),
      Fix3("t_ms", NowNs() / 1e6),
      Uint("hash_pages", ds.hash_pages),
      Uint("hash_copies", ds.hash_copies),
      Uint("pso_pending", ds.pso_pending),
      Uint("pso_wait_us", ds.pso_wait_us),
      Uint("pso_live_compiled", ds.pso_live_compiled),
      Uint("pso_live_fog", ds.pso_live_fog),
      Uint("pso_live_loaded", ds.pso_live_loaded),
      Uint("pso_compile_max_us", ds.pso_compile_max_us),
      Uint("lib_save_us", ds.lib_save_us),
      Uint("lib_saving", ds.lib_saving),
      Uint("vol_read_us", ds.vol_us[0]),
      Uint("vol_early_us", ds.vol_us[1]),
      Uint("vol_resolve_us", ds.vol_us[2]),
      Uint("vol_camera_us", ds.vol_us[3]),
      Uint("vol_probe_us", ds.vol_us[4]),
      Uint("vol_consts_us", ds.vol_us[5]),
      Uint("vol_flares_us", ds.vol_us[6]),
      Uint("vol_endings_us", ds.vol_us[7]),
      Uint("held", s.frames_held),
      Uint("tex_stale", ds.textures_stale),
      Uint("coh_stale", ds.stale_pages),
      Uint("coh_late", ds.late_pages),
      Uint("coh_gpu", ds.gpu_mismatch_pages),
      Uint("coh_regs", ds.reg_mismatches),
      Fix1("tex_mb", textures_->resident_bytes() / 1048576.0),
      Uint("tex_count", textures_->texture_count()),
      Uint("tex_evicted", ts.evicted - csv_->evicted_prev),
      Fix1("tex_evict_us", (ts.evict_ns - csv_->evict_ns_prev) / 1000.0),
      Uint("views", ds.views),
      Uint("pso_generic", ds.pso_generic),
      Uint("occ_unknown", occlusion_ ? occlusion_->unknown_pairs() - csv_->occ_unknown_prev : 0),
      // rex_xam_take_frame_pad's layout.
      Hex4("pad_buttons", s.pad & 0xFFFF),
      Uint("pad_lt", uint8_t(s.pad >> 16)),
      Uint("pad_rt", uint8_t(s.pad >> 24)),
      Int("pad_lx", int8_t(s.pad >> 32)),
      Int("pad_ly", int8_t(s.pad >> 40)),
      Int("pad_rx", int8_t(s.pad >> 48)),
      Int("pad_ry", int8_t(s.pad >> 56)),
      Uint("submits", s.submits),
      Fix3("guest_begin_ms", s.guest_begin_ns / 1e6),
      Fix3("guest_swap_ms", s.guest_swap_ns / 1e6),
      Fix1("pace_wait_us", s.pace_wait_ns / 1000.0),
      Uint("present", s.present),
      Fix3("gpu_busy_ms", device_->gpu_busy_ns() / 1e6),
      Uint("render_height", upscaler() ? upscaler()->render_height() : 0),
      // Local change (18/11/2026): the command recorder.
      Uint("rec_on", s.rec_on),
      Fix1("rec_wait_us", s.rec_wait_ns / 1000.0),
      Uint("rec_drains", s.rec_drains),
      Fix1("rec_replay_us", s.rec_replay_ns / 1000.0),
      Fix1("rec_kb", s.rec_bytes / 1024.0),
      Uint("rec_forwarded", s.rec_forwarded),
  };
  AppendCsvCells(cells, header, false, line);
}

void NativeRenderer::AppendCsvProfileColumns(bool header, std::string* line) {
  for (uint32_t i = 0; i < profile::kStageCount; ++i) {
    if (header)
      *line += std::string(",st_") + profile::kStageNames[i] + "_us";
    else
      AppendCsvCell(Fix1("", double(TicksToNs(profile::g.ticks[i])) / 1000.0), false, true, line);
  }
  const DrawRenderer::Stats& ds = draw_->stats();
  const TextureCache::Stats& t = textures_->stats();
  const TextureCache::Stats& p = csv_->tex_prev;
  const CsvCell cells[] = {
      Uint("track_calls", profile::g.track_calls),
      Uint("tex_memo_miss", t.memo_misses - p.memo_misses),
      Uint("tex_created", t.created - p.created),
      Fix1("tex_create_us", (t.create_ns - p.create_ns) / 1000.0),
      Uint("tex_uploads", t.uploads - p.uploads),
      Uint("tex_deferred", t.deferred_uploads - p.deferred_uploads),
      Fix1("tex_upload_kb", (t.upload_bytes - p.upload_bytes) / 1024.0),
      Fix1("tex_upload_us", (t.upload_ns - p.upload_ns) / 1000.0),
      Fix1("tex_untile_us", (t.untile_ns - p.untile_ns) / 1000.0),
      Fix1("tex_record_us", (t.upload_record_ns - p.upload_record_ns) / 1000.0),
      Uint("tex_resolved_copies", t.resolved_copies - p.resolved_copies),
      Fix1("tex_copy_resolved_us", (t.copy_resolved_ns - p.copy_resolved_ns) / 1000.0),
      Uint("tex_resolved_aliases", t.resolved_aliases - p.resolved_aliases),
      Uint("srv_lookups", ds.srv_lookups),
      Uint("srv_created", ds.srv_created),
      Uint("samplers_created", ds.samplers_created),
      Uint("bind_hits", ds.bind_memo_hits),
      Uint("bind_misses", ds.bind_memo_misses),
  };
  AppendCsvCells(cells, header, true, line);
  for (uint32_t i = 0; i < profile::kCounterCount; ++i)
    AppendCsvCell(Uint(profile::kCounterNames[i], profile::g.counters[i]), header, true, line);
}

void NativeRenderer::AppendCsvLumaColumns(bool header, std::string* line) {
  const LumaProbe& l = present_->luma_probe();
  AppendCsvCell(Uint("luma_frame", l.frame), header, true, line);
  static constexpr const char* kRowNames[LumaProbe::kRows] = {"top", "mid", "low"};
  for (uint32_t row = 0; row < LumaProbe::kRows; ++row) {
    for (uint32_t s = 0; s < LumaProbe::kSegments; ++s) {
      if (header)
        *line += ",luma_" + std::string(kRowNames[row]) + "_" + std::to_string(s);
      else
        AppendCsvCell(Fix1("", l.luma[row][s]), false, true, line);
    }
  }
}

void NativeRenderer::WriteCsvRow(const FrameStats& s, uint64_t frame_ns) {
  Csv& c = *csv_;
  if (!c.file) return;
  c.line.clear();
  AppendCsvColumns(s, frame_ns, false, &c.line);
  c.evicted_prev = textures_->stats().evicted;
  c.evict_ns_prev = textures_->stats().evict_ns;
  c.occ_unknown_prev = occlusion_ ? occlusion_->unknown_pairs() : 0;
  if (csv_profile_) {  // local change: the header's columns, profiler on or off
    AppendCsvProfileColumns(false, &c.line);
    c.tex_prev = textures_->stats();
  }
  if (c.luma) AppendCsvLumaColumns(false, &c.line);
  c.line += '\n';
  c.file->Append(c.line);
}

void NativeRenderer::AddToStatsLog(const FrameStats& s, uint64_t frame_ns) {
  Csv& w = *csv_;
  ++w.frames;
  w.draws += s.draws;
  w.draw_ns += s.draw_ns;
  w.swap_ns += s.swap_ns;
  w.frame_ns += frame_ns;
  w.hook_ns += s.hook_ns;
  w.hook_wait_ns += s.hook_wait_ns;
  if (profile::On()) {
    for (uint32_t i = 0; i < profile::kStageCount; ++i) w.stage_ticks[i] += profile::g.ticks[i];
    w.track_calls += profile::g.track_calls;
  }
  const int32_t every = REXCVAR_GET(pgr4_d3d_stats_frames);
  if (every <= 0 || w.frames < uint64_t(every)) return;
  const double n = double(w.frames);
  REXLOG_INFO(
      "PGR4 native: frames {} | per frame: draws {:.1f}, draw CPU {:.1f} us "
      "({:.4f} us/draw), swap {:.1f} us, frame {:.2f} ms, game thread {:.1f} us "
      "(waiting {:.1f} us)",
      frame_index_, w.draws / n, w.draw_ns / 1000.0 / n,
      w.draws ? w.draw_ns / 1000.0 / double(w.draws) : 0.0, w.swap_ns / 1000.0 / n,
      w.frame_ns / 1e6 / n, w.hook_ns / 1000.0 / n, w.hook_wait_ns / 1000.0 / n);
  if (profile::On() && w.draws) {
    // ns per draw for each stage (the hook-side ones are per draw too, for comparison).
    std::string line;
    char item[64];
    for (uint32_t i = 0; i < profile::kStageCount; ++i) {
      std::snprintf(item, sizeof(item), " %s %.0f", profile::kStageNames[i],
                    double(TicksToNs(w.stage_ticks[i])) / double(w.draws));
      line += item;
    }
    REXLOG_INFO("PGR4 native profile: ns/draw{} | track calls/frame {:.0f}", line,
                double(w.track_calls) / n);
    for (uint64_t& t : w.stage_ticks) t = 0;
    w.track_calls = 0;
  }
  if (gpu_timer_) {
    gpu_timer_->Log();
    for (uint64_t hash : gpu_timer_->TakeNewTopShaders())
      REXLOG_INFO("PGR4 native GPU: shader {:016X} ucode:\n{}", hash,
                  draw_->ShaderDisassembly(hash));
  }
  w.frames = w.draws = w.draw_ns = w.swap_ns = w.frame_ns = w.hook_ns = w.hook_wait_ns = 0;
}

void NativeRenderer::ResetFrameCounters() {
  draw_->ResetStats();
  // Local change: the profiler switched live (csv_profile_), between two frames.
  if (csv_profile_)
    profile::enabled.store(REXCVAR_GET(pgr4_native_profile), std::memory_order_relaxed);
  if (csv_profile_) {
    for (uint64_t& t : profile::g.ticks) t = 0;
    profile::g.track_calls = 0;
    for (uint64_t& c : profile::g.counters) c = 0;
  }
}
}  // namespace pgr4::native

// The share of the game's own offset the photo's sub-images are drawn with (src/pgr4_hooks.cpp
// sub_824B8C30, the game's thread): see pgr4_native_photo_pixel_offset. 1, the game's, while the
// Xenos plugin draws. `scale`, `upscaled`: what it was taken from, for the shutter's probe.
float Pgr4PhotoOffsetShare(uint32_t* scale, bool* upscaled) {
  const pgr4::native::NativeRenderer* const r = pgr4::native::NativeRenderer::Live();
  *scale = r ? pgr4::native::DrawResolutionScale() : 1;
  *upscaled = r && r->upscaler_on();
  if (!r || !REXCVAR_GET(pgr4_native_photo_pixel_offset)) return 1.0f;
  return *upscaled ? 0.0f : 1.0f / float(*scale);
}

// Local change (02/12/2026, GitHub issue #41): the game's texture lock (sub_826C7D50, src/pgr4_hooks.cpp),
// before it runs: r3 the texture, r4 the level, r6 the flags.
void Pgr4NativeBeforeTextureLock(const uint8_t* base, uint32_t texture, uint32_t level,
                                 uint32_t flags) {
  if (pgr4::native::NativeRenderer* r = pgr4::native::NativeRenderer::Live())
    r->BeforeTextureLock(base, texture, level, flags);
}
