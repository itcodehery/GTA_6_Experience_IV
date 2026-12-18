#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d9.h>
#include <cstdint>
#include <cstdio>
#include <cmath>
#include <string>
#include <atomic>
#include "hud.h"

namespace {

HMODULE g_hModule = nullptr;
HANDLE  g_hThread = nullptr;
std::atomic<bool> g_shuttingDown{ false };

GTA6Hud* g_hud = nullptr;
char g_logPath[MAX_PATH] = {};
char g_iniPath[MAX_PATH] = {};

using EndSceneFn = HRESULT(WINAPI*)(IDirect3DDevice9*);
using ResetFn    = HRESULT(WINAPI*)(IDirect3DDevice9*, D3DPRESENT_PARAMETERS*);

EndSceneFn g_origEndScene = nullptr;
ResetFn    g_origReset    = nullptr;
void**     g_vtable       = nullptr;
bool       g_hooked       = false;
IDirect3DDevice9* g_d3dDevice = nullptr;

// DirectInput 8 Mouse Hook (locks camera cleanly while holding TAB for Weapon Wheel!)
struct DiMouseState {
    LONG lX;
    LONG lY;
    LONG lZ;
    BYTE rgbButtons[4];
};
struct DiDeviceObjectData {
    DWORD    dwOfs;
    DWORD    dwData;
    DWORD    dwTimeStamp;
    DWORD    dwSequence;
    UINT_PTR uAppData;
};
using DiGetDeviceStateFn = HRESULT(WINAPI*)(void*, DWORD, LPVOID);
using DiGetDeviceDataFn  = HRESULT(WINAPI*)(void*, DWORD, DiDeviceObjectData*, LPDWORD, DWORD);

DiGetDeviceStateFn g_origMouseGetState = nullptr;
DiGetDeviceDataFn  g_origMouseGetData  = nullptr;
void**             g_mouseVtable       = nullptr;
bool               g_mouseHooked       = false;

// Memory patches tracking for clean unload
struct SavedPatch {
    uint8_t* addr = nullptr;
    uint8_t  orig[8]{};
    size_t   len = 0;
};
SavedPatch g_patches[64]{};
int        g_patchCount = 0;

using DrawRadarMaskFn = void(__cdecl*)(float, float, float, float, uint32_t);
using GrcSetStateFn   = void(__cdecl*)(int, int);
DrawRadarMaskFn g_origDrawRadarMask = nullptr;
GrcSetStateFn   g_fnGrcSetState     = nullptr;
bool            g_loggedRadarVp     = false;
float           g_radarMaskCx       = 0.5f;
float           g_radarMaskCy       = 0.5f;
float           g_radarMaskRx       = 0.41f;
float           g_radarMaskRy       = 0.41f;

// Live radar viewport aspect ratio (fixes horizontal shear/tilt on wide rectangular minimap!)
float                 g_liveRadarAspect     = 1.671f;
const uint8_t*        g_pIsPauseMap         = nullptr;
const int32_t*        g_pBigMsgTitleIdx     = nullptr;
const int32_t*        g_pSubtitlesIdx       = nullptr;
const int32_t*        g_pRadarCompIdx       = nullptr;
const int32_t*        g_pWantedFrontIdx     = nullptr;
const int32_t*        g_pWantedBackIdx      = nullptr;
const int32_t*        g_pCashIdx            = nullptr;
const int32_t*        g_pAmmoIdx            = nullptr;
const int32_t*        g_pWeaponIconIdx      = nullptr;
const int32_t*        g_pVehNameIdx         = nullptr;
uint8_t**             g_pHudComponents      = nullptr;
void**                g_pRadarSprites       = nullptr;
const int32_t*        g_pCenterSpriteIdx    = nullptr;

// Radar Tile Execute vtable hook (enforces true-color normal alpha blend + Day/Night dark-mode tint!)
using RadarTileExecFn = void(__thiscall*)(void*);
RadarTileExecFn g_origRadarTileExec = nullptr;
void**          g_radarTileVtable   = nullptr;
bool            g_radarTileHooked   = false;

// Radar Blip Sprite hook (suppresses blurry vanilla player arrow & captures exact radar-relative angle!)
using DrawRadarSpriteFn = void(__thiscall*)(void*, const float*, float, float, uint32_t, uint32_t);
DrawRadarSpriteFn g_origDrawRadarSprite = nullptr;

// Radar Zoom hook (smoothly zooms out minimap when expanded via Z key!)
using SetRadarZoomFn = void(__cdecl*)(float, uint32_t);
SetRadarZoomFn g_origSetRadarZoom = nullptr;

// Hook for CHelpMessage::Draw -> CFont::PrintString(x, y, wchar_t*, -1, -1)
// Cleanly suppresses vanilla black tooltip box & captures live formatted tooltip text!
using HelpPrintStringFn = void(__cdecl*)(float, float, const uint16_t*, int, int);
HelpPrintStringFn g_origHelpPrintString = nullptr;

// Hooks for CHudComponent::Draw -> CFont::PrintString (0x008FF47D) & PrintStringFromBottomUp (0x008FF4A2)
// Exact component-index routing for Mission Titles (HUD_BIG_MESSAGE_TITLE), Subtitles (HUD_SUBITILES), & Loading!
using HudTextPrintFn = void(__cdecl*)(float, float, const uint16_t*, int, int);
HudTextPrintFn g_origHudPrintTopDown  = nullptr;
HudTextPrintFn g_origHudPrintBottomUp = nullptr;

// Hook for CRadioHud::Draw (0x0093A1F0), CRadioHud::DrawLogos (0x0093A430) & CRadioHud::IsVisible (0x009383E0)
// Suppresses both vanilla radio text AND vanilla horizontal radio logos when Custom Radio Switcher is enabled!
using RadioHudDrawFn      = void(__cdecl*)();
using RadioHudIsVisibleFn = bool(__cdecl*)();
RadioHudDrawFn      g_origRadioHudDraw      = nullptr;
RadioHudDrawFn      g_origRadioHudDrawLogos = nullptr;
RadioHudIsVisibleFn g_fnRadioHudIsVisible   = nullptr;
const int32_t*      g_pRadioHudHoverIdx     = nullptr;
const int32_t*      g_pRadioHudState        = nullptr;

// Hook inside scrThread::Run (right after mov [sm_CurrentThread], edi) — runs on the REAL Main Script Thread
// with a live valid GtaThread*, making ADD_BLIP_FOR_COORD, ADD_BLIP_FOR_CAR, REQUEST_MODEL & CREATE_CAR 100% native!
using ScrThreadStartFn = void*(__cdecl*)();
ScrThreadStartFn g_origScrThreadStart = nullptr;
void**           g_pSmCurrentThread   = nullptr;
uint64_t         g_lastScriptTick     = 0;
bool             g_loggedGasBlips     = false;

// Hook for CPickup::Update (0x00B0E530, called from CPickups::Update at 0x00B0F466)
// Blocks auto walk-over pickup for dropped weapons & cash; requires [E] prompt press!
using PickupUpdateFn           = uint8_t (__thiscall*)(void* pickup, void* playerPed, uint32_t arg2);
using GetWepTypeFromModelIdxFn = int32_t (__cdecl*)(int32_t modelIdx);
PickupUpdateFn           g_origPickupUpdate         = nullptr;
uint8_t*                 g_pPickupsArray            = nullptr;
GetWepTypeFromModelIdxFn g_fnGetWepTypeFromModelIdx = nullptr;
const int32_t*           g_pMoneyModelIdx1          = nullptr;
const int32_t*           g_pMoneyModelIdx2          = nullptr;

// Hook for CRadar::DrawGpsPolyline (0x00906A40, called from CGpsSlot::Render at 0x009362B1)
// Widens + themes the 2D minimap GPS route strip to match the selected minimap color theme!
using DrawGpsPolylineFn = void (__cdecl*)(int32_t numNodes, const void* pNodes, uint32_t color,
                                          float a4, float a5, uint32_t a6, float a7, float a8);
DrawGpsPolylineFn g_origDrawGpsPolyline = nullptr;
float             g_origGpsWidthScale   = 0.0f;
float             g_origGpsMinWidth     = 20.0f;
float             g_gpsWidthScaleLive   = 0.0f;
float             g_gpsMinWidthLive     = 20.0f;

void Log(const char* fmt, ...) {
    if (!g_logPath[0]) return;
    FILE* f = nullptr;
    if (fopen_s(&f, g_logPath, "a") == 0 && f) {
        SYSTEMTIME st{};
        GetLocalTime(&st);
        std::fprintf(f, "[%02u:%02u:%02u] ", st.wHour, st.wMinute, st.wSecond);
        va_list args;
        va_start(args, fmt);
        std::vfprintf(f, fmt, args);
        va_end(args);
        std::fprintf(f, "\n");
        std::fclose(f);
    }
}

std::string GetModuleDir(HMODULE hMod) {
    char buf[MAX_PATH]{};
    GetModuleFileNameA(hMod, buf, MAX_PATH);
    std::string s(buf);
    size_t pos = s.find_last_of("\\/");
    return (pos != std::string::npos) ? s.substr(0, pos) : ".";
}

bool WriteMemoryPatch(uint8_t* addr, const uint8_t* bytes, size_t len) {
    if (!addr || len == 0 || len > 8 || g_patchCount >= 64) return false;
    DWORD oldProt = 0;
    if (!VirtualProtect(addr, len, PAGE_EXECUTE_READWRITE, &oldProt)) return false;
    SavedPatch& sp = g_patches[g_patchCount++];
    sp.addr = addr;
    sp.len  = len;
    std::memcpy(sp.orig, addr, len);
    std::memcpy(addr, bytes, len);
    DWORD tmp = 0;
    VirtualProtect(addr, len, oldProt, &tmp);
    FlushInstructionCache(GetCurrentProcess(), addr, len);
    return true;
}

void RestoreAllPatches() {
    for (int i = g_patchCount - 1; i >= 0; --i) {
        SavedPatch& sp = g_patches[i];
        if (!sp.addr) continue;
        DWORD oldProt = 0;
        if (VirtualProtect(sp.addr, sp.len, PAGE_EXECUTE_READWRITE, &oldProt)) {
            std::memcpy(sp.addr, sp.orig, sp.len);
            DWORD tmp = 0;
            VirtualProtect(sp.addr, sp.len, oldProt, &tmp);
            FlushInstructionCache(GetCurrentProcess(), sp.addr, sp.len);
        }
    }
    g_patchCount = 0;
}

// =============================================================================
// ROUNDED-RECTANGLE RADAR STENCIL MASK
// =============================================================================
static float __cdecl RoundedRectX(float t) {
    constexpr float kHalfPi = 1.57079632679f;
    constexpr float kCorner = 0.13f;
    float u = t / kHalfPi;
    if (u <= 0.05f) return 1.0f;
    if (u >= 0.95f) return 0.0f;
    float f = (u - 1.0f / 6.0f) / (4.0f / 6.0f);
    if (f <= 0.0f) return 1.0f;
    if (f >= 1.0f) return 1.0f - kCorner;
    return (1.0f - kCorner) + kCorner * std::cos(f * kHalfPi);
}

static float __cdecl RoundedRectY(float t) {
    constexpr float kHalfPi = 1.57079632679f;
    constexpr float kCorner = 0.13f;
    float u = t / kHalfPi;
    if (u <= 0.05f) return 0.0f;
    if (u >= 0.95f) return 1.0f;
    float f = (u - 1.0f / 6.0f) / (4.0f / 6.0f);
    if (f <= 0.0f) return 1.0f - kCorner;
    if (f >= 1.0f) return 1.0f;
    return (1.0f - kCorner) + kCorner * std::sin(f * kHalfPi);
}

__declspec(naked) void hkRoundedCos() {
    __asm {
        push eax
        push ecx
        push edx
        sub esp, 16
        movss dword ptr [esp + 0], xmm0
        movss dword ptr [esp + 4], xmm1
        movss dword ptr [esp + 8], xmm2
        push dword ptr [esp + 0]
        call RoundedRectX
        add esp, 4
        fstp dword ptr [esp + 12]
        movss xmm0, dword ptr [esp + 12]
        movss xmm1, dword ptr [esp + 4]
        movss xmm2, dword ptr [esp + 8]
        add esp, 16
        pop edx
        pop ecx
        pop eax
        ret
    }
}

__declspec(naked) void hkRoundedSin() {
    __asm {
        push eax
        push ecx
        push edx
        sub esp, 16
        movss dword ptr [esp + 0], xmm0
        movss dword ptr [esp + 4], xmm1
        movss dword ptr [esp + 8], xmm2
        push dword ptr [esp + 0]
        call RoundedRectY
        add esp, 4
        fstp dword ptr [esp + 12]
        movss xmm0, dword ptr [esp + 12]
        movss xmm1, dword ptr [esp + 4]
        movss xmm2, dword ptr [esp + 8]
        add esp, 16
        pop edx
        pop ecx
        pop eax
        ret
    }
}

void __cdecl hkDrawRadarMaskCapture(float cx, float cy, float rx, float ry, uint32_t col) {
    if (g_hud && g_d3dDevice) {
        // Lazily resolve live CHudComponents[HUD_RADAR] pos/size once hud.dat has loaded!
        if (!g_hud->pRadarCompPos && g_pRadarCompIdx && g_pHudComponents) {
            __try {
                int32_t idx = *g_pRadarCompIdx;
                if (idx >= 0 && idx < 256 && g_pHudComponents[idx]) {
                    g_hud->pRadarCompPos = reinterpret_cast<float*>(g_pHudComponents[idx] + 0x18);
                }
            } __except (EXCEPTION_EXECUTE_HANDLER) {}
        }

        bool isPauseMask = (g_pIsPauseMap && *g_pIsPauseMap != 0);
        if (!isPauseMask) {
            g_hud->lastRadarDrawnTick = g_hud->renderTick;
            g_hud->radarEverCaptured  = true;
        }

        D3DVIEWPORT9 vp{};
        if (SUCCEEDED(g_d3dDevice->GetViewport(&vp))) {
            if (!g_loggedRadarVp) {
                g_loggedRadarVp = true;
                Log("DrawRadarMask live: vp=(%u,%u %ux%u) args=(cx=%.3f cy=%.3f rx=%.3f ry=%.3f) aspect=%.3f",
                    vp.X, vp.Y, vp.Width, vp.Height, cx, cy, rx, ry,
                    (vp.Height > 0) ? (static_cast<float>(vp.Width) / static_cast<float>(vp.Height)) : 1.0f);
            }
            if (vp.Width > 50 && vp.Height > 40 && vp.Width < static_cast<DWORD>(g_hud->gfx.screenW * 0.65f)) {
                // Keep CRadarViewport's projection aspect locked 1:1 to live viewport pixel aspect (eliminates tilt/shear!)
                g_liveRadarAspect = static_cast<float>(vp.Width) / static_cast<float>(vp.Height);
                g_radarMaskCx = cx;
                g_radarMaskCy = cy;
                g_radarMaskRx = rx;
                g_radarMaskRy = ry;

                float px = static_cast<float>(vp.X) + (cx - rx) * static_cast<float>(vp.Width);
                float py = static_cast<float>(vp.Y) + (cy - ry) * static_cast<float>(vp.Height);
                float pw = (rx * 2.0f) * static_cast<float>(vp.Width);
                float ph = (ry * 2.0f) * static_cast<float>(vp.Height);
                g_hud->OnCaptureSubViewportRadar(px, py, pw, ph);
            }
        }
    }
    if (g_origDrawRadarMask) {
        // When 0x009033E0 writes the inner gameplay radar alpha mask (0xFFFFFFFF),
        // set DstAlpha to ~78% (0xC8) so BlendSet[6] (DESTALPHA/INVDESTALPHA) renders
        // true-color map tiles with subtle Day/Night frosted-glass translucency!
        uint32_t modCol = 0;
        uint32_t passCol = col;
        bool isPause = (g_pIsPauseMap && *g_pIsPauseMap != 0);
        if (!isPause && g_hud && g_hud->cfg.enabled && g_hud->cfg.enableRadarDayNight && col && rx < 0.50f) {
            __try {
                uint32_t origVal = *reinterpret_cast<const uint32_t*>(col);
                if ((origVal >> 24) >= 0xF0) {
                    modCol = (origVal & 0x00FFFFFFu) | 0xC4000000u; // ~77% map, ~23% Day/Night glass + wanted zone!
                    passCol = reinterpret_cast<uint32_t>(&modCol);
                }
            } __except (EXCEPTION_EXECUTE_HANDLER) {}
        }
        g_origDrawRadarMask(cx, cy, rx, ry, passCol);
    }
}

// =============================================================================
// DAY / NIGHT ROUNDED-RECTANGLE MINIMAP BACKDROP (100% Native RAGE Pipeline!)
//   Replaces CRadar::DrawRadarRingBack using RAGE's grcState::SetState + DrawRadarMask
//   so RAGE & ENB's VertexDeclaration / Shader state are NEVER disturbed!
//   Day (06:00-19:00): Clean semi-transparent frosted WHITE backdrop!
//   Night (19:00-06:00): Clean semi-transparent frosted BLACK backdrop!
// =============================================================================
void __cdecl hkDrawRadarBackdrop() {
    if (!g_hud || !g_hud->cfg.enabled || !g_hud->cfg.enableRadarDayNight || !g_origDrawRadarMask) return;
    if (g_pIsPauseMap && *g_pIsPauseMap != 0) return;
    if (g_hud->Is3DMinimapActive() || g_hud->IsPhotoModeOpen()) return; // 3D Minimap or Photo Mode hides 2D radar cleanly!

    float d = g_hud->radarDayFactor; // 1.0 = Day, 0.0 = Night
    uint8_t cr = static_cast<uint8_t>(10.0f  + (242.0f - 10.0f)  * d);
    uint8_t cg = static_cast<uint8_t>(14.0f  + (246.0f - 14.0f)  * d);
    uint8_t cb = static_cast<uint8_t>(20.0f  + (252.0f - 20.0f)  * d);
    uint8_t ca = static_cast<uint8_t>(188.0f + (148.0f - 188.0f) * d);
    uint32_t bgCol = (static_cast<uint32_t>(ca) << 24) | (static_cast<uint32_t>(cr) << 16) |
                     (static_cast<uint32_t>(cg) << 8)  | static_cast<uint32_t>(cb);

    if (g_fnGrcSetState) {
        g_fnGrcSetState(0x0A, 0); // DepthTest = OFF
        g_fnGrcSetState(2, 0);    // BlendSet[0] = SRCALPHA / INVSRCALPHA (clean semi-transparent glass!)
        g_fnGrcSetState(7, 1);    // AlphaBlendEnable = ON
    }
    g_origDrawRadarMask(g_radarMaskCx, g_radarMaskCy, g_radarMaskRx, g_radarMaskRy, reinterpret_cast<uint32_t>(&bgCol));
}

// =============================================================================
// RADAR TILE RENDER HOOK (100% Native RAGE BlendSet[6] True-Color + Day/Night Tint!)
//   Vanilla GTA IV uses BlendSet[4] (SRC*DESTALPHA + DST*ONE = ADDITIVE), which blows
//   out light daytime maps + white backdrops to pure #FFFFFF. Switching to RAGE's own
//   BlendSet[6] (SRC*DESTALPHA + DST*INVDESTALPHA) renders true Apple/Google Maps
//   colors clipped cleanly to our rounded rectangle with Day/Night translucency!
// =============================================================================
void __fastcall hkDrawRadarTileExec(void* cmd, void* /*edx*/) {
    if (!g_origRadarTileExec) return;
    bool isPause = (g_pIsPauseMap && *g_pIsPauseMap != 0);
    if (!isPause && g_hud && g_hud->cfg.enabled && (g_hud->Is3DMinimapActive() || g_hud->IsPhotoModeOpen())) {
        return; // Hide 2D radar tiles underneath 3D Minimap or in Photo Mode!
    }
    if (isPause || !g_hud || !g_hud->cfg.enabled) {
        g_origRadarTileExec(cmd);
        return;
    }

    auto* colPtr = reinterpret_cast<uint32_t*>(reinterpret_cast<uint8_t*>(cmd) + 0x74);
    uint32_t origCol = *colPtr;

    if (g_hud->cfg.enableRadarDayNight) {
        float d = g_hud->radarDayFactor; // 1.0 = Day, 0.0 = Night
        // Day: crisp true-color Apple/Google Maps over semi-transparent frosted white glass
        // Night: sleek Apple Maps Dark Mode cool-slate over semi-transparent frosted black glass
        uint8_t tr = static_cast<uint8_t>(74.0f  + (255.0f - 74.0f)  * d);
        uint8_t tg = static_cast<uint8_t>(84.0f  + (255.0f - 84.0f)  * d);
        uint8_t tb = static_cast<uint8_t>(102.0f + (255.0f - 102.0f) * d);
        *colPtr = 0xFF000000u | (static_cast<uint32_t>(tr) << 16) |
                  (static_cast<uint32_t>(tg) << 8) | static_cast<uint32_t>(tb);
    }

    if (g_fnGrcSetState) {
        g_fnGrcSetState(2, 6); // BlendSet[6]: SRC*DESTALPHA + DST*INVDESTALPHA (100% native RAGE state!)
        g_fnGrcSetState(7, 1); // AlphaBlendEnable = ON
    }
    g_origRadarTileExec(cmd);
    if (g_fnGrcSetState) {
        g_fnGrcSetState(2, 4); // Restore vanilla BlendSet[4] for subsequent radar overlays
    }
    *colPtr = origCol;
}

// =============================================================================
// RADAR BLIP SPRITE HOOK (Suppress blurry vanilla player arrow + capture exact heading!
//   + GTA 6 Hardcore Mode: cleanly suppresses flashing red/blue police blips while
//     preserving steady red mission enemy blips and all objective/waypoint blips!)
// =============================================================================
struct CopBlipFlashEntry {
    float    x    = 0.0f;
    float    y    = 0.0f;
    uint64_t tick = 0;
};
CopBlipFlashEntry g_copBlipFlashes[32]{};
int               g_copBlipFlashHead = 0;

void __fastcall hkDrawRadarBlipSprite(void* tex, void* /*edx*/, const float* pos2D, float scale, float angleRad, uint32_t color, uint32_t flag) {
    bool isPause = (g_pIsPauseMap && *g_pIsPauseMap != 0);
    if (!isPause && g_hud && g_hud->cfg.enabled && tex && pos2D) {
        void* centerTex = nullptr;
        void* wpTex     = nullptr;
        if (g_pRadarSprites && g_pCenterSpriteIdx) {
            __try {
                int32_t cIdx = *g_pCenterSpriteIdx;
                if (cIdx >= 0 && cIdx < 256) centerTex = g_pRadarSprites[cIdx];
                wpTex = g_pRadarSprites[8]; // RADAR_SPRITE_WAYPOINT (8)
            } __except (EXCEPTION_EXECUTE_HANDLER) {}
        }
        bool atCenter = (std::fabs(pos2D[0] - 0.5f) < 0.015f && std::fabs(pos2D[1] - 0.5f) < 0.015f);
        if (g_hud->cfg.showCustomArrow && centerTex && tex == centerTex && atCenter) {
            g_hud->OnCapturePlayerArrowAngle(angleRad);
            return; // Suppress blurry vanilla triangle cleanly!
        }
        if (g_hud->Is3DMinimapActive() || g_hud->IsPhotoModeOpen()) {
            return; // Hide all 2D radar blips while 3D Minimap or Photo Mode is active!
        }
        // Capture exact 2D radar waypoint screen pixel directly from the live radar D3D9 viewport!
        if (wpTex && tex == wpTex) {
            D3DVIEWPORT9 vp{};
            if (g_d3dDevice && SUCCEEDED(g_d3dDevice->GetViewport(&vp)) && vp.Width > 50 && vp.Height > 40) {
                float sx = static_cast<float>(vp.X) + pos2D[0] * static_cast<float>(vp.Width);
                float sy = static_cast<float>(vp.Y) + pos2D[1] * static_cast<float>(vp.Height);
                g_hud->OnCaptureWaypointBlipScreenPx(sx, sy);
            }
            return;
        }

        // GTA 6 Hardcore Mode: hide flashing red/blue police blips when wanted!
        if (g_hud->cfg.hardcoreNoCopBlips && g_hud->state.wantedLevel > 0 && !atCenter) {
            uint8_t r = static_cast<uint8_t>((color >> 16) & 0xFF);
            uint8_t g = static_cast<uint8_t>((color >> 8)  & 0xFF);
            uint8_t b = static_cast<uint8_t>(color & 0xFF);
            bool isCopBlue = (b >= 170 && r <= 95 && g <= 150);
            bool isCopRed  = (r >= 170 && b <= 95 && g <= 95);
            uint64_t nowTick = g_hud->renderTick;

            if (isCopBlue) {
                // Record or update flashing cop position and suppress!
                bool updated = false;
                for (int i = 0; i < 32; ++i) {
                    if (g_copBlipFlashes[i].tick > 0 && (nowTick - g_copBlipFlashes[i].tick) <= 60) {
                        float dx = g_copBlipFlashes[i].x - pos2D[0];
                        float dy = g_copBlipFlashes[i].y - pos2D[1];
                        if (dx * dx + dy * dy < 0.055f * 0.055f) {
                            g_copBlipFlashes[i].x    = pos2D[0];
                            g_copBlipFlashes[i].y    = pos2D[1];
                            g_copBlipFlashes[i].tick = nowTick;
                            updated = true;
                            break;
                        }
                    }
                }
                if (!updated) {
                    g_copBlipFlashes[g_copBlipFlashHead] = { pos2D[0], pos2D[1], nowTick };
                    g_copBlipFlashHead = (g_copBlipFlashHead + 1) & 31;
                }
                return;
            }
            if (isCopRed) {
                // Suppress ONLY if this position recently flashed police blue (never hides steady red mission enemies!)
                for (int i = 0; i < 32; ++i) {
                    if (g_copBlipFlashes[i].tick > 0 && (nowTick - g_copBlipFlashes[i].tick) <= 60) {
                        float dx = g_copBlipFlashes[i].x - pos2D[0];
                        float dy = g_copBlipFlashes[i].y - pos2D[1];
                        if (dx * dx + dy * dy < 0.065f * 0.065f) {
                            g_copBlipFlashes[i].x = pos2D[0];
                            g_copBlipFlashes[i].y = pos2D[1];
                            return;
                        }
                    }
                }
            }
        }
    }
    if (g_origDrawRadarSprite) {
        g_origDrawRadarSprite(tex, pos2D, scale, angleRad, color, flag);
    }
}

// =============================================================================
// RADAR ZOOM HOOK (Smoothly zooms out minimap during Z-key expand!)
// =============================================================================
void __cdecl hkSetRadarZoom(float zoom, uint32_t flag) {
    if (g_hud && g_hud->cfg.enabled) {
        bool isPause = (g_pIsPauseMap && *g_pIsPauseMap != 0);
        if (!isPause) {
            if (g_hud->radarExpandEase > 0.001f) {
                zoom *= (1.0f + 0.72f * g_hud->radarExpandEase);
            }
            if (zoom > 20.0f && zoom < 1200.0f) {
                g_hud->liveRadarZoom = zoom;
            }
        }
    }
    if (g_origSetRadarZoom) {
        g_origSetRadarZoom(zoom, flag);
    }
}

void __cdecl hkHelpPrintString(float x, float y, const uint16_t* text, int a, int b) {
    if (g_hud && g_hud->cfg.enabled && text) {
        // Always intercept vanilla food purchase prompts ("Press [E] to buy a Bleeder for $1.") for our GTA 6 Food Menu!
        if (g_hud->TryInterceptFoodTooltip(text)) {
            return;
        }
        if (g_hud->cfg.showCustomTooltips && g_hud->OnCaptureHelpTooltip(text)) {
            return; // Suppress vanilla black box & text cleanly while CHelpMessage timers/audio keep running!
        }
    }
    if (g_origHelpPrintString) {
        g_origHelpPrintString(x, y, text, a, b);
    }
}

// Permanently keep vanilla HUD_WEAPON_ICON, HUD_AMMO, HUD_WANTED_*, HUD_CASH off-screen & 0x0 size
// even when GTA IV's weapon-switch / wanted / cash flash code resets their alpha back to 255!
// Does NOT touch +0x5C so weapon-switch audio clicks continue working normally.
void HideHudCompSlotSEH(const int32_t* pIdx) {
    if (!pIdx || !g_pHudComponents) return;
    __try {
        int32_t idx = *pIdx;
        if (idx >= 0 && idx < 256 && g_pHudComponents[idx]) {
            uint8_t* comp = g_pHudComponents[idx];
            float* rect = reinterpret_cast<float*>(comp + 0x18);
            rect[0] = 5.0f; // posX off-screen
            rect[1] = 5.0f; // posY off-screen
            rect[2] = 0.0f; // sizeW = 0
            rect[3] = 0.0f; // sizeH = 0
            comp[0x58] = 0; // alpha = 0
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
}

void SuppressVanillaTopRightHud() {
    if (!g_hud || !g_hud->cfg.enabled) return;
    if (g_hud->cfg.showWeaponTopRight) {
        HideHudCompSlotSEH(g_pWeaponIconIdx);
        HideHudCompSlotSEH(g_pAmmoIdx);
        HideHudCompSlotSEH(g_pCashIdx);
    }
    if (g_hud->cfg.showWantedStars) {
        HideHudCompSlotSEH(g_pWantedFrontIdx);
        HideHudCompSlotSEH(g_pWantedBackIdx);
    }
}

// =============================================================================
// UNIFIED CHudComponent::Draw TEXT HANDLER (Exact Component Index Routing!)
//   Routes HUD_BIG_MESSAGE_TITLE (Mission Title), HUD_SUBITILES, & "LOADING..."
//   across BOTH PrintString (0x008FF47D) AND PrintStringFromBottomUp (0x008FF4A2)!
//   Also blocks native HUD_AMMO / HUD_CASH / HUD_WANTED_* / HUD_VEHICLE_NAME text!
// =============================================================================
void __cdecl HandleHudCompText(int compIdx, int isBottomUp, float x, float y, const uint16_t* text, int a, int b) {
    if (g_hud && g_hud->cfg.enabled && text) {
        // 0) Permanently block native ammo/cash/wanted/vehicle-name text replaced by our custom HUD
        if (g_hud->cfg.showWeaponTopRight) {
            if (g_pAmmoIdx && *g_pAmmoIdx >= 0 && compIdx == *g_pAmmoIdx) return;
            if (g_pCashIdx && *g_pCashIdx >= 0 && compIdx == *g_pCashIdx) return;
        }
        if (g_hud->cfg.showWantedStars) {
            if (g_pWantedFrontIdx && *g_pWantedFrontIdx >= 0 && compIdx == *g_pWantedFrontIdx) return;
            if (g_pWantedBackIdx  && *g_pWantedBackIdx  >= 0 && compIdx == *g_pWantedBackIdx)  return;
        }
        if (g_hud->cfg.showRadarOverlay) {
            if (g_pVehNameIdx && *g_pVehNameIdx >= 0 && compIdx == *g_pVehNameIdx) return;
        }

        // 1) "LOADING..." indicator -> Big bottom-right Bebas Neue!
        if (y > 0.70f && g_hud->TryCaptureLoadingText(text)) {
            return;
        }

        int bigTitleIdx = g_pBigMsgTitleIdx ? *g_pBigMsgTitleIdx : -1;
        int subtitleIdx = g_pSubtitlesIdx   ? *g_pSubtitlesIdx   : -1;

        // 2) HUD_BIG_MESSAGE_TITLE -> Cinematic Centered Bebas Neue Mission Title card + details!
        if ((bigTitleIdx >= 0 && compIdx == bigTitleIdx) || (y > 0.72f && x > 0.70f && isBottomUp)) {
            if (g_hud->cfg.showCustomMission && g_hud->OnCaptureMissionTitle(text)) {
                return;
            }
        }
        // 3) HUD_SUBITILES -> Smaller Coolvetica subtitles preserving all GTA IV character colors!
        else if ((subtitleIdx >= 0 && compIdx == subtitleIdx) || (isBottomUp && y > 0.72f && x >= 0.30f && x <= 0.62f)) {
            if (g_hud->cfg.showCustomSubtitles && g_hud->OnCaptureSubtitle(text)) {
                return;
            }
        }
    }
    if (isBottomUp) {
        if (g_origHudPrintBottomUp) g_origHudPrintBottomUp(x, y, text, a, b);
    } else {
        if (g_origHudPrintTopDown)  g_origHudPrintTopDown(x, y, text, a, b);
    }
}

__declspec(naked) void hkHudCompPrintTopDown() {
    __asm {
        push dword ptr [esp + 20]
        push dword ptr [esp + 20]
        push dword ptr [esp + 20]
        push dword ptr [esp + 20]
        push dword ptr [esp + 20]
        push 0
        push esi
        call HandleHudCompText
        add esp, 28
        ret
    }
}

__declspec(naked) void hkHudCompPrintBottomUp() {
    __asm {
        push dword ptr [esp + 20]
        push dword ptr [esp + 20]
        push dword ptr [esp + 20]
        push dword ptr [esp + 20]
        push dword ptr [esp + 20]
        push 1
        push esi
        call HandleHudCompText
        add esp, 28
        ret
    }
}

void __cdecl OnScrThreadTick() {
    if (g_hud && g_hud->cfg.enabled && g_hud->state.visible && g_pSmCurrentThread && *g_pSmCurrentThread) {
        uint64_t tick = g_hud->renderTick;
        if (tick > 0 && tick != g_lastScriptTick) {
            g_lastScriptTick = tick;
            g_hud->ProcessMainThreadTasksSEH();
            if (!g_loggedGasBlips && g_hud->gasBlipsCreated) {
                g_loggedGasBlips = true;
                Log("Created 12 static native Liberty City Gas Station blips (Minimap + Pause Map)!");
            }
        }
    }
}

__declspec(naked) void hkScrThreadStart() {
    __asm {
        pushfd
        pushad
        call OnScrThreadTick
        popad
        popfd
        jmp dword ptr [g_origScrThreadStart]
    }
}

void __cdecl hkRadioHudDraw() {
    bool suppressVanilla = false;
    if (g_hud && g_hud->cfg.enabled) {
        bool isVis = (g_fnRadioHudIsVisible && g_fnRadioHudIsVisible()) ||
                     (g_pRadioHudState && *g_pRadioHudState != 0);
        if (isVis) {
            int32_t hIdx = g_pRadioHudHoverIdx ? *g_pRadioHudHoverIdx : -1;
            g_hud->OnRadioSwitcherVisible(hIdx); // Live hovered station index on every scroll notch!
        }
        if (g_hud->cfg.showCustomRadioHud) {
            suppressVanilla = true;
        }
    }
    if (!suppressVanilla && g_origRadioHudDraw) {
        g_origRadioHudDraw();
    }
}

void __cdecl hkRadioHudDrawLogos() {
    bool suppressVanilla = false;
    if (g_hud && g_hud->cfg.enabled) {
        // CRadioHud::DrawLogos runs during ALL active scroll states (m_nState != 0),
        // even before IsVisible() (m_nState > 2) turns true!
        bool active = (g_pRadioHudState && *g_pRadioHudState != 0) ||
                      (g_fnRadioHudIsVisible && g_fnRadioHudIsVisible());
        if (active) {
            int32_t hIdx = g_pRadioHudHoverIdx ? *g_pRadioHudHoverIdx : -1;
            g_hud->OnRadioSwitcherVisible(hIdx);
        }
        if (g_hud->cfg.showCustomRadioHud) {
            suppressVanilla = true;
        }
    }
    if (!suppressVanilla && g_origRadioHudDrawLogos) {
        g_origRadioHudDrawLogos();
    }
}

uint8_t __fastcall hkPickupUpdate(void* pickup, void* /*edx*/, void* playerPed, uint32_t arg2) {
    if (!g_origPickupUpdate) return 0;
    if (!g_hud || !g_hud->cfg.enabled || !g_pPickupsArray || !pickup) {
        return g_origPickupUpdate(pickup, playerPed, arg2);
    }

    uintptr_t pAddr = reinterpret_cast<uintptr_t>(pickup);
    uintptr_t bAddr = reinterpret_cast<uintptr_t>(g_pPickupsArray);
    if (pAddr < bAddr || (pAddr - bAddr) >= 1500u * 0x50u) {
        return g_origPickupUpdate(pickup, playerPed, arg2);
    }
    int32_t idx = static_cast<int32_t>((pAddr - bAddr) / 0x50u);

    bool isTargetPickup = false;
    bool hasObj         = false;
    float px = 0.0f, py = 0.0f, pz = 0.0f;
    __try {
        const uint8_t* pb = reinterpret_cast<const uint8_t*>(pickup);
        if (pb[0x44] != 0) {
            hasObj = (*reinterpret_cast<void* const*>(pb + 0x04) != nullptr);
            int16_t modelIdx = *reinterpret_cast<const int16_t*>(pb + 0x40);
            bool isCash = (g_pMoneyModelIdx1 && modelIdx == *g_pMoneyModelIdx1) ||
                          (g_pMoneyModelIdx2 && modelIdx == *g_pMoneyModelIdx2);
            int32_t wid = (!isCash && g_fnGetWepTypeFromModelIdx) ? g_fnGetWepTypeFromModelIdx(modelIdx) : -1;
            isTargetPickup = isCash || (wid >= 1 && wid <= 46);
            if (isTargetPickup) {
                px = *reinterpret_cast<const float*>(pb + 0x18);
                py = *reinterpret_cast<const float*>(pb + 0x1C);
                pz = *reinterpret_cast<const float*>(pb + 0x20);
            }
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        isTargetPickup = false;
    }

    if (!isTargetPickup || !hasObj) {
        return g_origPickupUpdate(pickup, playerPed, arg2);
    }

    // If player explicitly tapped [E] on this pickup, collect it immediately (even up to 3.6m away)!
    if (g_hud->IsPickupApproved(idx)) {
        float* posPtr = reinterpret_cast<float*>(reinterpret_cast<uint8_t*>(pickup) + 0x18);
        float origX = px, origY = py, origZ = pz;
        __try {
            posPtr[0] = g_hud->state.pos.x;
            posPtr[1] = g_hud->state.pos.y;
            posPtr[2] = g_hud->state.pos.z;
        } __except (EXCEPTION_EXECUTE_HANDLER) {}

        uint8_t collected = g_origPickupUpdate(pickup, playerPed, arg2);
        if (collected) {
            g_hud->ClearApprovedPickup();
        } else {
            __try {
                posPtr[0] = origX;
                posPtr[1] = origY;
                posPtr[2] = origZ;
            } __except (EXCEPTION_EXECUTE_HANDLER) {}
        }
        return collected;
    }

    // Block automatic walk-over collection when on foot near a dropped weapon or cash stack!
    if (!g_hud->state.inVehicle) {
        float dx = px - g_hud->state.pos.x;
        float dy = py - g_hud->state.pos.y;
        float dz = std::fabs(pz - g_hud->state.pos.z);
        if (dx * dx + dy * dy < 2.3f * 2.3f && dz < 2.2f) {
            return 0;
        }
    }
    return g_origPickupUpdate(pickup, playerPed, arg2);
}

void __cdecl hkDrawGpsPolyline(int32_t numNodes, const void* pNodes, uint32_t color,
                               float a4, float a5, uint32_t a6, float a7, float a8) {
    if (!g_origDrawGpsPolyline) return;
    bool isPause = (g_pIsPauseMap && *g_pIsPauseMap != 0);
    if (!isPause && g_hud && g_hud->cfg.enabled && (g_hud->Is3DMinimapActive() || g_hud->IsPhotoModeOpen())) {
        return; // Hide 2D GPS polyline when 3D minimap or Photo Mode is active
    }
    if (g_hud && g_hud->cfg.enabled) {
        D3DCOLOR acc = g_hud->GetMinimapAccentColor();
        uint8_t cr = static_cast<uint8_t>((acc >> 16) & 0xFF);
        uint8_t cg = static_cast<uint8_t>((acc >> 8)  & 0xFF);
        uint8_t cb = static_cast<uint8_t>(acc & 0xFF);
        if (!isPause && g_origGpsWidthScale > 0.0f) {
            // Single clean, borderless wide themed GPS route strip (no stacked halo/outline borders!)
            g_gpsWidthScaleLive = g_origGpsWidthScale * 1.48f;
            g_gpsMinWidthLive   = g_origGpsMinWidth * 1.45f;
            g_origDrawGpsPolyline(numNodes, pNodes, UI::RGBA(cr, cg, cb, 255), a4, a5, a6, a7, a8);
            return;
        }
        // Pause map: single clean theme-colored pass
        g_origDrawGpsPolyline(numNodes, pNodes, acc, a4, a5, a6, a7, a8);
        return;
    }
    g_origDrawGpsPolyline(numNodes, pNodes, color, a4, a5, a6, a7, a8);
}

void PatchCallRel32(uint8_t* callInstr, void* targetFn) {
    int32_t rel = static_cast<int32_t>(reinterpret_cast<uintptr_t>(targetFn) - (reinterpret_cast<uintptr_t>(callInstr) + 5));
    WriteMemoryPatch(callInstr + 1, reinterpret_cast<const uint8_t*>(&rel), 4);
}

void InstallRadarAndGpsPatches() {
    uintptr_t textSize = 0;
    uintptr_t textStart = GTA4::NativeTable::GetTextRange(textSize);
    if (!textStart || !textSize) return;
    uint8_t* p = reinterpret_cast<uint8_t*>(textStart);
    auto base = reinterpret_cast<uintptr_t>(GetModuleHandleA(nullptr));

    // 1) Patch CRadar::DrawRadarMask circle -> rounded rectangle
    static const uint8_t maskPat[] = {
        0x66, 0x0F, 0x6E, 0xC6, 0x0F, 0x5B, 0xC0,
        0xF3, 0x0F, 0x59, 0xC1, 0xF3, 0x0F, 0x59, 0xC2,
        0xF3, 0x0F, 0x11, 0x44, 0x24, 0x10, 0xE8
    };
    uint8_t* maskFuncStart = nullptr;
    for (uintptr_t i = 0; i + 128 < textSize; ++i) {
        if (std::memcmp(p + i, maskPat, sizeof(maskPat)) == 0) {
            uint8_t* callCos1 = p + i + 21;
            uint8_t* callCos2 = callCos1 + 50;
            uint8_t* callSin  = callCos1 + 77;
            if (*callCos1 == 0xE8 && *callCos2 == 0xE8 && *callSin == 0xE8) {
                PatchCallRel32(callCos1, reinterpret_cast<void*>(&hkRoundedCos));
                PatchCallRel32(callCos2, reinterpret_cast<void*>(&hkRoundedCos));
                PatchCallRel32(callSin,  reinterpret_cast<void*>(&hkRoundedSin));
                for (int back = 0x80; back < 0x120; ++back) {
                    if (callCos1[-back] == 0x83 && callCos1[-back + 1] == 0xEC && callCos1[-back + 2] == 0x74) {
                        maskFuncStart = callCos1 - back;
                        break;
                    }
                }
                Log("Patched CRadar::DrawRadarMask to rounded rectangle");
            }
            break;
        }
    }

    if (maskFuncStart) {
        g_origDrawRadarMask = reinterpret_cast<DrawRadarMaskFn>(maskFuncStart);
        // Extract RAGE's native grcState::SetState from DrawRadarMask+0x24 (6A 01 E8 <rel32>)
        if (maskFuncStart[0x22] == 0x6A && maskFuncStart[0x23] == 0x01 && maskFuncStart[0x24] == 0xE8) {
            int32_t rel = *reinterpret_cast<const int32_t*>(maskFuncStart + 0x25);
            g_fnGrcSetState = reinterpret_cast<GrcSetStateFn>(maskFuncStart + 0x29 + rel);
            Log("Resolved RAGE grcState::SetState at 0x%08X",
                static_cast<uint32_t>(reinterpret_cast<uintptr_t>(g_fnGrcSetState)));
        }
        int hookedCallers = 0;
        for (uintptr_t i = 0; i + 8 < textSize && hookedCallers < 2; ++i) {
            if (p[i] == 0xE8) {
                int32_t rel = *reinterpret_cast<const int32_t*>(p + i + 1);
                uintptr_t tgt = reinterpret_cast<uintptr_t>(p + i) + 5 + rel;
                if (tgt == reinterpret_cast<uintptr_t>(maskFuncStart)) {
                    PatchCallRel32(p + i, reinterpret_cast<void*>(&hkDrawRadarMaskCapture));
                    ++hookedCallers;
                }
            }
        }
    }

    // 2) Disable vanilla circular radar health/armor rings
    for (uintptr_t i = 0; i + 32 < textSize; ++i) {
        if (p[i] == 0x83 && p[i + 1] == 0xEC && p[i + 2] == 0x10 &&
            p[i + 3] == 0x53 && p[i + 4] == 0x6A && p[i + 5] == 0x00 &&
            p[i + 6] == 0xE8 && p[i + 11] == 0xA1 &&
            p[i + 16] == 0x33 && p[i + 17] == 0xC9 && p[i + 18] == 0x85 && p[i + 19] == 0xC0 &&
            p[i + 20] == 0x0F && p[i + 21] == 0x48 && p[i + 22] == 0xC8 &&
            p[i + 23] == 0x51 && p[i + 24] == 0x6A && p[i + 25] == 0x01 && p[i + 26] == 0xE8) {
            uint8_t retOp = 0xC3;
            WriteMemoryPatch(p + i, &retOp, 1);
            Log("Disabled vanilla circular radar health/armor rings");
            break;
        }
    }

    // 3) Replace CRadar::DrawRadarRingBack with our Day/Night Rounded-Rect Backdrop & disable circular RingFront!
    //    Verified 1.2.0.43 VA=0x009029B0 (RingBack) and VA=0x00902AB0 (RingFront)
    uint8_t* ringBackFn = nullptr;
    for (uintptr_t i = 0; i + 40 < textSize; ++i) {
        if (p[i] == 0x83 && p[i + 1] == 0xEC && p[i + 2] == 0x2C &&
            p[i + 3] == 0xA1 &&
            p[i + 8] == 0x33 && p[i + 9] == 0xC4 &&
            p[i + 10] == 0x89 && p[i + 11] == 0x44 && p[i + 12] == 0x24 && p[i + 13] == 0x28 &&
            p[i + 14] == 0x83 && p[i + 15] == 0x3D && p[i + 20] == 0x00 &&
            p[i + 21] == 0x0F && p[i + 22] == 0x84 && p[i + 23] == 0xC8 && p[i + 24] == 0x00 &&
            p[i + 27] == 0xC7 && p[i + 28] == 0x04 && p[i + 29] == 0x24 &&
            p[i + 30] == 0x8F && p[i + 31] == 0xC2 && p[i + 32] == 0xF5 && p[i + 33] == 0x3C) {
            ringBackFn = p + i;
            uint8_t retOp = 0xC3;
            WriteMemoryPatch(p + i, &retOp, 1);
            Log("Disabled CRadar::DrawRadarRingBack (removed thick black minimap border!)");
            break;
        }
    }
    if (ringBackFn) {
        uintptr_t targetAddr = reinterpret_cast<uintptr_t>(ringBackFn);
        uintptr_t hookAddr   = reinterpret_cast<uintptr_t>(&hkDrawRadarBackdrop);
        for (uintptr_t i = 0; i + 8 < textSize; ++i) {
            if (p[i] == 0x68 && p[i + 5] == 0x8B && p[i + 6] == 0xC8 && p[i + 7] == 0xE8 &&
                *reinterpret_cast<const uintptr_t*>(p + i + 1) == targetAddr) {
                WriteMemoryPatch(p + i + 1, reinterpret_cast<const uint8_t*>(&hookAddr), 4);
                Log("Hooked Radar RingBack push at 0x%08X -> Day/Night Rounded-Rect Backdrop!",
                    static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p + i)));
                break;
            }
        }
    }
    // Disable circular DrawRadarRingFront (0x00902AB0) so no faint circle overlays our rounded-rect minimap!
    for (uintptr_t i = 0; i + 26 < textSize; ++i) {
        if (p[i] == 0x83 && p[i + 1] == 0xEC && p[i + 2] == 0x2C &&
            p[i + 3] == 0xA1 &&
            p[i + 8] == 0x33 && p[i + 9] == 0xC4 &&
            p[i + 10] == 0x89 && p[i + 11] == 0x44 && p[i + 12] == 0x24 && p[i + 13] == 0x28 &&
            p[i + 14] == 0xC7 && p[i + 15] == 0x04 && p[i + 16] == 0x24 &&
            p[i + 17] == 0x8F && p[i + 18] == 0xC2 && p[i + 19] == 0xF5 && p[i + 20] == 0x3C) {
            uint8_t retOp = 0xC3;
            WriteMemoryPatch(p + i, &retOp, 1);
            Log("Disabled CRadar::DrawRadarRingFront (0x%08X)", static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p + i)));
            break;
        }
    }

    // 4) Resolve HUD_RADAR, CHudComponents, HUD_BIG_MESSAGE_TITLE, HUD_SUBITILES, & radar sprite globals (1.2.0.43 RVAs)
    g_hud->pHudRadarPosSize = reinterpret_cast<float*>(base + 0x00D8EA0C);
    g_pHudComponents        = reinterpret_cast<uint8_t**>(base + 0x00D8E7F8);
    g_pBigMsgTitleIdx       = reinterpret_cast<const int32_t*>(base + 0x00D8E944);
    g_pSubtitlesIdx         = reinterpret_cast<const int32_t*>(base + 0x00D8E9EC);
    g_pRadarCompIdx         = reinterpret_cast<const int32_t*>(base + 0x00D8EA08);
    g_pWantedFrontIdx       = reinterpret_cast<const int32_t*>(base + 0x00D8ECA8);
    g_pWantedBackIdx        = reinterpret_cast<const int32_t*>(base + 0x00D8ECC4);
    g_pCashIdx              = reinterpret_cast<const int32_t*>(base + 0x00D8ECE0);
    g_pAmmoIdx              = reinterpret_cast<const int32_t*>(base + 0x00D8ED18);
    g_pWeaponIconIdx        = reinterpret_cast<const int32_t*>(base + 0x00D8ED34);
    g_pVehNameIdx           = reinterpret_cast<const int32_t*>(base + 0x00D8ED88);
    g_pRadarSprites         = reinterpret_cast<void**>(base + 0x00D8F4F0);
    g_pCenterSpriteIdx      = reinterpret_cast<const int32_t*>(base + 0x00C34490);
    g_pIsPauseMap           = reinterpret_cast<const uint8_t*>(base + 0x00D609F6);

    // 4b) FIX MINIMAP TILT / SHEAR: Patch CRadarViewport::Update (0x005D49F6) hardcoded 1.0f aspect -> &g_liveRadarAspect!
    //     Pattern: 80 3D <isPauseMap> 00 F3 0F 10 05 <1.0f> 56 57 8B F9 74 20
    for (uintptr_t i = 0; i + 22 < textSize; ++i) {
        if (p[i] == 0x80 && p[i + 1] == 0x3D && p[i + 6] == 0x00 &&
            p[i + 7] == 0xF3 && p[i + 8] == 0x0F && p[i + 9] == 0x10 && p[i + 10] == 0x05 &&
            p[i + 15] == 0x56 && p[i + 16] == 0x57 && p[i + 17] == 0x8B && p[i + 18] == 0xF9 &&
            p[i + 19] == 0x74 && p[i + 20] == 0x20) {
            g_pIsPauseMap = *reinterpret_cast<const uint8_t* const*>(p + i + 2);
            uintptr_t aspectPtr = reinterpret_cast<uintptr_t>(&g_liveRadarAspect);
            WriteMemoryPatch(p + i + 11, reinterpret_cast<const uint8_t*>(&aspectPtr), 4);
            Log("Fixed minimap tilt/shear: patched CRadarViewport aspect at 0x%08X -> live vpW/vpH!",
                static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p + i + 7)));
            break;
        }
    }

    // 4c) Hook RadarTileCmd vtable[1] (0x008DD170 via 0x008DB053) for true-color alpha blend & Day/Night map tint!
    //     Pattern: C7 02 <vtable> C7 42 74 FF FF FF FF F3 0F 10 41 04 F3 0F 10 49 08 8B 01 89 42 10
    for (uintptr_t i = 0; i + 28 < textSize; ++i) {
        if (p[i] == 0xC7 && p[i + 1] == 0x02 &&
            p[i + 6] == 0xC7 && p[i + 7] == 0x42 && p[i + 8] == 0x74 &&
            p[i + 9] == 0xFF && p[i + 10] == 0xFF && p[i + 11] == 0xFF && p[i + 12] == 0xFF &&
            p[i + 13] == 0xF3 && p[i + 14] == 0x0F && p[i + 15] == 0x10 && p[i + 16] == 0x41 && p[i + 17] == 0x04 &&
            p[i + 18] == 0xF3 && p[i + 19] == 0x0F && p[i + 20] == 0x10 && p[i + 21] == 0x49 && p[i + 22] == 0x08) {
            void** vt = *reinterpret_cast<void***>(p + i + 2);
            if (vt) {
                DWORD oldProt = 0;
                if (VirtualProtect(&vt[1], sizeof(void*), PAGE_EXECUTE_READWRITE, &oldProt)) {
                    g_origRadarTileExec = reinterpret_cast<RadarTileExecFn>(vt[1]);
                    vt[1] = reinterpret_cast<void*>(&hkDrawRadarTileExec);
                    DWORD tmp = 0;
                    VirtualProtect(&vt[1], sizeof(void*), oldProt, &tmp);
                    g_radarTileVtable = vt;
                    g_radarTileHooked = true;
                    Log("Hooked RadarTileCmd::Execute vtable[1] (0x%08X -> true-color alpha blend & Day/Night tint!)",
                        static_cast<uint32_t>(reinterpret_cast<uintptr_t>(g_origRadarTileExec)));
                }
            }
            break;
        }
    }

    // 4d) Hook CRadar::DrawBlips gameplay sprite draw (0x00904489) to replace blurry vanilla player arrow!
    //     Pattern: 8D 42 10 F3 0F 11 44 24 04 F3 0F 10 44 24 28 F3 0F 11 04 24 50 E8
    static const uint8_t blipDrawPat[] = {
        0x8D, 0x42, 0x10,
        0xF3, 0x0F, 0x11, 0x44, 0x24, 0x04,
        0xF3, 0x0F, 0x10, 0x44, 0x24, 0x28,
        0xF3, 0x0F, 0x11, 0x04, 0x24,
        0x50, 0xE8
    };
    for (uintptr_t i = 0; i + sizeof(blipDrawPat) + 4 < textSize; ++i) {
        if (std::memcmp(p + i, blipDrawPat, sizeof(blipDrawPat)) == 0) {
            uint8_t* callSite = p + i + 21;
            int32_t rel = *reinterpret_cast<const int32_t*>(callSite + 1);
            g_origDrawRadarSprite = reinterpret_cast<DrawRadarSpriteFn>(callSite + 5 + rel);
            PatchCallRel32(callSite, reinterpret_cast<void*>(&hkDrawRadarBlipSprite));
            Log("Hooked CRadar::DrawBlips sprite draw at 0x%08X (clean modern player arrow active!)",
                static_cast<uint32_t>(reinterpret_cast<uintptr_t>(callSite)));
            break;
        }
    }

    // 4e) Hook CRadar::SetZoom call (0x005A2B76) so Z-key expand smoothly zooms out Liberty City view!
    //     Pattern: F3 0F 10 05 <zoomVar> 6A 00 51 F3 0F 11 04 24 E8
    for (uintptr_t i = 0; i + 24 < textSize; ++i) {
        if (p[i] == 0xF3 && p[i + 1] == 0x0F && p[i + 2] == 0x10 && p[i + 3] == 0x05 &&
            p[i + 8] == 0x6A && p[i + 9] == 0x00 && p[i + 10] == 0x51 &&
            p[i + 11] == 0xF3 && p[i + 12] == 0x0F && p[i + 13] == 0x11 && p[i + 14] == 0x04 && p[i + 15] == 0x24 &&
            p[i + 16] == 0xE8) {
            uint8_t* callSite = p + i + 16;
            int32_t rel = *reinterpret_cast<const int32_t*>(callSite + 1);
            g_origSetRadarZoom = reinterpret_cast<SetRadarZoomFn>(callSite + 5 + rel);
            PatchCallRel32(callSite, reinterpret_cast<void*>(&hkSetRadarZoom));
            Log("Hooked CRadar::SetZoom at 0x%08X (smooth Z-key minimap zoom expand active!)",
                static_cast<uint32_t>(reinterpret_cast<uintptr_t>(callSite)));
            break;
        }
    }

    // 5) Resolve live CGpsSlot[2] global array (for real GTA IV turn-by-turn GPS navigation!)
    //    Verified 1.2.0.43 CGps::Update loop at 0x00937150:
    //    8B C6 69 C0 B0 0D 00 00 8B 88 <slot0+0xD64> ... 8D 88 <g_GpsSlots> E8 15 00 00 00 46 83 FE 02
    uintptr_t gpsSlotsAddr = base + 0x00DA32C0; // fallback for 1.2.0.43
    for (uintptr_t i = 0; i + 64 < textSize; ++i) {
        if (p[i] == 0x8B && p[i + 1] == 0xC6 &&
            p[i + 2] == 0x69 && p[i + 3] == 0xC0 &&
            p[i + 4] == 0xB0 && p[i + 5] == 0x0D && p[i + 6] == 0x00 && p[i + 7] == 0x00 &&
            p[i + 8] == 0x8B && p[i + 9] == 0x88) {
            // Find `8D 88 <addr32> E8 15 00 00 00` within next 60 bytes
            for (uintptr_t j = i + 14; j + 12 < i + 64 && j + 12 < textSize; ++j) {
                if (p[j] == 0x8D && p[j + 1] == 0x88 &&
                    p[j + 6] == 0xE8 && p[j + 7] == 0x15 && p[j + 8] == 0x00 && p[j + 9] == 0x00 && p[j + 10] == 0x00) {
                    gpsSlotsAddr = *reinterpret_cast<const uintptr_t*>(p + j + 2);
                    break;
                }
            }
            break;
        }
    }
    g_hud->pGpsSlots = reinterpret_cast<const GTA4GpsSlot*>(gpsSlotsAddr);
    Log("Resolved live GTA IV CGpsSlot[2] at 0x%08X (stride=0x%X)",
        static_cast<uint32_t>(gpsSlotsAddr), static_cast<uint32_t>(sizeof(GTA4GpsSlot)));

    // 6) Unlock Free Mouse Camera (Disable automatic camera snap-back on foot & in vehicles!)
    if (g_hud->cfg.disableCamAutoCenter) {
        int camPatched = 0;

        // 6a) CCamFollowPed auto-center: F3 0F 5E C8 [F3 0F 11 4C 24 ? 85 DB 74] -> xorps xmm1, xmm1; nop
        for (uintptr_t i = 4; i + 12 < textSize; ++i) {
            if (p[i - 4] == 0xF3 && p[i - 3] == 0x0F && p[i - 2] == 0x5E && p[i - 1] == 0xC8 &&
                p[i] == 0xF3 && p[i + 1] == 0x0F && p[i + 2] == 0x11 && p[i + 3] == 0x4C &&
                p[i + 4] == 0x24 && p[i + 6] == 0x85 && p[i + 7] == 0xDB && p[i + 8] == 0x74) {
                static const uint8_t kZeroXmm1[4] = { 0x0F, 0x57, 0xC9, 0x90 };
                if (WriteMemoryPatch(p + i - 4, kZeroXmm1, 4)) ++camPatched;
                break;
            }
        }

        if (!g_hud->cfg.vehCamAutoCenter) {
            // 6b) CCamFollowVehicle horizontal (X-axis) auto-center: F3 0F 5E C1 F3 0F 11 44 24 ? 0F 84 -> xorps xmm0, xmm0; nop
            for (uintptr_t i = 0; i + 16 < textSize; ++i) {
                if (p[i] == 0xF3 && p[i + 1] == 0x0F && p[i + 2] == 0x5E && p[i + 3] == 0xC1 &&
                    p[i + 4] == 0xF3 && p[i + 5] == 0x0F && p[i + 6] == 0x11 && p[i + 7] == 0x44 &&
                    p[i + 8] == 0x24 && p[i + 10] == 0x0F && p[i + 11] == 0x84) {
                    static const uint8_t kZeroXmm0[4] = { 0x0F, 0x57, 0xC0, 0x90 };
                    if (WriteMemoryPatch(p + i, kZeroXmm0, 4)) ++camPatched;
                    break;
                }
            }

            // 6c) CCamFollowVehicle vertical (Y-axis) auto-center: F3 0F 5E C8 F3 0F 10 04 85 -> xorps xmm1, xmm1; nop
            for (uintptr_t i = 0; i + 16 < textSize; ++i) {
                if (p[i] == 0xF3 && p[i + 1] == 0x0F && p[i + 2] == 0x5E && p[i + 3] == 0xC8 &&
                    p[i + 4] == 0xF3 && p[i + 5] == 0x0F && p[i + 6] == 0x10 && p[i + 7] == 0x04 &&
                    p[i + 8] == 0x85) {
                    static const uint8_t kZeroXmm1[4] = { 0x0F, 0x57, 0xC9, 0x90 };
                    if (WriteMemoryPatch(p + i, kZeroXmm1, 4)) ++camPatched;
                    break;
                }
            }
        }

        Log("Camera auto-center configured (%d axes patched; on-foot free=%d, vehicle auto-follow=%d)",
            camPatched, g_hud->cfg.disableCamAutoCenter ? 1 : 0, g_hud->cfg.vehCamAutoCenter ? 1 : 0);
    }

    // 7) Always hook CHelpMessage::Draw so we can intercept food outlet prompts (and custom tooltips if enabled)
    {
        static const uint8_t helpPat[] = {
            0x6A, 0xFF, 0x6A, 0xFF,
            0x8D, 0x86, 0xB0, 0x04, 0x00, 0x00,
            0x50, 0x83, 0xEC, 0x08,
            0xF3, 0x0F, 0x11, 0x44, 0x24, 0x04,
            0xF3, 0x0F, 0x10, 0x44, 0x24, 0x44,
            0xF3, 0x0F, 0x11, 0x04, 0x24,
            0xE8
        };
        for (uintptr_t i = 0; i + sizeof(helpPat) + 4 < textSize; ++i) {
            if (std::memcmp(p + i, helpPat, sizeof(helpPat)) == 0) {
                uint8_t* callSite = p + i + 31;
                int32_t rel = *reinterpret_cast<const int32_t*>(callSite + 1);
                g_origHelpPrintString = reinterpret_cast<HelpPrintStringFn>(callSite + 5 + rel);
                PatchCallRel32(callSite, reinterpret_cast<void*>(&hkHelpPrintString));
                Log("Hooked CHelpMessage::Draw at 0x%08X (ShowCustomTooltips=%d, FoodMenuIntercept=1)",
                    static_cast<uint32_t>(reinterpret_cast<uintptr_t>(callSite)),
                    g_hud->cfg.showCustomTooltips ? 1 : 0);
                break;
            }
        }
    }

    // 8) Hook BOTH CHudComponent::Draw text paths (0x008FF47D PrintString & 0x008FF4A2 PrintStringFromBottomUp)
    //    Uses exact CHudComponent index (esi) to route HUD_BIG_MESSAGE_TITLE (Mission Title!), HUD_SUBITILES, & Loading!
    //    Verified unique pattern at 0x008FF45A: 80 78 3A 00 5B 6A FF 6A FF 74 25 83 C0 6C 50 83 EC 08
    static const uint8_t hudTxtPat[] = {
        0x80, 0x78, 0x3A, 0x00,
        0x5B, 0x6A, 0xFF, 0x6A, 0xFF,
        0x74, 0x25,
        0x83, 0xC0, 0x6C, 0x50,
        0x83, 0xEC, 0x08
    };
    bool hookedHudTxt = false;
    for (uintptr_t i = 0; i + 80 < textSize; ++i) {
        if (std::memcmp(p + i, hudTxtPat, sizeof(hudTxtPat)) == 0 &&
            p[i + 35] == 0xE8 && p[i + 72] == 0xE8) {
            uint8_t* callTopDown  = p + i + 35; // 0x008FF47D -> CFont::PrintString (HUD_BIG_MESSAGE_TITLE!)
            uint8_t* callBottomUp = p + i + 72; // 0x008FF4A2 -> CFont::PrintStringFromBottomUp (HUD_SUBITILES!)

            int32_t relTop = *reinterpret_cast<const int32_t*>(callTopDown + 1);
            int32_t relBot = *reinterpret_cast<const int32_t*>(callBottomUp + 1);
            g_origHudPrintTopDown  = reinterpret_cast<HudTextPrintFn>(callTopDown  + 5 + relTop);
            g_origHudPrintBottomUp = reinterpret_cast<HudTextPrintFn>(callBottomUp + 5 + relBot);

            PatchCallRel32(callTopDown,  reinterpret_cast<void*>(&hkHudCompPrintTopDown));
            PatchCallRel32(callBottomUp, reinterpret_cast<void*>(&hkHudCompPrintBottomUp));
            hookedHudTxt = true;
            Log("Hooked CHudComponent::Draw text paths (TopDown=0x%08X BottomUp=0x%08X -> Mission Title + Subtitles + Loading!)",
                static_cast<uint32_t>(reinterpret_cast<uintptr_t>(callTopDown)),
                static_cast<uint32_t>(reinterpret_cast<uintptr_t>(callBottomUp)));
            break;
        }
    }
    if (!hookedHudTxt) {
        Log("WARNING: CHudComponent text pattern not found; custom Mission Title & Subtitles will be inactive.");
    }

    // 9) Hook CRadioHud::Draw (0x0093A1F0, called from 0x005A9D71 on 1.2.0.43)
    //    Prologue at 0x0093A1F0: 83 EC 24 53 55 56 57 E8 <rel32> 84 C0 0F 84 21 02 00 00
    uint8_t* radioDrawFn = nullptr;
    for (uintptr_t i = 0; i + 20 < textSize; ++i) {
        if (p[i] == 0x83 && p[i + 1] == 0xEC && p[i + 2] == 0x24 &&
            p[i + 3] == 0x53 && p[i + 4] == 0x55 && p[i + 5] == 0x56 && p[i + 6] == 0x57 &&
            p[i + 7] == 0xE8 && p[i + 12] == 0x84 && p[i + 13] == 0xC0 &&
            p[i + 14] == 0x0F && p[i + 15] == 0x84 && p[i + 16] == 0x21 && p[i + 17] == 0x02 &&
            p[i + 18] == 0x00 && p[i + 19] == 0x00) {
            radioDrawFn = p + i;
            int32_t relVis = *reinterpret_cast<const int32_t*>(p + i + 8);
            g_fnRadioHudIsVisible = reinterpret_cast<RadioHudIsVisibleFn>(p + i + 12 + relVis);
            g_origRadioHudDraw    = reinterpret_cast<RadioHudDrawFn>(radioDrawFn);
            break;
        }
    }
    if (radioDrawFn) {
        int hookedRadioCallers = 0;
        for (uintptr_t i = 0; i + 5 < textSize; ++i) {
            if (p[i] == 0xE8) {
                int32_t rel = *reinterpret_cast<const int32_t*>(p + i + 1);
                uintptr_t tgt = reinterpret_cast<uintptr_t>(p + i) + 5 + rel;
                if (tgt == reinterpret_cast<uintptr_t>(radioDrawFn)) {
                    PatchCallRel32(p + i, reinterpret_cast<void*>(&hkRadioHudDraw));
                    ++hookedRadioCallers;
                }
            }
        }
        // Also hook CRadioHud::DrawLogos (0x0093A430 = radioDrawFn + 0x240, prologue: 83 EC 24 56 57 E8)
        uint8_t* radioLogosFn = nullptr;
        for (uintptr_t off = 0x200; off < 0x2A0; ++off) {
            uint8_t* cand = radioDrawFn + off;
            if (cand[0] == 0x83 && cand[1] == 0xEC && cand[2] == 0x24 &&
                cand[3] == 0x56 && cand[4] == 0x57 && cand[5] == 0xE8 &&
                cand[10] == 0xFF && cand[11] == 0x35) {
                radioLogosFn = cand;
                g_origRadioHudDrawLogos = reinterpret_cast<RadioHudDrawFn>(radioLogosFn);
                g_pRadioHudHoverIdx     = *reinterpret_cast<const int32_t* const*>(cand + 12);
                g_pRadioHudState        = g_pRadioHudHoverIdx ? (g_pRadioHudHoverIdx - 2) : nullptr; // 0x011A4EFC - 8 = 0x011A4EF4
                break;
            }
        }
        int hookedLogosCallers = 0;
        if (radioLogosFn) {
            for (uintptr_t i = 0; i + 5 < textSize; ++i) {
                if (p[i] == 0xE8) {
                    int32_t rel = *reinterpret_cast<const int32_t*>(p + i + 1);
                    uintptr_t tgt = reinterpret_cast<uintptr_t>(p + i) + 5 + rel;
                    if (tgt == reinterpret_cast<uintptr_t>(radioLogosFn)) {
                        PatchCallRel32(p + i, reinterpret_cast<void*>(&hkRadioHudDrawLogos));
                        ++hookedLogosCallers;
                    }
                }
            }
        }
        Log("Hooked CRadioHud::Draw (0x%08X, %d caller(s)) + DrawLogos (0x%08X, %d caller(s); IsVisible=0x%08X) for Custom Radio Switcher!",
            static_cast<uint32_t>(reinterpret_cast<uintptr_t>(radioDrawFn)), hookedRadioCallers,
            static_cast<uint32_t>(reinterpret_cast<uintptr_t>(radioLogosFn)), hookedLogosCallers,
            static_cast<uint32_t>(reinterpret_cast<uintptr_t>(g_fnRadioHudIsVisible)));
    } else {
        Log("WARNING: CRadioHud::Draw pattern not found; custom radio switcher will not suppress vanilla.");
    }

    // 10) Hook scrThread::Run (ASLR-safe discovery via ADD_BLIP_FOR_COORD -> GetActiveThread -> sm_CurrentThread!)
    //     Ensures ADD_BLIP_FOR_COORD, ADD_BLIP_FOR_CAR, REQUEST_MODEL & CREATE_CAR run on the REAL Script Thread!
    if (g_hud && g_hud->natives.addBlipForCoord) {
        const uint8_t* w = reinterpret_cast<const uint8_t*>(g_hud->natives.addBlipForCoord);
        const uint8_t* impl = nullptr;
        for (int k = 30; k < 60; ++k) {
            if (w[k] == 0xE8) {
                int32_t rel = *reinterpret_cast<const int32_t*>(w + k + 1);
                impl = w + k + 5 + rel;
                break;
            }
        }
        if (impl) {
            for (int m = 110; m < 190; ++m) {
                if (impl[m] == 0x6A && impl[m + 1] == 0x00 && impl[m + 2] == 0x6A && impl[m + 3] == 0x00 && impl[m + 4] == 0xE8) {
                    int32_t rel1 = *reinterpret_cast<const int32_t*>(impl + m + 5);
                    const uint8_t* thunk = impl + m + 9 + rel1;
                    const uint8_t* getCur = thunk;
                    if (thunk[0] == 0xE9) {
                        int32_t rel2 = *reinterpret_cast<const int32_t*>(thunk + 1);
                        getCur = thunk + 5 + rel2;
                    }
                    if (getCur[0] == 0xA1) {
                        uint32_t smAddr = *reinterpret_cast<const uint32_t*>(getCur + 1);
                        g_pSmCurrentThread = reinterpret_cast<void**>(static_cast<uintptr_t>(smAddr));
                        // Find: 89 3D <smAddr> 89 44 24 14 E8 <rel32> inside scrThread::Run!
                        for (uintptr_t i = 0; i + 16 < textSize; ++i) {
                            if (p[i] == 0x89 && p[i + 1] == 0x3D &&
                                *reinterpret_cast<const uint32_t*>(p + i + 2) == smAddr &&
                                p[i + 6] == 0x89 && p[i + 7] == 0x44 && p[i + 8] == 0x24 && p[i + 9] == 0x14 &&
                                p[i + 10] == 0xE8) {
                                int32_t origRel = *reinterpret_cast<const int32_t*>(p + i + 11);
                                g_origScrThreadStart = reinterpret_cast<ScrThreadStartFn>(p + i + 15 + origRel);
                                PatchCallRel32(p + i + 10, reinterpret_cast<void*>(&hkScrThreadStart));
                                Log("Hooked scrThread::Run at 0x%08X (sm_CurrentThread=0x%08X) for native blips & car delivery!",
                                    static_cast<uint32_t>(reinterpret_cast<uintptr_t>(p + i + 10)), smAddr);
                                break;
                            }
                        }
                    }
                    break;
                }
            }
        }
    }

    // 11) Hook CPickup::Update inside CPickups::Update (ASLR-safe pattern!)
    //     81 C7 <aPickUps> 80 7F 44 00 74 2F 80 7C 24 13 00 75 28 55 E8 <rel32> 50 8B CF E8 <CPickup::Update>
    bool hookedPickups = false;
    for (uintptr_t i = 0; i + 34 < textSize; ++i) {
        if (p[i] == 0x81 && p[i + 1] == 0xC7 &&
            p[i + 6] == 0x80 && p[i + 7] == 0x7F && p[i + 8] == 0x44 && p[i + 9] == 0x00 &&
            p[i + 10] == 0x74 && p[i + 11] == 0x2F &&
            p[i + 12] == 0x80 && p[i + 13] == 0x7C && p[i + 14] == 0x24 && p[i + 15] == 0x13 && p[i + 16] == 0x00 &&
            p[i + 17] == 0x75 && p[i + 18] == 0x28 && p[i + 19] == 0x55 && p[i + 20] == 0xE8 &&
            p[i + 25] == 0x50 && p[i + 26] == 0x8B && p[i + 27] == 0xCF && p[i + 28] == 0xE8) {
            g_pPickupsArray = *reinterpret_cast<uint8_t* const*>(p + i + 2);
            uint8_t* callSite = p + i + 28;
            int32_t rel = *reinterpret_cast<const int32_t*>(callSite + 1);
            uint8_t* fnPickupUpdate = callSite + 5 + rel;
            g_origPickupUpdate = reinterpret_cast<PickupUpdateFn>(fnPickupUpdate);

            // Resolve MI_MONEY_1, MI_MONEY_2 & GetWeaponTypeFromModelIndex inside CPickup::Update!
            for (uintptr_t off = 0x400; off < 0x900; ++off) {
                uint8_t* m = fnPickupUpdate + off;
                if (m[0] == 0x0F && m[1] == 0xBF && m[2] == 0x4E && m[3] == 0x40 &&
                    m[4] == 0x89 && m[5] == 0x44 && m[6] == 0x24 && m[7] == 0x48 &&
                    m[8] == 0x3B && m[9] == 0x0D && m[14] == 0x0F && m[15] == 0x84 &&
                    m[20] == 0x3B && m[21] == 0x0D && m[26] == 0x0F && m[27] == 0x84) {
                    g_pMoneyModelIdx1 = *reinterpret_cast<const int32_t* const*>(m + 10);
                    g_pMoneyModelIdx2 = *reinterpret_cast<const int32_t* const*>(m + 22);
                    for (uintptr_t k = 28; k < 180; ++k) {
                        if (m[k] == 0x51 && m[k + 1] == 0xE8 &&
                            m[k + 6] == 0x83 && m[k + 7] == 0xC4 && m[k + 8] == 0x04 &&
                            m[k + 9] == 0x89 && m[k + 10] == 0x44 && m[k + 11] == 0x24 && m[k + 12] == 0x1C &&
                            m[k + 13] == 0x85 && m[k + 14] == 0xC0) {
                            uint8_t* wCall = m + k + 1;
                            int32_t wRel = *reinterpret_cast<const int32_t*>(wCall + 1);
                            g_fnGetWepTypeFromModelIdx = reinterpret_cast<GetWepTypeFromModelIdxFn>(wCall + 5 + wRel);
                            break;
                        }
                    }
                    break;
                }
            }

            PatchCallRel32(callSite, reinterpret_cast<void*>(&hkPickupUpdate));
            if (g_hud) {
                g_hud->SetPickupSystemPtrs(g_pPickupsArray,
                    reinterpret_cast<const void*>(g_fnGetWepTypeFromModelIdx),
                    g_pMoneyModelIdx1, g_pMoneyModelIdx2);
            }
            hookedPickups = true;
            Log("Hooked CPickup::Update (call=0x%08X aPickUps=0x%08X fnWep=0x%08X money1=0x%08X money2=0x%08X)!",
                static_cast<uint32_t>(reinterpret_cast<uintptr_t>(callSite)),
                static_cast<uint32_t>(reinterpret_cast<uintptr_t>(g_pPickupsArray)),
                static_cast<uint32_t>(reinterpret_cast<uintptr_t>(g_fnGetWepTypeFromModelIdx)),
                static_cast<uint32_t>(reinterpret_cast<uintptr_t>(g_pMoneyModelIdx1)),
                static_cast<uint32_t>(reinterpret_cast<uintptr_t>(g_pMoneyModelIdx2)));
            break;
        }
    }
    if (!hookedPickups) {
        Log("WARNING: CPickups::Update pattern not found; ground weapon/cash [E] prompts will be inactive.");
    }

    // 12) Hook CRadar::DrawGpsPolyline (called from CGpsSlot::Render) for wider glowing theme-colored GPS route!
    //     FF B1 74 0D 00 00 51 FF B1 60 0D 00 00 E8 <DrawGpsPolyline> 83 C4 20 C2 14 00
    bool hookedGpsDraw = false;
    for (uintptr_t i = 0; i + 24 < textSize; ++i) {
        if (p[i] == 0xFF && p[i + 1] == 0xB1 && p[i + 2] == 0x74 && p[i + 3] == 0x0D && p[i + 4] == 0x00 && p[i + 5] == 0x00 &&
            p[i + 6] == 0x51 &&
            p[i + 7] == 0xFF && p[i + 8] == 0xB1 && p[i + 9] == 0x60 && p[i + 10] == 0x0D && p[i + 11] == 0x00 && p[i + 12] == 0x00 &&
            p[i + 13] == 0xE8 &&
            p[i + 18] == 0x83 && p[i + 19] == 0xC4 && p[i + 20] == 0x20 &&
            p[i + 21] == 0xC2 && p[i + 22] == 0x14 && p[i + 23] == 0x00) {
            uint8_t* callSite = p + i + 13;
            int32_t rel = *reinterpret_cast<const int32_t*>(callSite + 1);
            uint8_t* fnGpsDraw = callSite + 5 + rel;
            g_origDrawGpsPolyline = reinterpret_cast<DrawGpsPolylineFn>(fnGpsDraw);

            // Patch gameplay-minimap GPS route width scale & clamp pointers (2nd occurrence inside DrawGpsPolyline!)
            int widthMatches = 0;
            for (uintptr_t off = 0xC0; off < 0x1A0; ++off) {
                uint8_t* m = fnGpsDraw + off;
                if (m[0] == 0xF3 && m[1] == 0x0F && m[2] == 0x10 && m[3] == 0x0D &&
                    m[8] == 0xF3 && m[9] == 0x0F && m[10] == 0x59 && m[11] == 0x0D &&
                    m[16] == 0xF3 && m[17] == 0x0F && m[18] == 0x10 && m[19] == 0x05 &&
                    m[24] == 0x0F && m[25] == 0x2F && m[26] == 0xC1) {
                    ++widthMatches;
                    if (widthMatches == 2) {
                        const float* pScale = *reinterpret_cast<const float* const*>(m + 12);
                        const float* pMinW  = *reinterpret_cast<const float* const*>(m + 20);
                        if (pScale && pMinW) {
                            g_origGpsWidthScale = *pScale;
                            g_origGpsMinWidth   = *pMinW;
                            g_gpsWidthScaleLive = g_origGpsWidthScale;
                            g_gpsMinWidthLive   = g_origGpsMinWidth;
                            const float* liveScalePtr = &g_gpsWidthScaleLive;
                            const float* liveMinPtr   = &g_gpsMinWidthLive;
                            WriteMemoryPatch(m + 12, reinterpret_cast<const uint8_t*>(&liveScalePtr), 4);
                            WriteMemoryPatch(m + 20, reinterpret_cast<const uint8_t*>(&liveMinPtr), 4);
                        }
                        break;
                    }
                }
            }

            PatchCallRel32(callSite, reinterpret_cast<void*>(&hkDrawGpsPolyline));
            hookedGpsDraw = true;
            Log("Hooked CRadar::DrawGpsPolyline (call=0x%08X fn=0x%08X origScale=%.4f origMin=%.1f)!",
                static_cast<uint32_t>(reinterpret_cast<uintptr_t>(callSite)),
                static_cast<uint32_t>(reinterpret_cast<uintptr_t>(fnGpsDraw)),
                g_origGpsWidthScale, g_origGpsMinWidth);
            break;
        }
    }
    if (!hookedGpsDraw) {
        Log("WARNING: CRadar::DrawGpsPolyline pattern not found; 2D GPS route will use vanilla style.");
    }
}

// =============================================================================
// DIRECTINPUT 8 MOUSE HOOK (Freezes camera cleanly while holding TAB!)
// =============================================================================
HRESULT WINAPI hkMouseGetDeviceState(void* self, DWORD cbData, LPVOID lpvData) {
    HRESULT hr = g_origMouseGetState(self, cbData, lpvData);
    if (SUCCEEDED(hr) && lpvData && g_hud) {
        if (cbData == 256) {
            // DirectInput8 Keyboard state: swallow ESC & movement keys while 3D World Map or Photo Mode is open
            // (and swallow ESC briefly after closing so GTA IV's Pause Menu NEVER opens!)
            uint8_t* keys = reinterpret_cast<uint8_t*>(lpvData);
            if (g_hud->Is3DMapOpen() || g_hud->IsPhotoModeOpen()) {
                std::memset(keys, 0, 256);
            } else {
                if (g_hud->ShouldSwallowEsc()) {
                    keys[0x01] = 0; // DIK_ESCAPE
                }
                if (g_hud->IsFoodMenuOpen()) {
                    keys[0x12] = 0; // DIK_E (prevent vanilla $1 Bleeder purchase!)
                    keys[0xC8] = 0; // DIK_UP
                    keys[0xD0] = 0; // DIK_DOWN
                }
            }
        } else if (cbData >= 16 && cbData <= 32 && (g_hud->IsWheelOpen() || g_hud->Is3DMapOpen() || g_hud->IsPhotoModeOpen())) {
            auto* ms = reinterpret_cast<DiMouseState*>(lpvData);
            if (g_hud->Is3DMapOpen()) {
                g_hud->FeedMapMouseDelta(static_cast<int>(ms->lX), static_cast<int>(ms->lY), static_cast<int>(ms->lZ));
            } else if (g_hud->IsPhotoModeOpen()) {
                g_hud->FeedPhotoMouseDelta(static_cast<int>(ms->lX), static_cast<int>(ms->lY), static_cast<int>(ms->lZ));
            } else if (g_hud->IsWheelOpen()) {
                g_hud->FeedWheelMouseDelta(static_cast<int>(ms->lX), static_cast<int>(ms->lY), static_cast<int>(ms->lZ));
            }
            std::memset(lpvData, 0, cbData);
        } else if (cbData >= 16 && cbData <= 32 && g_hud->IsNodePromptActive()) {
            auto* ms = reinterpret_cast<DiMouseState*>(lpvData);
            if (ms->lZ != 0) {
                g_hud->FeedPromptScroll(static_cast<int>(ms->lZ));
                ms->lZ = 0; // Consume scroll so GTA IV doesn't switch weapons!
            }
        }
    }
    return hr;
}

HRESULT WINAPI hkMouseGetDeviceData(void* self, DWORD cbObjectData, DiDeviceObjectData* rgdod, LPDWORD pdwInOut, DWORD dwFlags) {
    HRESULT hr = g_origMouseGetData(self, cbObjectData, rgdod, pdwInOut, dwFlags);
    if (SUCCEEDED(hr) && pdwInOut && g_hud && (g_hud->IsWheelOpen() || g_hud->Is3DMapOpen() || g_hud->IsPhotoModeOpen())) {
        if (rgdod && *pdwInOut > 0 && cbObjectData >= sizeof(DiDeviceObjectData)) {
            int dx = 0, dy = 0, dz = 0;
            for (DWORD i = 0; i < *pdwInOut; ++i) {
                const auto& ev = *reinterpret_cast<const DiDeviceObjectData*>(
                    reinterpret_cast<const uint8_t*>(rgdod) + i * cbObjectData);
                if (ev.dwOfs == 0)      dx += static_cast<int32_t>(ev.dwData);
                else if (ev.dwOfs == 4) dy += static_cast<int32_t>(ev.dwData);
                else if (ev.dwOfs == 8) dz += static_cast<int32_t>(ev.dwData);
            }
            if (dx || dy || dz) {
                if (g_hud->Is3DMapOpen()) g_hud->FeedMapMouseDelta(dx, dy, dz);
                else if (g_hud->IsPhotoModeOpen()) g_hud->FeedPhotoMouseDelta(dx, dy, dz);
                else g_hud->FeedWheelMouseDelta(dx, dy, dz);
            }
        }
        *pdwInOut = 0;
    } else if (SUCCEEDED(hr) && pdwInOut && g_hud && g_hud->IsNodePromptActive()) {
        if (rgdod && *pdwInOut > 0 && cbObjectData >= sizeof(DiDeviceObjectData)) {
            int dz = 0;
            DWORD kept = 0;
            uint8_t* raw = reinterpret_cast<uint8_t*>(rgdod);
            for (DWORD i = 0; i < *pdwInOut; ++i) {
                const auto& ev = *reinterpret_cast<const DiDeviceObjectData*>(raw + i * cbObjectData);
                if (ev.dwOfs == 8) {
                    dz += static_cast<int32_t>(ev.dwData);
                } else {
                    if (kept != i) std::memcpy(raw + kept * cbObjectData, raw + i * cbObjectData, cbObjectData);
                    ++kept;
                }
            }
            if (dz != 0) g_hud->FeedPromptScroll(dz);
            *pdwInOut = kept;
        }
    }
    return hr;
}

void* SafeReadVoidPtr(void** pp) {
    __try { return *pp; } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}

bool HookDirectInputMouse() {
    if (g_mouseHooked) return true;
    auto base = reinterpret_cast<uintptr_t>(GetModuleHandleA(nullptr));
    void** ppMouse = reinterpret_cast<void**>(base + 0x017B393C);

    uintptr_t textSize = 0;
    uintptr_t textStart = GTA4::NativeTable::GetTextRange(textSize);
    if (textStart && textSize > 32) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(textStart);
        for (uintptr_t i = 0; i + 20 < textSize; ++i) {
            if (p[i] == 0x6A && p[i + 1] == 0x00 && p[i + 2] == 0x8B && p[i + 3] == 0x08 &&
                p[i + 4] == 0x68 && p[i + 9] == 0x68 && p[i + 14] == 0x50 &&
                p[i + 15] == 0xFF && p[i + 16] == 0x51 && p[i + 17] == 0x0C) {
                const uint32_t* guidPtr = *reinterpret_cast<const uint32_t* const*>(p + i + 10);
                if (guidPtr && *guidPtr == 0x6F1D2B60u) {
                    ppMouse = *reinterpret_cast<void** const*>(p + i + 5);
                    break;
                }
            }
        }
    }

    void* pMouse = SafeReadVoidPtr(ppMouse);
    if (!pMouse) return false;

    void** vt = *reinterpret_cast<void***>(pMouse);
    if (!vt) return false;

    DWORD oldProt = 0;
    if (!VirtualProtect(&vt[9], sizeof(void*) * 2, PAGE_EXECUTE_READWRITE, &oldProt)) return false;
    g_origMouseGetState = reinterpret_cast<DiGetDeviceStateFn>(vt[9]);
    g_origMouseGetData  = reinterpret_cast<DiGetDeviceDataFn>(vt[10]);
    vt[9]  = reinterpret_cast<void*>(&hkMouseGetDeviceState);
    vt[10] = reinterpret_cast<void*>(&hkMouseGetDeviceData);
    DWORD tmp = 0;
    VirtualProtect(&vt[9], sizeof(void*) * 2, oldProt, &tmp);

    g_mouseVtable = vt;
    g_mouseHooked = true;
    if (g_hud) g_hud->mouseHookReady = true;
    Log("Hooked DirectInput8 Mouse (camera lock active for TAB Weapon Wheel!)");
    return true;
}

void UnhookDirectInputMouse() {
    if (!g_mouseHooked || !g_mouseVtable) return;
    DWORD oldProt = 0;
    if (VirtualProtect(&g_mouseVtable[9], sizeof(void*) * 2, PAGE_EXECUTE_READWRITE, &oldProt)) {
        g_mouseVtable[9]  = reinterpret_cast<void*>(g_origMouseGetState);
        g_mouseVtable[10] = reinterpret_cast<void*>(g_origMouseGetData);
        DWORD tmp = 0;
        VirtualProtect(&g_mouseVtable[9], sizeof(void*) * 2, oldProt, &tmp);
    }
    g_mouseHooked = false;
}

// =============================================================================
// DIRECT3D 9 HOOK
// =============================================================================
IDirect3DDevice9** FindGameD3DDevicePtr() {
    uintptr_t textSize = 0;
    uintptr_t textStart = GTA4::NativeTable::GetTextRange(textSize);
    if (textStart && textSize > 16) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(textStart);
        for (uintptr_t i = 0; i + 14 < textSize; ++i) {
            if (p[i] == 0xA1 && p[i + 5] == 0x50 && p[i + 6] == 0x8B && p[i + 7] == 0x08 &&
                p[i + 8] == 0xFF && p[i + 9] == 0x91 && p[i + 10] == 0xA8 && p[i + 11] == 0x00 &&
                p[i + 12] == 0x00 && p[i + 13] == 0x00) {
                return *reinterpret_cast<IDirect3DDevice9** const*>(p + i + 1);
            }
        }
    }
    auto base = reinterpret_cast<uintptr_t>(GetModuleHandleA(nullptr));
    return reinterpret_cast<IDirect3DDevice9**>(base + 0x013ED8D8);
}

HRESULT WINAPI hkReset(IDirect3DDevice9* dev, D3DPRESENT_PARAMETERS* pp) {
    if (g_hud) {
        g_hud->worldMap.OnLostDevice();
        g_hud->gfx.OnLostDevice();
    }
    return g_origReset(dev, pp);
}

HRESULT WINAPI hkEndScene(IDirect3DDevice9* dev) {
    g_d3dDevice = dev;
    if (!g_shuttingDown.load() && g_hud) {
        if (!g_mouseHooked) HookDirectInputMouse();
        SuppressVanillaTopRightHud();
        g_hud->RenderFrame(dev);
    }
    return g_origEndScene(dev);
}

bool HookDeviceVTable(IDirect3DDevice9* dev) {
    if (!dev || g_hooked) return false;
    void** vtable = *reinterpret_cast<void***>(dev);
    if (!vtable) return false;

    DWORD oldProt = 0;
    if (!VirtualProtect(&vtable[16], sizeof(void*) * 28, PAGE_EXECUTE_READWRITE, &oldProt)) return false;
    g_origReset    = reinterpret_cast<ResetFn>(vtable[16]);
    g_origEndScene = reinterpret_cast<EndSceneFn>(vtable[42]);
    vtable[16]     = reinterpret_cast<void*>(&hkReset);
    vtable[42]     = reinterpret_cast<void*>(&hkEndScene);
    DWORD tmp = 0;
    VirtualProtect(&vtable[16], sizeof(void*) * 28, oldProt, &tmp);

    g_vtable = vtable;
    g_hooked = true;
    Log("Hooked IDirect3DDevice9 vtable: Reset=0x%08X EndScene=0x%08X",
        reinterpret_cast<uintptr_t>(g_origReset), reinterpret_cast<uintptr_t>(g_origEndScene));
    return true;
}

void UnhookDeviceVTable() {
    if (!g_hooked || !g_vtable) return;
    DWORD oldProt = 0;
    if (VirtualProtect(&g_vtable[16], sizeof(void*) * 28, PAGE_EXECUTE_READWRITE, &oldProt)) {
        g_vtable[16] = reinterpret_cast<void*>(g_origReset);
        g_vtable[42] = reinterpret_cast<void*>(g_origEndScene);
        DWORD tmp = 0;
        VirtualProtect(&g_vtable[16], sizeof(void*) * 28, oldProt, &tmp);
    }
    g_hooked = false;
}

DWORD WINAPI InitThread(LPVOID) {
    std::string pluginDir = GetModuleDir(g_hModule);
    std::snprintf(g_iniPath, sizeof(g_iniPath), "%s\\GTA6HUD.ini", pluginDir.c_str());
    std::snprintf(g_logPath, sizeof(g_logPath), "%s\\GTA6HUD.log", pluginDir.c_str());

    FILE* f = nullptr;
    if (fopen_s(&f, g_logPath, "w") == 0 && f) std::fclose(f);

    Log("GTA6HUD v10.0 initializing for GTA IV Complete Edition...");
    g_hud = new GTA6Hud();
    g_hud->Init(g_iniPath, pluginDir);
    Log("Loaded %d custom font(s): Bayon=%d Jakarta=%d JakartaBold=%d Pricedown=%d | PedPool=%d VehPool=%d",
        g_hud->loadedFontCount,
        g_hud->gfx.hasBayon ? 1 : 0,
        g_hud->gfx.hasJakarta ? 1 : 0,
        g_hud->gfx.hasJakartaBold ? 1 : 0,
        g_hud->gfx.hasPricedown ? 1 : 0,
        (g_hud->natives.ppPedPool && g_hud->natives.fnPedPoolGetAt) ? 1 : 0,
        (g_hud->natives.ppVehPool && g_hud->natives.pModelInfoPtrs) ? 1 : 0);

    if (!g_hud->natives.initialized) {
        Log("ERROR: Failed to resolve GTA IV natives.");
        return 1;
    }

    InstallRadarAndGpsPatches();

    IDirect3DDevice9** ppDevice = FindGameD3DDevicePtr();
    IDirect3DDevice9* dev = nullptr;
    for (int i = 0; i < 600 && !g_shuttingDown.load(); ++i) {
        dev = reinterpret_cast<IDirect3DDevice9*>(SafeReadVoidPtr(reinterpret_cast<void**>(ppDevice)));
        if (dev != nullptr) break;
        Sleep(100);
    }
    if (!dev) {
        Log("ERROR: Timed out waiting for IDirect3DDevice9.");
        return 1;
    }

    Sleep(400);
    HookDirectInputMouse();
    if (HookDeviceVTable(dev)) {
        Log("GTA6HUD v10.0 active!");
    }
    return 0;
}

} // namespace

BOOL WINAPI DllMain(HMODULE hModule, DWORD reason, LPVOID lpvReserved) {
    if (reason == DLL_PROCESS_ATTACH) {
        g_hModule = hModule;
        DisableThreadLibraryCalls(hModule);
        g_hThread = CreateThread(nullptr, 0, InitThread, nullptr, 0, nullptr);
    } else if (reason == DLL_PROCESS_DETACH) {
        g_shuttingDown.store(true);
        // Only unhook / release COM & GDI+ on explicit FreeLibrary (lpvReserved == nullptr).
        // During process termination, d3d9.dll / gdiplus.dll may already be torn down under loader lock.
        if (lpvReserved == nullptr) {
            UnhookDeviceVTable();
            UnhookDirectInputMouse();
            if (g_radarTileHooked && g_radarTileVtable && g_origRadarTileExec) {
                DWORD oldProt = 0;
                if (VirtualProtect(&g_radarTileVtable[1], sizeof(void*), PAGE_EXECUTE_READWRITE, &oldProt)) {
                    g_radarTileVtable[1] = reinterpret_cast<void*>(g_origRadarTileExec);
                    DWORD tmp = 0;
                    VirtualProtect(&g_radarTileVtable[1], sizeof(void*), oldProt, &tmp);
                }
                g_radarTileHooked = false;
            }
            if (g_hud) g_hud->RestoreBaseRadarRect();
            RestoreAllPatches();
            if (g_hud) {
                g_hud->worldMap.OnLostDevice();
                g_hud->gfx.Shutdown();
            }
        }
        if (g_hThread) { CloseHandle(g_hThread); g_hThread = nullptr; }
    }
    return TRUE;
}
