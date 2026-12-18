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

struct CityMeshHeader {
    uint32_t magic;     // 'L3GM' = 0x4D47334C
    uint32_t version;   // 1
    uint32_t gridN;     // 16
    uint32_t totalTris;
    float    minX, maxX, minY, maxY;
};

struct CityMeshCell {
    uint32_t offset;
    uint32_t count;
};

struct CityMeshTri {
    int16_t x0, y0, z0;
    int16_t x1, y1, z1;
    int16_t x2, y2, z2;
    uint8_t shade;
    uint8_t kind; // 0=wall, 1=roof, 2=tall/landmark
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
    Vehicles   = 3, // Personal Car + Pay 'n' Spray + Car Wash
    Weapons    = 4, // Gun Shops
    Safehouses = 5, // Safehouses, Clothing, Races
    Activities = 6, // Internet, Food, Bars, Clubs, Bowling/Pool/Darts, Transit, Services
    Count      = 7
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
    Internet    = 8,
    CarWash     = 9,
    Food        = 10,
    Bar         = 11,
    Club        = 12,
    Activity    = 13,
    Transit     = 14,
    Service     = 15,
    Other       = 16
};

struct MapMarker {
    float       x = 0.0f, y = 0.0f, z = 0.0f;
    MarkerKind  kind = MarkerKind::Other;
    D3DCOLOR    color = D3DCOLOR_ARGB(255, 255, 255, 255);
    std::string label;
    std::string subtitle;
    std::string description;
    std::string detailLabel;
    std::string detailValue;
    bool        detailIsCash = false;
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

    std::vector<MapBuilding>  buildings;
    std::vector<RoadSeg>      roads;
    bool                      meshLoaded = false;
    uint32_t                  meshGridN  = 16;
    float                     meshMinX = -2400.0f, meshMaxX = 2600.0f;
    float                     meshMinY = -2400.0f, meshMaxY = 2600.0f;
    std::vector<CityMeshCell> meshCells;
    std::vector<CityMeshTri>  meshTris;
    struct NikoVert {
        float x, y, z;
        float nx, ny, nz;
        float u, v;
    };
    bool                      nikoMeshLoaded = false;
    std::vector<NikoVert>     nikoParts[6];
    std::string               nikoTexPaths[6];
    std::string darkGroundPngPath;
    std::string lightGroundPngPath;

    // Offscreen RenderTarget + matching Hardware DepthStencil for 100% pixel-perfect Z-buffered 3D Minimap!
    IDirect3DTexture9* miniRT = nullptr;
    IDirect3DSurface9* miniDS = nullptr;
    static constexpr int kMiniRtW = 768;
    static constexpr int kMiniRtH = 512;

    void OnLostDevice() {
        if (miniRT) {
            miniRT->Release();
            miniRT = nullptr;
        }
        if (miniDS) {
            miniDS->Release();
            miniDS = nullptr;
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

    // Active Menu Page: 0 = 3D/2D Map, 1 = GTA 6 Mod Settings Page, 2 = Live 3D NIKO Character Screen!
    int   activeMenuPage = 0;
    float nikoOrbitYaw   = 0.0f;
    bool  nikoDetailView = false;
    float nikoDetailEase = 0.0f;
    bool  prevKeyTab     = false;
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

        // Load REAL Low-Poly 3D Liberty City Mesh extracted directly from GTA IV's open-world LODs!
        std::string meshPath = mapDir + "\\liberty_3d_mesh.bin";
        FILE* mf = nullptr;
        if (fopen_s(&mf, meshPath.c_str(), "rb") == 0 && mf) {
            CityMeshHeader mhdr{};
            if (std::fread(&mhdr, sizeof(mhdr), 1, mf) == 1 &&
                mhdr.magic == 0x4D47334C && mhdr.version == 1 &&
                mhdr.gridN >= 1 && mhdr.gridN <= 64 && mhdr.totalTris > 0 && mhdr.totalTris <= 1500000) {
                meshGridN = mhdr.gridN;
                meshMinX  = mhdr.minX; meshMaxX = mhdr.maxX;
                meshMinY  = mhdr.minY; meshMaxY = mhdr.maxY;
                size_t cellCnt = static_cast<size_t>(meshGridN) * static_cast<size_t>(meshGridN);
                meshCells.resize(cellCnt);
                if (std::fread(meshCells.data(), sizeof(CityMeshCell), cellCnt, mf) == cellCnt) {
                    meshTris.resize(mhdr.totalTris);
                    size_t tgot = std::fread(meshTris.data(), sizeof(CityMeshTri), mhdr.totalTris, mf);
                    if (tgot == mhdr.totalTris) {
                        meshLoaded = true;
                        bldVerts.reserve(180000);
                    } else {
                        meshTris.clear();
                        meshCells.clear();
                    }
                }
            }
            std::fclose(mf);
        }

        // Load REAL 3D Niko Bellic character mesh & DDS diffuse textures (extracted from playerped.rpf!)
        std::string nikoPath = mapDir + "\\niko_3d.bin";
        FILE* nf = nullptr;
        if (fopen_s(&nf, nikoPath.c_str(), "rb") == 0 && nf) {
            uint32_t magic = 0, ver = 0, pCnt = 0;
            if (std::fread(&magic, 4, 1, nf) == 1 && std::fread(&ver, 4, 1, nf) == 1 && std::fread(&pCnt, 4, 1, nf) == 1 &&
                magic == 0x4F4B494Eu && ver == 1 && pCnt == 6) {
                bool ok = true;
                for (int pi = 0; pi < 6; ++pi) {
                    uint32_t triCnt = 0;
                    if (std::fread(&triCnt, 4, 1, nf) != 1 || triCnt > 50000) { ok = false; break; }
                    nikoParts[pi].resize(static_cast<size_t>(triCnt) * 3u);
                    if (triCnt > 0 && std::fread(nikoParts[pi].data(), sizeof(NikoVert), nikoParts[pi].size(), nf) != nikoParts[pi].size()) {
                        ok = false; break;
                    }
                    nikoTexPaths[pi] = mapDir + "\\niko_" + std::to_string(pi) + ".png";
                }
                nikoMeshLoaded = ok;
            }
            std::fclose(nf);
        }
    }

    void Open(float playerX, float playerY, float screenW, float screenH, bool startIn2D = false) {
        isOpen = true;
        activeMenuPage = 0;
        targetCamX = camX = playerX;
        targetCamY = camY = playerY;
        targetCamDist = 1750.0f;
        camDist = 1950.0f;
        targetCamYaw = camYaw = 0.0f;
        is2DView = startIn2D;
        targetCamPitch = 88.5f;
        camPitch       = 88.5f;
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
        if (cat == MarkerCategory::Vehicles)   return k == MarkerKind::PersonalCar || k == MarkerKind::PayNSpray || k == MarkerKind::CarWash;
        if (cat == MarkerCategory::Weapons)    return k == MarkerKind::GunShop;
        if (cat == MarkerCategory::Safehouses) return k == MarkerKind::Safehouse || k == MarkerKind::Clothing || k == MarkerKind::Race;
        if (cat == MarkerCategory::Activities) return k == MarkerKind::Internet || k == MarkerKind::Food || k == MarkerKind::Bar ||
                                                      k == MarkerKind::Club || k == MarkerKind::Activity || k == MarkerKind::Transit ||
                                                      k == MarkerKind::Service;
        return true;
    }

    static D3DCOLOR GetMarkerBadgeColor(MarkerKind kind, char letter) {
        switch (kind) {
            case MarkerKind::Mission:     return (letter == '!') ? UI::RGBA(252, 206, 44, 255) : UI::RGBA(244, 246, 250, 255);
            case MarkerKind::GunShop:     return UI::RGBA(246, 122, 178, 255); // Coral-Pink
            case MarkerKind::GasStation:  return UI::RGBA(248, 188, 56, 255);  // Warm Amber-Gold
            case MarkerKind::Safehouse:   return UI::RGBA(118, 224, 152, 255); // Mint-Green
            case MarkerKind::PayNSpray:   return UI::RGBA(110, 188, 252, 255); // Sky-Blue
            case MarkerKind::PersonalCar: return UI::RGBA(92, 228, 246, 255);  // Electric Cyan
            case MarkerKind::Clothing:    return UI::RGBA(212, 204, 252, 255); // Soft Lavender
            case MarkerKind::Race:        return UI::RGBA(252, 152, 76, 255);  // Vivid Tangerine
            case MarkerKind::Internet:    return UI::RGBA(86, 214, 236, 255);  // Bright Aqua-Teal (TW@)
            case MarkerKind::CarWash:     return UI::RGBA(126, 214, 252, 255); // Ice-Blue Car Wash
            case MarkerKind::Food:        return UI::RGBA(252, 158, 96, 255);  // Warm Coral-Orange Food
            case MarkerKind::Bar:         return UI::RGBA(244, 134, 172, 255); // Rose-Pink Bar
            case MarkerKind::Club:        return UI::RGBA(216, 136, 252, 255); // Neon Orchid Club/Cabaret/Comedy
            case MarkerKind::Activity:    return UI::RGBA(118, 232, 192, 255); // Seafoam Activities (Bowling/Pool/Darts)
            case MarkerKind::Transit:     return UI::RGBA(162, 198, 246, 255); // Steel-Blue Transit/Heli/Subway
            case MarkerKind::Service:     return UI::RGBA(248, 124, 128, 255); // Crisp Coral-Red Hospital/Emergency
            default:                      return UI::RGBA(226, 232, 240, 255);
        }
    }

    static void DrawMarkerGlyph(UI::Renderer& gfx, const MapMarker& m, float cx, float cy, float size,
                                D3DCOLOR iconCol, D3DCOLOR bgCol, float textSize) {
        textSize = std::max(10.0f, std::round(textSize)); // Quantize so textCache never churns during smooth zoom/expand!
        if (m.kind == MarkerKind::GasStation)       gfx.DrawFuelPumpIcon(cx, cy, size, iconCol);
        else if (m.kind == MarkerKind::PersonalCar) gfx.DrawCarBodyIcon(cx, cy, size, iconCol);
        else if (m.kind == MarkerKind::GunShop)     gfx.DrawPistolIcon(cx, cy, size, iconCol);
        else if (m.kind == MarkerKind::Safehouse)   gfx.DrawHomeIcon(cx, cy, size, iconCol);
        else if (m.kind == MarkerKind::PayNSpray)   gfx.DrawSprayWrenchIcon(cx, cy, size, iconCol);
        else if (m.kind == MarkerKind::Clothing)    gfx.DrawShirtIcon(cx, cy, size, iconCol);
        else if (m.kind == MarkerKind::Race)        gfx.DrawFlagIcon(cx, cy, size, iconCol);
        else if (m.kind == MarkerKind::CarWash)     gfx.DrawCarWashIcon(cx, cy, size, iconCol);
        else if (m.kind == MarkerKind::Food)        gfx.DrawFoodIcon(cx, cy, size, iconCol);
        else if (m.kind == MarkerKind::Bar)         gfx.DrawDrinkIcon(cx, cy, size, iconCol);
        else if (m.kind == MarkerKind::Club)        gfx.DrawClubIcon(cx, cy, size, iconCol);
        else if (m.kind == MarkerKind::Internet) {
            gfx.DrawText("@", cx, cy - textSize * 0.56f, UI::FontStyle::CoolveticaBold, textSize, iconCol, UI::Align::Center, false);
        }
        else if (m.kind == MarkerKind::Activity) {
            if (m.letter == 'B')      gfx.DrawBowlingIcon(cx, cy, size, iconCol, bgCol);
            else if (m.letter == 'D') gfx.DrawDartsIcon(cx, cy, size, iconCol, bgCol);
            else {
                // 8-Ball Pool icon
                gfx.DrawCircle(cx, cy, size * 0.39f, iconCol, 16);
                gfx.DrawText("8", cx, cy - textSize * 0.48f, UI::FontStyle::CoolveticaBold, textSize * 0.82f, bgCol, UI::Align::Center, false);
            }
        }
        else if (m.kind == MarkerKind::Transit) {
            if (m.letter == 'H') gfx.DrawHeliIcon(cx, cy, size, iconCol, 0.4f);
            else                 gfx.DrawTransitIcon(cx, cy, size, iconCol, bgCol);
        }
        else if (m.kind == MarkerKind::Service) {
            if (m.letter == '+') gfx.DrawCrossIcon(cx, cy, size, iconCol);
            else {
                char txt[2] = { m.letter ? m.letter : 'S', 0 };
                gfx.DrawText(txt, cx, cy - textSize * 0.55f, UI::FontStyle::CoolveticaBold, textSize, iconCol, UI::Align::Center, false);
            }
        }
        else if (m.letter != 0) {
            char txt[2] = { m.letter, 0 };
            gfx.DrawText(txt, cx, cy - textSize * 0.55f, UI::FontStyle::CoolveticaBold, textSize, iconCol, UI::Align::Center, false);
        } else {
            gfx.DrawCircle(cx, cy, size * 0.28f, iconCol, 12);
        }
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

    // Bulletproof 3D->2D (D3DFVF_XYZRHW) clipped triangle rasterizer (with optional real hardware Z-buffer!):
    void DrawTris3DAs2D(UI::Renderer& gfx, const Mat4& vp, float vpX, float vpY, float vpW, float vpH,
                        const std::vector<Vertex3D>& src, bool useDepth = false) {
        if (src.size() < 3 || !gfx.device) return;
        struct ClipV { float x, y, z, w; D3DCOLOR col; };
        auto toClip = [&](const Vertex3D& v) -> ClipV {
            return {
                v.x * vp.m[0][0] + v.y * vp.m[1][0] + v.z * vp.m[2][0] + vp.m[3][0],
                v.x * vp.m[0][1] + v.y * vp.m[1][1] + v.z * vp.m[2][1] + vp.m[3][1],
                v.x * vp.m[0][2] + v.y * vp.m[1][2] + v.z * vp.m[2][2] + vp.m[3][2],
                v.x * vp.m[0][3] + v.y * vp.m[1][3] + v.z * vp.m[2][3] + vp.m[3][3],
                v.color
            };
        };
        auto toScreen = [&](const ClipV& c) -> UI::Vertex2D {
            float invW = 1.0f / std::max(c.w, 0.001f);
            float sx = vpX + (c.x * invW * 0.5f + 0.5f) * vpW - 0.5f;
            float sy = vpY + (0.5f - c.y * invW * 0.5f) * vpH - 0.5f;
            float sz = useDepth ? Clamp(c.z * invW, 0.0001f, 0.9999f) : 0.0f;
            return { sx, sy, sz, useDepth ? invW : 1.0f, c.col };
        };

        constexpr float kNearW = 2.0f;
        static std::vector<UI::Vertex2D> out2D;
        out2D.clear();
        out2D.reserve(src.size());

        const size_t n = (src.size() / 3) * 3;
        for (size_t i = 0; i < n; i += 3) {
            ClipV inV[3] = { toClip(src[i]), toClip(src[i + 1]), toClip(src[i + 2]) };
            // Fast reject if all 3 vertices behind near plane
            if (inV[0].w < kNearW && inV[1].w < kNearW && inV[2].w < kNearW) continue;
            // Fast accept if all 3 vertices in front of near plane
            if (inV[0].w >= kNearW && inV[1].w >= kNearW && inV[2].w >= kNearW) {
                out2D.push_back(toScreen(inV[0]));
                out2D.push_back(toScreen(inV[1]));
                out2D.push_back(toScreen(inV[2]));
                continue;
            }
            // Sutherland-Hodgman clip against w >= kNearW (produces 3 or 4 verts -> 1 or 2 tris)
            ClipV poly[4];
            int pc = 0;
            for (int e = 0; e < 3; ++e) {
                const ClipV& a = inV[e];
                const ClipV& b = inV[(e + 1) % 3];
                bool aIn = (a.w >= kNearW);
                bool bIn = (b.w >= kNearW);
                if (aIn) poly[pc++] = a;
                if (aIn != bIn) {
                    float t = (kNearW - a.w) / (b.w - a.w);
                    poly[pc++] = {
                        a.x + (b.x - a.x) * t,
                        a.y + (b.y - a.y) * t,
                        a.z + (b.z - a.z) * t,
                        kNearW,
                        aIn ? a.col : b.col
                    };
                }
            }
            if (pc >= 3) {
                out2D.push_back(toScreen(poly[0]));
                out2D.push_back(toScreen(poly[1]));
                out2D.push_back(toScreen(poly[2]));
            }
            if (pc == 4) {
                out2D.push_back(toScreen(poly[0]));
                out2D.push_back(toScreen(poly[2]));
                out2D.push_back(toScreen(poly[3]));
            }
        }

        if (out2D.size() < 3) return;
        gfx.SetColorMode();
        if (useDepth) {
            gfx.device->SetRenderState(D3DRS_ZENABLE, TRUE);
            gfx.device->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
            gfx.device->SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
            gfx.device->SetRenderState(D3DRS_ALPHABLENDENABLE, FALSE);
        }
        constexpr size_t kMaxVerts = 24000;
        size_t total = (out2D.size() / 3) * 3;
        for (size_t off = 0; off < total; off += kMaxVerts) {
            size_t cnt = std::min(kMaxVerts, total - off);
            cnt = (cnt / 3) * 3;
            if (cnt >= 3) {
                gfx.device->DrawPrimitiveUP(D3DPT_TRIANGLELIST, static_cast<UINT>(cnt / 3), out2D.data() + off, sizeof(UI::Vertex2D));
            }
        }
        if (useDepth) {
            gfx.device->SetRenderState(D3DRS_ZENABLE, FALSE);
            gfx.device->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
            gfx.device->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
        }
    }

    // 1) Textured Ground Plane (Dark or Light Liberty City map!) — rendered via clipped D3DFVF_XYZRHW grid!
    void DrawGroundGrid2D(UI::Renderer& gfx, IDirect3DTexture9* tex, const Mat4& vp,
                          float vpX, float vpY, float vpW, float vpH, D3DCOLOR tint) {
        if (!tex || !gfx.device) return;
        constexpr int kN = 28;
        struct ClipT { float x, y, z, w, u, v; };
        auto toClip = [&](float wx, float wy, float u, float v) -> ClipT {
            return {
                wx * vp.m[0][0] + wy * vp.m[1][0] + vp.m[3][0],
                wx * vp.m[0][1] + wy * vp.m[1][1] + vp.m[3][1],
                wx * vp.m[0][2] + wy * vp.m[1][2] + vp.m[3][2],
                wx * vp.m[0][3] + wy * vp.m[1][3] + vp.m[3][3],
                u, v
            };
        };
        auto toScreen = [&](const ClipT& c) -> UI::TexVertex2D {
            float invW = 1.0f / std::max(c.w, 0.001f);
            float sx = vpX + (c.x * invW * 0.5f + 0.5f) * vpW - 0.5f;
            float sy = vpY + (0.5f - c.y * invW * 0.5f) * vpH - 0.5f;
            return { sx, sy, 0.0f, invW, tint, c.u, c.v };
        };

        constexpr float kNearW = 2.0f;
        static std::vector<UI::TexVertex2D> tris;
        tris.clear();
        tris.reserve(kN * kN * 6);

        auto emitClippedTri = [&](const ClipT& a0, const ClipT& a1, const ClipT& a2) {
            ClipT inV[3] = { a0, a1, a2 };
            if (inV[0].w < kNearW && inV[1].w < kNearW && inV[2].w < kNearW) return;
            if (inV[0].w >= kNearW && inV[1].w >= kNearW && inV[2].w >= kNearW) {
                tris.push_back(toScreen(inV[0]));
                tris.push_back(toScreen(inV[1]));
                tris.push_back(toScreen(inV[2]));
                return;
            }
            ClipT poly[4];
            int pc = 0;
            for (int e = 0; e < 3; ++e) {
                const ClipT& a = inV[e];
                const ClipT& b = inV[(e + 1) % 3];
                bool aIn = (a.w >= kNearW), bIn = (b.w >= kNearW);
                if (aIn) poly[pc++] = a;
                if (aIn != bIn) {
                    float t = (kNearW - a.w) / (b.w - a.w);
                    poly[pc++] = {
                        a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t,
                        a.z + (b.z - a.z) * t, kNearW,
                        a.u + (b.u - a.u) * t, a.v + (b.v - a.v) * t
                    };
                }
            }
            if (pc >= 3) { tris.push_back(toScreen(poly[0])); tris.push_back(toScreen(poly[1])); tris.push_back(toScreen(poly[2])); }
            if (pc == 4) { tris.push_back(toScreen(poly[0])); tris.push_back(toScreen(poly[2])); tris.push_back(toScreen(poly[3])); }
        };

        for (int gy = 0; gy < kN; ++gy) {
            float v0 = static_cast<float>(gy) / kN;
            float v1 = static_cast<float>(gy + 1) / kN;
            float wy0 = worldMaxY + (worldMinY - worldMaxY) * v0;
            float wy1 = worldMaxY + (worldMinY - worldMaxY) * v1;
            for (int gx = 0; gx < kN; ++gx) {
                float u0 = static_cast<float>(gx) / kN;
                float u1 = static_cast<float>(gx + 1) / kN;
                float wx0 = worldMinX + (worldMaxX - worldMinX) * u0;
                float wx1 = worldMinX + (worldMaxX - worldMinX) * u1;
                ClipT c00 = toClip(wx0, wy0, u0, v0);
                ClipT c10 = toClip(wx1, wy0, u1, v0);
                ClipT c01 = toClip(wx0, wy1, u0, v1);
                ClipT c11 = toClip(wx1, wy1, u1, v1);
                emitClippedTri(c00, c10, c11);
                emitClippedTri(c00, c11, c01);
            }
        }
        if (tris.size() < 3) return;
        gfx.SetTextureMode(tex);
        gfx.device->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_ANISOTROPIC);
        gfx.device->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
        gfx.device->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);
        gfx.device->SetSamplerState(0, D3DSAMP_MAXANISOTROPY, 16);
        float lodBias = -0.6f;
        DWORD lodBiasDw = 0;
        std::memcpy(&lodBiasDw, &lodBias, sizeof(lodBiasDw));
        gfx.device->SetSamplerState(0, D3DSAMP_MIPMAPLODBIAS, lodBiasDw);
        gfx.device->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
        gfx.device->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);
        gfx.device->DrawPrimitiveUP(D3DPT_TRIANGLELIST, static_cast<UINT>(tris.size() / 3), tris.data(), sizeof(UI::TexVertex2D));
        gfx.device->SetSamplerState(0, D3DSAMP_MIPMAPLODBIAS, 0);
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
                                     const GtaThemePalette* mapTheme = nullptr,
                                     bool fadeGpsBehindPlayer = false, float fadePlayerX = 0.0f, float fadePlayerY = 0.0f) {
        IDirect3DDevice9* dev = gfx.device;
        if (!dev) return;

        D3DMATRIX d3dWorld, d3dView, d3dProj;
        Mat4 id = MatIdentity();
        std::memcpy(&d3dWorld, &id, sizeof(D3DMATRIX));
        std::memcpy(&d3dView,  &view, sizeof(D3DMATRIX));
        std::memcpy(&d3dProj,  &proj, sizeof(D3DMATRIX));

        dev->SetVertexShader(nullptr);
        dev->SetPixelShader(nullptr);
        dev->SetTransform(D3DTS_WORLD, &d3dWorld);
        dev->SetTransform(D3DTS_VIEW, &d3dView);
        dev->SetTransform(D3DTS_PROJECTION, &d3dProj);
        dev->SetRenderState(D3DRS_LIGHTING, FALSE);
        dev->SetRenderState(D3DRS_COLORVERTEX, TRUE);
        dev->SetRenderState(D3DRS_DIFFUSEMATERIALSOURCE, D3DMCS_COLOR1);
        dev->SetRenderState(D3DRS_AMBIENTMATERIALSOURCE, D3DMCS_COLOR1);
        dev->SetRenderState(D3DRS_SPECULARENABLE, FALSE);
        dev->SetRenderState(D3DRS_FOGENABLE, FALSE);
        dev->SetRenderState(D3DRS_CLIPPLANEENABLE, 0);
        dev->SetRenderState(D3DRS_VERTEXBLEND, D3DVBF_DISABLE);
        dev->SetRenderState(D3DRS_INDEXEDVERTEXBLENDENABLE, FALSE);
        dev->SetRenderState(D3DRS_SHADEMODE, D3DSHADE_GOURAUD);
        dev->SetRenderState(D3DRS_ZENABLE, FALSE);
        dev->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
        dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        dev->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
        dev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
        dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        dev->SetRenderState(D3DRS_SRGBWRITEENABLE, FALSE);
        dev->SetSamplerState(0, D3DSAMP_SRGBTEXTURE, FALSE);
        dev->SetTextureStageState(0, D3DTSS_TEXCOORDINDEX, 0);
        dev->SetTextureStageState(0, D3DTSS_TEXTURETRANSFORMFLAGS, D3DTTFF_DISABLE);
        dev->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
        dev->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);

        // 1) Textured Ground Plane (Dark or Light Liberty City map!) via bulletproof clipped D3DFVF_XYZRHW grid!
        const std::string& pngPath = isDark ? darkGroundPngPath : lightGroundPngPath;
        const UI::CachedTexture* groundTex = gfx.LoadImagePNG(pngPath);
        if (groundTex && groundTex->tex) {
            D3DCOLOR gTint = (isDark && mapTheme) ? mapTheme->mapGroundTint : UI::RGBA(255, 255, 255, 255);
            DrawGroundGrid2D(gfx, groundTex->tex, vp, vpX, vpY, vpW, vpH, gTint);
        }

        // 1b) Infinite-Resolution 3D Vector Road Ribbons (full city budget -> ZERO dropped roads or blurry mid-road patches!)
        if (!roads.empty() && focusDist < 5500.0f) {
            float rCull = (focusDist < 450.0f)
                ? (focusDist * 2.1f + 320.0f)
                : std::min(3800.0f, focusDist * 2.4f + 500.0f);
            float rCull2 = rCull * rCull;
            roadVerts.clear();
            constexpr size_t kMaxCurbVerts = 120000;
            constexpr size_t kMaxRoadVerts = 280000;

            D3DCOLOR curbSt  = isDark ? UI::RGBA(14, 18, 24, 235)   : UI::RGBA(116, 126, 138, 235);
            D3DCOLOR fillSt  = (isDark && mapTheme) ? mapTheme->mapRoad    : (isDark ? UI::RGBA(68, 82, 100, 248)  : UI::RGBA(250, 252, 255, 252));
            D3DCOLOR fillAve = (isDark && mapTheme) ? mapTheme->mapRoad    : (isDark ? UI::RGBA(82, 98, 120, 250)  : UI::RGBA(255, 255, 255, 255));
            D3DCOLOR curbHwy = isDark ? UI::RGBA(20, 22, 26, 230)   : UI::RGBA(176, 146, 72, 245);
            D3DCOLOR fillHwy = (isDark && mapTheme) ? mapTheme->mapHighway : (isDark ? UI::RGBA(182, 142, 60, 252) : UI::RGBA(244, 214, 124, 255));

            auto emitRoadQuad = [&](float x0, float y0, float x1, float y1, float hw, float z, D3DCOLOR col, size_t maxV) {
                if (roadVerts.size() + 6 > maxV) return;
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
                if (roadVerts.size() + 6 > kMaxCurbVerts) break;
                float mx = 0.5f * (r.x0 + r.x1) - focusX;
                float my = 0.5f * (r.y0 + r.y1) - focusY;
                if (mx * mx + my * my > rCull2) continue;
                emitRoadQuad(r.x0, r.y0, r.x1, r.y1, r.halfW + 1.8f, 0.16f, r.kind == 2 ? curbHwy : curbSt, kMaxCurbVerts);
            }
            for (const auto& r : roads) {
                if (r.kind == 2 || roadVerts.size() + 6 > kMaxRoadVerts) continue;
                float mx = 0.5f * (r.x0 + r.x1) - focusX;
                float my = 0.5f * (r.y0 + r.y1) - focusY;
                if (mx * mx + my * my > rCull2) continue;
                emitRoadQuad(r.x0, r.y0, r.x1, r.y1, r.halfW, 0.24f, r.kind == 1 ? fillAve : fillSt, kMaxRoadVerts);
            }
            for (const auto& r : roads) {
                if (r.kind != 2 || roadVerts.size() + 6 > kMaxRoadVerts) continue;
                float mx = 0.5f * (r.x0 + r.x1) - focusX;
                float my = 0.5f * (r.y0 + r.y1) - focusY;
                if (mx * mx + my * my > rCull2) continue;
                emitRoadQuad(r.x0, r.y0, r.x1, r.y1, r.halfW, 0.30f, fillHwy, kMaxRoadVerts);
            }

            if (!roadVerts.empty()) {
                DrawTris3DAs2D(gfx, vp, vpX, vpY, vpW, vpH, roadVerts);
            }
        }

        // 2) Live GPS Route Polyline on 3D Ground Plane (borderless, Chaikin-smoothed curvy corners, seamless round joints!)
        auto drawGpsPolyline = [&](float alphaMul) {
            if (gpsRoute.size() < 2) return;

            // 2-pass Chaikin corner-cutting subdivision so sharp intersections become silky-smooth curves!
            std::vector<GpsPoint2D> smoothPts = gpsRoute;
            if (smoothPts.size() >= 3 && smoothPts.size() <= 300) {
                for (int pass = 0; pass < 2; ++pass) {
                    std::vector<GpsPoint2D> nextPts;
                    nextPts.reserve(smoothPts.size() * 2);
                    nextPts.push_back(smoothPts.front());
                    for (size_t i = 0; i + 1 < smoothPts.size(); ++i) {
                        const auto& p0 = smoothPts[i];
                        const auto& p1 = smoothPts[i + 1];
                        nextPts.push_back({ p0.x * 0.75f + p1.x * 0.25f, p0.y * 0.75f + p1.y * 0.25f });
                        nextPts.push_back({ p0.x * 0.25f + p1.x * 0.75f, p0.y * 0.25f + p1.y * 0.75f });
                    }
                    nextPts.push_back(smoothPts.back());
                    smoothPts = std::move(nextPts);
                }
            }
            const size_t n = smoothPts.size();

            auto drawSeg = [&](float ax, float ay, float bx, float by, float segFade) {
                float aTot = alphaMul * segFade;
                if (aTot <= 0.015f) return;
                float s0x = 0.0f, s0y = 0.0f, s1x = 0.0f, s1y = 0.0f;
                if (!ProjectWithMat(vp, ax, ay, 2.5f, vpX, vpY, vpW, vpH, s0x, s0y)) return;
                if (!ProjectWithMat(vp, bx, by, 2.5f, vpX, vpY, vpW, vpH, s1x, s1y)) return;
                // Clean, borderless solid themed strip + round joint caps (zero V-notches, zero borders!)
                D3DCOLOR coreCol = UI::WithAlpha(gpsCol, aTot);
                gfx.DrawLine(s0x, s0y, s1x, s1y, gpsWidthPx, coreCol);
                gfx.DrawCircle(s0x, s0y, gpsWidthPx * 0.5f, coreCol, 10);
                gfx.DrawCircle(s1x, s1y, gpsWidthPx * 0.5f, coreCol, 10);
            };

            if (!fadeGpsBehindPlayer) {
                for (size_t i = 1; i < n; ++i) {
                    drawSeg(smoothPts[i - 1].x, smoothPts[i - 1].y, smoothPts[i].x, smoothPts[i].y, 1.0f);
                }
                return;
            }

            // Find closest point on polyline to the player's car
            size_t bestSeg = 0;
            float  bestT   = 0.0f;
            float  bestD2  = 1e30f;
            float  footX   = smoothPts[0].x, footY = smoothPts[0].y;
            for (size_t i = 0; i + 1 < n; ++i) {
                float ax = smoothPts[i].x,     ay = smoothPts[i].y;
                float bx = smoothPts[i + 1].x, by = smoothPts[i + 1].y;
                float vx = bx - ax, vy = by - ay;
                float len2 = vx * vx + vy * vy;
                float t = (len2 > 1e-4f) ? Clamp(((fadePlayerX - ax) * vx + (fadePlayerY - ay) * vy) / len2, 0.0f, 1.0f) : 0.0f;
                float px = ax + vx * t, py = ay + vy * t;
                float dx = fadePlayerX - px, dy = fadePlayerY - py;
                float d2 = dx * dx + dy * dy;
                if (d2 < bestD2) {
                    bestD2  = d2;
                    bestSeg = i;
                    bestT   = t;
                    footX   = px;
                    footY   = py;
                }
            }

            // Cumulative arc-length along polyline
            std::vector<float> cumLen(n, 0.0f);
            for (size_t i = 1; i < n; ++i) {
                float dx = smoothPts[i].x - smoothPts[i - 1].x;
                float dy = smoothPts[i].y - smoothPts[i - 1].y;
                cumLen[i] = cumLen[i - 1] + std::sqrt(dx * dx + dy * dy);
            }
            float segLenBest = cumLen[bestSeg + 1] - cumLen[bestSeg];
            float footS = cumLen[bestSeg] + bestT * segLenBest;

            // Determine which end is the destination (farthest from player)
            float dFront2 = (smoothPts[0].x - fadePlayerX) * (smoothPts[0].x - fadePlayerX) +
                            (smoothPts[0].y - fadePlayerY) * (smoothPts[0].y - fadePlayerY);
            float dBack2  = (smoothPts[n - 1].x - fadePlayerX) * (smoothPts[n - 1].x - fadePlayerX) +
                            (smoothPts[n - 1].y - fadePlayerY) * (smoothPts[n - 1].y - fadePlayerY);
            bool destAtBack = (dBack2 >= dFront2);

            const float kFadeDist = 18.0f; // smoothly fade out over 18m behind the car
            auto fadeAtS = [&](float sPos) -> float {
                float dBehind = destAtBack ? (footS - sPos) : (sPos - footS);
                if (dBehind <= 0.0f) return 1.0f;
                if (dBehind >= kFadeDist) return 0.0f;
                return 1.0f - (dBehind / kFadeDist);
            };

            for (size_t i = 0; i + 1 < n; ++i) {
                if (i == bestSeg) {
                    float f0 = fadeAtS((cumLen[i] + footS) * 0.5f);
                    float f1 = fadeAtS((footS + cumLen[i + 1]) * 0.5f);
                    drawSeg(smoothPts[i].x, smoothPts[i].y, footX, footY, f0);
                    drawSeg(footX, footY, smoothPts[i + 1].x, smoothPts[i + 1].y, f1);
                } else {
                    float midS = (cumLen[i] + cumLen[i + 1]) * 0.5f;
                    drawSeg(smoothPts[i].x, smoothPts[i].y, smoothPts[i + 1].x, smoothPts[i + 1].y, fadeAtS(midS));
                }
            }
        };
        drawGpsPolyline(1.0f);

        // 3) REAL Low-Poly 3D Liberty City Mesh (extracted directly from GTA IV's open-world LODs, Hardware Z-Buffered!)
        float heightScale = Clamp((88.5f - pitchDeg) / 38.0f, 0.03f, 1.0f) * heightMul;
        if (meshLoaded && heightScale > 0.04f) {
            dev->Clear(0, nullptr, D3DCLEAR_ZBUFFER, 0, 1.0f, 0);

            float maxCullDist = (focusDist < 450.0f) ? (focusDist * 2.2f + 280.0f) : (focusDist * 2.65f + 560.0f);
            float cellW = (meshMaxX - meshMinX) / static_cast<float>(meshGridN);
            float cellH = (meshMaxY - meshMinY) / static_cast<float>(meshGridN);
            int gx0 = std::max(0, static_cast<int>(std::floor((focusX - maxCullDist - meshMinX) / cellW)));
            int gx1 = std::min(static_cast<int>(meshGridN) - 1, static_cast<int>(std::floor((focusX + maxCullDist - meshMinX) / cellW)));
            int gy0 = std::max(0, static_cast<int>(std::floor((focusY - maxCullDist - meshMinY) / cellH)));
            int gy1 = std::min(static_cast<int>(meshGridN) - 1, static_cast<int>(std::floor((focusY + maxCullDist - meshMinY) / cellH)));

            struct CellPick { int idx; float d2; };
            std::vector<CellPick> nearCells;
            nearCells.reserve(64);
            for (int gy = gy0; gy <= gy1; ++gy) {
                float cy = meshMinY + (static_cast<float>(gy) + 0.5f) * cellH;
                for (int gx = gx0; gx <= gx1; ++gx) {
                    float cx = meshMinX + (static_cast<float>(gx) + 0.5f) * cellW;
                    float dx = cx - focusX, dy = cy - focusY;
                    int ci = gy * static_cast<int>(meshGridN) + gx;
                    if (meshCells[ci].count > 0) nearCells.push_back({ ci, dx * dx + dy * dy });
                }
            }
            std::sort(nearCells.begin(), nearCells.end(), [](const CellPick& a, const CellPick& b) { return a.d2 < b.d2; });

            const size_t kMaxTriVerts = (focusDist < 450.0f) ? (48000u * 3u) : (110000u * 3u);
            bldVerts.clear();

            float baseR = isDark ? (mapTheme ? mapTheme->bldR : 56.0f) : 196.0f;
            float baseG = isDark ? (mapTheme ? mapTheme->bldG : 64.0f) : 206.0f;
            float baseB = isDark ? (mapTheme ? mapTheme->bldB : 76.0f) : 218.0f;

            for (const auto& cp : nearCells) {
                if (bldVerts.size() >= kMaxTriVerts) break;
                const auto& cell = meshCells[cp.idx];
                uint32_t end = std::min<uint32_t>(static_cast<uint32_t>(meshTris.size()), cell.offset + cell.count);
                for (uint32_t ti = cell.offset; ti < end; ++ti) {
                    if (bldVerts.size() + 3 > kMaxTriVerts) break;
                    const auto& t = meshTris[ti];
                    float f = static_cast<float>(t.shade) / 255.0f;
                    float mult = (t.kind == 1) ? (0.82f + 0.42f * f) : ((t.kind == 2) ? (0.58f + 0.58f * f) : (0.52f + 0.54f * f));
                    uint8_t cr = static_cast<uint8_t>(Clamp(baseR * mult + (t.kind == 1 ? 14.0f : 0.0f), 16.0f, 250.0f));
                    uint8_t cg = static_cast<uint8_t>(Clamp(baseG * mult + (t.kind == 1 ? 16.0f : 0.0f), 18.0f, 252.0f));
                    uint8_t cb = static_cast<uint8_t>(Clamp(baseB * mult + (t.kind == 1 ? 20.0f : 0.0f), 22.0f, 255.0f));
                    D3DCOLOR col = UI::RGBA(cr, cg, cb, 255);

                    bldVerts.push_back({ t.x0 * 0.1f, t.y0 * 0.1f, t.z0 * 0.1f * heightScale, col });
                    bldVerts.push_back({ t.x1 * 0.1f, t.y1 * 0.1f, t.z1 * 0.1f * heightScale, col });
                    bldVerts.push_back({ t.x2 * 0.1f, t.y2 * 0.1f, t.z2 * 0.1f * heightScale, col });
                }
            }
            if (!bldVerts.empty()) {
                DrawTris3DAs2D(gfx, vp, vpX, vpY, vpW, vpH, bldVerts, true);
            }
        } else if (dataLoaded && heightScale > 0.04f) {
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
                DrawTris3DAs2D(gfx, vp, vpX, vpY, vpW, vpH, bldVerts);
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

        // TAB cycles cleanly between MAP (0) -> SETTINGS (1) -> NIKO (2) -> MAP (0)!
        bool keyTab = (GetAsyncKeyState(VK_TAB) & 0x8000) != 0;
        if (keyTab && !prevKeyTab) {
            activeMenuPage = (activeMenuPage + 1) % 3;
            draggingPan = false;
            draggingOrbit = false;
            if (activeMenuPage == 1) settingsMenu.SyncEdges();
            if (activeMenuPage == 2) nikoOrbitYaw = 0.0f;
        }
        prevKeyTab = keyTab;

        // Check top header clicks for NIKO | MAP | SETTINGS tab switching
        float s = uiScale * (sh / 1080.0f);
        bool lmb = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
        bool rmb = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
        float topBarH = 60.0f * s;
        if (lmb && !prevLmb && cursorY <= topBarH) {
            float centerX = sw * 0.5f;
            if (cursorX >= centerX - 185.0f * s && cursorX < centerX - 65.0f * s) {
                activeMenuPage = 2; // NIKO
                draggingPan = false;
                nikoOrbitYaw = 0.0f;
            } else if (cursorX >= centerX - 65.0f * s && cursorX < centerX + 55.0f * s) {
                activeMenuPage = 0; // MAP
                draggingPan = false;
            } else if (cursorX >= centerX + 55.0f * s && cursorX <= centerX + 200.0f * s) {
                activeMenuPage = 1; // SETTINGS
                draggingPan = false;
                settingsMenu.SyncEdges();
            }
        }

        // When on SETTINGS (1) or NIKO (2) page, handle cursor + optional mouse-drag orbit & V view toggle!
        if (activeMenuPage == 1 || activeMenuPage == 2) {
            if (activeMenuPage == 2) {
                bool keyV = (GetAsyncKeyState('V') & 0x8000) != 0;
                if (keyV && !prevKeyV) {
                    nikoDetailView = !nikoDetailView;
                }
                prevKeyV = keyV;
                float targetEase = nikoDetailView ? 1.0f : 0.0f;
                nikoDetailEase += (targetEase - nikoDetailEase) * (1.0f - std::exp(-10.0f * dt));
            }
            if (activeMenuPage == 2 && (lmb || rmb) && cursorY > topBarH) {
                nikoOrbitYaw += mouseDx * 0.35f;
            } else {
                cursorX = Clamp(cursorX + mouseDx * 1.15f, 4.0f, sw - 4.0f);
                cursorY = Clamp(cursorY + mouseDy * 1.15f, 4.0f, sh - 4.0f);
            }
            prevLmb = lmb;
            prevRmb = rmb;
            return true;
        }

        // V key ALWAYS switches to 2D View (never forces 3D when zoomed out — zoom in to enter 3D smoothly!)
        bool keyV = (GetAsyncKeyState('V') & 0x8000) != 0;
        if (keyV && !prevKeyV) {
            is2DView = true;
            targetCamPitch = 88.5f;
            targetCamYaw   = 0.0f;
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
            // Zooming in close smoothly unlocks 2D view so zooming in glides into 3D!
            if (mouseDz > 0.0f && targetCamDist < 1400.0f) {
                is2DView = false;
            }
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

        // Smooth Zoom-Driven 2D <-> 3D Pitch Transition (never renders whole city in 3D when zoomed out!)
        // Zoomed in (<= 650m): full 3D (44 deg). Zoomed out (>= 1550m): flat 2D top-down (88.5 deg, 0 3D meshes)!
        if (is2DView) {
            targetCamPitch = 88.5f;
        } else if (!draggingOrbit) {
            float zt = Clamp((targetCamDist - 650.0f) / (1550.0f - 650.0f), 0.0f, 1.0f);
            float st = zt * zt * (3.0f - 2.0f * zt);
            targetCamPitch = 44.0f + (88.5f - 44.0f) * st;
            if (zt > 0.85f) {
                targetCamYaw += (0.0f - targetCamYaw) * Clamp(dt * 4.0f, 0.0f, 1.0f);
            }
        }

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
    // Render Niko's REAL textured 3D character mesh directly inside the UI with 3-point studio lighting & hardware Z-buffer!
    // detailEase = 0.0 (centered overview) -> 1.0 (zoomed-in close-up shifted to the left for right-side stats table!)
    void RenderNiko3DStudio(UI::Renderer& gfx, float sw, float sh, float yawDeg, float detailEase) {
        if (!nikoMeshLoaded || !gfx.device) return;
        IDirect3DDevice9* dev = gfx.device;
        dev->Clear(0, nullptr, D3DCLEAR_ZBUFFER, 0, 1.0f, 0);

        float e = Clamp(detailEase, 0.0f, 1.0f);
        float rad = (yawDeg + e * 16.0f) * (UI::kPi / 180.0f);
        float cY = std::cos(rad), sY = std::sin(rad);
        float camDist = 2.05f + (1.38f - 2.05f) * e;
        float tgtZ    = 0.36f + (0.50f - 0.36f) * e;
        float screenShiftX = -0.21f * sw * e; // Smoothly shifts Niko to the left when zoomed in!
        Mat4 vMat = MatLookAtMap(0.0f, -camDist, tgtZ + 0.04f, 0.0f, 0.0f, tgtZ, 0.0f, 0.0f, 1.0f);
        Mat4 pMat = MatPerspectiveFovLH(34.0f * (UI::kPi / 180.0f), sw / std::max(sh, 1.0f), 0.1f, 20.0f);
        Mat4 vp   = MatMul(vMat, pMat);

        // 3-point studio lighting (warm front-left key, soft right fill, crisp top-back rim)
        const float kLx = -0.52f, kLy = -0.76f, kLz = 0.39f;
        const float rLx =  0.55f, rLy =  0.65f, rLz = 0.52f;

        static std::vector<UI::TexVertex2D> outTris;
        dev->SetRenderState(D3DRS_ZENABLE, TRUE);
        dev->SetRenderState(D3DRS_ZWRITEENABLE, TRUE);
        dev->SetRenderState(D3DRS_ZFUNC, D3DCMP_LESSEQUAL);
        dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        dev->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
        dev->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        dev->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
        dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
        dev->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_WRAP);
        dev->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_WRAP);

        for (int pi = 0; pi < 6; ++pi) {
            const auto& verts = nikoParts[pi];
            if (verts.size() < 3) continue;
            const UI::CachedTexture* tex = gfx.LoadImagePNG(nikoTexPaths[pi]);
            if (tex && tex->tex) gfx.SetTextureMode(tex->tex);
            else gfx.SetColorMode();

            outTris.clear();
            outTris.reserve(verts.size());
            const size_t n = (verts.size() / 3) * 3;
            for (size_t i = 0; i < n; i += 3) {
                UI::TexVertex2D tri[3];
                bool ok = true;
                for (int k = 0; k < 3; ++k) {
                    const auto& sv = verts[i + k];
                    // Rotate Niko around Z axis by user orbit yaw (default 0 = facing camera front!)
                    float rx = sv.x * cY - sv.y * sY;
                    float ry = sv.x * sY + sv.y * cY;
                    float rz = sv.z;
                    float rnx = sv.nx * cY - sv.ny * sY;
                    float rny = sv.nx * sY + sv.ny * cY;
                    float rnz = sv.nz;

                    float cx = rx * vp.m[0][0] + ry * vp.m[1][0] + rz * vp.m[2][0] + vp.m[3][0];
                    float cy = rx * vp.m[0][1] + ry * vp.m[1][1] + rz * vp.m[2][1] + vp.m[3][1];
                    float cz = rx * vp.m[0][2] + ry * vp.m[1][2] + rz * vp.m[2][2] + vp.m[3][2];
                    float cw = rx * vp.m[0][3] + ry * vp.m[1][3] + rz * vp.m[2][3] + vp.m[3][3];
                    if (cw <= 0.1f) { ok = false; break; }

                    float invW = 1.0f / cw;
                    float sx = (cx * invW * 0.5f + 0.5f) * sw + screenShiftX - 0.5f;
                    float sy = (0.5f - cy * invW * 0.5f) * sh - 0.5f;
                    float sz = Clamp(cz * invW, 0.0001f, 0.9999f);

                    float key = std::max(0.0f, rnx * kLx + rny * kLy + rnz * kLz);
                    float rim = std::max(0.0f, rnx * rLx + rny * rLy + rnz * rLz);
                    float lit = Clamp(0.46f + 0.54f * key + 0.22f * rim, 0.34f, 1.0f);
                    uint8_t cr = static_cast<uint8_t>(Clamp(lit * 255.0f, 0.0f, 255.0f));
                    uint8_t cg = static_cast<uint8_t>(Clamp(lit * 252.0f, 0.0f, 255.0f));
                    uint8_t cb = static_cast<uint8_t>(Clamp(lit * 255.0f, 0.0f, 255.0f));
                    tri[k] = { sx, sy, sz, invW, UI::RGBA(cr, cg, cb, 255), sv.u, sv.v };
                }
                if (ok) {
                    outTris.push_back(tri[0]);
                    outTris.push_back(tri[1]);
                    outTris.push_back(tri[2]);
                }
            }
            if (outTris.size() >= 3) {
                dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, static_cast<UINT>(outTris.size() / 3), outTris.data(), sizeof(UI::TexVertex2D));
            }
        }
        dev->SetRenderState(D3DRS_ZENABLE, FALSE);
        dev->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
    }

    void Render(UI::Renderer& gfx, HudConfig& cfg, float dt, float mouseDz,
                float playerX, float playerY, float playerHeadingDeg,
                bool hasWaypoint, float wpX, float wpY,
                const std::vector<GpsPoint2D>& gpsRoute,
                const std::vector<MapMarker>& markers,
                uint32_t wantedLevel, bool showCopBlips, float wantedCenterX, float wantedCenterY, float wantedRadius,
                const std::vector<PoliceBlip3D>& copUnits, float animSec,
                const std::string& clockText,
                const std::string& playerZone,
                D3DCOLOR gpsThemeCol,
                int32_t playerCash = 0, float healthNorm = 1.0f, float armorNorm = 0.0f,
                float staminaNorm = 1.0f, float focusNorm = 1.0f, bool isDayTime = false) {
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

        auto drawTopBarAndCursor = [&](int pageIdx) {
            float barH = 60.0f * s;
            gfx.DrawGradientRectV(0.0f, 0.0f, sw, barH, th.bgTop, th.panel);
            gfx.DrawRect(0.0f, barH - 1.2f * s, sw, 1.2f * s, kGta4Border);

            if (!clockText.empty()) {
                gfx.DrawText(clockText, 22.0f * s, 18.0f * s, UI::FontStyle::CoolveticaBold, 20.0f * s, kGta4White, UI::Align::Left, true);
            }

            float centerX  = sw * 0.5f;
            float nikoTabCx = centerX - 122.0f * s;
            float mapTabCx  = centerX - 6.0f * s;
            float setTabCx  = centerX + 124.0f * s;

            // Left of tabs: LIBERTY CITY
            gfx.DrawText("LIBERTY CITY", centerX - 210.0f * s, 16.0f * s, UI::FontStyle::BebasCaps, 24.0f * s, kGta4Muted, UI::Align::Right, false);

            // Clickable NIKO Tab (page 2)
            gfx.DrawText("NIKO", nikoTabCx, 13.0f * s, UI::FontStyle::BebasCaps, 30.0f * s,
                         (pageIdx == 2) ? kGta4Gold : kGta4Muted, UI::Align::Center, false);
            if (pageIdx == 2) gfx.DrawRect(nikoTabCx - 34.0f * s, barH - 3.0f * s, 68.0f * s, 3.0f * s, kGta4Gold);

            // Clickable MAP Tab (page 0)
            gfx.DrawText("MAP", mapTabCx, 13.0f * s, UI::FontStyle::BebasCaps, 30.0f * s,
                         (pageIdx == 0) ? kGta4Gold : kGta4Muted, UI::Align::Center, false);
            if (pageIdx == 0) gfx.DrawRect(mapTabCx - 30.0f * s, barH - 3.0f * s, 60.0f * s, 3.0f * s, kGta4Gold);

            // Clickable SETTINGS Tab (page 1)
            gfx.DrawText("SETTINGS", setTabCx, 13.0f * s, UI::FontStyle::BebasCaps, 30.0f * s,
                         (pageIdx == 1) ? kGta4Gold : kGta4Muted, UI::Align::Center, false);
            if (pageIdx == 1) gfx.DrawRect(setTabCx - 48.0f * s, barH - 3.0f * s, 96.0f * s, 3.0f * s, kGta4Gold);

            // Right of tabs: District Name
            if (!playerZone.empty()) {
                gfx.DrawText(playerZone, centerX + 216.0f * s, 16.0f * s, UI::FontStyle::BebasCaps, 24.0f * s, kGta4Muted, UI::Align::Left, false);
            }

            // Right edge hint
            if (pageIdx == 1) {
                gfx.DrawText("TAB  ->  NIKO", sw - 24.0f * s, 20.0f * s,
                             UI::FontStyle::CoolveticaBold, 14.5f * s, kGta4Gold, UI::Align::Right, false);
            } else if (pageIdx == 2) {
                gfx.DrawText("TAB  ->  MAP", sw - 24.0f * s, 20.0f * s,
                             UI::FontStyle::CoolveticaBold, 14.5f * s, kGta4Gold, UI::Align::Right, false);
            } else {
                static const char* kCatNames[7] = { "ALL MARKERS", "MISSIONS", "GAS STATIONS", "VEHICLES & REPAIR", "GUN SHOPS", "SAFEHOUSES & SHOPS", "LEISURE & SERVICES" };
                gfx.DrawText(std::string(kCatNames[static_cast<int>(activeCategory)]) + "   •   TAB NEXT", sw - 24.0f * s, 20.0f * s,
                             UI::FontStyle::CoolveticaBold, 14.5f * s, kGta4Muted, UI::Align::Right, false);
            }

            // Cursor: 4-gap segmented ring cursor on the 3D World Map, sleek pointer arrow on Settings / Niko tab!
            float cx = cursorX, cy = cursorY;
            if (pageIdx == 0) {
                float innerR = 12.0f * s;
                float outerR = 14.8f * s;
                const float kCenters[4] = { 0.0f, 90.0f, 180.0f, 270.0f };
                for (int k = 0; k < 4; ++k) {
                    float startD = kCenters[k] - 27.0f;
                    gfx.DrawRingArc(cx, cy, innerR - 1.3f * s, outerR + 1.3f * s, startD - 2.0f, 58.0f, UI::RGBA(8, 12, 16, 220), 14);
                    gfx.DrawRingArc(cx, cy, innerR, outerR, startD, 54.0f, gpsThemeCol, 14);
                }
                gfx.DrawCircle(cx, cy, 3.0f * s, UI::RGBA(8, 12, 16, 235), 12);
                gfx.DrawCircle(cx, cy, 1.8f * s, kGta4White, 12);
            } else {
                float cs = 17.0f * s;
                gfx.DrawTriangle(cx + 1.5f, cy + 1.5f, cx + 1.5f, cy + cs + 1.5f, cx + cs * 0.72f + 1.5f, cy + cs * 0.72f + 1.5f, UI::RGBA(0, 0, 0, 140));
                gfx.DrawTriangle(cx - 1.0f, cy - 1.0f, cx - 1.0f, cy + cs + 1.5f, cx + cs * 0.76f + 1.0f, cy + cs * 0.74f + 1.0f, UI::RGBA(14, 16, 20, 245));
                gfx.DrawTriangle(cx + 0.5f, cy + 1.0f, cx + 0.5f, cy + cs - 1.5f, cx + cs * 0.66f, cy + cs * 0.68f, kGta4White);
            }
        };

        // Page 1: GTA 6-style Settings Menu!
        if (activeMenuPage == 1) {
            settingsMenu.UpdateAndRender(gfx, cfg, dt, cursorX, cursorY, mouseDz);
            drawTopBarAndCursor(1);
            return;
        }

        // Page 2: GTA 6 Character Screen — Plain Theme Studio + 3D Niko + Smooth [V] Overview <-> Detailed Profile Toggle!
        if (activeMenuPage == 2) {
            // 1) Plain Theme-Colored Studio Gradient Backdrop + Subtle Studio Spotlight
            gfx.DrawGradientRectV(0.0f, 0.0f, sw, sh, th.bgTop, th.bgBot);
            D3DCOLOR spotInner = UI::WithAlpha(th.accent, 0.14f);
            D3DCOLOR spotOuter = UI::WithAlpha(th.accent, 0.0f);
            gfx.DrawGradientRectV(0.0f, sh * 0.12f, sw, sh * 0.45f, spotOuter, spotInner);
            gfx.DrawGradientRectV(0.0f, sh * 0.57f, sw, sh * 0.43f, spotInner, spotOuter);

            // 2) Render Real 3D Niko Bellic (smoothly zooms in & shifts left in Detail View!)
            RenderNiko3DStudio(gfx, sw, sh, nikoOrbitYaw, nikoDetailEase);

            int hpPct   = static_cast<int>(std::round(healthNorm * 100.0f));
            int stamCap = 100 + static_cast<int>(std::round(cfg.permStaminaBonus * 100.0f));
            int focCap  = 100 + static_cast<int>(std::round(cfg.permFocusBonus * 100.0f));
            int stamPct = static_cast<int>(std::round(staminaNorm * static_cast<float>(stamCap)));
            int focPct  = static_cast<int>(std::round(focusNorm * static_cast<float>(focCap)));
            int stamLv  = 1 + static_cast<int>(std::round(cfg.permStaminaBonus * 10.0f));
            int focLv   = 1 + static_cast<int>(std::round(cfg.permFocusBonus * 10.0f));

            char rawCash[32]{};
            std::snprintf(rawCash, sizeof(rawCash), "%d", std::abs(playerCash));
            std::string digits(rawCash), formatted;
            int len = static_cast<int>(digits.size());
            for (int i = 0; i < len; ++i) {
                if (i > 0 && ((len - i) % 3) == 0) formatted.push_back(',');
                formatted.push_back(digits[i]);
            }
            std::string cashStr = (playerCash < 0 ? "-$" : "$") + formatted;

            // 3A) Overview Mode UI (fades out cleanly as Niko zooms to the left!)
            float ovA = Clamp(1.0f - nikoDetailEase * 1.4f, 0.0f, 1.0f);
            if (ovA > 0.02f) {
                gfx.DrawText("NIKO", sw * 0.135f, sh * 0.445f, UI::FontStyle::BebasCaps, 66.0f * s,
                             UI::RGBA(252, 254, 255, static_cast<uint8_t>(250 * ovA)), UI::Align::Center, true);
                gfx.DrawText("BELLIC", sw * 0.865f, sh * 0.445f, UI::FontStyle::BebasCaps, 66.0f * s,
                             UI::RGBA(252, 254, 255, static_cast<uint8_t>(250 * ovA)), UI::Align::Center, true);

                char hpBuf[16]{}, stBuf[16]{}, foBuf[16]{};
                std::snprintf(hpBuf, sizeof(hpBuf), "%d%%", hpPct);
                std::snprintf(stBuf, sizeof(stBuf), "%d%%", stamPct);
                std::snprintf(foBuf, sizeof(foBuf), "%d%%", focPct);

                struct PillStat { int kind; std::string text; D3DCOLOR col; };
                PillStat stats[4] = {
                    { 0, hpBuf,   UI::RGBA(238, 126, 178, 255) },
                    { 1, stBuf,   UI::RGBA(74, 232, 212, 255)  },
                    { 2, foBuf,   UI::RGBA(186, 138, 252, 255) },
                    { 3, cashStr, UI::RGBA(94, 234, 142, 255)  }
                };

                float fs      = 24.0f * s;
                float icoR    = 11.5f * s;
                float gapIco  = 8.0f * s;
                float padX    = 18.0f * s;
                float divGap  = 22.0f * s;
                float totalW  = padX * 2.0f;
                float widths[4]{};
                for (int i = 0; i < 4; ++i) {
                    widths[i] = icoR * 2.0f + gapIco + gfx.MeasureTextWidth(stats[i].text, UI::FontStyle::BebasCaps, fs);
                    totalW += widths[i];
                    if (i < 3) totalW += divGap;
                }

                float pillH = 44.0f * s;
                float pillX = sw * 0.5f - totalW * 0.5f;
                float pillY = sh - 74.0f * s;
                gfx.DrawRoundedRect(pillX, pillY, totalW, pillH, 6.0f * s, UI::RGBA(18, 20, 28, static_cast<uint8_t>(224 * ovA)), 8);
                gfx.DrawRoundedRectOutline(pillX, pillY, totalW, pillH, 6.0f * s, UI::RGBA(255, 255, 255, static_cast<uint8_t>(36 * ovA)), 1.0f * s, 8);

                float curX = pillX + padX;
                float midY = pillY + pillH * 0.5f;
                for (int i = 0; i < 4; ++i) {
                    float cxI = curX + icoR;
                    D3DCOLOR sc = UI::WithAlpha(stats[i].col, ovA);
                    if (stats[i].kind == 0) {
                        gfx.DrawHeartIcon(cxI, midY + 0.5f * s, icoR * 1.45f, sc);
                    } else if (stats[i].kind == 1) {
                        gfx.DrawCircle(cxI, midY, icoR, sc, 18);
                        gfx.DrawBoltIcon(cxI, midY, icoR * 1.15f, UI::RGBA(14, 18, 24, static_cast<uint8_t>(255 * ovA)));
                    } else if (stats[i].kind == 2) {
                        gfx.DrawCircle(cxI, midY, icoR, sc, 18);
                        gfx.DrawEyeIcon(cxI, midY, icoR * 1.25f, UI::RGBA(14, 18, 24, static_cast<uint8_t>(255 * ovA)));
                    } else {
                        gfx.DrawCircle(cxI, midY, icoR, UI::RGBA(26, 36, 30, static_cast<uint8_t>(235 * ovA)), 18);
                        gfx.DrawWalletIcon(cxI, midY, icoR * 1.15f, sc, UI::RGBA(26, 36, 30, static_cast<uint8_t>(235 * ovA)));
                    }
                    gfx.DrawText(stats[i].text, curX + icoR * 2.0f + gapIco, midY - fs * 0.50f,
                                 UI::FontStyle::BebasCaps, fs, UI::RGBA(252, 254, 255, static_cast<uint8_t>(255 * ovA)), UI::Align::Left, false);
                    curX += widths[i];
                    if (i < 3) {
                        float dx = curX + divGap * 0.5f;
                        gfx.DrawRect(dx - 0.6f * s, pillY + 11.0f * s, 1.2f * s, pillH - 22.0f * s, UI::RGBA(255, 255, 255, static_cast<uint8_t>(62 * ovA)));
                        curX += divGap;
                    }
                }
            }

            // 3B) Detailed Profile View (exact match to GTA 6 "JASON DUVAL" right-side hairline stat table!)
            float detA = Clamp((nikoDetailEase - 0.25f) / 0.75f, 0.0f, 1.0f);
            if (detA > 0.02f) {
                float tblX = sw * 0.60f;
                float tblW = sw * 0.34f;
                float curY = 178.0f * s;

                gfx.DrawText("NIKO BELLIC", tblX, curY, UI::FontStyle::BebasCaps, 32.0f * s,
                             UI::WithAlpha(kGta4White, detA), UI::Align::Left, true);
                curY += 38.0f * s;
                gfx.DrawRect(tblX, curY, tblW, 2.0f * s, UI::WithAlpha(kGta4Gold, 0.85f * detA));
                curY += 14.0f * s;

                char stamVal[32]{}, focVal[32]{}, hpVal[24]{}, mealStam[24]{}, mealFoc[24]{};
                std::snprintf(hpVal, sizeof(hpVal), "%d%%", hpPct);
                std::snprintf(stamVal, sizeof(stamVal), "%d%%  (LVL %d/11)", stamPct, stamLv);
                std::snprintf(focVal, sizeof(focVal), "%d%%  (LVL %d/11)", focPct, focLv);
                std::snprintf(mealStam, sizeof(mealStam), "%d / 5 MEALS", cfg.mealsTowardsStamina);
                std::snprintf(mealFoc, sizeof(mealFoc), "%d / 5 MEALS", cfg.mealsTowardsFocus);

                const char* crimProf = (playerCash >= 50000) ? "KINGPIN" : ((playerCash >= 10000) ? "HARDENED" : "VETERAN");
                const char* nutrition = (cfg.permStaminaBonus >= 0.4f || cfg.permFocusBonus >= 0.4f) ? "PEAK CONDITION" : "WELL FED";

                struct ProfRow { const char* label; std::string val; int iconKind; D3DCOLOR iconCol; };
                ProfRow rows[10] = {
                    { "CRIMINAL PROFILE", crimProf,                                     -1, 0 },
                    { "POCKET CASH",      cashStr,                                       3, UI::RGBA(94, 234, 142, 255)  },
                    { "DISTRICT",         playerZone.empty() ? "LIBERTY CITY" : playerZone, -1, 0 },
                    { "HEIGHT",           "6 FT 0 IN",                                  -1, 0 },
                    { "WEIGHT",           "185 LB",                                     -1, 0 },
                    { "NUTRITION",        nutrition,                                    -1, 0 },
                    { "HEALTH",           hpVal,                                         0, UI::RGBA(238, 126, 178, 255) },
                    { "STAMINA",          stamVal,                                       1, UI::RGBA(74, 232, 212, 255)  },
                    { "FOCUS",            focVal,                                        2, UI::RGBA(186, 138, 252, 255) },
                    { "NEXT BOOST",       std::string("STAM ") + mealStam + "  •  FOC " + mealFoc, -1, 0 }
                };

                float rowH = 44.0f * s;
                float rFs  = 21.0f * s;
                for (int i = 0; i < 10; ++i) {
                    float midY = curY + rowH * 0.5f;
                    gfx.DrawText(rows[i].label, tblX, midY - rFs * 0.50f, UI::FontStyle::BebasCaps, rFs,
                                 UI::WithAlpha(kGta4Muted, detA), UI::Align::Left, false);

                    float valRightX = tblX + tblW;
                    if (rows[i].iconKind >= 0) {
                        float ir = 10.5f * s;
                        float cxI = valRightX - ir;
                        D3DCOLOR sc = UI::WithAlpha(rows[i].iconCol, detA);
                        if (rows[i].iconKind == 0) {
                            gfx.DrawHeartIcon(cxI, midY + 0.5f * s, ir * 1.4f, sc);
                        } else if (rows[i].iconKind == 1) {
                            gfx.DrawCircle(cxI, midY, ir, sc, 16);
                            gfx.DrawBoltIcon(cxI, midY, ir * 1.15f, UI::RGBA(14, 18, 24, static_cast<uint8_t>(255 * detA)));
                        } else if (rows[i].iconKind == 2) {
                            gfx.DrawCircle(cxI, midY, ir, sc, 16);
                            gfx.DrawEyeIcon(cxI, midY, ir * 1.25f, UI::RGBA(14, 18, 24, static_cast<uint8_t>(255 * detA)));
                        } else {
                            gfx.DrawCircle(cxI, midY, ir, UI::RGBA(26, 36, 30, static_cast<uint8_t>(235 * detA)), 16);
                            gfx.DrawWalletIcon(cxI, midY, ir * 1.15f, sc, UI::RGBA(26, 36, 30, static_cast<uint8_t>(235 * detA)));
                        }
                        valRightX -= (ir * 2.0f + 9.0f * s);
                    }
                    gfx.DrawText(rows[i].val, valRightX, midY - rFs * 0.50f, UI::FontStyle::BebasCaps, rFs,
                                 UI::WithAlpha(kGta4White, detA), UI::Align::Right, false);

                    curY += rowH;
                    if (i < 9) {
                        gfx.DrawRect(tblX, curY, tblW, 1.0f, UI::RGBA(255, 255, 255, static_cast<uint8_t>(38 * detA)));
                    }
                }
            }

            // Bottom-Right View Mode Toggle + EXIT hints
            gfx.DrawText(nikoDetailView ? "OVERVIEW   [V]      EXIT   [ESC]" : "PROFILE   [V]      EXIT   [ESC]",
                         sw - 28.0f * s, sh - 52.0f * s,
                         UI::FontStyle::BebasCaps, 20.0f * s, kGta4White, UI::Align::Right, true);
            drawTopBarAndCursor(2);
            return;
        }

        // 1) Liberty City Harbor Backdrop (Auto Day/Night Light <-> Dark Mode just like the minimap!)
        const bool useLightMap = cfg.worldMapLightMode || (cfg.enableRadarDayNight && isDayTime);
        const bool mapDark = !useLightMap;
        D3DCOLOR waterCol = mapDark ? th.mapWater : UI::RGBA(106, 195, 210, 255);
        gfx.DrawRect(0.0f, 0.0f, sw, sh, waterCol);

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

        float gpsW = Clamp(960.0f / std::max(camDist, 180.0f) * 4.8f * s, 3.8f * s, 11.0f * s);
        // Solid opaque borderless GTA 6 / Apple Maps 3D buildings + wide glowing themed GPS route!
        Render3DTerrainAndBuildings(gfx, mapDark, 0.0f, 0.0f, sw, sh,
                                    viewMat, projMat, vpMat,
                                    eyeX, eyeY, eyeZ,
                                    camX, camY, camDist, camPitch,
                                    2200, false, 1.0f, 255, true, gpsRoute, gpsW, gpsThemeCol, mapDark ? &th : nullptr);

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

        // Helper: GTA 6 style solid uniquely-colored marker badges with crisp BLACK icons (consistent across ALL themes!)
        auto getMarkerStyle = [&](MarkerKind kind, char letter, bool isHov, D3DCOLOR& bgCol, D3DCOLOR& iconCol, D3DCOLOR& rimCol) {
            iconCol = UI::RGBA(14, 16, 20, 255); // Always crisp black glyph on solid colored badge!
            rimCol  = isHov ? kGta4White : UI::RGBA(12, 16, 22, 230);
            bgCol   = GetMarkerBadgeColor(kind, letter);
        };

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

            D3DCOLOR bgCol, iconCol, rimCol;
            getMarkerStyle(m.kind, m.letter, isHov, bgCol, iconCol, rimCol);

            gfx.DrawTriangle(sx - pinR * 0.45f, sy2 + pinR * 0.45f,
                             sx + pinR * 0.45f, sy2 + pinR * 0.45f,
                             sx, sy2 + pinR * 1.12f, rimCol);
            gfx.DrawRoundedRect(sx - pinR - 1.4f * s, sy2 - pinR - 1.4f * s, (pinR + 1.4f * s) * 2.0f, (pinR + 1.4f * s) * 2.0f,
                                5.0f * s, rimCol, 8);
            gfx.DrawRoundedRect(sx - pinR, sy2 - pinR, pinR * 2.0f, pinR * 2.0f, 4.2f * s, bgCol, 8);

            float icoSz = pinR * 1.25f;
            DrawMarkerGlyph(gfx, m, sx, sy2, icoSz, iconCol, bgCol, 15.0f * s);
        }

        // 4) Active Waypoint (4-gap segmented ring in active minimap theme color!)
        if (hasWaypoint) {
            float wx, wy;
            if (ProjectWorldToScreen(wpX, wpY, 16.0f * heightScale, sw, sh, wx, wy)) {
                float innerR = 16.5f * s;
                float outerR = 20.0f * s;
                const float kCenters[4] = { 0.0f, 90.0f, 180.0f, 270.0f };
                for (int k = 0; k < 4; ++k) {
                    float startD = kCenters[k] - 27.0f;
                    gfx.DrawRingArc(wx, wy, innerR - 1.5f * s, outerR + 1.5f * s, startD - 2.0f, 58.0f, UI::RGBA(8, 12, 16, 220), 14);
                    gfx.DrawRingArc(wx, wy, innerR, outerR, startD, 54.0f, gpsThemeCol, 14);
                }
                bool overMarker = false;
                for (const auto& m : markers) {
                    if (std::hypot(m.x - wpX, m.y - wpY) < 28.0f) { overMarker = true; break; }
                }
                if (!overMarker) {
                    gfx.DrawCircle(wx, wy, 5.2f * s, UI::RGBA(8, 12, 16, 235), 14);
                    gfx.DrawCircle(wx, wy, 3.6f * s, gpsThemeCol, 14);
                }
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

        // 6) GTA 6 Style Hovered Marker Info Card (Icon + Title + Subtitle + Description + Payout/Detail + Distance!)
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

            const float cardW = 316.0f * s;
            const float padX  = 16.0f * s;
            const float innerW = cardW - padX * 2.0f;

            // Word-wrap the one-sentence description into clean lines
            std::vector<std::string> descLines;
            if (!m.description.empty()) {
                std::string word, curLine;
                for (size_t idx = 0; idx <= m.description.size(); ++idx) {
                    char ch = (idx < m.description.size()) ? m.description[idx] : ' ';
                    if (ch == ' ') {
                        if (!word.empty()) {
                            std::string test = curLine.empty() ? word : (curLine + " " + word);
                            if (!curLine.empty() && gfx.MeasureTextWidth(test, UI::FontStyle::Coolvetica, 13.5f * s) > innerW) {
                                descLines.push_back(curLine);
                                curLine = word;
                            } else {
                                curLine = test;
                            }
                            word.clear();
                        }
                    } else {
                        word.push_back(ch);
                    }
                }
                if (!curLine.empty()) descLines.push_back(curLine);
            }

            const float headerH = 44.0f * s;
            const float subH    = m.subtitle.empty() ? 0.0f : (24.0f * s);
            const float descH   = descLines.empty() ? 0.0f : (static_cast<float>(descLines.size()) * 18.5f * s + 10.0f * s);
            const float detH    = m.detailLabel.empty() ? 0.0f : (30.0f * s);
            const float footH   = 30.0f * s;
            const float cardH   = 12.0f * s + headerH + subH + descH + detH + footH + 8.0f * s;

            float cx = Clamp(hoveredSx + 24.0f * s, 86.0f * s, sw - cardW - 18.0f * s);
            float cy = Clamp(hoveredSy - cardH * 0.42f, 76.0f * s, sh - cardH - 76.0f * s);

            // Sleek dark slate-glass card body + top accent hairline (matches GTA 6 hover card!)
            gfx.DrawRoundedRect(cx, cy, cardW, cardH, 6.0f * s, UI::RGBA(18, 25, 34, 240), 10);
            gfx.DrawRoundedRectOutline(cx, cy, cardW, cardH, 6.0f * s, UI::RGBA(255, 255, 255, 34), 1.0f * s, 10);
            gfx.DrawRect(cx + 2.0f * s, cy, cardW - 4.0f * s, 2.4f * s, UI::RGBA(218, 232, 244, 235));

            // 1) Header: square icon badge (matching GTA 6 solid color + black icon!) + Bayon title
            float curY = cy + 12.0f * s;
            float badgeSz = 32.0f * s;
            D3DCOLOR badgeBg, badgeFg, badgeRim;
            getMarkerStyle(m.kind, m.letter, false, badgeBg, badgeFg, badgeRim);

            gfx.DrawRoundedRect(cx + padX, curY, badgeSz, badgeSz, 4.0f * s, badgeBg, 6);
            float icx = cx + padX + badgeSz * 0.5f;
            float icy = curY + badgeSz * 0.5f;
            float isz = badgeSz * 0.64f;
            DrawMarkerGlyph(gfx, m, icx, icy, isz, badgeFg, badgeBg, 17.5f * s);

            gfx.DrawText(m.label, cx + padX + badgeSz + 11.0f * s, curY + 3.0f * s, UI::FontStyle::BebasCaps, 24.0f * s,
                         kGta4White, UI::Align::Left, false);
            curY += headerH;

            // 2) Subtitle row (with crisp cash-green $ icon when payout applies!)
            if (!m.subtitle.empty()) {
                float subX = cx + padX;
                if (m.detailIsCash) {
                    gfx.DrawText("$", subX + 2.0f * s, curY - 1.0f * s, UI::FontStyle::CoolveticaBold, 15.0f * s,
                                 UI::RGBA(110, 224, 146, 255), UI::Align::Left, false);
                    subX += 16.0f * s;
                }
                gfx.DrawText(m.subtitle, subX, curY, UI::FontStyle::CoolveticaBold, 13.5f * s,
                             UI::RGBA(218, 228, 240, 240), UI::Align::Left, false);
                curY += subH;
            }

            // 3) One-sentence wrapped description
            if (!descLines.empty()) {
                for (const auto& ln : descLines) {
                    gfx.DrawText(ln, cx + padX, curY, UI::FontStyle::Coolvetica, 13.5f * s,
                                 UI::RGBA(200, 212, 226, 232), UI::Align::Left, false);
                    curY += 18.5f * s;
                }
                curY += 10.0f * s;
            }

            // 4) Hairline-separated Payout / Service Detail row
            if (!m.detailLabel.empty()) {
                gfx.DrawRect(cx + padX, curY, innerW, 1.0f, UI::RGBA(255, 255, 255, 36));
                D3DCOLOR valCol = m.detailIsCash ? UI::RGBA(110, 228, 148, 255) : UI::RGBA(232, 238, 246, 240);
                gfx.DrawText(m.detailLabel, cx + padX, curY + 7.5f * s, UI::FontStyle::BebasCaps, 16.5f * s,
                             UI::RGBA(210, 220, 232, 235), UI::Align::Left, false);
                gfx.DrawText(m.detailValue, cx + cardW - padX, curY + 7.5f * s, UI::FontStyle::BebasCaps, 16.5f * s,
                             valCol, UI::Align::Right, false);
                curY += detH;
            }

            // 5) Footer row: Distance on left + Track hint on right
            gfx.DrawRect(cx + padX, curY, innerW, 1.0f, UI::RGBA(255, 255, 255, 36));
            gfx.DrawText(distBuf, cx + padX, curY + 7.5f * s, UI::FontStyle::BebasCaps, 16.5f * s,
                         kGta4White, UI::Align::Left, false);
            gfx.DrawText("DBL-CLICK TO TRACK", cx + cardW - padX, curY + 9.0f * s, UI::FontStyle::CoolveticaBold, 11.5f * s,
                         kGta4Gold, UI::Align::Right, false);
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
                else if (i == 6) gfx.DrawFoodIcon(cx, cy, sz, icoCol);
            }
        }

        // 8) Bottom-Right Control Legend (Themed!)
        {
            struct HintItem { const char* label; const char* key; };
            const HintItem hints[6] = {
                { "SETTINGS",      "TAB" },
                { "RECENTER",      "C" },
                { "2D VIEW",       "V" },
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

        // 9) Shared Top Bar + Crisp Vector Mouse Cursor (with clickable NIKO | MAP | SETTINGS tabs!)
        drawTopBarAndCursor(0);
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
                         const std::vector<PoliceBlip3D>& copUnits, float animSec, D3DCOLOR gpsThemeCol) {
        IDirect3DDevice9* dev = gfx.device;
        if (!dev || radW < 20.0f || radH < 20.0f) return;

        // Lazily create lightweight 768x512 RenderTarget + matching DepthStencil (released cleanly in OnLostDevice!)
        if (!miniRT) {
            if (FAILED(dev->CreateTexture(kMiniRtW, kMiniRtH, 1, D3DUSAGE_RENDERTARGET,
                                          D3DFMT_A8R8G8B8, D3DPOOL_DEFAULT, &miniRT, nullptr)) || !miniRT) {
                return;
            }
        }
        if (!miniDS) {
            if (FAILED(dev->CreateDepthStencilSurface(kMiniRtW, kMiniRtH, D3DFMT_D24S8,
                                                      D3DMULTISAMPLE_NONE, 0, TRUE, &miniDS, nullptr))) {
                dev->CreateDepthStencilSurface(kMiniRtW, kMiniRtH, D3DFMT_D16,
                                               D3DMULTISAMPLE_NONE, 0, TRUE, &miniDS, nullptr);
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

        // Bind matching 768x512 DepthStencil for hardware Z-buffered 3D city mesh!
        dev->SetDepthStencilSurface(miniDS);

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

            // 2) Camera aligned to GTA IV's minimap heading at dramatic 44-52 deg 3D navigation angle & tighter zoom!
            //    Supports BOTH Left-Alt expanded minimap AND 'T' key radar zoom-out!
            float yawRad    = camHeadingDeg * (UI::kPi / 180.0f);
            float basePitch = isExpanded ? 52.0f : 44.0f;
            float pitchDeg  = basePitch + (62.0f - basePitch) * zoomOutEase;
            float pitchRad  = pitchDeg * (UI::kPi / 180.0f);
            float speedZoom = Clamp(speedMs * 2.0f, 0.0f, 75.0f);
            float baseDist  = (isExpanded ? 245.0f : 132.0f) + speedZoom;
            float dist      = baseDist + zoomOutEase * 220.0f;

            float sy = std::sin(yawRad), cy = std::cos(yawRad);
            float lookAhead = dist * 0.26f;
            float tgtX = playerX + sy * lookAhead;
            float tgtY = playerY + cy * lookAhead;

            float cp = std::cos(pitchRad), sp = std::sin(pitchRad);
            float eX = tgtX - sy * cp * dist;
            float eY = tgtY - cy * cp * dist;
            float eZ = std::max(25.0f, sp * dist);

            Mat4 mView = MatLookAtMap(eX, eY, eZ, tgtX, tgtY, 0.0f, 0.0f, 0.0f, 1.0f);
            Mat4 mProj = MatPerspectiveFovLH(44.0f * (UI::kPi / 180.0f), radW / std::max(1.0f, radH), 8.0f, 6000.0f);
            Mat4 mVp   = MatMul(mView, mProj);

            // SOLID opaque borderless 3D buildings + crisp wider themed GPS Route ON TOP!
            D3DCOLOR gpsCol = gpsThemeCol;
            Render3DTerrainAndBuildings(gfx, isDark, 0.0f, 0.0f, rwF, rhF,
                                        mView, mProj, mVp,
                                        eX, eY, eZ, tgtX, tgtY, dist, pitchDeg,
                                        340, false, 0.78f, 255, true, gpsRoute, isExpanded ? 14.5f : 13.0f, gpsCol,
                                        nullptr, true, playerX, playerY);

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

            // Helper: project a world target into miniRT, or clamp cleanly to minimap perimeter if off-screen!
            auto projectOrClampEdge = [&](float wx, float wy, float wz, float& outX, float& outY, bool& outClamped) {
                const float pad = 16.0f * rtScale;
                float sx = 0.0f, sy2 = 0.0f;
                bool ok = ProjectWithMat(mVp, wx, wy, wz, 0.0f, 0.0f, rwF, rhF, sx, sy2);
                if (ok && sx >= pad && sx <= rwF - pad && sy2 >= pad && sy2 <= rhF - pad) {
                    outX = sx; outY = sy2; outClamped = false;
                    return;
                }
                float dx = wx - playerX;
                float dy = wy - playerY;
                float worldBear = std::atan2(dx, dy);
                float relRad = worldBear - yawRad;
                float dirX =  std::sin(relRad);
                float dirY = -std::cos(relRad);
                float cxM = rwF * 0.5f, cyM = rhF * 0.5f;
                float halfW = rwF * 0.5f - pad, halfH = rhF * 0.5f - pad;
                float tx = (std::fabs(dirX) > 1e-4f) ? (halfW / std::fabs(dirX)) : 1e9f;
                float ty = (std::fabs(dirY) > 1e-4f) ? (halfH / std::fabs(dirY)) : 1e9f;
                float tE = std::min(tx, ty);
                outX = Clamp(cxM + dirX * tE, pad, rwF - pad);
                outY = Clamp(cyM + dirY * tE, pad, rhF - pad);
                outClamped = true;
            };

            // 3) Nearby 3D-projected markers inside miniRT (active mission objectives NEVER cull & clamp to edge!)
            const float miniR = (isExpanded ? 10.8f : 9.8f) * rtScale;
            const float cullR = (isExpanded || zoomOutEase > 0.2f) ? 720.0f : 480.0f;
            for (const auto& m : markers) {
                bool isActiveObj = (m.kind == MarkerKind::Mission && m.letter == '!');
                float sx = 0.0f, sy2 = 0.0f;
                bool clamped = false;
                if (isActiveObj) {
                    projectOrClampEdge(m.x, m.y, m.z + 8.0f, sx, sy2, clamped);
                    // Classic GTA IV bright yellow pulsing mission objective blip!
                    float pulse = 0.5f + 0.5f * std::sin(animSec * 5.0f);
                    float objR = (clamped ? 7.8f : 8.6f) * rtScale;
                    D3DCOLOR gtaYellow = UI::RGBA(252, 206, 44, 255);
                    gfx.DrawCircle(sx, sy2, objR + (3.5f + 2.5f * pulse) * rtScale, UI::WithAlpha(gtaYellow, 0.32f + 0.18f * pulse), 18);
                    gfx.DrawCircle(sx, sy2, objR + 2.2f * rtScale, UI::RGBA(10, 12, 16, 240), 18);
                    gfx.DrawCircle(sx, sy2, objR, gtaYellow, 18);
                    continue;
                }

                float dx = m.x - playerX;
                float dy = m.y - playerY;
                if (dx * dx + dy * dy > cullR * cullR) continue;

                if (!ProjectWithMat(mVp, m.x, m.y, m.z + 10.0f, 0.0f, 0.0f, rwF, rhF, sx, sy2)) continue;
                if (sx < -28.0f || sx > rwF + 28.0f || sy2 < -28.0f || sy2 > rhF + 28.0f) continue;

                // GTA 6 style solid colored badges with crisp BLACK icons on 3D minimap!
                D3DCOLOR bg = GetMarkerBadgeColor(m.kind, m.letter);
                D3DCOLOR fg = UI::RGBA(14, 16, 20, 255);

                gfx.DrawCircle(sx, sy2, miniR + 2.0f, UI::RGBA(0, 0, 0, 210), 16);
                gfx.DrawCircle(sx, sy2, miniR, bg, 16);
                float isz = miniR * 1.38f;
                DrawMarkerGlyph(gfx, m, sx, sy2, isz, fg, bg, 14.0f * rtScale);
            }

            // 4) Active Waypoint (GTA 6 style 4-gap segmented ring — shown BOTH up close AND when far on the edge!)
            if (hasWaypoint) {
                float wx = 0.0f, wy = 0.0f;
                bool wpClamped = false;
                projectOrClampEdge(wpX, wpY, 8.0f, wx, wy, wpClamped);
                float innerR = (wpClamped ? 9.5f : 13.5f) * rtScale;
                float outerR = (wpClamped ? 12.2f : 16.5f) * rtScale;
                const float kCenters[4] = { 0.0f, 90.0f, 180.0f, 270.0f };
                for (int k = 0; k < 4; ++k) {
                    float startD = kCenters[k] - 27.0f;
                    gfx.DrawRingArc(wx, wy, innerR - 1.4f * rtScale, outerR + 1.4f * rtScale, startD - 2.0f, 58.0f, UI::RGBA(8, 12, 16, 215), 14);
                    gfx.DrawRingArc(wx, wy, innerR, outerR, startD, 54.0f, gpsThemeCol, 14);
                }
                if (wpClamped) {
                    gfx.DrawCircle(wx, wy, 4.2f * rtScale, UI::RGBA(10, 12, 16, 235), 14);
                    gfx.DrawCircle(wx, wy, 2.8f * rtScale, gpsThemeCol, 14);
                } else {
                    bool overMarker = false;
                    for (const auto& m : markers) {
                        if (std::hypot(m.x - wpX, m.y - wpY) < 28.0f) { overMarker = true; break; }
                    }
                    if (!overMarker) {
                        gfx.DrawCircle(wx, wy, 5.4f * rtScale, UI::RGBA(10, 12, 16, 235), 16);
                        gfx.DrawCircle(wx, wy, 3.8f * rtScale, gpsThemeCol, 16);
                    }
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
