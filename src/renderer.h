#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d9.h>
#include <objidl.h>
#include <algorithm>
using std::min;
using std::max;
#include <gdiplus.h>
#include <cstdint>
#include <cmath>
#include <cstring>
#include <cctype>
#include <string>
#include <vector>
#include <unordered_map>

#pragma comment(lib, "d3d9.lib")
#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "gdi32.lib")

namespace UI {

constexpr float kPi = 3.14159265358979323846f;

inline D3DCOLOR RGBA(uint8_t r, uint8_t g, uint8_t b, uint8_t a = 255) {
    return D3DCOLOR_ARGB(a, r, g, b);
}

inline D3DCOLOR WithAlpha(D3DCOLOR col, float alphaMul) {
    int a = static_cast<int>(((col >> 24) & 0xFF) * alphaMul);
    if (a < 0) a = 0;
    if (a > 255) a = 255;
    return (col & 0x00FFFFFF) | (static_cast<D3DCOLOR>(a) << 24);
}

struct Vertex2D {
    float x, y, z, rhw;
    D3DCOLOR color;
};

struct TexVertex2D {
    float x, y, z, rhw;
    D3DCOLOR color;
    float u, v;
};

constexpr DWORD kFvfColor = D3DFVF_XYZRHW | D3DFVF_DIFFUSE;
constexpr DWORD kFvfTex   = D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1;

enum class FontStyle : int {
    BebasCaps      = 0,  // Bayon (ALL CAPS)           -> Vehicle/Area names, Wheel headers & weapon names
    Coolvetica     = 1,  // Plus Jakarta Sans Regular  -> UI text, compass, GPS nav, wheel ammo
    CoolveticaBold = 2,  // Plus Jakarta Sans Bold     -> Emphasized UI labels (GPS turn instruction, compass)
    GtaMoneyAmmo   = 3,  // Pricedown Bl               -> Iconic GTA money & ammo numerals with crisp black outline
    PricedownTitle = 4,  // Pricedown Bl (large)       -> GTA 6 cinematic Wasted / Busted title (soft shadow, no heavy stroke)
    Count          = 5
};

enum class Align : int {
    Left   = 0,
    Center = 1,
    Right  = 2
};

enum class TurnType : int {
    Straight   = 0,
    TurnLeft   = 1,
    TurnRight  = 2,
    KeepLeft   = 3,
    KeepRight  = 4,
    SharpLeft  = 5,
    SharpRight = 6,
    UTurn      = 7,
    Arrived    = 8
};

struct CachedTexture {
    IDirect3DTexture9* tex = nullptr;
    int width    = 0;
    int height   = 0;
    int padX     = 0;
    int padY     = 0;
    int advanceW = 0;
    uint64_t lastUsedFrame = 0;
};

class Renderer {
public:
    IDirect3DDevice9*     device     = nullptr;
    IDirect3DStateBlock9* stateBlock = nullptr;
    ULONG_PTR             gdiToken   = 0;
    bool                  gdiReady   = false;
    float                 screenW    = 1920.0f;
    float                 screenH    = 1080.0f;
    uint64_t              frameCount = 0;

    bool hasBebas        = false;
    bool hasBayon        = false;
    bool hasJakarta      = false;
    bool hasJakartaBold  = false;
    bool hasPricedown    = false;
    std::vector<std::wstring> loadedFontFiles;

    std::unordered_map<std::string, CachedTexture> textCache;
    std::unordered_map<std::string, CachedTexture> imageCache;
    std::vector<Vertex2D> vbuf;

    // Real-time D3D9 GPU Kawase blur ping-pong render targets (for weapon wheel backdrop)
    IDirect3DTexture9* blurTexA = nullptr;
    IDirect3DTexture9* blurTexB = nullptr;
    int                blurW    = 0;
    int                blurH    = 0;

    static std::wstring Utf8ToWide(const std::string& s) {
        if (s.empty()) return L"";
        int wlen = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
        if (wlen <= 1) return L"";
        std::wstring ws(wlen - 1, L'\0');
        MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &ws[0], wlen);
        return ws;
    }

    static std::string ToUpperAscii(const std::string& s) {
        std::string out = s;
        for (char& c : out) {
            if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
        }
        return out;
    }

    // Load custom .ttf and .otf fonts into this process privately via Win32 GDI (supports CFF .otf natively!)
    int LoadCustomFonts(const std::string& fontsDir) {
        if (fontsDir.empty()) return 0;
        int loaded = 0;
        auto tryLoad = [&](const char* fileName, bool& flag) {
            std::string full = fontsDir + "\\" + fileName;
            std::wstring wfull = Utf8ToWide(full);
            if (!wfull.empty() && AddFontResourceExW(wfull.c_str(), FR_PRIVATE, 0) > 0) {
                loadedFontFiles.push_back(wfull);
                flag = true;
                ++loaded;
            }
        };
        tryLoad("BebasNeue.ttf",               hasBebas);
        tryLoad("Bayon-Regular.ttf",           hasBayon);
        tryLoad("PlusJakartaSans-Regular.ttf", hasJakarta);
        tryLoad("PlusJakartaSans-Bold.ttf",    hasJakartaBold);
        tryLoad("Pricedown.otf",               hasPricedown);
        return loaded;
    }

    void InitGdiPlus() {
        if (!gdiReady) {
            Gdiplus::GdiplusStartupInput input;
            if (Gdiplus::GdiplusStartup(&gdiToken, &input, nullptr) == Gdiplus::Ok) {
                gdiReady = true;
            }
        }
    }

    void Shutdown() {
        OnLostDevice();
        for (const auto& wf : loadedFontFiles) {
            RemoveFontResourceExW(wf.c_str(), FR_PRIVATE, 0);
        }
        loadedFontFiles.clear();
        hasBebas = hasBayon = hasJakarta = hasJakartaBold = hasPricedown = false;
        if (gdiReady) {
            Gdiplus::GdiplusShutdown(gdiToken);
            gdiReady = false;
        }
    }

    void ReleaseBlurTargets() {
        if (blurTexA) { blurTexA->Release(); blurTexA = nullptr; }
        if (blurTexB) { blurTexB->Release(); blurTexB = nullptr; }
        blurW = blurH = 0;
    }

    void OnLostDevice() {
        ReleaseBlurTargets();
        if (stateBlock) {
            stateBlock->Release();
            stateBlock = nullptr;
        }
        for (auto& kv : textCache) {
            if (kv.second.tex) kv.second.tex->Release();
        }
        textCache.clear();
        for (auto& kv : imageCache) {
            if (kv.second.tex) kv.second.tex->Release();
        }
        imageCache.clear();
    }

    bool BeginFrame(IDirect3DDevice9* dev) {
        if (!dev) return false;
        device = dev;
        InitGdiPlus();

        D3DVIEWPORT9 vp{};
        if (FAILED(device->GetViewport(&vp)) || vp.Width < 320 || vp.Height < 200) {
            return false;
        }
        screenW = static_cast<float>(vp.Width);
        screenH = static_cast<float>(vp.Height);
        ++frameCount;

        if (!stateBlock) {
            if (FAILED(device->CreateStateBlock(D3DSBT_ALL, &stateBlock))) {
                return false;
            }
        }
        stateBlock->Capture();

        device->SetVertexShader(nullptr);
        device->SetPixelShader(nullptr);
        device->SetTexture(0, nullptr);
        device->SetRenderState(D3DRS_ZENABLE, D3DZB_FALSE);
        device->SetRenderState(D3DRS_ZWRITEENABLE, FALSE);
        device->SetRenderState(D3DRS_LIGHTING, FALSE);
        device->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
        device->SetRenderState(D3DRS_FOGENABLE, FALSE);
        device->SetRenderState(D3DRS_ALPHATESTENABLE, FALSE);
        device->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
        device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
        device->SetRenderState(D3DRS_SEPARATEALPHABLENDENABLE, FALSE);
        device->SetRenderState(D3DRS_SCISSORTESTENABLE, FALSE);
        device->SetRenderState(D3DRS_STENCILENABLE, FALSE);
        device->SetRenderState(D3DRS_SRGBWRITEENABLE, FALSE);
        device->SetRenderState(D3DRS_COLORWRITEENABLE, 0x0F);

        device->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        device->SetTextureStageState(0, D3DTSS_COLORARG1, D3DTA_TEXTURE);
        device->SetTextureStageState(0, D3DTSS_COLORARG2, D3DTA_DIFFUSE);
        device->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
        device->SetTextureStageState(0, D3DTSS_ALPHAARG1, D3DTA_TEXTURE);
        device->SetTextureStageState(0, D3DTSS_ALPHAARG2, D3DTA_DIFFUSE);
        device->SetTextureStageState(1, D3DTSS_COLOROP, D3DTOP_DISABLE);
        device->SetTextureStageState(1, D3DTSS_ALPHAOP, D3DTOP_DISABLE);

        device->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
        device->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
        device->SetSamplerState(0, D3DSAMP_MIPFILTER, D3DTEXF_LINEAR);
        device->SetSamplerState(0, D3DSAMP_ADDRESSU, D3DTADDRESS_CLAMP);
        device->SetSamplerState(0, D3DSAMP_ADDRESSV, D3DTADDRESS_CLAMP);

        return true;
    }

    void EndFrame() {
        // Keep blurTexA/blurTexB cached across frames (released only in OnLostDevice)
        // so DXVK never churns D3DUSAGE_RENDERTARGET Vulkan allocations 60x/sec!
        if (stateBlock) {
            stateBlock->Apply();
        }
        if (textCache.size() > 120) {
            for (auto it = textCache.begin(); it != textCache.end(); ) {
                if (frameCount - it->second.lastUsedFrame > 240) {
                    if (it->second.tex) it->second.tex->Release();
                    it = textCache.erase(it);
                } else {
                    ++it;
                }
            }
        }
    }

    void SetColorMode() {
        device->SetTexture(0, nullptr);
        device->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_SELECTARG2);
        device->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_SELECTARG2);
        device->SetFVF(kFvfColor);
    }

    void SetTextureMode(IDirect3DTexture9* tex) {
        device->SetTexture(0, tex);
        device->SetTextureStageState(0, D3DTSS_COLOROP, D3DTOP_MODULATE);
        device->SetTextureStageState(0, D3DTSS_ALPHAOP, D3DTOP_MODULATE);
        device->SetFVF(kFvfTex);
    }

    void DrawRect(float x, float y, float w, float h, D3DCOLOR col) {
        if (w <= 0.0f || h <= 0.0f) return;
        float x0 = x - 0.5f, y0 = y - 0.5f, x1 = x + w - 0.5f, y1 = y + h - 0.5f;
        Vertex2D v[4] = {
            { x0, y0, 0.0f, 1.0f, col },
            { x1, y0, 0.0f, 1.0f, col },
            { x0, y1, 0.0f, 1.0f, col },
            { x1, y1, 0.0f, 1.0f, col }
        };
        SetColorMode();
        device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(Vertex2D));
    }

    // Silky-smooth GPU radial-elliptical spotlight dome rising above baseY (zero banding/pixelation!)
    void DrawEllipticalTopGlow(float cx, float baseY, float rx, float ry, D3DCOLOR centerCol, int segments = 48) {
        if (rx <= 0.5f || ry <= 0.5f) return;
        if (segments < 12) segments = 12;
        if (segments > 64) segments = 64;
        D3DCOLOR edgeCol = centerCol & 0x00FFFFFFu; // Same RGB, 0 alpha for clean hardware-interpolated fade
        vbuf.clear();
        vbuf.push_back({ cx - 0.5f, baseY - 0.5f, 0.0f, 1.0f, centerCol });
        for (int i = 0; i <= segments; ++i) {
            float ang = kPi * (1.0f - static_cast<float>(i) / static_cast<float>(segments)); // PI -> 0
            float px  = cx + std::cos(ang) * rx - 0.5f;
            float py  = baseY - std::sin(ang) * ry - 0.5f;
            vbuf.push_back({ px, py, 0.0f, 1.0f, edgeCol });
        }
        SetColorMode();
        device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, segments, vbuf.data(), sizeof(Vertex2D));
    }

    // Real-time D3D9 GPU Frosted-Glass Blur of the live game frame (zero dimming!)
    // Captures backbuffer via hardware bilinear downsample + 3 ping-pong 4-tap Kawase passes.
    void DrawBackdropBlur(float alpha) {
        if (!device || alpha <= 0.01f) return;
        if (alpha > 1.0f) alpha = 1.0f;

        IDirect3DSurface9* oldRT = nullptr;
        if (FAILED(device->GetRenderTarget(0, &oldRT)) || !oldRT) return;

        D3DSURFACE_DESC bbDesc{};
        if (FAILED(oldRT->GetDesc(&bbDesc)) || bbDesc.Width < 32 || bbDesc.Height < 32) {
            oldRT->Release();
            return;
        }

        int tw = std::max(120, static_cast<int>(bbDesc.Width) / 6);
        int th = std::max(68,  static_cast<int>(bbDesc.Height) / 6);

        if (!blurTexA || !blurTexB || blurW != tw || blurH != th) {
            if (blurTexA) { blurTexA->Release(); blurTexA = nullptr; }
            if (blurTexB) { blurTexB->Release(); blurTexB = nullptr; }
            blurW = blurH = 0;
            if (SUCCEEDED(device->CreateTexture(tw, th, 1, D3DUSAGE_RENDERTARGET, bbDesc.Format, D3DPOOL_DEFAULT, &blurTexA, nullptr)) &&
                SUCCEEDED(device->CreateTexture(tw, th, 1, D3DUSAGE_RENDERTARGET, bbDesc.Format, D3DPOOL_DEFAULT, &blurTexB, nullptr))) {
                blurW = tw;
                blurH = th;
            } else {
                if (blurTexA) { blurTexA->Release(); blurTexA = nullptr; }
                if (blurTexB) { blurTexB->Release(); blurTexB = nullptr; }
                oldRT->Release();
                return;
            }
        }

        IDirect3DSurface9* surfA = nullptr;
        IDirect3DSurface9* surfB = nullptr;
        if (FAILED(blurTexA->GetSurfaceLevel(0, &surfA)) || FAILED(blurTexB->GetSurfaceLevel(0, &surfB)) || !surfA || !surfB) {
            if (surfA) surfA->Release();
            if (surfB) surfB->Release();
            oldRT->Release();
            return;
        }

        // 1) Hardware-accelerated bilinear downsample of live game backbuffer into blurTexA
        if (FAILED(device->StretchRect(oldRT, nullptr, surfA, nullptr, D3DTEXF_LINEAR))) {
            surfA->Release();
            surfB->Release();
            oldRT->Release();
            return;
        }

        D3DVIEWPORT9 oldVp{};
        device->GetViewport(&oldVp);
        D3DVIEWPORT9 blurVp{};
        blurVp.X = 0; blurVp.Y = 0;
        blurVp.Width  = static_cast<DWORD>(tw);
        blurVp.Height = static_cast<DWORD>(th);
        blurVp.MinZ = 0.0f; blurVp.MaxZ = 1.0f;

        // 2) 3 ping-pong 4-tap Kawase blur passes (16-sample tent filter per pass -> silky smooth Gaussian!)
        const float kRadii[3] = { 0.75f, 1.50f, 2.35f };
        const float fw = static_cast<float>(tw);
        const float fh = static_cast<float>(th);
        const D3DCOLOR kTapCols[4] = {
            RGBA(255, 255, 255, 64),
            RGBA(255, 255, 255, 64),
            RGBA(255, 255, 255, 64),
            RGBA(255, 255, 255, 63)
        };

        IDirect3DTexture9* srcTex  = blurTexA;
        IDirect3DSurface9* dstSurf = surfB;
        IDirect3DTexture9* dstTex  = blurTexB;

        for (int p = 0; p < 3; ++p) {
            device->SetRenderTarget(0, dstSurf);
            device->SetViewport(&blurVp);
            device->Clear(0, nullptr, D3DCLEAR_TARGET, D3DCOLOR_ARGB(255, 0, 0, 0), 1.0f, 0);

            // Additive 4-tap sum (alpha weights sum to 255/255 = 1.000 -> zero brightness loss!)
            device->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
            device->SetRenderState(D3DRS_SRCBLEND,  D3DBLEND_SRCALPHA);
            device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
            device->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
            device->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
            device->SetSamplerState(0, D3DSAMP_ADDRESSU,  D3DTADDRESS_CLAMP);
            device->SetSamplerState(0, D3DSAMP_ADDRESSV,  D3DTADDRESS_CLAMP);
            SetTextureMode(srcTex);

            float du = kRadii[p] / fw;
            float dv = kRadii[p] / fh;
            const float offs[4][2] = { { -du, -dv }, { +du, -dv }, { -du, +dv }, { +du, +dv } };
            for (int t = 0; t < 4; ++t) {
                float u0 = 0.0f + offs[t][0], v0 = 0.0f + offs[t][1];
                float u1 = 1.0f + offs[t][0], v1 = 1.0f + offs[t][1];
                TexVertex2D q[4] = {
                    { -0.5f,      -0.5f,      0.0f, 1.0f, kTapCols[t], u0, v0 },
                    { fw - 0.5f,  -0.5f,      0.0f, 1.0f, kTapCols[t], u1, v0 },
                    { -0.5f,      fh - 0.5f,  0.0f, 1.0f, kTapCols[t], u0, v1 },
                    { fw - 0.5f,  fh - 0.5f,  0.0f, 1.0f, kTapCols[t], u1, v1 }
                };
                device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, q, sizeof(TexVertex2D));
            }

            // Ping-pong swap
            if (dstTex == blurTexB) {
                srcTex  = blurTexB;
                dstSurf = surfA;
                dstTex  = blurTexA;
            } else {
                srcTex  = blurTexA;
                dstSurf = surfB;
                dstTex  = blurTexB;
            }
        }

        // 3) Restore game backbuffer, viewport, and normal alpha blend, then composite blurred backdrop!
        device->SetRenderTarget(0, oldRT);
        device->SetViewport(&oldVp);
        device->SetRenderState(D3DRS_SRCBLEND,  D3DBLEND_SRCALPHA);
        device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);

        D3DCOLOR outCol = RGBA(255, 255, 255, static_cast<uint8_t>(std::round(255.0f * alpha)));
        TexVertex2D fq[4] = {
            { -0.5f,           -0.5f,           0.0f, 1.0f, outCol, 0.0f, 0.0f },
            { screenW - 0.5f,  -0.5f,           0.0f, 1.0f, outCol, 1.0f, 0.0f },
            { -0.5f,           screenH - 0.5f,  0.0f, 1.0f, outCol, 0.0f, 1.0f },
            { screenW - 0.5f,  screenH - 0.5f,  0.0f, 1.0f, outCol, 1.0f, 1.0f }
        };
        SetTextureMode(srcTex);
        device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, fq, sizeof(TexVertex2D));
        device->SetTexture(0, nullptr);

        surfA->Release();
        surfB->Release();
        oldRT->Release();
    }

    // Filmic D3D9 Multiply Color-Grade Pass: Output = DestColor * lerp(1.0, TintRGB, strength)
    // Preserves deep blacks while turning GTA IV's greyscale death/arrest screen into rich cinema blue/red!
    void DrawMultiplyRect(float x, float y, float w, float h, uint8_t tintR, uint8_t tintG, uint8_t tintB, float strength) {
        if (w <= 0.0f || h <= 0.0f || strength <= 0.001f) return;
        if (strength > 1.0f) strength = 1.0f;
        uint8_t r = static_cast<uint8_t>(255.0f + (static_cast<float>(tintR) - 255.0f) * strength);
        uint8_t g = static_cast<uint8_t>(255.0f + (static_cast<float>(tintG) - 255.0f) * strength);
        uint8_t b = static_cast<uint8_t>(255.0f + (static_cast<float>(tintB) - 255.0f) * strength);
        D3DCOLOR col = RGBA(r, g, b, 255);

        float x0 = x - 0.5f, y0 = y - 0.5f, x1 = x + w - 0.5f, y1 = y + h - 0.5f;
        Vertex2D v[4] = {
            { x0, y0, 0.0f, 1.0f, col },
            { x1, y0, 0.0f, 1.0f, col },
            { x0, y1, 0.0f, 1.0f, col },
            { x1, y1, 0.0f, 1.0f, col }
        };
        SetColorMode();
        device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_ZERO);
        device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_SRCCOLOR);
        device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(Vertex2D));
        device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
        device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    }

    // Helper: draw 1px analytic AA fringe around any closed convex/simple polygon (ImGui-style feathering!)
    void DrawPolyAAFringe(const std::pair<float, float>* pts, size_t n, D3DCOLOR col, float fringePx = 0.85f) {
        if (!pts || n < 3 || ((col >> 24) & 0xFF) == 0) return;
        D3DCOLOR zeroCol = col & 0x00FFFFFFu;
        // Compute signed area to determine winding (ensure outward normals point away from interior)
        float area2 = 0.0f;
        for (size_t i = 0; i < n; ++i) {
            const auto& a = pts[i];
            const auto& b = pts[(i + 1) % n];
            area2 += (a.first * b.second - b.first * a.second);
        }
        float sign = (area2 >= 0.0f) ? 1.0f : -1.0f; // screen Y-down: CW has area2 > 0, outward normal = (dy, -dx) * sign

        vbuf.clear();
        for (size_t i = 0; i < n; ++i) {
            const auto& p0 = pts[i];
            const auto& p1 = pts[(i + 1) % n];
            float dx = p1.first - p0.first;
            float dy = p1.second - p0.second;
            float len = std::sqrt(dx * dx + dy * dy);
            if (len < 0.001f) continue;
            float nx = ( dy / len) * sign * fringePx;
            float ny = (-dx / len) * sign * fringePx;
            Vertex2D a0 = { p0.first - 0.5f,      p0.second - 0.5f,      0.0f, 1.0f, col };
            Vertex2D a1 = { p1.first - 0.5f,      p1.second - 0.5f,      0.0f, 1.0f, col };
            Vertex2D b0 = { p0.first + nx - 0.5f, p0.second + ny - 0.5f, 0.0f, 1.0f, zeroCol };
            Vertex2D b1 = { p1.first + nx - 0.5f, p1.second + ny - 0.5f, 0.0f, 1.0f, zeroCol };
            vbuf.push_back(a0); vbuf.push_back(a1); vbuf.push_back(b0);
            vbuf.push_back(a1); vbuf.push_back(b1); vbuf.push_back(b0);
        }
        if (vbuf.size() >= 3) {
            SetColorMode();
            device->DrawPrimitiveUP(D3DPT_TRIANGLELIST, static_cast<UINT>(vbuf.size() / 3), vbuf.data(), sizeof(Vertex2D));
        }
    }

    void DrawQuad(float x0, float y0, float x1, float y1, float x2, float y2, float x3, float y3, D3DCOLOR col) {
        Vertex2D v[4] = {
            { x0 - 0.5f, y0 - 0.5f, 0.0f, 1.0f, col },
            { x1 - 0.5f, y1 - 0.5f, 0.0f, 1.0f, col },
            { x3 - 0.5f, y3 - 0.5f, 0.0f, 1.0f, col },
            { x2 - 0.5f, y2 - 0.5f, 0.0f, 1.0f, col }
        };
        SetColorMode();
        device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(Vertex2D));
        std::pair<float, float> poly[4] = { { x0, y0 }, { x1, y1 }, { x2, y2 }, { x3, y3 } };
        DrawPolyAAFringe(poly, 4, col, 0.80f);
    }

    void DrawGradientRectH(float x, float y, float w, float h, D3DCOLOR colL, D3DCOLOR colR) {
        if (w <= 0.0f || h <= 0.0f) return;
        float x0 = x - 0.5f, y0 = y - 0.5f, x1 = x + w - 0.5f, y1 = y + h - 0.5f;
        Vertex2D v[4] = {
            { x0, y0, 0.0f, 1.0f, colL },
            { x1, y0, 0.0f, 1.0f, colR },
            { x0, y1, 0.0f, 1.0f, colL },
            { x1, y1, 0.0f, 1.0f, colR }
        };
        SetColorMode();
        device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(Vertex2D));
    }

    void DrawGradientRectV(float x, float y, float w, float h, D3DCOLOR colT, D3DCOLOR colB) {
        if (w <= 0.0f || h <= 0.0f) return;
        float x0 = x - 0.5f, y0 = y - 0.5f, x1 = x + w - 0.5f, y1 = y + h - 0.5f;
        Vertex2D v[4] = {
            { x0, y0, 0.0f, 1.0f, colT },
            { x1, y0, 0.0f, 1.0f, colT },
            { x0, y1, 0.0f, 1.0f, colB },
            { x1, y1, 0.0f, 1.0f, colB }
        };
        SetColorMode();
        device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(Vertex2D));
    }

    void DrawRectOutline(float x, float y, float w, float h, D3DCOLOR col, float t = 1.0f) {
        DrawRect(x, y, w, t, col);
        DrawRect(x, y + h - t, w, t, col);
        DrawRect(x, y + t, t, h - 2.0f * t, col);
        DrawRect(x + w - t, y + t, t, h - 2.0f * t, col);
    }

    void BuildRoundedOutlinePts4(std::vector<std::pair<float, float>>& pts, float x, float y, float w, float h,
                                 float rTL, float rTR, float rBR, float rBL, int segs = 6) {
        pts.clear();
        float maxR = std::min(w * 0.5f, h * 0.5f);
        float radii[4] = { std::min(rTR, maxR), std::min(rBR, maxR), std::min(rBL, maxR), std::min(rTL, maxR) };
        const float cx[4] = { x + w - radii[0], x + w - radii[1], x + radii[2], x + radii[3] };
        const float cy[4] = { y + radii[0],     y + h - radii[1], y + h - radii[2], y + radii[3] };
        const float a0[4] = { -kPi * 0.5f, 0.0f, kPi * 0.5f, kPi };
        for (int c = 0; c < 4; ++c) {
            if (radii[c] < 0.5f) {
                pts.push_back({ cx[c], cy[c] });
            } else {
                for (int i = 0; i <= segs; ++i) {
                    float a = a0[c] + (kPi * 0.5f) * (static_cast<float>(i) / segs);
                    pts.push_back({ cx[c] + std::cos(a) * radii[c], cy[c] + std::sin(a) * radii[c] });
                }
            }
        }
    }

    void DrawRoundedRect4(float x, float y, float w, float h, float rTL, float rTR, float rBR, float rBL, D3DCOLOR col, int segs = 10) {
        if (w <= 0.0f || h <= 0.0f) return;
        segs = std::max(segs, 10);
        std::vector<std::pair<float, float>> pts, outerPts;
        BuildRoundedOutlinePts4(pts, x, y, w, h, rTL, rTR, rBR, rBL, segs);
        vbuf.clear();
        vbuf.push_back({ x + w * 0.5f - 0.5f, y + h * 0.5f - 0.5f, 0.0f, 1.0f, col });
        for (const auto& pt : pts) {
            vbuf.push_back({ pt.first - 0.5f, pt.second - 0.5f, 0.0f, 1.0f, col });
        }
        vbuf.push_back({ pts[0].first - 0.5f, pts[0].second - 0.5f, 0.0f, 1.0f, col });
        SetColorMode();
        device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, static_cast<UINT>(pts.size()), vbuf.data(), sizeof(Vertex2D));

        // 1px smooth outer AA fringe
        constexpr float kAA = 0.85f;
        BuildRoundedOutlinePts4(outerPts, x - kAA, y - kAA, w + 2.0f * kAA, h + 2.0f * kAA,
            rTL > 0.5f ? rTL + kAA : 0.0f, rTR > 0.5f ? rTR + kAA : 0.0f,
            rBR > 0.5f ? rBR + kAA : 0.0f, rBL > 0.5f ? rBL + kAA : 0.0f, segs);
        if (outerPts.size() == pts.size() && !pts.empty()) {
            D3DCOLOR zeroCol = col & 0x00FFFFFFu;
            vbuf.clear();
            for (size_t i = 0; i <= pts.size(); ++i) {
                size_t idx = i % pts.size();
                vbuf.push_back({ pts[idx].first - 0.5f,      pts[idx].second - 0.5f,      0.0f, 1.0f, col });
                vbuf.push_back({ outerPts[idx].first - 0.5f, outerPts[idx].second - 0.5f, 0.0f, 1.0f, zeroCol });
            }
            device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, static_cast<UINT>(vbuf.size() - 2), vbuf.data(), sizeof(Vertex2D));
        }
    }

    void DrawRoundedRect(float x, float y, float w, float h, float r, D3DCOLOR col, int segs = 10) {
        DrawRoundedRect4(x, y, w, h, r, r, r, r, col, segs);
    }

    void DrawRoundedRectOutline4(float x, float y, float w, float h, float rTL, float rTR, float rBR, float rBL, D3DCOLOR col, float thickness = 1.5f, int segs = 10) {
        if (w <= 0.0f || h <= 0.0f) return;
        segs = std::max(segs, 10);
        std::vector<std::pair<float, float>> outer, inner, outerAA, innerAA;
        BuildRoundedOutlinePts4(outer, x, y, w, h, rTL, rTR, rBR, rBL, segs);
        BuildRoundedOutlinePts4(inner, x + thickness, y + thickness, w - 2.0f * thickness, h - 2.0f * thickness,
            std::max(0.0f, rTL - thickness), std::max(0.0f, rTR - thickness),
            std::max(0.0f, rBR - thickness), std::max(0.0f, rBL - thickness), segs);
        if (outer.size() != inner.size() || outer.empty()) return;

        vbuf.clear();
        for (size_t i = 0; i <= outer.size(); ++i) {
            size_t idx = i % outer.size();
            vbuf.push_back({ outer[idx].first - 0.5f, outer[idx].second - 0.5f, 0.0f, 1.0f, col });
            vbuf.push_back({ inner[idx].first - 0.5f, inner[idx].second - 0.5f, 0.0f, 1.0f, col });
        }
        SetColorMode();
        device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, static_cast<UINT>(vbuf.size() - 2), vbuf.data(), sizeof(Vertex2D));

        // Smooth 0.85px outer + inner AA fringes
        constexpr float kAA = 0.85f;
        D3DCOLOR zeroCol = col & 0x00FFFFFFu;
        BuildRoundedOutlinePts4(outerAA, x - kAA, y - kAA, w + 2.0f * kAA, h + 2.0f * kAA,
            rTL > 0.5f ? rTL + kAA : 0.0f, rTR > 0.5f ? rTR + kAA : 0.0f,
            rBR > 0.5f ? rBR + kAA : 0.0f, rBL > 0.5f ? rBL + kAA : 0.0f, segs);
        if (outerAA.size() == outer.size()) {
            vbuf.clear();
            for (size_t i = 0; i <= outer.size(); ++i) {
                size_t idx = i % outer.size();
                vbuf.push_back({ outer[idx].first - 0.5f,   outer[idx].second - 0.5f,   0.0f, 1.0f, col });
                vbuf.push_back({ outerAA[idx].first - 0.5f, outerAA[idx].second - 0.5f, 0.0f, 1.0f, zeroCol });
            }
            device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, static_cast<UINT>(vbuf.size() - 2), vbuf.data(), sizeof(Vertex2D));
        }
        float tIn = thickness + kAA;
        if (w > 2.0f * tIn && h > 2.0f * tIn) {
            BuildRoundedOutlinePts4(innerAA, x + tIn, y + tIn, w - 2.0f * tIn, h - 2.0f * tIn,
                std::max(0.0f, rTL - tIn), std::max(0.0f, rTR - tIn),
                std::max(0.0f, rBR - tIn), std::max(0.0f, rBL - tIn), segs);
            if (innerAA.size() == inner.size()) {
                vbuf.clear();
                for (size_t i = 0; i <= inner.size(); ++i) {
                    size_t idx = i % inner.size();
                    vbuf.push_back({ inner[idx].first - 0.5f,   inner[idx].second - 0.5f,   0.0f, 1.0f, col });
                    vbuf.push_back({ innerAA[idx].first - 0.5f, innerAA[idx].second - 0.5f, 0.0f, 1.0f, zeroCol });
                }
                device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, static_cast<UINT>(vbuf.size() - 2), vbuf.data(), sizeof(Vertex2D));
            }
        }
    }

    void DrawRoundedRectOutline(float x, float y, float w, float h, float r, D3DCOLOR col, float thickness = 1.5f, int segs = 10) {
        DrawRoundedRectOutline4(x, y, w, h, r, r, r, r, col, thickness, segs);
    }

    // Rounded vertical gradient rectangle (for sleek rounded Weapon Wheel glows!)
    void DrawRoundedGradientRectV(float x, float y, float w, float h, float rTL, float rTR, float rBR, float rBL, D3DCOLOR colT, D3DCOLOR colB, int segs = 6) {
        if (w <= 0.0f || h <= 0.0f) return;
        std::vector<std::pair<float, float>> pts;
        BuildRoundedOutlinePts4(pts, x, y, w, h, rTL, rTR, rBR, rBL, segs);
        auto lerpCol = [&](float t) -> D3DCOLOR {
            if (t < 0.0f) t = 0.0f;
            if (t > 1.0f) t = 1.0f;
            int a0 = (colT >> 24) & 0xFF, r0 = (colT >> 16) & 0xFF, g0 = (colT >> 8) & 0xFF, b0 = colT & 0xFF;
            int a1 = (colB >> 24) & 0xFF, r1 = (colB >> 16) & 0xFF, g1 = (colB >> 8) & 0xFF, b1 = colB & 0xFF;
            return D3DCOLOR_ARGB(
                static_cast<uint8_t>(a0 + (a1 - a0) * t),
                static_cast<uint8_t>(r0 + (r1 - r0) * t),
                static_cast<uint8_t>(g0 + (g1 - g0) * t),
                static_cast<uint8_t>(b0 + (b1 - b0) * t));
        };
        vbuf.clear();
        vbuf.push_back({ x + w * 0.5f - 0.5f, y + h * 0.5f - 0.5f, 0.0f, 1.0f, lerpCol(0.5f) });
        for (const auto& pt : pts) {
            float t = (pt.second - y) / h;
            vbuf.push_back({ pt.first - 0.5f, pt.second - 0.5f, 0.0f, 1.0f, lerpCol(t) });
        }
        vbuf.push_back({ pts[0].first - 0.5f, pts[0].second - 0.5f, 0.0f, 1.0f, lerpCol((pts[0].second - y) / h) });
        SetColorMode();
        device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, static_cast<UINT>(pts.size()), vbuf.data(), sizeof(Vertex2D));
    }

    void DrawCircle(float cx, float cy, float r, D3DCOLOR col, int segs = 32) {
        if (r <= 0.2f) return;
        segs = std::max(segs, (r >= 8.0f) ? 36 : 20);
        constexpr float kAA = 0.85f;
        float coreR = std::max(0.2f, r - kAA * 0.45f);
        float outR  = r + kAA * 0.55f;
        D3DCOLOR zeroCol = col & 0x00FFFFFFu;

        // Core filled disc
        vbuf.clear();
        vbuf.push_back({ cx - 0.5f, cy - 0.5f, 0.0f, 1.0f, col });
        for (int i = 0; i <= segs; ++i) {
            float a = (2.0f * kPi * i) / segs;
            vbuf.push_back({ cx + std::cos(a) * coreR - 0.5f, cy + std::sin(a) * coreR - 0.5f, 0.0f, 1.0f, col });
        }
        SetColorMode();
        device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, static_cast<UINT>(segs), vbuf.data(), sizeof(Vertex2D));

        // 1px smooth outer AA fringe
        vbuf.clear();
        for (int i = 0; i <= segs; ++i) {
            float a = (2.0f * kPi * i) / segs;
            float c = std::cos(a), s = std::sin(a);
            vbuf.push_back({ cx + c * coreR - 0.5f, cy + s * coreR - 0.5f, 0.0f, 1.0f, col });
            vbuf.push_back({ cx + c * outR  - 0.5f, cy + s * outR  - 0.5f, 0.0f, 1.0f, zeroCol });
        }
        device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, static_cast<UINT>(vbuf.size() - 2), vbuf.data(), sizeof(Vertex2D));
    }

    void DrawRingArc(float cx, float cy, float innerR, float outerR, float startDeg, float sweepDeg, D3DCOLOR col, int segs = 48) {
        if (sweepDeg <= 0.1f || outerR <= innerR) return;
        if (sweepDeg > 360.0f) sweepDeg = 360.0f;
        segs = std::max(segs, 48);
        int steps = std::max(8, static_cast<int>(segs * (sweepDeg / 360.0f)));
        constexpr float kAA = 0.85f;
        float coreOut = std::max(innerR, outerR - kAA * 0.35f);
        float coreIn  = std::min(coreOut, innerR + kAA * 0.35f);
        float aaOut   = outerR + kAA * 0.65f;
        float aaIn    = std::max(0.0f, innerR - kAA * 0.65f);
        D3DCOLOR zeroCol = col & 0x00FFFFFFu;

        // Core solid arc
        vbuf.clear();
        for (int i = 0; i <= steps; ++i) {
            float deg = startDeg + sweepDeg * (static_cast<float>(i) / steps);
            float rad = deg * (kPi / 180.0f);
            float c = std::cos(rad), s = std::sin(rad);
            vbuf.push_back({ cx + c * coreOut - 0.5f, cy + s * coreOut - 0.5f, 0.0f, 1.0f, col });
            vbuf.push_back({ cx + c * coreIn  - 0.5f, cy + s * coreIn  - 0.5f, 0.0f, 1.0f, col });
        }
        SetColorMode();
        device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, static_cast<UINT>(vbuf.size() - 2), vbuf.data(), sizeof(Vertex2D));

        // Outer 1px AA fringe
        vbuf.clear();
        for (int i = 0; i <= steps; ++i) {
            float deg = startDeg + sweepDeg * (static_cast<float>(i) / steps);
            float rad = deg * (kPi / 180.0f);
            float c = std::cos(rad), s = std::sin(rad);
            vbuf.push_back({ cx + c * coreOut - 0.5f, cy + s * coreOut - 0.5f, 0.0f, 1.0f, col });
            vbuf.push_back({ cx + c * aaOut   - 0.5f, cy + s * aaOut   - 0.5f, 0.0f, 1.0f, zeroCol });
        }
        device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, static_cast<UINT>(vbuf.size() - 2), vbuf.data(), sizeof(Vertex2D));

        // Inner 1px AA fringe
        vbuf.clear();
        for (int i = 0; i <= steps; ++i) {
            float deg = startDeg + sweepDeg * (static_cast<float>(i) / steps);
            float rad = deg * (kPi / 180.0f);
            float c = std::cos(rad), s = std::sin(rad);
            vbuf.push_back({ cx + c * coreIn - 0.5f, cy + s * coreIn - 0.5f, 0.0f, 1.0f, col });
            vbuf.push_back({ cx + c * aaIn   - 0.5f, cy + s * aaIn   - 0.5f, 0.0f, 1.0f, zeroCol });
        }
        device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, static_cast<UINT>(vbuf.size() - 2), vbuf.data(), sizeof(Vertex2D));
    }

    void DrawTriangle(float x1, float y1, float x2, float y2, float x3, float y3, D3DCOLOR col) {
        Vertex2D v[3] = {
            { x1 - 0.5f, y1 - 0.5f, 0.0f, 1.0f, col },
            { x2 - 0.5f, y2 - 0.5f, 0.0f, 1.0f, col },
            { x3 - 0.5f, y3 - 0.5f, 0.0f, 1.0f, col }
        };
        SetColorMode();
        device->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 1, v, sizeof(Vertex2D));
        std::pair<float, float> poly[3] = { { x1, y1 }, { x2, y2 }, { x3, y3 } };
        DrawPolyAAFringe(poly, 3, col, 0.80f);
    }

    void DrawLine(float x1, float y1, float x2, float y2, float thickness, D3DCOLOR col) {
        float dx = x2 - x1, dy = y2 - y1;
        float len = std::sqrt(dx * dx + dy * dy);
        if (len < 0.001f) return;
        float ux = -dy / len;
        float uy =  dx / len;
        constexpr float kAA = 0.85f;
        float halfCore = std::max(0.15f, thickness * 0.5f - kAA * 0.35f);
        float halfOut  = thickness * 0.5f + kAA * 0.65f;
        D3DCOLOR zeroCol = col & 0x00FFFFFFu;

        // 3-strip AA line: outer-left (0) -> core-left (col) -> core-right (col) -> outer-right (0)
        Vertex2D v[8] = {
            { x1 + ux * halfOut  - 0.5f, y1 + uy * halfOut  - 0.5f, 0.0f, 1.0f, zeroCol },
            { x2 + ux * halfOut  - 0.5f, y2 + uy * halfOut  - 0.5f, 0.0f, 1.0f, zeroCol },
            { x1 + ux * halfCore - 0.5f, y1 + uy * halfCore - 0.5f, 0.0f, 1.0f, col },
            { x2 + ux * halfCore - 0.5f, y2 + uy * halfCore - 0.5f, 0.0f, 1.0f, col },
            { x1 - ux * halfCore - 0.5f, y1 - uy * halfCore - 0.5f, 0.0f, 1.0f, col },
            { x2 - ux * halfCore - 0.5f, y2 - uy * halfCore - 0.5f, 0.0f, 1.0f, col },
            { x1 - ux * halfOut  - 0.5f, y1 - uy * halfOut  - 0.5f, 0.0f, 1.0f, zeroCol },
            { x2 - ux * halfOut  - 0.5f, y2 - uy * halfOut  - 0.5f, 0.0f, 1.0f, zeroCol }
        };
        SetColorMode();
        device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 6, v, sizeof(Vertex2D));
    }

    void DrawStar(float cx, float cy, float outerR, float innerR, D3DCOLOR fillCol, D3DCOLOR borderCol, bool filled) {
        constexpr int N = 10;
        float px[N], py[N];
        for (int i = 0; i < N; ++i) {
            float rad = (-90.0f + i * 36.0f) * (kPi / 180.0f);
            float r = (i % 2 == 0) ? outerR : innerR;
            px[i] = cx + std::cos(rad) * r;
            py[i] = cy + std::sin(rad) * r;
        }
        if (filled) {
            vbuf.clear();
            vbuf.push_back({ cx - 0.5f, cy - 0.5f, 0.0f, 1.0f, fillCol });
            for (int i = 0; i <= N; ++i) {
                vbuf.push_back({ px[i % N] - 0.5f, py[i % N] - 0.5f, 0.0f, 1.0f, fillCol });
            }
            SetColorMode();
            device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, N, vbuf.data(), sizeof(Vertex2D));
        }
        for (int i = 0; i < N; ++i) {
            DrawLine(px[i], py[i], px[(i + 1) % N], py[(i + 1) % N], std::max(1.2f, outerR * 0.13f), borderCol);
        }
    }

    // Status bar icons
    void DrawHeartIcon(float cx, float cy, float size, D3DCOLOR col) {
        float r = size * 0.27f;
        DrawCircle(cx - r * 0.85f, cy - r * 0.45f, r, col, 14);
        DrawCircle(cx + r * 0.85f, cy - r * 0.45f, r, col, 14);
        DrawTriangle(cx - size * 0.50f, cy - r * 0.15f, cx + size * 0.50f, cy - r * 0.15f, cx, cy + size * 0.48f, col);
    }

    void DrawBoltIcon(float cx, float cy, float size, D3DCOLOR col) {
        float s = size * 0.5f;
        DrawTriangle(cx + s * 0.18f, cy - s * 0.95f, cx - s * 0.55f, cy + s * 0.10f, cx + s * 0.12f, cy + s * 0.10f, col);
        DrawTriangle(cx - s * 0.12f, cy - s * 0.10f, cx + s * 0.55f, cy - s * 0.10f, cx - s * 0.18f, cy + s * 0.95f, col);
    }

    void DrawShieldIcon(float cx, float cy, float size, D3DCOLOR col) {
        float w = size * 0.44f, h = size * 0.48f;
        DrawRect(cx - w, cy - h * 0.85f, w * 2.0f, h * 0.85f, col);
        DrawTriangle(cx - w, cy, cx + w, cy, cx, cy + h, col);
    }

    // Vehicle Card Icons (Crisp Engine Block & Car Body silhouettes — NO text!)
    void DrawEngineIcon(float cx, float cy, float size, D3DCOLOR col) {
        float s = size * 0.5f;
        // Top cap & stem (air filter / valve cover)
        DrawRect(cx - s * 0.42f, cy - s * 0.72f, s * 0.84f, s * 0.18f, col);
        DrawRect(cx - s * 0.16f, cy - s * 0.54f, s * 0.32f, s * 0.22f, col);
        // Main engine block body
        DrawRoundedRect(cx - s * 0.60f, cy - s * 0.34f, s * 1.15f, s * 0.82f, s * 0.14f, col, 4);
        // Left belt pulley stub
        DrawRect(cx - s * 0.92f, cy - s * 0.16f, s * 0.20f, s * 0.52f, col);
        DrawRect(cx - s * 0.76f, cy + s * 0.02f, s * 0.18f, s * 0.16f, col);
        // Right exhaust / transmission stub
        DrawRect(cx + s * 0.54f, cy - s * 0.18f, s * 0.34f, s * 0.54f, col);
        // Bottom oil sump taper
        DrawRect(cx - s * 0.36f, cy + s * 0.46f, s * 0.78f, s * 0.20f, col);
    }

    void DrawCarBodyIcon(float cx, float cy, float size, D3DCOLOR col) {
        float s = size * 0.5f;
        // Upper cabin trapezoid (roof + windshield pillars)
        DrawQuad(
            cx - s * 0.48f, cy - s * 0.56f,
            cx + s * 0.48f, cy - s * 0.56f,
            cx + s * 0.74f, cy - s * 0.06f,
            cx - s * 0.74f, cy - s * 0.06f, col);
        // Lower chassis body
        DrawRoundedRect(cx - s * 0.92f, cy - s * 0.08f, s * 1.84f, s * 0.52f, s * 0.14f, col, 4);
        // Two wheels beneath chassis
        DrawCircle(cx - s * 0.52f, cy + s * 0.46f, s * 0.23f, col, 12);
        DrawCircle(cx + s * 0.52f, cy + s * 0.46f, s * 0.23f, col, 12);
    }

    // Crisp Turn-by-Turn GPS Navigation Arrow (Image 1/5 style!)
    void DrawTurnArrow(float cx, float cy, float size, TurnType type, D3DCOLOR col) {
        float s = size * 0.5f;
        float thick = std::max(2.4f, size * 0.17f);

        auto drawArrowHead = [&](float tx, float ty, float dx, float dy) {
            float len = std::sqrt(dx * dx + dy * dy);
            if (len < 0.001f) return;
            dx /= len; dy /= len;
            float px = -dy, py = dx;
            float headLen = size * 0.34f;
            float headW   = size * 0.29f;
            DrawTriangle(
                tx, ty,
                tx - dx * headLen + px * headW, ty - dy * headLen + py * headW,
                tx - dx * headLen - px * headW, ty - dy * headLen - py * headW, col);
        };

        switch (type) {
            case TurnType::Straight: {
                DrawLine(cx, cy + s * 0.78f, cx, cy - s * 0.22f, thick, col);
                drawArrowHead(cx, cy - s * 0.82f, 0.0f, -1.0f);
                break;
            }
            case TurnType::TurnLeft: {
                float sx = cx + s * 0.34f;
                float ey = cy - s * 0.28f;
                DrawLine(sx, cy + s * 0.78f, sx, ey, thick, col);
                DrawCircle(sx, ey, thick * 0.5f, col, 12);
                DrawLine(sx, ey, cx - s * 0.22f, ey, thick, col);
                drawArrowHead(cx - s * 0.80f, ey, -1.0f, 0.0f);
                break;
            }
            case TurnType::TurnRight: {
                float sx = cx - s * 0.34f;
                float ey = cy - s * 0.28f;
                DrawLine(sx, cy + s * 0.78f, sx, ey, thick, col);
                DrawCircle(sx, ey, thick * 0.5f, col, 12);
                DrawLine(sx, ey, cx + s * 0.22f, ey, thick, col);
                drawArrowHead(cx + s * 0.80f, ey, 1.0f, 0.0f);
                break;
            }
            case TurnType::KeepLeft: {
                float sx = cx + s * 0.22f;
                float by = cy + s * 0.08f;
                DrawLine(sx, cy + s * 0.78f, sx, by, thick, col);
                DrawCircle(sx, by, thick * 0.5f, col, 12);
                DrawLine(sx, by, cx - s * 0.22f, cy - s * 0.36f, thick, col);
                drawArrowHead(cx - s * 0.62f, cy - s * 0.76f, -0.707f, -0.707f);
                break;
            }
            case TurnType::KeepRight: {
                float sx = cx - s * 0.22f;
                float by = cy + s * 0.08f;
                DrawLine(sx, cy + s * 0.78f, sx, by, thick, col);
                DrawCircle(sx, by, thick * 0.5f, col, 12);
                DrawLine(sx, by, cx + s * 0.22f, cy - s * 0.36f, thick, col);
                drawArrowHead(cx + s * 0.62f, cy - s * 0.76f, 0.707f, -0.707f);
                break;
            }
            case TurnType::SharpLeft: {
                float sx = cx + s * 0.34f;
                float ty = cy - s * 0.45f;
                DrawLine(sx, cy + s * 0.76f, sx, ty, thick, col);
                DrawCircle(sx, ty, thick * 0.5f, col, 12);
                DrawLine(sx, ty, cx - s * 0.20f, cy + s * 0.08f, thick, col);
                drawArrowHead(cx - s * 0.62f, cy + s * 0.48f, -0.707f, 0.707f);
                break;
            }
            case TurnType::SharpRight: {
                float sx = cx - s * 0.34f;
                float ty = cy - s * 0.45f;
                DrawLine(sx, cy + s * 0.76f, sx, ty, thick, col);
                DrawCircle(sx, ty, thick * 0.5f, col, 12);
                DrawLine(sx, ty, cx + s * 0.20f, cy + s * 0.08f, thick, col);
                drawArrowHead(cx + s * 0.62f, cy + s * 0.48f, 0.707f, 0.707f);
                break;
            }
            case TurnType::UTurn: {
                float rArc = s * 0.38f;
                float arcCy = cy - s * 0.28f;
                DrawLine(cx + rArc, cy + s * 0.76f, cx + rArc, arcCy, thick, col);
                DrawRingArc(cx, arcCy, std::max(1.0f, rArc - thick * 0.5f), rArc + thick * 0.5f, 180.0f, 180.0f, col, 20);
                DrawLine(cx - rArc, arcCy, cx - rArc, cy + s * 0.16f, thick, col);
                drawArrowHead(cx - rArc, cy + s * 0.76f, 0.0f, 1.0f);
                break;
            }
            case TurnType::Arrived: {
                // Crisp destination pin
                DrawCircle(cx, cy - s * 0.22f, s * 0.44f, col, 18);
                DrawTriangle(cx - s * 0.40f, cy - s * 0.06f, cx + s * 0.40f, cy - s * 0.06f, cx, cy + s * 0.78f, col);
                DrawCircle(cx, cy - s * 0.22f, s * 0.18f, RGBA(44, 229, 167, 255), 14);
                break;
            }
        }
    }

    // Crisp Brick / Thrown World Object vector icon (for GTA IV WEAPON_OBJECT = 46!)
    void DrawBrickIcon(float cx, float cy, float size, D3DCOLOR col) {
        float w = size * 0.52f;
        float h = size * 0.30f;
        // Top angled face
        D3DCOLOR topCol = col;
        D3DCOLOR sideCol = RGBA(
            static_cast<uint8_t>(((col >> 16) & 0xFF) * 0.78f),
            static_cast<uint8_t>(((col >> 8)  & 0xFF) * 0.78f),
            static_cast<uint8_t>((col & 0xFF) * 0.78f),
            static_cast<uint8_t>((col >> 24) & 0xFF));
        DrawQuad(
            cx - w * 0.65f, cy - h * 1.05f,
            cx + w * 0.95f, cy - h * 1.05f,
            cx + w * 0.65f, cy - h * 0.15f,
            cx - w * 0.95f, cy - h * 0.15f, topCol);
        // Front face
        DrawQuad(
            cx - w * 0.95f, cy - h * 0.10f,
            cx + w * 0.65f, cy - h * 0.10f,
            cx + w * 0.65f, cy + h * 0.95f,
            cx - w * 0.95f, cy + h * 0.95f, sideCol);
        // Right side depth face
        D3DCOLOR darkCol = RGBA(
            static_cast<uint8_t>(((col >> 16) & 0xFF) * 0.56f),
            static_cast<uint8_t>(((col >> 8)  & 0xFF) * 0.56f),
            static_cast<uint8_t>((col & 0xFF) * 0.56f),
            static_cast<uint8_t>((col >> 24) & 0xFF));
        DrawQuad(
            cx + w * 0.68f, cy - h * 0.10f,
            cx + w * 0.98f, cy - h * 1.00f,
            cx + w * 0.98f, cy + h * 0.05f,
            cx + w * 0.68f, cy + h * 0.95f, darkCol);
    }

    // Crisp Clock vector icon (for the minimap top-right clock pill!)
    void DrawClockIcon(float cx, float cy, float size, D3DCOLOR col) {
        float r = size * 0.46f;
        float t = std::max(1.3f, size * 0.12f);
        DrawRingArc(cx, cy, std::max(1.0f, r - t), r, 0.0f, 360.0f, col, 24);
        // Minute hand (12 o'clock) & hour hand (approx 4 o'clock)
        DrawLine(cx, cy, cx, cy - r * 0.62f, t * 0.92f, col);
        DrawLine(cx, cy, cx + r * 0.46f, cy + r * 0.24f, t * 0.92f, col);
        DrawCircle(cx, cy, t * 0.55f, col, 10);
    }

    // Crisp Police Helicopter silhouette with animated top rotor (for LCPD Dispatch AIR UNIT badge!)
    void DrawHeliIcon(float cx, float cy, float size, D3DCOLOR col, float rotorPhase) {
        float s = size * 0.5f;
        float t = std::max(1.3f, size * 0.10f);
        // Spinning top rotor blades (pulsing width to simulate 3D blade rotation!)
        float bladeSpan = s * (0.45f + 0.55f * std::fabs(std::cos(rotorPhase)));
        DrawLine(cx - bladeSpan, cy - s * 0.68f, cx + bladeSpan, cy - s * 0.68f, t * 0.95f, col);
        // Rotor mast
        DrawLine(cx, cy - s * 0.68f, cx, cy - s * 0.30f, t, col);
        // Fuselage cabin (sleek rounded body)
        DrawRoundedRect(cx - s * 0.30f, cy - s * 0.32f, s * 0.96f, s * 0.56f, s * 0.26f, col, 6);
        // Tail boom + vertical tail fin
        DrawLine(cx - s * 0.24f, cy - s * 0.04f, cx - s * 0.92f, cy - s * 0.08f, t * 1.15f, col);
        DrawLine(cx - s * 0.90f, cy - s * 0.34f, cx - s * 0.94f, cy + s * 0.12f, t * 1.0f, col);
        // Landing skids underneath
        DrawLine(cx - s * 0.24f, cy + s * 0.50f, cx + s * 0.64f, cy + s * 0.50f, t * 0.95f, col);
        DrawLine(cx - s * 0.04f, cy + s * 0.22f, cx - s * 0.08f, cy + s * 0.50f, t * 0.85f, col);
        DrawLine(cx + s * 0.40f, cy + s * 0.22f, cx + s * 0.44f, cy + s * 0.50f, t * 0.85f, col);
    }

    // Sleek directional chevron '>' or '<' (for animated cascading 3D street turn signs!)
    void DrawChevron(float cx, float cy, float size, bool pointRight, D3DCOLOR col, float thickness) {
        float s = size * 0.5f;
        float dir = pointRight ? 1.0f : -1.0f;
        float tipX = cx + dir * s * 0.45f;
        float backX = cx - dir * s * 0.45f;
        DrawLine(backX, cy - s * 0.80f, tipX, cy, thickness, col);
        DrawLine(backX, cy + s * 0.80f, tipX, cy, thickness, col);
        DrawCircle(tipX, cy, thickness * 0.48f, col, 10);
    }

    // Crisp Eye icon (SPOTTED state on Cop Scanner!)
    void DrawEyeIcon(float cx, float cy, float size, D3DCOLOR col) {
        float rx = size * 0.52f;
        float ry = size * 0.30f;
        float t  = std::max(1.5f, size * 0.11f);
        // Upper & lower almond arcs (6 smooth segments each)
        constexpr int kSegs = 8;
        float prevX = cx - rx, prevTopY = cy, prevBotY = cy;
        for (int i = 1; i <= kSegs; ++i) {
            float u = static_cast<float>(i) / kSegs; // 0..1
            float x = cx - rx + (2.0f * rx) * u;
            float arch = std::sin(u * kPi) * ry;
            DrawLine(prevX, prevTopY, x, cy - arch, t, col);
            DrawLine(prevX, prevBotY, x, cy + arch, t, col);
            prevX = x; prevTopY = cy - arch; prevBotY = cy + arch;
        }
        // Iris pupil
        DrawCircle(cx, cy, size * 0.17f, col, 16);
    }

    // Crisp Slashed Eye icon (EVADING state on Cop Scanner!)
    void DrawEvadeIcon(float cx, float cy, float size, D3DCOLOR col) {
        DrawEyeIcon(cx, cy, size, WithAlpha(col, 0.85f));
        float s = size * 0.44f;
        float t = std::max(1.8f, size * 0.13f);
        DrawLine(cx - s, cy + s * 0.82f, cx + s, cy - s * 0.82f, t, col);
    }

    // Crisp Cooldown Timer Sweep icon (COOLING DOWN state on Cop Scanner!)
    void DrawCooldownIcon(float cx, float cy, float size, D3DCOLOR col, float animPhase) {
        float r = size * 0.42f;
        float t = std::max(1.5f, size * 0.12f);
        DrawRingArc(cx, cy, std::max(1.0f, r - t), r, 0.0f, 360.0f, WithAlpha(col, 0.30f), 24);
        float startDeg = std::fmod(animPhase * 110.0f, 360.0f) - 90.0f;
        DrawRingArc(cx, cy, std::max(1.0f, r - t * 1.15f), r, startDeg, 220.0f, col, 24);
        // Center clock hand dot
        DrawCircle(cx, cy, t * 0.65f, col, 10);
    }

    // Crisp Gas Pump icon (GTA 6 Contextual Fuel Gauge!)
    void DrawFuelPumpIcon(float cx, float cy, float size, D3DCOLOR col) {
        float w = size * 0.56f;
        float h = size * 0.80f;
        float x0 = cx - w * 0.58f;
        float y0 = cy - h * 0.50f;
        float t  = std::max(1.2f, size * 0.10f);
        // Pump body
        DrawRoundedRect(x0, y0, w, h, size * 0.10f, col, 6);
        // Screen cutout at top of pump
        DrawRect(x0 + w * 0.16f, y0 + h * 0.14f, w * 0.68f, h * 0.30f, RGBA(14, 18, 24, (col >> 24) & 0xFF));
        // Base plinth
        DrawRect(x0 - w * 0.10f, y0 + h - t * 0.8f, w * 1.20f, t * 1.1f, col);
        // Nozzle hose on right side
        float hx = x0 + w;
        DrawLine(hx, y0 + h * 0.30f, hx + w * 0.32f, y0 + h * 0.38f, t, col);
        DrawLine(hx + w * 0.32f, y0 + h * 0.38f, hx + w * 0.32f, y0 + h * 0.78f, t, col);
        DrawLine(hx + w * 0.32f, y0 + h * 0.78f, hx + w * 0.10f, y0 + h * 0.78f, t, col);
        DrawLine(hx + w * 0.24f, y0 + h * 0.16f, hx + w * 0.42f, y0 + h * 0.32f, t * 1.1f, col);
    }

    // Crisp GTA 6 Wallet Icon inside dark circular badge (matches Image 1!)
    void DrawWalletIcon(float cx, float cy, float size, D3DCOLOR col, D3DCOLOR innerCutCol) {
        float w = size * 0.96f;
        float h = size * 0.74f;
        float x0 = cx - w * 0.50f;
        float y0 = cy - h * 0.50f;
        // Main rounded wallet body
        DrawRoundedRect(x0, y0, w, h, size * 0.16f, col, 6);
        // Subtle top lip cutout
        DrawRect(x0 + w * 0.12f, y0 + h * 0.14f, w * 0.62f, std::max(1.2f, h * 0.11f), innerCutCol);
        // Right clasp flap cutout + dot
        float flapW = w * 0.34f;
        float flapH = h * 0.36f;
        float flapX = x0 + w - flapW + 0.5f;
        float flapY = cy - flapH * 0.5f;
        DrawRoundedRect(flapX, flapY, flapW, flapH, flapH * 0.35f, innerCutCol, 6);
        DrawCircle(flapX + flapH * 0.45f, cy, std::max(1.3f, size * 0.085f), col, 10);
    }

    // Crisp Person Silhouette Icon (GTA 6 Wanted Visual ID badge)
    void DrawPersonIcon(float cx, float cy, float size, D3DCOLOR col) {
        float headR = size * 0.21f;
        DrawCircle(cx, cy - size * 0.22f, headR, col, 14);
        // Shoulders dome
        float sw = size * 0.66f;
        float sh = size * 0.34f;
        DrawRoundedRect4(cx - sw * 0.5f, cy + size * 0.04f, sw, sh, sh * 0.85f, sh * 0.85f, sh * 0.18f, sh * 0.18f, col, 8);
    }

    // Crisp Handgun / Pistol Silhouette Icon (GTA 6 Wanted Armed badge + Gun Shop compass icon)
    void DrawPistolIcon(float cx, float cy, float size, D3DCOLOR col) {
        float bw = size * 0.68f;
        float bh = size * 0.21f;
        float bx = cx - bw * 0.50f;
        float by = cy - size * 0.24f;
        // Slide / barrel
        DrawRoundedRect(bx, by, bw, bh, bh * 0.25f, col, 4);
        // Grip angled slightly back
        float gx = bx + bw * 0.10f;
        float gy = by + bh * 0.75f;
        float gw = bw * 0.27f;
        float gh = size * 0.34f;
        DrawLine(gx + gw * 0.5f, gy, gx + gw * 0.22f, gy + gh, gw, col);
        // Trigger guard
        float t = std::max(1.1f, size * 0.07f);
        DrawLine(gx + gw * 0.85f, gy + gh * 0.45f, gx + gw * 1.45f, gy + gh * 0.45f, t, col);
        DrawLine(gx + gw * 1.45f, gy + gh * 0.45f, gx + gw * 1.45f, gy, t, col);
    }

    // Crisp House Icon (Safehouse compass icon)
    void DrawHomeIcon(float cx, float cy, float size, D3DCOLOR col) {
        float hw = size * 0.46f;
        // Roof triangle
        DrawTriangle(cx, cy - size * 0.42f, cx - hw, cy - size * 0.02f, cx + hw, cy - size * 0.02f, col);
        // Walls
        float bw = size * 0.62f;
        float bh = size * 0.38f;
        DrawRect(cx - bw * 0.5f, cy - size * 0.02f, bw, bh, col);
    }

    // Crisp Map Pin Icon (Waypoint compass icon)
    void DrawPinIcon(float cx, float cy, float size, D3DCOLOR col) {
        float r = size * 0.28f;
        DrawCircle(cx, cy - size * 0.14f, r, col, 14);
        DrawTriangle(cx - r * 0.85f, cy - size * 0.04f, cx + r * 0.85f, cy - size * 0.04f, cx, cy + size * 0.44f, col);
    }

    // Crisp Wrench Icon (Pay 'n' Spray compass icon)
    void DrawSprayWrenchIcon(float cx, float cy, float size, D3DCOLOR col) {
        float t = std::max(1.6f, size * 0.18f);
        DrawLine(cx - size * 0.30f, cy + size * 0.30f, cx + size * 0.22f, cy - size * 0.22f, t, col);
        DrawCircle(cx + size * 0.24f, cy - size * 0.24f, size * 0.19f, col, 12);
        DrawCircle(cx - size * 0.30f, cy + size * 0.30f, size * 0.13f, col, 10);
    }

    // Crisp T-Shirt Icon (Clothing Shop compass icon)
    void DrawShirtIcon(float cx, float cy, float size, D3DCOLOR col) {
        // Sleeves
        DrawRect(cx - size * 0.42f, cy - size * 0.28f, size * 0.84f, size * 0.24f, col);
        // Torso
        DrawRect(cx - size * 0.24f, cy - size * 0.28f, size * 0.48f, size * 0.62f, col);
    }

    // Crisp Flag Icon (Race compass icon)
    void DrawFlagIcon(float cx, float cy, float size, D3DCOLOR col) {
        float t = std::max(1.3f, size * 0.12f);
        float px = cx - size * 0.24f;
        DrawLine(px, cy - size * 0.38f, px, cy + size * 0.38f, t, col);
        DrawRect(px, cy - size * 0.36f, size * 0.54f, size * 0.34f, col);
    }

    // Crisp Car Wash Icon (car body flanked by vertical brush bars)
    void DrawCarWashIcon(float cx, float cy, float size, D3DCOLOR col) {
        float t = std::max(1.4f, size * 0.12f);
        // Side wash-brush bars
        DrawRect(cx - size * 0.44f, cy - size * 0.32f, t, size * 0.64f, col);
        DrawRect(cx + size * 0.44f - t, cy - size * 0.32f, t, size * 0.64f, col);
        // Compact car silhouette in center
        DrawRect(cx - size * 0.24f, cy - size * 0.04f, size * 0.48f, size * 0.24f, col);
        DrawRect(cx - size * 0.16f, cy - size * 0.22f, size * 0.32f, size * 0.20f, col);
        DrawRect(cx - size * 0.21f, cy + size * 0.20f, size * 0.11f, size * 0.10f, col);
        DrawRect(cx + size * 0.10f, cy + size * 0.20f, size * 0.11f, size * 0.10f, col);
    }

    // Crisp Fork & Knife Icon (Restaurant / Burger Shot)
    void DrawFoodIcon(float cx, float cy, float size, D3DCOLOR col) {
        float t = std::max(1.3f, size * 0.11f);
        // Fork (left)
        float fx = cx - size * 0.18f;
        DrawRect(fx - t * 0.5f, cy - size * 0.02f, t, size * 0.40f, col);
        DrawRect(fx - size * 0.13f, cy - size * 0.08f, size * 0.26f, t, col);
        DrawRect(fx - size * 0.13f, cy - size * 0.36f, t * 0.72f, size * 0.30f, col);
        DrawRect(fx - t * 0.36f, cy - size * 0.36f, t * 0.72f, size * 0.30f, col);
        DrawRect(fx + size * 0.13f - t * 0.72f, cy - size * 0.36f, t * 0.72f, size * 0.30f, col);
        // Knife (right)
        float kx = cx + size * 0.19f;
        DrawRect(kx - t * 0.5f, cy - size * 0.36f, t, size * 0.74f, col);
        DrawTriangle(kx - t * 0.5f, cy - size * 0.36f, kx - size * 0.12f, cy - size * 0.02f, kx - t * 0.5f, cy - size * 0.02f, col);
    }

    // Crisp Cocktail / Martini Glass Icon (Bar & Pub)
    void DrawDrinkIcon(float cx, float cy, float size, D3DCOLOR col) {
        float t = std::max(1.3f, size * 0.11f);
        // Glass bowl
        DrawTriangle(cx - size * 0.36f, cy - size * 0.34f,
                     cx + size * 0.36f, cy - size * 0.34f,
                     cx, cy + size * 0.06f, col);
        // Stem & base
        DrawRect(cx - t * 0.5f, cy + size * 0.02f, t, size * 0.34f, col);
        DrawRect(cx - size * 0.22f, cy + size * 0.32f, size * 0.44f, t, col);
    }

    // Crisp Stage / Club Spotlight Icon (Cabaret / Comedy / Strip Club / Nightclub)
    void DrawClubIcon(float cx, float cy, float size, D3DCOLOR col) {
        // Spotlight / stage star badge
        DrawStar(cx, cy - size * 0.04f, size * 0.40f, size * 0.17f, col, col, true);
        DrawRect(cx - size * 0.28f, cy + size * 0.30f, size * 0.56f, std::max(1.3f, size * 0.11f), col);
    }

    // Crisp Bowling Ball Icon (3 finger holes feel -> crisp disc + pins/ring)
    void DrawBowlingIcon(float cx, float cy, float size, D3DCOLOR col, D3DCOLOR holeCol) {
        float r = size * 0.38f;
        DrawCircle(cx, cy, r, col, 16);
        float hr = std::max(1.1f, size * 0.075f);
        DrawCircle(cx - r * 0.28f, cy - r * 0.30f, hr, holeCol, 8);
        DrawCircle(cx + r * 0.24f, cy - r * 0.30f, hr, holeCol, 8);
        DrawCircle(cx - r * 0.02f, cy - r * 0.02f, hr, holeCol, 8);
    }

    // Crisp Bullseye Target Icon (Darts)
    void DrawDartsIcon(float cx, float cy, float size, D3DCOLOR col, D3DCOLOR cutCol) {
        DrawCircle(cx, cy, size * 0.39f, col, 16);
        DrawCircle(cx, cy, size * 0.25f, cutCol, 14);
        DrawCircle(cx, cy, size * 0.12f, col, 12);
    }

    // Crisp Medical Cross Icon (Hospital)
    void DrawCrossIcon(float cx, float cy, float size, D3DCOLOR col) {
        float arm = size * 0.68f;
        float thick = size * 0.24f;
        DrawRect(cx - arm * 0.5f, cy - thick * 0.5f, arm, thick, col);
        DrawRect(cx - thick * 0.5f, cy - arm * 0.5f, thick, arm, col);
    }

    // Crisp Transit / Subway Train Icon
    void DrawTransitIcon(float cx, float cy, float size, D3DCOLOR col, D3DCOLOR cutCol) {
        float w = size * 0.56f;
        float h = size * 0.64f;
        DrawRoundedRect(cx - w * 0.5f, cy - h * 0.5f, w, h, size * 0.12f, col, 6);
        // Windshield
        DrawRect(cx - w * 0.34f, cy - h * 0.32f, w * 0.68f, h * 0.32f, cutCol);
        // Headlights
        float lr = std::max(1.1f, size * 0.065f);
        DrawCircle(cx - w * 0.22f, cy + h * 0.24f, lr, cutCol, 8);
        DrawCircle(cx + w * 0.22f, cy + h * 0.24f, lr, cutCol, 8);
    }

    // GTA 6 Red Pill Bottle Icon (Zombix bottom-left health item!)
    void DrawPillBottleIcon(float cx, float cy, float size, float alpha) {
        uint8_t a = static_cast<uint8_t>(255 * alpha);
        float bw = size * 0.46f;
        float bh = size * 0.62f;
        float by = cy - size * 0.16f;
        // White screw cap
        float capW = bw * 0.84f;
        float capH = size * 0.16f;
        DrawRoundedRect(cx - capW * 0.5f, by - capH + size * 0.02f, capW, capH, size * 0.04f, UI::RGBA(238, 240, 244, a), 6);
        DrawRect(cx - capW * 0.44f, by - size * 0.02f, capW * 0.88f, size * 0.04f, UI::RGBA(175, 180, 188, a));
        // Red bottle body + subtle right-side shade
        DrawRoundedRect(cx - bw * 0.5f, by, bw, bh, size * 0.08f, UI::RGBA(232, 62, 52, a), 8);
        DrawRect(cx + bw * 0.14f, by + size * 0.05f, bw * 0.34f, bh - size * 0.10f, UI::RGBA(186, 40, 34, static_cast<uint8_t>(140 * alpha)));
        // White front label band + tiny red emblem
        float labH = bh * 0.46f;
        float labY = by + bh * 0.26f;
        DrawRect(cx - bw * 0.46f, labY, bw * 0.92f, labH, UI::RGBA(244, 242, 238, a));
        DrawRect(cx - bw * 0.24f, labY + labH * 0.24f, bw * 0.48f, labH * 0.18f, UI::RGBA(218, 56, 48, a));
        DrawRect(cx - bw * 0.18f, labY + labH * 0.56f, bw * 0.36f, labH * 0.14f, UI::RGBA(150, 156, 166, a));
    }

    // GTA 6 Auto-Injector / Trauma Kit Icon (bottom-left health item!)
    void DrawTraumaInjectorIcon(float cx, float cy, float size, float alpha) {
        uint8_t a = static_cast<uint8_t>(255 * alpha);
        float w = size * 0.22f;
        float h = size * 0.64f;
        float y0 = cy - h * 0.48f;
        // Top plunger cap
        DrawRect(cx - w * 0.64f, y0 - size * 0.08f, w * 1.28f, size * 0.07f, UI::RGBA(198, 204, 212, a));
        DrawRect(cx - w * 0.36f, y0 - size * 0.02f, w * 0.72f, size * 0.06f, UI::RGBA(156, 162, 172, a));
        // Main metallic injector barrel
        DrawRoundedRect(cx - w * 0.5f, y0, w, h, size * 0.04f, UI::RGBA(206, 212, 220, a), 6);
        DrawRect(cx + w * 0.10f, y0 + size * 0.02f, w * 0.38f, h - size * 0.04f, UI::RGBA(146, 152, 162, static_cast<uint8_t>(160 * alpha)));
        // Gold/amber medical band near center
        DrawRect(cx - w * 0.5f, y0 + h * 0.34f, w, h * 0.18f, UI::RGBA(238, 198, 86, a));
        // Bottom injector tip
        DrawRect(cx - w * 0.28f, y0 + h, w * 0.56f, size * 0.09f, UI::RGBA(126, 132, 142, a));
    }

    // Crisp Weather Cloud + Rain/Storm Icon (Phone Weather Alert above Minimap!)
    void DrawWeatherCloudIcon(float cx, float cy, float size, D3DCOLOR col, bool isStorm) {
        float s = size * 0.5f;
        // Cloud puffs
        DrawCircle(cx - s * 0.36f, cy - s * 0.08f, s * 0.34f, col, 18);
        DrawCircle(cx + s * 0.04f, cy - s * 0.28f, s * 0.42f, col, 20);
        DrawCircle(cx + s * 0.42f, cy - s * 0.06f, s * 0.30f, col, 18);
        DrawRoundedRect(cx - s * 0.62f, cy - s * 0.14f, s * 1.24f, s * 0.40f, s * 0.20f, col, 8);
        if (isStorm) {
            // Lightning bolt underneath cloud
            DrawBoltIcon(cx + s * 0.02f, cy + s * 0.56f, s * 0.85f, RGBA(255, 212, 72, (col >> 24) & 0xFF));
        } else {
            // 3 angled rain drops underneath cloud
            float t = std::max(1.4f, size * 0.09f);
            D3DCOLOR dropCol = RGBA(112, 206, 255, (col >> 24) & 0xFF);
            DrawLine(cx - s * 0.34f, cy + s * 0.42f, cx - s * 0.46f, cy + s * 0.72f, t, dropCol);
            DrawLine(cx + s * 0.02f, cy + s * 0.42f, cx - s * 0.10f, cy + s * 0.74f, t, dropCol);
            DrawLine(cx + s * 0.38f, cy + s * 0.42f, cx + s * 0.26f, cy + s * 0.72f, t, dropCol);
        }
    }

    // Razor-sharp GTA 6 / Apple Maps Player Arrow + Subtle Camera View-Cone on Minimap!
    // angleDeg: 0 = pointing UP (screen -Y), +90 = pointing RIGHT (screen +X)
    void DrawPlayerArrow(float cx, float cy, float size, float angleDeg, bool isDay) {
        if (!device || size <= 2.0f) return;

        // 1) Subtle translucent camera heading cone pointing UP (camera forward = top of rotating minimap!)
        {
            const int kSegs = 18;
            const float coneR = size * 2.55f;
            const float halfSpanRad = 29.0f * (kPi / 180.0f);
            const float centerRad   = -kPi * 0.5f; // Straight UP on minimap
            D3DCOLOR coneInner = isDay ? RGBA(34, 152, 232, 62) : RGBA(86, 224, 194, 68);
            D3DCOLOR coneOuter = isDay ? RGBA(34, 152, 232, 0)  : RGBA(86, 224, 194, 0);

            Vertex2D fan[kSegs + 2];
            fan[0] = { cx - 0.5f, cy - 0.5f, 0.0f, 1.0f, coneInner };
            for (int i = 0; i <= kSegs; ++i) {
                float u = static_cast<float>(i) / static_cast<float>(kSegs);
                float a = centerRad - halfSpanRad + (2.0f * halfSpanRad) * u;
                fan[i + 1] = {
                    cx + std::cos(a) * coneR - 0.5f,
                    cy + std::sin(a) * coneR - 0.5f,
                    0.0f, 1.0f, coneOuter
                };
            }
            SetColorMode();
            device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, kSegs, fan, sizeof(Vertex2D));
        }

        // 2) Rotate local arrow vertices by angleDeg (0 = Up, +90 = Right)
        float rad = angleDeg * (kPi / 180.0f);
        float cs = std::cos(rad);
        float sn = std::sin(rad);
        auto xform = [&](float lx, float ly, float& ox, float& oy) {
            ox = cx + lx * cs - ly * sn;
            oy = cy + lx * sn + ly * cs;
        };

        float s = size;
        // Crisp dark outline / drop-halo so arrow reads effortlessly on both white daytime & dark nighttime roads!
        float os = s * 1.19f;
        float otX, otY, orX, orY, onX, onY, olX, olY;
        xform(0.0f,       -os * 0.62f, otX, otY);
        xform( os * 0.48f, os * 0.44f, orX, orY);
        xform(0.0f,        os * 0.16f, onX, onY);
        xform(-os * 0.48f, os * 0.44f, olX, olY);

        D3DCOLOR shadowCol = RGBA(8, 12, 18, 228);
        DrawTriangle(otX, otY + 0.8f, orX, orY + 0.8f, onX, onY + 0.8f, shadowCol);
        DrawTriangle(otX, otY + 0.8f, onX, onY + 0.8f, olX, olY + 0.8f, shadowCol);

        // Main sleek two-tone notched chevron arrow (pure crisp white left facet + subtle pearl-ice right facet!)
        float tX, tY, rX, rY, nX, nY, lX, lY;
        xform(0.0f,      -s * 0.62f, tX, tY);
        xform( s * 0.48f, s * 0.44f, rX, rY);
        xform(0.0f,       s * 0.17f, nX, nY);
        xform(-s * 0.48f, s * 0.44f, lX, lY);

        D3DCOLOR leftFacet  = RGBA(255, 255, 255, 255);
        D3DCOLOR rightFacet = RGBA(226, 236, 248, 255);
        DrawTriangle(tX, tY, nX, nY, lX, lY, leftFacet);
        DrawTriangle(tX, tY, rX, rY, nX, nY, rightFacet);
    }

    // Load PNG icon from disk into D3D9 texture (cached!)
    const CachedTexture* LoadImagePNG(const std::string& filePath) {
        if (!gdiReady || !device || filePath.empty()) return nullptr;
        auto it = imageCache.find(filePath);
        if (it != imageCache.end()) {
            it->second.lastUsedFrame = frameCount;
            return it->second.tex ? &it->second : nullptr;
        }

        CachedTexture ct{};
        std::wstring wpath = Utf8ToWide(filePath);
        if (!wpath.empty()) {
            Gdiplus::Bitmap bmp(wpath.c_str());
            if (bmp.GetLastStatus() == Gdiplus::Ok && bmp.GetWidth() > 0 && bmp.GetHeight() > 0) {
                int w = static_cast<int>(bmp.GetWidth());
                int h = static_cast<int>(bmp.GetHeight());
                IDirect3DTexture9* tex = nullptr;
                // Levels = 0 creates full mipmap chain for razor-sharp trilinear downscaling of PNG weapon & radio icons!
                if (SUCCEEDED(device->CreateTexture(w, h, 0, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &tex, nullptr)) && tex) {
                    Gdiplus::BitmapData bd{};
                    Gdiplus::Rect r(0, 0, w, h);
                    if (bmp.LockBits(&r, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &bd) == Gdiplus::Ok) {
                        std::vector<uint8_t> curBuf(static_cast<size_t>(w) * static_cast<size_t>(h) * 4);
                        const uint8_t* src = static_cast<const uint8_t*>(bd.Scan0);
                        for (int row = 0; row < h; ++row) {
                            std::memcpy(&curBuf[static_cast<size_t>(row) * static_cast<size_t>(w) * 4],
                                src + row * bd.Stride, static_cast<size_t>(w) * 4);
                        }
                        bmp.UnlockBits(&bd);

                        DWORD levels = tex->GetLevelCount();
                        int mw = w, mh = h;
                        for (DWORD lvl = 0; lvl < levels; ++lvl) {
                            D3DLOCKED_RECT dlr{};
                            if (SUCCEEDED(tex->LockRect(lvl, &dlr, nullptr, 0))) {
                                uint8_t* dst = static_cast<uint8_t*>(dlr.pBits);
                                for (int row = 0; row < mh; ++row) {
                                    std::memcpy(dst + row * dlr.Pitch,
                                        &curBuf[static_cast<size_t>(row) * static_cast<size_t>(mw) * 4],
                                        static_cast<size_t>(mw) * 4);
                                }
                                tex->UnlockRect(lvl);
                            }
                            if (lvl + 1 >= levels) break;
                            int nw = std::max(1, mw / 2);
                            int nh = std::max(1, mh / 2);
                            std::vector<uint8_t> nextBuf(static_cast<size_t>(nw) * static_cast<size_t>(nh) * 4);
                            for (int ny = 0; ny < nh; ++ny) {
                                int sy0 = std::min(mh - 1, ny * 2);
                                int sy1 = std::min(mh - 1, ny * 2 + 1);
                                for (int nx = 0; nx < nw; ++nx) {
                                    int sx0 = std::min(mw - 1, nx * 2);
                                    int sx1 = std::min(mw - 1, nx * 2 + 1);
                                    const uint8_t* p00 = &curBuf[(static_cast<size_t>(sy0) * mw + sx0) * 4];
                                    const uint8_t* p10 = &curBuf[(static_cast<size_t>(sy0) * mw + sx1) * 4];
                                    const uint8_t* p01 = &curBuf[(static_cast<size_t>(sy1) * mw + sx0) * 4];
                                    const uint8_t* p11 = &curBuf[(static_cast<size_t>(sy1) * mw + sx1) * 4];
                                    // Alpha-weighted box filter prevents dark halos around transparent PNG edges!
                                    int aSum = p00[3] + p10[3] + p01[3] + p11[3];
                                    uint8_t* out = &nextBuf[(static_cast<size_t>(ny) * nw + nx) * 4];
                                    out[3] = static_cast<uint8_t>((aSum + 2) / 4);
                                    if (aSum > 0) {
                                        for (int c = 0; c < 3; ++c) {
                                            int wSum = p00[c] * p00[3] + p10[c] * p10[3] + p01[c] * p01[3] + p11[c] * p11[3];
                                            out[c] = static_cast<uint8_t>((wSum + aSum / 2) / aSum);
                                        }
                                    } else {
                                        out[0] = out[1] = out[2] = 0;
                                    }
                                }
                            }
                            curBuf.swap(nextBuf);
                            mw = nw; mh = nh;
                        }
                    }
                    ct.tex = tex;
                    ct.width = w;
                    ct.height = h;
                    ct.advanceW = w;
                    ct.lastUsedFrame = frameCount;
                }
            }
        }
        auto res = imageCache.emplace(filePath, ct);
        return res.first->second.tex ? &res.first->second : nullptr;
    }

    void DrawImageFit(const CachedTexture* img, float boxX, float boxY, float boxW, float boxH, D3DCOLOR tint, Align hAlign = Align::Center, bool shadow = true) {
        if (!img || !img->tex || img->width <= 0 || img->height <= 0) return;
        float scale = std::min(boxW / static_cast<float>(img->width), boxH / static_cast<float>(img->height));
        float dw = img->width * scale;
        float dh = img->height * scale;
        float dx = boxX;
        if (hAlign == Align::Center) dx = boxX + (boxW - dw) * 0.5f;
        else if (hAlign == Align::Right) dx = boxX + (boxW - dw);
        float dy = boxY + (boxH - dh) * 0.5f;

        auto drawQ = [&](float qx, float qy, D3DCOLOR col) {
            float x0 = qx - 0.5f, y0 = qy - 0.5f, x1 = qx + dw - 0.5f, y1 = qy + dh - 0.5f;
            TexVertex2D v[4] = {
                { x0, y0, 0.0f, 1.0f, col, 0.0f, 0.0f },
                { x1, y0, 0.0f, 1.0f, col, 1.0f, 0.0f },
                { x0, y1, 0.0f, 1.0f, col, 0.0f, 1.0f },
                { x1, y1, 0.0f, 1.0f, col, 1.0f, 1.0f }
            };
            SetTextureMode(img->tex);
            device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(TexVertex2D));
        };

        if (shadow) {
            float a = static_cast<float>((tint >> 24) & 0xFF) / 255.0f;
            drawQ(dx + 2.0f, dy + 2.0f, RGBA(0, 0, 0, static_cast<uint8_t>(160 * a)));
        }
        drawQ(dx, dy, tint);
    }

    // Win32 GDI Custom Font Rasterizer (Works natively on BOTH .ttf AND CFF .otf!)
    const CachedTexture* GetOrCreateText(const std::string& rawText, FontStyle style, float pixelSize) {
        if (!device || rawText.empty()) return nullptr;
        std::string text = (style == FontStyle::BebasCaps) ? ToUpperAscii(rawText) : rawText;
        int szInt = std::max(8, static_cast<int>(std::round(pixelSize)));
        std::string key = std::to_string(static_cast<int>(style)) + "|" + std::to_string(szInt) + "|" + text;

        auto it = textCache.find(key);
        if (it != textCache.end()) {
            it->second.lastUsedFrame = frameCount;
            return it->second.tex ? &it->second : nullptr;
        }

        std::wstring wtext = Utf8ToWide(text);
        if (wtext.empty()) return nullptr;

        const wchar_t* face = L"Arial";
        int weight = FW_NORMAL;
        switch (style) {
            case FontStyle::BebasCaps:
                face   = hasBebas ? L"Bebas Neue" : (hasBayon ? L"Bayon" : L"Impact");
                weight = FW_NORMAL;
                break;
            case FontStyle::Coolvetica:
                face   = hasJakarta ? L"Plus Jakarta Sans" : L"Arial";
                weight = FW_NORMAL;
                break;
            case FontStyle::CoolveticaBold:
                face   = (hasJakartaBold || hasJakarta) ? L"Plus Jakarta Sans" : L"Arial";
                weight = FW_BOLD;
                break;
            case FontStyle::GtaMoneyAmmo:
            case FontStyle::PricedownTitle:
                // Authentic GTA Logo font (Pricedown Bl) for Cash, Ammo, & Wasted/Busted!
                face   = hasPricedown ? L"Pricedown Bl" : L"Impact";
                weight = FW_NORMAL;
                break;
            default:
                break;
        }

        bool normalizeBaseline = (style != FontStyle::GtaMoneyAmmo && style != FontStyle::PricedownTitle);
        return RasterizeGdiText(key, wtext, face, szInt, weight, normalizeBaseline);
    }

    float MeasureTextWidth(const std::string& text, FontStyle style, float pixelSize) {
        const CachedTexture* ct = GetOrCreateText(text, style, pixelSize);
        return ct ? static_cast<float>(ct->advanceW) : 0.0f;
    }

    void DrawText(const std::string& text, float x, float y, FontStyle style, float pixelSize, D3DCOLOR col, Align align = Align::Left, bool shadow = true) {
        const CachedTexture* ct = GetOrCreateText(text, style, pixelSize);
        if (!ct || !ct->tex) return;

        float drawX = x - static_cast<float>(ct->padX);
        if (align == Align::Center) {
            drawX = x - ct->advanceW * 0.5f - static_cast<float>(ct->padX);
        } else if (align == Align::Right) {
            drawX = x - static_cast<float>(ct->advanceW) - static_cast<float>(ct->padX);
        }
        float drawY = y - static_cast<float>(ct->padY);

        auto drawQuad = [&](float qx, float qy, D3DCOLOR qcol) {
            float x0 = std::floor(qx) - 0.5f;
            float y0 = std::floor(qy) - 0.5f;
            float x1 = x0 + ct->width;
            float y1 = y0 + ct->height;
            TexVertex2D v[4] = {
                { x0, y0, 0.0f, 1.0f, qcol, 0.0f, 0.0f },
                { x1, y0, 0.0f, 1.0f, qcol, 1.0f, 0.0f },
                { x0, y1, 0.0f, 1.0f, qcol, 0.0f, 1.0f },
                { x1, y1, 0.0f, 1.0f, qcol, 1.0f, 1.0f }
            };
            SetTextureMode(ct->tex);
            device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(TexVertex2D));
        };

        if (shadow) {
            float a = static_cast<float>((col >> 24) & 0xFF) / 255.0f;
            if (style == FontStyle::GtaMoneyAmmo) {
                // Iconic GTA Pricedown thick crisp black outline!
                D3DCOLOR outCol = RGBA(0, 0, 0, static_cast<uint8_t>(245 * a));
                float d = std::max(1.8f, pixelSize * 0.07f);
                drawQuad(drawX - d, drawY,     outCol);
                drawQuad(drawX + d, drawY,     outCol);
                drawQuad(drawX,     drawY - d, outCol);
                drawQuad(drawX,     drawY + d, outCol);
                drawQuad(drawX - d * 0.72f, drawY - d * 0.72f, outCol);
                drawQuad(drawX + d * 0.72f, drawY - d * 0.72f, outCol);
                drawQuad(drawX - d * 0.72f, drawY + d * 0.72f, outCol);
                drawQuad(drawX + d * 0.72f, drawY + d * 0.72f, outCol);
            } else {
                D3DCOLOR sh = RGBA(0, 0, 0, static_cast<uint8_t>(205 * a));
                float off = std::max(1.2f, pixelSize * 0.055f);
                drawQuad(drawX + off, drawY + off, sh);
            }
        }
        drawQuad(drawX, drawY, col);
    }

    // Centered GPU-scaled text for smooth cinematic title slam-in (caches texture ONCE at basePixelSize!)
    void DrawTextCenteredScaled(const std::string& text, float cx, float cy, FontStyle style, float basePixelSize, float scale, D3DCOLOR col, D3DCOLOR glowCol = 0) {
        const CachedTexture* ct = GetOrCreateText(text, style, basePixelSize);
        if (!ct || !ct->tex) return;

        float dw = static_cast<float>(ct->width)  * scale;
        float dh = static_cast<float>(ct->height) * scale;
        float x0 = cx - dw * 0.5f;
        float y0 = cy - dh * 0.5f;

        auto drawQ = [&](float qx, float qy, float qw, float qh, D3DCOLOR qcol) {
            float l = qx - 0.5f, t = qy - 0.5f, r = qx + qw - 0.5f, b = qy + qh - 0.5f;
            TexVertex2D v[4] = {
                { l, t, 0.0f, 1.0f, qcol, 0.0f, 0.0f },
                { r, t, 0.0f, 1.0f, qcol, 1.0f, 0.0f },
                { l, b, 0.0f, 1.0f, qcol, 0.0f, 1.0f },
                { r, b, 0.0f, 1.0f, qcol, 1.0f, 1.0f }
            };
            SetTextureMode(ct->tex);
            device->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP, 2, v, sizeof(TexVertex2D));
        };

        float a = static_cast<float>((col >> 24) & 0xFF) / 255.0f;
        // Soft atmospheric shadow behind crisp solid Pricedown letters (matches GTA 6 reference!)
        float shOff = std::max(2.0f, basePixelSize * 0.032f * scale);
        D3DCOLOR sh1 = RGBA(0, 0, 0, static_cast<uint8_t>(95 * a));
        D3DCOLOR sh2 = RGBA(0, 0, 0, static_cast<uint8_t>(55 * a));
        drawQ(x0, y0 + shOff * 1.4f, dw, dh, sh2);
        drawQ(x0 + shOff * 0.5f, y0 + shOff, dw, dh, sh1);
        drawQ(x0 - shOff * 0.5f, y0 + shOff, dw, dh, sh1);

        // Optional subtle colored aura behind text during impact flash
        if (((glowCol >> 24) & 0xFF) > 2) {
            float gScale = scale * 1.03f;
            float gw = static_cast<float>(ct->width)  * gScale;
            float gh = static_cast<float>(ct->height) * gScale;
            drawQ(cx - gw * 0.5f, cy - gh * 0.5f, gw, gh, glowCol);
        }

        drawQ(x0, y0, dw, dh, col);
    }

private:
    // Supersampled Win32 GDI Rasterizer -> box-filter downsample to exact 1:1 texels!
    // Eliminates ALL small-size GDI/CFF .otf pixelation and renders razor-sharp smooth typography!
    const CachedTexture* RasterizeGdiText(const std::string& key, const std::wstring& wtext, const wchar_t* face, int szPx, int weight, bool normalizeBaseline = false) {
        HDC hdc = CreateCompatibleDC(nullptr);
        if (!hdc) return nullptr;

        const int kSuper = (szPx >= 80) ? 2 : 4;
        int hiPx = szPx * kSuper;

        HFONT hFont = CreateFontW(
            -hiPx, 0, 0, 0, weight, FALSE, FALSE, FALSE,
            DEFAULT_CHARSET, OUT_OUTLINE_PRECIS, CLIP_DEFAULT_PRECIS,
            ANTIALIASED_QUALITY, DEFAULT_PITCH | FF_DONTCARE, face);
        if (!hFont) {
            DeleteDC(hdc);
            return nullptr;
        }

        HGDIOBJ oldFont = SelectObject(hdc, hFont);
        SIZE hiSz{};
        GetTextExtentPoint32W(hdc, wtext.c_str(), static_cast<int>(wtext.size()), &hiSz);

        // Normalize tall internal leading (e.g. Bayon Khmer metrics & Plus Jakarta Sans)
        // so the visual baseline & cap-top match the HUD's 0.90*px layout metrics!
        int excessAscentHi = 0;
        int effHiH = static_cast<int>(hiSz.cy);
        if (normalizeBaseline) {
            TEXTMETRICW tm{};
            if (GetTextMetricsW(hdc, &tm)) {
                bool isBebas = (std::wcscmp(face, L"Bebas Neue") == 0);
                if (isBebas) {
                    // Bebas Neue is an all-caps display font: trim its top internal leading so
                    // the visual cap-box sits dead-center in every button, keycap, pill, and header!
                    int capTopTrim = std::max(0, static_cast<int>(tm.tmInternalLeading) - hiPx / 18);
                    int targetAscentHi = static_cast<int>(std::round(hiPx * 0.84f));
                    int ascTrim = (tm.tmAscent > targetAscentHi) ? (tm.tmAscent - targetAscentHi) : 0;
                    excessAscentHi = std::max(capTopTrim, ascTrim);
                    int trimmedH = static_cast<int>(hiSz.cy) - excessAscentHi;
                    effHiH = std::max(hiPx, std::min(trimmedH, static_cast<int>(std::round(hiPx * 1.12f))));
                } else {
                    int targetAscentHi = static_cast<int>(std::round(hiPx * 0.90f));
                    if (tm.tmAscent > targetAscentHi) {
                        excessAscentHi = tm.tmAscent - targetAscentHi;
                    }
                    int trimmedH = static_cast<int>(hiSz.cy) - excessAscentHi;
                    int maxLatinH = static_cast<int>(std::round(hiPx * 1.28f));
                    effHiH = std::max(hiPx, std::min(trimmedH, maxLatinH));
                }
            }
        }

        int padX = std::max(4, szPx / 4);
        int padY = std::max(3, szPx / 16);
        int advW = std::max(2, (static_cast<int>(hiSz.cx) + kSuper / 2) / kSuper);
        int txtH = std::max(2, (effHiH + kSuper - 1) / kSuper);
        int w    = std::min(1536, std::max(4, advW + padX * 2));
        int h    = std::min(384,  std::max(4, txtH + padY * 2));
        int hiW  = w * kSuper;
        int hiH  = h * kSuper;

        BITMAPINFO bmi{};
        bmi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth       = hiW;
        bmi.bmiHeader.biHeight      = -hiH;
        bmi.bmiHeader.biPlanes      = 1;
        bmi.bmiHeader.biBitCount    = 32;
        bmi.bmiHeader.biCompression = BI_RGB;

        void* dibBits = nullptr;
        HBITMAP hBmp = CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, &dibBits, nullptr, 0);
        if (!hBmp || !dibBits) {
            SelectObject(hdc, oldFont);
            DeleteObject(hFont);
            DeleteDC(hdc);
            return nullptr;
        }

        HGDIOBJ oldBmp = SelectObject(hdc, hBmp);
        std::memset(dibBits, 0, static_cast<size_t>(hiW) * static_cast<size_t>(hiH) * 4);
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(255, 255, 255));
        TextOutW(hdc, padX * kSuper, padY * kSuper - excessAscentHi, wtext.c_str(), static_cast<int>(wtext.size()));
        GdiFlush();

        IDirect3DTexture9* tex = nullptr;
        if (SUCCEEDED(device->CreateTexture(w, h, 1, 0, D3DFMT_A8R8G8B8, D3DPOOL_MANAGED, &tex, nullptr)) && tex) {
            D3DLOCKED_RECT dlr{};
            if (SUCCEEDED(tex->LockRect(0, &dlr, nullptr, 0))) {
                const uint8_t* src = static_cast<const uint8_t*>(dibBits);
                uint8_t* dst = static_cast<uint8_t*>(dlr.pBits);
                const size_t hiStride = static_cast<size_t>(hiW) * 4;
                for (int row = 0; row < h; ++row) {
                    uint8_t* drow = dst + row * dlr.Pitch;
                    int sy0 = row * kSuper;
                    for (int col = 0; col < w; ++col) {
                        int sx0 = col * kSuper;
                        int sum = 0;
                        for (int dy = 0; dy < kSuper; ++dy) {
                            const uint8_t* sline = src + static_cast<size_t>(sy0 + dy) * hiStride + static_cast<size_t>(sx0) * 4;
                            for (int dx = 0; dx < kSuper; ++dx) {
                                uint8_t b = sline[dx * 4 + 0];
                                uint8_t g = sline[dx * 4 + 1];
                                uint8_t r = sline[dx * 4 + 2];
                                sum += std::max(r, std::max(g, b));
                            }
                        }
                        uint8_t a = static_cast<uint8_t>((sum + (kSuper * kSuper) / 2) / (kSuper * kSuper));
                        drow[col * 4 + 0] = 255;
                        drow[col * 4 + 1] = 255;
                        drow[col * 4 + 2] = 255;
                        drow[col * 4 + 3] = a;
                    }
                }
                tex->UnlockRect(0);
            }
        }

        SelectObject(hdc, oldBmp);
        SelectObject(hdc, oldFont);
        DeleteObject(hBmp);
        DeleteObject(hFont);
        DeleteDC(hdc);

        CachedTexture ct;
        ct.tex           = tex;
        ct.width         = w;
        ct.height        = h;
        ct.padX          = padX;
        ct.padY          = padY;
        ct.advanceW      = advW;
        ct.lastUsedFrame = frameCount;
        auto res = textCache.emplace(key, ct);
        return res.first->second.tex ? &res.first->second : nullptr;
    }
};

} // namespace UI
