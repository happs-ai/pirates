// hibachirat's mod: Direct3D 9 from DXVK when the driver can take it, else Windows' own (render/D3D9Loader.h).
#include "render/D3D9Loader.h"

#ifdef PIRATES_D3D9_LOADER
#include <windows.h>
#include <d3d9.h>
#include "core/Remarks.h"

// Windows' own by default (hibachirat, 2026-12-16): it draws the same picture, a borderless window alt-tabs instantly on it
// too, and it runs on any card; DXVK (Vulkan 1.4) only when Config.ini asks for it (WindowsDirect3D = 0).
bool g_bWindowsDirect3D = true;

typedef IDirect3D9*(WINAPI* Direct3DCreate9Function)(UINT sdkVersion);

static bool s_bResolved;
static Direct3DCreate9Function s_create;
static const char* s_rendererName;

// DXVK is built with gcc and gives up by throwing (3.2.1 throws when no GPU has Vulkan 1.3: Intel UHD 620, 2026-12-16).
// Uncaught, its C++ exception (code 0x20474343, "GCC") ended the game before the fallback. With this frame on the
// stack, gcc's unwinder stops at our frames and what reaches the filter is 0xC00000FF (bad function table during the
// unwind): either way DXVK cannot be used. (No objects with destructors in this frame.)
static IDirect3D9* CreateGuarded(Direct3DCreate9Function create, DWORD* exceptionCode) {
    __try {
        return create(D3D_SDK_VERSION);
    } __except (*exceptionCode = GetExceptionCode(), EXCEPTION_EXECUTE_HANDLER) {
        return NULL;
    }
}

// DXVK's Direct3DCreate9 can succeed on a Vulkan driver too old for it (it makes its Vulkan instance, then skips every
// GPU that lacks what it needs), so the test is an adapter whose caps it can give. It fails outright when there is no
// Vulkan at all, and throws (above) when it finds no GPU. DXVK stays loaded when it fails: unloading it is not
// something it is built for.
static bool TryDxvk() {
    HMODULE module = LoadLibraryA("d3d9x64.dll");  // the exe's folder first
    if (module == NULL) {
        OutputDebugStringF("Direct3D: no d3d9x64.dll (DXVK)\n");
        return false;
    }
    Direct3DCreate9Function create = (Direct3DCreate9Function)GetProcAddress(module, "Direct3DCreate9");
    if (create == NULL) {
        return false;
    }
    DWORD exceptionCode = 0;
    IDirect3D9* d3d = CreateGuarded(create, &exceptionCode);
    if (exceptionCode != 0) {
        OutputDebugStringF("Direct3D: DXVK gave up (exception 0x%08lX): no graphics card with the Vulkan it needs\n",
                           exceptionCode);
        return false;
    }
    if (d3d == NULL) {
        OutputDebugStringF("Direct3D: DXVK found no Vulkan driver\n");
        return false;
    }
    D3DCAPS9 caps;
    UINT adapters = d3d->GetAdapterCount();
    bool usable = adapters > 0 && d3d->GetDeviceCaps(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, &caps) == D3D_OK;
    d3d->Release();
    if (!usable) {
        OutputDebugStringF("Direct3D: DXVK found no graphics card it can use (%u adapters): the driver "
                           "lacks the Vulkan DXVK needs\n", adapters);
        return false;
    }
    s_create = create;
    s_rendererName = "DXVK";
    return true;
}

static bool TryWindows() {
    HMODULE module = LoadLibraryExA("d3d9.dll", NULL, LOAD_LIBRARY_SEARCH_SYSTEM32);
    if (module == NULL) {
        return false;
    }
    s_create = (Direct3DCreate9Function)GetProcAddress(module, "Direct3DCreate9");
    if (s_create == NULL) {
        return false;
    }
    s_rendererName = "Windows Direct3D 9";
    return true;
}

static void Resolve() {
    if (s_bResolved) {
        return;
    }
    s_bResolved = true;
    if ((g_bWindowsDirect3D || !TryDxvk()) && !TryWindows()) {
        OutputDebugStringF("Direct3D: neither DXVK nor Windows' d3d9.dll could be loaded\n");
        return;
    }
    OutputDebugStringF("Direct3D: %s%s\n", s_rendererName,
                       g_bWindowsDirect3D ? "" : " (Config.ini WindowsDirect3D = 0)");
}

const char* D3D9RendererName() {
    return s_rendererName;
}

// The game's calls (render/Renderer.cpp) and the engine's (NiDX9Renderer.lib) link to this one: defined here, the
// import library's Direct3DCreate9 (d3d9x64.lib) is never pulled in, so the exe imports no Direct3D 9 DLL.
extern "C" IDirect3D9* WINAPI Direct3DCreate9(UINT sdkVersion) {
    Resolve();
    return s_create != NULL ? s_create(sdkVersion) : NULL;
}
#endif
