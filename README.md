# The GTA 6 Experience — GTA IV Complete Edition

A next-generation HUD, Interactive 3D World Map, 3D Minimap, Gunplay, and Quality-of-Life overhaul for **Grand Theft Auto IV: The Complete Edition (1.2.0.43)** — bringing modern GTA VI, GTA V, and RDR2 systems natively into Liberty City via a lightweight Direct3D 9 ASI plugin.

![Hero Gameplay Screenshot](docs/screenshots/01_hero_hud.png)

---

## Features

### 1. Interactive 3D World Map & Live 3D Minimap (`M` / `N`)
- **Full-Screen Interactive 3D Liberty City Map (`M`)**: Real 3D extruded architectural buildings (multi-tier Art-Deco skyscrapers, rooftop penthouses, spires, facade striping), **24,338 real Liberty City vector road segments**, and a custom 3D **Statue of Happiness** landmark on Happiness Island.
- **Full Marker & GPS Integration**: Displays Niko's live directional arrow, active GPS route polyline, all active mission markers, all **12 Liberty City Gas Stations**, Niko's Personal Car, Gun Shops, Safehouses, Pay 'n' Spray, Clothing Shops, and Street Races — plus double-click / `Space` to set a real GTA IV GPS waypoint.
- **Live 3D Perspective Minimap (`N`)**: Pixel-perfect rounded-corner 3D minimap that automatically adapts to **Day (Light Mode)** and **Night (Dark Mode)**, supports `T` zoom-out and **Hold `Z`** smooth physical resize, renders the flashing **LCPD Wanted Search Radius** and pursuing police units/helicopters, and automatically activates for **9 seconds** when entering a vehicle.

![Interactive 3D World Map](docs/screenshots/02_3d_world_map.png)
![Live 3D Minimap](docs/screenshots/03_3d_minimap.png)
![3D Statue of Happiness Landmark](docs/screenshots/04_statue_of_happiness.png)

---

### 2. In-Game Mod Settings Menu & 7 Authentic GTA Color Themes (`M` → `TAB`)
- Full two-column **GTA VI-style Settings Menu** built directly into the `M` menu (`GAMEPLAY`, `MAP & RADAR`, `HUD & UI`, `CAMERA & QOL`) with **42 preset-based options** that save immediately to `GTA6HUD.ini`.
- **7 Authentic GTA Series Color Themes** (`GTA IV`, `GTA V`, `GTA VI`, `Vice City`, `San Andreas`, `GTA III`, `TBoGT`) — independently selectable for the Map/Settings Menu and the Weapon Switcher, subtly tinting the 3D World Map's ocean, buildings, edges, roads, and highways.
- Live toggleable **Better Vehicle Handling** (`handling.dat`) and **Better Weapon Handling** (`WeaponInfo.xml`) with automatic backup swapping.

![In-Game Mod Settings Menu](docs/screenshots/05_settings_menu.png)
![GTA Color Theme Comparison](docs/screenshots/06_color_themes.png)

---

### 3. Borderless Weapon & Items Switcher (`Hold TAB`)
- Sleek, completely **borderless** circular Weapon & Items wheel over a **real-time GPU frosted-glass background blur**, styled with your selected GTA color theme and **HD native GTA IV weapon icons**.
- **`Q` / `E`** flips between **WEAPONS** and **ITEMS**; **Mouse Scroll** cycles smoothly between weapons in the same slot (e.g. Unarmed ↔ Baseball Bat).
- **6-Slot Items Wheel**: **Zombix** (quick heal with diminishing tolerance), **Trauma Kit** (full heal with cooldown), **Save Car**, **Call Car**, **Engine On/Off**, and **Trunk Open/Close**.

![Weapon and Items Switcher](docs/screenshots/07_weapon_items_wheel.png)

---

### 4. Dynamic Per-Weapon GTA 6 Reticles & Gunplay Overhaul
- **Dynamic Recoil-Reactive Reticles**: Replaces GTA IV's vanilla crosshair with unique GTA 6-style reticles per weapon class (Pistol T-reticle, Heavy Deagle T-reticle with micro-ticks, SMG curved spray brackets, Rifle tactical stadia range ladder, Shotgun dynamic pellet ring, Ballistic RPG drop ladder) that bloom with recoil & movement and auto-hide cleanly when scoped into a Sniper Rifle.
- **Weapon Rebalance**: 2× weapon damage, higher accuracy across all firearms, and slightly slower, punchier rate of fire (toggleable in Settings).
- **Kill Confirmation & Directional Damage Arcs**: Crisp red `X` kill flash + directional red incoming-fire arcs.

---

### 5. Focus Ability, Heat & Evidence System, & Full-Screen Siren Glow
- **Focus & Out-of-Combat Scanner (`Caps Lock`)**: Combat slow-motion powered by a purple Focus meter, or out-of-combat 3D ped/threat scanner.
- **Heat & Evidence Badges**: Live circular red **Visual ID**, **Armed**, and **Vehicle** badges under your wanted stars; switching into a clean car while evading clears the Vehicle tag and drops 1 wanted star.
- **Full-Screen Directional Siren Light-Source Aura**: Subtle red/blue radial light-source blooms along the screen edges pointing toward nearby pursuing LCPD units.
- **LCPD Dispatch Strip**: Live pursuing ground & helicopter unit counter under the top compass.

![Wanted Pursuit with Siren Glow and Evidence Badges](docs/screenshots/08_wanted_siren_glow.png)
![Focus Ability and Scanner](docs/screenshots/09_focus_scanner.png)

---

### 6. Bespoke Island Crossing Logos & Modern HUD Suite
- **4 Handcrafted Island Logos**: Unique, vibe-matched transparent emblems fade in at top-center whenever you cross between **Algonquin** (Art-Deco Broadway gold), **Broker & Dukes** (retro 70s Cooper Black + Ferris wheel), **Bohan** (hand-brushed Bronx graffiti + crown), and **Alderney** (industrial shipyard Stencil + hazard stripes).
- **Contextual Vehicle Fuel System & Refueling**: 3rd persistent fuel ring alongside Engine & Body status rings, 5 fuel consumption presets (`Realistic` to `Demanding`), engine stall at 0%, and refueling + light repair at all **12 Liberty City Gas Stations** (hold `E`).
- **Personal Car Ownership**: Save any car as `NIKO'S <MODEL>` (persisted across sessions), track it on the compass & maps, and call it to your location anytime.
- **Additional HUD & QoL Upgrades**: Circular Speedometer ring, Top Compass bar, 3D In-World Street Turn Signs, Phone-style Wet/Storm Weather Alerts, Top-Right Cash with circular green wallet icon + cash change pop-ups, Radio Song/Artist card, Cinematic Wasted/Busted screen, Vehicle Camera Auto-Center, Flip Overturned Cars (`A/D`), Dynamic High-Speed FOV, Remember Weapon on Car Exit, and Passive Health Regen up to 50%.

![Island Crossing Logos](docs/screenshots/10_island_logos.png)
![Gas Station Refueling and Fuel System](docs/screenshots/11_gas_station_refuel.png)
![3D In-World Street Turn Signs](docs/screenshots/12_3d_turn_signs.png)
![Cinematic Wasted and Busted Screen](docs/screenshots/13_wasted_screen.png)

---

## Controls

| Key | Action |
|---|---|
| **`M`** | Open / Close 3D Liberty City World Map (`ESC` to close) |
| **`TAB`** *(in Map)* | Switch between **3D Map** and **Mod Settings** |
| **`V`** *(in Map)* | Toggle **3D View** ↔ **2D Top-Down View** |
| **`C`** *(in Map)* | Recenter map on Niko |
| **Double-Click / `Space`** *(in Map)* | Set real GTA IV GPS Waypoint |
| **`X`** *(in Map)* | Clear active GPS Waypoint |
| **`N`** | Toggle live **3D Minimap** On / Off |
| **Hold `Z`** | Smoothly expand minimap width & height |
| **`T`** | Zoom out minimap view distance |
| **Hold `TAB`** | Open Weapon & Items Switcher (`Q`/`E` switch tab, **Scroll** cycle same-slot weapons) |
| **`Caps Lock`** | Toggle **Focus** (combat slow-mo) / **Scanner** (out-of-combat) |
| **Hold `E`** *(at Gas Station)* | Refuel & lightly repair vehicle |
| **Hold `A` / `D`** *(overturned)* | Roll overturned vehicle back onto its wheels |
| **`H`** | Pulse all auto-fading HUD elements |
| **`F10` / `F11`** | Toggle HUD / Hot-reload `GTA6HUD.ini` |

---

## Installation (Prebuilt — No Compiling Required)

1. Requires **GTA IV: The Complete Edition (1.2.0.43)** with an ASI loader (e.g. Ultimate ASI Loader / FusionFix).
2. Download this repository (or clone it) and copy the prebuilt plugin and assets directly into your GTA IV `plugins\` directory:
   - `GTA6HUD.asi` → `plugins\GTA6HUD.asi`
   - `GTA6HUD.ini` → `plugins\GTA6HUD.ini`
   - `fonts\` → `plugins\GTA6HUD\fonts\`
   - `icons_clean\` → `plugins\GTA6HUD\icons\`
   - `radio_icons\` → `plugins\GTA6HUD\radio\`
   - `islands\` → `plugins\GTA6HUD\islands\`
   - `map\` → `plugins\GTA6HUD\map\`
3. Launch GTA IV — no build tools required!

---

## Building from Source (Optional — For Developers)

Only needed if you modify the C++ source in `src/`:

```bat
build.bat
```

Outputs `build\GTA6HUD.asi` using MSVC x86 (`/O2 /GS- /EHs-c- /GR- /NODEFAULTLIB`).
