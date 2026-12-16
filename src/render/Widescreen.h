#ifndef RENDER_WIDESCREEN_H
#define RENDER_WIDESCREEN_H

// Widescreen (the modern build only): the 3D cameras at the back buffer's own shape, and the game's two 4:3 interface
// spaces (the HUD's g_interfaceWidth x g_interfaceHeight, 640 x 480, and the widgets' 1024 x 768) fitted into it.
//
// The interface rectangle is the largest 4:3 rectangle centred in the back buffer: as high as the screen and
// pillarboxed on a wider one, as wide as the screen and letterboxed on a narrower one (5:4). The 3D cameras keep the
// 4:3 frustum's height and widen on a wider screen (Hor+), and keep its width on a narrower one, so the 4:3 picture is
// always all there. On a 4:3 back buffer every function here gives the original's numbers exactly.
//
// The back buffer is g_windowWidth x g_windowHeight (the resolution setting). Mouse points here are back-buffer pixels:
// a client area of another size (a borderless window covering the monitor) is scaled to them before the game sees the
// message (platform/WinMain.cpp PiratesApp::HandleMessage).

#ifdef PIRATES_MODERN

#include <windows.h>

// The widest a scene seen through a model's own camera (the tavern, the governor, the cutscenes: authored sets) is
// shown; past it the screen is black. 16:9 for every set (user, 2026-11-13: "Just make all that 3d crap 16:9 who
// cares"): a screen up to 16:9 shows the set whole, a wider one a centred 16:9 picture. The same box as the HUD's
// (HUD_ANCHOR_MAX_ASPECT).
const float SET_SCENE_ASPECT_CAP = 16.0f / 9.0f;

// The back buffer's width / height; exactly STANDARD_ASPECT at every 4:3 size.
float GetScreenAspect();
// Whether the back buffer is exactly 4:3, where the original's numbers are kept bit for bit.
bool IsStandardAspectScreen();

// The interface rectangle in back-buffer pixels: min(W, 4H/3) x min(H, 3W/4), centred.
int GetInterfacePixelWidth();
int GetInterfacePixelHeight();
int GetInterfacePixelLeft();
int GetInterfacePixelTop();

// The half extents of an interface camera's frustum whose 4:3 interface plane spans +-0.5 x +-0.375 of it: the
// original's 0.5 x 0.375 at 4:3, 0.375 * W / H x 0.375 on a wider screen, 0.5 x 0.5 * H / W on a narrower one.
void GetInterfaceFrustum(float* halfWidth, float* halfHeight);

// The whole screen in HUD units: (0, 0, g_interfaceWidth, g_interfaceHeight) at 4:3, starting left of (or above) the
// HUD's origin on another shape, rounded outwards. For what has to cover the screen: fades, flashes, frame captures.
void GetHudScreenRect(int* x, int* y, int* width, int* height);
#ifdef PIRATES_VOICE
// What of the screen DrawLastFrameAspectBars leaves to be seen, in HUD units, rounded inwards: the whole screen, or
// the interface rectangle when the last frame showed a 4:3 painting, or the scene's aspect cap. For an overlay drawn
// over a held frame (the cheat console), which the bars would otherwise cut off.
void GetLastFrameVisibleHudRect(int* x, int* y, int* width, int* height);
#endif
// A point of the back buffer given as fractions of its width and height (fy from the top), in HUD units.
void ScreenFractionToHud(float fx, float fy, int* hudX, int* hudY);
// A HUD point in back-buffer pixels.
void HudToPixel(int hudX, int hudY, int* pixelX, int* pixelY);

// A mouse point moved to where the original's interface code expects it: in pixels of a back buffer that the 4:3
// interface fills, so that x * g_interfaceWidth / g_windowWidth (and the widgets' x * 1024 / W) is the HUD point under
// the cursor. Not clamped: beside the interface the point is outside 0..W-1, as the HUD point is outside 0..640 (the
// world is still there to pick).
void MapMouseToInterfacePixels(int* x, int* y);
// A mouse point as the HUD point under it (g_cursorX's units), in one step so that it is truncated once, as vanilla's
// x * 640 / W is. Not clamped, as above.
void MapMouseToHud(int x, int y, int* hudX, int* hudY);
// A mouse message's lParam (a client-area point in back-buffer pixels) mapped as MapMouseToInterfacePixels and
// clamped to the back buffer.
LPARAM MapMouseLParam(LPARAM lParam);

// ---- HUD anchoring (Config.ini [Modern] HudAnchor)
//
// The original lays the HUD out in the 640 x 480 space, so in the centred interface rectangle a wide screen's corner
// groups (the compass and its plates, the keypad, the battle panels) float inward. With anchoring on, a group laid
// out against an edge is drawn against the same edge of the HUD anchor box: the visible view (the screen, or a capped
// scene's centre) at most 16:9 wide (user, 2026-11-13: "Capping at 16:9 makes sense"), centred, full height. On a
// screen narrower than 4:3 the top and bottom edges move out the same way. Things that point at the world (the
// off-screen city names) use the true screen border (GetHudScreenRect) instead.

// The wide world map (ui/MapScreen.cpp, menu/PauseMenu.cpp: the map view reaching the screen's sides, the frame art
// stretched): parked, off (user, 2026-11-13: "IDK about the map, to be honest. I really just want to finish this up
// and test"). With 0 the map page is the centred 4:3 chart with black bars.
#define WIDESCREEN_WIDE_MAP 0

// Which edges a group is laid out against (a corner is two).
enum eHudAnchor {
    HUD_ANCHOR_NONE = 0,
    HUD_ANCHOR_LEFT = 0x1,
    HUD_ANCHOR_RIGHT = 0x2,
    HUD_ANCHOR_TOP = 0x4,
    HUD_ANCHOR_BOTTOM = 0x8,
};
// The widest the anchor box gets: the authored sets' cap, so a set's HUD sits at its picture's edges.
const float HUD_ANCHOR_MAX_ASPECT = SET_SCENE_ASPECT_CAP;

// Config.ini [Modern] HudAnchor: true (the default) anchors, false keeps the whole HUD in the centred 4:3 box.
extern bool g_bHudAnchor;

// How far (HUD units) a group laid out against the anchor's edges moves to reach the anchor box's: negative to the
// left / up, positive to the right / down; 0 at 4:3, with anchoring off, and in a scene capped at 4:3.
int GetHudAnchorShiftX(int anchor);
int GetHudAnchorShiftY(int anchor);

// The rectangle (HUD units) that markers pointing at the world clamp to: the whole screen (GetHudScreenRect) with
// anchoring on, the 640 x 480 layout with it off.
void GetHudMarkerRect(int* x, int* y, int* width, int* height);

// While one exists, DrawHudQuad, DrawHudText, DrawHudModel and AddClickRegion place what they draw or register moved
// by the anchor's shift, so a group's drawing and its click regions move together. Scopes nest; the innermost wins.
class HudAnchorScope {
public:
    explicit HudAnchorScope(int anchor);
    ~HudAnchorScope();
    // Moves what follows to another anchor (for a function that draws several groups in turn).
    void Anchor(int anchor);

private:
    int m_savedX;
    int m_savedY;
};
// The current scope's shift (0 outside any): what the HUD primitives add, and what a hover test that reads g_cursorX
// itself takes off the cursor.
extern int g_hudDrawShiftX;
extern int g_hudDrawShiftY;
// A fraction of a HUD unit the HUD primitives add as well (DrawHudText, DrawHudQuad, DrawHudModel): the map's items
// follow its chart's exact scroll with it (ui/MapScreen.cpp); 0 elsewhere.
extern float g_hudDrawSubX;
extern float g_hudDrawSubY;

// The aspect cap of the scene seen through the camera at this depth of the camera stack (0: none). PushCamera clears
// it, PushModelCamera sets SET_SCENE_ASPECT_CAP.
void SetSceneAspectCap(int cameraDepth, float cap);
// An authored set drawn with the world camera itself rather than a model's (the shipwright's dock): the sets' cap on
// the current camera while the scope lives.
class SceneAspectCapScope {
public:
    SceneAspectCapScope();
    ~SceneAspectCapScope();

private:
    int m_depth;
    float m_saved;
};
// This frame shows a 4:3 painting (a title, a menu backdrop) over the whole interface: everything outside the interface
// rectangle is black. Asked for every frame the painting is drawn.
void PillarboxFrame();
// After the frame's scene, before Present: blacks out the screen outside the current scene's aspect cap and, when the
// frame was pillarboxed, outside the interface rectangle.
void DrawAspectBars();
// With the frame's HUD nodes: the pillarbox is asked for again by the next frame's paintings.
void ClearPillarbox();
// Before a frame's present: the last frame's pillarbox is forgotten, this frame's takes its place when it is cleared.
void BeginFramePillarbox();
// DrawAspectBars as the last frame presented had them, for a capture of that frame drawn after its HUD was cleared.
void DrawLastFrameAspectBars();

#endif

#endif
