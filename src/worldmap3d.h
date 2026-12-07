#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d9.h>
#include <cstdint>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <string>
#include <vector>
#include <algorithm>
#include "renderer.h"
#include "config.h"
#include "settings_menu.h"

namespace WorldMap {

// Exact match to liberty_3d_buildings.bin written by extract_liberty_map.ps1
#pragma pack(push, 1)
struct BuildingBinHeader {
    uint32_t magic;   // 'L3DM' = 0x4D44334C
    uint32_t version; // 1
    uint32_t count;
    float    minX, maxX, minY, maxY;
};

struct MapBuilding {
    float    cx, cy, zBase;
    float    hx, hy, height;
    float    yaw;
    uint32_t style;   // 0=normal, 1=tall skyscraper, 2=industrial
};

struct RoadBinHeader {
    uint32_t magic;   // 'LRDS' = 0x5344524C
    uint32_t version; // 1
    uint32_t count;
};

struct RoadSeg {
    float    x0, y0, x1, y1;
    float    halfW;
    uint32_t kind;    // 0=street, 1=avenue, 2=highway/bridge
};
#pragma pack(pop)

struct Vertex3D {
    float    x, y, z;
    D3DCOLOR color;
};

struct TexVertex3D {
    float    x, y, z;
    D3DCOLOR color;
    float    u, v;
};

constexpr DWORD kFvf3DColor = D3DFVF_XYZ | D3DFVF_DIFFUSE;
constexpr DWORD kFvf3DTex   = D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1;

enum class MarkerCategory : int {
    All        = 0,
    Missions   = 1,
    Fuel       = 2,
    Vehicles   = 3, // Personal Car + Pay 'n' Spray
    Weapons    = 4, // Gun Shops
    Safehouses = 5, // Safehouses, Clothing, Races
    Count      = 6
};

enum class MarkerKind : int {
    Mission     = 0,
    GasStation  = 1,
    PersonalCar = 2,
    PayNSpray   = 3,
    GunShop     = 4,
    Safehouse   = 5,
    Clothing    = 6,
    Race        = 7,
    Other       = 8
};

struct MapMarker {
    float       x = 0.0f, y = 0.0f, z = 0.0f;
    MarkerKind  kind = MarkerKind::Other;
    D3DCOLOR    color = D3DCOLOR_ARGB(255, 255, 255, 255);
    std::string label;
    char        letter = 0;
};

struct PoliceBlip3D {
    float x, y, z;
    bool  isAir;
    bool  isOnFoot;
};

struct GpsPoint2D {
    float x, y;
};

struct Mat4 {
    float m[4][4];
};

inline Mat4 MatMul(const Mat4& a, const Mat4& b) {
    Mat4 r{};
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            r.m[i][j] = a.m[i][0] * b.m[0][j] + a.m[i][1] * b.m[1][j]
                      + a.m[i][2] * b.m[2][j] + a.m[i][3] * b.m[3][j];
        }
    }
    return r;
}

inline Mat4 MatIdentity() {
    Mat4 r{};
    r.m[0][0] = r.m[1][1] = r.m[2][2] = r.m[3][3] = 1.0f;
    return r;
}

// Right-handed Z-up LookAt mapped to D3D9 +Z forward clip space:
// Looking North (+Y) from South (-Y) with Up (+Z):
//   zaxis = forward = (0, +1, 0)
//   xaxis = normalize(cross(zaxis, up)) = (+1, 0, 0) -> EAST IS RIGHT, WEST IS LEFT!
//   yaxis = cross(xaxis, zaxis)         = (0, 0, +1) -> UP IS UP!
inline Mat4 MatLookAtMap(float ex, float ey, float ez, float tx, float ty, float tz, float ux, float uy, float uz) {
    float zx = tx - ex, zy = ty - ey, zz = tz - ez;
    float zl = std::sqrt(zx * zx + zy * zy + zz * zz);
    if (zl < 1e-5f) zl = 1.0f;
    zx /= zl; zy /= zl; zz /= zl;

    // xaxis = normalize(cross(zaxis, up))
    float xx = zy * uz - zz * uy;
    float xy = zz * ux - zx * uz;
    float xz = zx * uy - zy * ux;
    float xl = std::sqrt(xx * xx + xy * xy + xz * xz);
    if (xl < 1e-5f) { xx = 1.0f; xy = 0.0f; xz = 0.0f; xl = 1.0f; }
    xx /= xl; xy /= xl; xz /= xl;

    // yaxis = cross(xaxis, zaxis)
    float yx = xy * zz - xz * zy;
    float yy = xz * zx - xx * zz;
    float yz = xx * zy - xy * zx;

    Mat4 r{};
    r.m[0][0] = xx; r.m[0][1] = yx; r.m[0][2] = zx; r.m[0][3] = 0.0f;
    r.m[1][0] = xy; r.m[1][1] = yy; r.m[1][2] = zy; r.m[1][3] = 0.0f;
    r.m[2][0] = xz; r.m[2][1] = yz; r.m[2][2] = zz; r.m[2][3] = 0.0f;
    r.m[3][0] = -(xx * ex + xy * ey + xz * ez);
    r.m[3][1] = -(yx * ex + yy * ey + yz * ez);
    r.m[3][2] = -(zx * ex + zy * ey + zz * ez);
    r.m[3][3] = 1.0f;
    return r;
}

inline Mat4 MatPerspectiveFovLH(float fovY, float aspect, float zn, float zf) {
    float yScale = 1.0f / std::tan(fovY * 0.5f);
    float xScale = yScale / std::max(aspect, 0.1f);
    Mat4 r{};
    r.m[0][0] = xScale;
    r.m[1][1] = yScale;
    r.m[2][2] = zf / (zf - zn);
    r.m[2][3] = 1.0f;
    r.m[3][2] = -zn * zf / (zf - zn);
    return r;
}

class WorldMap3D {
public:
    bool isOpen        = false;
    bool dataLoaded    = false;
    bool loadAttempted = false;

    float worldMinX = -2400.0f, worldMaxX = 2600.0f;
    float worldMinY = -2400.0f, worldMaxY = 2600.0f;

    std::vector<MapBuilding> buildings;
    std::vector<RoadSeg>     roads;
    std::string darkGroundPngPath;
    std::string lightGroundPngPath;

    // Offscreen RenderTarget for 100% pixel-perfect rounded-corner 3D Minimap!
    IDirect3DTexture9* miniRT = nullptr;
    static constexpr int kMiniRtW = 512;
    static constexpr int kMiniRtH = 384;

    void OnLostDevice() {
        if (miniRT) {
            miniRT->Release();
            miniRT = nullptr;
        }
    }

    // Fullscreen Map Camera state (smoothly damped)
    float camX = 0.0f, camY = 0.0f;
    float targetCamX = 0.0f, targetCamY = 0.0f;
    float camDist = 920.0f, targetCamDist = 920.0f;
    float camYaw = 0.0f, targetCamYaw = 0.0f;       // radians, 0 = North Up
    float camPitch = 44.0f, targetCamPitch = 44.0f; // degrees, 44 = 3D, 88.5 = 2D Top-Down
    bool  is2DView = false;
    float openAnim = 0.0f;

    // Cursor & Mouse state (driven by DirectInput dx/dy/dz)
    float cursorX = 960.0f, cursorY = 540.0f;
    bool  prevLmb = false;
    bool  prevRmb = false;
    bool  draggingPan = false;
    bool  draggingOrbit = false;
    float dragAccumPx = 0.0f;
    uint64_t lastClickMs = 0;
    float lastClickX = 0.0f, lastClickY = 0.0f;

    // Filter sidebar
    MarkerCategory activeCategory = MarkerCategory::All;

    // Active Menu Page: 0 = 3D/2D Map, 1 = GTA 6 Mod Settings Page!
    int  activeMenuPage = 0;
    bool prevKeyTab     = false;
    SettingsUI::ModSettingsMenu settingsMenu;

    // Key edge tracking
    bool prevKeyV = false;
    bool prevKeyC = false;
    bool prevKeySpace = false;
    bool prevKeyX = false;
    bool prevKeyEsc = false;

    // Pending waypoint request back to Hud/Script Thread
    bool  hasPendingWaypoint = false;
    bool  pendingClearWaypoint = false;
    float pendingWpX = 0.0f, pendingWpY = 0.0f;

    // Cached matrices for current full-screen map frame
    Mat4 viewMat{};
    Mat4 projMat{};
    Mat4 vpMat{};
    float eyeX = 0.0f, eyeY = 0.0f, eyeZ = 500.0f;

    // Reusable render buffers (zero per-frame heap churn!)
    struct SortItem {
        uint32_t idx;
        float    dist2;
    };
    std::vector<SortItem> sortList;
    std::vector<Vertex3D> roadVerts;
    std::vector<Vertex3D> bldVerts;
    std::vector<Vertex3D> edgeVerts;

    void LoadAssets(const std::string& mapDir) {
        if (loadAttempted) return;
        loadAttempted = true;
        darkGroundPngPath  = mapDir + "\\liberty_ground_dark.png";
        lightGroundPngPath = mapDir + "\\liberty_ground_light.png";
        std::string binPath = mapDir + "\\liberty_3d_buildings.bin";

        FILE* f = nullptr;
        if (fopen_s(&f, binPath.c_str(), "rb") == 0 && f) {
            BuildingBinHeader hdr{};
            if (std::fread(&hdr, sizeof(hdr), 1, f) == 1 && hdr.magic == 0x4D44334C && hdr.version == 1 && hdr.count <= 50000) {
                worldMinX = hdr.minX; worldMaxX = hdr.maxX;
                worldMinY = hdr.minY; worldMaxY = hdr.maxY;
                buildings.resize(hdr.count);
                size_t got = std::fread(buildings.data(), sizeof(MapBuilding), hdr.count, f);
                buildings.resize(got);
                dataLoaded = !buildings.empty();
                sortList.reserve(buildings.size());
                roadVerts.reserve(48000);
                bldVerts.reserve(64000);
                edgeVerts.reserve(48000);
            }
            std::fclose(f);
        }

        // Load REAL Liberty City infinite-resolution vector roads!
        std::string roadPath = mapDir + "\\liberty_roads.bin";
        FILE* rf = nullptr;
        if (fopen_s(&rf, roadPath.c_str(), "rb") == 0 && rf) {
            RoadBinHeader rhdr{};
            if (std::fread(&rhdr, sizeof(rhdr), 1, rf) == 1 && rhdr.magic == 0x5344524C && rhdr.version == 1 && rhdr.count <= 80000) {
                roads.resize(rhdr.count);
                size_t rgot = std::fread(roads.data(), sizeof(RoadSeg), rhdr.count, rf);
                roads.resize(rgot);
            }
            std::fclose(rf);
        }
    }

    void Open(float playerX, float playerY, float screenW, float screenH, bool startIn2D = false) {
        isOpen = true;
        activeMenuPage = 0;
        targetCamX = camX = playerX;
        targetCamY = camY = playerY;
        targetCamDist = 920.0f;
        camDist = 1150.0f;
        targetCamYaw = camYaw = 0.0f;
        is2DView = startIn2D;
        targetCamPitch = startIn2D ? 88.5f : 44.0f;
        camPitch       = startIn2D ? 88.5f : 52.0f;
        openAnim = 0.0f;
        cursorX = screenW * 0.5f;
        cursorY = screenH * 0.5f;
        draggingPan = false;
        draggingOrbit = false;
        prevLmb = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
        prevRmb = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
        prevKeyV = (GetAsyncKeyState('V') & 0x8000) != 0;
        prevKeyC = (GetAsyncKeyState('C') & 0x8000) != 0;
        prevKeySpace = (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0;
        prevKeyX = (GetAsyncKeyState('X') & 0x8000) != 0;
        prevKeyEsc = (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0;
        prevKeyTab = (GetAsyncKeyState(VK_TAB) & 0x8000) != 0;
        settingsMenu.SyncEdges();
    }

    void Close() {
        isOpen = false;
        draggingPan = false;
        draggingOrbit = false;
    }

    static float Clamp(float v, float lo, float hi) {
        return v < lo ? lo : (v > hi ? hi : v);
    }

    static bool ProjectWithMat(const Mat4& vp, float wx, float wy, float wz,
                               float vpX, float vpY, float vpW, float vpH,
                               float& outX, float& outY) {
        float cx = wx * vp.m[0][0] + wy * vp.m[1][0] + wz * vp.m[2][0] + vp.m[3][0];
        float cy = wx * vp.m[0][1] + wy * vp.m[1][1] + wz * vp.m[2][1] + vp.m[3][1];
        float cz = wx * vp.m[0][2] + wy * vp.m[1][2] + wz * vp.m[2][2] + vp.m[3][2];
        float cw = wx * vp.m[0][3] + wy * vp.m[1][3] + wz * vp.m[2][3] + vp.m[3][3];
        if (cw <= 1.0f || cz < 0.0f) return false;
        float invW = 1.0f / cw;
        outX = vpX + (cx * invW * 0.5f + 0.5f) * vpW;
        outY = vpY + (0.5f - cy * invW * 0.5f) * vpH;
        return true;
    }

    bool ProjectWorldToScreen(float wx, float wy, float wz, float sw, float sh, float& outX, float& outY) const {
        return ProjectWithMat(vpMat, wx, wy, wz, 0.0f, 0.0f, sw, sh, outX, outY);
    }

    bool ScreenToWorldGround(float sx, float sy, float sw, float sh, float& outWx, float& outWy) const {
        float ndcX = (2.0f * sx / std::max(sw, 1.0f)) - 1.0f;
        float ndcY = 1.0f - (2.0f * sy / std::max(sh, 1.0f));
        float vx = ndcX / projMat.m[0][0];
        float vy = ndcY / projMat.m[1][1];
        float vz = 1.0f;

        float dx = vx * viewMat.m[0][0] + vy * viewMat.m[0][1] + vz * viewMat.m[0][2];
        float dy = vx * viewMat.m[1][0] + vy * viewMat.m[1][1] + vz * viewMat.m[1][2];
        float dz = vx * viewMat.m[2][0] + vy * viewMat.m[2][1] + vz * viewMat.m[2][2];

        if (dz >= -1e-4f) return false;
        float t = -eyeZ / dz;
        if (t <= 0.0f || t > 25000.0f) return false;
        outWx = eyeX + dx * t;
        outWy = eyeY + dy * t;
        return true;
    }

    static bool MatchesFilter(MarkerKind k, MarkerCategory cat) {
        if (cat == MarkerCategory::All) return true;
        if (cat == MarkerCategory::Missions)   return k == MarkerKind::Mission;
        if (cat == MarkerCategory::Fuel)       return k == MarkerKind::GasStation;
        if (cat == MarkerCategory::Vehicles)   return k == MarkerKind::PersonalCar || k == MarkerKind::PayNSpray;
        if (cat == MarkerCategory::Weapons)    return k == MarkerKind::GunShop;
        if (cat == MarkerCategory::Safehouses) return k == MarkerKind::Safehouse || k == MarkerKind::Clothing || k == MarkerKind::Race;
        return true;
    }

    // Safe chunked DrawPrimitiveUP helper (NEVER exceeds D3D9 MaxPrimitiveCount = 65535!)
    static void DrawTrisChunked(IDirect3DDevice9* dev, const std::vector<Vertex3D>& verts) {
        const size_t totalTris = verts.size() / 3;
        constexpr size_t kMaxTrisPerCall = 12000;
        size_t offsetTris = 0;
        while (offsetTris < totalTris) {
            size_t count = std::min(kMaxTrisPerCall, totalTris - offsetTris);
            dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, static_cast<UINT>(count),
                                 verts.data() + offsetTris * 3, sizeof(Vertex3D));
            offsetTris += count;
        }
    }

    static void DrawLinesChunked(IDirect3DDevice9* dev, const std::vector<Vertex3D>& verts) {
        const size_t totalLines = verts.size() / 2;
        constexpr size_t kMaxLinesPerCall = 16000;
        size_t offsetLines = 0;
        while (offsetLines < totalLines) {
            size_t count = std::min(kMaxLinesPerCall, totalLines - offsetLines);
            dev->DrawPrimitiveUP(D3DPT_LINELIST, static_cast<UINT>(count),
                                 verts.data() + offsetLines * 2, sizeof(Vertex3D));
            offsetLines += count;
        }
    }

    // Emit one architectural extruded prism with vertical AO gradient + optional rooftop/corner edge lines!
    void EmitArchitecturalBox(float cx, float cy, float hx, float hy, float z0, float z1,
                              float ca, float sa, float eX, float eY,
                              float baseR, float baseG, float baseB,
                              bool isDark, uint8_t bldAlpha, bool emitEdges, D3DCOLOR edgeCol) {
        float px[4], py[4];
        const float lx[4] = { -hx,  hx,  hx, -hx };
        const float ly[4] = { -hy, -hy,  hy,  hy };
        for (int c = 0; c < 4; ++c) {
            px[c] = cx + lx[c] * ca - ly[c] * sa;
            py[c] = cy + lx[c] * sa + ly[c] * ca;
        }

        const float sunX = -0.58f, sunY = -0.44f;
        const float aoBot = isDark ? 0.56f : 0.78f; // Ground contact AO makes buildings look grounded & volumetric!

        // Outward edge normals for CCW quad (0->1, 1->2, 2->3, 3->0): (dy, -dx)
        for (int e = 0; e < 4; ++e) {
            int e2 = (e + 1) & 3;
            float dx = px[e2] - px[e];
            float dy = py[e2] - py[e];
            float len = std::sqrt(dx * dx + dy * dy);
            if (len < 0.01f) continue;
            float nx =  dy / len;
            float ny = -dx / len;

            float mx = 0.5f * (px[e] + px[e2]);
            float my = 0.5f * (py[e] + py[e2]);
            if (nx * (eX - mx) + ny * (eY - my) <= 0.0f) continue;

            float ndl = nx * sunX + ny * sunY;
            float shadeTop = (isDark ? 0.78f : 0.84f) + 0.18f * ndl;
            float shadeBot = shadeTop * aoBot;

            D3DCOLOR cTop = UI::RGBA(
                static_cast<uint8_t>(Clamp(baseR * shadeTop, 0.0f, 255.0f)),
                static_cast<uint8_t>(Clamp(baseG * shadeTop, 0.0f, 255.0f)),
                static_cast<uint8_t>(Clamp(baseB * shadeTop, 0.0f, 255.0f)), bldAlpha);
            D3DCOLOR cBot = UI::RGBA(
                static_cast<uint8_t>(Clamp(baseR * shadeBot, 0.0f, 255.0f)),
                static_cast<uint8_t>(Clamp(baseG * shadeBot, 0.0f, 255.0f)),
                static_cast<uint8_t>(Clamp(baseB * shadeBot, 0.0f, 255.0f)), bldAlpha);

            bldVerts.push_back({ px[e],  py[e],  z0, cBot });
            bldVerts.push_back({ px[e2], py[e2], z0, cBot });
            bldVerts.push_back({ px[e2], py[e2], z1, cTop });
            bldVerts.push_back({ px[e],  py[e],  z0, cBot });
            bldVerts.push_back({ px[e2], py[e2], z1, cTop });
            bldVerts.push_back({ px[e],  py[e],  z1, cTop });

            if (emitEdges) {
                // Vertical corner edge
                edgeVerts.push_back({ px[e], py[e], z0, UI::WithAlpha(edgeCol, 0.55f) });
                edgeVerts.push_back({ px[e], py[e], z1, edgeCol });

                // Horizontal architectural floor-plate / window-band striping on taller facades!
                float wallH = z1 - z0;
                if (wallH > 14.0f) {
                    float step = (wallH > 50.0f) ? 11.0f : 9.0f;
                    D3DCOLOR flCol = UI::WithAlpha(edgeCol, 0.42f);
                    for (float fz = z0 + step; fz < z1 - 3.5f; fz += step) {
                        edgeVerts.push_back({ px[e],  py[e],  fz, flCol });
                        edgeVerts.push_back({ px[e2], py[e2], fz, flCol });
                    }
                }
            }
        }

        // Rooftop
        float roofMul = isDark ? 1.12f : 1.04f;
        uint8_t roofA = static_cast<uint8_t>(std::min<int>(255, static_cast<int>(bldAlpha) + 12));
        D3DCOLOR cRoof = UI::RGBA(
            static_cast<uint8_t>(Clamp(baseR * roofMul, 0.0f, 255.0f)),
            static_cast<uint8_t>(Clamp(baseG * roofMul, 0.0f, 255.0f)),
            static_cast<uint8_t>(Clamp(baseB * roofMul, 0.0f, 255.0f)), roofA);
        bldVerts.push_back({ px[0], py[0], z1, cRoof });
        bldVerts.push_back({ px[1], py[1], z1, cRoof });
        bldVerts.push_back({ px[2], py[2], z1, cRoof });
        bldVerts.push_back({ px[0], py[0], z1, cRoof });
        bldVerts.push_back({ px[2], py[2], z1, cRoof });
        bldVerts.push_back({ px[3], py[3], z1, cRoof });

        if (emitEdges) {
            for (int e = 0; e < 4; ++e) {
                int e2 = (e + 1) & 3;
                edgeVerts.push_back({ px[e],  py[e],  z1 + 0.15f, edgeCol });
                edgeVerts.push_back({ px[e2], py[e2], z1 + 0.15f, edgeCol });
            }
        }
    }

    // Shared 3D Ground + Multi-Tier Architectural Buildings renderer (used by BOTH Fullscreen Map & 3D Minimap!)
    void Render3DTerrainAndBuildings(UI::Renderer& gfx, bool isDark,
                                     float vpX, float vpY, float vpW, float vpH,
                                     const Mat4& view, const Mat4& proj, const Mat4& vp,
                                     float eX, float eY, float eZ,
                                     float focusX, float focusY, float focusDist, float pitchDeg,
                                     int maxBuildings, bool drawEdges,
                                     float heightMul, uint8_t bldAlpha, bool drawGpsOnTop,
                                     const std::vector<GpsPoint2D>& gpsRoute, float gpsWidthPx, D3DCOLOR gpsCol,
                                     const GtaThemePalette* mapTheme = nullptr) {
        IDirect3DDevice9* dev = gfx.device;
        if (!dev) return;

        D3DMATRIX d3dWorld, d3dView, d3dProj;
        Mat4 id = MatIdentity();
        std::memcpy(&d3dWorld, &id, sizeof(D3DMATRIX));
        std::memcpy(&d3dView,  &view, sizeof(D3DMATRIX));
        std::memcpy(&d3dProj,  &proj, sizeof(D3DMATRIX));

        dev->SetTransform(D3DTS_WORLD, &d3dWorld);
        dev->SetTransform(D3DTS_VIEW, &d3dView);
        dev->SetTransform(D3DTS_PROJECTION, &d3dProj);
        dev->SetRenderState(D3DRS_LIGHTING, FALSE);
        dev->SetRenderState(D3DRS_ZENABLE, FALSE);
        dev->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
        dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        dev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
        dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);

        // 1) Textured Ground Plane (Dark or Light Liberty City map!)
        const std::string& pngPath = isDark ? darkGroundPngPath : lightGroundPngPath;
        const UI::CachedTexture* groundTex = gfx.LoadImagePNG(pngPath);
        if (groundTex && groundTex->tex) {
            dev->SetTexture(0, groundTex->tex);
            dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
            dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
            dev->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);
            dev->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
            dev->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
            dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
            dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
            dev->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
            dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
            dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
            dev->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
            dev->SetFVF(kFvf3DTex);

            D3DCOLOR gTint = (isDark && mapTheme) ? mapTheme->mapGroundTint : UI::RGBA(255, 255, 255, 255);
            TexVertex3D gq[4] = {
                { worldMinX, worldMaxY, 0.0f, gTint, 0.0f, 0.0f },
                { worldMaxX, worldMaxY, 0.0f, gTint, 1.0f, 0.0f },
                { worldMinX, worldMinY, 0.0f, gTint, 0.0f, 1.0f },
                { worldMaxX, worldMinY, 0.0f, gTint, 1.0f, 1.0f }
            };
            dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, gq, sizeof(TexVertex3D));
        }

        // 1b) Infinite-Resolution 3D Vector Road Ribbons (LOD-culled & capped to prevent D3D9 MaxPrimitiveCount overflow!)
        // Beyond 1450m zoom, the crisp vector-baked ground PNG already shows every road cleanly at zero triangle cost.
        if (!roads.empty() && focusDist < 1450.0f) {
            float rCull = std::min(1550.0f, focusDist * 2.1f + 360.0f);
            float rCull2 = rCull * rCull;
            roadVerts.clear();
            constexpr size_t kMaxRoadVerts = 45000; // 15,000 triangles max (zero heap growth!)

            D3DCOLOR curbSt  = isDark ? UI::RGBA(14, 18, 24, 235)   : UI::RGBA(116, 126, 138, 235);
            D3DCOLOR fillSt  = (isDark && mapTheme) ? mapTheme->mapRoad    : (isDark ? UI::RGBA(68, 82, 100, 248)  : UI::RGBA(250, 252, 255, 252));
            D3DCOLOR fillAve = (isDark && mapTheme) ? mapTheme->mapRoad    : (isDark ? UI::RGBA(82, 98, 120, 250)  : UI::RGBA(255, 255, 255, 255));
            D3DCOLOR curbHwy = isDark ? UI::RGBA(20, 22, 26, 230)   : UI::RGBA(176, 146, 72, 245);
            D3DCOLOR fillHwy = (isDark && mapTheme) ? mapTheme->mapHighway : (isDark ? UI::RGBA(182, 142, 60, 252) : UI::RGBA(244, 214, 124, 255));

            auto emitRoadQuad = [&](float x0, float y0, float x1, float y1, float hw, float z, D3DCOLOR col) {
                if (roadVerts.size() + 6 > kMaxRoadVerts) return;
                float dx = x1 - x0, dy = y1 - y0;
                float len = std::sqrt(dx * dx + dy * dy);
                if (len < 0.2f) return;
                float nx = -dy / len * hw;
                float ny =  dx / len * hw;
                float ex = dx / len * (hw * 0.45f);
                float ey = dy / len * (hw * 0.45f);
                float ax = x0 - ex, ay = y0 - ey;
                float bx = x1 + ex, by = y1 + ey;

                roadVerts.push_back({ ax + nx, ay + ny, z, col });
                roadVerts.push_back({ ax - nx, ay - ny, z, col });
                roadVerts.push_back({ bx - nx, by - ny, z, col });
                roadVerts.push_back({ ax + nx, ay + ny, z, col });
                roadVerts.push_back({ bx - nx, by - ny, z, col });
                roadVerts.push_back({ bx + nx, by + ny, z, col });
            };

            for (const auto& r : roads) {
                if (roadVerts.size() + 6 > kMaxRoadVerts) break;
                float mx = 0.5f * (r.x0 + r.x1) - focusX;
                float my = 0.5f * (r.y0 + r.y1) - focusY;
                if (mx * mx + my * my > rCull2) continue;
                emitRoadQuad(r.x0, r.y0, r.x1, r.y1, r.halfW + 1.8f, 0.16f, r.kind == 2 ? curbHwy : curbSt);
            }
            for (const auto& r : roads) {
                if (r.kind == 2 || roadVerts.size() + 6 > kMaxRoadVerts) continue;
                float mx = 0.5f * (r.x0 + r.x1) - focusX;
                float my = 0.5f * (r.y0 + r.y1) - focusY;
                if (mx * mx + my * my > rCull2) continue;
                emitRoadQuad(r.x0, r.y0, r.x1, r.y1, r.halfW, 0.24f, r.kind == 1 ? fillAve : fillSt);
            }
            for (const auto& r : roads) {
                if (r.kind != 2 || roadVerts.size() + 6 > kMaxRoadVerts) continue;
                float mx = 0.5f * (r.x0 + r.x1) - focusX;
                float my = 0.5f * (r.y0 + r.y1) - focusY;
                if (mx * mx + my * my > rCull2) continue;
                emitRoadQuad(r.x0, r.y0, r.x1, r.y1, r.halfW, 0.30f, fillHwy);
            }

            if (!roadVerts.empty()) {
                dev->SetTexture(0, nullptr);
                dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
                dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
                dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
                dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
                dev->SetFVF(kFvf3DColor);
                DrawTrisChunked(dev, roadVerts);
                dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
                dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
                dev->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
                dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
                dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
                dev->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
            }
        }

        // 2) Live GPS Route Polyline on 3D Ground Plane (drawn under buildings if !drawGpsOnTop)
        auto drawGpsPolyline = [&](float alphaMul) {
            if (gpsRoute.size() < 2) return;
            float prevSx = 0.0f, prevSy = 0.0f;
            bool prevOk = ProjectWithMat(vp, gpsRoute[0].x, gpsRoute[0].y, 2.5f, vpX, vpY, vpW, vpH, prevSx, prevSy);
            D3DCOLOR glowCol = isDark ? UI::RGBA(14, 16, 20, static_cast<uint8_t>(185 * alphaMul))
                                      : UI::RGBA(24, 28, 34, static_cast<uint8_t>(175 * alphaMul));
            D3DCOLOR coreCol = UI::WithAlpha(gpsCol, alphaMul);
            for (size_t i = 1; i < gpsRoute.size(); ++i) {
                float curSx = 0.0f, curSy = 0.0f;
                bool curOk = ProjectWithMat(vp, gpsRoute[i].x, gpsRoute[i].y, 2.5f, vpX, vpY, vpW, vpH, curSx, curSy);
                if (prevOk && curOk) {
                    gfx.DrawLine(prevSx, prevSy, curSx, curSy, gpsWidthPx + 2.8f, glowCol);
                    gfx.DrawLine(prevSx, prevSy, curSx, curSy, gpsWidthPx, coreCol);
                }
                prevSx = curSx; prevSy = curSy; prevOk = curOk;
            }
        };
        drawGpsPolyline(1.0f);

        // 3) Extruded Architectural 3D Buildings (Multi-tier setbacks, penthouses, spires, edge highlights!)
        float heightScale = Clamp((88.5f - pitchDeg) / 38.0f, 0.03f, 1.0f) * heightMul;
        if (dataLoaded && heightScale > 0.04f) {
            float maxCullDist = focusDist * 2.55f + 550.0f;
            float maxCullDist2 = maxCullDist * maxCullDist;

            sortList.clear();
            for (uint32_t i = 0; i < static_cast<uint32_t>(buildings.size()); ++i) {
                const auto& b = buildings[i];
                float dx = b.cx - focusX;
                float dy = b.cy - focusY;
                if (dx * dx + dy * dy > maxCullDist2) continue;

                float sx, sy2;
                if (!ProjectWithMat(vp, b.cx, b.cy, b.height * 0.5f * heightScale, vpX, vpY, vpW, vpH, sx, sy2)) continue;
                if (sx < vpX - 200.0f || sx > vpX + vpW + 200.0f || sy2 < vpY - 200.0f || sy2 > vpY + vpH + 200.0f) continue;

                float ex = b.cx - eX;
                float ey = b.cy - eY;
                float ez = (b.height * 0.35f * heightScale) - eZ;
                sortList.push_back({ i, ex * ex + ey * ey + ez * ez });
            }

            std::sort(sortList.begin(), sortList.end(), [](const SortItem& a, const SortItem& b) {
                return a.dist2 > b.dist2;
            });

            if (static_cast<int>(sortList.size()) > maxBuildings) {
                sortList.erase(sortList.begin(), sortList.end() - maxBuildings);
            }

            bldVerts.clear();
            edgeVerts.clear();

            D3DCOLOR edgeCol = (isDark && mapTheme) ? mapTheme->mapEdge : (isDark ? UI::RGBA(126, 148, 174, 92) : UI::RGBA(125, 138, 152, 85));
            D3DCOLOR spireCol = (isDark && mapTheme) ? UI::WithAlpha(mapTheme->accent, 0.72f) : (isDark ? UI::RGBA(218, 178, 86, 175) : UI::RGBA(96, 108, 124, 170));

            for (const auto& item : sortList) {
                const auto& b = buildings[item.idx];
                float ca = std::cos(b.yaw);
                float sa = std::sin(b.yaw);
                float hFull = b.height * heightScale;
                float hBoost = Clamp(b.height / 145.0f, 0.0f, 1.0f);

                // Architectural palette: subtly tinted by active GTA theme in Dark World Map!
                float baseR, baseG, baseB;
                if (isDark) {
                    float tr = mapTheme ? mapTheme->bldR : 52.0f;
                    float tg = mapTheme ? mapTheme->bldG : 60.0f;
                    float tb = mapTheme ? mapTheme->bldB : 72.0f;
                    baseR = tr + hBoost * 34.0f;
                    baseG = tg + hBoost * 40.0f;
                    baseB = tb + hBoost * 48.0f;
                    if (b.style == 2) { baseR += 6.0f; baseG += 2.0f; baseB -= 6.0f; }
                } else {
                    baseR = 224.0f - hBoost * 10.0f;
                    baseG = 230.0f - hBoost * 5.0f;
                    baseB = 236.0f + hBoost * 6.0f;
                    if (b.style == 2) { baseR -= 8.0f; baseG -= 8.0f; baseB -= 6.0f; }
                }

                bool wantEdges = drawEdges && (item.dist2 < (focusDist * 1.9f) * (focusDist * 1.9f));

                if (b.height > 62.0f && b.hx > 8.0f && b.hy > 8.0f) {
                    // SKYSCRAPER: Art-Deco 3-tier Manhattan setback + rooftop penthouse + spire!
                    float zMid = 0.5f + hFull * 0.66f;
                    float zTop = 0.5f + hFull;
                    EmitArchitecturalBox(b.cx, b.cy, b.hx, b.hy, 0.5f, zMid, ca, sa, eX, eY,
                                         baseR * 0.94f, baseG * 0.94f, baseB * 0.96f, isDark, bldAlpha, wantEdges, edgeCol);
                    EmitArchitecturalBox(b.cx, b.cy, b.hx * 0.68f, b.hy * 0.68f, zMid, zTop, ca, sa, eX, eY,
                                         baseR * 1.06f, baseG * 1.06f, baseB * 1.08f, isDark, bldAlpha, wantEdges, edgeCol);
                    float zCrown = zTop + std::min(16.0f, hFull * 0.12f);
                    EmitArchitecturalBox(b.cx, b.cy, b.hx * 0.34f, b.hy * 0.34f, zTop, zCrown, ca, sa, eX, eY,
                                         baseR * 1.15f, baseG * 1.15f, baseB * 1.18f, isDark, bldAlpha, wantEdges, edgeCol);
                    if (b.height > 105.0f) {
                        edgeVerts.push_back({ b.cx, b.cy, zCrown, spireCol });
                        edgeVerts.push_back({ b.cx, b.cy, zCrown + hFull * 0.18f, spireCol });
                    }
                } else if (b.height > 22.0f && b.hx > 6.5f && b.hy > 6.5f) {
                    float zTop = 0.5f + hFull;
                    EmitArchitecturalBox(b.cx, b.cy, b.hx, b.hy, 0.5f, zTop, ca, sa, eX, eY,
                                         baseR, baseG, baseB, isDark, bldAlpha, wantEdges, edgeCol);
                    // Recessed rooftop parapet deck + twin NYC penthouse / water-tower mechanical units!
                    EmitArchitecturalBox(b.cx, b.cy, b.hx * 0.84f, b.hy * 0.84f, zTop, zTop + 0.6f, ca, sa, eX, eY,
                                         baseR * 0.82f, baseG * 0.82f, baseB * 0.84f, isDark, bldAlpha, false, edgeCol);
                    float ox = b.hx * 0.22f, oy = b.hy * 0.18f;
                    float pcx = b.cx + ox * ca - oy * sa;
                    float pcy = b.cy + ox * sa + oy * ca;
                    float ph = std::min(6.5f, hFull * 0.17f);
                    EmitArchitecturalBox(pcx, pcy, b.hx * 0.36f, b.hy * 0.32f, zTop + 0.5f, zTop + ph, ca, sa, eX, eY,
                                         baseR * 1.12f, baseG * 1.12f, baseB * 1.14f, isDark, bldAlpha, wantEdges, edgeCol);
                    // Secondary HVAC / water tank unit on opposite roof corner
                    float ox2 = -b.hx * 0.28f, oy2 = -b.hy * 0.24f;
                    float pcx2 = b.cx + ox2 * ca - oy2 * sa;
                    float pcy2 = b.cy + ox2 * sa + oy2 * ca;
                    EmitArchitecturalBox(pcx2, pcy2, b.hx * 0.16f, b.hy * 0.16f, zTop + 0.5f, zTop + ph * 0.72f, ca, sa, eX, eY,
                                         baseR * 0.96f, baseG * 0.96f, baseB * 1.00f, isDark, bldAlpha, false, edgeCol);
                } else {
                    float zTop = 0.5f + hFull;
                    EmitArchitecturalBox(b.cx, b.cy, b.hx, b.hy, 0.5f, zTop, ca, sa, eX, eY,
                                         baseR, baseG, baseB, isDark, bldAlpha, wantEdges, edgeCol);
                    if (b.hx > 6.0f && b.hy > 6.0f && hFull > 4.0f) {
                        EmitArchitecturalBox(b.cx, b.cy, b.hx * 0.78f, b.hy * 0.78f, zTop, zTop + 0.7f, ca, sa, eX, eY,
                                             baseR * 0.86f, baseG * 0.86f, baseB * 0.88f, isDark, bldAlpha, false, edgeCol);
                    }
                }
            }

            // Iconic Landmark: 3D Statue of Happiness on Happiness Island (-607.6, -756.5)!
            {
                const float stX = -607.6f, stY = -756.5f;
                float sdx = stX - focusX, sdy = stY - focusY;
                float sCull = focusDist * 2.8f + 900.0f;
                if (sdx * sdx + sdy * sdy < sCull * sCull) {
                    const float hs = std::max(0.35f, heightScale);
                    const D3DCOLOR patEdge  = UI::RGBA(110, 240, 198, 175);
                    const D3DCOLOR stoneEdg = isDark ? UI::RGBA(185, 192, 200, 110) : UI::RGBA(110, 118, 126, 110);
                    const D3DCOLOR torchEdg = UI::RGBA(255, 220, 96, 235);
                    const float c0 = 1.0f, s0 = 0.0f;
                    const float c45 = 0.70710678f, s45 = 0.70710678f;

                    // Star-shaped Fort Wood base (two 45-deg rotated granite squares)
                    float sr = isDark ? 102.0f : 182.0f, sg = isDark ? 108.0f : 184.0f, sb = isDark ? 116.0f : 186.0f;
                    EmitArchitecturalBox(stX, stY, 26.0f, 26.0f, 0.5f, 13.0f * hs, c0,  s0,  eX, eY, sr, sg, sb, isDark, 252, true, stoneEdg);
                    EmitArchitecturalBox(stX, stY, 26.0f, 26.0f, 0.5f, 13.0f * hs, c45, s45, eX, eY, sr, sg, sb, isDark, 252, true, stoneEdg);

                    // Stepped Limestone Pedestal
                    float pr = isDark ? 132.0f : 206.0f, pg = isDark ? 134.0f : 204.0f, pb = isDark ? 130.0f : 196.0f;
                    EmitArchitecturalBox(stX, stY, 15.0f, 15.0f, 13.0f * hs, 24.0f * hs, c0, s0, eX, eY, pr, pg, pb, isDark, 252, true, stoneEdg);
                    EmitArchitecturalBox(stX, stY, 11.0f, 11.0f, 24.0f * hs, 44.0f * hs, c0, s0, eX, eY, pr * 1.05f, pg * 1.05f, pb * 1.05f, isDark, 252, true, stoneEdg);
                    EmitArchitecturalBox(stX, stY, 12.5f, 12.5f, 44.0f * hs, 47.5f * hs, c0, s0, eX, eY, pr * 1.12f, pg * 1.12f, pb * 1.10f, isDark, 252, true, stoneEdg);

                    // Oxidized Verdigris Copper-Green Statue of Happiness (stands out unmistakably!)
                    const float vr = 74.0f, vg = 210.0f, vb = 168.0f;
                    // Draped Robe & Torso
                    EmitArchitecturalBox(stX, stY, 7.8f, 7.2f, 47.5f * hs, 68.0f * hs, c0, s0, eX, eY, vr * 0.92f, vg * 0.92f, vb * 0.92f, isDark, 255, true, patEdge);
                    EmitArchitecturalBox(stX, stY, 6.2f, 5.2f, 68.0f * hs, 86.0f * hs, c0, s0, eX, eY, vr, vg, vb, isDark, 255, true, patEdge);
                    // Left Arm + Tablet
                    EmitArchitecturalBox(stX - 6.8f, stY + 1.5f, 2.8f, 3.6f, 70.0f * hs, 83.0f * hs, c0, s0, eX, eY, vr * 0.95f, vg * 0.95f, vb * 0.95f, isDark, 255, true, patEdge);
                    // Head & Crown
                    EmitArchitecturalBox(stX, stY, 3.6f, 3.6f, 86.0f * hs, 95.0f * hs, c0, s0, eX, eY, vr * 1.08f, vg * 1.08f, vb * 1.08f, isDark, 255, true, patEdge);
                    // Radiant 5-spike crown rays
                    for (int sp = 0; sp < 5; ++sp) {
                        float ang = (-60.0f + sp * 30.0f) * (UI::kPi / 180.0f);
                        edgeVerts.push_back({ stX, stY, 94.0f * hs, patEdge });
                        edgeVerts.push_back({ stX + std::sin(ang) * 7.5f, stY - std::cos(ang) * 2.5f, 100.0f * hs, patEdge });
                    }
                    // Raised Right Arm + Glowing Golden Torch!
                    EmitArchitecturalBox(stX + 6.4f, stY, 2.4f, 2.4f, 82.0f * hs, 108.0f * hs, c0, s0, eX, eY, vr * 1.05f, vg * 1.05f, vb * 1.05f, isDark, 255, true, patEdge);
                    EmitArchitecturalBox(stX + 6.4f, stY, 3.4f, 3.4f, 108.0f * hs, 117.0f * hs, c45, s45, eX, eY, 252.0f, 206.0f, 74.0f, isDark, 255, true, torchEdg);
                }
            }

            if (!bldVerts.empty()) {
                dev->SetTexture(0, nullptr);
                dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG1);
                dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_DIFFUSE);
                dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG1);
                dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_DIFFUSE);
                dev->SetFVF(kFvf3DColor);
                DrawTrisChunked(dev, bldVerts);

                if (!edgeVerts.empty()) {
                    DrawLinesChunked(dev, edgeVerts);
                }

                // CRITICAL FIX: Restore D3DTSS_ALPHAOP & COLOROP back to MODULATE so 2D text & PNGs NEVER turn into blobs!
                dev->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
                dev->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
                dev->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
                dev->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
                dev->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
                dev->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
            }
        }

        // X-Ray GPS Route Ribbon drawn cleanly on top of buildings so turns are NEVER hidden behind skyscrapers!
        if (drawGpsOnTop) {
            drawGpsPolyline(0.92f);
        }
    }

    // Update camera & handle mouse/keyboard input. Returns false if user pressed ESC to close.
    bool UpdateInput(float dt, float sw, float sh, float uiScale,
                     float mouseDx, float mouseDy, float mouseDz,
                     float playerX, float playerY,
                     const std::vector<MapMarker>& markers) {
        if (!isOpen) return true;
        dt = Clamp(dt, 0.001f, 0.05f);
        openAnim = std::min(1.0f, openAnim + dt * 5.0f);

        bool keyEsc = (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0;
        if (keyEsc && !prevKeyEsc) {
            prevKeyEsc = true;
            Close();
            return false;
        }
        prevKeyEsc = keyEsc;

        // TAB flips cleanly between MAP (0) and SETTINGS (1)!
        bool keyTab = (GetAsyncKeyState(VK_TAB) & 0x8000) != 0;
        if (keyTab && !prevKeyTab) {
            activeMenuPage = (activeMenuPage == 0) ? 1 : 0;
            draggingPan = false;
            draggingOrbit = false;
            if (activeMenuPage == 1) settingsMenu.SyncEdges();
        }
        prevKeyTab = keyTab;

        // Check top header clicks for MAP / SETTINGS tab switching
        float s = uiScale * (sh / 1080.0f);
        bool lmb = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
        bool rmb = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
        float topBarH = 60.0f * s;
        if (lmb && !prevLmb && cursorY <= topBarH) {
            float centerX = sw * 0.5f;
            if (cursorX >= centerX - 135.0f * s && cursorX < centerX - 5.0f * s) {
                activeMenuPage = 0;
                draggingPan = false;
            } else if (cursorX >= centerX + 5.0f * s && cursorX <= centerX + 150.0f * s) {
                activeMenuPage = 1;
                draggingPan = false;
                settingsMenu.SyncEdges();
            }
        }

        // When on SETTINGS page, only move cursor (settingsMenu handles clicks & keys in Render!)
        if (activeMenuPage == 1) {
            cursorX = Clamp(cursorX + mouseDx * 1.15f, 4.0f, sw - 4.0f);
            cursorY = Clamp(cursorY + mouseDy * 1.15f, 4.0f, sh - 4.0f);
            prevLmb = lmb;
            prevRmb = rmb;
            return true;
        }

        bool keyV = (GetAsyncKeyState('V') & 0x8000) != 0;
        if (keyV && !prevKeyV) {
            is2DView = !is2DView;
            targetCamPitch = is2DView ? 88.5f : 44.0f;
        }
        prevKeyV = keyV;

        bool keyC = (GetAsyncKeyState('C') & 0x8000) != 0;
        if (keyC && !prevKeyC) {
            targetCamX = playerX;
            targetCamY = playerY;
            targetCamYaw = 0.0f;
            targetCamDist = 850.0f;
        }
        prevKeyC = keyC;

        bool keyX = (GetAsyncKeyState('X') & 0x8000) != 0;
        if (keyX && !prevKeyX) {
            pendingClearWaypoint = true;
        }
        prevKeyX = keyX;

        float sbX = 16.0f * s;
        float sbY = 96.0f * s;
        float sbW = 54.0f * s;
        float sbBtnH = 50.0f * s;
        float sbH = sbBtnH * static_cast<float>(MarkerCategory::Count) + 12.0f * s;
        bool overSidebar = (cursorX >= sbX && cursorX <= sbX + sbW && cursorY >= sbY && cursorY <= sbY + sbH);

        if (lmb && !prevLmb) {
            if (overSidebar) {
                int idx = static_cast<int>((cursorY - (sbY + 6.0f * s)) / sbBtnH);
                if (idx >= 0 && idx < static_cast<int>(MarkerCategory::Count)) {
                    activeCategory = static_cast<MarkerCategory>(idx);
                }
                draggingPan = false;
            } else {
                draggingPan = true;
                dragAccumPx = 0.0f;
            }
        }
        if (!lmb && prevLmb) {
            if (draggingPan && dragAccumPx < 10.0f) {
                uint64_t nowMs = GetTickCount64();
                bool isDoubleClick = (nowMs - lastClickMs < 380) &&
                    (std::fabs(cursorX - lastClickX) < 18.0f && std::fabs(cursorY - lastClickY) < 18.0f);

                int hitMarker = -1;
                float bestDist = 26.0f * s;
                for (size_t i = 0; i < markers.size(); ++i) {
                    if (!MatchesFilter(markers[i].kind, activeCategory)) continue;
                    float mx, my;
                    if (ProjectWorldToScreen(markers[i].x, markers[i].y, markers[i].z + 18.0f, sw, sh, mx, my)) {
                        float d = std::hypot(mx - cursorX, my - cursorY);
                        if (d < bestDist) { bestDist = d; hitMarker = static_cast<int>(i); }
                    }
                }

                if (hitMarker >= 0 && isDoubleClick) {
                    pendingWpX = markers[hitMarker].x;
                    pendingWpY = markers[hitMarker].y;
                    hasPendingWaypoint = true;
                } else if (isDoubleClick) {
                    float wx, wy;
                    if (ScreenToWorldGround(cursorX, cursorY, sw, sh, wx, wy)) {
                        pendingWpX = Clamp(wx, worldMinX, worldMaxX);
                        pendingWpY = Clamp(wy, worldMinY, worldMaxY);
                        hasPendingWaypoint = true;
                    }
                }
                lastClickMs = nowMs;
                lastClickX = cursorX;
                lastClickY = cursorY;
            }
            draggingPan = false;
        }

        if (rmb && !prevRmb) draggingOrbit = true;
        if (!rmb) draggingOrbit = false;
        prevLmb = lmb;
        prevRmb = rmb;

        bool keySpace = ((GetAsyncKeyState(VK_SPACE) & 0x8000) != 0) || ((GetAsyncKeyState(VK_RETURN) & 0x8000) != 0);
        if (keySpace && !prevKeySpace && !overSidebar) {
            int hitMarker = -1;
            float bestDist = 28.0f * s;
            for (size_t i = 0; i < markers.size(); ++i) {
                if (!MatchesFilter(markers[i].kind, activeCategory)) continue;
                float mx, my;
                if (ProjectWorldToScreen(markers[i].x, markers[i].y, markers[i].z + 18.0f, sw, sh, mx, my)) {
                    float d = std::hypot(mx - cursorX, my - cursorY);
                    if (d < bestDist) { bestDist = d; hitMarker = static_cast<int>(i); }
                }
            }
            if (hitMarker >= 0) {
                pendingWpX = markers[hitMarker].x;
                pendingWpY = markers[hitMarker].y;
                hasPendingWaypoint = true;
            } else {
                float wx, wy;
                if (ScreenToWorldGround(cursorX, cursorY, sw, sh, wx, wy)) {
                    pendingWpX = Clamp(wx, worldMinX, worldMaxX);
                    pendingWpY = Clamp(wy, worldMinY, worldMaxY);
                    hasPendingWaypoint = true;
                }
            }
        }
        prevKeySpace = keySpace;

        // With corrected East-Right orientation:
        // Screen Right = (+cos(yaw), -sin(yaw)), Screen Up = (+sin(yaw), +cos(yaw))
        if (draggingPan) {
            dragAccumPx += std::hypot(mouseDx, mouseDy);
            float panScale = camDist * 0.00145f;
            float cy = std::cos(camYaw), sy = std::sin(camYaw);
            targetCamX += (-mouseDx * cy + mouseDy * sy) * panScale;
            targetCamY += ( mouseDx * sy + mouseDy * cy) * panScale;
        } else if (draggingOrbit) {
            targetCamYaw += mouseDx * 0.0045f;
            if (!is2DView) {
                targetCamPitch = Clamp(targetCamPitch + mouseDy * 0.18f, 24.0f, 82.0f);
            }
        } else {
            cursorX = Clamp(cursorX + mouseDx * 1.15f, 4.0f, sw - 4.0f);
            cursorY = Clamp(cursorY + mouseDy * 1.15f, 4.0f, sh - 4.0f);
        }

        if (std::fabs(mouseDz) > 0.1f) {
            float factor = (mouseDz > 0.0f) ? 0.86f : 1.16f;
            targetCamDist = Clamp(targetCamDist * factor, 180.0f, 4600.0f);
        }

        float panSpeed = camDist * 0.95f * dt;
        float cy = std::cos(camYaw), sy = std::sin(camYaw);
        if (GetAsyncKeyState('W') & 0x8000 || GetAsyncKeyState(VK_UP) & 0x8000) {
            targetCamX += sy * panSpeed; targetCamY += cy * panSpeed;
        }
        if (GetAsyncKeyState('S') & 0x8000 || GetAsyncKeyState(VK_DOWN) & 0x8000) {
            targetCamX -= sy * panSpeed; targetCamY -= cy * panSpeed;
        }
        if (GetAsyncKeyState('D') & 0x8000 || GetAsyncKeyState(VK_RIGHT) & 0x8000) {
            targetCamX += cy * panSpeed; targetCamY -= sy * panSpeed;
        }
        if (GetAsyncKeyState('A') & 0x8000 || GetAsyncKeyState(VK_LEFT) & 0x8000) {
            targetCamX -= cy * panSpeed; targetCamY += sy * panSpeed;
        }
        if (GetAsyncKeyState('Q') & 0x8000) targetCamYaw -= 1.6f * dt;
        if (GetAsyncKeyState('E') & 0x8000) targetCamYaw += 1.6f * dt;
        if (GetAsyncKeyState(VK_OEM_PLUS) & 0x8000 || GetAsyncKeyState(VK_ADD) & 0x8000) {
            targetCamDist = Clamp(targetCamDist * (1.0f - 1.2f * dt), 180.0f, 4600.0f);
        }
        if (GetAsyncKeyState(VK_OEM_MINUS) & 0x8000 || GetAsyncKeyState(VK_SUBTRACT) & 0x8000) {
            targetCamDist = Clamp(targetCamDist * (1.0f + 1.2f * dt), 180.0f, 4600.0f);
        }

        targetCamX = Clamp(targetCamX, worldMinX + 200.0f, worldMaxX - 200.0f);
        targetCamY = Clamp(targetCamY, worldMinY + 200.0f, worldMaxY - 200.0f);

        float k = 1.0f - std::exp(-12.0f * dt);
        camX     += (targetCamX - camX) * k;
        camY     += (targetCamY - camY) * k;
        camDist  += (targetCamDist - camDist) * k;
        camYaw   += (targetCamYaw - camYaw) * k;
        camPitch += (targetCamPitch - camPitch) * k;

        return true;
    }

    // =========================================================================
    // FULL-SCREEN INTERACTIVE 3D WORLD MAP + MOD SETTINGS MENU (THEMED!)
    // =========================================================================
    void Render(UI::Renderer& gfx, HudConfig& cfg, float dt, float mouseDz,
                float playerX, float playerY, float playerHeadingDeg,
                bool hasWaypoint, float wpX, float wpY,
                const std::vector<GpsPoint2D>& gpsRoute,
                const std::vector<MapMarker>& markers,
                uint32_t wantedLevel, bool showCopBlips, float wantedCenterX, float wantedCenterY, float wantedRadius,
                const std::vector<PoliceBlip3D>& copUnits, float animSec,
                const std::string& clockText,
                const std::string& playerZone) {
        if (!isOpen || !gfx.device) return;

        float sw = gfx.screenW;
        float sh = gfx.screenH;
        float s  = cfg.uiScale * (sh / 1080.0f);
        bool useMph = cfg.useMph;

        // Active GTA Series Theme Palette (chosen in Settings -> Map & Menu Color Theme!)
        const auto& th = GetGtaTheme(cfg.mapThemePreset);
        const D3DCOLOR kGta4Gold   = th.accent;
        const D3DCOLOR kGta4Panel  = th.panel;
        const D3DCOLOR kGta4Border = UI::RGBA(255, 255, 255, 34);
        const D3DCOLOR kGta4White  = th.textMain;
        const D3DCOLOR kGta4Muted  = th.textMuted;

        auto drawTopBarAndCursor = [&](bool onSettings) {
            float barH = 60.0f * s;
            gfx.DrawGradientRectV(0.0f, 0.0f, sw, barH, th.bgTop, th.panel);
            gfx.DrawRect(0.0f, barH - 1.2f * s, sw, 1.2f * s, kGta4Border);

            if (!clockText.empty()) {
                gfx.DrawText(clockText, 22.0f * s, 18.0f * s, UI::FontStyle::CoolveticaBold, 20.0f * s, kGta4White, UI::Align::Left, true);
            }

            float centerX = sw * 0.5f;
            float mapTabCx = centerX - 66.0f * s;
            float setTabCx = centerX + 74.0f * s;

            // Left of tabs: LIBERTY CITY
            gfx.DrawText("LIBERTY CITY", centerX - 154.0f * s, 16.0f * s, UI::FontStyle::BebasCaps, 25.0f * s, kGta4Muted, UI::Align::Right, false);

            // Clickable MAP Tab
            gfx.DrawText(is2DView ? "2D MAP" : "3D MAP", mapTabCx, 13.0f * s, UI::FontStyle::BebasCaps, 30.0f * s,
                         onSettings ? kGta4Muted : kGta4Gold, UI::Align::Center, false);
            if (!onSettings) gfx.DrawRect(mapTabCx - 42.0f * s, barH - 3.0f * s, 84.0f * s, 3.0f * s, kGta4Gold);

            // Clickable SETTINGS Tab
            gfx.DrawText("SETTINGS", setTabCx, 13.0f * s, UI::FontStyle::BebasCaps, 30.0f * s,
                         onSettings ? kGta4Gold : kGta4Muted, UI::Align::Center, false);
            if (onSettings) gfx.DrawRect(setTabCx - 48.0f * s, barH - 3.0f * s, 96.0f * s, 3.0f * s, kGta4Gold);

            // Right of tabs: District Name
            if (!playerZone.empty()) {
                gfx.DrawText(playerZone, centerX + 166.0f * s, 16.0f * s, UI::FontStyle::BebasCaps, 25.0f * s, kGta4Muted, UI::Align::Left, false);
            }

            // Right edge hint
            if (onSettings) {
                gfx.DrawText("TAB  ->  3D MAP", sw - 24.0f * s, 20.0f * s,
                             UI::FontStyle::CoolveticaBold, 14.5f * s, kGta4Gold, UI::Align::Right, false);
            } else {
                static const char* kCatNames[6] = { "ALL MARKERS", "MISSIONS", "GAS STATIONS", "VEHICLES & REPAIR", "GUN SHOPS", "SAFEHOUSES & SHOPS" };
                gfx.DrawText(std::string(kCatNames[static_cast<int>(activeCategory)]) + "   •   TAB SETTINGS", sw - 24.0f * s, 20.0f * s,
                             UI::FontStyle::CoolveticaBold, 14.5f * s, kGta4Muted, UI::Align::Right, false);
            }

            // Crisp Vector Mouse Cursor
            float cx = cursorX, cy = cursorY;
            float cs = 17.0f * s;
            gfx.DrawTriangle(cx + 1.5f, cy + 1.5f, cx + 1.5f, cy + cs + 1.5f, cx + cs * 0.72f + 1.5f, cy + cs * 0.72f + 1.5f, UI::RGBA(0, 0, 0, 140));
            gfx.DrawTriangle(cx - 1.0f, cy - 1.0f, cx - 1.0f, cy + cs + 1.5f, cx + cs * 0.76f + 1.0f, cy + cs * 0.74f + 1.0f, UI::RGBA(14, 16, 20, 245));
            gfx.DrawTriangle(cx + 0.5f, cy + 1.0f, cx + 0.5f, cy + cs - 1.5f, cx + cs * 0.66f, cy + cs * 0.68f, kGta4White);
        };

        // If on SETTINGS page, render the GTA 6-style Settings Menu + Top Bar + Cursor!
        if (activeMenuPage == 1) {
            settingsMenu.UpdateAndRender(gfx, cfg, dt, cursorX, cursorY, mouseDz);
            drawTopBarAndCursor(true);
            return;
        }

        // 1) Deep Themed Liberty City Harbor Backdrop
        gfx.DrawRect(0.0f, 0.0f, sw, sh, th.mapWater);

        // 2) Compute 3D Camera Matrices (East = Right, North = Up!)
        float pitchRad = camPitch * (UI::kPi / 180.0f);
        float cp = std::cos(pitchRad);
        float sp = std::sin(pitchRad);
        float sy = std::sin(camYaw);
        float cy = std::cos(camYaw);

        eyeX = camX - sy * cp * camDist;
        eyeY = camY - cy * cp * camDist;
        eyeZ = std::max(30.0f, sp * camDist);

        float upX = (camPitch > 84.0f) ? sy : 0.0f;
        float upY = (camPitch > 84.0f) ? cy : 0.0f;
        float upZ = (camPitch > 84.0f) ? 0.0f : 1.0f;

        viewMat = MatLookAtMap(eyeX, eyeY, eyeZ, camX, camY, 0.0f, upX, upY, upZ);
        projMat = MatPerspectiveFovLH(44.0f * (UI::kPi / 180.0f), sw / std::max(sh, 1.0f), 12.0f, 16000.0f);
        vpMat   = MatMul(viewMat, projMat);

        float gpsW = Clamp(850.0f / std::max(camDist, 180.0f) * 3.8f * s, 2.5f * s, 8.0f * s);
        Render3DTerrainAndBuildings(gfx, true, 0.0f, 0.0f, sw, sh,
                                    viewMat, projMat, vpMat,
                                    eyeX, eyeY, eyeZ,
                                    camX, camY, camDist, camPitch,
                                    2200, true, 1.0f, 248, true, gpsRoute, gpsW, kGta4Gold, &th);

        // 2b) Flashing LCPD Wanted Search Radius & Live Police Units on 3D World Map!
        if (wantedLevel > 0 && wantedRadius > 10.0f) {
            bool redPhase = (std::fmod(animSec * 3.2f, 2.0f) < 1.0f);
            D3DCOLOR ringCol = redPhase ? UI::RGBA(238, 42, 62, 220) : UI::RGBA(46, 128, 255, 220);
            D3DCOLOR fillCol = redPhase ? UI::RGBA(238, 42, 62, 34)  : UI::RGBA(46, 128, 255, 34);
            const int kSegs = 48;
            float prevSx = 0, prevSy = 0;
            bool prevOk = false;
            float cSx = 0, cSy = 0;
            bool cOk = ProjectWorldToScreen(wantedCenterX, wantedCenterY, 2.0f, sw, sh, cSx, cSy);
            for (int i = 0; i <= kSegs; ++i) {
                float ang = (static_cast<float>(i) / static_cast<float>(kSegs)) * (2.0f * UI::kPi);
                float wx = wantedCenterX + std::cos(ang) * wantedRadius;
                float wy = wantedCenterY + std::sin(ang) * wantedRadius;
                float sx = 0, sy2 = 0;
                bool ok = ProjectWorldToScreen(wx, wy, 2.0f, sw, sh, sx, sy2);
                if (ok && prevOk) {
                    if (cOk) gfx.DrawTriangle(cSx, cSy, prevSx, prevSy, sx, sy2, fillCol);
                    gfx.DrawLine(prevSx, prevSy, sx, sy2, 2.8f * s, ringCol);
                }
                prevSx = sx; prevSy = sy2; prevOk = ok;
            }
            if (showCopBlips) {
                for (size_t i = 0; i < copUnits.size(); ++i) {
                    float sx = 0, sy2 = 0;
                    if (!ProjectWorldToScreen(copUnits[i].x, copUnits[i].y, copUnits[i].z + 10.0f, sw, sh, sx, sy2)) continue;
                    bool cRed = (((static_cast<int>(i) & 1) == 0) ? redPhase : !redPhase);
                    D3DCOLOR cCol = cRed ? UI::RGBA(248, 48, 66, 255) : UI::RGBA(56, 138, 255, 255);
                    if (copUnits[i].isAir) {
                        gfx.DrawCircle(sx, sy2, 11.0f * s, UI::RGBA(10, 14, 20, 225), 16);
                        gfx.DrawHeliIcon(sx, sy2, 16.0f * s, cCol, animSec * 12.0f);
                    } else {
                        gfx.DrawCircle(sx, sy2, 8.0f * s, UI::WithAlpha(cCol, 0.35f), 14);
                        gfx.DrawCircle(sx, sy2, 5.2f * s, UI::RGBA(10, 12, 16, 235), 14);
                        gfx.DrawCircle(sx, sy2, 3.8f * s, cCol, 14);
                    }
                }
            }
        }

        float heightScale = Clamp((88.5f - camPitch) / 38.0f, 0.03f, 1.0f);

        // 3) Projected 2D Map Markers (Native GTA IV Color Scheme!)
        int hoveredIdx = -1;
        float hoveredSx = 0.0f, hoveredSy = 0.0f;
        float bestHoverDist = 26.0f * s;

        for (size_t i = 0; i < markers.size(); ++i) {
            const auto& m = markers[i];
            if (!MatchesFilter(m.kind, activeCategory)) continue;
            float sx = 0.0f, sy2 = 0.0f;
            if (!ProjectWorldToScreen(m.x, m.y, m.z + 18.0f * heightScale, sw, sh, sx, sy2)) continue;
            if (sx < -40.0f || sx > sw + 40.0f || sy2 < -40.0f || sy2 > sh + 40.0f) continue;

            float d = std::hypot(sx - cursorX, sy2 - cursorY);
            if (d < bestHoverDist) {
                bestHoverDist = d;
                hoveredIdx = static_cast<int>(i);
                hoveredSx = sx;
                hoveredSy = sy2;
            }
        }

        for (size_t i = 0; i < markers.size(); ++i) {
            const auto& m = markers[i];
            if (!MatchesFilter(m.kind, activeCategory)) continue;
            float sx = 0.0f, sy2 = 0.0f;
            if (!ProjectWorldToScreen(m.x, m.y, m.z + 18.0f * heightScale, sw, sh, sx, sy2)) continue;
            if (sx < -40.0f || sx > sw + 40.0f || sy2 < -40.0f || sy2 > sh + 40.0f) continue;

            bool isHov = (static_cast<int>(i) == hoveredIdx);
            float pinR = (isHov ? 16.0f : 12.5f) * s;

            // Ground shadow
            gfx.DrawCircle(sx, sy2 + pinR * 0.92f, pinR * 0.55f, UI::RGBA(0, 0, 0, 120), 14);

            // Classic GTA IV Matte Charcoal + Crisp Icon / Accent Badge
            D3DCOLOR bgCol = UI::RGBA(24, 28, 34, 242);
            D3DCOLOR iconCol = kGta4White;
            D3DCOLOR rimCol  = isHov ? kGta4Gold : UI::RGBA(255, 255, 255, 90);

            if (m.kind == MarkerKind::Mission) {
                bgCol   = UI::RGBA(236, 238, 242, 250);
                iconCol = UI::RGBA(14, 16, 20, 255);
                if (m.letter == '!') { bgCol = kGta4Gold; iconCol = UI::RGBA(14, 16, 20, 255); }
            } else if (m.kind == MarkerKind::GasStation) {
                bgCol   = UI::RGBA(26, 24, 18, 245);
                iconCol = kGta4Gold;
                rimCol  = isHov ? kGta4White : UI::RGBA(228, 178, 66, 170);
            } else if (m.kind == MarkerKind::PersonalCar) {
                bgCol   = UI::RGBA(18, 30, 38, 248);
                iconCol = UI::RGBA(98, 212, 245, 255);
                rimCol  = isHov ? kGta4White : UI::RGBA(98, 212, 245, 190);
            } else if (m.kind == MarkerKind::GunShop) {
                bgCol   = UI::RGBA(26, 28, 32, 245);
                iconCol = UI::RGBA(232, 235, 240, 255);
                rimCol  = isHov ? kGta4Gold : UI::RGBA(190, 196, 204, 140);
            } else if (m.kind == MarkerKind::Safehouse) {
                bgCol   = UI::RGBA(20, 32, 24, 245);
                iconCol = UI::RGBA(118, 208, 138, 255);
                rimCol  = isHov ? kGta4White : UI::RGBA(118, 208, 138, 165);
            } else if (m.kind == MarkerKind::PayNSpray) {
                bgCol   = UI::RGBA(22, 28, 38, 245);
                iconCol = UI::RGBA(136, 184, 238, 255);
                rimCol  = isHov ? kGta4White : UI::RGBA(136, 184, 238, 155);
            } else if (m.kind == MarkerKind::Clothing) {
                bgCol   = UI::RGBA(26, 28, 32, 242);
                iconCol = UI::RGBA(218, 222, 228, 255);
            } else if (m.kind == MarkerKind::Race) {
                bgCol   = UI::RGBA(32, 24, 18, 245);
                iconCol = UI::RGBA(238, 156, 76, 255);
                rimCol  = isHov ? kGta4White : UI::RGBA(238, 156, 76, 165);
            }

            gfx.DrawTriangle(sx - pinR * 0.45f, sy2 + pinR * 0.45f,
                             sx + pinR * 0.45f, sy2 + pinR * 0.45f,
                             sx, sy2 + pinR * 1.12f, rimCol);
            gfx.DrawRoundedRect(sx - pinR - 1.4f * s, sy2 - pinR - 1.4f * s, (pinR + 1.4f * s) * 2.0f, (pinR + 1.4f * s) * 2.0f,
                                5.0f * s, rimCol, 8);
            gfx.DrawRoundedRect(sx - pinR, sy2 - pinR, pinR * 2.0f, pinR * 2.0f, 4.2f * s, bgCol, 8);

            float icoSz = pinR * 1.25f;
            if (m.kind == MarkerKind::GasStation)       gfx.DrawFuelPumpIcon(sx, sy2, icoSz, iconCol);
            else if (m.kind == MarkerKind::PersonalCar) gfx.DrawCarBodyIcon(sx, sy2, icoSz, iconCol);
            else if (m.kind == MarkerKind::GunShop)     gfx.DrawPistolIcon(sx, sy2, icoSz, iconCol);
            else if (m.kind == MarkerKind::Safehouse)   gfx.DrawHomeIcon(sx, sy2, icoSz, iconCol);
            else if (m.kind == MarkerKind::PayNSpray)   gfx.DrawSprayWrenchIcon(sx, sy2, icoSz, iconCol);
            else if (m.kind == MarkerKind::Clothing)    gfx.DrawShirtIcon(sx, sy2, icoSz, iconCol);
            else if (m.kind == MarkerKind::Race)        gfx.DrawFlagIcon(sx, sy2, icoSz, iconCol);
            else if (m.letter != 0) {
                char txt[2] = { m.letter, 0 };
                gfx.DrawText(txt, sx, sy2 - 8.5f * s, UI::FontStyle::CoolveticaBold, 15.0f * s, iconCol, UI::Align::Center, false);
            } else {
                gfx.DrawCircle(sx, sy2, pinR * 0.35f, iconCol, 12);
            }
        }

        // 4) Active Waypoint Pin (GTA IV Gold/Amber Pin!)
        if (hasWaypoint) {
            float wx, wy;
            if (ProjectWorldToScreen(wpX, wpY, 12.0f * heightScale, sw, sh, wx, wy)) {
                float r = 13.5f * s;
                gfx.DrawCircle(wx, wy + r * 0.55f, r * 0.85f, UI::RGBA(228, 178, 66, 75), 18);
                gfx.DrawPinIcon(wx, wy - r * 0.2f, r * 2.2f, kGta4Gold);
                gfx.DrawCircle(wx, wy - r * 0.45f, r * 0.34f, UI::RGBA(16, 18, 22, 255), 12);
            }
        }

        // 5) Niko's Live Player Arrow (Classic GTA IV Crisp White Arrow on Charcoal Ring)
        {
            float px, py;
            if (ProjectWorldToScreen(playerX, playerY, 14.0f * heightScale, sw, sh, px, py)) {
                float r = 16.0f * s;
                gfx.DrawCircle(px, py, r * 1.45f, UI::RGBA(228, 178, 66, 48), 24);
                gfx.DrawCircle(px, py, r + 2.0f * s, UI::RGBA(240, 242, 246, 240), 24);
                gfx.DrawCircle(px, py, r, UI::RGBA(18, 21, 26, 245), 24);

                float relDeg = playerHeadingDeg - camYaw * (180.0f / UI::kPi);
                float rad = (relDeg - 90.0f) * (UI::kPi / 180.0f);
                float ca = std::cos(rad), sa = std::sin(rad);
                float tip = r * 0.66f, back = -r * 0.46f, wing = r * 0.46f;
                gfx.DrawTriangle(px + ca * tip, py + sa * tip,
                                 px + ca * back - sa * wing, py + sa * back + ca * wing,
                                 px + ca * back + sa * wing, py + sa * back - ca * wing, kGta4White);
            }
        }

        // 6) Hovered Marker Tooltip Card (GTA IV Matte Charcoal + Gold Accent)
        if (hoveredIdx >= 0) {
            const auto& m = markers[hoveredIdx];
            float distM = std::hypot(m.x - playerX, m.y - playerY);
            char distBuf[48]{};
            if (useMph) {
                float miles = distM / 1609.344f;
                if (miles < 0.2f) std::snprintf(distBuf, sizeof(distBuf), "%d FT", static_cast<int>(distM * 3.28084f));
                else std::snprintf(distBuf, sizeof(distBuf), "%.2f MI", miles);
            } else {
                if (distM < 1000.0f) std::snprintf(distBuf, sizeof(distBuf), "%d M", static_cast<int>(distM));
                else std::snprintf(distBuf, sizeof(distBuf), "%.2f KM", distM / 1000.0f);
            }
            std::string sub = std::string(distBuf) + "  •  DBL-CLICK TO SET GPS";
            float w1 = gfx.MeasureTextWidth(m.label, UI::FontStyle::BebasCaps, 22.0f * s);
            float w2 = gfx.MeasureTextWidth(sub, UI::FontStyle::Coolvetica, 13.0f * s);
            float cardW = std::max(w1, w2) + 28.0f * s;
            float cardH = 52.0f * s;
            float cx = Clamp(hoveredSx + 22.0f * s, 90.0f * s, sw - cardW - 18.0f * s);
            float cy = Clamp(hoveredSy - cardH * 0.5f, 76.0f * s, sh - cardH - 80.0f * s);

            gfx.DrawRoundedRect(cx, cy, cardW, cardH, 6.0f * s, kGta4Panel, 10);
            gfx.DrawRoundedRectOutline(cx, cy, cardW, cardH, 6.0f * s, kGta4Border, 1.2f * s, 10);
            gfx.DrawRect(cx, cy + 8.0f * s, 3.0f * s, cardH - 16.0f * s, kGta4Gold);
            gfx.DrawText(m.label, cx + 14.0f * s, cy + 7.0f * s, UI::FontStyle::BebasCaps, 21.0f * s, kGta4White, UI::Align::Left, false);
            gfx.DrawText(sub, cx + 14.0f * s, cy + 31.0f * s, UI::FontStyle::Coolvetica, 12.5f * s, kGta4Muted, UI::Align::Left, false);
        }

        // 7) Left Category Filter Sidebar (Themed!)
        {
            float sbX = 16.0f * s;
            float sbY = 96.0f * s;
            float sbW = 54.0f * s;
            float sbBtnH = 50.0f * s;
            float sbH = sbBtnH * static_cast<float>(MarkerCategory::Count) + 12.0f * s;

            gfx.DrawRoundedRect(sbX, sbY, sbW, sbH, 6.0f * s, kGta4Panel, 10);
            gfx.DrawRoundedRectOutline(sbX, sbY, sbW, sbH, 6.0f * s, kGta4Border, 1.2f * s, 10);

            for (int i = 0; i < static_cast<int>(MarkerCategory::Count); ++i) {
                float by = sbY + 6.0f * s + i * sbBtnH;
                float cx = sbX + sbW * 0.5f;
                float cy = by + sbBtnH * 0.5f;
                bool active = (static_cast<int>(activeCategory) == i);
                bool hov = (cursorX >= sbX && cursorX <= sbX + sbW && cursorY >= by && cursorY < by + sbBtnH);

                if (active) {
                    gfx.DrawRoundedRect(sbX + 5.0f * s, by + 4.0f * s, sbW - 10.0f * s, sbBtnH - 8.0f * s, 4.5f * s, kGta4White, 8);
                    gfx.DrawRect(sbX, by + 10.0f * s, 3.5f * s, sbBtnH - 20.0f * s, kGta4Gold);
                } else if (hov) {
                    gfx.DrawRoundedRect(sbX + 5.0f * s, by + 4.0f * s, sbW - 10.0f * s, sbBtnH - 8.0f * s, 4.5f * s, UI::RGBA(255, 255, 255, 28), 8);
                }

                D3DCOLOR icoCol = active ? UI::RGBA(15, 18, 23, 255) : UI::RGBA(210, 216, 224, 225);
                float sz = 22.0f * s;
                if (i == 0)      gfx.DrawPinIcon(cx, cy, sz, icoCol);
                else if (i == 1) gfx.DrawStar(cx, cy, sz * 0.50f, sz * 0.22f, icoCol, icoCol, true);
                else if (i == 2) gfx.DrawFuelPumpIcon(cx, cy, sz, icoCol);
                else if (i == 3) gfx.DrawCarBodyIcon(cx, cy, sz, icoCol);
                else if (i == 4) gfx.DrawPistolIcon(cx, cy, sz, icoCol);
                else if (i == 5) gfx.DrawHomeIcon(cx, cy, sz, icoCol);
            }
        }

        // 8) Bottom-Right Control Legend (Themed!)
        {
            struct HintItem { const char* label; const char* key; };
            const HintItem hints[6] = {
                { "SETTINGS",      "TAB" },
                { "RECENTER",      "C" },
                { is2DView ? "3D VIEW" : "2D VIEW", "V" },
                { "SET WAYPOINT",  "SPACE" },
                { "CLEAR GPS",     "X" },
                { "EXIT",          "M / ESC" }
            };
            float rx = sw - 24.0f * s;
            float y = sh - 38.0f * s;
            for (int i = 5; i >= 0; --i) {
                float kw = gfx.MeasureTextWidth(hints[i].key, UI::FontStyle::CoolveticaBold, 13.0f * s) + 16.0f * s;
                float kh = 24.0f * s;
                float kx = rx - kw;
                float ky = y - kh * 0.5f;

                gfx.DrawRoundedRect(kx, ky, kw, kh, 4.0f * s, kGta4Panel, 8);
                gfx.DrawRoundedRectOutline(kx, ky, kw, kh, 4.0f * s, UI::WithAlpha(kGta4Gold, 0.72f), 1.1f * s, 8);
                gfx.DrawText(hints[i].key, kx + kw * 0.5f, ky + 4.0f * s, UI::FontStyle::CoolveticaBold, 13.0f * s, kGta4White, UI::Align::Center, false);

                gfx.DrawText(hints[i].label, kx - 10.0f * s, ky + 2.5f * s, UI::FontStyle::BebasCaps, 19.0f * s, kGta4White, UI::Align::Right, true);
                y -= 32.0f * s;
            }

            gfx.DrawText("LEFT-DRAG PAN  •  RIGHT-DRAG ORBIT  •  SCROLL ZOOM  •  DBL-CLICK SET DESTINATION",
                         24.0f * s, sh - 34.0f * s, UI::FontStyle::Coolvetica, 13.5f * s, kGta4Muted, UI::Align::Left, true);
        }

        // 9) Shared Top Bar + Crisp Vector Mouse Cursor (with clickable 3D MAP | SETTINGS tabs!)
        drawTopBarAndCursor(false);
    }

    // =========================================================================
    // LIVE 3D MINIMAP RENDERER (Offscreen RT -> 100% Pixel-Perfect Rounded Corners!)
    // =========================================================================
    void RenderMinimap3D(UI::Renderer& gfx, float radX, float radY, float radW, float radH, float cornerR,
                         bool isDay, bool isExpanded, float zoomOutEase, float speedMs,
                         float playerX, float playerY, float camHeadingDeg, float playerHeadingDeg,
                         bool hasWaypoint, float wpX, float wpY,
                         const std::vector<GpsPoint2D>& gpsRoute,
                         const std::vector<MapMarker>& markers,
                         uint32_t wantedLevel, bool showCopBlips, float wantedCenterX, float wantedCenterY, float wantedRadius,
                         const std::vector<PoliceBlip3D>& copUnits, float animSec) {
        IDirect3DDevice9* dev = gfx.device;
        if (!dev || radW < 20.0f || radH < 20.0f) return;

        // Lazily create lightweight 512x384 RenderTarget (0.75 MB VRAM, released cleanly in OnLostDevice!)
        if (!miniRT) {
            if (FAILED(dev->CreateTexture(kMiniRtW, kMiniRtH, 1, D3DUSAGE_RENDERTARGET,
                                          D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &miniRT, nullptr)) || !miniRT) {
                return;
            }
        }

        IDirect3DSurface9* rtSurf = nullptr;
        if (FAILED(miniRT->GetSurfaceLevel(0, &rtSurf)) || !rtSurf) return;

        IDirect3DSurface9* oldRt = nullptr;
        dev->GetRenderTarget(0, &oldRt);
        IDirect3DSurface9* oldDs = nullptr;
        dev->GetDepthStencilSurface(&oldDs);
        D3DVIEWPORT9 oldVp{};
        dev->GetViewport(&oldVp);

        // CRITICAL D3D9 FIX: Unbind GTA IV's full-screen DepthStencil surface BEFORE binding 512x384 miniRT!
        // Leaving a mismatched DepthStencil bound while switching RenderTargets causes driver/ENB/DXVK crashes!
        dev->SetDepthStencilSurface(nullptr);

        // Render entire 3D Minimap cleanly into miniRT (512x384)!
        if (SUCCEEDED(dev->SetRenderTarget(0, rtSurf))) {
            D3DVIEWPORT9 rtVp{ 0, 0, static_cast<DWORD>(kMiniRtW), static_cast<DWORD>(kMiniRtH), 0.0f, 1.0f };
            dev->SetViewport(&rtVp);

            const float rwF = static_cast<float>(kMiniRtW);
            const float rhF = static_cast<float>(kMiniRtH);
            bool isDark = !isDay;

            // 1) Ocean backdrop respecting Day/Night Light & Dark mode
            D3DCOLOR oceanCol = isDark ? UI::RGBA(13, 21, 30, 255) : UI::RGBA(122, 184, 198, 255);
            gfx.DrawRect(0.0f, 0.0f, rwF, rhF, oceanCol);

            // 2) Camera aligned to GTA IV's minimap heading at 58-66 deg navigation angle
            //    Supports BOTH Left-Alt expanded minimap AND 'T' key radar zoom-out!
            float yawRad    = camHeadingDeg * (UI::kPi / 180.0f);
            float basePitch = isExpanded ? 64.0f : 58.0f;
            float pitchDeg  = basePitch + (66.0f - basePitch) * zoomOutEase;
            float pitchRad  = pitchDeg * (UI::kPi / 180.0f);
            float speedZoom = Clamp(speedMs * 2.4f, 0.0f, 95.0f);
            float baseDist  = (isExpanded ? 330.0f : 185.0f) + speedZoom;
            float dist      = baseDist + zoomOutEase * 240.0f;

            float sy = std::sin(yawRad), cy = std::cos(yawRad);
            float lookAhead = dist * 0.22f;
            float tgtX = playerX + sy * lookAhead;
            float tgtY = playerY + cy * lookAhead;

            float cp = std::cos(pitchRad), sp = std::sin(pitchRad);
            float eX = tgtX - sy * cp * dist;
            float eY = tgtY - cy * cp * dist;
            float eZ = std::max(25.0f, sp * dist);

            Mat4 mView = MatLookAtMap(eX, eY, eZ, tgtX, tgtY, 0.0f, 0.0f, 0.0f, 1.0f);
            Mat4 mProj = MatPerspectiveFovLH(44.0f * (UI::kPi / 180.0f), radW / std::max(1.0f, radH), 8.0f, 6000.0f);
            Mat4 mVp   = MatMul(mView, mProj);

            // SOLID opaque architectural 3D buildings (road-cleared!) + crisp X-Ray GPS Route ON TOP!
            D3DCOLOR gpsCol = isDark ? UI::RGBA(244, 192, 68, 255) : UI::RGBA(232, 148, 20, 255);
            Render3DTerrainAndBuildings(gfx, isDark, 0.0f, 0.0f, rwF, rhF,
                                        mView, mProj, mVp,
                                        eX, eY, eZ, tgtX, tgtY, dist, pitchDeg,
                                        340, true, 0.54f, 250, true, gpsRoute, isExpanded ? 7.0f : 6.4f, gpsCol);

            // 2b) Flashing LCPD Wanted Search Radius & Live Police Cars / Helicopters on 3D Minimap!
            const float rtScale = rwF / std::max(120.0f, radW);
            if (wantedLevel > 0 && wantedRadius > 10.0f) {
                bool redPhase = (std::fmod(animSec * 3.6f, 2.0f) < 1.0f);
                D3DCOLOR ringCol = redPhase ? UI::RGBA(242, 44, 66, 235) : UI::RGBA(48, 134, 255, 235);
                D3DCOLOR fillCol = redPhase ? UI::RGBA(242, 44, 66, 36)  : UI::RGBA(48, 134, 255, 36);
                const int kSegs = 40;
                float prevSx = 0, prevSy = 0;
                bool prevOk = false;
                float cSx = 0, cSy = 0;
                bool cOk = ProjectWithMat(mVp, wantedCenterX, wantedCenterY, 2.5f, 0.0f, 0.0f, rwF, rhF, cSx, cSy);
                for (int i = 0; i <= kSegs; ++i) {
                    float ang = (static_cast<float>(i) / static_cast<float>(kSegs)) * (2.0f * UI::kPi);
                    float wx = wantedCenterX + std::cos(ang) * wantedRadius;
                    float wy = wantedCenterY + std::sin(ang) * wantedRadius;
                    float sx = 0, sy2 = 0;
                    bool ok = ProjectWithMat(mVp, wx, wy, 2.5f, 0.0f, 0.0f, rwF, rhF, sx, sy2);
                    if (ok && prevOk) {
                        if (cOk) gfx.DrawTriangle(cSx, cSy, prevSx, prevSy, sx, sy2, fillCol);
                        gfx.DrawLine(prevSx, prevSy, sx, sy2, 3.6f * rtScale, ringCol);
                    }
                    prevSx = sx; prevSy = sy2; prevOk = ok;
                }

                if (showCopBlips) {
                    for (size_t i = 0; i < copUnits.size(); ++i) {
                        float sx = 0, sy2 = 0;
                        if (!ProjectWithMat(mVp, copUnits[i].x, copUnits[i].y, copUnits[i].z + 8.0f,
                                            0.0f, 0.0f, rwF, rhF, sx, sy2)) continue;
                        if (sx < -24.0f || sx > rwF + 24.0f || sy2 < -24.0f || sy2 > rhF + 24.0f) continue;
                        bool cRed = (((static_cast<int>(i) & 1) == 0) ? redPhase : !redPhase);
                        D3DCOLOR cCol = cRed ? UI::RGBA(252, 48, 68, 255) : UI::RGBA(56, 142, 255, 255);
                        if (copUnits[i].isAir) {
                            gfx.DrawCircle(sx, sy2, 9.5f * rtScale, UI::RGBA(10, 14, 20, 235), 16);
                            gfx.DrawHeliIcon(sx, sy2, 14.5f * rtScale, cCol, animSec * 14.0f);
                        } else if (copUnits[i].isOnFoot) {
                            // On-foot cop blip: crisp flashing red/blue dot like 2D minimap
                            gfx.DrawCircle(sx, sy2, 6.4f * rtScale, UI::WithAlpha(cCol, 0.34f), 12);
                            gfx.DrawCircle(sx, sy2, 4.6f * rtScale, UI::RGBA(8, 10, 14, 245), 12);
                            gfx.DrawCircle(sx, sy2, 3.3f * rtScale, cCol, 12);
                        } else {
                            // Cop car blip: slightly larger flashing red/blue beacon
                            gfx.DrawCircle(sx, sy2, 9.4f * rtScale, UI::WithAlpha(cCol, 0.42f), 14);
                            gfx.DrawCircle(sx, sy2, 6.2f * rtScale, UI::RGBA(8, 10, 14, 245), 14);
                            gfx.DrawCircle(sx, sy2, 4.7f * rtScale, cCol, 14);
                        }
                    }
                }
            }

            // 3) Nearby 3D-projected markers inside miniRT (larger, bold, easy to read at a glance!)
            const float miniR = (isExpanded ? 10.8f : 9.8f) * rtScale;
            const float cullR = (isExpanded || zoomOutEase > 0.2f) ? 720.0f : 480.0f;
            for (const auto& m : markers) {
                float dx = m.x - playerX;
                float dy = m.y - playerY;
                if (dx * dx + dy * dy > cullR * cullR) continue;

                float sx, sy2;
                if (!ProjectWithMat(mVp, m.x, m.y, m.z + 10.0f, 0.0f, 0.0f, rwF, rhF, sx, sy2)) continue;
                if (sx < -28.0f || sx > rwF + 28.0f || sy2 < -28.0f || sy2 > rhF + 28.0f) continue;

                D3DCOLOR bg = UI::RGBA(20, 24, 30, 245);
                D3DCOLOR fg = UI::RGBA(240, 244, 248, 255);
                if (m.kind == MarkerKind::Mission)          { bg = (m.letter == '!') ? UI::RGBA(228, 178, 66, 252) : UI::RGBA(240, 242, 246, 250); fg = UI::RGBA(14, 16, 20, 255); }
                else if (m.kind == MarkerKind::GasStation)  { bg = UI::RGBA(26, 24, 18, 248); fg = UI::RGBA(232, 182, 66, 255); }
                else if (m.kind == MarkerKind::PersonalCar) { bg = UI::RGBA(16, 30, 38, 248); fg = UI::RGBA(96, 212, 245, 255); }
                else if (m.kind == MarkerKind::Safehouse)   { bg = UI::RGBA(20, 32, 24, 248); fg = UI::RGBA(118, 208, 138, 255); }
                else if (m.kind == MarkerKind::PayNSpray)   { bg = UI::RGBA(22, 28, 38, 248); fg = UI::RGBA(136, 184, 238, 255); }

                gfx.DrawCircle(sx, sy2, miniR + 2.0f, UI::RGBA(0, 0, 0, 210), 16);
                gfx.DrawCircle(sx, sy2, miniR, bg, 16);
                float isz = miniR * 1.38f;
                if (m.kind == MarkerKind::GasStation)       gfx.DrawFuelPumpIcon(sx, sy2, isz, fg);
                else if (m.kind == MarkerKind::PersonalCar) gfx.DrawCarBodyIcon(sx, sy2, isz, fg);
                else if (m.kind == MarkerKind::GunShop)     gfx.DrawPistolIcon(sx, sy2, isz, fg);
                else if (m.kind == MarkerKind::Safehouse)   gfx.DrawHomeIcon(sx, sy2, isz, fg);
                else if (m.kind == MarkerKind::PayNSpray)   gfx.DrawSprayWrenchIcon(sx, sy2, isz, fg);
                else if (m.kind == MarkerKind::Clothing)    gfx.DrawShirtIcon(sx, sy2, isz, fg);
                else if (m.kind == MarkerKind::Race)        gfx.DrawFlagIcon(sx, sy2, isz, fg);
                else if (m.letter != 0) {
                    char txt[2] = { m.letter, 0 };
                    gfx.DrawText(txt, sx, sy2 - 7.5f * rtScale, UI::FontStyle::CoolveticaBold, 14.0f * rtScale, fg, UI::Align::Center, false);
                }
            }

            // 4) Active Waypoint Pin
            if (hasWaypoint) {
                float wx, wy;
                if (ProjectWithMat(mVp, wpX, wpY, 8.0f, 0.0f, 0.0f, rwF, rhF, wx, wy)) {
                    gfx.DrawPinIcon(wx, wy - 5.0f * rtScale, 22.0f * rtScale, UI::RGBA(228, 178, 66, 255));
                }
            }

            // 5) Niko's Live Player Arrow on top of everything!
            {
                float px, py;
                if (ProjectWithMat(mVp, playerX, playerY, 4.0f, 0.0f, 0.0f, rwF, rhF, px, py)) {
                    float relDeg = playerHeadingDeg - camHeadingDeg;
                    gfx.DrawPlayerArrow(px, py, (isExpanded ? 13.0f : 12.0f) * rtScale, relDeg, isDay);
                }
            }

            // 6) Subtle atmospheric horizon fade at top of 3D minimap
            D3DCOLOR fogTop = isDark ? UI::RGBA(13, 21, 30, 175) : UI::RGBA(122, 184, 198, 155);
            D3DCOLOR fogBot = isDark ? UI::RGBA(13, 21, 30, 0)   : UI::RGBA(122, 184, 198, 0);
            gfx.DrawGradientRectV(0.0f, 0.0f, rwF, rhF * 0.22f, fogTop, fogBot);

            // Restore GTA IV backbuffer, DepthStencil, & viewport!
            if (oldRt) dev->SetRenderTarget(0, oldRt);
            dev->SetDepthStencilSurface(oldDs);
            dev->SetViewport(&oldVp);
        } else {
            dev->SetDepthStencilSurface(oldDs);
        }

        if (oldDs) oldDs->Release();
        if (oldRt) oldRt->Release();
        rtSurf->Release();

        // 7) Blit miniRT onto screen as a 100% PIXEL-PERFECT ROUNDED RECTANGLE TRIANGLE FAN!
        std::vector<std::pair<float, float>> pts;
        gfx.BuildRoundedOutlinePts4(pts, radX, radY, radW, radH, cornerR, cornerR, cornerR, cornerR, 12);
        if (pts.size() >= 3) {
            std::vector<UI::TexVertex2D> fan;
            fan.reserve(pts.size() + 2);
            D3DCOLOR tint = UI::RGBA(255, 255, 255, 255);
            fan.push_back({ radX + radW * 0.5f - 0.5f, radY + radH * 0.5f - 0.5f, 0.0f, 1.0f, tint, 0.5f, 0.5f });
            for (const auto& pt : pts) {
                float u = (pt.first  - radX) / radW;
                float v = (pt.second - radY) / radH;
                fan.push_back({ pt.first - 0.5f, pt.second - 0.5f, 0.0f, 1.0f, tint, u, v });
            }
            fan.push_back(fan[1]);
            gfx.SetTextureMode(miniRT);
            dev->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
            dev->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
            dev->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, static_cast<UINT>(pts.size()), fan.data(), sizeof(UI::TexVertex2D));
        }
    }
};

} // namespace WorldMap
