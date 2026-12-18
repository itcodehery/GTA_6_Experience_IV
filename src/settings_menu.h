#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <algorithm>
#include "config.h"
#include "renderer.h"

namespace SettingsUI {

enum class SettingId : int {
    // GAMEPLAY
    BetterVehHandling = 0,
    BetterWepHandling,
    FuelSystem,
    FuelRatePreset,
    FocusAbility,
    FocusSlowMoPreset,
    PassiveRegen,
    PersonalCar,
    TrunkStash,
    WitnessSystem,
    StoreRobbery,
    PhotoMode,
    HeatEvidence,
    VehSwapEvade,
    HardcoreNoCops,

    // MAP & RADAR
    StartMapIn2D,
    WorldMapLightMode,
    Enable3DMinimap,
    Auto3DMinimapCar,
    RadarDayNight,
    RadarExpand,
    CustomArrow,
    TurnSigns3D,
    IslandLogos,

    // HUD & UI
    MapThemePreset,
    WheelThemePreset,
    CustomReticle,
    CompassBar,
    DynamicStatusBars,
    AlwaysShowVehStatus,
    SpeedometerRing,
    UnitsMph,
    Clock24H,
    WeatherAlerts,
    CashDeltas,
    KillMarker,
    RadioCard,
    WastedBusted,
    LcpdDispatch,
    DamageArcs,

    // CAMERA & QOL
    VehCamAutoCenter,
    FreeFootCam,
    CarFlip,
    DynamicSpeedFov,
    SpeedFovPreset,
    RememberWeapon,
    WheelSlowMoPreset,
    HudScalePreset
};

struct SettingItem {
    SettingId   id;
    int         tab;   // 0=GAMEPLAY, 1=MAP & RADAR, 2=HUD & UI, 3=CAMERA & QOL
    bool        isBool;
    const char* name;
    const char* desc1;
    const char* desc2;
};

class ModSettingsMenu {
public:
    int  activeTab    = 0;
    int  selectedRow  = 0;
    int  scrollOffset = 0;

    bool prevUp    = false, prevDown  = false;
    bool prevLeft  = false, prevRight = false;
    bool prevEnter = false, prevQ     = false, prevE = false;
    bool prevLmb   = false;

    std::string statusBanner;
    float       statusTimer = 0.0f;

    static const std::vector<SettingItem>& AllItems() {
        static const std::vector<SettingItem> kItems = {
            // --- 0: GAMEPLAY ---
            { SettingId::BetterVehHandling, 0, true,  "Better Vehicle Handling",
              "Replaces GTA IV's floaty boat-like suspension with crisp, weighty grip, responsive brakes, and balanced acceleration.",
              "Swaps handling.dat cleanly from backups. Takes effect on next game launch." },
            { SettingId::BetterWepHandling, 0, true,  "Better Weapon Handling",
              "Doubles weapon damage (2x), boosts accuracy across all firearms, and slightly lowers rate of fire for punchier gunplay.",
              "Swaps WeaponInfo.xml cleanly from backups. Takes effect on next game launch." },
            { SettingId::FuelSystem, 0, true,  "Vehicle Fuel System",
              "Adds live fuel consumption, a 3rd fuel ring next to Engine & Body, stalling at 0%, and refueling + light repair at all 12 gas stations.",
              "Hold E at any Liberty City gas station pump to refuel." },
            { SettingId::FuelRatePreset, 0, false, "Fuel Consumption Rate",
              "Controls how quickly vehicles burn fuel while driving across Liberty City.",
              "Choose from 5 presets: Realistic (slow real-world burn) up to Demanding." },
            { SettingId::FocusAbility, 0, true,  "Focus & Scanner Ability",
              "Press Caps Lock to trigger combat slow-motion Focus or scan nearby peds and threats out of combat.",
              "Powered by the purple Focus bar that recharges automatically." },
            { SettingId::FocusSlowMoPreset, 0, false, "Focus Slow-Mo Speed",
              "Sets how deeply time slows down when Focus is activated during combat.",
              "Cinematic (0.25x), Balanced (0.38x), or Subtle (0.55x)." },
            { SettingId::PassiveRegen, 0, true,  "Passive Health Regen",
              "Gradually restores Niko's health up to 50% when out of combat and not wanted, like GTA V & GTA VI.",
              "Use Zombix or a Trauma Kit from the Items wheel to heal past 50%." },
            { SettingId::PersonalCar, 0, true,  "Personal Vehicle System",
              "Save your favorite car via the Items wheel to track it on the map, compass, and call it to your location anytime.",
              "Persists across sessions in GTA6HUD_PersonalCar.ini." },
            { SettingId::TrunkStash, 0, true,  "Trunk Weapon Stash",
              "Walk up to the rear of your car on foot to open the trunk and stash or retrieve long guns (rifles, shotguns, snipers, RPG).",
              "Uses GTA 6 borderless 3D floating prompts right on the trunk." },
            { SettingId::WitnessSystem, 0, true,  "LCPD Witness System",
              "When you commit a street crime with no wanted level, a nearby civilian may try to report you—intimidate or stop them before the timer fills.",
              "Ties directly into your Heat & Evidence system." },
            { SettingId::StoreRobbery, 0, true,  "Store & Diner Hold-Ups",
              "Aim a firearm inside Burger Shot, Cluckin' Bell, Diners, or Shops to hold up the cash register for quick cash and LCPD heat.",
              "Each shop goes on a 3-minute cooldown after being hit." },
            { SettingId::PhotoMode, 0, true,  "Cinematic Photo Mode (F6)",
              "Press F6 to pause the game, hide the HUD & minimap, apply GTA 6 filters, lighting & aspect ratios, and snap screenshots.",
              "Restores GTA IV's cut CAMERA slot as a full modern GTA 6 Photo Mode." },
            { SettingId::HeatEvidence, 0, true,  "Heat & Evidence Badges",
              "Displays live LCPD evidence icons (Visual ID, Armed, Vehicle) below your wanted stars during pursuits.",
              "Shows what police currently know about you." },
            { SettingId::VehSwapEvade, 0, true,  "Vehicle Swap Evasion",
              "Switching into a clean vehicle while out of police sight clears the Vehicle tag and drops 1 wanted star.",
              "Rewards smart getaway tactics." },
            { SettingId::HardcoreNoCops, 0, true,  "Hardcore No Cop Blips",
              "Hides flashing police icons from the minimap and replaces them with subtle directional edge glow warnings.",
              "For intense, realistic Liberty City chases." },

            // --- 1: MAP & RADAR ---
            { SettingId::StartMapIn2D, 1, true,  "Start World Map in 2D Mode",
              "Opens the M World Map directly in top-down 2D view instead of zooming into the 3D skyline.",
              "You can always press V inside the map to return to 2D view." },
            { SettingId::WorldMapLightMode, 1, true,  "World Map Light Mode",
              "Switches the World Map terrain, water, roads, and 3D buildings to bright GTA VI coastal Light Mode while keeping your chosen UI color theme.",
              "Applies instantly." },
            { SettingId::Enable3DMinimap, 1, true,  "Enable 3D Minimap",
              "Allows the minimap to render Liberty City in live tilted 3D with real vector roads and architectural buildings.",
              "Press N in-game to toggle 3D Minimap on or off manually." },
            { SettingId::Auto3DMinimapCar, 1, true,  "Auto 3D Minimap on Car Entry",
              "Automatically switches the minimap to 3D view for 9 seconds whenever you enter a vehicle, then returns to 2D.",
              "If you already turned 3D Minimap on manually, it stays on." },
            { SettingId::RadarDayNight, 1, true,  "Day / Night Minimap Mode",
              "Automatically adapts both 2D and 3D minimaps between crisp Light Mode during daytime and Dark Mode at night.",
              "Follows Liberty City's live in-game clock." },
            { SettingId::RadarExpand, 1, true,  "Minimap Expand (Hold Z)",
              "Hold Z to smoothly expand the minimap's width and height while viewing surrounding streets, and release to shrink back.",
              "Works smoothly in both 2D and 3D minimap modes." },
            { SettingId::CustomArrow, 1, true,  "Custom Player Arrow",
              "Replaces GTA IV's blurry vanilla minimap triangle with a razor-sharp modern vector arrow and camera cone.",
              "Automatically matches Day and Night minimap contrast." },
            { SettingId::TurnSigns3D, 1, true,  "3D In-World Street Turn Signs",
              "Projects floating holographic GPS turn indicators directly above upcoming intersections in the 3D world.",
              "Color shifts subtly if you are approaching a turn too fast." },
            { SettingId::IslandLogos, 1, true,  "Area Indicators (Island Logos)",
              "Shows bespoke, vibe-matched logos at the top-center when crossing between Algonquin, Broker & Dukes, Bohan, and Alderney.",
              "Inspired by GTA VI's regional area banners." },

            // --- 2: HUD & UI ---
            { SettingId::MapThemePreset, 2, false, "Map & Menu Color Theme",
              "Changes the color scheme of the 3D World Map, Settings Menu, active GPS highlights, and accents.",
              "Choose from 7 classic GTA series color palettes." },
            { SettingId::WheelThemePreset, 2, false, "Weapon Switcher Theme",
              "Changes the color palette of the borderless TAB Weapon & Items Switcher.",
              "Choose from 7 classic GTA series color palettes." },
            { SettingId::CustomReticle, 2, true,  "Custom GTA 6 Reticles",
              "Replaces GTA IV's static crosshair with unique, recoil-reactive GTA 6 T-reticles tailored to each weapon class.",
              "Auto-hides cleanly when using a Sniper Scope." },
            { SettingId::CompassBar, 2, true,  "Top Compass Bar",
              "Displays a sleek top-center compass with cardinal bearings, nearby gas stations, personal car, and waypoints.",
              "Hides automatically when the weapon wheel is open." },
            { SettingId::DynamicStatusBars, 2, true,  "Dynamic Auto-Fade Status Bars",
              "Health, Armor, Stamina, and Focus bars stay cleanly hidden until they change, keeping your screen immersive.",
              "Tap H anytime to briefly pulse all HUD elements." },
            { SettingId::SpeedometerRing, 2, true,  "Circular Speedometer Ring",
              "Shows a clean circular speedometer ring to the right of the minimap while driving, matching the vehicle rings.",
              "Respects your MPH / KM/H unit preference." },
            { SettingId::UnitsMph, 2, false, "Units of Measurement",
              "Switches speedometer, GPS distances, and 3D map marker distances between Imperial (MPH / MI) and Metric (KM/H / KM).",
              "Applies instantly across the entire HUD." },
            { SettingId::Clock24H, 2, false, "Clock Format",
              "Switches the minimap and World Map clock between 24-Hour (19:45) and 12-Hour (7:45 PM) format.",
              "Applies instantly." },
            { SettingId::WeatherAlerts, 2, true,  "Weather & Wet-Road Alerts",
              "Shows a subtle phone-style Wet / Storm road condition alert above the minimap during Liberty City rainstorms.",
              "Also subtly reduces wet-road braking traction." },
            { SettingId::CashDeltas, 2, true,  "Cash Change Notifications",
              "Displays a sleek '+ $200' or '- $50' notification with a circular green wallet icon whenever your cash changes.",
              "Appears cleanly on the right side of the screen." },
            { SettingId::KillMarker, 2, true,  "Kill Confirmation Marker",
              "Flashes a subtle red X at the center reticle when an enemy is eliminated.",
              "Gives crisp, modern combat feedback." },
            { SettingId::RadioCard, 2, true,  "Radio Song & Artist Card",
              "Displays the current Liberty City radio station logo, track title, and artist when entering a car or changing stations.",
              "Fades out cleanly after a few seconds." },
            { SettingId::AlwaysShowVehStatus, 2, true,  "Persistent Car Status Rings",
              "Keep the Engine, Body, and Fuel status rings visible at all times while driving. Turn Off to auto-hide when unused (press H anytime to reveal).",
              "Automatically fades in on damage, low fuel, or at gas stations when Off." },
            { SettingId::WastedBusted, 2, true,  "Cinematic Wasted / Busted Screen",
              "Replaces the default death/arrest screen with a dramatic tinted vignette and bold Pricedown title.",
              "Matches GTA VI's cinematic style." },
            { SettingId::LcpdDispatch, 2, true,  "LCPD Dispatch Strip",
              "Shows live pursuing ground and air unit counts under the compass while wanted by the LCPD.",
              "Updates dynamically as helicopters or cruisers join." },
            { SettingId::DamageArcs, 2, true,  "Directional Damage Arcs",
              "Shows crisp directional red indicators around the center screen pointing toward whoever just shot Niko.",
              "Helps you locate attackers instantly in firefights." },

            // --- 3: CAMERA & QOL ---
            { SettingId::VehCamAutoCenter, 3, true,  "Vehicle Camera Auto-Center",
              "Lets the camera smoothly follow behind your car during turns while still allowing free mouse look anytime.",
              "Turn Off if you prefer 100% manual mouse steering of the car camera." },
            { SettingId::FreeFootCam, 3, true,  "Free On-Foot Mouse Camera",
              "Disables GTA IV's stiff on-foot camera auto-centering so looking around while walking feels smooth and modern.",
              "Great for mouse & keyboard play." },
            { SettingId::CarFlip, 3, true,  "Flip Overturned Cars (A / D)",
              "Hold A or D while your car is upside down to roll it back onto its wheels, just like GTA V.",
              "Saves you from losing your ride on bad landings." },
            { SettingId::DynamicSpeedFov, 3, true,  "Dynamic High-Speed FOV",
              "Smoothly widens the camera field of view as you accelerate to high speeds for an exhilarating sense of speed.",
              "Adjust intensity with the Speed FOV Strength preset below." },
            { SettingId::SpeedFovPreset, 3, false, "Speed FOV Strength",
              "Controls how much extra FOV is added at top speed while driving.",
              "Subtle (+5 deg), Balanced (+8.5 deg), or Intense (+13 deg)." },
            { SettingId::RememberWeapon, 3, true,  "Remember Weapon on Car Exit",
              "Automatically re-equips the weapon you were holding before getting into a vehicle when you step back out.",
              "No more stepping out of a car empty-handed in a shootout." },
            { SettingId::WheelSlowMoPreset, 3, false, "Weapon Wheel Slow-Mo",
              "Sets how much time slows down while holding TAB to choose a weapon or item.",
              "Off (1.0x), Light (0.5x), Standard (0.25x), or Deep (0.12x)." },
            { SettingId::HudScalePreset, 3, false, "HUD Scale Preset",
              "Scales all HUD widgets, fonts, compass, and wheel cards cleanly across any resolution.",
              "Choose from 5 clean presets: Compact (0.85x) to XL (1.45x)." }
        };
        return kItems;
    }

    static std::vector<const SettingItem*> ItemsForTab(int tab) {
        std::vector<const SettingItem*> out;
        for (const auto& it : AllItems()) {
            if (it.tab == tab) out.push_back(&it);
        }
        return out;
    }

    // Preset index helpers
    static int FuelPresetIdx(float mul) {
        static const float kVals[5] = { 0.35f, 0.65f, 1.00f, 1.35f, 1.75f };
        int best = 2; float bd = 99.0f;
        for (int i = 0; i < 5; ++i) { float d = std::fabs(mul - kVals[i]); if (d < bd) { bd = d; best = i; } }
        return best;
    }
    static int FocusSlowPresetIdx(float v) {
        static const float kVals[3] = { 0.25f, 0.38f, 0.55f };
        int best = 1; float bd = 99.0f;
        for (int i = 0; i < 3; ++i) { float d = std::fabs(v - kVals[i]); if (d < bd) { bd = d; best = i; } }
        return best;
    }
    static int SpeedFovPresetIdx(float v) {
        static const float kVals[3] = { 5.0f, 8.5f, 13.0f };
        int best = 1; float bd = 99.0f;
        for (int i = 0; i < 3; ++i) { float d = std::fabs(v - kVals[i]); if (d < bd) { bd = d; best = i; } }
        return best;
    }
    static int WheelSlowPresetIdx(float v) {
        static const float kVals[4] = { 1.0f, 0.50f, 0.25f, 0.12f };
        int best = 2; float bd = 99.0f;
        for (int i = 0; i < 4; ++i) { float d = std::fabs(v - kVals[i]); if (d < bd) { bd = d; best = i; } }
        return best;
    }
    static int HudScalePresetIdx(float v) {
        static const float kVals[5] = { 0.85f, 1.00f, 1.15f, 1.30f, 1.45f };
        int best = 1; float bd = 99.0f;
        for (int i = 0; i < 5; ++i) { float d = std::fabs(v - kVals[i]); if (d < bd) { bd = d; best = i; } }
        return best;
    }

    static bool GetBoolValue(const HudConfig& cfg, SettingId id) {
        switch (id) {
            case SettingId::BetterVehHandling: return cfg.betterVehHandling;
            case SettingId::BetterWepHandling: return cfg.betterWepHandling;
            case SettingId::FuelSystem:        return cfg.enableFuelSystem;
            case SettingId::FocusAbility:      return cfg.enableFocus;
            case SettingId::PassiveRegen:      return cfg.enablePassiveRegen;
            case SettingId::PersonalCar:       return cfg.enablePersonalCar;
            case SettingId::TrunkStash:        return cfg.enableTrunkStash;
            case SettingId::WitnessSystem:     return cfg.enableWitnessSystem;
            case SettingId::StoreRobbery:      return cfg.enableStoreRobbery;
            case SettingId::PhotoMode:         return cfg.enablePhotoMode;
            case SettingId::HeatEvidence:      return cfg.showHeatEvidence;
            case SettingId::VehSwapEvade:      return cfg.enableVehSwapEvade;
            case SettingId::HardcoreNoCops:    return cfg.hardcoreNoCopBlips;
            case SettingId::StartMapIn2D:      return cfg.startMapIn2D;
            case SettingId::WorldMapLightMode: return cfg.worldMapLightMode;
            case SettingId::Enable3DMinimap:   return cfg.enable3DMinimap;
            case SettingId::Auto3DMinimapCar:  return cfg.auto3DMinimapCar;
            case SettingId::RadarDayNight:     return cfg.enableRadarDayNight;
            case SettingId::RadarExpand:       return cfg.enableRadarExpand;
            case SettingId::CustomArrow:       return cfg.showCustomArrow;
            case SettingId::TurnSigns3D:       return cfg.show3DTurnSigns;
            case SettingId::IslandLogos:       return cfg.showIslandLogos;
            case SettingId::CustomReticle:     return cfg.showCustomReticle;
            case SettingId::CompassBar:        return cfg.showCompass;
            case SettingId::DynamicStatusBars:   return cfg.dynamicStatusBars;
            case SettingId::AlwaysShowVehStatus: return cfg.alwaysShowVehStatus;
            case SettingId::SpeedometerRing:   return cfg.showSpeedometer;
            case SettingId::WeatherAlerts:     return cfg.enableWeatherAlerts;
            case SettingId::CashDeltas:        return cfg.showCashDeltas;
            case SettingId::KillMarker:        return cfg.showKillMarker;
            case SettingId::RadioCard:         return cfg.showRadioCard;
            case SettingId::WastedBusted:      return cfg.showWastedBusted;
            case SettingId::LcpdDispatch:      return cfg.showLcpdDispatch;
            case SettingId::DamageArcs:        return cfg.showDamageArcs;
            case SettingId::VehCamAutoCenter:  return cfg.vehCamAutoCenter;
            case SettingId::FreeFootCam:       return cfg.disableCamAutoCenter;
            case SettingId::CarFlip:           return cfg.enableCarFlip;
            case SettingId::DynamicSpeedFov:   return cfg.enableSpeedFov;
            case SettingId::RememberWeapon:    return cfg.rememberFootWeapon;
            default: return false;
        }
    }

    static std::string GetPresetLabel(const HudConfig& cfg, SettingId id, int& outIdx, int& outCount) {
        outIdx = 0; outCount = 1;
        switch (id) {
            case SettingId::FuelRatePreset: {
                static const char* kN[5] = { "Realistic", "Relaxed", "Standard", "Brisk", "Demanding" };
                outIdx = FuelPresetIdx(cfg.fuelDrainMul); outCount = 5; return kN[outIdx];
            }
            case SettingId::FocusSlowMoPreset: {
                static const char* kN[3] = { "Cinematic", "Balanced", "Subtle" };
                outIdx = FocusSlowPresetIdx(cfg.focusSlowMo); outCount = 3; return kN[outIdx];
            }
            case SettingId::MapThemePreset:
                outIdx = cfg.mapThemePreset; outCount = 7; return GetGtaTheme(outIdx).name;
            case SettingId::WheelThemePreset:
                outIdx = cfg.wheelThemePreset; outCount = 7; return GetGtaTheme(outIdx).name;
            case SettingId::UnitsMph:
                outIdx = cfg.useMph ? 0 : 1; outCount = 2; return cfg.useMph ? "MPH / Miles" : "KM/H / KM";
            case SettingId::Clock24H:
                outIdx = cfg.clock24Hour ? 0 : 1; outCount = 2; return cfg.clock24Hour ? "24-Hour" : "12-Hour";
            case SettingId::SpeedFovPreset: {
                static const char* kN[3] = { "Subtle", "Balanced", "Intense" };
                outIdx = SpeedFovPresetIdx(cfg.speedFovMaxAdd); outCount = 3; return kN[outIdx];
            }
            case SettingId::WheelSlowMoPreset: {
                static const char* kN[4] = { "Off", "Light", "Standard", "Deep" };
                outIdx = WheelSlowPresetIdx(cfg.wheelSlowMo); outCount = 4; return kN[outIdx];
            }
            case SettingId::HudScalePreset: {
                static const char* kN[5] = { "Compact", "Standard", "Large", "Extra Large", "XL" };
                outIdx = HudScalePresetIdx(cfg.uiScale); outCount = 5; return kN[outIdx];
            }
            default: return "";
        }
    }

    void AdjustSetting(HudConfig& cfg, SettingId id, int dir) {
        switch (id) {
            case SettingId::BetterVehHandling:
                cfg.betterVehHandling = !cfg.betterVehHandling;
                cfg.ApplyHandlingFiles();
                statusBanner = cfg.betterVehHandling ? "BETTER VEHICLE HANDLING ENABLED (RESTART GAME TO APPLY)"
                                                     : "VANILLA VEHICLE HANDLING RESTORED (RESTART GAME TO APPLY)";
                statusTimer = 4.0f;
                break;
            case SettingId::BetterWepHandling:
                cfg.betterWepHandling = !cfg.betterWepHandling;
                cfg.ApplyWeaponFiles();
                statusBanner = cfg.betterWepHandling ? "BETTER WEAPON HANDLING ENABLED (RESTART GAME TO APPLY)"
                                                     : "VANILLA WEAPON HANDLING RESTORED (RESTART GAME TO APPLY)";
                statusTimer = 4.0f;
                break;
            case SettingId::FuelSystem:        cfg.enableFuelSystem     = !cfg.enableFuelSystem; break;
            case SettingId::FuelRatePreset: {
                static const float kV[5] = { 0.35f, 0.65f, 1.00f, 1.35f, 1.75f };
                int idx = (FuelPresetIdx(cfg.fuelDrainMul) + dir + 5) % 5;
                cfg.fuelDrainMul = kV[idx];
                break;
            }
            case SettingId::FocusAbility:      cfg.enableFocus          = !cfg.enableFocus; break;
            case SettingId::FocusSlowMoPreset: {
                static const float kV[3] = { 0.25f, 0.38f, 0.55f };
                int idx = (FocusSlowPresetIdx(cfg.focusSlowMo) + dir + 3) % 3;
                cfg.focusSlowMo = kV[idx];
                break;
            }
            case SettingId::PassiveRegen:      cfg.enablePassiveRegen   = !cfg.enablePassiveRegen; break;
            case SettingId::PersonalCar:       cfg.enablePersonalCar    = !cfg.enablePersonalCar; break;
            case SettingId::TrunkStash:        cfg.enableTrunkStash     = !cfg.enableTrunkStash; break;
            case SettingId::WitnessSystem:     cfg.enableWitnessSystem  = !cfg.enableWitnessSystem; break;
            case SettingId::StoreRobbery:      cfg.enableStoreRobbery   = !cfg.enableStoreRobbery; break;
            case SettingId::PhotoMode:         cfg.enablePhotoMode      = !cfg.enablePhotoMode; break;
            case SettingId::HeatEvidence:      cfg.showHeatEvidence     = !cfg.showHeatEvidence; break;
            case SettingId::VehSwapEvade:      cfg.enableVehSwapEvade   = !cfg.enableVehSwapEvade; break;
            case SettingId::HardcoreNoCops:    cfg.hardcoreNoCopBlips   = !cfg.hardcoreNoCopBlips; break;
            case SettingId::StartMapIn2D:      cfg.startMapIn2D         = !cfg.startMapIn2D; break;
            case SettingId::WorldMapLightMode: cfg.worldMapLightMode    = !cfg.worldMapLightMode; break;
            case SettingId::Enable3DMinimap:   cfg.enable3DMinimap      = !cfg.enable3DMinimap; break;
            case SettingId::Auto3DMinimapCar:  cfg.auto3DMinimapCar     = !cfg.auto3DMinimapCar; break;
            case SettingId::RadarDayNight:     cfg.enableRadarDayNight  = !cfg.enableRadarDayNight; break;
            case SettingId::RadarExpand:       cfg.enableRadarExpand    = !cfg.enableRadarExpand; break;
            case SettingId::CustomArrow:       cfg.showCustomArrow      = !cfg.showCustomArrow; break;
            case SettingId::TurnSigns3D:       cfg.show3DTurnSigns      = !cfg.show3DTurnSigns; break;
            case SettingId::IslandLogos:       cfg.showIslandLogos      = !cfg.showIslandLogos; break;
            case SettingId::MapThemePreset:    cfg.mapThemePreset       = (cfg.mapThemePreset + dir + 7) % 7; break;
            case SettingId::WheelThemePreset:  cfg.wheelThemePreset     = (cfg.wheelThemePreset + dir + 7) % 7; break;
            case SettingId::CustomReticle:     cfg.showCustomReticle    = !cfg.showCustomReticle; break;
            case SettingId::CompassBar:        cfg.showCompass          = !cfg.showCompass; break;
            case SettingId::DynamicStatusBars:   cfg.dynamicStatusBars    = !cfg.dynamicStatusBars; break;
            case SettingId::AlwaysShowVehStatus: cfg.alwaysShowVehStatus  = !cfg.alwaysShowVehStatus; break;
            case SettingId::SpeedometerRing:   cfg.showSpeedometer      = !cfg.showSpeedometer; break;
            case SettingId::UnitsMph:          cfg.useMph               = !cfg.useMph; break;
            case SettingId::Clock24H:          cfg.clock24Hour          = !cfg.clock24Hour; break;
            case SettingId::WeatherAlerts:     cfg.enableWeatherAlerts  = !cfg.enableWeatherAlerts; break;
            case SettingId::CashDeltas:        cfg.showCashDeltas       = !cfg.showCashDeltas; break;
            case SettingId::KillMarker:        cfg.showKillMarker       = !cfg.showKillMarker; break;
            case SettingId::RadioCard:         cfg.showRadioCard        = !cfg.showRadioCard; break;
            case SettingId::WastedBusted:      cfg.showWastedBusted     = !cfg.showWastedBusted; break;
            case SettingId::LcpdDispatch:      cfg.showLcpdDispatch     = !cfg.showLcpdDispatch; break;
            case SettingId::DamageArcs:        cfg.showDamageArcs       = !cfg.showDamageArcs; break;
            case SettingId::VehCamAutoCenter:  cfg.vehCamAutoCenter     = !cfg.vehCamAutoCenter; break;
            case SettingId::FreeFootCam:       cfg.disableCamAutoCenter = !cfg.disableCamAutoCenter; break;
            case SettingId::CarFlip:           cfg.enableCarFlip        = !cfg.enableCarFlip; break;
            case SettingId::DynamicSpeedFov:   cfg.enableSpeedFov       = !cfg.enableSpeedFov; break;
            case SettingId::SpeedFovPreset: {
                static const float kV[3] = { 5.0f, 8.5f, 13.0f };
                int idx = (SpeedFovPresetIdx(cfg.speedFovMaxAdd) + dir + 3) % 3;
                cfg.speedFovMaxAdd = kV[idx];
                break;
            }
            case SettingId::RememberWeapon:    cfg.rememberFootWeapon   = !cfg.rememberFootWeapon; break;
            case SettingId::WheelSlowMoPreset: {
                static const float kV[4] = { 1.0f, 0.50f, 0.25f, 0.12f };
                int idx = (WheelSlowPresetIdx(cfg.wheelSlowMo) + dir + 4) % 4;
                cfg.wheelSlowMo = kV[idx];
                break;
            }
            case SettingId::HudScalePreset: {
                static const float kV[5] = { 0.85f, 1.00f, 1.15f, 1.30f, 1.45f };
                int idx = (HudScalePresetIdx(cfg.uiScale) + dir + 5) % 5;
                cfg.uiScale = kV[idx];
                break;
            }
        }
        cfg.Save();
    }

    void SyncEdges() {
        prevUp    = (GetAsyncKeyState(VK_UP) & 0x8000) != 0 || (GetAsyncKeyState('W') & 0x8000) != 0;
        prevDown  = (GetAsyncKeyState(VK_DOWN) & 0x8000) != 0 || (GetAsyncKeyState('S') & 0x8000) != 0;
        prevLeft  = (GetAsyncKeyState(VK_LEFT) & 0x8000) != 0 || (GetAsyncKeyState('A') & 0x8000) != 0;
        prevRight = (GetAsyncKeyState(VK_RIGHT) & 0x8000) != 0 || (GetAsyncKeyState('D') & 0x8000) != 0;
        prevEnter = (GetAsyncKeyState(VK_RETURN) & 0x8000) != 0 || (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0;
        prevQ     = (GetAsyncKeyState('Q') & 0x8000) != 0;
        prevE     = (GetAsyncKeyState('E') & 0x8000) != 0;
        prevLmb   = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
    }

    void UpdateAndRender(UI::Renderer& gfx, HudConfig& cfg, float dt,
                         float cursorX, float cursorY, float mouseDz) {
        if (statusTimer > 0.0f) statusTimer = std::max(0.0f, statusTimer - dt);

        const float sw = gfx.screenW;
        const float sh = gfx.screenH;
        const float s  = cfg.uiScale * (sh / 1080.0f);
        const auto& th = GetGtaTheme(cfg.mapThemePreset);

        // Full-screen themed gradient backdrop (matching Image 2's sleek GTA 6 Settings aesthetic!)
        const float topBarH = 60.0f * s;
        gfx.DrawGradientRectV(0.0f, topBarH, sw, sh - topBarH, th.bgTop, th.bgBot);

        // Subtle atmospheric radial accent glow in bottom-right
        gfx.DrawCircle(sw * 0.85f, sh * 0.88f, 380.0f * s, UI::WithAlpha(th.accent, 0.08f), 32);

        // Title + Sub-Category Tabs (matching Image 2: SETTINGS + GAMEPLAY / MAP & RADAR / HUD & UI / CAMERA & QOL)
        const float padX = 72.0f * s;
        const float titleY = topBarH + 26.0f * s;
        gfx.DrawText("MOD SETTINGS", padX, titleY, UI::FontStyle::BebasCaps, 34.0f * s, th.textMain, UI::Align::Left, false);

        static const char* kTabs[4] = { "GAMEPLAY", "MAP & RADAR", "HUD & UI", "CAMERA & QOL" };
        const float tabsY = titleY + 46.0f * s;
        const float tabH  = 30.0f * s;

        bool lmbNow = (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0;
        bool lmbClick = (lmbNow && !prevLmb);

        // Q / E keyboard sub-tab switching
        bool qNow = (GetAsyncKeyState('Q') & 0x8000) != 0;
        bool eNow = (GetAsyncKeyState('E') & 0x8000) != 0;
        if (qNow && !prevQ) { activeTab = (activeTab + 3) % 4; selectedRow = 0; scrollOffset = 0; }
        if (eNow && !prevE) { activeTab = (activeTab + 1) % 4; selectedRow = 0; scrollOffset = 0; }
        prevQ = qNow; prevE = eNow;

        // Draw [Q] keycap
        float tx = padX;
        gfx.DrawRoundedRect(tx, tabsY + 3.0f * s, 26.0f * s, 24.0f * s, 4.0f * s, th.panel, 6);
        gfx.DrawText("Q", tx + 13.0f * s, tabsY + 7.0f * s, UI::FontStyle::CoolveticaBold, 13.0f * s, th.accent, UI::Align::Center, false);
        tx += 36.0f * s;

        for (int t = 0; t < 4; ++t) {
            float tw = gfx.MeasureTextWidth(kTabs[t], UI::FontStyle::BebasCaps, 20.0f * s) + 26.0f * s;
            bool act = (t == activeTab);
            bool hov = (cursorX >= tx && cursorX <= tx + tw && cursorY >= tabsY && cursorY <= tabsY + tabH);
            if (hov && lmbClick) {
                activeTab = t;
                selectedRow = 0;
                scrollOffset = 0;
                act = true;
            }
            if (act) {
                gfx.DrawRoundedRect(tx, tabsY, tw, tabH, 4.0f * s, th.textMain, 6);
                gfx.DrawText(kTabs[t], tx + tw * 0.5f, tabsY + 5.0f * s, UI::FontStyle::BebasCaps, 20.0f * s,
                             UI::RGBA(14, 17, 22, 255), UI::Align::Center, false);
            } else {
                if (hov) gfx.DrawRoundedRect(tx, tabsY, tw, tabH, 4.0f * s, UI::RGBA(255, 255, 255, 24), 6);
                gfx.DrawText(kTabs[t], tx + tw * 0.5f, tabsY + 5.0f * s, UI::FontStyle::BebasCaps, 20.0f * s,
                             th.textMuted, UI::Align::Center, false);
            }
            tx += tw + 10.0f * s;
        }
        gfx.DrawRoundedRect(tx + 2.0f * s, tabsY + 3.0f * s, 26.0f * s, 24.0f * s, 4.0f * s, th.panel, 6);
        gfx.DrawText("E", tx + 15.0f * s, tabsY + 7.0f * s, UI::FontStyle::CoolveticaBold, 13.0f * s, th.accent, UI::Align::Center, false);

        auto items = ItemsForTab(activeTab);
        const int nItems = static_cast<int>(items.size());
        if (selectedRow >= nItems) selectedRow = std::max(0, nItems - 1);

        // Keyboard Up/Down + Scroll Wheel navigation
        bool upNow    = (GetAsyncKeyState(VK_UP) & 0x8000) != 0 || (GetAsyncKeyState('W') & 0x8000) != 0;
        bool downNow  = (GetAsyncKeyState(VK_DOWN) & 0x8000) != 0 || (GetAsyncKeyState('S') & 0x8000) != 0;
        bool leftNow  = (GetAsyncKeyState(VK_LEFT) & 0x8000) != 0 || (GetAsyncKeyState('A') & 0x8000) != 0;
        bool rightNow = (GetAsyncKeyState(VK_RIGHT) & 0x8000) != 0 || (GetAsyncKeyState('D') & 0x8000) != 0;
        bool entNow   = (GetAsyncKeyState(VK_RETURN) & 0x8000) != 0 || (GetAsyncKeyState(VK_SPACE) & 0x8000) != 0;

        if (upNow && !prevUp && nItems > 0)     selectedRow = (selectedRow + nItems - 1) % nItems;
        if (downNow && !prevDown && nItems > 0) selectedRow = (selectedRow + 1) % nItems;
        if (mouseDz > 20.0f && nItems > 0)      selectedRow = std::max(0, selectedRow - 1);
        if (mouseDz < -20.0f && nItems > 0)     selectedRow = std::min(nItems - 1, selectedRow + 1);

        if (nItems > 0) {
            if (leftNow && !prevLeft)   AdjustSetting(cfg, items[selectedRow]->id, -1);
            if (rightNow && !prevRight) AdjustSetting(cfg, items[selectedRow]->id, +1);
            if (entNow && !prevEnter)   AdjustSetting(cfg, items[selectedRow]->id, +1);
        }
        prevUp = upNow; prevDown = downNow;
        prevLeft = leftNow; prevRight = rightNow; prevEnter = entNow;

        // Scrollable Left Settings List (matching Image 2!)
        const int maxVis = 10;
        if (selectedRow < scrollOffset) scrollOffset = selectedRow;
        if (selectedRow >= scrollOffset + maxVis) scrollOffset = selectedRow - maxVis + 1;
        if (scrollOffset < 0) scrollOffset = 0;

        const float listX = padX;
        const float listY = tabsY + 52.0f * s;
        const float listW = sw * 0.48f;
        const float rowH  = 54.0f * s;

        for (int vi = 0; vi < maxVis && (scrollOffset + vi) < nItems; ++vi) {
            int idx = scrollOffset + vi;
            const SettingItem* it = items[idx];
            float ry = listY + vi * rowH;

            bool hov = (cursorX >= listX && cursorX <= listX + listW && cursorY >= ry && cursorY < ry + rowH);
            if (hov) {
                selectedRow = idx;
                if (lmbClick) {
                    // Clicking left half of value cycles -1, right half or anywhere else cycles +1
                    int dir = (cursorX > listX + listW * 0.68f && cursorX < listX + listW * 0.84f && !it->isBool) ? -1 : +1;
                    AdjustSetting(cfg, it->id, dir);
                }
            }

            bool sel = (idx == selectedRow);
            if (sel) {
                // Signature GTA 6 bright-to-soft horizontal selection bar (Image 2!)
                gfx.DrawGradientRectH(listX, ry + 2.0f * s, listW, rowH - 4.0f * s,
                    UI::RGBA(246, 248, 252, 245), UI::WithAlpha(th.accent, 0.35f));
                gfx.DrawRect(listX, ry + 2.0f * s, 4.0f * s, rowH - 4.0f * s, th.accent);
            } else {
                gfx.DrawRect(listX, ry + rowH - 1.0f * s, listW, 1.0f * s, UI::RGBA(255, 255, 255, 22));
            }

            D3DCOLOR lblCol = sel ? UI::RGBA(14, 17, 22, 255) : th.textMain;
            D3DCOLOR valCol = sel ? UI::RGBA(18, 22, 28, 245) : th.textMuted;

            gfx.DrawText(it->name, listX + 18.0f * s, ry + 15.0f * s, UI::FontStyle::CoolveticaBold, 17.5f * s,
                         lblCol, UI::Align::Left, false);

            if (it->isBool) {
                bool on = GetBoolValue(cfg, it->id);
                // Pill toggle switch (matching Image 2!)
                float pillW = 46.0f * s, pillH = 22.0f * s;
                float px = listX + listW - pillW - 18.0f * s;
                float py = ry + (rowH - pillH) * 0.5f;

                D3DCOLOR trackCol = on ? th.accent : UI::RGBA(52, 58, 68, 210);
                gfx.DrawRoundedRect(px, py, pillW, pillH, pillH * 0.5f, trackCol, 10);
                float knobR = pillH * 0.38f;
                float kx = on ? (px + pillW - pillH * 0.5f) : (px + pillH * 0.5f);
                gfx.DrawCircle(kx, py + pillH * 0.5f, knobR, UI::RGBA(252, 254, 255, 255), 14);

                gfx.DrawText(on ? "On" : "Off", px - 14.0f * s, ry + 16.0f * s, UI::FontStyle::CoolveticaBold, 16.0f * s,
                             valCol, UI::Align::Right, false);
            } else {
                int pIdx = 0, pCnt = 1;
                std::string pLbl = GetPresetLabel(cfg, it->id, pIdx, pCnt);
                char cntStr[24]{};
                std::snprintf(cntStr, sizeof(cntStr), "%d / %d", pIdx + 1, pCnt);

                D3DCOLOR chevCol = sel ? UI::RGBA(18, 22, 28, 235) : th.textMuted;
                D3DCOLOR txtCol  = sel ? UI::RGBA(14, 17, 22, 255) : th.accent;
                float cyRow = ry + rowH * 0.5f;
                float chSz  = 5.2f * s;
                float chT   = 1.8f * s;

                auto drawChevronL = [&](float cx, float cy) {
                    gfx.DrawLine(cx + chSz * 0.55f, cy - chSz, cx - chSz * 0.55f, cy, chT, chevCol);
                    gfx.DrawLine(cx - chSz * 0.55f, cy, cx + chSz * 0.55f, cy + chSz, chT, chevCol);
                };
                auto drawChevronR = [&](float cx, float cy) {
                    gfx.DrawLine(cx - chSz * 0.55f, cy - chSz, cx + chSz * 0.55f, cy, chT, chevCol);
                    gfx.DrawLine(cx + chSz * 0.55f, cy, cx - chSz * 0.55f, cy + chSz, chT, chevCol);
                };

                // Right-aligned layout: [Preset Label]  [1 / 5]   <  >  (matching Image 2!)
                float rChevX = listX + listW - 20.0f * s;
                float lChevX = rChevX - 24.0f * s;
                drawChevronR(rChevX, cyRow);
                drawChevronL(lChevX, cyRow);

                float cntRightX = lChevX - 18.0f * s;
                float cntW = gfx.MeasureTextWidth(cntStr, UI::FontStyle::Coolvetica, 15.0f * s);
                gfx.DrawText(cntStr, cntRightX, ry + 17.0f * s, UI::FontStyle::Coolvetica, 15.0f * s,
                             valCol, UI::Align::Right, false);
                gfx.DrawText(pLbl, cntRightX - cntW - 14.0f * s, ry + 16.0f * s, UI::FontStyle::CoolveticaBold, 16.5f * s,
                             txtCol, UI::Align::Right, false);
            }
        }

        // Scrollbar & Row Counter (e.g. "3 / 11" like Image 2!)
        if (nItems > maxVis) {
            float sbX = listX + listW + 10.0f * s;
            float sbH = maxVis * rowH;
            float thumbH = sbH * (static_cast<float>(maxVis) / static_cast<float>(nItems));
            float thumbY = listY + (sbH - thumbH) * (static_cast<float>(scrollOffset) / static_cast<float>(nItems - maxVis));
            gfx.DrawRoundedRect(sbX, listY, 4.0f * s, sbH, 2.0f * s, UI::RGBA(255, 255, 255, 25), 4);
            gfx.DrawRoundedRect(sbX, thumbY, 4.0f * s, thumbH, 2.0f * s, th.accent, 4);
        }
        char cntBuf[32]{};
        std::snprintf(cntBuf, sizeof(cntBuf), "%d  /  %d", selectedRow + 1, nItems);
        gfx.DrawText(cntBuf, listX + 6.0f * s, listY + maxVis * rowH + 16.0f * s,
                     UI::FontStyle::CoolveticaBold, 15.0f * s, th.textMuted, UI::Align::Left, false);

        // Right Column: Selected Setting Explanation Panel (Exact Image 2 Layout!)
        if (selectedRow >= 0 && selectedRow < nItems) {
            const SettingItem* cur = items[selectedRow];
            const float infoX = listX + listW + 76.0f * s;
            const float infoY = listY + 10.0f * s;
            const float infoW = sw - infoX - 72.0f * s;

            gfx.DrawText(cur->name, infoX, infoY, UI::FontStyle::BebasCaps, 30.0f * s, th.textMain, UI::Align::Left, false);
            gfx.DrawRect(infoX, infoY + 38.0f * s, 54.0f * s, 3.0f * s, th.accent);

            // Simple word-wrap helper for crisp multi-line description
            auto drawWrapped = [&](const char* text, float startY, D3DCOLOR col, float fSz) -> float {
                if (!text || !text[0]) return startY;
                std::string str(text);
                std::string line;
                float y = startY;
                size_t pos = 0;
                while (pos < str.size()) {
                    size_t sp = str.find(' ', pos);
                    std::string word = (sp == std::string::npos) ? str.substr(pos) : str.substr(pos, sp - pos);
                    std::string test = line.empty() ? word : (line + " " + word);
                    if (!line.empty() && gfx.MeasureTextWidth(test, UI::FontStyle::Coolvetica, fSz) > infoW) {
                        gfx.DrawText(line, infoX, y, UI::FontStyle::Coolvetica, fSz, col, UI::Align::Left, false);
                        y += fSz * 1.42f;
                        line = word;
                    } else {
                        line = test;
                    }
                    if (sp == std::string::npos) break;
                    pos = sp + 1;
                }
                if (!line.empty()) {
                    gfx.DrawText(line, infoX, y, UI::FontStyle::Coolvetica, fSz, col, UI::Align::Left, false);
                    y += fSz * 1.42f;
                }
                return y;
            };

            float ny = drawWrapped(cur->desc1, infoY + 56.0f * s, th.textMain, 17.0f * s);
            drawWrapped(cur->desc2, ny + 14.0f * s, th.textMuted, 15.5f * s);

            if (statusTimer > 0.01f && !statusBanner.empty()) {
                float by = infoY + 260.0f * s;
                gfx.DrawRoundedRect(infoX, by, infoW, 44.0f * s, 6.0f * s, th.panel, 8);
                gfx.DrawRect(infoX, by, 4.0f * s, 44.0f * s, th.accent);
                gfx.DrawText(statusBanner, infoX + 14.0f * s, by + 13.0f * s,
                             UI::FontStyle::CoolveticaBold, 14.0f * s, th.accent, UI::Align::Left, false);
            }
        }

        // Bottom-Right Controls Legend
        gfx.DrawText("Q / E  CATEGORY    •    CLICK / A-D  CHANGE    •    TAB  3D MAP    •    M / ESC  EXIT",
                     sw - 72.0f * s, sh - 38.0f * s, UI::FontStyle::CoolveticaBold, 14.0f * s, th.textMuted, UI::Align::Right, false);

        prevLmb = lmbNow;
    }
};

} // namespace SettingsUI
