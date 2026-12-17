# Parkour score system (Tony Hawk style) - work in progress

Target: Variant_Platforming (BP_PlatformingCharacter / BP_PlatformingGameMode / Lvl_Platforming).

1. [x] Core: UParkourScoreSubsystem (score, combo, bail) + UParkourScoreComponent (tricks)
2. [x] Gates & zones: AParkourGate, AParkourZoneVolume
3. [x] HUD: AParkourHUD
4. [x] Compile + wiring: component on BP_PlatformingCharacter, HUD class on BP_PlatformingGameMode
5. [x] Level: zones and gates in Lvl_Platforming
6. [ ] Playtest + tuning (console: Parkour.AddScore 1500 / Parkour.Reset)

Keys (air only): E = Flip, Q = Backflip, R = Spin 360 (gamepad: Y / RB / X). Dash = Shift (existing).
Scored automatically: Double Jump, Wall Jump, Dash, Big Air, Long Jump, Drop.

Extras:
- Combo is banked as soon as the player touches the ground (Subsystem.ComboTimeout = grace for ground-started combos).
- UParkourLedgeGrabComponent: automatic ledge grab keeping the approach speed (montages in /Game/Parkour).
- UParkourSlideVaultComponent: automatic slide vault over low deep obstacles (replaces the ledge grab in BP_PlatformingCharacter).
- UParkourWallRunComponent: wall run along vertical walls (jump = wall jump off, keeps speed).
- UParkourSlideComponent: hold CTRL to slide (momentum kept, progressive body blend, fades back to run).

UI (Slate, C++ only, no UMG asset):
- ParkourUIStyle.h: shared palette / fonts / rounded brushes (all widgets use it).
- ParkourHUDWidget: in-game HUD (score, zone, combo + timer, trick feed, banner, next zone, speed, key hints that follow the rebinding). Hosted by AParkourHUD.
- ParkourMenuWidget: main menu (Lvl_MainMenu), pause menu (Esc / P / Start) and settings (Graphics + Controls tabs).
- ParkourSettings (GameInstance subsystem): FOV, FPS limit, quality, resolution, window mode, V-Sync (UGameUserSettings) + key rebinding with conflict detection. Saved in GameUserSettings.ini, section [SandWalker.Parkour].
- Rebindable: Move x4, Jump, Dash (Enhanced Input contexts patched at runtime), Flip / Backflip / Spin / Slide (polled keys). Look, pause and gamepad stay fixed.
- ParkourMenu: AParkourMenuGameMode / AParkourMenuPlayerController / AParkourMenuCamera (orbiting background camera) for Lvl_MainMenu.
