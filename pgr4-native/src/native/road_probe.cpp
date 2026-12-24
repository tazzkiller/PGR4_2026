// Local addition (23/12/2026), development: the road probe (road_probe.h).
#include "road_probe.h"

#include "async_file.h"
#include "d3d12_device.h"
#include "log.h"

#include <d3d11.h>
#include <d3dcompiler.h>
#include <dxgi1_4.h>
#include <fmt/format.h>
#include <rex/cvar.h>
#include <rex/logging.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>

extern std::atomic<bool> g_pgr4_dev;  // draw.cpp: the development build's probes
REXCVAR_DECLARE(bool, pgr4_native_fg_light_mask);        // renderer.cpp: read here only to be written
REXCVAR_DECLARE(double, pgr4_native_fg_light_mask_min);  // down with each frame (tests while playing)

// Off since 23/12/2026 (Tazz: "oui range"): the flicker found (the lamps' halo map, draw.cpp
// pgr4_native_halo_second_pipeline), and the road drawn twice weighs on the GPU.
REXCVAR_DEFINE_BOOL(pgr4_native_road_probe, false, "PGR4 native",
                    "Development (pgr4_native_capture_dir set, never in the release): the road's draws "
                    "drawn again aside and compared, and the shown images against the drawn frames "
                    "(road_probe.csv, road_events.txt); read at each frame");
REXCVAR_DEFINE_BOOL(pgr4_native_road_probe_twins, true, "PGR4 native",
                    "Development, the road probe: the road's draws drawn again (off: the shown "
                    "images only); read at each frame");
REXCVAR_DEFINE_BOOL(pgr4_native_road_probe_screen, true, "PGR4 native",
                    "Development, the road probe: what the screen shows, generated frames too, while "
                    "the game's window is in front; read at each frame");
REXCVAR_DECLARE(std::string, pgr4_native_capture_dir);

namespace pgr4::native {

namespace {

using Microsoft::WRL::ComPtr;

constexpr uint32_t kStatBytes = 64;  // a draw's, below
constexpr uint32_t kHaloAt = RoadFlickerProbe::kMaxDraws * kStatBytes;
constexpr uint32_t kStatsBytes = kHaloAt + RoadFlickerProbe::kMaxRuns * 16;
constexpr float kNotDrawn = -2048.0f;  // the second drawing's clear
constexpr uint32_t kCell = 8;          // the grid's cells, pixels: the third mip of the screen
constexpr uint32_t kCellMip = 3;

// A draw's comparison, as the shader sums it.
struct Stat {
  uint32_t pixels, differ, over2, bad;  // compared, not bit for bit, over 2 % apart, not finite
  uint32_t real_lo, real_hi, twin_lo, twin_hi;  // luminance x 4096, 64 bits
  float worst;                                  // the largest difference, a share of the larger
  uint32_t right, bottom, left_inv, top_inv;    // the box of those over 2 % (65535 - left, - top)
  uint32_t over10, pad[2];
};
static_assert(sizeof(Stat) == kStatBytes);

constexpr char kCompareHlsl[] = R"(
Texture2D<float4> real_tex : register(t0, space0);
Texture2D<float4> twin_tex : register(t1, space0);
Texture2D<float> number_tex : register(t2, space0);
Texture2DArray<float4> views[] : register(t0, space1);
RWByteAddressBuffer o : register(u0);
cbuffer P : register(b0) { uint2 size; uint first; uint last; uint halo_view; uint halo_at; }
void Sum(uint at, float v) {
  uint add = uint(clamp(v, 0.0, 65000.0) * 4096.0 + 0.5), old;
  o.InterlockedAdd(at, add, old);
  if (old + add < old) o.InterlockedAdd(at + 4, 1u);
}
bool Bad(float3 v) { return any((asuint(v) & 0x7F800000u) == 0x7F800000u); }
[numthreads(8, 8, 1)]
void main(uint3 t : SV_DispatchThreadID) {
  if (t.x == 0 && t.y == 0 && halo_view != 0xFFFFFFFFu) {
    uint w, h, n;
    views[halo_view].GetDimensions(w, h, n);
    float3 sum = 0.0;
    float most = 0.0;
    [loop] for (uint y = 0; y < 45; ++y)
      [loop] for (uint x = 0; x < 80; ++x) {
        float3 c = views[halo_view].Load(int4((x * w + w / 2) / 80, (y * h + h / 2) / 45, 0, 0)).rgb;
        sum += c;
        most = max(most, max(c.r, max(c.g, c.b)));
      }
    o.Store4(halo_at, asuint(float4(sum / 3600.0, most)));
  }
  if (any(t.xy >= size)) return;
  uint number = uint(number_tex[t.xy] + 0.5);
  if (number < first || number > last) return;
  float3 b = twin_tex[t.xy].rgb;
  if (b.r < -1024.0) return;  // the draw left the pixel out
  float3 a = real_tex[t.xy].rgb;
  uint at = (number - 1) * 64, old;
  o.InterlockedAdd(at, 1u, old);
  if (Bad(a) || Bad(b)) {
    o.InterlockedAdd(at + 12, 1u, old);
    return;
  }
  const float3 kLuma = float3(0.2126, 0.7152, 0.0722);
  Sum(at + 16, dot(a, kLuma));
  Sum(at + 24, dot(b, kLuma));
  if (all(asuint(a) == asuint(b))) return;
  o.InterlockedAdd(at + 4, 1u, old);
  float3 r = abs(a - b) / max(max(abs(a), abs(b)), 0.001);
  float worst = max(r.r, max(r.g, r.b));
  o.InterlockedMax(at + 32, asuint(worst), old);
  if (worst > 0.1) o.InterlockedAdd(at + 52, 1u, old);
  if (worst > 0.02) {
    o.InterlockedAdd(at + 8, 1u, old);
    o.InterlockedMax(at + 36, t.x, old);
    o.InterlockedMax(at + 40, t.y, old);
    o.InterlockedMax(at + 44, 65535u - t.x, old);
    o.InterlockedMax(at + 48, 65535u - t.y, old);
  }
}
)";

// A cell: the image's mean color (10 bits a channel), the HUD-less copy's; our lamps' light there (a
// half), how many of its 64 pixels differ between the two by over 8/255 (8 bits) and how many our mask
// pass set (light_mask_pass.cpp, frac(image + 0.5); 8 bits); the road draw in its middle and how many of
// 16 points are road.
constexpr char kGridHlsl[] = R"(
Texture2D<float4> image_tex : register(t0, space0);
Texture2D<float4> hudless_tex : register(t1, space0);
Texture2D<float2> lamps_tex : register(t2, space0);
Texture2D<float> number_tex : register(t3, space0);
RWByteAddressBuffer o : register(u0);
cbuffer P : register(b0) {
  int4 rect; uint2 image_size; uint2 grid; uint2 lamps_size; uint2 number_size; uint has_hudless;
}
uint Pack(float3 c) {
  uint3 v = uint3(saturate(c) * 1023.0 + 0.5);
  return v.r | v.g << 10 | v.b << 20;
}
[numthreads(8, 8, 1)]
void main(uint3 t : SV_DispatchThreadID) {
  if (any(t.xy >= grid)) return;
  float3 f = 0.0, h = 0.0;
  uint differ = 0, forced = 0;
  for (uint y = 0; y < 8; ++y)
    for (uint x = 0; x < 8; ++x) {
      uint2 p = min(t.xy * 8 + uint2(x, y), image_size - 1);
      float3 a = image_tex[p].rgb;
      f += a;
      if (has_hudless) {
        float3 b = hudless_tex[p].rgb, d = abs(a - b);
        h += b;
        differ += max(d.r, max(d.g, d.b)) > 8.0 / 255.0 ? 1 : 0;
        float3 e = abs(b - frac(a + 0.5));  // equal but for the format's rounding
        forced += max(e.r, max(e.g, e.b)) < 1.5 / 255.0 ? 1 : 0;
      }
    }
  float light = 0.0;
  uint road = 0, number = 0;
  for (uint j = 0; j < 4; ++j)
    for (uint i = 0; i < 4; ++i) {
      float2 uv = (float2(t.xy * 8) + float2(i, j) * 2.0 + 1.0 - float2(rect.xy)) / float2(rect.zw);
      if (any(uv < 0.0) || any(uv >= 1.0)) continue;
      if (lamps_size.x) light = max(light, lamps_tex[uint2(uv * float2(lamps_size))].x);
      if (number_size.x) {
        uint n = uint(number_tex[uint2(uv * float2(number_size))] + 0.5);
        if (n) {
          ++road;
          if (!number || (i == 2 && j == 2)) number = n;
        }
      }
    }
  o.Store4((t.y * grid.x + t.x) * 16,
           uint4(Pack(f / 64.0), Pack(h / 64.0), f32tof16(light) | differ << 16 | forced << 24, number | road << 16));
}
)";

struct CompareParams {
  uint32_t size[2], first, last, halo_view, halo_at;
};
struct GridParams {
  int32_t rect[4];
  uint32_t image_size[2], grid[2], lamps_size[2], number_size[2], has_hudless;
};

int64_t QpcNs() {
  static const int64_t frequency = [] {
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    return int64_t(f.QuadPart);
  }();
  LARGE_INTEGER c;
  QueryPerformanceCounter(&c);
  return int64_t(double(c.QuadPart) * 1e9 / double(frequency));
}
int64_t QpcToNs(int64_t ticks) {
  static const int64_t frequency = [] {
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    return int64_t(f.QuadPart);
  }();
  return int64_t(double(ticks) * 1e9 / double(frequency));
}

float HalfToFloat(uint32_t h) {
  const uint32_t sign = (h & 0x8000) << 16, exponent = (h >> 10) & 31, mantissa = h & 1023;
  if (exponent == 0) return (sign ? -1.0f : 1.0f) * std::ldexp(float(mantissa), -24);
  const uint32_t bits = sign | (exponent == 31 ? 0x7F800000u : (exponent + 112) << 23) | mantissa << 13;
  float f;
  std::memcpy(&f, &bits, 4);
  return f;
}

std::string Vec(const float v[4]) { return fmt::format("{:g},{:g},{:g},{:g}", v[0], v[1], v[2], v[3]); }

// A drawn frame's grid, on its way to the grids' thread.
struct DrawnGrid {
  uint64_t frame = 0;
  int64_t at = 0;  // ns, its Swap's recording
  uint32_t w = 0, h = 0;
  bool chosen = false, on = false;
  uint32_t generated = 0, wrong_draws = 0;
  std::vector<uint32_t> raw;           // 4 words a cell
  std::vector<uint8_t> rgb, low, high;  // its colors, and the least and most of the 3 x 3 cells around
  uint32_t flicker = 0;                // set once the next one is there
};
// A shown image's grid (the desktop's third mip, BGRA).
struct ShownGrid {
  int64_t at = 0;  // ns, its present
  uint32_t w = 0, h = 0, missed = 0;
  std::vector<uint8_t> bgra;
};

std::atomic<bool> g_on{false}, g_screen_on{false};
std::atomic<HWND> g_window{nullptr};
std::atomic<int32_t> g_left{0}, g_top{0};  // the game's client area on its screen, pixels
RoadFlickerProbe* g_probe = nullptr;              // never freed: its threads run until the process ends

}  // namespace

struct RoadFlickerProbe::Slot {
  uint64_t frame = 0, fence = 0;
  bool pending = false, cleared = false;
  struct Run {
    uint32_t first = 0, last = 0, halo = 0;
    bool has_halo = false;
  };
  std::vector<Draw> records;
  std::vector<Run> runs;
  Swap swap;
  int64_t at = 0;
  uint32_t grid_w = 0, grid_h = 0;
  uint32_t missed[kMissCount] = {};
  ComPtr<ID3D12Resource> stats, grid;  // readback
  uint64_t grid_bytes = 0;
};

struct RoadFlickerProbe::Impl {
  ID3D12Device* device = nullptr;
  bool ready = false, failed = false;
  uint64_t frame = UINT64_MAX, fence = 0;
  Slot slots[kFrameSlots];
  Slot* cur = nullptr;
  uint64_t frames_skipped = 0;

  ComPtr<ID3D12RootSignature> compare_root, grid_root;
  ComPtr<ID3D12PipelineState> compare_pso, grid_pso;
  ComPtr<ID3DBlob> number_ps;
  ComPtr<ID3D12Resource> zero, out;  // the counts: zeros (upload), the pass's output
  // The second drawing's targets, the scene's size.
  ComPtr<ID3D12DescriptorHeap> rtv_heap;
  uint32_t rtv_stride = 0, rtv_set = 0;
  static constexpr uint32_t kRtvSets = 16;
  ComPtr<ID3D12Resource> twin, number;
  uint64_t twin_w = 0;
  uint32_t twin_h = 0;
  DXGI_FORMAT twin_format = DXGI_FORMAT_UNKNOWN, twin_view = DXGI_FORMAT_UNKNOWN;
  uint32_t region_w = 0, region_h = 0;  // the scene's part of them, the last run's
  // The Swap's.
  ComPtr<ID3D12Resource> image, grid_out;
  uint64_t grid_out_bytes = 0;
  struct Retired {
    uint64_t fence;
    ComPtr<ID3D12Resource> resource;
  };
  std::vector<Retired> retired;

  // The twins (A's map; their making on their thread).
  std::unordered_map<ID3D12PipelineState*, std::unique_ptr<Twins>> twins;
  std::mutex twins_mutex;
  std::condition_variable twins_wake;
  std::deque<Twins*> twins_jobs;

  // The draws' history (A, ReadSlot).
  struct History {
    uint64_t frame[2] = {UINT64_MAX, UINT64_MAX};
    float real[2] = {}, twin[2] = {};
    uint32_t pixels[2] = {};
    uint32_t views_hash[2] = {};
    float halo[2] = {};
    uint32_t record[2] = {};  // in its frame's slot
  };
  std::unordered_map<uint64_t, History> history;
  int64_t last_at = 0;

  std::unique_ptr<AsyncFile> csv, events;
  uint32_t events_written = 0;

  // Two seconds' sums (A).
  struct Period {
    uint32_t frames = 0, draws = 0, runs = 0, follows = 0, differ_draws = 0, wrong_draws = 0,
             wrong_frames = 0, jumps = 0, jumps_drawn = 0, steps = 0, on = 0;
    uint64_t pixels = 0, differ = 0, over2 = 0, bad = 0;
    float worst = 0.0f, halo_low = 1e9f, halo_high = 0.0f;
    uint32_t missed[kMissCount] = {};
  } period;
  int64_t period_at = 0;

  // The grids' thread.
  std::mutex grids_mutex;
  std::condition_variable grids_wake;
  std::deque<std::unique_ptr<DrawnGrid>> drawn_in;
  std::deque<std::unique_ptr<ShownGrid>> shown_in;

  void TwinsWorker();
  void ScreenWorker();
  void GridsWorker();
};

RoadFlickerProbe::RoadFlickerProbe() : impl_(std::make_unique<Impl>()) { run_.reserve(kMaxDraws); }

RoadFlickerProbe* RoadFlickerProbe::Active() { return g_on.load(std::memory_order_relaxed) ? g_probe : nullptr; }

void RoadFlickerProbe::BeginFrame(ID3D12Device* device, uint64_t frame, uint64_t fence,
                           uint64_t completed) {
  const bool on = g_pgr4_dev.load(std::memory_order_relaxed) && REXCVAR_GET(pgr4_native_road_probe);
  if (!on) {
    g_on.store(false, std::memory_order_relaxed);
    g_screen_on.store(false, std::memory_order_relaxed);
    return;
  }
  if (!g_probe) g_probe = new RoadFlickerProbe();
  g_probe->Begin(device, frame, fence, completed);
}

bool RoadFlickerProbe::Initialize(ID3D12Device* device) {
  Impl& m = *impl_;
  m.device = device;
  const pD3DCompile compile = D3DCompiler();
  if (!compile) return false;
  auto shader = [&](const char* text, size_t size, const char* target, ComPtr<ID3DBlob>* code) {
    ComPtr<ID3DBlob> error;
    const HRESULT hr =
        compile(text, size, "pgr4_road_probe.hlsl", nullptr, nullptr, "main", target,
                D3DCOMPILE_OPTIMIZATION_LEVEL3 | D3DCOMPILE_ENABLE_UNBOUNDED_DESCRIPTOR_TABLES, 0,
                code->ReleaseAndGetAddressOf(), &error);
    if (FAILED(hr))
      REXLOG_ERROR("PGR4 road probe: {}: {}", target,
                   error ? static_cast<const char*>(error->GetBufferPointer()) : "?");
    return SUCCEEDED(hr);
  };
  // `srvs` textures then the output in one table, the draws' textures in another, constants.
  auto pass = [&](const char* text, size_t size, uint32_t srvs, uint32_t constants, bool draws_views,
                  ComPtr<ID3D12RootSignature>* root, ComPtr<ID3D12PipelineState>* pso) {
    const D3D12_DESCRIPTOR_RANGE own[2] = {{D3D12_DESCRIPTOR_RANGE_TYPE_SRV, srvs, 0, 0, 0},
                                           {D3D12_DESCRIPTOR_RANGE_TYPE_UAV, 1, 0, 0, srvs}};
    const D3D12_DESCRIPTOR_RANGE table = {D3D12_DESCRIPTOR_RANGE_TYPE_SRV, UINT_MAX, 0, 1, 0};
    D3D12_ROOT_PARAMETER params[3] = {};
    params[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    params[0].DescriptorTable = {2, own};
    params[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    params[1].Constants = {0, 0, constants};
    params[2].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    params[2].DescriptorTable = {1, &table};
    const D3D12_ROOT_SIGNATURE_DESC rs = {draws_views ? 3u : 2u, params, 0, nullptr,
                                          D3D12_ROOT_SIGNATURE_FLAG_NONE};
    ComPtr<ID3DBlob> blob, error, code;
    if (FAILED(D3D12SerializeRootSignature(&rs, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &error)) ||
        FAILED(device->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(),
                                           IID_PPV_ARGS(root->ReleaseAndGetAddressOf())))) {
      REXLOG_ERROR("PGR4 road probe: root signature: {}",
                   error ? static_cast<const char*>(error->GetBufferPointer()) : "?");
      return false;
    }
    if (!shader(text, size, "cs_5_1", &code)) return false;
    D3D12_COMPUTE_PIPELINE_STATE_DESC pd = {};
    pd.pRootSignature = root->Get();
    pd.CS = {code->GetBufferPointer(), code->GetBufferSize()};
    if (FAILED(device->CreateComputePipelineState(&pd, IID_PPV_ARGS(pso->ReleaseAndGetAddressOf())))) {
      REXLOG_ERROR("PGR4 road probe: compute pipeline");
      return false;
    }
    return true;
  };
  constexpr char kNumberHlsl[] = "float4 main() : SV_Target { return 1.0; }";
  if (!shader(kNumberHlsl, sizeof(kNumberHlsl) - 1, "ps_5_1", &m.number_ps) ||
      !pass(kCompareHlsl, sizeof(kCompareHlsl) - 1, 3, sizeof(CompareParams) / 4, true,
            &m.compare_root, &m.compare_pso) ||
      !pass(kGridHlsl, sizeof(kGridHlsl) - 1, 4, sizeof(GridParams) / 4, false, &m.grid_root,
            &m.grid_pso))
    return false;
  if (!CreateBuffer(device, D3D12_HEAP_TYPE_UPLOAD, kStatsBytes, D3D12_RESOURCE_STATE_GENERIC_READ,
                    "road probe zeros", &m.zero))
    return false;
  void* at = nullptr;
  const D3D12_RANGE none = {0, 0};
  if (FAILED(m.zero->Map(0, &none, &at))) return false;
  std::memset(at, 0, kStatsBytes);
  m.zero->Unmap(0, nullptr);
  const D3D12_HEAP_PROPERTIES hp = {D3D12_HEAP_TYPE_DEFAULT};
  const D3D12_RESOURCE_DESC bd = BufferDesc(kStatsBytes, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS);
  if (FAILED(device->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &bd,
                                             D3D12_RESOURCE_STATE_UNORDERED_ACCESS, nullptr,
                                             IID_PPV_ARGS(&m.out))))
    return false;
  for (Slot& s : m.slots)
    if (!CreateBuffer(device, D3D12_HEAP_TYPE_READBACK, kStatsBytes, D3D12_RESOURCE_STATE_COPY_DEST,
                      "road probe readback", &s.stats))
      return false;
  const D3D12_DESCRIPTOR_HEAP_DESC hd = {D3D12_DESCRIPTOR_HEAP_TYPE_RTV, Impl::kRtvSets * 3,
                                         D3D12_DESCRIPTOR_HEAP_FLAG_NONE, 0};
  if (FAILED(device->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&m.rtv_heap)))) return false;
  m.rtv_stride = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
  const std::string dir = REXCVAR_GET(pgr4_native_capture_dir);
  m.csv = AsyncFile::Create(dir + "\\road_probe.csv");
  m.events = AsyncFile::Create(dir + "\\road_events.txt");
  if (!m.csv || !m.events) {
    REXLOG_ERROR("PGR4 road probe: files in {} not made", dir);
    return false;
  }
  m.csv->Append(
      "# draws,frame,ms,dt_ms,dlssg_chosen,dlssg_on,generated,gpu_busy_ms,frame_draws,road_draws,runs,"
      "follow_same_pipeline,pixels,differ_px,over2_px,over10_px,bad_px,differ_draws,wrong_draws,worst,"
      "jumps,jumps_in_the_drawn_only,steps,halo_mean,halo_max,c12y,no_twins,no_state,no_room,no_run,"
      "no_target\n"
      "# drawn,frame,ms,dlssg_on,road_cells,flicker_cells,differ_cells,mask_changes,light_cells,"
      "mask_cells,mask_on,mask_min\n"
      "# shown,ms,missed,drawn_frame,distance,dlssg_on,outside6,outside12,outside24,worst,flicker,"
      "flicker_masked,flicker_light,flip,flip_out12,flip_flicker,masked,masked_out12,masked_flicker,"
      "copy,copy_out12,copy_flicker\n"
      "# mask_cells: the road's cells our mask pass set; mask_changes: those set in one of two frames "
      "that follow. flip, masked, copy: the road's cells of a generated image, by the drawn frames "
      "around it: set in some of them only, in all, in none\n");
  std::thread([&m] { m.TwinsWorker(); }).detach();
  std::thread([&m] { m.GridsWorker(); }).detach();
  std::thread([&m] { m.ScreenWorker(); }).detach();
  REXLOG_INFO("PGR4 road probe: on, files in {}", dir);
  return true;
}

void RoadFlickerProbe::Begin(ID3D12Device* device, uint64_t frame, uint64_t fence, uint64_t completed) {
  Impl& m = *impl_;
  if (m.failed) return;
  if (!m.ready) {
    if (!Initialize(device)) {
      REXLOG_ERROR("PGR4 road probe: off");
      m.failed = true;
      return;
    }
    m.ready = true;
    m.period_at = QpcNs();
  }
  g_on.store(true, std::memory_order_relaxed);
  g_screen_on.store(REXCVAR_GET(pgr4_native_road_probe_screen), std::memory_order_relaxed);
  if (frame == m.frame) return;
  m.frame = frame;
  m.fence = fence;
  twins_on_ = REXCVAR_GET(pgr4_native_road_probe_twins);
  run_.clear();
  // The frames the GPU is done with, in order.
  for (;;) {
    Slot* next = nullptr;
    for (Slot& s : m.slots)
      if (s.pending && s.fence <= completed && (!next || s.frame < next->frame)) next = &s;
    if (!next) break;
    ReadSlot(*next);
    next->pending = false;
  }
  std::erase_if(m.retired, [&](const Impl::Retired& r) { return r.fence <= completed; });
  Slot& s = m.slots[frame % kFrameSlots];
  if (s.pending || s.fence > completed) {
    m.cur = nullptr;
    ++m.frames_skipped;
    return;
  }
  s.frame = frame;
  s.fence = fence;
  s.cleared = false;
  s.records.clear();
  s.runs.clear();
  m.cur = &s;
}

void RoadFlickerProbe::SetViews(ID3D12DescriptorHeap* heap, uint32_t base, uint32_t stride) {
  heap_ = heap;
  view_base_ = base;
  view_stride_ = stride;
}

D3D12_CPU_DESCRIPTOR_HANDLE RoadFlickerProbe::ViewCpu(uint32_t index) const {
  D3D12_CPU_DESCRIPTOR_HANDLE h = heap_->GetCPUDescriptorHandleForHeapStart();
  h.ptr += size_t(view_base_ + index) * view_stride_;
  return h;
}
D3D12_GPU_DESCRIPTOR_HANDLE RoadFlickerProbe::ViewGpu(uint32_t index) const {
  D3D12_GPU_DESCRIPTOR_HANDLE h = heap_->GetGPUDescriptorHandleForHeapStart();
  h.ptr += uint64_t(view_base_ + index) * view_stride_;
  return h;
}

void RoadFlickerProbe::Retire(ComPtr<ID3D12Resource>&& r) {
  if (r) impl_->retired.push_back({impl_->fence, std::move(r)});
}

const RoadFlickerProbe::Twins* RoadFlickerProbe::TwinsFor(ID3D12PipelineState* first,
                                            const D3D12_GRAPHICS_PIPELINE_STATE_DESC& desc) {
  Impl& m = *impl_;
  auto it = m.twins.find(first);
  if (it == m.twins.end()) {
    auto t = std::make_unique<Twins>();
    t->first = first;  // held: its address stays its own
    t->desc = desc;
    auto keep = [](D3D12_SHADER_BYTECODE& code, std::vector<uint8_t>& bytes) {
      const auto* const p = static_cast<const uint8_t*>(code.pShaderBytecode);
      if (p && code.BytecodeLength) bytes.assign(p, p + code.BytecodeLength);
      code.pShaderBytecode = bytes.empty() ? nullptr : bytes.data();
      code.BytecodeLength = bytes.size();
    };
    keep(t->desc.VS, t->vs);
    keep(t->desc.PS, t->ps);
    keep(t->desc.GS, t->gs);
    Twins* const job = t.get();
    it = m.twins.emplace(first, std::move(t)).first;
    {
      std::lock_guard<std::mutex> lock(m.twins_mutex);
      m.twins_jobs.push_back(job);
    }
    m.twins_wake.notify_one();
  }
  const Twins* const t = it->second.get();
  return t->state.load(std::memory_order_acquire) == 1 ? t : nullptr;
}

void RoadFlickerProbe::Impl::TwinsWorker() {
  SetThreadDescription(GetCurrentThread(), L"PGR4 road probe pipelines");
  SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
  uint32_t made = 0;
  for (;;) {
    Twins* t;
    {
      std::unique_lock<std::mutex> lock(twins_mutex);
      twins_wake.wait(lock, [this] { return !twins_jobs.empty(); });
      t = twins_jobs.front();
      twins_jobs.pop_front();
    }
    const HRESULT second = device->CreateGraphicsPipelineState(&t->desc, IID_PPV_ARGS(&t->second));
    // The draw's number (the blend factor, OMSetBlendFactor) where the draw's depth is the scene's.
    D3D12_GRAPHICS_PIPELINE_STATE_DESC d = t->desc;
    d.PS = {number_ps->GetBufferPointer(), number_ps->GetBufferSize()};
    d.NumRenderTargets = 1;
    for (DXGI_FORMAT& f : d.RTVFormats) f = DXGI_FORMAT_UNKNOWN;
    d.RTVFormats[0] = DXGI_FORMAT_R16_FLOAT;
    d.DepthStencilState.DepthWriteMask = D3D12_DEPTH_WRITE_MASK_ZERO;
    d.BlendState.IndependentBlendEnable = FALSE;
    D3D12_RENDER_TARGET_BLEND_DESC& b = d.BlendState.RenderTarget[0];
    b = {};
    b.BlendEnable = TRUE;
    b.SrcBlend = b.SrcBlendAlpha = D3D12_BLEND_BLEND_FACTOR;
    b.DestBlend = b.DestBlendAlpha = D3D12_BLEND_ZERO;
    b.BlendOp = b.BlendOpAlpha = D3D12_BLEND_OP_ADD;
    b.LogicOp = D3D12_LOGIC_OP_NOOP;
    b.RenderTargetWriteMask = D3D12_COLOR_WRITE_ENABLE_ALL;
    const HRESULT number = SUCCEEDED(second)
                               ? device->CreateGraphicsPipelineState(&d, IID_PPV_ARGS(&t->number))
                               : second;
    const bool ok = SUCCEEDED(second) && SUCCEEDED(number);
    t->state.store(ok ? 1 : 2, std::memory_order_release);
    ++made;
    if (!ok)
      PGR4_LOG_FIRST(10, ERROR, "PGR4 road probe: a second pipeline failed ({:08X}, {:08X})",
                     uint32_t(second), uint32_t(number));
    else
      PGR4_LOG_FIRST(20, INFO, "PGR4 road probe: {} road pipelines with their second one", made);
  }
}

bool RoadFlickerProbe::EnsureTargets(const Draw& d) {
  Impl& m = *impl_;
  const D3D12_RESOURCE_DESC c = d.color->GetDesc();
  if (m.twin && m.twin_w == c.Width && m.twin_h == c.Height && m.twin_format == d.color_resource &&
      m.twin_view == d.color_view)
    return true;
  Retire(std::move(m.twin));
  Retire(std::move(m.number));
  const D3D12_HEAP_PROPERTIES hp = {D3D12_HEAP_TYPE_DEFAULT};
  D3D12_RESOURCE_DESC rd = {D3D12_RESOURCE_DIMENSION_TEXTURE2D, 0, c.Width, c.Height, 1, 1,
                            d.color_resource, {1, 0}};
  rd.Flags = D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET;
  D3D12_CLEAR_VALUE cv = {};
  cv.Format = d.color_view;
  for (float& v : cv.Color) v = kNotDrawn;
  HRESULT hr = m.device->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd,
                                                 D3D12_RESOURCE_STATE_RENDER_TARGET, &cv,
                                                 IID_PPV_ARGS(&m.twin));
  rd.Format = cv.Format = DXGI_FORMAT_R16_FLOAT;
  for (float& v : cv.Color) v = 0.0f;
  if (SUCCEEDED(hr))
    hr = m.device->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd,
                                           D3D12_RESOURCE_STATE_RENDER_TARGET, &cv,
                                           IID_PPV_ARGS(&m.number));
  if (FAILED(hr)) {
    PGR4_WARN_ONCE("PGR4 road probe: the second drawing's targets failed {:08X}", uint32_t(hr));
    m.twin.Reset();
    m.number.Reset();
    return false;
  }
  // The next three views: those in use may still be read by the recorder's replay.
  m.rtv_set = (m.rtv_set + 1) % Impl::kRtvSets;
  D3D12_CPU_DESCRIPTOR_HANDLE h = m.rtv_heap->GetCPUDescriptorHandleForHeapStart();
  h.ptr += size_t(m.rtv_set) * 3 * m.rtv_stride;
  D3D12_RENDER_TARGET_VIEW_DESC vd = {};
  vd.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
  vd.Format = d.color_view;
  m.device->CreateRenderTargetView(m.twin.Get(), &vd, h);
  h.ptr += m.rtv_stride;
  vd.Format = DXGI_FORMAT_R16_FLOAT;
  m.device->CreateRenderTargetView(m.number.Get(), &vd, h);
  h.ptr += m.rtv_stride;
  vd.Format = DXGI_FORMAT_R16G16_FLOAT;  // Upscaler::kMotionFormat, nothing written
  m.device->CreateRenderTargetView(nullptr, &vd, h);
  m.twin_w = c.Width;
  m.twin_h = c.Height;
  m.twin_format = d.color_resource;
  m.twin_view = d.color_view;
  if (m.cur) m.cur->cleared = false;
  REXLOG_INFO("PGR4 road probe: the second drawing's targets {}x{}, format {}", c.Width, c.Height,
              int(d.color_view));
  return true;
}

void RoadFlickerProbe::Add(const Draw& d) {
  const Slot* const s = impl_->cur;
  if (!s || s->records.size() + run_.size() >= kMaxDraws) return Missed(kMissFull);
  run_.push_back(d);
}

void RoadFlickerProbe::Drop() {
  missed_[kMissTarget].fetch_add(uint32_t(run_.size()), std::memory_order_relaxed);
  run_.clear();
}

void RoadFlickerProbe::End(ID3D12GraphicsCommandList* list, const Shared& s) {
  Impl& m = *impl_;
  if (run_.empty()) return;
  Slot* const slot = m.cur;
  if (!slot || !heap_ || slot->runs.size() >= kMaxRuns || !EnsureTargets(run_[0])) {
    missed_[kMissRuns].fetch_add(uint32_t(run_.size()), std::memory_order_relaxed);
    run_.clear();
    return;
  }
  D3D12_CPU_DESCRIPTOR_HANDLE twin_rtv = m.rtv_heap->GetCPUDescriptorHandleForHeapStart();
  twin_rtv.ptr += size_t(m.rtv_set) * 3 * m.rtv_stride;
  D3D12_CPU_DESCRIPTOR_HANDLE number_rtv = twin_rtv, no_motion = twin_rtv;
  number_rtv.ptr += m.rtv_stride;
  no_motion.ptr += 2 * size_t(m.rtv_stride);
  if (!slot->cleared) {
    slot->cleared = true;
    const float not_drawn[4] = {kNotDrawn, kNotDrawn, kNotDrawn, kNotDrawn}, zero[4] = {};
    list->ClearRenderTargetView(twin_rtv, not_drawn, 0, nullptr);
    list->ClearRenderTargetView(number_rtv, zero, 0, nullptr);
    if (slot->runs.empty()) {
      D3D12_RESOURCE_BARRIER b = TransitionBarrier(
          m.out.Get(), D3D12_RESOURCE_STATE_UNORDERED_ACCESS, D3D12_RESOURCE_STATE_COPY_DEST);
      list->ResourceBarrier(1, &b);
      list->CopyBufferRegion(m.out.Get(), 0, m.zero.Get(), 0, kStatsBytes);
      std::swap(b.Transition.StateBefore, b.Transition.StateAfter);
      list->ResourceBarrier(1, &b);
    }
  }

  auto root = [&] {
    ID3D12DescriptorHeap* heaps[] = {s.views, s.samplers};
    list->SetDescriptorHeaps(2, heaps);
    list->SetGraphicsRootSignature(s.root);
    list->SetGraphicsRootDescriptorTable(s.memory_index, s.memory);
    list->SetGraphicsRootDescriptorTable(s.sampler_index, s.sampler);
    list->SetGraphicsRootDescriptorTable(s.view_index, s.view);
  };
  auto state = [&](const Draw& d, ID3D12PipelineState* pso, const float blend[4], uint32_t rt_count,
                   const D3D12_CPU_DESCRIPTOR_HANDLE* rtvs) {
    for (uint32_t i = 0; i < kRootSlots; ++i)
      if (d.cbv[i]) list->SetGraphicsRootConstantBufferView(i, d.cbv[i]);
    list->SetPipelineState(pso);
    list->IASetPrimitiveTopology(d.topology);
    list->RSSetViewports(1, &d.viewport);
    list->RSSetScissorRects(1, &d.scissor);
    list->OMSetBlendFactor(blend);
    list->OMSetStencilRef(d.stencil_ref);
    list->OMSetRenderTargets(rt_count, rtvs, FALSE, d.dsv.ptr ? &d.dsv : nullptr);
    if (d.has_ibv) list->IASetIndexBuffer(&d.ibv);
  };
  auto issue = [&](const Draw& d) {
    if (d.indexed)
      list->DrawIndexedInstanced(d.count, 1, d.first_index, 0, 0);
    else
      list->DrawInstanced(d.count, 1, 0, 0);
  };
  const uint32_t first = uint32_t(slot->records.size()) + 1;
  root();
  for (uint32_t i = 0; i < run_.size(); ++i) {
    const float number = float(first + i), blend[4] = {number, number, number, number};
    state(run_[i], run_[i].twins->number.Get(), blend, 1, &number_rtv);
    issue(run_[i]);
  }
  // The first pipeline set with everything, then everything again with the second, which draws: as
  // Encode does for the sky (pgr4_native_sky_second_pipeline).
  for (const Draw& d : run_) {
    D3D12_CPU_DESCRIPTOR_HANDLE rtvs[kTargets];
    std::memcpy(rtvs, d.rtv, sizeof(rtvs));
    rtvs[0] = twin_rtv;
    if (d.motion && d.rt_count) rtvs[d.rt_count - 1] = no_motion;
    root();
    state(d, d.twins->first.Get(), d.blend, d.rt_count, rtvs);
    root();
    state(d, d.twins->second.Get(), d.blend, d.rt_count, rtvs);
    issue(d);
  }

  const Draw& d0 = run_[0];
  const uint32_t w = uint32_t(std::min<uint64_t>(
      uint64_t(std::ceil(d0.viewport.TopLeftX + d0.viewport.Width)), m.twin_w));
  const uint32_t h =
      std::min<uint32_t>(uint32_t(std::ceil(d0.viewport.TopLeftY + d0.viewport.Height)), m.twin_h);
  m.region_w = std::max(m.region_w, w);
  m.region_h = std::max(m.region_h, h);
  const uint32_t view =
      uint32_t(slot - m.slots) * (kMaxRuns * kRunViews + kSwapViews) +
      uint32_t(slot->runs.size()) * kRunViews;
  D3D12_SHADER_RESOURCE_VIEW_DESC sd = {};
  sd.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
  sd.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
  sd.Texture2D.MipLevels = 1;
  sd.Format = d0.color_srv;
  m.device->CreateShaderResourceView(d0.color, &sd, ViewCpu(view));
  m.device->CreateShaderResourceView(m.twin.Get(), &sd, ViewCpu(view + 1));
  sd.Format = DXGI_FORMAT_R16_FLOAT;
  m.device->CreateShaderResourceView(m.number.Get(), &sd, ViewCpu(view + 2));
  D3D12_UNORDERED_ACCESS_VIEW_DESC ud = {};
  ud.Format = DXGI_FORMAT_R32_TYPELESS;
  ud.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
  ud.Buffer.NumElements = kStatsBytes / 4;
  ud.Buffer.Flags = D3D12_BUFFER_UAV_FLAG_RAW;
  m.device->CreateUnorderedAccessView(m.out.Get(), nullptr, &ud, ViewCpu(view + 3));

  constexpr D3D12_RESOURCE_STATES kTarget = D3D12_RESOURCE_STATE_RENDER_TARGET,
                                  kRead = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
  // The scene's target is in RENDER_TARGET at its draws (RenderTargets::Bind), and back in it here:
  // its tracked state (A's) does not change.
  D3D12_RESOURCE_BARRIER b[3] = {TransitionBarrier(d0.color, kTarget, kRead),
                                 TransitionBarrier(m.twin.Get(), kTarget, kRead),
                                 TransitionBarrier(m.number.Get(), kTarget, kRead)};
  list->ResourceBarrier(3, b);
  list->SetComputeRootSignature(m.compare_root.Get());
  list->SetPipelineState(m.compare_pso.Get());
  list->SetComputeRootDescriptorTable(0, ViewGpu(view));
  list->SetComputeRootDescriptorTable(2, s.view);
  Slot::Run run;
  run.first = first;
  run.last = first + uint32_t(run_.size()) - 1;
  for (const Draw& d : run_)
    if (d.halo_view != UINT32_MAX) {
      run.halo = d.halo_view;
      run.has_halo = true;
      break;
    }
  CompareParams p = {};
  p.size[0] = w;
  p.size[1] = h;
  p.first = run.first;
  p.last = run.last;
  p.halo_view = run.has_halo ? run.halo : UINT32_MAX;
  p.halo_at = kHaloAt + uint32_t(slot->runs.size()) * 16;
  list->SetComputeRoot32BitConstants(1, sizeof(p) / 4, &p, 0);
  list->Dispatch((w + 7) / 8, (h + 7) / 8, 1);
  for (D3D12_RESOURCE_BARRIER& x : b) std::swap(x.Transition.StateBefore, x.Transition.StateAfter);
  list->ResourceBarrier(3, b);

  slot->runs.push_back(run);
  slot->records.insert(slot->records.end(), run_.begin(), run_.end());
  run_.clear();
}

void RoadFlickerProbe::OnSwap(ID3D12GraphicsCommandList* list, const Swap& s) {
  Impl& m = *impl_;
  Slot* const slot = m.cur;
  g_window.store(s.window, std::memory_order_relaxed);
  if (s.window) {
    POINT origin = {0, 0};
    MONITORINFO mi = {sizeof(mi)};
    if (ClientToScreen(s.window, &origin) &&
        GetMonitorInfoW(MonitorFromWindow(s.window, MONITOR_DEFAULTTONEAREST), &mi)) {
      g_left.store(origin.x - mi.rcMonitor.left, std::memory_order_relaxed);
      g_top.store(origin.y - mi.rcMonitor.top, std::memory_order_relaxed);
    }
  }
  if (!slot || !heap_ || !s.image || !run_.empty()) return;
  const D3D12_RESOURCE_DESC id = s.image->GetDesc();
  const uint32_t gw = uint32_t(id.Width) / kCell, gh = id.Height / kCell;
  if (!gw || !gh) return;
  const uint64_t bytes = uint64_t(gw) * gh * 16;
  const D3D12_HEAP_PROPERTIES hp = {D3D12_HEAP_TYPE_DEFAULT};
  if (m.image) {
    const D3D12_RESOURCE_DESC now = m.image->GetDesc();
    if (now.Width != id.Width || now.Height != id.Height || now.Format != id.Format)
      Retire(std::move(m.image));
  }
  if (!m.image) {
    REXLOG_INFO("PGR4 road probe: the image {}x{}, format {}{}, the HUD-less copy's {}", id.Width,
                id.Height, int(id.Format), s.hdr ? " (HDR: the screen's colors are not its own)" : "",
                s.hudless ? int(s.hudless->GetDesc().Format) : 0);
    const D3D12_RESOURCE_DESC rd = {D3D12_RESOURCE_DIMENSION_TEXTURE2D, 0, id.Width, id.Height, 1, 1,
                                    id.Format, {1, 0}};
    if (FAILED(m.device->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &rd,
                                                 D3D12_RESOURCE_STATE_COPY_DEST, nullptr,
                                                 IID_PPV_ARGS(&m.image))))
      return;
  }
  if (m.grid_out_bytes != bytes) {
    Retire(std::move(m.grid_out));
    const D3D12_RESOURCE_DESC bd = BufferDesc(bytes, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS);
    m.grid_out_bytes = 0;
    if (FAILED(m.device->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &bd,
                                                 D3D12_RESOURCE_STATE_UNORDERED_ACCESS, nullptr,
                                                 IID_PPV_ARGS(&m.grid_out))))
      return;
    m.grid_out_bytes = bytes;
  }
  if (slot->grid_bytes != bytes) {
    slot->grid.Reset();  // the GPU is done with this slot's
    slot->grid_bytes = 0;
    if (!CreateBuffer(m.device, D3D12_HEAP_TYPE_READBACK, bytes, D3D12_RESOURCE_STATE_COPY_DEST,
                      "road probe grid readback", &slot->grid))
      return;
    slot->grid_bytes = bytes;
  }
  constexpr D3D12_RESOURCE_STATES kRead = D3D12_RESOURCE_STATE_NON_PIXEL_SHADER_RESOURCE;
  const bool numbers = !slot->runs.empty() && m.number;
  D3D12_RESOURCE_BARRIER b[4];
  uint32_t nb = 0;
  b[nb++] = TransitionBarrier(s.image, D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_COPY_SOURCE);
  list->ResourceBarrier(nb, b);
  list->CopyResource(m.image.Get(), s.image);
  std::swap(b[0].Transition.StateBefore, b[0].Transition.StateAfter);
  b[nb++] = TransitionBarrier(m.image.Get(), D3D12_RESOURCE_STATE_COPY_DEST, kRead);
  if (s.hudless) b[nb++] = TransitionBarrier(s.hudless, D3D12_RESOURCE_STATE_PRESENT, kRead);
  if (numbers)
    b[nb++] = TransitionBarrier(m.number.Get(), D3D12_RESOURCE_STATE_RENDER_TARGET, kRead);
  list->ResourceBarrier(nb, b);

  const uint32_t view = uint32_t(slot - m.slots) * (kMaxRuns * kRunViews + kSwapViews) +
                        kMaxRuns * kRunViews;
  auto srv = [&](uint32_t at, ID3D12Resource* r, DXGI_FORMAT format) {
    D3D12_SHADER_RESOURCE_VIEW_DESC sd = {};
    sd.Format = format;
    sd.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    sd.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    sd.Texture2D.MipLevels = 1;
    m.device->CreateShaderResourceView(r, &sd, ViewCpu(view + at));
  };
  srv(0, m.image.Get(), id.Format);
  srv(1, s.hudless, s.hudless ? s.hudless->GetDesc().Format : id.Format);
  srv(2, s.lamps, s.lamps ? s.lamps->GetDesc().Format : DXGI_FORMAT_R16G16_FLOAT);
  srv(3, numbers ? m.number.Get() : nullptr, DXGI_FORMAT_R16_FLOAT);
  D3D12_UNORDERED_ACCESS_VIEW_DESC ud = {};
  ud.Format = DXGI_FORMAT_R32_TYPELESS;
  ud.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
  ud.Buffer.NumElements = uint32_t(bytes / 4);
  ud.Buffer.Flags = D3D12_BUFFER_UAV_FLAG_RAW;
  m.device->CreateUnorderedAccessView(m.grid_out.Get(), nullptr, &ud, ViewCpu(view + 4));

  ID3D12DescriptorHeap* heaps[] = {heap_};
  list->SetDescriptorHeaps(1, heaps);
  list->SetComputeRootSignature(m.grid_root.Get());
  list->SetPipelineState(m.grid_pso.Get());
  list->SetComputeRootDescriptorTable(0, ViewGpu(view));
  GridParams p = {};
  std::memcpy(p.rect, s.rect, sizeof(p.rect));
  if (p.rect[2] <= 0) p.rect[2] = int32_t(id.Width);
  if (p.rect[3] <= 0) p.rect[3] = int32_t(id.Height);
  p.image_size[0] = uint32_t(id.Width);
  p.image_size[1] = id.Height;
  p.grid[0] = gw;
  p.grid[1] = gh;
  p.lamps_size[0] = s.lamps ? s.lamps_w : 0;
  p.lamps_size[1] = s.lamps ? s.lamps_h : 0;
  p.number_size[0] = numbers ? m.region_w : 0;
  p.number_size[1] = numbers ? m.region_h : 0;
  p.has_hudless = s.hudless ? 1 : 0;
  m.region_w = m.region_h = 0;
  list->SetComputeRoot32BitConstants(1, sizeof(p) / 4, &p, 0);
  list->Dispatch((gw + 7) / 8, (gh + 7) / 8, 1);

  nb = 0;
  b[nb++] = TransitionBarrier(m.image.Get(), kRead, D3D12_RESOURCE_STATE_COPY_DEST);
  if (s.hudless) b[nb++] = TransitionBarrier(s.hudless, kRead, D3D12_RESOURCE_STATE_PRESENT);
  if (numbers)
    b[nb++] = TransitionBarrier(m.number.Get(), kRead, D3D12_RESOURCE_STATE_RENDER_TARGET);
  list->ResourceBarrier(nb, b);
  D3D12_RESOURCE_BARRIER ob[2] = {
      TransitionBarrier(m.grid_out.Get(), D3D12_RESOURCE_STATE_UNORDERED_ACCESS,
                        D3D12_RESOURCE_STATE_COPY_SOURCE),
      TransitionBarrier(m.out.Get(), D3D12_RESOURCE_STATE_UNORDERED_ACCESS,
                        D3D12_RESOURCE_STATE_COPY_SOURCE)};
  const uint32_t no = slot->runs.empty() ? 1 : 2;
  list->ResourceBarrier(no, ob);
  list->CopyBufferRegion(slot->grid.Get(), 0, m.grid_out.Get(), 0, bytes);
  if (no == 2) list->CopyBufferRegion(slot->stats.Get(), 0, m.out.Get(), 0, kStatsBytes);
  for (D3D12_RESOURCE_BARRIER& x : ob) std::swap(x.Transition.StateBefore, x.Transition.StateAfter);
  list->ResourceBarrier(no, ob);
  slot->swap = s;
  slot->swap.image = slot->swap.hudless = slot->swap.lamps = nullptr;
  slot->at = QpcNs();
  slot->grid_w = gw;
  slot->grid_h = gh;
  for (uint32_t i = 0; i < kMissCount; ++i)
    slot->missed[i] = missed_[i].exchange(0, std::memory_order_relaxed);
  slot->pending = true;
}

namespace {
// What the same draw of another frame was given that this one was not.
std::string Changes(const RoadFlickerProbe::Draw& a, const RoadFlickerProbe::Draw& b) {
  std::string t;
  auto vec = [&](const char* name, const float (&x)[4], const float (&y)[4]) {
    if (std::memcmp(x, y, sizeof(x))) t += fmt::format(" {} {} -> {}", name, Vec(x), Vec(y));
  };
  auto word = [&](const char* name, uint32_t x, uint32_t y) {
    if (x != y) t += fmt::format(" {} {:08X} -> {:08X}", name, x, y);
  };
  vec("c5", a.c5, b.c5);
  vec("c10", a.c10, b.c10);
  vec("c11", a.c11, b.c11);
  vec("c12", a.c12, b.c12);
  vec("c15", a.c15, b.c15);
  vec("c26", a.c26, b.c26);
  vec("c32", a.c32, b.c32);
  vec("c33", a.c33, b.c33);
  vec("c34", a.c34, b.c34);
  vec("c35", a.c35, b.c35);
  for (uint32_t i = 0; i < 9; ++i) vec(fmt::format("c{}", 188 + i).c_str(), a.c188[i], b.c188[i]);
  for (uint32_t i = 0; i < 8; ++i) word(fmt::format("bools{}", i).c_str(), a.bools[i], b.bools[i]);
  word("light map", a.light_map, b.light_map);
  word("light map view", a.light_map_view, b.light_map_view);
  word("halo", a.halo, b.halo);
  word("halo view", a.halo_view, b.halo_view);
  word("textures", a.views_hash, b.views_hash);
  word("constants", a.floats_hash, b.floats_hash);
  vec("time", a.sys_time, b.sys_time);
  vec("scene", a.sys_scene, b.sys_scene);
  if (a.follows != b.follows) t += b.follows ? " now after the same pipeline" : " now after another pipeline";
  if (a.twins != b.twins) t += " another pipeline";
  if (a.ps != b.ps) t += " another shader";
  return t.empty() ? " nothing" : t;
}
std::string DrawValues(const RoadFlickerProbe::Draw& d) {
  std::string lamps;
  for (const auto& c : d.c188) lamps += (lamps.empty() ? "" : " | ") + Vec(c);
  return fmt::format(
      "draw {} ps {:016X} vs {:016X} mesh {:08X}+{} vertices {:08X} view {}{}: light map {:08X} (view "
      "{}), halo {:08X} (view {}), textures {:08X}, constants {:08X}, bools {:08X} {:08X} {:08X} {:08X} {:08X}, c5 {} c10 "
      "{} c11 {} c12 {} c15 {} c26 {} c32 {} c33 {} c34 {} c35 {} c188-c196 {}",
      d.draw_index, d.ps, d.vs, d.index_address, d.guest_count, d.vertices, d.view,
      d.follows ? ", right after a draw of the same pipeline" : "", d.light_map,
      int32_t(d.light_map_view), d.halo, int32_t(d.halo_view), d.views_hash, d.floats_hash, d.bools[0], d.bools[4],
      d.bools[5], d.bools[6], d.bools[7], Vec(d.c5), Vec(d.c10), Vec(d.c11), Vec(d.c12), Vec(d.c15),
      Vec(d.c26), Vec(d.c32), Vec(d.c33), Vec(d.c34), Vec(d.c35), lamps);
}
}  // namespace

void RoadFlickerProbe::ReadSlot(Slot& s) {
  Impl& m = *impl_;
  const double ms = double(s.at) / 1e6;
  Impl::Period& p = m.period;
  uint32_t follows = 0, differ_draws = 0, wrong_draws = 0, jumps = 0, jumps_drawn = 0, steps = 0,
           reported = 0;
  uint64_t pixels = 0, differ = 0, over2 = 0, over10 = 0, bad = 0;
  float worst = 0.0f, halo[4] = {};
  if (!s.runs.empty()) {
    void* data = nullptr;
    const D3D12_RANGE range = {0, kStatsBytes};
    if (SUCCEEDED(s.stats->Map(0, &range, &data))) {
      const auto* const bytes = static_cast<const uint8_t*>(data);
      for (size_t r = 0; r < s.runs.size(); ++r)
        if (s.runs[r].has_halo) {
          std::memcpy(halo, bytes + kHaloAt + r * 16, 16);
          break;
        }
      for (size_t i = 0; i < s.records.size(); ++i) {
        const Draw& d = s.records[i];
        Stat st;
        std::memcpy(&st, bytes + i * kStatBytes, sizeof(st));
        follows += d.follows;
        pixels += st.pixels;
        differ += st.differ;
        over2 += st.over2;
        over10 += st.over10;
        bad += st.bad;
        worst = std::max(worst, st.worst);
        differ_draws += st.differ != 0;
        const uint32_t n = st.pixels - st.bad;
        const float real = n ? float((double(st.real_hi) * 4294967296.0 + st.real_lo) / 4096.0 / n) : 0;
        const float twin = n ? float((double(st.twin_hi) * 4294967296.0 + st.twin_lo) / 4096.0 / n) : 0;
        if (st.over2) {
          ++wrong_draws;
          if (m.events_written < 4000 && reported < 6) {
            ++reported;
            ++m.events_written;
            m.events->Append(fmt::format(
                "WRONG frame {} ({:.1f} ms, DLSS-G {}): {} of {} pixels over 2 % ({} over 10 %), worst "
                "{:.3f}, box {},{}-{},{}, luminance {:.5f} drawn, {:.5f} drawn again (x{:.4f}); {}\n",
                s.frame, ms, s.swap.dlssg_on ? "on" : "off", st.over2, st.pixels, st.over10, st.worst,
                65535 - st.left_inv, 65535 - st.top_inv, st.right, st.bottom, real, twin,
                twin > 0 ? real / twin : 0.0f, DrawValues(d)));
            if (i > 0)
              m.events->Append(fmt::format("    before it: {}\n", DrawValues(s.records[i - 1])));
          }
        }
        // Its light over the frames: gone and back (JUMP), or changed at once (STEP).
        const uint64_t key = (uint64_t(d.index_address) << 32 | d.guest_count) ^
                             uint64_t(d.vertices) * 0x9E3779B97F4A7C15ull ^ d.ps ^ d.view;
        Impl::History& hist = m.history[key];
        if (hist.frame[0] == s.frame) continue;  // drawn twice this frame: its first
        if (n >= 256 && hist.frame[0] == s.frame - 1 && hist.pixels[0] >= 256) {
          auto near_size = [](uint32_t a, uint32_t b, float share) {
            return std::abs(float(a) - float(b)) <= share * float(std::max(a, b));
          };
          const float d0 = std::abs(real - hist.real[0]);
          if (d0 > 0.15f * std::max(real, hist.real[0]) && near_size(n, hist.pixels[0], 0.1f)) ++steps;
          if (hist.frame[1] == s.frame - 2 && near_size(n, hist.pixels[0], 0.25f) &&
              near_size(n, hist.pixels[1], 0.25f)) {
            const float d1 = std::abs(hist.real[0] - hist.real[1]), d2 = std::abs(real - hist.real[1]);
            const float most = std::max({real, hist.real[0], hist.real[1]});
            if (std::min(d0, d1) > 0.1f * most && d2 < 0.3f * std::min(d0, d1)) {
              ++jumps;
              // Its second drawing did not jump: the pipeline's fault, not its inputs'.
              const bool only = std::abs(hist.twin[0] - hist.twin[1]) < 0.3f * d1;
              jumps_drawn += only;
              if (m.events_written < 4000 && jumps <= 6) {
                ++m.events_written;
                m.events->Append(fmt::format(
                    "JUMP frame {}: luminance {:.5f} -> {:.5f} -> {:.5f} ({} pixels), drawn again {:.5f} "
                    "-> {:.5f} -> {:.5f}{}; halo {:.5f} -> {:.5f} -> {:.5f}; textures {:08X} -> {:08X} -> "
                    "{:08X}; {}\n",
                    s.frame - 1, hist.real[1], hist.real[0], real, n, hist.twin[1], hist.twin[0], twin,
                    only ? " (THE DRAWN ONE ONLY)" : "", hist.halo[1], hist.halo[0], halo[0],
                    hist.views_hash[1], hist.views_hash[0], d.views_hash, DrawValues(d)));
                const Slot &s1 = m.slots[(s.frame - 1) % kFrameSlots],
                           &s2 = m.slots[(s.frame - 2) % kFrameSlots];
                if (s1.frame == s.frame - 1 && s2.frame == s.frame - 2 &&
                    hist.record[0] < s1.records.size() && hist.record[1] < s2.records.size()) {
                  const Draw &r1 = s1.records[hist.record[0]], &r2 = s2.records[hist.record[1]];
                  m.events->Append(fmt::format("    changed into it:{}\n    changed out of it:{}\n",
                                               Changes(r2, r1), Changes(r1, d)));
                }
              }
            }
          }
        }
        hist.frame[1] = hist.frame[0];
        hist.real[1] = hist.real[0];
        hist.twin[1] = hist.twin[0];
        hist.pixels[1] = hist.pixels[0];
        hist.views_hash[1] = hist.views_hash[0];
        hist.halo[1] = hist.halo[0];
        hist.record[1] = hist.record[0];
        hist.frame[0] = s.frame;
        hist.real[0] = real;
        hist.twin[0] = twin;
        hist.pixels[0] = n;
        hist.views_hash[0] = d.views_hash;
        hist.halo[0] = halo[0];
        hist.record[0] = uint32_t(i);
      }
      const D3D12_RANGE none = {0, 0};
      s.stats->Unmap(0, &none);
    }
    if (m.history.size() > 20000) m.history.clear();
  }
  m.csv->Append(fmt::format(
      "draws,{},{:.3f},{:.3f},{},{},{},{:.3f},{},{},{},{},{},{},{},{},{},{},{},{:.5f},{},{},{},{:.6f},"
      "{:.6f},{:g},{},{},{},{},{}\n",
      s.frame, ms, m.last_at ? double(s.at - m.last_at) / 1e6 : 0.0, int(s.swap.dlssg_chosen),
      int(s.swap.dlssg_on), s.swap.generated, s.swap.gpu_busy_ms, s.swap.draws, s.records.size(),
      s.runs.size(), follows, pixels, differ, over2, over10, bad, differ_draws, wrong_draws, worst,
      jumps, jumps_drawn, steps, halo[0], halo[3], s.records.empty() ? 0.0f : s.records[0].c12[1],
      s.missed[kMissTwins], s.missed[kMissState], s.missed[kMissFull], s.missed[kMissRuns],
      s.missed[kMissTarget]));
  m.last_at = s.at;
  ++p.frames;
  p.on += s.swap.dlssg_on;
  p.draws += uint32_t(s.records.size());
  p.runs += uint32_t(s.runs.size());
  p.follows += follows;
  p.differ_draws += differ_draws;
  p.wrong_draws += wrong_draws;
  p.wrong_frames += wrong_draws != 0;
  p.jumps += jumps;
  p.jumps_drawn += jumps_drawn;
  p.steps += steps;
  p.pixels += pixels;
  p.differ += differ;
  p.over2 += over2;
  p.bad += bad;
  p.worst = std::max(p.worst, worst);
  if (!s.runs.empty()) {
    p.halo_low = std::min(p.halo_low, halo[0]);
    p.halo_high = std::max(p.halo_high, halo[0]);
  }
  for (uint32_t i = 0; i < kMissCount; ++i) p.missed[i] += s.missed[i];
  if (s.at - m.period_at >= 2'000'000'000ll) {
    m.period_at = s.at;
    REXLOG_INFO(
        "PGR4 road probe over 2 s: {} frames (DLSS-G on in {}, {} not followed so far), {} road draws in "
        "{} runs ({} right after one of the same pipeline), {} pixels compared: {} not the same ({} "
        "draws), {} over 2 % ({} draws in {} frames{}), worst {:.4f}, {} not finite; light: {} jumps ({} "
        "in the drawn one only), {} steps; the lamps' halo {:.5f}..{:.5f}; not taken: {} without a second "
        "pipeline yet, {} of another state, {} without room, {} in runs not compared, {} without their "
        "target",
        p.frames, p.on, m.frames_skipped, p.draws, p.runs, p.follows, p.pixels, p.differ, p.differ_draws,
        p.over2, p.wrong_draws, p.wrong_frames, p.wrong_draws ? " FAULT" : "", p.worst, p.bad, p.jumps,
        p.jumps_drawn, p.steps, p.halo_low > p.halo_high ? 0.0f : p.halo_low, p.halo_high,
        p.missed[kMissTwins], p.missed[kMissState], p.missed[kMissFull], p.missed[kMissRuns],
        p.missed[kMissTarget]);
    p = {};
  }
  // The grid, to its thread.
  void* data = nullptr;
  const D3D12_RANGE range = {0, size_t(s.grid_bytes)};
  if (s.grid && SUCCEEDED(s.grid->Map(0, &range, &data))) {
    auto g = std::make_unique<DrawnGrid>();
    g->frame = s.frame;
    g->at = s.at;
    g->w = s.grid_w;
    g->h = s.grid_h;
    g->chosen = s.swap.dlssg_chosen;
    g->on = s.swap.dlssg_on;
    g->generated = s.swap.generated;
    g->wrong_draws = wrong_draws;
    g->raw.resize(size_t(g->w) * g->h * 4);
    std::memcpy(g->raw.data(), data, g->raw.size() * 4);
    const D3D12_RANGE none = {0, 0};
    s.grid->Unmap(0, &none);
    {
      std::lock_guard<std::mutex> lock(m.grids_mutex);
      if (m.drawn_in.size() < 64) m.drawn_in.push_back(std::move(g));
    }
    m.grids_wake.notify_one();
  }
}

// The screen's images (DXGI's desktop duplication), only while the game's window is in front: no other
// window's image is ever read.
void RoadFlickerProbe::Impl::ScreenWorker() {
  SetThreadDescription(GetCurrentThread(), L"PGR4 road probe screen");
  const HMODULE module = LoadLibraryW(L"d3d11.dll");
  const auto create = module ? reinterpret_cast<PFN_D3D11_CREATE_DEVICE>(
                                   reinterpret_cast<void*>(GetProcAddress(module, "D3D11CreateDevice")))
                             : nullptr;
  if (!create) {
    REXLOG_ERROR("PGR4 road probe: no d3d11.dll, the screen is not read");
    return;
  }
  constexpr uint32_t kStaging = 4;
  ComPtr<ID3D11Device> dev;
  ComPtr<ID3D11DeviceContext> ctx;
  ComPtr<IDXGIOutputDuplication> dup;
  ComPtr<ID3D11Texture2D> mips, staging[kStaging];
  ComPtr<ID3D11ShaderResourceView> mips_srv;
  uint32_t width = 0, height = 0, at = 0;
  struct Waiting {
    bool used = false;
    int64_t at = 0;
    uint32_t missed = 0;
  } waiting[kStaging];
  auto drop = [&] {
    dup.Reset();
    for (Waiting& w : waiting) w.used = false;
  };
  auto in_front = [] {
    const HWND w = g_window.load(std::memory_order_relaxed);
    return w && GetForegroundWindow() == GetAncestor(w, GA_ROOT);
  };
  auto take = [&](uint32_t i) {  // waits for the copy, then hands it over
    if (!std::exchange(waiting[i].used, false)) return;
    D3D11_MAPPED_SUBRESOURCE mapped;
    if (FAILED(ctx->Map(staging[i].Get(), 0, D3D11_MAP_READ, 0, &mapped))) return;
    auto g = std::make_unique<ShownGrid>();
    g->at = waiting[i].at;
    g->missed = waiting[i].missed;
    g->w = width >> kCellMip;
    g->h = height >> kCellMip;
    g->bgra.resize(size_t(g->w) * g->h * 4);
    for (uint32_t y = 0; y < g->h; ++y)
      std::memcpy(g->bgra.data() + size_t(y) * g->w * 4,
                  static_cast<const uint8_t*>(mapped.pData) + size_t(y) * mapped.RowPitch, g->w * 4);
    ctx->Unmap(staging[i].Get(), 0);
    {
      std::lock_guard<std::mutex> lock(grids_mutex);
      if (shown_in.size() < 256) shown_in.push_back(std::move(g));
    }
    grids_wake.notify_one();
  };
  for (;;) {
    if (!g_on.load(std::memory_order_relaxed) || !g_screen_on.load(std::memory_order_relaxed) ||
        !in_front()) {
      drop();
      Sleep(50);
      continue;
    }
    if (!dup) {
      const HMONITOR monitor =
          MonitorFromWindow(g_window.load(std::memory_order_relaxed), MONITOR_DEFAULTTONEAREST);
      ComPtr<IDXGIFactory1> factory;
      ComPtr<IDXGIAdapter1> adapter, found_adapter;
      ComPtr<IDXGIOutput> output, found;
      if (SUCCEEDED(CreateDXGIFactory1(IID_PPV_ARGS(&factory))))
        for (UINT a = 0; !found && factory->EnumAdapters1(a, adapter.ReleaseAndGetAddressOf()) == S_OK;
             ++a)
          for (UINT o = 0; adapter->EnumOutputs(o, output.ReleaseAndGetAddressOf()) == S_OK; ++o) {
            DXGI_OUTPUT_DESC od;
            if (SUCCEEDED(output->GetDesc(&od)) && od.Monitor == monitor) {
              found = output;
              found_adapter = adapter;
              break;
            }
          }
      ComPtr<IDXGIOutput1> output1;
      HRESULT hr = E_FAIL;
      if (found && SUCCEEDED(found.As(&output1))) {
        dev.Reset();
        ctx.Reset();
        mips.Reset();
        mips_srv.Reset();
        for (auto& s : staging) s.Reset();
        width = height = 0;
        hr = create(found_adapter.Get(), D3D_DRIVER_TYPE_UNKNOWN, nullptr,
                    D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0, D3D11_SDK_VERSION, &dev, nullptr, &ctx);
        if (SUCCEEDED(hr)) hr = output1->DuplicateOutput(dev.Get(), &dup);
      }
      if (FAILED(hr)) {
        PGR4_LOG_FIRST(5, WARN, "PGR4 road probe: the screen's duplication failed {:08X}", uint32_t(hr));
        drop();
        Sleep(500);
        continue;
      }
      PGR4_LOG_FIRST(5, INFO, "PGR4 road probe: the screen read while the game is in front");
    }
    DXGI_OUTDUPL_FRAME_INFO info = {};
    ComPtr<IDXGIResource> resource;
    HRESULT hr = dup->AcquireNextFrame(50, &info, &resource);
    if (hr == DXGI_ERROR_WAIT_TIMEOUT) continue;
    if (FAILED(hr)) {
      drop();
      continue;
    }
    ComPtr<ID3D11Texture2D> desktop;
    if (info.LastPresentTime.QuadPart == 0 || !in_front() || FAILED(resource.As(&desktop))) {
      dup->ReleaseFrame();
      continue;
    }
    D3D11_TEXTURE2D_DESC td;
    desktop->GetDesc(&td);
    if (td.Width != width || td.Height != height) {
      width = td.Width;
      height = td.Height;
      D3D11_TEXTURE2D_DESC md = {};
      md.Width = width;
      md.Height = height;
      md.MipLevels = kCellMip + 1;
      md.ArraySize = 1;
      md.Format = td.Format;
      md.SampleDesc.Count = 1;
      md.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
      md.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;
      hr = dev->CreateTexture2D(&md, nullptr, mips.ReleaseAndGetAddressOf());
      if (SUCCEEDED(hr))
        hr = dev->CreateShaderResourceView(mips.Get(), nullptr, mips_srv.ReleaseAndGetAddressOf());
      D3D11_TEXTURE2D_DESC sd = {};
      sd.Width = width >> kCellMip;
      sd.Height = height >> kCellMip;
      sd.MipLevels = sd.ArraySize = 1;
      sd.Format = td.Format;
      sd.SampleDesc.Count = 1;
      sd.Usage = D3D11_USAGE_STAGING;
      sd.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
      for (auto& s : staging)
        if (SUCCEEDED(hr)) hr = dev->CreateTexture2D(&sd, nullptr, s.ReleaseAndGetAddressOf());
      for (Waiting& w : waiting) w.used = false;
      REXLOG_INFO("PGR4 road probe: the screen is {}x{}, format {}{}", width, height, int(td.Format),
                  FAILED(hr) ? " (its copies failed)" : "");
      if (FAILED(hr) || td.Format != DXGI_FORMAT_B8G8R8A8_UNORM) {
        dup->ReleaseFrame();
        REXLOG_WARN("PGR4 road probe: the screen is not read");
        return;
      }
    }
    ctx->CopySubresourceRegion(mips.Get(), 0, 0, 0, 0, desktop.Get(), 0, nullptr);
    dup->ReleaseFrame();
    ctx->GenerateMips(mips_srv.Get());
    take(at);  // the oldest copy, before its place is taken
    ctx->CopySubresourceRegion(staging[at].Get(), 0, 0, 0, 0, mips.Get(), kCellMip, nullptr);
    ctx->Flush();
    waiting[at] = {true, QpcToNs(info.LastPresentTime.QuadPart),
                   info.AccumulatedFrames > 1 ? info.AccumulatedFrames - 1 : 0};
    at = (at + 1) % kStaging;
  }
}

// The shown images against the drawn frames around them, and the flicker of both, on the road's cells.
void RoadFlickerProbe::Impl::GridsWorker() {
  SetThreadDescription(GetCurrentThread(), L"PGR4 road probe grids");
  SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
  std::deque<std::unique_ptr<DrawnGrid>> drawn;
  std::deque<std::unique_ptr<ShownGrid>> shown;  // [0], [1] before the one looked at
  uint32_t dumps = 0;
  int64_t last_dump = 0, last_log = QpcNs();
  bool size_told = false;
  struct Sums {
    uint32_t shown = 0, missed = 0, equal = 0, frames = 0, out6 = 0, out12 = 0, out24 = 0,
             out_images = 0, flicker = 0, flicker_images = 0, flicker_masked = 0, flicker_light = 0,
             drawn_flicker = 0, drawn_flicker_frames = 0, mask_changes = 0, unmatched = 0;
    uint64_t by_mask[3][3] = {};  // mask changing, set, not set: cells, over 12, flickering
    int worst = 0;
    double distance = 0.0;
  } sums;
  auto luma = [](int r, int g, int b) { return (54 * r + 183 * g + 19 * b) >> 8; };
  // Gone and back: `b` away from `a` and `c` the same way by over 12 of 255, the two close.
  auto flickers = [](int a, int b, int c) {
    const int d1 = b - a, d2 = b - c;
    const int least = std::min(std::abs(d1), std::abs(d2));
    return (d1 > 0) == (d2 > 0) && least > 12 && std::abs(a - c) * 2 < least;
  };
  auto is_road = [](const DrawnGrid& g, size_t cell) { return (g.raw[cell * 4 + 3] >> 16) >= 12; };
  auto masked = [](const DrawnGrid& g, size_t cell) { return ((g.raw[cell * 4 + 2] >> 16) & 0xFF) >= 32; };
  // Our mask pass set the cell's copy (the lamps' light, flares, rain, HUD, mirrors, chance matches).
  auto forced = [](const DrawnGrid& g, size_t cell) { return (g.raw[cell * 4 + 2] >> 24) >= 32; };
  // The events kept: of each 10 s, 60 lines, and the grids of the worst ones (4), so that the whole of a
  // session is seen, not its first two minutes.
  int64_t window = INT64_MIN;
  uint32_t window_lines = 0, window_dumps = 0, window_worst = 0;
  auto new_window = [&] {
    if (const int64_t w = QpcNs() / 10'000'000'000ll; w != window) {
      window = w;
      window_lines = window_dumps = window_worst = 0;
    }
  };
  auto dump = [&](const char* what, size_t first_shown, size_t n_shown, size_t first_drawn,
                  size_t n_drawn) {
    const int64_t now = QpcNs();
    if (dumps >= 300 || window_dumps >= 4 || now - last_dump < 1'000'000'000ll) return;
    last_dump = now;
    ++window_dumps;
    const std::string path = fmt::format("{}\\road_event_{:03d}.bin", REXCVAR_GET(pgr4_native_capture_dir),
                                         dumps++);
    if (std::FILE* const f = std::fopen(path.c_str(), "wb")) {
      const uint32_t head[2] = {uint32_t(n_shown), uint32_t(n_drawn)};
      std::fwrite("RDP1", 1, 4, f);
      std::fwrite(head, 4, 2, f);
      for (size_t i = first_shown; i < first_shown + n_shown; ++i) {
        const uint32_t wh[2] = {shown[i]->w, shown[i]->h};
        std::fwrite(&shown[i]->at, 8, 1, f);
        std::fwrite(wh, 4, 2, f);
        std::fwrite(shown[i]->bgra.data(), 1, shown[i]->bgra.size(), f);
      }
      for (size_t i = first_drawn; i < first_drawn + n_drawn; ++i) {
        const uint32_t wh[2] = {drawn[i]->w, drawn[i]->h};
        std::fwrite(&drawn[i]->frame, 8, 1, f);
        std::fwrite(&drawn[i]->at, 8, 1, f);
        std::fwrite(wh, 4, 2, f);
        std::fwrite(drawn[i]->raw.data(), 4, drawn[i]->raw.size(), f);
      }
      std::fclose(f);
      events->Append(fmt::format("    ({}: {})\n", what, path));
    }
  };
  for (;;) {
    {
      std::unique_lock<std::mutex> lock(grids_mutex);
      grids_wake.wait_for(lock, std::chrono::milliseconds(200),
                          [this] { return !drawn_in.empty() || !shown_in.empty(); });
      while (!shown_in.empty()) {
        shown.push_back(std::move(shown_in.front()));
        shown_in.pop_front();
      }
      while (!drawn_in.empty()) {
        drawn.push_back(std::move(drawn_in.front()));
        drawn_in.pop_front();
      }
    }
    // The new drawn frames: their colors, the 3 x 3 cells' range, the flicker of the one before.
    for (size_t k = 0; k < drawn.size(); ++k) {
      DrawnGrid& g = *drawn[k];
      if (!g.rgb.empty()) continue;
      const uint32_t w = g.w, h = g.h;
      const size_t n = size_t(w) * h;
      g.rgb.resize(n * 3);
      for (size_t i = 0; i < n; ++i) {
        const uint32_t v = g.raw[i * 4];
        for (uint32_t c = 0; c < 3; ++c) g.rgb[i * 3 + c] = uint8_t((((v >> (10 * c)) & 1023) * 255 + 511) / 1023);
      }
      std::vector<uint8_t> low(n * 3), high(n * 3);
      g.low.resize(n * 3);
      g.high.resize(n * 3);
      for (uint32_t y = 0; y < h; ++y)
        for (uint32_t x = 0; x < w; ++x) {
          const size_t i = size_t(y) * w + x, a = x ? i - 1 : i, b = x + 1 < w ? i + 1 : i;
          for (uint32_t c = 0; c < 3; ++c) {
            low[i * 3 + c] = std::min({g.rgb[a * 3 + c], g.rgb[i * 3 + c], g.rgb[b * 3 + c]});
            high[i * 3 + c] = std::max({g.rgb[a * 3 + c], g.rgb[i * 3 + c], g.rgb[b * 3 + c]});
          }
        }
      const size_t row = size_t(w) * 3;
      for (uint32_t y = 0; y < h; ++y) {
        const size_t i = y * row, a = y ? i - row : i, b = y + 1 < h ? i + row : i;
        for (size_t x = 0; x < row; ++x) {
          g.low[i + x] = std::min({low[a + x], low[i + x], low[b + x]});
          g.high[i + x] = std::max({high[a + x], high[i + x], high[b + x]});
        }
      }
      ++sums.frames;
      if (k < 2) continue;
      DrawnGrid& mid = *drawn[k - 1];
      const DrawnGrid& old = *drawn[k - 2];
      if (mid.w != w || old.w != w || mid.h != h || old.h != h || mid.frame + 1 != g.frame ||
          old.frame + 2 != g.frame)
        continue;
      uint32_t road = 0, flick = 0, differ = 0, changes = 0, light = 0, set = 0;
      uint32_t box[4] = {w, h, 0, 0};
      for (size_t i = 0; i < n; ++i) {
        if (!is_road(mid, i)) continue;
        ++road;
        differ += masked(mid, i);
        changes += forced(mid, i) != forced(old, i);
        set += forced(mid, i);
        light += HalfToFloat(mid.raw[i * 4 + 2] & 0xFFFF) > 0.002f;
        const uint8_t *a = &old.rgb[i * 3], *b = &mid.rgb[i * 3], *c = &g.rgb[i * 3];
        if (flickers(luma(a[0], a[1], a[2]), luma(b[0], b[1], b[2]), luma(c[0], c[1], c[2]))) {
          ++flick;
          const uint32_t x = uint32_t(i % w), y = uint32_t(i / w);
          box[0] = std::min(box[0], x);
          box[1] = std::min(box[1], y);
          box[2] = std::max(box[2], x);
          box[3] = std::max(box[3], y);
        }
      }
      mid.flicker = flick;
      sums.drawn_flicker += flick;
      sums.drawn_flicker_frames += flick >= 10;
      sums.mask_changes += changes;
      csv->Append(fmt::format("drawn,{},{:.3f},{},{},{},{},{},{},{},{},{}\n", mid.frame,
                              mid.at / 1e6, int(mid.on), road, flick, differ, changes, light, set,
                              int(REXCVAR_GET(pgr4_native_fg_light_mask)),
                              REXCVAR_GET(pgr4_native_fg_light_mask_min)));
      new_window();
      // The moving picture's own markings do this too: kept with a draw unlike its second one, or as
      // long as the window has lines left for the shown images.
      if (flick >= 10 && (mid.wrong_draws || window_lines < 20)) {
        ++window_lines;
        events->Append(fmt::format(
            "DRAWN FLICKER frame {} ({:.1f} ms, DLSS-G {}): {} of {} road cells, box {},{}-{},{}; {} road "
            "draws unlike their second drawing in that frame\n",
            mid.frame, mid.at / 1e6, mid.on ? "on" : "off", flick, road, box[0], box[1], box[2], box[3],
            mid.wrong_draws));
        if (mid.wrong_draws) dump("the drawn frames", 0, 0, k - 2, 3);
      }
    }
    // Each shown image once the next one is there and the frames drawn around it are.
    const int64_t now = QpcNs();
    while (shown.size() >= 4) {
      const ShownGrid &a = *shown[1], &s = *shown[2], &c = *shown[3];
      if (now - s.at < 150'000'000ll) break;
      const size_t n = size_t(s.w) * s.h;
      sums.missed += s.missed;
      ++sums.shown;
      const int32_t left = g_left.load(std::memory_order_relaxed), top = g_top.load(std::memory_order_relaxed);
      size_t best = SIZE_MAX;
      double least = 1e9;
      for (size_t k = 0; k < drawn.size(); ++k) {
        const DrawnGrid& g = *drawn[k];
        if (g.rgb.empty() || g.at > s.at || s.at - g.at > 250'000'000ll) continue;
        if (g.w != s.w || g.h != s.h || left || top) {
          if (!std::exchange(size_told, true))
            REXLOG_WARN("PGR4 road probe: the game does not cover its screen ({}x{} cells at {},{}, the "
                        "screen {}x{}): the shown images are not compared", g.w, g.h, left, top, s.w, s.h);
          continue;
        }
        uint64_t sum = 0;
        size_t cells = 0;
        for (size_t i = 0; i < n; i += 5, ++cells)
          for (uint32_t q = 0; q < 3; ++q)
            sum += uint64_t(std::abs(int(s.bgra[i * 4 + 2 - q]) - int(g.rgb[i * 3 + q])));
        const double d = double(sum) / double(cells * 3);
        if (d < least) {
          least = d;
          best = k;
        }
      }
      if (best == SIZE_MAX) {
        ++sums.unmatched;
        shown.pop_front();
        continue;
      }
      const DrawnGrid& g = *drawn[best];
      const DrawnGrid* around[3] = {&g, &g, &g};
      if (best > 0 && drawn[best - 1]->w == g.w && drawn[best - 1]->h == g.h &&
          !drawn[best - 1]->rgb.empty())
        around[0] = drawn[best - 1].get();
      if (best + 1 < drawn.size() && drawn[best + 1]->w == g.w && drawn[best + 1]->h == g.h &&
          !drawn[best + 1]->rgb.empty())
        around[2] = drawn[best + 1].get();
      uint32_t out6 = 0, out12 = 0, out24 = 0, flick = 0, flick_masked = 0, flick_light = 0;
      int worst = 0;
      size_t worst_cell = 0;
      uint32_t box[4] = {g.w, g.h, 0, 0};
      const bool same = a.w == s.w && a.h == s.h && c.w == s.w && c.h == s.h;
      const bool generated = least >= 1.0;
      uint32_t by[3][3] = {};
      for (size_t i = 0; i < n; ++i) {
        if (!is_road(g, i)) continue;
        int out = 0;
        for (uint32_t q = 0; q < 3; ++q) {
          const int v = s.bgra[i * 4 + 2 - q];
          const int low = std::min({around[0]->low[i * 3 + q], around[1]->low[i * 3 + q],
                                    around[2]->low[i * 3 + q]});
          const int high = std::max({around[0]->high[i * 3 + q], around[1]->high[i * 3 + q],
                                     around[2]->high[i * 3 + q]});
          out = std::max({out, low - v, v - high});
        }
        out6 += out > 6;
        out12 += out > 12;
        out24 += out > 24;
        if (out > worst) {
          worst = out;
          worst_cell = i;
        }
        bool f = false;
        if (same) {
          const uint8_t *x = &a.bgra[i * 4], *y = &s.bgra[i * 4], *z = &c.bgra[i * 4];
          f = flickers(luma(x[2], x[1], x[0]), luma(y[2], y[1], y[0]), luma(z[2], z[1], z[0]));
        }
        if (f) {
          ++flick;
          flick_masked += masked(g, i);
          flick_light += HalfToFloat(g.raw[i * 4 + 2] & 0xFFFF) > 0.002f;
        }
        if (generated) {
          const int sets = int(forced(*around[0], i)) + int(forced(g, i)) + int(forced(*around[2], i));
          uint32_t* const q = by[sets == 3 ? 1 : sets == 0 ? 2 : 0];
          ++q[0];
          q[1] += out > 12;
          q[2] += f;
        }
        if (f || out > 12) {
          const uint32_t cx = uint32_t(i % g.w), cy = uint32_t(i / g.w);
          box[0] = std::min(box[0], cx);
          box[1] = std::min(box[1], cy);
          box[2] = std::max(box[2], cx);
          box[3] = std::max(box[3], cy);
        }
      }
      sums.equal += least < 1.0;
      sums.distance += least;
      sums.out6 += out6;
      sums.out12 += out12;
      sums.out24 += out24;
      sums.out_images += out12 >= 10;
      sums.flicker += flick;
      sums.flicker_images += flick >= 10;
      sums.flicker_masked += flick_masked;
      sums.flicker_light += flick_light;
      sums.worst = std::max(sums.worst, worst);
      for (int q = 0; q < 3; ++q)
        for (int e = 0; e < 3; ++e) sums.by_mask[q][e] += by[q][e];
      csv->Append(fmt::format("shown,{:.3f},{},{},{:.3f},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{},{}\n",
                              s.at / 1e6, s.missed, g.frame, least, int(g.on), out6, out12, out24, worst,
                              flick, flick_masked, flick_light, by[0][0], by[0][1], by[0][2], by[1][0],
                              by[1][1], by[1][2], by[2][0], by[2][1], by[2][2]));
      new_window();
      const uint32_t score = out12 + flick;
      const bool worse = score > window_worst;
      window_worst = std::max(window_worst, score);
      if ((out12 >= 10 || flick >= 10) && (worse || window_lines < 60)) {
        ++window_lines;
        const uint32_t* const cell = &g.raw[worst_cell * 4];
        events->Append(fmt::format(
            "SHOWN {:.1f} ms, nearest the drawn frame {} (distance {:.2f}{}), DLSS-G {}: {} road cells "
            "outside the drawn frames around by over 12 of 255 ({} over 24), {} flickering ({} where the "
            "HUD-less copy is unlike the image, {} under our lamps), {} in the drawn frame; box {},{}-{},{}; "
            "worst {} at cell {},{}: shown {},{},{}, drawn {},{},{} / {},{},{} / {},{},{}, road draw {}, "
            "{} of 64 pixels unlike the HUD-less copy, {} set by our mask, our lamps {:.4f}; cells whose mask "
            "changed {} ({} outside, {} flickering), set {} ({}, {}), not set {} ({}, {})\n",
            s.at / 1e6, g.frame, least, least < 1.0 ? ", a drawn one" : ", a generated one",
            g.on ? "on" : "off", out12, out24, flick, flick_masked, flick_light, g.flicker, box[0], box[1],
            box[2], box[3], worst, worst_cell % g.w, worst_cell / g.w, s.bgra[worst_cell * 4 + 2],
            s.bgra[worst_cell * 4 + 1], s.bgra[worst_cell * 4], around[0]->rgb[worst_cell * 3],
            around[0]->rgb[worst_cell * 3 + 1], around[0]->rgb[worst_cell * 3 + 2], g.rgb[worst_cell * 3],
            g.rgb[worst_cell * 3 + 1], g.rgb[worst_cell * 3 + 2], around[2]->rgb[worst_cell * 3],
            around[2]->rgb[worst_cell * 3 + 1], around[2]->rgb[worst_cell * 3 + 2], cell[3] & 0xFFFF,
            (cell[2] >> 16) & 0xFF, cell[2] >> 24, HalfToFloat(cell[2] & 0xFFFF), by[0][0], by[0][1],
            by[0][2], by[1][0], by[1][1], by[1][2], by[2][0], by[2][1], by[2][2]));
        const size_t first = best > 0 ? best - 1 : best;
        if (worse)
          dump("the shown images", 0, 4, first, std::min<size_t>(drawn.size() - first, 3));
      }
      shown.pop_front();
    }
    while (drawn.size() > 8 && now - drawn.front()->at > 500'000'000ll) drawn.pop_front();
    if (now - last_log >= 2'000'000'000ll) {
      if (sums.shown || sums.frames)
        REXLOG_INFO(
            "PGR4 road probe screen over {:.1f} s: {} images shown ({} missed, {} without a drawn frame), "
            "{} the same as a drawn one (mean distance {:.2f}), {} frames drawn; road cells outside the "
            "drawn frames around: {} over 6 of 255, {} over 12, {} over 24 (worst {}), {} images with 10 or "
            "more; flickering: {} cells on the screen ({} images; {} where the HUD-less copy is unlike the "
            "image, {} under our lamps), {} in the drawn frames ({} frames); cells whose mask changed {}; the "
            "generated images' road cells (over 12, flickering): mask changing {} ({}, {}), set {} ({}, {}), "
            "not set {} ({}, {})",
            (now - last_log) / 1e9, sums.shown, sums.missed, sums.unmatched, sums.equal,
            sums.shown > sums.unmatched ? sums.distance / (sums.shown - sums.unmatched) : 0.0, sums.frames,
            sums.out6, sums.out12, sums.out24, sums.worst, sums.out_images, sums.flicker,
            sums.flicker_images, sums.flicker_masked, sums.flicker_light, sums.drawn_flicker,
            sums.drawn_flicker_frames, sums.mask_changes, sums.by_mask[0][0], sums.by_mask[0][1],
            sums.by_mask[0][2], sums.by_mask[1][0], sums.by_mask[1][1], sums.by_mask[1][2],
            sums.by_mask[2][0], sums.by_mask[2][1], sums.by_mask[2][2]);
      sums = {};
      last_log = now;
    }
  }
}

}  // namespace pgr4::native
