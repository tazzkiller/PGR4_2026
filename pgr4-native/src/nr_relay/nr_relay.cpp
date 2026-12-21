// pgr4-native PGR4 native renderer, local addition (pgr4 project, 20/12/2026): the DLSS Neural
// Rendering model's entry points, called from a module of their own (nvngx.dll_pgr4.dll), as the
// model expects of its caller (native/neural_rendering.h). Nothing of NVIDIA's is in here: it loads
// the file it is given and passes the calls on.
//
// Each result goes through a volatile: a call in tail position would become a jump, and the model
// would see its caller's caller.
#include <windows.h>

#include <d3d12.h>

namespace {
using InitFn = int(__cdecl*)(unsigned long long, const wchar_t*, ID3D12Device*, int, const void*);
using CreateFn = int(__cdecl*)(ID3D12GraphicsCommandList*, int, void*, void**);
using EvaluateFn = int(__cdecl*)(ID3D12GraphicsCommandList*, const void*, const void*, void*);
using ReleaseFn = int(__cdecl*)(void*);
InitFn g_init;
CreateFn g_create;
EvaluateFn g_evaluate;
ReleaseFn g_release;
}  // namespace

extern "C" {

// 0: loaded; else the Windows error.
__declspec(dllexport) unsigned long pgr4_nr_load(const wchar_t* path) {
  const HMODULE m = LoadLibraryExW(path, nullptr, LOAD_WITH_ALTERED_SEARCH_PATH);
  if (!m) return GetLastError();
  g_init = reinterpret_cast<InitFn>(GetProcAddress(m, "NVSDK_NGX_D3D12_Init_Ext"));
  g_create = reinterpret_cast<CreateFn>(GetProcAddress(m, "NVSDK_NGX_D3D12_CreateFeature"));
  g_evaluate = reinterpret_cast<EvaluateFn>(GetProcAddress(m, "NVSDK_NGX_D3D12_EvaluateFeature"));
  g_release = reinterpret_cast<ReleaseFn>(GetProcAddress(m, "NVSDK_NGX_D3D12_ReleaseFeature"));
  return g_init && g_create && g_evaluate && g_release ? 0 : ERROR_PROC_NOT_FOUND;
}

__declspec(dllexport) int pgr4_nr_init(unsigned long long app, const wchar_t* data_path,
                                       ID3D12Device* device, int version, const void* params) {
  volatile int r = g_init(app, data_path, device, version, params);
  return r;
}

__declspec(dllexport) int pgr4_nr_create(ID3D12GraphicsCommandList* list, int feature, void* params,
                                         void** handle) {
  volatile int r = g_create(list, feature, params, handle);
  return r;
}

__declspec(dllexport) int pgr4_nr_evaluate(ID3D12GraphicsCommandList* list, void* handle,
                                           void* params) {
  volatile int r = g_evaluate(list, handle, params, nullptr);
  return r;
}

__declspec(dllexport) int pgr4_nr_release(void* handle) {
  volatile int r = g_release(handle);
  return r;
}

}  // extern "C"
