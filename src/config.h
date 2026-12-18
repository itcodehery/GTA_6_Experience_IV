#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string>
#include <cstdio>
#include <d3d9.h>

struct GtaThemePalette {
    const char* name;
    D3DCOLOR    accent;      // Primary highlight (active tabs, toggles, GPS, selection)
    D3DCOLOR    accentSoft;  // Soft wash / gradient tint
    D3DCOLOR    bgTop;       // Settings page / header top gradient
    D3DCOLOR    bgBot;       // Settings page bottom gradient
    D3DCOLOR    panel;       // Cards / sidebar / keycaps
    D3DCOLOR    panelHover;  // Hovered card fill
    D3DCOLOR    textMain;    // Primary crisp text
    D3DCOLOR    textMuted;   // Secondary muted text
    // Subtle 3D World Map environment colors matching each GTA game's iconic vibe!
    D3DCOLOR    mapWater;    // Ocean / river backdrop
    D3DCOLOR    mapGroundTint; // Subtle multiplicative tint over dark ground texture
    float       bldR, bldG, bldB; // Base building slate RGB in Dark 3D World Map
    D3DCOLOR    mapEdge;     // Architectural building edge highlight
    D3DCOLOR    mapRoad;     // Street surface
    D3DCOLOR    mapHighway;  // Highway / bridge surface
};

inline const GtaThemePalette& GetGtaTheme(int idx) {
    static const GtaThemePalette kThemes[7] = {
        // 0: GTA IV (Liberty City — Matte Charcoal, Crisp White & Warm Liberty Gold)
        { "GTA IV",
          D3DCOLOR_ARGB(255, 228, 178, 66),  D3DCOLOR_ARGB(72, 228, 178, 66),
          D3DCOLOR_ARGB(248, 14, 17, 22),    D3DCOLOR_ARGB(248, 28, 32, 40),
          D3DCOLOR_ARGB(226, 18, 21, 27),    D3DCOLOR_ARGB(242, 36, 41, 50),
          D3DCOLOR_ARGB(255, 240, 242, 246), D3DCOLOR_ARGB(228, 152, 160, 172),
          D3DCOLOR_ARGB(255, 13, 21, 30),    D3DCOLOR_ARGB(255, 255, 255, 255),
          52.0f, 60.0f, 72.0f,               D3DCOLOR_ARGB(95, 132, 154, 180),
          D3DCOLOR_ARGB(248, 68, 82, 100),   D3DCOLOR_ARGB(252, 182, 142, 60) },

        // 1: GTA V (Los Santos — Authentic Matte Black, Pure White & Los Santos Emerald-Teal #2CA87E!)
        { "GTA V",
          D3DCOLOR_ARGB(255, 44, 168, 126),  D3DCOLOR_ARGB(74, 44, 168, 126),
          D3DCOLOR_ARGB(248, 12, 14, 16),    D3DCOLOR_ARGB(248, 24, 28, 30),
          D3DCOLOR_ARGB(230, 16, 18, 20),    D3DCOLOR_ARGB(244, 32, 38, 40),
          D3DCOLOR_ARGB(255, 252, 253, 255), D3DCOLOR_ARGB(228, 156, 162, 166),
          D3DCOLOR_ARGB(255, 12, 24, 26),    D3DCOLOR_ARGB(255, 236, 252, 246),
          54.0f, 64.0f, 62.0f,               D3DCOLOR_ARGB(96, 106, 186, 160),
          D3DCOLOR_ARGB(248, 70, 84, 82),    D3DCOLOR_ARGB(252, 118, 184, 156) },

        // 2: GTA VI (Vice City / Leonida — Deep Sunset Plum + Neon Vice Pink + Turquoise-Tinted Dark Map)
        { "GTA VI",
          D3DCOLOR_ARGB(255, 244, 114, 182), D3DCOLOR_ARGB(76, 244, 114, 182),
          D3DCOLOR_ARGB(248, 44, 20, 56),    D3DCOLOR_ARGB(248, 110, 48, 112),
          D3DCOLOR_ARGB(226, 28, 16, 38),    D3DCOLOR_ARGB(242, 58, 30, 72),
          D3DCOLOR_ARGB(255, 252, 244, 248), D3DCOLOR_ARGB(228, 206, 176, 204),
          D3DCOLOR_ARGB(255, 16, 36, 44),    D3DCOLOR_ARGB(255, 248, 234, 250),
          64.0f, 56.0f, 76.0f,               D3DCOLOR_ARGB(98, 212, 134, 186),
          D3DCOLOR_ARGB(248, 82, 72, 98),    D3DCOLOR_ARGB(252, 216, 124, 168) },

        // 3: Vice City 1986 (Authentic Deep Black-Purple + Hot Neon Pink + Electric Cyan!)
        { "Vice City",
          D3DCOLOR_ARGB(255, 255, 88, 184),  D3DCOLOR_ARGB(76, 86, 230, 230),
          D3DCOLOR_ARGB(248, 18, 11, 30),    D3DCOLOR_ARGB(248, 44, 18, 64),
          D3DCOLOR_ARGB(228, 20, 12, 34),    D3DCOLOR_ARGB(244, 42, 22, 66),
          D3DCOLOR_ARGB(255, 244, 252, 255), D3DCOLOR_ARGB(228, 128, 224, 232),
          D3DCOLOR_ARGB(255, 14, 26, 44),    D3DCOLOR_ARGB(255, 238, 234, 255),
          56.0f, 54.0f, 84.0f,               D3DCOLOR_ARGB(104, 102, 228, 236),
          D3DCOLOR_ARGB(248, 68, 76, 112),   D3DCOLOR_ARGB(252, 228, 102, 176) },

        // 4: San Andreas (Authentic Deep Steel-Navy + Soft Sky-Blue #ACCBF1 + San Andreas Amber #F39C12!)
        { "San Andreas",
          D3DCOLOR_ARGB(255, 240, 162, 42),  D3DCOLOR_ARGB(76, 172, 203, 241),
          D3DCOLOR_ARGB(248, 20, 32, 42),    D3DCOLOR_ARGB(248, 34, 52, 66),
          D3DCOLOR_ARGB(228, 24, 38, 50),    D3DCOLOR_ARGB(244, 42, 64, 82),
          D3DCOLOR_ARGB(255, 232, 240, 248), D3DCOLOR_ARGB(232, 172, 203, 241),
          D3DCOLOR_ARGB(255, 20, 38, 54),    D3DCOLOR_ARGB(255, 252, 246, 232),
          64.0f, 62.0f, 58.0f,               D3DCOLOR_ARGB(98, 172, 203, 241),
          D3DCOLOR_ARGB(248, 78, 86, 94),    D3DCOLOR_ARGB(252, 218, 152, 54) },

        // 5: GTA III (2001 Liberty — Deep Industrial Black + Pale Blue-Grey + Streetlight Amber)
        { "GTA III",
          D3DCOLOR_ARGB(255, 224, 140, 48),  D3DCOLOR_ARGB(72, 126, 155, 184),
          D3DCOLOR_ARGB(248, 11, 13, 18),    D3DCOLOR_ARGB(248, 24, 30, 40),
          D3DCOLOR_ARGB(228, 15, 19, 26),    D3DCOLOR_ARGB(244, 30, 38, 50),
          D3DCOLOR_ARGB(255, 224, 232, 242), D3DCOLOR_ARGB(228, 134, 158, 184),
          D3DCOLOR_ARGB(255, 14, 20, 28),    D3DCOLOR_ARGB(255, 234, 240, 248),
          50.0f, 58.0f, 68.0f,               D3DCOLOR_ARGB(92, 138, 162, 188),
          D3DCOLOR_ARGB(248, 66, 76, 90),    D3DCOLOR_ARGB(252, 196, 128, 52) },

        // 6: TBoGT (Club Night — Deep Velvet Black + Hot Magenta-Violet + Champagne White)
        { "TBoGT",
          D3DCOLOR_ARGB(255, 212, 78, 242),  D3DCOLOR_ARGB(78, 212, 78, 242),
          D3DCOLOR_ARGB(248, 20, 12, 30),    D3DCOLOR_ARGB(248, 48, 22, 68),
          D3DCOLOR_ARGB(228, 24, 14, 36),    D3DCOLOR_ARGB(244, 48, 26, 72),
          D3DCOLOR_ARGB(255, 250, 242, 255), D3DCOLOR_ARGB(228, 196, 166, 216),
          D3DCOLOR_ARGB(255, 18, 14, 34),    D3DCOLOR_ARGB(255, 246, 236, 255),
          60.0f, 50.0f, 76.0f,               D3DCOLOR_ARGB(102, 196, 114, 236),
          D3DCOLOR_ARGB(248, 76, 66, 98),    D3DCOLOR_ARGB(252, 196, 92, 224) }
    };
    if (idx < 0) idx = 0;
    if (idx > 6) idx = 6;
    return kThemes[idx];
}

struct HudConfig {
    bool  enabled             = true;
    float uiScale             = 1.0f;
    bool  useMph              = true;    // true = Miles/Feet & MPH, false = Meters/KM & KM/H

    // Widgets
    bool  showStatusBars      = true;    // Top-left health / stamina / armor (dynamic auto-fade!)
    bool  dynamicStatusBars   = true;    // Fade in only when value changes (or while wheel open)
    bool  showCompass         = true;    // Top-center GTA 6 compass
    bool  showWantedStars     = true;    // Top-right wanted stars
    bool  alwaysShowStars     = false;   // Keep dim stars visible at 0 wanted
    bool  showWeaponTopRight  = true;    // Top-right native weapon icon + bold ammo (Image 3)
    bool  alwaysShowWeapon    = false;   // If false, fades in on switch/fire/aim/wheel
    bool  enableWeaponWheel   = true;    // Hold TAB for GTA 6 circular 8-card Weapon Wheel
    float wheelSlowMo         = 0.25f;   // Time scale while holding TAB (1.0 = no slow-mo)
    bool  showRadarOverlay    = true;    // Seamless rounded-rect minimap frame & docked header
    bool  alwaysShowVehCard   = false;   // If false, vehicle/area header dynamically fades in on enter/change/GPS
    bool  alwaysShowVehStatus = true;    // If true, Engine/Body/Fuel circles persist in vehicle; if false, auto-hide (H to reveal)
    bool  showLocationScript  = true;    // Bottom-right cursive Vice City district name
    bool  showIslandLogos     = true;    // Top-center bespoke island logos when crossing between the 4 islands
    bool  showCustomReticle   = true;    // Dynamic per-weapon GTA 6-style T-reticles replacing vanilla GTA IV crosshair
    bool  show3DTurnSigns     = true;    // 3D in-world floating street turn signs with Forza speed tint
    bool  showDamageArcs      = true;    // Directional damage arcs pointing toward attackers
    bool  showRadioCard       = true;    // Radio station + song + artist card with native station icon
    bool  alwaysShowRadioCard = false;   // If false, fades in on car entry, station switch, or new song
    bool  showClockPill       = true;    // Compact in-game clock pill on top-right of minimap
    bool  clock24Hour         = true;    // 1 = 24-hour (19:53), 0 = 12-hour (7:53 PM)
    bool  showLcpdDispatch    = true;    // Live LCPD/NOOSE/FIB Dispatch micro-strip under compass when wanted
    bool  showCustomTooltips  = false;   // Disabled by default: use GTA IV native tooltips
    bool  showWastedBusted    = true;    // GTA 6 style Wasted (red) & Busted (blue) full-screen overlay + Pricedown title
    bool  showCustomRadioHud  = true;    // GTA 6 Horizontal 5-Tile Radio Carousel Switcher (replaces vanilla strip)
    bool  showCustomSubtitles = true;    // Smaller Coolvetica subtitles preserving all GTA IV character colors
    bool  showCustomMission   = true;    // Cinematic centered Bebas Neue Mission Title card with mission details
    bool  enableRadarExpand   = true;    // Press Left Alt for smoothly animated expanded minimap + wider zoom
    bool  enableRadarDayNight = true;    // Semi-transparent white minimap bg during day, semi-transparent black at night
    bool  showCustomArrow     = true;    // Clean modern GTA 6 vector player arrow + camera FOV cone on minimap
    bool  disableCamAutoCenter = true;   // Unlock free mouse camera on foot
    bool  vehCamAutoCenter     = true;   // Let vehicle camera smoothly snap back behind the car while driving & turning

    // v11: GTA 6 Focus Ability + Purple Meter + Out-of-Combat Scanner
    bool  enableFocus         = true;
    int   focusKey            = VK_CAPITAL; // Caps Lock (20) toggle Focus / Scanner
    float focusSlowMo         = 0.38f;      // Combat slow-mo time scale
    float focusDrainRate      = 0.14f;      // Drain per second in combat (~7s full bar)
    float focusRegenRate      = 0.055f;     // Passive regen per second when inactive

    // v11: GTA 6 Heat & Evidence System + Hardcore No-Cop-Blips Mode
    bool  showHeatEvidence    = true;       // Evidence badges under wanted stars (VEHICLE / ARMED / VISUAL ID)
    bool  enableVehSwapEvade  = true;       // Switching cars while evading clears VEHICLE tag & drops 1 star
    bool  hardcoreNoCopBlips  = false;      // Off by default: normal police blips on minimap

    // v11: GTA 6 Contextual Vehicle Fuel System
    bool  enableFuelSystem    = true;       // Docked fuel gauge, burn, engine stall at 0%, gas station refuel
    float fuelDrainMul        = 1.0f;       // Fuel consumption multiplier
    int   refuelKey           = 'E';        // E (69) hold at gas station to refuel

    // v11: GTA 6 UI Micro-Polish (NO parallax)
    bool  showCashDeltas      = true;       // GTA 6 "+ $200" + circular wallet icon notification
    bool  showKillMarker      = true;       // Subtle red X kill confirmation flash at center reticle
    bool  showNpcPrompt       = true;       // GTA 6 RMB NPC interaction prompt (Greet / Antagonize / Threaten)
    bool  enableTrunkStash    = true;       // Personal Car Trunk Weapon Stash (3D contextual prompt behind car)
    bool  enableWitnessSystem = true;       // LCPD Witness System (stop witnesses before they report street crimes)
    bool  enableStoreRobbery  = true;       // Hold-Up Store & Diner Robberies (aim at counter inside shops)
    bool  enablePhotoMode     = true;       // Press P (or Items Wheel) for GTA 6 Cinematic Photo Mode
    bool  enablePassiveRegen  = true;       // GTA 6 passive health regen up to 50% out of combat
    bool  enablePersonalCar   = true;       // Persistent Personal Vehicle save/track/deliver system
    bool  showSpeedometer     = true;       // Circular speedometer ring to the right of the minimap
    bool  enableWeatherAlerts = true;       // Phone-style wet/storm road condition alerts above minimap
    bool  enableCarFlip       = true;       // Hold A/D when overturned to roll car back onto its wheels (GTA V)
    bool  enableSpeedFov      = true;       // Dynamic subtle FOV widening at high speed (GTA V / GTA 6)
    float speedFovMaxAdd      = 8.5f;       // Max extra degrees of FOV at high speed
    bool  rememberFootWeapon  = true;       // Restore equipped weapon when exiting a vehicle (GTA V / RDR2)
    bool  enable3DMap         = true;       // Press M for Interactive 3D Liberty City World Map (Dark Mode)
    int   mapKey              = 'M';        // M (77) toggle 3D World Map
    bool  startMapIn2D        = false;      // Start World Map in 2D Top-Down View instead of 3D
    bool  worldMapLightMode   = false;      // GTA 6 / Apple Maps bright coastal Light Mode for the World Map!
    bool  enable3DMinimap     = true;       // Press N to toggle live 3D perspective directly inside the Minimap
    bool  minimap3DDefault    = false;      // Start with 3D Minimap enabled on launch
    bool  auto3DMinimapCar    = true;       // Auto-switch minimap to 3D for 9s on entering a car
    int   minimap3DKey        = 'N';        // N (78) toggle 3D Minimap mode
    int   mapThemePreset      = 0;          // 0=GTA IV, 1=GTA V, 2=GTA VI, 3=Vice City, 4=San Andreas, 5=GTA III, 6=TBoGT
    int   wheelThemePreset    = 0;          // 0=GTA IV, 1=GTA V, 2=GTA VI, 3=Vice City, 4=San Andreas, 5=GTA III, 6=TBoGT
    bool  betterVehHandling   = true;       // Swaps handling.dat (tuned vs vanilla backup)
    bool  betterWepHandling   = true;       // Swaps WeaponInfo.xml (2x dmg/accuracy/RoF vs vanilla backup)
    int   hudPulseKey         = 'H';        // H (72) tap to pulse all dynamic HUD elements for 4 seconds
    float permStaminaBonus    = 0.0f;       // 0.0..1.0 permanent stamina upgrade earned from food/drinks!
    float permFocusBonus      = 0.0f;       // 0.0..1.0 permanent focus upgrade earned from food/drinks!
    int   mealsTowardsStamina = 0;          // 0..4 sequential qualifying meals toward next permanent Stamina boost!
    int   mealsTowardsFocus   = 0;          // 0..4 sequential qualifying meals toward next permanent Focus boost!

    int   toggleKey           = VK_F10;   // F10 toggle HUD
    int   reloadKey           = VK_F11;   // F11 hot-reload GTA6HUD.ini
    int   wheelKey            = VK_TAB;   // TAB hold for Weapon Wheel
    int   radarExpandKey      = 'Z';      // Z (90) toggle smoothly animated minimap expand (GTA V style!)

    // Fine-tuning offsets (1080p pixels, auto-scaled)
    float radarOffsetX        = 0.0f;
    float radarOffsetY        = 0.0f;

    std::string iniPath;
    std::string gameRootDir;
    std::string iconsDir;
    std::string fontsDir;
    std::string radioDir;
    std::string mapDir;
    std::string islandsDir;

    static float ReadFloat(const char* sec, const char* key, float def, const char* path) {
        char buf[64]{};
        char defBuf[64]{};
        std::snprintf(defBuf, sizeof(defBuf), "%.3f", def);
        GetPrivateProfileStringA(sec, key, defBuf, buf, sizeof(buf), path);
        return static_cast<float>(std::atof(buf));
    }

    void Load(const std::string& path, const std::string& pluginDir) {
        iniPath    = path;
        size_t sl  = pluginDir.find_last_of("\\/");
        gameRootDir = (sl != std::string::npos) ? pluginDir.substr(0, sl) : pluginDir;
        iconsDir   = pluginDir + "\\GTA6HUD\\icons";
        fontsDir = pluginDir + "\\GTA6HUD\\fonts";
        radioDir   = pluginDir + "\\GTA6HUD\\radio";
        mapDir     = pluginDir + "\\GTA6HUD\\map";
        islandsDir = pluginDir + "\\GTA6HUD\\islands";
        const char* p = iniPath.c_str();

        enabled             = GetPrivateProfileIntA("General", "Enabled", 1, p) != 0;
        uiScale             = ReadFloat("General", "Scale", 1.0f, p);
        if (uiScale < 0.5f) uiScale = 0.5f;
        if (uiScale > 2.5f) uiScale = 2.5f;
        useMph              = GetPrivateProfileIntA("General", "UseMPH", 1, p) != 0;
        toggleKey           = GetPrivateProfileIntA("General", "ToggleKeyVK", VK_F10, p);
        reloadKey           = GetPrivateProfileIntA("General", "ReloadKeyVK", VK_F11, p);
        wheelKey            = GetPrivateProfileIntA("General", "WeaponWheelKeyVK", VK_TAB, p);
        radarExpandKey      = GetPrivateProfileIntA("General", "RadarExpandKeyVK", 'Z', p);

        showStatusBars      = GetPrivateProfileIntA("Widgets", "ShowStatusBars", 1, p) != 0;
        dynamicStatusBars   = GetPrivateProfileIntA("Widgets", "DynamicStatusBars", 1, p) != 0;
        showCompass         = GetPrivateProfileIntA("Widgets", "ShowCompass", 1, p) != 0;
        showWantedStars     = GetPrivateProfileIntA("Widgets", "ShowWantedStars", 1, p) != 0;
        alwaysShowStars     = GetPrivateProfileIntA("Widgets", "AlwaysShowEmptyStars", 0, p) != 0;
        showWeaponTopRight  = GetPrivateProfileIntA("Widgets", "ShowWeaponTopRight", 1, p) != 0;
        alwaysShowWeapon    = GetPrivateProfileIntA("Widgets", "AlwaysShowWeapon", 0, p) != 0;
        enableWeaponWheel   = GetPrivateProfileIntA("Widgets", "EnableWeaponWheel", 1, p) != 0;
        wheelSlowMo         = ReadFloat("Widgets", "WheelSlowMo", 0.25f, p);
        if (wheelSlowMo < 0.05f) wheelSlowMo = 0.05f;
        if (wheelSlowMo > 1.0f)  wheelSlowMo = 1.0f;
        showRadarOverlay    = GetPrivateProfileIntA("Widgets", "ShowRadarOverlay", 1, p) != 0;
        alwaysShowVehCard   = GetPrivateProfileIntA("Widgets", "AlwaysShowVehicleCard", 0, p) != 0;
        alwaysShowVehStatus = GetPrivateProfileIntA("Widgets", "AlwaysShowVehStatus", 1, p) != 0;
        showLocationScript  = GetPrivateProfileIntA("Widgets", "ShowLocationScript", 1, p) != 0;
        showIslandLogos     = GetPrivateProfileIntA("Widgets", "ShowIslandLogos", 1, p) != 0;
        showCustomReticle   = GetPrivateProfileIntA("Widgets", "ShowCustomReticle", 1, p) != 0;
        show3DTurnSigns     = GetPrivateProfileIntA("Widgets", "Show3DTurnSigns", 1, p) != 0;
        showDamageArcs      = GetPrivateProfileIntA("Widgets", "ShowDamageArcs", 1, p) != 0;
        showRadioCard       = GetPrivateProfileIntA("Widgets", "ShowRadioCard", 1, p) != 0;
        alwaysShowRadioCard = GetPrivateProfileIntA("Widgets", "AlwaysShowRadioCard", 0, p) != 0;
        showClockPill       = GetPrivateProfileIntA("Widgets", "ShowClockPill", 1, p) != 0;
        clock24Hour         = GetPrivateProfileIntA("Widgets", "Clock24Hour", 1, p) != 0;
        showLcpdDispatch    = GetPrivateProfileIntA("Widgets", "ShowLcpdDispatch", 1, p) != 0;
        showCustomTooltips  = GetPrivateProfileIntA("Widgets", "ShowCustomTooltips", 0, p) != 0;
        showWastedBusted    = GetPrivateProfileIntA("Widgets", "ShowWastedBusted", 1, p) != 0;
        showCustomRadioHud  = GetPrivateProfileIntA("Widgets", "ShowCustomRadioSwitcher", 1, p) != 0;
        showCustomSubtitles = GetPrivateProfileIntA("Widgets", "ShowCustomSubtitles", 1, p) != 0;
        showCustomMission   = GetPrivateProfileIntA("Widgets", "ShowCustomMissionTitle", 1, p) != 0;
        enableRadarExpand   = GetPrivateProfileIntA("Widgets", "EnableRadarExpand", 1, p) != 0;
        enableRadarDayNight = GetPrivateProfileIntA("Widgets", "EnableRadarDayNight", 1, p) != 0;
        showCustomArrow     = GetPrivateProfileIntA("Widgets", "ShowCustomPlayerArrow", 1, p) != 0;
        disableCamAutoCenter = GetPrivateProfileIntA("Camera", "DisableCameraAutoCenter", 1, p) != 0;
        vehCamAutoCenter     = GetPrivateProfileIntA("Camera", "VehicleCameraAutoCenter", 1, p) != 0;

        enableFocus         = GetPrivateProfileIntA("Focus", "EnableFocus", 1, p) != 0;
        focusKey            = GetPrivateProfileIntA("Focus", "FocusKeyVK", VK_CAPITAL, p);
        focusSlowMo         = ReadFloat("Focus", "FocusSlowMo", 0.38f, p);
        if (focusSlowMo < 0.10f) focusSlowMo = 0.10f;
        if (focusSlowMo > 0.90f) focusSlowMo = 0.90f;
        focusDrainRate      = ReadFloat("Focus", "FocusDrainRate", 0.14f, p);
        if (focusDrainRate < 0.01f) focusDrainRate = 0.01f;
        focusRegenRate      = ReadFloat("Focus", "FocusRegenRate", 0.055f, p);
        if (focusRegenRate < 0.005f) focusRegenRate = 0.005f;

        showHeatEvidence    = GetPrivateProfileIntA("HeatSystem", "ShowHeatEvidence", 1, p) != 0;
        enableVehSwapEvade  = GetPrivateProfileIntA("HeatSystem", "EnableVehicleSwapEvasion", 1, p) != 0;
        hardcoreNoCopBlips  = GetPrivateProfileIntA("HeatSystem", "HardcoreNoCopBlips", 0, p) != 0;

        enableFuelSystem    = GetPrivateProfileIntA("Fuel", "EnableFuelSystem", 1, p) != 0;
        fuelDrainMul        = ReadFloat("Fuel", "FuelDrainMultiplier", 1.0f, p);
        if (fuelDrainMul < 0.1f) fuelDrainMul = 0.1f;
        if (fuelDrainMul > 5.0f) fuelDrainMul = 5.0f;
        refuelKey           = GetPrivateProfileIntA("Fuel", "RefuelKeyVK", 'E', p);

        showCashDeltas      = GetPrivateProfileIntA("Polish", "ShowCashDeltas", 1, p) != 0;
        showKillMarker      = GetPrivateProfileIntA("Polish", "ShowKillMarker", 1, p) != 0;
        showNpcPrompt       = GetPrivateProfileIntA("Polish", "ShowNpcPrompt", 1, p) != 0;
        enableTrunkStash    = GetPrivateProfileIntA("Polish", "EnableTrunkStash", 1, p) != 0;
        enableWitnessSystem = GetPrivateProfileIntA("Polish", "EnableWitnessSystem", 1, p) != 0;
        enableStoreRobbery  = GetPrivateProfileIntA("Polish", "EnableStoreRobbery", 1, p) != 0;
        enablePhotoMode     = GetPrivateProfileIntA("Polish", "EnablePhotoMode", 1, p) != 0;
        enablePassiveRegen  = GetPrivateProfileIntA("Polish", "EnablePassiveRegen", 1, p) != 0;
        enablePersonalCar   = GetPrivateProfileIntA("Polish", "EnablePersonalCar", 1, p) != 0;
        showSpeedometer     = GetPrivateProfileIntA("Polish", "ShowSpeedometer", 1, p) != 0;
        enableWeatherAlerts = GetPrivateProfileIntA("Polish", "EnableWeatherAlerts", 1, p) != 0;
        enableCarFlip       = GetPrivateProfileIntA("QoL", "EnableCarFlip", 1, p) != 0;
        enableSpeedFov      = GetPrivateProfileIntA("QoL", "EnableDynamicSpeedFOV", 1, p) != 0;
        speedFovMaxAdd      = ReadFloat("QoL", "DynamicSpeedFOVMaxAdd", 8.5f, p);
        if (speedFovMaxAdd < 0.0f)  speedFovMaxAdd = 0.0f;
        if (speedFovMaxAdd > 20.0f) speedFovMaxAdd = 20.0f;
        rememberFootWeapon  = GetPrivateProfileIntA("QoL", "RememberWeaponOnCarExit", 1, p) != 0;
        enable3DMap         = GetPrivateProfileIntA("WorldMap", "Enable3DMap", 1, p) != 0;
        mapKey              = GetPrivateProfileIntA("WorldMap", "MapKeyVK", 'M', p);
        startMapIn2D        = GetPrivateProfileIntA("WorldMap", "StartMapIn2D", 0, p) != 0;
        worldMapLightMode   = GetPrivateProfileIntA("WorldMap", "WorldMapLightMode", 0, p) != 0;
        enable3DMinimap     = GetPrivateProfileIntA("WorldMap", "Enable3DMinimap", 1, p) != 0;
        minimap3DDefault    = GetPrivateProfileIntA("WorldMap", "Minimap3DDefault", 0, p) != 0;
        auto3DMinimapCar    = GetPrivateProfileIntA("WorldMap", "Auto3DMinimapOnCarEntry", 1, p) != 0;
        minimap3DKey        = GetPrivateProfileIntA("WorldMap", "Minimap3DToggleKeyVK", 'N', p);
        mapThemePreset      = GetPrivateProfileIntA("Themes", "MapThemePreset", 0, p);
        if (mapThemePreset < 0 || mapThemePreset > 6) mapThemePreset = 0;
        wheelThemePreset    = GetPrivateProfileIntA("Themes", "WheelThemePreset", 0, p);
        if (wheelThemePreset < 0 || wheelThemePreset > 6) wheelThemePreset = 0;
        betterVehHandling   = GetPrivateProfileIntA("Gameplay", "BetterVehicleHandling", 1, p) != 0;
        betterWepHandling   = GetPrivateProfileIntA("Gameplay", "BetterWeaponHandling", 1, p) != 0;
        permStaminaBonus    = ReadFloat("Progression", "PermanentStaminaBonus", 0.0f, p);
        permFocusBonus      = ReadFloat("Progression", "PermanentFocusBonus", 0.0f, p);
        mealsTowardsStamina = GetPrivateProfileIntA("Progression", "MealsTowardsStamina", 0, p);
        mealsTowardsFocus   = GetPrivateProfileIntA("Progression", "MealsTowardsFocus", 0, p);
        if (mealsTowardsStamina < 0) mealsTowardsStamina = 0;
        if (mealsTowardsFocus   < 0) mealsTowardsFocus   = 0;
        if (permStaminaBonus < 0.0f) permStaminaBonus = 0.0f;
        if (permStaminaBonus > 1.0f) permStaminaBonus = 1.0f;
        if (permFocusBonus   < 0.0f) permFocusBonus   = 0.0f;
        if (permFocusBonus   > 1.0f) permFocusBonus   = 1.0f;
        hudPulseKey         = GetPrivateProfileIntA("Polish", "HudPulseKeyVK", 'H', p);

        radarOffsetX        = ReadFloat("Layout", "RadarOffsetX", 0.0f, p);
        radarOffsetY        = ReadFloat("Layout", "RadarOffsetY", 0.0f, p);
    }

    static void WriteInt(const char* sec, const char* key, int val, const char* path) {
        char buf[32]{};
        std::snprintf(buf, sizeof(buf), "%d", val);
        WritePrivateProfileStringA(sec, key, buf, path);
    }

    static void WriteFloat(const char* sec, const char* key, float val, const char* path) {
        char buf[32]{};
        std::snprintf(buf, sizeof(buf), "%.2f", val);
        WritePrivateProfileStringA(sec, key, buf, path);
    }

    void ApplyHandlingFiles() const {
        if (gameRootDir.empty()) return;
        std::string bak = gameRootDir + "\\_ModBackups\\Handling\\";
        std::string pfx = betterVehHandling ? "tuned_" : "";
        CopyFileA((bak + pfx + "base_handling.dat").c_str(),  (gameRootDir + "\\common\\data\\handling.dat").c_str(), FALSE);
        CopyFileA((bak + pfx + "tbogt_handling.dat").c_str(), (gameRootDir + "\\TBoGT\\common\\data\\handling.dat").c_str(), FALSE);
        CopyFileA((bak + pfx + "tlad_handling.dat").c_str(),  (gameRootDir + "\\TLAD\\common\\data\\handling.dat").c_str(), FALSE);
    }

    void ApplyWeaponFiles() const {
        if (gameRootDir.empty()) return;
        std::string bak = gameRootDir + "\\_ModBackups\\WeaponInfo\\";
        std::string pfx = betterWepHandling ? "tuned_" : "";
        CopyFileA((bak + pfx + "base_WeaponInfo.xml").c_str(),  (gameRootDir + "\\common\\data\\WeaponInfo.xml").c_str(), FALSE);
        CopyFileA((bak + pfx + "tbogt_WeaponInfo.xml").c_str(), (gameRootDir + "\\TBoGT\\common\\data\\WeaponInfo.xml").c_str(), FALSE);
        CopyFileA((bak + pfx + "tlad_WeaponInfo.xml").c_str(),  (gameRootDir + "\\TLAD\\common\\data\\WeaponInfo.xml").c_str(), FALSE);
    }

    void Save() const {
        if (iniPath.empty()) return;
        const char* p = iniPath.c_str();
        WriteFloat("General", "Scale", uiScale, p);
        WriteInt("General", "UseMPH", useMph ? 1 : 0, p);

        WriteInt("Widgets", "DynamicStatusBars", dynamicStatusBars ? 1 : 0, p);
        WriteInt("Widgets", "AlwaysShowVehStatus", alwaysShowVehStatus ? 1 : 0, p);
        WriteInt("Widgets", "ShowCompass", showCompass ? 1 : 0, p);
        WriteInt("Widgets", "ShowIslandLogos", showIslandLogos ? 1 : 0, p);
        WriteInt("Widgets", "ShowCustomReticle", showCustomReticle ? 1 : 0, p);
        WriteFloat("Widgets", "WheelSlowMo", wheelSlowMo, p);
        WriteInt("Widgets", "Show3DTurnSigns", show3DTurnSigns ? 1 : 0, p);
        WriteInt("Widgets", "ShowDamageArcs", showDamageArcs ? 1 : 0, p);
        WriteInt("Widgets", "ShowRadioCard", showRadioCard ? 1 : 0, p);
        WriteInt("Widgets", "Clock24Hour", clock24Hour ? 1 : 0, p);
        WriteInt("Widgets", "ShowLcpdDispatch", showLcpdDispatch ? 1 : 0, p);
        WriteInt("Widgets", "ShowWastedBusted", showWastedBusted ? 1 : 0, p);
        WriteInt("Widgets", "EnableRadarExpand", enableRadarExpand ? 1 : 0, p);
        WriteInt("Widgets", "EnableRadarDayNight", enableRadarDayNight ? 1 : 0, p);
        WriteInt("Widgets", "ShowCustomPlayerArrow", showCustomArrow ? 1 : 0, p);

        WriteInt("Camera", "DisableCameraAutoCenter", disableCamAutoCenter ? 1 : 0, p);
        WriteInt("Camera", "VehicleCameraAutoCenter", vehCamAutoCenter ? 1 : 0, p);

        WriteInt("Focus", "EnableFocus", enableFocus ? 1 : 0, p);
        WriteFloat("Focus", "FocusSlowMo", focusSlowMo, p);

        WriteInt("HeatSystem", "ShowHeatEvidence", showHeatEvidence ? 1 : 0, p);
        WriteInt("HeatSystem", "EnableVehicleSwapEvasion", enableVehSwapEvade ? 1 : 0, p);
        WriteInt("HeatSystem", "HardcoreNoCopBlips", hardcoreNoCopBlips ? 1 : 0, p);

        WriteInt("Fuel", "EnableFuelSystem", enableFuelSystem ? 1 : 0, p);
        WriteFloat("Fuel", "FuelDrainMultiplier", fuelDrainMul, p);

        WriteInt("Polish", "ShowCashDeltas", showCashDeltas ? 1 : 0, p);
        WriteInt("Polish", "ShowKillMarker", showKillMarker ? 1 : 0, p);
        WriteInt("Polish", "EnablePassiveRegen", enablePassiveRegen ? 1 : 0, p);
        WriteInt("Polish", "EnablePersonalCar", enablePersonalCar ? 1 : 0, p);
        WriteInt("Polish", "EnableTrunkStash", enableTrunkStash ? 1 : 0, p);
        WriteInt("Polish", "EnableWitnessSystem", enableWitnessSystem ? 1 : 0, p);
        WriteInt("Polish", "EnableStoreRobbery", enableStoreRobbery ? 1 : 0, p);
        WriteInt("Polish", "EnablePhotoMode", enablePhotoMode ? 1 : 0, p);
        WriteInt("Polish", "ShowSpeedometer", showSpeedometer ? 1 : 0, p);
        WriteInt("Polish", "EnableWeatherAlerts", enableWeatherAlerts ? 1 : 0, p);

        WriteInt("QoL", "EnableCarFlip", enableCarFlip ? 1 : 0, p);
        WriteInt("QoL", "EnableDynamicSpeedFOV", enableSpeedFov ? 1 : 0, p);
        WriteFloat("QoL", "DynamicSpeedFOVMaxAdd", speedFovMaxAdd, p);
        WriteInt("QoL", "RememberWeaponOnCarExit", rememberFootWeapon ? 1 : 0, p);

        WriteInt("WorldMap", "StartMapIn2D", startMapIn2D ? 1 : 0, p);
        WriteInt("WorldMap", "WorldMapLightMode", worldMapLightMode ? 1 : 0, p);
        WriteInt("WorldMap", "Enable3DMinimap", enable3DMinimap ? 1 : 0, p);
        WriteInt("WorldMap", "Auto3DMinimapOnCarEntry", auto3DMinimapCar ? 1 : 0, p);

        WriteInt("Themes", "MapThemePreset", mapThemePreset, p);
        WriteInt("Themes", "WheelThemePreset", wheelThemePreset, p);

        WriteInt("Gameplay", "BetterVehicleHandling", betterVehHandling ? 1 : 0, p);
        WriteInt("Gameplay", "BetterWeaponHandling", betterWepHandling ? 1 : 0, p);
        WriteFloat("Progression", "PermanentStaminaBonus", permStaminaBonus, p);
        WriteFloat("Progression", "PermanentFocusBonus", permFocusBonus, p);
        WriteInt("Progression", "MealsTowardsStamina", mealsTowardsStamina, p);
        WriteInt("Progression", "MealsTowardsFocus", mealsTowardsFocus, p);
    }
};
