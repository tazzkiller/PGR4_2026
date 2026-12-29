// Local change (pgr4 project): the in-game settings overlay (overlay.h).
#include "overlay.h"
#include "neural_rendering.h"
#include "scene_effects.h"
#include "shader_replace.h"

#include "streamline.h"
#include "tunables.h"

#include "d3d12_device.h"
#include "log.h"

#include <imgui.h>
#include <imgui_impl_dx12.h>

#include <rex/filesystem.h>
#include <rex/cvar.h>
#include <rex/logging.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>

REXCVAR_DECLARE(bool, pgr4_native_dlss);
// Local change (20/12/2026): DLSS 5 (neural_rendering.cpp).
REXCVAR_DECLARE(bool, pgr4_native_dlss5);
REXCVAR_DECLARE(bool, pgr4_native_dlss5_before_upscale);
REXCVAR_DECLARE(bool, pgr4_native_dlss5_skin_mask);
REXCVAR_DECLARE(int32_t, pgr4_native_dlss5_resolution);
REXCVAR_DECLARE(int32_t, pgr4_native_dlss5_enlarge);
REXCVAR_DECLARE(int32_t, pgr4_native_dlss5_preset);
REXCVAR_DECLARE(int32_t, pgr4_native_dlss5_style);
REXCVAR_DECLARE(int32_t, pgr4_native_dlss5_view);
REXCVAR_DECLARE(int32_t, pgr4_native_dlss5_compare);
REXCVAR_DECLARE(double, pgr4_native_dlss5_detail);
REXCVAR_DECLARE(double, pgr4_native_dlss5_colour);
REXCVAR_DECLARE(double, pgr4_native_dlss5_guard);
REXCVAR_DECLARE(double, pgr4_native_dlss5_intensity);
REXCVAR_DECLARE(double, pgr4_native_dlss5_structure);
REXCVAR_DECLARE(double, pgr4_native_dlss5_tone);
REXCVAR_DECLARE(double, pgr4_native_dlss5_skin);
REXCVAR_DECLARE(double, pgr4_native_dlss5_motion);
REXCVAR_DECLARE(double, pgr4_native_dlss5_split);
REXCVAR_DECLARE(bool, pgr4_native_dlss5_look);
REXCVAR_DECLARE(double, pgr4_native_dlss5_look_strength);
REXCVAR_DECLARE(double, pgr4_native_dlss5_look_brighten);
REXCVAR_DECLARE(double, pgr4_native_dlss5_look_darken);
REXCVAR_DECLARE(double, pgr4_native_dlss5_look_saturation);
REXCVAR_DECLARE(double, pgr4_native_dlss5_look_hue);
REXCVAR_DECLARE(double, pgr4_native_dlss5_look_shadows);
REXCVAR_DECLARE(double, pgr4_native_dlss5_look_midtones);
REXCVAR_DECLARE(double, pgr4_native_dlss5_look_highlights);
REXCVAR_DECLARE(bool, pgr4_freeze_car);  // src/pgr4_hooks.cpp
REXCVAR_DECLARE(std::string, pgr4_native_dlss_mode);
REXCVAR_DECLARE(std::string, pgr4_native_fsr_mode);  // upscaler.cpp
REXCVAR_DECLARE(std::string, pgr4_native_dlss_preset);
REXCVAR_DECLARE(bool, pgr4_native_dlss_fg);
REXCVAR_DECLARE(int32_t, pgr4_native_dlss_fg_frames);
REXCVAR_DECLARE(bool, pgr4_native_frame_generation);
REXCVAR_DECLARE(int32_t, pgr4_native_dlss_fg_mvec_x);
REXCVAR_DECLARE(bool, pgr4_native_watch_hot);  // draw.cpp
REXCVAR_DECLARE(int32_t, pgr4_native_dlss_fg_mvec_y);
REXCVAR_DECLARE(int32_t, pgr4_native_upscaler_width);
REXCVAR_DECLARE(int32_t, pgr4_native_upscaler_height);
REXCVAR_DECLARE(bool, pgr4_native_reactive_mask);
REXCVAR_DECLARE(bool, pgr4_native_scaled_cube);
REXCVAR_DECLARE(bool, pgr4_native_shader_replace);
REXCVAR_DECLARE(bool, pgr4_native_gtao);
REXCVAR_DECLARE(bool, pgr4_native_volumetric);  // local change (20/11/2026): volumetrics.cpp
REXCVAR_DECLARE(double, pgr4_native_volumetric_strength);
REXCVAR_DECLARE(double, pgr4_native_volumetric_density);
REXCVAR_DECLARE(double, pgr4_native_volumetric_distance);
REXCVAR_DECLARE(bool, pgr4_native_volumetric_fog);
REXCVAR_DECLARE(double, pgr4_native_volumetric_fog_variation);
REXCVAR_DECLARE(double, pgr4_native_volumetric_fog_size);
REXCVAR_DECLARE(double, pgr4_native_volumetric_fog_sun);
REXCVAR_DECLARE(double, pgr4_native_volumetric_phase);
REXCVAR_DECLARE(double, pgr4_native_volumetric_fog_phase);
REXCVAR_DECLARE(double, pgr4_native_volumetric_range);
REXCVAR_DECLARE(double, pgr4_native_volumetric_mist);
REXCVAR_DECLARE(double, pgr4_native_volumetric_mist_height);
REXCVAR_DECLARE(double, pgr4_native_volumetric_mist_distance);
REXCVAR_DECLARE(double, pgr4_native_volumetric_height_scale);
REXCVAR_DECLARE(double, pgr4_native_volumetric_eye_height);
REXCVAR_DECLARE(double, pgr4_native_volumetric_thickness);
REXCVAR_DECLARE(double, pgr4_native_volumetric_wind);
REXCVAR_DECLARE(double, pgr4_native_volumetric_wind_angle);
REXCVAR_DECLARE(int32_t, pgr4_native_volumetric_steps);
REXCVAR_DECLARE(int32_t, pgr4_native_volumetric_shadow_steps);
REXCVAR_DECLARE(bool, pgr4_native_volumetric_debug);
REXCVAR_DECLARE(bool, pgr4_native_volumetric_lights);
REXCVAR_DECLARE(bool, pgr4_native_volumetric_ground);
REXCVAR_DECLARE(bool, pgr4_native_volumetric_fog_camera);
REXCVAR_DECLARE(bool, pgr4_native_volumetric_eye_from_camera);
REXCVAR_DECLARE(bool, pgr4_native_volumetric_fog_c12);
REXCVAR_DECLARE(bool, pgr4_native_volumetric_transparents);
REXCVAR_DECLARE(bool, pgr4_native_volumetric_visible_height);
REXCVAR_DECLARE(double, pgr4_native_volumetric_light_strength);
REXCVAR_DECLARE(double, pgr4_native_volumetric_light_range);
REXCVAR_DECLARE(double, pgr4_native_volumetric_light_reach);
REXCVAR_DECLARE(bool, pgr4_native_volumetric_light_over_bulb);
REXCVAR_DECLARE(bool, pgr4_native_volumetric_light_smooth);
REXCVAR_DECLARE(double, pgr4_native_volumetric_light_halo);
REXCVAR_DECLARE(double, pgr4_native_volumetric_light_halo_size);
REXCVAR_DECLARE(double, pgr4_native_volumetric_mist_detail);
REXCVAR_DECLARE(double, pgr4_native_volumetric_mist_detail_size);
REXCVAR_DECLARE(double, pgr4_native_volumetric_light_texture);
REXCVAR_DECLARE(double, pgr4_native_volumetric_light_texture_size);
REXCVAR_DECLARE(double, pgr4_native_volumetric_temporal);
REXCVAR_DECLARE(bool, pgr4_native_volumetric_light_per_pixel);
REXCVAR_DECLARE(bool, pgr4_native_volumetric_light_flare_place);
REXCVAR_DECLARE(double, pgr4_native_volumetric_light_cone);
REXCVAR_DECLARE(double, pgr4_native_volumetric_light_cone_soft);
REXCVAR_DECLARE(double, pgr4_native_volumetric_light_cone_top);
REXCVAR_DECLARE(double, pgr4_native_volumetric_light_cone_around);
REXCVAR_DECLARE(bool, pgr4_native_volumetric_light_flare_colour);
REXCVAR_DECLARE(double, pgr4_native_volumetric_light_phase);
REXCVAR_DECLARE(double, pgr4_native_volumetric_light_red);
REXCVAR_DECLARE(double, pgr4_native_volumetric_light_green);
REXCVAR_DECLARE(double, pgr4_native_volumetric_light_blue);
REXCVAR_DECLARE(int32_t, pgr4_native_volumetric_light_count);
REXCVAR_DECLARE(double, pgr4_native_volumetric_light_core);
REXCVAR_DECLARE(int32_t, pgr4_native_ao_method);
REXCVAR_DECLARE(int32_t, pgr4_native_xegtao_quality);
REXCVAR_DECLARE(int32_t, pgr4_native_xegtao_denoise);
REXCVAR_DECLARE(double, pgr4_native_xegtao_intensity);
REXCVAR_DECLARE(double, pgr4_native_xegtao_radius);
REXCVAR_DECLARE(double, pgr4_native_xegtao_radius_multiplier);
REXCVAR_DECLARE(double, pgr4_native_xegtao_falloff);
REXCVAR_DECLARE(double, pgr4_native_xegtao_sample_power);
REXCVAR_DECLARE(double, pgr4_native_xegtao_thin_compensation);
REXCVAR_DECLARE(double, pgr4_native_xegtao_final_power);
REXCVAR_DECLARE(double, pgr4_native_xegtao_mip_offset);
REXCVAR_DECLARE(bool, pgr4_native_xegtao_near_fade);  // scene_effects.cpp
REXCVAR_DECLARE(double, pgr4_native_xegtao_near_start);
REXCVAR_DECLARE(double, pgr4_native_xegtao_near_end);
REXCVAR_DECLARE(bool, pgr4_native_original_look);
REXCVAR_DECLARE(double, pgr4_native_gtao_radius);
REXCVAR_DECLARE(double, pgr4_native_gtao_intensity);
REXCVAR_DECLARE(double, pgr4_native_gtao_distance);
REXCVAR_DECLARE(bool, pgr4_native_gtao_debug);
REXCVAR_DECLARE(bool, pgr4_native_gtao_full);
REXCVAR_DECLARE(double, pgr4_native_sharpen_dlss);
REXCVAR_DECLARE(double, pgr4_native_sharpen_fsr);
REXCVAR_DECLARE(double, pgr4_native_reactive_scale);
REXCVAR_DECLARE(double, pgr4_native_reactive_max);
REXCVAR_DECLARE(bool, pgr4_native_reactive_dlss);
REXCVAR_DECLARE(bool, pgr4_native_reactive_show);
REXCVAR_DECLARE(int32_t, pgr4_native_msaa);
REXCVAR_DECLARE(int32_t, pgr4_native_anisotropy);
REXCVAR_DECLARE(int32_t, pgr4_native_resolution_scale);
REXCVAR_DECLARE(int32_t, pgr4_render_height);  // renderer.cpp: the image format (DISPLAY page)
REXCVAR_DECLARE(double, pgr4_native_tune_road_relief);
REXCVAR_DECLARE(double, pgr4_native_tune_sun_glint);
REXCVAR_DECLARE(double, pgr4_native_tune_sun_sharpness);
REXCVAR_DECLARE(double, pgr4_native_tune_rim);
REXCVAR_DECLARE(double, pgr4_native_tune_glass_reflect);
REXCVAR_DECLARE(double, pgr4_native_tune_glass_sky);
REXCVAR_DECLARE(double, pgr4_native_tune_glass_sky_from);
REXCVAR_DECLARE(double, pgr4_native_tune_drops_paint_scale);
REXCVAR_DECLARE(double, pgr4_native_tune_drops_glide_angle);
REXCVAR_DECLARE(double, pgr4_native_tune_drops_stretch);
REXCVAR_DECLARE(double, pgr4_native_tune_drops_near);
REXCVAR_DECLARE(double, pgr4_native_tune_drops_paint_strength);
REXCVAR_DECLARE(double, pgr4_native_drops_glide_rate);
REXCVAR_DECLARE(double, pgr4_native_drops_glide_idle);
REXCVAR_DECLARE(double, pgr4_native_tune_frost_paint_scale);
REXCVAR_DECLARE(double, pgr4_native_dirt_force);
REXCVAR_DECLARE(double, pgr4_native_dirt_fine);
REXCVAR_DECLARE(double, pgr4_native_tune_scratch_paint_scale);
REXCVAR_DECLARE(double, pgr4_native_tune_wave_strength);
REXCVAR_DECLARE(double, pgr4_native_tune_wave_steepness);
REXCVAR_DECLARE(double, pgr4_native_tune_wave_noise);
REXCVAR_DECLARE(double, pgr4_native_tune_wind_angle);
REXCVAR_DECLARE(double, pgr4_native_tune_wave_speed);
REXCVAR_DECLARE(double, pgr4_native_tune_wave_size);
REXCVAR_DECLARE(double, pgr4_native_tune_harbour_clarity);
REXCVAR_DECLARE(double, pgr4_native_tune_harbour_distort);
REXCVAR_DECLARE(double, pgr4_native_tune_harbour_waves);
REXCVAR_DECLARE(double, pgr4_native_tune_highlights);
REXCVAR_DECLARE(double, pgr4_native_tune_bloom);
REXCVAR_DECLARE(double, pgr4_native_tune_flare);
REXCVAR_DECLARE(double, pgr4_native_tune_flare_halo);
REXCVAR_DECLARE(double, pgr4_native_tune_water_reflect);
REXCVAR_DECLARE(double, pgr4_native_tune_water_sun_waves);  // shader_replace.cpp
REXCVAR_DECLARE(double, pgr4_native_tune_water_haze);
REXCVAR_DECLARE(double, pgr4_native_tune_road_reflect);
REXCVAR_DECLARE(double, pgr4_native_tune_road_blur);
REXCVAR_DECLARE(double, pgr4_native_tune_road_fresnel);
REXCVAR_DECLARE(double, pgr4_native_tune_road_grain);
REXCVAR_DECLARE(double, pgr4_native_tune_road_puddles);
REXCVAR_DECLARE(double, pgr4_native_tune_road_sheen);
REXCVAR_DECLARE(double, pgr4_native_tune_road_reflect_light);
REXCVAR_DECLARE(double, pgr4_native_tune_road_blur_light);
REXCVAR_DECLARE(double, pgr4_native_tune_road_fresnel_light);
REXCVAR_DECLARE(double, pgr4_native_tune_road_grain_light);
REXCVAR_DECLARE(double, pgr4_native_tune_road_puddles_light);
REXCVAR_DECLARE(double, pgr4_native_tune_road_sheen_light);
REXCVAR_DECLARE(double, pgr4_native_upscaler_lod_offset);
REXCVAR_DECLARE(double, pgr4_native_msaa_texture_soften);  // draw.cpp
REXCVAR_DECLARE(double, pgr4_camera_shake_scale);  // src/pgr4_hooks.cpp
REXCVAR_DECLARE(double, pgr4_crowd_3d_radius);     // src/pgr4_hooks.cpp
REXCVAR_DECLARE(bool, pgr4_crowd_all_3d);          // src/pgr4_hooks.cpp (the GRAPHICS page)
REXCVAR_DECLARE(int32_t, pgr4_native_car_flare);   // shader_replace.cpp (the GRAPHICS page)
REXCVAR_DECLARE(bool, pgr4_car_shadow_fix);         // src/pgr4_hooks.cpp
REXCVAR_DECLARE(bool, pgr4_native_alpha_to_coverage);  // draw.cpp
REXCVAR_DECLARE(double, pgr4_native_coplanar_bias);     // draw.cpp

REXCVAR_DECLARE(bool, pgr4_native_enhanced_reflections);  // shader_replace.cpp
REXCVAR_DECLARE(int32_t, pgr4_native_details);  // tunables.cpp
REXCVAR_DECLARE(bool, pgr4_native_decal_light_off);       // shader_replace.cpp

namespace pgr4::native {
// Defined in textures.cpp, inside this namespace.
REXCVAR_DECLARE(bool, pgr4_native_texture_hd);
REXCVAR_DECLARE(bool, pgr4_native_texture_hd_reload);

namespace {

Overlay* g_overlay = nullptr;  // the hooked window's

uint64_t NowTicks() {
  LARGE_INTEGER t;
  QueryPerformanceCounter(&t);
  return uint64_t(t.QuadPart);
}
double TickSeconds() {
  static const double s = [] {
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    return 1.0 / double(f.QuadPart);
  }();
  return s;
}

// A combo over `values` (shown as `labels`) for the string `value`; true when changed.
bool StringCombo(const char* label, std::string& value, const char* const* values,
                 const char* const* labels, int count) {
  int current = 0;
  for (int i = 0; i < count; ++i)
    if (value == values[i]) current = i;
  if (!ImGui::Combo(label, &current, labels, count)) return false;
  value = values[current];
  return true;
}
// The same over integers.
bool IntCombo(const char* label, int32_t& value, const int* values, const char* const* labels,
              int count) {
  int current = 0;
  for (int i = 0; i < count; ++i)
    if (value == values[i]) current = i;
  if (!ImGui::Combo(label, &current, labels, count)) return false;
  value = values[current];
  return true;
}

}  // namespace

// The renderer's settings (the overlay's and the game's Graphics page's, pgr4_menu.cpp) into
// pgr4.toml beside the executable and the project's copy, other lines and comments kept.
// Returns what was written where.
std::string SaveRendererSettings(bool upscaler_on) {
  const auto quoted = [](const std::string& v) { return "\"" + v + "\""; };
  const std::pair<const char*, std::string> values[] = {
      {"pgr4_native_upscaler", upscaler_on ? "true" : "false"},
      {"pgr4_native_dlss", REXCVAR_GET(pgr4_native_dlss) ? "true" : "false"},
      {"pgr4_native_dlss_mode", quoted(REXCVAR_GET(pgr4_native_dlss_mode))},
      {"pgr4_native_fsr_mode", quoted(REXCVAR_GET(pgr4_native_fsr_mode))},
      {"pgr4_native_dlss_preset", quoted(REXCVAR_GET(pgr4_native_dlss_preset))},
      // Local change (20/12/2026): DLSS 5 (neural_rendering.cpp), not its comparisons.
      {"pgr4_native_dlss5", REXCVAR_GET(pgr4_native_dlss5) ? "true" : "false"},
      {"pgr4_native_dlss5_before_upscale",
       REXCVAR_GET(pgr4_native_dlss5_before_upscale) ? "true" : "false"},
      {"pgr4_native_dlss5_skin_mask", REXCVAR_GET(pgr4_native_dlss5_skin_mask) ? "true" : "false"},
      {"pgr4_native_dlss5_resolution",
       rex::cvar::GetFlagByName("pgr4_native_dlss5_resolution")},
      {"pgr4_native_dlss5_enlarge",
       rex::cvar::GetFlagByName("pgr4_native_dlss5_enlarge")},
      {"pgr4_native_dlss5_preset",
       rex::cvar::GetFlagByName("pgr4_native_dlss5_preset")},
      {"pgr4_native_dlss5_style",
       rex::cvar::GetFlagByName("pgr4_native_dlss5_style")},
      {"pgr4_native_dlss5_detail",
       rex::cvar::GetFlagByName("pgr4_native_dlss5_detail")},
      {"pgr4_native_dlss5_colour",
       rex::cvar::GetFlagByName("pgr4_native_dlss5_colour")},
      {"pgr4_native_dlss5_guard",
       rex::cvar::GetFlagByName("pgr4_native_dlss5_guard")},
      {"pgr4_native_dlss5_intensity",
       rex::cvar::GetFlagByName("pgr4_native_dlss5_intensity")},
      {"pgr4_native_dlss5_structure",
       rex::cvar::GetFlagByName("pgr4_native_dlss5_structure")},
      {"pgr4_native_dlss5_tone",
       rex::cvar::GetFlagByName("pgr4_native_dlss5_tone")},
      {"pgr4_native_dlss5_skin",
       rex::cvar::GetFlagByName("pgr4_native_dlss5_skin")},
      {"pgr4_native_dlss5_motion",
       rex::cvar::GetFlagByName("pgr4_native_dlss5_motion")},
      {"pgr4_native_dlss5_look", REXCVAR_GET(pgr4_native_dlss5_look) ? "true" : "false"},
      {"pgr4_native_dlss5_look_strength",
       rex::cvar::GetFlagByName("pgr4_native_dlss5_look_strength")},
      {"pgr4_native_dlss5_look_brighten",
       rex::cvar::GetFlagByName("pgr4_native_dlss5_look_brighten")},
      {"pgr4_native_dlss5_look_darken",
       rex::cvar::GetFlagByName("pgr4_native_dlss5_look_darken")},
      {"pgr4_native_dlss5_look_saturation",
       rex::cvar::GetFlagByName("pgr4_native_dlss5_look_saturation")},
      {"pgr4_native_dlss5_look_hue",
       rex::cvar::GetFlagByName("pgr4_native_dlss5_look_hue")},
      {"pgr4_native_dlss5_look_shadows",
       rex::cvar::GetFlagByName("pgr4_native_dlss5_look_shadows")},
      {"pgr4_native_dlss5_look_midtones",
       rex::cvar::GetFlagByName("pgr4_native_dlss5_look_midtones")},
      {"pgr4_native_dlss5_look_highlights",
       rex::cvar::GetFlagByName("pgr4_native_dlss5_look_highlights")},
      {"pgr4_native_dlss_fg", REXCVAR_GET(pgr4_native_dlss_fg) ? "true" : "false"},
      {"pgr4_native_dlss_fg_frames", rex::cvar::GetFlagByName("pgr4_native_dlss_fg_frames")},
      {"pgr4_native_frame_generation", REXCVAR_GET(pgr4_native_frame_generation) ? "true" : "false"},
      {"pgr4_native_dlss_fg_mvec_x", std::to_string(REXCVAR_GET(pgr4_native_dlss_fg_mvec_x))},
      {"pgr4_native_dlss_fg_mvec_y", std::to_string(REXCVAR_GET(pgr4_native_dlss_fg_mvec_y))},
      {"pgr4_native_upscaler_width", std::to_string(REXCVAR_GET(pgr4_native_upscaler_width))},
      {"pgr4_native_upscaler_height", std::to_string(REXCVAR_GET(pgr4_native_upscaler_height))},
      {"pgr4_native_resolution_scale", std::to_string(REXCVAR_GET(pgr4_native_resolution_scale))},
      {"pgr4_render_height", std::to_string(REXCVAR_GET(pgr4_render_height))},
      // Local change (25/11/2026): DISPLAY's split screen (src/pgr4_hooks.cpp, by its name).
      {"pgr4_split_side_by_side",
       [] {
         const std::string v = rex::cvar::GetFlagByName("pgr4_split_side_by_side");
         return std::string(v == "true" || v == "1" ? "true" : "false");
       }()},
      // The SDK's (d3d12_presenter.cpp), the DISPLAY page's VSYNC row: set there by its name, it
      // was applied but never saved, back to the file's value at the next start.
      {"d3d12_present_vsync",
       [] {
         const std::string v = rex::cvar::GetFlagByName("d3d12_present_vsync");
         return std::string(v == "true" || v == "1" ? "true" : "false");
       }()},
      {"pgr4_native_msaa", std::to_string(REXCVAR_GET(pgr4_native_msaa))},
      {"pgr4_native_anisotropy", std::to_string(REXCVAR_GET(pgr4_native_anisotropy))},
      {"pgr4_native_gtao", REXCVAR_GET(pgr4_native_gtao) ? "true" : "false"},
      {"pgr4_native_volumetric", REXCVAR_GET(pgr4_native_volumetric) ? "true" : "false"},
      {"pgr4_native_volumetric_strength", rex::cvar::GetFlagByName("pgr4_native_volumetric_strength")},
      {"pgr4_native_volumetric_density", rex::cvar::GetFlagByName("pgr4_native_volumetric_density")},
      {"pgr4_native_volumetric_distance", rex::cvar::GetFlagByName("pgr4_native_volumetric_distance")},
      {"pgr4_native_volumetric_fog", REXCVAR_GET(pgr4_native_volumetric_fog) ? "true" : "false"},
      {"pgr4_native_volumetric_fog_variation", rex::cvar::GetFlagByName("pgr4_native_volumetric_fog_variation")},
      {"pgr4_native_volumetric_fog_size", rex::cvar::GetFlagByName("pgr4_native_volumetric_fog_size")},
      {"pgr4_native_volumetric_fog_sun", rex::cvar::GetFlagByName("pgr4_native_volumetric_fog_sun")},
      {"pgr4_native_volumetric_phase", rex::cvar::GetFlagByName("pgr4_native_volumetric_phase")},
      {"pgr4_native_volumetric_fog_phase", rex::cvar::GetFlagByName("pgr4_native_volumetric_fog_phase")},
      {"pgr4_native_volumetric_range", rex::cvar::GetFlagByName("pgr4_native_volumetric_range")},
      {"pgr4_native_volumetric_mist", rex::cvar::GetFlagByName("pgr4_native_volumetric_mist")},
      {"pgr4_native_volumetric_mist_height", rex::cvar::GetFlagByName("pgr4_native_volumetric_mist_height")},
      {"pgr4_native_volumetric_mist_distance", rex::cvar::GetFlagByName("pgr4_native_volumetric_mist_distance")},
      {"pgr4_native_volumetric_height_scale", rex::cvar::GetFlagByName("pgr4_native_volumetric_height_scale")},
      {"pgr4_native_volumetric_eye_height", rex::cvar::GetFlagByName("pgr4_native_volumetric_eye_height")},
      {"pgr4_native_volumetric_thickness", rex::cvar::GetFlagByName("pgr4_native_volumetric_thickness")},
      {"pgr4_native_volumetric_wind", rex::cvar::GetFlagByName("pgr4_native_volumetric_wind")},
      {"pgr4_native_volumetric_wind_angle", rex::cvar::GetFlagByName("pgr4_native_volumetric_wind_angle")},
      {"pgr4_native_volumetric_steps", rex::cvar::GetFlagByName("pgr4_native_volumetric_steps")},
      {"pgr4_native_volumetric_shadow_steps", rex::cvar::GetFlagByName("pgr4_native_volumetric_shadow_steps")},
      {"pgr4_native_volumetric_lights", rex::cvar::GetFlagByName("pgr4_native_volumetric_lights")},
      {"pgr4_native_volumetric_light_strength", rex::cvar::GetFlagByName("pgr4_native_volumetric_light_strength")},
      {"pgr4_native_volumetric_light_range", rex::cvar::GetFlagByName("pgr4_native_volumetric_light_range")},
      {"pgr4_native_volumetric_light_reach", rex::cvar::GetFlagByName("pgr4_native_volumetric_light_reach")},
      {"pgr4_native_volumetric_light_over_bulb", rex::cvar::GetFlagByName("pgr4_native_volumetric_light_over_bulb")},
      {"pgr4_native_volumetric_light_smooth", rex::cvar::GetFlagByName("pgr4_native_volumetric_light_smooth")},
      {"pgr4_native_volumetric_light_halo", rex::cvar::GetFlagByName("pgr4_native_volumetric_light_halo")},
      {"pgr4_native_volumetric_light_halo_size", rex::cvar::GetFlagByName("pgr4_native_volumetric_light_halo_size")},
      {"pgr4_native_volumetric_mist_detail", rex::cvar::GetFlagByName("pgr4_native_volumetric_mist_detail")},
      {"pgr4_native_volumetric_mist_detail_size", rex::cvar::GetFlagByName("pgr4_native_volumetric_mist_detail_size")},
      {"pgr4_native_volumetric_light_texture", rex::cvar::GetFlagByName("pgr4_native_volumetric_light_texture")},
      {"pgr4_native_volumetric_light_texture_size", rex::cvar::GetFlagByName("pgr4_native_volumetric_light_texture_size")},
      {"pgr4_native_volumetric_temporal", rex::cvar::GetFlagByName("pgr4_native_volumetric_temporal")},
      {"pgr4_native_volumetric_light_per_pixel", rex::cvar::GetFlagByName("pgr4_native_volumetric_light_per_pixel")},
      {"pgr4_native_volumetric_light_flare_place", rex::cvar::GetFlagByName("pgr4_native_volumetric_light_flare_place")},
      {"pgr4_native_volumetric_light_cone", rex::cvar::GetFlagByName("pgr4_native_volumetric_light_cone")},
      {"pgr4_native_volumetric_light_cone_soft", rex::cvar::GetFlagByName("pgr4_native_volumetric_light_cone_soft")},
      {"pgr4_native_volumetric_light_cone_top", rex::cvar::GetFlagByName("pgr4_native_volumetric_light_cone_top")},
      {"pgr4_native_volumetric_light_cone_around", rex::cvar::GetFlagByName("pgr4_native_volumetric_light_cone_around")},
      {"pgr4_native_volumetric_light_flare_colour", rex::cvar::GetFlagByName("pgr4_native_volumetric_light_flare_colour")},
      {"pgr4_native_volumetric_light_count", rex::cvar::GetFlagByName("pgr4_native_volumetric_light_count")},
      {"pgr4_native_volumetric_light_core", rex::cvar::GetFlagByName("pgr4_native_volumetric_light_core")},
      {"pgr4_native_volumetric_light_phase", rex::cvar::GetFlagByName("pgr4_native_volumetric_light_phase")},
      {"pgr4_native_volumetric_light_red", rex::cvar::GetFlagByName("pgr4_native_volumetric_light_red")},
      {"pgr4_native_volumetric_light_green", rex::cvar::GetFlagByName("pgr4_native_volumetric_light_green")},
      {"pgr4_native_volumetric_light_blue", rex::cvar::GetFlagByName("pgr4_native_volumetric_light_blue")},
      {"pgr4_native_volumetric_ground", rex::cvar::GetFlagByName("pgr4_native_volumetric_ground")},
      {"pgr4_native_ao_method", std::to_string(REXCVAR_GET(pgr4_native_ao_method))},
      {"pgr4_native_xegtao_quality", std::to_string(REXCVAR_GET(pgr4_native_xegtao_quality))},
      {"pgr4_native_xegtao_denoise", std::to_string(REXCVAR_GET(pgr4_native_xegtao_denoise))},
      {"pgr4_native_xegtao_intensity", rex::cvar::GetFlagByName("pgr4_native_xegtao_intensity")},
      {"pgr4_native_xegtao_radius", rex::cvar::GetFlagByName("pgr4_native_xegtao_radius")},
      {"pgr4_native_xegtao_radius_multiplier",
       rex::cvar::GetFlagByName("pgr4_native_xegtao_radius_multiplier")},
      {"pgr4_native_xegtao_falloff", rex::cvar::GetFlagByName("pgr4_native_xegtao_falloff")},
      {"pgr4_native_xegtao_sample_power", rex::cvar::GetFlagByName("pgr4_native_xegtao_sample_power")},
      {"pgr4_native_xegtao_thin_compensation",
       rex::cvar::GetFlagByName("pgr4_native_xegtao_thin_compensation")},
      {"pgr4_native_xegtao_final_power", rex::cvar::GetFlagByName("pgr4_native_xegtao_final_power")},
      {"pgr4_native_xegtao_mip_offset", rex::cvar::GetFlagByName("pgr4_native_xegtao_mip_offset")},
      {"pgr4_native_xegtao_near_fade", REXCVAR_GET(pgr4_native_xegtao_near_fade) ? "true" : "false"},
      {"pgr4_native_xegtao_near_start", rex::cvar::GetFlagByName("pgr4_native_xegtao_near_start")},
      {"pgr4_native_xegtao_near_end", rex::cvar::GetFlagByName("pgr4_native_xegtao_near_end")},
      {"pgr4_native_xegtao_clear", quoted(rex::cvar::GetFlagByName("pgr4_native_xegtao_clear"))},
      {"pgr4_native_xegtao_overcast", quoted(rex::cvar::GetFlagByName("pgr4_native_xegtao_overcast"))},
      {"pgr4_native_xegtao_fog", quoted(rex::cvar::GetFlagByName("pgr4_native_xegtao_fog"))},
      {"pgr4_native_xegtao_rain", quoted(rex::cvar::GetFlagByName("pgr4_native_xegtao_rain"))},
      {"pgr4_native_xegtao_snow", quoted(rex::cvar::GetFlagByName("pgr4_native_xegtao_snow"))},
      {"pgr4_native_xegtao_icy", quoted(rex::cvar::GetFlagByName("pgr4_native_xegtao_icy"))},
      {"pgr4_native_xegtao_heavy_snow",
       quoted(rex::cvar::GetFlagByName("pgr4_native_xegtao_heavy_snow"))},
      {"pgr4_native_gtao_radius", rex::cvar::GetFlagByName("pgr4_native_gtao_radius")},
      {"pgr4_native_gtao_intensity", rex::cvar::GetFlagByName("pgr4_native_gtao_intensity")},
      {"pgr4_native_gtao_distance", rex::cvar::GetFlagByName("pgr4_native_gtao_distance")},
      {"pgr4_native_gtao_full", REXCVAR_GET(pgr4_native_gtao_full) ? "true" : "false"},
      {"pgr4_native_sharpen_dlss", rex::cvar::GetFlagByName("pgr4_native_sharpen_dlss")},
      {"pgr4_native_sharpen_fsr", rex::cvar::GetFlagByName("pgr4_native_sharpen_fsr")},
      // Local addition (11/12/2026, branch xe): the menu's INTEL XESS and its own rows (xess.h).
      {"pgr4_native_xess",
       [] {
         const std::string v = rex::cvar::GetFlagByName("pgr4_native_xess");
         return std::string(v == "true" || v == "1" ? "true" : "false");
       }()},
      {"pgr4_native_xess_mode", quoted(rex::cvar::GetFlagByName("pgr4_native_xess_mode"))},
      {"pgr4_native_xess_fg",
       [] {
         const std::string v = rex::cvar::GetFlagByName("pgr4_native_xess_fg");
         return std::string(v == "true" || v == "1" ? "true" : "false");
       }()},
      // Local addition (13/12/2026): the menu's XeSS-FG multipliers (Intel GPUs).
      {"pgr4_native_xess_fg_frames", rex::cvar::GetFlagByName("pgr4_native_xess_fg_frames")},
      {"pgr4_native_sharpen_xess", rex::cvar::GetFlagByName("pgr4_native_sharpen_xess")},
      {"pgr4_native_reactive_mask", REXCVAR_GET(pgr4_native_reactive_mask) ? "true" : "false"},
      {"pgr4_native_reactive_dlss", REXCVAR_GET(pgr4_native_reactive_dlss) ? "true" : "false"},
      {"pgr4_native_reactive_scale", rex::cvar::GetFlagByName("pgr4_native_reactive_scale")},
      {"pgr4_native_reactive_max", rex::cvar::GetFlagByName("pgr4_native_reactive_max")},
      {"pgr4_crowd_3d_radius", rex::cvar::GetFlagByName("pgr4_crowd_3d_radius")},
      {"pgr4_crowd_all_3d", REXCVAR_GET(pgr4_crowd_all_3d) ? "true" : "false"},
      {"pgr4_native_car_flare", std::to_string(REXCVAR_GET(pgr4_native_car_flare))},
      {"pgr4_car_shadow_fix", REXCVAR_GET(pgr4_car_shadow_fix) ? "true" : "false"},
      {"pgr4_native_alpha_to_coverage",
       REXCVAR_GET(pgr4_native_alpha_to_coverage) ? "true" : "false"},
      {"pgr4_native_msaa_texture_soften",
       rex::cvar::GetFlagByName("pgr4_native_msaa_texture_soften")},
      {"pgr4_native_upscaler_lod_offset",
       rex::cvar::GetFlagByName("pgr4_native_upscaler_lod_offset")},
      {"pgr4_native_texture_hd", REXCVAR_GET(pgr4_native_texture_hd) ? "true" : "false"},
      {"pgr4_native_decal_light_off",
       REXCVAR_GET(pgr4_native_decal_light_off) ? "true" : "false"},
      {"pgr4_native_details", std::to_string(REXCVAR_GET(pgr4_native_details))},
      {"pgr4_native_enhanced_reflections",
       REXCVAR_GET(pgr4_native_enhanced_reflections) ? "true" : "false"},
      {"pgr4_native_tune_road_relief", rex::cvar::GetFlagByName("pgr4_native_tune_road_relief")},
      {"pgr4_native_tune_sun_glint", rex::cvar::GetFlagByName("pgr4_native_tune_sun_glint")},
      {"pgr4_native_tune_sun_sharpness",
       rex::cvar::GetFlagByName("pgr4_native_tune_sun_sharpness")},
      {"pgr4_native_tune_rim", rex::cvar::GetFlagByName("pgr4_native_tune_rim")},
      {"pgr4_native_tune_flare", rex::cvar::GetFlagByName("pgr4_native_tune_flare")},
      {"pgr4_native_tune_flare_halo", rex::cvar::GetFlagByName("pgr4_native_tune_flare_halo")},
      {"pgr4_native_tune_flare_car", rex::cvar::GetFlagByName("pgr4_native_tune_flare_car")},
      {"pgr4_native_tune_flare_car_halo", rex::cvar::GetFlagByName("pgr4_native_tune_flare_car_halo")},
      {"pgr4_native_tune_flare_car_no_fog",
       rex::cvar::GetFlagByName("pgr4_native_tune_flare_car_no_fog")},
      {"pgr4_native_tune_flare_car_dlss5",
       rex::cvar::GetFlagByName("pgr4_native_tune_flare_car_dlss5")},
      {"pgr4_native_tune_flare_car_dlss5_no_fog",
       rex::cvar::GetFlagByName("pgr4_native_tune_flare_car_dlss5_no_fog")},
      {"pgr4_native_tune_glass_reflect",
       rex::cvar::GetFlagByName("pgr4_native_tune_glass_reflect")},
      {"pgr4_native_tune_glass_sky", rex::cvar::GetFlagByName("pgr4_native_tune_glass_sky")},
      {"pgr4_native_tune_glass_sky_from",
       rex::cvar::GetFlagByName("pgr4_native_tune_glass_sky_from")},
      {"pgr4_native_tune_drops_paint_scale",
       rex::cvar::GetFlagByName("pgr4_native_tune_drops_paint_scale")},
      {"pgr4_native_tune_drops_glide_angle",
       rex::cvar::GetFlagByName("pgr4_native_tune_drops_glide_angle")},
      {"pgr4_native_tune_drops_stretch",
       rex::cvar::GetFlagByName("pgr4_native_tune_drops_stretch")},
      {"pgr4_native_tune_drops_near", rex::cvar::GetFlagByName("pgr4_native_tune_drops_near")},
      {"pgr4_native_tune_drops_paint_strength",
       rex::cvar::GetFlagByName("pgr4_native_tune_drops_paint_strength")},
      {"pgr4_native_drops_glide_rate", rex::cvar::GetFlagByName("pgr4_native_drops_glide_rate")},
      {"pgr4_native_drops_glide_idle", rex::cvar::GetFlagByName("pgr4_native_drops_glide_idle")},
      {"pgr4_native_tune_frost_paint_scale",
       rex::cvar::GetFlagByName("pgr4_native_tune_frost_paint_scale")},
      {"pgr4_native_tune_scratch_paint_scale",
       rex::cvar::GetFlagByName("pgr4_native_tune_scratch_paint_scale")},
      {"pgr4_native_tune_wave_strength", rex::cvar::GetFlagByName("pgr4_native_tune_wave_strength")},
      {"pgr4_native_tune_wave_steepness",
       rex::cvar::GetFlagByName("pgr4_native_tune_wave_steepness")},
      {"pgr4_native_tune_wave_noise", rex::cvar::GetFlagByName("pgr4_native_tune_wave_noise")},
      {"pgr4_native_tune_wind_angle", rex::cvar::GetFlagByName("pgr4_native_tune_wind_angle")},
      {"pgr4_native_tune_wave_speed", rex::cvar::GetFlagByName("pgr4_native_tune_wave_speed")},
      {"pgr4_native_tune_wave_size", rex::cvar::GetFlagByName("pgr4_native_tune_wave_size")},
      {"pgr4_native_tune_harbour_clarity",
       rex::cvar::GetFlagByName("pgr4_native_tune_harbour_clarity")},
      {"pgr4_native_tune_harbour_distort",
       rex::cvar::GetFlagByName("pgr4_native_tune_harbour_distort")},
      {"pgr4_native_tune_harbour_waves",
       rex::cvar::GetFlagByName("pgr4_native_tune_harbour_waves")},
      {"pgr4_native_tune_highlights", rex::cvar::GetFlagByName("pgr4_native_tune_highlights")},
      {"pgr4_native_tune_water_reflect", rex::cvar::GetFlagByName("pgr4_native_tune_water_reflect")},
      {"pgr4_native_tune_water_sun_waves",
       rex::cvar::GetFlagByName("pgr4_native_tune_water_sun_waves")},
      {"pgr4_native_tune_water_haze", rex::cvar::GetFlagByName("pgr4_native_tune_water_haze")},
      {"pgr4_native_tune_water_clear", quoted(rex::cvar::GetFlagByName("pgr4_native_tune_water_clear"))},
      {"pgr4_native_tune_water_overcast",
       quoted(rex::cvar::GetFlagByName("pgr4_native_tune_water_overcast"))},
      {"pgr4_native_tune_water_fog", quoted(rex::cvar::GetFlagByName("pgr4_native_tune_water_fog"))},
      {"pgr4_native_tune_water_rain", quoted(rex::cvar::GetFlagByName("pgr4_native_tune_water_rain"))},
      {"pgr4_native_tune_water_light_rain",
       quoted(rex::cvar::GetFlagByName("pgr4_native_tune_water_light_rain"))},
      {"pgr4_native_tune_water_snow", quoted(rex::cvar::GetFlagByName("pgr4_native_tune_water_snow"))},
      {"pgr4_native_tune_water_icy", quoted(rex::cvar::GetFlagByName("pgr4_native_tune_water_icy"))},
      {"pgr4_native_tune_water_heavy_snow",
       quoted(rex::cvar::GetFlagByName("pgr4_native_tune_water_heavy_snow"))},
      {"pgr4_native_tune_road_reflect", rex::cvar::GetFlagByName("pgr4_native_tune_road_reflect")},
      {"pgr4_native_tune_road_blur", rex::cvar::GetFlagByName("pgr4_native_tune_road_blur")},
      {"pgr4_native_tune_road_fresnel", rex::cvar::GetFlagByName("pgr4_native_tune_road_fresnel")},
      {"pgr4_native_tune_road_grain", rex::cvar::GetFlagByName("pgr4_native_tune_road_grain")},
      {"pgr4_native_tune_road_puddles", rex::cvar::GetFlagByName("pgr4_native_tune_road_puddles")},
      {"pgr4_native_tune_road_sheen", rex::cvar::GetFlagByName("pgr4_native_tune_road_sheen")},
      {"pgr4_native_tune_road_reflect_light",
       rex::cvar::GetFlagByName("pgr4_native_tune_road_reflect_light")},
      {"pgr4_native_tune_road_blur_light",
       rex::cvar::GetFlagByName("pgr4_native_tune_road_blur_light")},
      {"pgr4_native_tune_road_fresnel_light",
       rex::cvar::GetFlagByName("pgr4_native_tune_road_fresnel_light")},
      {"pgr4_native_tune_road_grain_light",
       rex::cvar::GetFlagByName("pgr4_native_tune_road_grain_light")},
      {"pgr4_native_tune_road_puddles_light",
       rex::cvar::GetFlagByName("pgr4_native_tune_road_puddles_light")},
      {"pgr4_native_tune_road_sheen_light",
       rex::cvar::GetFlagByName("pgr4_native_tune_road_sheen_light")},
      // The window mode (the game's PC DISPLAY page), the SDK's own cvars.
      {"fullscreen", rex::cvar::GetFlagByName("fullscreen")},
      {"fullscreen_exclusive", rex::cvar::GetFlagByName("fullscreen_exclusive")},
      {"fullscreen_resolution", quoted(rex::cvar::GetFlagByName("fullscreen_resolution"))},
      // PC DISPLAY's motion blur and frame rate limit.
      {"pgr4_disable_motion_blur", rex::cvar::GetFlagByName("pgr4_disable_motion_blur")},
      {"pgr4_native_present_interval", rex::cvar::GetFlagByName("pgr4_native_present_interval")},
      {"pgr4_native_brightness", rex::cvar::GetFlagByName("pgr4_native_brightness")},
      {"pgr4_native_fps_limit", rex::cvar::GetFlagByName("pgr4_native_fps_limit")},
  };
  wchar_t exe[MAX_PATH] = {};
  GetModuleFileNameW(nullptr, exe, MAX_PATH);
  // Local change (03/12/2026, issue 40): pgr4.toml beside the executable only (the project's copy
  // was tested too, without an error code: a player's D: with an error stopped the game).
  const std::vector<std::filesystem::path> paths = {std::filesystem::path(exe).parent_path() /
                                                    "pgr4.toml"};
  std::string status;
  for (const std::filesystem::path& path : paths) {
    std::vector<std::string> file;
    {
      std::ifstream in(path);
      for (std::string line; std::getline(in, line);) file.push_back(line);
    }
    for (const auto& [key, value] : values) {
      const std::string k = key;
      bool found = false;
      for (std::string& line : file) {
        const size_t start = line.find_first_not_of(" \t");
        if (start == std::string::npos || line.compare(start, k.size(), k) != 0) continue;
        const size_t eq = line.find_first_not_of(" \t", start + k.size());
        if (eq == std::string::npos || line[eq] != '=') continue;
        line = k + " = " + value;
        found = true;
      }
      if (!found) file.push_back(k + " = " + value);
    }
    std::ofstream out(path, std::ios::trunc);
    for (const std::string& line : file) out << line << '\n';
    status += std::string(status.empty() ? "" : "\n") +
                    (out ? "Enregistre : " : "Echec de l'ecriture de ") + rex::path_text(path);
  }
  return status;
}

Overlay::~Overlay() { Shutdown(); }

bool Overlay::Initialize(DXGI_FORMAT format) {
  ImGuiContext* const previous = ImGui::GetCurrentContext();
  context_ = ImGui::CreateContext();
  ImGui::SetCurrentContext(context_);
  ImGuiIO& io = ImGui::GetIO();
  io.IniFilename = nullptr;
  io.LogFilename = nullptr;
  io.MouseDrawCursor = true;  // the game window may hide the system's
  ImGui::StyleColorsDark();
  ImGuiStyle& style = ImGui::GetStyle();
  const float scale = std::max(1.0f, float(device_.height()) / 900.0f);
  style.ScaleAllSizes(scale);
  style.FontScaleMain = scale;
  style.WindowRounding = 6.0f;
  style.Colors[ImGuiCol_WindowBg].w = 0.92f;

  ID3D12Device* device = device_.device();
  D3D12_DESCRIPTOR_HEAP_DESC hd = {};
  hd.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
  hd.NumDescriptors = 64;
  hd.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
  bool ok = !Failed(device->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&srv_heap_)),
                    "CreateDescriptorHeap(overlay)");
  if (ok) {
    srv_stride_ = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    srv_used_.assign(hd.NumDescriptors, false);
    ImGui_ImplDX12_InitInfo ii;
    ii.Device = device;
    ii.CommandQueue = device_.command_queue();
    ii.NumFramesInFlight = int(D3D12Device::kFramesInFlight) + 1;
    ii.RTVFormat = format;
    ii.DSVFormat = DXGI_FORMAT_UNKNOWN;
    ii.UserData = this;
    ii.SrvDescriptorHeap = srv_heap_.Get();
    ii.SrvDescriptorAllocFn = [](ImGui_ImplDX12_InitInfo* info, D3D12_CPU_DESCRIPTOR_HANDLE* cpu,
                                 D3D12_GPU_DESCRIPTOR_HANDLE* gpu) {
      auto* self = static_cast<Overlay*>(info->UserData);
      const auto it = std::find(self->srv_used_.begin(), self->srv_used_.end(), false);
      const size_t i = it == self->srv_used_.end() ? 0 : size_t(it - self->srv_used_.begin());
      self->srv_used_[i] = true;
      *cpu = self->srv_heap_->GetCPUDescriptorHandleForHeapStart();
      *gpu = self->srv_heap_->GetGPUDescriptorHandleForHeapStart();
      cpu->ptr += i * self->srv_stride_;
      gpu->ptr += i * self->srv_stride_;
    };
    ii.SrvDescriptorFreeFn = [](ImGui_ImplDX12_InitInfo* info, D3D12_CPU_DESCRIPTOR_HANDLE cpu,
                                D3D12_GPU_DESCRIPTOR_HANDLE) {
      auto* self = static_cast<Overlay*>(info->UserData);
      const size_t i = size_t(cpu.ptr - self->srv_heap_->GetCPUDescriptorHandleForHeapStart().ptr) /
                       self->srv_stride_;
      if (i < self->srv_used_.size()) self->srv_used_[i] = false;
    };
    ok = ImGui_ImplDX12_Init(&ii);
    if (!ok) REXLOG_ERROR("PGR4 native overlay: ImGui's DX12 backend failed");
  }
  ImGui::SetCurrentContext(previous);
  if (!ok) {
    ImGui::DestroyContext(context_);
    context_ = nullptr;
    return false;
  }
  format_ = format;
  initialized_ = true;
  Hook(device_.window());
  REXLOG_INFO("PGR4 native overlay: ready (ImGui {})", IMGUI_VERSION);
  return true;
}

void Overlay::Shutdown() {
  Unhook();
  if (!context_) return;
  device_.WaitIdle();
  ImGuiContext* const previous = ImGui::GetCurrentContext();
  ImGui::SetCurrentContext(context_);
  if (initialized_) ImGui_ImplDX12_Shutdown();
  ImGui::DestroyContext(context_);
  ImGui::SetCurrentContext(previous == context_ ? nullptr : previous);
  context_ = nullptr;
  initialized_ = false;
  srv_heap_.Reset();
}

void Overlay::Hook(HWND hwnd) {
  if (!hwnd || hwnd_) return;
  g_overlay = this;
  hwnd_ = hwnd;
  previous_proc_ = reinterpret_cast<WNDPROC>(
      SetWindowLongPtrW(hwnd, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(&Overlay::WndProc)));
  if (!previous_proc_) {
    REXLOG_WARN("PGR4 native overlay: the window's messages are out of reach; no mouse");
    hwnd_ = nullptr;
    g_overlay = nullptr;
  }
}

void Overlay::Unhook() {
  if (!hwnd_) return;
  // Only if nothing hooked the window after it.
  if (GetWindowLongPtrW(hwnd_, GWLP_WNDPROC) == reinterpret_cast<LONG_PTR>(&Overlay::WndProc))
    SetWindowLongPtrW(hwnd_, GWLP_WNDPROC, reinterpret_cast<LONG_PTR>(previous_proc_));
  hwnd_ = nullptr;
  g_overlay = nullptr;
}

LRESULT CALLBACK Overlay::WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
  Overlay* const self = g_overlay;
  if (!self) return DefWindowProcW(hwnd, msg, wp, lp);
  if (self->capturing_.load(std::memory_order_relaxed)) {
    switch (msg) {
      case WM_MOUSEMOVE:
      case WM_LBUTTONDOWN:
      case WM_LBUTTONUP:
      case WM_LBUTTONDBLCLK:
      case WM_RBUTTONDOWN:
      case WM_RBUTTONUP:
      case WM_RBUTTONDBLCLK:
      case WM_MBUTTONDOWN:
      case WM_MBUTTONUP:
      case WM_MOUSEWHEEL: {
        std::lock_guard lock(self->events_mutex_);
        self->events_.push_back({msg, wp, lp});
        return 0;
      }
      case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT) {
          SetCursor(nullptr);  // ImGui draws its own
          return TRUE;
        }
        break;
      default:
        break;
    }
  }
  return CallWindowProcW(self->previous_proc_, hwnd, msg, wp, lp);
}

void Overlay::FeedInput() {
  std::vector<Event> events;
  {
    std::lock_guard lock(events_mutex_);
    events.swap(events_);
  }
  ImGuiIO& io = ImGui::GetIO();
  // Client pixels to back buffer pixels.
  RECT client = {};
  float sx = 1.0f, sy = 1.0f;
  if (hwnd_ && GetClientRect(hwnd_, &client) && client.right > 0 && client.bottom > 0) {
    sx = io.DisplaySize.x / float(client.right);
    sy = io.DisplaySize.y / float(client.bottom);
  }
  for (const Event& e : events) {
    switch (e.msg) {
      case WM_MOUSEMOVE:
        io.AddMousePosEvent(float(short(LOWORD(e.lp))) * sx, float(short(HIWORD(e.lp))) * sy);
        break;
      case WM_LBUTTONDOWN:
      case WM_LBUTTONDBLCLK:
        io.AddMouseButtonEvent(0, true);
        break;
      case WM_LBUTTONUP:
        io.AddMouseButtonEvent(0, false);
        break;
      case WM_RBUTTONDOWN:
      case WM_RBUTTONDBLCLK:
        io.AddMouseButtonEvent(1, true);
        break;
      case WM_RBUTTONUP:
        io.AddMouseButtonEvent(1, false);
        break;
      case WM_MBUTTONDOWN:
        io.AddMouseButtonEvent(2, true);
        break;
      case WM_MBUTTONUP:
        io.AddMouseButtonEvent(2, false);
        break;
      case WM_MOUSEWHEEL:
        io.AddMouseWheelEvent(0.0f, float(GET_WHEEL_DELTA_WPARAM(e.wp)) / float(WHEEL_DELTA));
        break;
      default:
        break;
    }
  }
}

Overlay::Actions Overlay::Draw(ID3D12GraphicsCommandList* list, ID3D12Resource* target,
                               D3D12_CPU_DESCRIPTOR_HANDLE rtv, DXGI_FORMAT format,
                               const Info& info) {
  // The frame rate, over half a second.
  const uint64_t now = NowTicks();
  if (!rate_start_) rate_start_ = now;
  ++rate_frames_;
  const double elapsed = double(now - rate_start_) * TickSeconds();
  if (elapsed >= 0.5) {
    fps_ = float(rate_frames_ / elapsed);
    frame_ms_ = float(elapsed * 1000.0 / rate_frames_);
    rate_start_ = now;
    rate_frames_ = 0;
  }

  if (toggle_requested_.exchange(false)) visible_ = !visible_;
  drew_ = false;
  if (visible_ && !initialized_ && !failed_ && !Initialize(format)) failed_ = true;
  if (initialized_ && format != format_) {  // the swapchain went HDR or back
    Shutdown();
    if (!Initialize(format)) failed_ = true;
  }
  capturing_.store(visible_ && initialized_, std::memory_order_relaxed);
  if (!visible_ || !initialized_) return {};
  drew_ = true;

  ImGuiContext* const previous = ImGui::GetCurrentContext();
  ImGui::SetCurrentContext(context_);
  ImGuiIO& io = ImGui::GetIO();
  const D3D12_RESOURCE_DESC desc = target->GetDesc();
  io.DisplaySize = ImVec2(float(desc.Width), float(desc.Height));
  io.DeltaTime = frame_ms_ > 0.0f ? frame_ms_ / 1000.0f : 1.0f / 60.0f;
  FeedInput();
  ImGui_ImplDX12_NewFrame();
  ImGui::NewFrame();
  const Actions actions = Build(info);
  ImGui::Render();

  D3D12_RESOURCE_BARRIER b = {};
  b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
  b.Transition.pResource = target;
  b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
  b.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
  b.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
  list->ResourceBarrier(1, &b);
  list->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
  ID3D12DescriptorHeap* heaps[] = {srv_heap_.Get()};
  list->SetDescriptorHeaps(1, heaps);
  ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), list);
  std::swap(b.Transition.StateBefore, b.Transition.StateAfter);
  list->ResourceBarrier(1, &b);
  ImGui::SetCurrentContext(previous);
  return actions;
}

Overlay::Actions Overlay::Build(const Info& info) {
  Actions actions;
  if (resolution_scale_ == 0) {  // the restart-only settings as launched
    resolution_scale_ = int(info.resolution_scale);
    msaa_ = REXCVAR_GET(pgr4_native_msaa);
    anisotropy_ = REXCVAR_GET(pgr4_native_anisotropy);
  }
  ImGui::SetNextWindowPos(ImVec2(24.0f, 120.0f), ImGuiCond_FirstUseEver);
  // Local change (pgr4 project): a fixed size to begin with, the screen's height at most (it had
  // grown past it), its contents scrolled; resizable, kept within the screen.
  const ImVec2 screen = ImGui::GetIO().DisplaySize;
  ImGui::SetNextWindowSize(ImVec2(560.0f, std::min(720.0f, screen.y - 160.0f)),
                           ImGuiCond_FirstUseEver);
  ImGui::SetNextWindowSizeConstraints(ImVec2(360.0f, 200.0f),
                                      ImVec2(screen.x - 24.0f, screen.y - 24.0f));
  ImGui::Begin("PGR4 - reglages en direct (F2)", nullptr);
  // Local change (pgr4 project): two tabs, the renderer's settings and the tests (textures and
  // shaders tuned hot).
  const bool tabs = ImGui::BeginTabBar("pgr4_tabs");
  if (tabs && ImGui::BeginTabItem("Rendu")) {

  // Local change (pgr4 project): the game as it was, without this project's changes, to compare
  // (pgr4_native_original_look: each change checks it, the other settings kept as they are).
  {
    bool original = REXCVAR_GET(pgr4_native_original_look);
    if (ImGui::Checkbox("Jeu d'origine (sans nos modifs)", &original))
      REXCVAR_SET(pgr4_native_original_look, original);
    ImGui::TextDisabled("Coupe nos shaders, textures HD, reflets HD, GTAO, ciel et eau");
  }

  ImGui::SeparatorText("Performances");
  ImGui::Text("Jeu : %.1f images/s (%.2f ms)", fps_, frame_ms_);
  const bool fg_on = info.fg_available && REXCVAR_GET(pgr4_native_dlss_fg) && info.upscaler_on &&
                     info.dlss;
  if (fg_on)
    ImGui::Text("Affichees : ~%.0f images/s avec DLSS-G x%u", fps_ * float(streamline::GeneratedFrames() + 1),
                streamline::GeneratedFrames() + 1);
  if (info.upscaler_on)
    ImGui::Text("Rendu %ux%u -> sortie %ux%u", info.render_width, info.render_height,
                info.output_width, info.output_height);
  else
    ImGui::Text("Rendu %ux%u (MSAA, sans upscaler)", info.output_width, info.output_height);
  ImGui::Text("Ecran %ux%u, resolution scale %u", info.backbuffer_width, info.backbuffer_height,
              info.resolution_scale);

  // Local change (pgr4 project): the game's shaders or ours (shaders\*.ps.hlsl,
  // shader_replace.h), with the cars' surroundings cube at the game's size or at the resolution
  // scale (TextureCache::CopyScaledCube), to compare them live.
  {
    static const char* const kLooks[] = {"Original", "Original + reflets HD", "Nos shaders",
                                         "Nos shaders + reflets HD"};
    int look = (REXCVAR_GET(pgr4_native_shader_replace) ? 2 : 0) +
               (REXCVAR_GET(pgr4_native_scaled_cube) ? 1 : 0);
    if (ImGui::Combo("Rendu des voitures", &look, kLooks, 4)) {
      REXCVAR_SET(pgr4_native_shader_replace, look >= 2);
      REXCVAR_SET(pgr4_native_scaled_cube, (look & 1) != 0);
    }
  }

  // Local change (21/11/2026): the volumetric fog's settings in their own tab ("Volumetrique").
  ImGui::SeparatorText("Brouillard volumetrique");
  {
    bool volumetric = REXCVAR_GET(pgr4_native_volumetric);
    if (ImGui::Checkbox("Brouillard volumetrique et lumieres", &volumetric))
      REXCVAR_SET(pgr4_native_volumetric, volumetric);
    ImGui::TextDisabled("Tous ses reglages : onglet Volumetrique");
  }

  // Local change (pgr4 project): the ambient occlusion over the scene (scene_effects.h).
  ImGui::SeparatorText("Occlusion ambiante (GTAO)");
  {
    bool gtao = REXCVAR_GET(pgr4_native_gtao);
    if (ImGui::Checkbox("GTAO", &gtao)) REXCVAR_SET(pgr4_native_gtao, gtao);
    if (gtao) {
      float radius = float(REXCVAR_GET(pgr4_native_gtao_radius));
      if (ImGui::SliderFloat("Rayon notre GTAO (m)", &radius, 0.1f, 5.0f, "%.2f"))
        REXCVAR_SET(pgr4_native_gtao_radius, double(radius));
      float intensity = float(REXCVAR_GET(pgr4_native_gtao_intensity));
      if (ImGui::SliderFloat("Intensite notre GTAO", &intensity, 0.0f, 4.0f, "%.2f"))
        REXCVAR_SET(pgr4_native_gtao_intensity, double(intensity));
      float distance = float(REXCVAR_GET(pgr4_native_gtao_distance));
      if (ImGui::SliderFloat("Distance (m, les deux)", &distance, 10.0f, 2000.0f, "%.0f"))
        REXCVAR_SET(pgr4_native_gtao_distance, double(distance));
      // Local change (16/11/2026): the method, automatic by default (MSAA: ours; an upscaler:
      // Intel's XeGTAO), forced for comparisons. Both settings shown.
      int method = REXCVAR_GET(pgr4_native_ao_method);
      static const char* const kMethods[] = {"Auto (XeGTAO)",
                                             "Toujours notre GTAO", "Toujours XeGTAO"};
      if (ImGui::Combo("Methode", &method, kMethods, 3)) REXCVAR_SET(pgr4_native_ao_method, method);
      ImGui::SeparatorText("XeGTAO (Intel)");
      {
        int quality = REXCVAR_GET(pgr4_native_xegtao_quality);
        static const char* const kXeQuality[] = {"Basse (1x2)", "Moyenne (2x2)", "Haute (3x3)",
                                                 "Ultra (9x3)"};
        if (ImGui::Combo("Qualite XeGTAO", &quality, kXeQuality, 4))
          REXCVAR_SET(pgr4_native_xegtao_quality, quality);
        int denoise = REXCVAR_GET(pgr4_native_xegtao_denoise) + 1;
        static const char* const kXeDenoise[] = {"Auto (1 avec upscaler, sinon 2)", "Aucun",
                                                 "Net (1)", "Moyen (2)", "Doux (3)"};
        if (ImGui::Combo("Debruitage XeGTAO", &denoise, kXeDenoise, 5))
          REXCVAR_SET(pgr4_native_xegtao_denoise, denoise - 1);
        // Local change (16/11/2026): the general tuning, or the race's weather's own
        // (SceneEffects::XeTuningFor), which the sliders then edit.
        using Effects = pgr4::native::SceneEffects;
        static const char* const kWeathers[Effects::kXeWeathers] = {
            "degage", "couvert", "brouillard", "pluie", "neige", "verglas", "forte neige"};
        const int weather = Effects::XeWeather();
        bool own = weather >= 0 && Effects::XeHasOwn(weather);
        if (weather < 0) {
          ImGui::TextUnformatted("Meteo : hors course (reglages generaux)");
        } else {
          ImGui::Text("Meteo de la course : %s", kWeathers[weather]);
          if (ImGui::Checkbox("Reglages propres a cette meteo", &own)) {
            if (own) {
              const Effects::XeTuning t = Effects::XeTuningFor(weather);
              Effects::XeSetOwn(weather, &t);
            } else {
              Effects::XeSetOwn(weather, nullptr);
            }
          }
        }
        Effects::XeTuning t = own ? Effects::XeTuningFor(weather) : Effects::XeGeneralTuning();
        bool changed = false;
        changed |= ImGui::SliderFloat(own ? "Rayon XeGTAO (m), cette meteo" : "Rayon XeGTAO (m)",
                                      &t.radius, 0.1f, 5.0f, "%.2f");
        changed |= ImGui::SliderFloat(own ? "Intensite XeGTAO, cette meteo" : "Intensite XeGTAO",
                                      &t.intensity, 0.0f, 4.0f, "%.2f");
        // XeGTAO's own tuning, as its GTAOImGuiSettings (Intel's ranges and defaults).
        if (ImGui::TreeNode("Reglages fins XeGTAO (Intel)")) {
          struct Tune {
            const char* label;
            float Effects::XeTuning::*field;
            float lo, hi, def;
            const char* help;
          };
          static const Tune kTunes[] = {
              {"Multiplicateur de rayon", &Effects::XeTuning::radius_multiplier, 0.3f, 3.0f,
               1.457f, "Multiplie le rayon (reglage automatique Intel)"},
              {"Attenuation (falloff)", &Effects::XeTuning::falloff, 0.0f, 1.0f, 0.615f,
               "Part du rayon sur laquelle les echantillons lointains s'effacent"},
              {"Repartition des echantillons", &Effects::XeTuning::sample_power, 1.0f, 3.0f, 2.0f,
               "1 : reguliere ; plus : les petits creux plutot que les grandes surfaces"},
              {"Compensation objets fins", &Effects::XeTuning::thin_compensation, 0.0f, 0.7f, 0.0f,
               "Moins d'assombrissement par les poteaux, grillages, feuillages"},
              {"Puissance finale", &Effects::XeTuning::final_power, 0.5f, 5.0f, 2.2f,
               "La courbe de force de XeGTAO, avant l'intensite"},
              {"Decalage de mip de profondeur", &Effects::XeTuning::mip_offset, 2.0f, 6.0f, 3.3f,
               "Plus bas : plus fin, plus stable sur les objets fins, plus lent"},
          };
          for (const Tune& k : kTunes) {
            changed |= ImGui::SliderFloat(k.label, &(t.*k.field), k.lo, k.hi, "%.3f");
            if (ImGui::IsItemHovered()) ImGui::SetTooltip("%s (Intel : %.3f)", k.help, k.def);
          }
          if (ImGui::Button("Valeurs d'Intel")) {
            for (const Tune& k : kTunes) t.*k.field = k.def;
            changed = true;
          }
          ImGui::SameLine();
          // The game's defaults (scene_effects.cpp: Tazz's tuning of 16/11/2026), radius and
          // intensity included; in fog, its own (intensity 0.2, falloff 1).
          if (ImGui::Button("Valeurs du jeu")) {
            t = {5.0f, 0.5f, 1.457f, 0.619f, 1.5f, 0.6f, 2.2f, 3.3f};
            if (own && weather == 2) t.intensity = 0.2f, t.falloff = 1.0f;
            changed = true;
          }
          ImGui::TreePop();
        }
        if (changed) {
          if (own)
            Effects::XeSetOwn(weather, &t);
          else
            Effects::XeSetGeneral(t);
        }
        // Local change (17/11/2026): the near fade (the cockpit view), off by default.
        bool near_fade = REXCVAR_GET(pgr4_native_xegtao_near_fade);
        if (ImGui::Checkbox("Fondu de pres (habitacle)", &near_fade))
          REXCVAR_SET(pgr4_native_xegtao_near_fade, near_fade);
        if (ImGui::IsItemHovered())
          ImGui::SetTooltip("Pas d'occlusion avant le debut, toute l'occlusion a partir de la fin "
                            "(distance a l'oeil)");
        if (near_fade) {
          float near_start = float(REXCVAR_GET(pgr4_native_xegtao_near_start));
          if (ImGui::SliderFloat("Debut du fondu (m)", &near_start, 0.0f, 5.0f, "%.2f"))
            REXCVAR_SET(pgr4_native_xegtao_near_start, double(near_start));
          float near_end = float(REXCVAR_GET(pgr4_native_xegtao_near_end));
          if (ImGui::SliderFloat("Fin du fondu (m)", &near_end, 0.0f, 10.0f, "%.2f"))
            REXCVAR_SET(pgr4_native_xegtao_near_end, double(near_end));
        }
      }
      ImGui::SeparatorText("Notre GTAO");
      {
        bool full = REXCVAR_GET(pgr4_native_gtao_full);
        if (ImGui::Checkbox("Pleine resolution (plus stable, plus cher)", &full))
          REXCVAR_SET(pgr4_native_gtao_full, full);
      }
      bool debug = REXCVAR_GET(pgr4_native_gtao_debug);
      if (ImGui::Checkbox("Voir l'occlusion seule", &debug)) REXCVAR_SET(pgr4_native_gtao_debug, debug);
    }
  }

  // Local change (18/11/2026, Tazz): one anti-aliasing chosen, MSAA, DLSS (where Streamline is up)
  // or FSR, as the game's GRAPHICS page; under it the settings of that one only.
  ImGui::SeparatorText("Anticrenelage");
  const int kind_now = !info.upscaler_on ? 0 : info.dlss ? 1 : 2;
  {
    int kind = !info.upscaler_on                                      ? 0
               : info.dlss_available && REXCVAR_GET(pgr4_native_dlss) ? 1
                                                                      : 2;
    const int before = kind;
    ImGui::RadioButton("MSAA", &kind, 0);
    if (info.dlss_available) {
      ImGui::SameLine();
      ImGui::RadioButton("DLSS", &kind, 1);
    }
    ImGui::SameLine();
    ImGui::RadioButton("FSR", &kind, 2);
    if (kind != before) {
      if (kind == 0) {
        if (info.upscaler_on) actions.switch_upscaler = true;
      } else {
        REXCVAR_SET(pgr4_native_dlss, kind == 1);
        if (info.upscaler_on)
          actions.recreate_upscaler = true;
        else
          actions.switch_upscaler = true;
      }
    }
    if (!info.dlss_available) ImGui::TextDisabled("DLSS indisponible (Streamline non charge)");
    static const char* const kKinds[] = {"MSAA", "DLSS", "FSR"};
    ImGui::Text("En cours : %s (F7 : MSAA / upscaler)", kKinds[kind_now]);
  }
  const int kind = !info.upscaler_on                                      ? 0
                   : info.dlss_available && REXCVAR_GET(pgr4_native_dlss) ? 1
                                                                          : 2;
  if (kind == 0) {
    static const int kMsaa[] = {1, 2, 4, 8};
    static const char* const kMsaaLabels[] = {"1x", "2x (jeu)", "4x", "8x"};
    if (IntCombo("Echantillons MSAA", msaa_, kMsaa, kMsaaLabels, 4)) {
      REXCVAR_SET(pgr4_native_msaa, msaa_);
      actions.apply_msaa = true;
    }
  }
  if (kind >= 1) {
    // The quality mode of the upscaler chosen, each its own (local change, 17/11/2026).
    const bool dlss_chosen = kind == 1;
    std::string mode =
        dlss_chosen ? REXCVAR_GET(pgr4_native_dlss_mode) : REXCVAR_GET(pgr4_native_fsr_mode);
    static const char* const kModes[] = {"auto",     "dlaa",        "quality",
                                         "balanced", "performance", "ultra_performance"};
    static const char* const kModeLabels[] = {
        "Auto (taille de rendu ci-dessous)", "Natif (100 %)",     "Qualite (67 %)",
        "Equilibre (58 %)",                  "Performance (50 %)", "Ultra performance (33 %)"};
    if (StringCombo(dlss_chosen ? "Mode DLSS" : "Mode FSR", mode, kModes, kModeLabels, 6)) {
      if (dlss_chosen)
        REXCVAR_SET(pgr4_native_dlss_mode, mode);
      else
        REXCVAR_SET(pgr4_native_fsr_mode, mode);
      actions.recreate_upscaler = true;
    }
    if (dlss_chosen) {
      std::string preset = REXCVAR_GET(pgr4_native_dlss_preset);
      static const char* const kPresets[] = {"E", "default", "J", "K", "L", "M"};
      static const char* const kPresetLabels[] = {"E (CNN, route nette)", "Defaut NVIDIA (K en DLAA)",
                                                  "J", "K (transformer)", "L (ultra perf.)",
                                                  "M (performance)"};
      if (StringCombo("Preset DLSS", preset, kPresets, kPresetLabels, 6))
        REXCVAR_SET(pgr4_native_dlss_preset, preset);
    }
    // The sharpening after it (Upscaler::Sharpen), its own.
    float sharpen = float(dlss_chosen ? REXCVAR_GET(pgr4_native_sharpen_dlss)
                                      : REXCVAR_GET(pgr4_native_sharpen_fsr));
    if (ImGui::SliderFloat(dlss_chosen ? "Nettete DLSS (CAS)" : "Nettete FSR (CAS)", &sharpen, 0.0f,
                           1.0f, "%.2f")) {
      if (dlss_chosen)
        REXCVAR_SET(pgr4_native_sharpen_dlss, double(sharpen));
      else
        REXCVAR_SET(pgr4_native_sharpen_fsr, double(sharpen));
    }
    if (mode == "auto" || mode.empty()) {
      if (!upscaler_width_) {
        upscaler_width_ = REXCVAR_GET(pgr4_native_upscaler_width);
        upscaler_height_ = REXCVAR_GET(pgr4_native_upscaler_height);
      }
      const int max_w = int(info.output_width), max_h = int(info.output_height);
      ImGui::SliderInt("Largeur de rendu", &upscaler_width_, 320, std::max(320, max_w));
      const bool w_done = ImGui::IsItemDeactivatedAfterEdit();
      ImGui::SliderInt("Hauteur de rendu", &upscaler_height_, 180, std::max(180, max_h));
      if (w_done || ImGui::IsItemDeactivatedAfterEdit()) {
        REXCVAR_SET(pgr4_native_upscaler_width, upscaler_width_);
        REXCVAR_SET(pgr4_native_upscaler_height, upscaler_height_);
        actions.recreate_upscaler = true;
      }
    }
  }
  if (kind >= 1) {
    // Local change (pgr4 project): the reactive mask of the transparents (Upscaler::SnapshotOpaque),
    // for DLSS and FSR: it keeps the transparents (rain, smoke, glass) out of the history.
    bool reactive = REXCVAR_GET(pgr4_native_reactive_mask);
    if (ImGui::Checkbox("Masque des transparents (pluie, fumee, vitres)", &reactive))
      REXCVAR_SET(pgr4_native_reactive_mask, reactive);
    if (reactive) {
      if (kind == 1) {
        bool dlss_mask = REXCVAR_GET(pgr4_native_reactive_dlss);
        if (ImGui::Checkbox("Aussi avec DLSS", &dlss_mask))
          REXCVAR_SET(pgr4_native_reactive_dlss, dlss_mask);
      }
      float scale = float(REXCVAR_GET(pgr4_native_reactive_scale));
      if (ImGui::SliderFloat("Force du masque", &scale, 0.25f, 8.0f, "%.2f"))
        REXCVAR_SET(pgr4_native_reactive_scale, double(scale));
      float most = float(REXCVAR_GET(pgr4_native_reactive_max));
      if (ImGui::SliderFloat("Masque maximum", &most, 0.05f, 1.0f, "%.2f"))
        REXCVAR_SET(pgr4_native_reactive_max, double(most));
      bool show = REXCVAR_GET(pgr4_native_reactive_show);
      if (ImGui::Checkbox("Voir le masque (rouge)", &show))
        REXCVAR_SET(pgr4_native_reactive_show, show);
      // The mask's settings back to their defaults (upscaler.cpp's).
      if (ImGui::Button("Masque : valeurs par defaut")) {
        REXCVAR_SET(pgr4_native_reactive_dlss, true);
        REXCVAR_SET(pgr4_native_reactive_scale, 2.0);
        REXCVAR_SET(pgr4_native_reactive_max, 0.8);
        REXCVAR_SET(pgr4_native_reactive_show, false);
      }
    }
  }

  if (kind == 1) {
    ImGui::SeparatorText("DLSS Frame Generation");
    if (!info.fg_available) {
      ImGui::TextDisabled("Indisponible : pgr4_native_dlss_fg = true au lancement");
    } else {
      bool fg = REXCVAR_GET(pgr4_native_dlss_fg);
      if (ImGui::Checkbox("DLSS-G actif", &fg)) REXCVAR_SET(pgr4_native_dlss_fg, fg);
      // Local change: Multi Frame Generation's multiplier (an RTX 50's, or an RTX 40 unlocked,
      // mfg_unlock.h).
      if (const uint32_t max = std::min(5u, streamline::MaxGeneratedFrames()); max > 1) {
        static const int kFrames[] = {1, 2, 3, 4, 5};
        static const char* const kFrameLabels[] = {"x2", "x3", "x4", "x5", "x6"};
        int32_t frames = int32_t(streamline::GeneratedFrames());
        if (IntCombo("Multiplicateur", frames, kFrames, kFrameLabels, int(max)))
          REXCVAR_SET(pgr4_native_dlss_fg_frames, frames);
      }
      // No 0: saved in the toml, it left frame generation with no motion at all (heavy ghosting;
      // seen in another project, 14/11/2026).
      static const int kFactors[] = {1, -1};
      static const char* const kFactorLabels[] = {"1", "-1 (PGR4)"};
      int32_t fx = REXCVAR_GET(pgr4_native_dlss_fg_mvec_x),
              fy = REXCVAR_GET(pgr4_native_dlss_fg_mvec_y);
      if (IntCombo("Vecteurs X", fx, kFactors, kFactorLabels, 2))
        REXCVAR_SET(pgr4_native_dlss_fg_mvec_x, fx);
      if (IntCombo("Vecteurs Y", fy, kFactors, kFactorLabels, 2))
        REXCVAR_SET(pgr4_native_dlss_fg_mvec_y, fy);
    }
  }

  ImGui::SeparatorText("Rendu");
  // Trial (14/11/2026): the bikes' riders drew another frame's pose now and then; unchecked, the pages the game
  // rewrites again and again are watched like the others, every write a fault, as the Xenos plugin does.
  {
    bool xenos = !REXCVAR_GET(pgr4_native_watch_hot);
    if (ImGui::Checkbox("Methode Xenos pour les pages rapides (pilotes des motos)", &xenos))
      REXCVAR_SET(pgr4_native_watch_hot, !xenos);
  }
  // The draw resolution scale by the definition it renders the game's 720p at.
  static const int kScales[] = {1, 2, 3, 4};
  static const char* const kScaleLabels[] = {"720p", "1440p", "2160p (4K)", "2880p (5K)"};
  if (IntCombo("Definition", resolution_scale_, kScales, kScaleLabels, 4) &&
      resolution_scale_ != int(info.resolution_scale)) {
    REXCVAR_SET(pgr4_native_resolution_scale, resolution_scale_);
    actions.rebuild_pipeline = true;
  }
  static const int kAniso[] = {1, 2, 4, 8, 16};
  static const char* const kAnisoLabels[] = {"Jeu", "2x", "4x", "8x", "16x"};
  if (IntCombo("Anisotropie", anisotropy_, kAniso, kAnisoLabels, 5)) {
    REXCVAR_SET(pgr4_native_anisotropy, anisotropy_);
    actions.apply_anisotropy = true;
  }
  ImGui::TextDisabled("Scale : pipeline refait (pause d'un instant). Anisotropie : samplers seuls");

    ImGui::EndTabItem();
  }
  // Local addition (20/12/2026, Tazz: « ajoute dans l'overlay un onglet dlss5 »): DLSS 5's Neural
  // Rendering (neural_rendering.h), every setting the model has and how its answer is put over the
  // image.
  if (tabs && ImGui::BeginTabItem("DLSS 5")) {
    const NeuralRendering::Status& st = NeuralRendering::status();
    const bool dlss_now = info.upscaler_on && info.dlss;
    if (!NeuralRendering::Available()) {
      ImGui::TextWrapped("%s", NeuralRendering::RightGpu()
                                   ? "Indisponible : nvngx_dlssnr.dll (et nvngx.dll_pgr4.dll) doivent "
                                     "etre a cote de pgr4.exe au lancement."
                                   : "Indisponible : il faut une GeForce RTX 40 ou 50.");
    } else {
      bool on = REXCVAR_GET(pgr4_native_dlss5);
      if (ImGui::Checkbox("DLSS 5 (rendu neuronal)", &on)) REXCVAR_SET(pgr4_native_dlss5, on);
      if (!dlss_now) {
        ImGui::TextDisabled("Il faut DLSS comme upscaler.");
      } else if (st.failed) {
        ImGui::TextWrapped("Arrete : %s", st.text.c_str());
        if (ImGui::Button("Reessayer")) NeuralRendering::Retry();
      } else if (st.running) {
        ImGui::Text("En marche %s : image %ux%u, modele %ux%u, %u Mo",
                    st.before ? "avant upscale" : "apres upscale", st.width, st.height, st.work_width,
                    st.work_height, st.memory_mb);
        if (NeuralRendering::Alone())
          ImGui::TextDisabled(NeuralRendering::SharpeningOut()
                                  ? "GTAO et nettete coupes pendant ce temps (reglages gardes)."
                                  : "GTAO coupe pendant ce temps (reglage garde).");
      } else if (on) {
        ImGui::TextDisabled("En attente d'une scene 3D.");
      }
      const auto slider = [](const char* label, float value, float least, float most,
                             const char* format, const char* help) {
        const bool changed = ImGui::SliderFloat(label, &value, least, most, format);
        ImGui::SetItemTooltip("%s", help);
        return std::pair<bool, double>(changed, double(value));
      };
      ImGui::SeparatorText("Cout");
      bool before5 = REXCVAR_GET(pgr4_native_dlss5_before_upscale);
      if (ImGui::Checkbox("Avant upscale (sur l'image de rendu)", &before5))
        REXCVAR_SET(pgr4_native_dlss5_before_upscale, before5);
      ImGui::SetItemTooltip(
          "Moins cher quand DLSS agrandit l'image. Ce que le jeu dessine apres sa scene n'y est pas.");
      int resolution = REXCVAR_GET(pgr4_native_dlss5_resolution);
      if (ImGui::SliderInt("Resolution du modele", &resolution, 25, 100, "%d %%"))
        REXCVAR_SET(pgr4_native_dlss5_resolution, std::clamp(resolution, 25, 100));
      ImGui::SetItemTooltip("Plus bas : plus rapide, moins precis. 100 %% : toute l'image.");
      static const int kEnlarge[] = {1, 0};
      static const char* const kEnlargeLabels[] = {"Garde la nettete de l'image",
                                                   "Image du modele agrandie"};
      int32_t enlarge = REXCVAR_GET(pgr4_native_dlss5_enlarge);
      if (IntCombo("En dessous de 100 %", enlarge, kEnlarge, kEnlargeLabels, 2))
        REXCVAR_SET(pgr4_native_dlss5_enlarge, enlarge);
      ImGui::SeparatorText("Modele (refait une demi-seconde apres le changement)");
      static const int kNumbers[] = {0, 1, 2, 3};
      static const char* const kPresetNames[] = {"Defaut (leger)", "1 (complet)", "2", "3"};
      static const char* const kStyleNames[] = {"Defaut", "Naturel", "Cinema"};
      int32_t preset5 = REXCVAR_GET(pgr4_native_dlss5_preset),
              style5 = REXCVAR_GET(pgr4_native_dlss5_style);
      if (IntCombo("Preset", preset5, kNumbers, kPresetNames, 4))
        REXCVAR_SET(pgr4_native_dlss5_preset, preset5);
      if (IntCombo("Style", style5, kNumbers, kStyleNames, 3))
        REXCVAR_SET(pgr4_native_dlss5_style, style5);
      if (auto [c, v] = slider("Intensite", float(REXCVAR_GET(pgr4_native_dlss5_intensity)), 0.0f,
                               2.0f, "%.2f", "La force generale du modele.");
          c)
        REXCVAR_SET(pgr4_native_dlss5_intensity, v);
      if (auto [c, v] = slider("Details fins", float(REXCVAR_GET(pgr4_native_dlss5_structure)), 0.0f,
                               2.0f, "%.2f", "La force des details et des matieres.");
          c)
        REXCVAR_SET(pgr4_native_dlss5_structure, v);
      if (auto [c, v] = slider("Lumieres et ombres", float(REXCVAR_GET(pgr4_native_dlss5_tone)), 0.0f,
                               2.0f, "%.2f", "La force des changements de lumiere.");
          c)
        REXCVAR_SET(pgr4_native_dlss5_tone, v);
      if (auto [c, v] = slider("Details de la peau", float(REXCVAR_GET(pgr4_native_dlss5_skin)), -1.0f,
                               2.0f, "%.2f", "-1 : comme les details fins.");
          c)
        REXCVAR_SET(pgr4_native_dlss5_skin, v);
      bool skin_mask = REXCVAR_GET(pgr4_native_dlss5_skin_mask);
      if (ImGui::Checkbox("Trouve la peau tout seul", &skin_mask))
        REXCVAR_SET(pgr4_native_dlss5_skin_mask, skin_mask);
      ImGui::SeparatorText("Melange avec l'image du jeu (immediat)");
      if (auto [c, v] = slider("Force du detail", float(REXCVAR_GET(pgr4_native_dlss5_detail)), 0.0f,
                               2.0f, "%.2f", "0 : l'image du jeu. 1 : celle du modele.");
          c)
        REXCVAR_SET(pgr4_native_dlss5_detail, v);
      if (auto [c, v] = slider("Force de la couleur", float(REXCVAR_GET(pgr4_native_dlss5_colour)),
                               0.0f, 1.0f, "%.2f", "0 : garde les couleurs du jeu.");
          c)
        REXCVAR_SET(pgr4_native_dlss5_colour, v);
      if (auto [c, v] = slider("Limite des ecarts", float(REXCVAR_GET(pgr4_native_dlss5_guard)), 1.0f,
                               8.0f, "%.1fx", "Un pixel n'est jamais eclairci ou assombri de plus.");
          c)
        REXCVAR_SET(pgr4_native_dlss5_guard, v);
      if (auto [c, v] = slider("Vecteurs de mouvement", float(REXCVAR_GET(pgr4_native_dlss5_motion)),
                               0.0f, 2.0f, "%.2fx", "1 : comme DLSS. A bouger si l'image bave.");
          c)
        REXCVAR_SET(pgr4_native_dlss5_motion, v);
      // Local addition (21/12/2026, Tazz: « Oui, ajoute-les »): RenoDX's own settings.
      ImGui::SeparatorText("Doser ce que DLSS 5 a change (immediat)");
      bool look5 = REXCVAR_GET(pgr4_native_dlss5_look);
      if (ImGui::Checkbox("Utiliser ces reglages", &look5))
        REXCVAR_SET(pgr4_native_dlss5_look, look5);
      ImGui::SetItemTooltip("Decoche, ou tout a 1 : la reponse de DLSS 5 telle quelle.");
      ImGui::BeginDisabled(!look5);
      if (auto [c, v] = slider("Changement general", float(REXCVAR_GET(pgr4_native_dlss5_look_strength)), 0.0f, 2.0f,
                               "%.2f", "Tout ce que DLSS 5 a change. 0 : rien, 2 : le double.");
          c)
        REXCVAR_SET(pgr4_native_dlss5_look_strength, v);
      if (auto [c, v] = slider("Eclaircissement", float(REXCVAR_GET(pgr4_native_dlss5_look_brighten)), 0.0f, 2.0f,
                               "%.2f", "Ce que DLSS 5 a eclairci. 0 : retire, 2 : le double.");
          c)
        REXCVAR_SET(pgr4_native_dlss5_look_brighten, v);
      if (auto [c, v] = slider("Assombrissement", float(REXCVAR_GET(pgr4_native_dlss5_look_darken)), 0.0f, 2.0f,
                               "%.2f", "Ce que DLSS 5 a assombri. 0 : retire, 2 : le double.");
          c)
        REXCVAR_SET(pgr4_native_dlss5_look_darken, v);
      if (auto [c, v] = slider("Saturation", float(REXCVAR_GET(pgr4_native_dlss5_look_saturation)), 0.0f, 2.0f,
                               "%.2f", "0 : garde la saturation du jeu, 2 : double son changement.");
          c)
        REXCVAR_SET(pgr4_native_dlss5_look_saturation, v);
      if (auto [c, v] = slider("Teinte", float(REXCVAR_GET(pgr4_native_dlss5_look_hue)), 0.0f, 2.0f,
                               "%.2f", "0 : garde les teintes du jeu, 2 : double leur changement.");
          c)
        REXCVAR_SET(pgr4_native_dlss5_look_hue, v);
      if (auto [c, v] = slider("Zones sombres", float(REXCVAR_GET(pgr4_native_dlss5_look_shadows)), 0.0f, 2.0f,
                               "%.2f", "Le changement la ou l'image du jeu est sombre.");
          c)
        REXCVAR_SET(pgr4_native_dlss5_look_shadows, v);
      if (auto [c, v] = slider("Tons moyens", float(REXCVAR_GET(pgr4_native_dlss5_look_midtones)), 0.0f, 2.0f,
                               "%.2f", "Le changement dans les tons moyens du jeu.");
          c)
        REXCVAR_SET(pgr4_native_dlss5_look_midtones, v);
      if (auto [c, v] = slider("Zones claires", float(REXCVAR_GET(pgr4_native_dlss5_look_highlights)), 0.0f, 2.0f,
                               "%.2f", "Le changement la ou l'image du jeu est claire.");
          c)
        REXCVAR_SET(pgr4_native_dlss5_look_highlights, v);
      ImGui::EndDisabled();
      ImGui::SeparatorText("Comparer (pas enregistre)");
      static const char* const kCompareNames[] = {"Non", "Cote a cote", "Image coupee en deux"};
      int32_t compare5 = REXCVAR_GET(pgr4_native_dlss5_compare),
              view5 = REXCVAR_GET(pgr4_native_dlss5_view);
      if (IntCombo("Sans / avec", compare5, kNumbers, kCompareNames, 3))
        REXCVAR_SET(pgr4_native_dlss5_compare, compare5);
      if (compare5 == 2) {
        if (auto [c, v] = slider("Coupure", float(REXCVAR_GET(pgr4_native_dlss5_split)), 0.0f, 1.0f,
                                 "%.2f", "A gauche sans, a droite avec.");
            c)
          REXCVAR_SET(pgr4_native_dlss5_split, v);
      }
      static const char* const kViewNames[] = {"Image finale", "Ce que recoit le modele",
                                               "Reponse brute du modele", "Changements x20"};
      if (IntCombo("Afficher", view5, kNumbers, kViewNames, 4))
        REXCVAR_SET(pgr4_native_dlss5_view, view5);
      if (ImGui::Button("Valeurs par defaut")) {
        REXCVAR_SET(pgr4_native_dlss5_before_upscale, true);
        REXCVAR_SET(pgr4_native_dlss5_resolution, 100);
        REXCVAR_SET(pgr4_native_dlss5_enlarge, 1);
        REXCVAR_SET(pgr4_native_dlss5_preset, 1);
        REXCVAR_SET(pgr4_native_dlss5_style, 0);
        REXCVAR_SET(pgr4_native_dlss5_intensity, 2.0);
        REXCVAR_SET(pgr4_native_dlss5_structure, 1.15);
        REXCVAR_SET(pgr4_native_dlss5_tone, 1.35);
        REXCVAR_SET(pgr4_native_dlss5_skin, -1.0);
        REXCVAR_SET(pgr4_native_dlss5_skin_mask, true);
        REXCVAR_SET(pgr4_native_dlss5_detail, 1.0);
        REXCVAR_SET(pgr4_native_dlss5_colour, 0.0);
        REXCVAR_SET(pgr4_native_dlss5_guard, 2.0);
        REXCVAR_SET(pgr4_native_dlss5_motion, 1.0);
        REXCVAR_SET(pgr4_native_dlss5_look, true);
        REXCVAR_SET(pgr4_native_dlss5_look_strength, 1.0);
        REXCVAR_SET(pgr4_native_dlss5_look_brighten, 1.0);
        REXCVAR_SET(pgr4_native_dlss5_look_darken, 0.8);
        REXCVAR_SET(pgr4_native_dlss5_look_saturation, 1.0);
        REXCVAR_SET(pgr4_native_dlss5_look_hue, 0.5);
        REXCVAR_SET(pgr4_native_dlss5_look_shadows, 1.0);
        REXCVAR_SET(pgr4_native_dlss5_look_midtones, 1.0);
        REXCVAR_SET(pgr4_native_dlss5_look_highlights, 1.0);
        REXCVAR_SET(pgr4_native_dlss5_compare, 0);
        REXCVAR_SET(pgr4_native_dlss5_split, 0.5);
        REXCVAR_SET(pgr4_native_dlss5_view, 0);
      }
    }
    ImGui::EndTabItem();
  }
  // Local change (21/11/2026, Tazz: "a tab for everything volumetric"): the volumetric fog, its
  // lamps, its corrections' switches.
  if (tabs && ImGui::BeginTabItem("Volumetrique")) {
  // Local change (20/11/2026): the volumetric light over the scene, an option (volumetrics.h).
  ImGui::SeparatorText("Brouillard volumetrique");
  {
    bool volumetric = REXCVAR_GET(pgr4_native_volumetric);
    if (ImGui::Checkbox("Brouillard volumetrique et rayons de lumiere", &volumetric))
      REXCVAR_SET(pgr4_native_volumetric, volumetric);
    if (volumetric) {
      float strength = float(REXCVAR_GET(pgr4_native_volumetric_strength));
      if (ImGui::SliderFloat("Force", &strength, 0.0f, 4.0f, "%.2f"))
        REXCVAR_SET(pgr4_native_volumetric_strength, double(strength));
      float density = float(REXCVAR_GET(pgr4_native_volumetric_density));
      if (ImGui::SliderFloat("Densite de l'air (par metre, temps clair)", &density, 0.0f, 0.05f,
                             "%.4f"))
        REXCVAR_SET(pgr4_native_volumetric_density, double(density));
      float distance = float(REXCVAR_GET(pgr4_native_volumetric_distance));
      if (ImGui::SliderFloat("Distance couverte (m)", &distance, 20.0f, 400.0f, "%.0f"))
        REXCVAR_SET(pgr4_native_volumetric_distance, double(distance));
      bool fog = REXCVAR_GET(pgr4_native_volumetric_fog);
      if (ImGui::Checkbox("Brouillard du jeu refait en volume", &fog))
        REXCVAR_SET(pgr4_native_volumetric_fog, fog);
      if (fog) {
        float variation = float(REXCVAR_GET(pgr4_native_volumetric_fog_variation));
        if (ImGui::SliderFloat("Nappes : variation (0 : celui du jeu)", &variation, 0.0f, 1.0f, "%.2f"))
          REXCVAR_SET(pgr4_native_volumetric_fog_variation, double(variation));
        float size = float(REXCVAR_GET(pgr4_native_volumetric_fog_size));
        if (ImGui::SliderFloat("Nappes : taille (m)", &size, 5.0f, 200.0f, "%.0f"))
          REXCVAR_SET(pgr4_native_volumetric_fog_size, double(size));
        float fog_sun = float(REXCVAR_GET(pgr4_native_volumetric_fog_sun));
        if (ImGui::SliderFloat("Soleil dans le brouillard", &fog_sun, 0.0f, 4.0f, "%.2f"))
          REXCVAR_SET(pgr4_native_volumetric_fog_sun, double(fog_sun));
        float range = float(REXCVAR_GET(pgr4_native_volumetric_range));
        if (ImGui::SliderFloat("Volume : profondeur (m)", &range, 50.0f, 1000.0f, "%.0f"))
          REXCVAR_SET(pgr4_native_volumetric_range, double(range));
      }
      float temporal = float(REXCVAR_GET(pgr4_native_volumetric_temporal));
      if (ImGui::SliderFloat("Brouillard : lissage dans le temps (s, 0 : aucun)", &temporal, 0.0f, 2.0f, "%.2f"))
        REXCVAR_SET(pgr4_native_volumetric_temporal, double(temporal));
      float mist_detail = float(REXCVAR_GET(pgr4_native_volumetric_mist_detail));
      if (ImGui::SliderFloat("Brume au sol : volutes (0 : aucune)", &mist_detail, 0.0f, 1.0f, "%.2f"))
        REXCVAR_SET(pgr4_native_volumetric_mist_detail, double(mist_detail));
      float mist_detail_size = float(REXCVAR_GET(pgr4_native_volumetric_mist_detail_size));
      if (ImGui::SliderFloat("Brume au sol : taille des volutes (m)", &mist_detail_size, 0.5f, 20.0f, "%.1f"))
        REXCVAR_SET(pgr4_native_volumetric_mist_detail_size, double(mist_detail_size));
      float mist = float(REXCVAR_GET(pgr4_native_volumetric_mist));
      if (ImGui::SliderFloat("Brume au sol : epaisseur (x brouillard du jeu)", &mist, 0.0f, 10.0f, "%.2f"))
        REXCVAR_SET(pgr4_native_volumetric_mist, double(mist));
      float mist_height = float(REXCVAR_GET(pgr4_native_volumetric_mist_height));
      if (ImGui::SliderFloat("Brume au sol : hauteur (m)", &mist_height, 0.5f, 30.0f, "%.1f"))
        REXCVAR_SET(pgr4_native_volumetric_mist_height, double(mist_height));
      float mist_distance = float(REXCVAR_GET(pgr4_native_volumetric_mist_distance));
      if (ImGui::SliderFloat("Brume au sol : distance (m)", &mist_distance, 10.0f, 400.0f, "%.0f"))
        REXCVAR_SET(pgr4_native_volumetric_mist_distance, double(mist_distance));
      bool ground = REXCVAR_GET(pgr4_native_volumetric_ground);
      if (ImGui::Checkbox("Brume au sol posee sur le relief (carte du sol)", &ground))
        REXCVAR_SET(pgr4_native_volumetric_ground, ground);
      // Local change (21/11/2026): the lamps' light in the fog (the game's light flares).
      bool lights = REXCVAR_GET(pgr4_native_volumetric_lights);
      if (ImGui::Checkbox("Lampes qui eclairent le brouillard", &lights))
        REXCVAR_SET(pgr4_native_volumetric_lights, lights);
      if (lights) {
        float light_strength = float(REXCVAR_GET(pgr4_native_volumetric_light_strength));
        if (ImGui::SliderFloat("Lampes : intensite", &light_strength, 0.0f, 100.0f, "%.1f"))
          REXCVAR_SET(pgr4_native_volumetric_light_strength, double(light_strength));
        float light_range = float(REXCVAR_GET(pgr4_native_volumetric_light_range));
        if (ImGui::SliderFloat("Lampes : distance a laquelle on les prend (m)", &light_range, 5.0f, 300.0f, "%.0f"))
          REXCVAR_SET(pgr4_native_volumetric_light_range, double(light_range));
        float light_reach = float(REXCVAR_GET(pgr4_native_volumetric_light_reach));
        if (ImGui::SliderFloat("Lampes : portee de chaque lampe (m, 0 : l'ancienne)", &light_reach, 0.0f, 150.0f, "%.0f"))
          REXCVAR_SET(pgr4_native_volumetric_light_reach, double(light_reach));
        bool over_bulb = REXCVAR_GET(pgr4_native_volumetric_light_over_bulb);
        if (ImGui::Checkbox("Lampes : halo par-dessus l'ampoule", &over_bulb))
          REXCVAR_SET(pgr4_native_volumetric_light_over_bulb, over_bulb);
        float cone = float(REXCVAR_GET(pgr4_native_volumetric_light_cone));
        if (ImGui::SliderFloat("Lampes : cone vers la route (demi-angle, 0 : tout autour)", &cone, 0.0f, 89.0f, "%.0f deg"))
          REXCVAR_SET(pgr4_native_volumetric_light_cone, double(cone));
        float cone_top = float(REXCVAR_GET(pgr4_native_volumetric_light_cone_top));
        if (ImGui::SliderFloat("Lampes : pointe du cone au-dessus du flare (m)", &cone_top, 0.0f, 3.0f, "%.2f"))
          REXCVAR_SET(pgr4_native_volumetric_light_cone_top, double(cone_top));
        float cone_soft = float(REXCVAR_GET(pgr4_native_volumetric_light_cone_soft));
        if (ImGui::SliderFloat("Lampes : bord du cone adouci", &cone_soft, 0.0f, 60.0f, "%.0f deg"))
          REXCVAR_SET(pgr4_native_volumetric_light_cone_soft, double(cone_soft));
        float cone_around = float(REXCVAR_GET(pgr4_native_volumetric_light_cone_around));
        if (ImGui::SliderFloat("Lampes : lumiere hors du cone", &cone_around, 0.0f, 1.0f, "%.2f"))
          REXCVAR_SET(pgr4_native_volumetric_light_cone_around, double(cone_around));
        float halo = float(REXCVAR_GET(pgr4_native_volumetric_light_halo));
        if (ImGui::SliderFloat("Lampes : halo large et doux (0 : aucun)", &halo, 0.0f, 2.0f, "%.2f"))
          REXCVAR_SET(pgr4_native_volumetric_light_halo, double(halo));
        float halo_size = float(REXCVAR_GET(pgr4_native_volumetric_light_halo_size));
        if (ImGui::SliderFloat("Lampes : taille du halo (m)", &halo_size, 0.5f, 20.0f, "%.1f"))
          REXCVAR_SET(pgr4_native_volumetric_light_halo_size, double(halo_size));
        float beam_texture = float(REXCVAR_GET(pgr4_native_volumetric_light_texture));
        if (ImGui::SliderFloat("Lampes : texture du brouillard dans les faisceaux (0 : aucune)", &beam_texture, 0.0f, 1.0f, "%.2f"))
          REXCVAR_SET(pgr4_native_volumetric_light_texture, double(beam_texture));
        float beam_size = float(REXCVAR_GET(pgr4_native_volumetric_light_texture_size));
        if (ImGui::SliderFloat("Lampes : taille de cette texture (m)", &beam_size, 0.5f, 20.0f, "%.1f"))
          REXCVAR_SET(pgr4_native_volumetric_light_texture_size, double(beam_size));
        bool per_pixel = REXCVAR_GET(pgr4_native_volumetric_light_per_pixel);
        if (ImGui::Checkbox("Lampes : calculees par pixel (net et stable, il faut une portee)", &per_pixel))
          REXCVAR_SET(pgr4_native_volumetric_light_per_pixel, per_pixel);
        bool flare_place = REXCVAR_GET(pgr4_native_volumetric_light_flare_place);
        if (ImGui::Checkbox("Lampes : calees sur leur flare (comme le jeu)", &flare_place))
          REXCVAR_SET(pgr4_native_volumetric_light_flare_place, flare_place);
        bool flare_colour = REXCVAR_GET(pgr4_native_volumetric_light_flare_colour);
        if (ImGui::Checkbox("Lampes : couleur de leur flare (la couleur ci-dessus en teinte)", &flare_colour))
          REXCVAR_SET(pgr4_native_volumetric_light_flare_colour, flare_colour);
        bool light_smooth = REXCVAR_GET(pgr4_native_volumetric_light_smooth);
        if (ImGui::Checkbox("Lampes : fondu quand elles entrent ou sortent", &light_smooth))
          REXCVAR_SET(pgr4_native_volumetric_light_smooth, light_smooth);
        int light_count = REXCVAR_GET(pgr4_native_volumetric_light_count);
        if (ImGui::SliderInt("Lampes : nombre (les plus proches)", &light_count, 0, 64))
          REXCVAR_SET(pgr4_native_volumetric_light_count, light_count);
        float light_phase = float(REXCVAR_GET(pgr4_native_volumetric_light_phase));
        if (ImGui::SliderFloat("Lampes : glow vers soi (g)", &light_phase, 0.0f, 0.95f, "%.2f"))
          REXCVAR_SET(pgr4_native_volumetric_light_phase, double(light_phase));
        float light_core = float(REXCVAR_GET(pgr4_native_volumetric_light_core));
        if (ImGui::SliderFloat("Lampes : taille du glow autour de l'ampoule (m)", &light_core, 0.2f, 10.0f, "%.1f"))
          REXCVAR_SET(pgr4_native_volumetric_light_core, double(light_core));
        // The game's own flares on the lamps: set on release (each change compiles the shader).
        ImGui::SeparatorText("Halo des lampes du jeu (avec ou sans brouillard)");
        {
          ImGuiStorage* state = ImGui::GetStateStorage();
          const auto released = [&](const char* label, double& value, float lo, float hi) {
            const ImGuiID held = ImGui::GetID(label) + 1;
            float v = state->GetBool(held + 1) ? state->GetFloat(held) : float(value);
            ImGui::SliderFloat(label, &v, lo, hi, "%.2f");
            state->SetBool(held + 1, ImGui::IsItemActive());
            state->SetFloat(held, v);
            if (ImGui::IsItemDeactivatedAfterEdit()) value = double(v);
          };
          released("Eclat sur l'ampoule (1 : jeu d'origine, 0.75 par defaut)",
                   FLAGS_pgr4_native_tune_flare_storage_(), 0.0f, 2.0f);
          released("Glow autour de la lampe et sur la route (1 : jeu d'origine)",
                   FLAGS_pgr4_native_tune_flare_halo_storage_(), 0.0f, 2.0f);
        }
        float colour[3] = {float(REXCVAR_GET(pgr4_native_volumetric_light_red)),
                           float(REXCVAR_GET(pgr4_native_volumetric_light_green)),
                           float(REXCVAR_GET(pgr4_native_volumetric_light_blue))};
        if (ImGui::ColorEdit3("Lampes : couleur", colour, ImGuiColorEditFlags_Float | ImGuiColorEditFlags_HDR)) {
          REXCVAR_SET(pgr4_native_volumetric_light_red, double(colour[0]));
          REXCVAR_SET(pgr4_native_volumetric_light_green, double(colour[1]));
          REXCVAR_SET(pgr4_native_volumetric_light_blue, double(colour[2]));
        }
      }
      if (ImGui::TreeNode("Reglages fins du brouillard volumetrique")) {
        // The corrections' switches, to compare (on by default; not saved).
        const auto check = [](const char* label, bool value, auto set) {
          bool v = value;
          if (ImGui::Checkbox(label, &v)) set(v);
        };
        check("Camera prise des dessins de brouillard", REXCVAR_GET(pgr4_native_volumetric_fog_camera),
              [](bool v) { REXCVAR_SET(pgr4_native_volumetric_fog_camera, v); });
        check("Oeil pris de la camera", REXCVAR_GET(pgr4_native_volumetric_eye_from_camera),
              [](bool v) { REXCVAR_SET(pgr4_native_volumetric_eye_from_camera, v); });
        check("Couleur du brouillard x c12.y", REXCVAR_GET(pgr4_native_volumetric_fog_c12),
              [](bool v) { REXCVAR_SET(pgr4_native_volumetric_fog_c12, v); });
        check("Drapeaux transparents dans les nappes", REXCVAR_GET(pgr4_native_volumetric_transparents),
              [](bool v) { REXCVAR_SET(pgr4_native_volumetric_transparents, v); });
        check("Hauteur visible de la scene", REXCVAR_GET(pgr4_native_volumetric_visible_height),
              [](bool v) { REXCVAR_SET(pgr4_native_volumetric_visible_height, v); });
        const auto slider = [](const char* label, double value, float lo, float hi, const char* fmt,
                               auto set) {
          float v = float(value);
          if (ImGui::SliderFloat(label, &v, lo, hi, fmt)) set(double(v));
        };
        slider("Diffusion vers l'avant, air (g)", REXCVAR_GET(pgr4_native_volumetric_phase), 0.0f,
               0.95f, "%.2f", [](double v) { REXCVAR_SET(pgr4_native_volumetric_phase, v); });
        slider("Diffusion vers l'avant, brouillard (g)", REXCVAR_GET(pgr4_native_volumetric_fog_phase),
               0.0f, 0.95f, "%.2f", [](double v) { REXCVAR_SET(pgr4_native_volumetric_fog_phase, v); });
        slider("Air plus fin en montant (m)", REXCVAR_GET(pgr4_native_volumetric_height_scale), 5.0f,
               500.0f, "%.0f", [](double v) { REXCVAR_SET(pgr4_native_volumetric_height_scale, v); });
        slider("Hauteur de l'oeil (m)", REXCVAR_GET(pgr4_native_volumetric_eye_height), 0.0f, 20.0f,
               "%.1f", [](double v) { REXCVAR_SET(pgr4_native_volumetric_eye_height, v); });
        slider("Epaisseur des obstacles (ombre, m)", REXCVAR_GET(pgr4_native_volumetric_thickness),
               1.0f, 200.0f, "%.0f", [](double v) { REXCVAR_SET(pgr4_native_volumetric_thickness, v); });
        slider("Vent (m/s)", REXCVAR_GET(pgr4_native_volumetric_wind), 0.0f, 20.0f, "%.1f",
               [](double v) { REXCVAR_SET(pgr4_native_volumetric_wind, v); });
        slider("Direction du vent (degres)", REXCVAR_GET(pgr4_native_volumetric_wind_angle), 0.0f,
               360.0f, "%.0f", [](double v) { REXCVAR_SET(pgr4_native_volumetric_wind_angle, v); });
        int steps = REXCVAR_GET(pgr4_native_volumetric_steps);
        if (ImGui::SliderInt("Pas : air au soleil", &steps, 4, 96))
          REXCVAR_SET(pgr4_native_volumetric_steps, steps);
        int shadow_steps = REXCVAR_GET(pgr4_native_volumetric_shadow_steps);
        if (ImGui::SliderInt("Pas : ombre vers le soleil (0 : sans)", &shadow_steps, 0, 12))
          REXCVAR_SET(pgr4_native_volumetric_shadow_steps, shadow_steps);
        ImGui::TreePop();
      }
      bool debug = REXCVAR_GET(pgr4_native_volumetric_debug);
      if (ImGui::Checkbox("Voir la lumiere ajoutee seule", &debug))
        REXCVAR_SET(pgr4_native_volumetric_debug, debug);
    }
  }

    ImGui::EndTabItem();
  }
  if (tabs && ImGui::BeginTabItem("Tests")) {
    // Local change (29/12/2026)
    ImGui::SeparatorText("Succes");
    if (ImGui::Button("Simuler un succes")) actions.simulate_achievement = true;
    ImGui::TextDisabled("Montre l'avis d'un succes au hasard : rien n'est debloque ni enregistre.");
    ImGui::SeparatorText("Textures HD");
    bool hd = REXCVAR_GET(pgr4_native_texture_hd);
    if (ImGui::Checkbox("Textures HD", &hd)) REXCVAR_SET(pgr4_native_texture_hd, hd);
    bool decal_off = REXCVAR_GET(pgr4_native_decal_light_off);
    if (ImGui::Checkbox("Sans lumiere sur les marquages au sol (moins de vibration)", &decal_off))
      REXCVAR_SET(pgr4_native_decal_light_off, decal_off);
    bool enhanced = REXCVAR_GET(pgr4_native_enhanced_reflections);
    if (ImGui::Checkbox("Reflets ameliores (voitures, eau, route mouillee)", &enhanced))
      REXCVAR_SET(pgr4_native_enhanced_reflections, enhanced);
    if (ImGui::Button("Recharger les textures HD"))
      REXCVAR_SET(pgr4_native_texture_hd_reload, true);
    ImGui::TextDisabled("Relit le dossier textures_hd : fichiers nouveaux ou modifies, sans relancer.");
    float coplanar = float(REXCVAR_GET(pgr4_native_coplanar_bias));
    if (ImGui::SliderFloat("Decalage des surfaces au sol (test)", &coplanar, 0.0f, 4096.0f, "%.0f",
                           ImGuiSliderFlags_Logarithmic))
      REXCVAR_SET(pgr4_native_coplanar_bias, double(coplanar));
    bool a2c = REXCVAR_GET(pgr4_native_alpha_to_coverage);
    if (ImGui::Checkbox("Bords lisses des decoupes (MSAA)", &a2c))
      REXCVAR_SET(pgr4_native_alpha_to_coverage, a2c);
    float crowd3d = float(REXCVAR_GET(pgr4_crowd_3d_radius));
    if (ImGui::SliderFloat("Rayon des spectateurs en 3D (2,5 : jeu ; au prochain circuit)", &crowd3d, 1.0f, 10.0f, "%.1f"))
      REXCVAR_SET(pgr4_crowd_3d_radius, double(crowd3d));
    bool car_shadow = REXCVAR_GET(pgr4_car_shadow_fix);
    if (ImGui::Checkbox("Ombre projetee des voitures (decoche : jeu)", &car_shadow))
      REXCVAR_SET(pgr4_car_shadow_fix, car_shadow);
    float shake = float(REXCVAR_GET(pgr4_camera_shake_scale));
    if (ImGui::SliderFloat("Secousse de la camera (1 : jeu)", &shake, 0.0f, 2.0f, "%.2f"))
      REXCVAR_SET(pgr4_camera_shake_scale, double(shake));
    float soften = float(REXCVAR_GET(pgr4_native_msaa_texture_soften));
    if (ImGui::SliderFloat("Douceur des textures (MSAA)", &soften, 0.0f, 2.0f, "%.2f"))
      REXCVAR_SET(pgr4_native_msaa_texture_soften, double(soften));
    float lod = float(REXCVAR_GET(pgr4_native_upscaler_lod_offset));
    if (ImGui::SliderFloat("LOD des textures DLSS/FSR (- net, + doux, 0 : recommande)", &lod,
                           -1.0f, 2.0f, "%.2f"))
      REXCVAR_SET(pgr4_native_upscaler_lod_offset, double(lod));

    ImGui::SeparatorText("SHADERS (appliques au relachement du curseur)");
    // A tuning applied once its slider is let go (each change recompiles the shaders concerned:
    // dragged, it queued a compilation at every step): the value being dragged held in ImGui's
    // state meanwhile.
    auto tuning = [](const char* label, double& value, float lo, float hi, const char* format) {
      ImGuiStorage* state = ImGui::GetStateStorage();
      const ImGuiID held = ImGui::GetID(label) + 1;
      float v = state->GetBool(held + 1) ? state->GetFloat(held) : float(value);
      ImGui::SliderFloat(label, &v, lo, hi, format);
      const bool active = ImGui::IsItemActive();
      state->SetBool(held + 1, active);
      state->SetFloat(held, v);
      if (ImGui::IsItemDeactivatedAfterEdit()) value = double(v);
    };
    ImGui::SeparatorText("Image : hautes lumieres");
    tuning("Blancs adoucis (0 : jeu d'origine)", FLAGS_pgr4_native_tune_highlights_storage_(), 0.0f,
           1.0f, "%.2f");
    tuning("Halo lumineux / bloom (1 : jeu d'origine)", FLAGS_pgr4_native_tune_bloom_storage_(), 0.0f,
           2.0f, "%.2f");
    ImGui::SeparatorText("Route : relief");
    tuning("Relief de la route", FLAGS_pgr4_native_tune_road_relief_storage_(), 0.0f, 2.0f, "%.2f");
    ImGui::SeparatorText("Route mouillee : pluie forte / orage");
    tuning("Force du reflet##forte", FLAGS_pgr4_native_tune_road_reflect_storage_(), 0.0f, 1.5f,
           "%.2f");
    tuning("Flou du reflet (0 net, 3 flou)##forte", FLAGS_pgr4_native_tune_road_blur_storage_(),
           0.0f, 3.0f, "%.2f");
    tuning("Reflet vu de haut##forte", FLAGS_pgr4_native_tune_road_fresnel_storage_(), 0.0f,
           0.2f, "%.3f");
    tuning("Continuite du film d'eau##forte", FLAGS_pgr4_native_tune_road_grain_storage_(),
           0.0f, 1.0f, "%.2f");
    tuning("Flaques (zones plus ou moins mouillees)##forte",
           FLAGS_pgr4_native_tune_road_puddles_storage_(), 0.0f, 1.0f, "%.2f");
    tuning("Brillance##forte", FLAGS_pgr4_native_tune_road_sheen_storage_(), 0.0f, 1.0f,
           "%.2f");
    ImGui::SeparatorText("Route mouillee : pluie fine");
    tuning("Force du reflet##fine", FLAGS_pgr4_native_tune_road_reflect_light_storage_(), 0.0f, 1.5f,
           "%.2f");
    tuning("Flou du reflet (0 net, 3 flou)##fine", FLAGS_pgr4_native_tune_road_blur_light_storage_(),
           0.0f, 3.0f, "%.2f");
    tuning("Reflet vu de haut##fine", FLAGS_pgr4_native_tune_road_fresnel_light_storage_(), 0.0f,
           0.2f, "%.3f");
    tuning("Continuite du film d'eau##fine", FLAGS_pgr4_native_tune_road_grain_light_storage_(),
           0.0f, 1.0f, "%.2f");
    tuning("Flaques (zones plus ou moins mouillees)##fine",
           FLAGS_pgr4_native_tune_road_puddles_light_storage_(), 0.0f, 1.0f, "%.2f");
    tuning("Brillance##fine", FLAGS_pgr4_native_tune_road_sheen_light_storage_(), 0.0f, 1.0f,
           "%.2f");
    {
      bool frozen = REXCVAR_GET(pgr4_freeze_car);
      if (ImGui::Checkbox("Geler la position de la voiture", &frozen))
        REXCVAR_SET(pgr4_freeze_car, frozen);
    }
    ImGui::SeparatorText("Voitures : peinture");
    tuning("Reflet du soleil", FLAGS_pgr4_native_tune_sun_glint_storage_(), 0.0f, 1.0f, "%.2f");
    tuning("Taille du reflet (grand = petit)", FLAGS_pgr4_native_tune_sun_sharpness_storage_(),
           50.0f, 3000.0f, "%.0f");
    tuning("Reflet sur les bords", FLAGS_pgr4_native_tune_rim_storage_(), 0.0f, 1.0f, "%.2f");
    ImGui::SeparatorText("Voitures : vitres");
    tuning("Reflet des vitres", FLAGS_pgr4_native_tune_glass_reflect_storage_(), 0.0f, 1.5f,
           "%.2f");
    tuning("Ciel reflete sur les vitres", FLAGS_pgr4_native_tune_glass_sky_storage_(), 0.0f, 1.0f,
           "%.2f");
    tuning("Hauteur ou commence le ciel", FLAGS_pgr4_native_tune_glass_sky_from_storage_(), -0.5f,
           0.8f, "%.2f");
    ImGui::SeparatorText("Voitures : gouttes de pluie");
    tuning("Gouttes plus petites (carrosserie)",
           FLAGS_pgr4_native_tune_drops_paint_scale_storage_(), 0.5f, 4.0f, "%.2f");
    tuning("Vitres : vitesse des gouttes", FLAGS_pgr4_native_drops_glide_rate_storage_(), 0.0f,
           0.04f, "%.4f");
    tuning("Vitres : ecoulement a l'arret", FLAGS_pgr4_native_drops_glide_idle_storage_(), 0.0f,
           0.2f, "%.3f");
    tuning("Vitres : direction des gouttes", FLAGS_pgr4_native_tune_drops_glide_angle_storage_(),
           -180.0f, 180.0f, "%.0f");
    tuning("Vitres : etirement des gouttes", FLAGS_pgr4_native_tune_drops_stretch_storage_(), 0.0f,
           3.0f, "%.2f");
    tuning("Carrosserie : force des gouttes qui coulent",
           FLAGS_pgr4_native_tune_drops_paint_strength_storage_(), 0.0f, 6.0f, "%.2f");
    tuning("Vitres : distance sans glissement", FLAGS_pgr4_native_tune_drops_near_storage_(), 0.0f,
           6.0f, "%.1f");
    ImGui::SeparatorText("Voitures : salete (a chaud)");
    float dirt_force = float(REXCVAR_GET(pgr4_native_dirt_force));
    if (ImGui::SliderFloat("Quantite (-1 : celle du jeu)", &dirt_force, -1.0f, 4.0f, "%.2f"))
      REXCVAR_SET(pgr4_native_dirt_force, double(dirt_force));
    float dirt_fine = float(REXCVAR_GET(pgr4_native_dirt_fine));
    if (ImGui::SliderFloat("Grain fin du givre", &dirt_fine, 0.0f, 2.0f, "%.2f"))
      REXCVAR_SET(pgr4_native_dirt_fine, double(dirt_fine));
    ImGui::SeparatorText("Voitures : givre (temps glacial)");
    tuning("Givre plus petit (carrosserie)", FLAGS_pgr4_native_tune_frost_paint_scale_storage_(),
           0.5f, 4.0f, "%.2f");
    ImGui::SeparatorText("Voitures : rayures (degats)");
    tuning("Rayures plus petites (carrosserie)",
           FLAGS_pgr4_native_tune_scratch_paint_scale_storage_(), 0.5f, 4.0f, "%.2f");
    ImGui::SeparatorText("Eau : vagues et reflets");
    // Local change (17/11/2026): the general tuning, or the race's weather's own (WaterTuningFor),
    // which the sliders then edit.
    static const char* const kWaterWeathers[kWaterWeathers] = {
        "degage", "couvert", "brouillard", "pluie", "neige", "verglas", "forte neige",
        "pluie legere"};
    const int water_weather = WaterWeather();
    bool water_own = water_weather >= 0 && WaterHasOwn(water_weather);
    if (water_weather < 0) {
      ImGui::TextUnformatted("Meteo : hors course (reglages generaux)");
    } else {
      ImGui::Text("Meteo de la course : %s", kWaterWeathers[water_weather]);
      if (ImGui::Checkbox("Reglages de l'eau propres a cette meteo", &water_own)) {
        if (water_own) {
          const WaterTuning t = WaterTuningFor(water_weather);
          WaterSetOwn(water_weather, &t);
        } else {
          WaterSetOwn(water_weather, nullptr);
        }
      }
    }
    if (water_own) {
      WaterTuning t = WaterTuningFor(water_weather);
      bool changed = false;
      struct Row {
        const char* label;
        float WaterTuning::*field;
        float lo, hi;
        const char* format;
      };
      static const Row kRows[] = {
          {"Force des vagues, cette meteo", &WaterTuning::wave_strength, 0.0f, 1.5f, "%.2f"},
          {"Vagues plus creusees, cette meteo", &WaterTuning::wave_steepness, 0.02f, 0.4f, "%.3f"},
          {"Part de clapot irregulier, cette meteo", &WaterTuning::wave_noise, 0.0f, 1.0f, "%.2f"},
          {"Taille des vagues, cette meteo", &WaterTuning::wave_size, 0.1f, 2.0f, "%.2f"},
          {"Vitesse des vagues, cette meteo", &WaterTuning::wave_speed, 0.0f, 3.0f, "%.2f"},
          {"Direction du vent, cette meteo", &WaterTuning::wind_angle, -3.14f, 3.14f, "%.2f"},
          {"Reflet du decor, cette meteo", &WaterTuning::water_reflect, 0.0f, 1.0f, "%.2f"},
          {"Soleil sur les vagues, cette meteo", &WaterTuning::sun_waves, 0.0f, 1.0f, "%.2f"},
          {"Brouillard sur l'eau, cette meteo", &WaterTuning::haze, 0.0f, 1.0f, "%.2f"},
      };
      for (const Row& r : kRows) {
        double v = double(t.*r.field);
        tuning(r.label, v, r.lo, r.hi, r.format);
        if (float(v) != t.*r.field) t.*r.field = float(v), changed = true;
      }
      if (changed) WaterSetOwn(water_weather, &t);
    } else {
      tuning("Force des vagues (0 : jeu d'origine)", FLAGS_pgr4_native_tune_wave_strength_storage_(),
             0.0f, 1.5f, "%.2f");
      tuning("Vagues plus creusees", FLAGS_pgr4_native_tune_wave_steepness_storage_(), 0.02f,
             0.4f, "%.3f");
      tuning("Part de clapot irregulier", FLAGS_pgr4_native_tune_wave_noise_storage_(), 0.0f,
             1.0f, "%.2f");
      tuning("Taille des vagues (1 : 0,4 a 7 m)", FLAGS_pgr4_native_tune_wave_size_storage_(),
             0.1f, 2.0f, "%.2f");
      tuning("Vitesse des vagues", FLAGS_pgr4_native_tune_wave_speed_storage_(), 0.0f, 3.0f,
             "%.2f");
      tuning("Direction du vent (radians)", FLAGS_pgr4_native_tune_wind_angle_storage_(), -3.14f,
             3.14f, "%.2f");
      tuning("Reflet du decor (0 : ciel seul)", FLAGS_pgr4_native_tune_water_reflect_storage_(),
             0.0f, 1.0f, "%.2f");
      tuning("Soleil sur les vagues (0 : eau lisse du jeu)",
             FLAGS_pgr4_native_tune_water_sun_waves_storage_(), 0.0f, 1.0f, "%.2f");
      tuning("Brouillard sur l'eau (1 : jeu)", FLAGS_pgr4_native_tune_water_haze_storage_(), 0.0f,
             1.0f, "%.2f");
    }
    ImGui::SeparatorText("Eau du port (garage)");
    tuning("Transparence (0 : couleur de l'eau, 1 : jeu)",
           FLAGS_pgr4_native_tune_harbour_clarity_storage_(), 0.0f, 1.0f, "%.2f");
    tuning("Deformation par les vagues (1 : jeu)",
           FLAGS_pgr4_native_tune_harbour_distort_storage_(), 0.0f, 1.0f, "%.2f");
    tuning("Force des vagues du port", FLAGS_pgr4_native_tune_harbour_waves_storage_(), 0.0f,
           2.0f, "%.2f");
    ImGui::TextDisabled("Applique au relachement du curseur : recompile les shaders concernes (une seconde environ).");
    ImGui::EndTabItem();
  }
  // Local change (pgr4 project), development: the game's settings for the draw distance (tunables.h).
  if (tabs && TunablesEnabled() && ImGui::BeginTabItem("Draw distance")) {
    TunablesTab();
    ImGui::EndTabItem();
  }
  if (tabs) ImGui::EndTabBar();
  ImGui::Separator();
  if (ImGui::Button("Enregistrer dans pgr4.toml")) {
    save_status_ = SaveRendererSettings(info.upscaler_on);
    REXLOG_INFO("PGR4 native overlay: {}", save_status_);
  }
  if (!save_status_.empty()) ImGui::TextWrapped("%s", save_status_.c_str());
  ImGui::TextDisabled("F2 : masquer");
  ImGui::End();
  return actions;
}

}  // namespace pgr4::native
