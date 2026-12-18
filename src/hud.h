#pragma once
#include "natives.h"
#include "config.h"
#include "vehicles_db.h"
#include "missions_db.h"
#include "renderer.h"
#include "worldmap3d.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <atomic>

// Exact GTA IV 1.2.0.43 CGpsSlot layout (verified via disassembly of 0x009365B0, 0x00936A00 & 0x00937150)
// Stride = 0x0DB0 bytes, 2 slots at base + 0x00DA32C0 (slot 0 = Mission GPS, slot 1 = Waypoint GPS)
struct GTA4GpsNode {
    float    x;
    float    y;
    float    z;
    uint32_t flags;
};

struct GTA4GpsSlot {
    GTA4GpsNode nodes[200];    // +0x0000 .. +0x0C7F (200 * 16 = 0x0C80)
    uint8_t     nodeInfo[200]; // +0x0C80 .. +0x0D47 (low nibble = road links; >2 = real intersection!)
    uint8_t     pad1[8];       // +0x0D48 .. +0x0D4F
    float       destX;         // +0x0D50
    float       destY;         // +0x0D54
    float       destZ;         // +0x0D58
    float       destW;         // +0x0D5C
    int32_t     numNodes;      // +0x0D60
    int32_t     status;        // +0x0D64 (3 = ACTIVE ROUTE READY)
    uint8_t     pad2[0x48];    // +0x0D68 .. +0x0DAF (total size = 0x0DB0)
};
static_assert(sizeof(GTA4GpsSlot) == 0x0DB0, "GTA4GpsSlot size must match GTA IV 1.2.0.43 (0x0DB0)");

struct RadarPixelRect {
    bool  valid = false;
    float x = 0.0f, y = 0.0f;
    float w = 0.0f, h = 0.0f;
};

struct CompassBlip {
    float       bearingDeg = 0.0f;
    float       dist       = 0.0f;
    float       worldX     = 0.0f;
    float       worldY     = 0.0f;
    int         sprite     = 0;
    const char* tag        = "";
    D3DCOLOR    bgCol      = 0;
    D3DCOLOR    fgCol      = 0;
    bool        isMission  = false;
    bool        isTracked  = false;
};

struct WheelSlotWeapon {
    uint32_t id = 0;
    uint32_t ammoTotal = 0;
    uint32_t ammoClip = 0;
};

struct WheelSlot {
    const char* category = "";
    std::vector<WheelSlotWeapon> weapons;
    int activeIdx = 0;
};

struct GpsNavState {
    bool         active         = false;
    UI::TurnType turnType       = UI::TurnType::Straight;
    std::string  instruction;
    float        distToTurnM    = 0.0f;
    float        totalRouteDist = 0.0f;
    bool         hasTurnPos     = false;
    GTA4::Vec3   turnWorldPos   = { 0, 0, 0 };
    float        turnAngleDeg   = 0.0f;
};

struct RadioState {
    bool        active      = false;
    bool        retuning    = false;
    int32_t     stationIdx  = 255;
    int32_t     trackId     = 0;
    std::string rawStation;
    std::string stationName;
    std::string iconFile;
    std::string songTitle;
    std::string artistName;
};

struct DamageArc {
    float worldBearingDeg = 0.0f;
    bool  isArmorHit      = false;
    float intensity       = 1.0f;
    float timer           = 0.0f;
    float duration        = 0.95f;
};

struct TooltipToken {
    std::string text;
    D3DCOLOR    color     = 0xFFFFFFFF;
    bool        isKey     = false;
    bool        isNewline = false;
};

enum class FeedIconKind : uint8_t {
    None      = 0,
    Wallet    = 1,
    Zombix    = 2,
    TraumaKit = 3,
    Car       = 4
};

struct CashDeltaPopup {
    int32_t      delta    = 0;
    float        timer    = 0.0f;
    float        duration = 2.8f;
    std::string  text;
    D3DCOLOR     color    = 0xFFFFFFFF;
    FeedIconKind icon     = FeedIconKind::Wallet;
};

struct GasStationInfo {
    float       x, y, z;
    const char* name;
};

struct HudState {
    bool        valid            = false;
    bool        visible          = false;
    uint32_t    playerPed        = 0;
    float       healthNorm       = 1.0f;
    float       armorNorm        = 0.0f;
    float       staminaNorm      = 1.0f;
    uint32_t    wantedLevel      = 0;
    bool        wantedEvading    = false;
    int         policeGroundUnits = 0;
    int         policeAirUnits    = 0;
    int32_t     clockHour        = 12;
    int32_t     clockMin         = 0;
    int32_t     cash             = 0;
    float       headingDeg       = 0.0f; // Camera compass bearing (0=N, 90=E)
    float       charHeadingDeg   = 0.0f; // Ped/vehicle forward compass bearing (0=N, 90=E)
    GTA4::Vec3  pos              = { 0, 0, 0 };

    // Live camera state for 3D in-world street turn projection
    bool        camValid         = false;
    GTA4::Vec3  camPos           = { 0, 0, 0 };
    float       camPitchDeg      = 0.0f;
    float       camRollDeg       = 0.0f;
    float       camYawDeg        = 0.0f;
    float       camFovDeg        = 45.0f;

    bool        inVehicle        = false;
    float       speedMs          = 0.0f;
    float       engineHealthNorm = 1.0f;
    float       bodyHealthNorm   = 1.0f;
    std::string vehicleMake;
    std::string vehicleName;
    std::string vehicleCat;

    uint32_t    weaponId         = 0;
    uint32_t    ammoTotal        = 0;
    uint32_t    ammoClip         = 0;

    std::string streetName;
    std::string zoneName;

    bool        hasWaypoint      = false;
    GTA4::Vec3  waypointPos      = { 0, 0, 0 };
    float       waypointDist     = 0.0f;
    float       waypointBearing  = 0.0f;

    GpsNavState gps;
    RadioState  radio;
    std::vector<CompassBlip> compassBlips;
};

class GTA6Hud {
public:
    GTA4::NativeTable natives;
    HudConfig         cfg;
    UI::Renderer      gfx;
    HudState          state;
    RadarPixelRect    capturedViewportRadar;
    int               loadedFontCount = 0;

    // Live pointers into GTA IV 1.2.0.43 memory
    float*              pHudRadarPosSize = nullptr;
    float*              pRadarCompPos    = nullptr; // CHudComponents[HUD_RADAR] + 0x18 (x, y, w, h!)
    const GTA4GpsSlot*  pGpsSlots        = nullptr;

    // Smooth Z-key animated minimap expand state (bottom-left anchored, smooth S-curve easing!)
    bool     radarExpandWanted  = false;
    bool     radarExpandKeyDown = false;
    float    radarExpandHold    = 0.0f;
    float    radarExpandRaw     = 0.0f; // 0..1 linear progress
    float    radarExpandEase    = 0.0f; // smooth ease-in-out 0..1
    bool     hasBaseRadarRect   = false;
    float    baseRadarX         = 0.018f;
    float    baseRadarY         = 0.768f;
    float    baseRadarW         = 0.258f;
    float    baseRadarH         = 0.206f;

    // Live Day/Night factor for minimap (1.0 = Day semi-transparent white, 0.0 = Night semi-transparent black)
    float    radarDayFactor     = 1.0f;
    float    liveRadarZoom      = 180.0f;

    // Live captured player arrow heading from CRadar::DrawBlips (exact match to radar rotation!)
    float    capturedArrowRad   = 0.0f;
    uint64_t lastArrowTick      = 0;

    // Bulletproof cutscene / hidden-HUD detection via CRadar::DrawRadarMask live call tracking!
    uint64_t renderTick          = 0;
    uint64_t lastRadarDrawnTick  = 0;
    bool     radarEverCaptured   = false;

    // Atomic DirectInput mouse deltas fed from mouse hook while TAB is held!
    std::atomic<bool> wheelActiveAtomic{ false };
    std::atomic<int>  wheelMouseDX{ 0 };
    std::atomic<int>  wheelMouseDY{ 0 };
    std::atomic<int>  wheelMouseDZ{ 0 };
    bool              mouseHookReady = false;

    // Accurate clip cache per weapon ID (covers 0..63 including WEAPON_OBJECT = 46!)
    int32_t lastKnownClip[64];
    int32_t lastKnownTotal[64];

    // Directional damage arcs state
    std::vector<DamageArc> damageArcs;
    float prevDmgHealth = -1.0f;
    float prevDmgArmor  = -1.0f;

    // LCPD Dispatch police model hash tables + polling state
    uint32_t policeGroundHashes[12]{};
    uint32_t policeAirHashes[3]{};
    float    policePollAccum = 0.5f;
    uint32_t prevWantedLevel = 0;
    float    dispatchAlpha   = 0.0f;

    // Custom GTA 6 Help Tooltip state (captured live from CHelpMessage::Draw -> CFont::PrintString!)
    std::string               liveTooltipRaw;
    std::vector<TooltipToken> parsedTooltipTokens;
    uint64_t                  lastTooltipTick   = 0;
    float                     tooltipAlpha      = 0.0f;
    float                     statusBarsBottomY = 26.0f;

    // Custom Coolvetica Subtitles state (captured live from CFont::PrintStringFromBottomUp, preserving all colors!)
    std::string               liveSubtitleRaw;
    std::vector<TooltipToken> parsedSubtitleTokens;
    uint64_t                  lastSubtitleTick  = 0;
    float                     subtitleAlpha     = 0.0f;

    // Cinematic Centered Bebas Neue Mission Title state (captured from HUD_BIG_MESSAGE_TITLE x > 0.70!)
    std::string               liveMissionTitle;
    std::string               missionEyebrow;
    std::string               missionDetail;
    bool                      missionHasCash    = false;
    uint64_t                  lastMissionTick   = 0;
    float                     missionTitleAlpha = 0.0f;
    float                     missionTitleTime  = 0.0f;

    // Bottom-Right Bebas Neue "LOADING..." Indicator state
    std::string               liveLoadingText;
    uint64_t                  lastLoadingTick   = 0;
    float                     loadingAlpha      = 0.0f;

    // Custom Radio Switcher under compass (replaces Cop Scanner cleanly while switching!)
    uint64_t                  lastRadioSwitchTick = 0;
    float                     radioSwitchAlpha    = 0.0f;
    float                     radioSwitchHold     = 0.0f;
    std::atomic<int32_t>      liveRadioHoverIdx{ -1 };
    float                     radioCarouselPos    = 0.0f;
    bool                      radioCarouselInit   = false;
    std::atomic<uint32_t>     pendingFixCarHandle{ 0 };
    float                     vehStatusAlpha      = 0.0f;
    int32_t                   prevSwitchRadioIdx  = -2;

    // Cinematic GTA 6 Wasted (Red) & Busted (Blue) Overlay state machine
    enum class DeathArrestKind : int { None = 0, Wasted = 1, Busted = 2 };
    DeathArrestKind deathKind         = DeathArrestKind::None;
    float           deathElapsed      = 0.0f;
    float           deathOverlayAlpha = 0.0f;
    float           deathTextAlpha    = 0.0f;
    bool            pauseMenuOpen     = false;

    // Smoothed animation values
    float animHealth      = 1.0f;
    float animArmor       = 0.0f;
    float animStamina     = 1.0f;

    // Independent dynamic auto-fade timers & alphas for Top-Left bars
    float prevHealthVal   = -1.0f;
    float prevArmorVal    = -1.0f;
    float prevStaminaVal  = -1.0f;
    float healthTimer     = 0.0f;
    float armorTimer      = 0.0f;
    float staminaTimer    = 0.0f;
    float healthAlpha     = 0.0f;
    float armorAlpha      = 0.0f;
    float staminaAlpha    = 0.0f;

    // Top-right dynamic timers & alphas
    float starsAlpha      = 0.0f;
    float cashAlpha       = 0.0f;
    float cashTimer       = 0.0f;
    int32_t lastCash      = -1;

    float weaponAlpha     = 0.0f;
    float weaponTimer     = 0.0f;
    uint32_t prevWeaponId = 0xFFFFFFFF;
    uint32_t prevAmmoTot  = 0xFFFFFFFF;
    uint32_t prevAmmoClip = 0xFFFFFFFF;

    // Bottom-left standalone Vehicle / Area / GPS / Radio cards
    float vehCardAlpha    = 0.0f;
    float areaCardAlpha   = 0.0f;
    float gpsCardAlpha    = 0.0f;
    float radioCardAlpha  = 0.0f;
    float vehCardTimer    = 0.0f;
    float areaCardTimer   = 0.0f;
    float radioCardTimer  = 0.0f;
    bool  prevInVehicle   = false;
    std::string prevVehicleName;
    std::string prevZoneName;
    std::string prevStreetName;
    std::string prevRadioStation;
    int32_t     prevRadioTrackId = -1;
    std::string prevRadioSong;

    // Hold-TAB Weapon & Items Wheel state
    bool      wheelOpen         = false;
    int       wheelTab          = 0; // 0 = WEAPONS, 1 = ITEMS / UTILITY
    float     wheelAlpha        = 0.0f;
    int       wheelHoverSlot    = 2;
    float     wheelCursorX      = 0.0f;
    float     wheelCursorY      = 0.0f;
    POINT     wheelCenterScreen = { 0, 0 };
    bool      wheelSlowMoActive = false;
    bool      qWasDown          = false;
    bool      eWasDown          = false;
    bool      tabFlipKeyDown    = false;
    int       wheelScrollAccum  = 0;
    float     wheelScrollCd     = 0.0f;
    WheelSlot wheelSlots[8];

    // v12: Weather & Wet-Road Awareness + Phone Notification + Speedometer smoothing
    int32_t   currentWeather    = 0; // 4=Rain, 5=Drizzle, 6=Fog, 7=Storm/Lightning
    int32_t   prevAlertWeather  = -1;
    float     weatherPollAccum  = 0.5f;
    float     weatherNotifTimer = 0.0f;
    float     weatherNotifAlpha = 0.0f;
    float     animSpeedDisplay  = 0.0f;

    // v13: QoL Upgrades (Flip Overturned Car, Dynamic Speed FOV, Remember Weapon on Car Exit)
    bool      carIsOverturned      = false;
    float     baseVehicleFov       = 45.0f;
    bool      hasBaseVehicleFov    = false;
    float     speedFovOffset       = 0.0f;
    bool      speedFovApplied      = false;
    uint32_t  lastFootWeaponId     = 0;
    uint32_t  pendingRestoreWepId  = 0xFFFFFFFFu;
    float     restoreWepDelay      = 0.0f;
    bool      prevInCarForWep      = false;

    // v12: Healing Items (Zombix diminishing returns, Trauma Kit cooldown) + Passive Partial Regen
    float     zombixTolerance   = 0.0f; // 0..3; decays over time
    float     traumaKitCooldown = 0.0f; // 45s cooldown
    float     passiveRegenAccum = 0.0f;

    // v12: Persistent Personal Vehicle / Car Ownership System
    std::string personalCarIniPath;
    uint32_t  lastDrivenVehHandle  = 0;
    uint32_t  lastDrivenVehModel   = 0;
    bool      lastVehEngineOff     = false;
    bool      lastVehTrunkOpen     = false;
    uint32_t  personalVehHandle    = 0;
    uint32_t  personalVehModel     = 0;
    int32_t   personalVehCol1      = 0;
    int32_t   personalVehCol2      = 0;
    float     personalVehFuel      = 1.0f;
    std::string personalVehMake;
    std::string personalVehName;
    bool      personalVehPosValid  = false;
    GTA4::Vec3 personalVehPos      = { 0, 0, 0 };
    std::atomic<bool> deliverRequested{ false };
    std::atomic<bool> poolCueRequested{ false };
    bool      deliverPending       = false;
    int       deliverFrames        = 0;
    float     personalPollAccum    = 0.25f;
    int32_t   gasStationBlips[12]{};
    bool      gasBlipsCreated      = false;
    int32_t   personalVehBlip      = 0;

    // v12: Sleek upper-center action toast banner
    std::string actionToastText;
    float       actionToastTimer   = 0.0f;
    D3DCOLOR    actionToastCol     = 0xFF62F8C0;

    // Timing & hotkeys
    LARGE_INTEGER perfFreq{};
    LARGE_INTEGER lastTick{};
    bool          timerInit      = false;
    float         elapsedSec     = 0.0f;
    float         locPollAccum   = 0.5f;
    float         blipPollAccum  = 0.5f;
    float         radioPollAccum = 0.5f;
    GTA4::Vec3    prevPos        = { 0, 0, 0 };
    bool          hasPrevPos     = false;
    bool          toggleKeyDown  = false;
    bool          reloadKeyDown  = false;

    // v11: GTA 6 Focus Ability + Purple Meter + Out-of-Combat Scanner
    float    focusNorm           = 1.0f;
    float    animFocus           = 1.0f;
    float    prevFocusVal        = 1.0f;
    float    focusTimer          = 0.0f;
    float    focusAlpha          = 0.0f;
    bool     focusActive         = false;
    bool     focusInCombat       = false;
    bool     focusSlowMoApplied  = false;
    bool     focusKeyDown        = false;
    float    focusVignetteAlpha  = 0.0f;
    float    lastCombatTimer     = 0.0f;
    uint32_t copPedHashes[10]{};
    GTA4::ScannedPedInfo scannedPeds[24]{};
    int      scannedPedCount     = 0;
    float    pedScanAccum        = 0.2f;

    // v11: GTA 6 Heat & Evidence System + Hardcore Mode
    bool     heatEvidVehicle     = false;
    bool     heatEvidArmed       = false;
    bool     heatEvidVisualId    = false;
    uint32_t spottedVehHandle    = 0;
    uint32_t spottedVehModel     = 0;
    uint32_t currentVehHandle    = 0;
    uint32_t currentVehModel     = 0;
    float    vehSwapCooldown     = 0.0f;
    float    vehSwapToastTimer   = 0.0f;
    std::atomic<int> pendingWantedLevel{ -1 };
    GTA4::PoliceUnitInfo policeUnits[48]{};
    int      policeUnitCount     = 0;

    // v11: GTA 6 Contextual Vehicle Fuel System
    std::unordered_map<uint32_t, float> vehicleFuelMap;
    uint32_t    gasPumpHashes[4]{};
    float       gasPumpPollAccum = 0.3f;
    float       currentFuelNorm  = 1.0f;
    float       animFuel         = 1.0f;
    float       fuelGaugeAlpha   = 0.0f;
    bool        fuelOutStalled   = false;
    bool        nearGasStation   = false;
    std::string nearStationName;
    GTA4::Vec3  nearStationPos   = { 0, 0, 0 };
    bool        isRefueling      = false;
    float       refuelCashAccum  = 0.0f;
    bool        isRepairing      = false;
    float       repairCashAccum  = 0.0f;
    bool        gasServicesOpen  = false;
    int         gasServiceIdx    = 0;      // 0 = REFILL, 1 = REPAIR

    // Phase 1: Personal Car Trunk Weapon Stash (1 Long Arm + 1 Sidearm) + Real Voice Talk + Witness System
    std::atomic<bool> nodePromptActiveAtomic{ false };
    std::atomic<int>  promptMouseDZ{ 0 };
    int               promptScrollAccum = 0;

    bool        nearCarTrunk         = false;
    uint32_t    trunkTargetVeh       = 0;
    GTA4::Vec3  trunkPromptPos       = { 0, 0, 0 };
    int         trunkMenuIdx         = 0;      // 0 = LONG ARM SLOT, 1 = SIDEARM SLOT, 2 = CLOSE TRUNK
    uint32_t    trunkLongArmId       = 0;      // 1 specific long gun stashed in trunk (0 = empty)
    uint32_t    trunkSidearmId       = 0;      // 1 specific sidearm stashed in trunk (0 = empty)

    float       healGlowTimer        = 0.0f;
    bool        healGlowIsTrauma     = false;

    // Phase 2: Headshot / Armor-Break Reticle Feedback + Store Hold-Up Robberies + Photo Mode
    bool        killWasHeadshot      = false;
    float       armorBreakTimer      = 0.0f;

    static constexpr int kNumRobbableStores = 11;
    float       storeCooldowns[kNumRobbableStores]{};
    int         activeStoreIdx       = -1;
    float       storeRobProgress     = 0.0f;
    bool        storeRobAiming       = false;
    GTA4::Vec3  activeStorePos       = { 0, 0, 0 };

    bool        photoModeOpen        = false;
    std::atomic<bool> photoModeAtomic{ false };
    bool        photoKeyPrevDown     = false;
    bool        photoUpPrevDown      = false;
    bool        photoDownPrevDown    = false;
    bool        photoLeftPrevDown    = false;
    bool        photoRightPrevDown   = false;
    bool        photoQPrevDown       = false;
    bool        photoEPrevDown       = false;
    bool        photoHidePrevDown    = false;
    bool        photoResetPrevDown   = false;
    bool        photoResetCamPrevDown = false;
    bool        photoSnapPrevDown    = false;
    bool        photoEscPrevDown     = false;
    int         photoTabIdx          = 0;      // 0=CAMERA, 1=FILTERS, 2=LIGHTING, 3=FRAME
    int         photoRowIdx          = 0;      // 0..3 selected row inside current tab
    int         photoFilterIdx       = 0;      // 0=NATIVE, 1=VICE SUNSET, 2=LIBERTY NOIR, 3=NEON NIGHT, 4=35MM FILM, 5=GOLDEN HOUR
    float       photoFilterStrength  = 1.0f;   // 0..1
    float       photoVignette        = 0.25f;  // 0..1
    float       photoWarmth          = 0.0f;   // -1..+1
    float       photoExposure        = 0.0f;   // -0.5..+0.5
    float       photoSkyTint         = 0.0f;   // 0..1
    float       photoGlow            = 0.0f;   // 0..1
    float       photoContrastWash    = 0.0f;   // 0..1
    bool        photoGrid            = false;  // Rule-of-thirds overlay (never saved in screenshot)
    int         photoAspectIdx       = 0;      // 0=16:9, 1=2.39:1, 2=4:3, 3=1:1
    int         photoBorderIdx       = 0;      // 0=NONE, 1=THIN WHITE, 2=POLAROID, 3=CINEMA
    bool        photoHideUi          = false;
    float       photoShutterFlash    = 0.0f;
    bool        photoSnapPending     = false;
    float       photoSavedToastTimer = 0.0f;

    // Free-roaming Photo Mode 3D Camera (driven safely on Script Thread!)
    uint32_t    photoCamHandle       = 0;
    bool        photoCamActive       = false;
    GTA4::Vec3  photoCamPos          = { 0, 0, 0 };
    float       photoCamPitch        = 0.0f;
    float       photoCamYaw          = 0.0f;
    float       photoCamRoll         = 0.0f;
    float       photoCamFov          = 48.0f;
    float       photoCamSpeed        = 1.0f;   // 0.1..2.0 (100% default)
    GTA4::Vec3  photoCamInitPos      = { 0, 0, 0 };
    float       photoCamInitPitch    = 0.0f;
    float       photoCamInitYaw      = 0.0f;
    float       photoCamInitFov      = 48.0f;
    std::atomic<int> photoMouseDX{ 0 };
    std::atomic<int> photoMouseDY{ 0 };
    std::atomic<int> photoMouseDZ{ 0 };

    bool IsPhotoModeOpen() const { return photoModeAtomic.load(std::memory_order_relaxed); }

    void FeedPhotoMouseDelta(int dx, int dy, int dz) {
        if (dx) photoMouseDX.fetch_add(dx, std::memory_order_relaxed);
        if (dy) photoMouseDY.fetch_add(dy, std::memory_order_relaxed);
        if (dz) photoMouseDZ.fetch_add(dz, std::memory_order_relaxed);
    }

    void ResetPhotoCamera() {
        photoCamPos   = photoCamInitPos;
        photoCamPitch = photoCamInitPitch;
        photoCamYaw   = photoCamInitYaw;
        photoCamRoll  = 0.0f;
        photoCamFov   = photoCamInitFov;
    }

    void ResetPhotoModeDefaults() {
        photoFilterIdx      = 0;
        photoFilterStrength = 1.0f;
        photoVignette       = 0.25f;
        photoWarmth         = 0.0f;
        photoExposure       = 0.0f;
        photoSkyTint        = 0.0f;
        photoGlow           = 0.0f;
        photoContrastWash   = 0.0f;
        photoGrid           = false;
        photoAspectIdx      = 0;
        photoBorderIdx      = 0;
        photoCamSpeed       = 1.0f;
        ResetPhotoCamera();
    }

    bool        witnessActive        = false;
    const void* witnessPtr           = nullptr;
    GTA4::Vec3  witnessPos           = { 0, 0, 0 };
    float       witnessTimer         = 0.0f;
    float       witnessMaxTime       = 7.5f;
    float       witnessCooldown      = 0.0f;

    bool        interactEPrevDown    = false;
    bool        interactFPrevDown    = false;
    bool        promptUpPrevDown     = false;
    bool        promptDownPrevDown   = false;
    bool        wheelZPrevDown       = false;
    bool        wheelXPrevDown       = false;
    bool        wheelVPrevDown       = false;
    bool        wheelShowVehStats    = false;

    bool IsNodePromptActive() const {
        return nodePromptActiveAtomic.load(std::memory_order_relaxed);
    }
    void FeedPromptScroll(int dz) {
        promptMouseDZ.fetch_add(dz, std::memory_order_relaxed);
    }

    static bool IsLongArmWeapon(uint32_t wid) {
        switch (wid) {
            case 10: case 11: case 22: case 23: case 28: // Shotguns
            case 14: case 15: case 31:                   // Rifles
            case 16: case 17: case 32:                   // Snipers
            case 18: case 21:                            // Heavy (RPG / Grenade Launcher)
                return true;
            default: return false;
        }
    }

    static bool IsSidearmWeapon(uint32_t wid) {
        switch (wid) {
            case 7: case 9: case 24: case 27:            // Pistols
            case 12: case 13: case 29: case 30:          // SMGs
                return true;
            default: return false;
        }
    }

    static const char* ShortWeaponName(uint32_t wid) {
        return GetWeaponName(wid);
    }

    // Synthesizes a clean, soft ascending chime in-memory and plays it asynchronously via winmm!
    static void PlayHealChimeAsync(bool isTraumaKit) {
        using PlaySoundAFn = BOOL(WINAPI*)(LPCSTR, HMODULE, DWORD);
        static PlaySoundAFn fnPlaySound = nullptr;
        if (!fnPlaySound) {
            HMODULE hm = LoadLibraryA("winmm.dll");
            if (hm) fnPlaySound = reinterpret_cast<PlaySoundAFn>(GetProcAddress(hm, "PlaySoundA"));
        }
        if (!fnPlaySound) return;

        // 22050 Hz 16-bit mono PCM WAV (0.42s = 9261 samples = ~18.5 KB static buffer, zero heap allocs!)
        constexpr int kRate = 22050;
        constexpr int kSamples = 9261;
        static uint8_t wavBuf[44 + kSamples * 2]{};
        const uint32_t dataBytes = kSamples * 2;
        const uint32_t riffSize  = 36 + dataBytes;
        std::memcpy(wavBuf + 0,  "RIFF", 4);
        std::memcpy(wavBuf + 4,  &riffSize, 4);
        std::memcpy(wavBuf + 8,  "WAVEfmt ", 8);
        uint32_t fmtSize = 16; uint16_t audioFmt = 1, chans = 1, blockAlign = 2, bps = 16;
        uint32_t sampleRate = kRate, byteRate = kRate * 2;
        std::memcpy(wavBuf + 16, &fmtSize, 4);
        std::memcpy(wavBuf + 20, &audioFmt, 2);
        std::memcpy(wavBuf + 22, &chans, 2);
        std::memcpy(wavBuf + 24, &sampleRate, 4);
        std::memcpy(wavBuf + 28, &byteRate, 4);
        std::memcpy(wavBuf + 32, &blockAlign, 2);
        std::memcpy(wavBuf + 34, &bps, 2);
        std::memcpy(wavBuf + 36, "data", 4);
        std::memcpy(wavBuf + 40, &dataBytes, 4);

        int16_t* pcm = reinterpret_cast<int16_t*>(wavBuf + 44);
        const float f1 = isTraumaKit ? 523.25f : 587.33f; // C5 / D5
        const float f2 = isTraumaKit ? 659.25f : 880.00f; // E5 / A5
        const float f3 = isTraumaKit ? 783.99f : 880.00f; // G5 / A5
        for (int i = 0; i < kSamples; ++i) {
            float t = static_cast<float>(i) / static_cast<float>(kRate);
            float s = 0.0f;
            // Note 1 (0.00 - 0.18s)
            if (t < 0.22f) {
                float env = std::min(1.0f, t / 0.015f) * std::exp(-t * 14.0f);
                s += std::sin(2.0f * UI::kPi * f1 * t) * env * 0.45f;
            }
            // Note 2 (0.09 - 0.34s)
            if (t >= 0.08f && t < 0.38f) {
                float t2 = t - 0.08f;
                float env = std::min(1.0f, t2 / 0.015f) * std::exp(-t2 * 10.5f);
                s += std::sin(2.0f * UI::kPi * f2 * t2) * env * 0.48f;
            }
            // Note 3 for Trauma Kit (0.16 - 0.42s)
            if (isTraumaKit && t >= 0.16f) {
                float t3 = t - 0.16f;
                float env = std::min(1.0f, t3 / 0.015f) * std::exp(-t3 * 9.5f);
                s += std::sin(2.0f * UI::kPi * f3 * t3) * env * 0.48f;
            }
            float clamped = std::max(-0.95f, std::min(0.95f, s));
            pcm[i] = static_cast<int16_t>(clamped * 14000.0f);
        }
        // SND_MEMORY (0x4) | SND_ASYNC (0x1) | SND_NODEFAULT (0x2) = 0x7
        fnPlaySound(reinterpret_cast<LPCSTR>(wavBuf), nullptr, 0x0007u);
    }

    int ConsumePromptNavStep(bool upTap, bool dnTap) {
        int step = 0;
        if (upTap) step = -1;
        else if (dnTap) step = +1;
        int dz = promptMouseDZ.exchange(0, std::memory_order_relaxed);
        if (dz != 0) {
            promptScrollAccum += dz;
            if (promptScrollAccum >= 60) {
                step = -1; // Scroll up = previous node
                promptScrollAccum = 0;
            } else if (promptScrollAccum <= -60) {
                step = +1; // Scroll down = next node
                promptScrollAccum = 0;
            }
        }
        return step;
    }

    // v11: GTA 6 UI Micro-Polish (Cash Notifications, Kill Flash, NPC Target Prompt, HUD Pulse)
    struct LiveRadioEntry {
        int32_t     gameIdx;
        std::string icon;
        std::string name;
        uint32_t    bgTop;
        uint32_t    bgBot;
    };
    std::vector<LiveRadioEntry> radioStationsCache;
    std::atomic<bool>           radioStationsReady{ false };
    struct SrwTryGuard {
        SRWLOCK& lock;
        bool     locked = false;
        explicit SrwTryGuard(SRWLOCK& l) : lock(l) { locked = (TryAcquireSRWLockExclusive(&lock) != 0); }
        ~SrwTryGuard() { if (locked) ReleaseSRWLockExclusive(&lock); }
    };
    using GetWepTypeFromModelIdxFn = int32_t (__cdecl*)(int32_t modelIdx);
    struct GroundPickupItem {
        int32_t    idx      = -1;
        GTA4::Vec3 pos      = { 0, 0, 0 };
        uint32_t   weaponId = 0;    // 1..46 for weapons, 0 for cash
        bool       isCash   = false;
    };
    uint8_t*                 pPickupsArray            = nullptr;
    GetWepTypeFromModelIdxFn fnGetWepTypeFromModelIdx = nullptr;
    const int32_t*           pMoneyModelIdx1          = nullptr;
    const int32_t*           pMoneyModelIdx2          = nullptr;
    std::atomic<int32_t>     approvedPickupIdx{ -1 };
    std::atomic<uint64_t>    approvedPickupExpireMs{ 0 };
    bool                     pickupEPrevDown = false;

    // GTA 6 Food Outlet Counter Menu state (Burger Shot, Cluckin' Bell, 69th St Diner, Superstar Cafe, etc.)
    struct FoodMenuItem {
        const char* name;
        int32_t     price;
        int32_t     healHp;     // HP to restore (out of 100 playable HP; 200 max in GTA IV)
        bool        permStam;   // Permanently increases max Stamina capacity & regen!
        bool        permFocus;  // Permanently increases max Focus capacity & regen!
    };
    int                   nearFoodOutletBrand = -1; // -1=none, 0=BurgerShot, 1=CluckinBell, 2=Diner/Cafe
    GTA4::Vec3            nearFoodOutletPos   = { 0, 0, 0 };
    uint64_t              foodTooltipActiveTick = 0;
    int                   foodTooltipBrand      = 0;
    int                   foodMenuIdx         = 0;
    bool                  foodUpPrevDown      = false;
    bool                  foodDnPrevDown      = false;
    bool                  foodEPrevDown       = false;
    int                   outletMealsServed   = 0;
    GTA4::Vec3            lastOutletPos       = { 0, 0, 0 };
    std::atomic<int32_t>  pendingFoodCost{ 0 };
    std::atomic<int32_t>  pendingFoodHeal{ 0 };
    std::atomic<bool>     nikoScreenAtomic{ false };
    uint32_t              nikoCamHandle       = 0;
    bool                  nikoCamActive       = false;

    bool IsFoodMenuOpen() const { return nearFoodOutletBrand >= 0; }

    // Live 2D radar waypoint blip screen pixel captured directly from hkDrawRadarBlipSprite's live D3D9 viewport!
    float                    capturedWpPxX    = 0.0f;
    float                    capturedWpPxY    = 0.0f;
    uint64_t                 lastWpBlipTick   = 0;
    uint64_t                 mapGpsCalcUntilMs = 0;

    void OnCaptureWaypointBlipScreenPx(float sx, float sy) {
        capturedWpPxX  = sx;
        capturedWpPxY  = sy;
        lastWpBlipTick = renderTick;
    }

    D3DCOLOR GetMinimapAccentColor() const {
        if (cfg.mapThemePreset == 0) return UI::RGBA(68, 242, 206, 255);  // Exact bright mint-aqua (#44F2CE) for GTA IV!
        if (cfg.mapThemePreset == 2) return UI::RGBA(246, 138, 192, 255); // Iconic Leonida Pink (#F68AC0) for GTA VI!
        return GetGtaTheme(cfg.mapThemePreset).accent;
    }

    D3DCOLOR GetMinimapNavPanelColor() const {
        if (cfg.mapThemePreset == 0) return UI::RGBA(37, 39, 43, 242);    // Exact sleek charcoal (#25272B) for GTA IV!
        if (cfg.mapThemePreset == 2) return UI::RGBA(32, 34, 54, 242);    // Deep Leonida Indigo (#202236) for GTA VI!
        return UI::WithAlpha(GetGtaTheme(cfg.mapThemePreset).panel, 0.94f);
    }

    void SetPickupSystemPtrs(uint8_t* arr, const void* fnWep, const int32_t* m1, const int32_t* m2) {
        pPickupsArray            = arr;
        fnGetWepTypeFromModelIdx = reinterpret_cast<GetWepTypeFromModelIdxFn>(fnWep);
        pMoneyModelIdx1          = m1;
        pMoneyModelIdx2          = m2;
    }

    void ApprovePickupIdx(int32_t idx) {
        approvedPickupExpireMs.store(GetTickCount64() + 400ULL, std::memory_order_release);
        approvedPickupIdx.store(idx, std::memory_order_release);
    }

    bool IsPickupApproved(int32_t idx) const {
        if (idx < 0) return false;
        if (approvedPickupIdx.load(std::memory_order_acquire) != idx) return false;
        return GetTickCount64() <= approvedPickupExpireMs.load(std::memory_order_acquire);
    }

    void ClearApprovedPickup() {
        approvedPickupIdx.store(-1, std::memory_order_release);
    }

    bool FindClosestGroundPickupSEH(const GTA4::Vec3& playerPos, GroundPickupItem& outBest) const {
        outBest = {};
        if (!pPickupsArray) return false;
        __try {
            float bestD = 3.6f;
            for (int32_t i = 0; i < 1500; ++i) {
                const uint8_t* pb = pPickupsArray + i * 0x50;
                uint8_t pType = pb[0x44];
                if (pType == 0) continue;
                void* pObj = *reinterpret_cast<void* const*>(pb + 0x04);
                if (!pObj) continue;

                float px = *reinterpret_cast<const float*>(pb + 0x18);
                float py = *reinterpret_cast<const float*>(pb + 0x1C);
                float pz = *reinterpret_cast<const float*>(pb + 0x20);
                float dz = std::fabs(pz - playerPos.z);
                if (dz > 2.2f) continue;
                float dx = px - playerPos.x;
                float dy = py - playerPos.y;
                float d  = std::sqrt(dx * dx + dy * dy);
                if (d >= bestD) continue;

                int16_t modelIdx = *reinterpret_cast<const int16_t*>(pb + 0x40);
                bool isCash = (pMoneyModelIdx1 && modelIdx == *pMoneyModelIdx1) ||
                              (pMoneyModelIdx2 && modelIdx == *pMoneyModelIdx2);
                int32_t wid = (!isCash && fnGetWepTypeFromModelIdx) ? fnGetWepTypeFromModelIdx(modelIdx) : -1;
                bool isWep  = (wid >= 1 && wid <= 46);
                if (!isCash && !isWep) continue;

                bestD            = d;
                outBest.idx      = i;
                outBest.pos      = { px, py, pz };
                outBest.weaponId = isWep ? static_cast<uint32_t>(wid) : 0u;
                outBest.isCash   = isCash;
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            outBest = {};
            return false;
        }
        return outBest.idx >= 0;
    }
    SRWLOCK                     feedLock = SRWLOCK_INIT;
    std::vector<CashDeltaPopup> cashDeltas;
    bool        pickupTrackInit    = false;
    float       pickupPollAccum    = 0.0f;
    bool        pickupOwned[48]{};
    uint32_t    pickupAmmo[48]{};
    bool        prevFuelOutStalled = false;
    const void* countedDeadPeds[64]{};
    int         countedDeadHead  = 0;
    float       killFlashTimer   = 0.0f;
    float       hudPulseTimer    = 0.0f;
    bool        hudPulseKeyDown  = false;
    bool        npcTargetActive  = false;
    bool        npcTargetIsCop   = false;
    float       npcPromptAlpha   = 0.0f;

    static float Clamp01(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }
    static float Lerp(float a, float b, float t) { return a + (b - a) * Clamp01(t); }

    static float NormalizeDeg(float d) {
        while (d < 0.0f) d += 360.0f;
        while (d >= 360.0f) d -= 360.0f;
        return d;
    }

    static float GtaHeadingToCompass(float gtaDeg) {
        return NormalizeDeg(360.0f - gtaDeg);
    }

    static float AngleDeltaDeg(float target, float current) {
        float d = NormalizeDeg(target - current);
        if (d > 180.0f) d -= 360.0f;
        return d;
    }

    static std::string FormatCash(int32_t amount) {
        bool neg = amount < 0;
        uint32_t v = neg ? static_cast<uint32_t>(-amount) : static_cast<uint32_t>(amount);
        std::string raw = std::to_string(v);
        std::string out;
        int cnt = 0;
        for (int i = static_cast<int>(raw.size()) - 1; i >= 0; --i) {
            if (cnt > 0 && cnt % 3 == 0) out.push_back(',');
            out.push_back(raw[i]);
            ++cnt;
        }
        for (size_t l = 0, r = out.size(); l + 1 < r; ++l, --r) {
            char tmp = out[l]; out[l] = out[r - 1]; out[r - 1] = tmp;
        }
        return (neg ? "-$" : "$") + out;
    }

    static std::string FormatDistance(float meters, bool useMph) {
        char buf[32]{};
        if (meters < 0.0f) meters = 0.0f;
        if (useMph) {
            float miles = meters * 0.000621371f;
            if (miles >= 0.2f) {
                std::snprintf(buf, sizeof(buf), "%.2f mi", miles);
            } else {
                int ft = static_cast<int>(std::round((meters * 3.28084f) / 10.0f) * 10.0f);
                if (ft < 10 && meters > 2.0f) ft = 10;
                std::snprintf(buf, sizeof(buf), "%d ft", ft);
            }
        } else {
            if (meters >= 1000.0f) {
                std::snprintf(buf, sizeof(buf), "%.2f km", meters / 1000.0f);
            } else {
                int m = static_cast<int>(std::round(meters / 5.0f) * 5.0f);
                if (m < 5 && meters > 1.5f) m = static_cast<int>(std::round(meters));
                std::snprintf(buf, sizeof(buf), "%d m", m);
            }
        }
        return buf;
    }

    static std::string TruncateWithEllipsis(const std::string& s, size_t maxChars) {
        if (s.size() <= maxChars || maxChars < 4) return s;
        return s.substr(0, maxChars - 2) + "..";
    }

    bool IsWheelOpen() const {
        return wheelActiveAtomic.load(std::memory_order_relaxed);
    }

    void FeedWheelMouseDelta(int dx, int dy, int dz) {
        wheelMouseDX.fetch_add(dx, std::memory_order_relaxed);
        wheelMouseDY.fetch_add(dy, std::memory_order_relaxed);
        wheelMouseDZ.fetch_add(dz, std::memory_order_relaxed);
    }

    // GTA 6-style Interactive 3D Liberty City World Map (M key)
    WorldMap::WorldMap3D             worldMap;
    std::atomic<bool>                mapActiveAtomic{ false };
    std::atomic<int>                 mapMouseDX{ 0 };
    std::atomic<int>                 mapMouseDY{ 0 };
    std::atomic<int>                 mapMouseDZ{ 0 };
    bool                             mapKeyDown       = false;
    bool                             mapSlowMoActive  = false;
    bool                             minimap3DEnabled = false;
    bool                             minimap3DKeyDown = false;
    bool                             prevInVehFor3D   = false;
    float                            carEntry3DTimer  = 0.0f;
    int                              currentIslandId  = -1; // 0=Algonquin, 1=Broker&Dukes, 2=Bohan, 3=Alderney
    int                              islandBannerId   = -1;
    float                            islandBannerTimer = 0.0f;
    float                            reticleAlpha     = 0.0f;
    float                            reticleBloom     = 0.0f;
    float                            reticleFireHold  = 0.0f;
    uint32_t                         reticlePrevClip  = 0;
    uint32_t                         reticlePrevWep   = 0;
    GTA4::Vec3                       reticlePrevPos   = { 0, 0, 0 };
    bool                             wasSniperScoped  = false;
    float                            sniperDescopeGrace = 0.0f;
    bool                             miniZoomKeyDown  = false;
    float                            miniZoomOutTimer = 0.0f;
    float                            miniZoomOutEase  = 0.0f;
    std::atomic<uint64_t>            escSwallowUntilMs{ 0 };
    std::atomic<bool>                mapRefreshRequested{ false };
    std::atomic_flag                 mapDataLock = ATOMIC_FLAG_INIT;
    std::atomic<uint64_t>            mapDataVersion{ 0 };
    uint64_t                         renderMapVersion = 0;
    uint32_t                         mapScriptTicks   = 0;
    std::vector<WorldMap::MapMarker> renderMapMarkers;
    std::vector<WorldMap::GpsPoint2D> renderMapGps;
    std::vector<CompassBlip>         worldMapCompassBlips;
    bool                             renderMapHasWp   = false;
    float                            renderMapWpX     = 0.0f;
    float                            renderMapWpY     = 0.0f;
    float                            wantedZoneCenterX = 0.0f;
    float                            wantedZoneCenterY = 0.0f;
    std::vector<WorldMap::PoliceBlip3D> renderMapCops;

    void BuildMapPoliceList() {
        renderMapCops.clear();
        if (state.wantedLevel == 0) return;
        if (!state.wantedEvading) {
            wantedZoneCenterX = state.pos.x;
            wantedZoneCenterY = state.pos.y;
        }
        renderMapCops.reserve(static_cast<size_t>(policeUnitCount));
        for (int i = 0; i < policeUnitCount; ++i) {
            renderMapCops.push_back({ policeUnits[i].pos.x, policeUnits[i].pos.y, policeUnits[i].pos.z, policeUnits[i].isAir, policeUnits[i].isOnFoot });
        }
    }

    float GetWantedSearchRadius() const {
        static const float kRadii[7] = { 0.0f, 165.0f, 235.0f, 305.0f, 385.0f, 465.0f, 545.0f };
        uint32_t w = state.wantedLevel > 6 ? 6 : state.wantedLevel;
        return kRadii[w];
    }

    void SnapshotWorldMapForRender() {
        // Zero-copy fast path: only copy vectors when the Script Thread actually produced a new snapshot!
        uint64_t curVer = mapDataVersion.load(std::memory_order_acquire);
        if (curVer != renderMapVersion) {
            // Non-blocking try-lock: if Script Thread is mid-swap, reuse previous frame's snapshot (ZERO deadlock risk!)
            if (!mapDataLock.test_and_set(std::memory_order_acquire)) {
                renderMapMarkers   = worldMapMarkers;
                renderMapGps       = worldMapGps;
                renderMapHasWp     = worldMapHasWp;
                renderMapWpX       = worldMapWpX;
                renderMapWpY       = worldMapWpY;
                state.compassBlips = worldMapCompassBlips;
                renderMapVersion   = curVer;
                mapDataLock.clear(std::memory_order_release);
            }
        }
        // While 3D World Map is open, read live CGpsSlot[2] directly in raw memory so newly selected routes appear instantly!
        if (worldMap.isOpen && pGpsSlots) {
            std::vector<GTA4::Vec3> nodes;
            std::vector<uint8_t> nodeInfo;
            bool hasRoute = ReadGpsSlotSEH(1, nodes, nodeInfo);
            if (!hasRoute) hasRoute = ReadGpsSlotSEH(0, nodes, nodeInfo);
            if (hasRoute && nodes.size() >= 2) {
                renderMapGps.clear();
                renderMapGps.reserve(nodes.size());
                for (const auto& pt : nodes) renderMapGps.push_back({ pt.x, pt.y });
            } else if (!renderMapHasWp) {
                renderMapGps.clear();
            }
        }
        for (auto& cb : state.compassBlips) {
            float dx = cb.worldX - state.pos.x;
            float dy = cb.worldY - state.pos.y;
            cb.bearingDeg = NormalizeDeg(std::atan2(dx, dy) * (180.0f / UI::kPi));
            cb.dist       = std::sqrt(dx * dx + dy * dy);
        }
    }
    int32_t                          customMapWpBlip  = 0;
    float                            customMapWpX     = 0.0f;
    float                            customMapWpY     = 0.0f;
    std::vector<WorldMap::MapMarker> worldMapMarkers;
    std::vector<WorldMap::GpsPoint2D> worldMapGps;
    bool                             worldMapHasWp    = false;
    float                            worldMapWpX      = 0.0f;
    float                            worldMapWpY      = 0.0f;

    bool Is3DMapOpen() const {
        return mapActiveAtomic.load(std::memory_order_relaxed);
    }

    static int DetectLibertyIsland(float x, float y, int curId) {
        // 4 main Liberty City islands with ~40m bridge hysteresis so crossings never flicker!
        if (x < -715.0f) return 3;                              // Alderney (West)
        if (x >= -675.0f && x <= 430.0f) return 0;              // Algonquin (Center)
        if (x > 470.0f && y > 775.0f) return 2;                 // Bohan (North-East)
        if (x > 470.0f && y <= 735.0f) return 1;                // Broker & Dukes (East)
        return curId; // mid-bridge transition zone: hold current island until fully across
    }

    void DrawIslandBanner(float S) {
        if (!cfg.showIslandLogos || islandBannerTimer <= 0.01f || islandBannerId < 0 || islandBannerId > 3) return;

        static const char* kIslandFiles[4] = {
            "algonquin.png", "broker_dukes.png", "bohan.png", "alderney.png"
        };
        const UI::CachedTexture* img = gfx.LoadImagePNG(cfg.islandsDir + "\\" + kIslandFiles[islandBannerId]);
        if (!img || !img->tex) return;

        constexpr float kTotal = 4.6f;
        float t = kTotal - islandBannerTimer; // 0 .. 4.6s
        float alpha = 1.0f;
        float scale = 1.0f;
        float yOff  = 0.0f;

        if (t < 0.45f) {
            float u = t / 0.45f;
            float e = 1.0f - (1.0f - u) * (1.0f - u) * (1.0f - u);
            alpha = e;
            scale = 1.08f - 0.08f * e;
            yOff  = (1.0f - e) * 14.0f * S;
        } else if (islandBannerTimer < 0.85f) {
            float u = islandBannerTimer / 0.85f;
            alpha = u * u;
            yOff  = -(1.0f - u) * 8.0f * S;
        }
        if (alpha <= 0.01f) return;

        float boxW = 470.0f * S * scale;
        float boxH = 126.0f * S * scale;
        float x0   = gfx.screenW * 0.5f - boxW * 0.5f;
        float y0   = 76.0f * S + yOff;

        gfx.DrawImageFit(img, x0, y0, boxW, boxH,
            UI::RGBA(255, 255, 255, static_cast<uint8_t>(255.0f * alpha)), UI::Align::Center, true);
    }

    // =========================================================================
    // DYNAMIC PER-WEAPON GTA 6 RETICLES (Reacts to Recoil, Movement & Range!)
    // =========================================================================
    void DrawCustomReticle(float S, float dt) {
        if (!cfg.showCustomReticle || wheelOpen || worldMap.isOpen || pauseMenuOpen) {
            reticleAlpha = 0.0f;
            return;
        }
        const uint32_t wid = state.weaponId;
        const bool isMelee = IsMeleeWeapon(wid) || wid == 0;
        const bool isShotgun = (wid == 10 || wid == 11 || wid == 22 || wid == 23 || wid == 28);
        const bool isSniperScoped = (wid == 16 || wid == 17 || wid == 32) && (state.camFovDeg > 5.0f && state.camFovDeg < 34.0f);

        bool rmbAim = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
        bool lmbFire = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;

        // Detect fired shot via clip decrement (exact per-bullet recoil impulse!)
        if (wid == reticlePrevWep && state.ammoClip < reticlePrevClip && !isMelee) {
            float kick = 5.5f;
            if (wid == 9 || wid == 27)       kick = 9.5f;  // Deagle / .44
            else if (isShotgun)              kick = 18.0f; // GTA 6 Shotgun brackets expand wide on blast!
            else if (wid == 12 || wid == 13 || wid == 29 || wid == 30) kick = 4.2f;  // SMGs
            else if (wid == 14 || wid == 15 || wid == 31) kick = 6.2f;  // AK/M4/MG
            else if (wid == 16 || wid == 17 || wid == 32) kick = 11.0f; // Snipers
            reticleBloom = std::min(isShotgun ? 28.0f : 24.0f, reticleBloom + kick);
            reticleFireHold = isShotgun ? 2.2f : 0.45f;
        }
        reticlePrevClip = state.ammoClip;
        reticlePrevWep  = wid;

        if (lmbFire && !isMelee) reticleFireHold = std::max(reticleFireHold, 0.25f);
        if (reticleFireHold > 0.0f) reticleFireHold = std::max(0.0f, reticleFireHold - dt);

        // Movement bloom (smoothly widens while walking/running, tightens when steady)
        float moveSpeed = std::hypot(state.pos.x - reticlePrevPos.x, state.pos.y - reticlePrevPos.y) / std::max(dt, 0.004f);
        reticlePrevPos = state.pos;
        float moveBloom = std::min(7.5f, std::max(0.0f, (moveSpeed - 0.8f) * 1.15f));
        if (state.inVehicle) moveBloom = std::min(6.0f, state.speedMs * 0.22f);

        // Smooth exponential recoil recovery (shotgun brackets slowly return over ~2-3s like GTA 6!)
        float decayRate = isShotgun ? 1.35f : 7.5f;
        reticleBloom = Lerp(reticleBloom, 0.0f, 1.0f - std::exp(-decayRate * dt));

        bool wantShow = !isMelee && !isSniperScoped && (rmbAim || reticleFireHold > 0.01f);
        reticleAlpha = Lerp(reticleAlpha, wantShow ? 1.0f : 0.0f, 1.0f - std::exp((wantShow ? -22.0f : -12.0f) * dt));
        if (reticleAlpha <= 0.02f) return;

        const float cx = gfx.screenW * 0.5f;
        // GTA IV drive-by aiming sits slightly above center (0.462 Y), on-foot aiming is exact 0.500 Y!
        const float cy = gfx.screenH * (state.inVehicle ? 0.462f : 0.500f);
        const float a  = reticleAlpha;
        const float spread = (reticleBloom + moveBloom) * S;

        // Subtle warm-red highlight on center dot if a living ped is right on our crosshair!
        bool onTarget = false;
        for (int i = 0; i < scannedPedCount; ++i) {
            float sx = 0, sy = 0, dep = 0;
            if (ProjectWorldToScreen(scannedPeds[i].pos, sx, sy, dep) && dep < 85.0f) {
                if (std::hypot(sx - cx, sy - cy) < 22.0f * S) { onTarget = true; break; }
            }
        }

        const D3DCOLOR shCol  = UI::RGBA(0, 0, 0, static_cast<uint8_t>(165 * a));
        const D3DCOLOR fgCol  = onTarget
            ? UI::RGBA(255, 112, 118, static_cast<uint8_t>(250 * a))
            : UI::RGBA(250, 252, 255, static_cast<uint8_t>(245 * a));
        const D3DCOLOR subCol = UI::RGBA(225, 232, 240, static_cast<uint8_t>(190 * a));

        auto drawTick = [&](float x0, float y0, float x1, float y1, float thick, D3DCOLOR col) {
            gfx.DrawLine(x0, y0, x1, y1, thick + 1.8f * S, shCol);
            gfx.DrawLine(x0, y0, x1, y1, thick, col);
        };

        // No center dot on any GTA 6 reticle!
        if (isShotgun) {
            // SHOTGUNS: GTA 6 curved (  ) parentheses brackets that expand outward on fire & slowly return!
            // DrawRingArc takes (startDeg, sweepDeg): 0=Right, 90=Bottom, 180=Left, 270=Top!
            float brkR = 16.5f * S + spread * 1.15f;
            gfx.DrawRingArc(cx, cy, brkR - 1.5f * S, brkR + 1.5f * S, -34.0f, 68.0f, shCol, 24);
            gfx.DrawRingArc(cx, cy, brkR - 1.5f * S, brkR + 1.5f * S, 146.0f, 68.0f, shCol, 24);
            gfx.DrawRingArc(cx, cy, brkR - 0.75f * S, brkR + 0.75f * S, -34.0f, 68.0f, fgCol, 24);
            gfx.DrawRingArc(cx, cy, brkR - 0.75f * S, brkR + 0.75f * S, 146.0f, 68.0f, fgCol, 24);
        } else if (wid == 12 || wid == 13) {
            // SMGs (Micro-UZI / MP5): Compact GTA 6 T-Reticle + Dynamic Curved Spray Brackets!
            float gap = 7.5f * S + spread * 0.85f;
            float len = 7.0f * S;
            float t   = 1.8f * S;
            drawTick(cx - gap - len, cy, cx - gap, cy, t, fgCol);
            drawTick(cx + gap, cy, cx + gap + len, cy, t, fgCol);
            drawTick(cx, cy + gap, cx, cy + gap + len * 0.9f, t, fgCol);
            // Subtle curved side spread arcs
            float arcR = gap + len + 4.5f * S;
            gfx.DrawRingArc(cx, cy, arcR - 1.0f * S, arcR + 0.6f * S, -32.0f, 32.0f, subCol, 14);
            gfx.DrawRingArc(cx, cy, arcR - 1.0f * S, arcR + 0.6f * S, 148.0f, 212.0f, subCol, 14);
        } else if (wid == 14 || wid == 15) {
            // ASSAULT RIFLES (AK-47 / M4): Tactical GTA 6 T-Reticle + Stadia Range Hash Marks!
            float gap = 8.0f * S + spread * 0.80f;
            float len = 12.5f * S;
            float t   = 1.7f * S;
            // Left, Right, Bottom T-arms
            drawTick(cx - gap - len, cy, cx - gap, cy, t, fgCol);
            drawTick(cx + gap, cy, cx + gap + len, cy, t, fgCol);
            drawTick(cx, cy + gap, cx, cy + gap + len + 2.5f * S, t, fgCol);
            // Fine tactical stadia range notches on bottom stem + mid-arm ticks!
            float st1 = cy + gap + 5.5f * S;
            float st2 = cy + gap + 10.5f * S;
            drawTick(cx - 3.6f * S, st1, cx + 3.6f * S, st1, 1.2f * S, subCol);
            drawTick(cx - 2.2f * S, st2, cx + 2.2f * S, st2, 1.2f * S, subCol);
            float midArm = gap + len * 0.52f;
            drawTick(cx - midArm, cy - 2.6f * S, cx - midArm, cy + 2.6f * S, 1.2f * S, subCol);
            drawTick(cx + midArm, cy - 2.6f * S, cx + midArm, cy + 2.6f * S, 1.2f * S, subCol);
        } else if (wid == 16 || wid == 17) {
            // SNIPERS (Unscoped Hip-Aim): Precision Ultra-Fine Mil-Dot T-Crosshair!
            float gap = 7.0f * S + spread * 0.65f;
            float len = 15.0f * S;
            float t   = 1.3f * S;
            drawTick(cx - gap - len, cy, cx - gap, cy, t, fgCol);
            drawTick(cx + gap, cy, cx + gap + len, cy, t, fgCol);
            drawTick(cx, cy + gap, cx, cy + gap + len, t, fgCol);
            drawTick(cx - gap - 7.5f * S, cy - 2.5f * S, cx - gap - 7.5f * S, cy + 2.5f * S, 1.1f * S, subCol);
            drawTick(cx + gap + 7.5f * S, cy - 2.5f * S, cx + gap + 7.5f * S, cy + 2.5f * S, 1.1f * S, subCol);
        } else if (wid == 4 || wid == 5 || wid == 18) {
            // RPG / THROWN (Grenade, Molotov): Ballistic Drop-Ladder Reticle!
            float gap = 9.0f * S + spread * 0.6f;
            float t   = 1.8f * S;
            drawTick(cx - gap - 7.0f * S, cy, cx - gap, cy, t, fgCol);
            drawTick(cx + gap, cy, cx + gap + 7.0f * S, cy, t, fgCol);
            drawTick(cx - 8.0f * S, cy + gap + 3.0f * S,  cx + 8.0f * S, cy + gap + 3.0f * S,  1.5f * S, fgCol);
            drawTick(cx - 5.5f * S, cy + gap + 9.0f * S,  cx + 5.5f * S, cy + gap + 9.0f * S,  1.4f * S, subCol);
            drawTick(cx - 3.2f * S, cy + gap + 15.0f * S, cx + 3.2f * S, cy + gap + 15.0f * S, 1.3f * S, subCol);
        } else if (wid == 9) {
            // DESERT EAGLE / COMBAT PISTOL: Heavy GTA 6 T-Reticle + Precision Micro-Ticks!
            float gap = 8.5f * S + spread * 0.90f;
            float len = 10.5f * S;
            float t   = 2.1f * S;
            drawTick(cx - gap - len, cy, cx - gap, cy, t, fgCol);
            drawTick(cx + gap, cy, cx + gap + len, cy, t, fgCol);
            drawTick(cx, cy + gap, cx, cy + gap + len, t, fgCol);
            drawTick(cx - gap - len * 0.5f, cy - 2.8f * S, cx - gap - len * 0.5f, cy + 2.8f * S, 1.3f * S, subCol);
            drawTick(cx + gap + len * 0.5f, cy - 2.8f * S, cx + gap + len * 0.5f, cy + 2.8f * S, 1.3f * S, subCol);
        } else {
            // STANDARD PISTOL (Glock 17) & DEFAULT: Iconic Clean GTA 6 T-Reticle!
            float gap = 7.5f * S + spread * 0.85f;
            float len = 8.5f * S;
            float t   = 1.8f * S;
            drawTick(cx - gap - len, cy, cx - gap, cy, t, fgCol);
            drawTick(cx + gap, cy, cx + gap + len, cy, t, fgCol);
            drawTick(cx, cy + gap, cx, cy + gap + len, t, fgCol);
        }
    }

    bool Is3DMinimapActive() const {
        return cfg.enable3DMinimap && (minimap3DEnabled || carEntry3DTimer > 0.0f) && worldMap.dataLoaded;
    }

    bool ShouldSwallowEsc() const {
        return mapActiveAtomic.load(std::memory_order_relaxed) ||
               (GetTickCount64() < escSwallowUntilMs.load(std::memory_order_relaxed));
    }

    void FeedMapMouseDelta(int dx, int dy, int dz) {
        mapMouseDX.fetch_add(dx, std::memory_order_relaxed);
        mapMouseDY.fetch_add(dy, std::memory_order_relaxed);
        mapMouseDZ.fetch_add(dz, std::memory_order_relaxed);
    }

    static std::string DescribeWorldMapSpriteName(int sp, WorldMap::MarkerKind& outKind, char& outLetter) {
        outLetter = 0;
        switch (sp) {
            case 29: outKind = WorldMap::MarkerKind::Safehouse; return "SAFEHOUSE";
            case 59: outKind = WorldMap::MarkerKind::GunShop;   return "GUN SHOP";
            case 75: outKind = WorldMap::MarkerKind::PayNSpray; return "PAY 'N' SPRAY";
            case 50: outKind = WorldMap::MarkerKind::Clothing;  return "CLOTHING SHOP";
            case 65: outKind = WorldMap::MarkerKind::Race;      return "STREET RACE";
            case 24: outKind = WorldMap::MarkerKind::Internet;  return "TW@ INTERNET CAFE";
            case 91: outKind = WorldMap::MarkerKind::CarWash;   return "CAR WASH";
            case 21: outKind = WorldMap::MarkerKind::Food;      return "BURGER SHOT";
            case 57: outKind = WorldMap::MarkerKind::Food;      return "RESTAURANT";
            case 47: outKind = WorldMap::MarkerKind::Bar;       return "BAR & PUB";
            case 51: outKind = WorldMap::MarkerKind::Club;      return "NIGHTCLUB";
            case 66: outKind = WorldMap::MarkerKind::Club;      return "STRIP CLUB";
            case 70: outKind = WorldMap::MarkerKind::Club;      return "COMEDY CLUB";
            case 71: outKind = WorldMap::MarkerKind::Club;      return "CABARET CLUB";
            case 46: outKind = WorldMap::MarkerKind::Activity;  outLetter = '8'; return "POOL HALL";
            case 49: outKind = WorldMap::MarkerKind::Activity;  outLetter = 'B'; return "BOWLING ALLEY";
            case 52: outKind = WorldMap::MarkerKind::Activity;  outLetter = 'D'; return "DARTS";
            case 56: outKind = WorldMap::MarkerKind::Transit;   outLetter = 'H'; return "HELI TOURS";
            case 48: outKind = WorldMap::MarkerKind::Transit;   outLetter = 'B'; return "BOAT TOUR";
            case 58: case 83: case 84: case 85: case 86: case 87: case 88: case 89: case 90:
                     outKind = WorldMap::MarkerKind::Transit;   outLetter = 'S'; return "SUBWAY STATION";
            case 60: outKind = WorldMap::MarkerKind::Service;   outLetter = 'P'; return "POLICE STATION";
            case 61: outKind = WorldMap::MarkerKind::Service;   outLetter = 'F'; return "FIRE STATION";
            case 62: outKind = WorldMap::MarkerKind::Service;   outLetter = '+'; return "HOSPITAL";
            case 0: case 1: case 2:
            case 3: case 4: case 5: outKind = WorldMap::MarkerKind::Mission; outLetter = '!'; return "ACTIVE OBJECTIVE";
            case 23: outKind = WorldMap::MarkerKind::Mission; outLetter = 'V'; return "VLAD GLEBOV";
            case 25: outKind = WorldMap::MarkerKind::Mission; outLetter = 'M'; return "MANNY ESCUELA";
            case 26: outKind = WorldMap::MarkerKind::Mission; outLetter = 'J'; return "LITTLE JACOB";
            case 27: outKind = WorldMap::MarkerKind::Mission; outLetter = 'R'; return "ROMAN BELLIC";
            case 28: outKind = WorldMap::MarkerKind::Mission; outLetter = 'F'; return "FAUSTIN";
            case 31: outKind = WorldMap::MarkerKind::Mission; outLetter = 'B'; return "BRUCIE KIBBUTZ";
            case 32: outKind = WorldMap::MarkerKind::Mission; outLetter = 'B'; return "BERNIE CRANE";
            case 33: outKind = WorldMap::MarkerKind::Mission; outLetter = 'U'; return "U.L. PAPER";
            case 34: outKind = WorldMap::MarkerKind::Mission; outLetter = 'D'; return "DWAYNE FORGE";
            case 35: outKind = WorldMap::MarkerKind::Mission; outLetter = 'E'; return "ELIZABETA TORRES";
            case 36: outKind = WorldMap::MarkerKind::Mission; outLetter = 'G'; return "GERRY McREARY";
            case 37: outKind = WorldMap::MarkerKind::Mission; outLetter = 'J'; return "JIMMY PEGORINO";
            case 38: outKind = WorldMap::MarkerKind::Mission; outLetter = 'D'; return "DERRICK McREARY";
            case 39: outKind = WorldMap::MarkerKind::Mission; outLetter = 'F'; return "FRANCIS McREARY";
            case 40: outKind = WorldMap::MarkerKind::Mission; outLetter = 'G'; return "GRAVELLI";
            case 41: outKind = WorldMap::MarkerKind::Mission; outLetter = 'K'; return "KATE McREARY";
            case 42: outKind = WorldMap::MarkerKind::Mission; outLetter = 'P'; return "PACKIE McREARY";
            case 43: outKind = WorldMap::MarkerKind::Mission; outLetter = 'P'; return "PHIL BELL";
            case 44: outKind = WorldMap::MarkerKind::Mission; outLetter = 'X'; return "PLAYBOY X";
            case 45: outKind = WorldMap::MarkerKind::Mission; outLetter = 'R'; return "RAY BOCCINO";
            case 78: outKind = WorldMap::MarkerKind::Mission; outLetter = '$'; return "SIDE JOB";
            default: outKind = WorldMap::MarkerKind::Mission; outLetter = 'M'; return "MISSION";
        }
    }

    void PopulateWorldMapMarkerCard(int sp, WorldMap::MapMarker& m) const {
        switch (sp) {
            case 29:
                m.subtitle = "Safe House";
                m.description = "Rest to save your progress, change outfits at the wardrobe, and park vehicles outside.";
                m.detailLabel = "SERVICES"; m.detailValue = "SAVE & WARDROBE"; m.detailIsCash = false;
                break;
            case 59:
                m.subtitle = "Underground Weapons Dealer";
                m.description = "Stock up on firearms, ammunition, grenades, and heavy body armor off the grid.";
                m.detailLabel = "INVENTORY"; m.detailValue = "ARMS & ARMOR"; m.detailIsCash = false;
                break;
            case 75:
                m.subtitle = "Body Shop & Respray";
                m.description = "Repair vehicle damage and respray your car to lose pursuing LCPD units.";
                m.detailLabel = "RESPRAY COST"; m.detailValue = "$100"; m.detailIsCash = true;
                break;
            case 50:
                m.subtitle = "Apparel & Outfits";
                m.description = "Browse jackets, suits, trousers, and footwear to refresh Niko's look.";
                m.detailLabel = "STORE STATUS"; m.detailValue = "OPEN"; m.detailIsCash = false;
                break;
            case 65:
                m.subtitle = "Illegal Street Circuit";
                m.description = "Compete against Liberty City street racers in high-speed checkpoint runs.";
                m.detailLabel = "PRIZE PURSE"; m.detailValue = "$500"; m.detailIsCash = true;
                break;
            case 24:
                m.subtitle = "Internet & Email Terminal";
                m.description = "Log onto a TW@ computer terminal to check emails, browse Liberty City sites, and arrange dates.";
                m.detailLabel = "ACCESS FEE"; m.detailValue = "$1"; m.detailIsCash = true;
                break;
            case 91:
                m.subtitle = "Automated Auto Wash";
                m.description = "Drive through the spinning brushes to wash away dirt, mud, and grime from your vehicle.";
                m.detailLabel = "WASH COST"; m.detailValue = "$5"; m.detailIsCash = true;
                break;
            case 21:
                m.subtitle = "Fast Food Restaurant";
                m.description = "Grab a quick Bleeder burger and drink to restore Niko's health on the go.";
                m.detailLabel = "SERVICES"; m.detailValue = "FOOD & HEALTH"; m.detailIsCash = false;
                break;
            case 57:
                m.subtitle = "Diner & Eatery";
                m.description = "Stop in for a hot meal to replenish your health or meet up with friends.";
                m.detailLabel = "SERVICES"; m.detailValue = "FOOD & HEALTH"; m.detailIsCash = false;
                break;
            case 47:
                m.subtitle = "Drinks & Nightlife";
                m.description = "Grab drinks with friends around Liberty City—just watch your driving afterward.";
                m.detailLabel = "ACTIVITY"; m.detailValue = "DRINKING"; m.detailIsCash = false;
                break;
            case 51:
                m.subtitle = "Liberty City Nightlife";
                m.description = "Step inside for music, drinks, and late-night entertainment.";
                m.detailLabel = "VENUE"; m.detailValue = "NIGHTCLUB"; m.detailIsCash = false;
                break;
            case 66:
                m.subtitle = "Adult Entertainment";
                m.description = "Visit the club for private dances, drinks, and friend hangouts.";
                m.detailLabel = "VENUE"; m.detailValue = "STRIP CLUB"; m.detailIsCash = false;
                break;
            case 70:
                m.subtitle = "Split Sides Comedy Club";
                m.description = "Catch live stand-up comedy sets by Ricky Gervais, Katt Williams, and Frankie Boyle.";
                m.detailLabel = "VENUE"; m.detailValue = "LIVE COMEDY"; m.detailIsCash = false;
                break;
            case 71:
                m.subtitle = "Perestroika Cabaret";
                m.description = "Watch live Russian cabaret, variety acts, and stage performances.";
                m.detailLabel = "VENUE"; m.detailValue = "CABARET SHOW"; m.detailIsCash = false;
                break;
            case 46:
                m.subtitle = "Billiards & 8-Ball";
                m.description = "Challenge friends or local hustlers to a game of 8-ball pool.";
                m.detailLabel = "ACTIVITY"; m.detailValue = "8-BALL POOL"; m.detailIsCash = false;
                break;
            case 49:
                m.subtitle = "Memory Lanes Bowling";
                m.description = "Hit the lanes solo or with friends for a full 10-frame bowling match.";
                m.detailLabel = "ACTIVITY"; m.detailValue = "BOWLING"; m.detailIsCash = false;
                break;
            case 52:
                m.subtitle = "Pub Darts Match";
                m.description = "Test your aim in a classic 301 darts game against friends or locals.";
                m.detailLabel = "ACTIVITY"; m.detailValue = "DARTS"; m.detailIsCash = false;
                break;
            case 56:
                m.subtitle = "Higgins Helitours";
                m.description = "Take a scenic helicopter sightseeing flight over Algonquin and Liberty City.";
                m.detailLabel = "TOUR FARE"; m.detailValue = "$150"; m.detailIsCash = true;
                break;
            case 48:
                m.subtitle = "Harbor & Waterfront";
                m.description = "Head to the Liberty City docks for waterfront excursions and harbor views.";
                m.detailLabel = "TRANSIT"; m.detailValue = "WATERFRONT"; m.detailIsCash = false;
                break;
            case 58: case 83: case 84: case 85: case 86: case 87: case 88: case 89: case 90:
                m.subtitle = "Liberty City Transit";
                m.description = "Board the elevated or underground LTA train network to cross the city fast.";
                m.detailLabel = "TRANSIT"; m.detailValue = "SUBWAY LINE"; m.detailIsCash = false;
                break;
            case 60:
                m.subtitle = "LCPD Precinct";
                m.description = "Local Liberty City Police Department station house.";
                m.detailLabel = "SERVICE"; m.detailValue = "LCPD"; m.detailIsCash = false;
                break;
            case 61:
                m.subtitle = "FDLC Station";
                m.description = "Fire Department of Liberty City engine house.";
                m.detailLabel = "SERVICE"; m.detailValue = "FDLC"; m.detailIsCash = false;
                break;
            case 62:
                m.subtitle = "Medical Center";
                m.description = "Emergency care facility where Niko is treated after being wasted.";
                m.detailLabel = "SERVICE"; m.detailValue = "MEDICAL"; m.detailIsCash = false;
                break;
            case 0: case 1: case 2:
            case 3: case 4: case 5: {
                m.subtitle = "Active Mission Objective";
                m.description = "Head to the marked objective to advance your current mission.";
                m.detailLabel = "STATUS"; m.detailValue = "IN PROGRESS"; m.detailIsCash = false;
                if (!liveMissionTitle.empty()) {
                    m.label = liveMissionTitle;
                    const auto& db = GetMissionDatabase();
                    auto it = db.find(NormalizeMissionKey(liveMissionTitle));
                    if (it != db.end()) {
                        m.subtitle = std::string("Mission ") + std::to_string(it->second.number) + "  -  " + it->second.giver;
                        m.detailLabel = "MISSION REWARD";
                        m.detailValue = it->second.reward;
                        m.detailIsCash = (std::string(it->second.reward).find('$') != std::string::npos);
                    }
                }
                break;
            }
            case 23:
                m.subtitle = "Story Mission  -  Broker";
                m.description = "Collect debts and run dirty errands for local Russian loan shark Vlad Glebov.";
                m.detailLabel = "MISSION PAYOUT"; m.detailValue = "$50 - $200"; m.detailIsCash = true;
                break;
            case 25:
                m.subtitle = "Story Mission  -  Bohan";
                m.description = "Clear South Bohan streets for ex-gangster turned documentary host Manny Escuela.";
                m.detailLabel = "MISSION PAYOUT"; m.detailValue = "$1,000 - $1,500"; m.detailIsCash = true;
                break;
            case 26:
                m.subtitle = "Story Mission  -  Broker";
                m.description = "Back up Jamaican arms dealer Little Jacob on street deals and rival ambushes.";
                m.detailLabel = "MISSION PAYOUT"; m.detailValue = "$200 - $250"; m.detailIsCash = true;
                break;
            case 27:
                m.subtitle = "Story Mission  -  Bellic Enterprises";
                m.description = "Help your cousin Roman keep his cab depot afloat and handle his growing debts.";
                m.detailLabel = "MISSION PAYOUT"; m.detailValue = "$30 - $150"; m.detailIsCash = true;
                break;
            case 28:
                m.subtitle = "Story Mission  -  Hove Beach";
                m.description = "Carry out ruthless mob hits for volatile Russian syndicate boss Mikhail Faustin.";
                m.detailLabel = "MISSION PAYOUT"; m.detailValue = "$200 - $700"; m.detailIsCash = true;
                break;
            case 31:
                m.subtitle = "Story Mission  -  BOABO";
                m.description = "Take on high-octane hits, exotic car boosts, and street races for Brucie Kibbutz.";
                m.detailLabel = "MISSION PAYOUT"; m.detailValue = "$3,500 - $6,750"; m.detailIsCash = true;
                break;
            case 32:
                m.subtitle = "Story Mission  -  Algonquin";
                m.description = "Protect your old army friend Bernie Crane from blackmailers and Dimitri's thugs.";
                m.detailLabel = "MISSION PAYOUT"; m.detailValue = "$6,000 - $6,500"; m.detailIsCash = true;
                break;
            case 33:
                m.subtitle = "Story Mission  -  Triangle";
                m.description = "Run covert off-the-books intelligence operations for a shadowy government contact.";
                m.detailLabel = "MISSION PAYOUT"; m.detailValue = "$6,500 - $7,500"; m.detailIsCash = true;
                break;
            case 34:
                m.subtitle = "Story Mission  -  Northwood";
                m.description = "Help freshly paroled kingpin Dwayne Forge reclaim his strip club and old turf.";
                m.detailLabel = "MISSION PAYOUT"; m.detailValue = "$6,000 - $6,250"; m.detailIsCash = true;
                break;
            case 35:
                m.subtitle = "Story Mission  -  South Bohan";
                m.description = "Guard high-stakes drug deals and recover stolen product for Elizabeta Torres.";
                m.detailLabel = "MISSION PAYOUT"; m.detailValue = "$1,500 - $3,000"; m.detailIsCash = true;
                break;
            case 36:
                m.subtitle = "Story Mission  -  Dukes";
                m.description = "Pull off mob sabotage and kidnapping jobs for Irish crime boss Gerry McReary.";
                m.detailLabel = "MISSION PAYOUT"; m.detailValue = "$9,000 - $9,500"; m.detailIsCash = true;
                break;
            case 37:
                m.subtitle = "Story Mission  -  Alderney";
                m.description = "Work as hired muscle for ambitious Alderney Don Jimmy Pegorino's crime family.";
                m.detailLabel = "MISSION PAYOUT"; m.detailValue = "$9,000 - $13,000"; m.detailIsCash = true;
                break;
            case 38:
                m.subtitle = "Story Mission  -  Acter";
                m.description = "Escort shipments and eliminate former associates for paranoid veteran Derrick McReary.";
                m.detailLabel = "MISSION PAYOUT"; m.detailValue = "$6,500 - $7,500"; m.detailIsCash = true;
                break;
            case 39:
                m.subtitle = "Story Mission  -  Algonquin";
                m.description = "Quietly erase blackmailers and political threats for corrupt Deputy Commissioner McReary.";
                m.detailLabel = "MISSION PAYOUT"; m.detailValue = "$1,000 - $5,000"; m.detailIsCash = true;
                break;
            case 40:
                m.subtitle = "Story Mission  -  Schottler";
                m.description = "Execute high-level Commission hits for hospitalized Gambetti Don Jon Gravelli.";
                m.detailLabel = "MISSION PAYOUT"; m.detailValue = "$12,000 - $15,000"; m.detailIsCash = true;
                break;
            case 41:
                m.subtitle = "Friend Activity  -  Dukes";
                m.description = "Spend time with Packie's sister Kate McReary around Liberty City.";
                m.detailLabel = "RELATIONSHIP"; m.detailValue = "HANGOUT"; m.detailIsCash = false;
                break;
            case 42:
                m.subtitle = "Story Mission  -  Dukes";
                m.description = "Team up with Packie McReary for daring armed robberies, including the Bank of Liberty heist.";
                m.detailLabel = "MISSION PAYOUT"; m.detailValue = "$7,500 - $250,000"; m.detailIsCash = true;
                break;
            case 43:
                m.subtitle = "Story Mission  -  Alderney";
                m.description = "Intercept rival Triad shipments and run clean mob business for Pegorino captain Phil Bell.";
                m.detailLabel = "MISSION PAYOUT"; m.detailValue = "$7,500 - $12,000"; m.detailIsCash = true;
                break;
            case 44:
                m.subtitle = "Story Mission  -  Northwood";
                m.description = "Take lucrative contract hits and turf jobs for flashy Northwood hustler Playboy X.";
                m.detailLabel = "MISSION PAYOUT"; m.detailValue = "$6,500 - $6,750"; m.detailIsCash = true;
                break;
            case 45:
                m.subtitle = "Story Mission  -  Little Italy";
                m.description = "Track missing diamonds and settle scores for Pegorino capo Ray Boccino.";
                m.detailLabel = "MISSION PAYOUT"; m.detailValue = "$8,500 - $11,000"; m.detailIsCash = true;
                break;
            case 78:
                m.subtitle = "Side Contract";
                m.description = "Complete an optional contract job around Liberty City for extra cash.";
                m.detailLabel = "EST. PAYOUT"; m.detailValue = "$2,000 - $5,000"; m.detailIsCash = true;
                break;
            default:
                m.subtitle = "Liberty City Contact";
                m.description = "Travel to this marker to start an available mission or activity.";
                m.detailLabel = "TYPE"; m.detailValue = "MISSION"; m.detailIsCash = false;
                break;
        }
    }

    void RefreshWorldMapDataSEH() {
        __try { RefreshWorldMapDataUnsafe(); } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }

    void RefreshWorldMapDataUnsafe() {
        std::vector<WorldMap::MapMarker> tmpMarkers;
        std::vector<WorldMap::GpsPoint2D> tmpGps;
        std::vector<CompassBlip> tmpCompass;
        bool tmpHasWp = false;
        float tmpWpX = 0.0f, tmpWpY = 0.0f;

        // 1) Scan all live GTA IV blips across the entire Liberty City map (SAFELY on Real Script Thread ONLY!)
        if (natives.getFirstBlipInfoId && natives.getBlipCoords) {
            // Pre-query active waypoint (sprite 8) first so we know which POI/mission icon is tracked!
            {
                int32_t wpBlip = natives.Invoke<int32_t>(natives.getFirstBlipInfoId, 8);
                if (wpBlip != 0 && (!natives.doesBlipExist || natives.Invoke<uint32_t>(natives.doesBlipExist, wpBlip) != 0)) {
                    GTA4::Vec3 bp{ 0, 0, 0 };
                    natives.InvokeVoid(natives.getBlipCoords, wpBlip, &bp);
                    if (std::fabs(bp.x) > 0.1f || std::fabs(bp.y) > 0.1f) {
                        tmpHasWp = true; tmpWpX = bp.x; tmpWpY = bp.y;
                    }
                }
            }

            static const int kMapSprites[] = {
                0, 1, 2, 3, 4, 5, 8,
                23, 25, 26, 27, 28, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45,
                53, 55, 65, 69, 74, 76, 78, 80, 92,
                29, 59, 75, 50,
                21, 24, 46, 47, 48, 49, 51, 52, 56, 57, 66, 70, 71, 91,
                95, 96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 118, 119
            };
            for (int sp : kMapSprites) {
                const char* tag = "";
                D3DCOLOR bg = UI::RGBA(245, 248, 255, 255), fg = 0;
                bool isMission = false;
                if (!DescribeCompassSprite(sp, tag, bg, fg, isMission)) continue;

                int32_t blip = natives.Invoke<int32_t>(natives.getFirstBlipInfoId, sp);
                int guard = 0;
                while (blip != 0 && guard++ < 24) {
                    bool isOwnCustomBlip = (blip == personalVehBlip);
                    if (!isOwnCustomBlip && gasBlipsCreated) {
                        for (int g = 0; g < 12; ++g) {
                            if (gasStationBlips[g] != 0 && blip == gasStationBlips[g]) { isOwnCustomBlip = true; break; }
                        }
                    }
                    if (!isOwnCustomBlip && (!natives.doesBlipExist || natives.Invoke<uint32_t>(natives.doesBlipExist, blip) != 0)) {
                        GTA4::Vec3 bp{ 0, 0, 0 };
                        natives.InvokeVoid(natives.getBlipCoords, blip, &bp);
                        if (std::fabs(bp.x) > 0.1f || std::fabs(bp.y) > 0.1f) {
                            bool skipPoliceBlip = false;
                            if (sp <= 2 && state.wantedLevel > 0) {
                                // Filter out ALL police car & cop-on-foot radar blips (which also use sprite 0!)
                                if (natives.IsNearAnyPoliceEntitySEH(bp.x, bp.y, 18.0f,
                                        policeGroundHashes, 12, policeAirHashes, 3, copPedHashes, 10)) {
                                    skipPoliceBlip = true;
                                } else if (natives.getBlipColour) {
                                    int32_t bCol = 0;
                                    natives.InvokeVoid(natives.getBlipColour, blip, &bCol);
                                    if (bCol == 1 || bCol == 3) skipPoliceBlip = true; // Red / Blue cop blip
                                }
                            }
                            if (!skipPoliceBlip) {
                                float dx = bp.x - state.pos.x;
                                float dy = bp.y - state.pos.y;
                                float dist = std::sqrt(dx * dx + dy * dy);
                                bool nearWp = tmpHasWp && (sp != 8) && ((bp.x - tmpWpX) * (bp.x - tmpWpX) + (bp.y - tmpWpY) * (bp.y - tmpWpY) < 42.0f * 42.0f);
                                bool isObj  = (sp >= 0 && sp <= 5);
                                if (sp == 8) {
                                    tmpHasWp = true;
                                    tmpWpX = bp.x;
                                    tmpWpY = bp.y;
                                } else {
                                    WorldMap::MapMarker m{};
                                    m.x = bp.x; m.y = bp.y; m.z = bp.z;
                                    m.color = bg;
                                    m.label = DescribeWorldMapSpriteName(sp, m.kind, m.letter);
                                    PopulateWorldMapMarkerCard(sp, m);
                                    tmpMarkers.push_back(m);
                                }
                                bool isAmbientPoi = (sp == 21 || sp == 24 || sp == 46 || sp == 47 || sp == 48 || sp == 49 ||
                                                     sp == 51 || sp == 52 || sp == 56 || sp == 57 || sp == 66 || sp == 70 ||
                                                     sp == 71 || sp == 91);
                                float compassRange = isAmbientPoi ? 180.0f : 450.0f;
                                if (isMission || nearWp || dist < compassRange) {
                                    CompassBlip cb{};
                                    cb.bearingDeg = NormalizeDeg(std::atan2(dx, dy) * (180.0f / UI::kPi));
                                    cb.dist       = dist;
                                    cb.worldX     = bp.x;
                                    cb.worldY     = bp.y;
                                    cb.sprite     = sp;
                                    cb.tag        = tag;
                                    cb.bgCol      = bg;
                                    cb.fgCol      = fg;
                                    cb.isMission  = isMission || nearWp;
                                    cb.isTracked  = nearWp || isObj || (sp == 8);
                                    tmpCompass.push_back(cb);
                                }
                            }
                        }
                    }
                    if (!natives.getNextBlipInfoId) break;
                    int32_t nextBlip = natives.Invoke<int32_t>(natives.getNextBlipInfoId, sp);
                    if (nextBlip == blip) break;
                    blip = nextBlip;
                }
            }
        }

        // 2) Add ALL 12 exact Liberty City Gas Stations (plus nearest / tracked one to compass!)
        if (cfg.enableFuelSystem) {
            int stCount = 0;
            const GasStationInfo* stations = GetGasStations(stCount);
            float bestD2 = 420.0f * 420.0f;
            int bestIdx = -1, trackedSt = -1;
            for (int i = 0; i < stCount; ++i) {
                WorldMap::MapMarker m{};
                m.x = stations[i].x; m.y = stations[i].y; m.z = stations[i].z;
                m.kind  = WorldMap::MarkerKind::GasStation;
                m.color = UI::RGBA(246, 184, 58, 255);
                m.label = stations[i].name ? stations[i].name : "GAS STATION";
                m.subtitle = "Fuel & Service Station";
                m.description = "Pull up to the pumps and hold E to refuel your vehicle and perform light repairs.";
                m.detailLabel = "SERVICE"; m.detailValue = "REFUEL & REPAIR"; m.detailIsCash = false;
                tmpMarkers.push_back(m);

                if (tmpHasWp && ((stations[i].x - tmpWpX) * (stations[i].x - tmpWpX) + (stations[i].y - tmpWpY) * (stations[i].y - tmpWpY) < 42.0f * 42.0f)) {
                    trackedSt = i;
                }
                if (state.inVehicle) {
                    float dx = stations[i].x - state.pos.x;
                    float dy = stations[i].y - state.pos.y;
                    float d2 = dx * dx + dy * dy;
                    if (d2 < bestD2) { bestD2 = d2; bestIdx = i; }
                }
            }
            int showIdx = (trackedSt >= 0) ? trackedSt : bestIdx;
            if (showIdx >= 0) {
                float dx = stations[showIdx].x - state.pos.x;
                float dy = stations[showIdx].y - state.pos.y;
                CompassBlip cb{};
                cb.bearingDeg = NormalizeDeg(std::atan2(dx, dy) * (180.0f / UI::kPi));
                cb.dist       = std::sqrt(dx * dx + dy * dy);
                cb.worldX     = stations[showIdx].x;
                cb.worldY     = stations[showIdx].y;
                cb.sprite     = 999;
                cb.tag        = "";
                cb.bgCol      = (animFuel < 0.28f || showIdx == trackedSt) ? UI::RGBA(250, 195, 65, 245) : UI::RGBA(54, 224, 168, 235);
                cb.fgCol      = UI::RGBA(14, 18, 24, 255);
                cb.isMission  = (showIdx == trackedSt);
                cb.isTracked  = (showIdx == trackedSt);
                tmpCompass.push_back(cb);
            }
        }

        // 3) Add Niko's Personal Car
        if (cfg.enablePersonalCar && personalVehPosValid) {
            WorldMap::MapMarker m{};
            m.x = personalVehPos.x; m.y = personalVehPos.y; m.z = personalVehPos.z;
            m.kind  = WorldMap::MarkerKind::PersonalCar;
            m.color = UI::RGBA(72, 222, 244, 255);
            m.label = "NIKO'S " + (personalVehName.empty() ? std::string("CAR") : personalVehName);
            m.subtitle = "Personal Vehicle";
            m.description = "Your saved personal vehicle — track it here or call it to your location from the Items wheel.";
            m.detailLabel = "DELIVERY"; m.detailValue = "TAB -> ITEMS"; m.detailIsCash = false;
            tmpMarkers.push_back(m);

            float dx = personalVehPos.x - state.pos.x;
            float dy = personalVehPos.y - state.pos.y;
            float dist = std::sqrt(dx * dx + dy * dy);
            if (dist > 4.0f) {
                bool nearWp = tmpHasWp && ((personalVehPos.x - tmpWpX) * (personalVehPos.x - tmpWpX) + (personalVehPos.y - tmpWpY) * (personalVehPos.y - tmpWpY) < 42.0f * 42.0f);
                CompassBlip cb{};
                cb.bearingDeg = NormalizeDeg(std::atan2(dx, dy) * (180.0f / UI::kPi));
                cb.dist       = dist;
                cb.worldX     = personalVehPos.x;
                cb.worldY     = personalVehPos.y;
                cb.sprite     = 998;
                cb.tag        = "";
                cb.bgCol      = UI::RGBA(76, 212, 255, 245);
                cb.fgCol      = UI::RGBA(14, 18, 24, 255);
                cb.isMission  = true;
                cb.isTracked  = nearWp;
                tmpCompass.push_back(cb);
            }
        }

        // Deduplicate: if a real map POI/mission icon is tracked by the waypoint, hide the redundant sp==8 pin on compass!
        if (tmpHasWp) {
            bool anyNonWpTracked = false;
            for (const auto& cb : tmpCompass) {
                if (cb.sprite != 8 && cb.isTracked &&
                    ((cb.worldX - tmpWpX) * (cb.worldX - tmpWpX) + (cb.worldY - tmpWpY) * (cb.worldY - tmpWpY) < 42.0f * 42.0f)) {
                    anyNonWpTracked = true; break;
                }
            }
            if (anyNonWpTracked) {
                tmpCompass.erase(
                    std::remove_if(tmpCompass.begin(), tmpCompass.end(),
                        [](const CompassBlip& cb) { return cb.sprite == 8; }),
                    tmpCompass.end());
            }
        }

        // 4) Read live GTA IV GPS route polyline (slot 1 = Waypoint, slot 0 = Mission)
        std::vector<GTA4::Vec3> nodes;
        std::vector<uint8_t> nodeInfo;
        bool hasRoute = ReadGpsSlotSEH(1, nodes, nodeInfo);
        if (!hasRoute) hasRoute = ReadGpsSlotSEH(0, nodes, nodeInfo);
        if (hasRoute && nodes.size() >= 2) {
            tmpGps.reserve(nodes.size());
            for (const auto& n : nodes) {
                tmpGps.push_back({ n.x, n.y });
            }
        }

        if (!mapDataLock.test_and_set(std::memory_order_acquire)) {
            worldMapMarkers.swap(tmpMarkers);
            worldMapGps.swap(tmpGps);
            worldMapCompassBlips.swap(tmpCompass);
            worldMapHasWp = tmpHasWp;
            worldMapWpX   = tmpWpX;
            worldMapWpY   = tmpWpY;
            mapDataVersion.fetch_add(1, std::memory_order_release);
            mapDataLock.clear(std::memory_order_release);
        }
    }

    void Init(const std::string& iniPath, const std::string& pluginDir) {
        QueryPerformanceFrequency(&perfFreq);
        QueryPerformanceCounter(&lastTick);
        timerInit = true;
        for (int i = 0; i < 64; ++i) {
            lastKnownClip[i]  = -1;
            lastKnownTotal[i] = -1;
        }
        cfg.Load(iniPath, pluginDir);
        loadedFontCount = gfx.LoadCustomFonts(cfg.fontsDir);
        natives.ResolveAll();
        worldMap.LoadAssets(cfg.mapDir);
        minimap3DEnabled = cfg.enable3DMinimap && cfg.minimap3DDefault;

        wheelSlots[0].category = "HANDGUNS";
        wheelSlots[1].category = "SMG";
        wheelSlots[2].category = "UNARMED";
        wheelSlots[3].category = "THROWN";
        wheelSlots[4].category = "HEAVY";
        wheelSlots[5].category = "SNIPERS";
        wheelSlots[6].category = "RIFLES";
        wheelSlots[7].category = "SHOTGUNS";

        // Precompute Jenkins hashes for all GTA IV + EFLC police ground & air units
        static const char* kGroundModels[12] = {
            "police", "police2", "noose", "polpatriot", "fbi",
            "nstockade", "pstockade", "predator", "police3", "police4", "policeb", "policew"
        };
        for (int i = 0; i < 12; ++i) policeGroundHashes[i] = JoaatLower(kGroundModels[i]);
        policeAirHashes[0] = JoaatLower("polmav");
        policeAirHashes[1] = JoaatLower("annihilator");
        policeAirHashes[2] = JoaatLower("buzzard");

        static const char* kCopPedModels[10] = {
            "m_y_cop", "m_y_cop_traffic", "m_y_strooper", "m_y_swat", "m_y_nhelipilot",
            "m_m_fbi", "m_y_prison", "m_y_prisonaom", "m_m_armoured", "m_y_cop_boat"
        };
        for (int i = 0; i < 10; ++i) copPedHashes[i] = JoaatLower(kCopPedModels[i]);

        gasPumpHashes[0] = JoaatLower("bm_gaspump");
        gasPumpHashes[1] = JoaatLower("bm_gaspump2");
        gasPumpHashes[2] = JoaatLower("bm_gaspump3");
        gasPumpHashes[3] = JoaatLower("bm_airpumper");

        personalCarIniPath = pluginDir + "\\GTA6HUD_PersonalCar.ini";
        LoadPersonalCarFromIni();
    }

    static std::string ToNiceTitleCase(const std::string& raw) {
        std::string out = raw;
        bool newWord = true;
        for (size_t i = 0; i < out.size(); ++i) {
            unsigned char c = static_cast<unsigned char>(out[i]);
            if (c == ' ' || c == '-' || c == '/' || c == '(') {
                newWord = true;
            } else if (c == '\'') {
                newWord = false;
            } else {
                if (newWord) {
                    out[i] = static_cast<char>(std::toupper(c));
                    newWord = false;
                } else {
                    out[i] = static_cast<char>(std::tolower(c));
                }
            }
        }
        // Preserve iconic short acronyms & model codes cleanly
        auto fixToken = [&](const char* low, const char* up) {
            size_t pos = 0;
            std::string l(low), u(up);
            while ((pos = out.find(l, pos)) != std::string::npos) {
                out.replace(pos, l.size(), u);
                pos += u.size();
            }
        };
        fixToken("Ak-47", "AK-47");
        fixToken("Rpg",   "RPG");
        fixToken("Smg",   "SMG");
        fixToken("Lcpd",  "LCPD");
        fixToken("Gps",   "GPS");
        fixToken("Es9",   "ES9");
        fixToken("Es18",  "ES18");
        fixToken("Vf5",   "VF5");
        fixToken("Glr40", "GLR40");
        fixToken("Dsg",   "DSG");
        fixToken("Adb",   "ADB");
        fixToken("Pd-90", "PD-90");
        fixToken("M350",  "M350");
        fixToken("Drx",   "DRX");
        fixToken("C4",    "C4");
        fixToken("Sm-69", "SM-69");
        return out;
    }

    static const char* GetAmmoPickupLabel(uint32_t wid) {
        switch (wid) {
            case 4:  return "+ Grenades";
            case 5:  return "+ Molotovs";
            case 25: return "+ Pipe Bombs";
            case 33: return "+ Sticky Bombs";
            case 7: case 9: case 24: case 27: return "+ Pistol Ammo";
            case 10: case 11: case 22: case 23: case 28: return "+ Shotgun Ammo";
            case 12: case 13: case 29: case 30: return "+ SMG Ammo";
            case 14: case 15: case 31: return "+ Rifle Ammo";
            case 16: case 17: case 32: return "+ Sniper Ammo";
            case 18: return "+ RPG Ammo";
            case 21: return "+ Grenade Launcher Ammo";
            default: return "+ Ammo";
        }
    }

    static std::string NormalizeAlertCase(const std::string& raw) {
        // If caller passed an ALL-CAPS legacy string (no lowercase letters), convert to clean sentence/title case!
        bool hasLower = false, hasUpper = false;
        for (unsigned char c : raw) {
            if (c >= 'a' && c <= 'z') { hasLower = true; break; }
            if (c >= 'A' && c <= 'Z') hasUpper = true;
        }
        if (hasLower || !hasUpper) return raw;
        return ToNiceTitleCase(raw);
    }

    void ShowToast(const std::string& rawMsg, D3DCOLOR col = UI::RGBA(248, 250, 255, 255),
                   float dur = 3.2f, FeedIconKind icon = FeedIconKind::None) {
        if (rawMsg.empty()) return;
        std::string msg = NormalizeAlertCase(rawMsg);
        SrwTryGuard lk(feedLock);
        if (!lk.locked) return;
        // Deduplicate identical back-to-back alerts
        if (!cashDeltas.empty() && cashDeltas.back().icon == icon && cashDeltas.back().text == msg) {
            cashDeltas.back().timer    = dur;
            cashDeltas.back().duration = dur;
            return;
        }
        if (cashDeltas.size() >= 7) cashDeltas.erase(cashDeltas.begin());
        CashDeltaPopup p{};
        p.delta    = 0;
        p.timer    = dur;
        p.duration = dur;
        p.text     = std::move(msg);
        p.color    = col;
        p.icon     = icon;
        cashDeltas.push_back(std::move(p));
    }

    void LoadPersonalCarFromIni() {
        if (personalCarIniPath.empty()) return;
        const char* p = personalCarIniPath.c_str();
        uint32_t m = static_cast<uint32_t>(GetPrivateProfileIntA("PersonalCar", "ModelHash", 0, p));
        if (m == 0) return;
        personalVehModel = m;
        personalVehCol1  = GetPrivateProfileIntA("PersonalCar", "Color1", 0, p);
        personalVehCol2  = GetPrivateProfileIntA("PersonalCar", "Color2", 0, p);
        personalVehFuel  = Clamp01(HudConfig::ReadFloat("PersonalCar", "Fuel", 1.0f, p));
        char mk[64]{}, nm[64]{};
        GetPrivateProfileStringA("PersonalCar", "Make", "", mk, sizeof(mk), p);
        GetPrivateProfileStringA("PersonalCar", "Name", "PERSONAL CAR", nm, sizeof(nm), p);
        personalVehMake = mk;
        personalVehName = nm;
    }

    void SavePersonalCarToIni() {
        if (personalCarIniPath.empty() || personalVehModel == 0) return;
        const char* p = personalCarIniPath.c_str();
        char buf[64]{};
        std::snprintf(buf, sizeof(buf), "%u", personalVehModel);
        WritePrivateProfileStringA("PersonalCar", "ModelHash", buf, p);
        std::snprintf(buf, sizeof(buf), "%d", personalVehCol1);
        WritePrivateProfileStringA("PersonalCar", "Color1", buf, p);
        std::snprintf(buf, sizeof(buf), "%d", personalVehCol2);
        WritePrivateProfileStringA("PersonalCar", "Color2", buf, p);
        std::snprintf(buf, sizeof(buf), "%.3f", personalVehFuel);
        WritePrivateProfileStringA("PersonalCar", "Fuel", buf, p);
        WritePrivateProfileStringA("PersonalCar", "Make", personalVehMake.c_str(), p);
        WritePrivateProfileStringA("PersonalCar", "Name", personalVehName.c_str(), p);
    }

    static bool CopyWideTooltipSEH(const uint16_t* src, char* dst, int maxChars) {
        __try {
            if (!src) return false;
            int out = 0;
            for (int i = 0; i < maxChars - 1; ++i) {
                uint16_t ch = src[i];
                if (ch == 0) break;
                // GTA IV GXT sometimes sets bit 15 (0x8000) as a text flag on ASCII chars (e.g. 0x807E == '~')!
                uint16_t c = (ch >= 0x8000 && ch < 0x8100) ? static_cast<uint16_t>(ch & 0x7FFF) : ch;
                if (c >= 0x20 && c <= 0x7E) {
                    dst[out++] = static_cast<char>(c);
                } else if (c == '\n' || c == '\r') {
                    dst[out++] = '\n';
                } else if (c == 0x00A0) {
                    dst[out++] = ' ';
                } else if (c >= 0x00C0 && c <= 0x00FF) {
                    // Basic Latin-1 accented chars -> UTF-8 2-byte sequence
                    if (out + 2 < maxChars - 1) {
                        dst[out++] = static_cast<char>(0xC0 | (c >> 6));
                        dst[out++] = static_cast<char>(0x80 | (c & 0x3F));
                    }
                }
            }
            dst[out] = '\0';
            return out > 0;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            dst[0] = '\0';
            return false;
        }
    }

    static std::string MapGtaKeyToken(const std::string& rawAction) {
        std::string a = UI::Renderer::ToUpperAscii(rawAction);
        auto eq = [&](const char* s) { return a == s; };
        auto has = [&](const char* s) { return a.find(s) != std::string::npos; };

        if (eq("VEHICLE_ENTER_EXIT") || eq("VEH_EXIT") || eq("ENTER_VEHICLE")) return "F";
        if (eq("FRONTEND_ACCEPT") || eq("PHONE_ACCEPT") || eq("ENTER") || eq("INPUT_ENTER")) return "ENTER";
        if (eq("FRONTEND_CANCEL") || eq("PHONE_CANCEL") || eq("BACKSPACE")) return "BACKSPACE";
        if (eq("PHONE_TAKE_OUT") || eq("PHONE_UP") || eq("FRONTEND_UP") || eq("PAD_DPAD_UP")) return "UP";
        if (eq("PHONE_PUT_AWAY") || eq("PHONE_DOWN") || eq("FRONTEND_DOWN") || eq("PAD_DPAD_DOWN")) return "DOWN";
        if (eq("PHONE_LEFT") || eq("FRONTEND_LEFT") || eq("PAD_DPAD_LEFT")) return "LEFT";
        if (eq("PHONE_RIGHT") || eq("FRONTEND_RIGHT") || eq("PAD_DPAD_RIGHT")) return "RIGHT";
        if (eq("PICKUP") || eq("CONTEXT") || eq("ACTION") || eq("SPECIAL") || eq("VEHICLE_HORN") || eq("VEH_HORN") || eq("HORN")) return "E";
        if (eq("JUMP") || eq("VEH_HANDBRAKE") || eq("HANDBRAKE") || eq("MELEE_BLOCK") || eq("PAD_A")) return "SPACE";
        if (eq("SPRINT") || eq("PED_SPRINT") || eq("RUN")) return "SHIFT";
        if (eq("DUCK") || eq("CROUCH") || eq("LOOK_BEHIND") || eq("VEH_LOOK_BEHIND")) return "C";
        if (eq("ATTACK") || eq("FIRE") || eq("VEH_ATTACK") || eq("VEH_FIRE") || eq("MELEE_ATTACK1") || eq("PAD_RT")) return "LMB";
        if (eq("AIM") || eq("TARGET") || eq("VEH_AIM") || eq("FREE_AIM") || eq("PAD_LT")) return "RMB";
        if (eq("RELOAD") || eq("MELEE_ATTACK2") || eq("VEH_CIN_CAM") || eq("CIN_CAM")) return "R";
        if (eq("COVER") || eq("MELEE_KICK") || eq("MELEE_ATTACK3") || eq("PAD_RB")) return "Q";
        if (eq("NEXT_WEAPON") || eq("PREV_WEAPON") || eq("WEAPON_WHEEL")) return "TAB";
        if (eq("NEXT_CAMERA") || eq("CHANGE_CAMERA") || eq("CAMERA") || eq("PAD_BACK")) return "V";
        if (eq("VEH_HEADLIGHT") || eq("HEADLIGHT")) return "H";
        if (eq("VEH_ACCELERATE") || eq("MOVE_UP") || eq("MOVE_FORWARD")) return "W";
        if (eq("VEH_BRAKE") || eq("MOVE_DOWN") || eq("MOVE_BACK")) return "S";
        if (eq("MOVE_LEFT") || eq("VEH_MOVE_LEFT")) return "A";
        if (eq("MOVE_RIGHT") || eq("VEH_MOVE_RIGHT")) return "D";
        if (eq("VEH_NEXT_RADIO") || eq("VEH_PREV_RADIO") || eq("RADIO_NEXT") || eq("RADIO_PREV")) return "SCROLL";
        if (eq("DROP_WEAPON") || eq("DETONATE") || eq("VEH_HORN_SIREN")) return "G";
        if (eq("MAP") || eq("FRONTEND_PAUSE") || eq("PAUSE") || eq("PAD_START")) return "ESC";
        if (eq("PAD_LSTICK_ALL") || eq("PAD_LSTICK_UPDOWN") || eq("PAD_LSTICK_LEFTRIGHT")) return "WASD";
        if (eq("PAD_RSTICK_ALL")) return "MOUSE";
        if (eq("PAD_LB")) return "E";
        if (eq("PAD_X") || eq("PAD_Y")) return "F";
        if (eq("PAD_B")) return "R";
        if (eq("SNIPER_ZOOM_IN") || eq("ZOOM_IN")) return "SCROLL UP";
        if (eq("SNIPER_ZOOM_OUT") || eq("ZOOM_OUT")) return "SCROLL DN";
        if (eq("MOUSE_WHEEL_UP")) return "SCROLL UP";
        if (eq("MOUSE_WHEEL_DOWN")) return "SCROLL DN";
        if (eq("MOUSE_LBUTTON") || eq("LMB")) return "LMB";
        if (eq("MOUSE_RBUTTON") || eq("RMB")) return "RMB";
        if (eq("MOUSE_MBUTTON") || eq("MMB")) return "MMB";
        if (has("ENTER_EXIT")) return "F";
        if (has("HORN")) return "G";
        if (has("HEADLIGHT")) return "H";
        if (has("HANDBRAKE")) return "SPACE";
        if (has("ACCELERATE")) return "W";
        if (has("BRAKE")) return "S";
        if (has("SPRINT")) return "SHIFT";
        if (has("RELOAD")) return "R";
        if (has("COVER")) return "Q";
        if (has("CAMERA")) return "V";
        if (has("ACCEPT")) return "ENTER";
        if (has("CANCEL")) return "BACKSPACE";
        if (has("PICKUP") || has("CONTEXT")) return "E";

        // Strip common prefixes & prettify any remaining unknown key token
        static const char* kPrefixes[] = { "INPUT_", "VEH_", "VEHICLE_", "PED_", "FRONTEND_", "MELEE_", "KEY_", "PAD_", "PHONE_" };
        for (const char* pre : kPrefixes) {
            size_t plen = std::strlen(pre);
            if (a.size() > plen && a.compare(0, plen, pre) == 0) {
                a = a.substr(plen);
                break;
            }
        }
        for (char& ch : a) if (ch == '_') ch = ' ';
        if (a.size() > 14) a = a.substr(0, 14);
        return a;
    }

    void ParseHelpTooltip(const std::string& raw) {
        parsedTooltipTokens.clear();
        D3DCOLOR curCol = UI::RGBA(244, 248, 255, 255);
        std::string wordBuf;

        auto flushWord = [&]() {
            if (!wordBuf.empty()) {
                parsedTooltipTokens.push_back({ wordBuf, curCol, false, false });
                wordBuf.clear();
            }
        };

        const size_t len = raw.size();
        for (size_t i = 0; i < len; ++i) {
            char c = raw[i];
            if (c == '\n') {
                flushWord();
                parsedTooltipTokens.push_back({ "", curCol, false, true });
                continue;
            }
            if (c == ' ' || c == '\t') {
                flushWord();
                continue;
            }
            if (c == '~') {
                size_t close = raw.find('~', i + 1);
                if (close != std::string::npos) {
                    std::string tag = raw.substr(i + 1, close - i - 1);
                    std::string tagUp = UI::Renderer::ToUpperAscii(tag);
                    i = close;

                    if (tagUp == "N") {
                        flushWord();
                        parsedTooltipTokens.push_back({ "", curCol, false, true });
                    } else if (tagUp == "R") {
                        curCol = UI::RGBA(255, 108, 126, 255);
                    } else if (tagUp == "G") {
                        curCol = UI::RGBA(82, 238, 182, 255);
                    } else if (tagUp == "B") {
                        curCol = UI::RGBA(112, 188, 255, 255);
                    } else if (tagUp == "Y") {
                        curCol = UI::RGBA(252, 212, 92, 255);
                    } else if (tagUp == "P") {
                        curCol = UI::RGBA(198, 152, 255, 255);
                    } else if (tagUp == "O") {
                        curCol = UI::RGBA(255, 168, 86, 255);
                    } else if (tagUp == "S" || tagUp == "W" || tagUp == "H") {
                        curCol = UI::RGBA(246, 250, 255, 255);
                    } else if (tagUp == "K") {
                        // GTA IV keybind pair: ~k~~ACTION_NAME~
                        if (i + 1 < len && raw[i + 1] == '~') {
                            size_t close2 = raw.find('~', i + 2);
                            if (close2 != std::string::npos) {
                                std::string act = raw.substr(i + 2, close2 - i - 2);
                                i = close2;
                                flushWord();
                                std::string keyLabel = MapGtaKeyToken(act);
                                if (!keyLabel.empty()) {
                                    parsedTooltipTokens.push_back({ keyLabel, UI::RGBA(16, 20, 28, 255), true, false });
                                }
                            }
                        }
                    } else if (tagUp.rfind("INPUT_", 0) == 0 || tagUp.rfind("PAD_", 0) == 0 || tagUp.rfind("KEY_", 0) == 0) {
                        flushWord();
                        std::string keyLabel = MapGtaKeyToken(tagUp);
                        if (!keyLabel.empty()) {
                            parsedTooltipTokens.push_back({ keyLabel, UI::RGBA(16, 20, 28, 255), true, false });
                        }
                    } else if (tagUp.rfind("BLIP_", 0) == 0) {
                        // Ignore or keep flow clean without leaking raw ~BLIP_...~ tags
                    } else if (tag.size() == 1) {
                        // Single-char unknown formatting code -> skip cleanly
                    }
                    continue;
                }
            }
            wordBuf.push_back(c);
        }
        flushWord();
    }

    bool TryInterceptFoodTooltip(const uint16_t* rawWide) {
        char buf[600]{};
        if (!CopyWideTooltipSEH(rawWide, buf, sizeof(buf))) return false;
        std::string low;
        low.reserve(std::strlen(buf));
        for (const char* q = buf; *q; ++q) {
            if (*q == '~') {
                const char* endT = q + 1;
                while (*endT && *endT != '~') ++endT;
                if (*endT == '~') { q = endT; continue; }
            }
            char c = *q;
            if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
            low.push_back(c);
        }
        bool hasBuy = (low.find("buy") != std::string::npos || low.find("order") != std::string::npos || low.find("eat") != std::string::npos);
        bool isFoodPrompt = hasBuy && (
            (low.find("bleeder")  != std::string::npos) ||
            (low.find("cluck")    != std::string::npos) ||
            (low.find("fowl")     != std::string::npos) ||
            (low.find("burger")   != std::string::npos) ||
            (low.find("stopper")  != std::string::npos) ||
            (low.find("hot dog")  != std::string::npos) ||
            (low.find("hotdog")   != std::string::npos) ||
            (low.find("sandwich") != std::string::npos) ||
            (low.find("meal")     != std::string::npos) ||
            (low.find("coffee")   != std::string::npos) ||
            (low.find("soda")     != std::string::npos) ||
            (low.find("drink")    != std::string::npos) ||
            (low.find("kebab")    != std::string::npos) ||
            (low.find("gyro")     != std::string::npos) ||
            (low.find("nut")      != std::string::npos) ||
            (low.find("pretzel")  != std::string::npos) ||
            (low.find("food")     != std::string::npos));
        if (isFoodPrompt) {
            foodTooltipActiveTick = renderTick;
            // Check Cluckin' Bell FIRST because "Fowl Burger" contains "burger"!
            if (low.find("cluck") != std::string::npos || low.find("fowl") != std::string::npos ||
                low.find("chicken") != std::string::npos || low.find("wing") != std::string::npos) {
                foodTooltipBrand = 1; // Cluckin' Bell
            } else if (low.find("bleeder") != std::string::npos || low.find("burger") != std::string::npos || low.find("stopper") != std::string::npos) {
                foodTooltipBrand = 0; // Burger Shot
            } else {
                foodTooltipBrand = 2; // Diner / Cafe / Street Vendor
            }
            return true;
        }
        return false;
    }

    bool OnCaptureHelpTooltip(const uint16_t* rawWide) {
        if (TryInterceptFoodTooltip(rawWide)) return true;
        char buf[600]{};
        if (!CopyWideTooltipSEH(rawWide, buf, sizeof(buf))) return false;
        if (liveTooltipRaw != buf) {
            liveTooltipRaw = buf;
            ParseHelpTooltip(liveTooltipRaw);
        }
        if (parsedTooltipTokens.empty()) return false;
        lastTooltipTick = renderTick;
        return true;
    }

    void ParseSubtitle(const std::string& raw) {
        parsedSubtitleTokens.clear();
        D3DCOLOR curCol = UI::RGBA(248, 250, 255, 255);
        std::string wordBuf;

        auto flushWord = [&]() {
            if (!wordBuf.empty()) {
                parsedSubtitleTokens.push_back({ wordBuf, curCol, false, false });
                wordBuf.clear();
            }
        };

        const size_t len = raw.size();
        for (size_t i = 0; i < len; ++i) {
            char c = raw[i];
            if (c == '\n') {
                flushWord();
                parsedSubtitleTokens.push_back({ "", curCol, false, true });
                continue;
            }
            if (c == ' ' || c == '\t') {
                flushWord();
                continue;
            }
            if (c == '~') {
                size_t close = raw.find('~', i + 1);
                if (close != std::string::npos) {
                    std::string tag = raw.substr(i + 1, close - i - 1);
                    std::string tagUp = UI::Renderer::ToUpperAscii(tag);
                    i = close;
                    if (tagUp == "N") {
                        flushWord();
                        parsedSubtitleTokens.push_back({ "", curCol, false, true });
                    } else if (tagUp == "G") {
                        // Authentic GTA IV green (Roman / friendly characters)
                        curCol = UI::RGBA(96, 224, 128, 255);
                    } else if (tagUp == "B") {
                        // Authentic GTA IV blue (police / allies / destinations)
                        curCol = UI::RGBA(96, 182, 255, 255);
                    } else if (tagUp == "Y") {
                        // Authentic GTA IV yellow (mission objectives / waypoints)
                        curCol = UI::RGBA(252, 214, 78, 255);
                    } else if (tagUp == "R") {
                        // Authentic GTA IV red (enemies / targets)
                        curCol = UI::RGBA(248, 86, 98, 255);
                    } else if (tagUp == "P") {
                        curCol = UI::RGBA(198, 142, 255, 255);
                    } else if (tagUp == "O") {
                        curCol = UI::RGBA(255, 168, 76, 255);
                    } else if (tagUp == "L") {
                        curCol = UI::RGBA(175, 182, 194, 255);
                    } else if (tagUp == "S" || tagUp == "W" || tagUp == "H") {
                        curCol = UI::RGBA(248, 250, 255, 255);
                    } else if (tagUp == "Z") {
                        // Dialogue speaker audio prefix tag (~z~) -> ignore cleanly
                    }
                    continue;
                }
            }
            wordBuf.push_back(c);
        }
        flushWord();
    }

    bool OnCaptureSubtitle(const uint16_t* rawWide) {
        char buf[600]{};
        if (!CopyWideTooltipSEH(rawWide, buf, sizeof(buf))) return false;
        if (liveSubtitleRaw != buf) {
            liveSubtitleRaw = buf;
            ParseSubtitle(liveSubtitleRaw);
        }
        if (parsedSubtitleTokens.empty()) return false;
        lastSubtitleTick = renderTick;
        return true;
    }

    static std::string StripGtaTags(const std::string& raw) {
        std::string out;
        out.reserve(raw.size());
        for (size_t i = 0; i < raw.size(); ++i) {
            if (raw[i] == '~') {
                size_t close = raw.find('~', i + 1);
                if (close != std::string::npos) {
                    i = close;
                    continue;
                }
            }
            if (raw[i] == '\n' || raw[i] == '\r') out.push_back(' ');
            else out.push_back(raw[i]);
        }
        while (!out.empty() && out.front() == ' ') out.erase(out.begin());
        while (!out.empty() && out.back() == ' ')  out.pop_back();
        return out;
    }

    bool TryCaptureLoadingText(const uint16_t* rawWide) {
        char buf[128]{};
        if (!CopyWideTooltipSEH(rawWide, buf, sizeof(buf))) return false;
        std::string clean = StripGtaTags(buf);
        if (clean.empty()) return false;
        std::string up = UI::Renderer::ToUpperAscii(clean);
        if (up.rfind("LOADING", 0) == 0 && up.size() <= 24) {
            liveLoadingText = clean;
            lastLoadingTick = renderTick;
            return true;
        }
        return false;
    }

    bool OnCaptureMissionTitle(const uint16_t* rawWide) {
        char buf[256]{};
        if (!CopyWideTooltipSEH(rawWide, buf, sizeof(buf))) return false;
        std::string clean = StripGtaTags(buf);
        if (clean.empty()) return false;

        bool wasInactive = (missionTitleAlpha < 0.05f) || (liveMissionTitle != clean);
        if (wasInactive) {
            liveMissionTitle = clean;
            missionTitleTime = 0.0f;
            missionHasCash   = false;

            const auto& db = GetMissionDatabase();
            auto it = db.find(NormalizeMissionKey(clean));
            if (it != db.end()) {
                char eyeBuf[96]{};
                std::snprintf(eyeBuf, sizeof(eyeBuf), "Mission %02d  -  %s",
                    it->second.number, TitleCaseSmart(it->second.giver).c_str());
                missionEyebrow = eyeBuf;
                missionDetail  = it->second.reward ? it->second.reward : "";
                missionHasCash = (missionDetail.find('$') != std::string::npos);
                if (!state.zoneName.empty()) {
                    if (!missionDetail.empty()) missionDetail += "  -  " + state.zoneName;
                    else missionDetail = state.zoneName;
                }
            } else {
                missionEyebrow = !state.zoneName.empty() ? ("Mission  -  " + state.zoneName) : "Liberty City";
                missionDetail  = !state.streetName.empty() ? state.streetName : "Story Mission";
            }
        }
        lastMissionTick = renderTick;
        return true;
    }

    void OnRadioSwitcherVisible(int32_t hoverIdx = -1) {
        lastRadioSwitchTick = renderTick;
        radioSwitchHold     = 0.55f;
        if (hoverIdx >= 0) {
            liveRadioHoverIdx.store(hoverIdx, std::memory_order_relaxed);
        }
    }

    void OnCapturePlayerArrowAngle(float angleRad) {
        capturedArrowRad = angleRad;
        lastArrowTick    = renderTick;
    }

    // Smooth Day/Night minimap factor (1.0 = full Day 07:00..18:30, 0.0 = full Night 20:00..05:30)
    float ComputeDayFactor() const {
        float h = static_cast<float>(state.clockHour) + static_cast<float>(state.clockMin) / 60.0f;
        if (h >= 7.0f && h <= 18.5f) return 1.0f;
        if (h >= 20.0f || h <= 5.5f) return 0.0f;
        if (h > 5.5f && h < 7.0f) {
            float t = (h - 5.5f) / 1.5f;
            return t * t * (3.0f - 2.0f * t);
        }
        float t = 1.0f - (h - 18.5f) / 1.5f;
        return t * t * (3.0f - 2.0f * t);
    }

    void ApplyRadarRectSEH(float x, float y, float w, float h) {
        __try {
            if (pRadarCompPos) {
                pRadarCompPos[0] = x;
                pRadarCompPos[1] = y;
                pRadarCompPos[2] = w;
                pRadarCompPos[3] = h;
            }
            if (pHudRadarPosSize) {
                pHudRadarPosSize[0] = x;
                pHudRadarPosSize[1] = y;
                pHudRadarPosSize[2] = w;
                pHudRadarPosSize[3] = h;
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }

    void RestoreBaseRadarRect() {
        if (hasBaseRadarRect) {
            ApplyRadarRectSEH(baseRadarX, baseRadarY, baseRadarW, baseRadarH);
        }
    }

    void UpdateRadarExpand(float dt) {
        // Always enforce GTA 6 wide widescreen minimap proportions on fresh GTA IV installs
        // (fixes squished square vanilla hud.dat minimap without requiring manual hud.dat edits!)
        if (!hasBaseRadarRect) {
            float* src = pRadarCompPos ? pRadarCompPos : pHudRadarPosSize;
            if (src) {
                baseRadarX = 0.018f;
                baseRadarY = 0.768f;
                baseRadarW = 0.258f;
                baseRadarH = 0.206f;
                hasBaseRadarRect = true;
            }
        }

        if (!cfg.enableRadarExpand || !state.visible || pauseMenuOpen || wheelOpen || worldMap.isOpen) {
            radarExpandWanted = false;
            radarExpandHold   = 0.0f;
            radarExpandKeyDown = false;
        } else {
            bool tabNow = ((GetAsyncKeyState(VK_TAB) & 0x8000) != 0);
            bool keyHit = ((GetAsyncKeyState(cfg.radarExpandKey) & 0x8000) != 0);
            // Smooth HOLD-to-expand: grows minimap width & height smoothly while holding Z, shrinks smoothly on release!
            radarExpandWanted  = (!tabNow && keyHit);
            radarExpandKeyDown = radarExpandWanted;
        }

        // Smooth S-curve animation (~0.30s expand, ~0.26s shrink — zero pop!)
        float target = radarExpandWanted ? 1.0f : 0.0f;
        if (radarExpandRaw < target) {
            radarExpandRaw = std::min(1.0f, radarExpandRaw + dt / 0.30f);
        } else if (radarExpandRaw > target) {
            radarExpandRaw = std::max(0.0f, radarExpandRaw - dt / 0.26f);
        }
        float t = Clamp01(radarExpandRaw);
        // Smoothstep-quintic hybrid for silky-smooth Apple/GTA 6 feel
        radarExpandEase = t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f);

        if (hasBaseRadarRect) {
            // Pin bottom-left corner rock-solid while expanding cleanly up & right (1.0x -> 1.60x)
            float sc = 1.0f + 0.60f * radarExpandEase;
            float cw = baseRadarW * sc;
            float ch = baseRadarH * sc;
            float cx = baseRadarX;
            float cy = (baseRadarY + baseRadarH) - ch;
            ApplyRadarRectSEH(cx, cy, cw, ch);
        }
    }

    static std::string TitleCaseSmart(const std::string& in) {
        std::string out = in;
        bool newWord = true;
        for (size_t i = 0; i < out.size(); ++i) {
            unsigned char ch = static_cast<unsigned char>(out[i]);
            if (std::isalpha(ch)) {
                out[i] = static_cast<char>(newWord ? std::toupper(ch) : std::tolower(ch));
                newWord = false;
            } else {
                newWord = (ch == ' ' || ch == '-' || ch == '/' || ch == '(' || ch == '&' || ch == '.');
            }
        }
        return out;
    }

    void OnCaptureSubViewportRadar(float x, float y, float w, float h) {
        if (w > 60.0f && h > 40.0f) {
            capturedViewportRadar.x = x;
            capturedViewportRadar.y = y;
            capturedViewportRadar.w = w;
            capturedViewportRadar.h = h;
            capturedViewportRadar.valid = true;
            lastRadarDrawnTick = renderTick;
            radarEverCaptured  = true;
        }
    }

    const UI::CachedTexture* GetWeaponIcon(uint32_t weaponId) {
        if (weaponId == 46) return nullptr;
        char path[MAX_PATH]{};
        std::snprintf(path, sizeof(path), "%s\\wep_%u.png", cfg.iconsDir.c_str(), weaponId);
        return gfx.LoadImagePNG(path);
    }

    const UI::CachedTexture* GetRadioIcon(const std::string& iconFile) {
        if (iconFile.empty()) return nullptr;
        std::string full = cfg.radioDir + "\\" + iconFile;
        return gfx.LoadImagePNG(full);
    }

    // Map GTA IV internal radio station key -> { display name, extracted colored logo filename }
    static void ResolveRadioMeta(const std::string& rawKey, const std::string& gxtName, std::string& outDisplay, std::string& outIcon) {
        std::string up = UI::Renderer::ToUpperAscii(rawKey);
        std::string upDisp = UI::Renderer::ToUpperAscii(gxtName);
        auto has = [&](const char* needle) -> bool {
            return up.find(needle) != std::string::npos || upDisp.find(needle) != std::string::npos;
        };

        outIcon.clear();
        const char* fallback = nullptr;
        if      (has("VLADIVOSTOK"))                             { outIcon = "vladivostok_col.png";         fallback = "Vladivostok FM"; }
        else if (has("BEAT_95") || has("THE BEAT") || has("BEAT")) { outIcon = "beat_col.png";               fallback = "The Beat 102.7"; }
        else if (has("LIBERTY_ROCK") || has("LIBERTY ROCK") || has("LRR")) { outIcon = "lrr_col.png";        fallback = "Liberty Rock Radio"; }
        else if (has("DANCE_MIX") || has("ELECTRO"))             { outIcon = "electrochoc_col.png";         fallback = "Electro-Choc"; }
        else if (has("DANCE_ROCK") || has("BROKER"))             { outIcon = "radiobroker_col.png";         fallback = "Radio Broker"; }
        else if (has("THE_VIBE") || has("VIBE"))                 { outIcon = "thevibe_col.png";             fallback = "The Vibe 98.8"; }
        else if (has("K109") || has("STUDIO"))                   { outIcon = "k109_col.png";                fallback = "K109 The Studio"; }
        else if (has("FUSION"))                                  { outIcon = "fusion_col.png";              fallback = "Fusion FM"; }
        else if (has("JAZZ") || has("JNR"))                      { outIcon = "jnr_col.png";                 fallback = "Jazz Nation Radio"; }
        else if (has("CLASSICAL") || has("JOURNEY"))             { outIcon = "thejourney_col.png";          fallback = "The Journey"; }
        else if (has("HARDCORE") || has("LCHC") || has("L.C.H.C")) { outIcon = "lchc_col.png";              fallback = "L.C.H.C."; }
        else if (has("NY_CLASSICS") || has("CLASSICS"))          { outIcon = "theclassics_col.png";         fallback = "The Classics 104.1"; }
        else if (has("AFRO") || has("IF99") || has("INTERNATIONAL")) { outIcon = "if99_col.png";            fallback = "IF99 International Funk"; }
        else if (has("BABYLON") || has("TUFF"))                  { outIcon = "tuffgong_col.png";            fallback = "Tuff Gong Radio"; }
        else if (has("BOBBY") || has("MASSIVE"))                 { outIcon = "massiveb_col.png";            fallback = "Massive B 96.9"; }
        else if (has("SAN_JUAN") || has("SAN JUAN"))             { outIcon = "sanjuan_col.png";             fallback = "San Juan Sounds"; }
        else if (has("INDEPENDENCE"))                            { outIcon = "independence_col.png";        fallback = "Independence FM"; }
        else if (has("LAZLOW") || has("INTEGRITY"))              { outIcon = "integrity_col.png";           fallback = "Integrity 2.0"; }
        else if (has("WKTT"))                                    { outIcon = "wktt_col.png";                fallback = "WKTT Talk Radio"; }
        else if (has("PLR") || has("PUBLIC LIBERTY"))            { outIcon = "plr_col.png";                 fallback = "PLR"; }
        else if (has("VCFM") || has("VICE CITY"))                { outIcon = "vicecityfm_col.png";          fallback = "Vice City FM"; }
        else if (has("MEDITATION") || has("SELF-ACTUALIZATION") || has("SELF ACTUALIZATION")) { outIcon = "selfactualizationfm_col.png"; fallback = "Self-Actualization FM"; }
        else if (has("RAMJAM") || has("RAM JAM"))                { outIcon = "ramjamfm_col.png";            fallback = "RamJam FM"; }

        if (!gxtName.empty()) outDisplay = gxtName;
        else if (fallback)    outDisplay = fallback;
        else                  outDisplay = rawKey;
    }

    void PollRadioStateUnsafe() {
        if (!state.inVehicle) {
            state.radio.active = false;
            return;
        }
        int32_t idx = 255;
        if (natives.getPlayerRadioIndex) {
            idx = natives.Invoke<int32_t>(natives.getPlayerRadioIndex);
        }
        const char* rawName = nullptr;
        if (natives.getPlayerRadioName) {
            rawName = natives.Invoke<const char*>(natives.getPlayerRadioName);
        }
        bool isOff = (idx == 255 || idx < 0 || !rawName || !rawName[0] ||
                      _stricmp(rawName, "OFF") == 0 || _stricmp(rawName, "RADIO_OFF") == 0);
        if (isOff) {
            state.radio.active     = false;
            state.radio.stationIdx = 255;
            state.radio.trackId    = 0;
            state.radio.rawStation.clear();
            state.radio.songTitle.clear();
            state.radio.artistName.clear();
            return;
        }

        state.radio.active     = true;
        state.radio.stationIdx = idx;
        state.radio.rawStation = rawName;
        state.radio.retuning   = natives.isRadioRetuning && (natives.Invoke<uint32_t>(natives.isRadioRetuning) != 0);

        std::string locStation;
        if (natives.getStringFromTextFile) {
            const char* loc = natives.Invoke<const char*>(natives.getStringFromTextFile, rawName);
            if (loc && loc[0] && std::strstr(loc, "NULL") == nullptr && std::strcmp(loc, rawName) != 0) {
                locStation = loc;
            }
        }
        ResolveRadioMeta(state.radio.rawStation, locStation, state.radio.stationName, state.radio.iconFile);

        // Live Song Title & Artist via GTA IV's ZiT GXT table (TM_82_<id> / T182_<id> in MAIN)!
        // Format: "ZiT! Spotted <ARTIST>: <SONG TITLE>" (id <= 1 is "Sorry, ZiT cannot spot...")
        int32_t tid = 0;
        if (natives.getAudibleMusicTrackId) {
            tid = natives.Invoke<int32_t>(natives.getAudibleMusicTrackId);
        }
        state.radio.trackId = tid;
        state.radio.songTitle.clear();
        state.radio.artistName.clear();

        if (tid > 1 && natives.getStringFromTextFile) {
            static const char* kZitFmts[] = { "TM_82_%d", "T182_%d", "T282_%d" };
            std::string zitRaw;
            for (const char* fmt : kZitFmts) {
                char key[32]{};
                std::snprintf(key, sizeof(key), fmt, tid);
                const char* val = natives.Invoke<const char*>(natives.getStringFromTextFile, key);
                if (val && val[0] && std::strcmp(val, key) != 0 && std::strstr(val, "NULL") == nullptr) {
                    zitRaw = val;
                    break;
                }
            }

            if (!zitRaw.empty()) {
                std::string up = UI::Renderer::ToUpperAscii(zitRaw);
                if (up.rfind("SORRY", 0) != 0) {
                    size_t start = 0;
                    size_t spotPos = up.find("SPOTTED ");
                    if (spotPos != std::string::npos) {
                        start = spotPos + 8;
                    }
                    std::string body = zitRaw.substr(start);
                    size_t colon = body.find(':');
                    if (colon != std::string::npos) {
                        std::string art  = body.substr(0, colon);
                        std::string song = body.substr(colon + 1);
                        while (!art.empty()  && art.back() == ' ')   art.pop_back();
                        while (!song.empty() && song.front() == ' ') song.erase(song.begin());
                        while (!song.empty() && song.back() == ' ')  song.pop_back();
                        state.radio.artistName = TitleCaseSmart(art);
                        state.radio.songTitle  = song;
                    } else if (!body.empty()) {
                        state.radio.songTitle  = body;
                    }
                }
            }
        }
    }

    // Accurate GTA IV ammo resolver
    void QueryAccurateAmmoUnsafe(uint32_t ped, uint32_t wep, uint32_t& outTotal, uint32_t& outClip) {
        outTotal = 0;
        outClip  = 0;
        if (IsMeleeWeapon(wep)) return;

        if (wep == 46) {
            outTotal = 1;
            outClip  = 1;
            return;
        }

        if (natives.getAmmoInCharWeapon) {
            natives.InvokeVoid(natives.getAmmoInCharWeapon, ped, wep, &outTotal);
        }
        uint32_t magSize = GetWeaponClipSize(wep);

        if (magSize <= 1) {
            outClip = (outTotal > 0) ? 1u : 0u;
            if (wep < 64) {
                lastKnownClip[wep]  = static_cast<int32_t>(outClip);
                lastKnownTotal[wep] = static_cast<int32_t>(outTotal);
            }
            return;
        }

        uint32_t liveClip = 0;
        bool inHand = false;
        if (natives.getAmmoInClip) {
            inHand = (natives.Invoke<uint32_t>(natives.getAmmoInClip, ped, wep, &liveClip) != 0);
        }

        if (inHand) {
            if (liveClip > outTotal) liveClip = outTotal;
            outClip = liveClip;
            if (wep < 64) {
                lastKnownClip[wep]  = static_cast<int32_t>(liveClip);
                lastKnownTotal[wep] = static_cast<int32_t>(outTotal);
            }
        } else {
            if (outTotal == 0) {
                outClip = 0;
                if (wep < 64) { lastKnownClip[wep] = 0; lastKnownTotal[wep] = 0; }
            } else if (wep < 64 && lastKnownClip[wep] >= 0) {
                uint32_t cached = static_cast<uint32_t>(lastKnownClip[wep]);
                if (cached == 0 && lastKnownTotal[wep] >= 0 && static_cast<int32_t>(outTotal) > lastKnownTotal[wep]) {
                    cached = magSize;
                }
                if (cached > outTotal) cached = outTotal;
                outClip = cached;
                lastKnownTotal[wep] = static_cast<int32_t>(outTotal);
            } else {
                outClip = std::min(magSize, outTotal);
            }
        }
    }

    // =========================================================================
    // LIVE GTA IV TURN-BY-TURN GPS ENGINE (reads CGpsSlot[2] nodes + nodeInfo!)
    // =========================================================================
    static bool CopyGpsSlotRawSEH(const GTA4GpsSlot* slot, GTA4GpsNode* outNodes, uint8_t* outInfo, int32_t& outCount, int32_t& outStatus) {
        __try {
            outStatus = slot->status;
            outCount  = slot->numNodes;
            if (outStatus != 3 || outCount < 2 || outCount > 200) return false;
            std::memcpy(outNodes, slot->nodes, static_cast<size_t>(outCount) * sizeof(GTA4GpsNode));
            std::memcpy(outInfo,  slot->nodeInfo, static_cast<size_t>(outCount));
            return true;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            outStatus = 0;
            outCount  = 0;
            return false;
        }
    }

    bool ReadGpsSlotSEH(int slotIdx, std::vector<GTA4::Vec3>& outNodes, std::vector<uint8_t>& outInfo) {
        outNodes.clear();
        outInfo.clear();
        if (!pGpsSlots || slotIdx < 0 || slotIdx > 1) return false;

        GTA4GpsNode rawBuf[200];
        uint8_t rawInfo[200];
        int32_t count = 0, status = 0;
        if (!CopyGpsSlotRawSEH(&pGpsSlots[slotIdx], rawBuf, rawInfo, count, status)) return false;

        outNodes.reserve(static_cast<size_t>(count));
        outInfo.reserve(static_cast<size_t>(count));
        for (int i = 0; i < count; ++i) {
            outNodes.push_back({ rawBuf[i].x, rawBuf[i].y, rawBuf[i].z });
            outInfo.push_back(rawInfo[i]);
        }
        return true;
    }

    void UpdateTurnByTurnGps() {
        state.gps.active     = false;
        state.gps.hasTurnPos = false;
        if (!state.inVehicle) return;

        std::vector<GTA4::Vec3> nodes;
        std::vector<uint8_t> nodeInfo;
        bool hasRoute = ReadGpsSlotSEH(1, nodes, nodeInfo);
        if (!hasRoute) {
            hasRoute = ReadGpsSlotSEH(0, nodes, nodeInfo);
        }

        if (hasRoute && nodes.size() >= 2) {
            const int N = static_cast<int>(nodes.size());
            auto dist2D = [](float ax, float ay, float bx, float by) -> float {
                float dx = bx - ax, dy = by - ay;
                return std::sqrt(dx * dx + dy * dy);
            };

            // Project Niko onto ALL N-1 route segments for exact live road tracking
            int curSeg = 0;
            float bestD2 = 1e30f;
            float projX = nodes[0].x, projY = nodes[0].y;
            for (int i = 0; i + 1 < N; ++i) {
                float ax = nodes[i].x,     ay = nodes[i].y;
                float bx = nodes[i + 1].x, by = nodes[i + 1].y;
                float dx = bx - ax, dy = by - ay;
                float len2 = dx * dx + dy * dy;
                float t = 0.0f;
                if (len2 > 0.01f) {
                    t = ((state.pos.x - ax) * dx + (state.pos.y - ay) * dy) / len2;
                    t = std::max(0.0f, std::min(1.0f, t));
                }
                float px = ax + dx * t;
                float py = ay + dy * t;
                float ex = state.pos.x - px;
                float ey = state.pos.y - py;
                float d2 = ex * ex + ey * ey;
                if (d2 < bestD2) {
                    bestD2 = d2;
                    curSeg = i;
                    projX  = px;
                    projY  = py;
                }
            }

            float remFirst = dist2D(projX, projY, nodes[curSeg + 1].x, nodes[curSeg + 1].y);
            float totalRoad = remFirst;
            for (int i = curSeg + 1; i + 1 < N; ++i) {
                totalRoad += dist2D(nodes[i].x, nodes[i].y, nodes[i + 1].x, nodes[i + 1].y);
            }

            state.gps.active         = true;
            state.gps.totalRouteDist = totalRoad;

            if (totalRoad < 24.0f) {
                state.gps.turnType    = UI::TurnType::Arrived;
                state.gps.instruction = "Arriving";
                state.gps.distToTurnM = totalRoad;
                state.gps.hasTurnPos  = true;
                state.gps.turnWorldPos = { nodes[N - 1].x, nodes[N - 1].y, nodes[N - 1].z + 3.2f };
                state.gps.turnAngleDeg = 0.0f;
                return;
            }

            // Wrong-way / U-turn check
            {
                int aheadIdx = curSeg + 1;
                while (aheadIdx + 1 < N && dist2D(projX, projY, nodes[aheadIdx].x, nodes[aheadIdx].y) < 12.0f) {
                    ++aheadIdx;
                }
                float rdx = nodes[aheadIdx].x - projX;
                float rdy = nodes[aheadIdx].y - projY;
                float rlen = std::sqrt(rdx * rdx + rdy * rdy);
                if (rlen > 3.0f) {
                    float routeBear = NormalizeDeg(std::atan2(rdx, rdy) * (180.0f / UI::kPi));
                    float diff = std::fabs(AngleDeltaDeg(routeBear, state.charHeadingDeg));
                    if (diff > 135.0f && totalRoad > 35.0f) {
                        state.gps.turnType    = UI::TurnType::UTurn;
                        state.gps.instruction = "Make a U-Turn";
                        state.gps.distToTurnM = 0.0f;
                        return;
                    }
                }
            }

            float accumDist = remFirst;
            bool foundTurn = false;
            UI::TurnType foundType = UI::TurnType::Straight;
            const char* foundText = "Continue Straight";
            float foundDist = totalRoad;
            int   foundNodeIdx = -1;
            float foundAngDeg  = 0.0f;

            for (int i = curSeg + 1; i + 1 < N; ++i) {
                float segNextLen = dist2D(nodes[i].x, nodes[i].y, nodes[i + 1].x, nodes[i + 1].y);

                if (accumDist >= 3.5f && accumDist <= 420.0f) {
                    int linkCount = static_cast<int>(nodeInfo[i] & 0x0F);

                    int prevI = i - 1;
                    while (prevI > 0 && dist2D(nodes[prevI].x, nodes[prevI].y, nodes[i].x, nodes[i].y) < 3.0f) {
                        --prevI;
                    }
                    int nextI = i + 1;
                    while (nextI + 1 < N && dist2D(nodes[i].x, nodes[i].y, nodes[nextI].x, nodes[nextI].y) < 3.0f) {
                        ++nextI;
                    }

                    float v1x = nodes[i].x - nodes[prevI].x;
                    float v1y = nodes[i].y - nodes[prevI].y;
                    float v2x = nodes[nextI].x - nodes[i].x;
                    float v2y = nodes[nextI].y - nodes[i].y;
                    float l1 = std::sqrt(v1x * v1x + v1y * v1y);
                    float l2 = std::sqrt(v2x * v2x + v2y * v2y);

                    if (l1 > 1.5f && l2 > 1.5f) {
                        v1x /= l1; v1y /= l1;
                        v2x /= l2; v2y /= l2;
                        float dot   = std::max(-1.0f, std::min(1.0f, v1x * v2x + v1y * v2y));
                        float cross = v1x * v2y - v1y * v2x;
                        float angDeg = std::acos(dot) * (180.0f / UI::kPi);

                        bool isIntersection = (linkCount > 2);
                        bool majorTurn = (isIntersection && (std::fabs(cross) > 0.44f || dot < 0.0f)) || (angDeg >= 58.0f);

                        if (majorTurn) {
                            foundTurn    = true;
                            foundDist    = accumDist;
                            foundNodeIdx = i;
                            foundAngDeg  = angDeg;
                            if (angDeg >= 138.0f) {
                                foundType = UI::TurnType::UTurn;
                                foundText = "Make a U-Turn";
                            } else if (angDeg >= 112.0f) {
                                foundType = (cross > 0.0f) ? UI::TurnType::SharpLeft : UI::TurnType::SharpRight;
                                foundText = (cross > 0.0f) ? "Sharp Left" : "Sharp Right";
                            } else {
                                foundType = (cross > 0.0f) ? UI::TurnType::TurnLeft : UI::TurnType::TurnRight;
                                foundText = (cross > 0.0f) ? "Turn Left" : "Turn Right";
                            }
                            break;
                        } else if (isIntersection && std::fabs(cross) > 0.28f && accumDist < 95.0f) {
                            foundTurn    = true;
                            foundDist    = accumDist;
                            foundNodeIdx = i;
                            foundAngDeg  = angDeg;
                            foundType = (cross > 0.0f) ? UI::TurnType::KeepLeft : UI::TurnType::KeepRight;
                            foundText = (cross > 0.0f) ? "Keep Left" : "Keep Right";
                            break;
                        }
                    }
                }

                accumDist += segNextLen;
                if (accumDist > 420.0f) break;
            }

            if (foundTurn && foundDist <= 380.0f) {
                state.gps.turnType    = foundType;
                state.gps.instruction = foundText;
                state.gps.distToTurnM = foundDist;
                if (foundNodeIdx >= 0 && foundNodeIdx < N) {
                    state.gps.hasTurnPos   = true;
                    state.gps.turnWorldPos = { nodes[foundNodeIdx].x, nodes[foundNodeIdx].y, nodes[foundNodeIdx].z + 3.4f };
                    state.gps.turnAngleDeg = foundAngDeg;
                }
            } else {
                state.gps.turnType    = UI::TurnType::Straight;
                state.gps.instruction = "Continue Straight";
                state.gps.distToTurnM = foundTurn ? foundDist : totalRoad;
            }
            return;
        }

        if (state.hasWaypoint) {
            state.gps.active         = true;
            state.gps.totalRouteDist = state.waypointDist;
            state.gps.distToTurnM    = state.waypointDist;
            if (state.waypointDist < 22.0f) {
                state.gps.turnType    = UI::TurnType::Arrived;
                state.gps.instruction = "Arriving";
            } else {
                float rel = AngleDeltaDeg(state.waypointBearing, state.charHeadingDeg);
                if (std::fabs(rel) > 140.0f) {
                    state.gps.turnType    = UI::TurnType::UTurn;
                    state.gps.instruction = "Make a U-Turn";
                } else if (rel < -35.0f) {
                    state.gps.turnType    = UI::TurnType::TurnLeft;
                    state.gps.instruction = "Turn Left";
                } else if (rel > 35.0f) {
                    state.gps.turnType    = UI::TurnType::TurnRight;
                    state.gps.instruction = "Turn Right";
                } else {
                    state.gps.turnType    = UI::TurnType::Straight;
                    state.gps.instruction = "Continue Straight";
                }
            }
        }
    }

    // 3D World -> 2D Screen projection using live GTA IV camera pos/rot/fov
    bool ProjectWorldToScreen(const GTA4::Vec3& worldPos, float& outX, float& outY, float& outDepth) const {
        if (!state.camValid || gfx.screenW < 100.0f || gfx.screenH < 100.0f) return false;
        float pitch = state.camPitchDeg * (UI::kPi / 180.0f);
        float yaw   = state.camYawDeg   * (UI::kPi / 180.0f);

        // GTA IV Euler ZXY (+X East, +Y North, +Z Up; yaw=0 faces +Y North, yaw=+90 faces -X West)
        float cp = std::cos(pitch), sp = std::sin(pitch);
        float cy = std::cos(yaw),   sy = std::sin(yaw);

        float fx = -sy * cp;
        float fy =  cy * cp;
        float fz =  sp;

        // Right = normalize(cross(forward, (0,0,1))) = (cy, sy, 0)
        float rx = cy;
        float ry = sy;
        float rz = 0.0f;

        // Up = cross(right, forward)
        float ux = ry * fz - rz * fy;
        float uy = rz * fx - rx * fz;
        float uz = rx * fy - ry * fx;

        float dx = worldPos.x - state.camPos.x;
        float dy = worldPos.y - state.camPos.y;
        float dz = worldPos.z - state.camPos.z;

        float depth = dx * fx + dy * fy + dz * fz;
        if (depth < 3.0f) return false;

        float xCam = dx * rx + dy * ry + dz * rz;
        float yCam = dx * ux + dy * uy + dz * uz;

        float fov = (state.camFovDeg > 15.0f && state.camFovDeg < 130.0f) ? state.camFovDeg : 45.0f;
        float tanHalfV = std::tan((fov * 0.5f) * (UI::kPi / 180.0f));
        float aspect   = gfx.screenW / gfx.screenH;
        float tanHalfH = tanHalfV * aspect;

        float ndcX = xCam / (depth * tanHalfH);
        float ndcY = yCam / (depth * tanHalfV);

        outX     = (0.5f + 0.5f * ndcX) * gfx.screenW;
        outY     = (0.5f - 0.5f * ndcY) * gfx.screenH;
        outDepth = depth;
        return true;
    }

    // Map GTA IV blip sprite ID -> compact compass icon badge
    static bool DescribeCompassSprite(int sprite, const char*& outTag, D3DCOLOR& outBg, D3DCOLOR& outFg, bool& outMission) {
        outMission = false;
        outFg = UI::RGBA(255, 255, 255, 255);
        switch (sprite) {
            case 0: case 1: case 2:
            case 3: case 4: case 5:
                outTag = "!"; outBg = UI::RGBA(252, 206, 44, 255); outFg = UI::RGBA(15, 18, 22, 255); outMission = true; return true;
            case 8:
                outTag = "W"; outBg = UI::RGBA(252, 206, 44, 255); outFg = UI::RGBA(15, 18, 24, 255); outMission = true; return true;
            case 23: outTag = "V";  outBg = UI::RGBA(245, 248, 255, 245); outFg = UI::RGBA(16, 18, 24, 255); outMission = true; return true;
            case 25: outTag = "M";  outBg = UI::RGBA(245, 248, 255, 245); outFg = UI::RGBA(16, 18, 24, 255); outMission = true; return true;
            case 26: outTag = "LJ"; outBg = UI::RGBA(245, 248, 255, 245); outFg = UI::RGBA(16, 18, 24, 255); outMission = true; return true;
            case 27: outTag = "R";  outBg = UI::RGBA(245, 248, 255, 245); outFg = UI::RGBA(16, 18, 24, 255); outMission = true; return true;
            case 28: outTag = "F";  outBg = UI::RGBA(245, 248, 255, 245); outFg = UI::RGBA(16, 18, 24, 255); outMission = true; return true;
            case 31: outTag = "B";  outBg = UI::RGBA(244, 152, 184, 245); outFg = UI::RGBA(16, 18, 24, 255); outMission = true; return true;
            case 32: outTag = "B";  outBg = UI::RGBA(245, 248, 255, 245); outFg = UI::RGBA(16, 18, 24, 255); outMission = true; return true;
            case 33: outTag = "U";  outBg = UI::RGBA(245, 248, 255, 245); outFg = UI::RGBA(16, 18, 24, 255); outMission = true; return true;
            case 34: outTag = "D";  outBg = UI::RGBA(245, 248, 255, 245); outFg = UI::RGBA(16, 18, 24, 255); outMission = true; return true;
            case 35: outTag = "E";  outBg = UI::RGBA(245, 248, 255, 245); outFg = UI::RGBA(16, 18, 24, 255); outMission = true; return true;
            case 36: outTag = "G";  outBg = UI::RGBA(245, 248, 255, 245); outFg = UI::RGBA(16, 18, 24, 255); outMission = true; return true;
            case 37: outTag = "J";  outBg = UI::RGBA(245, 248, 255, 245); outFg = UI::RGBA(16, 18, 24, 255); outMission = true; return true;
            case 38: outTag = "D";  outBg = UI::RGBA(245, 248, 255, 245); outFg = UI::RGBA(16, 18, 24, 255); outMission = true; return true;
            case 39: outTag = "F";  outBg = UI::RGBA(245, 248, 255, 245); outFg = UI::RGBA(16, 18, 24, 255); outMission = true; return true;
            case 40: outTag = "G";  outBg = UI::RGBA(245, 248, 255, 245); outFg = UI::RGBA(16, 18, 24, 255); outMission = true; return true;
            case 41: outTag = "K";  outBg = UI::RGBA(245, 248, 255, 245); outFg = UI::RGBA(16, 18, 24, 255); outMission = true; return true;
            case 42: outTag = "P";  outBg = UI::RGBA(245, 248, 255, 245); outFg = UI::RGBA(16, 18, 24, 255); outMission = true; return true;
            case 43: outTag = "PB"; outBg = UI::RGBA(245, 248, 255, 245); outFg = UI::RGBA(16, 18, 24, 255); outMission = true; return true;
            case 44: outTag = "X";  outBg = UI::RGBA(245, 248, 255, 245); outFg = UI::RGBA(16, 18, 24, 255); outMission = true; return true;
            case 45: outTag = "RB"; outBg = UI::RGBA(245, 248, 255, 245); outFg = UI::RGBA(16, 18, 24, 255); outMission = true; return true;
            case 53: outTag = "D";  outBg = UI::RGBA(230, 68, 82, 245);   outFg = UI::RGBA(255, 255, 255, 255); outMission = true; return true;
            case 55: outTag = "X";  outBg = UI::RGBA(230, 68, 82, 245);   outFg = UI::RGBA(255, 255, 255, 255); outMission = true; return true;
            case 69: outTag = "D";  outBg = UI::RGBA(230, 68, 82, 245);   outFg = UI::RGBA(255, 255, 255, 255); outMission = true; return true;
            case 74: outTag = "M";  outBg = UI::RGBA(244, 152, 184, 245); outFg = UI::RGBA(16, 18, 24, 255); outMission = true; return true;
            case 76: outTag = "A";  outBg = UI::RGBA(235, 90, 90, 245);   outFg = UI::RGBA(255, 255, 255, 255); outMission = true; return true;
            case 78: outTag = "$";  outBg = UI::RGBA(96, 226, 175, 245);  outFg = UI::RGBA(14, 20, 18, 255); outMission = true; return true;
            case 80: outTag = "L";  outBg = UI::RGBA(245, 248, 255, 245); outFg = UI::RGBA(16, 18, 24, 255); outMission = true; return true;
            case 92: outTag = "U";  outBg = UI::RGBA(245, 248, 255, 245); outFg = UI::RGBA(16, 18, 24, 255); outMission = true; return true;
            case 29: outTag = "H";  outBg = UI::RGBA(88, 210, 155, 235);  outFg = UI::RGBA(14, 20, 18, 255); outMission = false; return true;
            case 59: outTag = "G";  outBg = UI::RGBA(235, 160, 75, 225);  outFg = UI::RGBA(16, 18, 24, 255); outMission = false; return true;
            case 75: outTag = "S";  outBg = UI::RGBA(88, 172, 248, 225);  outFg = UI::RGBA(14, 18, 26, 255); outMission = false; return true;
            case 50: outTag = "C";  outBg = UI::RGBA(175, 145, 245, 220); outFg = UI::RGBA(16, 18, 24, 255); outMission = false; return true;
            case 65: outTag = "R";  outBg = UI::RGBA(245, 210, 75, 235);  outFg = UI::RGBA(16, 18, 24, 255); outMission = true;  return true;
            case 24: outTag = "@";  outBg = UI::RGBA(86, 208, 232, 230);  outFg = UI::RGBA(14, 18, 24, 255); outMission = false; return true;
            case 91: outTag = "W";  outBg = UI::RGBA(96, 212, 244, 230);  outFg = UI::RGBA(14, 18, 24, 255); outMission = false; return true;
            case 21:
            case 57: outTag = "F";  outBg = UI::RGBA(252, 152, 92, 230);  outFg = UI::RGBA(16, 18, 24, 255); outMission = false; return true;
            case 47: outTag = "B";  outBg = UI::RGBA(242, 128, 168, 230); outFg = UI::RGBA(16, 18, 24, 255); outMission = false; return true;
            case 51:
            case 66:
            case 70:
            case 71: outTag = "C";  outBg = UI::RGBA(212, 128, 248, 230); outFg = UI::RGBA(16, 18, 24, 255); outMission = false; return true;
            case 46: outTag = "8";  outBg = UI::RGBA(116, 226, 186, 230); outFg = UI::RGBA(14, 18, 24, 255); outMission = false; return true;
            case 49: outTag = "B";  outBg = UI::RGBA(116, 226, 186, 230); outFg = UI::RGBA(14, 18, 24, 255); outMission = false; return true;
            case 52: outTag = "D";  outBg = UI::RGBA(116, 226, 186, 230); outFg = UI::RGBA(14, 18, 24, 255); outMission = false; return true;
            case 48:
            case 56:
            case 58:
            case 83: case 84: case 85: case 86: case 87: case 88: case 89: case 90:
                     outTag = "T";  outBg = UI::RGBA(154, 194, 242, 230); outFg = UI::RGBA(14, 18, 24, 255); outMission = false; return true;
            case 60:
            case 61:
            case 62: outTag = "+";  outBg = UI::RGBA(246, 118, 122, 230); outFg = UI::RGBA(16, 18, 24, 255); outMission = false; return true;
            case 118: outTag = "T"; outBg = UI::RGBA(245, 248, 255, 245); outFg = UI::RGBA(16, 18, 24, 255); outMission = true; return true;
            case 119: outTag = "C"; outBg = UI::RGBA(245, 248, 255, 245); outFg = UI::RGBA(16, 18, 24, 255); outMission = true; return true;
            default:
                if (sprite >= 95 && sprite <= 109) {
                    outTag = "M"; outBg = UI::RGBA(245, 248, 255, 245); outFg = UI::RGBA(16, 18, 24, 255); outMission = true; return true;
                }
                return false;
        }
    }

    void PollCompassBlipsUnsafe() {
        state.compassBlips.clear();
        if (!natives.getFirstBlipInfoId || !natives.getBlipCoords) return;

        static const int kWatchSprites[] = {
            0, 1, 2, 3, 4, 5, 8,
            23, 25, 26, 27, 28, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45,
            53, 55, 65, 69, 74, 76, 78, 80, 92,
            29, 59, 75, 50,
            95, 96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 118, 119
        };

        // Pre-query active waypoint coordinates so any map icon tracked by a waypoint gets the GTA 6 tracked ring!
        bool hasWp = false;
        float wpX = 0.0f, wpY = 0.0f;
        {
            int32_t wpBlip = natives.Invoke<int32_t>(natives.getFirstBlipInfoId, 8);
            if (wpBlip != 0 && (!natives.doesBlipExist || natives.Invoke<uint32_t>(natives.doesBlipExist, wpBlip) != 0)) {
                GTA4::Vec3 bp{ 0, 0, 0 };
                natives.InvokeVoid(natives.getBlipCoords, wpBlip, &bp);
                if (std::fabs(bp.x) > 0.1f || std::fabs(bp.y) > 0.1f) {
                    hasWp = true; wpX = bp.x; wpY = bp.y;
                }
            }
        }

        for (int sp : kWatchSprites) {
            const char* tag = "";
            D3DCOLOR bg = 0, fg = 0;
            bool isMission = false;
            if (!DescribeCompassSprite(sp, tag, bg, fg, isMission)) continue;

            int32_t blip = natives.Invoke<int32_t>(natives.getFirstBlipInfoId, sp);
            int guard = 0;
            while (blip != 0 && guard++ < 8) {
                bool isOwnCustomBlip = (blip == personalVehBlip);
                if (!isOwnCustomBlip && gasBlipsCreated) {
                    for (int g = 0; g < 12; ++g) {
                        if (gasStationBlips[g] != 0 && blip == gasStationBlips[g]) { isOwnCustomBlip = true; break; }
                    }
                }
                if (!isOwnCustomBlip && (!natives.doesBlipExist || natives.Invoke<uint32_t>(natives.doesBlipExist, blip) != 0)) {
                    GTA4::Vec3 bp{ 0, 0, 0 };
                    natives.InvokeVoid(natives.getBlipCoords, blip, &bp);
                    if (std::fabs(bp.x) > 0.1f || std::fabs(bp.y) > 0.1f) {
                        float dx = bp.x - state.pos.x;
                        float dy = bp.y - state.pos.y;
                        float dist = std::sqrt(dx * dx + dy * dy);
                        bool nearWp = hasWp && (sp != 8) && ((bp.x - wpX) * (bp.x - wpX) + (bp.y - wpY) * (bp.y - wpY) < 42.0f * 42.0f);
                        bool isObj  = (sp >= 0 && sp <= 5);
                        if (isMission || nearWp || dist < 450.0f) {
                            CompassBlip cb{};
                            cb.bearingDeg = NormalizeDeg(std::atan2(dx, dy) * (180.0f / UI::kPi));
                            cb.dist       = dist;
                            cb.worldX     = bp.x;
                            cb.worldY     = bp.y;
                            cb.sprite     = sp;
                            cb.tag        = tag;
                            cb.bgCol      = bg;
                            cb.fgCol      = fg;
                            cb.isMission  = isMission || nearWp;
                            cb.isTracked  = nearWp || isObj || (sp == 8);
                            state.compassBlips.push_back(cb);
                        }
                    }
                }
                if (!natives.getNextBlipInfoId) break;
                int32_t nextBlip = natives.Invoke<int32_t>(natives.getNextBlipInfoId, sp);
                if (nextBlip == blip) break;
                blip = nextBlip;
            }
        }

        // Also show the nearest Liberty City Gas Station (or any gas station tracked by waypoint!)
        if (cfg.enableFuelSystem) {
            int stCount = 0;
            const GasStationInfo* stations = GetGasStations(stCount);
            float bestD2 = 420.0f * 420.0f;
            int bestIdx  = -1;
            int trackedSt = -1;
            for (int i = 0; i < stCount; ++i) {
                if (hasWp && ((stations[i].x - wpX) * (stations[i].x - wpX) + (stations[i].y - wpY) * (stations[i].y - wpY) < 42.0f * 42.0f)) {
                    trackedSt = i;
                }
                if (state.inVehicle) {
                    float dx = stations[i].x - state.pos.x;
                    float dy = stations[i].y - state.pos.y;
                    float d2 = dx * dx + dy * dy;
                    if (d2 < bestD2) { bestD2 = d2; bestIdx = i; }
                }
            }
            int showIdx = (trackedSt >= 0) ? trackedSt : bestIdx;
            if (showIdx >= 0) {
                float dx = stations[showIdx].x - state.pos.x;
                float dy = stations[showIdx].y - state.pos.y;
                CompassBlip cb{};
                cb.bearingDeg = NormalizeDeg(std::atan2(dx, dy) * (180.0f / UI::kPi));
                cb.dist       = std::sqrt(dx * dx + dy * dy);
                cb.worldX     = stations[showIdx].x;
                cb.worldY     = stations[showIdx].y;
                cb.sprite     = 999;
                cb.tag        = "";
                cb.bgCol      = (animFuel < 0.28f || showIdx == trackedSt) ? UI::RGBA(250, 195, 65, 245) : UI::RGBA(54, 224, 168, 235);
                cb.fgCol      = UI::RGBA(14, 18, 24, 255);
                cb.isMission  = (showIdx == trackedSt);
                cb.isTracked  = (showIdx == trackedSt);
                state.compassBlips.push_back(cb);
            }
        }

        // Also show your parked Personal Vehicle on the compass (sprite = 998)!
        if (cfg.enablePersonalCar && personalVehPosValid) {
            float dx = personalVehPos.x - state.pos.x;
            float dy = personalVehPos.y - state.pos.y;
            float dist = std::sqrt(dx * dx + dy * dy);
            bool nearWp = hasWp && ((personalVehPos.x - wpX) * (personalVehPos.x - wpX) + (personalVehPos.y - wpY) * (personalVehPos.y - wpY) < 42.0f * 42.0f);
            if (dist > 4.0f) {
                CompassBlip cb{};
                cb.bearingDeg = NormalizeDeg(std::atan2(dx, dy) * (180.0f / UI::kPi));
                cb.dist       = dist;
                cb.worldX     = personalVehPos.x;
                cb.worldY     = personalVehPos.y;
                cb.sprite     = 998;
                cb.tag        = "";
                cb.bgCol      = UI::RGBA(76, 212, 255, 245);
                cb.fgCol      = UI::RGBA(14, 18, 24, 255);
                cb.isMission  = true;
                cb.isTracked  = nearWp;
                state.compassBlips.push_back(cb);
            }
        }

        // If a real map POI/mission icon is tracked by the active waypoint, remove the redundant generic sp==8 pin!
        if (hasWp) {
            bool anyNonWpTrackedByWp = false;
            for (const auto& cb : state.compassBlips) {
                if (cb.sprite != 8 && cb.isTracked &&
                    ((cb.worldX - wpX) * (cb.worldX - wpX) + (cb.worldY - wpY) * (cb.worldY - wpY) < 42.0f * 42.0f)) {
                    anyNonWpTrackedByWp = true;
                    break;
                }
            }
            if (anyNonWpTrackedByWp) {
                state.compassBlips.erase(
                    std::remove_if(state.compassBlips.begin(), state.compassBlips.end(),
                        [](const CompassBlip& cb) { return cb.sprite == 8; }),
                    state.compassBlips.end());
            }
        }
    }

    void PopulateWeaponWheelUnsafe(uint32_t ped, bool syncActiveToEquipped) {
        uint32_t prevSlotWep[8];
        for (int i = 0; i < 8; ++i) {
            prevSlotWep[i] = 0xFFFFFFFF;
            if (!wheelSlots[i].weapons.empty()) {
                int idx = std::max(0, std::min(wheelSlots[i].activeIdx, static_cast<int>(wheelSlots[i].weapons.size()) - 1));
                prevSlotWep[i] = wheelSlots[i].weapons[idx].id;
            }
            wheelSlots[i].weapons.clear();
        }

        bool foundEquipped = false;
        auto checkAdd = [&](int slot, uint32_t wid) {
            if (cfg.enableTrunkStash && wid != 0 && (wid == trunkLongArmId || wid == trunkSidearmId)) return; // Exact weapon stashed in car trunk!
            bool has = (wid == 0) || (state.weaponId == wid);
            if (!has && natives.hasCharGotWeapon) {
                has = natives.Invoke<uint32_t>(natives.hasCharGotWeapon, ped, wid) != 0;
            }
            if (has) {
                WheelSlotWeapon w{};
                w.id = wid;
                QueryAccurateAmmoUnsafe(ped, wid, w.ammoTotal, w.ammoClip);
                wheelSlots[slot].weapons.push_back(w);
                if (wid == state.weaponId) foundEquipped = true;
            }
        };

        checkAdd(0, 7);  checkAdd(0, 9);  checkAdd(0, 24); checkAdd(0, 27);
        checkAdd(1, 12); checkAdd(1, 13); checkAdd(1, 29); checkAdd(1, 30);
        checkAdd(2, 0);  checkAdd(2, 3);  checkAdd(2, 1);  checkAdd(2, 2); checkAdd(2, 26);
        checkAdd(3, 46); checkAdd(3, 4);  checkAdd(3, 5);  checkAdd(3, 25); checkAdd(3, 33);
        checkAdd(4, 18); checkAdd(4, 21);
        checkAdd(5, 16); checkAdd(5, 17); checkAdd(5, 32);
        checkAdd(6, 14); checkAdd(6, 15); checkAdd(6, 31);
        checkAdd(7, 10); checkAdd(7, 11); checkAdd(7, 22); checkAdd(7, 23); checkAdd(7, 28);

        if (!foundEquipped && state.weaponId != 0) {
            WheelSlotWeapon w{};
            w.id = state.weaponId;
            QueryAccurateAmmoUnsafe(ped, state.weaponId, w.ammoTotal, w.ammoClip);
            wheelSlots[3].weapons.push_back(w);
        }

        for (int i = 0; i < 8; ++i) {
            if (wheelSlots[i].weapons.empty()) {
                wheelSlots[i].activeIdx = 0;
                continue;
            }
            if (syncActiveToEquipped) {
                wheelSlots[i].activeIdx = 0;
                for (size_t k = 0; k < wheelSlots[i].weapons.size(); ++k) {
                    if (wheelSlots[i].weapons[k].id == state.weaponId) {
                        wheelSlots[i].activeIdx = static_cast<int>(k);
                        break;
                    }
                }
            } else {
                int matched = -1;
                for (size_t k = 0; k < wheelSlots[i].weapons.size(); ++k) {
                    if (wheelSlots[i].weapons[k].id == prevSlotWep[i]) {
                        matched = static_cast<int>(k);
                        break;
                    }
                }
                if (matched >= 0) {
                    wheelSlots[i].activeIdx = matched;
                } else if (wheelSlots[i].activeIdx >= static_cast<int>(wheelSlots[i].weapons.size())) {
                    wheelSlots[i].activeIdx = 0;
                }
            }
        }
    }

    void ApplyWheelSelectionSEH(uint32_t ped, uint32_t weaponId) {
        __try {
            if (natives.setCurrentCharWeapon && ped != 0) {
                natives.InvokeVoid(natives.setCurrentCharWeapon, ped, weaponId, 1u);
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }

    void SetTimeScaleSEH(float scale) {
        __try {
            if (natives.setTimeScale) {
                natives.InvokeVoid(natives.setTimeScale, scale);
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }

    void PollGameStateSEH(float dt) {
        __try {
            PollGameStateUnsafe(dt);
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            state.visible = false;
        }
    }

    void PushDamageArc(float worldBearingDeg, bool isArmorHit, float dmgAmount) {
        float inten = Clamp01(0.55f + dmgAmount * 2.2f);
        for (auto& arc : damageArcs) {
            if (arc.isArmorHit == isArmorHit && std::fabs(AngleDeltaDeg(arc.worldBearingDeg, worldBearingDeg)) < 24.0f) {
                arc.worldBearingDeg = worldBearingDeg;
                arc.intensity       = std::max(arc.intensity, inten);
                arc.timer           = arc.duration;
                return;
            }
        }
        if (damageArcs.size() >= 6) {
            damageArcs.erase(damageArcs.begin());
        }
        DamageArc arc{};
        arc.worldBearingDeg = worldBearingDeg;
        arc.isArmorHit      = isArmorHit;
        arc.intensity       = inten;
        arc.duration        = 0.95f;
        arc.timer           = arc.duration;
        damageArcs.push_back(arc);
    }

    void UpdateDeathArrestOverlay(float dt, bool isWasted, bool isBusted, bool screenFadedOut, bool screenFadingOut) {
        if (!cfg.showWastedBusted) {
            deathKind = DeathArrestKind::None;
            deathElapsed = 0.0f;
            deathOverlayAlpha = 0.0f;
            deathTextAlpha = 0.0f;
            return;
        }

        if (isWasted || isBusted) {
            DeathArrestKind target = isBusted ? DeathArrestKind::Busted : DeathArrestKind::Wasted;
            if (deathKind != target) {
                deathKind         = target;
                deathElapsed      = 0.0f;
                deathOverlayAlpha = 0.0f;
                deathTextAlpha    = 0.0f;
            } else {
                deathElapsed += dt;
            }

            // Phase 1 (0.00s .. 0.72s): Let GTA IV's screen turn greyscale in slow-mo first!
            // Phase 2 (0.72s+): Slam in the blue/red filmic color grade + giant Pricedown text!
            // Phase 3 (fading to black for hospital/precinct respawn): Smoothly fade out!
            constexpr float kGreyDelaySec = 0.72f;
            if (screenFadingOut || screenFadedOut) {
                float fadeOut = 1.0f - std::exp(-8.5f * dt);
                deathOverlayAlpha = Lerp(deathOverlayAlpha, 0.0f, fadeOut);
                deathTextAlpha    = Lerp(deathTextAlpha,    0.0f, fadeOut);
            } else if (deathElapsed >= kGreyDelaySec) {
                float tOv  = Clamp01((deathElapsed - kGreyDelaySec) / 0.36f);
                float tTxt = Clamp01((deathElapsed - (kGreyDelaySec + 0.04f)) / 0.22f);
                // Smooth cubic ease-out for cinematic punch
                float easeOv  = 1.0f - (1.0f - tOv)  * (1.0f - tOv)  * (1.0f - tOv);
                float easeTxt = 1.0f - (1.0f - tTxt) * (1.0f - tTxt) * (1.0f - tTxt);
                deathOverlayAlpha = std::max(deathOverlayAlpha, easeOv);
                deathTextAlpha    = std::max(deathTextAlpha,    easeTxt);
            }
        } else {
            if (deathKind != DeathArrestKind::None) {
                float fadeOut = 1.0f - std::exp(-10.0f * dt);
                deathOverlayAlpha = Lerp(deathOverlayAlpha, 0.0f, fadeOut);
                deathTextAlpha    = Lerp(deathTextAlpha,    0.0f, fadeOut);
                if (deathOverlayAlpha <= 0.01f && deathTextAlpha <= 0.01f) {
                    deathKind         = DeathArrestKind::None;
                    deathElapsed      = 0.0f;
                    deathOverlayAlpha = 0.0f;
                    deathTextAlpha    = 0.0f;
                }
            }
        }
    }

    void PollGameStateUnsafe(float dt) {
        pauseMenuOpen = false;
        if (!natives.initialized || !natives.IsPlayerSafe()) {
            state.visible = false;
            UpdateDeathArrestOverlay(dt, false, false, true, true);
            return;
        }
        if (natives.isPauseMenuActive && natives.Invoke<uint32_t>(natives.isPauseMenuActive) != 0) {
            pauseMenuOpen = true;
            state.visible = false;
            return;
        }

        // Check Wasted (CPlayerInfo+0x4E8 == 3) & Busted (CPlayerInfo+0x4E8 == 4) BEFORE the radar-hidden gate!
        // GTA IV hides the radar during death/arrest, so checking here ensures the Wasted/Busted overlay always triggers!
        bool screenFadedOut  = natives.isScreenFadedOut  && (natives.Invoke<uint32_t>(natives.isScreenFadedOut)  != 0);
        bool screenFadingOut = natives.isScreenFadingOut && (natives.Invoke<uint32_t>(natives.isScreenFadingOut) != 0);
        int32_t pState = natives.GetPlayerStateSEH();
        bool isWasted  = (pState == 3);
        bool isBusted  = (pState == 4);
        if (!isWasted && !isBusted && natives.isPlayerDead && natives.getPlayerId) {
            uint32_t pid = natives.Invoke<uint32_t>(natives.getPlayerId);
            isWasted = (natives.Invoke<uint32_t>(natives.isPlayerDead, pid) != 0);
        }
        UpdateDeathArrestOverlay(dt, isWasted, isBusted, screenFadedOut, screenFadingOut);
        if (isWasted || isBusted) {
            state.visible = false; // Hide normal HUD chrome cleanly during Wasted / Busted!
            return;
        }

        if (screenFadedOut) {
            state.visible = false;
            return;
        }
        if (natives.hasCutsceneFinished && natives.Invoke<uint32_t>(natives.hasCutsceneFinished) == 0) {
            state.visible = false;
            return;
        }

        uint32_t playerId = natives.Invoke<uint32_t>(natives.getPlayerId);
        uint32_t ped = 0;
        natives.InvokeVoid(natives.getPlayerChar, playerId, &ped);
        if (ped == 0) {
            state.visible = false;
            return;
        }
        state.playerPed = ped;

        // Check Sniper Scope state BEFORE radar visibility gate so descoping ALWAYS restores the HUD immediately!
        uint32_t curWepChk = 0;
        if (natives.getCurrentCharWeapon) natives.InvokeVoid(natives.getCurrentCharWeapon, ped, &curWepChk);
        float curFovChk = 45.0f;
        if (natives.getGameCam && natives.getCamFov) {
            int32_t cam = 0;
            natives.InvokeVoid(natives.getGameCam, &cam);
            if (cam != 0) natives.InvokeVoid(natives.getCamFov, cam, &curFovChk);
        }
        bool isSniperScopedNow = (curWepChk == 16 || curWepChk == 17) && (curFovChk > 2.0f && curFovChk < 34.0f);
        if (isSniperScopedNow) {
            wasSniperScoped = true;
            state.visible = false;
            return;
        }
        if (wasSniperScoped) {
            // Just descoped from sniper! Give 2.5s grace & reset stale radar tick so HUD returns immediately!
            wasSniperScoped    = false;
            sniperDescopeGrace = 2.5f;
            lastRadarDrawnTick = renderTick;
        }
        if (sniperDescopeGrace > 0.0f) {
            sniperDescopeGrace = std::max(0.0f, sniperDescopeGrace - dt);
        } else if (radarEverCaptured && (renderTick - lastRadarDrawnTick) > 6) {
            state.visible = false;
            return;
        }

        if (natives.isCharDead && natives.Invoke<uint32_t>(natives.isCharDead, ped) != 0) {
            state.healthNorm = 0.0f;
        } else {
            uint32_t hp = 200;
            natives.InvokeVoid(natives.getCharHealth, ped, &hp);
            state.healthNorm = (hp <= 100) ? 0.0f : Clamp01(static_cast<float>(hp - 100) / 100.0f);
        }

        uint32_t arm = 0;
        natives.InvokeVoid(natives.getCharArmour, ped, &arm);
        state.armorNorm = Clamp01(static_cast<float>(arm) / 100.0f);

        float px = 0, py = 0, pz = 0;
        if (natives.getCharCoordinates) {
            natives.InvokeVoid(natives.getCharCoordinates, ped, &px, &py, &pz);
            state.pos = { px, py, pz };
        }

        // Directional Damage Arc trigger (reads exact shooter coordinates from CPed::m_pLastDamageEntity!)
        if (prevDmgHealth < 0.0f) {
            prevDmgHealth = state.healthNorm;
            prevDmgArmor  = state.armorNorm;
        } else {
            float hpDrop  = prevDmgHealth - state.healthNorm;
            float armDrop = prevDmgArmor  - state.armorNorm;
            if (cfg.showDamageArcs && (hpDrop > 0.005f || armDrop > 0.005f)) {
                lastCombatTimer = 6.0f;
                GTA4::Vec3 atkPos{};
                if (natives.GetLastAttackerPosSEH(ped, atkPos)) {
                    float dx = atkPos.x - state.pos.x;
                    float dy = atkPos.y - state.pos.y;
                    float dist = std::sqrt(dx * dx + dy * dy);
                    if (dist > 0.25f && dist < 450.0f) {
                        float bear = NormalizeDeg(std::atan2(dx, dy) * (180.0f / UI::kPi));
                        bool isArm = (armDrop > hpDrop);
                        PushDamageArc(bear, isArm, std::max(hpDrop, armDrop));
                    }
                }
                if (natives.clearCharLastDamageEnt) {
                    natives.InvokeVoid(natives.clearCharLastDamageEnt, ped);
                }
            }
            prevDmgHealth = state.healthNorm;
            prevDmgArmor  = state.armorNorm;
        }

        uint32_t wanted = 0;
        if (natives.storeWantedLevel) natives.InvokeVoid(natives.storeWantedLevel, playerId, &wanted);
        state.wantedLevel = std::min<uint32_t>(wanted, 6);

        // Live In-Game Clock (GET_TIME_OF_DAY)
        if (natives.getTimeOfDay) {
            int32_t h = 12, m = 0;
            natives.InvokeVoid(natives.getTimeOfDay, &h, &m);
            if (h >= 0 && h < 24 && m >= 0 && m < 60) {
                state.clockHour = h;
                state.clockMin  = m;
            }
        }

        // Live LCPD Dispatch telemetry (SPOTTED vs EVADING; unit pool scans run safely on Real Script Thread!)
        if (state.wantedLevel > 0) {
            state.wantedEvading = natives.playerHasGreyedOutStars &&
                (natives.Invoke<uint32_t>(natives.playerHasGreyedOutStars, playerId) != 0);
        } else {
            state.wantedEvading     = false;
            state.policeGroundUnits = 0;
            state.policeAirUnits    = 0;
            policeUnitCount         = 0;
        }
        prevWantedLevel = state.wantedLevel;

        int32_t cash = 0;
        if (natives.storeScore) natives.InvokeVoid(natives.storeScore, playerId, &cash);
        if (lastCash != -1 && cash != lastCash) {
            cashTimer = 6.0f;
            if (cfg.showCashDeltas) {
                int32_t diff = cash - lastCash;
                if (diff != 0) {
                    SrwTryGuard lk(feedLock);
                    if (lk.locked) {
                        if (cashDeltas.size() >= 7) cashDeltas.erase(cashDeltas.begin());
                        CashDeltaPopup p{};
                        p.delta    = diff;
                        p.timer    = 2.8f;
                        p.duration = 2.8f;
                        p.icon     = FeedIconKind::Wallet;
                        cashDeltas.push_back(std::move(p));
                    }
                }
            }
        }
        lastCash = cash;
        state.cash = cash;

        float charGtaH = 0.0f;
        if (natives.getCharHeading) {
            natives.InvokeVoid(natives.getCharHeading, ped, &charGtaH);
        }
        state.charHeadingDeg = GtaHeadingToCompass(charGtaH);

        // Live Game Camera (Heading + Position + Pitch/Roll/Yaw + FOV for 3D Turn Signs!)
        float gtaHeading = charGtaH;
        state.camValid = false;
        if (natives.getGameCam && natives.getCamRot) {
            int32_t cam = 0;
            natives.InvokeVoid(natives.getGameCam, &cam);
            if (cam != 0) {
                float rx = 0, ry = 0, rz = 0;
                natives.InvokeVoid(natives.getCamRot, cam, &rx, &ry, &rz);
                gtaHeading = rz;
                state.camPitchDeg = rx;
                state.camRollDeg  = ry;
                state.camYawDeg   = rz;

                if (natives.getCamPos) {
                    float cx = 0, cy = 0, cz = 0;
                    natives.InvokeVoid(natives.getCamPos, cam, &cx, &cy, &cz);
                    state.camPos = { cx, cy, cz };
                    state.camValid = true;
                }
                if (natives.getCamFov) {
                    float fov = 45.0f;
                    natives.InvokeVoid(natives.getCamFov, cam, &fov);
                    if (fov > 15.0f && fov < 130.0f) state.camFovDeg = fov;
                }
            }
        }
        state.headingDeg = GtaHeadingToCompass(gtaHeading);

        bool inCar = natives.isCharInAnyCar && (natives.Invoke<uint32_t>(natives.isCharInAnyCar, ped) != 0);
        state.inVehicle = false;
        currentVehHandle = 0;
        currentVehModel  = 0;
        if (inCar && natives.getCarCharIsUsing) {
            uint32_t veh = 0;
            natives.InvokeVoid(natives.getCarCharIsUsing, ped, &veh);
            if (veh != 0 && (!natives.doesVehicleExist || natives.Invoke<uint32_t>(natives.doesVehicleExist, veh) != 0)) {
                state.inVehicle  = true;
                currentVehHandle = veh;
                if (veh != lastDrivenVehHandle) {
                    lastDrivenVehHandle = veh;
                    lastVehEngineOff    = false;
                    lastVehTrunkOpen    = false;
                }
                float spd = 0.0f;
                if (natives.getCarSpeed) natives.InvokeVoid(natives.getCarSpeed, veh, &spd);
                state.speedMs = std::max(0.0f, spd);

                if (natives.getEngineHealth) {
                    float eh = natives.Invoke<float>(natives.getEngineHealth, veh);
                    state.engineHealthNorm = Clamp01(eh / 1000.0f);
                }
                if (natives.getCarHealth) {
                    uint32_t bh = 1000;
                    natives.InvokeVoid(natives.getCarHealth, veh, &bh);
                    state.bodyHealthNorm = Clamp01(static_cast<float>(bh) / 1000.0f);
                }
                if (natives.getCarModel) {
                    uint32_t modelHash = 0;
                    natives.InvokeVoid(natives.getCarModel, veh, &modelHash);
                    currentVehModel    = modelHash;
                    lastDrivenVehModel = modelHash;
                    const auto& db = GetVehicleDatabase();
                    auto it = db.find(modelHash);
                    if (it != db.end()) {
                        state.vehicleMake = it->second.make;
                        state.vehicleName = it->second.name;
                        state.vehicleCat  = it->second.category;
                    } else {
                        state.vehicleMake = "VEHICLE";
                        state.vehicleName = "UNKNOWN";
                        state.vehicleCat  = "CAR";
                    }
                }
            }
        }

        if (!state.inVehicle && hasPrevPos && dt > 0.0005f) {
            float dx = state.pos.x - prevPos.x;
            float dy = state.pos.y - prevPos.y;
            float footSpeed = std::sqrt(dx * dx + dy * dy) / dt;
            bool sprintKey = (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0 || (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0;
            if (footSpeed > 4.2f && footSpeed < 16.0f && sprintKey) {
                float drainDiv = 1.0f + cfg.permStaminaBonus;
                state.staminaNorm = Clamp01(state.staminaNorm - (dt * 0.12f) / drainDiv);
            } else {
                float regenMul = 1.0f + cfg.permStaminaBonus * 0.65f;
                state.staminaNorm = Clamp01(state.staminaNorm + dt * 0.18f * regenMul);
            }
        } else if (state.inVehicle) {
            float regenMul = 1.0f + cfg.permStaminaBonus * 0.65f;
            state.staminaNorm = Clamp01(state.staminaNorm + dt * 0.25f * regenMul);
        }
        prevPos = state.pos;
        hasPrevPos = true;

        if (natives.getCurrentCharWeapon) {
            uint32_t wep = 0;
            natives.InvokeVoid(natives.getCurrentCharWeapon, ped, &wep);
            state.weaponId = wep;
            QueryAccurateAmmoUnsafe(ped, wep, state.ammoTotal, state.ammoClip);
            // Zero-overhead ammo pickup alert on equipped weapon (zero extra native calls!)
            if (wep > 0 && wep < 48 && wep != 46 && !IsMeleeWeapon(wep)) {
                if (pickupOwned[wep] && state.ammoTotal > pickupAmmo[wep]) {
                    ShowToast(GetAmmoPickupLabel(wep), UI::RGBA(248, 250, 255, 255), 2.8f, FeedIconKind::None);
                }
                pickupOwned[wep] = true;
                pickupAmmo[wep]  = state.ammoTotal;
            }
        }

        state.hasWaypoint = false;
        if (natives.getFirstBlipInfoId && natives.getBlipCoords) {
            int32_t wpBlip = natives.Invoke<int32_t>(natives.getFirstBlipInfoId, 8);
            if (wpBlip != 0) {
                GTA4::Vec3 wp{ 0, 0, 0 };
                natives.InvokeVoid(natives.getBlipCoords, wpBlip, &wp);
                if (std::fabs(wp.x) > 0.1f || std::fabs(wp.y) > 0.1f) {
                    state.hasWaypoint = true;
                    state.waypointPos = wp;
                    float dx = wp.x - state.pos.x;
                    float dy = wp.y - state.pos.y;
                    state.waypointDist = std::sqrt(dx * dx + dy * dy);
                    state.waypointBearing = NormalizeDeg(std::atan2(dx, dy) * (180.0f / UI::kPi));
                }
            }
        }

        UpdateTurnByTurnGps();

        // Radio station + live ZiT song & artist polling (~5Hz, or instantly on car entry / radio switch!)
        bool switchingNow = (renderTick >= lastRadioSwitchTick) && ((renderTick - lastRadioSwitchTick) <= 3);
        radioPollAccum += dt;
        if (radioPollAccum >= 0.20f || (state.inVehicle != prevInVehicle) || switchingNow) {
            radioPollAccum = 0.0f;
            PollRadioStateUnsafe();
        }
        if (state.inVehicle) {
            if (prevSwitchRadioIdx != -2 && state.radio.stationIdx != prevSwitchRadioIdx && state.inVehicle == prevInVehicle) {
                radioSwitchHold = std::max(radioSwitchHold, 2.0f);
            }
            prevSwitchRadioIdx = state.radio.stationIdx;
        } else {
            prevSwitchRadioIdx = -2;
            radioSwitchHold    = 0.0f;
        }

        locPollAccum += dt;
        if (locPollAccum >= 0.2f) {
            locPollAccum = 0.0f;
            if (natives.findStreetNameAtPos && natives.getStringFromHashKey) {
                uint32_t h1 = 0, h2 = 0;
                natives.InvokeVoid(natives.findStreetNameAtPos, state.pos.x, state.pos.y, state.pos.z, &h1, &h2);
                if (h1 != 0) {
                    const char* s = natives.Invoke<const char*>(natives.getStringFromHashKey, h1);
                    if (s && s[0]) state.streetName = s;
                }
            }
            if (natives.getNameOfZone) {
                const char* rawZone = natives.Invoke<const char*>(natives.getNameOfZone, state.pos.x, state.pos.y, state.pos.z);
                if (rawZone && rawZone[0]) {
                    std::string resolved;
                    if (natives.getStringFromTextFile) {
                        const char* loc = natives.Invoke<const char*>(natives.getStringFromTextFile, rawZone);
                        if (loc && loc[0] && std::strstr(loc, "NULL") == nullptr && std::strcmp(loc, rawZone) != 0) {
                            resolved = loc;
                        }
                    }
                    if (resolved.empty()) resolved = LookupFriendlyZone(rawZone);
                    state.zoneName = resolved;
                }
            }
        }

        blipPollAccum += dt;
        // Compass blips are populated safely on the Real Script Thread in RefreshWorldMapDataUnsafe()!
        // Snapshot here (non-blocking) to avoid ANY concurrent GET_FIRST/NEXT_BLIP_INFO_ID race crashes!
        if (blipPollAccum >= 0.08f) {
            blipPollAccum = 0.0f;
            SnapshotWorldMapForRender();
        }

        if (wheelOpen) {
            PopulateWeaponWheelUnsafe(ped, false);
        }

        // v11/v12: GTA 6 Heat & Evidence, Fuel, Focus & Kills, Passive Partial Regen, Personal Car & Weather
        UpdateHeatAndEvidenceUnsafe(dt, playerId);
        UpdateFuelSystemUnsafe(dt, playerId);
        UpdateFocusAndKillsUnsafe(dt, ped);
        UpdatePassiveRegenAndPersonalCarUnsafe(dt, playerId, ped);

        // Live Weather & Wet-Road Awareness polling (2Hz, isolated SEH so it can never abort HUD polling!)
        if (cfg.enableWeatherAlerts && natives.getCurrentWeather) {
            weatherPollAccum += dt;
            if (weatherPollAccum >= 0.5f) {
                weatherPollAccum = 0.0f;
                int32_t w = GetCurrentWeatherSEH();
                if (w >= 0 && w <= 12) {
                    bool isAlertW  = (w == 4 || w == 5 || w == 6 || w == 7);
                    bool wasAlertW = (currentWeather == 4 || currentWeather == 5 || currentWeather == 6 || currentWeather == 7);
                    currentWeather = w;
                    if (isAlertW && (!wasAlertW || prevAlertWeather != w)) {
                        weatherNotifTimer = 6.5f;
                        prevAlertWeather  = w;
                    } else if (!isAlertW) {
                        prevAlertWeather = -1;
                    }
                }
            }
        }

        state.valid = true;
        state.visible = true;
    }

    int32_t GetCurrentWeatherSEH() const {
        if (!natives.getCurrentWeather) return -1;
        __try {
            int32_t w = -1;
            natives.InvokeVoid(natives.getCurrentWeather, &w);
            return w;
        } __except (EXCEPTION_EXECUTE_HANDLER) {
            return -1;
        }
    }

    // =========================================================================
    // v11: GTA 6 HEAT & EVIDENCE SYSTEM + SWITCH-CAR EVASION
    // =========================================================================
    void UpdateHeatAndEvidenceUnsafe(float dt, uint32_t playerId) {
        if (vehSwapCooldown > 0.0f)   vehSwapCooldown   = std::max(0.0f, vehSwapCooldown - dt);
        if (vehSwapToastTimer > 0.0f) vehSwapToastTimer = std::max(0.0f, vehSwapToastTimer - dt);

        if (state.wantedLevel == 0) {
            heatEvidVehicle  = false;
            heatEvidArmed    = false;
            heatEvidVisualId = false;
            spottedVehHandle = 0;
            spottedVehModel  = 0;
            return;
        }

        bool spotted = !state.wantedEvading;
        if (spotted) {
            heatEvidVisualId = true;
            if (state.weaponId != 0 && !IsMeleeWeapon(state.weaponId)) {
                heatEvidArmed = true;
            }
            if (state.inVehicle && currentVehHandle != 0) {
                heatEvidVehicle  = true;
                spottedVehHandle = currentVehHandle;
                spottedVehModel  = currentVehModel;
            }
        } else {
            // Evading (greyed-out stars): if player switches to an unspotted car, clear VEHICLE evidence & drop 1 star!
            if (cfg.enableVehSwapEvade && heatEvidVehicle && state.inVehicle && currentVehHandle != 0 &&
                currentVehHandle != spottedVehHandle && currentVehModel != spottedVehModel) {
                heatEvidVehicle  = false;
                spottedVehHandle = 0;
                spottedVehModel  = 0;
                if (vehSwapCooldown <= 0.0f && state.wantedLevel >= 1) {
                    uint32_t newWanted = (state.wantedLevel > 1) ? (state.wantedLevel - 1) : 0;
                    pendingWantedLevel.store(static_cast<int>(newWanted), std::memory_order_relaxed);
                    vehSwapCooldown   = 15.0f;
                    ShowToast("Vehicle Swapped | Heat Reduced", UI::RGBA(248, 250, 255, 255), 3.4f);
                }
            }
        }
    }

    // =========================================================================
    // v11: GTA 6 CONTEXTUAL VEHICLE FUEL SYSTEM + EXACT LIBERTY CITY GAS STATIONS
    //      Extracted directly from GTA IV's map .wpl files (all 42 pumps -> 12 stations!)
    // =========================================================================
    static const GasStationInfo* GetGasStations(int& outCount) {
        static const GasStationInfo kStations[] = {
            {  1454.2f,  1711.7f,  15.9f, "RON GAS - BOHAN" },
            {   774.1f,   195.4f,   5.2f, "RON GAS - BOABO" },
            {  1129.3f,  -359.8f,  18.1f, "RON GAS - HOVE BEACH" },
            {  1771.5f,   837.3f,  15.6f, "RON GAS - AIRPORT" },
            {  1331.3f,   899.7f,  12.9f, "RON GAS - STEINWAY" },
            {  1124.0f,   329.5f,  29.0f, "RON GAS - CERVEZA HEIGHTS" },
            { -1312.8f,  1735.3f,  26.9f, "RON GAS - WESTDYKE" },
            { -1316.6f,   273.4f,   9.8f, "RON GAS - ACTER" },
            { -1390.7f,    29.5f,   6.1f, "RON GAS - TUDOR" },
            {  -479.8f,  -209.5f,   7.0f, "RON GAS - PURGATORY" },
            {  -434.8f,   -19.2f,   9.2f, "RON GAS - WESTMINSTER" },
            {   108.6f,  1136.1f,  13.8f, "TERROIL - LANCASTER" }
        };
        outCount = static_cast<int>(sizeof(kStations) / sizeof(kStations[0]));
        return kStations;
    }

    void UpdateFuelSystemUnsafe(float dt, uint32_t playerId) {
        isRefueling    = false;
        isRepairing    = false;
        fuelOutStalled = false;
        if (!cfg.enableFuelSystem || !state.inVehicle || currentVehHandle == 0) {
            nearGasStation   = false;
            gasServicesOpen  = false;
            gasPumpPollAccum = 0.3f;
            return;
        }

        auto it = vehicleFuelMap.find(currentVehHandle);
        if (it == vehicleFuelMap.end()) {
            if (vehicleFuelMap.size() >= 64) vehicleFuelMap.clear();
            // Deterministic realistic starting fuel (48% - 92%) per vehicle handle
            uint32_t seed = (currentVehHandle * 2654435761u) ^ (currentVehModel * 40503u);
            float startFuel = 0.48f + static_cast<float>(seed % 45u) * 0.01f;
            it = vehicleFuelMap.emplace(currentVehHandle, startFuel).first;
        }

        float& fuel = it->second;

        // Check BOTH exact extracted Liberty City gas stations (22m 2D) AND live gas pump props (14m)!
        gasPumpPollAccum += dt;
        if (gasPumpPollAccum >= 0.18f) {
            gasPumpPollAccum = 0.0f;
            bool foundPump = false;
            int stCount = 0;
            const GasStationInfo* stations = GetGasStations(stCount);
            for (int i = 0; i < stCount; ++i) {
                float dx = state.pos.x - stations[i].x;
                float dy = state.pos.y - stations[i].y;
                float dz = std::fabs(state.pos.z - stations[i].z);
                if ((dx * dx + dy * dy) < (22.0f * 22.0f) && dz < 8.0f) {
                    foundPump       = true;
                    nearStationName = stations[i].name;
                    nearStationPos  = { stations[i].x, stations[i].y, stations[i].z + 1.6f };
                    break;
                }
            }
            if (!foundPump && natives.doesObjectOfTypeExist) {
                for (int i = 0; i < 4; ++i) {
                    if (natives.Invoke<uint32_t>(natives.doesObjectOfTypeExist,
                        state.pos.x, state.pos.y, state.pos.z, 14.0f, gasPumpHashes[i]) != 0) {
                        foundPump = true;
                        break;
                    }
                }
            }
            nearGasStation = foundPump;
        }

        // GTA 6 Gas Station SERVICES: collapsed "[E] : SERVICES" -> expanded vertical nodes "REFILL" / "REPAIR"!
        if (nearGasStation && state.speedMs < 5.5f) {
            HWND fg = GetForegroundWindow();
            DWORD fgPid = 0;
            if (fg) GetWindowThreadProcessId(fg, &fgPid);
            bool focused = (fgPid == GetCurrentProcessId());
            if (focused && !wheelOpen && !worldMap.isOpen) {
                bool eDown  = (GetAsyncKeyState(cfg.refuelKey) & 0x8000) != 0;
                bool upDown = ((GetAsyncKeyState(VK_UP) & 0x8000) != 0) || ((GetAsyncKeyState('Q') & 0x8000) != 0);
                bool dnDown = ((GetAsyncKeyState(VK_DOWN) & 0x8000) != 0) || ((GetAsyncKeyState('R') & 0x8000) != 0);
                bool eTap   = eDown && !interactEPrevDown;
                bool upTap  = upDown && !promptUpPrevDown;
                bool dnTap  = dnDown && !promptDownPrevDown;
                interactEPrevDown  = eDown;
                promptUpPrevDown   = upDown;
                promptDownPrevDown = dnDown;

                if (!gasServicesOpen) {
                    if (eTap) {
                        gasServicesOpen = true;
                        gasServiceIdx = (fuel < 0.995f) ? 0 : 1;
                        promptMouseDZ.store(0, std::memory_order_relaxed);
                        promptScrollAccum = 0;
                    }
                } else {
                    int nav = ConsumePromptNavStep(upTap, dnTap);
                    if (nav != 0) gasServiceIdx = (gasServiceIdx + 2 + nav) % 2;

                    if (gasServiceIdx == 1 && eTap) {
                        // One-Tap Full Pay 'N' Spray Repair (restores body deformation, engine, doors & dirt!)
                        float worstHp = std::min(state.engineHealthNorm, state.bodyHealthNorm);
                        if (worstHp < 0.995f) {
                            int32_t repairFee = std::max<int32_t>(50, static_cast<int32_t>(std::round((1.0f - worstHp) * 180.0f)));
                            if (state.cash >= repairFee) {
                                if (natives.addScore) natives.InvokeVoid(natives.addScore, playerId, -repairFee);
                                pendingFixCarHandle.store(currentVehHandle, std::memory_order_relaxed);
                                PlayHealChimeAsync(false);
                                char rBuf[64]{};
                                std::snprintf(rBuf, sizeof(rBuf), "VEHICLE REPAIRED (-$%d)", repairFee);
                                ShowToast(rBuf, UI::RGBA(98, 248, 192, 255), 2.8f);
                                gasServicesOpen = false;
                            } else {
                                ShowToast("NOT ENOUGH CASH FOR REPAIR", UI::RGBA(248, 92, 112, 255), 2.4f);
                            }
                        } else {
                            ShowToast("VEHICLE ALREADY AT 100%", UI::RGBA(185, 200, 215, 255), 2.0f);
                        }
                    } else if (eDown && !eTap && gasServiceIdx == 0 && fuel < 0.995f) {
                        // Separate REFILL service ONLY
                        isRefueling = true;
                        float addFuel = 0.28f * dt;
                        float actualAdd = std::min(addFuel, 1.0f - fuel);
                        fuel = Clamp01(fuel + actualAdd);
                        refuelCashAccum += actualAdd * 90.0f;
                        int32_t wholeCost = static_cast<int32_t>(refuelCashAccum);
                        if (wholeCost >= 1) {
                            refuelCashAccum -= static_cast<float>(wholeCost);
                            if (natives.addScore && state.cash >= wholeCost) {
                                natives.InvokeVoid(natives.addScore, playerId, -wholeCost);
                            }
                        }
                    }
                }
            }
        } else {
            gasServicesOpen = false;
        }

        // Fuel consumption (balanced: ~8-10 min of active driving per full tank at 1.0x)
        if (!isRefueling && fuel > 0.0f) {
            float burnRate = (0.00027f + state.speedMs * 0.000068f) * cfg.fuelDrainMul;
            fuel = std::max(0.0f, fuel - burnRate * dt);
        }

        // Stall engine cleanly at 0% fuel
        if (fuel <= 0.001f) {
            if (!prevFuelOutStalled) {
                ShowToast("Out of Fuel", UI::RGBA(255, 198, 204, 255), 3.4f);
            }
            fuelOutStalled     = true;
            prevFuelOutStalled = true;
            if (natives.setCarEngineOn) {
                natives.InvokeVoid(natives.setCarEngineOn, currentVehHandle, 0, 1);
            }
        } else {
            prevFuelOutStalled = false;
        }

        currentFuelNorm = fuel;
    }

    // =========================================================================
    // v11: GTA 6 FOCUS ABILITY (COMBAT SLOW-MO + OUT-OF-COMBAT SCANNER) & KILLS
    // =========================================================================
    void UpdateFocusAndKillsUnsafe(float dt, uint32_t ped) {
        if (lastCombatTimer > 0.0f) lastCombatTimer = std::max(0.0f, lastCombatTimer - dt);
        if (killFlashTimer > 0.0f)  killFlashTimer  = std::max(0.0f, killFlashTimer - dt);

        HWND fg = GetForegroundWindow();
        DWORD fgPid = 0;
        if (fg) GetWindowThreadProcessId(fg, &fgPid);
        bool focused = (fgPid == GetCurrentProcessId());

        bool aiming   = focused && ((GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0) && state.weaponId != 0;
        bool shooting = natives.isCharShooting && (natives.Invoke<uint32_t>(natives.isCharShooting, ped) != 0);
        if (aiming || shooting || state.wantedLevel > 0) {
            lastCombatTimer = std::max(lastCombatTimer, aiming || shooting ? 4.5f : 1.5f);
        }
        focusInCombat = (aiming || shooting || state.wantedLevel > 0 || lastCombatTimer > 0.0f);

        // Toggle Focus on Caps Lock (or configured FocusKeyVK)
        if (cfg.enableFocus && focused && !wheelOpen) {
            bool fNow = (GetAsyncKeyState(cfg.focusKey) & 0x8000) != 0;
            if (fNow && !focusKeyDown) {
                if (!focusActive) {
                    if (!focusInCombat || focusNorm > 0.08f) {
                        focusActive = true;
                        focusTimer  = 5.0f;
                    }
                } else {
                    focusActive = false;
                }
            }
            focusKeyDown = fNow;
        } else {
            focusKeyDown = false;
            if (!cfg.enableFocus) focusActive = false;
        }

        // Drain in combat, free scanner out of combat, regen when inactive
        if (focusActive) {
            focusTimer = 4.5f;
            if (focusInCombat) {
                float fDrainDiv = 1.0f + cfg.permFocusBonus;
                focusNorm = std::max(0.0f, focusNorm - (cfg.focusDrainRate * dt) / fDrainDiv);
                if (focusNorm <= 0.005f) {
                    focusActive = false;
                }
            }
        } else {
            float fRegenMul = 1.0f + cfg.permFocusBonus * 0.65f;
            focusNorm = std::min(1.0f, focusNorm + cfg.focusRegenRate * fRegenMul * dt);
        }

        // Coordinate SET_TIME_SCALE cleanly with Weapon Wheel Slow-Mo!
        if (!wheelOpen) {
            if (focusActive && focusInCombat) {
                SetTimeScaleSEH(cfg.focusSlowMo);
                focusSlowMoApplied = true;
            } else if (focusSlowMoApplied) {
                SetTimeScaleSEH(1.0f);
                focusSlowMoApplied = false;
            }
        }

        // Poll CPedPool for Kill Confirmation Flash + Out-of-Combat Focus Scanner + RMB NPC Target Prompt + Active Witness
        // IMPORTANT: Only scan living peds (collectScanner) when Scanner, RMB-NPC, or an ACTIVE Witness actually needs it!
        bool rmbHeldOnFoot = focused && !state.inVehicle && !wheelOpen && ((GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0);
        bool needScanner   = cfg.enableFocus && focusActive && !focusInCombat;
        bool needNpcCheck  = cfg.showNpcPrompt && rmbHeldOnFoot;
        bool needWitness   = cfg.enableWitnessSystem && witnessActive;
        pedScanAccum += dt;
        if ((cfg.showKillMarker || needScanner || needNpcCheck || needWitness) && pedScanAccum >= ((needScanner || needNpcCheck || witnessActive) ? 0.08f : 0.16f)) {
            pedScanAccum = 0.0f;
            const void* killedPtrs[8]{};
            int killedCount = 0;
            int scanCount   = 0;
            GTA4::ScannedPedInfo tmpPeds[24]{};
            natives.ScanPedPoolSEH(ped, state.pos,
                cfg.showKillMarker || cfg.enableFocus || cfg.enableWitnessSystem, needScanner || needNpcCheck || needWitness,
                copPedHashes, 10,
                killedPtrs, 8, killedCount,
                tmpPeds, 24, scanCount);

            if (needScanner) {
                scannedPedCount = scanCount;
                for (int i = 0; i < scanCount; ++i) scannedPeds[i] = tmpPeds[i];
            } else {
                scannedPedCount = 0;
            }

            // Track active Witness live position (or clear if witness was killed/escaped)
            if (witnessActive) {
                bool foundW = false;
                for (int i = 0; i < scanCount; ++i) {
                    if (tmpPeds[i].ptr == witnessPtr) {
                        witnessPos = tmpPeds[i].pos;
                        foundW = true;
                        break;
                    }
                }
                if (!foundW) {
                    witnessActive = false;
                    witnessPtr = nullptr;
                    ShowToast("Stopped Witness", UI::RGBA(248, 250, 255, 255), 3.0f);
                }
            }

            // Check if holding RMB near a living ON-FOOT NPC roughly in front of the camera (skip peds in cars!)
            if (needNpcCheck) {
                float bestScore = 999.0f;
                bool  foundNpc  = false;
                bool  foundCop  = false;
                int   bestNpcIdx = -1;
                for (int i = 0; i < scanCount; ++i) {
                    if (tmpPeds[i].dist > 10.5f) continue;
                    float dx = tmpPeds[i].pos.x - state.pos.x;
                    float dy = tmpPeds[i].pos.y - state.pos.y;
                    float bear = NormalizeDeg(std::atan2(dx, dy) * (180.0f / UI::kPi));
                    float ang  = std::fabs(AngleDeltaDeg(bear, state.headingDeg));
                    if (ang <= 45.0f) {
                        float score = tmpPeds[i].dist + ang * 0.12f;
                        if (score < bestScore) {
                            bestScore  = score;
                            bestNpcIdx = i;
                        }
                    }
                }
                if (bestNpcIdx >= 0) {
                    bool pedInCar = (natives.isCharInAnyCar && natives.Invoke<uint32_t>(natives.isCharInAnyCar, tmpPeds[bestNpcIdx].handle) != 0);
                    if (!pedInCar) {
                        foundNpc = true;
                        foundCop = tmpPeds[bestNpcIdx].isCop;
                    }
                }
                npcTargetActive = foundNpc;
                npcTargetIsCop  = foundCop;
            } else {
                npcTargetActive = false;
                npcTargetIsCop  = false;
            }

            bool freshKill = false;
            for (int k = 0; k < killedCount; ++k) {
                const void* ptr = killedPtrs[k];
                bool seen = false;
                for (int j = 0; j < 64; ++j) {
                    if (countedDeadPeds[j] == ptr) { seen = true; break; }
                }
                if (!seen) {
                    countedDeadPeds[countedDeadHead] = ptr;
                    countedDeadHead = (countedDeadHead + 1) & 63;
                    freshKill = true;
                    bool isFirearm = (state.weaponId != 0 && !IsMeleeWeapon(state.weaponId) && state.weaponId != 4 && state.weaponId != 5 && state.weaponId != 25 && state.weaponId != 33 && state.weaponId != 46);
                    bool isSniper  = (state.weaponId == 16 || state.weaponId == 17 || state.weaponId == 32);
                    killWasHeadshot = isFirearm && (isSniper || aiming);
                    if (cfg.showKillMarker) killFlashTimer = killWasHeadshot ? 0.36f : 0.30f;
                    if (state.wantedLevel >= 3 && isFirearm) armorBreakTimer = 0.42f;
                    // GTA 6 Focus reward on kill (+18% Focus!)
                    if (cfg.enableFocus) {
                        focusNorm  = std::min(1.0f, focusNorm + 0.18f);
                        focusTimer = 4.5f;
                    }
                    if (witnessActive && ptr == witnessPtr) {
                        witnessActive = false;
                        witnessPtr = nullptr;
                        ShowToast("Stopped Witness", UI::RGBA(248, 250, 255, 255), 3.0f);
                    }
                }
            }

            // Spawn a live Witness if a street kill happens with 0 wanted stars (only scan peds on the exact frame a kill occurs!)
            if (freshKill && cfg.enableWitnessSystem && !witnessActive && state.wantedLevel == 0 && witnessCooldown <= 0.0f) {
                if (scanCount == 0) {
                    int dummyKills = 0;
                    natives.ScanPedPoolSEH(ped, state.pos, false, true, copPedHashes, 10, nullptr, 0, dummyKills, tmpPeds, 24, scanCount);
                }
                float bestD = 28.0f;
                int bestW = -1;
                for (int i = 0; i < scanCount; ++i) {
                    if (tmpPeds[i].isCop || tmpPeds[i].inCar || tmpPeds[i].dist < 3.0f || tmpPeds[i].dist > bestD) continue;
                    bestD = tmpPeds[i].dist;
                    bestW = i;
                }
                if (bestW >= 0) {
                    witnessActive   = true;
                    witnessPtr      = tmpPeds[bestW].ptr;
                    witnessPos      = tmpPeds[bestW].pos;
                    witnessMaxTime  = 7.5f;
                    witnessTimer    = witnessMaxTime;
                    witnessCooldown = 25.0f;
                }
            }
        } else {
            if (!needScanner) scannedPedCount = 0;
            if (!needNpcCheck) { npcTargetActive = false; npcTargetIsCop = false; }
        }

        // Update Heal Glow, Armor-Break, Store Robberies, Witness countdown, and Personal Car Trunk Stash (on foot)
        if (healGlowTimer > 0.0f)   healGlowTimer   = std::max(0.0f, healGlowTimer - dt);
        if (armorBreakTimer > 0.0f) armorBreakTimer = std::max(0.0f, armorBreakTimer - dt);
        if (witnessCooldown > 0.0f) witnessCooldown = std::max(0.0f, witnessCooldown - dt);
        for (int sIdx = 0; sIdx < kNumRobbableStores; ++sIdx) {
            if (storeCooldowns[sIdx] > 0.0f) storeCooldowns[sIdx] = std::max(0.0f, storeCooldowns[sIdx] - dt);
        }

        // Phase 2: Store & Diner Hold-Up Robberies (zero native overhead unless inside a shop aiming a firearm!)
        activeStoreIdx = -1;
        storeRobAiming = false;
        if (cfg.enableStoreRobbery && focused && !state.inVehicle && !wheelOpen && !worldMap.isOpen && !photoModeOpen) {
            struct RobStore { float x, y, z; const char* name; int32_t minCash, maxCash; };
            static const RobStore kStores[kNumRobbableStores] = {
                {  -159.0f,   273.0f, 15.0f, "BURGER SHOT",     210, 380 }, // Star Junction
                {  1228.0f,   474.0f, 29.0f, "BURGER SHOT",     185, 340 }, // Beechwood City
                {  -328.0f,  1576.0f, 21.0f, "BURGER SHOT",     195, 350 }, // Northwood
                { -1181.0f,  1130.0f, 19.0f, "BURGER SHOT",     190, 345 }, // Leftwood
                {  -164.0f,   119.0f, 15.0f, "CLUCKIN' BELL",   220, 410 }, // Star Junction
                {   903.0f,  -499.0f, 16.0f, "69TH ST. DINER",  180, 320 }, // Hove Beach
                {   877.0f,  -416.0f, 16.0f, "RUSSIAN SHOP",    240, 420 }, // Hove Beach
                {  -118.0f,   942.0f, 15.0f, "MODO BOUTIQUE",   280, 460 }, // North Holland
                {   -90.0f,   765.0f, 15.0f, "PERSEUS",         320, 520 }, // Middle Park East
                {  1075.0f,  -460.0f, 16.0f, "TW@ INTERNET",    160, 290 }, // Outlook
                {  -579.0f,   757.0f, 15.0f, "TW@ INTERNET",    175, 310 }  // Northwood / Varsity
            };
            bool hasGun = (state.weaponId != 0 && !IsMeleeWeapon(state.weaponId) && state.weaponId != 46);
            if (hasGun) {
                for (int si = 0; si < kNumRobbableStores; ++si) {
                    if (storeCooldowns[si] > 0.0f) continue;
                    float dx = state.pos.x - kStores[si].x;
                    float dy = state.pos.y - kStores[si].y;
                    float dz = std::fabs(state.pos.z - kStores[si].z);
                    if ((dx * dx + dy * dy) < (14.0f * 14.0f) && dz < 4.5f) {
                        activeStoreIdx = si;
                        activeStorePos = { kStores[si].x, kStores[si].y, kStores[si].z + 1.1f };
                        if (aiming) {
                            storeRobAiming = true;
                            storeRobProgress = Clamp01(storeRobProgress + dt / 3.2f);
                            if (storeRobProgress >= 0.999f) {
                                storeRobProgress = 0.0f;
                                storeCooldowns[si] = 180.0f;
                                int32_t span = std::max<int32_t>(1, kStores[si].maxCash - kStores[si].minCash);
                                int32_t loot = kStores[si].minCash + static_cast<int32_t>((static_cast<uint32_t>(elapsedSec * 97.0f)) % static_cast<uint32_t>(span));
                                uint32_t pidNow = natives.getPlayerId ? natives.Invoke<uint32_t>(natives.getPlayerId) : 0u;
                                if (natives.addScore) natives.InvokeVoid(natives.addScore, pidNow, loot);
                                pendingWantedLevel.store(std::max<int>(2, static_cast<int>(state.wantedLevel)), std::memory_order_relaxed);
                                PlayHealChimeAsync(true);
                                char rBuf[64]{};
                                std::snprintf(rBuf, sizeof(rBuf), "%s ROBBED (+$%d)", kStores[si].name, loot);
                                ShowToast(rBuf, UI::RGBA(116, 248, 178, 255), 3.6f);
                                activeStoreIdx = -1;
                            }
                        } else {
                            storeRobProgress = std::max(0.0f, storeRobProgress - dt * 0.6f);
                        }
                        break;
                    }
                }
            }
            if (activeStoreIdx < 0) storeRobProgress = 0.0f;
        } else {
            storeRobProgress = 0.0f;
        }
        if (witnessActive) {
            if (state.wantedLevel > 0) {
                witnessActive = false;
                witnessPtr = nullptr;
            } else {
                witnessTimer -= dt;
                if (witnessTimer <= 0.0f) {
                    witnessActive = false;
                    witnessPtr = nullptr;
                    pendingWantedLevel.store(1, std::memory_order_relaxed);
                    ShowToast("WITNESS REPORTED CRIME TO LCPD", UI::RGBA(255, 102, 118, 255), 3.4f);
                }
            }
        }

        nearCarTrunk   = false;
        trunkTargetVeh = 0;
        if (focused && !state.inVehicle && !wheelOpen && !worldMap.isOpen) {
            bool eDown  = (GetAsyncKeyState(cfg.refuelKey) & 0x8000) != 0;
            bool fDown  = (GetAsyncKeyState('F') & 0x8000) != 0;
            bool upDown = ((GetAsyncKeyState(VK_UP) & 0x8000) != 0) || ((GetAsyncKeyState('Q') & 0x8000) != 0);
            bool dnDown = ((GetAsyncKeyState(VK_DOWN) & 0x8000) != 0) || ((GetAsyncKeyState('R') & 0x8000) != 0);
            bool eTap   = eDown && !interactEPrevDown;
            bool fTap   = fDown && !interactFPrevDown;
            bool upTap  = upDown && !promptUpPrevDown;
            bool dnTap  = dnDown && !promptDownPrevDown;
            interactEPrevDown  = eDown;
            interactFPrevDown  = fDown;
            promptUpPrevDown   = upDown;
            promptDownPrevDown = dnDown;

            // 1) Intimidate Witness with [E] when within 6.5m!
            if (witnessActive) {
                float wd = std::hypot(witnessPos.x - state.pos.x, witnessPos.y - state.pos.y);
                if (wd <= 6.5f && eTap) {
                    witnessActive = false;
                    witnessPtr = nullptr;
                    ShowToast("Stopped Witness", UI::RGBA(248, 250, 255, 255), 3.0f);
                    eTap = false;
                }
            }

            // 2) Personal Car Trunk Weapon Stash — 1 Specific Long Arm + 1 Specific Sidearm!
            //    Throttle vehicle coordinate queries to ~6 Hz to avoid render-thread native spam!
            static float      s_trunkPollAccum = 0.20f;
            static uint32_t   s_trunkCandVeh   = 0;
            static GTA4::Vec3 s_trunkRear      = { 0, 0, 0 };
            static float      s_trunkVehZ      = 0.0f;
            s_trunkPollAccum += dt;
            if (cfg.enableTrunkStash && !npcTargetActive) {
                if (s_trunkPollAccum >= 0.15f) {
                    s_trunkPollAccum = 0.0f;
                    s_trunkCandVeh = (personalVehHandle != 0 && (!natives.doesVehicleExist || natives.Invoke<uint32_t>(natives.doesVehicleExist, personalVehHandle) != 0))
                        ? personalVehHandle
                        : ((lastDrivenVehHandle != 0 && (!natives.doesVehicleExist || natives.Invoke<uint32_t>(natives.doesVehicleExist, lastDrivenVehHandle) != 0)) ? lastDrivenVehHandle : 0);
                    if (s_trunkCandVeh != 0 && natives.getCarCoordinates && natives.getCarHeading) {
                        float vx = 0.0f, vy = 0.0f, vz = 0.0f, ch = 0.0f;
                        natives.InvokeVoid(natives.getCarCoordinates, s_trunkCandVeh, &vx, &vy, &vz);
                        natives.InvokeVoid(natives.getCarHeading, s_trunkCandVeh, &ch);
                        float rad = ch * (UI::kPi / 180.0f);
                        float fx = -std::sin(rad), fy = std::cos(rad);
                        s_trunkRear = { vx - fx * 2.3f, vy - fy * 2.3f, vz + 0.65f };
                        s_trunkVehZ = vz;
                    }
                }
                uint32_t candVeh = s_trunkCandVeh;
                if (candVeh != 0) {
                    GTA4::Vec3 rear = s_trunkRear;
                    float dTrunk = std::hypot(state.pos.x - rear.x, state.pos.y - rear.y);
                    if (dTrunk <= 3.1f && std::fabs(state.pos.z - s_trunkVehZ) < 2.2f) {
                        nearCarTrunk   = true;
                        trunkTargetVeh = candVeh;
                        trunkPromptPos = rear;
                        if (!lastVehTrunkOpen) {
                            if (eTap) {
                                lastVehTrunkOpen = true;
                                trunkMenuIdx = 0;
                                promptMouseDZ.store(0, std::memory_order_relaxed);
                                promptScrollAccum = 0;
                                if (natives.openCarDoor) natives.InvokeVoid(natives.openCarDoor, candVeh, 5);
                            }
                        } else {
                            int nav = ConsumePromptNavStep(upTap, dnTap);
                            if (nav != 0) trunkMenuIdx = (trunkMenuIdx + 3 + nav) % 3;
                            if (eTap) {
                                if (trunkMenuIdx == 0) {
                                    // LONG ARM SLOT (max 1 specific long gun!)
                                    bool holdingLong = IsLongArmWeapon(state.weaponId);
                                    if (trunkLongArmId == 0 && holdingLong) {
                                        trunkLongArmId = state.weaponId;
                                        if (natives.setCurrentCharWeapon) natives.InvokeVoid(natives.setCurrentCharWeapon, ped, 0u, 1);
                                        ShowToast(std::string("STASHED ") + ShortWeaponName(trunkLongArmId) + " IN TRUNK", UI::RGBA(110, 188, 252, 255), 2.6f);
                                    } else if (trunkLongArmId != 0 && holdingLong && state.weaponId != trunkLongArmId) {
                                        uint32_t takeId = trunkLongArmId;
                                        trunkLongArmId = state.weaponId;
                                        if (natives.setCurrentCharWeapon) natives.InvokeVoid(natives.setCurrentCharWeapon, ped, takeId, 1);
                                        ShowToast(std::string("SWAPPED FOR ") + ShortWeaponName(takeId), UI::RGBA(116, 236, 148, 255), 2.6f);
                                    } else if (trunkLongArmId != 0) {
                                        uint32_t takeId = trunkLongArmId;
                                        trunkLongArmId = 0;
                                        if (natives.setCurrentCharWeapon) natives.InvokeVoid(natives.setCurrentCharWeapon, ped, takeId, 1);
                                        ShowToast(std::string("EQUIPPED ") + ShortWeaponName(takeId), UI::RGBA(116, 236, 148, 255), 2.6f);
                                    } else {
                                        ShowToast("HOLD A RIFLE, SHOTGUN OR SNIPER TO STASH", UI::RGBA(252, 196, 78, 255), 2.6f);
                                    }
                                } else if (trunkMenuIdx == 1) {
                                    // SIDEARM SLOT (max 1 specific sidearm!)
                                    bool holdingSide = IsSidearmWeapon(state.weaponId);
                                    if (trunkSidearmId == 0 && holdingSide) {
                                        trunkSidearmId = state.weaponId;
                                        if (natives.setCurrentCharWeapon) natives.InvokeVoid(natives.setCurrentCharWeapon, ped, 0u, 1);
                                        ShowToast(std::string("STASHED ") + ShortWeaponName(trunkSidearmId) + " IN TRUNK", UI::RGBA(110, 188, 252, 255), 2.6f);
                                    } else if (trunkSidearmId != 0 && holdingSide && state.weaponId != trunkSidearmId) {
                                        uint32_t takeId = trunkSidearmId;
                                        trunkSidearmId = state.weaponId;
                                        if (natives.setCurrentCharWeapon) natives.InvokeVoid(natives.setCurrentCharWeapon, ped, takeId, 1);
                                        ShowToast(std::string("SWAPPED FOR ") + ShortWeaponName(takeId), UI::RGBA(116, 236, 148, 255), 2.6f);
                                    } else if (trunkSidearmId != 0) {
                                        uint32_t takeId = trunkSidearmId;
                                        trunkSidearmId = 0;
                                        if (natives.setCurrentCharWeapon) natives.InvokeVoid(natives.setCurrentCharWeapon, ped, takeId, 1);
                                        ShowToast(std::string("EQUIPPED ") + ShortWeaponName(takeId), UI::RGBA(116, 236, 148, 255), 2.6f);
                                    } else {
                                        ShowToast("HOLD A PISTOL OR SMG TO STASH", UI::RGBA(252, 196, 78, 255), 2.6f);
                                    }
                                } else {
                                    lastVehTrunkOpen = false;
                                    if (natives.shutCarDoor) natives.InvokeVoid(natives.shutCarDoor, candVeh, 5);
                                }
                            }
                        }
                    }
                }
            }
        }
        bool anyNodeMenu = (!wheelOpen && !worldMap.isOpen) &&
                           ((cfg.enableFuelSystem && state.inVehicle && nearGasStation && gasServicesOpen) ||
                            (cfg.enableTrunkStash && !state.inVehicle && nearCarTrunk && lastVehTrunkOpen && !npcTargetActive));
        nodePromptActiveAtomic.store(anyNodeMenu, std::memory_order_relaxed);
    }

    // =========================================================================
    // v12: PASSIVE PARTIAL HEALTH REGEN (UP TO 50%) + PERSONAL VEHICLE SYSTEM
    // =========================================================================
    void UpdatePassiveRegenAndPersonalCarUnsafe(float dt, uint32_t playerId, uint32_t ped) {
        if (actionToastTimer > 0.0f)  actionToastTimer  = std::max(0.0f, actionToastTimer - dt);
        if (traumaKitCooldown > 0.0f) traumaKitCooldown = std::max(0.0f, traumaKitCooldown - dt);
        if (zombixTolerance > 0.0f)   zombixTolerance   = std::max(0.0f, zombixTolerance - dt / 45.0f);

        // 1) GTA 6 Passive Partial Health Regen (up to 50% HP when out of combat!)
        if (cfg.enablePassiveRegen && lastCombatTimer <= 0.0f && state.wantedLevel == 0 &&
            state.healthNorm > 0.01f && state.healthNorm < 0.50f && natives.setCharHealth && natives.getCharHealth) {
            passiveRegenAccum += dt * 2.6f; // +2.6 HP/sec up to 150 (50% alive health)
            if (passiveRegenAccum >= 1.0f) {
                int addHp = static_cast<int>(passiveRegenAccum);
                passiveRegenAccum -= static_cast<float>(addHp);
                uint32_t curHp = 100;
                natives.InvokeVoid(natives.getCharHealth, ped, &curHp);
                if (curHp > 100 && curHp < 150) {
                    uint32_t newHp = std::min<uint32_t>(150, curHp + static_cast<uint32_t>(addHp));
                    natives.InvokeVoid(natives.setCharHealth, ped, newHp);
                }
            }
        } else {
            passiveRegenAccum = 0.0f;
        }

        // 2) Personal Vehicle Live Tracking (Delivery & Blips run safely on Main Thread in ProcessMainThreadTasksSEH!)
        if (!cfg.enablePersonalCar) {
            personalVehPosValid = false;
            return;
        }

        personalPollAccum += dt;
        if (personalPollAccum >= 0.25f) {
            personalPollAccum = 0.0f;
            if (personalVehHandle != 0 && natives.doesVehicleExist &&
                natives.Invoke<uint32_t>(natives.doesVehicleExist, personalVehHandle) != 0) {
                if (state.inVehicle && currentVehHandle == personalVehHandle) {
                    personalVehFuel = currentFuelNorm;
                    personalVehPosValid = false;
                } else if (natives.getCarCoordinates) {
                    float vx = 0, vy = 0, vz = 0;
                    natives.InvokeVoid(natives.getCarCoordinates, personalVehHandle, &vx, &vy, &vz);
                    personalVehPos      = { vx, vy, vz };
                    personalVehPosValid = true;
                }
            } else {
                personalVehHandle   = 0;
                personalVehPosValid = false;
            }
        }
        (void)playerId;
    }

    // Runs on GTA IV's MAIN GAME THREAD (inside hkRadioHudDraw) — 100% safe for blips, REQUEST_MODEL & CREATE_CAR!
    void ProcessMainThreadTasksSEH() {
        __try { ProcessMainThreadTasksUnsafe(); } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }

    void ProcessMainThreadTasksUnsafe() {
        if (!natives.initialized || !natives.IsPlayerSafe() || !state.valid) return;

        // 0) Apply any queued wanted level drop safely on the real Script Thread!
        int newW = pendingWantedLevel.exchange(-1, std::memory_order_relaxed);
        if (newW >= 0 && natives.getPlayerId && natives.alterWantedLevel && natives.applyWantedLevelChange) {
            uint32_t pid = natives.Invoke<uint32_t>(natives.getPlayerId);
            natives.InvokeVoid(natives.alterWantedLevel, pid, static_cast<uint32_t>(newW));
            natives.InvokeVoid(natives.applyWantedLevelChange, pid);
        }

        // 0a) Apply any queued One-Tap Gas Station Pay 'N' Spray Full Vehicle Repair (FIX_CAR + wash!)
        uint32_t fixVeh = pendingFixCarHandle.exchange(0, std::memory_order_relaxed);
        if (fixVeh != 0 && (!natives.doesVehicleExist || natives.Invoke<uint32_t>(natives.doesVehicleExist, fixVeh) != 0)) {
            if (natives.fixCar)              natives.InvokeVoid(natives.fixCar, fixVeh);
            if (natives.setEngineHealth)     natives.InvokeVoid(natives.setEngineHealth, fixVeh, 1000.0f);
            if (natives.setCarHealth)        natives.InvokeVoid(natives.setCarHealth, fixVeh, 1000u);
            if (natives.setVehicleDirtLevel) natives.InvokeVoid(natives.setVehicleDirtLevel, fixVeh, 0.0f);
        }

        // 0a2) Drive Photo Mode Free-Roaming 3D Camera SAFELY on the Real Script Thread!
        bool wantPhotoCam = photoModeAtomic.load(std::memory_order_relaxed);
        if (wantPhotoCam) {
            if (!photoCamActive && natives.createCam && natives.setCamActive && natives.setCamPropagate && natives.activateScriptedCams) {
                uint32_t cam = 0;
                natives.InvokeVoid(natives.createCam, 14u, &cam);
                if (cam != 0) {
                    photoCamHandle = cam;
                    photoCamActive = true;
                    natives.InvokeVoid(natives.setCamActive, cam, 1u);
                    natives.InvokeVoid(natives.setCamPropagate, cam, 1u);
                    natives.InvokeVoid(natives.activateScriptedCams, 1u, 0u);
                }
            }
            if (photoCamActive && photoCamHandle != 0) {
                if (natives.setCamPos) natives.InvokeVoid(natives.setCamPos, photoCamHandle, photoCamPos.x, photoCamPos.y, photoCamPos.z);
                if (natives.setCamRot) natives.InvokeVoid(natives.setCamRot, photoCamHandle, photoCamPitch, photoCamRoll, photoCamYaw);
                if (natives.setCamFov) natives.InvokeVoid(natives.setCamFov, photoCamHandle, photoCamFov);
            }
        } else if (photoCamActive) {
            if (natives.activateScriptedCams) natives.InvokeVoid(natives.activateScriptedCams, 0u, 0u);
            if (photoCamHandle != 0) {
                if (natives.setCamPropagate) natives.InvokeVoid(natives.setCamPropagate, photoCamHandle, 0u);
                if (natives.setCamActive)    natives.InvokeVoid(natives.setCamActive, photoCamHandle, 0u);
                if (natives.destroyCam)      natives.InvokeVoid(natives.destroyCam, photoCamHandle);
            }
            photoCamHandle = 0;
            photoCamActive = false;
        }

        // 0a2b) Drive Live 3D Niko Character Showcase Camera on the NIKO World Map tab!
        bool wantNikoCam = nikoScreenAtomic.load(std::memory_order_relaxed) && !wantPhotoCam;
        if (wantNikoCam) {
            if (!nikoCamActive && natives.createCam && natives.setCamActive && natives.setCamPropagate && natives.activateScriptedCams) {
                uint32_t cam = 0;
                natives.InvokeVoid(natives.createCam, 14u, &cam);
                if (cam != 0) {
                    nikoCamHandle = cam;
                    nikoCamActive = true;
                    natives.InvokeVoid(natives.setCamActive, cam, 1u);
                    natives.InvokeVoid(natives.setCamPropagate, cam, 1u);
                    natives.InvokeVoid(natives.activateScriptedCams, 1u, 0u);
                }
            }
            if (nikoCamActive && nikoCamHandle != 0) {
                // Orbit 2.65m around Niko facing him directly (in GTA IV: heading 0 = North/+Y, 90 = West/-X)
                float viewDeg = state.charHeadingDeg + worldMap.nikoOrbitYaw;
                float viewRad = viewDeg * (UI::kPi / 180.0f);
                float dist    = state.inVehicle ? 4.4f : 2.55f;
                float camX    = state.pos.x - std::sin(viewRad) * dist;
                float camY    = state.pos.y + std::cos(viewRad) * dist;
                float camZ    = state.pos.z + (state.inVehicle ? 0.65f : 0.22f);
                float lookYaw = NormalizeDeg(viewDeg + 180.0f);
                if (natives.setCamPos) natives.InvokeVoid(natives.setCamPos, nikoCamHandle, camX, camY, camZ);
                if (natives.setCamRot) natives.InvokeVoid(natives.setCamRot, nikoCamHandle, -4.0f, 0.0f, lookYaw);
                if (natives.setCamFov) natives.InvokeVoid(natives.setCamFov, nikoCamHandle, 42.0f);
            }
        } else if (nikoCamActive) {
            if (natives.activateScriptedCams) natives.InvokeVoid(natives.activateScriptedCams, 0u, 0u);
            if (nikoCamHandle != 0) {
                if (natives.setCamPropagate) natives.InvokeVoid(natives.setCamPropagate, nikoCamHandle, 0u);
                if (natives.setCamActive)    natives.InvokeVoid(natives.setCamActive, nikoCamHandle, 0u);
                if (natives.destroyCam)      natives.InvokeVoid(natives.destroyCam, nikoCamHandle);
            }
            nikoCamHandle = 0;
            nikoCamActive = false;
        }

        // 0a3) Apply any queued GTA 6 Food Outlet purchase safely on the Real Script Thread!
        int32_t fCost = pendingFoodCost.exchange(0, std::memory_order_relaxed);
        int32_t fHeal = pendingFoodHeal.exchange(0, std::memory_order_relaxed);
        if ((fCost > 0 || fHeal > 0) && natives.getPlayerId && natives.getPlayerChar) {
            uint32_t pid = natives.Invoke<uint32_t>(natives.getPlayerId);
            uint32_t ped = 0;
            natives.InvokeVoid(natives.getPlayerChar, pid, &ped);
            if (fCost > 0 && natives.addScore) {
                natives.InvokeVoid(natives.addScore, pid, -fCost);
            }
            if (fHeal > 0 && ped != 0 && natives.getCharHealth && natives.setCharHealth) {
                uint32_t curHp = 100;
                natives.InvokeVoid(natives.getCharHealth, ped, &curHp);
                uint32_t newHp = std::min<uint32_t>(200u, curHp + static_cast<uint32_t>(fHeal));
                natives.InvokeVoid(natives.setCharHealth, ped, newHp);
            }
        }

        // 0b) Refresh police units, pickups, radio list & 3D World Map blips SAFELY on the Real Script Thread!
        ++mapScriptTicks;

        // Populate exact GTA IV radio station order ONCE on the real Script Thread (never on render thread!)
        if (!radioStationsReady.load(std::memory_order_relaxed) && natives.getRadioName) {
            struct RadioBrandStyle { const char* icon; uint32_t bgTop; uint32_t bgBot; };
            static const RadioBrandStyle kBrands[] = {
                { "vladivostok_col.png",        0x7A1624, 0x26080E },
                { "beat_col.png",               0xC88A14, 0x281804 },
                { "lrr_col.png",                0xB83214, 0x2E0B06 },
                { "electrochoc_col.png",        0x2298C8, 0x3E1266 },
                { "radiobroker_col.png",        0x1E6C74, 0x10222A },
                { "thevibe_col.png",            0x9E2668, 0x2A0B24 },
                { "k109_col.png",               0x7222A8, 0xC44882 },
                { "fusion_col.png",             0xC46218, 0x243448 },
                { "jnr_col.png",                0x1E5E8C, 0x122034 },
                { "thejourney_col.png",         0x142A5E, 0x0A1026 },
                { "lchc_col.png",               0x8C1218, 0x1A0608 },
                { "vicecityfm_col.png",         0xE83E98, 0x28A6C8 },
                { "theclassics_col.png",        0x8A1E28, 0x1C1E28 },
                { "if99_col.png",               0xD47C18, 0x1E5840 },
                { "tuffgong_col.png",           0x1C7A34, 0xB88C14 },
                { "massiveb_col.png",           0xD09A12, 0x1A5222 },
                { "sanjuan_col.png",            0xD8501A, 0x8A1E3E },
                { "ramjamfm_col.png",           0x1C6E2E, 0x8E2418 },
                { "selfactualizationfm_col.png",0x3A6EA8, 0x5E3888 },
                { "independence_col.png",       0x244888, 0x7A1E2A },
                { "integrity_col.png",          0x4E5A68, 0x1A2028 },
                { "wktt_col.png",               0x982428, 0x1E2E52 },
                { "plr_col.png",                0x2E6280, 0x162632 }
            };
            radioStationsCache.clear();
            for (int32_t gi = 0; gi < 28; ++gi) {
                const char* rName = natives.Invoke<const char*>(natives.getRadioName, gi);
                if (!rName || !rName[0]) break;
                if (_stricmp(rName, "OFF") == 0 || _stricmp(rName, "RADIO_OFF") == 0) continue;
                std::string locSt;
                if (natives.getStringFromTextFile) {
                    const char* loc = natives.Invoke<const char*>(natives.getStringFromTextFile, rName);
                    if (loc && loc[0] && std::strstr(loc, "NULL") == nullptr && std::strcmp(loc, rName) != 0) locSt = loc;
                }
                std::string disp, ic;
                ResolveRadioMeta(rName, locSt, disp, ic);
                uint32_t bt = 0x22262E, bb = 0x121418;
                for (const auto& b : kBrands) { if (ic == b.icon) { bt = b.bgTop; bb = b.bgBot; break; } }
                radioStationsCache.push_back({ gi, ic, disp, bt, bb });
            }
            radioStationsCache.push_back({ 255, "", "RADIO OFF", 0x22262E, 0x121418 });
            radioStationsReady.store(true, std::memory_order_release);
        }

        if (state.wantedLevel > 0 && (mapScriptTicks % 20u) == 0u) {
            uint32_t pid = natives.getPlayerId ? natives.Invoke<uint32_t>(natives.getPlayerId) : 0;
            uint32_t ped = 0;
            if (natives.getPlayerChar) natives.InvokeVoid(natives.getPlayerChar, pid, &ped);
            int gUnits = 0, aUnits = 0, uCount = 0;
            natives.ScanNearbyPoliceSEH(state.pos, state.inVehicle, state.wantedLevel,
                policeGroundHashes, 12, policeAirHashes, 3, gUnits, aUnits,
                policeUnits, 48, &uCount);
            natives.ScanNearbyCopPedsSEH(ped, state.pos,
                copPedHashes, 10, policeUnits, 48, uCount);
            state.policeGroundUnits = gUnits;
            state.policeAirUnits    = aUnits;
            policeUnitCount         = uCount;
        }
        if (mapRefreshRequested.exchange(false, std::memory_order_relaxed) ||
            (worldMap.isOpen && (mapScriptTicks % 75u) == 0u) ||
            ((Is3DMinimapActive() || cfg.showCompass) && (mapScriptTicks % 120u) == 0u)) {
            RefreshWorldMapDataUnsafe();
        }

        // 0c) Apply any queued 3D World Map Waypoint / Clear safely on the real Script Thread!
        auto clearAllWaypoints = [&]() {
            // 1) Clear our own script-created waypoint blip + route
            if (customMapWpBlip != 0) {
                if (natives.setRoute)   natives.InvokeVoid(natives.setRoute, customMapWpBlip, 0u);
                if (natives.removeBlip) natives.InvokeVoid(natives.removeBlip, customMapWpBlip);
                customMapWpBlip = 0;
            }
            // 2) Also clear ALL sprite-8 (Waypoint) blips in the pool (kills any native/duplicate waypoints + GPS route!)
            if (natives.getFirstBlipInfoId && natives.removeBlip) {
                int guard = 0;
                int32_t b = natives.Invoke<int32_t>(natives.getFirstBlipInfoId, 8);
                while (b != 0 && guard++ < 16) {
                    int32_t nextB = natives.getNextBlipInfoId ? natives.Invoke<int32_t>(natives.getNextBlipInfoId, 8) : 0;
                    if (natives.setRoute) natives.InvokeVoid(natives.setRoute, b, 0u);
                    natives.InvokeVoid(natives.removeBlip, b);
                    if (nextB == b) break;
                    b = nextB;
                }
            }
        };

        // Auto-clear custom 3D map waypoint when Niko arrives within 28m, OR if a second native waypoint was placed in Pause Menu!
        if (customMapWpBlip != 0) {
            float dWp = std::hypot(state.pos.x - customMapWpX, state.pos.y - customMapWpY);
            if (dWp < 28.0f) {
                if (natives.setRoute)   natives.InvokeVoid(natives.setRoute, customMapWpBlip, 0u);
                if (natives.removeBlip) natives.InvokeVoid(natives.removeBlip, customMapWpBlip);
                customMapWpBlip = 0;
                mapRefreshRequested.store(true, std::memory_order_relaxed);
            } else if (natives.getFirstBlipInfoId && natives.getNextBlipInfoId && (mapScriptTicks % 15u) == 0u) {
                // If user placed a native waypoint in Pause Menu, remove our older script waypoint so there's NEVER 2!
                int32_t b0 = natives.Invoke<int32_t>(natives.getFirstBlipInfoId, 8);
                int32_t b1 = (b0 != 0) ? natives.Invoke<int32_t>(natives.getNextBlipInfoId, 8) : 0;
                if (b0 != 0 && b1 != 0 && b1 != b0) {
                    if (natives.setRoute)   natives.InvokeVoid(natives.setRoute, customMapWpBlip, 0u);
                    if (natives.removeBlip) natives.InvokeVoid(natives.removeBlip, customMapWpBlip);
                    customMapWpBlip = 0;
                    mapRefreshRequested.store(true, std::memory_order_relaxed);
                }
            }
        }

        if (worldMap.pendingClearWaypoint) {
            worldMap.pendingClearWaypoint = false;
            clearAllWaypoints();
            renderMapHasWp = false;
            renderMapGps.clear();
            mapRefreshRequested.store(true, std::memory_order_relaxed);
            ShowToast("WAYPOINT CLEARED", UI::RGBA(200, 215, 228, 255), 2.2f);
        }
        if (worldMap.hasPendingWaypoint && natives.addBlipForCoord) {
            worldMap.hasPendingWaypoint = false;
            clearAllWaypoints();
            int32_t wp = 0;
            natives.InvokeVoid(natives.addBlipForCoord, worldMap.pendingWpX, worldMap.pendingWpY, 15.0f, &wp);
            if (wp != 0) {
                if (natives.changeBlipSprite)        natives.InvokeVoid(natives.changeBlipSprite, wp, 8);
                if (natives.changeBlipColour)        natives.InvokeVoid(natives.changeBlipColour, wp, 3);
                if (natives.changeBlipNameFromAscii) natives.InvokeVoid(natives.changeBlipNameFromAscii, wp, "Waypoint");
                if (natives.setRoute)                natives.InvokeVoid(natives.setRoute, wp, 1u);
                customMapWpBlip = wp;
                customMapWpX    = worldMap.pendingWpX;
                customMapWpY    = worldMap.pendingWpY;
                renderMapHasWp  = true;
                renderMapWpX    = customMapWpX;
                renderMapWpY    = customMapWpY;
                // Briefly let CTimer advance at 5% speed for ~340ms so GTA IV's native CGps::Update computes the road route while the 3D map is open!
                mapGpsCalcUntilMs = GetTickCount64() + 340ULL;
                mapRefreshRequested.store(true, std::memory_order_relaxed);
                ShowToast("GPS ROUTE SET", GetMinimapAccentColor(), 2.4f);
            }
        }

        // 1) Create real static GTA IV map blips for ALL 12 Liberty City Gas Stations (Minimap + Pause Menu World Map!)
        if (cfg.enableFuelSystem && !gasBlipsCreated && natives.addBlipForCoord) {
            int stCount = 0;
            const GasStationInfo* stations = GetGasStations(stCount);
            int created = 0;
            for (int i = 0; i < stCount && i < 12; ++i) {
                int32_t blip = 0;
                natives.InvokeVoid(natives.addBlipForCoord, stations[i].x, stations[i].y, stations[i].z, &blip);
                if (blip != 0) {
                    if (natives.changeBlipSprite)        natives.InvokeVoid(natives.changeBlipSprite, blip, 79); // Crisp Car Wash / Service icon
                    if (natives.changeBlipColour)        natives.InvokeVoid(natives.changeBlipColour, blip, 0);  // White
                    if (natives.changeBlipNameFromAscii) natives.InvokeVoid(natives.changeBlipNameFromAscii, blip, "Gas Station");
                    if (natives.setBlipAsShortRange)     natives.InvokeVoid(natives.setBlipAsShortRange, blip, 1u);
                    gasStationBlips[i] = blip;
                    ++created;
                }
            }
            if (created > 0) gasBlipsCreated = true;
        }

        // 2) Maintain real static GTA IV blip for Niko's parked Personal Vehicle (Minimap + Pause Menu World Map!)
        if (cfg.enablePersonalCar) {
            bool wantCarBlip = (personalVehHandle != 0 && !state.inVehicle && natives.doesVehicleExist &&
                                natives.Invoke<uint32_t>(natives.doesVehicleExist, personalVehHandle) != 0);
            if (wantCarBlip && personalVehBlip == 0 && natives.addBlipForCar) {
                int32_t cb = 0;
                natives.InvokeVoid(natives.addBlipForCar, personalVehHandle, &cb);
                if (cb != 0) {
                    if (natives.changeBlipColour)        natives.InvokeVoid(natives.changeBlipColour, cb, 3); // Cyan/Light Blue
                    if (natives.changeBlipNameFromAscii) natives.InvokeVoid(natives.changeBlipNameFromAscii, cb, "Niko's Car");
                    if (natives.setBlipAsShortRange)     natives.InvokeVoid(natives.setBlipAsShortRange, cb, 0u);
                    personalVehBlip = cb;
                }
            } else if (!wantCarBlip && personalVehBlip != 0 && natives.removeBlip) {
                natives.InvokeVoid(natives.removeBlip, personalVehBlip);
                personalVehBlip = 0;
            }
        }

        // 3) Crash-proof Main-Thread Cut Weapon Equip + Personal Vehicle Delivery
        if (poolCueRequested.exchange(false, std::memory_order_relaxed)) {
            if (state.playerPed != 0 && natives.giveWeaponToChar) {
                natives.InvokeVoid(natives.giveWeaponToChar, state.playerPed, 2u, 1, 1);
            }
            if (state.playerPed != 0 && natives.setCurrentCharWeapon) {
                natives.InvokeVoid(natives.setCurrentCharWeapon, state.playerPed, 2u, 1);
            }
        }
        if (deliverRequested.exchange(false, std::memory_order_relaxed)) {
            if (personalVehModel != 0 && !state.inVehicle) {
                float rad = state.charHeadingDeg * (UI::kPi / 180.0f);
                float spawnX = state.pos.x + std::sin(rad) * 5.2f;
                float spawnY = state.pos.y + std::cos(rad) * 5.2f;
                float spawnZ = state.pos.z + 0.5f;

                // Fast path: if car still exists in the world, teleport it straight to Niko (zero streaming!)
                if (personalVehHandle != 0 && natives.doesVehicleExist && natives.setCarCoordinates &&
                    natives.Invoke<uint32_t>(natives.doesVehicleExist, personalVehHandle) != 0) {
                    natives.InvokeVoid(natives.setCarCoordinates, personalVehHandle, spawnX, spawnY, spawnZ);
                    if (natives.setCarOnGroundProperly) natives.InvokeVoid(natives.setCarOnGroundProperly, personalVehHandle);
                    std::string label = personalVehName.empty() ? "CAR" : personalVehName;
                    ShowToast("Delivered Niko's " + ToNiceTitleCase(label), UI::RGBA(248, 250, 255, 255), 3.6f, FeedIconKind::Car);
                } else if (natives.requestModel) {
                    // Car despawned (e.g. after mission): stream model cleanly on Main Thread!
                    natives.InvokeVoid(natives.requestModel, personalVehModel);
                    deliverPending = true;
                    deliverFrames  = 0;
                }
            }
        }

        if (deliverPending && personalVehModel != 0) {
            ++deliverFrames;
            bool loaded = natives.hasModelLoaded && (natives.Invoke<uint32_t>(natives.hasModelLoaded, personalVehModel) != 0);
            if (loaded && natives.createCar) {
                float rad = state.charHeadingDeg * (UI::kPi / 180.0f);
                float spawnX = state.pos.x + std::sin(rad) * 5.2f;
                float spawnY = state.pos.y + std::cos(rad) * 5.2f;
                float spawnZ = state.pos.z + 0.5f;
                uint32_t newVeh = 0;
                // CRITICAL: arg 5 (createNetworkObj) MUST be 0 (false) in single-player!
                natives.InvokeVoid(natives.createCar, personalVehModel, spawnX, spawnY, spawnZ, &newVeh, 0u);
                if (newVeh != 0) {
                    if (natives.setCarOnGroundProperly) natives.InvokeVoid(natives.setCarOnGroundProperly, newVeh);
                    if (natives.changeCarColour) natives.InvokeVoid(natives.changeCarColour, newVeh, personalVehCol1, personalVehCol2);
                    if (personalVehBlip != 0 && natives.removeBlip) {
                        natives.InvokeVoid(natives.removeBlip, personalVehBlip);
                        personalVehBlip = 0;
                    }
                    personalVehHandle   = newVeh;
                    lastDrivenVehHandle = newVeh;
                    lastDrivenVehModel  = personalVehModel;
                    vehicleFuelMap[newVeh] = Clamp01(personalVehFuel > 0.10f ? personalVehFuel : 0.75f);
                    std::string label = personalVehName.empty() ? "CAR" : personalVehName;
                    ShowToast("Delivered Niko's " + ToNiceTitleCase(label), UI::RGBA(248, 250, 255, 255), 3.8f, FeedIconKind::Car);
                }
                if (natives.markModelNotNeeded) natives.InvokeVoid(natives.markModelNotNeeded, personalVehModel);
                deliverPending = false;
                deliverFrames  = 0;
            } else if (deliverFrames > 240) {
                deliverPending = false;
                deliverFrames  = 0;
                ShowToast("COULD NOT DELIVER VEHICLE", UI::RGBA(255, 110, 122, 255), 3.0f);
            }
        }

        // 4) v13 QoL: Flip Overturned Car (GTA V: hold A/D while flipped to roll upright!)
        carIsOverturned = false;
        if (cfg.enableCarFlip && state.inVehicle && currentVehHandle != 0 && state.speedMs < 5.5f &&
            natives.doesVehicleExist && natives.Invoke<uint32_t>(natives.doesVehicleExist, currentVehHandle) != 0) {
            bool flipped = natives.isCarUpsidedown && (natives.Invoke<uint32_t>(natives.isCarUpsidedown, currentVehHandle) != 0);
            float rollDeg = 0.0f;
            if (natives.getCarRoll) {
                natives.InvokeVoid(natives.getCarRoll, currentVehHandle, &rollDeg);
                if (std::fabs(rollDeg) > 65.0f) flipped = true;
            }
            carIsOverturned = flipped;
            if (flipped && natives.applyForceToCar) {
                HWND fg = GetForegroundWindow();
                DWORD fgPid = 0;
                if (fg) GetWindowThreadProcessId(fg, &fgPid);
                if (fgPid == GetCurrentProcessId()) {
                    bool aDown = (GetAsyncKeyState('A') & 0x8000) != 0 || (GetAsyncKeyState(VK_LEFT)  & 0x8000) != 0;
                    bool dDown = (GetAsyncKeyState('D') & 0x8000) != 0 || (GetAsyncKeyState(VK_RIGHT) & 0x8000) != 0;
                    if (aDown || dDown) {
                        float dir = aDown ? -1.0f : 1.0f;
                        // Smooth GTA V-style roll torque around vehicle roof + tiny lift to unstick roof
                        natives.InvokeVoid(natives.applyForceToCar, currentVehHandle, 1u,
                            dir * 1.45f, 0.0f, 0.22f,
                            0.0f, 0.0f, 1.55f,
                            1u, 1u, 1u);
                    }
                }
            }
        }

        // 5) v13 QoL: Dynamic Speed FOV (GTA V / GTA 6 subtle high-speed FOV widening!)
        if (cfg.enableSpeedFov && natives.getGameCam && natives.setCamFov) {
            int32_t cam = 0;
            natives.InvokeVoid(natives.getGameCam, &cam);
            if (cam != 0) {
                if (state.inVehicle && !wheelOpen) {
                    if (state.speedMs < 6.0f && state.camFovDeg >= 36.0f && state.camFovDeg <= 70.0f && speedFovOffset < 0.15f) {
                        baseVehicleFov    = state.camFovDeg;
                        hasBaseVehicleFov = true;
                    }
                    if (!hasBaseVehicleFov) {
                        baseVehicleFov    = (state.camFovDeg >= 36.0f && state.camFovDeg <= 70.0f) ? state.camFovDeg : 45.0f;
                        hasBaseVehicleFov = true;
                    }
                    float t = Clamp01((state.speedMs - 10.0f) / 36.0f);
                    float targetAdd = t * t * cfg.speedFovMaxAdd;
                    speedFovOffset = Lerp(speedFovOffset, targetAdd, 0.12f);
                    if (speedFovOffset > 0.05f) {
                        natives.InvokeVoid(natives.setCamFov, cam, baseVehicleFov + speedFovOffset);
                        speedFovApplied = true;
                    } else if (speedFovApplied) {
                        natives.InvokeVoid(natives.setCamFov, cam, baseVehicleFov);
                        speedFovApplied = false;
                    }
                } else {
                    if (speedFovApplied) {
                        natives.InvokeVoid(natives.setCamFov, cam, baseVehicleFov);
                        speedFovApplied = false;
                    }
                    speedFovOffset    = 0.0f;
                    hasBaseVehicleFov = false;
                }
            }
        }

        // 6) v13 QoL: Auto-Remember Equipped Weapon on Car Exit (GTA V / RDR2!)
        if (cfg.rememberFootWeapon && state.playerPed != 0) {
            if (!state.inVehicle) {
                if (prevInCarForWep) {
                    // Just stepped out of a vehicle -> schedule restore after exit anim (~0.35s)
                    pendingRestoreWepId = lastFootWeaponId;
                    restoreWepDelay     = 0.35f;
                } else if (pendingRestoreWepId != 0xFFFFFFFFu) {
                    restoreWepDelay -= 0.016f;
                    if (restoreWepDelay <= 0.0f) {
                        uint32_t wantWep = pendingRestoreWepId;
                        pendingRestoreWepId = 0xFFFFFFFFu;
                        bool hasWep = (wantWep == 0) ||
                            (natives.hasCharGotWeapon && natives.Invoke<uint32_t>(natives.hasCharGotWeapon, state.playerPed, wantWep) != 0);
                        if (hasWep && state.weaponId != wantWep && natives.setCurrentCharWeapon) {
                            natives.InvokeVoid(natives.setCurrentCharWeapon, state.playerPed, wantWep, 1u);
                        }
                    }
                } else {
                    // Normal on-foot gameplay: remember Niko's active weapon
                    lastFootWeaponId = state.weaponId;
                }
            } else {
                pendingRestoreWepId = 0xFFFFFFFFu;
            }
            prevInCarForWep = state.inVehicle;
        }
    }

    void ExecuteItemsWheelSlotSEH(int slotIdx) {
        __try { ExecuteItemsWheelSlotUnsafe(slotIdx); } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }

    void ExecuteItemsWheelSlotUnsafe(int slotIdx) {
        if (!natives.initialized || !natives.getPlayerId || state.playerPed == 0) return;
        uint32_t playerId = natives.Invoke<uint32_t>(natives.getPlayerId);
        uint32_t ped      = state.playerPed;
        uint32_t targetVeh = (state.inVehicle && currentVehHandle != 0) ? currentVehHandle : lastDrivenVehHandle;
        bool vehValid = (targetVeh != 0 && (!natives.doesVehicleExist || natives.Invoke<uint32_t>(natives.doesVehicleExist, targetVeh) != 0));

        switch (slotIdx) {
            case 0: { // ZOMBIX (+55% HP with GTA 6 diminishing returns, $40)
                if (state.healthNorm >= 0.99f) { ShowToast("HEALTH ALREADY FULL", UI::RGBA(200, 210, 224, 255), 2.2f); break; }
                if (state.cash < 40) { ShowToast("NEED $40 FOR ZOMBIX", UI::RGBA(255, 110, 122, 255), 2.5f); break; }
                static const float kDiminish[4] = { 0.55f, 0.35f, 0.20f, 0.10f };
                int tier = std::min(3, static_cast<int>(zombixTolerance));
                float healFrac = kDiminish[tier];
                uint32_t curHp = 100;
                if (natives.getCharHealth) natives.InvokeVoid(natives.getCharHealth, ped, &curHp);
                uint32_t newHp = std::min<uint32_t>(200, std::max<uint32_t>(101, curHp) + static_cast<uint32_t>(std::round(healFrac * 100.0f)));
                if (natives.setCharHealth) natives.InvokeVoid(natives.setCharHealth, ped, newHp);
                if (natives.addScore) natives.InvokeVoid(natives.addScore, playerId, -40);
                zombixTolerance = std::min(3.5f, zombixTolerance + 1.0f);
                healthTimer = 5.0f;
                healGlowTimer = 1.15f;
                healGlowIsTrauma = false;
                PlayHealChimeAsync(false);
                char buf[64]{};
                std::snprintf(buf, sizeof(buf), "Used Zombix | + %d%% Health", static_cast<int>(std::round(healFrac * 100.0f)));
                ShowToast(buf, UI::RGBA(248, 250, 255, 255), 3.2f, FeedIconKind::Zombix);
                break;
            }
            case 1: { // TRAUMA KIT (100% HP, 45s cooldown, $120)
                if (traumaKitCooldown > 0.5f) {
                    char buf[64]{};
                    std::snprintf(buf, sizeof(buf), "TRAUMA KIT COOLDOWN (%ds)", static_cast<int>(std::ceil(traumaKitCooldown)));
                    ShowToast(buf, UI::RGBA(250, 195, 65, 255), 2.5f);
                    break;
                }
                if (state.healthNorm >= 0.99f) { ShowToast("HEALTH ALREADY FULL", UI::RGBA(200, 210, 224, 255), 2.2f); break; }
                if (state.cash < 120) { ShowToast("NEED $120 FOR TRAUMA KIT", UI::RGBA(255, 110, 122, 255), 2.5f); break; }
                if (natives.setCharHealth) natives.InvokeVoid(natives.setCharHealth, ped, 200u);
                if (natives.addScore) natives.InvokeVoid(natives.addScore, playerId, -120);
                traumaKitCooldown = 45.0f;
                healthTimer = 5.0f;
                healGlowTimer = 1.25f;
                healGlowIsTrauma = true;
                PlayHealChimeAsync(true);
                ShowToast("Used Trauma Kit | 100% Health", UI::RGBA(248, 250, 255, 255), 3.2f, FeedIconKind::TraumaKit);
                break;
            }
            case 2: { // SAVE PERSONAL CAR
                if (!vehValid) { ShowToast("ENTER A VEHICLE FIRST TO SAVE IT", UI::RGBA(250, 195, 65, 255), 2.8f); break; }
                uint32_t mHash = state.inVehicle ? currentVehModel : lastDrivenVehModel;
                if (mHash == 0 && natives.getCarModel) natives.InvokeVoid(natives.getCarModel, targetVeh, &mHash);
                if (mHash == 0) { ShowToast("COULD NOT READ VEHICLE MODEL", UI::RGBA(255, 110, 122, 255), 2.5f); break; }
                int32_t c1 = 0, c2 = 0;
                if (natives.getCarColours) natives.InvokeVoid(natives.getCarColours, targetVeh, &c1, &c2);
                personalVehHandle = targetVeh;
                personalVehModel  = mHash;
                personalVehCol1   = c1;
                personalVehCol2   = c2;
                personalVehFuel   = (vehicleFuelMap.count(targetVeh) ? vehicleFuelMap[targetVeh] : 1.0f);
                const auto& db = GetVehicleDatabase();
                auto it = db.find(mHash);
                if (it != db.end()) { personalVehMake = it->second.make; personalVehName = it->second.name; }
                else                { personalVehMake = "PERSONAL"; personalVehName = "VEHICLE"; }
                SavePersonalCarToIni();
                ShowToast("+ Registered Niko's " + ToNiceTitleCase(personalVehName), UI::RGBA(248, 250, 255, 255), 3.6f, FeedIconKind::Car);
                break;
            }
            case 3: { // CALL PERSONAL CAR (queued safely for Main Game Thread!)
                if (personalVehModel == 0) { ShowToast("NO PERSONAL CAR SAVED YET", UI::RGBA(250, 195, 65, 255), 2.8f); break; }
                if (state.inVehicle) { ShowToast("EXIT YOUR VEHICLE TO CALL CAR", UI::RGBA(250, 195, 65, 255), 2.6f); break; }
                deliverRequested.store(true, std::memory_order_relaxed);
                ShowToast("Delivering Niko's " + ToNiceTitleCase(personalVehName.empty() ? "Car" : personalVehName) + "...",
                    UI::RGBA(248, 250, 255, 255), 2.6f, FeedIconKind::Car);
                break;
            }
            case 4: { // ENGINE ON / OFF
                if (!vehValid) { ShowToast("NO RECENT VEHICLE FOUND", UI::RGBA(250, 195, 65, 255), 2.2f); break; }
                lastVehEngineOff = !lastVehEngineOff;
                if (natives.setCarEngineOn) {
                    natives.InvokeVoid(natives.setCarEngineOn, targetVeh, lastVehEngineOff ? 0 : 1, 1);
                }
                ShowToast(lastVehEngineOff ? "ENGINE TURNED OFF" : "ENGINE STARTED", UI::RGBA(220, 228, 240, 255), 2.2f);
                break;
            }
            case 5: { // TRUNK OPEN / CLOSE (Door 5 = Trunk)
                if (!vehValid) { ShowToast("NO RECENT VEHICLE FOUND", UI::RGBA(250, 195, 65, 255), 2.2f); break; }
                lastVehTrunkOpen = !lastVehTrunkOpen;
                if (lastVehTrunkOpen && natives.openCarDoor) {
                    natives.InvokeVoid(natives.openCarDoor, targetVeh, 5);
                } else if (!lastVehTrunkOpen && natives.shutCarDoor) {
                    natives.InvokeVoid(natives.shutCarDoor, targetVeh, 5);
                }
                ShowToast(lastVehTrunkOpen ? "TRUNK OPENED" : "TRUNK CLOSED", UI::RGBA(220, 228, 240, 255), 2.2f);
                break;
            }
            case 6: { // RESTORED CUT WEAPON: POOL CUE (WeaponInfo.xml ID 2, cut from freeroam shops!)
                bool hasCue = (state.weaponId == 2) ||
                              (natives.hasCharGotWeapon && natives.Invoke<uint32_t>(natives.hasCharGotWeapon, ped, 2u) != 0);
                if (!hasCue) {
                    if (state.cash < 25) { ShowToast("NEED $25 FOR POOL CUE", UI::RGBA(255, 110, 122, 255), 2.5f); break; }
                    if (natives.addScore) natives.InvokeVoid(natives.addScore, playerId, -25);
                    ShowToast("EQUIPPED CUT WEAPON: POOL CUE ($25)", UI::RGBA(118, 232, 192, 255), 3.0f);
                } else {
                    ShowToast("EQUIPPED POOL CUE", UI::RGBA(118, 232, 192, 255), 2.2f);
                }
                poolCueRequested.store(true, std::memory_order_relaxed);
                break;
            }
            case 7: { // RESTORED BETA FEATURE: LCPD 1-STAR TRAFFIC CITATION / FINE ($100)
                if (state.wantedLevel == 0) { ShowToast("NO ACTIVE LCPD CITATION", UI::RGBA(200, 210, 224, 255), 2.2f); break; }
                if (state.wantedLevel > 1)  { ShowToast("LCPD REFUSES TICKET ABOVE 1 STAR", UI::RGBA(255, 110, 122, 255), 2.8f); break; }
                if (state.cash < 100)       { ShowToast("NEED $100 TO PAY LCPD TICKET", UI::RGBA(255, 110, 122, 255), 2.5f); break; }
                if (natives.addScore) natives.InvokeVoid(natives.addScore, playerId, -100);
                pendingWantedLevel.store(0, std::memory_order_relaxed);
                ShowToast("LCPD 1-STAR TICKET PAID (-$100)", UI::RGBA(110, 188, 252, 255), 3.2f);
                break;
            }
        }
    }

    void UpdateWeaponWheelInput(float dt) {
        if (!cfg.enableWeaponWheel || !state.visible) {
            if (wheelOpen) {
                wheelOpen = false;
                wheelActiveAtomic.store(false, std::memory_order_relaxed);
                if (wheelSlowMoActive) { SetTimeScaleSEH(1.0f); wheelSlowMoActive = false; }
            }
            return;
        }

        HWND fg = GetForegroundWindow();
        DWORD fgPid = 0;
        if (fg) GetWindowThreadProcessId(fg, &fgPid);
        bool focused = (fgPid == GetCurrentProcessId());
        bool tabDown = focused && ((GetAsyncKeyState(cfg.wheelKey) & 0x8000) != 0);

        if (tabDown && !wheelOpen) {
            wheelOpen = true;
            wheelActiveAtomic.store(true, std::memory_order_relaxed);
            wheelMouseDX.store(0, std::memory_order_relaxed);
            wheelMouseDY.store(0, std::memory_order_relaxed);
            wheelMouseDZ.store(0, std::memory_order_relaxed);
            wheelCursorX = 0.0f;
            wheelCursorY = 0.0f;
            wheelScrollAccum = 0;
            wheelScrollCd    = 0.0f;

            RECT rc{};
            if (fg && GetWindowRect(fg, &rc)) {
                wheelCenterScreen.x = (rc.left + rc.right) / 2;
                wheelCenterScreen.y = (rc.top + rc.bottom) / 2;
            } else {
                wheelCenterScreen.x = GetSystemMetrics(SM_CXSCREEN) / 2;
                wheelCenterScreen.y = GetSystemMetrics(SM_CYSCREEN) / 2;
            }
            if (!mouseHookReady) SetCursorPos(wheelCenterScreen.x, wheelCenterScreen.y);

            __try { PopulateWeaponWheelUnsafe(state.playerPed, true); } __except (EXCEPTION_EXECUTE_HANDLER) {}
            for (int i = 0; i < 8; ++i) {
                for (const auto& w : wheelSlots[i].weapons) {
                    if (w.id == state.weaponId) { wheelHoverSlot = i; break; }
                }
            }
            if (cfg.wheelSlowMo < 0.99f) {
                SetTimeScaleSEH(cfg.wheelSlowMo);
                wheelSlowMoActive = true;
            }
        } else if (tabDown && wheelOpen) {
            int dx = 0, dy = 0, dz = 0;
            if (mouseHookReady) {
                dx = wheelMouseDX.exchange(0, std::memory_order_relaxed);
                dy = wheelMouseDY.exchange(0, std::memory_order_relaxed);
                dz = wheelMouseDZ.exchange(0, std::memory_order_relaxed);
            } else {
                POINT cur{};
                if (GetCursorPos(&cur)) {
                    dx = cur.x - wheelCenterScreen.x;
                    dy = cur.y - wheelCenterScreen.y;
                    if (dx != 0 || dy != 0) SetCursorPos(wheelCenterScreen.x, wheelCenterScreen.y);
                }
            }

            if (dx != 0 || dy != 0) {
                wheelCursorX = std::max(-120.0f, std::min(120.0f, wheelCursorX + static_cast<float>(dx) * 1.15f));
                wheelCursorY = std::max(-120.0f, std::min(120.0f, wheelCursorY + static_cast<float>(dy) * 1.15f));
                float dist = std::sqrt(wheelCursorX * wheelCursorX + wheelCursorY * wheelCursorY);
                if (dist > 18.0f) {
                    int nSlots = (wheelTab == 1) ? 6 : 8;
                    float step = 360.0f / static_cast<float>(nSlots);
                    float deg = std::atan2(wheelCursorX, -wheelCursorY) * (180.0f / UI::kPi);
                    deg = NormalizeDeg(deg + step * 0.5f);
                    wheelHoverSlot = static_cast<int>(deg / step) % nSlots;
                }
            }

            if (wheelScrollCd > 0.0f) wheelScrollCd = std::max(0.0f, wheelScrollCd - dt);
            auto& slot = wheelSlots[wheelHoverSlot];
            bool qNow   = (GetAsyncKeyState('Q') & 0x8000) != 0;
            bool eNow   = (GetAsyncKeyState('E') & 0x8000) != 0;
            bool spcNow = (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0 || (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;

            if (wheelTab == 0 && !slot.weapons.empty()) {
                int n = static_cast<int>(slot.weapons.size());
                // Smooth debounced mouse scroll detent cycles weapons within the same slot (e.g. Unarmed <-> Bat!)
                if (dz != 0) {
                    wheelScrollAccum += dz;
                    if (wheelScrollCd <= 0.0f) {
                        if (wheelScrollAccum >= 90) {
                            slot.activeIdx   = (slot.activeIdx + 1) % n;
                            wheelScrollAccum = 0;
                            wheelScrollCd    = 0.13f;
                        } else if (wheelScrollAccum <= -90) {
                            slot.activeIdx   = (slot.activeIdx + n - 1) % n;
                            wheelScrollAccum = 0;
                            wheelScrollCd    = 0.13f;
                        }
                    } else {
                        wheelScrollAccum = 0;
                    }
                }
            } else {
                wheelScrollAccum = 0;
            }

            // Q / E (or Space / RMB) switches cleanly between WEAPONS (0) and ITEMS (1) tabs!
            bool qeFlip = (qNow && !qWasDown) || (eNow && !eWasDown);
            if (qeFlip || (spcNow && !tabFlipKeyDown)) {
                wheelTab = (wheelTab == 0) ? 1 : 0;
                if (wheelTab == 1 && wheelHoverSlot >= 6) wheelHoverSlot = 0;
            }
            qWasDown       = qNow;
            eWasDown       = eNow;
            tabFlipKeyDown = spcNow;

            // Bottom-left Health Item Quick-Use hotkeys while Weapon Switcher is open: [Z] Zombix, [X] Trauma Kit, [V] Toggle Vehicle/Weapon Stats!
            bool zNow = (GetAsyncKeyState('Z') & 0x8000) != 0;
            bool xNow = (GetAsyncKeyState('X') & 0x8000) != 0;
            bool vNow = (GetAsyncKeyState('V') & 0x8000) != 0;
            if (zNow && !wheelZPrevDown) ExecuteItemsWheelSlotSEH(0); // Zombix
            if (xNow && !wheelXPrevDown) ExecuteItemsWheelSlotSEH(1); // Trauma Kit
            if (vNow && !wheelVPrevDown && state.inVehicle) wheelShowVehStats = !wheelShowVehStats;
            wheelZPrevDown = zNow;
            wheelXPrevDown = xNow;
            wheelVPrevDown = vNow;

            int maxK = (wheelTab == 1) ? 6 : 8;
            for (int k = 0; k < maxK; ++k) {
                if ((GetAsyncKeyState('1' + k) & 0x8000) != 0) wheelHoverSlot = k;
            }
        } else if (!tabDown && wheelOpen) {
            wheelOpen = false;
            wheelZPrevDown = false;
            wheelXPrevDown = false;
            wheelVPrevDown = false;
            wheelActiveAtomic.store(false, std::memory_order_relaxed);
            if (wheelSlowMoActive) {
                SetTimeScaleSEH(1.0f);
                wheelSlowMoActive = false;
            }
            if (wheelTab == 1) {
                ExecuteItemsWheelSlotSEH(wheelHoverSlot + 2); // Utility slots 2..7 (0=Zombix, 1=Trauma Kit are on bottom-left dock!)
                wheelTab = 0;
            } else {
                auto& slot = wheelSlots[wheelHoverSlot];
                if (!slot.weapons.empty()) {
                    int idx = std::max(0, std::min(slot.activeIdx, static_cast<int>(slot.weapons.size()) - 1));
                    uint32_t chosenId = slot.weapons[idx].id;
                    if (chosenId != state.weaponId) {
                        ApplyWheelSelectionSEH(state.playerPed, chosenId);
                    }
                    weaponTimer = 5.0f;
                }
            }
        }
        (void)dt;
    }

    void UpdateDynamicTimers(float dt) {
        // 0. Decay Directional Damage Arcs & Cash Delta Popups & HUD Pulse Timer
        for (auto it = damageArcs.begin(); it != damageArcs.end(); ) {
            it->timer -= dt;
            if (it->timer <= 0.0f) it = damageArcs.erase(it);
            else ++it;
        }
        {
            SrwTryGuard lk(feedLock);
            if (lk.locked) {
                for (auto it = cashDeltas.begin(); it != cashDeltas.end(); ) {
                    it->timer -= dt;
                    if (it->timer <= 0.0f) it = cashDeltas.erase(it);
                    else ++it;
                }
            }
        }
        if (hudPulseTimer > 0.0f) hudPulseTimer = std::max(0.0f, hudPulseTimer - dt);
        bool pulseOn = (hudPulseTimer > 0.0f);

        // 1. Top-Left Health / Stamina / Armor auto-fade
        if (prevHealthVal < 0.0f) {
            prevHealthVal  = state.healthNorm;
            prevArmorVal   = state.armorNorm;
            prevStaminaVal = state.staminaNorm;
        } else {
            bool healthChanged  = std::fabs(state.healthNorm - prevHealthVal) > 0.004f;
            bool armorChanged   = std::fabs(state.armorNorm - prevArmorVal) > 0.004f;
            bool staminaChanged = std::fabs(state.staminaNorm - prevStaminaVal) > 0.004f;

            if (healthChanged) {
                healthTimer = 4.8f;
                if (state.armorNorm > 0.005f) armorTimer = 4.8f;
            }
            if (armorChanged) {
                armorTimer = 4.8f;
                healthTimer = std::max(healthTimer, 4.8f);
            }
            if (staminaChanged || state.staminaNorm < 0.992f) {
                staminaTimer = 3.2f;
            }
            if (state.healthNorm < 0.35f) {
                healthTimer = std::max(healthTimer, 1.5f);
            }
            prevHealthVal  = state.healthNorm;
            prevArmorVal   = state.armorNorm;
            prevStaminaVal = state.staminaNorm;
        }

        if (healthTimer > 0.0f)  healthTimer  -= dt;
        if (armorTimer > 0.0f)   armorTimer   -= dt;
        if (staminaTimer > 0.0f) staminaTimer -= dt;
        if (std::fabs(focusNorm - prevFocusVal) > 0.004f || focusActive) {
            focusTimer = std::max(focusTimer, 3.8f);
            prevFocusVal = focusNorm;
        }
        if (focusTimer > 0.0f)   focusTimer   -= dt;

        bool wantHealth  = !cfg.dynamicStatusBars || wheelOpen || pulseOn || (healthTimer > 0.0f);
        bool wantStamina = !cfg.dynamicStatusBars || wheelOpen || pulseOn || (staminaTimer > 0.0f);
        bool wantArmor   = (!cfg.dynamicStatusBars && state.armorNorm > 0.005f) ||
                           ((wheelOpen || pulseOn) && state.armorNorm > 0.005f) ||
                           (armorTimer > 0.0f);
        bool wantFocus   = cfg.enableFocus && (!cfg.dynamicStatusBars || wheelOpen || pulseOn || focusActive || (focusTimer > 0.0f));

        float fadeIn  = 1.0f - std::exp(-12.0f * dt);
        float fadeOut = 1.0f - std::exp(-4.5f * dt);
        healthAlpha  = Lerp(healthAlpha,  wantHealth  ? 1.0f : 0.0f, wantHealth  ? fadeIn : fadeOut);
        staminaAlpha = Lerp(staminaAlpha, wantStamina ? 1.0f : 0.0f, wantStamina ? fadeIn : fadeOut);
        armorAlpha   = Lerp(armorAlpha,   wantArmor   ? 1.0f : 0.0f, wantArmor   ? fadeIn : fadeOut);
        focusAlpha   = Lerp(focusAlpha,   wantFocus   ? 1.0f : 0.0f, wantFocus   ? fadeIn : fadeOut);
        focusVignetteAlpha = Lerp(focusVignetteAlpha, (cfg.enableFocus && focusActive) ? 1.0f : 0.0f, 1.0f - std::exp(-8.0f * dt));

        bool wantFuel = state.inVehicle && !wheelOpen;
        fuelGaugeAlpha = Lerp(fuelGaugeAlpha, wantFuel ? 1.0f : 0.0f, wantFuel ? fadeIn : fadeOut);

        bool wantVehStatus = state.inVehicle && !wheelOpen && (
            cfg.alwaysShowVehStatus || pulseOn || vehCardTimer > 0.0f ||
            isRefueling || nearGasStation || currentFuelNorm < 0.22f ||
            state.engineHealthNorm < 0.55f || state.bodyHealthNorm < 0.55f);
        vehStatusAlpha = Lerp(vehStatusAlpha, wantVehStatus ? 1.0f : 0.0f, wantVehStatus ? fadeIn : fadeOut);

        bool wantNpcPrompt = cfg.showNpcPrompt && npcTargetActive && !state.inVehicle && !wheelOpen;
        npcPromptAlpha = Lerp(npcPromptAlpha, wantNpcPrompt ? 1.0f : 0.0f, wantNpcPrompt ? (1.0f - std::exp(-16.0f * dt)) : (1.0f - std::exp(-10.0f * dt)));

        // 2. Top-Right Weapon + Ammo
        bool aiming = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0 && !state.inVehicle && state.weaponId != 0;
        if (prevWeaponId == 0xFFFFFFFF) {
            prevWeaponId = state.weaponId;
            prevAmmoTot  = state.ammoTotal;
            prevAmmoClip = state.ammoClip;
            if (state.weaponId != 0) weaponTimer = 3.5f;
        } else {
            if (state.weaponId != prevWeaponId || state.ammoTotal != prevAmmoTot || state.ammoClip != prevAmmoClip) {
                weaponTimer = 5.0f;
                prevWeaponId = state.weaponId;
                prevAmmoTot  = state.ammoTotal;
                prevAmmoClip = state.ammoClip;
            }
        }
        if (aiming) weaponTimer = std::max(weaponTimer, 1.5f);
        if (weaponTimer > 0.0f) weaponTimer -= dt;
        bool wantWeapon = ((cfg.alwaysShowWeapon || pulseOn) && state.weaponId != 0) || (weaponTimer > 0.0f);
        weaponAlpha = Lerp(weaponAlpha, (wantWeapon && !wheelOpen) ? 1.0f : 0.0f, wantWeapon ? fadeIn : fadeOut);

        // 3. Top-Right Stars & Cash
        bool wantStars = (cfg.alwaysShowStars || state.wantedLevel > 0) && !wheelOpen;
        starsAlpha = Lerp(starsAlpha, wantStars ? 1.0f : 0.0f, wantStars ? fadeIn : fadeOut);
        if (cashTimer > 0.0f) cashTimer -= dt;
        bool wantCash = wheelOpen || pulseOn || (cashTimer > 0.0f);
        cashAlpha = Lerp(cashAlpha, wantCash ? 1.0f : 0.0f, wantCash ? fadeIn : fadeOut);

        // 4. Bottom-Left Cards: Turn-by-Turn GPS (VEHICLE ONLY) + Radio Card + Vehicle Card + Area Card
        bool justEnteredCar = state.inVehicle && !prevInVehicle;
        if (justEnteredCar && cfg.enableWeatherAlerts &&
            (currentWeather == 4 || currentWeather == 5 || currentWeather == 6 || currentWeather == 7)) {
            weatherNotifTimer = std::max(weatherNotifTimer, 5.5f);
        }
        if (weatherNotifTimer > 0.0f) weatherNotifTimer = std::max(0.0f, weatherNotifTimer - dt);
        bool wantWeatherNotif = cfg.enableWeatherAlerts && !wheelOpen && (weatherNotifTimer > 0.0f);
        weatherNotifAlpha = Lerp(weatherNotifAlpha, wantWeatherNotif ? 1.0f : 0.0f, wantWeatherNotif ? fadeIn : fadeOut);

        float rawSpdDisp = state.inVehicle ? (cfg.useMph ? (state.speedMs * 2.23694f) : (state.speedMs * 3.6f)) : 0.0f;
        animSpeedDisplay = Lerp(animSpeedDisplay, rawSpdDisp, 1.0f - std::exp(-14.0f * dt));
        if (state.inVehicle && (justEnteredCar || state.vehicleName != prevVehicleName)) {
            vehCardTimer = 6.0f;
            prevVehicleName = state.vehicleName;
        }

        // Radio card triggers on car entry (if radio on), station switch, retuning, or new song!
        if (state.inVehicle && state.radio.active) {
            bool stationChanged = (state.radio.rawStation != prevRadioStation);
            bool songChanged    = (state.radio.trackId > 0 && state.radio.trackId != prevRadioTrackId) ||
                                  (!state.radio.songTitle.empty() && state.radio.songTitle != prevRadioSong);
            if (justEnteredCar || stationChanged || songChanged || state.radio.retuning) {
                radioCardTimer   = 6.8f;
                prevRadioStation = state.radio.rawStation;
                prevRadioTrackId = state.radio.trackId;
                prevRadioSong    = state.radio.songTitle;
            }
        } else {
            radioCardTimer = 0.0f;
            prevRadioStation.clear();
            prevRadioTrackId = -1;
            prevRadioSong.clear();
        }
        prevInVehicle = state.inVehicle;

        if (!state.zoneName.empty() && state.zoneName != prevZoneName) {
            areaCardTimer = 5.0f;
            prevZoneName = state.zoneName;
        }
        if (!state.streetName.empty() && state.streetName != prevStreetName) {
            areaCardTimer = std::max(areaCardTimer, 4.0f);
            prevStreetName = state.streetName;
        }

        if (vehCardTimer > 0.0f)   vehCardTimer   -= dt;
        if (areaCardTimer > 0.0f)  areaCardTimer  -= dt;
        if (radioCardTimer > 0.0f) radioCardTimer -= dt;

        bool wantGps   = state.inVehicle && state.gps.active && !wheelOpen;
        bool wantRadio = cfg.showRadioCard && state.inVehicle && state.radio.active && !wheelOpen &&
                         (cfg.alwaysShowRadioCard || radioCardTimer > 0.0f);
        bool wantVeh   = state.inVehicle && !wheelOpen && (cfg.alwaysShowVehCard || pulseOn || vehCardTimer > 0.0f);
        bool wantArea  = !state.inVehicle && !wantRadio && !wheelOpen && (pulseOn || areaCardTimer > 0.0f);

        gpsCardAlpha   = Lerp(gpsCardAlpha,   wantGps   ? 1.0f : 0.0f, wantGps   ? fadeIn : fadeOut);
        radioCardAlpha = Lerp(radioCardAlpha, wantRadio ? 1.0f : 0.0f, wantRadio ? fadeIn : fadeOut);
        vehCardAlpha   = Lerp(vehCardAlpha,   wantVeh   ? 1.0f : 0.0f, wantVeh   ? fadeIn : fadeOut);
        areaCardAlpha  = Lerp(areaCardAlpha,  wantArea  ? 1.0f : 0.0f, wantArea  ? fadeIn : fadeOut);

        // 5. Native Radio Switcher Observer (hides Cop Scanner cleanly while switching!), Cop Scanner, Tooltips, Subtitles, Mission Title, Loading
        if (radioSwitchHold > 0.0f) radioSwitchHold = std::max(0.0f, radioSwitchHold - dt);
        bool radioHudLive = (renderTick >= lastRadioSwitchTick) && ((renderTick - lastRadioSwitchTick) <= 4);
        bool nativeRadioSwitchActive = state.inVehicle && (radioHudLive || radioSwitchHold > 0.0f || state.radio.retuning);
        bool wantRadioSwitch = cfg.showCustomRadioHud && nativeRadioSwitchActive && !wheelOpen;
        radioSwitchAlpha = Lerp(radioSwitchAlpha, wantRadioSwitch ? 1.0f : 0.0f, wantRadioSwitch ? fadeIn : fadeOut);

        bool wantDispatch = cfg.showLcpdDispatch && state.wantedLevel > 0 && !wheelOpen && !nativeRadioSwitchActive;
        dispatchAlpha = Lerp(dispatchAlpha, wantDispatch ? 1.0f : 0.0f, wantDispatch ? fadeIn : fadeOut);

        bool wantTooltip = cfg.showCustomTooltips && !wheelOpen && !parsedTooltipTokens.empty() &&
                           (renderTick >= lastTooltipTick) && ((renderTick - lastTooltipTick) <= 4);
        tooltipAlpha = Lerp(tooltipAlpha, wantTooltip ? 1.0f : 0.0f, wantTooltip ? fadeIn : fadeOut);

        bool wantSubtitle = cfg.showCustomSubtitles && !parsedSubtitleTokens.empty() &&
                            (renderTick >= lastSubtitleTick) && ((renderTick - lastSubtitleTick) <= 4);
        subtitleAlpha = Lerp(subtitleAlpha, wantSubtitle ? 1.0f : 0.0f, wantSubtitle ? fadeIn : fadeOut);

        bool wantMission = cfg.showCustomMission && !liveMissionTitle.empty() &&
                           (renderTick >= lastMissionTick) && ((renderTick - lastMissionTick) <= 8);
        if (wantMission) missionTitleTime += dt;
        float mFadeIn  = 1.0f - std::exp(-7.5f * dt);
        float mFadeOut = 1.0f - std::exp(-5.0f * dt);
        missionTitleAlpha = Lerp(missionTitleAlpha, wantMission ? 1.0f : 0.0f, wantMission ? mFadeIn : mFadeOut);

        bool wantLoad = !liveLoadingText.empty() && (renderTick >= lastLoadingTick) && ((renderTick - lastLoadingTick) <= 8);
        loadingAlpha = Lerp(loadingAlpha, wantLoad ? 1.0f : 0.0f, wantLoad ? fadeIn : fadeOut);
    }

    void UpdateHotkeys() {
        bool tNow = (GetAsyncKeyState(cfg.toggleKey) & 0x8000) != 0;
        if (tNow && !toggleKeyDown) cfg.enabled = !cfg.enabled;
        toggleKeyDown = tNow;

        bool rNow = (GetAsyncKeyState(cfg.reloadKey) & 0x8000) != 0;
        if (rNow && !reloadKeyDown && !cfg.iniPath.empty()) {
            size_t pos = cfg.iniPath.find_last_of("\\/");
            std::string dir = (pos != std::string::npos) ? cfg.iniPath.substr(0, pos) : ".";
            cfg.Load(cfg.iniPath, dir);
        }
        reloadKeyDown = rNow;

        // v11: On-Demand HUD Pulse Key (H) — smoothly reveals all dynamic HUD elements for 4.2s!
        if (cfg.hudPulseKey > 0 && state.visible) {
            HWND fg = GetForegroundWindow();
            DWORD fgPid = 0;
            if (fg) GetWindowThreadProcessId(fg, &fgPid);
            bool focused = (fgPid == GetCurrentProcessId());
            bool pNow = focused && ((GetAsyncKeyState(cfg.hudPulseKey) & 0x8000) != 0);
            if (pNow && !hudPulseKeyDown) {
                hudPulseTimer = 4.2f;
            }
            hudPulseKeyDown = pNow;
        } else {
            hudPulseKeyDown = false;
        }
    }

    // Save a clean 24-bit BMP screenshot from D3D9 backbuffer directly to <GTAIV>\Screenshots\ !
    void CapturePhotoModeScreenshot(IDirect3DDevice9* dev) {
        if (!dev) return;
        IDirect3DSurface9* backBuf = nullptr;
        if (FAILED(dev->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &backBuf)) || !backBuf) return;

        D3DSURFACE_DESC desc{};
        backBuf->GetDesc(&desc);
        IDirect3DSurface9* sysSurf = nullptr;
        if (SUCCEEDED(dev->CreateOffscreenPlainSurface(desc.Width, desc.Height, desc.Format, D3DPOOL_SYSTEMMEM, &sysSurf, nullptr)) && sysSurf) {
            if (SUCCEEDED(dev->GetRenderTargetData(backBuf, sysSurf))) {
                D3DLOCKED_RECT lr{};
                if (SUCCEEDED(sysSurf->LockRect(&lr, nullptr, D3DLOCK_READONLY))) {
                    char exePath[MAX_PATH]{};
                    GetModuleFileNameA(nullptr, exePath, MAX_PATH);
                    std::string dir(exePath);
                    size_t sl = dir.find_last_of("\\/");
                    if (sl != std::string::npos) dir = dir.substr(0, sl);
                    std::string shotDir = dir + "\\Screenshots";
                    CreateDirectoryA(shotDir.c_str(), nullptr);

                    SYSTEMTIME st{};
                    GetLocalTime(&st);
                    char filePath[MAX_PATH]{};
                    std::snprintf(filePath, sizeof(filePath), "%s\\GTA6HUD_%04u%02u%02u_%02u%02u%02u.bmp",
                        shotDir.c_str(), st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);

                    FILE* fp = nullptr;
                    if (fopen_s(&fp, filePath, "wb") == 0 && fp) {
                        uint32_t w = desc.Width, h = desc.Height;
                        uint32_t rowBytes = (w * 3u + 3u) & ~3u;
                        uint32_t imgBytes = rowBytes * h;
                        uint32_t fileBytes = 54u + imgBytes;
                        uint8_t hdr[54]{};
                        hdr[0] = 'B'; hdr[1] = 'M';
                        std::memcpy(hdr + 2,  &fileBytes, 4);
                        uint32_t off = 54; std::memcpy(hdr + 10, &off, 4);
                        uint32_t bih = 40; std::memcpy(hdr + 14, &bih, 4);
                        std::memcpy(hdr + 18, &w, 4);
                        std::memcpy(hdr + 22, &h, 4);
                        uint16_t pl = 1, bpp = 24;
                        std::memcpy(hdr + 26, &pl, 2);
                        std::memcpy(hdr + 28, &bpp, 2);
                        std::memcpy(hdr + 34, &imgBytes, 4);
                        std::fwrite(hdr, 1, 54, fp);

                        std::vector<uint8_t> row(rowBytes, 0);
                        const uint8_t* base = reinterpret_cast<const uint8_t*>(lr.pBits);
                        for (int y = static_cast<int>(h) - 1; y >= 0; --y) {
                            const uint8_t* src = base + static_cast<size_t>(y) * static_cast<size_t>(lr.Pitch);
                            for (uint32_t x = 0; x < w; ++x) {
                                row[x * 3 + 0] = src[x * 4 + 0];
                                row[x * 3 + 1] = src[x * 4 + 1];
                                row[x * 3 + 2] = src[x * 4 + 2];
                            }
                            std::fwrite(row.data(), 1, rowBytes, fp);
                        }
                        std::fclose(fp);
                        ShowToast("PHOTO SAVED TO SCREENSHOTS", UI::RGBA(116, 248, 194, 255), 2.8f);
                    }
                    sysSurf->UnlockRect();
                }
            }
            sysSurf->Release();
        }
        backBuf->Release();
    }

    void RenderPhotoModeOverlay(IDirect3DDevice9* dev, float dt) {
        if (photoShutterFlash > 0.0f)    photoShutterFlash    = std::max(0.0f, photoShutterFlash - dt * 3.8f);
        if (photoSavedToastTimer > 0.0f) photoSavedToastTimer = std::max(0.0f, photoSavedToastTimer - dt);

        HWND fg = GetForegroundWindow();
        DWORD fgPid = 0;
        if (fg) GetWindowThreadProcessId(fg, &fgPid);
        bool focused = (fgPid == GetCurrentProcessId());
        if (focused) {
            auto clampF = [](float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); };

            // 1) Free-Roaming 3D Camera Controls (Mouse Look + Scroll Zoom + WASD Fly + C/Z Vertical!)
            int mdx = photoMouseDX.exchange(0, std::memory_order_relaxed);
            int mdy = photoMouseDY.exchange(0, std::memory_order_relaxed);
            int mdz = photoMouseDZ.exchange(0, std::memory_order_relaxed);
            if (mdx != 0 || mdy != 0) {
                photoCamYaw   = NormalizeDeg(photoCamYaw - static_cast<float>(mdx) * 0.14f);
                photoCamPitch = clampF(photoCamPitch - static_cast<float>(mdy) * 0.14f, -85.0f, 85.0f);
            }
            if (mdz != 0) {
                photoCamFov = clampF(photoCamFov - (static_cast<float>(mdz) / 120.0f) * 3.5f, 15.0f, 95.0f);
            }

            float moveF = ((GetAsyncKeyState('W') & 0x8000) ? 1.0f : 0.0f) - ((GetAsyncKeyState('S') & 0x8000) ? 1.0f : 0.0f);
            float moveR = ((GetAsyncKeyState('D') & 0x8000) ? 1.0f : 0.0f) - ((GetAsyncKeyState('A') & 0x8000) ? 1.0f : 0.0f);
            float moveU = ((GetAsyncKeyState('C') & 0x8000) ? 1.0f : 0.0f) - ((GetAsyncKeyState('Z') & 0x8000) ? 1.0f : 0.0f);
            if (moveF != 0.0f || moveR != 0.0f || moveU != 0.0f) {
                float pitchRad = photoCamPitch * (UI::kPi / 180.0f);
                float yawRad   = photoCamYaw   * (UI::kPi / 180.0f);
                float cp = std::cos(pitchRad), sp = std::sin(pitchRad);
                float cy = std::cos(yawRad),   sy = std::sin(yawRad);
                // GTA IV Euler ZXY forward & right vectors
                float fx = -sy * cp, fy = cy * cp, fz = sp;
                float rx = cy,       ry = sy,      rz = 0.0f;
                float spd = 9.0f * photoCamSpeed * dt;
                GTA4::Vec3 nextPos{
                    photoCamPos.x + (fx * moveF + rx * moveR) * spd,
                    photoCamPos.y + (fy * moveF + ry * moveR) * spd,
                    photoCamPos.z + (fz * moveF + moveU) * spd
                };
                // Keep camera within a generous 45m sphere around Niko so world stays streamed
                float ddx = nextPos.x - state.pos.x, ddy = nextPos.y - state.pos.y, ddz = nextPos.z - state.pos.z;
                float dist = std::sqrt(ddx * ddx + ddy * ddy + ddz * ddz);
                if (dist <= 45.0f) {
                    photoCamPos = nextPos;
                } else if (dist > 0.01f) {
                    float sc = 45.0f / dist;
                    photoCamPos = { state.pos.x + ddx * sc, state.pos.y + ddy * sc, state.pos.z + ddz * sc };
                }
            }

            // 2) Top-Left Menu Navigation (Arrow Keys + Q/E Tabs + R Reset Cam + H Hide UI + X Reset All)
            bool uNow   = (GetAsyncKeyState(VK_UP) & 0x8000) != 0;
            bool dNow   = (GetAsyncKeyState(VK_DOWN) & 0x8000) != 0;
            bool lNow   = (GetAsyncKeyState(VK_LEFT) & 0x8000) != 0;
            bool rNow   = (GetAsyncKeyState(VK_RIGHT) & 0x8000) != 0;
            bool qNow   = (GetAsyncKeyState('Q') & 0x8000) != 0;
            bool eNow   = (GetAsyncKeyState('E') & 0x8000) != 0;
            bool hNow   = (GetAsyncKeyState('H') & 0x8000) != 0;
            bool xNow   = (GetAsyncKeyState('X') & 0x8000) != 0;
            bool rcNow  = (GetAsyncKeyState('R') & 0x8000) != 0;
            bool spNow  = ((GetAsyncKeyState(VK_SPACE) & 0x8000) != 0) || ((GetAsyncKeyState(VK_RETURN) & 0x8000) != 0);
            bool escNow = (GetAsyncKeyState(VK_ESCAPE) & 0x8000) != 0;

            if (qNow && !photoQPrevDown) { photoTabIdx = (photoTabIdx + 3) % 4; photoRowIdx = 0; }
            if (eNow && !photoEPrevDown) { photoTabIdx = (photoTabIdx + 1) % 4; photoRowIdx = 0; }
            if (uNow && !photoUpPrevDown)   photoRowIdx = (photoRowIdx + 3) % 4;
            if (dNow && !photoDownPrevDown) photoRowIdx = (photoRowIdx + 1) % 4;

            int stepDir = 0;
            if (lNow && !photoLeftPrevDown)  stepDir = -1;
            if (rNow && !photoRightPrevDown) stepDir = +1;
            float holdDir = (rNow ? 1.0f : 0.0f) - (lNow ? 1.0f : 0.0f);

            // Apply adjustments based on active tab & row
            if (photoTabIdx == 0) { // CAMERA (matches GTA 6 reference!)
                if (photoRowIdx == 0 && holdDir != 0.0f) photoCamSpeed = clampF(photoCamSpeed + holdDir * dt * 1.2f, 0.1f, 2.0f);
                else if (photoRowIdx == 1 && stepDir != 0) photoGrid = !photoGrid;
                else if (photoRowIdx == 2 && holdDir != 0.0f) photoCamRoll = clampF(photoCamRoll + holdDir * dt * 45.0f, -45.0f, 45.0f);
                else if (photoRowIdx == 3 && stepDir != 0) photoAspectIdx = (photoAspectIdx + stepDir + 4) % 4;
            } else if (photoTabIdx == 1) { // FILTERS
                if (photoRowIdx == 0 && stepDir != 0) photoFilterIdx = (photoFilterIdx + stepDir + 6) % 6;
                else if (photoRowIdx == 1 && holdDir != 0.0f) photoFilterStrength = clampF(photoFilterStrength + holdDir * dt * 0.75f, 0.0f, 1.0f);
                else if (photoRowIdx == 2 && holdDir != 0.0f) photoWarmth = clampF(photoWarmth + holdDir * dt * 1.10f, -1.0f, 1.0f);
                else if (photoRowIdx == 3 && holdDir != 0.0f) photoContrastWash = clampF(photoContrastWash + holdDir * dt * 0.75f, 0.0f, 1.0f);
            } else if (photoTabIdx == 2) { // LIGHTING
                if (photoRowIdx == 0 && holdDir != 0.0f) photoExposure = clampF(photoExposure + holdDir * dt * 0.65f, -0.5f, 0.5f);
                else if (photoRowIdx == 1 && holdDir != 0.0f) photoVignette = clampF(photoVignette + holdDir * dt * 0.75f, 0.0f, 1.0f);
                else if (photoRowIdx == 2 && holdDir != 0.0f) photoSkyTint = clampF(photoSkyTint + holdDir * dt * 0.75f, 0.0f, 1.0f);
                else if (photoRowIdx == 3 && holdDir != 0.0f) photoGlow = clampF(photoGlow + holdDir * dt * 0.75f, 0.0f, 1.0f);
            } else if (photoTabIdx == 3) { // FRAME
                if (photoRowIdx == 0 && stepDir != 0) photoAspectIdx = (photoAspectIdx + stepDir + 4) % 4;
                else if (photoRowIdx == 1 && stepDir != 0) photoBorderIdx = (photoBorderIdx + stepDir + 4) % 4;
                else if (photoRowIdx == 2 && stepDir != 0) photoGrid = !photoGrid;
                else if (photoRowIdx == 3 && stepDir != 0) photoHideUi = !photoHideUi;
            }

            if (hNow  && !photoHidePrevDown)     photoHideUi = !photoHideUi;
            if (rcNow && !photoResetCamPrevDown) ResetPhotoCamera();
            if (xNow  && !photoResetPrevDown)    ResetPhotoModeDefaults();
            if (spNow && !photoSnapPrevDown) {
                photoSnapPending     = true;
                photoShutterFlash    = 1.0f;
                photoSavedToastTimer = 2.6f;
                PlayHealChimeAsync(false);
            }
            if (escNow && !photoEscPrevDown) {
                photoModeOpen = false;
                photoModeAtomic.store(false, std::memory_order_relaxed);
                escSwallowUntilMs.store(GetTickCount64() + 350, std::memory_order_relaxed);
                SetMapPausedSEH(false);
                mapSlowMoActive = false;
                return;
            }
            photoUpPrevDown       = uNow;
            photoDownPrevDown     = dNow;
            photoLeftPrevDown     = lNow;
            photoRightPrevDown    = rNow;
            photoQPrevDown        = qNow;
            photoEPrevDown        = eNow;
            photoHidePrevDown     = hNow;
            photoResetPrevDown    = xNow;
            photoResetCamPrevDown = rcNow;
            photoSnapPrevDown     = spNow;
            photoEscPrevDown      = escNow;
        }

        if (!gfx.BeginFrame(dev)) return;
        const float sw = gfx.screenW, sh = gfx.screenH;
        const float S  = (sh / 1080.0f) * cfg.uiScale;
        const float fs = photoFilterStrength;

        // 1) Color Filter Pass (baked into saved screenshot!)
        if (photoFilterIdx == 1 && fs > 0.01f) { // VICE SUNSET
            gfx.DrawGradientRectV(0, 0, sw, sh,
                UI::RGBA(255, 108, 168, static_cast<uint8_t>(48 * fs)),
                UI::RGBA(255, 178, 68,  static_cast<uint8_t>(38 * fs)));
        } else if (photoFilterIdx == 2 && fs > 0.01f) { // LIBERTY NOIR
            gfx.DrawRect(0, 0, sw, sh, UI::RGBA(14, 18, 26, static_cast<uint8_t>(68 * fs)));
            gfx.DrawGradientRectV(0, 0, sw, sh * 0.28f, UI::RGBA(0, 0, 0, static_cast<uint8_t>(145 * fs)), UI::RGBA(0, 0, 0, 0));
            gfx.DrawGradientRectV(0, sh * 0.72f, sw, sh * 0.28f, UI::RGBA(0, 0, 0, 0), UI::RGBA(0, 0, 0, static_cast<uint8_t>(155 * fs)));
        } else if (photoFilterIdx == 3 && fs > 0.01f) { // NEON NIGHT
            gfx.DrawGradientRectH(0, 0, sw * 0.5f, sh, UI::RGBA(42, 212, 248, static_cast<uint8_t>(48 * fs)), UI::RGBA(0, 0, 0, 0));
            gfx.DrawGradientRectH(sw * 0.5f, 0, sw * 0.5f, sh, UI::RGBA(0, 0, 0, 0), UI::RGBA(196, 68, 246, static_cast<uint8_t>(52 * fs)));
        } else if (photoFilterIdx == 4 && fs > 0.01f) { // 35MM FILM
            gfx.DrawRect(0, 0, sw, sh, UI::RGBA(242, 198, 124, static_cast<uint8_t>(32 * fs)));
        } else if (photoFilterIdx == 5 && fs > 0.01f) { // GOLDEN HOUR
            gfx.DrawGradientRectV(0, 0, sw, sh,
                UI::RGBA(255, 194, 88, static_cast<uint8_t>(46 * fs)),
                UI::RGBA(120, 44, 92,  static_cast<uint8_t>(32 * fs)));
        }

        // Warmth / Exposure / Contrast / Sky Tint / Glow adjustments
        if (photoWarmth > 0.02f) {
            gfx.DrawRect(0, 0, sw, sh, UI::RGBA(255, 174, 82, static_cast<uint8_t>(42 * photoWarmth)));
        } else if (photoWarmth < -0.02f) {
            gfx.DrawRect(0, 0, sw, sh, UI::RGBA(68, 168, 255, static_cast<uint8_t>(42 * (-photoWarmth))));
        }
        if (photoExposure > 0.02f) {
            gfx.DrawRect(0, 0, sw, sh, UI::RGBA(255, 255, 255, static_cast<uint8_t>(95 * photoExposure)));
        } else if (photoExposure < -0.02f) {
            gfx.DrawRect(0, 0, sw, sh, UI::RGBA(0, 0, 0, static_cast<uint8_t>(145 * (-photoExposure))));
        }
        if (photoContrastWash > 0.02f) {
            gfx.DrawRect(0, 0, sw, sh, UI::RGBA(10, 12, 18, static_cast<uint8_t>(64 * photoContrastWash)));
        }
        if (photoSkyTint > 0.02f) {
            gfx.DrawGradientRectV(0, 0, sw, sh * 0.45f,
                UI::RGBA(244, 108, 178, static_cast<uint8_t>(75 * photoSkyTint)), UI::RGBA(244, 108, 178, 0));
        }
        if (photoGlow > 0.02f) {
            gfx.DrawGradientRectV(0, sh * 0.15f, sw, sh * 0.70f,
                UI::RGBA(255, 232, 210, static_cast<uint8_t>(26 * photoGlow)),
                UI::RGBA(255, 210, 185, static_cast<uint8_t>(18 * photoGlow)));
        }
        if (photoVignette > 0.02f) {
            uint8_t va = static_cast<uint8_t>(175 * photoVignette);
            gfx.DrawGradientRectV(0, 0, sw, sh * 0.24f, UI::RGBA(0, 0, 0, va), UI::RGBA(0, 0, 0, 0));
            gfx.DrawGradientRectV(0, sh * 0.76f, sw, sh * 0.24f, UI::RGBA(0, 0, 0, 0), UI::RGBA(0, 0, 0, va));
            gfx.DrawGradientRectH(0, 0, sw * 0.16f, sh, UI::RGBA(0, 0, 0, static_cast<uint8_t>(va * 0.8f)), UI::RGBA(0, 0, 0, 0));
            gfx.DrawGradientRectH(sw * 0.84f, 0, sw * 0.16f, sh, UI::RGBA(0, 0, 0, 0), UI::RGBA(0, 0, 0, static_cast<uint8_t>(va * 0.8f)));
        }

        // Aspect Ratio bars (baked into saved screenshot!)
        if (photoAspectIdx == 1) { // 2.39:1 Cinema Letterbox
            float barH = sh * 0.12f;
            gfx.DrawRect(0, 0, sw, barH, UI::RGBA(0, 0, 0, 255));
            gfx.DrawRect(0, sh - barH, sw, barH, UI::RGBA(0, 0, 0, 255));
        } else if (photoAspectIdx == 2) { // 4:3 Classic
            float keepW = sh * (4.0f / 3.0f);
            float barW  = std::max(0.0f, (sw - keepW) * 0.5f);
            if (barW > 1.0f) {
                gfx.DrawRect(0, 0, barW, sh, UI::RGBA(0, 0, 0, 255));
                gfx.DrawRect(sw - barW, 0, barW, sh, UI::RGBA(0, 0, 0, 255));
            }
        } else if (photoAspectIdx == 3) { // 1:1 Square
            float barW = std::max(0.0f, (sw - sh) * 0.5f);
            if (barW > 1.0f) {
                gfx.DrawRect(0, 0, barW, sh, UI::RGBA(0, 0, 0, 255));
                gfx.DrawRect(sw - barW, 0, barW, sh, UI::RGBA(0, 0, 0, 255));
            }
        }

        // Frame Border (baked into saved screenshot!)
        if (photoBorderIdx == 1) { // Thin White
            float b = 18.0f * S, t = 2.0f * S;
            D3DCOLOR wc = UI::RGBA(255, 255, 255, 235);
            gfx.DrawRect(b, b, sw - 2 * b, t, wc);
            gfx.DrawRect(b, sh - b - t, sw - 2 * b, t, wc);
            gfx.DrawRect(b, b, t, sh - 2 * b, wc);
            gfx.DrawRect(sw - b - t, b, t, sh - 2 * b, wc);
        } else if (photoBorderIdx == 2) { // Polaroid
            float sB = 28.0f * S, bB = 82.0f * S;
            D3DCOLOR pc = UI::RGBA(246, 244, 240, 255);
            gfx.DrawRect(0, 0, sw, sB, pc);
            gfx.DrawRect(0, sh - bB, sw, bB, pc);
            gfx.DrawRect(0, 0, sB, sh, pc);
            gfx.DrawRect(sw - sB, 0, sB, sh, pc);
        } else if (photoBorderIdx == 3) { // Cinema Matte
            float bH = sh * 0.085f;
            gfx.DrawRect(0, 0, sw, bH, UI::RGBA(8, 8, 12, 255));
            gfx.DrawRect(0, sh - bH, sw, bH, UI::RGBA(8, 8, 12, 255));
            gfx.DrawRect(0, bH, sw, 1.5f * S, UI::RGBA(255, 255, 255, 45));
            gfx.DrawRect(0, sh - bH - 1.5f * S, sw, 1.5f * S, UI::RGBA(255, 255, 255, 45));
        }

        // Capture BEFORE drawing the Photo Mode UI or Grid so the saved screenshot is 100% clean!
        if (photoSnapPending) {
            photoSnapPending = false;
            gfx.EndFrame();
            CapturePhotoModeScreenshot(dev);
            if (!gfx.BeginFrame(dev)) return;
        }

        // Rule-of-Thirds Composition Grid (visible in viewfinder only, never in saved screenshot)
        if (photoGrid && !photoHideUi) {
            D3DCOLOR gc = UI::RGBA(255, 255, 255, 72);
            gfx.DrawRect(sw / 3.0f, 0, 1.0f, sh, gc);
            gfx.DrawRect(sw * 2.0f / 3.0f, 0, 1.0f, sh, gc);
            gfx.DrawRect(0, sh / 3.0f, sw, 1.0f, gc);
            gfx.DrawRect(0, sh * 2.0f / 3.0f, sw, 1.0f, gc);
        }

        if (photoShutterFlash > 0.01f) {
            gfx.DrawRect(0, 0, sw, sh, UI::RGBA(255, 255, 255, static_cast<uint8_t>(185 * photoShutterFlash)));
        }

        if (!photoHideUi) {
            // =================================================================
            // GTA 6 PHOTO MODE TOP-LEFT PANEL (Exact Reference Match!)
            // =================================================================
            const float px = 26.0f * S, py = 26.0f * S;
            const float pw = 342.0f * S;
            const float ph = 408.0f * S;
            const D3DCOLOR pinkAccent = UI::RGBA(242, 104, 160, 255); // Signature GTA 6 coral-pink slider

            // Dark translucent plum-slate panel backdrop
            gfx.DrawGradientRectV(px, py, pw, ph, UI::RGBA(24, 22, 34, 226), UI::RGBA(18, 17, 26, 236));
            gfx.DrawRect(px, py, pw, 1.0f, UI::RGBA(255, 255, 255, 28));
            gfx.DrawRect(px, py + ph - 1.0f, pw, 1.0f, UI::RGBA(255, 255, 255, 20));

            // Top Tab Strip: [Q] + 4 Icon Tabs + [E]
            const float tabY = py + 14.0f * S;
            const float tabH = 26.0f * S;
            const float qx   = px + 14.0f * S;
            const float capW = 24.0f * S, capH = 18.0f * S;
            gfx.DrawRoundedRect(qx, tabY + (tabH - capH) * 0.5f, capW, capH, 4.0f * S, UI::RGBA(244, 246, 250, 245), 6);
            gfx.DrawText("Q", qx + capW * 0.5f, tabY + (tabH - 13.0f * S) * 0.5f, UI::FontStyle::Coolvetica, 12.0f * S,
                UI::RGBA(16, 18, 24, 255), UI::Align::Center, false);

            const float tabStartX = qx + capW + 8.0f * S;
            const float tabGap    = 5.0f * S;
            const float tabW      = 42.0f * S;
            for (int t = 0; t < 4; ++t) {
                float tx = tabStartX + t * (tabW + tabGap);
                bool active = (t == photoTabIdx);
                gfx.DrawRect(tx, tabY, tabW, tabH, active ? UI::RGBA(250, 252, 255, 255) : UI::RGBA(36, 36, 50, 175));
                D3DCOLOR ic = active ? UI::RGBA(18, 20, 28, 255) : UI::RGBA(236, 240, 248, 235);
                float icx = tx + tabW * 0.5f, icy = tabY + tabH * 0.5f;
                if (t == 0) { // Camera icon
                    gfx.DrawRect(icx - 8.5f * S, icy - 4.5f * S, 17.0f * S, 11.0f * S, ic);
                    gfx.DrawRect(icx - 3.5f * S, icy - 7.0f * S, 7.0f * S, 2.8f * S, ic);
                    gfx.DrawCircle(icx, icy + 1.0f * S, 3.6f * S, active ? UI::RGBA(250, 252, 255, 255) : UI::RGBA(36, 36, 50, 255), 14);
                    gfx.DrawCircle(icx, icy + 1.0f * S, 1.8f * S, ic, 12);
                } else if (t == 1) { // Sparkles / Filter icon
                    gfx.DrawLine(icx, icy - 7.0f * S, icx, icy + 7.0f * S, 2.0f * S, ic);
                    gfx.DrawLine(icx - 7.0f * S, icy, icx + 7.0f * S, icy, 2.0f * S, ic);
                    gfx.DrawCircle(icx + 5.5f * S, icy - 5.0f * S, 1.8f * S, ic, 10);
                } else if (t == 2) { // Lighting / Bulb icon
                    gfx.DrawCircle(icx, icy - 1.5f * S, 5.2f * S, ic, 14);
                    gfx.DrawRect(icx - 2.6f * S, icy + 4.0f * S, 5.2f * S, 3.0f * S, ic);
                } else { // Frame / Color rings icon
                    gfx.DrawCircle(icx, icy - 2.8f * S, 3.6f * S, ic, 12);
                    gfx.DrawCircle(icx - 3.2f * S, icy + 2.6f * S, 3.6f * S, ic, 12);
                    gfx.DrawCircle(icx + 3.2f * S, icy + 2.6f * S, 3.6f * S, ic, 12);
                }
            }
            float ex = tabStartX + 4 * (tabW + tabGap) + 3.0f * S;
            gfx.DrawRoundedRect(ex, tabY + (tabH - capH) * 0.5f, capW, capH, 4.0f * S, UI::RGBA(244, 246, 250, 245), 6);
            gfx.DrawText("E", ex + capW * 0.5f, tabY + (tabH - 13.0f * S) * 0.5f, UI::FontStyle::Coolvetica, 12.0f * S,
                UI::RGBA(16, 18, 24, 255), UI::Align::Center, false);

            // Section Title
            static const char* kTabTitles[4]  = { "CAMERA", "FILTERS", "LIGHTING", "FRAME" };
            static const char* kFilterNames[6] = { "NATIVE", "VICE SUNSET", "LIBERTY NOIR", "NEON NIGHT", "35MM FILM", "GOLDEN HOUR" };
            static const char* kAspectNames[4] = { "16:9", "2.39:1", "4:3", "1:1" };
            static const char* kBorderNames[4] = { "NONE", "WHITE", "POLAROID", "CINEMA" };

            gfx.DrawText(kTabTitles[photoTabIdx], px + 16.0f * S, py + 58.0f * S, UI::FontStyle::BebasCaps, 28.0f * S,
                UI::RGBA(250, 252, 255, 255), UI::Align::Left, false);

            // Row descriptors for active tab
            struct PhotoRowSpec {
                const char* label;
                const char* desc;
                int         kind;      // 0=slider(0..1), 1=toggle, 2=enum
                float       sliderVal; // 0..1 normalized
                bool        toggleVal;
                std::string valueText;
            };
            PhotoRowSpec rows[4]{};
            char numBuf[32]{};
            if (photoTabIdx == 0) {
                std::snprintf(numBuf, sizeof(numBuf), "%d%%", static_cast<int>(photoCamSpeed * 100.0f + 0.5f));
                rows[0] = { "Speed", "The movement speed of the camera.", 0, (photoCamSpeed - 0.1f) / 1.9f, false, numBuf };
                rows[1] = { "Grid", "Display a Rule-of-Thirds composition guide (hidden in saved photos).", 1, 0.0f, photoGrid, "" };
                std::snprintf(numBuf, sizeof(numBuf), "%+.0f deg", photoCamRoll);
                rows[2] = { "Roll", "Tilt the camera horizon left or right for dynamic Dutch angles.", 0, (photoCamRoll + 45.0f) / 90.0f, false, numBuf };
                rows[3] = { "Aspect Ratio", "Choose between Full 16:9, 2.39:1 Cinema, 4:3 Classic, or 1:1 Square.", 2, 0.0f, false, kAspectNames[photoAspectIdx] };
            } else if (photoTabIdx == 1) {
                rows[0] = { "Color Preset", "Cycle between stylized Leonida & Liberty City color grades.", 2, 0.0f, false, kFilterNames[photoFilterIdx] };
                std::snprintf(numBuf, sizeof(numBuf), "%d%%", static_cast<int>(photoFilterStrength * 100.0f + 0.5f));
                rows[1] = { "Intensity", "Blend strength of the selected color preset.", 0, photoFilterStrength, false, numBuf };
                std::snprintf(numBuf, sizeof(numBuf), "%+d%%", static_cast<int>(photoWarmth * 100.0f));
                rows[2] = { "Temperature", "Shift color balance cooler (cyan) or warmer (golden amber).", 0, (photoWarmth + 1.0f) * 0.5f, false, numBuf };
                std::snprintf(numBuf, sizeof(numBuf), "%d%%", static_cast<int>(photoContrastWash * 100.0f + 0.5f));
                rows[3] = { "Mood Depth", "Add a deep dark atmospheric wash for high-contrast night shots.", 0, photoContrastWash, false, numBuf };
            } else if (photoTabIdx == 2) {
                std::snprintf(numBuf, sizeof(numBuf), "%+d%%", static_cast<int>(photoExposure * 200.0f));
                rows[0] = { "Exposure", "Lift brightness or dim the scene for dramatic silhouettes.", 0, photoExposure + 0.5f, false, numBuf };
                std::snprintf(numBuf, sizeof(numBuf), "%d%%", static_cast<int>(photoVignette * 100.0f + 0.5f));
                rows[1] = { "Vignette", "Control radial edge darkening around the frame.", 0, photoVignette, false, numBuf };
                std::snprintf(numBuf, sizeof(numBuf), "%d%%", static_cast<int>(photoSkyTint * 100.0f + 0.5f));
                rows[2] = { "Vice Sky Tint", "Add a soft Leonida sunset magenta gradient across the upper sky.", 0, photoSkyTint, false, numBuf };
                std::snprintf(numBuf, sizeof(numBuf), "%d%%", static_cast<int>(photoGlow * 100.0f + 0.5f));
                rows[3] = { "Warm Bloom", "Soft atmospheric highlight haze across the shot.", 0, photoGlow, false, numBuf };
            } else {
                rows[0] = { "Aspect Ratio", "Switch framing between 16:9, 2.39:1 Cinema, 4:3, and 1:1.", 2, 0.0f, false, kAspectNames[photoAspectIdx] };
                rows[1] = { "Frame Border", "Add a thin gallery border, Polaroid frame, or cinema matte.", 2, 0.0f, false, kBorderNames[photoBorderIdx] };
                rows[2] = { "Rule of Thirds", "Toggle viewfinder alignment grid lines.", 1, 0.0f, photoGrid, "" };
                rows[3] = { "Hide Interface", "Hide all Photo Mode menus for a clean preview (press H anytime).", 1, 0.0f, photoHideUi, "" };
            }

            float ry = py + 100.0f * S;
            const float rowX = px + 14.0f * S;
            const float rowW = pw - 28.0f * S;
            for (int r = 0; r < 4; ++r) {
                bool sel = (r == photoRowIdx);
                float rh = (sel && rows[r].kind == 0) ? 74.0f * S : 48.0f * S;

                if (sel) {
                    // Iconic GTA 6 bright white-to-silver highlight card
                    gfx.DrawGradientRectH(rowX, ry, rowW, rh, UI::RGBA(252, 253, 255, 248), UI::RGBA(198, 204, 214, 232));
                } else {
                    gfx.DrawRect(rowX, ry + rh - 1.0f, rowW, 1.0f, UI::RGBA(255, 255, 255, 26));
                }

                D3DCOLOR lblCol = sel ? UI::RGBA(18, 20, 26, 255) : UI::RGBA(234, 238, 246, 245);
                D3DCOLOR valCol = sel ? UI::RGBA(24, 26, 34, 245) : UI::RGBA(210, 216, 228, 230);
                float textY = ry + (sel && rows[r].kind == 0 ? 14.0f * S : 14.0f * S);

                gfx.DrawText(rows[r].label, rowX + 12.0f * S, textY, UI::FontStyle::Coolvetica, 17.0f * S,
                    lblCol, UI::Align::Left, false);

                if (rows[r].kind == 0) {
                    gfx.DrawText(rows[r].valueText.c_str(), rowX + rowW - 12.0f * S, textY, UI::FontStyle::Coolvetica, 17.0f * S,
                        valCol, UI::Align::Right, false);
                    if (sel) {
                        // Hot-pink GTA 6 slider bar + crisp vertical tick thumb!
                        float sx = rowX + 12.0f * S, sy = ry + 48.0f * S;
                        float sW = rowW - 24.0f * S, sH = 8.0f * S;
                        gfx.DrawRect(sx, sy, sW, sH, UI::RGBA(52, 56, 68, 220));
                        float fillW = std::max(0.0f, std::min(1.0f, rows[r].sliderVal)) * sW;
                        if (fillW > 1.0f) gfx.DrawRect(sx, sy, fillW, sH, pinkAccent);
                        float tx = sx + fillW;
                        gfx.DrawRect(tx - 2.0f * S, sy - 3.5f * S, 4.0f * S, sH + 7.0f * S, UI::RGBA(255, 255, 255, 255));
                        gfx.DrawRect(tx - 1.0f * S, sy - 2.5f * S, 2.0f * S, sH + 5.0f * S, pinkAccent);
                    }
                } else if (rows[r].kind == 1) {
                    // Sleek pill toggle switch
                    float tw = 40.0f * S, th = 20.0f * S;
                    float tx = rowX + rowW - 12.0f * S - tw;
                    float ty = ry + (rh - th) * 0.5f;
                    D3DCOLOR trackCol = rows[r].toggleVal
                        ? pinkAccent
                        : (sel ? UI::RGBA(90, 96, 110, 210) : UI::RGBA(72, 74, 90, 185));
                    gfx.DrawRoundedRect(tx, ty, tw, th, th * 0.5f, trackCol, 8);
                    float knobX = rows[r].toggleVal ? (tx + tw - th * 0.5f) : (tx + th * 0.5f);
                    gfx.DrawCircle(knobX, ty + th * 0.5f, th * 0.38f, UI::RGBA(252, 254, 255, 255), 14);
                } else {
                    // Enum value with subtle badge
                    std::string vStr = sel ? ("< " + rows[r].valueText + " >") : rows[r].valueText;
                    gfx.DrawText(vStr.c_str(), rowX + rowW - 12.0f * S, textY, UI::FontStyle::BebasCaps, 18.0f * S,
                        sel ? UI::RGBA(20, 22, 30, 255) : UI::RGBA(244, 246, 252, 245), UI::Align::Right, false);
                }
                ry += rh;
            }

            // Bottom Description inside panel
            gfx.DrawText(rows[photoRowIdx].desc, px + 16.0f * S, py + ph - 44.0f * S, UI::FontStyle::Coolvetica, 13.5f * S,
                UI::RGBA(218, 222, 236, 232), UI::Align::Left, false);

            // Saved Photo toast banner (top-center)
            if (photoSavedToastTimer > 0.01f) {
                float ta = std::min(1.0f, photoSavedToastTimer * 1.5f);
                DrawGta6OutlinedText("PHOTO SAVED TO SCREENSHOTS", sw * 0.5f, 34.0f * S, UI::FontStyle::BebasCaps, 22.0f * S,
                    UI::RGBA(110, 242, 168, 255), UI::Align::Center, ta);
            }

            // =================================================================
            // BOTTOM-RIGHT STACKED CONTROL LEGEND (Exact Reference Match!)
            // =================================================================
            struct LegendItem { const char* label; const char* key1; const char* key2; };
            static const LegendItem kLegend[] = {
                { "ZOOM",            "SCROLL", nullptr },
                { "MOVE",            "WASD",   "C/Z"   },
                { "ANGLE",           "MOUSE",  nullptr },
                { "MENU",            "ARROWS", nullptr },
                { "HIDE UI",         "H",      nullptr },
                { "RESET CAMERA",    "R",      nullptr },
                { "RESTORE DEFAULT", "X",      nullptr },
                { "SAVE PHOTO",      "SPACE",  nullptr },
                { "BACK",            "ESC",    nullptr }
            };
            constexpr int kNumLeg = static_cast<int>(sizeof(kLegend) / sizeof(kLegend[0]));
            const float legRight = sw - 30.0f * S;
            const float legStep  = 31.0f * S;
            float ly = sh - 34.0f * S - (kNumLeg - 1) * legStep;

            for (int i = 0; i < kNumLeg; ++i) {
                float curRight = legRight;
                auto drawKeyBadge = [&](const char* k) {
                    size_t len = std::strlen(k);
                    float bh = 22.0f * S;
                    float bw = (len == 1) ? bh : (std::max(38.0f * S, static_cast<float>(len) * 10.5f * S + 14.0f * S));
                    float bx = curRight - bw;
                    float by = ly - bh * 0.5f;
                    if (len == 1) {
                        gfx.DrawCircle(bx + bw * 0.5f, ly, bh * 0.5f, UI::RGBA(248, 250, 255, 245), 18);
                    } else {
                        gfx.DrawRoundedRect(bx, by, bw, bh, 5.0f * S, UI::RGBA(248, 250, 255, 245), 6);
                    }
                    gfx.DrawText(k, bx + bw * 0.5f, ly - 7.0f * S, UI::FontStyle::BebasCaps, 14.5f * S,
                        UI::RGBA(14, 16, 22, 255), UI::Align::Center, false);
                    curRight = bx - 6.0f * S;
                };
                if (kLegend[i].key2) drawKeyBadge(kLegend[i].key2);
                drawKeyBadge(kLegend[i].key1);
                DrawGta6OutlinedText(kLegend[i].label, curRight - 6.0f * S, ly - 10.0f * S, UI::FontStyle::BebasCaps, 19.5f * S,
                    UI::RGBA(250, 252, 255, 255), UI::Align::Right, 0.96f);
                ly += legStep;
            }
        }
        gfx.EndFrame();
    }

    void SetMapPausedSEH(bool pause) {
        __try {
            // Use SET_TIME_SCALE(0.0f) instead of PAUSE_GAME on the render thread so GTA IV's
            // CStreaming world loader NEVER stalls or deadlocks while the 3D Map / Photo Mode is open!
            if (natives.setTimeScale) {
                natives.InvokeVoid(natives.setTimeScale, pause ? 0.0f : 1.0f);
            }
        } __except (EXCEPTION_EXECUTE_HANDLER) {}
    }

    void RenderFrame(IDirect3DDevice9* dev) {
        if (!timerInit) return;
        ++renderTick;

        LARGE_INTEGER now{};
        QueryPerformanceCounter(&now);
        float dt = static_cast<float>(static_cast<int32_t>(now.QuadPart - lastTick.QuadPart)) / static_cast<float>(perfFreq.QuadPart);
        lastTick = now;
        if (dt < 0.0f) dt = 0.0f;
        if (dt > 0.1f) dt = 0.1f;
        elapsedSec += dt;

        UpdateHotkeys();
        if (!cfg.enabled) {
            if (photoModeOpen) { photoModeOpen = false; photoModeAtomic.store(false, std::memory_order_relaxed); SetMapPausedSEH(false); mapSlowMoActive = false; }
            if (mapSlowMoActive) { SetMapPausedSEH(false); mapSlowMoActive = false; }
            if (wheelSlowMoActive || focusSlowMoApplied) { SetTimeScaleSEH(1.0f); wheelSlowMoActive = false; focusSlowMoApplied = false; }
            focusActive = false;
            worldMap.Close();
            mapActiveAtomic.store(false, std::memory_order_relaxed);
            wheelActiveAtomic.store(false, std::memory_order_relaxed);
            return;
        }

        PollGameStateSEH(dt);
        // Smooth Day/Night minimap factor (runs every frame so transitions are silky-smooth!)
        float targetDay = cfg.enableRadarDayNight ? ComputeDayFactor() : 1.0f;
        radarDayFactor  = Lerp(radarDayFactor, targetDay, 1.0f - std::exp(-3.0f * dt));
        UpdateRadarExpand(dt);

        bool showDeathOverlay = cfg.showWastedBusted && !pauseMenuOpen &&
                                (deathOverlayAlpha > 0.01f || deathTextAlpha > 0.01f);
        if (!state.visible) {
            if (mapSlowMoActive) { SetMapPausedSEH(false); mapSlowMoActive = false; }
            if (wheelSlowMoActive || focusSlowMoApplied) { SetTimeScaleSEH(1.0f); wheelSlowMoActive = false; focusSlowMoApplied = false; }
            focusActive = false;
            wheelOpen = false;
            worldMap.Close();
            mapActiveAtomic.store(false, std::memory_order_relaxed);
            wheelActiveAtomic.store(false, std::memory_order_relaxed);

            // Keep Custom Tooltips, Subtitles, Mission Titles, & Loading Indicator alive during cutscenes / fade-outs!
            float fi = 1.0f - std::exp(-14.0f * dt);
            float fo = 1.0f - std::exp(-7.0f * dt);
            bool wantTip = cfg.showCustomTooltips && !pauseMenuOpen && !showDeathOverlay && !parsedTooltipTokens.empty() &&
                           (renderTick >= lastTooltipTick) && ((renderTick - lastTooltipTick) <= 4);
            bool wantSub = cfg.showCustomSubtitles && !pauseMenuOpen && !showDeathOverlay && !parsedSubtitleTokens.empty() &&
                           (renderTick >= lastSubtitleTick) && ((renderTick - lastSubtitleTick) <= 4);
            bool wantMis = cfg.showCustomMission && !pauseMenuOpen && !showDeathOverlay && !liveMissionTitle.empty() &&
                           (renderTick >= lastMissionTick) && ((renderTick - lastMissionTick) <= 8);
            bool wantLoad = !pauseMenuOpen && !showDeathOverlay && !liveLoadingText.empty() &&
                            (renderTick >= lastLoadingTick) && ((renderTick - lastLoadingTick) <= 8);
            if (wantMis) missionTitleTime += dt;
            tooltipAlpha      = Lerp(tooltipAlpha,      wantTip  ? 1.0f : 0.0f, wantTip  ? fi : fo);
            subtitleAlpha     = Lerp(subtitleAlpha,     wantSub  ? 1.0f : 0.0f, wantSub  ? fi : fo);
            missionTitleAlpha = Lerp(missionTitleAlpha, wantMis  ? 1.0f : 0.0f, wantMis  ? (1.0f - std::exp(-7.5f * dt)) : (1.0f - std::exp(-5.0f * dt)));
            loadingAlpha      = Lerp(loadingAlpha,      wantLoad ? 1.0f : 0.0f, wantLoad ? fi : fo);

            if ((showDeathOverlay || tooltipAlpha > 0.01f || subtitleAlpha > 0.01f || missionTitleAlpha > 0.01f || loadingAlpha > 0.01f) && gfx.BeginFrame(dev)) {
                const float S = (gfx.screenH / 1080.0f) * cfg.uiScale;
                statusBarsBottomY = 26.0f * S;
                if (showDeathOverlay) {
                    DrawWastedBustedOverlay(S);
                } else {
                    if (tooltipAlpha > 0.01f)      DrawCustomTooltip(S);
                    if (missionTitleAlpha > 0.01f) DrawMissionTitle(S);
                    if (subtitleAlpha > 0.01f)     DrawCustomSubtitles(S);
                    if (loadingAlpha > 0.01f)      DrawLoadingIndicator(S);
                }
                gfx.EndFrame();
            }
            return;
        }

        UpdateWeaponWheelInput(dt);
        UpdateDynamicTimers(dt);

        // Auto-switch Minimap to 3D for 9 seconds when entering a car (unless 3D mode is already manually ON!)
        if (cfg.enable3DMinimap && cfg.auto3DMinimapCar && state.visible) {
            if (state.inVehicle && !prevInVehFor3D && !minimap3DEnabled) {
                carEntry3DTimer = 9.0f;
                mapRefreshRequested.store(true, std::memory_order_relaxed);
            } else if (!state.inVehicle && carEntry3DTimer > 0.0f) {
                carEntry3DTimer = 0.0f;
            }
            prevInVehFor3D = state.inVehicle;
        } else {
            carEntry3DTimer = 0.0f;
            prevInVehFor3D = state.inVehicle;
        }
        if (carEntry3DTimer > 0.0f) {
            carEntry3DTimer = std::max(0.0f, carEntry3DTimer - dt);
        }

        // Detect crossing between the 4 main Liberty City islands -> trigger bespoke top-center logo!
        if (cfg.showIslandLogos && state.valid && state.visible) {
            int nid = DetectLibertyIsland(state.pos.x, state.pos.y, currentIslandId);
            if (currentIslandId < 0) {
                if (nid >= 0) currentIslandId = nid; // silent initial island capture
            } else if (nid >= 0 && nid != currentIslandId) {
                currentIslandId   = nid;
                islandBannerId    = nid;
                islandBannerTimer = 4.6f;
            }
        }
        if (islandBannerTimer > 0.0f) {
            islandBannerTimer = std::max(0.0f, islandBannerTimer - dt);
        }

        // Live 3D Minimap Toggle (N key — respects Day/Night Light & Dark mode!)
        if (cfg.enable3DMinimap && !pauseMenuOpen && !wheelOpen && !worldMap.isOpen) {
            bool nNow = (GetAsyncKeyState(cfg.minimap3DKey) & 0x8000) != 0;
            if (nNow && !minimap3DKeyDown) {
                minimap3DEnabled = !minimap3DEnabled;
                carEntry3DTimer  = 0.0f; // manual toggle always overrides temporary 9s timer
                if (minimap3DEnabled) mapRefreshRequested.store(true, std::memory_order_relaxed);
                ShowToast(minimap3DEnabled ? "3D MINIMAP: ON" : "3D MINIMAP: OFF",
                          UI::RGBA(228, 178, 66, 255), 2.0f);
            }
            minimap3DKeyDown = nNow;

            // T key zooms out the 3D Minimap for 5.5s just like GTA IV's 2D minimap!
            bool tNow = (GetAsyncKeyState('T') & 0x8000) != 0;
            if (Is3DMinimapActive() && tNow && !miniZoomKeyDown) {
                miniZoomOutTimer = (miniZoomOutTimer > 0.2f) ? 0.0f : 5.5f;
            }
            miniZoomKeyDown = tNow;
        } else {
            minimap3DKeyDown = false;
            miniZoomKeyDown  = false;
        }
        if (miniZoomOutTimer > 0.0f) miniZoomOutTimer = std::max(0.0f, miniZoomOutTimer - dt);
        float zTarget = (Is3DMinimapActive() && miniZoomOutTimer > 0.0f) ? 1.0f : 0.0f;
        miniZoomOutEase = Lerp(miniZoomOutEase, zTarget, 1.0f - std::exp(-9.0f * dt));

        // Phase 2: Cinematic Photo Mode toggle (F6 key — avoids GTA IV's P Definition blur toggle!)
        if (cfg.enablePhotoMode && !pauseMenuOpen && !wheelOpen && !worldMap.isOpen) {
            HWND fg = GetForegroundWindow();
            DWORD fgPid = 0;
            if (fg) GetWindowThreadProcessId(fg, &fgPid);
            bool focused = (fgPid == GetCurrentProcessId());
            bool pNow = focused && ((GetAsyncKeyState(VK_F6) & 0x8000) != 0);
            if (pNow && !photoKeyPrevDown) {
                photoModeOpen = !photoModeOpen;
                if (photoModeOpen) {
                    photoCamInitPos   = state.camValid ? state.camPos : GTA4::Vec3{ state.pos.x, state.pos.y - 3.5f, state.pos.z + 1.4f };
                    photoCamInitPitch = state.camValid ? state.camPitchDeg : -5.0f;
                    photoCamInitYaw   = state.camValid ? state.camYawDeg   : state.headingDeg;
                    photoCamInitFov   = (state.camValid && state.camFovDeg > 15.0f && state.camFovDeg < 110.0f) ? state.camFovDeg : 48.0f;
                    ResetPhotoCamera();
                    photoMouseDX.exchange(0, std::memory_order_relaxed);
                    photoMouseDY.exchange(0, std::memory_order_relaxed);
                    photoMouseDZ.exchange(0, std::memory_order_relaxed);
                    photoHideUi = false;
                    photoShutterFlash = 0.0f;
                }
                photoModeAtomic.store(photoModeOpen, std::memory_order_relaxed);
                SetMapPausedSEH(photoModeOpen);
                mapSlowMoActive = photoModeOpen;
            }
            photoKeyPrevDown = pNow;
        } else {
            photoKeyPrevDown = false;
        }

        if (photoModeOpen) {
            RenderPhotoModeOverlay(dev, dt);
            return;
        }

        // GTA 6 Interactive 3D World Map toggle (M key)
        if (cfg.enable3DMap && !pauseMenuOpen && !wheelOpen) {
            bool mNow = (GetAsyncKeyState(cfg.mapKey) & 0x8000) != 0;
            if (mNow && !mapKeyDown) {
                if (!worldMap.isOpen) {
                    worldMap.Open(state.pos.x, state.pos.y, gfx.screenW > 1.0f ? gfx.screenW : 1920.0f, gfx.screenH > 1.0f ? gfx.screenH : 1080.0f, cfg.startMapIn2D);
                    mapActiveAtomic.store(true, std::memory_order_relaxed);
                    mapMouseDX.exchange(0, std::memory_order_relaxed);
                    mapMouseDY.exchange(0, std::memory_order_relaxed);
                    mapMouseDZ.exchange(0, std::memory_order_relaxed);
                    mapRefreshRequested.store(true, std::memory_order_relaxed);
                    SetMapPausedSEH(true);
                    mapSlowMoActive = true;
                } else {
                    worldMap.Close();
                    mapActiveAtomic.store(false, std::memory_order_relaxed);
                    nikoScreenAtomic.store(false, std::memory_order_relaxed);
                    if (mapSlowMoActive) { SetMapPausedSEH(false); mapSlowMoActive = false; }
                }
            }
            mapKeyDown = mNow;
        } else {
            mapKeyDown = false;
            if (worldMap.isOpen) {
                worldMap.Close();
                mapActiveAtomic.store(false, std::memory_order_relaxed);
                nikoScreenAtomic.store(false, std::memory_order_relaxed);
                if (mapSlowMoActive) { SetMapPausedSEH(false); mapSlowMoActive = false; }
            }
        }

        if (worldMap.isOpen) {
            // Briefly unfreeze time at 0.05x for ~340ms right after placing a waypoint so GTA IV's CGps::Update computes the real road route!
            if (mapGpsCalcUntilMs > 0) {
                if (GetTickCount64() < mapGpsCalcUntilMs) {
                    SetTimeScaleSEH(0.05f);
                } else {
                    mapGpsCalcUntilMs = 0;
                    if (mapSlowMoActive) SetMapPausedSEH(true);
                }
            }
            SnapshotWorldMapForRender();
            float mdx = static_cast<float>(mapMouseDX.exchange(0, std::memory_order_relaxed));
            float mdy = static_cast<float>(mapMouseDY.exchange(0, std::memory_order_relaxed));
            float mdz = static_cast<float>(mapMouseDZ.exchange(0, std::memory_order_relaxed));
            float sw = gfx.screenW > 1.0f ? gfx.screenW : 1920.0f;
            float sh = gfx.screenH > 1.0f ? gfx.screenH : 1080.0f;
            if (!worldMap.UpdateInput(dt, sw, sh, cfg.uiScale, mdx, mdy, mdz, state.pos.x, state.pos.y, renderMapMarkers)) {
                mapActiveAtomic.store(false, std::memory_order_relaxed);
                nikoScreenAtomic.store(false, std::memory_order_relaxed);
                mapGpsCalcUntilMs = 0;
                escSwallowUntilMs.store(GetTickCount64() + 350, std::memory_order_relaxed);
                if (mapSlowMoActive) { SetMapPausedSEH(false); mapSlowMoActive = false; }
            } else if (gfx.BeginFrame(dev)) {
                nikoScreenAtomic.store(false, std::memory_order_relaxed);
                char clkBuf[32]{};
                if (cfg.clock24Hour) {
                    std::snprintf(clkBuf, sizeof(clkBuf), "%02d:%02d", state.clockHour, state.clockMin);
                } else {
                    int h12 = state.clockHour % 12;
                    if (h12 == 0) h12 = 12;
                    std::snprintf(clkBuf, sizeof(clkBuf), "%d:%02d %s", h12, state.clockMin, state.clockHour >= 12 ? "PM" : "AM");
                }
                BuildMapPoliceList();
                worldMap.Render(gfx, cfg, dt, mdz,
                                state.pos.x, state.pos.y, state.charHeadingDeg,
                                renderMapHasWp, renderMapWpX, renderMapWpY,
                                renderMapGps, renderMapMarkers,
                                state.wantedLevel, !cfg.hardcoreNoCopBlips,
                                wantedZoneCenterX, wantedZoneCenterY, GetWantedSearchRadius(),
                                renderMapCops, elapsedSec,
                                clkBuf, state.zoneName, GetMinimapAccentColor(),
                                state.cash, state.healthNorm, state.armorNorm, state.staminaNorm, focusNorm,
                                radarDayFactor > 0.5f);
                gfx.EndFrame();
                return;
            }
        }

        float smooth = 1.0f - std::exp(-12.0f * dt);
        animHealth  = Lerp(animHealth,  state.healthNorm,  smooth);
        animArmor   = Lerp(animArmor,   state.armorNorm,   smooth);
        animStamina = Lerp(animStamina, state.staminaNorm, smooth);
        animFocus   = Lerp(animFocus,   focusNorm,         smooth);
        animFuel    = Lerp(animFuel,    currentFuelNorm,   smooth);
        wheelAlpha  = Lerp(wheelAlpha,  wheelOpen ? 1.0f : 0.0f, 1.0f - std::exp(-16.0f * dt));

        if (!gfx.BeginFrame(dev)) return;

        const float S = (gfx.screenH / 1080.0f) * cfg.uiScale;

        // Full-Screen GTA 6 Directional Red/Blue Siren Light-Source Glow around screen perimeter!
        if (state.wantedLevel > 0 && policeUnitCount > 0 && !wheelOpen) DrawPoliceEdgeLightGlow(S);

        // World-space & combat feedback layers underneath HUD chrome
        if (cfg.enableFocus && focusVignetteAlpha > 0.01f && !wheelOpen) DrawFocusVignetteAndScanner(S);
        if (cfg.show3DTurnSigns && !wheelOpen) Draw3DTurnSign(S);
        if (cfg.showDamageArcs  && !wheelOpen) DrawDamageArcs(S);
        if (cfg.showCustomReticle && !wheelOpen) DrawCustomReticle(S, dt);
        if (cfg.showKillMarker && (killFlashTimer > 0.001f || armorBreakTimer > 0.001f) && !wheelOpen) DrawKillMarker(S);

        if (wheelAlpha > 0.01f) DrawWeaponWheelBackdrop(S);
        else gfx.ReleaseBlurTargets(); // Free D3DPOOL_DEFAULT blur RTs immediately when wheel closes!
        if (healGlowTimer > 0.01f) DrawHealEdgeGlow(S);
        statusBarsBottomY = 26.0f * S;
        if (cfg.showStatusBars) DrawDynamicStatusBars(S);
        if (cfg.showCustomTooltips && tooltipAlpha > 0.01f) DrawCustomTooltip(S);
        if (cfg.showCompass && !wheelOpen && radioSwitchAlpha < 0.05f) DrawCompass(S);
        if (cfg.showIslandLogos && islandBannerTimer > 0.01f && !wheelOpen) DrawIslandBanner(S);
        if (cfg.showCustomRadioHud && radioSwitchAlpha > 0.01f) DrawRadioSwitcher(S);
        if (cfg.showLcpdDispatch && dispatchAlpha > 0.01f) DrawLcpdDispatch(S);
        if (cfg.showWantedStars || cfg.showWeaponTopRight) DrawTopRightCluster(S);
        if (cfg.showRadarOverlay && !wheelOpen) DrawAlignedRadarAndCards(S);
        if (!wheelOpen) DrawRefuelAndSwapPrompts(S);
        if (!wheelOpen) DrawCashNotifications(S);
        if (cfg.showNpcPrompt && npcPromptAlpha > 0.01f && !wheelOpen) DrawNpcInteractionPrompt(S);
        if (cfg.showCustomMission && missionTitleAlpha > 0.01f && !wheelOpen) DrawMissionTitle(S);
        if (cfg.showCustomSubtitles && subtitleAlpha > 0.01f && !wheelOpen) DrawCustomSubtitles(S);
        if (loadingAlpha > 0.01f) DrawLoadingIndicator(S);
        if (wheelAlpha > 0.01f) DrawWeaponWheelForeground(S);
        if (showDeathOverlay) DrawWastedBustedOverlay(S);

        gfx.EndFrame();
    }

private:
    void GetExactRadarPixelRect(float S, float& rx0, float& ry0, float& rw, float& rh) {
        if (capturedViewportRadar.valid) {
            rx0 = capturedViewportRadar.x + cfg.radarOffsetX * S;
            ry0 = capturedViewportRadar.y + cfg.radarOffsetY * S;
            rw  = capturedViewportRadar.w;
            rh  = capturedViewportRadar.h;
            return;
        }
        float hx = 0.018f, hy = 0.768f, hw = 0.258f, hh = 0.206f;
        if (pHudRadarPosSize) {
            __try {
                float tx = pHudRadarPosSize[0], ty = pHudRadarPosSize[1];
                float tw = pHudRadarPosSize[2], th = pHudRadarPosSize[3];
                if (tx >= 0.0f && tx < 0.5f && ty > 0.4f && ty < 1.0f && tw > 0.05f && th > 0.05f) {
                    hx = tx; hy = ty; hw = tw; hh = th;
                }
            } __except (EXCEPTION_EXECUTE_HANDLER) {}
        }
        float aspect = gfx.screenW / std::max(1.0f, gfx.screenH);
        float wideScale = (4.0f / 3.0f) / aspect;
        rw  = hw * wideScale * 0.9045f * gfx.screenW;
        rh  = hh * 0.7440f * gfx.screenH;
        rx0 = (hx - 0.0027f) * gfx.screenW + cfg.radarOffsetX * S;
        ry0 = (hy + hh * 0.1995f) * gfx.screenH + cfg.radarOffsetY * S;
    }

    // =========================================================================
    // A. CREATIVE BORDERLESS 3D IN-WORLD STREET TURN SIGNS (AR Holographic Beacon)
    //    Zero borders! Holographic ground light beam + cascading directional chevrons
    //    + animated radar ripple + Forza braking speed tint + ALL CAPS Bebas Neue!
    // =========================================================================
    void Draw3DTurnSign(float S) {
        if (!state.inVehicle || !state.gps.active || !state.gps.hasTurnPos) return;
        if (state.gps.turnType == UI::TurnType::Straight) return;
        float dist = state.gps.distToTurnM;
        if (dist < 7.0f || dist > 135.0f) return;

        float sx = 0.0f, sy = 0.0f, depth = 0.0f;
        if (!ProjectWorldToScreen(state.gps.turnWorldPos, sx, sy, depth)) return;

        float margin = 48.0f * S;
        if (sx < margin || sx > gfx.screenW - margin || sy < margin || sy > gfx.screenH - margin) return;

        float fadeFar  = Clamp01((135.0f - dist) / 34.0f);
        float fadeNear = Clamp01((dist - 7.0f) / 8.0f);
        float alpha    = fadeFar * fadeNear * 0.92f;
        if (alpha <= 0.02f) return;

        // Subtle GTA 4 / GTA 6 minimalist scale & speed cue (no sci-fi beams, no pulsing rings!)
        float pScale = std::max(0.76f, std::min(1.12f, 44.0f / std::max(14.0f, depth)));
        float discR  = 17.5f * S * pScale;

        float safeSpd = (state.gps.turnAngleDeg >= 108.0f) ? 11.5f
                      : (state.gps.turnAngleDeg >= 68.0f ? 16.5f : 23.0f);
        bool brakeNow = (state.gps.turnType != UI::TurnType::Arrived && dist < 85.0f && state.speedMs > safeSpd + 8.5f);

        D3DCOLOR arrowCol = brakeNow
            ? UI::RGBA(248, 92, 108, static_cast<uint8_t>(252 * alpha))
            : UI::RGBA(248, 250, 255, static_cast<uint8_t>(248 * alpha));
        D3DCOLOR ringCol  = brakeNow
            ? UI::RGBA(248, 92, 108, static_cast<uint8_t>(185 * alpha))
            : UI::RGBA(255, 255, 255, static_cast<uint8_t>(52 * alpha));

        // 1) Compact matte charcoal circular badge + subtle hairline ring
        gfx.DrawCircle(sx, sy, discR + 1.0f * S, UI::RGBA(8, 10, 14, static_cast<uint8_t>(160 * alpha)), 28);
        gfx.DrawCircle(sx, sy, discR, UI::RGBA(16, 19, 24, static_cast<uint8_t>(208 * alpha)), 28);
        gfx.DrawRingArc(sx, sy, discR - 1.3f * S, discR, 0.0f, 360.0f, ringCol, 28);
        gfx.DrawTurnArrow(sx, sy, discR * 1.16f, state.gps.turnType, arrowCol);

        // 2) Minimalist outlined Bebas Neue distance + short turn word cleanly above the badge
        const char* shortDir = "TURN";
        switch (state.gps.turnType) {
            case UI::TurnType::TurnLeft:   shortDir = brakeNow ? "BRAKE LEFT"  : "LEFT"; break;
            case UI::TurnType::TurnRight:  shortDir = brakeNow ? "BRAKE RIGHT" : "RIGHT"; break;
            case UI::TurnType::KeepLeft:   shortDir = "KEEP LEFT"; break;
            case UI::TurnType::KeepRight:  shortDir = "KEEP RIGHT"; break;
            case UI::TurnType::SharpLeft:  shortDir = brakeNow ? "BRAKE LEFT"  : "SHARP LEFT"; break;
            case UI::TurnType::SharpRight: shortDir = brakeNow ? "BRAKE RIGHT" : "SHARP RIGHT"; break;
            case UI::TurnType::UTurn:      shortDir = "U-TURN"; break;
            case UI::TurnType::Arrived:    shortDir = "ARRIVED"; break;
            default: break;
        }
        std::string dStr = FormatDistance(dist, cfg.useMph);

        float distFontSz = 19.0f * S * pScale;
        float dirFontSz  = 12.5f * S * pScale;
        float textBotY   = sy - discR - 4.0f * S * pScale;

        DrawGta6OutlinedText(dStr.c_str(), sx, textBotY - distFontSz, UI::FontStyle::BebasCaps, distFontSz,
            UI::RGBA(252, 254, 255, 255), UI::Align::Center, alpha);
        DrawGta6OutlinedText(shortDir, sx, textBotY - distFontSz - dirFontSz + 1.0f * S * pScale, UI::FontStyle::BebasCaps, dirFontSz,
            brakeNow ? UI::RGBA(248, 92, 108, 255) : UI::RGBA(205, 212, 224, 255), UI::Align::Center, alpha * 0.92f);
    }

    // =========================================================================
    // B. DIRECTIONAL DAMAGE ARCS (Cyberpunk 2077 / Call of Duty Style!)
    //    Curved arc around screen center pointing toward exact attacker!
    // =========================================================================
    void DrawDamageArcs(float S) {
        if (damageArcs.empty()) return;
        const float cx = gfx.screenW * 0.5f;
        // GTA IV drive-by aiming sits slightly above center (0.462 Y), on-foot aiming is exact 0.500 Y!
        const float cy = gfx.screenH * (state.inVehicle ? 0.462f : 0.500f);
        const float ringR = 114.0f * S;

        for (const auto& arc : damageArcs) {
            float life = Clamp01(arc.timer / arc.duration);
            float a    = std::pow(life, 0.72f) * arc.intensity;
            if (a <= 0.02f) continue;

            // Relative angle from camera forward (0=ahead -> -90 deg top of screen; +90=right -> 0 deg)
            float relDeg    = AngleDeltaDeg(arc.worldBearingDeg, state.headingDeg);
            float centerDeg = relDeg - 90.0f;
            float spanDeg   = 44.0f;

            D3DCOLOR coreCol = arc.isArmorHit
                ? UI::RGBA(174, 136, 255, static_cast<uint8_t>(235 * a))  // Violet for armor hits
                : UI::RGBA(255, 62, 96,   static_cast<uint8_t>(245 * a)); // Vice crimson for health hits
            D3DCOLOR glowCol = arc.isArmorHit
                ? UI::RGBA(150, 108, 255, static_cast<uint8_t>(75 * a))
                : UI::RGBA(255, 42, 76,   static_cast<uint8_t>(85 * a));

            // Soft wide outer glow + crisp core directional arc
            gfx.DrawRingArc(cx, cy, ringR - 6.0f * S, ringR + 10.0f * S, centerDeg - spanDeg * 0.62f, spanDeg * 1.24f, glowCol, 28);
            gfx.DrawRingArc(cx, cy, ringR,            ringR + 5.5f * S,  centerDeg - spanDeg * 0.50f, spanDeg,         coreCol, 24);
            // Tiny bright apex pip at exact attacker bearing
            float apexRad = centerDeg * (UI::kPi / 180.0f);
            float ax = cx + std::cos(apexRad) * (ringR + 8.0f * S);
            float ay = cy + std::sin(apexRad) * (ringR + 8.0f * S);
            gfx.DrawCircle(ax, ay, 2.8f * S, UI::RGBA(255, 255, 255, static_cast<uint8_t>(220 * a)), 12);
        }
    }

    // =========================================================================
    // 1. TOP-LEFT: DYNAMIC AUTO-FADING STATUS BARS
    // =========================================================================
    // =========================================================================
    // v11: GTA 6 FOCUS VIGNETTE + OUT-OF-COMBAT 3D SCANNER + KILL CONFIRM FLASH
    // =========================================================================
    void DrawFocusVignetteAndScanner(float S) {
        float a = focusVignetteAlpha;
        if (a <= 0.01f) return;

        // Subtle GTA 6 purple edge vignette (combat slow-mo) or cool violet-cyan tint (scanner)
        float edgeH = gfx.screenH * 0.075f;
        float edgeW = gfx.screenW * 0.055f;
        uint8_t cr = focusInCombat ? 142 : 96;
        uint8_t cg = focusInCombat ? 42  : 148;
        uint8_t cb = focusInCombat ? 235 : 245;
        uint8_t va = static_cast<uint8_t>((focusInCombat ? 58.0f : 32.0f) * a);
        D3DCOLOR edgeCol = UI::RGBA(cr, cg, cb, va);

        // Soft 4-edge layered screen border glow
        for (int layer = 0; layer < 3; ++layer) {
            float frac = 1.0f - layer * 0.30f;
            uint8_t la = static_cast<uint8_t>(va * (0.45f - layer * 0.12f));
            D3DCOLOR lc = UI::RGBA(cr, cg, cb, la);
            float h = edgeH * frac;
            float w = edgeW * frac;
            gfx.DrawRect(0.0f, 0.0f, gfx.screenW, h, lc);
            gfx.DrawRect(0.0f, gfx.screenH - h, gfx.screenW, h, lc);
            gfx.DrawRect(0.0f, h, w, gfx.screenH - 2.0f * h, lc);
            gfx.DrawRect(gfx.screenW - w, h, w, gfx.screenH - 2.0f * h, lc);
        }
        (void)edgeCol;

        // Out-of-combat 3D Scanner markers over nearby living peds
        if (!focusInCombat && scannedPedCount > 0 && state.camValid) {
            for (int i = 0; i < scannedPedCount; ++i) {
                const auto& sp = scannedPeds[i];
                float sx = 0.0f, sy = 0.0f, depth = 0.0f;
                if (!ProjectWorldToScreen(sp.pos, sx, sy, depth)) continue;
                if (sx < 20.0f || sx > gfx.screenW - 20.0f || sy < 20.0f || sy > gfx.screenH - 20.0f) continue;

                float distFade = Clamp01(1.0f - (sp.dist / 65.0f));
                float ma = a * (0.35f + 0.65f * distFade);
                float r  = (sp.isCop ? 9.5f : 7.0f) * S * (0.75f + 0.25f * distFade);
                D3DCOLOR col = sp.isCop
                    ? UI::RGBA(255, 78, 102, static_cast<uint8_t>(235 * ma))
                    : UI::RGBA(150, 224, 255, static_cast<uint8_t>(190 * ma));
                D3DCOLOR bg  = UI::RGBA(12, 16, 24, static_cast<uint8_t>(170 * ma));

                // Sleek GTA 6 rotated diamond reticle
                float t = std::max(1.5f, 1.7f * S);
                gfx.DrawLine(sx, sy - r, sx + r, sy, t, col);
                gfx.DrawLine(sx + r, sy, sx, sy + r, t, col);
                gfx.DrawLine(sx, sy + r, sx - r, sy, t, col);
                gfx.DrawLine(sx - r, sy, sx, sy - r, t, col);
                gfx.DrawCircle(sx, sy, std::max(1.8f, 2.2f * S), col, 10);

                if (sp.isCop || sp.dist < 26.0f) {
                    char distBuf[24]{};
                    std::snprintf(distBuf, sizeof(distBuf), "%s %dm", sp.isCop ? "LCPD" : "", static_cast<int>(std::round(sp.dist)));
                    float tw = gfx.MeasureTextWidth(distBuf, UI::FontStyle::CoolveticaBold, 11.5f * S);
                    gfx.DrawRoundedRect(sx - tw * 0.5f - 4.0f * S, sy + r + 3.0f * S, tw + 8.0f * S, 15.0f * S, 4.0f * S, bg, 6);
                    gfx.DrawText(distBuf, sx, sy + r + 3.5f * S, UI::FontStyle::CoolveticaBold, 11.5f * S, col, UI::Align::Center, false);
                }
            }
        }
    }

    void DrawKillMarker(float S) {
        float cx = gfx.screenW * 0.5f;
        float cy = gfx.screenH * 0.5f;

        // Blue Armor-Shatter Pips (burst outward when breaking armored NOOSE / high-heat enemies!)
        if (armorBreakTimer > 0.001f) {
            float at = Clamp01(armorBreakTimer / 0.42f);
            float aa = std::min(1.0f, at * 1.4f);
            float spread = (11.0f + (1.0f - at) * 14.0f) * S;
            float len    = 5.5f * S;
            D3DCOLOR blue = UI::RGBA(72, 198, 255, static_cast<uint8_t>(255 * aa));
            D3DCOLOR sh   = UI::RGBA(0, 0, 0, static_cast<uint8_t>(160 * aa));
            const float dirs[4][2] = { {0, -1}, {1, 0}, {0, 1}, {-1, 0} };
            for (int i = 0; i < 4; ++i) {
                float x1 = cx + dirs[i][0] * spread, y1 = cy + dirs[i][1] * spread;
                float x2 = cx + dirs[i][0] * (spread + len), y2 = cy + dirs[i][1] * (spread + len);
                gfx.DrawLine(x1 + 1.0f, y1 + 1.0f, x2 + 1.0f, y2 + 1.0f, 2.4f * S, sh);
                gfx.DrawLine(x1, y1, x2, y2, 2.4f * S, blue);
            }
        }

        if (killFlashTimer <= 0.001f) return;
        float maxT  = killWasHeadshot ? 0.36f : 0.30f;
        float tNorm = Clamp01(killFlashTimer / maxT);
        float a     = std::min(1.0f, tNorm * 1.45f);
        float pop   = 1.0f + (1.0f - tNorm) * 0.30f;
        float inner = 5.5f * S * pop;
        float outer = (killWasHeadshot ? 15.0f : 13.0f) * S * pop;
        float thick = std::max(2.0f, 2.4f * S);

        D3DCOLOR sh  = UI::RGBA(0, 0, 0, static_cast<uint8_t>(170 * a));
        D3DCOLOR col = killWasHeadshot
            ? UI::RGBA(255, 212, 68, static_cast<uint8_t>(255 * a)) // Gold Headshot Double-X!
            : UI::RGBA(255, 62, 78, static_cast<uint8_t>(255 * a));  // Crisp Red Kill X!

        auto drawDiag = [&](float dx, float dy, float r0, float r1, D3DCOLOR c) {
            gfx.DrawLine(cx + dx * r0 + 1.0f, cy + dy * r0 + 1.0f, cx + dx * r1 + 1.0f, cy + dy * r1 + 1.0f, thick, sh);
            gfx.DrawLine(cx + dx * r0, cy + dy * r0, cx + dx * r1, cy + dy * r1, thick, c);
        };
        drawDiag(-1.0f, -1.0f, inner, outer, col);
        drawDiag( 1.0f, -1.0f, inner, outer, col);
        drawDiag(-1.0f,  1.0f, inner, outer, col);
        drawDiag( 1.0f,  1.0f, inner, outer, col);
        if (killWasHeadshot) {
            D3DCOLOR innerGold = UI::RGBA(255, 248, 210, static_cast<uint8_t>(240 * a));
            float i0 = inner * 0.55f, i1 = inner * 0.92f;
            drawDiag(-1.0f, -1.0f, i0, i1, innerGold);
            drawDiag( 1.0f, -1.0f, i0, i1, innerGold);
            drawDiag(-1.0f,  1.0f, i0, i1, innerGold);
            drawDiag( 1.0f,  1.0f, i0, i1, innerGold);
        }
    }

    void DrawDynamicStatusBars(float S) {
        const float startX = 28.0f * S;
        const float startY = 26.0f * S;
        const float iconSz = 16.0f * S;
        const float barX   = startX + iconSz + 10.0f * S;
        const float barW   = 196.0f * S;
        const float barH   = 12.0f * S;
        const float rowGap = 25.0f * S;

        D3DCOLOR colHealth  = UI::RGBA(244, 152, 184, 245);
        if (animHealth < 0.25f) {
            float pulse = 0.5f + 0.5f * std::sin(elapsedSec * 9.0f);
            colHealth = UI::RGBA(255, static_cast<uint8_t>(75 + 60 * pulse), static_cast<uint8_t>(95 + 50 * pulse), 255);
        }
        D3DCOLOR colStamina = UI::RGBA(110, 226, 193, 245);
        D3DCOLOR colArmor   = UI::RGBA(118, 178, 255, 245);
        D3DCOLOR colFocus   = UI::RGBA(192, 118, 255, 248);
        if (focusActive) {
            float fp = 0.5f + 0.5f * std::sin(elapsedSec * 7.5f);
            colFocus = UI::RGBA(static_cast<uint8_t>(200 + 45 * fp), static_cast<uint8_t>(125 + 45 * fp), 255, 255);
        }

        float curY = startY;
        auto drawRow = [&](float fill, D3DCOLOR fillCol, float alpha, bool splitHalf, int iconType, float widthScale = 1.0f) {
            if (alpha <= 0.01f) return;
            float y = curY;
            curY += rowGap * alpha;
            float rowBarW = barW * widthScale;

            float iconCx = startX + iconSz * 0.5f;
            float iconCy = y + barH * 0.5f;
            D3DCOLOR ic = UI::WithAlpha(fillCol, alpha);
            D3DCOLOR sh = UI::RGBA(0, 0, 0, static_cast<uint8_t>(145 * alpha));
            if (iconType == 0) {
                gfx.DrawHeartIcon(iconCx + 1.0f * S, iconCy + 1.0f * S, iconSz, sh);
                gfx.DrawHeartIcon(iconCx, iconCy, iconSz, ic);
            } else if (iconType == 1) {
                gfx.DrawBoltIcon(iconCx + 1.0f * S, iconCy + 1.0f * S, iconSz, sh);
                gfx.DrawBoltIcon(iconCx, iconCy, iconSz, ic);
            } else if (iconType == 2) {
                gfx.DrawShieldIcon(iconCx + 1.0f * S, iconCy + 1.0f * S, iconSz, sh);
                gfx.DrawShieldIcon(iconCx, iconCy, iconSz, ic);
            } else {
                gfx.DrawEyeIcon(iconCx + 1.0f * S, iconCy + 1.0f * S, iconSz * 1.1f, sh);
                gfx.DrawEyeIcon(iconCx, iconCy, iconSz * 1.1f, ic);
            }

            gfx.DrawRect(barX, y, rowBarW, barH, UI::RGBA(14, 18, 24, static_cast<uint8_t>(185 * alpha)));
            float pad = std::max(1.5f, 1.5f * S);
            float innerW = (rowBarW - pad * 2.0f) * Clamp01(fill);
            if (innerW > 0.5f) {
                gfx.DrawRect(barX + pad, y + pad, innerW, barH - pad * 2.0f, UI::WithAlpha(fillCol, alpha));
                gfx.DrawRect(barX + pad, y + pad, innerW, std::max(1.0f, 2.0f * S), UI::RGBA(255, 255, 255, static_cast<uint8_t>(55 * alpha)));
            }
            gfx.DrawRectOutline(barX, y, rowBarW, barH, UI::RGBA(8, 10, 14, static_cast<uint8_t>(230 * alpha)), pad);

            // GTA 6 Base-100% Notch Indicator whenever Health / Stamina / Focus is permanently upgraded past 100%!
            if (widthScale > 1.01f) {
                float baseMarkX = barX + barW;
                float notchW    = std::max(2.0f, 2.2f * S);
                float notchH    = std::max(2.5f, barH * 0.34f);
                D3DCOLOR notchCol = UI::RGBA(10, 12, 18, static_cast<uint8_t>(245 * alpha));
                // Top & bottom crisp dark notches biting into the bar (leaving center connected, exact match to screenshot!)
                gfx.DrawRect(baseMarkX - notchW * 0.5f, y, notchW, notchH, notchCol);
                gfx.DrawRect(baseMarkX - notchW * 0.5f, y + barH - notchH, notchW, notchH, notchCol);
            }

            if (splitHalf) {
                float midX = barX + rowBarW * 0.5f;
                gfx.DrawRect(midX - 1.0f * S, y - 1.0f * S, 2.0f * S, barH + 2.0f * S, UI::RGBA(14, 18, 24, static_cast<uint8_t>(235 * alpha)));
                gfx.DrawRect(midX - 0.5f * S, y - 2.0f * S, 1.0f * S, barH + 4.0f * S, UI::RGBA(255, 255, 255, static_cast<uint8_t>(210 * alpha)));
            }
        };

        drawRow(animHealth,  colHealth,  healthAlpha,  true,  0, 1.0f);
        drawRow(animStamina, colStamina, staminaAlpha, false, 1, 1.0f + cfg.permStaminaBonus * 0.45f);
        drawRow(animArmor,   colArmor,   armorAlpha,   false, 2, 1.0f);
        if (cfg.enableFocus) {
            drawRow(animFocus, colFocus, focusAlpha, false, 3, 1.0f + cfg.permFocusBonus * 0.45f);
        }
        statusBarsBottomY = curY;
    }

    // =========================================================================
    // 1B. TOP-LEFT: SIMPLIFIED MINIMAL GLASS HELP TOOLTIP CARD
    //     No left strip, no drop shadow — pure clean rounded glass + Coolvetica + [KEY] pills!
    // =========================================================================
    void DrawCustomTooltip(float S) {
        if (parsedTooltipTokens.empty() || tooltipAlpha <= 0.01f) return;
        const float a      = tooltipAlpha;
        const float cardX  = 28.0f * S;
        const float cardY  = statusBarsBottomY + ((statusBarsBottomY > 30.0f * S) ? (8.0f * S) : 0.0f);
        const float maxW   = 352.0f * S;
        const float padX   = 14.0f * S;
        const float padY   = 10.0f * S;
        const float fontSz = 16.0f * S;
        const float keySz  = 12.5f * S;
        const float lineH  = 22.0f * S;
        const float spW    = 5.0f * S;
        const float keyPadX = 6.0f * S;
        const float maxLineW = maxW - padX * 2.0f;

        struct LayoutItem {
            const TooltipToken* tok = nullptr;
            float x = 0.0f;
            float w = 0.0f;
            int   line = 0;
        };

        std::vector<LayoutItem> items;
        items.reserve(parsedTooltipTokens.size());

        int   curLine = 0;
        float curX    = 0.0f;
        float usedW   = 0.0f;

        for (const auto& tok : parsedTooltipTokens) {
            if (tok.isNewline) {
                ++curLine;
                curX = 0.0f;
                continue;
            }
            float w = tok.isKey
                ? (gfx.MeasureTextWidth(tok.text, UI::FontStyle::CoolveticaBold, keySz) + keyPadX * 2.0f)
                : gfx.MeasureTextWidth(tok.text, UI::FontStyle::Coolvetica, fontSz);

            if (curX > 0.5f && (curX + spW + w) > maxLineW) {
                ++curLine;
                curX = 0.0f;
            }
            if (curX > 0.5f) curX += spW;

            items.push_back({ &tok, curX, w, curLine });
            curX += w;
            if (curX > usedW) usedW = curX;
        }
        if (items.empty()) return;

        int   numLines = curLine + 1;
        float cardW    = std::max(124.0f * S, std::min(maxW, usedW + padX * 2.0f));
        float cardH    = padY * 2.0f + numLines * lineH - 3.0f * S;
        float cardR    = 9.0f * S;

        // Clean minimal rounded dark glass card (no left strip, no drop shadow!)
        gfx.DrawRoundedRect(cardX, cardY, cardW, cardH, cardR,
            UI::RGBA(14, 18, 24, static_cast<uint8_t>(216 * a)), 10);
        gfx.DrawRoundedRectOutline(cardX, cardY, cardW, cardH, cardR,
            UI::RGBA(255, 255, 255, static_cast<uint8_t>(32 * a)), 1.0f * S, 10);

        // Render text & crisp rounded keycap badges
        for (const auto& it : items) {
            float tx = cardX + padX + it.x;
            float ty = cardY + padY + it.line * lineH;
            if (it.tok->isKey) {
                float kh = 18.5f * S;
                float ky = ty - 0.5f * S;
                gfx.DrawRoundedRect(tx, ky, it.w, kh, 4.0f * S,
                    UI::RGBA(244, 248, 255, static_cast<uint8_t>(242 * a)), 6);
                gfx.DrawText(it.tok->text, tx + it.w * 0.5f, ky + 1.8f * S, UI::FontStyle::CoolveticaBold, keySz,
                    UI::RGBA(14, 18, 24, static_cast<uint8_t>(255 * a)), UI::Align::Center, false);
            } else {
                gfx.DrawText(it.tok->text, tx, ty, UI::FontStyle::Coolvetica, fontSz,
                    UI::WithAlpha(it.tok->color, a), UI::Align::Left, false);
            }
        }
    }

    // =========================================================================
    // 1C. BOTTOM-CENTER: SMALLER COOLVETICA SUBTITLES (Preserves Character Colors!)
    // =========================================================================
    void DrawCustomSubtitles(float S) {
        if (parsedSubtitleTokens.empty() || subtitleAlpha <= 0.01f) return;
        const float a       = subtitleAlpha;
        const float fontSz  = 17.5f * S;
        const float lineH   = 22.5f * S;
        const float spW     = 4.8f * S;
        const float maxLineW = gfx.screenW * 0.44f;

        struct SubItem {
            const TooltipToken* tok = nullptr;
            float w = 0.0f;
        };
        std::vector<std::vector<SubItem>> lines;
        lines.emplace_back();
        float curW = 0.0f;

        for (const auto& tok : parsedSubtitleTokens) {
            if (tok.isNewline) {
                if (!lines.back().empty()) {
                    lines.emplace_back();
                    curW = 0.0f;
                }
                continue;
            }
            float w = gfx.MeasureTextWidth(tok.text, UI::FontStyle::Coolvetica, fontSz);
            if (!lines.back().empty() && (curW + spW + w) > maxLineW) {
                lines.emplace_back();
                curW = 0.0f;
            }
            if (!lines.back().empty()) curW += spW;
            lines.back().push_back({ &tok, w });
            curW += w;
        }
        while (!lines.empty() && lines.back().empty()) lines.pop_back();
        if (lines.empty()) return;

        const float bottomY = gfx.screenH - 36.0f * S;
        const float startY  = bottomY - static_cast<float>(lines.size()) * lineH;

        for (size_t li = 0; li < lines.size(); ++li) {
            const auto& row = lines[li];
            float rowW = 0.0f;
            for (size_t i = 0; i < row.size(); ++i) {
                if (i > 0) rowW += spW;
                rowW += row[i].w;
            }
            float x = gfx.screenW * 0.5f - rowW * 0.5f;
            float y = startY + static_cast<float>(li) * lineH;
            for (size_t i = 0; i < row.size(); ++i) {
                if (i > 0) x += spW;
                gfx.DrawText(row[i].tok->text, x, y, UI::FontStyle::Coolvetica, fontSz,
                    UI::WithAlpha(row[i].tok->color, a), UI::Align::Left, true);
                x += row[i].w;
            }
        }
    }

    // =========================================================================
    // 1D. CENTER-SCREEN: CINEMATIC BEBAS NEUE MISSION TITLE CARD
    //     Appears centered before a mission cutscene starts with small Coolvetica
    //     eyebrow (Mission # + Giver) & reward/location detail line!
    // =========================================================================
    void DrawMissionTitle(float S) {
        if (liveMissionTitle.empty() || missionTitleAlpha <= 0.01f) return;
        const float a  = Clamp01(missionTitleAlpha);
        const float W  = gfx.screenW;
        const float H  = gfx.screenH;
        const float mS = H / 1080.0f;
        const float cx = W * 0.5f;
        const float cy = H * 0.445f;

        // 1) Soft borderless cinematic scrim behind center title band (fades cleanly to 0 top & bottom!)
        const float bandHalfH = 92.0f * mS;
        gfx.DrawGradientRectV(0.0f, cy - bandHalfH, W, bandHalfH,
            UI::RGBA(8, 10, 14, 0), UI::RGBA(8, 10, 14, static_cast<uint8_t>(118 * a)));
        gfx.DrawGradientRectV(0.0f, cy, W, bandHalfH,
            UI::RGBA(8, 10, 14, static_cast<uint8_t>(118 * a)), UI::RGBA(8, 10, 14, 0));

        // 2) Smooth cinematic reveal timing (subtle scale settle + outward expanding hairline rule!)
        float revealT = Clamp01(missionTitleTime / 0.45f);
        float easeOut = 1.0f - (1.0f - revealT) * (1.0f - revealT) * (1.0f - revealT);
        float scale   = 1.045f - 0.045f * easeOut;

        // Auto-fit huge Bebas Neue size for extra-long mission titles
        float titleSz = 74.0f * mS;
        if (liveMissionTitle.size() > 34) titleSz = 54.0f * mS;
        else if (liveMissionTitle.size() > 24) titleSz = 64.0f * mS;

        float titleW  = gfx.MeasureTextWidth(liveMissionTitle, UI::FontStyle::BebasCaps, titleSz);
        float ruleHalfW = std::max(72.0f * mS, std::min(titleW * 0.48f, 175.0f * mS)) * easeOut;

        // 3) Top Eyebrow: Small Coolvetica (e.g. "Mission 07  -  Roman Bellic")
        if (!missionEyebrow.empty()) {
            float eyeSz = 15.5f * mS;
            gfx.DrawText(missionEyebrow, cx, cy - titleSz * 0.55f - eyeSz - 12.0f * mS,
                UI::FontStyle::Coolvetica, eyeSz,
                UI::RGBA(205, 218, 234, static_cast<uint8_t>(235 * a)), UI::Align::Center, true);
        }

        // 4) Thin expanding horizontal accent rule above title
        float topRuleY = cy - titleSz * 0.55f - 5.0f * mS;
        if (ruleHalfW > 2.0f) {
            D3DCOLOR ruleEdge = UI::RGBA(255, 255, 255, 0);
            D3DCOLOR ruleMid  = UI::RGBA(255, 255, 255, static_cast<uint8_t>(140 * a));
            gfx.DrawGradientRectH(cx - ruleHalfW, topRuleY, ruleHalfW, 1.5f * mS, ruleEdge, ruleMid);
            gfx.DrawGradientRectH(cx,             topRuleY, ruleHalfW, 1.5f * mS, ruleMid,  ruleEdge);
        }

        // 5) Main Mission Title — HUGE Centered Bebas Neue ALL CAPS!
        gfx.DrawTextCenteredScaled(liveMissionTitle, cx, cy,
            UI::FontStyle::BebasCaps, titleSz, scale,
            UI::RGBA(254, 255, 255, static_cast<uint8_t>(255 * a)));

        // 6) Bottom Detail Line: Small Coolvetica (Cash reward / unlock / neighborhood!)
        if (!missionDetail.empty()) {
            float detSz = 14.5f * mS;
            D3DCOLOR detCol = missionHasCash
                ? UI::RGBA(86, 234, 180, static_cast<uint8_t>(242 * a))
                : UI::RGBA(192, 204, 220, static_cast<uint8_t>(228 * a));
            gfx.DrawText(missionDetail, cx, cy + titleSz * 0.50f + 8.0f * mS,
                UI::FontStyle::Coolvetica, detSz, detCol, UI::Align::Center, true);
        }
        (void)S;
    }

    // =========================================================================
    // 1E. BOTTOM-RIGHT: BIG BEBAS NEUE "LOADING..." INDICATOR
    // =========================================================================
    void DrawLoadingIndicator(float S) {
        if (liveLoadingText.empty() || loadingAlpha <= 0.01f) return;
        const float a      = Clamp01(loadingAlpha);
        const float pulse  = 0.82f + 0.18f * std::sin(elapsedSec * 4.5f);
        const float fontSz = 34.0f * S;
        const float rightX = gfx.screenW - 38.0f * S;
        const float posY   = gfx.screenH - 64.0f * S;

        gfx.DrawText(liveLoadingText, rightX, posY, UI::FontStyle::BebasCaps, fontSz,
            UI::RGBA(250, 252, 255, static_cast<uint8_t>(255 * a * pulse)), UI::Align::Right, true);
    }

    // =========================================================================
    // 2. TOP-CENTER COMPASS
    // =========================================================================
    void DrawCompass(float S) {
        const float w  = 520.0f * S;
        const float cx = gfx.screenW * 0.5f;
        const float x0 = cx - w * 0.5f;
        const float y0 = 26.0f * S;

        if (state.wantedLevel > 0) {
            const float h = 8.0f * S;
            gfx.DrawRoundedRect(x0 - 1.5f * S, y0 - 1.5f * S, w + 3.0f * S, h + 3.0f * S, 3.5f * S, UI::RGBA(10, 12, 18, 200), 8);

            // Silky-smooth flowing Red <-> Blue gradient wave (zero harsh flashing!)
            auto sampleWantedCol = [&](float u) -> D3DCOLOR {
                float wave = 0.5f + 0.5f * std::sin(u * 2.0f * UI::kPi - elapsedSec * 3.8f);
                uint8_t r = static_cast<uint8_t>(44.0f  + (245.0f - 44.0f)  * wave);
                uint8_t g = static_cast<uint8_t>(126.0f + (50.0f  - 126.0f) * wave);
                uint8_t b = static_cast<uint8_t>(255.0f + (76.0f  - 255.0f) * wave);
                return UI::RGBA(r, g, b, 242);
            };
            constexpr int kSegs = 16;
            const float segW = w / static_cast<float>(kSegs);
            for (int i = 0; i < kSegs; ++i) {
                float u0 = static_cast<float>(i) / kSegs;
                float u1 = static_cast<float>(i + 1) / kSegs;
                gfx.DrawGradientRectH(x0 + i * segW, y0, segW + 0.5f, h, sampleWantedCol(u0), sampleWantedCol(u1));
            }
        } else {
            const float h = 3.2f * S;
            float barY = y0 + 2.5f * S;
            gfx.DrawGradientRectH(x0, barY, w * 0.5f, h, UI::RGBA(12, 14, 18, 0), UI::RGBA(12, 14, 18, 215));
            gfx.DrawGradientRectH(cx, barY, w * 0.5f, h, UI::RGBA(12, 14, 18, 215), UI::RGBA(12, 14, 18, 0));
            gfx.DrawGradientRectH(x0 + w * 0.12f, barY, w * 0.38f, 1.0f * S, UI::RGBA(255, 255, 255, 0), UI::RGBA(255, 255, 255, 65));
            gfx.DrawGradientRectH(cx, barY, w * 0.38f, 1.0f * S, UI::RGBA(255, 255, 255, 65), UI::RGBA(255, 255, 255, 0));
        }

        const float fovDeg   = 180.0f;
        const float pxPerDeg = w / fovDeg;
        const float rowY     = y0 + 13.5f * S;

        struct Cardinal { float deg; const char* label; };
        static const Cardinal cardinals[] = {
            { 0.0f, "N" }, { 90.0f, "E" }, { 180.0f, "S" }, { 270.0f, "W" }
        };
        for (const auto& c : cardinals) {
            float delta = AngleDeltaDeg(c.deg, state.headingDeg);
            if (std::fabs(delta) <= fovDeg * 0.48f) {
                float tx = cx + delta * pxPerDeg;
                float fade = 1.0f - std::pow(std::fabs(delta) / (fovDeg * 0.48f), 2.5f);
                uint8_t a = static_cast<uint8_t>(240 * Clamp01(fade));
                gfx.DrawText(c.label, tx, rowY, UI::FontStyle::CoolveticaBold, 14.5f * S,
                    UI::RGBA(245, 248, 252, a), UI::Align::Center, true);
            }
        }

        // Draw non-tracked blips first, then tracked blips on top with GTA 6 4-arc tracking ring + live distance!
        for (int pass = 0; pass < 2; ++pass) {
            bool drawTrackedPass = (pass == 1);
            for (const auto& b : state.compassBlips) {
                if (b.isTracked != drawTrackedPass) continue;
                float delta = AngleDeltaDeg(b.bearingDeg, state.headingDeg);
                if (!b.isMission && !b.isTracked && std::fabs(delta) > fovDeg * 0.47f) continue;
                float clamped = std::max(-fovDeg * 0.48f, std::min(fovDeg * 0.48f, delta));
                float bx = cx + clamped * pxPerDeg;
                float by = rowY + 9.0f * S;
                float fade = (b.isMission || b.isTracked) ? 1.0f : Clamp01(1.0f - std::pow(std::fabs(delta) / (fovDeg * 0.47f), 3.0f));
                float r = (b.isTracked ? 11.0f : (b.isMission ? 10.0f : 8.5f)) * S;

                if (b.isTracked) {
                    // GTA 6 Tracked Marker: circular badge + 4-segment cyan tracking ring + distance below!
                    // DrawRingArc takes (startDeg, sweepDeg): 4 x 60 deg arcs with crisp 30 deg diagonal gaps!
                    float ringIn  = r + 3.0f * S;
                    float ringOut = r + 5.6f * S;
                    D3DCOLOR trackCyan = UI::RGBA(104, 232, 236, 255);
                    D3DCOLOR ringSh    = UI::RGBA(8, 12, 18, 200);
                    static const float kArcStarts[4] = { -30.0f, 60.0f, 150.0f, 240.0f };
                    for (int aIdx = 0; aIdx < 4; ++aIdx) {
                        gfx.DrawRingArc(bx, by, ringIn - 1.0f * S, ringOut + 1.0f * S, kArcStarts[aIdx], 60.0f, ringSh, 16);
                        gfx.DrawRingArc(bx, by, ringIn, ringOut, kArcStarts[aIdx], 60.0f, trackCyan, 16);
                    }
                    gfx.DrawCircle(bx, by, r + 1.6f * S, UI::RGBA(10, 12, 18, 240), 24);
                    gfx.DrawCircle(bx, by, r, b.bgCol, 24);
                } else {
                    gfx.DrawRoundedRect(bx - r - 1.2f * S, by - r - 1.2f * S, (r + 1.2f * S) * 2.0f, (r + 1.2f * S) * 2.0f,
                        4.5f * S, UI::RGBA(10, 12, 18, static_cast<uint8_t>(230 * fade)), 8);
                    gfx.DrawRoundedRect(bx - r, by - r, r * 2.0f, r * 2.0f,
                        3.8f * S, UI::WithAlpha(b.bgCol, fade), 8);
                }

                // Draw crisp vector icons for non-mission POIs (Waypoint, Safehouse, Gun Shop, Pay 'n' Spray, Clothing, Race, Gas)
                // Keep mission giver letters (V, M, LJ, R, F, B, U, D, E, etc.) as text!
                D3DCOLOR fgC = UI::WithAlpha(b.fgCol, fade);
                float iconSz = r * 1.45f;
                if (b.sprite == 8) {
                    gfx.DrawPinIcon(bx, by, iconSz, fgC);
                } else if (b.sprite == 29) {
                    gfx.DrawHomeIcon(bx, by, iconSz, fgC);
                } else if (b.sprite == 59) {
                    gfx.DrawPistolIcon(bx, by, iconSz, fgC);
                } else if (b.sprite == 75) {
                    gfx.DrawSprayWrenchIcon(bx, by, iconSz, fgC);
                } else if (b.sprite == 50) {
                    gfx.DrawShirtIcon(bx, by, iconSz, fgC);
                } else if (b.sprite == 65) {
                    gfx.DrawFlagIcon(bx, by, iconSz, fgC);
                } else if (b.sprite == 999) {
                    gfx.DrawFuelPumpIcon(bx, by, iconSz * 0.95f, fgC);
                } else if (b.sprite == 998) {
                    gfx.DrawCarBodyIcon(bx, by, iconSz, fgC);
                } else {
                    float fontSz = (std::strlen(b.tag) > 1 ? 11.0f : 13.5f) * S;
                    gfx.DrawText(b.tag, bx, by - fontSz * 0.56f, UI::FontStyle::CoolveticaBold, fontSz,
                        fgC, UI::Align::Center, false);
                }

                if (b.isTracked && b.dist >= 1.0f) {
                    char distStr[24]{};
                    if (cfg.useMph) {
                        float miles = b.dist / 1609.344f;
                        if (miles >= 0.10f) std::snprintf(distStr, sizeof(distStr), "%.2f mi", miles);
                        else                std::snprintf(distStr, sizeof(distStr), "%d ft", static_cast<int>(std::round(b.dist * 3.28084f)));
                    } else {
                        if (b.dist >= 1000.0f) std::snprintf(distStr, sizeof(distStr), "%.2f km", b.dist / 1000.0f);
                        else                   std::snprintf(distStr, sizeof(distStr), "%d m", static_cast<int>(std::round(b.dist)));
                    }
                    gfx.DrawText(distStr, bx, by + r + 7.5f * S, UI::FontStyle::CoolveticaBold, 11.5f * S,
                        UI::RGBA(248, 250, 255, 245), UI::Align::Center, true);
                }
            }
        }

        float pinR = 8.0f * S;
        float pinY = y0 + 4.0f * S;
        gfx.DrawCircle(cx, pinY, pinR + 1.5f * S, UI::RGBA(10, 12, 18, 235), 24);
        gfx.DrawCircle(cx, pinY, pinR, UI::RGBA(250, 252, 255, 255), 24);
        float ar = 4.4f * S;
        gfx.DrawTriangle(cx, pinY - ar, cx - ar * 0.78f, pinY + ar * 0.72f, cx + ar * 0.78f, pinY + ar * 0.72f, UI::RGBA(18, 22, 30, 255));
    }

    // =========================================================================
    // 2B. CLEAN COP SCANNER STRIP UNDER COMPASS (Braun / Nothing Widget Style!)
    //     Compact horizontal capsule: Coolvetica agency micro-label + Bebas Neue
    //     active unit count + optional Heli AIR badge + colored right ICON cap
    //     (Spotted = Eye, Evading = Slashed Eye, Cooldown = Timer Sweep — NO text!)
    //     Automatically hides whenever GTA IV's native radio switcher is open!
    // =========================================================================
    void DrawLcpdDispatch(float S) {
        if (dispatchAlpha <= 0.01f) return;
        const float a  = dispatchAlpha;
        const float cx = gfx.screenW * 0.5f;
        const float y0 = 64.0f * S;
        const float h  = 38.0f * S;
        const float r  = 9.0f * S;

        const char* agency = (state.wantedLevel >= 5) ? "FIB" : ((state.wantedLevel >= 4) ? "NOOSE" : "LCPD");
        bool isCooldown = state.wantedEvading && (state.policeGroundUnits == 0) && (state.policeAirUnits == 0);
        bool isEvading  = state.wantedEvading && !isCooldown;
        bool hasAir     = (state.policeAirUnits > 0);

        char unitBuf[24]{};
        if (state.policeGroundUnits == 1) std::snprintf(unitBuf, sizeof(unitBuf), "1 UNIT");
        else if (state.policeGroundUnits > 1) std::snprintf(unitBuf, sizeof(unitBuf), "%d UNITS", state.policeGroundUnits);
        else std::snprintf(unitBuf, sizeof(unitBuf), "NO UNITS");

        // Compact, instantly understandable layout widths
        const float padL    = 14.0f * S;
        const float lblSz   = 10.5f * S; // Coolvetica micro-label
        const float valSz   = 19.5f * S; // Bebas Neue crisp value
        float leftTextW = std::max(
            gfx.MeasureTextWidth(agency,  UI::FontStyle::Coolvetica, lblSz),
            gfx.MeasureTextWidth(unitBuf, UI::FontStyle::BebasCaps,  valSz));
        leftTextW = std::max(leftTextW, 60.0f * S);

        const float airSecW = hasAir ? (54.0f * S) : 0.0f;
        const float capW    = 44.0f * S; // Right colored icon status block!
        const float totalW  = padL + leftTextW + (hasAir ? (12.0f * S + airSecW) : 0.0f) + 14.0f * S + capW;
        const float x0      = cx - totalW * 0.5f;

        // Smooth Red <-> Blue flowing wave for Spotted cap (matches compass!), Amber for Evading, Teal for Cooldown
        float smoothWave = 0.5f + 0.5f * std::sin(elapsedSec * 3.8f);
        D3DCOLOR spottedCol = UI::RGBA(
            static_cast<uint8_t>(48.0f  + (236.0f - 48.0f)  * smoothWave),
            static_cast<uint8_t>(128.0f + (52.0f  - 128.0f) * smoothWave),
            static_cast<uint8_t>(248.0f + (78.0f  - 248.0f) * smoothWave),
            static_cast<uint8_t>(246 * a));

        D3DCOLOR capCol = isCooldown
            ? UI::RGBA(54, 214, 198, static_cast<uint8_t>(244 * a))
            : (isEvading
                ? UI::RGBA(246, 178, 52, static_cast<uint8_t>(244 * a))
                : spottedCol);
        D3DCOLOR iconCol = (isCooldown || isEvading)
            ? UI::RGBA(14, 18, 24, static_cast<uint8_t>(252 * a))
            : UI::RGBA(252, 254, 255, static_cast<uint8_t>(255 * a));

        // 1) Main sleek rounded matte dark strip
        gfx.DrawRoundedRect(x0, y0, totalW, h, r,
            UI::RGBA(16, 20, 27, static_cast<uint8_t>(224 * a)), 10);

        // 2) Right colored accent end-cap (flush rounded right corners!)
        float capX = x0 + totalW - capW;
        gfx.DrawRoundedRect4(capX, y0, capW, h, 0.0f, r, r, 0.0f, capCol, 10);

        // Subtle crisp hairline outline
        gfx.DrawRoundedRectOutline(x0, y0, totalW, h, r,
            UI::RGBA(255, 255, 255, static_cast<uint8_t>(38 * a)), 1.0f * S, 10);

        // 3) Left stacked typography: Coolvetica agency micro-label + Bebas Neue active unit count
        float tx = x0 + padL;
        gfx.DrawText(agency, tx, y0 + 3.5f * S, UI::FontStyle::Coolvetica, lblSz,
            UI::RGBA(168, 180, 198, static_cast<uint8_t>(228 * a)), UI::Align::Left, false);
        gfx.DrawText(unitBuf, tx, y0 + 15.0f * S, UI::FontStyle::BebasCaps, valSz,
            UI::RGBA(250, 252, 255, static_cast<uint8_t>(255 * a)), UI::Align::Left, false);

        // 4) Optional Air Support badge (spinning Helicopter icon + "AIR") ONLY when police heli is overhead!
        if (hasAir) {
            float ax = tx + leftTextW + 12.0f * S;
            float ah = 24.0f * S;
            float ay = y0 + (h - ah) * 0.5f;
            gfx.DrawRoundedRect(ax, ay, airSecW, ah, 5.5f * S,
                UI::RGBA(32, 190, 240, static_cast<uint8_t>(42 * a)), 6);
            D3DCOLOR airCol = UI::RGBA(96, 224, 255, static_cast<uint8_t>(250 * a));
            gfx.DrawHeliIcon(ax + 14.0f * S, y0 + h * 0.5f, 16.5f * S, airCol, elapsedSec * 14.0f);
            gfx.DrawText("AIR", ax + 27.0f * S, y0 + (h - 14.0f * S) * 0.5f - 0.5f * S,
                UI::FontStyle::BebasCaps, 14.0f * S, airCol, UI::Align::Left, false);
        }

        // 5) Right accent cap ICON ONLY (Spotted = Eye, Evading = Slashed Eye, Cooldown = Timer Sweep!)
        float icx = capX + capW * 0.5f;
        float icy = y0 + h * 0.5f;
        if (isCooldown) {
            gfx.DrawCooldownIcon(icx, icy, 20.0f * S, iconCol, elapsedSec);
        } else if (isEvading) {
            gfx.DrawEvadeIcon(icx, icy, 21.5f * S, iconCol);
        } else {
            gfx.DrawEyeIcon(icx, icy, 21.5f * S, iconCol);
        }
    }

    // =========================================================================
    // 2C. GTA 6 HORIZONTAL 5-TILE CAROUSEL RADIO SWITCHER
    //     Dynamically mirrors GTA IV's EXACT in-game radio index order (0..N-1 + OFF)
    //     via GET_RADIO_NAME so scrolling moves 1 exact tile left/right every notch!
    // =========================================================================
    void DrawRadioSwitcher(float S) {
        if (radioSwitchAlpha <= 0.01f) { radioCarouselInit = false; return; }
        if (!radioStationsReady.load(std::memory_order_acquire) || radioStationsCache.empty()) return;
        const auto& s_stations = radioStationsCache;
        const float a  = radioSwitchAlpha;
        const float cx = gfx.screenW * 0.5f;
        const int kNumSt = static_cast<int>(s_stations.size());

        // Find exact carousel index matching live hovered station (or currently tuned station)
        int32_t hoverIdx  = liveRadioHoverIdx.load(std::memory_order_relaxed);
        bool radioHudLive = (renderTick >= lastRadioSwitchTick) && ((renderTick - lastRadioSwitchTick) <= 6);
        int32_t targetGameIdx = (radioHudLive && hoverIdx >= 0) ? hoverIdx : state.radio.stationIdx;

        int curIdx = kNumSt - 1; // default RADIO OFF
        bool liveActive = false;
        if (targetGameIdx >= 0 && targetGameIdx != 255) {
            for (int i = 0; i < kNumSt - 1; ++i) {
                if (s_stations[i].gameIdx == targetGameIdx) {
                    curIdx = i;
                    liveActive = true;
                    break;
                }
            }
        }

        if (!radioCarouselInit) {
            radioCarouselPos  = static_cast<float>(curIdx);
            radioCarouselInit = true;
        } else {
            float diff = static_cast<float>(curIdx) - radioCarouselPos;
            while (diff >  kNumSt * 0.5f) diff -= static_cast<float>(kNumSt);
            while (diff < -kNumSt * 0.5f) diff += static_cast<float>(kNumSt);
            radioCarouselPos += diff * 0.30f;
            while (radioCarouselPos < 0.0f)    radioCarouselPos += static_cast<float>(kNumSt);
            while (radioCarouselPos >= kNumSt) radioCarouselPos -= static_cast<float>(kNumSt);
        }

        const float tileBase = 74.0f * S;
        const float tileAct  = 86.0f * S;
        const float tileGap  = 10.0f * S;
        const float rowCy    = 112.0f * S;
        const float stepX    = tileBase + tileGap;

        int baseIdx   = static_cast<int>(std::floor(radioCarouselPos + 0.5f)) % kNumSt;
        float fracOff = radioCarouselPos - std::floor(radioCarouselPos + 0.5f);

        auto rgbAlpha = [](uint32_t rgb, uint8_t alphaByte) -> D3DCOLOR {
            return UI::RGBA(static_cast<uint8_t>((rgb >> 16) & 0xFF),
                            static_cast<uint8_t>((rgb >> 8)  & 0xFF),
                            static_cast<uint8_t>(rgb & 0xFF), alphaByte);
        };

        for (int off = -2; off <= 2; ++off) {
            int idx = (baseIdx + off + kNumSt * 4) % kNumSt;
            float relPos = static_cast<float>(off) - fracOff;
            float absRel = std::fabs(relPos);
            float centerWeight = Clamp01(1.0f - absRel);
            float sz = tileBase + (tileAct - tileBase) * centerWeight;
            float tx = cx + relPos * (stepX + 4.0f * S);
            float x0 = tx - sz * 0.5f;
            float y0 = rowCy - sz * 0.5f;
            float tileA = a * Clamp01(1.0f - std::max(0.0f, absRel - 1.0f) * 0.34f);

            uint8_t bgA = static_cast<uint8_t>((238.0f * (0.78f + 0.22f * centerWeight)) * tileA);
            gfx.DrawGradientRectV(x0, y0, sz, sz, rgbAlpha(s_stations[idx].bgTop, bgA), rgbAlpha(s_stations[idx].bgBot, bgA));

            if (!s_stations[idx].icon.empty()) {
                const UI::CachedTexture* tex = GetRadioIcon(s_stations[idx].icon);
                if (tex) {
                    gfx.DrawImageFit(tex, x0 + 5.0f * S, y0 + 5.0f * S, sz - 10.0f * S, sz - 10.0f * S,
                        UI::RGBA(255, 255, 255, static_cast<uint8_t>(255 * tileA)), UI::Align::Center, true);
                } else {
                    gfx.DrawText("FM", tx, rowCy - 10.0f * S, UI::FontStyle::BebasCaps, 22.0f * S,
                        UI::RGBA(220, 228, 240, static_cast<uint8_t>(240 * tileA)), UI::Align::Center, false);
                }
            } else {
                gfx.DrawText("OFF", tx, rowCy - 11.0f * S, UI::FontStyle::BebasCaps, 24.0f * S,
                    UI::RGBA(210, 218, 228, static_cast<uint8_t>(235 * tileA)), UI::Align::Center, false);
            }

            if (off == 0) {
                float bw = 2.6f * S;
                D3DCOLOR white = UI::RGBA(252, 254, 255, static_cast<uint8_t>(255 * a));
                gfx.DrawRect(x0 - bw, y0 - bw, sz + bw * 2.0f, bw, white);
                gfx.DrawRect(x0 - bw, y0 + sz, sz + bw * 2.0f, bw, white);
                gfx.DrawRect(x0 - bw, y0, bw, sz, white);
                gfx.DrawRect(x0 + sz, y0, bw, sz, white);
            }
        }

        float outerHalf = 2.0f * (stepX + 4.0f * S) + tileBase * 0.5f;
        D3DCOLOR chevCol = UI::RGBA(244, 248, 255, static_cast<uint8_t>(235 * a));
        gfx.DrawChevron(cx - outerHalf - 16.0f * S, rowCy, 11.0f * S, false, chevCol, 2.0f * S);
        gfx.DrawChevron(cx + outerHalf + 16.0f * S, rowCy, 11.0f * S, true,  chevCol, 2.0f * S);

        float leftX = cx - outerHalf - 44.0f * S;
        float topY  = rowCy - 22.0f * S;
        gfx.DrawRect(leftX - 1.4f * S, topY, 2.8f * S, 22.0f * S, UI::RGBA(225, 230, 238, static_cast<uint8_t>(220 * a)));
        gfx.DrawCircle(leftX, topY, 5.2f * S, UI::RGBA(235, 240, 248, static_cast<uint8_t>(235 * a)), 14);
        gfx.DrawCircle(leftX, rowCy, 11.0f * S, UI::RGBA(248, 250, 255, static_cast<uint8_t>(245 * a)), 20);
        gfx.DrawText("R", leftX, rowCy - 6.5f * S, UI::FontStyle::BebasCaps, 14.0f * S,
            UI::RGBA(14, 16, 20, static_cast<uint8_t>(255 * a)), UI::Align::Center, false);
        DrawGta6OutlinedText("VEHICLE", leftX - 18.0f * S, topY - 9.0f * S, UI::FontStyle::BebasCaps, 16.5f * S,
            UI::RGBA(215, 222, 232, 255), UI::Align::Right, a * 0.90f);
        DrawGta6OutlinedText("RADIO", leftX - 18.0f * S, rowCy - 11.0f * S, UI::FontStyle::BebasCaps, 22.0f * S,
            UI::RGBA(252, 254, 255, 255), UI::Align::Right, a);

        float rightX = cx + outerHalf + 42.0f * S;
        gfx.DrawCircle(rightX, rowCy, 11.0f * S, UI::RGBA(248, 250, 255, static_cast<uint8_t>(242 * a)), 20);
        gfx.DrawText("X", rightX, rowCy - 6.5f * S, UI::FontStyle::BebasCaps, 14.0f * S,
            UI::RGBA(14, 16, 20, static_cast<uint8_t>(255 * a)), UI::Align::Center, false);
        DrawGta6OutlinedText(liveActive ? "TURN OFF" : "MUTED", rightX + 18.0f * S, rowCy - 10.5f * S,
            UI::FontStyle::BebasCaps, 20.5f * S, UI::RGBA(248, 250, 255, 255), UI::Align::Left, a);

        float barY = rowCy + tileAct * 0.5f + 18.0f * S;
        float barW = 190.0f * S;
        float barH = 4.5f * S;
        gfx.DrawRoundedRect(cx - barW * 0.5f, barY - barH * 0.5f, barW, barH, barH * 0.5f,
            UI::RGBA(130, 138, 150, static_cast<uint8_t>(145 * a)), 6);
        float thumbW = std::max(14.0f * S, barW / static_cast<float>(kNumSt));
        float frac   = radioCarouselPos / static_cast<float>(std::max(1, kNumSt - 1));
        float thumbX = (cx - barW * 0.5f) + (barW - thumbW) * Clamp01(frac);
        gfx.DrawRoundedRect(thumbX, barY - barH * 0.5f, thumbW, barH, barH * 0.5f,
            UI::RGBA(252, 254, 255, static_cast<uint8_t>(250 * a)), 6);

        DrawGta6OutlinedText(s_stations[curIdx].name.c_str(), cx, barY + 12.0f * S, UI::FontStyle::BebasCaps, 25.0f * S,
            UI::RGBA(252, 254, 255, 255), UI::Align::Center, a);
    }

    // =========================================================================
    // 3. TOP-RIGHT: AUTHENTIC PRICEDOWN CASH & AMMO + STARS + WEAPON ICON
    // =========================================================================
    void DrawTopRightCluster(float S) {
        const float rightX = gfx.screenW - 30.0f * S;
        float curY = 24.0f * S;

        if (cashAlpha > 0.01f) {
            std::string cashStr = FormatCash(state.cash);
            const float fontSz     = 26.5f * S;
            const float circleR    = 13.0f * S;
            const float iconCx     = rightX - circleR;
            // Pricedown glyphs sit visually centered around curY + fontSz * 0.56f
            const float iconCy     = curY + fontSz * 0.56f;
            const float textRightX = iconCx - circleR - 9.0f * S;

            // Classic GTA IV green cash text centered cleanly alongside the green wallet badge!
            gfx.DrawText(cashStr, textRightX, curY, UI::FontStyle::GtaMoneyAmmo, fontSz,
                UI::RGBA(126, 224, 152, static_cast<uint8_t>(255 * cashAlpha)), UI::Align::Right, true);

            // Dark circular green wallet badge + top-right bright green arc accent!
            D3DCOLOR badgeBg = UI::RGBA(20, 24, 30, static_cast<uint8_t>(224 * cashAlpha));
            D3DCOLOR walletC = UI::RGBA(102, 224, 146, static_cast<uint8_t>(255 * cashAlpha));
            gfx.DrawCircle(iconCx, iconCy, circleR + 2.2f * S, UI::RGBA(102, 224, 146, static_cast<uint8_t>(26 * cashAlpha)), 24);
            gfx.DrawCircle(iconCx, iconCy, circleR, badgeBg, 24);
            gfx.DrawRingArc(iconCx, iconCy, circleR - 1.6f * S, circleR + 0.5f * S, -75.0f, 10.0f, walletC, 16);
            gfx.DrawWalletIcon(iconCx, iconCy, circleR * 1.12f, walletC, badgeBg);

            curY += 35.0f * S * cashAlpha;
        }

        if (cfg.showWantedStars && starsAlpha > 0.01f) {
            const int totalStars = 6;
            const float outerR = 13.0f * S;
            const float innerR = 5.6f * S;
            const float gap    = 31.0f * S;
            const float cy     = curY + 13.0f * S;
            bool flashRed      = (std::fmod(elapsedSec * 3.4f, 2.0f) < 1.0f);

            for (int i = 0; i < totalStars; ++i) {
                int starRank = totalStars - i;
                bool active  = (static_cast<uint32_t>(starRank) <= state.wantedLevel);
                float sx     = (rightX - outerR) - (totalStars - 1 - i) * gap;
                if (active) {
                    if (state.wantedEvading) {
                        // GTA 6 Evading / Searching outlined flashing stars!
                        float ePulse = 0.45f + 0.55f * (0.5f + 0.5f * std::sin(elapsedSec * 6.0f));
                        gfx.DrawStar(sx, cy, outerR, innerR,
                            UI::RGBA(175, 186, 202, static_cast<uint8_t>(145 * starsAlpha * ePulse)),
                            UI::RGBA(235, 242, 255, static_cast<uint8_t>(220 * starsAlpha * ePulse)), true);
                    } else {
                        D3DCOLOR glow = flashRed
                            ? UI::RGBA(255, 65, 95, static_cast<uint8_t>(55 * starsAlpha))
                            : UI::RGBA(65, 145, 255, static_cast<uint8_t>(55 * starsAlpha));
                        gfx.DrawCircle(sx, cy, outerR * 1.15f, glow, 20);
                        gfx.DrawStar(sx, cy, outerR, innerR,
                            UI::RGBA(254, 254, 255, static_cast<uint8_t>(255 * starsAlpha)),
                            UI::RGBA(14, 18, 24, static_cast<uint8_t>(235 * starsAlpha)), true);
                    }
                } else {
                    gfx.DrawStar(sx, cy, outerR, innerR,
                        UI::RGBA(95, 102, 114, static_cast<uint8_t>(115 * starsAlpha)),
                        UI::RGBA(14, 18, 24, static_cast<uint8_t>(120 * starsAlpha)), true);
                }
            }
            curY += 35.0f * S * starsAlpha;

            // v11: GTA 6 Circular Red Wanted Evidence Icons directly below Wanted Stars (Reference Image Style!)
            if (cfg.showHeatEvidence && state.wantedLevel > 0 && (heatEvidVehicle || heatEvidArmed || heatEvidVisualId)) {
                int icons[3]{};
                int iconCount = 0;
                if (heatEvidVisualId) icons[iconCount++] = 0; // Person silhouette (Visual ID)
                if (heatEvidArmed)    icons[iconCount++] = 1; // Pistol silhouette (Armed)
                if (heatEvidVehicle)  icons[iconCount++] = 2; // Car silhouette (Vehicle ID)

                const float badgeR   = 12.5f * S;
                const float badgeGap = 6.5f * S;
                const float badgeCy  = curY + badgeR + 2.0f * S;
                float cx = rightX - badgeR;

                for (int k = iconCount - 1; k >= 0; --k) {
                    bool isEvadingVisual = (icons[k] == 0 && state.wantedEvading);
                    D3DCOLOR fillCol = isEvadingVisual
                        ? UI::RGBA(42, 76, 134, static_cast<uint8_t>(230 * starsAlpha))
                        : UI::RGBA(192, 22, 34, static_cast<uint8_t>(244 * starsAlpha));
                    D3DCOLOR ringCol = UI::RGBA(252, 254, 255, static_cast<uint8_t>(242 * starsAlpha));
                    D3DCOLOR iconCol = UI::RGBA(254, 254, 255, static_cast<uint8_t>(255 * starsAlpha));

                    // Subtle dark drop shadow + crimson circle + crisp white border ring
                    gfx.DrawCircle(cx + 1.0f * S, badgeCy + 1.5f * S, badgeR + 1.0f * S,
                        UI::RGBA(0, 0, 0, static_cast<uint8_t>(110 * starsAlpha)), 24);
                    gfx.DrawCircle(cx, badgeCy, badgeR, fillCol, 24);
                    gfx.DrawRingArc(cx, badgeCy, badgeR - 1.6f * S, badgeR, 0.0f, 360.0f, ringCol, 28);

                    float iSz = badgeR * 1.28f;
                    if (icons[k] == 0) {
                        gfx.DrawPersonIcon(cx, badgeCy, iSz, iconCol);
                    } else if (icons[k] == 1) {
                        gfx.DrawPistolIcon(cx, badgeCy, iSz, iconCol);
                    } else {
                        gfx.DrawCarBodyIcon(cx, badgeCy, iSz, iconCol);
                    }
                    cx -= (badgeR * 2.0f + badgeGap);
                }
                curY += (badgeR * 2.0f + 9.0f * S) * starsAlpha;
            }
        }

        if (cfg.showWeaponTopRight && weaponAlpha > 0.01f) {
            float a = weaponAlpha;
            if (!IsMeleeWeapon(state.weaponId)) {
                uint32_t magSize = GetWeaponClipSize(state.weaponId);
                float ammoSz = 32.0f * S;
                if (magSize <= 1) {
                    char totBuf[16]{};
                    std::snprintf(totBuf, sizeof(totBuf), "%u", state.ammoTotal);
                    gfx.DrawText(totBuf, rightX, curY, UI::FontStyle::GtaMoneyAmmo, ammoSz,
                        UI::RGBA(255, 255, 255, static_cast<uint8_t>(255 * a)), UI::Align::Right, true);
                } else {
                    uint32_t reserve = (state.ammoTotal > state.ammoClip) ? (state.ammoTotal - state.ammoClip) : 0;
                    char clipBuf[16]{}, resBuf[16]{};
                    std::snprintf(clipBuf, sizeof(clipBuf), "%u", state.ammoClip);
                    std::snprintf(resBuf, sizeof(resBuf), "%u", reserve);
                    float resW = gfx.MeasureTextWidth(resBuf, UI::FontStyle::GtaMoneyAmmo, ammoSz);
                    gfx.DrawText(resBuf, rightX, curY, UI::FontStyle::GtaMoneyAmmo, ammoSz,
                        UI::RGBA(192, 200, 212, static_cast<uint8_t>(242 * a)), UI::Align::Right, true);
                    gfx.DrawText(clipBuf, rightX - resW - 10.0f * S, curY, UI::FontStyle::GtaMoneyAmmo, ammoSz,
                        UI::RGBA(255, 255, 255, static_cast<uint8_t>(255 * a)), UI::Align::Right, true);
                }
                curY += 36.0f * S;
            } else {
                gfx.DrawText(GetWeaponName(state.weaponId), rightX, curY + 2.0f * S, UI::FontStyle::BebasCaps, 20.0f * S,
                    UI::RGBA(240, 244, 252, static_cast<uint8_t>(240 * a)), UI::Align::Right, true);
                curY += 25.0f * S;
            }

            if (state.weaponId == 46) {
                gfx.DrawBrickIcon(rightX - 24.0f * S, curY + 20.0f * S, 36.0f * S,
                    UI::RGBA(235, 195, 165, static_cast<uint8_t>(250 * a)));
            } else {
                const UI::CachedTexture* icon = GetWeaponIcon(state.weaponId);
                if (icon) {
                    float iconBoxW = 114.0f * S;
                    float iconBoxH = 44.0f * S;
                    gfx.DrawImageFit(icon, rightX - iconBoxW, curY, iconBoxW, iconBoxH,
                        UI::RGBA(255, 255, 255, static_cast<uint8_t>(250 * a)), UI::Align::Right, true);
                }
            }
        }
    }

    // =========================================================================
    // 4. BOTTOM-LEFT: WIDER BORDERLESS ROUNDED MINIMAP + FLUSH-WIDTH CARDS
    //    Stacks cleanly upwards: GPS Nav -> Radio Now-Playing -> Vehicle / Area
    // =========================================================================
    // =========================================================================
    // FULL-SCREEN GTA 6 DIRECTIONAL RED/BLUE POLICE SIREN LIGHT-SOURCE AURA
    //   Projects soft, subtle radial light-source blooms along the screen edge
    //   in the general direction of nearby pursuing police units!
    // =========================================================================
    void DrawPoliceEdgeLightGlow(float S) {
        if (state.wantedLevel == 0 || policeUnitCount <= 0 || !gfx.device) return;
        const float W = gfx.screenW;
        const float H = gfx.screenH;
        const float halfW = W * 0.5f;
        const float halfH = H * 0.5f;

        auto drawRadialAura = [&](float cx, float cy, float radius, D3DCOLOR innerCol) {
            constexpr int kSegs = 32;
            UI::Vertex2D fan[kSegs + 2];
            D3DCOLOR outerCol = innerCol & 0x00FFFFFFu; // 0 alpha at perimeter
            fan[0] = { cx - 0.5f, cy - 0.5f, 0.0f, 1.0f, innerCol };
            for (int i = 0; i <= kSegs; ++i) {
                float ang = (static_cast<float>(i) / static_cast<float>(kSegs)) * (2.0f * UI::kPi);
                fan[i + 1] = {
                    cx + std::cos(ang) * radius - 0.5f,
                    cy + std::sin(ang) * radius - 0.5f,
                    0.0f, 1.0f, outerCol
                };
            }
            gfx.SetColorMode();
            gfx.device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN, kSegs, fan, sizeof(UI::Vertex2D));
        };

        // Smooth sinusoidal siren pulse (red <-> blue alternating smoothly like real lightbar!)
        float pulse = 0.5f + 0.5f * std::sin(elapsedSec * 7.8f);
        int drawn = 0;

        for (int i = 0; i < policeUnitCount && drawn < 5; ++i) {
            const auto& u = policeUnits[i];
            float rawProx = Clamp01(1.0f - (u.dist / 225.0f));
            if (rawProx <= 0.06f) continue;
            float prox = std::pow(rawProx, 0.72f);

            float dx = u.pos.x - state.pos.x;
            float dy = u.pos.y - state.pos.y;
            float worldBear = NormalizeDeg(std::atan2(dx, dy) * (180.0f / UI::kPi));
            float relDeg    = AngleDeltaDeg(worldBear, state.headingDeg); // 0=top, +90=right, +/-180=bottom, -90=left
            float rad       = relDeg * (UI::kPi / 180.0f);
            float dirX      =  std::sin(rad);
            float dirY      = -std::cos(rad); // screen Y-down

            // Ray-intersect from screen center to exact screen edge!
            float tx = (std::fabs(dirX) > 1e-4f) ? (halfW / std::fabs(dirX)) : 1e9f;
            float ty = (std::fabs(dirY) > 1e-4f) ? (halfH / std::fabs(dirY)) : 1e9f;
            float tEdge = std::min(tx, ty);
            float ex = halfW + dirX * tEdge;
            float ey = halfH + dirY * tEdge;

            // Alternate red/blue phase per unit so multiple nearby cops create rich red+blue lens bleed!
            float pUnit = ((i & 1) == 0) ? pulse : (1.0f - pulse);
            bool isRed  = (pUnit >= 0.5f);
            float flashInt = 0.55f + 0.45f * std::fabs(pUnit * 2.0f - 1.0f);

            // Compact, directional siren light-source bloom anchored cleanly to screen edges
            float strength = prox * flashInt;
            float outerR   = (120.0f + 65.0f * prox) * S;
            float coreR    = outerR * 0.44f;

            uint8_t aOuter = static_cast<uint8_t>(std::min(155.0f, 138.0f * strength));
            uint8_t aCore  = static_cast<uint8_t>(std::min(205.0f, 178.0f * strength));

            D3DCOLOR outerGlow = isRed ? UI::RGBA(255, 42, 68, aOuter)  : UI::RGBA(48, 138, 255, aOuter);
            D3DCOLOR coreGlow  = isRed ? UI::RGBA(255, 118, 136, aCore) : UI::RGBA(136, 202, 255, aCore);

            drawRadialAura(ex, ey, outerR, outerGlow);
            drawRadialAura(ex, ey, coreR,  coreGlow);
            ++drawn;
        }
    }

    void DrawAlignedRadarAndCards(float S) {
        float rx0, ry0, rw, rh;
        GetExactRadarPixelRect(S, rx0, ry0, rw, rh);

        const float cornerR = std::min(rw, rh) * 0.11f;

        // Live 3D Perspective Minimap (toggled with N, or auto-on for 9s on car entry; respects Day/Night!)
        const D3DCOLOR mapAccentCol = GetMinimapAccentColor();
        if (Is3DMinimapActive()) {
            SnapshotWorldMapForRender();
            BuildMapPoliceList();
            worldMap.RenderMinimap3D(gfx, rx0, ry0, rw, rh, cornerR,
                                     radarDayFactor > 0.5f, radarExpandEase > 0.5f, miniZoomOutEase, state.speedMs,
                                     state.pos.x, state.pos.y, state.headingDeg, state.charHeadingDeg,
                                     renderMapHasWp, renderMapWpX, renderMapWpY,
                                     renderMapGps, renderMapMarkers,
                                     state.wantedLevel, !cfg.hardcoreNoCopBlips,
                                     wantedZoneCenterX, wantedZoneCenterY, GetWantedSearchRadius(),
                                     renderMapCops, elapsedSec, mapAccentCol);
        }

        // Subtle translucent white iFruit logo watermark in top-left corner of minimap (2D & 3D)
        if (!cfg.iconsDir.empty()) {
            const UI::CachedTexture* ifruitTex = gfx.LoadImagePNG(cfg.iconsDir + "\\ifruit_logo.png");
            if (ifruitTex) {
                float logoSz = 22.0f * S;
                gfx.DrawImageFit(ifruitTex, rx0 + 9.0f * S, ry0 + 8.0f * S, logoSz, logoSz,
                    UI::RGBA(255, 255, 255, 76), UI::Align::Left, false);
            }
        }

        // Clean hairline frame adapting subtly to Day (white) vs Night (dark) minimap
        uint8_t brdA = static_cast<uint8_t>(68.0f + 26.0f * radarDayFactor);
        gfx.DrawRoundedRectOutline(rx0 - 0.8f * S, ry0 - 0.8f * S, rw + 1.6f * S, rh + 1.6f * S,
            cornerR, UI::RGBA(255, 255, 255, brdA), 1.3f * S, 10);

        // (Full-screen directional police siren edge glow is now rendered in DrawPoliceEdgeLightGlow!)

        // (Fuel gauge moved into the 3rd persistent progress circle in the vehicle status bar below!)

        // (Gas station & Personal Car markers are now real static native GTA IV map blips
        //  on BOTH the minimap and the pause-menu world map — zero floating drift!)

        // Clean Crisp Modern GTA 6 Vector Player Arrow + Pixel-Locked 4-Gap Waypoint Ring on 2D Minimap!
        if (!Is3DMinimapActive()) {
            // 4-gap segmented waypoint circle in active minimap theme color (shown BOTH up close AND when far on the edge!)
            if (lastWpBlipTick > 0 && (renderTick - lastWpBlipTick) <= 4) {
                float wx = std::max(rx0, std::min(rx0 + rw, capturedWpPxX));
                float wy = std::max(ry0, std::min(ry0 + rh, capturedWpPxY));
                bool onEdge = (wx <= rx0 + 8.0f * S || wx >= rx0 + rw - 8.0f * S ||
                               wy <= ry0 + 8.0f * S || wy >= ry0 + rh - 8.0f * S);
                float innerR = (onEdge ? 8.2f : 11.2f) * S;
                float outerR = (onEdge ? 10.4f : 13.6f) * S;
                const float kCenters[4] = { 0.0f, 90.0f, 180.0f, 270.0f };
                for (int k = 0; k < 4; ++k) {
                    float startD = kCenters[k] - 27.0f;
                    gfx.DrawRingArc(wx, wy, innerR - 1.2f * S, outerR + 1.2f * S, startD - 2.0f, 58.0f, UI::RGBA(8, 12, 16, 215), 14);
                    gfx.DrawRingArc(wx, wy, innerR, outerR, startD, 54.0f, mapAccentCol, 14);
                }
                if (onEdge) {
                    gfx.DrawCircle(wx, wy, 3.6f * S, UI::RGBA(10, 12, 16, 235), 12);
                    gfx.DrawCircle(wx, wy, 2.3f * S, mapAccentCol, 12);
                }
            }
            if (cfg.showCustomArrow) {
                float arrowCx = rx0 + rw * 0.5f;
                float arrowCy = ry0 + rh * 0.5f;
                float arrowSz = (12.8f + 2.2f * radarExpandEase) * S;
                float arrowDeg = 0.0f;
                if (lastArrowTick > 0 && (renderTick - lastArrowTick) <= 8) {
                    // Use GTA IV CRadar's exact live radar-relative angle (radians -> degrees)
                    arrowDeg = -capturedArrowRad * (180.0f / UI::kPi);
                } else {
                    // Exact fallback: ped/vehicle heading relative to camera forward
                    arrowDeg = AngleDeltaDeg(state.charHeadingDeg, state.headingDeg);
                }
                gfx.DrawPlayerArrow(arrowCx, arrowCy, arrowSz, arrowDeg, radarDayFactor > 0.5f);
            }
        }

        if (state.inVehicle && state.gps.active && state.gps.totalRouteDist > 1.0f) {
            std::string distStr = FormatDistance(state.gps.totalRouteDist, cfg.useMph);
            gfx.DrawText(distStr, rx0 + 11.0f * S, ry0 + rh - 24.0f * S, UI::FontStyle::Coolvetica, 14.5f * S,
                UI::RGBA(248, 250, 255, 248), UI::Align::Left, true);
        }

        // Clean In-Game Clock tucked at Top-Right of Minimap (NO pill bg, NO icon!)
        if (cfg.showClockPill) {
            char timeBuf[24]{};
            if (cfg.clock24Hour) {
                std::snprintf(timeBuf, sizeof(timeBuf), "%02d:%02d", state.clockHour, state.clockMin);
            } else {
                int h12 = state.clockHour % 12;
                if (h12 == 0) h12 = 12;
                const char* ampm = (state.clockHour >= 12) ? "PM" : "AM";
                std::snprintf(timeBuf, sizeof(timeBuf), "%d:%02d %s", h12, state.clockMin, ampm);
            }
            float cFontSz = 14.5f * S;
            gfx.DrawText(timeBuf, rx0 + rw - 9.0f * S, ry0 + 7.5f * S,
                UI::FontStyle::CoolveticaBold, cFontSz, UI::RGBA(250, 252, 255, 250), UI::Align::Right, true);
        }

        // v12: Circular Speedometer Ring to the right of the Minimap (matches Engine/Body/Fuel rings, slightly bigger!)
        if (cfg.showSpeedometer && fuelGaugeAlpha > 0.01f) {
            float sa     = fuelGaugeAlpha;
            float outerR = 33.0f * S;
            float innerR = 27.5f * S;
            float spCx   = rx0 + rw + 14.0f * S + outerR;
            float spCy   = ry0 + rh - outerR - 2.0f * S;
            float maxSpd = cfg.useMph ? 140.0f : 225.0f;
            float frac   = Clamp01(animSpeedDisplay / maxSpd);

            D3DCOLOR arcCol = UI::RGBA(54, 230, 174, static_cast<uint8_t>(248 * sa));
            if (frac > 0.80f)      arcCol = UI::RGBA(248, 92, 112, static_cast<uint8_t>(252 * sa));
            else if (frac > 0.56f) arcCol = UI::RGBA(250, 195, 65, static_cast<uint8_t>(248 * sa));

            gfx.DrawCircle(spCx, spCy, outerR + 1.2f * S, UI::RGBA(8, 10, 16, static_cast<uint8_t>(205 * sa)), 36);
            gfx.DrawCircle(spCx, spCy, outerR, UI::RGBA(14, 18, 24, static_cast<uint8_t>(224 * sa)), 36);
            // 270-degree gauge track (135 deg bottom-left clockwise to 405 deg bottom-right)
            gfx.DrawRingArc(spCx, spCy, innerR, outerR, 135.0f, 270.0f,
                UI::RGBA(255, 255, 255, static_cast<uint8_t>(36 * sa)), 48);
            if (frac > 0.005f) {
                gfx.DrawRingArc(spCx, spCy, innerR, outerR, 135.0f, 270.0f * frac, arcCol, 48);
            }

            char spdBuf[16]{};
            std::snprintf(spdBuf, sizeof(spdBuf), "%d", static_cast<int>(std::round(animSpeedDisplay)));
            gfx.DrawText(spdBuf, spCx, spCy - 16.5f * S, UI::FontStyle::BebasCaps, 28.0f * S,
                UI::RGBA(252, 254, 255, static_cast<uint8_t>(255 * sa)), UI::Align::Center, false);
            gfx.DrawText(cfg.useMph ? "MPH" : "KM/H", spCx, spCy + 9.5f * S, UI::FontStyle::CoolveticaBold, 9.5f * S,
                UI::RGBA(168, 180, 198, static_cast<uint8_t>(232 * sa)), UI::Align::Center, false);

            // Subtle Road Condition micro-pill tucked directly above Speedometer during Rain/Storm!
            if (cfg.enableWeatherAlerts && (currentWeather == 4 || currentWeather == 5 || currentWeather == 7)) {
                bool isStorm = (currentWeather == 7);
                const char* rcTag = isStorm ? "STORM" : "WET";
                D3DCOLOR rcCol = isStorm ? UI::RGBA(252, 195, 65, static_cast<uint8_t>(250 * sa))
                                         : UI::RGBA(106, 206, 255, static_cast<uint8_t>(250 * sa));
                float pw = 48.0f * S, ph = 17.0f * S;
                float px = spCx - pw * 0.5f;
                float py = spCy - outerR - ph - 6.0f * S;
                gfx.DrawRoundedRect(px, py, pw, ph, ph * 0.5f, UI::RGBA(14, 18, 24, static_cast<uint8_t>(215 * sa)), 8);
                gfx.DrawRoundedRectOutline(px, py, pw, ph, ph * 0.5f, UI::WithAlpha(rcCol, 0.7f), 1.0f * S, 8);
                gfx.DrawText(rcTag, spCx, py + 2.5f * S, UI::FontStyle::BebasCaps, 12.0f * S, rcCol, UI::Align::Center, false);
            }
        }

        const float cardGap = 5.0f * S;
        const float cardR   = 10.0f * S;
        const float cardW   = rw;
        float stackTopY     = ry0;

        // A. TURN-BY-TURN GPS NAVIGATION CARD (VEHICLE ONLY! Theme-matched: GTA 4 Aqua, GTA 6 Pink, etc.)
        D3DCOLOR navPanelCol  = GetMinimapNavPanelColor();
        D3DCOLOR navAccentCol = mapAccentCol;

        if (gpsCardAlpha > 0.01f) {
            float a = gpsCardAlpha;
            const float gpsH = 52.0f * S;
            const float gpsY = stackTopY - cardGap - gpsH;
            stackTopY = gpsY;

            gfx.DrawRoundedRect(rx0, gpsY, cardW, gpsH, cardR, UI::WithAlpha(navPanelCol, a), 10);

            float boxW = gpsH;
            float boxX = rx0 + cardW - boxW;
            gfx.DrawRoundedRect4(boxX, gpsY, boxW, gpsH, 0.0f, cardR, cardR, 0.0f,
                UI::WithAlpha(navAccentCol, a), 10);
            gfx.DrawTurnArrow(boxX + boxW * 0.5f, gpsY + gpsH * 0.5f, 26.0f * S, state.gps.turnType,
                UI::RGBA(14, 18, 22, static_cast<uint8_t>(250 * a)));

            gfx.DrawRoundedRectOutline(rx0, gpsY, cardW, gpsH, cardR,
                UI::RGBA(255, 255, 255, static_cast<uint8_t>(52 * a)), 1.1f * S, 10);

            gfx.DrawText(state.gps.instruction, rx0 + 12.0f * S, gpsY + 6.5f * S, UI::FontStyle::CoolveticaBold, 18.0f * S,
                UI::RGBA(252, 254, 255, static_cast<uint8_t>(255 * a)), UI::Align::Left, false);
            std::string turnDist = (state.gps.turnType == UI::TurnType::UTurn && state.gps.distToTurnM < 5.0f)
                ? "Now"
                : FormatDistance(state.gps.distToTurnM, cfg.useMph);
            gfx.DrawText(turnDist, rx0 + 12.0f * S, gpsY + 28.5f * S, UI::FontStyle::Coolvetica, 14.5f * S,
                UI::RGBA(212, 218, 232, static_cast<uint8_t>(240 * a)), UI::Align::Left, false);
        }

        // B. STANDALONE RADIO STATION + SONG + ARTIST CARD (with native colored station logo!)
        if (radioCardAlpha > 0.01f) {
            float a = radioCardAlpha;
            const float radH = 66.0f * S;
            const float radY = stackTopY - cardGap - radH;
            stackTopY = radY;

            gfx.DrawRoundedRect(rx0, radY, cardW, radH, cardR, UI::WithAlpha(navPanelCol, a), 10);
            gfx.DrawRoundedRectOutline(rx0, radY, cardW, radH, cardR,
                UI::RGBA(255, 255, 255, static_cast<uint8_t>(48 * a)), 1.1f * S, 10);

            // Native colored Radio Station Logo inside sleek rounded badge on the left
            float logoPad = 7.0f * S;
            float logoW   = 56.0f * S;
            float logoH   = radH - logoPad * 2.0f;
            float logoX   = rx0 + logoPad;
            float logoY   = radY + logoPad;
            gfx.DrawRoundedRect(logoX, logoY, logoW, logoH, 7.0f * S,
                UI::RGBA(10, 14, 20, static_cast<uint8_t>(215 * a)), 8);

            const UI::CachedTexture* radioTex = GetRadioIcon(state.radio.iconFile);
            if (radioTex) {
                gfx.DrawImageFit(radioTex, logoX + 3.0f * S, logoY + 3.0f * S, logoW - 6.0f * S, logoH - 6.0f * S,
                    UI::RGBA(255, 255, 255, static_cast<uint8_t>(255 * a)), UI::Align::Center, false);
            } else {
                gfx.DrawText("FM", logoX + logoW * 0.5f, logoY + logoH * 0.5f - 9.0f * S, UI::FontStyle::BebasCaps, 20.0f * S,
                    UI::RGBA(54, 230, 174, static_cast<uint8_t>(240 * a)), UI::Align::Center, false);
            }

            // Tiny animated 3-bar equalizer on top-right corner of radio card
            float eqRight = rx0 + cardW - 11.0f * S;
            float eqBot   = radY + 21.0f * S;
            for (int b = 0; b < 3; ++b) {
                float hNorm = 0.28f + 0.72f * (0.5f + 0.5f * std::sin(elapsedSec * (7.5f + b * 2.4f) + b * 1.7f));
                float bh = (11.0f * S) * hNorm;
                float bx = eqRight - (2 - b) * 4.2f * S - 2.4f * S;
                gfx.DrawRect(bx, eqBot - bh, 2.4f * S, bh,
                    UI::RGBA(54, 230, 174, static_cast<uint8_t>(230 * a)));
            }

            float textX = logoX + logoW + 10.0f * S;
            std::string stLine   = TruncateWithEllipsis(state.radio.stationName, 22);
            std::string songLine = !state.radio.songTitle.empty()
                ? TruncateWithEllipsis(state.radio.songTitle, 24)
                : (state.radio.retuning ? "Tuning..." : "On Air");
            std::string artLine  = !state.radio.artistName.empty()
                ? TruncateWithEllipsis(state.radio.artistName, 26)
                : (!state.radio.songTitle.empty() ? "Liberty City Radio" : "Live Broadcast");

            gfx.DrawText(stLine, textX, radY + 6.5f * S, UI::FontStyle::BebasCaps, 14.5f * S,
                UI::WithAlpha(navAccentCol, a), UI::Align::Left, false);
            gfx.DrawText(songLine, textX, radY + 23.5f * S, UI::FontStyle::CoolveticaBold, 16.5f * S,
                UI::RGBA(252, 254, 255, static_cast<uint8_t>(255 * a)), UI::Align::Left, false);
            gfx.DrawText(artLine, textX, radY + 44.0f * S, UI::FontStyle::Coolvetica, 13.5f * S,
                UI::RGBA(182, 194, 210, static_cast<uint8_t>(235 * a)), UI::Align::Left, false);
        }

        // C. VEHICLE STATUS CIRCLES (Engine, Body, Fuel) — Persistent OR Auto-Hide (Settings Toggle; H reveals!)
        if (vehStatusAlpha > 0.01f || vehCardAlpha > 0.01f) {
            float ringA = std::max(vehStatusAlpha, vehCardAlpha);
            float nameA = vehCardAlpha;
            const float circlesH = 42.0f * S;
            const float headerH  = 56.0f * S * nameA;
            const float vehH     = circlesH + headerH;
            const float vehY     = stackTopY - cardGap - vehH;
            stackTopY = vehY;

            // Background card smoothly fades with the vehicle name; when name fades out,
            // the 3 circular rings stay cleanly visible with their own dark circular glass backings!
            if (nameA > 0.01f) {
                gfx.DrawRoundedRect(rx0, vehY, cardW, vehH, cardR, UI::WithAlpha(navPanelCol, nameA), 10);
                gfx.DrawRoundedRectOutline(rx0, vehY, cardW, vehH, cardR,
                    UI::RGBA(255, 255, 255, static_cast<uint8_t>(48 * nameA)), 1.1f * S, 10);

                float cx = rx0 + cardW * 0.5f;
                bool isPersonal = (cfg.enablePersonalCar && currentVehHandle != 0 && currentVehHandle == personalVehHandle);
                gfx.DrawText(state.vehicleMake, cx, vehY + 6.0f * S, UI::FontStyle::BebasCaps, 14.5f * S,
                    isPersonal ? UI::RGBA(88, 224, 255, static_cast<uint8_t>(240 * nameA))
                               : UI::RGBA(175, 186, 202, static_cast<uint8_t>(232 * nameA)), UI::Align::Center, false);
                std::string vName = isPersonal ? ("NIKO'S " + state.vehicleName) : state.vehicleName;
                if (vName.size() > 21) vName = vName.substr(0, 20) + ".";
                gfx.DrawText(vName, cx, vehY + 22.0f * S, UI::FontStyle::BebasCaps, 28.0f * S,
                    UI::RGBA(252, 254, 255, static_cast<uint8_t>(255 * nameA)), UI::Align::Center, false);

                float divY = vehY + 54.0f * S;
                gfx.DrawRect(rx0 + 14.0f * S, divY, cardW - 28.0f * S, 1.0f * S,
                    UI::RGBA(255, 255, 255, static_cast<uint8_t>(30 * nameA)));
            }

            float cx    = rx0 + cardW * 0.5f;
            float rowCy = vehY + headerH + circlesH * 0.5f;
            auto healthCol = [&](float v, bool pulseLow) -> D3DCOLOR {
                if (pulseLow && v < 0.16f) {
                    float fp = 0.5f + 0.5f * std::sin(elapsedSec * 9.0f);
                    return UI::RGBA(255, static_cast<uint8_t>(68 + 45 * fp), static_cast<uint8_t>(84 + 35 * fp), static_cast<uint8_t>(255 * ringA));
                }
                if (v > 0.60f) return UI::RGBA(54, 230, 174, static_cast<uint8_t>(248 * ringA));
                if (v > 0.30f) return UI::RGBA(250, 195, 65, static_cast<uint8_t>(248 * ringA));
                return UI::RGBA(248, 92, 112, static_cast<uint8_t>(252 * ringA));
            };
            auto drawIconRing = [&](float gx, float val, int iconKind) {
                float outerR = 15.5f * S, innerR = 12.2f * S;
                D3DCOLOR hc = healthCol(val, iconKind == 2);
                gfx.DrawCircle(gx, rowCy, outerR + 1.0f * S, UI::RGBA(8, 10, 16, static_cast<uint8_t>(205 * ringA)), 28);
                gfx.DrawCircle(gx, rowCy, outerR, UI::RGBA(14, 18, 24, static_cast<uint8_t>(220 * ringA)), 28);
                gfx.DrawRingArc(gx, rowCy, innerR, outerR, 0.0f, 360.0f,
                    UI::RGBA(255, 255, 255, static_cast<uint8_t>(36 * ringA)), 32);
                gfx.DrawRingArc(gx, rowCy, innerR, outerR, -90.0f, 360.0f * Clamp01(val), hc, 32);
                if (iconKind == 0) {
                    gfx.DrawEngineIcon(gx, rowCy, 15.5f * S, hc);
                } else if (iconKind == 1) {
                    gfx.DrawCarBodyIcon(gx, rowCy, 16.0f * S, hc);
                } else {
                    gfx.DrawFuelPumpIcon(gx, rowCy, 14.5f * S, hc);
                }
            };

            if (cfg.enableFuelSystem) {
                drawIconRing(cx - 42.0f * S, state.engineHealthNorm, 0);
                drawIconRing(cx,             state.bodyHealthNorm,   1);
                drawIconRing(cx + 42.0f * S, animFuel,               2);
            } else {
                drawIconRing(cx - 24.0f * S, state.engineHealthNorm, 0);
                drawIconRing(cx + 24.0f * S, state.bodyHealthNorm,   1);
            }
        }
        // D. STANDALONE AREA / STREET CARD (Bebas Neue ALL CAPS, flush width = rw!)
        else if (areaCardAlpha > 0.01f) {
            float a = areaCardAlpha;
            const float cardH = 62.0f * S;
            const float cardY = stackTopY - cardGap - cardH;

            gfx.DrawRoundedRect(rx0, cardY, cardW, cardH, cardR, UI::WithAlpha(navPanelCol, a), 10);
            gfx.DrawRoundedRectOutline(rx0, cardY, cardW, cardH, cardR,
                UI::RGBA(255, 255, 255, static_cast<uint8_t>(48 * a)), 1.1f * S, 10);

            std::string areaLine   = !state.zoneName.empty() ? state.zoneName : "LIBERTY CITY";
            std::string streetLine = !state.streetName.empty() ? state.streetName : "FREE ROAM";
            if (areaLine.size() > 20)   areaLine   = areaLine.substr(0, 19) + ".";
            if (streetLine.size() > 26) streetLine = streetLine.substr(0, 24) + "..";

            gfx.DrawText(streetLine, rx0 + 14.0f * S, cardY + 7.5f * S, UI::FontStyle::BebasCaps, 15.5f * S,
                UI::RGBA(175, 188, 206, static_cast<uint8_t>(235 * a)), UI::Align::Left, false);
            gfx.DrawText(areaLine, rx0 + 14.0f * S, cardY + 24.5f * S, UI::FontStyle::BebasCaps, 28.0f * S,
                UI::RGBA(252, 254, 255, static_cast<uint8_t>(255 * a)), UI::Align::Left, false);
            stackTopY = cardY;
        }

        // E. PHONE-STYLE WEATHER ALERT NOTIFICATION ABOVE MINIMAP!
        if (weatherNotifAlpha > 0.01f) {
            float wa = weatherNotifAlpha;
            bool isStorm = (currentWeather == 7);
            bool isFog   = (currentWeather == 6);
            const char* wTitle = isStorm ? "Storm Warning — Slippery Roads"
                               : isFog   ? "Dense Fog — Low Visibility"
                                         : "Wet Roads — Reduced Grip";
            const char* wSub   = isStorm ? "Heavy rain & lightning in Liberty City"
                               : isFog   ? "Reduced sightlines across the city"
                                         : "Allow extra braking distance";
            D3DCOLOR appBg = isStorm ? UI::RGBA(245, 168, 38, static_cast<uint8_t>(240 * wa))
                           : isFog   ? UI::RGBA(130, 152, 176, static_cast<uint8_t>(235 * wa))
                                     : UI::RGBA(42, 146, 244, static_cast<uint8_t>(240 * wa));

            const float notifH = 58.0f * S;
            const float notifY = stackTopY - cardGap - notifH - (1.0f - wa) * 10.0f * S;
            stackTopY = notifY;

            // iOS / GTA 6 Frosted Phone Notification Banner
            gfx.DrawRoundedRect(rx0, notifY, cardW, notifH, 12.0f * S,
                UI::RGBA(20, 24, 32, static_cast<uint8_t>(236 * wa)), 10);
            gfx.DrawRoundedRectOutline(rx0, notifY, cardW, notifH, 12.0f * S,
                UI::RGBA(255, 255, 255, static_cast<uint8_t>(55 * wa)), 1.1f * S, 10);

            // Rounded App Icon Square on left
            float icSz = 36.0f * S;
            float icX  = rx0 + 11.0f * S;
            float icY  = notifY + (notifH - icSz) * 0.5f;
            gfx.DrawRoundedRect(icX, icY, icSz, icSz, 9.0f * S, appBg, 8);
            gfx.DrawWeatherCloudIcon(icX + icSz * 0.5f, icY + icSz * 0.46f, icSz * 0.68f,
                UI::RGBA(255, 255, 255, static_cast<uint8_t>(255 * wa)), isStorm);

            // Notification Header ("WEATHER" + "now") + Title + Subtitle
            float tx = icX + icSz + 10.0f * S;
            gfx.DrawText("WEATHER ALERT", tx, notifY + 6.5f * S, UI::FontStyle::BebasCaps, 12.0f * S,
                UI::RGBA(164, 180, 200, static_cast<uint8_t>(230 * wa)), UI::Align::Left, false);
            gfx.DrawText("now", rx0 + cardW - 12.0f * S, notifY + 6.5f * S, UI::FontStyle::Coolvetica, 11.0f * S,
                UI::RGBA(146, 160, 178, static_cast<uint8_t>(210 * wa)), UI::Align::Right, false);
            gfx.DrawText(TruncateWithEllipsis(wTitle, 30), tx, notifY + 20.5f * S, UI::FontStyle::CoolveticaBold, 14.0f * S,
                UI::RGBA(252, 254, 255, static_cast<uint8_t>(255 * wa)), UI::Align::Left, false);
            gfx.DrawText(TruncateWithEllipsis(wSub, 34), tx, notifY + 38.0f * S, UI::FontStyle::Coolvetica, 12.0f * S,
                UI::RGBA(186, 198, 214, static_cast<uint8_t>(235 * wa)), UI::Align::Left, false);
        }
    }

    // =========================================================================
    // GTA 6 BORDERLESS 3D CONTEXTUAL WORLD PROMPTS (No glass box! Crisp circle keycap + outlined text + linked nodes!)
    // =========================================================================
    void DrawGta6OutlinedText(const char* text, float x, float y, UI::FontStyle style, float size,
                              D3DCOLOR col, UI::Align align, float alpha = 1.0f) {
        D3DCOLOR outCol = UI::RGBA(10, 12, 16, static_cast<uint8_t>(235 * alpha));
        float o = std::max(1.2f, size * 0.055f);
        gfx.DrawText(text, x - o, y,     style, size, outCol, align, false);
        gfx.DrawText(text, x + o, y,     style, size, outCol, align, false);
        gfx.DrawText(text, x,     y - o, style, size, outCol, align, false);
        gfx.DrawText(text, x,     y + o, style, size, outCol, align, false);
        gfx.DrawText(text, x,     y,     style, size, UI::WithAlpha(col, alpha), align, false);
    }

    void DrawGta6KeyCircle(float cx, float cy, float r, const char* keyChar, float holdProgress,
                           bool activeGreen, float alpha = 1.0f) {
        D3DCOLOR darkRim  = UI::RGBA(12, 14, 18, static_cast<uint8_t>(240 * alpha));
        D3DCOLOR fillCol  = activeGreen
            ? UI::RGBA(96, 242, 182, static_cast<uint8_t>(248 * alpha))
            : UI::RGBA(228, 232, 238, static_cast<uint8_t>(242 * alpha));
        D3DCOLOR innerRim = UI::RGBA(16, 18, 22, static_cast<uint8_t>(215 * alpha));

        gfx.DrawCircle(cx, cy, r + 2.0f, darkRim, 26);
        gfx.DrawCircle(cx, cy, r, fillCol, 26);
        gfx.DrawRingArc(cx, cy, r - 3.2f, r - 1.4f, 0.0f, 360.0f, innerRim, 28);

        if (holdProgress > 0.01f) {
            D3DCOLOR arcCol = activeGreen
                ? UI::RGBA(72, 248, 178, static_cast<uint8_t>(255 * alpha))
                : UI::RGBA(255, 255, 255, static_cast<uint8_t>(255 * alpha));
            gfx.DrawRingArc(cx, cy, r + 0.4f, r + 3.0f, -90.0f, 360.0f * Clamp01(holdProgress), arcCol, 32);
        }

        float fs = r * 1.15f;
        gfx.DrawText(keyChar, cx, cy - fs * 0.50f, UI::FontStyle::BebasCaps, fs,
            UI::RGBA(14, 16, 20, static_cast<uint8_t>(255 * alpha)), UI::Align::Center, false);
    }

    void DrawGta6SinglePrompt(float sx, float sy, float S, const char* keyChar, const char* label,
                              float holdProgress = 0.0f, bool showExpandDots = false, bool activeGreen = false, float alpha = 1.0f) {
        float r = 14.5f * S;
        DrawGta6KeyCircle(sx, sy, r, keyChar, holdProgress, activeGreen, alpha);

        float textX = sx + r + 11.0f * S;
        if (showExpandDots) {
            float dr = 11.0f * S;
            float dx = sx + r + 7.0f * S + dr;
            gfx.DrawCircle(dx, sy, dr + 1.8f * S, UI::RGBA(12, 14, 18, static_cast<uint8_t>(235 * alpha)), 22);
            gfx.DrawCircle(dx, sy, dr, UI::RGBA(56, 60, 68, static_cast<uint8_t>(232 * alpha)), 22);
            float dotR = 2.0f * S;
            D3DCOLOR dotCol = UI::RGBA(248, 250, 255, static_cast<uint8_t>(248 * alpha));
            gfx.DrawCircle(dx, sy - 4.8f * S, dotR, dotCol, 10);
            gfx.DrawCircle(dx, sy,            dotR, dotCol, 10);
            gfx.DrawCircle(dx, sy + 4.8f * S, dotR, dotCol, 10);
            textX = dx + dr + 10.0f * S;
        }

        float fs = 23.0f * S;
        D3DCOLOR txtCol = activeGreen ? UI::RGBA(116, 248, 194, 255) : UI::RGBA(252, 254, 255, 255);
        DrawGta6OutlinedText(label, textX, sy - fs * 0.50f, UI::FontStyle::BebasCaps, fs, txtCol, UI::Align::Left, alpha);
    }

    void DrawGta6NodeMenuPrompt(float sx, float sy, float S, const char* keyChar,
                                const char* const* labels, int count, int selectedIdx,
                                float holdProgress = 0.0f, bool activeGreen = false, float alpha = 1.0f) {
        if (count <= 0) return;
        float stepY = 36.0f * S;
        float rSel  = 14.5f * S;
        float rDot  = 7.2f * S;

        if (count > 1) {
            float y0 = sy;
            float y1 = sy + static_cast<float>(count - 1) * stepY;
            float stemW = 3.2f * S;
            gfx.DrawRect(sx - (stemW + 2.4f * S) * 0.5f, y0, stemW + 2.4f * S, y1 - y0,
                UI::RGBA(12, 14, 18, static_cast<uint8_t>(235 * alpha)));
            gfx.DrawRect(sx - stemW * 0.5f, y0, stemW, y1 - y0,
                UI::RGBA(218, 224, 232, static_cast<uint8_t>(235 * alpha)));
        }

        float textX = sx + rSel + 12.0f * S;
        for (int i = 0; i < count; ++i) {
            float ny = sy + static_cast<float>(i) * stepY;
            bool sel = (i == selectedIdx);
            if (sel) {
                DrawGta6KeyCircle(sx, ny, rSel, keyChar, holdProgress, activeGreen, alpha);
                float fs = 23.5f * S;
                D3DCOLOR col = activeGreen ? UI::RGBA(116, 248, 194, 255) : UI::RGBA(252, 254, 255, 255);
                DrawGta6OutlinedText(labels[i], textX, ny - fs * 0.50f, UI::FontStyle::BebasCaps, fs, col, UI::Align::Left, alpha);
            } else {
                gfx.DrawCircle(sx, ny, rDot + 2.0f * S, UI::RGBA(12, 14, 18, static_cast<uint8_t>(235 * alpha)), 18);
                gfx.DrawCircle(sx, ny, rDot, UI::RGBA(146, 152, 162, static_cast<uint8_t>(235 * alpha)), 18);
                float fs = 21.0f * S;
                DrawGta6OutlinedText(labels[i], textX, ny - fs * 0.50f, UI::FontStyle::BebasCaps, fs,
                    UI::RGBA(198, 204, 214, 255), UI::Align::Left, alpha * 0.92f);
            }
        }
    }

    // =========================================================================
    // v11: CONTEXTUAL REFUEL PROMPT, OUT-OF-FUEL WARNING, & VEHICLE SWAP TOAST
    // =========================================================================
    void DrawHealEdgeGlow(float S) {
        float maxT = healGlowIsTrauma ? 1.25f : 1.15f;
        float p    = 1.0f - Clamp01(healGlowTimer / maxT); // 0 -> 1
        float blink = std::sin(p * UI::kPi * 2.0f);
        blink = blink * blink;
        float fade  = (1.0f - p * 0.72f);
        float alpha = Clamp01((0.28f + 0.72f * blink) * fade) * (healGlowIsTrauma ? 0.56f : 0.45f);
        uint8_t aEdge = static_cast<uint8_t>(255.0f * alpha);
        D3DCOLOR cEdge = healGlowIsTrauma
            ? UI::RGBA(88, 248, 178, aEdge)
            : UI::RGBA(96, 238, 168, aEdge);
        D3DCOLOR cZero = UI::RGBA(88, 248, 178, 0);
        float bandH = 92.0f * S;
        float bandW = 108.0f * S;
        gfx.DrawGradientRectV(0.0f, 0.0f, gfx.screenW, bandH, cEdge, cZero);
        gfx.DrawGradientRectV(0.0f, gfx.screenH - bandH, gfx.screenW, bandH, cZero, cEdge);
        gfx.DrawGradientRectH(0.0f, 0.0f, bandW, gfx.screenH, cEdge, cZero);
        gfx.DrawGradientRectH(gfx.screenW - bandW, 0.0f, bandW, gfx.screenH, cZero, cEdge);
    }

    void DrawRefuelAndSwapPrompts(float S) {
        const float cx = gfx.screenW * 0.5f;
        // (All toast & vehicle swap alerts now render cleanly in the GTA 6 right-side feed!)

        // 2) Gas Station GTA 6 Borderless 3D Floating SERVICES -> REFILL / REPAIR Prompt (anchored right on your car's fuel tank / pump!)
        if (cfg.enableFuelSystem && state.inVehicle && nearGasStation && state.speedMs < 5.5f) {
            float sx = gfx.screenW * 0.58f;
            float sy = gfx.screenH * 0.50f;
            float dep = 0.0f;
            // Anchor right beside the car's rear-quarter / fuel tank area so it's always right next to the pump you pulled up to!
            float carRad = state.charHeadingDeg * (UI::kPi / 180.0f);
            float sideX = std::cos(carRad), sideY = std::sin(carRad);
            GTA4::Vec3 tankAnchor{ state.pos.x + sideX * 1.15f, state.pos.y + sideY * 1.15f, state.pos.z + 0.55f };
            if (ProjectWorldToScreen(tankAnchor, sx, sy, dep) && dep > 0.4f && dep < 25.0f) {
                sx = std::max(120.0f * S, std::min(gfx.screenW - 240.0f * S, sx));
                sy = std::max(140.0f * S, std::min(gfx.screenH - 180.0f * S, sy));
            } else {
                sx = gfx.screenW * 0.58f;
                sy = gfx.screenH * 0.50f;
            }

            if (!gasServicesOpen) {
                DrawGta6SinglePrompt(sx, sy, S, "E", "SERVICES", 0.0f, true, false, 1.0f);
            } else {
                char refillBuf[48]{}, repairBuf[48]{};
                if (isRefueling) {
                    std::snprintf(refillBuf, sizeof(refillBuf), "REFILLING %d%%", static_cast<int>(std::round(currentFuelNorm * 100.0f)));
                } else if (currentFuelNorm >= 0.995f) {
                    std::snprintf(refillBuf, sizeof(refillBuf), "REFILL (FULL)");
                } else {
                    int estFuel = std::max(1, static_cast<int>(std::round((1.0f - currentFuelNorm) * 90.0f)));
                    std::snprintf(refillBuf, sizeof(refillBuf), "REFILL  $%d", estFuel);
                }

                float worstHp = std::min(state.engineHealthNorm, state.bodyHealthNorm);
                if (worstHp >= 0.995f) {
                    std::snprintf(repairBuf, sizeof(repairBuf), "REPAIR (OK)");
                } else {
                    int estRep = std::max(50, static_cast<int>(std::round((1.0f - worstHp) * 180.0f)));
                    std::snprintf(repairBuf, sizeof(repairBuf), "REPAIR  $%d", estRep);
                }

                const char* items[2] = { refillBuf, repairBuf };
                float prog = isRefueling ? Clamp01(animFuel) : 0.0f;
                DrawGta6NodeMenuPrompt(sx, sy, S, "E", items, 2, gasServiceIdx, prog, isRefueling, 1.0f);
            }
        } else if (cfg.enableTrunkStash && !state.inVehicle && nearCarTrunk && !npcTargetActive) {
            // 2b) Personal Car Trunk Weapon Stash — GTA 6 Borderless 3D Prompt right on the trunk!
            float sx = gfx.screenW * 0.56f, sy = gfx.screenH * 0.54f, dep = 0.0f;
            if (ProjectWorldToScreen(trunkPromptPos, sx, sy, dep) && dep > 0.3f && dep < 15.0f) {
                sx = std::max(100.0f * S, std::min(gfx.screenW - 240.0f * S, sx));
                sy = std::max(120.0f * S, std::min(gfx.screenH - 160.0f * S, sy));
            }
            if (!lastVehTrunkOpen) {
                DrawGta6SinglePrompt(sx, sy, S, "E", "OPEN TRUNK", 0.0f, true, false, 1.0f);
            } else {
                char longBuf[56]{}, sideBuf[56]{};
                if (trunkLongArmId == 0) {
                    if (IsLongArmWeapon(state.weaponId)) std::snprintf(longBuf, sizeof(longBuf), "STASH %s", ShortWeaponName(state.weaponId));
                    else                                 std::snprintf(longBuf, sizeof(longBuf), "LONG ARM (EMPTY)");
                } else {
                    if (IsLongArmWeapon(state.weaponId) && state.weaponId != trunkLongArmId)
                        std::snprintf(longBuf, sizeof(longBuf), "SWAP %s", ShortWeaponName(trunkLongArmId));
                    else
                        std::snprintf(longBuf, sizeof(longBuf), "TAKE %s", ShortWeaponName(trunkLongArmId));
                }
                if (trunkSidearmId == 0) {
                    if (IsSidearmWeapon(state.weaponId)) std::snprintf(sideBuf, sizeof(sideBuf), "STASH %s", ShortWeaponName(state.weaponId));
                    else                                 std::snprintf(sideBuf, sizeof(sideBuf), "SIDEARM (EMPTY)");
                } else {
                    if (IsSidearmWeapon(state.weaponId) && state.weaponId != trunkSidearmId)
                        std::snprintf(sideBuf, sizeof(sideBuf), "SWAP %s", ShortWeaponName(trunkSidearmId));
                    else
                        std::snprintf(sideBuf, sizeof(sideBuf), "TAKE %s", ShortWeaponName(trunkSidearmId));
                }
                const char* items[3] = { longBuf, sideBuf, "CLOSE TRUNK" };
                DrawGta6NodeMenuPrompt(sx, sy, S, "E", items, 3, trunkMenuIdx, 0.0f, false, 1.0f);
            }
        }

        // 2c) LCPD Live Witness Floating 3D Alert (Eye + Countdown Ring + Intimidate Prompt!)
        if (cfg.enableWitnessSystem && witnessActive) {
            GTA4::Vec3 headPos{ witnessPos.x, witnessPos.y, witnessPos.z + 1.15f };
            float wx = 0.0f, wy = 0.0f, wdep = 0.0f;
            if (ProjectWorldToScreen(headPos, wx, wy, wdep) && wdep > 0.3f && wdep < 45.0f) {
                wx = std::max(70.0f * S, std::min(gfx.screenW - 190.0f * S, wx));
                wy = std::max(90.0f * S, std::min(gfx.screenH - 120.0f * S, wy));
                float r = 15.0f * S;
                float frac = Clamp01(witnessTimer / std::max(0.1f, witnessMaxTime));
                gfx.DrawCircle(wx, wy, r + 2.0f * S, UI::RGBA(12, 14, 18, 240), 24);
                gfx.DrawCircle(wx, wy, r, UI::RGBA(236, 72, 86, 240), 24);
                gfx.DrawRingArc(wx, wy, r + 0.5f * S, r + 3.2f * S, -90.0f, 360.0f * frac, UI::RGBA(255, 214, 82, 255), 32);
                gfx.DrawEyeIcon(wx, wy, r * 1.15f, UI::RGBA(14, 16, 20, 255));
                float wd = std::hypot(witnessPos.x - state.pos.x, witnessPos.y - state.pos.y);
                char wBuf[48]{};
                if (wd <= 6.5f && !state.inVehicle) {
                    std::snprintf(wBuf, sizeof(wBuf), "[E] STOP WITNESS  %.1fS", std::max(0.0f, witnessTimer));
                } else {
                    std::snprintf(wBuf, sizeof(wBuf), "WITNESS  %.1fS", std::max(0.0f, witnessTimer));
                }
                DrawGta6OutlinedText(wBuf, wx + r + 10.0f * S, wy - 11.0f * S, UI::FontStyle::BebasCaps, 22.0f * S,
                    UI::RGBA(255, 198, 92, 255), UI::Align::Left, 1.0f);
            }
        }

        // 2d) Phase 2: Store & Diner Hold-Up Robbery Borderless 3D Prompt!
        if (cfg.enableStoreRobbery && activeStoreIdx >= 0 && !state.inVehicle) {
            float sx = gfx.screenW * 0.56f, sy = gfx.screenH * 0.44f, dep = 0.0f;
            if (ProjectWorldToScreen(activeStorePos, sx, sy, dep) && dep > 0.3f && dep < 18.0f) {
                sx = std::max(100.0f * S, std::min(gfx.screenW - 260.0f * S, sx));
                sy = std::max(110.0f * S, std::min(gfx.screenH - 160.0f * S, sy));
            }
            if (storeRobAiming) {
                char pBuf[48]{};
                std::snprintf(pBuf, sizeof(pBuf), "ROBBING REGISTER  %d%%", static_cast<int>(std::round(storeRobProgress * 100.0f)));
                DrawGta6SinglePrompt(sx, sy, S, "$", pBuf, storeRobProgress, false, true, 1.0f);
            } else {
                DrawGta6SinglePrompt(sx, sy, S, "RMB", "HOLD UP REGISTER", 0.0f, false, false, 0.90f);
            }
        }

        // 2e) GTA 6 In-World 3D Ground Prompts for Dropped Weapons & Cash (Press [E] to Pick Up!)
        if (!state.inVehicle && !wheelOpen && !worldMap.isOpen && !nearCarTrunk && !npcTargetActive && pPickupsArray) {
            GroundPickupItem best{};
            if (FindClosestGroundPickupSEH(state.pos, best)) {
                float sx = 0.0f, sy = 0.0f, dep = 0.0f;
                GTA4::Vec3 wp{ best.pos.x, best.pos.y, best.pos.z + 0.25f };
                if (ProjectWorldToScreen(wp, sx, sy, dep) && dep > 0.25f && dep < 14.0f) {
                    const char* label = best.isCash ? "CASH" : GetWeaponName(best.weaponId);
                    float capW = 22.0f * S, capH = 19.0f * S;
                    float fs   = 18.0f * S;
                    float tw   = gfx.MeasureTextWidth(label, UI::FontStyle::BebasCaps, fs);
                    float totW = capW + 7.0f * S + tw;
                    float x0   = sx - totW * 0.5f;
                    gfx.DrawRoundedRect(x0 - 1.5f * S, sy - capH * 0.5f - 1.5f * S, capW + 3.0f * S, capH + 3.0f * S, 4.5f * S, UI::RGBA(10, 12, 16, 224), 6);
                    gfx.DrawRoundedRect(x0, sy - capH * 0.5f, capW, capH, 3.5f * S, UI::RGBA(236, 240, 246, 246), 6);
                    gfx.DrawText("E", x0 + capW * 0.5f, sy - 6.5f * S, UI::FontStyle::BebasCaps, 13.5f * S,
                        UI::RGBA(14, 16, 22, 255), UI::Align::Center, false);
                    DrawGta6OutlinedText(label, x0 + capW + 7.0f * S, sy - fs * 0.50f, UI::FontStyle::BebasCaps, fs,
                        best.isCash ? UI::RGBA(146, 242, 176, 255) : UI::RGBA(248, 250, 255, 255), UI::Align::Left, 0.96f);

                    HWND fg = GetForegroundWindow();
                    DWORD fgPid = 0;
                    if (fg) GetWindowThreadProcessId(fg, &fgPid);
                    bool eNow = (fgPid == GetCurrentProcessId()) && ((GetAsyncKeyState('E') & 0x8000) != 0);
                    if (eNow && !pickupEPrevDown) {
                        ApprovePickupIdx(best.idx);
                    }
                    pickupEPrevDown = eNow;
                }
            } else {
                pickupEPrevDown = false;
            }
        }

        // 2f) GTA 6 Food Outlet Counter Menu (Burger Shot, Cluckin' Bell, 69th St Diner, Superstar Cafe, Mr. Fuk's!)
        //     Shows vertical node-line UI with Heart / Stamina Bolt / Focus Eye circular icons & permanent stat upgrades!
        nearFoodOutletBrand = -1;
        if (!state.inVehicle && !wheelOpen && !worldMap.isOpen && !photoModeOpen && !storeRobAiming && !npcTargetActive && !nearCarTrunk) {
            struct FoodSpot { float x, y, z; int brand; }; // 0=BurgerShot, 1=CluckinBell, 2=Diner/Cafe
            static const FoodSpot kFoodSpots[] = {
                {  -159.0f,   273.0f, 15.0f, 0 }, // Burger Shot (Star Junction)
                {  1228.0f,   474.0f, 29.0f, 0 }, // Burger Shot (Beechwood City)
                {  -328.0f,  1576.0f, 21.0f, 0 }, // Burger Shot (Northwood)
                { -1181.0f,  1130.0f, 19.0f, 0 }, // Burger Shot (Leftwood)
                {  -164.0f,   119.0f, 15.0f, 1 }, // Cluckin' Bell (Star Junction)
                {   903.0f,  -499.0f, 16.0f, 2 }, // 69th Street Diner (Hove Beach)
                {  -246.0f,   430.0f, 15.0f, 2 }, // Superstar Cafe (Lancet / Algonquin)
                {   -94.0f,   872.0f, 15.0f, 2 }, // Superstar Cafe (Middle Park East)
                { -1556.0f,   216.0f, 18.0f, 2 }, // Mr. Fuk's Rice Box (Alderney City)
                {  1029.0f,   215.0f, 34.0f, 2 }, // Steinway Beer Garden / Diner
            };
            // 1) Universal trigger: whenever GTA IV's own food counter prompt fires (works at EVERY Burger Shot, Cluckin' Bell, Diner & Vendor!)
            if (foodTooltipActiveTick > 0 && (renderTick - foodTooltipActiveTick) <= 18) {
                nearFoodOutletBrand = foodTooltipBrand;
                nearFoodOutletPos   = { state.pos.x, state.pos.y, state.pos.z + 1.15f };
            } else {
                float bestFoodD2 = 12.5f * 12.5f;
                for (const auto& fsSpot : kFoodSpots) {
                    float dx = state.pos.x - fsSpot.x;
                    float dy = state.pos.y - fsSpot.y;
                    float dz = std::fabs(state.pos.z - fsSpot.z);
                    float d2 = dx * dx + dy * dy;
                    if (d2 < bestFoodD2 && dz < 4.5f) {
                        bestFoodD2          = d2;
                        nearFoodOutletBrand = fsSpot.brand;
                        nearFoodOutletPos   = { fsSpot.x, fsSpot.y, fsSpot.z + 1.15f };
                    }
                }
            }

            // Reset per-outlet meal limit once Niko walks away (>30m) to another outlet
            if (outletMealsServed > 0 && std::hypot(state.pos.x - lastOutletPos.x, state.pos.y - lastOutletPos.y) > 30.0f) {
                outletMealsServed = 0;
            }

            if (nearFoodOutletBrand >= 0) {
                // If Niko has already ordered 4 meals at this outlet, the outlet refuses further service!
                if (outletMealsServed >= 4) {
                    float sx = gfx.screenW * 0.56f;
                    float sy = gfx.screenH * 0.44f;
                    DrawGta6OutlinedText("OUTLET REFUSED SERVICE — YOU'VE HAD ENOUGH (4/4)", sx, sy,
                        UI::FontStyle::BebasCaps, 20.0f * S, UI::RGBA(255, 142, 152, 255), UI::Align::Left, 0.96f);
                    foodUpPrevDown = foodDnPrevDown = foodEPrevDown = false;
                } else {
                static const FoodMenuItem kMenus[3][5] = {
                    // 0: Burger Shot
                    {
                        { "BLEEDER BURGER ($12)",       12, 100, false, false },
                        { "HEART STOPPER ($18)",        18, 100, true,  false },
                        { "TORPEDO COMBO ($14)",        14,  80, false, true  },
                        { "ECOLA SODA ($2)",             2,  20, true,  true  },
                        { "SPRUNK SODA ($2)",            2,  20, true,  false }
                    },
                    // 1: Cluckin' Bell
                    {
                        { "FOWL WRAP ($9)",              9,  80, false, false },
                        { "CLUCKIN' HUGE MEAL ($15)",   15, 100, true,  false },
                        { "CLUCKIN' WINGS ($12)",       12,  80, false, true  },
                        { "ECOLA SODA ($2)",             2,  20, true,  true  },
                        { "SPRUNK SODA ($2)",            2,  20, true,  false }
                    },
                    // 2: 69th St Diner / Superstar Cafe / Mr. Fuk's
                    {
                        { "LIBERTY STEAK SANDWICH ($16)", 16, 100, false, false },
                        { "HOUSE SPECIAL PLATTER ($14)",  14, 100, true,  false },
                        { "PIBWASSER PILSNER ($5)",        5,  25, false, true  },
                        { "ECOLA SODA ($2)",               2,  20, true,  true  },
                        { "SPRUNK SODA ($2)",              2,  20, true,  false }
                    }
                };
                const FoodMenuItem* menu = kMenus[nearFoodOutletBrand];
                constexpr int kCount = 5;
                if (foodMenuIdx < 0) foodMenuIdx = 0;
                if (foodMenuIdx >= kCount) foodMenuIdx = kCount - 1;

                // Keyboard navigation: Up/Down arrows (or R/T) to select, E to buy!
                HWND fg = GetForegroundWindow();
                DWORD fgPid = 0;
                if (fg) GetWindowThreadProcessId(fg, &fgPid);
                bool focusedNow = (fgPid == GetCurrentProcessId());
                bool upNow = focusedNow && (((GetAsyncKeyState(VK_UP) & 0x8000) != 0) || ((GetAsyncKeyState('R') & 0x8000) != 0));
                bool dnNow = focusedNow && (((GetAsyncKeyState(VK_DOWN) & 0x8000) != 0) || ((GetAsyncKeyState('T') & 0x8000) != 0));
                bool eNow  = focusedNow && ((GetAsyncKeyState('E') & 0x8000) != 0);
                if (upNow && !foodUpPrevDown) foodMenuIdx = (foodMenuIdx + kCount - 1) % kCount;
                if (dnNow && !foodDnPrevDown) foodMenuIdx = (foodMenuIdx + 1) % kCount;
                if (eNow && !foodEPrevDown) {
                    const FoodMenuItem& item = menu[foodMenuIdx];
                    if (state.cash >= item.price) {
                        pendingFoodCost.fetch_add(item.price, std::memory_order_relaxed);
                        pendingFoodHeal.fetch_add(item.healHp, std::memory_order_relaxed);
                        outletMealsServed++;
                        lastOutletPos = state.pos;
                        if (item.healHp > 0) {
                            healGlowTimer    = 1.15f;
                            healGlowIsTrauma = false;
                            PlayHealChimeAsync(false);
                        }
                        bool upgraded = false;
                        bool anyProg  = false;
                        // Permanent Stamina/Focus boost only unlocks after > 4 qualifying meals in sequence (every 5th meal)!
                        if (item.permStam) {
                            state.staminaNorm = 1.0f;
                            if (cfg.permStaminaBonus < 1.0f) {
                                cfg.mealsTowardsStamina++;
                                anyProg = true;
                                if (cfg.mealsTowardsStamina > 4) {
                                    cfg.mealsTowardsStamina = 0;
                                    cfg.permStaminaBonus = std::min(1.0f, cfg.permStaminaBonus + 0.10f);
                                    upgraded = true;
                                    int lv = 1 + static_cast<int>(std::round(cfg.permStaminaBonus * 10.0f));
                                    ShowToast("+ Permanent Stamina Up (Lv. " + std::to_string(lv) + ")", UI::RGBA(74, 232, 212, 255), 3.4f, FeedIconKind::None);
                                } else {
                                    ShowToast("Stamina Progress (" + std::to_string(cfg.mealsTowardsStamina) + "/5 Meals)", UI::RGBA(170, 238, 228, 255), 2.4f, FeedIconKind::None);
                                }
                            }
                        }
                        if (item.permFocus) {
                            focusNorm = 1.0f;
                            if (cfg.permFocusBonus < 1.0f) {
                                cfg.mealsTowardsFocus++;
                                anyProg = true;
                                if (cfg.mealsTowardsFocus > 4) {
                                    cfg.mealsTowardsFocus = 0;
                                    cfg.permFocusBonus = std::min(1.0f, cfg.permFocusBonus + 0.10f);
                                    upgraded = true;
                                    int lv = 1 + static_cast<int>(std::round(cfg.permFocusBonus * 10.0f));
                                    ShowToast("+ Permanent Focus Up (Lv. " + std::to_string(lv) + ")", UI::RGBA(186, 138, 252, 255), 3.4f, FeedIconKind::None);
                                } else {
                                    ShowToast("Focus Progress (" + std::to_string(cfg.mealsTowardsFocus) + "/5 Meals)", UI::RGBA(206, 178, 252, 255), 2.4f, FeedIconKind::None);
                                }
                            }
                        }
                        if (anyProg || upgraded) {
                            cfg.Save();
                            if (upgraded) hudPulseTimer = 4.5f;
                        } else {
                            ShowToast("Bought " + ToNiceTitleCase(item.name), UI::RGBA(248, 250, 255, 255), 2.6f, FeedIconKind::None);
                        }
                    } else {
                        ShowToast("Not Enough Cash", UI::RGBA(255, 118, 128, 255), 2.2f, FeedIconKind::Wallet);
                    }
                }
                foodUpPrevDown = upNow;
                foodDnPrevDown = dnNow;
                foodEPrevDown  = eNow;

                // Anchor right beside the counter (GTA 6 style ~57% X, ~39% Y)
                float sx = gfx.screenW * 0.575f;
                float sy = gfx.screenH * 0.395f;
                float stepY = 36.0f * S;
                float rSel  = 13.5f * S;
                float rDot  = 6.4f * S;

                float y0 = sy;
                float y1 = sy + static_cast<float>(kCount - 1) * stepY;
                float stemW = 2.8f * S;
                gfx.DrawRect(sx - (stemW + 2.0f * S) * 0.5f, y0, stemW + 2.0f * S, y1 - y0, UI::RGBA(10, 12, 16, 215));
                gfx.DrawRect(sx - stemW * 0.5f, y0, stemW, y1 - y0, UI::RGBA(232, 238, 246, 225));

                for (int i = 0; i < kCount; ++i) {
                    float ny  = sy + static_cast<float>(i) * stepY;
                    bool  sel = (i == foodMenuIdx);
                    float rowA = (i == kCount - 1 && !sel) ? 0.62f : 1.0f;

                    if (sel) {
                        DrawGta6KeyCircle(sx, ny, rSel, "E", 0.0f, false, 1.0f);
                    } else {
                        gfx.DrawCircle(sx, ny, rDot + 1.8f * S, UI::RGBA(10, 12, 16, static_cast<uint8_t>(225 * rowA)), 16);
                        gfx.DrawCircle(sx, ny, rDot, UI::RGBA(232, 238, 246, static_cast<uint8_t>(235 * rowA)), 16);
                    }

                    float curX = sx + rSel + 12.0f * S;
                    float icoR = (sel ? 11.0f : 9.8f) * S;
                    auto drawStatBadge = [&](int kind) {
                        float cxI = curX + icoR;
                        D3DCOLOR bgCol = (kind == 0) ? UI::RGBA(238, 126, 178, static_cast<uint8_t>(245 * rowA))
                                       : ((kind == 1) ? UI::RGBA(74, 232, 212, static_cast<uint8_t>(245 * rowA))
                                                      : UI::RGBA(178, 134, 248, static_cast<uint8_t>(245 * rowA)));
                        gfx.DrawCircle(cxI, ny, icoR + 1.4f * S, UI::RGBA(10, 12, 16, static_cast<uint8_t>(220 * rowA)), 18);
                        gfx.DrawCircle(cxI, ny, icoR, bgCol, 18);
                        D3DCOLOR fgCol = (kind == 0) ? UI::RGBA(255, 255, 255, static_cast<uint8_t>(255 * rowA))
                                                     : UI::RGBA(16, 20, 26, static_cast<uint8_t>(250 * rowA));
                        if (kind == 0)      gfx.DrawHeartIcon(cxI, ny + 0.5f * S, icoR * 1.15f, fgCol);
                        else if (kind == 1) gfx.DrawBoltIcon(cxI, ny, icoR * 1.18f, fgCol);
                        else                gfx.DrawEyeIcon(cxI, ny, icoR * 1.25f, fgCol);
                        curX += icoR * 2.0f + 5.5f * S;
                    };
                    if (menu[i].healHp >= 50) drawStatBadge(0);
                    if (menu[i].permStam)     drawStatBadge(1);
                    if (menu[i].permFocus)    drawStatBadge(2);

                    float fs = (sel ? 23.0f : 20.5f) * S;
                    D3DCOLOR txtCol = sel ? UI::RGBA(255, 255, 255, 255) : UI::RGBA(218, 224, 234, 255);
                    DrawGta6OutlinedText(menu[i].name, curX + 2.0f * S, ny - fs * 0.50f, UI::FontStyle::BebasCaps, fs, txtCol, UI::Align::Left, rowA);
                }
                }
            } else {
                foodUpPrevDown = foodDnPrevDown = foodEPrevDown = false;
            }
        }

        if (cfg.enableFuelSystem && state.inVehicle && fuelOutStalled) {
            float pulse = 0.55f + 0.45f * std::sin(elapsedSec * 8.0f);
            const char* msg = "OUT OF FUEL — ENGINE STALLED";
            float fs = 16.0f * S;
            float tw = gfx.MeasureTextWidth(msg, UI::FontStyle::BebasCaps, fs);
            float pw = tw + 30.0f * S;
            float ph = 30.0f * S;
            float px = cx - pw * 0.5f;
            float py = gfx.screenH - 128.0f * S;
            gfx.DrawRoundedRect(px, py, pw, ph, ph * 0.5f, UI::RGBA(44, 14, 20, static_cast<uint8_t>(225 * pulse)), 10);
            gfx.DrawRoundedRectOutline(px, py, pw, ph, ph * 0.5f, UI::RGBA(255, 78, 98, static_cast<uint8_t>(220 * pulse)), 1.2f * S, 10);
            gfx.DrawText(msg, cx, py + (ph - fs) * 0.5f - 0.5f * S, UI::FontStyle::BebasCaps, fs,
                UI::RGBA(255, 118, 134, 255), UI::Align::Center, false);
        } else if (cfg.enableCarFlip && state.inVehicle && carIsOverturned) {
            const char* msg = "HOLD [A / D] TO FLIP VEHICLE";
            float fs = 15.5f * S;
            float tw = gfx.MeasureTextWidth(msg, UI::FontStyle::BebasCaps, fs);
            float pw = tw + 30.0f * S;
            float ph = 30.0f * S;
            float px = cx - pw * 0.5f;
            float py = gfx.screenH - 128.0f * S;
            gfx.DrawRoundedRect(px, py, pw, ph, ph * 0.5f, UI::RGBA(14, 18, 26, 224), 10);
            gfx.DrawRoundedRectOutline(px, py, pw, ph, ph * 0.5f, UI::RGBA(250, 252, 255, 175), 1.2f * S, 10);
            gfx.DrawText(msg, cx, py + (ph - fs) * 0.5f - 0.5f * S, UI::FontStyle::BebasCaps, fs,
                UI::RGBA(252, 254, 255, 255), UI::Align::Center, false);
        }
    }

    // =========================================================================
    // v12: UNIFIED GTA 6 RIGHT-SIDE NOTIFICATION FEED
    //      Plain outlined text ("+ Pistol Ammo", "+ Registered Niko's Ganado",
    //      "Stopped Witness", "Out of Fuel", "Used Zombix | + 50% Health" + icon,
    //      "Used Trauma Kit | 100% Health" + icon, and "+ $80" + wallet icon!)
    // =========================================================================
    void DrawCashNotifications(float S) {
        std::vector<CashDeltaPopup> snap;
        if (!TryAcquireSRWLockExclusive(&feedLock)) return;
        if (!cashDeltas.empty()) snap = cashDeltas;
        ReleaseSRWLockExclusive(&feedLock);
        if (snap.empty()) return;
        const float rightX   = gfx.screenW - 34.0f * S;
        const float circleR  = 13.0f * S;
        const float textFs   = 16.5f * S;
        const float rowStep  = 30.0f * S;
        const float baseY    = gfx.screenH * 0.40f;

        for (size_t i = 0; i < snap.size(); ++i) {
            const auto& cd = snap[i];
            float progress = 1.0f - Clamp01(cd.timer / std::max(0.1f, cd.duration));
            float a = (progress < 0.12f) ? (progress / 0.12f) : Clamp01((1.0f - progress) / 0.28f);
            if (a <= 0.01f) continue;

            float slideOffset = (1.0f - std::min(1.0f, progress / 0.14f)) * 10.0f * S;
            float cy = baseY + static_cast<float>(i) * rowStep - progress * 8.0f * S;

            if (cd.icon == FeedIconKind::Wallet) {
                int32_t absAmt = (cd.delta < 0) ? -cd.delta : cd.delta;
                std::string amtStr = FormatCash(absAmt);
                std::string label  = (cd.delta >= 0) ? ("+ " + amtStr) : ("- " + amtStr);

                float iconCx     = rightX - circleR + slideOffset;
                float textRightX = iconCx - circleR - 9.0f * S;
                D3DCOLOR txtCol  = (cd.delta >= 0)
                    ? UI::RGBA(248, 250, 255, 255)
                    : UI::RGBA(255, 198, 204, 255);
                DrawGta6OutlinedText(label.c_str(), textRightX, cy - textFs * 0.54f,
                    UI::FontStyle::CoolveticaBold, textFs, txtCol, UI::Align::Right, a);

                D3DCOLOR badgeBg = UI::RGBA(36, 40, 46, static_cast<uint8_t>(224 * a));
                D3DCOLOR walletC = (cd.delta >= 0)
                    ? UI::RGBA(116, 232, 134, static_cast<uint8_t>(255 * a))
                    : UI::RGBA(255, 106, 120, static_cast<uint8_t>(255 * a));
                gfx.DrawCircle(iconCx, cy, circleR, badgeBg, 24);
                gfx.DrawWalletIcon(iconCx, cy, circleR * 1.15f, walletC, badgeBg);
            } else if (cd.icon == FeedIconKind::Zombix || cd.icon == FeedIconKind::TraumaKit || cd.icon == FeedIconKind::Car) {
                float iconCx     = rightX - circleR + slideOffset;
                float textRightX = iconCx - circleR - 9.0f * S;
                DrawGta6OutlinedText(cd.text.c_str(), textRightX, cy - textFs * 0.54f,
                    UI::FontStyle::CoolveticaBold, textFs, UI::RGBA(248, 250, 255, 255), UI::Align::Right, a);

                D3DCOLOR badgeBg = UI::RGBA(36, 40, 46, static_cast<uint8_t>(224 * a));
                gfx.DrawCircle(iconCx, cy, circleR, badgeBg, 24);
                if (cd.icon == FeedIconKind::Zombix) {
                    gfx.DrawPillBottleIcon(iconCx, cy + 1.0f * S, circleR * 1.65f, a);
                } else if (cd.icon == FeedIconKind::TraumaKit) {
                    gfx.DrawTraumaInjectorIcon(iconCx, cy, circleR * 1.75f, a);
                } else {
                    gfx.DrawCarBodyIcon(iconCx, cy, circleR * 1.30f, UI::RGBA(88, 224, 255, static_cast<uint8_t>(250 * a)));
                }
            } else {
                float textRightX = rightX + slideOffset;
                D3DCOLOR txtCol  = UI::RGBA(248, 250, 255, 255);
                if (((cd.color >> 16) & 0xFF) > 235 && ((cd.color >> 8) & 0xFF) < 130) {
                    txtCol = UI::RGBA(255, 198, 204, 255);
                }
                DrawGta6OutlinedText(cd.text.c_str(), textRightX, cy - textFs * 0.54f,
                    UI::FontStyle::CoolveticaBold, textFs, txtCol, UI::Align::Right, a);
            }
        }
    }

    // =========================================================================
    // GTA 6 BOTTOM-RIGHT RMB NPC INTERACTION PROMPT (Restored original clean bottom-right layout + [E] TALK voice!)
    // =========================================================================
    void DrawNpcInteractionPrompt(float S) {
        float a = npcPromptAlpha;
        if (a <= 0.01f) return;

        const float rightX  = gfx.screenW - 36.0f * S;
        const float bottomY = gfx.screenH - 34.0f * S;
        const float slideX  = (1.0f - a) * 14.0f * S;
        const float rx      = rightX + slideX;

        const float targetFs = 25.0f * S;
        const float actFs    = 23.0f * S;
        const float ringR    = 15.5f * S;
        const float rowGap   = 32.0f * S;

        const char* targetLabel = npcTargetIsCop ? "OFFICER" : "PEDESTRIAN";
        float botCy   = bottomY - ringR;
        float ringCx  = rx - ringR;

        gfx.DrawCircle(ringCx, botCy, ringR, UI::RGBA(14, 18, 24, static_cast<uint8_t>(145 * a)), 24);
        gfx.DrawRingArc(ringCx, botCy, ringR - 2.4f * S, ringR, 0.0f, 360.0f,
            UI::RGBA(252, 254, 255, static_cast<uint8_t>(248 * a)), 28);
        gfx.DrawText("RMB", ringCx, botCy - 6.0f * S, UI::FontStyle::BebasCaps, 12.0f * S,
            UI::RGBA(252, 254, 255, static_cast<uint8_t>(245 * a)), UI::Align::Center, false);

        gfx.DrawText(targetLabel, ringCx - ringR - 11.0f * S, botCy - targetFs * 0.50f,
            UI::FontStyle::BebasCaps, targetFs, UI::RGBA(252, 254, 255, static_cast<uint8_t>(255 * a)),
            UI::Align::Right, true);

        float divY = botCy - ringR - 10.0f * S;
        float divW = 178.0f * S;
        gfx.DrawRect(rx - divW, divY, divW, std::max(1.2f, 1.5f * S),
            UI::RGBA(252, 254, 255, static_cast<uint8_t>(205 * a)));

        struct NpcAction { const char* label; const char* key; };
        NpcAction actions[4]{};
        int actCount = 0;
        if (IsMeleeWeapon(state.weaponId)) {
            actions[actCount++] = { "PUNCH",     "LMB" };
            actions[actCount++] = { "KICK",      "Q" };
            actions[actCount++] = { "HEAVY HIT", "R" };
            actions[actCount++] = { "BLOCK",     "SPC" };
        } else {
            actions[actCount++] = { "FIRE WEAPON", "LMB" };
            actions[actCount++] = { "RELOAD",      "R" };
        }

        for (int i = 0; i < actCount; ++i) {
            float ay = divY - 20.0f * S - static_cast<float>(i) * rowGap;
            float kw = std::max(26.0f * S, gfx.MeasureTextWidth(actions[i].key, UI::FontStyle::BebasCaps, 13.0f * S) + 12.0f * S);
            float kh = 21.0f * S;
            gfx.DrawRoundedRect(rx - kw, ay - kh * 0.5f, kw, kh, 4.0f * S,
                UI::RGBA(250, 252, 255, static_cast<uint8_t>(244 * a)), 6);
            gfx.DrawText(actions[i].key, rx - kw * 0.5f, ay - 6.5f * S, UI::FontStyle::BebasCaps, 13.0f * S,
                UI::RGBA(14, 18, 24, static_cast<uint8_t>(255 * a)), UI::Align::Center, false);
            gfx.DrawText(actions[i].label, rx - kw - 11.0f * S, ay - actFs * 0.50f, UI::FontStyle::BebasCaps, actFs,
                UI::RGBA(252, 254, 255, static_cast<uint8_t>(255 * a)), UI::Align::Right, true);
        }
    }

    void DrawNpcInteractionPromptLegacyUnused(float S) {
        (void)S;
        return;
        float a = npcPromptAlpha;
        if (a <= 0.01f) return;

        const float rightX  = gfx.screenW - 36.0f * S;
        const float bottomY = gfx.screenH - 34.0f * S;
        const float slideX  = (1.0f - a) * 14.0f * S;
        const float rx      = rightX + slideX;

        const float targetFs = 25.0f * S;
        const float actFs    = 23.0f * S;
        const float ringR    = 15.5f * S;
        const float rowGap   = 32.0f * S;

        // 1) Bottom row: Target Label ("OFFICER" / "PEDESTRIAN") + Circular RMB ring badge
        const char* targetLabel = npcTargetIsCop ? "OFFICER" : "PEDESTRIAN";
        float botCy   = bottomY - ringR;
        float ringCx  = rx - ringR;

        // Outer white ring + subtle dark fill + "RMB" inside (matches circular LT icon in Image 2)
        gfx.DrawCircle(ringCx, botCy, ringR, UI::RGBA(14, 18, 24, static_cast<uint8_t>(145 * a)), 24);
        gfx.DrawRingArc(ringCx, botCy, ringR - 2.4f * S, ringR, 0.0f, 360.0f,
            UI::RGBA(252, 254, 255, static_cast<uint8_t>(248 * a)), 28);
        gfx.DrawText("RMB", ringCx, botCy - 6.0f * S, UI::FontStyle::BebasCaps, 12.0f * S,
            UI::RGBA(252, 254, 255, static_cast<uint8_t>(245 * a)), UI::Align::Center, false);

        gfx.DrawText(targetLabel, ringCx - ringR - 11.0f * S, botCy - targetFs * 0.50f,
            UI::FontStyle::BebasCaps, targetFs, UI::RGBA(252, 254, 255, static_cast<uint8_t>(255 * a)),
            UI::Align::Right, true);

        // 2) Crisp horizontal white divider line above target row
        float divY = botCy - ringR - 10.0f * S;
        float divW = 178.0f * S;
        gfx.DrawRect(rx - divW, divY, divW, std::max(1.2f, 1.5f * S),
            UI::RGBA(252, 254, 255, static_cast<uint8_t>(205 * a)));

        // 3) Action rows stacked cleanly above divider (solid white keycap badges like RT in Image 2!)
        struct NpcAction { const char* label; const char* key; };
        NpcAction actions[4]{};
        int actCount = 0;
        if (IsMeleeWeapon(state.weaponId)) {
            actions[actCount++] = { "PUNCH",     "LMB" };
            actions[actCount++] = { "KICK",      "Q" };
            actions[actCount++] = { "HEAVY HIT", "R" };
            actions[actCount++] = { "BLOCK",     "SPC" };
        } else {
            actions[actCount++] = { "FIRE WEAPON", "LMB" };
            actions[actCount++] = { "RELOAD",      "R" };
            actions[actCount++] = { "TAKE COVER",  "Q" };
        }

        float curRowCy = divY - 22.0f * S;
        for (int i = actCount - 1; i >= 0; --i) {
            const float keyFs = 13.0f * S;
            float kw = std::max(26.0f * S, gfx.MeasureTextWidth(actions[i].key, UI::FontStyle::BebasCaps, keyFs) + 12.0f * S);
            float kh = 23.0f * S;
            float kx = rx - kw;
            float ky = curRowCy - kh * 0.5f;

            // Solid white rounded keycap with dark bold key text
            gfx.DrawRoundedRect(kx, ky, kw, kh, 4.5f * S,
                UI::RGBA(250, 252, 255, static_cast<uint8_t>(248 * a)), 8);
            gfx.DrawText(actions[i].key, kx + kw * 0.5f, ky + (kh - keyFs) * 0.5f - 0.5f * S,
                UI::FontStyle::BebasCaps, keyFs, UI::RGBA(14, 18, 24, static_cast<uint8_t>(255 * a)),
                UI::Align::Center, false);

            // Bold ALL CAPS action label to the left of keycap
            gfx.DrawText(actions[i].label, kx - 10.0f * S, curRowCy - actFs * 0.50f,
                UI::FontStyle::BebasCaps, actFs, UI::RGBA(252, 254, 255, static_cast<uint8_t>(255 * a)),
                UI::Align::Right, true);

            curRowCy -= rowGap;
        }
    }

    // =========================================================================
    // 5. HOLD-TAB WEAPON WHEEL
    // =========================================================================
    void DrawWeaponWheelBackdrop(float S) {
        (void)S;
        gfx.DrawBackdropBlur(wheelAlpha);
        // Cinematic 4-edge dark vignette when Weapon Wheel is open!
        const float sw = gfx.screenW, sh = gfx.screenH;
        uint8_t vaH = static_cast<uint8_t>(165 * wheelAlpha);
        uint8_t vaV = static_cast<uint8_t>(145 * wheelAlpha);
        gfx.DrawGradientRectV(0, 0, sw, sh * 0.28f, UI::RGBA(0, 0, 0, vaV), UI::RGBA(0, 0, 0, 0));
        gfx.DrawGradientRectV(0, sh * 0.72f, sw, sh * 0.28f, UI::RGBA(0, 0, 0, 0), UI::RGBA(0, 0, 0, vaV));
        gfx.DrawGradientRectH(0, 0, sw * 0.24f, sh, UI::RGBA(0, 0, 0, vaH), UI::RGBA(0, 0, 0, 0));
        gfx.DrawGradientRectH(sw * 0.76f, 0, sw * 0.24f, sh, UI::RGBA(0, 0, 0, 0), UI::RGBA(0, 0, 0, vaH));
    }

    // =========================================================================
    // GTA IV NATIVE THEME BORDERLESS WEAPON & ITEM WHEEL (ZERO BORDERS!)
    //   Palette: Matte Charcoal (#12151A), Elevated Slate (#232831),
    //            Crisp Off-White (#EFF2F6), GTA IV Warm Amber-Gold (#E4B242)
    //   Controls: Q/E = Switch WEAPONS/ITEMS | Scroll = Cycle Same-Slot Weapons
    // =========================================================================
    struct WeaponStatEntry {
        const char* subtitle;
        float damage;
        float accuracy;
        float handling;
        float range;
    };

    static WeaponStatEntry GetWeaponStats(uint32_t wid) {
        switch (wid) {
            case 7:  return { "SEMI-AUTO PISTOL",  4.2f, 5.4f, 8.4f, 4.4f }; // Glock 17
            case 9:  return { "HEAVY PISTOL",      7.6f, 6.2f, 7.0f, 5.4f }; // Desert Eagle
            case 24: return { "MACHINE PISTOL",    4.6f, 4.8f, 7.8f, 4.6f }; // Automatic 9mm
            case 27: return { "HEAVY PISTOL",      8.2f, 6.8f, 6.6f, 5.8f }; // .44 Automag
            case 10: return { "PUMP SHOTGUN",      8.0f, 3.8f, 6.2f, 3.4f }; // Pump Shotgun
            case 11: return { "TACTICAL SHOTGUN",  7.6f, 4.4f, 6.6f, 4.0f }; // Combat Shotgun
            case 22: return { "SAWN-OFF SHOTGUN",  8.8f, 3.0f, 7.6f, 2.6f }; // Sawn-Off
            case 23: return { "AUTO SHOTGUN",      8.6f, 4.0f, 6.0f, 3.8f }; // Assault Shotgun
            case 28: return { "COMBAT SHOTGUN",    9.2f, 3.6f, 5.6f, 3.6f }; // AA-12 / Sweeper
            case 12: return { "SUBMACHINE GUN",    4.4f, 5.0f, 8.2f, 4.8f }; // Micro Uzi
            case 13: return { "TACTICAL SMG",      5.2f, 6.4f, 7.8f, 5.8f }; // MP5
            case 29: return { "SUBMACHINE GUN",    5.6f, 6.2f, 7.8f, 5.6f }; // Gold SMG
            case 30: return { "PDW SUBMACHINE",    5.8f, 6.8f, 8.0f, 6.0f }; // P90
            case 14: return { "ASSAULT RIFLE",     7.2f, 6.6f, 6.4f, 7.6f }; // AK-47
            case 15: return { "MILITARY CARBINE",  7.6f, 7.8f, 7.0f, 8.2f }; // M4 Carbine
            case 31: return { "LIGHT MACHINE GUN", 8.0f, 6.2f, 4.6f, 8.0f }; // M249
            case 16: return { "BOLT SNIPER",       9.0f, 9.2f, 5.0f, 9.6f }; // Sniper Rifle
            case 17: return { "MILITARY SNIPER",   9.4f, 9.6f, 5.4f, 9.8f }; // PSG-1 / Combat Sniper
            case 32: return { "HEAVY SNIPER",      9.8f, 9.8f, 4.8f, 9.9f }; // DSR-1
            case 18: return { "ROCKET LAUNCHER",  10.0f, 5.2f, 3.2f, 8.8f }; // RPG
            case 21: return { "GRENADE LAUNCHER",  9.2f, 5.8f, 4.4f, 7.0f }; // Grenade Launcher
            case 4:  return { "FRAG EXPLOSIVE",    9.0f, 5.0f, 8.0f, 4.5f }; // Grenade
            case 5:  return { "INCENDIARY",        7.2f, 4.6f, 8.0f, 4.2f }; // Molotov
            case 25: return { "PIPE EXPLOSIVE",    9.2f, 5.0f, 7.8f, 4.5f }; // Pipe Bomb
            case 33: return { "REMOTE EXPLOSIVE",  9.5f, 6.0f, 8.2f, 4.0f }; // Sticky Bomb
            default: return { "FIREARM",           5.0f, 5.0f, 6.0f, 5.0f };
        }
    }

    // GTA 6 Bottom-Left Health Items Dock (Zombix Pill Bottle [Z] + Trauma Kit Injector [X]!)
    void DrawWeaponWheelHealthDock(float S, float a) {
        const float cardW = 74.0f * S;
        const float cardH = 86.0f * S;
        const float footH = 22.0f * S;
        const float gap   = 10.0f * S;
        const float x0    = 28.0f * S;
        const float y0    = gfx.screenH - cardH - 54.0f * S;

        // Card 1: ZOMBIX (Red Pill Bottle) — [Z]
        {
            gfx.DrawRect(x0, y0, cardW, cardH - footH, UI::RGBA(36, 40, 44, static_cast<uint8_t>(210 * a)));
            gfx.DrawRect(x0, y0 + cardH - footH, cardW, footH, UI::RGBA(24, 30, 40, static_cast<uint8_t>(235 * a)));
            gfx.DrawPillBottleIcon(x0 + cardW * 0.5f, y0 + (cardH - footH) * 0.52f, 50.0f * S, a);

            // Footer: "$40" + soft pink heart badge
            float fy = y0 + cardH - footH * 0.5f;
            gfx.DrawText("$40", x0 + cardW * 0.38f, fy - 7.5f * S, UI::FontStyle::CoolveticaBold, 13.5f * S,
                UI::RGBA(244, 246, 250, static_cast<uint8_t>(245 * a)), UI::Align::Center, false);
            float hr = 7.0f * S;
            float hx = x0 + cardW * 0.74f;
            gfx.DrawCircle(hx, fy, hr, UI::RGBA(232, 168, 198, static_cast<uint8_t>(235 * a)), 16);
            gfx.DrawHeartIcon(hx, fy, hr * 1.15f, UI::RGBA(24, 28, 34, static_cast<uint8_t>(245 * a)));

            // Circular [Z] key badge below card
            float ky = y0 + cardH + 18.0f * S;
            float kr = 11.5f * S;
            gfx.DrawCircle(x0 + cardW * 0.5f, ky, kr + 1.4f * S, UI::RGBA(12, 14, 18, static_cast<uint8_t>(220 * a)), 20);
            gfx.DrawCircle(x0 + cardW * 0.5f, ky, kr, UI::RGBA(232, 236, 242, static_cast<uint8_t>(235 * a)), 20);
            gfx.DrawText("Z", x0 + cardW * 0.5f, ky - 7.0f * S, UI::FontStyle::BebasCaps, 14.0f * S,
                UI::RGBA(14, 16, 20, static_cast<uint8_t>(255 * a)), UI::Align::Center, false);
        }

        // Card 2: TRAUMA KIT (Auto-Injector) — [X]
        {
            float x1 = x0 + cardW + gap;
            bool onCd = (traumaKitCooldown > 0.5f);
            gfx.DrawRect(x1, y0, cardW, cardH - footH, UI::RGBA(36, 40, 44, static_cast<uint8_t>((onCd ? 145 : 210) * a)));
            gfx.DrawRect(x1, y0 + cardH - footH, cardW, footH, UI::RGBA(24, 30, 40, static_cast<uint8_t>(235 * a)));
            gfx.DrawTraumaInjectorIcon(x1 + cardW * 0.5f, y0 + (cardH - footH) * 0.50f, 52.0f * S, onCd ? (0.50f * a) : a);

            float fy = y0 + cardH - footH * 0.5f;
            char tBuf[16]{};
            if (onCd) std::snprintf(tBuf, sizeof(tBuf), "%ds", static_cast<int>(std::ceil(traumaKitCooldown)));
            else      std::snprintf(tBuf, sizeof(tBuf), "$120");
            gfx.DrawText(tBuf, x1 + cardW * 0.36f, fy - 7.5f * S, UI::FontStyle::CoolveticaBold, 13.0f * S,
                onCd ? UI::RGBA(250, 195, 65, static_cast<uint8_t>(235 * a)) : UI::RGBA(244, 246, 250, static_cast<uint8_t>(245 * a)),
                UI::Align::Center, false);
            float hr = 7.0f * S;
            float hx = x1 + cardW * 0.76f;
            gfx.DrawCircle(hx, fy, hr, UI::RGBA(236, 214, 128, static_cast<uint8_t>((onCd ? 130 : 235) * a)), 16);
            gfx.DrawHeartIcon(hx, fy, hr * 1.15f, UI::RGBA(24, 28, 34, static_cast<uint8_t>(245 * a)));

            float ky = y0 + cardH + 18.0f * S;
            float kr = 11.5f * S;
            gfx.DrawCircle(x1 + cardW * 0.5f, ky, kr + 1.4f * S, UI::RGBA(12, 14, 18, static_cast<uint8_t>(220 * a)), 20);
            gfx.DrawCircle(x1 + cardW * 0.5f, ky, kr, UI::RGBA(232, 236, 242, static_cast<uint8_t>(235 * a)), 20);
            gfx.DrawText("X", x1 + cardW * 0.5f, ky - 7.0f * S, UI::FontStyle::BebasCaps, 14.0f * S,
                UI::RGBA(14, 16, 20, static_cast<uint8_t>(255 * a)), UI::Align::Center, false);
        }
    }

    struct VehicleStatEntry {
        float topSpeed;
        float acceleration;
        float handling;
        float braking;
    };

    static VehicleStatEntry GetVehicleStats(const std::string& cat, const std::string& name) {
        if (name == "INFERNUS")   return { 9.8f, 9.6f, 8.6f, 8.8f };
        if (name == "TURISMO")    return { 9.5f, 9.2f, 9.0f, 8.9f };
        if (name == "COMET")      return { 9.3f, 9.1f, 8.7f, 8.6f };
        if (name == "BULLET GT")  return { 9.4f, 9.0f, 8.5f, 8.5f };
        if (name == "SUPER GT")   return { 9.0f, 8.8f, 8.2f, 8.4f };
        if (name == "BANSHEE")    return { 9.2f, 9.0f, 8.0f, 8.2f };
        if (name == "COQUETTE")   return { 9.1f, 8.9f, 8.4f, 8.3f };
        if (name == "SULTAN RS")  return { 8.9f, 9.4f, 9.1f, 8.8f };
        if (name == "NRG 900" || name == "BATI 800" || name == "BATI CUSTOM") return { 9.6f, 9.7f, 8.8f, 8.4f };

        if (cat == "SUPER")       return { 9.4f, 9.1f, 8.7f, 8.6f };
        if (cat == "SPORTS")      return { 8.6f, 8.4f, 8.3f, 8.0f };
        if (cat == "MOTORCYCLE")  return { 8.2f, 8.6f, 8.0f, 7.6f };
        if (cat == "MUSCLE")      return { 7.8f, 8.0f, 6.6f, 6.8f };
        if (cat == "COUPE")       return { 7.4f, 7.2f, 7.6f, 7.4f };
        if (cat == "EMERGENCY")   return { 7.8f, 7.6f, 7.4f, 7.5f };
        if (cat == "SEDAN")       return { 6.8f, 6.5f, 7.0f, 7.0f };
        if (cat == "COMPACT")     return { 6.4f, 6.6f, 7.8f, 7.4f };
        if (cat == "SUV")         return { 6.2f, 6.0f, 6.2f, 6.4f };
        if (cat == "PICKUP")      return { 6.0f, 5.8f, 6.0f, 6.2f };
        if (cat == "TAXI")        return { 6.5f, 6.3f, 6.8f, 6.8f };
        if (cat == "VAN")         return { 5.4f, 5.0f, 5.5f, 5.6f };
        if (cat == "COMMERCIAL" || cat == "SERVICE" || cat == "UTILITY") return { 4.6f, 4.2f, 4.4f, 4.8f };
        if (cat == "HELICOPTER")  return { 8.8f, 7.6f, 8.2f, 7.0f };
        if (cat == "BOAT")        return { 7.4f, 7.0f, 6.8f, 5.5f };
        return { 6.6f, 6.4f, 6.8f, 6.8f };
    }

    void DrawStatsCardPager(float x0, float y0, float boxW, float S, float a, bool showingVeh) {
        float py = y0 - 15.0f * S;
        float vr = 10.5f * S;
        float vx = x0 + boxW - vr;
        gfx.DrawCircle(vx, py, vr, UI::RGBA(246, 248, 252, static_cast<uint8_t>(245 * a)), 20);
        gfx.DrawText("V", vx, py - 6.5f * S, UI::FontStyle::BebasCaps, 13.5f * S,
            UI::RGBA(14, 16, 20, static_cast<uint8_t>(255 * a)), UI::Align::Center, false);

        float dotR = 3.8f * S;
        D3DCOLOR actDot = UI::RGBA(250, 252, 255, static_cast<uint8_t>(248 * a));
        D3DCOLOR dimDot = UI::RGBA(150, 158, 170, static_cast<uint8_t>(185 * a));
        gfx.DrawCircle(vx - vr - 11.0f * S, py, dotR, showingVeh ? actDot : dimDot, 12);
        gfx.DrawCircle(vx - vr - 22.0f * S, py, dotR, showingVeh ? dimDot : actDot, 12);
    }

    void DrawWeaponWheelVehicleStatsCard(float S, float a, bool showPager) {
        const auto& db = GetVehicleDatabase();
        auto it = db.find(currentVehModel);
        std::string make = (it != db.end()) ? std::string(it->second.make) : "LIBERTY";
        std::string name = (it != db.end()) ? std::string(it->second.name) : "VEHICLE";
        std::string cat  = (it != db.end()) ? std::string(it->second.category) : "SEDAN";
        bool isPersonal  = (personalVehHandle != 0 && currentVehHandle == personalVehHandle);

        VehicleStatEntry vs = GetVehicleStats(cat, name);
        const float boxW  = 304.0f * S;
        const float hdrH  = 54.0f * S;
        const float accH  = 30.0f * S;
        const float bodyH = 192.0f * S;
        const float x0    = gfx.screenW - boxW - 30.0f * S;
        const float y0    = gfx.screenH - hdrH - accH - bodyH - 46.0f * S;
        const float padX  = 14.0f * S;

        if (showPager) DrawStatsCardPager(x0, y0, boxW, S, a, true);

        gfx.DrawRect(x0, y0, boxW, hdrH, UI::RGBA(36, 42, 56, static_cast<uint8_t>(236 * a)));
        gfx.DrawText(make, x0 + padX, y0 + 6.0f * S, UI::FontStyle::BebasCaps, 16.5f * S,
            UI::RGBA(168, 176, 190, static_cast<uint8_t>(235 * a)), UI::Align::Left, false);
        std::string dispName = isPersonal ? ("NIKO'S " + name) : name;
        gfx.DrawText(TruncateWithEllipsis(dispName, 22), x0 + padX, y0 + 25.0f * S, UI::FontStyle::BebasCaps, 22.0f * S,
            UI::RGBA(250, 252, 255, static_cast<uint8_t>(255 * a)), UI::Align::Left, false);

        float ay = y0 + hdrH;
        gfx.DrawRect(x0, ay, boxW, accH, UI::RGBA(22, 25, 31, static_cast<uint8_t>(240 * a)));
        gfx.DrawText("ACCESS", x0 + padX, ay + 6.0f * S, UI::FontStyle::BebasCaps, 16.0f * S,
            UI::RGBA(218, 224, 232, static_cast<uint8_t>(235 * a)), UI::Align::Left, false);
        const char* accVal = isPersonal ? "PERSONAL" : cat.c_str();
        gfx.DrawText(accVal, x0 + boxW - padX - 24.0f * S, ay + 6.0f * S, UI::FontStyle::BebasCaps, 16.5f * S,
            isPersonal ? UI::RGBA(104, 242, 206, static_cast<uint8_t>(255 * a)) : UI::RGBA(238, 242, 248, static_cast<uint8_t>(240 * a)),
            UI::Align::Right, false);
        gfx.DrawCarBodyIcon(x0 + boxW - padX - 9.0f * S, ay + accH * 0.5f, 16.0f * S,
            isPersonal ? UI::RGBA(104, 242, 206, static_cast<uint8_t>(255 * a)) : UI::RGBA(210, 218, 228, static_cast<uint8_t>(230 * a)));

        float by = ay + accH;
        gfx.DrawRect(x0, by, boxW, bodyH, UI::RGBA(24, 28, 34, static_cast<uint8_t>(232 * a)));
        struct StatRow { const char* name; float val; };
        const StatRow rows[4] = {
            { "TOP SPEED",    vs.topSpeed },
            { "ACCELERATION", vs.acceleration },
            { "HANDLING",     vs.handling },
            { "BRAKING",      vs.braking }
        };
        const float barW = boxW - padX * 2.0f;
        const float barH = 5.5f * S;
        for (int i = 0; i < 4; ++i) {
            float ry = by + 11.0f * S + static_cast<float>(i) * 44.0f * S;
            gfx.DrawText(rows[i].name, x0 + padX, ry, UI::FontStyle::BebasCaps, 17.0f * S,
                UI::RGBA(236, 240, 246, static_cast<uint8_t>(240 * a)), UI::Align::Left, false);
            char vBuf[16]{};
            std::snprintf(vBuf, sizeof(vBuf), "%.1f", rows[i].val);
            gfx.DrawText(vBuf, x0 + boxW - padX, ry, UI::FontStyle::BebasCaps, 17.5f * S,
                UI::RGBA(244, 248, 252, static_cast<uint8_t>(245 * a)), UI::Align::Right, false);
            float barY  = ry + 22.0f * S;
            float fillW = barW * Clamp01(rows[i].val / 10.0f);
            gfx.DrawRect(x0 + padX, barY, barW, barH, UI::RGBA(108, 114, 124, static_cast<uint8_t>(165 * a)));
            gfx.DrawRect(x0 + padX, barY, fillW, barH, UI::RGBA(244, 247, 252, static_cast<uint8_t>(248 * a)));
            float tickX = x0 + padX + fillW;
            gfx.DrawRect(tickX - 1.4f * S, barY - 3.5f * S, 2.8f * S, barH + 7.0f * S, UI::RGBA(14, 18, 24, static_cast<uint8_t>(235 * a)));
            gfx.DrawRect(tickX - 0.8f * S, barY - 2.5f * S, 1.6f * S, barH + 5.0f * S, UI::RGBA(248, 250, 255, static_cast<uint8_t>(255 * a)));
        }
    }

    // GTA 6 Bottom-Right Weapon Stats Card (Hidden for Melee / Unarmed / Empty; toggles with Vehicle Stats via [V] in cars!)
    void DrawWeaponWheelStatsCard(float S, float a, uint32_t wid) {
        bool hasWepStats = (wid != 0 && wid != 46 && !IsMeleeWeapon(wid));
        if (state.inVehicle && (wheelShowVehStats || !hasWepStats)) {
            DrawWeaponWheelVehicleStatsCard(S, a, hasWepStats);
            return;
        }
        if (!hasWepStats) return;

        const WeaponStatEntry st = GetWeaponStats(wid);
        const float boxW = 304.0f * S;
        const float hdrH = 54.0f * S;
        const float bodyH = 196.0f * S;
        const float x0 = gfx.screenW - boxW - 30.0f * S;
        const float y0 = gfx.screenH - hdrH - bodyH - 46.0f * S;
        const float padX = 14.0f * S;

        if (state.inVehicle) DrawStatsCardPager(x0, y0, boxW, S, a, false);

        // Theme-accented weapon name header band
        const auto& wth = GetGtaTheme(cfg.wheelThemePreset);
        gfx.DrawRect(x0, y0, boxW, hdrH, UI::RGBA(36, 48, 66, static_cast<uint8_t>(236 * a)));
        gfx.DrawText(GetWeaponName(wid), x0 + padX, y0 + 6.0f * S, UI::FontStyle::BebasCaps, 22.0f * S,
            UI::WithAlpha(wth.accent, a), UI::Align::Left, false);
        gfx.DrawText(st.subtitle, x0 + padX, y0 + 29.0f * S, UI::FontStyle::BebasCaps, 17.0f * S,
            UI::RGBA(238, 242, 248, static_cast<uint8_t>(240 * a)), UI::Align::Left, false);

        // Dark charcoal stats body
        float by = y0 + hdrH;
        gfx.DrawRect(x0, by, boxW, bodyH, UI::RGBA(24, 28, 34, static_cast<uint8_t>(232 * a)));

        struct StatRow { const char* name; float val; };
        const StatRow rows[4] = {
            { "DAMAGE",   st.damage },
            { "ACCURACY", st.accuracy },
            { "HANDLING", st.handling },
            { "RANGE",    st.range }
        };

        const float barW = boxW - padX * 2.0f;
        const float barH = 5.5f * S;
        for (int i = 0; i < 4; ++i) {
            float ry = by + 12.0f * S + static_cast<float>(i) * 45.0f * S;
            gfx.DrawText(rows[i].name, x0 + padX, ry, UI::FontStyle::BebasCaps, 17.5f * S,
                UI::RGBA(236, 240, 246, static_cast<uint8_t>(240 * a)), UI::Align::Left, false);

            char vBuf[16]{};
            std::snprintf(vBuf, sizeof(vBuf), "%.1f", rows[i].val);
            gfx.DrawText(vBuf, x0 + boxW - padX, ry, UI::FontStyle::BebasCaps, 18.0f * S,
                UI::RGBA(244, 248, 252, static_cast<uint8_t>(245 * a)), UI::Align::Right, false);

            float barY = ry + 23.0f * S;
            float frac = Clamp01(rows[i].val / 10.0f);
            float fillW = barW * frac;
            // Muted track
            gfx.DrawRect(x0 + padX, barY, barW, barH, UI::RGBA(108, 114, 124, static_cast<uint8_t>(165 * a)));
            // Crisp white fill
            gfx.DrawRect(x0 + padX, barY, fillW, barH, UI::RGBA(244, 247, 252, static_cast<uint8_t>(248 * a)));
            // Vertical tick notch at the end of the filled bar (exact match to screenshot!)
            float tickX = x0 + padX + fillW;
            gfx.DrawRect(tickX - 1.4f * S, barY - 3.5f * S, 2.8f * S, barH + 7.0f * S,
                UI::RGBA(14, 18, 24, static_cast<uint8_t>(235 * a)));
            gfx.DrawRect(tickX - 0.8f * S, barY - 2.5f * S, 1.6f * S, barH + 5.0f * S,
                UI::RGBA(248, 250, 255, static_cast<uint8_t>(255 * a)));
        }
    }

    void DrawWeaponWheelForeground(float S) {
        const float a  = wheelAlpha;
        const float cx = gfx.screenW * 0.5f;
        const float cy = gfx.screenH * 0.515f;
        const float ringR = 236.0f * S;

        const auto& wth = GetGtaTheme(cfg.wheelThemePreset);
        const D3DCOLOR kGold    = UI::WithAlpha(wth.accent,     a);
        const D3DCOLOR kWhite   = UI::WithAlpha(wth.textMain,   a);
        const D3DCOLOR kMuted   = UI::WithAlpha(wth.textMuted,  a);
        const D3DCOLOR kDarkBg  = UI::WithAlpha(wth.panel,      a);
        const D3DCOLOR kEmptyBg = UI::WithAlpha(wth.panel,      0.52f * a);
        const D3DCOLOR kHovBg   = UI::WithAlpha(wth.panelHover, a);

        // Clean floating center hub (NO center circle disc — exact GTA 6 reference!)

        // Top Borderless GTA IV Tab Switcher: [Q]  WEAPONS  |  ITEMS  [E]
        const float hdrY = cy - ringR - 116.0f * S;
        const float tabW = 114.0f * S, tabH = 34.0f * S, gap = 6.0f * S;
        const float pillR = 6.0f * S;
        bool onItems = (wheelTab == 1);

        // Q indicator (clean floating text, NO background box!)
        float qx = cx - tabW - gap * 0.5f - 22.0f * S;
        gfx.DrawText("Q", qx, hdrY + (tabH - 18.0f * S) * 0.5f, UI::FontStyle::BebasCaps, 18.0f * S,
            kGold, UI::Align::Center, true);

        // WEAPONS tab (borderless)
        float wx0 = cx - tabW - gap * 0.5f;
        gfx.DrawRoundedRect(wx0, hdrY, tabW, tabH, pillR,
            onItems ? kDarkBg : UI::RGBA(238, 241, 246, static_cast<uint8_t>(245 * a)), 8);
        gfx.DrawText("WEAPONS", wx0 + tabW * 0.5f, hdrY + (tabH - 20.0f * S) * 0.5f, UI::FontStyle::BebasCaps, 20.0f * S,
            onItems ? kMuted : UI::RGBA(15, 18, 23, static_cast<uint8_t>(255 * a)), UI::Align::Center, false);

        // ITEMS tab (borderless)
        float ix0 = cx + gap * 0.5f;
        gfx.DrawRoundedRect(ix0, hdrY, tabW, tabH, pillR,
            onItems ? UI::RGBA(238, 241, 246, static_cast<uint8_t>(245 * a)) : kDarkBg, 8);
        gfx.DrawText("ITEMS", ix0 + tabW * 0.5f, hdrY + (tabH - 20.0f * S) * 0.5f, UI::FontStyle::BebasCaps, 20.0f * S,
            onItems ? UI::RGBA(15, 18, 23, static_cast<uint8_t>(255 * a)) : kMuted, UI::Align::Center, false);

        // E indicator (clean floating text, NO background box!)
        float ex = ix0 + tabW + 22.0f * S;
        gfx.DrawText("E", ex, hdrY + (tabH - 18.0f * S) * 0.5f, UI::FontStyle::BebasCaps, 18.0f * S,
            kGold, UI::Align::Center, true);

        // Always draw the GTA 6 bottom-left Health Items Dock (Zombix [Z] & Trauma Kit [X])!
        DrawWeaponWheelHealthDock(S, a);

        const float cardW    = 158.0f * S;
        const float cardH    = 96.0f * S;
        const float ammoBarH = 24.0f * S;
        const float boxR     = 9.0f * S;

        if (onItems) {
            struct ItemCard { const char* title; const char* sub; const char* desc; D3DCOLOR accent; };
            char callSub[32]{};
            std::snprintf(callSub, sizeof(callSub), "%s", personalVehModel != 0 ? (personalVehName.empty() ? "SAVED" : personalVehName.c_str()) : "NONE SAVED");

            ItemCard cards[6] = {
                { "SAVE CAR",     "OWNERSHIP","Claim Current/Last Car as Yours",       wth.accent },
                { "CALL CAR",     callSub,    "Deliver Your Personal Car Nearby",      UI::RGBA(120, 206, 238, 255) },
                { "ENGINE",       lastVehEngineOff ? "OFF" : "ON", "Toggle Vehicle Engine", wth.accent },
                { "TRUNK",        lastVehTrunkOpen ? "OPEN" : "CLOSED", "Open or Close Car Trunk", UI::RGBA(212, 218, 226, 255) },
                { "POOL CUE",     "$25  CUT WEP", "Restored Cut Freeroam Melee Weapon", UI::RGBA(118, 232, 192, 255) },
                { "PAY FINE",     state.wantedLevel == 1 ? "$100  1-STAR" : "1-STAR ONLY", "Restored Beta LCPD Traffic Citation (Clears 1 Star)", UI::RGBA(110, 188, 252, 255) }
            };

            const int nItems = 6;
            int safeHover = std::max(0, std::min(wheelHoverSlot, nItems - 1));
            for (int i = 0; i < nItems; ++i) {
                float rad = (-90.0f + i * (360.0f / static_cast<float>(nItems))) * (UI::kPi / 180.0f);
                float sx = cx + std::cos(rad) * ringR;
                float sy = cy + std::sin(rad) * ringR;
                bool hovered = (i == safeHover);
                float cw = hovered ? (cardW + 8.0f * S) : cardW;
                float ch = hovered ? (cardH + 6.0f * S) : cardH;
                float x0 = sx - cw * 0.5f;
                float y0 = sy - ch * 0.5f;

                if (hovered) {
                    gfx.DrawRoundedRect(x0, y0, cw, ch, boxR, kHovBg, 10);
                    gfx.DrawRoundedGradientRectV(x0, y0, cw, 34.0f * S, boxR, boxR, 0.0f, 0.0f,
                        UI::WithAlpha(wth.accent, 0.30f * a), UI::WithAlpha(wth.accent, 0.0f), 10);
                } else {
                    gfx.DrawRoundedRect(x0, y0, cw, ch, boxR, kDarkBg, 10);
                }

                D3DCOLOR ic = hovered ? kGold : UI::WithAlpha(cards[i].accent, 0.90f * a);
                float icy = y0 + 29.0f * S;
                float isz = (hovered ? 24.0f : 21.0f) * S;
                if (i == 0 || i == 1)      gfx.DrawCarBodyIcon(sx, icy, isz * 1.1f, ic);
                else if (i == 2)           gfx.DrawEngineIcon(sx, icy, isz, ic);
                else if (i == 3)           gfx.DrawPinIcon(sx, icy, isz, ic);
                else if (i == 4)           gfx.DrawFlagIcon(sx, icy, isz, ic);
                else                       gfx.DrawShieldIcon(sx, icy, isz, ic);

                gfx.DrawText(cards[i].title, sx, y0 + 49.0f * S, UI::FontStyle::BebasCaps, 19.5f * S,
                    kWhite, UI::Align::Center, false);
                gfx.DrawText(TruncateWithEllipsis(cards[i].sub, 16), sx, y0 + 71.0f * S, UI::FontStyle::CoolveticaBold, 12.5f * S,
                    hovered ? kGold : kMuted, UI::Align::Center, false);
            }

            const auto& sel = cards[safeHover];
            gfx.DrawText(sel.title, cx, cy - 24.0f * S, UI::FontStyle::BebasCaps, 30.0f * S,
                kGold, UI::Align::Center, true);
            gfx.DrawText(sel.desc, cx, cy + 12.0f * S, UI::FontStyle::Coolvetica, 13.5f * S,
                kMuted, UI::Align::Center, true);
            if (state.inVehicle) DrawWeaponWheelVehicleStatsCard(S, a, false);
            return;
        }

        for (int i = 0; i < 8; ++i) {
            float rad = (-90.0f + i * 45.0f) * (UI::kPi / 180.0f);
            float sx = cx + std::cos(rad) * ringR;
            float sy = cy + std::sin(rad) * ringR;

            const auto& slot = wheelSlots[i];
            bool hovered  = (i == wheelHoverSlot);
            bool hasWep   = !slot.weapons.empty();
            float cw = hovered ? (cardW + 8.0f * S) : cardW;
            float ch = hovered ? (cardH + 6.0f * S) : cardH;
            float x0 = sx - cw * 0.5f;
            float y0 = sy - ch * 0.5f;

            WheelSlotWeapon wep{};
            if (hasWep) {
                int idx = std::max(0, std::min(slot.activeIdx, static_cast<int>(slot.weapons.size()) - 1));
                wep = slot.weapons[idx];
            }
            bool showAmmo = hasWep && !IsMeleeWeapon(wep.id);

            // Borderless themed matte card + silky-smooth GPU radial spotlight dome above the ammo strip!
            if (hovered) {
                gfx.DrawRoundedRect(x0, y0, cw, ch, boxR, kHovBg, 10);
                float glowBaseY = showAmmo ? (y0 + ch - ammoBarH) : (y0 + ch - 4.0f * S);
                gfx.DrawEllipticalTopGlow(sx, glowBaseY, cw * 0.49f, 24.0f * S, UI::WithAlpha(wth.accent, 0.62f * a), 48);
                gfx.DrawEllipticalTopGlow(sx, glowBaseY, cw * 0.34f, 12.0f * S, UI::WithAlpha(wth.accent, 0.42f * a), 36);
            } else if (hasWep) {
                gfx.DrawRoundedRect(x0, y0, cw, ch, boxR, kDarkBg, 10);
            } else {
                gfx.DrawRoundedRect(x0, y0, cw, ch, boxR, kEmptyBg, 10);
            }

            if (hasWep) {
                float iconAreaH = showAmmo ? (ch - ammoBarH - 20.0f * S) : (ch - 30.0f * S);
                if (wep.id == 46) {
                    gfx.DrawBrickIcon(sx, y0 + 11.0f * S + iconAreaH * 0.5f, 34.0f * S,
                        hovered ? kGold : UI::RGBA(220, 194, 158, static_cast<uint8_t>(245 * a)));
                } else {
                    const UI::CachedTexture* icon = GetWeaponIcon(wep.id);
                    if (icon) {
                        gfx.DrawImageFit(icon, x0 + 28.0f * S, y0 + 10.0f * S, cw - 56.0f * S, iconAreaH,
                            UI::RGBA(255, 255, 255, static_cast<uint8_t>((hovered ? 255 : 228) * a)), UI::Align::Center, true);
                    } else {
                        gfx.DrawText(GetWeaponName(wep.id), sx, sy - 9.0f * S, UI::FontStyle::BebasCaps, 16.0f * S,
                            kWhite, UI::Align::Center, true);
                    }
                }

                // Multi-weapon slot indicator dots + counter (SCROLL to cycle!)
                if (slot.weapons.size() > 1) {
                    int nW = static_cast<int>(slot.weapons.size());
                    float dotGap = 7.0f * S;
                    float startDx = x0 + cw - 12.0f * S - (nW - 1) * dotGap;
                    float dotY = y0 + 10.0f * S;
                    for (int d = 0; d < nW; ++d) {
                        bool isAct = (d == slot.activeIdx);
                        gfx.DrawCircle(startDx + d * dotGap, dotY, (isAct ? 2.6f : 1.8f) * S,
                            isAct ? kGold : UI::RGBA(150, 158, 170, static_cast<uint8_t>(140 * a)), 10);
                    }
                }

                if (showAmmo) {
                    float barY = y0 + ch - ammoBarH;
                    // Sleek dark-indigo ammo footer bar (exact match to reference!)
                    gfx.DrawRoundedRect4(x0, barY, cw, ammoBarH, 0.0f, 0.0f, boxR, boxR,
                        hovered ? UI::RGBA(40, 48, 66, static_cast<uint8_t>(242 * a))
                                : UI::RGBA(28, 33, 48, static_cast<uint8_t>(228 * a)), 10);

                    uint32_t magSize = GetWeaponClipSize(wep.id);
                    float sz = 14.5f * S;
                    float ammoTextY = barY + (ammoBarH - sz) * 0.5f - 1.0f * S;
                    if (magSize <= 1) {
                        char tBuf[16]{};
                        std::snprintf(tBuf, sizeof(tBuf), "%u", wep.ammoTotal);
                        gfx.DrawText(tBuf, sx, ammoTextY, UI::FontStyle::CoolveticaBold, sz,
                            hovered ? kGold : kWhite, UI::Align::Center, false);
                    } else {
                        uint32_t reserve = (wep.ammoTotal > wep.ammoClip) ? (wep.ammoTotal - wep.ammoClip) : 0;
                        char cBuf[16]{}, rBuf[16]{};
                        std::snprintf(cBuf, sizeof(cBuf), "%u", wep.ammoClip);
                        std::snprintf(rBuf, sizeof(rBuf), "%u", reserve);
                        float wC = gfx.MeasureTextWidth(cBuf, UI::FontStyle::CoolveticaBold, sz);
                        float wR = gfx.MeasureTextWidth(rBuf, UI::FontStyle::Coolvetica, sz);
                        float totalW = wC + 6.0f * S + wR;
                        float tx = sx - totalW * 0.5f;
                        gfx.DrawText(cBuf, tx, ammoTextY, UI::FontStyle::CoolveticaBold, sz,
                            hovered ? kGold : kWhite, UI::Align::Left, false);
                        gfx.DrawText(rBuf, tx + wC + 6.0f * S, ammoTextY, UI::FontStyle::Coolvetica, sz,
                            kMuted, UI::Align::Left, false);
                    }
                }
            } else {
                gfx.DrawText(slot.category, sx, sy - 8.5f * S, UI::FontStyle::BebasCaps, 14.5f * S,
                    UI::RGBA(150, 158, 170, static_cast<uint8_t>(110 * a)), UI::Align::Center, false);
            }
        }

        // Clean Floating Center Hub Text (Smaller & theme-accented — exact GTA 6 reference!)
        const auto& selSlot = wheelSlots[wheelHoverSlot];
        if (!selSlot.weapons.empty()) {
            int idx = std::max(0, std::min(selSlot.activeIdx, static_cast<int>(selSlot.weapons.size()) - 1));
            const auto& sw = selSlot.weapons[idx];
            gfx.DrawText(GetWeaponName(sw.id), cx, cy - 22.0f * S, UI::FontStyle::BebasCaps, 22.5f * S,
                kGold, UI::Align::Center, true);
            const char* typeSub = IsMeleeWeapon(sw.id) ? selSlot.category : GetWeaponStats(sw.id).subtitle;
            gfx.DrawText(typeSub, cx, cy + 4.0f * S, UI::FontStyle::BebasCaps, 14.5f * S,
                kWhite, UI::Align::Center, true);
            if (selSlot.weapons.size() > 1) {
                char scBuf[32]{};
                std::snprintf(scBuf, sizeof(scBuf), "SCROLL  (%d / %d)", idx + 1, static_cast<int>(selSlot.weapons.size()));
                gfx.DrawText(scBuf, cx, cy + 23.0f * S, UI::FontStyle::Coolvetica, 11.5f * S,
                    kMuted, UI::Align::Center, false);
            }
            // Bottom-Right GTA 6 Weapon Stats Card (automatically hides for Melee & Unarmed!)
            DrawWeaponWheelStatsCard(S, a, sw.id);
        } else {
            gfx.DrawText(selSlot.category, cx, cy - 18.0f * S, UI::FontStyle::BebasCaps, 20.5f * S,
                kMuted, UI::Align::Center, true);
            gfx.DrawText("EMPTY SLOT", cx, cy + 5.0f * S, UI::FontStyle::BebasCaps, 13.5f * S,
                UI::RGBA(130, 138, 150, static_cast<uint8_t>(170 * a)), UI::Align::Center, true);
            if (state.inVehicle) DrawWeaponWheelVehicleStatsCard(S, a, false);
        }
    }

    // =========================================================================
    // 6. GTA 6 CINEMATIC WASTED (RED) & BUSTED (BLUE) OVERLAY
    //    Screen turns grey first -> then filmic multiply tint + vignette + giant
    //    lowercase Pricedown "busted" / "wasted" slams into center screen!
    // =========================================================================
    void DrawWastedBustedOverlay(float S) {
        if (deathKind == DeathArrestKind::None) return;
        const float ovA  = Clamp01(deathOverlayAlpha);
        const float txtA = Clamp01(deathTextAlpha);
        if (ovA <= 0.01f && txtA <= 0.01f) return;

        const bool  isBusted = (deathKind == DeathArrestKind::Busted);
        const float W = gfx.screenW;
        const float H = gfx.screenH;

        // 1) Filmic Multiply Color-Grade Pass over GTA IV's greyscale scene!
        //    Keeps deep blacks pitch-black while turning midtones/highlights rich blue (Busted) or red (Wasted).
        if (ovA > 0.01f) {
            if (isBusted) {
                gfx.DrawMultiplyRect(0.0f, 0.0f, W, H, 76, 168, 244, ovA * 0.94f);
                // Moody deep navy atmospheric wash
                gfx.DrawRect(0.0f, 0.0f, W, H, UI::RGBA(6, 28, 58, static_cast<uint8_t>(72 * ovA)));
            } else {
                gfx.DrawMultiplyRect(0.0f, 0.0f, W, H, 242, 62, 76, ovA * 0.94f);
                // Moody deep crimson atmospheric wash
                gfx.DrawRect(0.0f, 0.0f, W, H, UI::RGBA(58, 6, 12, static_cast<uint8_t>(76 * ovA)));
            }

            // 2) Deep 4-Edge Cinematic Vignette (mirrors the dark perimeter in the GTA 6 reference!)
            D3DCOLOR vigTop = isBusted
                ? UI::RGBA(2, 10, 22, static_cast<uint8_t>(205 * ovA))
                : UI::RGBA(22, 2, 6,  static_cast<uint8_t>(208 * ovA));
            D3DCOLOR vigSide = isBusted
                ? UI::RGBA(2, 10, 22, static_cast<uint8_t>(185 * ovA))
                : UI::RGBA(22, 2, 6,  static_cast<uint8_t>(188 * ovA));
            D3DCOLOR vigClear = isBusted ? UI::RGBA(2, 10, 22, 0) : UI::RGBA(22, 2, 6, 0);

            float vigH = H * 0.30f;
            float vigW = W * 0.24f;
            gfx.DrawGradientRectV(0.0f, 0.0f,      W, vigH, vigTop,   vigClear);
            gfx.DrawGradientRectV(0.0f, H - vigH,  W, vigH, vigClear, vigTop);
            gfx.DrawGradientRectH(0.0f, 0.0f,      vigW, H, vigSide,  vigClear);
            gfx.DrawGradientRectH(W - vigW, 0.0f,  vigW, H, vigClear, vigSide);

            // 3) Brief cinematic impact flash right when the overlay hits (0.72s .. 0.98s)
            float sinceHit = deathElapsed - 0.72f;
            if (sinceHit >= 0.0f && sinceHit < 0.28f) {
                float f = 1.0f - (sinceHit / 0.28f);
                f = f * f;
                D3DCOLOR flashCol = isBusted
                    ? UI::RGBA(140, 215, 255, static_cast<uint8_t>(48 * f * ovA))
                    : UI::RGBA(255, 130, 145, static_cast<uint8_t>(52 * f * ovA));
                gfx.DrawRect(0.0f, 0.0f, W, H, flashCol);
            }
        }

        // 4) Giant Centered Lowercase Pricedown "busted" / "wasted" Title with smooth scale-punch!
        if (txtA > 0.01f) {
            float sinceTxt = std::max(0.0f, deathElapsed - 0.76f);
            float punchT   = Clamp01(sinceTxt / 0.28f);
            float easeOut  = 1.0f - (1.0f - punchT) * (1.0f - punchT) * (1.0f - punchT);
            float scale    = 1.13f - 0.13f * easeOut;

            float glowF = (sinceTxt < 0.45f) ? (1.0f - sinceTxt / 0.45f) : 0.0f;
            D3DCOLOR aura = isBusted
                ? UI::RGBA(110, 205, 255, static_cast<uint8_t>(75 * glowF * txtA))
                : UI::RGBA(255, 95, 112,  static_cast<uint8_t>(80 * glowF * txtA));

            // Use screen-height scale (independent of user HUD uiScale so the title always fills center cinematically!)
            float titleS  = H / 1080.0f;
            float baseSz  = 152.0f * titleS;
            const char* label = isBusted ? "busted" : "wasted";

            gfx.DrawTextCenteredScaled(label, W * 0.5f, H * 0.485f,
                UI::FontStyle::PricedownTitle, baseSz, scale,
                UI::RGBA(252, 254, 255, static_cast<uint8_t>(255 * txtA)), aura);
        }
        (void)S;
    }
};
