#pragma once
// hibachirat's mod (PIRATES_VOICE, x64 Windows): which Direct3D 9 draws the game (render/D3D9Loader.cpp).
//
// Upstream links the modern x64 build straight to d3d9x64.dll (DXVK, renamed), which needs a Vulkan 1.4 driver: an
// older graphics card or driver (Intel's built-in graphics before Iris Xe, AMD Polaris, a Boot Camp Mac) cannot start
// the game. The mod defines Direct3DCreate9 itself, so the exe imports no Direct3D 9 at all, and picks one at the
// first call: Windows' own d3d9.dll from System32, which every card since the original game's day has (the default),
// or, when Config.ini asks, DXVK if this machine's driver can take it (an adapter that answers GetDeviceCaps), else
// Windows' own after all.

#if defined(PIRATES_VOICE) && defined(_WIN64) && !defined(PIRATES_LINUX) && !defined(PIRATES_MACOS)
#define PIRATES_D3D9_LOADER 1

// Config.ini [HibachiratMod] WindowsDirect3D: 1 (the default) = Windows' own Direct3D 9; 0 = DXVK when it can run. Read
// before the first Direct3D call; a change takes effect at the next start.
extern bool g_bWindowsDirect3D;

// "DXVK" or "Windows Direct3D 9" once chosen (NULL before the first Direct3DCreate9, or when neither loads).
const char* D3D9RendererName();
#endif
