# SandWalker: Project README & Technical Documentation

---

## 1. Project Overview & Deliverables

SandWalker is a parkour game prototype built in **Unreal Engine 5.7** (C++ and Blueprints). It is inspired by the *Tony Hawk* games, with parkour instead of skateboarding: the player chains movement tricks into combos, banks points, and spends that score to unlock the next zones of the map.

The prototype is set in a ruined city (`Lvl_RuinedCity`, about 80 m x 80 m) split into three zones with different styles. Several routes exist in each zone (low slide line, mid terraces, high wall-run line).

### Summary of Deliverables

* **Unreal Project**: complete project with all source files (C++ module `Source/SandWalker/Parkour/`, Blueprints, map, materials).
* **Playable Prototype**: `Lvl_RuinedCity`, set as the default map.
* **Technical Documentation**: this document.
* **AI Statement of Intent**: section 3.

---

## 2. Technical Documentation

### 2.1 Overall Project Architecture

The project starts from the Unreal *Third Person C++* template and uses the `Variant_Platforming` character (`BP_PlatformingCharacter`, `BP_PlatformingGameMode`) as its movement base (run, jump, double jump, wall jump, dash). Every new mechanic is a separate **C++ component** added to that character, so the existing movement is reused and not replaced.

```
BP_PlatformingCharacter (existing movement: run, jump, double jump, wall jump, dash)
 |- ParkourScoreComponent      tricks detection  -> reports to the score subsystem
 |- ParkourSlideComponent      CTRL: ground slide with momentum
 |- ParkourSlideVaultComponent automatic slide over low, deep obstacles
 |- ParkourWallRunComponent    run along vertical walls, jump off
 '- ParkourLedgeGrabComponent  automatic ledge grab (disabled, kept for tall walls)

World:  UParkourScoreSubsystem (score, combo)  <--  AParkourGate (unlock on score)
                                               <--  AParkourZoneVolume (zone name)
HUD:    AParkourHUD (set on BP_PlatformingGameMode)
```

---

### 2.2 Score & Combo System

* **`UParkourScoreSubsystem`** (world subsystem): keeps the banked score and the running combo. Every trick adds its points and raises the multiplier by one (capped at x10); the combo is worth `sum(points) x multiplier`.
* **Combo rules**:
  * The combo is **banked as soon as the player touches the ground** (0.3 s grace for combos started on the ground).
  * While airborne or in a flip, the combo is held.
  * A **bail** (landing in the middle of a flip, or a very hard landing) loses the whole combo.
  * Repeating the same trick in a row is worth half its points.
* **`UParkourScoreComponent`** (on the character): detects and scores the tricks:

| Trick | Trigger | Base points |
| :--- | :--- | :--- |
| Flip / Backflip / Spin 360 | E / Q / R in the air (gamepad Y / RB / X); procedural rotation of the mesh, must be finished before landing | 300 / 350 / 250 |
| Double Jump, Wall Jump, Dash | detected from the existing character | 100 / 250 / 150 |
| Big Air, Long Jump, Drop | landing bonuses based on air time, distance, height | 150 / 200 / 150 (scaled) |
| Slide, Slide Vault, Wall Run, Wall Run Jump | from the movement components below | see 2.3 |

* Testing console commands: `Parkour.AddScore <points>` and `Parkour.Reset`.

### 2.3 Movement Mechanics (C++ components)

* **Slide (`CTRL`, gamepad LB)**: usable from a run (300 cm/s minimum) or by holding CTRL just before landing. Ground friction and braking are set to zero during the slide and the speed is driven by the component: very light drag (about 12 % per second), speed gain on slopes, gentle steering. The capsule and the mesh lower progressively, and friction comes back over 0.7 s after release so the momentum fades out instead of being cut. 100 points, plus a distance bonus.
* **Slide Vault (automatic)**: running (350 cm/s minimum) into an obstacle 55 to 120 cm high with a flat top at least 70 cm deep, the character slides over it feet first and keeps its speed on the other side. 150 to 400 points depending on speed.
* **Wall Run (automatic)**: in the air, above 400 cm/s, along a tall vertical wall, pushing forward. Gravity is suspended and fades back in (1.8 s maximum). `Space` / `A` jumps off the wall while keeping the speed. An obstacle in front makes the player fall. 200 points + distance bonus + 150 for the jump.
* **Ledge Grab (`ParkourLedgeGrabComponent`)**: automatic ledge grab that launches the player with the speed he had before the grab; two montages built from existing animations (`/Game/Parkour`). Currently **disabled** on the character (replaced by the Slide Vault).

All thresholds are exposed as properties on the components.

### 2.4 Progression: Gates & Zones

* **`AParkourGate`**: a wall with a "LOCKED" sign that sinks into the ground once the banked score reaches `RequiredScore`.
* **`AParkourZoneVolume`**: named volume shown on the HUD.
* **`AParkourHUD`**: canvas HUD (score, zone, combo with a timer bar, trick feed, next objective with a progress bar, banner for unlocks and bails).

### 2.5 Level Design: `Lvl_RuinedCity`

| Zone | Style | Access |
| :--- | :--- | :--- |
| **Old Plaza** (start) | sandstone blocks, pale cobblestones, fountain, ring of broken columns | free |
| **Market Streets** | red/ochre brick facades with windows, stalls with striped awnings, barrels, lamp posts, dark cobblestones | Gate 1: 4 000 pts |
| **Rooftops** | concrete, slate and terracotta roofs, chimneys, antennas, water tank on the central tower | Gate 2: 12 000 pts |

Each zone offers several lines: low (slide vault blocks), mid (stairs, terraces, gaps to double jump), high (wall-run walls to the rooftops).

Materials: `M_City_Pattern` is a procedural material (bricks, stone blocks, tiles, cobblestones, planks, stripes) placed from the world position, so the pattern keeps the same scale on any wall. It has 14 instances in `/Game/Parkour/Materials`. The level is currently a blockout made of primitive meshes.

### 2.6 Main Technical Choices

* **One component per mechanic**: each mechanic can be enabled, disabled or tuned independently.
* **Reuse of the existing movement**: the components drive `CharacterMovementComponent` (friction, braking, velocity) instead of building a parallel movement system.
* **Score as a world subsystem**: gates, HUD and components communicate through it without direct references.
* **Procedural poses**: slide, vault, wall run and flips tilt the mesh in code, for lack of dedicated animations.
* **Procedural city materials**: avoid the same texture repeating everywhere without a texture pipeline.

### 2.7 Current Status & Known Limitations

* The mechanics are implemented and compile, but the **gameplay tuning has not been playtested yet** (a test checklist is in `Source/SandWalker/Parkour/TEST_SESSION_01.md`).
* No dedicated parkour animations yet (procedural poses).
* No respawn, saving, sound, menus or character customization yet.
* To make the C++ permanent after a code change, close the editor and run `RebuildAndOpen.bat`.

---

## 3. AI Statement of Intent

### 3.1 Overview

AI (Claude by Anthropic and Gemini by Google) was used only for **creating/setting up the map**, **searching for animations**, and **at most for occasional clarification when troubleshooting issues** with mechanics, scoring, etc. Everything else—design, architecture, writing/validation of C++ and Blueprint systems, art direction, level design, tuning, testing, and game decisions—comes from me.

### 3.2 Breakdown of AI Usage

| Category | Details |
| :--- | :--- |
| **Tools Used** | Claude (Anthropic); Gemini AI (Google) |
| **Where AI Was Used (and only there)** | Creation / setup of the map (`Lvl_RuinedCity`), searching for animations, and occasional clarification when encountering blockers or issues with mechanics, scoring, or related systems. |
| **Why AI Was Used** | To save time on map setup and animation research, and to quickly unblock certain technical points or issues with mechanics and scoring. |
| **How AI Was Used** | Targeted use for the map, animation research, and requests for occasional clarification when facing issues with mechanics or scoring. |
| **Benefits Obtained** | Time saved on map preparation and animation research, and faster resolution of certain technical blockers. |
| **Limitations Encountered** | Any suggestions or troubleshooting leads always need to be verified, adjusted, and validated directly in the editor and in-game. |

### 3.3 Verification & Compliance

* All map elements and layout adjustments on `Lvl_RuinedCity` were inspected directly in Unreal Editor to ensure playable paths, proper collision, and readable sightlines across all three zones (Old Plaza, Market Streets, Rooftops).
* Animation references and suggestions were manually checked for compatibility with the project skeleton and the `Variant_Platforming` setup.
* Any troubleshooting advice regarding mechanics or scoring was reviewed, adapted, and implemented manually in the C++ components and Blueprints rather than pasted blindly.
* Gameplay tuning, physics thresholds, HUD readability, and progression gates (`AParkourGate`) are tested and adjusted in-engine using the checklist in `Source/SandWalker/Parkour/TEST_SESSION_01.md`.
* Project builds and persistence are verified locally by closing the editor and running `RebuildAndOpen.bat`.
