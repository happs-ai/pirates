#include "render/Widescreen.h"

#ifdef PIRATES_MODERN

#include "game/GameGlobals.h"
#include "render/GameCamera.h"
#include "render/Renderer.h"
#include "render/SceneLighting.h"

#include <math.h>

// The 4:3 interface plane's half height in its camera's frustum (its half width is 0.5).
static const float s_interfaceHalfHeight = 0.375f;
static const float s_interfaceHalfWidth = 0.5f;

// By camera depth (g_cameraDepth), the aspect cap of the scene its camera shows; 0 for none.
static float s_sceneAspectCaps[sizeof(g_cameraStack) / sizeof(g_cameraStack[0]) + 1];
// The frame shows a 4:3 painting (PillarboxFrame).
static bool s_bPillarboxed;
// The last frame presented did (kept from ClearPillarbox to the next frame's present, for DrawLastFrameAspectBars).
static bool s_bLastPillarboxed;

bool IsStandardAspectScreen() {
    return g_windowWidth * 3 == g_windowHeight * 4;
}

float GetScreenAspect() {
    if (IsStandardAspectScreen() || g_windowHeight <= 0) {
        return STANDARD_ASPECT;
    }
    return (float)g_windowWidth / (float)g_windowHeight;
}

int GetInterfacePixelWidth() {
    if (g_windowWidth * 3 > g_windowHeight * 4) {
        return g_windowHeight * 4 / 3;
    }
    return g_windowWidth;
}

int GetInterfacePixelHeight() {
    if (g_windowWidth * 3 < g_windowHeight * 4) {
        return g_windowWidth * 3 / 4;
    }
    return g_windowHeight;
}

int GetInterfacePixelLeft() {
    return (g_windowWidth - GetInterfacePixelWidth()) / 2;
}

int GetInterfacePixelTop() {
    return (g_windowHeight - GetInterfacePixelHeight()) / 2;
}

void GetInterfaceFrustum(float* halfWidth, float* halfHeight) {
    if (g_windowWidth * 3 > g_windowHeight * 4) {
        *halfHeight = s_interfaceHalfHeight;
        *halfWidth = s_interfaceHalfHeight * ((float)g_windowWidth / (float)g_windowHeight);
    } else if (g_windowWidth * 3 < g_windowHeight * 4) {
        *halfWidth = s_interfaceHalfWidth;
        *halfHeight = ((float)g_windowHeight / (float)g_windowWidth) * s_interfaceHalfWidth;
    } else {
        *halfWidth = s_interfaceHalfWidth;
        *halfHeight = s_interfaceHalfHeight;
    }
}

void GetHudScreenRect(int* x, int* y, int* width, int* height) {
    int pixelWidth = GetInterfacePixelWidth();
    int pixelHeight = GetInterfacePixelHeight();
    int marginX = (g_interfaceWidth * (g_windowWidth - pixelWidth) + 2 * pixelWidth - 1) / (2 * pixelWidth);
    int marginY = (g_interfaceHeight * (g_windowHeight - pixelHeight) + 2 * pixelHeight - 1) / (2 * pixelHeight);
    *x = -marginX;
    *y = -marginY;
    *width = g_interfaceWidth + 2 * marginX;
    *height = g_interfaceHeight + 2 * marginY;
}

void ScreenFractionToHud(float fx, float fy, int* hudX, int* hudY) {
    if (IsStandardAspectScreen()) {
        *hudX = (int)(g_interfaceWidth * fx);
        *hudY = (int)(g_interfaceHeight * fy);
        return;
    }
    *hudX = (int)((fx * g_windowWidth - GetInterfacePixelLeft()) * g_interfaceWidth / GetInterfacePixelWidth());
    *hudY = (int)((fy * g_windowHeight - GetInterfacePixelTop()) * g_interfaceHeight / GetInterfacePixelHeight());
}

void HudToPixel(int hudX, int hudY, int* pixelX, int* pixelY) {
    *pixelX = GetInterfacePixelLeft() + GetInterfacePixelWidth() * hudX / g_interfaceWidth;
    *pixelY = GetInterfacePixelTop() + GetInterfacePixelHeight() * hudY / g_interfaceHeight;
}

void MapMouseToInterfacePixels(int* x, int* y) {
    *x = (*x - GetInterfacePixelLeft()) * g_windowWidth / GetInterfacePixelWidth();
    *y = (*y - GetInterfacePixelTop()) * g_windowHeight / GetInterfacePixelHeight();
}

void MapMouseToHud(int x, int y, int* hudX, int* hudY) {
    *hudX = (x - GetInterfacePixelLeft()) * g_interfaceWidth / GetInterfacePixelWidth();
    *hudY = (y - GetInterfacePixelTop()) * g_interfaceHeight / GetInterfacePixelHeight();
}

LPARAM MapMouseLParam(LPARAM lParam) {
    // Signed, as windowsx.h's GET_X_LPARAM / GET_Y_LPARAM.
    int x = (short)LOWORD(lParam);
    int y = (short)HIWORD(lParam);
    MapMouseToInterfacePixels(&x, &y);
    if (x < 0) {
        x = 0;
    } else if (x >= g_windowWidth) {
        x = g_windowWidth - 1;
    }
    if (y < 0) {
        y = 0;
    } else if (y >= g_windowHeight) {
        y = g_windowHeight - 1;
    }
    return MAKELPARAM(x, y);
}

bool g_bHudAnchor = true;
int g_hudDrawShiftX;
int g_hudDrawShiftY;
float g_hudDrawSubX;
float g_hudDrawSubY;

// The HUD anchor box's width in back-buffer pixels: the screen's, at most 16:9 of its height and at most the current
// scene's cap, never narrower than the interface rectangle.
static int GetHudAnchorPixelWidth() {
    int width = g_windowWidth;
    int widest = (int)(g_windowHeight * HUD_ANCHOR_MAX_ASPECT);
    if (width > widest) {
        width = widest;
    }
    float cap = s_sceneAspectCaps[g_cameraDepth];
    if (cap > 0.0f) {
        int capped = (int)(g_windowHeight * cap + 0.5f);
        if (width > capped) {
            width = capped;
        }
    }
    if (width < GetInterfacePixelWidth()) {
        width = GetInterfacePixelWidth();
    }
    return width;
}

int GetHudAnchorShiftX(int anchor) {
    if (!g_bHudAnchor || (anchor & (HUD_ANCHOR_LEFT | HUD_ANCHOR_RIGHT)) == 0) {
        return 0;
    }
    int pixelWidth = GetInterfacePixelWidth();
    int shift = (GetHudAnchorPixelWidth() - pixelWidth) * g_interfaceWidth / (2 * pixelWidth);
    return (anchor & HUD_ANCHOR_LEFT) ? -shift : shift;
}

int GetHudAnchorShiftY(int anchor) {
    if (!g_bHudAnchor || (anchor & (HUD_ANCHOR_TOP | HUD_ANCHOR_BOTTOM)) == 0) {
        return 0;
    }
    int pixelHeight = GetInterfacePixelHeight();
    int shift = (g_windowHeight - pixelHeight) * g_interfaceHeight / (2 * pixelHeight);
    return (anchor & HUD_ANCHOR_TOP) ? -shift : shift;
}

void GetHudMarkerRect(int* x, int* y, int* width, int* height) {
    if (g_bHudAnchor) {
        GetHudScreenRect(x, y, width, height);
        return;
    }
    *x = 0;
    *y = 0;
    *width = g_interfaceWidth;
    *height = g_interfaceHeight;
}

HudAnchorScope::HudAnchorScope(int anchor) {
    m_savedX = g_hudDrawShiftX;
    m_savedY = g_hudDrawShiftY;
    g_hudDrawShiftX = GetHudAnchorShiftX(anchor);
    g_hudDrawShiftY = GetHudAnchorShiftY(anchor);
}

void HudAnchorScope::Anchor(int anchor) {
    g_hudDrawShiftX = GetHudAnchorShiftX(anchor);
    g_hudDrawShiftY = GetHudAnchorShiftY(anchor);
}

HudAnchorScope::~HudAnchorScope() {
    g_hudDrawShiftX = m_savedX;
    g_hudDrawShiftY = m_savedY;
}

void SetSceneAspectCap(int cameraDepth, float cap) {
    s_sceneAspectCaps[cameraDepth] = cap;
}

SceneAspectCapScope::SceneAspectCapScope() {
    m_depth = g_cameraDepth;
    m_saved = s_sceneAspectCaps[m_depth];
    s_sceneAspectCaps[m_depth] = SET_SCENE_ASPECT_CAP;
}

SceneAspectCapScope::~SceneAspectCapScope() {
    s_sceneAspectCaps[m_depth] = m_saved;
}

void PillarboxFrame() {
    s_bPillarboxed = true;
}

void ClearPillarbox() {
    if (s_bPillarboxed) {
        s_bLastPillarboxed = true;
    }
    s_bPillarboxed = false;
}

void BeginFramePillarbox() {
    s_bLastPillarboxed = false;
}

#ifdef PIRATES_VOICE
void GetLastFrameVisibleHudRect(int* x, int* y, int* width, int* height) {
    // DrawAspectBars' visible rectangle, with the last frame's pillarbox.
    int visibleWidth = g_windowWidth;
    int visibleHeight = g_windowHeight;
    float cap = s_sceneAspectCaps[g_cameraDepth];
    if (cap > 0.0f && g_windowWidth > g_windowHeight * cap) {
        visibleWidth = (int)(g_windowHeight * cap + 0.5f);
    }
    if (s_bLastPillarboxed) {
        if (visibleWidth > GetInterfacePixelWidth()) {
            visibleWidth = GetInterfacePixelWidth();
        }
        visibleHeight = GetInterfacePixelHeight();
    }
    float left = (float)((g_windowWidth - visibleWidth) / 2 - GetInterfacePixelLeft());
    float top = (float)((g_windowHeight - visibleHeight) / 2 - GetInterfacePixelTop());
    float toHudX = (float)g_interfaceWidth / GetInterfacePixelWidth();
    float toHudY = (float)g_interfaceHeight / GetInterfacePixelHeight();
    *x = (int)ceilf(left * toHudX);
    *y = (int)ceilf(top * toHudY);
    *width = (int)floorf((left + visibleWidth) * toHudX) - *x;
    *height = (int)floorf((top + visibleHeight) * toHudY) - *y;
}
#endif

void DrawLastFrameAspectBars() {
    bool pillarboxed = s_bPillarboxed;
    s_bPillarboxed = s_bLastPillarboxed;
    DrawAspectBars();
    s_bPillarboxed = pillarboxed;
}

void DrawAspectBars() {
    LPDIRECT3DDEVICE9 device = GetD3DDevice();
    if (device == NULL) {
        return;
    }
    int visibleWidth = g_windowWidth;
    int visibleHeight = g_windowHeight;
    float cap = s_sceneAspectCaps[g_cameraDepth];
    if (cap > 0.0f && g_windowWidth > g_windowHeight * cap) {
        visibleWidth = (int)(g_windowHeight * cap + 0.5f);
    }
    if (s_bPillarboxed) {
        if (visibleWidth > GetInterfacePixelWidth()) {
            visibleWidth = GetInterfacePixelWidth();
        }
        visibleHeight = GetInterfacePixelHeight();
    }
    D3DRECT bars[4];
    DWORD count = 0;
    int left = (g_windowWidth - visibleWidth) / 2;
    int top = (g_windowHeight - visibleHeight) / 2;
    if (left > 0) {
        D3DRECT leftBar = {0, 0, left, g_windowHeight};
        D3DRECT rightBar = {left + visibleWidth, 0, g_windowWidth, g_windowHeight};
        bars[count++] = leftBar;
        bars[count++] = rightBar;
    }
    if (top > 0) {
        D3DRECT topBar = {0, 0, g_windowWidth, top};
        D3DRECT bottomBar = {0, top + visibleHeight, g_windowWidth, g_windowHeight};
        bars[count++] = topBar;
        bars[count++] = bottomBar;
    }
    if (count == 0) {
        return;
    }
    // A frame capture that could not be made at the back buffer's size (render/TimedEffects) gets no bars: these
    // rectangles are the screen's.
    LPDIRECT3DSURFACE9 target = NULL;
    if (SUCCEEDED(device->GetRenderTarget(0, &target)) && target != NULL) {
        D3DSURFACE_DESC desc;
        bool screenSized = SUCCEEDED(target->GetDesc(&desc)) && desc.Width == (UINT)g_windowWidth &&
                           desc.Height == (UINT)g_windowHeight;
        target->Release();
        if (!screenSized) {
            return;
        }
    }
    // Clear is clipped to the viewport; the last camera drawn may have had a smaller one.
    D3DVIEWPORT9 viewport = {0, 0, (DWORD)g_windowWidth, (DWORD)g_windowHeight, 0.0f, 1.0f};
    device->SetViewport(&viewport);
    device->Clear(count, bars, D3DCLEAR_TARGET, D3DCOLOR_XRGB(0, 0, 0), 1.0f, 0);
}

#endif
