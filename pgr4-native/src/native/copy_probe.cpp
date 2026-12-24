// Local addition (23/12/2026), development: the copies' probe (copy_probe.h).
#include "copy_probe.h"

#include "async_file.h"
#include "d3d12_device.h"
#include "log.h"

#include <d3dcompiler.h>
#include <fmt/format.h>
#include <rex/cvar.h>
#include <rex/logging.h>
#include <wrl/client.h>

#include <algorithm>
#include <chrono>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

extern std::atomic<bool> g_pgr4_dev;  // draw.cpp: the development build's probes

// Off since 23/12/2026 (Tazz: "oui range"), as the road probe. Its 32-bit hash alone gives false
// returns on float images: compare the means and the highest too (work/copies_revenues2.py).
REXCVAR_DEFINE_BOOL(pgr4_native_copy_probe, false, "PGR4 native",
                    "Development (pgr4_native_capture_dir set, never in the release): what every "
                    "copied target holds, and the first draw after each copy (copy_probe.csv); read "
                    "at each frame");
REXCVAR_DECLARE(std::string, pgr4_native_capture_dir);

namespace pgr4::native {

namespace {

using Microsoft::WRL::ComPtr;

constexpr uint32_t kFrames = 6;    // waiting for the GPU at most
constexpr uint32_t kCopies = 128;  // of a frame
constexpr uint32_t kEntry = 32;    // bytes a copy: mean rgb, highest, hash
constexpr uint32_t kFrameBytes = kCopies * kEntry;

// One group: 32 x 32 texels spread over the image, summed four by four.
constexpr char kHlsl[] = R"(
Texture2D<float4> image : register(t0);
RWByteAddressBuffer o : register(u0);
cbuffer P : register(b0) { uint2 size; uint at; uint unused; }
groupshared float4 value[1024];
groupshared uint bits[1024];
[numthreads(32, 32, 1)]
void main(uint3 t : SV_GroupThreadID, uint i : SV_GroupIndex) {
  float4 c = image.Load(int3((t.xy * size + size / 2) / 32, 0));
  uint4 b = asuint(c);
  value[i] = float4(c.rgb, max(c.r, max(c.g, c.b)));
  bits[i] = (b.x * 0x9E3779B1u ^ b.y * 0x85EBCA77u ^ b.z * 0xC2B2AE3Du ^ b.w * 0x27D4EB2Fu) * (2u * i + 1u);
  [unroll] for (uint step = 0; step < 5; ++step) {
    uint s = 256u >> (2u * step);
    GroupMemoryBarrierWithGroupSync();
    if (i < s) {
      float4 v0 = value[i], v1 = value[i + s], v2 = value[i + 2u * s], v3 = value[i + 3u * s];
      value[i] = float4(v0.rgb + v1.rgb + v2.rgb + v3.rgb, max(max(v0.a, v1.a), max(v2.a, v3.a)));
      bits[i] = bits[i] + bits[i + s] + bits[i + 2u * s] + bits[i + 3u * s];
    }
  }
  GroupMemoryBarrierWithGroupSync();
  if (i == 0) {
    o.Store4(at, asuint(float4(value[0].rgb / 1024.0, value[0].a)));
    o.Store(at + 16, bits[0]);
  }
}
)";

struct Params {
  uint32_t size[2], at, unused;
};

// A copy on its way back from the GPU.
struct Copy {
  uint32_t address = 0, format = 0, width = 0, height = 0, draws = 0;
  uint64_t ps = 0;  // of the first draw after the copy before; 0 none
  bool second = false, same_pso = false;
};

struct Slot {
  uint64_t frame = 0, fence = 0;
  bool pending = false;
  double ms = 0.0;
  std::vector<Copy> copies;
  ComPtr<ID3D12Resource> readback;
};

// A destination's contents over the frames, by its rank among the frame's copies there.
struct History {
  uint32_t last = 0;
  bool any = false;
  uint64_t frames = 0, back = 0, first_back = 0;
  std::unordered_map<uint32_t, uint64_t> seen;  // the hash: the first frame with it
};

struct State {
  bool ready = false, failed = false;
  ID3D12Device* device = nullptr;
  uint64_t frame = UINT64_MAX;
  Slot slots[kFrames];
  Slot* cur = nullptr;
  ComPtr<ID3D12RootSignature> root;
  ComPtr<ID3D12PipelineState> pso;
  ComPtr<ID3D12Resource> out;
  ComPtr<ID3D12DescriptorHeap> heap;
  uint32_t stride = 0;
  std::unique_ptr<AsyncFile> csv;
  std::map<uint64_t, History> history;            // address << 8 | rank
  std::unordered_map<uint64_t, uint64_t> draws;   // a first draw's rank and shader: its values' hash
  uint32_t first_rank = 0;                        // the frame's first draws so far
  uint64_t first_ps = 0;                          // since the last copy
  bool first_second = false, first_same = false, has_first = false;
  std::chrono::steady_clock::time_point started = std::chrono::steady_clock::now(), told = started;
  uint64_t told_frames = 0, frames = 0, skipped = 0;
};
State* g = nullptr;  // the render thread's, never freed

uint64_t Mix(uint64_t h, uint64_t v) {
  h = (h ^ v) * 0x9E3779B97F4A7C15ull;
  return h ^ (h >> 29);
}

double Ms() {
  return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - g->started).count();
}

bool Initialize(State& m) {
  const pD3DCompile compile = D3DCompiler();
  if (!compile) return false;
  ComPtr<ID3DBlob> code, error, blob;
  if (FAILED(compile(kHlsl, sizeof(kHlsl) - 1, "pgr4_copy_probe.hlsl", nullptr, nullptr, "main",
                     "cs_5_1", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &error))) {
    REXLOG_ERROR("PGR4 copy probe: {}",
                 error ? static_cast<const char*>(error->GetBufferPointer()) : "?");
    return false;
  }
  const D3D12_DESCRIPTOR_RANGE ranges[2] = {{D3D12_DESCRIPTOR_RANGE_TYPE_SRV, 1, 0, 0, 0},
                                            {D3D12_DESCRIPTOR_RANGE_TYPE_UAV, 1, 0, 0, 1}};
  D3D12_ROOT_PARAMETER params[2] = {};
  params[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
  params[0].DescriptorTable = {2, ranges};
  params[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
  params[1].Constants = {0, 0, sizeof(Params) / 4};
  const D3D12_ROOT_SIGNATURE_DESC rs = {2, params, 0, nullptr, D3D12_ROOT_SIGNATURE_FLAG_NONE};
  if (FAILED(D3D12SerializeRootSignature(&rs, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &error)) ||
      FAILED(m.device->CreateRootSignature(0, blob->GetBufferPointer(), blob->GetBufferSize(),
                                           IID_PPV_ARGS(&m.root))))
    return false;
  D3D12_COMPUTE_PIPELINE_STATE_DESC pd = {};
  pd.pRootSignature = m.root.Get();
  pd.CS = {code->GetBufferPointer(), code->GetBufferSize()};
  if (FAILED(m.device->CreateComputePipelineState(&pd, IID_PPV_ARGS(&m.pso)))) return false;
  const D3D12_HEAP_PROPERTIES hp = {D3D12_HEAP_TYPE_DEFAULT};
  const D3D12_RESOURCE_DESC bd =
      BufferDesc(uint64_t(kFrames) * kFrameBytes, D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS);
  if (FAILED(m.device->CreateCommittedResource(&hp, D3D12_HEAP_FLAG_NONE, &bd,
                                               D3D12_RESOURCE_STATE_UNORDERED_ACCESS, nullptr,
                                               IID_PPV_ARGS(&m.out))))
    return false;
  for (Slot& s : m.slots)
    if (!CreateBuffer(m.device, D3D12_HEAP_TYPE_READBACK, kFrameBytes, D3D12_RESOURCE_STATE_COPY_DEST,
                      "copy probe readback", &s.readback))
      return false;
  const D3D12_DESCRIPTOR_HEAP_DESC hd = {D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, kFrames * kCopies * 2,
                                         D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE, 0};
  if (FAILED(m.device->CreateDescriptorHeap(&hd, IID_PPV_ARGS(&m.heap)))) return false;
  m.stride = m.device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
  m.csv = AsyncFile::Create(REXCVAR_GET(pgr4_native_capture_dir) + "\\copy_probe.csv");
  if (!m.csv) return false;
  m.csv->Append(
      "# copy,frame,ms,rank_there,address,format,width,height,mean_r,mean_g,mean_b,highest,hash,"
      "back_to_frame,draws,first_ps,first_same_pipeline_as_before,first_second_pipeline\n"
      "# draw,frame,ms,rank,vs,ps,surface,same_pipeline_as_before,second_pipeline,texture0,view0,"
      "views_hash,constants\n"
      "# back_to_frame: the content is, bit for bit, that of this older frame, others between them\n");
  REXLOG_INFO("PGR4 copy probe: on, copy_probe.csv");
  return true;
}

void Read(State& m, Slot& s) {
  if (s.copies.empty()) return;
  const uint8_t* bytes = nullptr;
  const D3D12_RANGE range = {0, s.copies.size() * kEntry};
  if (FAILED(s.readback->Map(0, &range, reinterpret_cast<void**>(const_cast<uint8_t**>(&bytes))))) return;
  std::unordered_map<uint32_t, uint32_t> ranks;
  std::string text;
  for (size_t i = 0; i < s.copies.size(); ++i) {
    const Copy& c = s.copies[i];
    float v[4];
    uint32_t hash;
    std::memcpy(v, bytes + i * kEntry, 16);
    std::memcpy(&hash, bytes + i * kEntry + 16, 4);
    const uint32_t rank = ranks[c.address]++;
    History& h = m.history[uint64_t(c.address) << 8 | std::min(rank, 255u)];
    uint64_t back = 0;
    ++h.frames;
    if (!h.any || hash != h.last) {
      const auto [at, fresh] = h.seen.try_emplace(hash, s.frame);
      if (!fresh) {
        back = at->second;
        ++h.back;
        if (!h.first_back) h.first_back = s.frame;
      }
      if (h.seen.size() > 200000) h.seen.clear();
    }
    h.any = true;
    h.last = hash;
    text += fmt::format("copy,{},{:.1f},{},{:08X},{},{},{},{:.6f},{:.6f},{:.6f},{:.6f},{:08X},{},{},{:016X},{},{}\n",
                        s.frame, s.ms, rank, c.address, c.format, c.width, c.height, v[0], v[1], v[2],
                        v[3], hash, back, c.draws, c.ps, int(c.same_pso), int(c.second));
  }
  const D3D12_RANGE none = {0, 0};
  s.readback->Unmap(0, &none);
  m.csv->Append(text);
}

}  // namespace

void CopyProbe::BeginFrame(ID3D12Device* device, uint64_t frame, uint64_t fence, uint64_t completed) {
  const bool on = g_pgr4_dev.load(std::memory_order_relaxed) && REXCVAR_GET(pgr4_native_copy_probe);
  if (!on) {
    on_.store(false, std::memory_order_relaxed);
    return;
  }
  if (!g) g = new State;
  State& m = *g;
  if (m.failed) return;
  if (!m.ready) {
    m.device = device;
    if (!Initialize(m)) {
      REXLOG_ERROR("PGR4 copy probe: off");
      m.failed = true;
      return;
    }
    m.ready = true;
  }
  on_.store(true, std::memory_order_relaxed);
  if (frame == m.frame) return;
  m.frame = frame;
  ++m.frames;
  m.first_rank = 0;
  for (;;) {  // the frames the GPU is done with, in order
    Slot* next = nullptr;
    for (Slot& s : m.slots)
      if (s.pending && s.fence <= completed && (!next || s.frame < next->frame)) next = &s;
    if (!next) break;
    Read(m, *next);
    next->pending = false;
  }
  Slot& s = m.slots[frame % kFrames];
  if (s.pending || s.fence > completed) {
    m.cur = nullptr;
    ++m.skipped;
  } else {
    s.frame = frame;
    s.fence = fence;
    s.ms = Ms();
    s.copies.clear();
    m.cur = &s;
  }
  const auto now = std::chrono::steady_clock::now();
  if (now - m.told < std::chrono::seconds(10)) return;
  m.told = now;
  std::string line;
  for (auto& [key, h] : m.history) {
    if (h.back)
      line += fmt::format(" [{:08X} copy {}: {} of {}, first frame {}]", uint32_t(key >> 8),
                          uint32_t(key & 255), h.back, h.frames, h.first_back);
    h.back = h.frames = h.first_back = 0;
  }
  REXLOG_INFO("PGR4 copy probe: {} frames ({} not taken); contents back to an older frame's:{}",
              m.frames - m.told_frames, m.skipped, line.empty() ? " none" : line);
  m.told_frames = m.frames;
  m.skipped = 0;
}

void CopyProbe::First(const Draw& d) {
  after_pass_ = false;
  if (!g || !g->ready) return;
  State& m = *g;
  const bool same = previous_pso_ == d.pso;
  if (!m.has_first) {
    m.has_first = true;
    m.first_ps = d.ps;
    m.first_second = d.second;
    m.first_same = same;
  }
  const uint32_t rank = m.first_rank++;
  uint64_t views = 0, values = 0;
  for (uint32_t i = 0; i < d.n_views; ++i) views = Mix(views, d.views[i]);
  if (d.used && d.constants)
    for (uint32_t c = 0; c < 256; ++c)
      if (d.used[c >> 6] >> (c & 63) & 1)
        for (uint32_t k = 0; k < 4; ++k) values = Mix(values, uint64_t(c) << 32 | d.constants[c * 4 + k]);
  uint64_t& before = m.draws[Mix(Mix(d.ps, d.vs), rank)];
  const uint64_t now = Mix(Mix(views, values), d.second ? 2 : 1);
  if (before == now) return;
  before = now;
  std::string text;
  uint32_t written = 0;
  if (d.used && d.constants)
    for (uint32_t c = 0; c < 256 && written < 24; ++c)
      if (d.used[c >> 6] >> (c & 63) & 1) {
        const float* v = reinterpret_cast<const float*>(d.constants + c * 4);
        text += fmt::format(" c{}={:g}/{:g}/{:g}/{:g}", c, v[0], v[1], v[2], v[3]);
        ++written;
      }
  m.csv->Append(fmt::format("draw,{},{:.1f},{},{:016X},{:016X},{:08X},{},{},{:08X},{},{:08X},{}\n", m.frame,
                            Ms(), rank, d.vs, d.ps, d.surface, int(same), int(d.second), d.texture,
                            d.n_views ? int64_t(d.views[0]) : -1, uint32_t(views), text));
}

void CopyProbe::OnCopy(ID3D12GraphicsCommandList* list, uint32_t address, uint32_t guest_format,
                       ID3D12Resource* image, DXGI_FORMAT view) {
  if (!g || !g->ready) return;
  State& m = *g;
  Copy c;
  c.address = address;
  c.format = guest_format;
  c.draws = draws_;
  if (m.has_first) {
    c.ps = m.first_ps;
    c.second = m.first_second;
    c.same_pso = m.first_same;
  }
  m.has_first = false;
  draws_ = 0;
  Slot* const s = m.cur;
  if (!s || !image || view == DXGI_FORMAT_UNKNOWN || s->copies.size() >= kCopies) return;
  const D3D12_RESOURCE_DESC rd = image->GetDesc();
  c.width = uint32_t(rd.Width);
  c.height = rd.Height;
  const uint32_t index = uint32_t(s - m.slots) * kCopies + uint32_t(s->copies.size());
  D3D12_CPU_DESCRIPTOR_HANDLE cpu = m.heap->GetCPUDescriptorHandleForHeapStart();
  D3D12_GPU_DESCRIPTOR_HANDLE gpu = m.heap->GetGPUDescriptorHandleForHeapStart();
  cpu.ptr += size_t(index) * 2 * m.stride;
  gpu.ptr += uint64_t(index) * 2 * m.stride;
  D3D12_SHADER_RESOURCE_VIEW_DESC sd = {};
  sd.Format = view;
  sd.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
  sd.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
  sd.Texture2D.MipLevels = 1;
  m.device->CreateShaderResourceView(image, &sd, cpu);
  cpu.ptr += m.stride;
  D3D12_UNORDERED_ACCESS_VIEW_DESC ud = {};
  ud.Format = DXGI_FORMAT_R32_TYPELESS;
  ud.ViewDimension = D3D12_UAV_DIMENSION_BUFFER;
  ud.Buffer.NumElements = kFrames * kFrameBytes / 4;
  ud.Buffer.Flags = D3D12_BUFFER_UAV_FLAG_RAW;
  m.device->CreateUnorderedAccessView(m.out.Get(), nullptr, &ud, cpu);
  ID3D12DescriptorHeap* heaps[] = {m.heap.Get()};
  list->SetDescriptorHeaps(1, heaps);
  list->SetComputeRootSignature(m.root.Get());
  list->SetPipelineState(m.pso.Get());
  list->SetComputeRootDescriptorTable(0, gpu);
  const Params p = {{c.width, c.height}, index * kEntry, 0};
  list->SetComputeRoot32BitConstants(1, sizeof(p) / 4, &p, 0);
  list->Dispatch(1, 1, 1);
  s->copies.push_back(c);
}

void CopyProbe::OnSwap(ID3D12GraphicsCommandList* list) {
  if (!g || !g->ready || !g->cur) return;
  State& m = *g;
  Slot& s = *m.cur;
  if (s.pending || s.copies.empty()) return;
  D3D12_RESOURCE_BARRIER b = TransitionBarrier(m.out.Get(), D3D12_RESOURCE_STATE_UNORDERED_ACCESS,
                                               D3D12_RESOURCE_STATE_COPY_SOURCE);
  list->ResourceBarrier(1, &b);
  list->CopyBufferRegion(s.readback.Get(), 0, m.out.Get(), uint64_t(&s - m.slots) * kFrameBytes,
                         s.copies.size() * kEntry);
  std::swap(b.Transition.StateBefore, b.Transition.StateAfter);
  list->ResourceBarrier(1, &b);
  s.pending = true;
}

}  // namespace pgr4::native
