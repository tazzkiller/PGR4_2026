// pgr4-native PGR4 native renderer (local change, pgr4 project): the game's pixel shaders
// replaced by HLSL of ours. See shader_replace.h.
#include "shader_replace.h"

#include "hang_probe.h"  // local change: the freeze probe

#include "clock.h"
#include "d3d12_device.h"
#include "log.h"

#include <d3dcompiler.h>
#include <xxhash.h>

#include <rex/filesystem.h>
#include <rex/cvar.h>
#include <rex/logging.h>

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <chrono>

REXCVAR_DEFINE_BOOL(pgr4_native_shader_replace, true, "PGR4 native",
                    "Replace the game's pixel shaders that have an HLSL file in "
                    "pgr4_native_shader_replace_dir");
// Local change (04/12/2026, the race loading's wait): a compiled replacement's lookup in <dir>\cache
// (Get, the first ask of each translation: some 1800 at a race's loading) scanned the whole folder
// (1222 files) and read again its 11 .hlsli for the cache key's seed, then read the .cso a byte at
// a time: 4.3 ms on one thread, 24 ms on 22 at once (the probe, 04/12 22:22). As the replacer
// already follows the .hlsli (List: kIncludes, the latest write time; Poll counts files_epoch_ up
// when it changes): their hash kept for an epoch (a cache-only lookup's; a compile, which writes
// the .cso under that key, still reads them), the .hlsl and the .cso read in one piece. Off: as
// before. Read at each lookup.
REXCVAR_DEFINE_BOOL(pgr4_native_shader_replace_fast_lookup, true, "PGR4 native",
                    "A replacement's lookup in the cache keeps the included files' hash until "
                    "they change and reads its files in one piece (off: the folder scanned and "
                    "every file read again at each lookup)");
// Local change (18/11/2026, Tazz): the water's tuning for the race's weather from the race's load, not
// from its first screen (3-2-1-Go, with the intro's camera already drawn), and a weather's change
// compiled at once (the wait is for a slider being dragged): the water no longer changes in the intro.
REXCVAR_DEFINE_BOOL(pgr4_native_water_weather_at_load, true, "PGR4 native",
                    "The water's tuning for the race's weather from the race's load, compiled at once");
// Local change (18/11/2026, Tazz: "je change des valeurs et des fois il ne se passe rien"): a
// shader still compiling when a tuning changed was skipped, its code kept the values read when its
// compile started (Compile), until the next change.
// Local change (18/11/2026, Tazz): the water's tuning given to its draws each frame instead of
// compiled in (a slider at once, no compile that comes late or is lost), and its waves' clock run
// here: their speed or size changed without the waves jumping (water_hooks.hlsli PGR4_WATER_LIVE).
REXCVAR_DEFINE_BOOL(pgr4_native_water_live, true, "PGR4 native",
                    "The water's tuning given to its shaders each frame, its waves' clock run by the "
                    "renderer (a slider applied at once, the speed without a jump)");
REXCVAR_DEFINE_BOOL(pgr4_native_tune_requeue_pending, true, "PGR4 native",
                    "A shader compiling when a tuning changes compiled again once done (else it "
                    "keeps the values from before the change)");
REXCVAR_DEFINE_BOOL(pgr4_native_replace_alpha_test, true, "PGR4 native",
                    "Our replaced shaders do the game's alpha test (their cut-out parts not "
                    "written), as the translator does");
// Local change (20/12/2026, Tazz: « certaines textures s'affichent à l'envers, le drapeau Michelin »):
// the flags' shaders (3F533EA17A8E6CFC, 287EC49DD0AD9E71) take the side of the cloth from the sign of
// PsParamGen's x and turn the image round for one of them, so that it reads from both; they had 0
// there in our HLSL, the front always: mirrored, and lit as the front, from behind.
REXCVAR_DEFINE_BOOL(pgr4_native_replace_param_gen, true, "PGR4 native",
                    "Our replaced shaders get the game's PsParamGen (the pixel's position, the "
                    "face's side in its sign) where it asks for it, as the translator gives it: "
                    "the flags' back; off: 0 there. Live");
// Local change (20/12/2026, Tazz: « vérifie que d'autres erreurs du genre existent pas aussi sur nos
// shaders »): the cars' exterior mirrors drawn with vsCarMirror3 (D728DE8BCBCE8543), which writes o1
// and o2 alone (interpolator mask 6): our input's fields were named by their rank in the signature,
// so r0 and r1 had the game's r1 and r2, and r2 nothing (psCarMirror5, psCarMirror7).
REXCVAR_DEFINE_BOOL(pgr4_native_replace_interpolators, true, "PGR4 native",
                    "Our replaced shaders get each interpolator in the register the game gives it, "
                    "0 in those the vertex shader does not write, as the translator does (the "
                    "cars' exterior mirrors); off: by rank. Live");
REXCVAR_DEFINE_BOOL(pgr4_native_decal_light_off, false, "PGR4 native",
                    "The painted lines' and start line's baked area light left out (it vibrated "
                    "on them in motion): the scenery shader's decals only");
// Local change (23/12/2026, Tazz: « j'ai l'impression qu'il fait des trucs bizarre », the photo
// mode's focus): the game's depth of field (63995FAA5051473E.ps.hlsl) with each of its five taps
// over one of the game's texels at the draw resolution scale (N x N samples), as the game's sample
// of its own 1280x720 image; off: the game's shader, one host texel a tap. Read at each frame.
REXCVAR_DEFINE_BOOL(pgr4_native_dof_scale_taps, true, "PGR4 native",
                    "The photo mode's focus: each tap over one of the game's texels at the "
                    "resolution scale, as at the scale 1 (off: the game's shader, one host texel a "
                    "tap)");
REXCVAR_DECLARE(bool, pgr4_native_precompile);  // draw.cpp
REXCVAR_DECLARE(bool, pgr4_native_volumetric);  // volumetrics.cpp: the light flares' tunings
REXCVAR_DEFINE_BOOL(pgr4_native_enhanced_reflections, true, "PGR4 native",
                    "Our shaders of the cars, the water and the wet roads, and the water's and "
                    "wet roads' scene reflections (the game menu's ENHANCED REFLECTIONS)");
// Local change (pgr4 project): the hooks' tunings, as #defines of the replacements' header
// (PGR4_TUNE_<name>); the shaders are compiled again when one changes.
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_road_relief, 0.6, "PGR4 native",
                      "The road's relief from its normal maps (road_hooks.hlsli kRoadNormal)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_sun_glint, 0.0, "PGR4 native",
                      "The sun's highlight on the cars (car_reflect_hooks.hlsli kSunGlint)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_sun_sharpness, 600.0, "PGR4 native",
                      "The size of that highlight, larger is smaller (kSunSharpness)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_rim, 0.0, "PGR4 native",
                      "The paint's extra reflection at grazing angles (car_paint_hooks.hlsli "
                      "kRimReflection)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_glass_reflect, 1.0, "PGR4 native",
                      "The cars' glass's reflection (car_reflect_hooks.hlsli kGlassReflect)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_glass_sky, 1.0, "PGR4 native",
                      "The share of the glass's reflection left where it reflects the sky "
                      "(kGlassSky)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_glass_sky_from, 0.0, "PGR4 native",
                      "From which height a reflected direction counts as the sky, -1 to 1 "
                      "(kGlassSkyFrom)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_drops_paint_scale, 2.5, "PGR4 native",
                      "The rain's drops on the cars' paint made smaller by this, to the glass's size "
                      "(car_paint_hooks.hlsli kDropsPaintScale)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_drops_glide_angle, 0.0, "PGR4 native",
                      "The direction the drops glide on the glass, degrees in the texture "
                      "(car_reflect_hooks.hlsli kDropsGlideAngle)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_drops_stretch, 0.1, "PGR4 native",
                      "The drops drawn out along it at full speed (kDropsStretch)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_drops_near, 0.1, "PGR4 native",
                      "Glass closer to the camera than this, metres, keeps its drops still: the "
                      "views from the car (kDropsNear)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_drops_paint_strength, 1.8, "PGR4 native",
                      "The running drops' strength on the paint (kDropsPaintStrength)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_frost_paint_scale, 4.0, "PGR4 native",
                      "The weather's grime on the cars' paint (frost when icy) made smaller by this "
                      "(car_paint_hooks.hlsli kFrostPaintScale)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_scratch_paint_scale, 3.0, "PGR4 native",
                      "The damage's scratches on the cars' paint made smaller by this "
                      "(car_paint_hooks.hlsli kScratchPaintScale)");
// The wet roads' in heavy rain or a storm (the game gives both the same rain), then in light rain
// (*_light).
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_road_reflect, 0.5, "PGR4 native",
                      "The wet roads' reflection's strength (road_reflect_hooks.hlsli kRoadReflect)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_road_blur, 3.0, "PGR4 native",
                      "The wet roads' reflection's blur, 0 sharp to 3 (kRoadBlur)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_road_fresnel, 0.08, "PGR4 native",
                      "The wet roads' reflection seen from above, water's own 0.02 "
                      "(kRoadFresnelMin)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_road_grain, 0.35, "PGR4 native",
                      "How even the wet roads' water film is over the asphalt's grain "
                      "(kRoadGrain)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_road_puddles, 0.35, "PGR4 native",
                      "The wet roads' wetter and drier patches (kRoadPuddles)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_road_sheen, 0.0, "PGR4 native",
                      "The wet roads' even sheen where the reflection finds nothing (kRoadSheen)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_road_reflect_light, 0.65, "PGR4 native",
                      "The same in light rain (kRoadReflectLight)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_road_blur_light, 2.5, "PGR4 native",
                      "The same in light rain (kRoadBlurLight)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_road_fresnel_light, 0.02, "PGR4 native",
                      "The same in light rain (kRoadFresnelMinLight)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_road_grain_light, 0.35, "PGR4 native",
                      "The same in light rain (kRoadGrainLight)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_road_puddles_light, 0.35, "PGR4 native",
                      "The same in light rain (kRoadPuddlesLight)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_road_sheen_light, 0.0, "PGR4 native",
                      "The same in light rain (kRoadSheenLight)");
// The water's (water_hooks.hlsli).
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_wave_strength, 0.35, "PGR4 native",
                      "The water's fine waves' strength, 0 the game's (water_hooks.hlsli kWaveStrength)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_wave_steepness, 0.281, "PGR4 native",
                      "The water's waves' slope: larger is choppier (kWaveSteepness)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_wave_noise, 0.75, "PGR4 native",
                      "The water's irregular patches against its regular waves (kNoiseShare)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_wind_angle, 0.0, "PGR4 native",
                      "The wind's direction over the water, radians (kWindAngle)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_wave_speed, 0.25, "PGR4 native",
                      "The water's waves' speed (kWaveSpeed)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_highlights, 0.0, "PGR4 native",
                      "The final image's highlights eased below white, 0 the game's clip "
                      "(highlights_hooks.hlsli kHighlights)");
// The game's light flares (AB2BD72DF7FE8E7A.ps.hlsl, 21/11/2026): the full size sprite on the
// lamp and the small halo pass blurred into the glow around it and on the road, with the
// volumetric fog's lamps: Tazz's last values (pgr4.toml, 21/11/2026 19:03), 1.0 and 0.02.
// Without the volumetric fog, V1.45's: 0.75 (the 16/11 fix of its white blob) and the game's halo
// (pgr4_native_tune_flare_with_volumetric; before, 0.75 and no halo at all, the volumetric fog on
// or off).
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_flare, 1.0, "PGR4 native",
                      "The game's light flares' brightness on the lamps with the volumetric fog, "
                      "1 the game's (kFlare)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_flare_halo, 0.02, "PGR4 native",
                      "The game's light flares' blurred glow (their 320x180 pass) with the "
                      "volumetric fog, 1 the game's (kFlareHalo)");
REXCVAR_DEFINE_BOOL(pgr4_native_tune_flare_with_volumetric, true, "PGR4 native",
                    "The two flare tunings only with the volumetric fog on; off, V1.45's flares "
                    "(0.75 and the game's halo). False: the tunings always");
// Local change (21/11/2026, Tazz: the cars' headlights blown out in the fog, "a line of their own for
// the volumetric, in the toml"): the cars' flares (psLightFlare drawn by vsLightFlare
// 246A313B2DFCE07F and the headlights' 87B13831BF0A358D through sub_826CFA60, not the scenery's
// vsSceneLightFlare 764E294E908A8A4A: draw.cpp marks them in pgr4_dirt.z) with the volumetric fog
// on: their own tunings, 0.5 (Tazz, 21/11/2026, from a sheet of 1.0, 0.75, 0.5 and 0.35 on the same
// photo mode frame; 0.75 in V1.51, back to 0.5 the same day, Tazz: « remets 0.5 »; settings
// version 9), and the game's halo. Without the volumetric fog, V1.45's (0.75, Tazz's choice of
// 31/10/2026). Since 23/12/2026 the game's own, 1, in every case (Tazz: « tu mettras les valeurs des
// flares des phares à 1 partout »; settings version 21), the player's choice in GRAPHICS over them
// (pgr4_native_car_flare). pgr4_native_tune_flare_car_apart off: the scenery's tunings for them too.
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_flare_car, 1.0, "PGR4 native",
                      "The cars' flares (headlights) with the volumetric fog, 1 the game's");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_flare_car_halo, 1.0, "PGR4 native",
                      "The cars' flares' blurred glow with the volumetric fog, 1 the game's");
// Local change (23/12/2026, Tazz: a line of its own without the volumetric fog too): the full size
// ones then; their glow stays the game's.
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_flare_car_no_fog, 1.0, "PGR4 native",
                      "The cars' flares (headlights) without the volumetric fog, 1 the game's");
// Local change (23/12/2026, Tazz: with DLSS 5 they all but disappear, 1 by default): the full size ones
// while its image is the one shown (NeuralRendering::Shown), with and without the volumetric fog.
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_flare_car_dlss5, 1.0, "PGR4 native",
                      "With DLSS 5 and the volumetric fog, the cars' flares (headlights), 1 the "
                      "game's");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_flare_car_dlss5_no_fog, 1.0, "PGR4 native",
                      "With DLSS 5, the cars' flares (headlights) without the volumetric fog, 1 the "
                      "game's");
// Local change (23/12/2026, Tazz): GRAPHICS's CAR FLARE EFFECT, FULL 1, MEDIUM 0.75, LIGHT 0.5, times
// the four above (the full size ones); read at each of their draws (LightFlareFactor), nothing compiled.
REXCVAR_DEFINE_INT32(pgr4_native_car_flare, 0, "PGR4 native",
                     "The cars' headlights' flares (GRAPHICS): 0 full (the game's), 1 medium (0.75), "
                     "2 light (0.5)");
REXCVAR_DEFINE_BOOL(pgr4_native_tune_flare_car_apart, true, "PGR4 native",
                    "The cars' flares with their own tunings (pgr4_native_tune_flare_car); off: the "
                    "scenery's");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_bloom, 1.0, "PGR4 native",
                      "The final image's bloom times this, 1 the game's (highlights_hooks.hlsli kBloom)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_wave_size, 0.1, "PGR4 native",
                      "The water's waves' and patches' size, 1 the 0.4 to 7 m waves (kWaveSize)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_water_reflect, 1.0, "PGR4 native",
                      "The scenery's reflection on the water, 0 the game's sky alone (kWaterReflect)");
// Local change (17/11/2026): the sun's reflection on the fine waves (water_hooks.hlsli kSunWaves).
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_water_sun_waves, 1.0, "PGR4 native",
                      "The sun's reflection on the water's fine waves, 0 on the game's smooth water "
                      "(its soft spot; the rest keeps the waves), 1 on the waves (kSunWaves)")
    .range(0.0, 1.0);
// Local change (17/11/2026, Tazz: the water and its reflections hidden in heavy fog): the game's
// fog over the water times this (water_hooks.hlsli kWaterFog).
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_water_haze, 1.0, "PGR4 native",
                      "The game's fog over the water times this, 1 the game's (kWaterFog)")
    .range(0.0, 1.0);
// Local change (17/11/2026, Tazz): the water's tuning per weather, over the above (WaterTuningFor).
// In heavy fog the game still lights its water with the sun (c6, c7), a soft spot on its smooth
// water, which the fine waves broke into glitter all over it; fog comes with calm air.
REXCVAR_DEFINE_STRING(pgr4_native_tune_water_clear, "", "PGR4 native",
                      "The water in clear weather: \"key=value ...\" over its general tuning (keys "
                      "wave_strength, wave_steepness, wave_noise, wave_size, wave_speed, "
                      "wind_angle, water_reflect, sun_waves, haze); empty: the general one");
REXCVAR_DEFINE_STRING(pgr4_native_tune_water_overcast, "", "PGR4 native",
                      "The water when overcast (as --pgr4_native_tune_water_clear)");
// Fog: Light Fog, Heavy Fog and Foggy F1 alike (the game's weather kind 2, src/pgr4_autopilot.cpp).
REXCVAR_DEFINE_STRING(pgr4_native_tune_water_fog, "sun_waves=0 haze=0.4", "PGR4 native",
                      "The water in fog (as --pgr4_native_tune_water_clear; by default Tazz's "
                      "tuning of 17/11/2026: the sun on the game's smooth water, no glitter, and "
                      "0.4 of the game's fog over the water, which shows it and its reflections)");
// Rain: every rain of the game's weather kind 3 (Light Rain, Heavy Rain, Storm, their blends, Wet).
REXCVAR_DEFINE_STRING(pgr4_native_tune_water_rain,
                      "wave_strength=1.5 wave_steepness=0.193 wave_size=0.75 wave_speed=1.51 "
                      "wind_angle=-1.68 sun_waves=0 haze=0.4",
                      "PGR4 native",
                      "The water in rain (as --pgr4_native_tune_water_clear; by default Tazz's "
                      "tuning of 17/11/2026, in a storm at St Petersburg)");
// Local change (17/11/2026, Tazz): light rain apart (a weather name with "Light Rain"), the rain's
// tuning while empty. By default Tazz's tuning (his pgr4.toml since 18/11/2026, left out of the
// code until 21/11/2026: players had the rain's).
REXCVAR_DEFINE_STRING(pgr4_native_tune_water_light_rain,
                      "wave_strength=1 wave_steepness=0.08 wave_noise=0.3 wave_size=1 wave_speed=0 "
                      "wind_angle=0.01 sun_waves=0",
                      "PGR4 native",
                      "The water in light rain (as --pgr4_native_tune_water_clear; by default "
                      "Tazz's tuning; empty: the rain's, --pgr4_native_tune_water_rain)");
REXCVAR_DEFINE_STRING(pgr4_native_tune_water_snow, "", "PGR4 native",
                      "The water in snow (as --pgr4_native_tune_water_clear)");
REXCVAR_DEFINE_STRING(pgr4_native_tune_water_icy, "", "PGR4 native",
                      "The water on ice (as --pgr4_native_tune_water_clear)");
REXCVAR_DEFINE_STRING(pgr4_native_tune_water_heavy_snow, "", "PGR4 native",
                      "The water in heavy snow (as --pgr4_native_tune_water_clear)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_harbour_clarity, 0.0, "PGR4 native",
                      "The garage harbour's water: the scene seen through it, 0 its own color "
                      "alone, 1 the game's (441604EE7597C1D1 kHarbourClarity)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_harbour_distort, 0.3, "PGR4 native",
                      "The garage harbour's water: its reads' shift by the waves, 1 the game's "
                      "(kWaterDistort)");
REXCVAR_DEFINE_DOUBLE(pgr4_native_tune_harbour_waves, 1.0, "PGR4 native",
                      "The garage harbour's water: its fine waves times this (kHarbourWaves)");
REXCVAR_DEFINE_STRING(pgr4_native_shader_replace_dir, "shaders", "PGR4 native",
                      "Folder of replacement pixel shaders (<ucode hash>.ps.hlsl), beside the "
                      "executable");

extern int g_pgr4_weather_kind;  // draw.cpp: the race's weather, -1 unknown, 0 clear .. 6
extern bool g_pgr4_race_screen;  // draw.cpp: a race's, the garage's, a replay's or photo screen
extern bool g_pgr4_light_rain;   // draw.cpp: the race's weather's name has "Light Rain"
extern bool g_pgr4_race_loaded;  // draw.cpp: the race's weather read, no screen loaded since

namespace pgr4::native {

namespace {
std::string WaterWeatherSetting(int weather) {
  switch (weather) {
    case 0: return REXCVAR_GET(pgr4_native_tune_water_clear);
    case 1: return REXCVAR_GET(pgr4_native_tune_water_overcast);
    case 2: return REXCVAR_GET(pgr4_native_tune_water_fog);
    case 3: return REXCVAR_GET(pgr4_native_tune_water_rain);
    case 4: return REXCVAR_GET(pgr4_native_tune_water_snow);
    case 5: return REXCVAR_GET(pgr4_native_tune_water_icy);
    case 6: return REXCVAR_GET(pgr4_native_tune_water_heavy_snow);
    case 7: return REXCVAR_GET(pgr4_native_tune_water_light_rain);
    default: return {};
  }
}
void WaterSetWeatherSetting(int weather, const std::string& v) {
  switch (weather) {
    case 0: REXCVAR_SET(pgr4_native_tune_water_clear, v); break;
    case 1: REXCVAR_SET(pgr4_native_tune_water_overcast, v); break;
    case 2: REXCVAR_SET(pgr4_native_tune_water_fog, v); break;
    case 3: REXCVAR_SET(pgr4_native_tune_water_rain, v); break;
    case 4: REXCVAR_SET(pgr4_native_tune_water_snow, v); break;
    case 5: REXCVAR_SET(pgr4_native_tune_water_icy, v); break;
    case 6: REXCVAR_SET(pgr4_native_tune_water_heavy_snow, v); break;
    case 7: REXCVAR_SET(pgr4_native_tune_water_light_rain, v); break;
    default: break;
  }
}
// The tuning's fields by their keys.
struct WaterKey {
  const char* name;
  float WaterTuning::*field;
};
constexpr WaterKey kWaterKeys[] = {
    {"wave_strength", &WaterTuning::wave_strength}, {"wave_steepness", &WaterTuning::wave_steepness},
    {"wave_noise", &WaterTuning::wave_noise},       {"wave_size", &WaterTuning::wave_size},
    {"wave_speed", &WaterTuning::wave_speed},       {"wind_angle", &WaterTuning::wind_angle},
    {"water_reflect", &WaterTuning::water_reflect}, {"sun_waves", &WaterTuning::sun_waves},
    {"haze", &WaterTuning::haze},
};
}  // namespace

int WaterWeather() {
  const bool race = g_pgr4_race_screen ||
                    (REXCVAR_GET(pgr4_native_water_weather_at_load) && g_pgr4_race_loaded);
  if (!race || g_pgr4_weather_kind < 0 || g_pgr4_weather_kind > 6) return -1;
  return g_pgr4_weather_kind == 3 && g_pgr4_light_rain ? 7 : g_pgr4_weather_kind;
}

WaterTuning WaterGeneralTuning() {
  return {float(REXCVAR_GET(pgr4_native_tune_wave_strength)),
          float(REXCVAR_GET(pgr4_native_tune_wave_steepness)),
          float(REXCVAR_GET(pgr4_native_tune_wave_noise)),
          float(REXCVAR_GET(pgr4_native_tune_wave_size)),
          float(REXCVAR_GET(pgr4_native_tune_wave_speed)),
          float(REXCVAR_GET(pgr4_native_tune_wind_angle)),
          float(REXCVAR_GET(pgr4_native_tune_water_reflect)),
          float(REXCVAR_GET(pgr4_native_tune_water_sun_waves)),
          float(REXCVAR_GET(pgr4_native_tune_water_haze))};
}

void WaterSetGeneral(const WaterTuning& t) {
  REXCVAR_SET(pgr4_native_tune_wave_strength, double(t.wave_strength));
  REXCVAR_SET(pgr4_native_tune_wave_steepness, double(t.wave_steepness));
  REXCVAR_SET(pgr4_native_tune_wave_noise, double(t.wave_noise));
  REXCVAR_SET(pgr4_native_tune_wave_size, double(t.wave_size));
  REXCVAR_SET(pgr4_native_tune_wave_speed, double(t.wave_speed));
  REXCVAR_SET(pgr4_native_tune_wind_angle, double(t.wind_angle));
  REXCVAR_SET(pgr4_native_tune_water_reflect, double(t.water_reflect));
  REXCVAR_SET(pgr4_native_tune_water_sun_waves, double(t.sun_waves));
  REXCVAR_SET(pgr4_native_tune_water_haze, double(t.haze));
}

WaterTuning WaterTuningFor(int weather) {
  WaterTuning t = WaterGeneralTuning();
  std::string s = WaterWeatherSetting(weather);
  if (weather == 7 && s.empty()) s = WaterWeatherSetting(3);  // light rain: the rain's
  // "key=value" pairs, separated by spaces, commas or semicolons; unknown keys are skipped.
  size_t i = 0;
  while (i < s.size()) {
    while (i < s.size() && (s[i] == ' ' || s[i] == ',' || s[i] == ';')) ++i;
    const size_t end = s.find_first_of(" ,;", i);
    const std::string token = s.substr(i, end == std::string::npos ? std::string::npos : end - i);
    i = end == std::string::npos ? s.size() : end;
    const size_t eq = token.find('=');
    if (eq == std::string::npos) continue;
    const std::string key = token.substr(0, eq);
    for (const WaterKey& k : kWaterKeys)
      if (key == k.name) t.*k.field = std::strtof(token.c_str() + eq + 1, nullptr);
  }
  return t;
}

bool WaterHasOwn(int weather) { return !WaterWeatherSetting(weather).empty(); }

void WaterSetOwn(int weather, const WaterTuning* t) {
  if (!t) return WaterSetWeatherSetting(weather, {});
  // Only what differs from the general tuning.
  const WaterTuning g = WaterGeneralTuning();
  std::string s;
  for (const WaterKey& k : kWaterKeys) {
    if (std::abs(t->*k.field - g.*k.field) < 1e-4f) continue;
    char v[32];
    std::snprintf(v, sizeof(v), "%g", double(t->*k.field));
    s += (s.empty() ? "" : " ") + std::string(k.name) + "=" + v;
  }
  // All alike: still its own (the check box stays), its strength written.
  if (s.empty()) {
    char v[32];
    std::snprintf(v, sizeof(v), "%g", double(t->wave_strength));
    s = std::string("wave_strength=") + v;
  }
  WaterSetWeatherSetting(weather, s);
}

// Local change (pgr4 project): the overlay's "the game without our changes" (renderer.cpp).
bool OriginalLook();
uint32_t DrawResolutionScale();  // render_targets.h
// The enhanced reflections on (draw.cpp reads it too): the setting, unless the original look.
bool EnhancedReflections() {
  return REXCVAR_GET(pgr4_native_enhanced_reflections) && !OriginalLook();
}
// Local change (23/12/2026): the light flares' factor given with their draw (draw.cpp, pgr4_dirt.z): 0
// those compiled in (kFlare, kFlareHalo), otherwise 1 more than the factor. `car` a car's, `full` the full
// size sprite (not the 320 pixel wide pass, blurred into the glow), `dlss5` DLSS 5's image the one shown.
float LightFlareFactor(bool car, bool full, bool dlss5) {
  // With ENHANCED EFFECTS off, the game's own (1) but for GRAPHICS's choice: the game's shader drew them
  // then (its file was one of reflection_files_), and that choice had nothing to act on.
  const bool ours = EnhancedReflections();
  if (!car) return ours ? 0.0f : 2.0f;
  const bool apart = REXCVAR_GET(pgr4_native_tune_flare_car_apart);
  if (ours && !apart) return 0.0f;
  const bool fog = REXCVAR_GET(pgr4_native_volumetric);
  if (!full) return ours && fog ? float(1.0 + REXCVAR_GET(pgr4_native_tune_flare_car_halo)) : 2.0f;
  const int32_t choice = REXCVAR_GET(pgr4_native_car_flare);
  const double chosen = choice <= 0 ? 1.0 : choice == 1 ? 0.75 : 0.5;
  if (!ours) return float(1.0 + chosen);
  return float(1.0 + chosen * (dlss5 ? (fog ? REXCVAR_GET(pgr4_native_tune_flare_car_dlss5)
                                            : REXCVAR_GET(pgr4_native_tune_flare_car_dlss5_no_fog))
                                     : (fog ? REXCVAR_GET(pgr4_native_tune_flare_car)
                                            : REXCVAR_GET(pgr4_native_tune_flare_car_no_fog))));
}
namespace {

// The hooks' tunings as #defines (the pgr4_native_tune_* cvars).
std::string ShaderTuningDefines() {
  // The water's: the race's weather's (local change, 17/11/2026). Live (pgr4_native_water_live,
  // 18/11/2026): taken from the draw's constants (draw.cpp), none compiled in, so that no slider
  // nor weather recompiles the water.
  const bool live = REXCVAR_GET(pgr4_native_water_live);
  const WaterTuning water = live ? WaterTuning{} : WaterTuningFor(WaterWeather());
  char text[2560];
  std::snprintf(text, sizeof(text),
                "#define PGR4_TUNE_kRoadNormal %.6f\n#define PGR4_TUNE_kSunGlint %.6f\n"
                "#define PGR4_TUNE_kSunSharpness %.6f\n#define PGR4_TUNE_kRimReflection %.6f\n"
                "#define PGR4_TUNE_kGlassReflect %.6f\n#define PGR4_TUNE_kGlassSky %.6f\n"
                "#define PGR4_TUNE_kGlassSkyFrom %.6f\n#define PGR4_TUNE_kDropsPaintScale %.6f\n"
                "#define PGR4_TUNE_kDropsGlideAngle %.6f\n#define PGR4_TUNE_kDropsStretch %.6f\n"
                "#define PGR4_TUNE_kDropsNear %.6f\n#define PGR4_TUNE_kDropsPaintStrength %.6f\n"
                "#define PGR4_TUNE_kFrostPaintScale %.6f\n#define PGR4_TUNE_kScratchPaintScale %.6f\n"
                "#define PGR4_TUNE_kRoadReflect %.6f\n#define PGR4_TUNE_kRoadBlur %.6f\n"
                "#define PGR4_TUNE_kRoadFresnelMin %.6f\n#define PGR4_TUNE_kRoadGrain %.6f\n"
                "#define PGR4_TUNE_kRoadPuddles %.6f\n#define PGR4_TUNE_kRoadSheen %.6f\n"
                "#define PGR4_TUNE_kRoadReflectLight %.6f\n#define PGR4_TUNE_kRoadBlurLight %.6f\n"
                "#define PGR4_TUNE_kRoadFresnelMinLight %.6f\n"
                "#define PGR4_TUNE_kRoadGrainLight %.6f\n"
                "#define PGR4_TUNE_kRoadPuddlesLight %.6f\n#define PGR4_TUNE_kRoadSheenLight %.6f\n"
                "#define PGR4_TUNE_kWaveStrength %.6f\n#define PGR4_TUNE_kWaveSteepness %.6f\n"
                "#define PGR4_TUNE_kNoiseShare %.6f\n#define PGR4_TUNE_kWindAngle %.6f\n"
                "#define PGR4_TUNE_kWaveSpeed %.6f\n#define PGR4_TUNE_kWaterReflect %.6f\n"
                "#define PGR4_TUNE_kWaveSize %.6f\n#define PGR4_TUNE_kHighlights %.6f\n"
                "#define PGR4_TUNE_kBloom %.6f\n#define PGR4_TUNE_kHarbourClarity %.6f\n"
                "#define PGR4_TUNE_kWaterDistort %.6f\n#define PGR4_TUNE_kHarbourWaves %.6f\n"
                "#define PGR4_TUNE_kSunWaves %.6f\n#define PGR4_TUNE_kWaterFog %.6f\n",
                REXCVAR_GET(pgr4_native_tune_road_relief), REXCVAR_GET(pgr4_native_tune_sun_glint),
                REXCVAR_GET(pgr4_native_tune_sun_sharpness), REXCVAR_GET(pgr4_native_tune_rim),
                REXCVAR_GET(pgr4_native_tune_glass_reflect), REXCVAR_GET(pgr4_native_tune_glass_sky),
                REXCVAR_GET(pgr4_native_tune_glass_sky_from),
                REXCVAR_GET(pgr4_native_tune_drops_paint_scale),
                REXCVAR_GET(pgr4_native_tune_drops_glide_angle),
                REXCVAR_GET(pgr4_native_tune_drops_stretch),
                REXCVAR_GET(pgr4_native_tune_drops_near),
                REXCVAR_GET(pgr4_native_tune_drops_paint_strength),
                REXCVAR_GET(pgr4_native_tune_frost_paint_scale),
                REXCVAR_GET(pgr4_native_tune_scratch_paint_scale),
                REXCVAR_GET(pgr4_native_tune_road_reflect), REXCVAR_GET(pgr4_native_tune_road_blur),
                REXCVAR_GET(pgr4_native_tune_road_fresnel), REXCVAR_GET(pgr4_native_tune_road_grain),
                REXCVAR_GET(pgr4_native_tune_road_puddles), REXCVAR_GET(pgr4_native_tune_road_sheen),
                REXCVAR_GET(pgr4_native_tune_road_reflect_light),
                REXCVAR_GET(pgr4_native_tune_road_blur_light),
                REXCVAR_GET(pgr4_native_tune_road_fresnel_light),
                REXCVAR_GET(pgr4_native_tune_road_grain_light),
                REXCVAR_GET(pgr4_native_tune_road_puddles_light),
                REXCVAR_GET(pgr4_native_tune_road_sheen_light),
                double(water.wave_strength), double(water.wave_steepness),
                double(water.wave_noise), double(water.wind_angle),
                double(water.wave_speed), double(water.water_reflect),
                double(water.wave_size), REXCVAR_GET(pgr4_native_tune_highlights),
                REXCVAR_GET(pgr4_native_tune_bloom),
                REXCVAR_GET(pgr4_native_tune_harbour_clarity),
                REXCVAR_GET(pgr4_native_tune_harbour_distort),
                REXCVAR_GET(pgr4_native_tune_harbour_waves), double(water.sun_waves),
                double(water.haze));
  // The flares: the tunings with the volumetric fog's lamps, V1.45's without it (read at each
  // Poll: the flare shader compiled again when the option changes).
  const bool tuned =
      !REXCVAR_GET(pgr4_native_tune_flare_with_volumetric) || REXCVAR_GET(pgr4_native_volumetric);
  const double flare_k = tuned ? REXCVAR_GET(pgr4_native_tune_flare) : 0.75;
  const double flare_halo = tuned ? REXCVAR_GET(pgr4_native_tune_flare_halo) : 1.0;
  // The cars' are not here (LightFlareFactor): this text is in every replaced shader's source, so that a
  // value changed in it has them all compiled again at the next start.
  char flare[128];
  std::snprintf(flare, sizeof(flare),
                "#define PGR4_TUNE_kFlare %.6f\n#define PGR4_TUNE_kFlareHalo %.6f\n", flare_k,
                flare_halo);
  const std::string defines = std::string(text) + flare;
  return live ? defines + "#define PGR4_WATER_LIVE 1\n" : defines;
}

std::filesystem::path BesideExe(const std::string& dir) {
  std::filesystem::path p(dir);
  if (p.is_absolute()) return p;
  wchar_t exe[MAX_PATH] = {};
  GetModuleFileNameW(nullptr, exe, MAX_PATH);
  return std::filesystem::path(exe).parent_path() / p;
}

// An element of a DXBC input or output signature.
struct SignatureElement {
  std::string name;
  uint32_t semantic_index, system_value, component_type, reg;
  uint8_t mask;
};

// The ISGN/OSGN (or ISG1/OSG1) chunk `fourcc` of a DXBC container.
std::vector<SignatureElement> ReadSignature(const std::vector<uint8_t>& dxbc, const char* fourcc,
                                            const char* fourcc1) {
  std::vector<SignatureElement> out;
  auto u32 = [&](size_t at) {
    uint32_t v = 0;
    if (at + 4 <= dxbc.size()) std::memcpy(&v, dxbc.data() + at, 4);
    return v;
  };
  if (dxbc.size() < 32 || std::memcmp(dxbc.data(), "DXBC", 4)) return out;
  const uint32_t chunks = u32(28);
  for (uint32_t c = 0; c < chunks; ++c) {
    const size_t chunk = u32(32 + 4 * c);
    if (chunk + 8 > dxbc.size()) break;
    const bool v1 = !std::memcmp(dxbc.data() + chunk, fourcc1, 4);
    if (!v1 && std::memcmp(dxbc.data() + chunk, fourcc, 4)) continue;
    const size_t data = chunk + 8;
    const uint32_t count = u32(data);
    const size_t stride = v1 ? 32 : 24;
    for (uint32_t i = 0; i < count; ++i) {
      const size_t e = data + 8 + i * stride + (v1 ? 4 : 0);
      SignatureElement s;
      const uint32_t name = u32(e);
      for (size_t k = data + name; k < dxbc.size() && dxbc[k]; ++k) s.name += char(dxbc[k]);
      s.semantic_index = u32(e + 4);
      s.system_value = u32(e + 8);
      s.component_type = u32(e + 12);
      s.reg = u32(e + 16);
      s.mask = e + 20 < dxbc.size() ? dxbc[e + 20] : 0;
      out.push_back(s);
    }
    break;
  }
  return out;
}

const char* ComponentType(uint32_t t, uint32_t mask_bits) {
  static const char* const f[] = {"float", "float", "float2", "float3", "float4"};
  static const char* const u[] = {"uint", "uint", "uint2", "uint3", "uint4"};
  static const char* const s[] = {"int", "int", "int2", "int3", "int4"};
  const uint32_t n = std::max(1u, mask_bits);
  return t == 1 ? u[n] : t == 2 ? s[n] : f[n];
}

// The prelude of a replacement for `translation`, then the main function (after the file).
bool MakePrelude(const DxbcShader::Translation& translation, std::string* prelude,
                 std::string* main, bool fog_volume, bool fog_shader, bool param_gen,
                 bool interpolators) {
  const auto& shader = static_cast<const DxbcShader&>(translation.shader());
  const std::vector<uint8_t>& binary = translation.translated_binary();
  const std::vector<SignatureElement> in = ReadSignature(binary, "ISGN", "ISG1");
  const std::vector<SignatureElement> out = ReadSignature(binary, "OSGN", "OSG1");
  if (in.empty() || out.empty()) return false;
  const bool motion =
      DxbcShaderTranslator::Modification(translation.modification()).pixel.motion_vectors;

  std::ostringstream p;
  p << "// Generated for pixel shader " << std::hex << std::uppercase << shader.ucode_data_hash()
    << " modification " << translation.modification() << std::dec << "\n";
  p << ShaderTuningDefines();
  // DxbcShaderTranslator::SystemConstants up to color_exp_bias (byte 240).
  // ... and after them the scene's sun, the clock, and for the water its clip transform and the
  // scene's copy (SystemConstantsWithSun).
  p << "cbuffer xe_system_cbuffer : register(b0) {\n"
       "  uint4 xe_system_head[15];\n"
       "  float4 xe_color_exp_bias;\n"
       "  uint4 xe_system_tail["
    << sizeof(DxbcShaderTranslator::SystemConstants) / 16 - 16
    << "];\n"
       "  float4 pgr4_sun_direction;\n"
       "  float4 pgr4_sun_color;\n"
       "  float4 pgr4_time;\n"
       "  float4 pgr4_clip[4];\n"
       "  uint4 pgr4_scene;\n"
       "  float4 pgr4_view[3];\n"
       "  float4 pgr4_camera;\n"
       "  float4 pgr4_wiper[4];\n"
       "  float4 pgr4_wiper_blade;\n"
       "  uint4 pgr4_wiper_mask;\n"
       "  float4 pgr4_shelter;\n"
       "  float4 pgr4_dirt;\n";
  // Only then, so that the other shaders' text (and their cache) stays the same without it.
  // Local change (21/11/2026): the fog's volume after it, for the shaders that read it (only theirs:
  // the others' text, and cache, stay the same).
  if (REXCVAR_GET(pgr4_native_water_live) || fog_volume) p << "  float4 pgr4_water[6];\n";
  if (fog_volume) p << "  float4 pgr4_fog_volume[4];\n";
  p << "};\n";
  const auto& map = shader.constant_register_map();
  const uint32_t floats = map.float_dynamic_addressing ? 256 : std::max(1u, map.float_count);
  p << "cbuffer xe_float_cbuffer : register(b1) { float4 xe_float_constants[" << floats
    << "]; };\n";
  for (uint32_t c = 0; c < 256; ++c) {
    const uint32_t packed = map.GetPackedFloatConstantIndex(c);
    if (packed != UINT32_MAX && packed < floats)
      p << "#define c" << c << " xe_float_constants[" << packed << "]\n";
  }
  // The bool constants (the 256 bits of SHADER_CONSTANT_BOOL; a pixel shader's from 128) and the
  // loop constants.
  p << "cbuffer xe_bool_loop_cbuffer : register(b2) {\n"
       "  uint4 xe_bool_constants[2];\n"
       "  uint4 xe_loop_constants[8];\n"
       "};\n"
       "#define XE_BOOL(n) ((xe_bool_constants[(n) >> 7][((n) >> 5) & 3] >> ((n) & 31)) & 1u)\n";
  p << "cbuffer xe_fetch_cbuffer : register(b3) { uint4 xe_fetch_constants[48]; };\n";
  uint32_t entries = 1;
  for (const auto& tb : shader.GetTextureBindingsAfterTranslation())
    entries = std::max(entries, tb.bindless_descriptor_index + 1);
  for (const auto& sb : shader.GetSamplerBindingsAfterTranslation())
    entries = std::max(entries, sb.bindless_descriptor_index + 1);
  p << "cbuffer xe_descriptor_indices_cbuffer : register(b4) { uint4 xe_descriptor_indices["
    << (entries + 3) / 4 << "]; };\n"
       "#define XE_DESCRIPTOR(i) xe_descriptor_indices[(i) >> 2][(i) & 3]\n"
       "SamplerState xe_samplers[] : register(s0, space0);\n"
       "Texture2DArray<float4> xe_textures_2d[] : register(t0, space1);\n"
       "Texture3D<float4> xe_textures_3d[] : register(t0, space2);\n"
       "TextureCube<float4> xe_textures_cube[] : register(t0, space3);\n";
  for (const auto& sb : shader.GetSamplerBindingsAfterTranslation()) {
    const uint32_t f = sb.fetch_constant;
    p << "#define XE_SAMPLER_TF" << f << " xe_samplers[XE_DESCRIPTOR("
      << sb.bindless_descriptor_index << ")]\n";
    // The 2D and the cube texture at the fetch constant, unsigned if both signs are bound.
    using rex::graphics::xenos::FetchOpDimension;
    for (const FetchOpDimension dim : {FetchOpDimension::k2D, FetchOpDimension::kCube}) {
      const DxbcShader::TextureBinding* tex = nullptr;
      for (const auto& tb : shader.GetTextureBindingsAfterTranslation())
        if (tb.fetch_constant == f && tb.dimension == dim &&
            (!tex || (tex->is_signed && !tb.is_signed)))
          tex = &tb;
      if (!tex) continue;
      const bool cube = dim == FetchOpDimension::kCube;
      p << "#define XE_HAS_" << (cube ? "CUBE" : "TF") << f << " 1\n"
        << "#define XE_" << (cube ? "CUBE" : "TEXTURE") << "_TF" << f << " xe_textures_"
        << (cube ? "cube" : "2d") << "[XE_DESCRIPTOR(" << tex->bindless_descriptor_index
        << ")]\n";
    }
    // A 3D-or-stacked binding: one descriptor, a 3D view for a 3D texture and a 2D array for a
    // stacked one (TextureCache::Get), read as XE_TEXTURE3D_TF<f> or XE_STACKED_TF<f>; which one
    // the fetch constant says (dimension, dword 5 bits 9-10: 2 for 3D), as the translator does.
    for (const auto& tb : shader.GetTextureBindingsAfterTranslation())
      if (tb.fetch_constant == f && tb.dimension == FetchOpDimension::k3DOrStacked &&
          !tb.is_signed) {
        p << "#define XE_HAS_STACKED" << f << " 1\n"
          << "#define XE_STACKED_TF" << f << " xe_textures_2d[XE_DESCRIPTOR("
          << tb.bindless_descriptor_index << ")]\n"
          << "#define XE_TEXTURE3D_TF" << f << " xe_textures_3d[XE_DESCRIPTOR("
          << tb.bindless_descriptor_index << ")]\n"
          << "#define XE_IS_3D_TF" << f << " (((xe_fetch_constants[" << (f * 6 + 5) / 4 << "]["
          << (f * 6 + 5) % 4 << "] >> 9) & 3u) == 2u)\n";
        break;
      }
  }
  p << "#define TEX2D(f, uv) XE_TEXTURE_TF##f.Sample(XE_SAMPLER_TF##f, float3((uv), 0.0))\n"
       "#define TEX2D_LEVEL(f, uv, level) "
       "XE_TEXTURE_TF##f.SampleLevel(XE_SAMPLER_TF##f, float3((uv), 0.0), (level))\n"
       "#define TEX2D_BIAS(f, uv, bias) "
       "XE_TEXTURE_TF##f.SampleBias(XE_SAMPLER_TF##f, float3((uv), 0.0), (bias))\n"
       "#define TEX2D_LAYER(f, uv, layer, level) "
       "XE_TEXTURE_TF##f.SampleLevel(XE_SAMPLER_TF##f, float3((uv), (layer)), (level))\n"
       "#define TEXCUBE(f, dir) XE_CUBE_TF##f.Sample(XE_SAMPLER_TF##f, (dir))\n"
       "#define TEXCUBE_LEVEL(f, dir, level) "
       "XE_CUBE_TF##f.SampleLevel(XE_SAMPLER_TF##f, (dir), (level))\n";

  // The input signature: the guest's interpolators r0..., then the motion vectors' positions.
  uint32_t texcoords = 0;
  for (const SignatureElement& e : in)
    if (e.name == "TEXCOORD") ++texcoords;
  const uint32_t guest = motion ? texcoords - std::min(texcoords, 2u) : texcoords;
  // Local change (20/12/2026, pgr4_native_replace_interpolators): the signature packs the guest's
  // interpolators (DxbcShaderTranslator::StartPixelShader takes the i-th set bit of the mask for
  // register i, and 0 for the registers without one). Where the mask has a hole, the signature is
  // its own structure, and XeInput is filled by register; everywhere else rank and register are the
  // same, and the text, and cache, stay as they were.
  const uint32_t interpolator_mask =
      DxbcShaderTranslator::Modification(translation.modification()).pixel.interpolator_mask;
  const bool packed = interpolators && (interpolator_mask & (interpolator_mask + 1)) != 0 &&
                      uint32_t(std::popcount(interpolator_mask)) == guest;
  if (packed) {
    const uint32_t registers = uint32_t(std::bit_width(interpolator_mask));
    std::ostringstream fields, fill;
    std::string defines;
    p << "struct XeSignature {\n";
    for (uint32_t r = 0; r < registers; ++r) {
      const uint32_t bit = uint32_t(1) << r;
      fields << "  float4 r" << r << ";\n";
      fill << "  i.r" << r << " = ";
      if (interpolator_mask & bit)
        fill << "s.r" << std::popcount(interpolator_mask & (bit - 1)) << ";\n";
      else
        fill << "float4(0.0, 0.0, 0.0, 0.0);\n";
    }
    for (const SignatureElement& e : in) {
      const std::string type =
          e.name == "TEXCOORD" || e.name == "SV_Position" ? "float4"
          : e.name == "SV_IsFrontFace"                    ? "bool"
              : ComponentType(e.component_type, uint32_t(std::popcount(e.mask)));
      const bool guest_register = e.name == "TEXCOORD" && e.semantic_index < guest;
      const std::string field =
          guest_register           ? "r" + std::to_string(e.semantic_index)
          : e.name == "TEXCOORD"   ? "xe_motion" + std::to_string(e.semantic_index - guest)
          : e.name == "SV_Position" ? std::string("pos")
          : e.name == "SV_IsFrontFace" ? std::string("front")
                                       : "xe_in_" + std::to_string(e.reg);
      p << "  " << type << " " << field << " : " << e.name;
      if (e.name == "SV_Position" || e.name == "SV_IsFrontFace")
        p << ";\n";
      else
        p << e.semantic_index << ";\n";
      if (e.name == "SV_Position") defines = "#define XE_HAS_POS 1\n";
      if (guest_register) continue;
      fields << "  " << type << " " << field << ";\n";
      fill << "  i." << field << " = s." << field << ";\n";
    }
    p << "};\nstruct XeInput {\n" << fields.str() << "};\n" << defines
      << "XeInput XeInputOf(XeSignature s) {\n  XeInput i;\n" << fill.str() << "  return i;\n}\n"
      << "#define XE_MOTION_VECTORS " << (motion ? 1 : 0) << "\n#define XE_INTERPOLATORS "
      << registers << "\n";
  } else {
    p << "struct XeInput {\n";
    for (const SignatureElement& e : in) {
      const char* type = ComponentType(e.component_type, uint32_t(std::popcount(e.mask)));
      if (e.name == "TEXCOORD") {
        if (e.semantic_index < guest)
          p << "  float4 r" << e.semantic_index << " : TEXCOORD" << e.semantic_index << ";\n";
        else
          p << "  float4 xe_motion" << e.semantic_index - guest << " : TEXCOORD"
            << e.semantic_index << ";\n";
      } else if (e.name == "SV_Position") {
        p << "  float4 pos : SV_Position;\n#define XE_HAS_POS 1\n";
      } else if (e.name == "SV_IsFrontFace") {
        p << "  bool front : SV_IsFrontFace;\n";
      } else {
        p << "  " << type << " xe_in_" << e.reg << " : " << e.name << e.semantic_index << ";\n";
      }
    }
    p << "};\n#define XE_MOTION_VECTORS " << (motion ? 1 : 0) << "\n";
    p << "#define XE_INTERPOLATORS " << guest << "\n";
  }
  // Local change (20/12/2026, pgr4_native_replace_param_gen): PsParamGen, in the register the game
  // asks for it, the same as DxbcShaderTranslator::StartPixelShader: the pixel's position, x's sign
  // bit set on a polygon's back, z's on a line. Only where the game has it on: the others' text,
  // and cache, stay the same. Not for points (none of the replaced shaders draws any).
  if (const auto pixel = DxbcShaderTranslator::Modification(translation.modification()).pixel;
      param_gen && pixel.param_gen_enable && !pixel.param_gen_point) {
    p << "#define XE_PARAM_GEN_REG " << uint32_t(pixel.param_gen_interpolator)
      << "\nfloat4 XeParamGen(XeInput i) {\n"
         "  const uint flags = xe_system_head[0].x;\n"
         "  float2 at = abs(floor(i.pos.xy) * "
      << fmt::format("{:.9f}", 1.0 / double(std::max(DrawResolutionScale(), 1u)))
      << ");\n  if (((flags >> "
      << uint32_t(DxbcShaderTranslator::kSysFlag_PrimitivePolygonal_Shift)
      << "u) & 1u) != 0u && !i.front) at.x = asfloat(asuint(at.x) | 0x80000000u);\n"
         "  return float4(at, asfloat(((flags >> "
      << uint32_t(DxbcShaderTranslator::kSysFlag_PrimitiveLine_Shift)
      << "u) & 1u) << 31), 0.0);\n}\n";
  }
  // Local change (21/11/2026): the fog laid by each shader, in the files with its hook (XeFog);
  // the others' text, and cache, stay the same.
  if (fog_shader) {
    constexpr size_t kFogAt = offsetof(DxbcShaderTranslator::SystemConstants, fog_shader);
    static_assert(kFogAt >= 256 && kFogAt % 16 == 0);
    std::string fog = R"hlsl(// Local change (21/11/2026, the fog laid by each shader): XeFog, at the game's fog ending (mad D, B,
// T, F) in our HLSL, the same as the translator's DxbcShaderTranslator::EmitVolumetricFog (keep
// them alike): the game's result unless kSysFlag_FogMode is 2 and the volume is made this frame.
#define PGR4_FOG_SHADER(k) asfloat(xe_system_tail[@TAIL@ + (k)])
float4 PgrFogMul(float4 a, float4 b) { return (a == 0.0 || b == 0.0) ? 0.0 : a * b; }
// ch: each component's colour channel (0 red, 1 green, 2 blue), its fog operand's component there
// (21/11/2026, the trees tinted yellow-green: their fog in xy_w, blue in w); XeFogC passes it, XeFog
// the usual xyz. No local named like a constant (c0, c10...): the shaders define those as macros
// (21/11/2026: c0 and c10 here broke 402 of them).
float4 PgrFog(float4 b, float4 t, float4 f, int form, uint4 ch, float4 pos, bool has_pos) {
  float4 game = PgrFogMul(b, t) + f;
  uint mode = (xe_system_head[0].x >> @SHIFT@u) & 3u;
  float4 F0 = PGR4_FOG_SHADER(0), F1 = PGR4_FOG_SHADER(1), F2 = PGR4_FOG_SHADER(2),
         F3 = PGR4_FOG_SHADER(3);
  float4 result = game;
  [branch] if (mode == 2u && F3.w > 0.5 && has_pos) {
  float tg = saturate(form == 3 ? b.x : t.x);
  float z = F1.x / (pos.z * F1.y + F1.z);
  float zc = min(z, F0.x);
  float wn = saturate(zc / F1.w);
  float s = zc >= F1.w ? min(max(log2(zc * 2.0) * F0.y - 1.0, 0.0), 63.0) : 0.0;
  float2 cc = pos.xy * (1.0 / 16.0) - 0.5;
  float2 cell0 = floor(cc);
  float2 fr = cc - cell0;
  int2 cols = int2(F0.zw) - 1;
  int2 xs = clamp(int2(int(cell0.x), int(cell0.x) + 1), 0, cols.x);
  int2 ys = clamp(int2(int(cell0.y), int(cell0.y) + 1), 0, cols.y);
  float sf = floor(s);
  float fz = s - sf;
  int k0 = int(sf), k1 = min(k0 + 1, 63);
  float4 v = 0.0;
  [unroll] for (int n = 0; n < 8; ++n) {
    int ox = n & 1, oy = (n >> 1) & 1, oz = n >> 2;
    float w = (ox ? fr.x : 1.0 - fr.x);
    w = oy ? w * fr.y : w - w * fr.y;
    w = oz ? w * fz : w - w * fz;
    v += xe_textures_3d[8].Load(int4(ox ? xs.y : xs.x, oy ? ys.y : ys.x, oz ? k1 : k0, 0)) * w;
  }
  v.rgb *= wn;
  v.a = (v.a - 1.0) * wn + 1.0;
  if (F0.x < z) {
    int2 cn = min(max(int2(pos.xy * (1.0 / 16.0)), 0), cols);
    float a = xe_textures_2d[9].Load(int4(cn, 0, 0)).x;
    float tv = a * tg;
    v.rgb += F2.rgb * (v.a - tv);
    v.a = tv;
  }
  float ratio = min(v.a / max(tg, 1e-6), tg * 2.0 + 1.0);
  float to = tg * ratio;
  float scale = to < v.a ? (1.0 - to) / max(1.0 - v.a, 1e-4) : 1.0;
  // In the mad's components: the volume's light and the fog colour c10 at each one's channel.
  float3 vl = v.rgb * (scale * F2.w);
  float4 light = float4(vl[ch.x], vl[ch.y], vl[ch.z], vl[ch.w]);
  float4 fog_c10 = float4(F3[ch.x], F3[ch.y], F3[ch.z], F3[ch.w]);
  if (form != 2) light *= fog_c10 > 1e-5 ? f / fog_c10 : 1.0;
  result = form == 1 ? (b + f) * to + light : form == 2 ? b * to + f : light;
  }
  return result;
}
#ifdef XE_HAS_POS
#define XeFog(b, t, f, form) PgrFog((b), (t), (f), (form), uint4(0, 1, 2, 2), i.pos, true)
#define XeFogC(b, t, f, form, ch) PgrFog((b), (t), (f), (form), (ch), i.pos, true)
#else
#define XeFog(b, t, f, form) PgrFog((b), (t), (f), (form), uint4(0, 1, 2, 2), 0.0, false)
#define XeFogC(b, t, f, form, ch) PgrFog((b), (t), (f), (form), (ch), 0.0, false)
#endif
)hlsl";
    const auto put = [&](const char* key, uint32_t value) {
      for (size_t at; (at = fog.find(key)) != std::string::npos;)
        fog.replace(at, std::strlen(key), std::to_string(value));
    };
    put("@TAIL@", uint32_t((kFogAt - 256) / 16));
    put("@SHIFT@", uint32_t(DxbcShaderTranslator::kSysFlag_FogMode_Shift));
    p << fog;
  }
  *prelude = p.str();

  std::ostringstream m;
  m << "\nstruct XeOutput {\n";
  bool color = false, coverage = false;
  for (const SignatureElement& e : out) {
    if (e.name == "SV_Coverage") {  // alpha to coverage: every sample
      m << "  uint xe_coverage : SV_Coverage;\n";
      coverage = true;
      continue;
    }
    if (e.name != "SV_Target") return false;  // depth: not supported
    if (e.semantic_index == 0)
      color = true;
    else if (!motion || e.semantic_index != DxbcShaderTranslator::kMotionVectorRenderTarget)
      return false;  // more color targets: not supported
    m << "  " << (e.semantic_index ? "float2" : "float4") << " o" << e.semantic_index
      << " : SV_Target" << e.semantic_index << ";\n";
  }
  if (!color) return false;
  // Local change (19/11/2026, Tazz: « regarde autour des motos y'a comme un flou bizarre »): the
  // game's alpha test, as the translator does it (dxbc_translator_om.cpp, CompletePixelShader: on
  // the color's alpha before the exponent bias, discarded when it fails; not equal true for NaN).
  // Without it, the replaced draws cut out by their alpha (the bikes' blurred wheels' quads, parts
  // of the riders, the lamps' covers) wrote their whole quads: their alpha 0 there, which the
  // game's motion blur takes for a vehicle (not blurred: a sharp zone around the bikes), and their
  // depth. Only in the variants the translator gives no early depth (depth_stencil_mode: alpha test
  // or alpha to mask possible, ShaderModification in shader_translate.cpp), which then lose the
  // forced early depth too; the other variants' text (and cache) stays the same. Read when the
  // shaders are made.
  using DepthStencilMode = DxbcShaderTranslator::Modification::DepthStencilMode;
  const bool early = DxbcShaderTranslator::Modification(translation.modification())
                         .pixel.depth_stencil_mode == DepthStencilMode::kEarlyHint;
  const bool alpha_test = !early && REXCVAR_GET(pgr4_native_replace_alpha_test);
  m << "};\n" << (coverage || alpha_test ? "" : "[earlydepthstencil]\n")
    << (packed ? "XeOutput main(XeSignature s) {\n  const XeInput i = XeInputOf(s);\n"
               : "XeOutput main(XeInput i) {\n")
    << "  XeOutput o;\n"
       "  const float4 xe_color = Shade(i);\n";
  if (alpha_test) {
    constexpr uint32_t ref = offsetof(DxbcShaderTranslator::SystemConstants, alpha_test_reference);
    static_assert(ref < 240 && ref % 4 == 0);
    m << "  const uint xe_alpha_func = (xe_system_head[0].x >> "
      << uint32_t(DxbcShaderTranslator::kSysFlag_AlphaPassIfLess_Shift) << "u) & 7u;\n"
      << "  if (xe_alpha_func != 7u) {\n"
      << "    const float xe_alpha_ref = asfloat(xe_system_head[" << ref / 16 << "]."
      << "xyzw"[(ref % 16) / 4] << ");\n"
      << "    const bool xe_alpha_pass = xe_alpha_func == 5u\n"
         "        ? xe_color.a != xe_alpha_ref\n"
         "        : ((xe_alpha_func & 1u) != 0u && xe_color.a < xe_alpha_ref) ||\n"
         "          ((xe_alpha_func & 2u) != 0u && xe_color.a == xe_alpha_ref) ||\n"
         "          ((xe_alpha_func & 4u) != 0u && xe_color.a > xe_alpha_ref);\n"
         "    if (!xe_alpha_pass) discard;\n"
         "  }\n";
  }
  m << "  o.o0 = xe_color * xe_color_exp_bias.x;\n";
  if (coverage) m << "  o.xe_coverage = 0xFFFFFFFFu;\n";
  // Local change (16/11/2026): as the translator writes them (dxbc_translator_om.cpp): none for a
  // point behind the camera in the previous frame (w at most 0: an infinite or NaN motion, black
  // blocks in DLSS Frame Generation's frames), any other at most one screen per frame.
  if (motion)
    m << "  float2 xe_now = i.xe_motion0.xy / i.xe_motion0.w;\n"
         "  float2 xe_before = i.xe_motion1.xy / i.xe_motion1.w;\n"
         "  o.o"
      << DxbcShaderTranslator::kMotionVectorRenderTarget
      << " = i.xe_motion1.w >= 1.0 / 1024.0\n"
         "      ? clamp((xe_before - xe_now) * float2(0.5, -0.5), -1.0, 1.0) : float2(0.0, 0.0);\n";
  m << "  return o;\n}\n";
  *main = m.str();
  return true;
}

// Local change (14/12/2026, utf8_paths): the #include "x.hlsli" of a replacement shader opened by
// a wide path in the shader's folder (all the release's includes are there, beside it), for a
// folder D3DCompile's own include handler cannot open (a name outside the ANSI code page).
class BesideInclude : public ID3DInclude {
 public:
  explicit BesideInclude(std::filesystem::path dir) : dir_(std::move(dir)) {}
  HRESULT __stdcall Open(D3D_INCLUDE_TYPE, LPCSTR name, LPCVOID, LPCVOID* data,
                         UINT* bytes) override {
    std::ifstream f(dir_ / rex::to_path(name), std::ios::binary);
    if (!f) return E_FAIL;
    std::string text((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    char* copy = new char[text.size() + 1];
    std::memcpy(copy, text.data(), text.size() + 1);
    *data = copy;
    *bytes = UINT(text.size());
    return S_OK;
  }
  HRESULT __stdcall Close(LPCVOID data) override {
    delete[] static_cast<const char*>(data);
    return S_OK;
  }

 private:
  std::filesystem::path dir_;
};

}  // namespace

std::unordered_map<uint64_t, std::filesystem::file_time_type> ShaderReplacer::List() const {
  std::unordered_map<uint64_t, std::filesystem::file_time_type> out;
  std::error_code ec;
  for (const auto& entry : std::filesystem::directory_iterator(dir_, ec)) {
    const std::string name = rex::path_text(entry.path().filename());
    uint64_t hash = 0;
    char rest[16] = {};
    if (name.size() == 16 + 8 &&
        std::sscanf(name.c_str(), "%16llX%15s", reinterpret_cast<unsigned long long*>(&hash),
                    rest) == 2 &&
        !_stricmp(rest, ".ps.hlsl"))
      out[hash] = entry.last_write_time(ec);
    // The files they include (*.hlsli): the latest write time of any, as kIncludes, so that a
    // change to one compiles every replacement again.
    else if (entry.path().extension() == ".hlsli") {
      const auto time = entry.last_write_time(ec);
      auto [it, added] = out.try_emplace(kIncludes, time);
      if (!added && time > it->second) it->second = time;
    }
  }
  return out;
}

bool ShaderReplacer::IsCarPaint(uint64_t hash) const {
  char name[32];
  std::snprintf(name, sizeof(name), "%016llX.ps.hlsl", static_cast<unsigned long long>(hash));
  char head[800] = {};
  if (std::FILE* f = _wfopen((dir_ / name).c_str(), L"rb")) {
    const size_t got = std::fread(head, 1, sizeof(head) - 1, f);
    std::fclose(f);
    head[got] = 0;
  }
  return std::strstr(head, "car_paint_hooks") != nullptr;
}

bool ShaderReplacer::IsCarShader(uint64_t hash) const {
  char name[32];
  std::snprintf(name, sizeof(name), "%016llX.ps.hlsl", static_cast<unsigned long long>(hash));
  char head[1600] = {};
  if (std::FILE* f = _wfopen((dir_ / name).c_str(), L"rb")) {
    const size_t got = std::fread(head, 1, sizeof(head) - 1, f);
    std::fclose(f);
    head[got] = 0;
  }
  return std::strstr(head, "car_paint_hooks") != nullptr || std::strstr(head, "car_reflect") != nullptr;
}

void ShaderReplacer::Initialize() {
  enabled_ = REXCVAR_GET(pgr4_native_shader_replace) && !OriginalLook();
  dir_ = BesideExe(REXCVAR_GET(pgr4_native_shader_replace_dir));
  auto files = List();
  std::lock_guard<std::mutex> lock(mutex_);
  files_ = std::move(files);
  reflections_ = EnhancedReflections();
  decal_light_off_ = REXCVAR_GET(pgr4_native_decal_light_off) && !OriginalLook();
  dof_scale_taps_ = REXCVAR_GET(pgr4_native_dof_scale_taps);
  param_gen_ = REXCVAR_GET(pgr4_native_replace_param_gen);
  interpolators_ = REXCVAR_GET(pgr4_native_replace_interpolators);
  ClassifyFiles();
  REXLOG_INFO("PGR4 native shaders: {} replacement pixel shaders in {} (reloaded when written)",
              files_.size(), rex::path_text(dir_));
}

std::string ShaderReplacer::TuningDefines() { return ShaderTuningDefines(); }

size_t ShaderReplacer::CachedCount() const {
  std::error_code ec;
  size_t n = 0;
  for (const auto& e : std::filesystem::directory_iterator(dir_ / "cache", ec))
    if (e.path().extension() == ".cso") ++n;
  return n;
}

uint64_t ShaderReplacer::ContentStamp() {
  std::vector<std::pair<uint64_t, int64_t>> files;
  bool enabled, decal_light_off, dof_scale_taps;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    files.reserve(files_.size());
    for (const auto& [hash, time] : files_)
      files.emplace_back(hash, int64_t(time.time_since_epoch().count()));
    enabled = enabled_;
    decal_light_off = decal_light_off_;
    dof_scale_taps = dof_scale_taps_;
  }
  std::sort(files.begin(), files.end());
  const uint64_t h = XXH3_64bits(files.data(), files.size() * sizeof(files[0]));
  const std::string rest = TuningDefines() + (enabled ? "|on" : "|off") + (decal_light_off ? "|decal" : "") +
                           (dof_scale_taps ? "" : "|no_dof_taps") +
                           (param_gen_ ? "" : "|no_param_gen") +
                           (interpolators_ ? "" : "|interpolators_by_rank");
  return XXH3_64bits_withSeed(rest.data(), rest.size(), h);
}

std::vector<std::pair<std::string, std::string>> ShaderReplacer::ContentStampParts() {
  std::vector<std::pair<uint64_t, int64_t>> files;
  bool enabled, decal_light_off, dof_scale_taps;
  {
    std::lock_guard<std::mutex> lock(mutex_);
    files.reserve(files_.size());
    for (const auto& [hash, time] : files_)
      files.emplace_back(hash, int64_t(time.time_since_epoch().count()));
    enabled = enabled_;
    decal_light_off = decal_light_off_;
    dof_scale_taps = dof_scale_taps_;
  }
  std::sort(files.begin(), files.end());
  std::vector<std::pair<std::string, std::string>> parts;
  parts.reserve(files.size() + 5);
  parts.emplace_back("tunings", TuningDefines());
  parts.emplace_back("replacements", enabled ? "on" : "off");
  parts.emplace_back("decal_light_off", decal_light_off ? "1" : "0");
  parts.emplace_back("dof_scale_taps", dof_scale_taps ? "1" : "0");
  parts.emplace_back("param_gen", param_gen_ ? "1" : "0");
  parts.emplace_back("interpolators", interpolators_ ? "1" : "0");
  for (const auto& [hash, time] : files)
    parts.emplace_back(fmt::format("file {:016X}", hash), std::to_string(time));
  return parts;
}

void ShaderReplacer::ClassifyFiles() {
  reflection_files_.clear();
  decal_files_.clear();
  dof_files_.clear();
  fog_volume_files_.clear();
  fog_shader_files_.clear();
  shadow_blend_files_.clear();  // local change (24/11/2026)
  for (const auto& [hash, time] : files_) {
    if (hash == kIncludes) continue;
    char name[32];
    std::snprintf(name, sizeof(name), "%016llX.ps.hlsl", (unsigned long long)hash);
    std::ifstream in(dir_ / name);
    const std::string text((std::istreambuf_iterator<char>(in)), {});
    // The cars' exterior mirrors' (DE108A45B02E2681, supersampled) are theirs too.
    // Not the light flares' (AB2BD72DF7FE8E7A, whose text has "car_"): theirs with ENHANCED EFFECTS off
    // too, all the game's but GRAPHICS's CAR FLARE EFFECT (LightFlareFactor, 23/12/2026).
    if (hash != 0xAB2BD72DF7FE8E7Aull &&
        (hash == 0xDE108A45B02E2681ull || text.find("car_") != std::string::npos ||
         text.find("water_hooks.hlsli") != std::string::npos ||
         text.find("road_reflect_hooks.hlsli") != std::string::npos))
      reflection_files_.insert(hash);
    if (text.find("pgr4_decal_light") != std::string::npos) decal_files_.insert(hash);
    if (text.find("pgr4_dof_scale_taps") != std::string::npos) dof_files_.insert(hash);
    if (text.find("fog_volume_hooks.hlsli") != std::string::npos) fog_volume_files_.insert(hash);
    if (text.find("XeFog") != std::string::npos) fog_shader_files_.insert(hash);
    if (text.find("PGR4_SHADOW_BLEND") != std::string::npos) shadow_blend_files_.insert(hash);
  }
}

void ShaderReplacer::Poll() {
  // A tuning changed (once it held kTuningFrames: a slider being dragged is not compiled at each
  // step): the replaced shaders whose hooks read it compiled again in the background, each one
  // drawn with its current code until its new one is ready (not the game's: no flicker).
  // A weather's change (WaterWeather) is not a slider: compiled at once (pgr4_native_water_weather_at_load).
  const int weather = WaterWeather();
  if (std::string tuning = TuningDefines(); tuning == tuning_) {
    tuning_weather_ = weather;
  } else if (tuning_.empty()) {
    tuning_ = std::move(tuning);
    tuning_weather_ = weather;
  } else {
    const bool weather_changed =
        REXCVAR_GET(pgr4_native_water_weather_at_load) && weather != tuning_weather_;
    const bool fresh = tuning != tuning_wanted_;
    if (fresh) {
      tuning_wanted_ = std::move(tuning);
      tuning_frames_ = 0;
    }
    if (weather_changed || (!fresh && ++tuning_frames_ >= kTuningFrames)) {
      tuning_weather_ = weather;
      // Which hooks the change concerns, by the #defines that differ.
      const auto value = [](const std::string& s, const char* name) {
        const size_t at = s.find(name);
        return at == std::string::npos ? std::string() : s.substr(at, s.find('\n', at) - at);
      };
      const bool road = value(tuning_wanted_, "kRoadNormal ") != value(tuning_, "kRoadNormal ");
      bool cars = false;
      for (const char* name : {"kSunGlint ", "kSunSharpness ", "kRimReflection ", "kGlassReflect ",
                               "kGlassSky ", "kGlassSkyFrom ", "kDropsPaintScale ",
                               "kDropsGlideAngle ", "kDropsStretch ", "kDropsNear ", "kDropsPaintStrength ",
                               "kFrostPaintScale ", "kScratchPaintScale "})
        cars |= value(tuning_wanted_, name) != value(tuning_, name);
      bool wet = false;  // the wet roads' reflection (road_reflect_hooks.hlsli)
      for (const char* name : {"kRoadReflect ", "kRoadBlur ", "kRoadFresnelMin ", "kRoadGrain ",
                               "kRoadPuddles ", "kRoadSheen ", "kRoadReflectLight ",
                               "kRoadBlurLight ", "kRoadFresnelMinLight ", "kRoadGrainLight ",
                               "kRoadPuddlesLight ", "kRoadSheenLight "})
        wet |= value(tuning_wanted_, name) != value(tuning_, name);
      bool water = false;  // the water (water_hooks.hlsli)
      for (const char* name : {"kWaveStrength ", "kWaveSteepness ", "kNoiseShare ", "kWindAngle ",
                               "kWaveSpeed ", "kWaterReflect ", "kWaveSize ",
                               "kHarbourClarity ", "kWaterDistort ", "kHarbourWaves ",
                               "kSunWaves ", "kWaterFog ", "PGR4_WATER_LIVE "})
        water |= value(tuning_wanted_, name) != value(tuning_, name);
      // The final composition's highlights (highlights_hooks.hlsli).
      const bool highlights =
          value(tuning_wanted_, "kHighlights ") != value(tuning_, "kHighlights ") ||
          value(tuning_wanted_, "kBloom ") != value(tuning_, "kBloom ");
      // The light flares (AB2BD72DF7FE8E7A.ps.hlsl).
      const bool flares =
          value(tuning_wanted_, "kFlare ") != value(tuning_, "kFlare ") ||
          value(tuning_wanted_, "kFlareHalo ") != value(tuning_, "kFlareHalo ");
      std::lock_guard<std::mutex> lock(mutex_);
      tuning_ = tuning_wanted_;
      uint32_t queued = 0, stale = 0;
      // A shader compiling now may have read the tunings before this change (Compile reads them
      // when it starts): compiled again once done (pgr4_native_tune_requeue_pending).
      if (REXCVAR_GET(pgr4_native_tune_requeue_pending))
        for (const void* key : pending_) stale += stale_.insert(key).second;
      for (auto& [key, code] : compiled_) {
        if (!code || code->empty() || pending_.count(key)) continue;
        const auto* translation = static_cast<const DxbcShader::Translation*>(key);
        const uint64_t hash = translation->shader().ucode_data_hash();
        char name[32];
        std::snprintf(name, sizeof(name), "%016llX.ps.hlsl", (unsigned long long)hash);
        std::ifstream in(dir_ / name);
        const std::string text((std::istreambuf_iterator<char>(in)), {});
        const bool uses_road = text.find("road_hooks.hlsli") != std::string::npos;
        const bool uses_cars = text.find("car_") != std::string::npos;
        const bool uses_wet = text.find("road_reflect_hooks.hlsli") != std::string::npos;
        const bool uses_water = text.find("water_hooks.hlsli") != std::string::npos;
        const bool uses_highlights = text.find("highlights_hooks.hlsli") != std::string::npos;
        const bool uses_flares = text.find("PGR4_TUNE_kFlare") != std::string::npos;
        if (!((road && uses_road) || (cars && uses_cars) || (wet && uses_wet) ||
              (water && uses_water) || (highlights && uses_highlights) ||
              (flares && uses_flares)))
          continue;
        pending_.insert(key);
        jobs_.push_back({translation, hash, files_epoch_, true});
        ++queued;
      }
      if (queued) {
        if (workers_.empty())
          for (int k = 0; k < 2; ++k) workers_.emplace_back([this] { Work(); });
        jobs_cv_.notify_all();
      }
      REXLOG_INFO("PGR4 native shaders: tunings changed, {} shaders compiled again, {} compiling "
                  "again once done (water weather {}{})",
                  queued, stale, weather, weather_changed ? ", at once" : "");
      return;
    }
  }
  // pgr4_native_shader_replace switched (the overlay), or the enhanced reflections: every replaced
  // shader's pipelines again.
  if (const bool enabled = REXCVAR_GET(pgr4_native_shader_replace) && !OriginalLook(),
      reflections = EnhancedReflections(),
      decal_off = REXCVAR_GET(pgr4_native_decal_light_off) && !OriginalLook(),
      dof_taps = REXCVAR_GET(pgr4_native_dof_scale_taps),
      param_gen = REXCVAR_GET(pgr4_native_replace_param_gen),
      interpolators = REXCVAR_GET(pgr4_native_replace_interpolators);
      enabled != enabled_ || reflections != reflections_ || decal_off != decal_light_off_ ||
      dof_taps != dof_scale_taps_ || param_gen != param_gen_ || interpolators != interpolators_) {
    std::lock_guard<std::mutex> lock(mutex_);
    enabled_ = enabled;
    reflections_ = reflections;
    decal_light_off_ = decal_off;
    dof_scale_taps_ = dof_taps;
    param_gen_ = param_gen;
    interpolators_ = interpolators;
    for (auto& [translation, code] : compiled_) retired_.push_back(std::move(code));
    compiled_.clear();
    ++files_epoch_;
    generation_.fetch_add(1, std::memory_order_acq_rel);
    REXLOG_INFO("PGR4 native shaders: replacements {}, enhanced reflections {}, the face's side {}, "
                "interpolators by {}, the focus's taps {}",
                enabled ? "on" : "off", reflections ? "on" : "off", param_gen ? "given" : "off",
                interpolators ? "register" : "rank",
                dof_taps ? "at the resolution scale" : "the game's");
    return;
  }
  if (!enabled_ || ++poll_ < kPollFrames) return;
  poll_ = 0;
  auto files = List();
  std::lock_guard<std::mutex> lock(mutex_);
  if (files == files_) return;
  for (const auto& [hash, time] : files) {
    auto it = files_.find(hash);
    if (it == files_.end() || it->second != time)
      REXLOG_INFO("PGR4 native shaders: {:016X}.ps.hlsl {}", hash,
                  it == files_.end() ? "added" : "changed: compiled again");
  }
  for (const auto& [hash, time] : files_)
    if (!files.count(hash)) REXLOG_INFO("PGR4 native shaders: {:016X}.ps.hlsl removed", hash);
  files_ = std::move(files);
  ClassifyFiles();
  for (auto& [translation, code] : compiled_) retired_.push_back(std::move(code));
  compiled_.clear();
  ++files_epoch_;
  generation_.fetch_add(1, std::memory_order_acq_rel);
}

// Development (the race loading's probe): Get's reads from the cache, per thread.
static thread_local ShaderReplacer::LookupTally t_lookups;

const ShaderReplacer::LookupTally& ShaderReplacer::ThreadLookups() { return t_lookups; }

bool ShaderReplacer::Prefetch(const DxbcShader::Translation& translation, bool fog_variant) {
  const uint64_t hash = translation.shader().ucode_data_hash();
  {
    // Has and UsesFogShader under the lock: files_ and the classes change with Poll (the draw
    // thread), which this thread does not run on.
    std::lock_guard<std::mutex> lock(mutex_);
    if (!enabled_ || files_.empty() || !files_.count(hash)) return false;
    if (!reflections_ && reflection_files_.count(hash)) return false;
    if (!decal_light_off_ && decal_files_.count(hash)) return false;
    if (!dof_scale_taps_ && dof_files_.count(hash)) return false;
    if (fog_variant && !fog_shader_files_.count(hash)) return false;
  }
  Get(translation);
  return true;
}

const std::vector<uint8_t>* ShaderReplacer::Get(const DxbcShader::Translation& translation) {
  const uint64_t hash = translation.shader().ucode_data_hash();
  {
    std::lock_guard<std::mutex> lock(mutex_);
    if (!enabled_ || !files_.count(hash)) return nullptr;
    if (!reflections_ && reflection_files_.count(hash)) return nullptr;
    if (!decal_light_off_ && decal_files_.count(hash)) return nullptr;
    if (!dof_scale_taps_ && dof_files_.count(hash)) return nullptr;
    auto it = compiled_.find(&translation);
    if (it != compiled_.end()) return it->second->empty() ? nullptr : it->second.get();
    if (pending_.count(&translation)) return nullptr;
  }
  // From the cache at once; otherwise compiled in the background while the game's shader draws.
  const auto t0 = std::chrono::steady_clock::now();
  ULONG64 c0 = 0, c1 = 0;
  QueryThreadCycleTime(GetCurrentThread(), &c0);
  std::vector<uint8_t> cached = Compile(translation, hash, /*cache_only=*/true, &t_lookups);
  {  // development: the race loading's probe (this thread's reads from the cache)
    QueryThreadCycleTime(GetCurrentThread(), &c1);
    LookupTally& t = t_lookups;
    ++t.lookups;
    t.us += uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(
                         std::chrono::steady_clock::now() - t0)
                         .count());
    t.cpu_ns += TicksToNs(c1 - c0);
  }
  std::lock_guard<std::mutex> lock(mutex_);
  if (!cached.empty()) {
    auto& slot = compiled_[&translation];
    if (!slot) slot = std::make_unique<std::vector<uint8_t>>(std::move(cached));
    return slot->empty() ? nullptr : slot.get();
  }
  if (pending_.insert(&translation).second) {
    jobs_.push_back({&translation, hash, files_epoch_});
    if (workers_.empty())
      // Local change (pgr4 project): the launcher's precompile step has nothing to leave the CPU to.
      for (int k = 0, n = REXCVAR_GET(pgr4_native_precompile)
                              ? std::max(2, int(std::thread::hardware_concurrency()) - 2)
                              : std::clamp(int(std::thread::hardware_concurrency()) / 2, 2, 8);
           k < n; ++k)
        workers_.emplace_back([this] { Work(); });
    jobs_cv_.notify_one();
  }
  return nullptr;
}

void ShaderReplacer::Work() {
  for (;;) {
    Job job;
    {
      std::unique_lock<std::mutex> lock(mutex_);
      jobs_cv_.wait(lock, [this] { return stopping_ || !jobs_.empty(); });
      if (stopping_) return;
      job = jobs_.front();
      jobs_.pop_front();
    }
    std::unique_ptr<std::vector<uint8_t>> code;
    {
      HangMark hang_mark(HangWhat::kHlslCompile, job.hash);  // local change: the freeze probe
      // Development (05/12/2026): Compiles()' tallies.
      ++compiles_active_;
      const auto t0 = std::chrono::steady_clock::now();
      ULONG64 c0 = 0, c1 = 0;
      QueryThreadCycleTime(GetCurrentThread(), &c0);
      code = std::make_unique<std::vector<uint8_t>>(Compile(*job.translation, job.hash));
      QueryThreadCycleTime(GetCurrentThread(), &c1);
      const uint64_t wall = uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(
                                         std::chrono::steady_clock::now() - t0)
                                         .count());
      --compiles_active_;
      ++compiles_done_;
      compile_wall_us_ += wall;
      compile_cpu_us_ += TicksToNs(c1 - c0) / 1000;
      for (uint64_t top = compile_max_us_.load();
           wall > top && !compile_max_us_.compare_exchange_weak(top, wall);) {
      }
    }
    std::lock_guard<std::mutex> lock(mutex_);
    pending_.erase(job.translation);
    const bool stale = stale_.erase(job.translation) > 0;  // a tuning changed while it compiled
    if (job.epoch != files_epoch_) continue;  // reloaded meanwhile: compiled again on demand
    auto& slot = compiled_[job.translation];
    if (!slot) {
      slot = std::move(code);
    } else if (job.replace && !code->empty()) {
      retired_.push_back(std::move(slot));
      slot = std::move(code);
    }
    // Local change (pgr4 project): only a tuning's compile (replacing code pipelines were made
    // with) makes the replaced pipelines again. A first compile is picked up by the pipelines
    // waiting for it (draw.cpp: Pipeline::awaiting_hlsl); counting up here at each one remade
    // every replaced shader's pipelines hundreds of times while a hooks file compiled.
    if (job.replace) generation_.fetch_add(1, std::memory_order_acq_rel);
    // Its code made with the tunings before the last change: compiled again with the current ones.
    if (stale && pending_.insert(job.translation).second) {
      jobs_.push_back({job.translation, job.hash, files_epoch_, true});
      jobs_cv_.notify_one();
      REXLOG_INFO("PGR4 native shaders: {:016X} compiled again (a tuning changed while it compiled)",
                  job.hash);
    }
  }
}

ShaderReplacer::CompileTally ShaderReplacer::Compiles() {
  CompileTally t;
  t.done = compiles_done_.load(std::memory_order_relaxed);
  t.wall_us = compile_wall_us_.load(std::memory_order_relaxed);
  t.cpu_us = compile_cpu_us_.load(std::memory_order_relaxed);
  t.max_wall_us = compile_max_us_.load(std::memory_order_relaxed);
  t.active = compiles_active_.load(std::memory_order_relaxed);
  std::lock_guard<std::mutex> lock(mutex_);
  t.queued = jobs_.size();
  return t;
}

ShaderReplacer::~ShaderReplacer() {
  {
    std::lock_guard<std::mutex> lock(mutex_);
    stopping_ = true;
  }
  jobs_cv_.notify_all();
  for (std::thread& t : workers_) t.join();
}

// pgr4_native_shader_replace_fast_lookup: a whole file in one read (false: none, or not all of it).
template <class Bytes>
static bool ReadWhole(const std::filesystem::path& path, Bytes& out) {
  std::FILE* f = _wfopen(path.c_str(), L"rb");
  if (!f) return false;
  bool ok = false;
  if (_fseeki64(f, 0, SEEK_END) == 0) {
    const int64_t size = _ftelli64(f);
    if (size >= 0 && _fseeki64(f, 0, SEEK_SET) == 0) {
      out.resize(size_t(size));
      ok = std::fread(out.data(), 1, out.size(), f) == out.size();
    }
  }
  std::fclose(f);
  return ok;
}

std::vector<uint8_t> ShaderReplacer::Compile(const DxbcShader::Translation& translation,
                                             uint64_t hash, bool cache_only, LookupTally* parts) {
  std::vector<uint8_t> code;
  // pgr4_native_shader_replace_fast_lookup: a cache-only lookup's (Get's) files read in one piece,
  // the included files' hash kept for the epoch.
  const bool fast = cache_only && REXCVAR_GET(pgr4_native_shader_replace_fast_lookup);
  auto tp = std::chrono::steady_clock::now();
  const auto part = [&](uint64_t LookupTally::*field) {  // development: the probe's parts
    const auto now = std::chrono::steady_clock::now();
    if (parts)
      parts->*field +=
          uint64_t(std::chrono::duration_cast<std::chrono::microseconds>(now - tp).count());
    tp = now;
  };

  char file[32];
  std::snprintf(file, sizeof(file), "%016llX.ps.hlsl", static_cast<unsigned long long>(hash));
  const std::filesystem::path path = dir_ / file;
  std::string body;
  if (fast) {
    if (!ReadWhole(path, body)) body.clear();
  } else {
    std::ifstream f(path, std::ios::binary);
    body.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
  }
  part(&LookupTally::body_us);
  std::string prelude, main;
  if (body.empty() ||
      !MakePrelude(translation, &prelude, &main, UsesFogVolume(hash), UsesFogShader(hash),
                   param_gen_.load(std::memory_order_relaxed),
                   interpolators_.load(std::memory_order_relaxed))) {
    REXLOG_WARN("PGR4 native shaders: {:016X} modification {:016X}: {} (not replaced)", hash,
                translation.modification(),
                body.empty() ? "empty file" : "unsupported translation");
    return code;
  }
  // Local change (20/12/2026): the replaced shaders that the game gives PsParamGen, named once each
  // time their code is looked for, with what they get; FAULT: one whose file does not take it.
  if (const auto pixel = DxbcShaderTranslator::Modification(translation.modification()).pixel;
      pixel.param_gen_enable && cache_only) {
    const bool given = prelude.find("XE_PARAM_GEN_REG") != std::string::npos;
    const bool taken = body.find("XeParamGen(i)") != std::string::npos;
    REXLOG_INFO("PGR4 native shaders: {:016X} modification {:016X}: the face's side in r{}: {}{}",
                hash, translation.modification(), uint32_t(pixel.param_gen_interpolator),
                given && taken ? "given" : "0, the front always",
                taken && !pixel.param_gen_point ? "" : " FAULT: not taken by the replacement");
  }
  if (const uint32_t mask = DxbcShaderTranslator::Modification(translation.modification())
                                .pixel.interpolator_mask;
      (mask & (mask + 1)) != 0 && cache_only)
    REXLOG_INFO("PGR4 native shaders: {:016X} modification {:016X}: interpolators {:04X}, by {}",
                hash, translation.modification(), mask,
                prelude.find("XeInputOf") != std::string::npos ? "register"
                : interpolators_.load(std::memory_order_relaxed) ? "rank FAULT"
                                                                 : "rank");
  // The file's full path names it, so that its #include "x.hlsli" are found beside it.
  // Local change (14/12/2026, utf8_paths): D3DCompile reads that name in the ANSI code page. A
  // folder with a character outside it (generic_string() throws) is named in UTF-8 instead and
  // its includes are opened here, beside the file (BesideInclude); any other, as before.
  std::string where;
  bool beside_include = false;
  try {
    where = path.generic_string();
  } catch (const std::system_error&) {
    if (!rex::utf8_paths()) throw;
    where = rex::path_to_utf8(path);
    std::replace(where.begin(), where.end(), '\\', '/');
    beside_include = true;
  }
  const std::string source =
      prelude + "#line 1 \"" + where + "\"\n" + body + "\n#line 1 \"main\"\n" + main;
  // The bytecode of this source and of the files it may include (*.hlsli) from an earlier run:
  // <dir>\cache\<key>.cso.
  uint64_t key = XXH3_64bits(source.data(), source.size());
  part(&LookupTally::prelude_us);
  // The included files, hashed after the source (XXH3 seeded with the key so far): their texts
  // kept for the epoch (pgr4_native_shader_replace_fast_lookup), else the folder scanned and each
  // read, as before.
  std::shared_ptr<const std::vector<std::string>> texts;
  uint64_t epoch = 0;
  if (fast) {
    std::lock_guard<std::mutex> lock(mutex_);
    epoch = files_epoch_;
    if (include_texts_ && includes_epoch_ == epoch) texts = include_texts_;
  }
  if (texts) {
    if (parts) ++parts->includes_kept;
  } else {
    auto read = std::make_shared<std::vector<std::string>>();
    std::error_code ec;
    std::vector<std::filesystem::path> includes;
    for (const auto& entry : std::filesystem::directory_iterator(dir_, ec))
      if (entry.path().extension() == ".hlsli") includes.push_back(entry.path());
    std::sort(includes.begin(), includes.end());
    for (const auto& include : includes) {
      std::ifstream in(include, std::ios::binary);
      read->emplace_back(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    }
    texts = read;
    if (fast) {  // kept unless a reload came meanwhile
      std::lock_guard<std::mutex> lock(mutex_);
      if (files_epoch_ == epoch) {
        include_texts_ = texts;
        includes_epoch_ = epoch;
      }
    }
  }
  for (const std::string& text : *texts) key = XXH3_64bits_withSeed(text.data(), text.size(), key);
  part(&LookupTally::includes_us);
  char cached_name[32];
  std::snprintf(cached_name, sizeof(cached_name), "%016llX.cso",
                static_cast<unsigned long long>(key));
  const std::filesystem::path cached = dir_ / "cache" / cached_name;
  if (fast) {
    if (ReadWhole(cached, code) && !code.empty()) {
      part(&LookupTally::cso_us);
      return code;
    }
    code.clear();
  } else {
    std::ifstream in(cached, std::ios::binary);
    if (in) {
      code.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
      if (!code.empty()) {
        part(&LookupTally::cso_us);
        return code;
      }
    }
  }
  part(&LookupTally::cso_us);
  if (cache_only) return code;
  const pD3DCompile compile = D3DCompiler();
  Microsoft::WRL::ComPtr<ID3DBlob> blob, errors;
  BesideInclude beside(path.parent_path());
  if (!compile || FAILED(compile(source.data(), source.size(), where.c_str(), nullptr,
                                 beside_include ? static_cast<ID3DInclude*>(&beside)
                                                : D3D_COMPILE_STANDARD_FILE_INCLUDE,
                                 "main",
                                 "ps_5_1",
                                 D3DCOMPILE_OPTIMIZATION_LEVEL3 |
                                     D3DCOMPILE_ENABLE_UNBOUNDED_DESCRIPTOR_TABLES,
                                 0, &blob, &errors))) {
    REXLOG_ERROR("PGR4 native shaders: {} failed to compile: {}", file,
                 errors ? static_cast<const char*>(errors->GetBufferPointer()) : "no compiler");
    failures_.fetch_add(1, std::memory_order_relaxed);
    last_failure_.store(hash, std::memory_order_relaxed);
    std::ofstream(dir_ / (std::string(file) + ".generated.txt")) << source;
    return code;
  }
  const auto* b = static_cast<const uint8_t*>(blob->GetBufferPointer());
  code.assign(b, b + blob->GetBufferSize());
  {
    std::error_code ec;
    std::filesystem::create_directories(cached.parent_path(), ec);
    std::ofstream out(cached, std::ios::binary);
    out.write(reinterpret_cast<const char*>(code.data()), std::streamsize(code.size()));
  }
  REXLOG_INFO("PGR4 native shaders: {} replaces modification {:016X}{}", file,
              translation.modification(),
              DxbcShaderTranslator::Modification(translation.modification()).pixel.motion_vectors
                  ? " (with motion vectors)"
                  : "");
  return code;
}

}  // namespace pgr4::native
