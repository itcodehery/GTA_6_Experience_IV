# Changelog

All notable changes to **The GTA 6 Experience — GTA IV Complete Edition** (`GTA6HUD`) are documented in this file.

---

## [v1.2.0] — 2026-12-10

### Added
- **GTA 6-Style World Map Hover Cards**: Hovering over any mission giver, active mission objective, or POI on the World Map now shows a sleek info card with a solid colored icon badge, subtitle, one-sentence description, cash payout / service details (pulled from `missions_db.h` for active missions), and live distance.
- **GTA 6 Tracked Compass Indicator**: Any map marker tracked by a waypoint (mission giver, POI, gas station, personal car, or standalone waypoint) and active mission objectives now appear on the top compass inside a circular badge surrounded by a **4-segment cyan tracking ring** with a live distance readout underneath.
- **Subtle iFruit Minimap Watermark**: Added an official white translucent `ifruit_logo.png` (`64×64`, VRAM-friendly) watermark to the top-left corner of both the 2D and 3D minimaps, and removed the old `"3D"` badge.
- **GTA 6 Shotgun `(  )` Reticle**: Replaced the shotgun reticle with thin curved parentheses brackets that expand outward on each blast and slowly recover over ~2–2.5 seconds.

### Changed
- **Clean Solid Borderless 3D Map & Minimap Buildings**: Removed X-ray wireframe building borders (`drawEdges = false`) and set buildings to 100% solid opaque (`alpha = 255`) for a clean Apple Maps / GTA 6 architectural look.
- **GTA 6 Solid-Color Map Icons with Black Glyphs**: Updated all map & 3D minimap icons (Gun Shops in coral-pink, Gas Stations in amber-gold, Safehouses in mint-green, Pay 'n' Sprays in sky-blue, Personal Car in cyan, Clothing in lavender, Street Races in tangerine, Active Objectives in yellow, Mission Givers in off-white) to use solid unique background colors with crisp black icons across all 7 themes.
- **Smoothly Fading 3D Minimap GPS Trail**: The GPS route polyline now splits right under the player's vehicle and smoothly fades away over 18 meters behind the car instead of lingering behind.
- **Renamed Map Header Tab**: Simplified the `"3D MAP"` / `"2D MAP"` top navigation tab label to `"MAP"`.
- **Custom Reticles (No Center Dots)**: Removed center dots from all custom weapon reticles to match GTA 6.
- **Edge-Anchored Police Siren Aura**: Reduced siren bloom radius (`120–185px`) anchored cleanly to points along the screen edges, with improved opacity and restored original red/blue saturation.

### Fixed
- **Fixed Plain-Black 3D Map & 3D Minimap**: Replaced untransformed `D3DFVF_XYZ` fixed-function geometry with CPU near-plane-clipped `D3DFVF_XYZRHW` projection (`DrawGroundGrid2D` + `DrawTris3DAs2D`) so the 3D/2D World Map and 3D Minimap render reliably in full color across all D3D9 drivers and wrappers.
- **Fixed GitHub Issue #1 (Squished Square Minimap on Fresh Installs)**: Enforced GTA 6 widescreen minimap proportions (`0.018, 0.768, 0.258, 0.206`) directly in memory in `UpdateRadarExpand`, fixing the squished vanilla `hud.dat` minimap and Hold-`Z` expansion on fresh copies of GTA IV CE without requiring manual `hud.dat` edits.
- **Fixed Random Crashes During 3D Minimap & Compass Tracking**: Moved all native blip iteration (`GET_FIRST_BLIP_INFO_ID` / `GET_NEXT_BLIP_INFO_ID`) and police pool scans (`ScanNearbyPoliceSEH` / `ScanNearbyCopPedsSEH`) onto GTA IV's Real Script Thread (`ProcessMainThreadTasksUnsafe`) to eliminate off-thread native race conditions.
- **Fixed Missing Yellow Mission Objectives & Waypoints**: Added GTA IV destination blip sprites (`0`, `1`, `2`) and edge-clamped yellow pulsing objective/waypoint markers on the 3D minimap, while filtering out police car/ped blips via `IsNearAnyPoliceEntitySEH` and `GET_BLIP_COLOUR` so pursuing cops are never mistaken for yellow objectives.
- **Fixed Flickering Roads on 3D Minimap**: Tightened the 3D minimap road cull radius and split road curb/fill vertex budgets (`kMaxCurbVerts = 20000`, `kMaxRoadVerts = 45000`) so road curbs can never starve road fills.
- **Reduced Mod VRAM Footprint**: Tightened `textCache` eviction (`120` max entries, `240`-frame TTL), resized `ifruit_logo.png` to `64×64`, and kept `1024×1024` ground maps with 8× Anisotropic Filtering.

---

## [v1.1.0] — 2026-12-07

### Added
- **Prebuilt Drop-In `GTA6HUD.asi`**: Included precompiled binary in the repository root for drag-and-drop installation without Visual Studio Build Tools.
- **Real-Time GPU Frosted-Glass Weapon Wheel Blur**: Added D3D9 Kawase multi-pass background blur behind the weapon switcher instead of dark dimming.
- **Cop Cars & On-Foot Cop Blips on 3D Minimap**: Added live `CPedPool` cop scanning (`ScanNearbyCopPedsSEH`) alongside police vehicles and choppers.

### Changed
- **Typography Overhaul**: Replaced Bebas Neue with **Bayon** and Coolvetica with **Plus Jakarta Sans** (Regular & Bold static TTFs from Google Fonts), with automatic GDI baseline normalization in `RasterizeGdiText`.
- **HD Native GTA IV Weapon Icons**: Replaced third-party photorealistic weapon icons with authentic native GTA IV HUD weapon icons upscaled cleanly to HD.
- **Weapon Switcher Polish**: Removed the thin underline bar below the `WEAPONS` / `ITEMS` tabs.

### Fixed
- **SMPA50 Exit Safety**: Immediately release blur `D3DPOOL_DEFAULT` render targets when the weapon wheel closes and guard `DLL_PROCESS_DETACH` teardown against OS loader-lock process termination.

---

## [v1.0.0] — 2026-12-07

### Added
- Initial release of **The GTA 6 Experience** for GTA IV: The Complete Edition (`1.2.0.43`): Interactive 3D World Map & Live 3D Minimap, In-Game Mod Settings Menu with 7 GTA Series Color Themes, Borderless Weapon & Items Switcher, Dynamic Per-Weapon Reticles, Focus & Scanner Ability, Heat & Evidence System, Directional Siren Glow, Bespoke Island Crossing Logos, Vehicle Fuel System & 12 Gas Stations, Personal Car Ownership, and QoL upgrades.
