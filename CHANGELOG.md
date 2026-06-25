# Changelog — Ashen Depths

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
