# Changelog — Ashen Depths

## [F3 — Tilemap & Level Rendering] — 2026-06-25
### Added
- **Tile-based levels** loaded from editable text files (`assets/levels/*.txt`)
  - `#` solid, `.` empty, `P` player spawn, `E` enemy spawn
- Two real handcrafted levels: **Surface** and **Corrupted Depths** (50×18 tiles each)
- Levels are wider than the screen — the world now **scrolls** as you explore
- **Camera clamping**: the view never slides past the edges of the level
- `tools/gen_levels.py` to regenerate levels with exact tile widths
### Changed
- Player collision rewritten to **axis-separated tile resolution** (X then Y) — removes the snag/catch on tiled floors for a much smoother run
- Spawns (player + enemy) are now driven by markers in the level file, not hardcoded
- Theme toggle (T) now swaps the entire level, not just colors
### Fixed
- Player no longer slowly sinks through the floor when resting (ground-probe stabilises `onGround`)
- Tile rendering is **culled** to the camera view for performance on large maps

---

## [F2 — Nail Attack & Parry] — 2026-06-25
### Added
- **Nail attack** (Z/J): 0.20s active hitbox with a slash-arc visual and 0.40s cooldown
- **Parry** (X/K): 0.15s window that deflects an incoming hit and stuns the attacker
- **Enemy dummy** test target (5 HP) that telegraphs its attack with a red flash
- Parry success stuns the dummy 1.5s and shows a *PARRIED!* callout
- Damage flash on the player; **GAME OVER** screen with ENTER-to-retry

---

## [F1.1 — Jump Feel Overhaul] — 2026-06-25
### Changed
- Jump now has **variable height**: tap for a short hop, hold for a full leap to reach high platforms
- Added **coyote time** (0.12s): player can still jump briefly after walking off an edge — no more frustrating missed jumps
- Added **jump buffer** (0.12s): pressing jump just before landing queues it, so it fires the moment you touch the ground
- Jump force and gravity retuned for a snappier, more responsive Hollow Knight-style feel

---

## [F1 — Raylib Foundation] — 2026-06-25
### Added
- Full switch from terminal to **Raylib 2D window** (1280×720, 60 FPS)
- **Dual world theme system**: Surface (warm daylight) and Corrupted (dark magic abyss) with distinct color palettes
- **Animated main menu** with Dark Magic crimson particle effects and blinking ENTER prompt
- **PlayerEntity** — real-time physics layer: WASD/arrow movement, AABB collision resolution against platforms
- **HP Mask system** (Hollow Knight style): 4 masks displayed in HUD
- **Camera2D** smoothly following the player
- **State machine**: MAIN_MENU → PLAYING → PAUSED → GAME_OVER
- **T key** to toggle between Surface and Corrupted themes (demo — later tied to area doors)
- ESC to pause with overlay
- Dark Magic visual: 18 pulsing crimson particles in Corrupted areas

---

## [v1.5 — Terminal RPG Base] — (pre-Raylib)
### Added
- Game loop and core turn-based structure
- Combat system: attack, target selection, XP gain, loot drops
- Equipment system bound to inventory and player stats
- Inventory system with item management
- Menu handler and game setup flow
- Player, Enemy, Character, Item, Mount class hierarchy
