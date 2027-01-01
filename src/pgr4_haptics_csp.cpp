// Local addition (06/12/2026 14:00, issue 43): see pgr4_haptics_csp.h. The game's audio engine as
// read (work/audit_audio, work/rea):
// - ObjectManager_RenderAll 82803D88 (r3 the manager): one 256-sample block (48 kHz) of every
//   instance at each call; its instances from manager +4, the next at +0x4C; skipped when +0x28
//   (inactive) or +0x29 (muted); +0x24 the graph, +0x2C the state base, +0x30 the node base.
// - A graph (vtable 0x82226AC0): +4 its name, +0xC its records, +0x2C its components, +0x34 their
//   count. A component: +0 its vtable, +4 its name, +0xC its record, +0x10 its state offset, +0x1C
//   its inputs (records of 16 bytes: the source component first), +0x20 a mixer's node offset, +0x18
//   an output's node offset.
// - A mono-to-mono mixer's node (types 5-8 by its inputs: 4, 16, 32, 256; render 827FD768,
//   827FC828, 827FB8E8, 827FE6C0): rendered once a block (+0x10 against the block's stamp at ctx+4),
//   it renders each input (its node at the node base + an offset), then clears its own buffer and
//   adds each input that produced (+0xD) times its gain (written by its Update 82836568: input gain x
//   master); so right after it, its inputs' buffers and its own are whole. A buffer: ctx+0x18 (the
//   shared pool) + (node+8 & 0x3FFFFFFF) x 4, 256 big-endian floats.
// - The focused vehicle: its graph's ParameterIn FocusVehicle at 1. Its wheels: each wheel graph's
//   output WheelMonoMixerOutput adds into the vehicle's input WheelMonoMixerInput (its accumulator at
//   the vehicle's state + that component's state offset; the output's node +0x3C points at it). A
//   wheel's index: its ParameterIn WheelStartOffset, set at its creation (826A34A0) to 0, 0.5, 0.25,
//   0.75 for the physics' wheels 0-3 (the car's wheel array, 0x170 apart, as the haptics read it).
#include "pgr4_haptics_csp.h"

#include <fmt/format.h>
#include <rex/hook.h>
#include <rex/ppc/context.h>
#include <rex/ppc/func.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstring>
#include <functional>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>


REX_EXTERN(__imp__sub_82803D88);
REX_EXTERN(__imp__sub_827FD768);
REX_EXTERN(__imp__sub_827FC828);
REX_EXTERN(__imp__sub_827FB8E8);
REX_EXTERN(__imp__sub_827FE6C0);

namespace pgr4_csp {
namespace {

constexpr uint32_t kVtMonoToMono = 0x82226950u;
constexpr uint32_t kVtParameterIn = 0x82223048u;
constexpr uint32_t kVtMonoAudioInput = 0x82226250u;
// The game's mix: the classes on the way from a tapped mixer to the graph's dry output
// (work/audit_audio/graphs/tools/types.tsv; RAPPORT_GRAPHES.md §2).
constexpr uint32_t kVtMonoToSurround = 0x82223FF0u;      // 0x3F, update 82821360
constexpr uint32_t kVtSurroundToSurround = 0x822264E0u;  // 0x45, update 82833388
constexpr uint32_t kVtRolloff = 0x82225568u;             // 0x16, output 8282F738: its value at state+0
constexpr uint32_t kVtProduct = 0x82225AE0u;             // 0x20, output 82831CD0: its value at state+0
constexpr uint32_t kVtSurroundAudioInput = 0x82226450u;  // 0x10
constexpr uint32_t kVtMonoAudioOutput = 0x82226A48u;     // 0x0D: record +4 the source mixer
constexpr uint32_t kVtSurroundAudioOutput = 0x822263D8u; // 0x11: record +4 the source mixer
const char* const kFamNames[kFams] = {"engine", "gear", "limiter", "collision", "scrape car",
                                      "scrape track", "skid", "wheel", "bodywork"};
const char* const kChanNames[kChans] = {"engine", "gear", "limiter", "collision", "scrape car",
                                        "scrape track", "skid L", "skid R", "wheel L", "wheel R",
                                        "bodywork L", "bodywork R"};
// A mixer node's gains and inputs (flag, node offset) by its type 5-8.
constexpr uint32_t kGains[9] = {0, 0, 0, 0, 0, 160, 208, 272, 1168};
constexpr uint32_t kPairs[9] = {0, 0, 0, 0, 0, 176, 272, 400, 2192};

const uint8_t* GP(const uint8_t* base, uint32_t a) {
  return base + a + (a >= 0xE0000000u ? 0x1000u : 0u);
}
uint32_t U32(const uint8_t* base, uint32_t a) {
  const uint8_t* p = GP(base, a);
  return uint32_t(p[0]) << 24 | uint32_t(p[1]) << 16 | uint32_t(p[2]) << 8 | p[3];
}
uint32_t U16(const uint8_t* base, uint32_t a) {
  const uint8_t* p = GP(base, a);
  return uint32_t(p[0]) << 8 | p[1];
}
float F32(const uint8_t* base, uint32_t a) { return std::bit_cast<float>(U32(base, a)); }
bool Ok(uint32_t a) { return a >= 0x40000000u && a < 0xFFFF0000u; }
std::string Str(const uint8_t* base, uint32_t a) {
  std::string s;
  if (!Ok(a)) return s;
  const uint8_t* p = GP(base, a);
  for (int i = 0; i < 64 && p[i] >= 0x20 && p[i] < 0x7F; ++i) s += char(p[i]);
  return s;
}
float Fin(float v) { return std::isfinite(v) ? v : 0.0f; }
float Lerp(float a, float b, float u) { return a + (b - a) * u; }

// ---- The graphs, read once each ----
struct Tap {
  uint8_t input;  // its index in the mixer
  uint8_t fam;
  int8_t mo;      // pgr4_haptics_motor_sounds: its class (Mo), -1 none
};
// The game's mix: one stage after a tapped mixer, as the game's own mixers compute it.
// A control triplet (u32 source, u32 output, f32 default; RAPPORT_GRAPHES.md §1.3): kind 0 its
// default (no source), 1 a Rolloff's or a Product's output 0 (cached at its state + 0 for the tick,
// 8282F738 / 82831CD0), 2 another source (not read: counted).
struct Trip {
  uint32_t addr = 0, state_off = 0;
  uint8_t kind = 0;
};
// kind 0 a mono-to-mono mixer: its node's gain for that input (input x master, Update 82836568);
// kind 1 a surround-to-surround mixer: the diagonal of its node's matrix for that input (input x
// master, 0 when muted; node +544, +2800 more when the node's type is 27; 100 bytes an input;
// Update 82833388); kind 2 a mono-to-surround mixer: its input's triplet x its master triplet, 0 when
// muted (state +52), without the speakers' panning (Update 82821360: the pan and its angle term
// depend on the output's speakers, as stereo / 5.1 / surround).
struct Hop {
  uint8_t kind = 0, type = 5, input = 0;
  uint32_t node_off = 0, state_off = 0;
  Trip gain, master;
  uint32_t comp = 0;  // the graph's component (probe: its name)
};
using Path = std::vector<Hop>;

struct MixerInfo {
  uint32_t idx = 0, gp_idx = 0;
  std::vector<Path> down;      // game mix: its output (a wheel's: its WheelMonoMixer's) to the dry output
  uint32_t node_off = 0;
  uint8_t type = 5;
  int self_fam = -1;          // the mixer's own output is a family (a vehicle's)
  int self_mo = -1;           // pgr4_haptics_motor_sounds: its class (Mo), -1 none
  std::vector<Tap> taps;      // inputs that are a family
  bool gp = false;            // a wheel's: the mixer it feeds (its gain there applies)
  uint32_t gp_node_off = 0;
  uint8_t gp_type = 5, gp_input = 0;
};
struct GraphInfo {
  uint32_t arr = 0, count = 0;
  int kind = 0;               // 0 other, 1 vehicle, 2 wheel
  std::string name;
  uint32_t focus_off = 0, accin_off = 0;     // a vehicle's FocusVehicle, WheelMonoMixerInput
  uint32_t out_node_off = 0, start_off = 0;  // a wheel's WheelMonoMixerOutput, WheelStartOffset
  std::vector<MixerInfo> mixers;
  uint32_t taps = 0;
  // Game mix: a vehicle's WheelSurroundMixerInput to its CarSurroundMixerOutput (its wheels' share
  // there), and its CameraPreset input (the preset the game sets, camera_doppler.md §3).
  std::vector<Path> wheel_in;
  bool cam = false;
  uint32_t cam_off = 0;
  bool target = false;  // the dry output found (vehicle CarSurroundMixerOutput, wheel WheelSurroundMixerOutput)
  uint32_t rec = 0;                // the graph's record (graph + 0xC) when analyzed (probe)
  std::vector<std::string> names;  // its components' names (probe)
};
uint8_t TypeOf(uint32_t inputs) { return inputs <= 4 ? 5 : inputs <= 16 ? 6 : inputs <= 32 ? 7 : 8; }
int SelfFam(const std::string& n) {
  if (n == "EngineMonoMixer" || n == "ExhaustMixer") return kEngine;
  if (n == "ExhaustPopMixer" || n == "ExhaustPop_LMixer" || n == "ExhaustPop_RMixer") return kLimiter;
  if (n == "ScrapeMonoMixer" || n == "BikeScrapeMonoMixer") return kScrapeCar;
  if (n == "GroundScrapeMonoMixer") return kScrapeTrack;
  if (n == "CollisionCarMonoMixer" || n == "CarPartCollisionMonoMixer" ||
      n == "CollisionBikeMonoMixer" || n == "BikePartMonoMixer")
    return kCollision;
  return -1;
}
// pgr4_haptics_motor_sounds: a vehicle mixer's class (the crashes, the scrapes, the exhaust pops).
int SelfMo(const std::string& n) {
  if (n == "ExhaustPopMixer" || n == "ExhaustPop_LMixer" || n == "ExhaustPop_RMixer") return kMoPop;
  if (n == "ScrapeMonoMixer" || n == "BikeScrapeMonoMixer" || n == "GroundScrapeMonoMixer") return kMoScrape;
  if (n == "CollisionCarMonoMixer" || n == "CarPartCollisionMonoMixer" ||
      n == "CollisionBikeMonoMixer" || n == "BikePartMonoMixer")
    return kMoCrash;
  return -1;
}
// pgr4_haptics_motor_sounds: a wheel sound's class (Wheel_Dry.txt's names: SuspensionSound,
// BigStoneSound, SmallStoneSound, PavingStoneSound, MetalPlateSound, ManholeSound,
// RidgedGutterSound, BridgeMetalJointSound, *_Skid*_Sound); the skids are the front's here, the
// rear's by the wheel when added; the rumble strip's knocks (RumbleStripSound, Wheel_Dry #0CE: a
// one-shot per stripe, RumbleStripTimer at the wheel's speed; pgr4_haptics_motor_strips); the roads'
// rolling (pgr4_haptics_motor_road, 08/12/2026). Not: the brakes, the spins.
int WheelMo(const std::string& n) {
  if (n == "RumbleStripSound") return kMoStrip;
  if (n.find("Skid") != std::string::npos) return kMoSkidFront;
  // The rough surfaces' rolling (Tazz, 07/12/2026: grass, gravel, cobbles); not the roads'.
  if (n == "Grass_Road_Sound" || n == "Gravel_Road_Sound") return kMoRough;
  if (n == "Cobbles_Road_Sound") return kMoCobbles;  // in kMoRough too (AddBuf)
  // The roads' rolling (Tazz, 08/12/2026: « ajoutes les mais fait en sorte que je puisse le régler a
  // chaud »): the wheel graphs' other *_Road_Sound (Wheel_Dry / _Wet / _VeryWet / _Snow / _NurbSnow,
  // BikeWheel_*: each a MonoLoopingSound at its volume by the ground speed).
  if (n == "Asphalt_Road_Sound" || n == "Concrete_Road_Sound" || n == "Tarmac_Road_Sound" ||
      n == "Sandy_Road_Sound" || n == "Snow_Road_Sound" || n == "MetalPlate_Road_Sound" ||
      n == "Spray_Road_Sound")
    return kMoRoad;
  if (n.find("Suspension") != std::string::npos) return kMoLanding;
  for (const char* k : {"Stone", "Manhole", "Gutter", "Joint", "MetalPlateSound"})
    if (n.find(k) != std::string::npos) return kMoSurface;
  return -1;
}
int VehicleInputFam(const std::string& n) {
  if (n == "UpGearSound" || n == "DownGearSound") return kGear;
  if (n == "LeftExhaustBounceMonoMixer" || n == "RightExhaustBounceMonoMixer") return kEngine;
  return -1;
}
int WheelFam(const std::string& n) {
  if (n.find("Skid") != std::string::npos || n.find("Spin") != std::string::npos) return kSkid;
  for (const char* k : {"Suspension", "RumbleStrip", "Stone", "Manhole", "Gutter", "Joint",
                        "MetalPlateSound", "PavingStone"})
    if (n.find(k) != std::string::npos) return kBodywork;
  return kWheel;
}
GraphInfo Analyze(const uint8_t* base, uint32_t graph) {
  GraphInfo g;
  g.count = U32(base, graph + 0x34);
  g.arr = U32(base, graph + 0x2C);
  g.name = Str(base, U32(base, graph + 4));
  const uint32_t rec = U32(base, graph + 0xC);
  g.rec = rec;
  if (g.count == 0 || g.count > 4096 || !Ok(g.arr) || !Ok(rec)) return g;
  std::vector<uint32_t> comp(g.count), vt(g.count);
  std::vector<std::string> name(g.count);
  int focus = -1, accin = -1, out = -1, start = -1;
  for (uint32_t i = 0; i < g.count; ++i) {
    comp[i] = U32(base, g.arr + 4 * i);
    if (!Ok(comp[i])) return g;
    vt[i] = U32(base, comp[i]);
    name[i] = Str(base, U32(base, comp[i] + 4));
    if (name[i] == "FocusVehicle" && vt[i] == kVtParameterIn) focus = int(i);
    else if (name[i] == "WheelMonoMixerInput" && vt[i] == kVtMonoAudioInput) accin = int(i);
    else if (name[i] == "WheelMonoMixerOutput") out = int(i);
    else if (name[i] == "WheelStartOffset" && vt[i] == kVtParameterIn) start = int(i);
  }
  g.names = name;
  if (focus >= 0 && accin >= 0) {
    g.kind = 1;
    g.focus_off = U32(base, comp[focus] + 0x10);
    g.accin_off = U32(base, comp[accin] + 0x10);
  } else if (out >= 0 && start >= 0) {
    g.kind = 2;
    g.out_node_off = U32(base, comp[out] + 0x18);
    g.start_off = U32(base, comp[start] + 0x10);
  } else {
    return g;
  }
  // Every mono-to-mono mixer: its inputs' sources.
  struct M {
    uint32_t idx;
    std::vector<uint32_t> src;
  };
  std::vector<M> all;
  for (uint32_t i = 0; i < g.count; ++i) {
    if (vt[i] != kVtMonoToMono) continue;
    const uint32_t n = U32(base, rec + U32(base, comp[i] + 0xC) + 0x14);
    if (n == 0 || n > 256) continue;
    const uint32_t in = rec + U32(base, comp[i] + 0x1C);
    M m{i, {}};
    for (uint32_t j = 0; j < n; ++j) m.src.push_back(U32(base, in + 16 * j));
    all.push_back(std::move(m));
  }
  for (const M& m : all) {
    MixerInfo mi;
    mi.idx = m.idx;
    mi.node_off = U32(base, comp[m.idx] + 0x20);
    mi.type = TypeOf(uint32_t(m.src.size()));
    if (g.kind == 1) {
      mi.self_fam = SelfFam(name[m.idx]);
      mi.self_mo = SelfMo(name[m.idx]);
    }
    for (size_t j = 0; j < m.src.size(); ++j) {
      const uint32_t s = m.src[j];
      if (s >= g.count) continue;
      int f = -1, mo = -1;
      if (g.kind == 1) {
        f = VehicleInputFam(name[s]);
      } else if (vt[s] != kVtMonoToMono) {
        f = WheelFam(name[s]);
        mo = WheelMo(name[s]);
      }
      if (f >= 0) mi.taps.push_back({uint8_t(j), uint8_t(f), int8_t(mo)});
    }
    if (mi.self_fam < 0 && mi.taps.empty()) continue;
    if (g.kind == 2)  // the mixer this one feeds (WheelMonoMixer): its gain and master apply
      for (const M& p : all)
        for (size_t j = 0; j < p.src.size(); ++j)
          if (p.src[j] == m.idx && !mi.gp) {
            mi.gp = true;
            mi.gp_idx = p.idx;
            mi.gp_node_off = U32(base, comp[p.idx] + 0x20);
            mi.gp_type = TypeOf(uint32_t(p.src.size()));
            mi.gp_input = uint8_t(j);
          }
    g.taps += uint32_t(mi.taps.size()) + (mi.self_fam >= 0 ? 1u : 0u);
    g.mixers.push_back(std::move(mi));
  }
  // The game's mix: every way from each tapped mixer to the graph's dry
  // output, through mixers of the three kinds (the reverb and tunnel sends end at other outputs).
  // The output: an AudioOutput's record +4 is its source mixer (RAPPORT_GRAPHES.md §2, 0x0D/0x11).
  const std::string out_name = g.kind == 1 ? "CarSurroundMixerOutput" : "WheelSurroundMixerOutput";
  uint32_t target = ~0u;
  for (uint32_t i = 0; i < g.count; ++i) {
    if (name[i] == out_name && (vt[i] == kVtSurroundAudioOutput || vt[i] == kVtMonoAudioOutput))
      target = U32(base, rec + U32(base, comp[i] + 0xC) + 4);
    if (g.kind == 1 && name[i] == "CameraPreset" && vt[i] == kVtParameterIn) {
      g.cam = true;
      g.cam_off = U32(base, comp[i] + 0x10);
    }
  }
  g.target = target < g.count;
  if (!g.target) return g;
  // A component's consumers (mixer, input). Inputs: records of 16 bytes at the record + comp+0x1C,
  // the source first; their count at the record +0x14 (0x3D, 0x45) or +0x38 (0x3F, 82821914).
  std::vector<std::vector<std::pair<uint32_t, uint8_t>>> users(g.count);
  for (uint32_t k = 0; k < g.count; ++k) {
    const uint32_t r = rec + U32(base, comp[k] + 0xC);
    uint32_t n = 0;
    if (vt[k] == kVtMonoToMono || vt[k] == kVtSurroundToSurround) n = U32(base, r + 0x14);
    else if (vt[k] == kVtMonoToSurround) n = U32(base, r + 0x38);
    else continue;
    if (n == 0 || n > 256) continue;
    const uint32_t in = rec + U32(base, comp[k] + 0x1C);
    for (uint32_t j = 0; j < n; ++j) {
      const uint32_t s = U32(base, in + 16 * j);
      if (s < g.count) users[s].push_back({k, uint8_t(j)});
    }
  }
  const auto trip = [&](uint32_t addr) {
    Trip t;
    t.addr = addr;
    const uint32_t s = U32(base, addr);
    if (s == 0xFFFFFFFFu) {
      t.kind = 0;
    } else if (s < g.count && (vt[s] == kVtRolloff || vt[s] == kVtProduct) && U32(base, addr + 4) == 0) {
      t.kind = 1;
      t.state_off = U32(base, comp[s] + 0x10);
    } else {
      t.kind = 2;
    }
    return t;
  };
  const auto hop = [&](uint32_t k, uint8_t j) {
    Hop h;
    h.input = j;
    h.comp = k;
    h.node_off = U32(base, comp[k] + 0x20);
    h.state_off = U32(base, comp[k] + 0x10);
    const uint32_t r = rec + U32(base, comp[k] + 0xC);
    if (vt[k] == kVtMonoToMono) {
      h.kind = 0;
      h.type = TypeOf(U32(base, r + 0x14));
    } else if (vt[k] == kVtSurroundToSurround) {
      h.kind = 1;
    } else {
      h.kind = 2;
      h.master = trip(r + 4);
      h.gain = trip(rec + U32(base, comp[k] + 0x1C) + 16u * j + 4u);
    }
    return h;
  };
  const auto paths = [&](uint32_t start) {
    std::vector<Path> out;
    Path cur;
    std::function<void(uint32_t)> walk = [&](uint32_t s) {
      if (s == target) {
        out.push_back(cur);
        return;
      }
      if (cur.size() >= 12 || out.size() >= 16) return;
      for (const auto& [k, j] : users[s]) {
        cur.push_back(hop(k, j));
        walk(k);
        cur.pop_back();
      }
    };
    walk(start);
    return out;
  };
  for (MixerInfo& mi : g.mixers) mi.down = paths(g.kind == 2 && mi.gp ? mi.gp_idx : mi.idx);
  if (g.kind == 1)
    for (uint32_t i = 0; i < g.count; ++i)
      if (name[i] == "WheelSurroundMixerInput" && vt[i] == kVtSurroundAudioInput) g.wheel_in = paths(i);
  return g;
}

// ---- The tap (the game's audio thread) ----
std::atomic<bool> g_tap{false};
thread_local bool t_collect = false;
// pgr4_haptics_motor_sounds: the motors' tap (the haptics' thread), on this block (the tap's
// thread), and each class's largest |sample| since the haptics last took it (as g_pop: high 32 bits
// a float's bits, low 32 the time rendered in microseconds).
std::atomic<bool> g_mtap{false};
thread_local bool t_motors = false;
std::atomic<uint64_t> g_mo[kSlots][kMoHeard];
// Game mix: each slot's vehicle's camera preset for the renderer (the tap's thread; the coils read
// their pad's slot).
std::atomic<float> g_cam_preset[kSlots] = {};
std::atomic<bool> g_cam_ok[kSlots] = {};
// The pad the coils serve (pgr4_pad_audio). Each pad's sounds are its own vehicle's
// (pgr4_haptics_sounds_per_pad): a pad's slot is its own.
std::atomic<int> g_coil_pad{-1};
int Slot(int pad) { return pad >= 0 && pad < kSlots ? pad : 0; }
// pgr4_haptics_r2_pop_kick: the exhaust pops (the limiter family) as the coils render them since
// the haptics last took them: high 32 bits the largest |sample| (a float's bits), low 32 the time
// rendered in microseconds (0: nothing rendered since).
std::atomic<uint64_t> g_pop{0};
std::atomic<float> g_pop_ceiling{0.0f};  // pgr4_haptics_coil_pop_ceiling
// pgr4_haptics_coil_road_scale (08/12/2026): the roads' rolling in the coils x this (1 until set).
std::atomic<float> g_coil_road{1.0f};
// pgr4_haptics_coil_wheel_sides (10/12/2026): off until set.
std::atomic<bool> g_coil_sides{false};
// Each pad's vehicle (SetPadVehicle), 0 none.
std::atomic<uint32_t> g_pad_vehicle[kSlots] = {};

// Probe: the first failed check of an evaluation (kWhy causes), its component and its values.
enum : int { kWhyNoWay, kWhyMonoType, kWhySurroundType, kWhyM2sState, kWhyOtherSource, kWhyTripState, kWhys };
constexpr const char* kWhyNames[kWhys] = {"no way", "mono mixer's node type", "surround mixer's node type",
                                          "mono-to-surround state", "gain from another source", "gain's state"};
struct Why {
  int why = -1;
  uint32_t comp = ~0u, want = 0, seen = 0;
};
thread_local Why t_why;
void SetWhy(int why, uint32_t comp, uint32_t want, uint32_t seen) {
  if (t_why.why < 0) t_why = {why, comp, want, seen};
}
float EvalTrip(const uint8_t* base, const Trip& t, uint32_t state, bool& bad, uint32_t comp) {
  if (t.kind == 0) return Fin(F32(base, t.addr + 8));
  if (t.kind == 1 && Ok(state)) return Fin(F32(base, state + t.state_off));
  bad = true;
  if (t.kind == 1) SetWhy(kWhyTripState, comp, 0, state);
  else SetWhy(kWhyOtherSource, comp, t.addr, U32(base, t.addr));
  return 0.0f;
}
float EvalHop(const uint8_t* base, const Hop& h, uint32_t nb, uint32_t state, bool& bad) {
  const uint32_t node = nb + h.node_off;
  if (h.kind == 0) {
    if (U32(base, node + 4) != h.type) {
      bad = true;
      SetWhy(kWhyMonoType, h.comp, h.type, U32(base, node + 4));
      return 0.0f;
    }
    return Fin(F32(base, node + kGains[h.type] + 4u * h.input));
  }
  if (h.kind == 1) {
    const uint32_t t = U32(base, node + 4);
    if (t != 26 && t != 27) {
      bad = true;
      SetWhy(kWhySurroundType, h.comp, 26, t);
      return 0.0f;
    }
    return Fin(F32(base, node + (t == 27 ? 544u + 2800u : 544u) + 100u * h.input));
  }
  if (!Ok(state)) {
    bad = true;
    SetWhy(kWhyM2sState, h.comp, 0, state);
    return 0.0f;
  }
  if (*GP(base, state + h.state_off + 52)) return 0.0f;  // muted
  return EvalTrip(base, h.gain, state, bad, h.comp) * EvalTrip(base, h.master, state, bad, h.comp);
}
// The sum over the ways of each way's product; none is a fault (bad).
float EvalDown(const uint8_t* base, const std::vector<Path>& ps, uint32_t nb, uint32_t state, bool& bad) {
  if (ps.empty()) {
    bad = true;
    SetWhy(kWhyNoWay, ~0u, 0, 0);
    return 0.0f;
  }
  float sum = 0.0f;
  for (const Path& p : ps) {
    float g = 1.0f;
    for (const Hop& h : p) g *= EvalHop(base, h, nb, state, bad);
    sum += g;
  }
  return sum;
}

struct Live {
  uint32_t node = 0;
  const MixerInfo* m = nullptr;
  int wheel = -1;
  uint32_t gp_node = 0;
  float down = 1.0f;  // game mix: its gain to the car's dry output, this block
  int slot = 0;       // the sounds' slot it is summed in (SlotOf)
};
// The mixers read: 38 for a car and its wheels (08/12 18:28), so 4 vehicles fit; the hash twice that.
constexpr int kLiveMax = 256, kHashSize = 512;
struct TapState {
  std::unordered_map<uint32_t, GraphInfo> graphs;
  std::array<Live, kLiveMax> live{};
  int nlive = 0;
  std::array<int16_t, kHashSize> hash{};
  float acc[kSlots][kChans][kBlock] = {};
  float mo[kSlots][kMoHeard][kBlock] = {};  // pgr4_haptics_motor_sounds: each class's sum, this block
  // Each slot's vehicle a bike (its link's vehicle +16 is 1, Resolve), this block: no wheels by side.
  bool bike[kSlots] = {};
  std::thread::id thread;
} g_ts;

struct TapStats {
  // no_focus: blocks with no vehicle's sounds in any slot; multi_focus: several focused vehicles
  // outside split screen per pad (focus_split: in it, each pad on its own).
  uint32_t blocks = 0, pushed = 0, full = 0, no_focus = 0, multi_focus = 0, focus_split = 0, bad_type = 0,
           analyzed = 0, threads = 0, live_max = 0;
  uint32_t per_pad = 0;  // blocks, each pad on its own vehicle's sounds
  uint32_t reads[kFams] = {};
  uint32_t offsets = 0;  // bits: the wheel indices seen
  uint32_t unmatched_wheels = 0;  // wheel instances on no slot's vehicle (others' cars)
  // pgr4_haptics_coil_road_scale: the roads' rolling sounds read (blocks), the scale they took, their
  // largest |sample| into the coils before and after it.
  uint32_t road_reads = 0;
  float road_scale = 1.0f, road_before = 0.0f, road_after = 0.0f;
  // pgr4_haptics_coil_wheel_sides: the setting as the reads took it (blocks on / off); each wheel
  // family's (kSkid, kWheel, kBodywork) reads sent to the left coil alone, the right alone or both
  // (by the wheel index: 0, 2 left, 1, 3 right; -1 none), each wheel's largest |sample| sent per
  // side, and the wheel indices out of 0-3.
  uint32_t sides_on = 0, sides_off = 0;
  uint32_t side_reads[3][3] = {};  // [fam - kSkid][0 left, 1 right, 2 both]
  float side_peak[3][4][2] = {};   // [fam - kSkid][wheel][coil]
  uint32_t side_bad_wheel = 0;
  // A bike's wheel sounds (skid, rolling, knocks together): sent to the left coil alone, the right
  // alone, both. A bike has a front and a rear wheel, no sides: both coils always.
  uint32_t side_bike[3] = {};
  std::string last_analyzed;
  // Per slot: blocks with a vehicle's sounds, its graph, its wheels (least, most) and their graph,
  // the sounds read into it, each channel's largest |sample| (the game's sound x its mix gain), and
  // the blocks the coils played it (Push).
  uint32_t sl_blocks[kSlots] = {}, sl_wheels_min[kSlots] = {99, 99, 99, 99}, sl_wheels_max[kSlots] = {},
           sl_reads[kSlots] = {}, sl_coils[kSlots] = {};
  float sl_peak[kSlots][kChans] = {};
  std::string vehicle[kSlots], wheel_graph[kSlots];
  uint32_t vehicle_taps[kSlots] = {}, wheel_taps[kSlots] = {};
  int coil_pad = -1;
  // Game mix: each family's gain after the tap (least, most), the wheels' share in the car, the
  // camera preset, and what could not be read.
  uint32_t gm_blocks = 0, gm_bad = 0, gm_no_path = 0, gm_no_cam = 0, gm_no_target = 0;
  // Probe: the causes of gm_bad, the first one's details, the graphs kept from their last analysis
  // (their record moved or not), and the kept analyses checked against a fresh one.
  uint32_t gm_why[kWhys] = {};
  std::string gm_bad_first;
  uint32_t kept_moved = 0, fresh_checks = 0, fresh_differ = 0;
  std::string kept_moved_names, fresh_first;
  float gm_min[kFams], gm_max[kFams];
  float gm_wheel_in_min = 1e9f, gm_wheel_in_max = 0, gm_cam_min = 1e9f, gm_cam_max = -1e9f;
  // The link, by pad (both ways, per pad or not): blocks with a vehicle, a car's / a bike's / neither
  // (vehicle +16), its sound manager off, its handle (vehicle +56) not valid in the manager's table,
  // its instance (the record's +4's +4) found among the vehicles' sounds or not; found, the instance
  // focused (FocusVehicle at 0.5 or more) or not, and not with one view (a fault: one view, the
  // pad's car is the one shown); two pads' vehicles on one instance; the views (NumViewports,
  // 0x82B5EDD4) least-most and blocks with two; the first odd case's values, the graph found.
  uint32_t lk_blocks[kSlots] = {}, lk_car[kSlots] = {}, lk_bike[kSlots] = {}, lk_other[kSlots] = {},
           lk_off[kSlots] = {}, lk_bad[kSlots] = {}, lk_found[kSlots] = {}, lk_none[kSlots] = {},
           lk_focused[kSlots] = {}, lk_unfocused[kSlots] = {}, lk_unfocused_one_view[kSlots] = {};
  uint32_t lk_shared = 0, lk_views_min = 99, lk_views_max = 0, lk_two_views = 0;
  std::string lk_first[kSlots], lk_graph[kSlots];
  TapStats() {
    for (int f = 0; f < kFams; ++f) {
      gm_min[f] = 1e9f;
      gm_max[f] = 0;
    }
  }
};
std::mutex g_stats_m;
TapStats g_stats;

int HashOf(uint32_t node) { return int((node >> 2) * 2654435761u >> 23); }  // 9 bits: kHashSize
int Find(uint32_t node) {
  int h = HashOf(node);
  for (int k = 0; k < kHashSize; ++k, h = (h + 1) & (kHashSize - 1)) {
    const int i = g_ts.hash[h];
    if (i < 0) return -1;
    if (g_ts.live[i].node == node) return i;
  }
  return -1;
}
void Insert(const Live& l, TapStats& st, const uint8_t* base) {
  if (g_ts.nlive >= int(g_ts.live.size())) return;
  if (U32(base, l.node + 4) != l.m->type) {  // the node's type as the mixer's inputs say
    ++st.bad_type;
    return;
  }
  const int i = g_ts.nlive++;
  g_ts.live[i] = l;
  int h = HashOf(l.node);
  while (g_ts.hash[h] >= 0) h = (h + 1) & (kHashSize - 1);
  g_ts.hash[h] = int16_t(i);
}

// Probe: a graph's analysis as labelled values, to compare a kept analysis with a fresh one.
void Flat(const GraphInfo& g, std::vector<std::pair<std::string, uint32_t>>& v) {
  const auto add = [&](std::string l, uint32_t x) { v.emplace_back(std::move(l), x); };
  add("kind", uint32_t(g.kind));
  add("rec", g.rec);
  add("focus_off", g.focus_off);
  add("accin_off", g.accin_off);
  add("out_node_off", g.out_node_off);
  add("start_off", g.start_off);
  add("target", g.target);
  add("cam_off", g.cam ? g.cam_off : ~0u);
  const auto paths = [&](const std::string& who, const std::vector<Path>& ps) {
    add(who + " ways", uint32_t(ps.size()));
    for (size_t i = 0; i < ps.size(); ++i) {
      add(fmt::format("{} way {} hops", who, i), uint32_t(ps[i].size()));
      for (size_t j = 0; j < ps[i].size(); ++j) {
        const Hop& h = ps[i][j];
        const std::string at = fmt::format("{} way {} hop {} ({})", who, i, j,
                                           h.comp < g.names.size() ? g.names[h.comp] : "?");
        add(at + " kind", h.kind);
        add(at + " type", h.type);
        add(at + " input", h.input);
        add(at + " node_off", h.node_off);
        add(at + " state_off", h.state_off);
        add(at + " gain kind", h.gain.kind);
        add(at + " gain addr", h.gain.addr);
        add(at + " gain state_off", h.gain.state_off);
        add(at + " master kind", h.master.kind);
        add(at + " master addr", h.master.addr);
        add(at + " master state_off", h.master.state_off);
      }
    }
  };
  add("mixers", uint32_t(g.mixers.size()));
  for (const MixerInfo& m : g.mixers) {
    const std::string who = m.idx < g.names.size() ? g.names[m.idx] : "?";
    add(who + " node_off", m.node_off);
    add(who + " type", m.type);
    add(who + " gp_node_off", m.gp ? m.gp_node_off : ~0u);
    paths(who, m.down);
  }
  paths("WheelSurroundMixerInput", g.wheel_in);
}
// Probe: once a second at most per graph, when its gains were not readable, its kept analysis
// against a fresh one (the first difference, and how many).
void CheckFresh(const uint8_t* base, uint32_t graph, const GraphInfo& kept, TapStats& st) {
  static thread_local std::unordered_map<uint32_t, std::chrono::steady_clock::time_point> last;
  const auto now = std::chrono::steady_clock::now();
  auto it = last.find(graph);
  if (it != last.end() && now - it->second < std::chrono::seconds(1)) return;
  last[graph] = now;
  ++st.fresh_checks;
  const GraphInfo fresh = Analyze(base, graph);
  std::vector<std::pair<std::string, uint32_t>> a, b;
  Flat(kept, a);
  Flat(fresh, b);
  uint32_t diff = 0;
  std::string first;
  for (size_t i = 0; i < std::max(a.size(), b.size()); ++i) {
    const bool same = i < a.size() && i < b.size() && a[i] == b[i];
    if (same) continue;
    if (++diff == 1)
      first = fmt::format("{}: kept {} {:#x}, fresh {} {:#x}", kept.name, i < a.size() ? a[i].first : "-",
                          i < a.size() ? a[i].second : 0u, i < b.size() ? b[i].first : "-",
                          i < b.size() ? b[i].second : 0u);
  }
  if (diff) {
    ++st.fresh_differ;
    if (st.fresh_first.empty())
      st.fresh_first = fmt::format("{} ({} values against {}; {} differ)", first, a.size(), b.size(), diff);
  } else if (st.fresh_first.empty()) {
    st.fresh_first = fmt::format("{}: the same as a fresh one ({} values)", kept.name, a.size());
  }
}

// The game's own way from a vehicle to its sounds, as sub_82696278 (cars) and sub_8268FCD0 (bikes)
// set their parameters, FocusVehicle among them: the vehicle +16 0 a car, 1 a bike; its sound handle
// at +56; the audio system *(*(0x82A236D8) + 0x2820 + 0x420) (sub_824C16D8 -> sub_8269C860), its
// cars' manager +0x560 (on: +0x14 and +0x882, sub_82695028), its bikes' +0xF90 (+0x14 and +0x840,
// sub_8268ED20); the handle checked as sub_826974C0 does (index = low 16 bits under the table's count
// at +6, its bit clear at +8, high 16 bits the entry's +4), the record the entry's +0 (sub_826826B0),
// the record's +4's +4 the instance (sub_82695028 reads it once the record is not null; 08/12
// 18:15-18:28 probe: the instance the tap walks, 192 of 192 blocks for each pad).
enum : int { kLnNone, kLnOther, kLnOff, kLnBad, kLnOk };
struct Link {
  int state = kLnNone;
  uint32_t v = 0, kind = 0, m = 0, h = 0, idx = 0, tab = 0, arr = 0, rec = 0, obj = 0, inst = 0;
};
Link Resolve(const uint8_t* base, uint32_t sys, uint32_t v) {
  Link l;
  l.v = v;
  if (!Ok(v)) return l;
  l.kind = U32(base, v + 16);
  if (l.kind > 1) {
    l.state = kLnOther;
    return l;
  }
  l.m = Ok(sys) ? sys + (l.kind == 0 ? 0x560u : 0xF90u) : 0;
  if (!l.m || !*GP(base, l.m + 0x14) || !*GP(base, l.m + (l.kind == 0 ? 0x882u : 0x840u))) {
    l.state = kLnOff;
    return l;
  }
  l.h = U32(base, v + 56);
  l.tab = l.m + 0x18;
  l.idx = l.h & 0xFFFFu;
  l.arr = U32(base, l.tab);
  // As the game (sub_826826B0 / sub_826974C0): no test on the entries' address (18:23: the table's
  // entries were at 0x1C810B00, under Ok's 0x40000000), only a null one.
  const bool valid = l.arr != 0 && l.idx < U16(base, l.tab + 6) &&
                     !(U32(base, l.tab + 8 + 4 * (l.idx >> 5)) & (1u << (l.idx & 31))) &&
                     (l.h >> 16) == U16(base, l.arr + 8 * l.idx + 4);
  if (!valid) {
    l.state = kLnBad;
    return l;
  }
  l.rec = U32(base, l.arr + 8 * l.idx);
  l.obj = l.rec != 0 ? U32(base, l.rec + 4) : 0;
  l.inst = l.obj != 0 ? U32(base, l.obj + 4) : 0;
  l.state = kLnOk;
  return l;
}

// Each slot's vehicle sounds this block.
struct SlotSel {
  uint32_t inst = 0, graph = 0, acc = 0;
  const GraphInfo* g = nullptr;
  bool focused = false;
};

// Before a block: each slot's vehicle (the pad's own, by the game's link), its wheels, the mixers to
// read.
void Prepass(const uint8_t* base, uint32_t mgr, TapStats& st) {
  g_ts.nlive = 0;
  g_ts.hash.fill(-1);
  std::memset(g_ts.acc, 0, sizeof(g_ts.acc));
  std::memset(g_ts.mo, 0, sizeof(g_ts.mo));
  ++st.per_pad;
  const uint32_t views = U32(base, 0x82B5EDD4u);
  st.lk_views_min = std::min(st.lk_views_min, views);
  st.lk_views_max = std::max(st.lk_views_max, views);
  st.lk_two_views += views == 2;
  // Each pad's link.
  const uint32_t root = U32(base, 0x82A236D8u);
  const uint32_t sys = Ok(root) ? U32(base, root + 0x2820u + 0x420u) : 0;
  Link lk[kSlots];
  for (int p = 0; p < kSlots; ++p) lk[p] = Resolve(base, sys, g_pad_vehicle[p].load(std::memory_order_relaxed));
  // A slot's sounds are its pad's linked vehicle's alone (sel[p] below), so its kind is the link's.
  for (int p = 0; p < kSlots; ++p) g_ts.bike[p] = lk[p].state == kLnOk && lk[p].kind == 1;
  SlotSel sel[kSlots];
  SlotSel first;  // the first focused vehicle (the probe's)
  int focused = 0;
  std::array<std::pair<uint32_t, const GraphInfo*>, 512> insts;
  size_t ninst = 0;
  for (uint32_t inst = U32(base, mgr + 4); Ok(inst) && ninst < insts.size(); inst = U32(base, inst + 0x4C)) {
    if (*GP(base, inst + 0x28) || *GP(base, inst + 0x29)) continue;
    const uint32_t graph = U32(base, inst + 0x24);
    if (!Ok(graph)) continue;
    auto it = g_ts.graphs.find(graph);
    if (it != g_ts.graphs.end() && it->second.count == U32(base, graph + 0x34) &&
        it->second.arr == U32(base, graph + 0x2C) && it->second.rec != U32(base, graph + 0xC)) {
      ++st.kept_moved;  // probe: kept, its record moved since its analysis
      if (st.kept_moved_names.find(it->second.name) == std::string::npos)
        st.kept_moved_names += (st.kept_moved_names.empty() ? "" : ", ") + it->second.name;
    }
    if (it == g_ts.graphs.end() || it->second.count != U32(base, graph + 0x34) ||
        it->second.arr != U32(base, graph + 0x2C)) {
      g_ts.graphs[graph] = Analyze(base, graph);
      it = g_ts.graphs.find(graph);
      ++st.analyzed;
      if (it->second.kind) st.last_analyzed = fmt::format("{} ({}, {} taps)", it->second.name,
                                                          it->second.kind == 1 ? "vehicle" : "wheel",
                                                          it->second.taps);
    }
    const GraphInfo& g = it->second;
    if (!g.kind) continue;
    insts[ninst++] = {inst, &g};
    if (g.kind == 1) {
      const uint32_t state = U32(base, inst + 0x2C);
      const bool foc = Ok(state) && F32(base, state + g.focus_off) >= 0.5f;
      const SlotSel here{inst, graph, Ok(state) ? U32(base, state + g.accin_off) : 0u, &g, foc};
      if (foc && ++focused == 1) first = here;
      for (int p = 0; p < kSlots; ++p)
        if (lk[p].state == kLnOk && lk[p].inst == inst && !sel[p].inst) sel[p] = here;
    }
  }
  if (focused > 1) ++(views >= 2 ? st.focus_split : st.multi_focus);
  // The link's probe, by pad.
  uint32_t seen[kSlots] = {};
  for (int p = 0; p < kSlots; ++p) {
    const Link& l = lk[p];
    if (l.state == kLnNone) continue;
    ++st.lk_blocks[p];
    if (l.state == kLnOther) {
      ++st.lk_other[p];
      continue;
    }
    ++(l.kind == 0 ? st.lk_car[p] : st.lk_bike[p]);
    if (l.state == kLnOff) {
      ++st.lk_off[p];
      continue;
    }
    if (l.state == kLnBad) {
      ++st.lk_bad[p];
      if (st.lk_first[p].empty()) {
        const uint32_t count = U16(base, l.tab + 6);
        const uint32_t word = U32(base, l.tab + 8 + 4 * (l.idx >> 5));
        st.lk_first[p] = fmt::format(
            "handle refused: vehicle {:#x} kind {} handle {:#x} (index {}, generation {}); manager "
            "{:#x}, table {:#x}: entries {:#x} (not null {}), count {}, free word {:#x} (index free {}), "
            "entry +0 {:#x} +4 generation {}",
            l.v, l.kind, l.h, l.idx, l.h >> 16, l.m, l.tab, l.arr, l.arr != 0, count, word,
            (word >> (l.idx & 31)) & 1, l.arr != 0 && l.idx < count ? U32(base, l.arr + 8 * l.idx) : 0,
            l.arr != 0 && l.idx < count ? U16(base, l.arr + 8 * l.idx + 4) : 0);
      }
      continue;
    }
    if (!sel[p].inst) {
      ++st.lk_none[p];
      if (st.lk_first[p].empty())
        st.lk_first[p] = fmt::format("no instance: vehicle {:#x} kind {} handle {:#x} record {:#x} +4 {:#x} +4+4 {:#x}",
                                     l.v, l.kind, l.h, l.rec, l.obj, l.inst);
      continue;
    }
    ++st.lk_found[p];
    st.lk_graph[p] = sel[p].g->name;
    for (int q = 0; q < p; ++q)
      if (seen[q] == sel[p].inst && lk[q].v != l.v) ++st.lk_shared;
    seen[p] = sel[p].inst;
    if (sel[p].focused) {
      ++st.lk_focused[p];
    } else {
      ++st.lk_unfocused[p];
      st.lk_unfocused_one_view[p] += views == 1 && focused > 0;
      if (st.lk_first[p].empty())
        st.lk_first[p] = fmt::format("vehicle {:#x} kind {} handle {:#x}: its instance {:#x} ({}) not focused, the "
                                     "first focused {:#x} ({} focused), views {}",
                                     l.v, l.kind, l.h, sel[p].inst, sel[p].g->name, first.inst, focused, views);
    }
  }
  bool any = false;
  for (const SlotSel& s : sel) any = any || s.inst;
  if (!any) {
    ++st.no_focus;
    return;
  }
  // Game mix: the gains the game's mixers hold for this tick (written by their Update, before the
  // render), from each tapped mixer to the car's dry output CarSurroundMixerOutput; a wheel's to
  // its WheelSurroundMixerOutput, then the car's from WheelSurroundMixerInput.
  // The coils' tap and the motors' take the game's mix gains alike.
  const auto note = [&](const MixerInfo& m, float d) {
    const auto one = [&](int f) {
      st.gm_min[f] = std::min(st.gm_min[f], d);
      st.gm_max[f] = std::max(st.gm_max[f], d);
    };
    if (m.self_fam >= 0) one(m.self_fam);
    for (const Tap& t : m.taps) one(t.fam);
  };
  // Probe: a not readable gain's cause, the first one's details, its graph checked afresh.
  const auto bad_at = [&](const GraphInfo& g, uint32_t graph, const char* who) {
    if (t_why.why >= 0) ++st.gm_why[t_why.why];
    if (st.gm_bad_first.empty())
      st.gm_bad_first = fmt::format(
          "{} in graph {} ({:#x}, record {:#x} now {:#x}): {} at {} (wanted {:#x}, seen {:#x})", who, g.name, graph,
          g.rec, U32(base, graph + 0xC), t_why.why >= 0 ? kWhyNames[t_why.why] : "not finite",
          t_why.comp < g.names.size() ? g.names[t_why.comp] : "-", t_why.want, t_why.seen);
    CheckFresh(base, graph, g, st);
  };
  const auto down_of = [&](const GraphInfo& g, uint32_t graph, const MixerInfo& m, uint32_t nb, uint32_t state,
                           float extra) {
    if (m.down.empty()) {
      ++st.gm_no_path;
      return 1.0f;
    }
    bool bad = false;
    t_why = {};
    const float d = EvalDown(base, m.down, nb, state, bad) * extra;
    if (bad || !std::isfinite(d)) {
      ++st.gm_bad;
      bad_at(g, graph, m.idx < g.names.size() ? g.names[m.idx].c_str() : "?");
      return 1.0f;
    }
    note(m, d);
    return d;
  };
  float wheel_in[kSlots] = {1.0f, 1.0f, 1.0f, 1.0f};
  for (int s = 0; s < kSlots; ++s) {
    const SlotSel& v = sel[s];
    if (!v.inst) continue;
    ++st.sl_blocks[s];
    st.vehicle[s] = v.g->name;
    st.vehicle_taps[s] = v.g->taps;
    const uint32_t nb = U32(base, v.inst + 0x30), state = U32(base, v.inst + 0x2C);
    {
      ++st.gm_blocks;
      if (!v.g->target) ++st.gm_no_target;
      if (v.g->cam && Ok(state)) {
        const float cam = Fin(F32(base, state + v.g->cam_off));
        g_cam_preset[s].store(cam, std::memory_order_relaxed);
        g_cam_ok[s].store(true, std::memory_order_relaxed);
        st.gm_cam_min = std::min(st.gm_cam_min, cam);
        st.gm_cam_max = std::max(st.gm_cam_max, cam);
      } else {
        g_cam_ok[s].store(false, std::memory_order_relaxed);
        ++st.gm_no_cam;
      }
      bool bad = false;
      if (v.g->wheel_in.empty()) {
        ++st.gm_no_path;
      } else {
        t_why = {};
        wheel_in[s] = EvalDown(base, v.g->wheel_in, nb, state, bad);
        if (bad || !std::isfinite(wheel_in[s])) {
          ++st.gm_bad;
          bad_at(*v.g, v.graph, "WheelSurroundMixerInput");
          wheel_in[s] = 1.0f;
        } else {
          st.gm_wheel_in_min = std::min(st.gm_wheel_in_min, wheel_in[s]);
          st.gm_wheel_in_max = std::max(st.gm_wheel_in_max, wheel_in[s]);
        }
      }
    }
    for (const MixerInfo& m : v.g->mixers) {
      Live l{nb + m.node_off, &m, -1, 0};
      l.down = down_of(*v.g, v.graph, m, nb, state, 1.0f);
      l.slot = s;
      Insert(l, st, base);
    }
  }
  uint32_t wheels[kSlots] = {};
  for (size_t i = 0; i < ninst; ++i) {
    const auto [inst, g] = insts[i];
    if (g->kind != 2) continue;
    const uint32_t nb = U32(base, inst + 0x30);
    // The wheel's output feeds its vehicle's input (the vehicle's accumulator): its slot.
    int s = -1;
    if (Ok(nb)) {
      const uint32_t out = U32(base, nb + g->out_node_off + 0x3C);
      for (int k = 0; k < kSlots && s < 0; ++k)
        if (sel[k].inst && Ok(sel[k].acc) && out == sel[k].acc) s = k;
    }
    if (s < 0) {
      ++st.unmatched_wheels;
      continue;
    }
    const uint32_t state = U32(base, inst + 0x2C);
    const float off = Ok(state) ? Fin(F32(base, state + g->start_off)) : 0.0f;
    static const int kIdx[4] = {0, 2, 1, 3};  // 0, 0.25, 0.5, 0.75 -> wheels 0, 2, 1, 3
    const int w = kIdx[int(std::lround(off * 4.0f)) & 3];
    st.offsets |= 1u << w;
    ++wheels[s];
    st.wheel_graph[s] = g->name;
    st.wheel_taps[s] = g->taps;
    for (const MixerInfo& m : g->mixers) {
      Live l{nb + m.node_off, &m, w, m.gp ? nb + m.gp_node_off : 0};
      l.down = down_of(*g, U32(base, inst + 0x24), m, nb, state, wheel_in[s]);
      l.slot = s;
      Insert(l, st, base);
    }
  }
  for (int s = 0; s < kSlots; ++s) {
    if (!sel[s].inst) continue;
    st.sl_wheels_min[s] = std::min(st.sl_wheels_min[s], wheels[s]);
    st.sl_wheels_max[s] = std::max(st.sl_wheels_max[s], wheels[s]);
  }
  st.live_max = std::max(st.live_max, uint32_t(g_ts.nlive));
}

void AddBuf(const uint8_t* base, uint32_t addr, float g, int fam, int wheel, int mo, int slot, TapStats& st) {
  if (!(g > 0.0f) || !Ok(addr)) return;
  ++st.reads[fam];
  ++st.sl_reads[slot];
  // pgr4_haptics_motor_sounds: the class's sum too (a skid by its wheel's axle).
  float* m = nullptr;
  if (t_motors && mo >= 0) m = g_ts.mo[slot][mo == kMoSkidFront && wheel >= 2 ? kMoSkidRear : mo];
  float* const rough = m && mo == kMoCobbles ? g_ts.mo[slot][kMoRough] : nullptr;
  const uint8_t* p = GP(base, addr);
  float* a = nullptr;
  float* b = nullptr;
  float gb = 0.0f;
  // pgr4_haptics_coil_road_scale (Tazz, 08/12/2026: « le même réglage pour la dualsense a 0.5 de
  // base »): the roads' rolling (the motors' kMoRoad sounds, WheelMo) into the coils x the DualSense's
  // own scale; the motors' sum (m) keeps the sound as it is (pgr4_haptics_motor_road_scale, later).
  float gc = g;
  const bool road = mo == kMoRoad;
  if (road) {
    st.road_scale = g_coil_road.load(std::memory_order_relaxed);
    gc = g * st.road_scale;
    ++st.road_reads;
  }
  int side = 2;  // the probe's: 0 the left coil alone, 1 the right alone, 2 both
  if (fam < kSkid) {
    a = g_ts.acc[slot][fam];
  } else {
    // A wheel's sound as the game made it, on both coils: the game's own left/right placement of
    // it is not read (no spread of our own).
    a = g_ts.acc[slot][ChanOf(fam, 0)];
    b = g_ts.acc[slot][ChanOf(fam, 1)];
    gb = gc;
    // pgr4_haptics_coil_wheel_sides (10/12/2026, Tazz: « une clé dans le toml pour l'activer »): as
    // Custom Shaders Patch 0.3.1 in DualSense mode (dwrite.dll: its skid_int and wheel sounds made
    // once per side, 0x180B45083; its mixer 0x180B47192 sends the shared sounds + side 1 to the left
    // coil, the shared sounds + side 2 to the right one; every other family on both), a wheel's skid
    // and rolling go to its own side's coil alone; its knocks (kBodywork, CSP's bodywork) stay on
    // both. The side is the game's own: its audio debug display sub_826A38B8 names the physics'
    // wheels 0 FrontLeft, 1 FrontRight, 2 RearLeft, 3 RearRight (0x821F0C48, 0x821F0C30, 0x821F0C18,
    // 0x821F0C00), the array the wheel index (WheelStartOffset) is of. No gain of our own: each coil
    // has its own side's wheels as the game made their sounds.
    // A car's alone (10/12/2026, Tazz: a bike's two wheels are one behind the other, no left or
    // right): a bike's wheel sounds stay on both coils, as before.
    const bool on = g_coil_sides.load(std::memory_order_relaxed);
    if (on) ++st.sides_on; else ++st.sides_off;
    if (wheel > 3) ++st.side_bad_wheel;
    if (on && !g_ts.bike[slot] && (fam == kSkid || fam == kWheel) && wheel >= 0 && wheel <= 3) {
      side = wheel & 1;  // 0, 2 left; 1, 3 right
      if (side == 1) {
        a = b;
        gc = gb;
      }
      b = nullptr;
    }
  }
  float pk = 0.0f;
  for (int k = 0; k < kBlock; ++k) {
    const uint32_t bits = uint32_t(p[4 * k]) << 24 | uint32_t(p[4 * k + 1]) << 16 |
                          uint32_t(p[4 * k + 2]) << 8 | p[4 * k + 3];
    const float x = std::bit_cast<float>(bits);
    if (!std::isfinite(x)) continue;
    a[k] += gc * x;
    if (b) b[k] += gb * x;
    if (m) m[k] += g * x;
    if (rough) rough[k] += g * x;
    if (road) {
      st.road_before = std::max(st.road_before, std::fabs(g * x));
      st.road_after = std::max(st.road_after, std::fabs(gc * x));
    }
    pk = std::max(pk, std::fabs(gc * x));
  }
  // The probe: where this wheel sound went, and its largest |sample| on each coil it went to.
  if (fam >= kSkid && g_ts.bike[slot]) {
    ++st.side_bike[side];
  } else if (fam >= kSkid) {
    ++st.side_reads[fam - kSkid][side];
    if (wheel >= 0 && wheel <= 3)
      for (int c = 0; c < 2; ++c)
        if (side == 2 || side == c)
          st.side_peak[fam - kSkid][wheel][c] = std::max(st.side_peak[fam - kSkid][wheel][c], pk);
  }
}

TapStats t_block_stats;  // the audio thread's, merged once a block

void Collect(const uint8_t* base, uint32_t node, uint32_t c, int type) {
  const int i = Find(node);
  if (i < 0) return;
  const Live& l = g_ts.live[i];
  const uint32_t pool = U32(base, c + 0x18), nb = U32(base, c + 0x14);
  const auto buf = [&](uint32_t n) { return pool + (U32(base, n + 8) & 0x3FFFFFFFu) * 4u; };
  if (l.m->self_fam >= 0 && *GP(base, node + 0xD))
    AddBuf(base, buf(node), l.down, l.m->self_fam, -1, l.m->self_mo, l.slot, t_block_stats);
  float gp = 1.0f;
  if (l.gp_node) gp = std::max(Fin(F32(base, l.gp_node + kGains[l.m->gp_type] + 4u * l.m->gp_input)), 0.0f);
  for (const Tap& t : l.m->taps) {
    const uint32_t pair = node + kPairs[type] + 8u * t.input;
    if (U32(base, pair) == 0xFFFFFFFFu) continue;
    const uint32_t child = nb + U32(base, pair + 4);
    if (!*GP(base, child + 0xD)) continue;
    const float g = std::max(Fin(F32(base, node + kGains[type] + 4u * t.input)), 0.0f) * gp * l.down;
    AddBuf(base, buf(child), g, t.fam, l.wheel, t.mo, l.slot, t_block_stats);
  }
}

// The ring to the native thread (one producer, one consumer).
struct Blk {
  float ch[kChans][kBlock];
};
constexpr uint32_t kRing = 64;
Blk g_ring[kRing];
std::atomic<uint32_t> g_w{0}, g_r{0};

// The coils' pad's slot (per pad: its own vehicle's sounds).
void Push(TapStats& st) {
  const uint32_t w = g_w.load(std::memory_order_relaxed), r = g_r.load(std::memory_order_acquire);
  if (w - r >= kRing) {
    ++st.full;
    return;
  }
  const int pad = g_coil_pad.load(std::memory_order_relaxed);
  const int slot = Slot(pad);
  st.coil_pad = pad;
  ++st.sl_coils[slot];
  std::memcpy(g_ring[w % kRing].ch, g_ts.acc[slot], sizeof(g_ring[0].ch));
  g_w.store(w + 1, std::memory_order_release);
  ++st.pushed;
}

void Merge(TapStats& b) {
  std::lock_guard lock(g_stats_m);
  TapStats& s = g_stats;
  s.blocks += b.blocks;
  s.pushed += b.pushed;
  s.full += b.full;
  s.no_focus += b.no_focus;
  s.multi_focus += b.multi_focus;
  s.focus_split += b.focus_split;
  s.bad_type += b.bad_type;
  s.analyzed += b.analyzed;
  s.threads = std::max(s.threads, b.threads);
  s.live_max = std::max(s.live_max, b.live_max);
  s.per_pad += b.per_pad;
  for (int f = 0; f < kFams; ++f) s.reads[f] += b.reads[f];
  s.offsets |= b.offsets;
  s.unmatched_wheels += b.unmatched_wheels;
  s.road_reads += b.road_reads;
  if (b.road_reads) s.road_scale = b.road_scale;
  s.road_before = std::max(s.road_before, b.road_before);
  s.road_after = std::max(s.road_after, b.road_after);
  s.sides_on += b.sides_on;
  s.sides_off += b.sides_off;
  s.side_bad_wheel += b.side_bad_wheel;
  for (int k = 0; k < 3; ++k) s.side_bike[k] += b.side_bike[k];
  for (int f = 0; f < 3; ++f) {
    for (int k = 0; k < 3; ++k) s.side_reads[f][k] += b.side_reads[f][k];
    for (int w = 0; w < 4; ++w)
      for (int c = 0; c < 2; ++c) s.side_peak[f][w][c] = std::max(s.side_peak[f][w][c], b.side_peak[f][w][c]);
  }
  if (!b.last_analyzed.empty()) s.last_analyzed = b.last_analyzed;
  for (int k = 0; k < kSlots; ++k) {
    s.sl_blocks[k] += b.sl_blocks[k];
    s.sl_wheels_min[k] = std::min(s.sl_wheels_min[k], b.sl_wheels_min[k]);
    s.sl_wheels_max[k] = std::max(s.sl_wheels_max[k], b.sl_wheels_max[k]);
    s.sl_reads[k] += b.sl_reads[k];
    s.sl_coils[k] += b.sl_coils[k];
    for (int c = 0; c < kChans; ++c) s.sl_peak[k][c] = std::max(s.sl_peak[k][c], b.sl_peak[k][c]);
    if (!b.vehicle[k].empty()) {
      s.vehicle[k] = b.vehicle[k];
      s.vehicle_taps[k] = b.vehicle_taps[k];
    }
    if (!b.wheel_graph[k].empty()) {
      s.wheel_graph[k] = b.wheel_graph[k];
      s.wheel_taps[k] = b.wheel_taps[k];
    }
  }
  if (b.pushed) s.coil_pad = b.coil_pad;
  s.gm_blocks += b.gm_blocks;
  s.gm_bad += b.gm_bad;
  s.gm_no_path += b.gm_no_path;
  s.gm_no_cam += b.gm_no_cam;
  s.gm_no_target += b.gm_no_target;
  for (int k = 0; k < kWhys; ++k) s.gm_why[k] += b.gm_why[k];
  if (s.gm_bad_first.empty()) s.gm_bad_first = b.gm_bad_first;
  s.kept_moved += b.kept_moved;
  if (!b.kept_moved_names.empty() && s.kept_moved_names.find(b.kept_moved_names) == std::string::npos)
    s.kept_moved_names += (s.kept_moved_names.empty() ? "" : ", ") + b.kept_moved_names;
  s.fresh_checks += b.fresh_checks;
  s.fresh_differ += b.fresh_differ;
  if (s.fresh_first.empty()) s.fresh_first = b.fresh_first;
  for (int f = 0; f < kFams; ++f) {
    s.gm_min[f] = std::min(s.gm_min[f], b.gm_min[f]);
    s.gm_max[f] = std::max(s.gm_max[f], b.gm_max[f]);
  }
  s.gm_wheel_in_min = std::min(s.gm_wheel_in_min, b.gm_wheel_in_min);
  s.gm_wheel_in_max = std::max(s.gm_wheel_in_max, b.gm_wheel_in_max);
  s.gm_cam_min = std::min(s.gm_cam_min, b.gm_cam_min);
  s.gm_cam_max = std::max(s.gm_cam_max, b.gm_cam_max);
  for (int p = 0; p < kSlots; ++p) {
    s.lk_blocks[p] += b.lk_blocks[p];
    s.lk_car[p] += b.lk_car[p];
    s.lk_bike[p] += b.lk_bike[p];
    s.lk_other[p] += b.lk_other[p];
    s.lk_off[p] += b.lk_off[p];
    s.lk_bad[p] += b.lk_bad[p];
    s.lk_found[p] += b.lk_found[p];
    s.lk_none[p] += b.lk_none[p];
    s.lk_focused[p] += b.lk_focused[p];
    s.lk_unfocused[p] += b.lk_unfocused[p];
    s.lk_unfocused_one_view[p] += b.lk_unfocused_one_view[p];
    if (s.lk_first[p].empty()) s.lk_first[p] = b.lk_first[p];
    if (!b.lk_graph[p].empty()) s.lk_graph[p] = b.lk_graph[p];
  }
  s.lk_shared += b.lk_shared;
  s.lk_views_min = std::min(s.lk_views_min, b.lk_views_min);
  s.lk_views_max = std::max(s.lk_views_max, b.lk_views_max);
  s.lk_two_views += b.lk_two_views;
  b = TapStats{};
}

// pgr4_haptics_motor_sounds: each slot's classes' largest |sample| of this block, kept with the time
// rendered until the haptics take it (a block: 256 samples at 48 kHz).
void PublishMotors() {
  constexpr uint32_t kUs = 5333;  // 256 / 48000 s
  for (int s = 0; s < kSlots; ++s) {
    for (int c = 0; c < kMoHeard; ++c) {
      float pk = 0.0f;
      for (int k = 0; k < kBlock; ++k) pk = std::max(pk, std::fabs(g_ts.mo[s][c][k]));
      if (!std::isfinite(pk)) pk = 0.0f;
      uint64_t cur = g_mo[s][c].load(std::memory_order_relaxed);
      for (;;) {
        const float was = std::bit_cast<float>(uint32_t(cur >> 32));
        const uint64_t nv = uint64_t(std::bit_cast<uint32_t>(std::max(was, pk))) << 32 | uint64_t(uint32_t(cur) + kUs);
        if (g_mo[s][c].compare_exchange_weak(cur, nv, std::memory_order_relaxed)) break;
      }
    }
  }
}

// Probe: each slot's channels' largest |sample| this block (the values each pad's sounds carry).
void PeakSlots(TapStats& st) {
  for (int s = 0; s < kSlots; ++s) {
    if (!st.sl_blocks[s]) continue;
    for (int c = 0; c < kChans; ++c) {
      float pk = st.sl_peak[s][c];
      for (int k = 0; k < kBlock; ++k) pk = std::max(pk, std::fabs(g_ts.acc[s][c][k]));
      if (std::isfinite(pk)) st.sl_peak[s][c] = pk;
    }
  }
}

void OnRenderAll(PPCContext& ctx, uint8_t* base) {
  const bool coils = g_tap.load(std::memory_order_relaxed);
  const bool motors = g_mtap.load(std::memory_order_relaxed);
  if (!coils && !motors) {
    __imp__sub_82803D88(ctx, base);
    return;
  }
  t_motors = motors;
  TapStats& st = t_block_stats;
  const std::thread::id me = std::this_thread::get_id();
  if (g_ts.thread != me) {
    if (g_ts.thread != std::thread::id{}) ++st.threads;  // another thread renders: counted
    g_ts.thread = me;
  }
  Prepass(base, ctx.r3.u32, st);
  t_collect = g_ts.nlive > 0;
  __imp__sub_82803D88(ctx, base);
  t_collect = false;
  ++st.blocks;
  PeakSlots(st);
  if (motors) PublishMotors();
  if (coils) Push(st);  // the coils' ring: only while their thread reads it
  if (st.blocks >= 32) Merge(st);
}

template <int T>
void OnMixer(PPCContext& ctx, uint8_t* base, PPCFunc* orig) {
  if (!t_collect) {
    orig(ctx, base);
    return;
  }
  const uint32_t node = ctx.r3.u32, c = ctx.r4.u32;
  const bool render = U32(base, node + 0x10) != U32(base, c + 4);
  orig(ctx, base);
  if (render) Collect(base, node, c, T);
}

// ---- The renderer (the native haptics' thread) ----
struct RenderState {
  double fs = 0;
  float cur[kChans][kBlock] = {}, prev_s[kChans] = {}, now_s[kChans] = {};
  int pos = kBlock;           // in cur
  double frac = 0;
  bool primed = false;
  // Game mix: WorldSFXCompressor's state (DSP 8280AA48: +0x18.. the detector, +0x48 the current
  // gain, +0x4C the previous), the sample in its 256-sample block, its detector's coefficient.
  float gm_e[2] = {}, gm_cur = 1.0f, gm_prev = 1.0f, gm_mk = 1.0f;
  int gm_k = 0;
  float gm_a = 0.0f;
} g_rs;

// ---- The game's stages after the car's dry output (System.dat, work/audit_audio/graphs/dump/
// System.txt): CarInput -> OccludedSubmix (gain 1, master 1; effects FilterLimiter then
// InCarOcclusionFilter) -> MasterSFXMixer (input gain GamePausedPLF; effects WorldSFXSaturator then
// WorldSFXCompressor, makeup MasterSFXMixerVolume) -> MasterMixer (the player's SFX volume and
// MasterCompressor, by the output mode: not used, so neither changes the coils).
// SurroundSaturator (node 0x6F, update 8282E140; DSP 8280ADD8): drive = exp(driveDb x ln10 x
// 0.05), its knee = amount bounded to [0, 1], its output gain = y (x = 0); per sample
// out = sign(v) x y x f(drive x |v|), f(u) = u up to the knee, u / (u + 1 - knee) past it.
// Both saturators: driveDb 0, x 0, y 1 (FilterLimiter amount 0.5, WorldSFXSaturator amount 0.8).
float GameSat(float v, float knee) {
  const float u = std::fabs(v);
  return std::copysign(u <= knee ? u : u / (u + 1.0f - knee), v);
}
// An Array control (0x31): linear in (index - offset), bounded to its ends (RAPPORT_GRAPHES.md §2;
// for i in ]n-1, n[ the game reads one entry past the end: never here, the preset being whole).
float GameArray(const float* v, int n, float offset, float index) {
  const float x = index - offset;
  if (!(x > 0.0f)) return v[0];
  if (x >= float(n - 1)) return v[n - 1];
  const int i = int(x);
  return v[i] + (v[i + 1] - v[i]) * (x - float(i));
}
// WorldSFXCompressor's (SurroundCompressor 0x96) arrays, index CameraPreset, offset -1 (System.txt
// #084-#088): driving cameras (preset 0 to 4) take [1], the TV and scripted ones (-3 to -1) [0].
constexpr float kWcThreshold[2] = {0.0625f, 0.25f}, kWcAttack[2] = {0.005f, 0.05f},
                kWcRelease[2] = {1.5f, 2.0f}, kWcRatio[2] = {0.05f, 0.5f}, kWcGain[2] = {4.0f, 1.25f};

void Setup(double fs) {
  RenderState& s = g_rs;
  s = RenderState{};
  s.fs = fs;
  // WorldSFXCompressor's detector: exp(-1 / (0.01 x 48000)) at the game's 48 kHz (8280AA48:
  // 0x82A6D500 0.01, 0x82223318 48000), here at the coils' rate (the same 10 ms).
  s.gm_a = float(std::exp(-1.0 / (0.01 * fs)));
}
uint32_t Available() {
  return (g_w.load(std::memory_order_acquire) - g_r.load(std::memory_order_relaxed)) * kBlock +
         uint32_t(kBlock - g_rs.pos);
}
bool NextBlock() {
  const uint32_t r = g_r.load(std::memory_order_relaxed);
  if (g_w.load(std::memory_order_acquire) == r) return false;
  std::memcpy(g_rs.cur, g_ring[r % kRing].ch, sizeof(g_rs.cur));
  g_r.store(r + 1, std::memory_order_release);
  g_rs.pos = 0;
  return true;
}
// One input sample (48 kHz) forward; false when starved.
bool Advance() {
  RenderState& s = g_rs;
  if (s.pos >= kBlock && !NextBlock()) return false;
  for (int c = 0; c < kChans; ++c) {
    s.prev_s[c] = s.now_s[c];
    s.now_s[c] = s.cur[c][s.pos];
  }
  ++s.pos;
  return true;
}

}  // namespace

void SetTap(bool on) {
  g_tap.store(on, std::memory_order_relaxed);
  if (!on) g_pop.store(0, std::memory_order_relaxed);
}
bool TakePop(float& peak, double& span_s) {
  const uint64_t v = g_pop.exchange(0, std::memory_order_relaxed);
  if (!uint32_t(v)) return false;
  peak = std::bit_cast<float>(uint32_t(v >> 32));
  span_s = double(uint32_t(v)) * 1e-6;
  return true;
}
// For the sound's stages probe (pgr4_audio_stages.cpp), read only: the sound instance of a pad's
// vehicle by the game's own link, 0 for none.
uint32_t PadSoundInstance(const uint8_t* base, int pad) {
  if (pad < 0 || pad >= kSlots) return 0;
  const uint32_t root = U32(base, 0x82A236D8u);
  const uint32_t sys = Ok(root) ? U32(base, root + 0x2820u + 0x420u) : 0;
  const Link l = Resolve(base, sys, g_pad_vehicle[pad].load(std::memory_order_relaxed));
  return l.state == kLnOk ? l.inst : 0;
}
void SetPadVehicle(int pad, uint32_t vehicle) {
  if (pad >= 0 && pad < kSlots) g_pad_vehicle[pad].store(vehicle, std::memory_order_relaxed);
}
void SetCoilPad(int pad) { g_coil_pad.store(pad, std::memory_order_relaxed); }
int SlotOf(int pad) { return Slot(pad); }
void SetCoilRoadScale(float scale) {
  g_coil_road.store(std::isfinite(scale) ? std::clamp(scale, 0.0f, 1.0f) : 1.0f, std::memory_order_relaxed);
}
void SetCoilWheelSides(bool on) { g_coil_sides.store(on, std::memory_order_relaxed); }
void SetPopCeiling(float ceiling) {
  g_pop_ceiling.store(std::isfinite(ceiling) && ceiling > 0.0f ? ceiling : 0.0f, std::memory_order_relaxed);
}
void SetMotorTap(bool on) {
  g_mtap.store(on, std::memory_order_relaxed);
  if (!on)
    for (int s = 0; s < kSlots; ++s)
      for (int c = 0; c < kMoHeard; ++c) g_mo[s][c].store(0, std::memory_order_relaxed);
}
bool TakeMotors(int slot, float* peak, double& span_s) {
  uint32_t us = 0;
  if (slot < 0 || slot >= kSlots) slot = 0;
  for (int c = 0; c < kMoHeard; ++c) {
    const uint64_t v = g_mo[slot][c].exchange(0, std::memory_order_relaxed);
    const float p = std::bit_cast<float>(uint32_t(v >> 32));
    peak[c] = std::isfinite(p) ? std::max(p, 0.0f) : 0.0f;
    us = std::max(us, uint32_t(v));
  }
  span_s = double(us) * 1e-6;
  return us != 0;
}

void ResetRender() { g_rs.fs = 0; }

void MergeStats(Stats& a, const Stats& b) {
  a.frames += b.frames;
  a.starved += b.starved;
  a.dropped_samples += b.dropped_samples;
  for (int c = 0; c < kChans; ++c) {
    a.sq_in[c] += b.sq_in[c];
    a.in_peak[c] = std::max(a.in_peak[c], b.in_peak[c]);
  }
  for (int f = 0; f <= kFams; ++f) {
    a.sq_out[f] += b.sq_out[f];
    a.out_peak[f] = std::max(a.out_peak[f], b.out_peak[f]);
  }
  a.pop_capped += b.pop_capped;
  a.pop_samples += b.pop_samples;
  a.pop_pre_peak = std::max(a.pop_pre_peak, b.pop_pre_peak);
  if (b.pop_samples) a.pop_ceiling = b.pop_ceiling;
  a.fill_min_ms = std::min(a.fill_min_ms, b.fill_min_ms);
  a.fill_max_ms = std::max(a.fill_max_ms, b.fill_max_ms);
  a.n += b.n;
  a.gm_samples += b.gm_samples;
  a.gm_knee1 += b.gm_knee1;
  a.gm_knee2 += b.gm_knee2;
  a.gm_peak_in = std::max(a.gm_peak_in, b.gm_peak_in);
  a.gm_peak_sat1 = std::max(a.gm_peak_sat1, b.gm_peak_sat1);
  a.gm_peak_sat2 = std::max(a.gm_peak_sat2, b.gm_peak_sat2);
  a.gm_peak_out = std::max(a.gm_peak_out, b.gm_peak_out);
  a.gm_sq_in += b.gm_sq_in;
  a.gm_sq_out += b.gm_sq_out;
  a.gm_gain_min = std::min(a.gm_gain_min, b.gm_gain_min);
  a.gm_gain_max = std::max(a.gm_gain_max, b.gm_gain_max);
  a.gm_rms_max = std::max(a.gm_rms_max, b.gm_rms_max);
  if (b.gm_samples) a.gm_makeup = b.gm_makeup;
  a.gm_preset_min = std::min(a.gm_preset_min, b.gm_preset_min);
  a.gm_preset_max = std::max(a.gm_preset_max, b.gm_preset_max);
  a.gm_blocks += b.gm_blocks;
  a.gm_reducing += b.gm_reducing;
  a.gm_no_preset += b.gm_no_preset;
}

void Render(const float* prev_gain, const float* now_gain, uint32_t n, double fs, float* l, float* r,
            Stats& st) {
  RenderState& s = g_rs;
  if (s.fs != fs) Setup(fs);
  const float pop_ceiling = g_pop_ceiling.load(std::memory_order_relaxed);  // read once a render
  // The queue: at most 48 ms (a stalled reader catches up by dropping), primed at 12 ms.
  uint32_t avail = Available();
  st.fill_min_ms = std::min(st.fill_min_ms, float(avail / 48.0));
  st.fill_max_ms = std::max(st.fill_max_ms, float(avail / 48.0));
  while (avail > 2304 && g_w.load(std::memory_order_acquire) != g_r.load(std::memory_order_relaxed)) {
    st.dropped_samples += uint32_t(kBlock - s.pos);
    s.pos = kBlock;
    NextBlock();
    avail = Available();
  }
  if (!s.primed && avail >= 576) s.primed = true;
  const double step = 48000.0 / fs;
  // Game mix: WorldSFXCompressor's settings for the camera preset the game uses now (its arrays,
  // offset -1); its makeup MasterSFXMixerVolume = TVInstantCut x StartFadeIn x RaceFinished x
  // TVVehicleCut x WorldCompressorGain: the four fades (camera cuts, start, finish) are not read
  // here, only WorldCompressorGain.
  // The coils' pad's vehicle's camera preset (its slot, as Push).
  const int cs = Slot(g_coil_pad.load(std::memory_order_relaxed));
  const bool cam_ok = g_cam_ok[cs].load(std::memory_order_relaxed);
  const float preset = cam_ok ? g_cam_preset[cs].load(std::memory_order_relaxed) : 0.0f;
  const float wc_thr = GameArray(kWcThreshold, 2, -1.0f, preset), wc_atk = GameArray(kWcAttack, 2, -1.0f, preset),
              wc_rel = GameArray(kWcRelease, 2, -1.0f, preset), wc_ratio = GameArray(kWcRatio, 2, -1.0f, preset),
              wc_mk = GameArray(kWcGain, 2, -1.0f, preset);
  {
    if (!cam_ok) st.gm_no_preset += n;
    st.gm_preset_min = std::min(st.gm_preset_min, preset);
    st.gm_preset_max = std::max(st.gm_preset_max, preset);
    st.gm_makeup = wc_mk;
  }
  float pop_peak = 0.0f;  // the limiter family's largest |sample| in this render (starved: 0)
  for (uint32_t k = 0; k < n; ++k) {
    const float u = float(k + 1) / float(n);
    // The game's signal at this instant.
    bool starved = !s.primed;
    if (!starved) {
      s.frac += step;
      while (s.frac >= 1.0) {
        if (!Advance()) {
          starved = true;
          s.primed = false;
          s.frac = 0.0;
          break;
        }
        s.frac -= 1.0;
      }
    }
    if (starved) ++st.starved;
    float x[kChans];
    for (int c = 0; c < kChans; ++c)
      x[c] = starved ? 0.0f : Lerp(s.prev_s[c], s.now_s[c], float(s.frac));
    // Each family's sound as the game plays it, x the family's gain (the haptics' thread).
    for (int c = 0; c < kChans; ++c) {
      st.sq_in[c] += double(x[c]) * x[c];
      st.in_peak[c] = std::max(st.in_peak[c], std::fabs(x[c]));
    }
    pop_peak = std::max(pop_peak, std::fabs(x[kLimiter]));
    const float* y = x;
    float side[2] = {};
    for (int f = 0; f < kFams; ++f) {
      const float g = Lerp(prev_gain[f], now_gain[f], u);
      float o0, o1;
      if (f < kSkid) {
        o0 = o1 = g * y[f];
        // pgr4_haptics_coil_pop_ceiling: the pops cut at the ceiling, each sample.
        if (f == kLimiter && g != 0.0f) {
          ++st.pop_samples;
          st.pop_pre_peak = std::max(st.pop_pre_peak, std::fabs(o0));
          st.pop_ceiling = pop_ceiling;
          if (pop_ceiling > 0.0f && std::fabs(o0) > pop_ceiling) {
            ++st.pop_capped;
            o0 = o1 = std::copysign(pop_ceiling, o0);
          }
        }
      } else {
        o0 = g * y[ChanOf(f, 0)];
        o1 = g * y[ChanOf(f, 1)];
      }
      side[0] += o0;
      side[1] += o1;
      const float m = 0.5f * (o0 * o0 + o1 * o1);
      st.sq_out[f] += m;
      st.out_peak[f] = std::max({st.out_peak[f], std::fabs(o0), std::fabs(o1)});
    }
    {
      // The game's stages on the coils' sum (the game's mix): FilterLimiter (knee 0.5),
      // WorldSFXSaturator (knee 0.8), then WorldSFXCompressor (DSP 8280AA48), per sample as the
      // game: its detector on its input, e = a e + (1 - a) v^2 for each channel; its gain ramped
      // from the previous block's to the current one's over 256 samples (0x82A6D504 = 1/256),
      // x makeup; after each block, rms = sqrt(mean of the channels' e), target 1, or
      // ((rms - threshold) x ratio + threshold) / rms past the threshold; rising: + target x 256 /
      // (release x rate), at most 1; falling: - target x 256 / (attack x rate), not below the target.
      RenderState& g = s;
      float v[2] = {side[0], side[1]};
      for (int c = 0; c < 2; ++c) {
        st.gm_sq_in += 0.5 * double(v[c]) * v[c];
        st.gm_peak_in = std::max(st.gm_peak_in, std::fabs(v[c]));
        if (std::fabs(v[c]) > kFilterLimiterKnee) ++st.gm_knee1;
        v[c] = GameSat(v[c], kFilterLimiterKnee);
        st.gm_peak_sat1 = std::max(st.gm_peak_sat1, std::fabs(v[c]));
        if (std::fabs(v[c]) > 0.8f) ++st.gm_knee2;
        v[c] = GameSat(v[c], 0.8f);
        st.gm_peak_sat2 = std::max(st.gm_peak_sat2, std::fabs(v[c]));
        g.gm_e[c] = g.gm_a * g.gm_e[c] + (1.0f - g.gm_a) * v[c] * v[c];
      }
      const float gain = (g.gm_prev + (g.gm_cur - g.gm_prev) * (float(g.gm_k) / 256.0f)) * wc_mk;
      for (int c = 0; c < 2; ++c) {
        v[c] *= gain;
        st.gm_sq_out += 0.5 * double(v[c]) * v[c];
        st.gm_peak_out = std::max(st.gm_peak_out, std::fabs(v[c]));
      }
      st.gm_samples += 2;
      if (++g.gm_k >= 256) {
        g.gm_k = 0;
        const float rms = std::sqrt(std::max(0.0f, 0.5f * (g.gm_e[0] + g.gm_e[1])));
        const float target = rms > wc_thr ? ((rms - wc_thr) * wc_ratio + wc_thr) / rms : 1.0f;
        g.gm_prev = g.gm_cur;
        if (target > g.gm_cur) {
          g.gm_cur = std::min(1.0f, g.gm_cur + target * 256.0f / (wc_rel * float(fs)));
        } else if (target < g.gm_cur) {
          g.gm_cur = std::max(target, g.gm_cur - target * 256.0f / (wc_atk * float(fs)));
        }
        if (!std::isfinite(g.gm_cur)) g.gm_cur = g.gm_prev = 1.0f;
        ++st.gm_blocks;
        if (g.gm_cur < 1.0f) ++st.gm_reducing;
        st.gm_rms_max = std::max(st.gm_rms_max, rms);
        st.gm_gain_min = std::min(st.gm_gain_min, g.gm_cur);
        st.gm_gain_max = std::max(st.gm_gain_max, g.gm_cur);
      }
      l[k] = v[0];
      r[k] = v[1];
    }
  }
  st.frames += n;
  st.n += n;
  // pgr4_haptics_r2_pop_kick: this render's pop peak (the largest kept) and its length, until the
  // haptics take them.
  const uint32_t us = uint32_t(std::lround(double(n) / fs * 1e6));
  uint64_t cur = g_pop.load(std::memory_order_relaxed);
  for (;;) {
    const float pk = std::max(std::bit_cast<float>(uint32_t(cur >> 32)), pop_peak);
    const uint64_t nv = uint64_t(std::bit_cast<uint32_t>(pk)) << 32 | uint64_t(uint32_t(cur) + us);
    if (g_pop.compare_exchange_weak(cur, nv, std::memory_order_relaxed)) break;
  }
}

std::string RenderText(Stats& st, std::string& faults) {
  const auto fault = [&](const std::string& w) { faults += (faults.empty() ? "" : "; ") + w; };
  const double n = double(std::max<uint64_t>(st.n, 1));
  std::string in, out;
  for (int c = 0; c < kChans; ++c)
    in += fmt::format("{}{} {:.4f}/{:.3f}", c ? ", " : "", kChanNames[c], std::sqrt(st.sq_in[c] / n), st.in_peak[c]);
  for (int f = 0; f < kFams; ++f)
    out += fmt::format("{}{} {:.3f}/{:.2f}", f ? ", " : "", kFamNames[f],
                       std::sqrt(st.sq_out[f] / n), st.out_peak[f]);
  const std::string t = fmt::format(
      "; csp render: {} frames, starved {}, dropped {} samples, queued {:.1f}-{:.1f} ms; game "
      "signal RMS/peak: {}; out (x the families' gains) RMS/peak: {}",
      st.frames, st.starved, st.dropped_samples, st.fill_min_ms > st.fill_max_ms ? 0.0f : st.fill_min_ms,
      st.fill_max_ms, in, out);
  if (st.frames && st.starved * 10 > st.frames) fault(fmt::format("csp render starved {} of {} frames", st.starved, st.frames));
  if (st.dropped_samples > 4800) fault(fmt::format("csp render dropped {} samples (the tap ahead)", st.dropped_samples));
  for (int c = 0; c < kChans; ++c)
    if (!std::isfinite(st.sq_in[c])) fault(fmt::format("csp: {} not finite", kChanNames[c]));
  std::string gm, cap;
  if (st.pop_samples)
    cap = fmt::format("; pops' ceiling {}: cut {} of {} samples, their peak before {:.2f}",
                      st.pop_ceiling > 0.0f ? fmt::format("{:.2f}", st.pop_ceiling) : std::string("off"),
                      st.pop_capped, st.pop_samples, st.pop_pre_peak);
  if (st.gm_samples) {
    const double m = double(st.gm_samples);
    gm = fmt::format(
        "; game stages (on): the coils' sum RMS {:.3f} peak {:.2f}, past FilterLimiter's knee 0.5 "
        "{} of {} samples (peak after {:.2f}), past WorldSFXSaturator's knee 0.8 {} (peak after "
        "{:.2f}); WorldSFXCompressor: camera preset {:.0f} to {:.0f} (not read {} frames), makeup "
        "{:.2f}, gain {:.3f}-{:.3f}, reducing {} of {} blocks, RMS most {:.3f}; out RMS {:.3f} peak {:.2f}",
        std::sqrt(st.gm_sq_in / m), st.gm_peak_in, st.gm_knee1, st.gm_samples, st.gm_peak_sat1,
        st.gm_knee2, st.gm_peak_sat2, st.gm_preset_min > st.gm_preset_max ? 0.0f : st.gm_preset_min,
        st.gm_preset_max < st.gm_preset_min ? 0.0f : st.gm_preset_max, st.gm_no_preset, st.gm_makeup,
        st.gm_gain_min > st.gm_gain_max ? 1.0f : st.gm_gain_min, st.gm_gain_max, st.gm_reducing,
        st.gm_blocks, st.gm_rms_max, std::sqrt(st.gm_sq_out / m), st.gm_peak_out);
    if (!std::isfinite(st.gm_sq_out)) fault("csp game stages: not finite");
    if (st.gm_no_preset * 2 > st.frames) fault(fmt::format("csp game stages: camera preset not read {} of {} frames", st.gm_no_preset, st.frames));
  } else {
    gm = "; game stages: no sample";
  }
  st = Stats{};
  return t + cap + gm;
}

std::string ProbeText(std::string& faults, bool moving) {
  const auto fault = [&](const std::string& w) { faults += (faults.empty() ? "" : "; ") + w; };
  TapStats s;
  {
    std::lock_guard lock(g_stats_m);
    s = g_stats;
    g_stats = TapStats{};
  }
  std::string reads;
  for (int f = 0; f < kFams; ++f) reads += fmt::format("{}{} {}", f ? ", " : "", kFamNames[f], s.reads[f]);
  std::string offs;
  for (int w = 0; w < 4; ++w)
    if (s.offsets & (1u << w)) offs += fmt::format("{}{}", offs.empty() ? "" : " ", w);
  std::string t = fmt::format(
      "; csp tap: {} blocks ({} pushed, ring full {}), sounds per pad {} blocks "
      "(pgr4_haptics_sounds_per_pad), coils' pad {}, no vehicle's sounds {}, several focused {} (split "
      "screen, each pad its own: {}), wheels of no pad's vehicle {} (indices seen {}), mixers read at most "
      "{}, wrong node type {}, graphs read {} (last {}), other render threads {}; sounds read: {}",
      s.blocks, s.pushed, s.full, s.per_pad, s.coil_pad, s.no_focus, s.multi_focus,
      s.focus_split, s.unmatched_wheels, offs.empty() ? "none" : offs, s.live_max, s.bad_type, s.analyzed,
      s.last_analyzed.empty() ? "-" : s.last_analyzed, s.threads, reads) +
      fmt::format("; roads' rolling into the coils (pgr4_haptics_coil_road_scale) x {:.2f}: {} reads, up to "
                  "{:.4f} before, {:.4f} after",
                  s.road_scale, s.road_reads, s.road_before, s.road_after);
  if (s.road_reads && s.road_after > s.road_before * s.road_scale + 1e-6f)
    fault(fmt::format("csp tap: the roads' rolling past its scale ({:.4f} > {:.4f} x {:.2f})", s.road_after,
                      s.road_before, s.road_scale));
  // pgr4_haptics_coil_wheel_sides: where the wheels' sounds went, each wheel's peak per coil.
  {
    static const char* const kSideFam[3] = {"skids", "rolling", "knocks"};
    static const char* const kWheelName[4] = {"FL", "FR", "RL", "RR"};
    std::string w;
    for (int f = 0; f < 3; ++f) {
      w += fmt::format("{}{}: left alone {}, right alone {}, both {} (", f ? "; " : "", kSideFam[f],
                       s.side_reads[f][0], s.side_reads[f][1], s.side_reads[f][2]);
      for (int i = 0; i < 4; ++i)
        w += fmt::format("{}{} L {:.4f} R {:.4f}", i ? ", " : "", kWheelName[i], s.side_peak[f][i][0],
                         s.side_peak[f][i][1]);
      w += ")";
    }
    t += fmt::format("; wheels by side (pgr4_haptics_coil_wheel_sides) on in {} reads, off in {}: {}; "
                     "wheel indices out of 0-3: {}; a bike's wheel sounds (both coils, no sides): left "
                     "alone {}, right alone {}, both {}",
                     s.sides_on, s.sides_off, w, s.side_bad_wheel, s.side_bike[0], s.side_bike[1],
                     s.side_bike[2]);
    if (s.side_bike[0] || s.side_bike[1])
      fault(fmt::format("csp tap: a bike's wheel sounds sent to one coil alone ({})",
                        s.side_bike[0] + s.side_bike[1]));
    // Sides on: a known wheel's skid or rolling sent to both coils (only a sound of no wheel may be:
    // compared against the reads that had a wheel, which the peaks show). Sides off: any wheel sound
    // on one coil alone, the path before changed.
    for (int f = 0; f < 2; ++f)
      for (int i = 0; i < 4; ++i)
        if (s.sides_on && !s.sides_off && s.side_peak[f][i][0] > 0.0f && s.side_peak[f][i][1] > 0.0f)
          fault(fmt::format("csp tap: wheels by side on, the {} of wheel {} on both coils (L {:.4f} R {:.4f})",
                            kSideFam[f], kWheelName[i], s.side_peak[f][i][0], s.side_peak[f][i][1]));
    if (s.sides_off && !s.sides_on)
      for (int f = 0; f < 3; ++f)
        if (s.side_reads[f][0] || s.side_reads[f][1])
          fault(fmt::format("csp tap: wheels by side off, {} {} sent to one coil alone", s.side_reads[f][0] +
                            s.side_reads[f][1], kSideFam[f]));
    if (s.side_reads[2][0] || s.side_reads[2][1])
      fault(fmt::format("csp tap: the wheels' knocks sent to one coil alone ({})", s.side_reads[2][0] + s.side_reads[2][1]));
    if (s.side_bad_wheel) fault(fmt::format("csp tap: {} wheel sounds of a wheel index past 3", s.side_bad_wheel));
  }
  if (s.blocks == 0) fault("csp tap: no audio block rendered");
  if (s.full) fault(fmt::format("csp tap: ring full {} blocks (the coils' thread not reading)", s.full));
  if (moving && s.blocks && s.no_focus * 2 > s.blocks)
    fault(fmt::format("csp tap: no vehicle's sounds in {} of {} blocks", s.no_focus, s.blocks));
  if (s.multi_focus) fault(fmt::format("csp tap: several focused vehicles in {} blocks", s.multi_focus));
  if (s.bad_type) fault(fmt::format("csp tap: {} mixers of an unexpected node type", s.bad_type));
  if (s.threads) fault(fmt::format("csp tap: audio blocks rendered by {} other threads", s.threads));
  if (s.live_max >= uint32_t(kLiveMax)) fault(fmt::format("csp tap: the mixers' table full ({})", s.live_max));
  // Each slot: the vehicle whose sounds it carries, and their values.
  std::string sl;
  for (int k = 0; k < kSlots; ++k) {
    if (!s.sl_blocks[k] && !s.sl_coils[k]) continue;
    std::string pk;
    for (int c = 0; c < kChans; ++c)
      if (s.sl_peak[k][c] > 0.0f) pk += fmt::format("{}{} {:.3f}", pk.empty() ? "" : ", ", kChanNames[c], s.sl_peak[k][c]);
    sl += fmt::format(
        "; slot {}: {} blocks, vehicle \"{}\" ({} taps), wheels {}-{} graph \"{}\" ({} taps), sounds read {}, "
        "to the coils {} blocks, peaks: {}",
        k, s.sl_blocks[k], s.vehicle[k], s.vehicle_taps[k], s.sl_wheels_min[k] > s.sl_wheels_max[k] ? 0 : s.sl_wheels_min[k],
        s.sl_wheels_max[k], s.wheel_graph[k], s.wheel_taps[k], s.sl_reads[k], s.sl_coils[k], pk.empty() ? "none" : pk);
    if (s.sl_blocks[k] && s.sl_wheels_max[k] == 0) fault(fmt::format("csp tap: slot {}'s vehicle's wheels not found", k));
    if (s.sl_wheels_max[k] > 4) fault(fmt::format("csp tap: slot {}: {} wheels matched", k, s.sl_wheels_max[k]));
    if (s.sl_coils[k] && !s.sl_blocks[k] && moving)
      fault(fmt::format("csp tap: the coils on slot {} with no vehicle's sounds {} blocks", k, s.sl_coils[k]));
  }
  // The link: each pad with a vehicle in this window.
  std::string lk;
  for (int p = 0; p < kSlots; ++p) {
    if (!s.lk_blocks[p]) continue;
    lk += fmt::format(
        "{}pad {}: {} blocks (car {}, bike {}, other {}), manager off {}, handle not valid {}, its instance "
        "found {} / not among the sounds {}; focused {}, not focused {} (with one view {}); graph \"{}\"{}{}",
        lk.empty() ? "" : "; ", p, s.lk_blocks[p], s.lk_car[p], s.lk_bike[p], s.lk_other[p], s.lk_off[p],
        s.lk_bad[p], s.lk_found[p], s.lk_none[p], s.lk_focused[p], s.lk_unfocused[p], s.lk_unfocused_one_view[p],
        s.lk_graph[p], s.lk_first[p].empty() ? "" : "; first: ", s.lk_first[p]);
    if (s.lk_bad[p]) fault(fmt::format("csp link: pad {}'s vehicle handle not valid {} blocks", p, s.lk_bad[p]));
    if (s.lk_none[p]) fault(fmt::format("csp link: pad {}'s vehicle sounds not among the instances {} blocks", p, s.lk_none[p]));
    if (s.lk_unfocused_one_view[p])
      fault(fmt::format("csp link: one view, pad {}'s vehicle sounds not the focused ones {} blocks ({})", p,
                        s.lk_unfocused_one_view[p], s.lk_first[p]));
  }
  if (s.lk_shared) fault(fmt::format("csp link: two pads' vehicles on one sound instance {} blocks", s.lk_shared));
  const std::string link =
      fmt::format("; csp link (views {}-{}, two views {} blocks): {}", s.lk_views_min > s.lk_views_max ? 0 : s.lk_views_min,
                  s.lk_views_max, s.lk_two_views, lk.empty() ? "no pad's vehicle" : lk);
  // Game mix: each family's gain from the tap to the car's dry output (the game's mixers, this tick).
  std::string gm;
  if (s.gm_blocks) {
    std::string fams;
    for (int f = 0; f < kFams; ++f)
      if (s.gm_max[f] >= s.gm_min[f])
        fams += fmt::format("{}{} {:.3f}-{:.3f}", fams.empty() ? "" : ", ", kFamNames[f], s.gm_min[f], s.gm_max[f]);
    gm = fmt::format(
        "; game mix (on, {} blocks): gains to the car's dry output (least-most): {}; the wheels' "
        "share in the car {:.3f}-{:.3f}; the car's camera preset {:.0f} to {:.0f} (not found {} "
        "blocks); not readable {}, no way to the output {}, output not found {}",
        s.gm_blocks, fams.empty() ? "none" : fams, s.gm_wheel_in_min > s.gm_wheel_in_max ? 0.0f : s.gm_wheel_in_min,
        s.gm_wheel_in_max, s.gm_cam_min > s.gm_cam_max ? 0.0f : s.gm_cam_min,
        s.gm_cam_max < s.gm_cam_min ? 0.0f : s.gm_cam_max, s.gm_no_cam, s.gm_bad, s.gm_no_path,
        s.gm_no_target);
    std::string why;
    for (int k = 0; k < kWhys; ++k) why += fmt::format("{}{} {}", k ? ", " : "", kWhyNames[k], s.gm_why[k]);
    gm += fmt::format(
        "; not readable by cause: {} (first: {}); kept analyses whose graph record moved {} passes{}{}; "
        "kept analyses checked against a fresh one {}, differing {} (first: {})",
        why, s.gm_bad_first.empty() ? "-" : s.gm_bad_first, s.kept_moved,
        s.kept_moved_names.empty() ? "" : ": ", s.kept_moved_names, s.fresh_checks, s.fresh_differ,
        s.fresh_first.empty() ? "-" : s.fresh_first);
    if (s.gm_bad) fault(fmt::format("csp game mix: gains not readable {} times (taken as 1)", s.gm_bad));
    if (s.fresh_differ)
      fault(fmt::format("csp game mix: a kept graph's analysis differs from a fresh one {} times", s.fresh_differ));
    if (s.gm_no_path) fault(fmt::format("csp game mix: a tapped mixer with no way to the dry output {} times (taken as 1)", s.gm_no_path));
    if (s.gm_no_target) fault(fmt::format("csp game mix: the car's dry output not found {} blocks", s.gm_no_target));
    if (s.gm_no_cam * 2 > s.gm_blocks) fault(fmt::format("csp game mix: the camera preset not found {} of {} blocks", s.gm_no_cam, s.gm_blocks));
  } else {
    gm = "; game mix: no block";
  }
  return t + sl + link + gm;
}

}  // namespace pgr4_csp

uint32_t Pgr4PadSoundInstance(const uint8_t* base, int pad) { return pgr4_csp::PadSoundInstance(base, pad); }

REX_HOOK_RAW(sub_82803D88) { pgr4_csp::OnRenderAll(ctx, base); }
REX_HOOK_RAW(sub_827FD768) { pgr4_csp::OnMixer<5>(ctx, base, __imp__sub_827FD768); }
REX_HOOK_RAW(sub_827FC828) { pgr4_csp::OnMixer<6>(ctx, base, __imp__sub_827FC828); }
REX_HOOK_RAW(sub_827FB8E8) { pgr4_csp::OnMixer<7>(ctx, base, __imp__sub_827FB8E8); }
REX_HOOK_RAW(sub_827FE6C0) { pgr4_csp::OnMixer<8>(ctx, base, __imp__sub_827FE6C0); }
