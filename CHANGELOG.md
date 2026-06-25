# Changelog — Ashen Depths

## [Polish Pass — Feel, Physics & Robustness] — 2026-06-25
A focused review-and-polish sweep over everything added so far (no new features).
### Fixed
- **Collision tunneling**: fast jumps/falls (or a frame spike) could pass through thin floors/ceilings. Movement is now sub-stepped (never more than half a tile per step) and `dt` is clamped — applied to **both** the player and the enemy
- **Seam snagging**: running along a tiled floor or hugging a wall no longer catches on the seam between tiles (perpendicular collision edges are inset slightly)
- **Enemy attacking/seeing through walls**: the enemy now needs a clear line of sight to spot, chase, or swing — no more hits through solid tile
- **Enemy patrol jitter**: an enemy boxed in by walls on both sides stops instead of flip-flopping every frame
- **Level loading robustness**: trailing whitespace no longer inflates map width; blank lines are skipped; a misplaced enemy marker stays put instead of dropping off-map
### Changed
- **Snappier fall**: gravity is heavier on the way down — the jump arc feels intentional, not floaty (jump height unchanged)
- **Tighter attacks**: nail cooldown 0.40s → 0.32s for smoother combo chaining; facing direction now locks for the duration of a swing so the hitbox can't whip around mid-attack
- **Cleaner tiles**: solid masses are now outlined on all exposed faces, not just the top

---

## [F4 — Enemy AI] — 2026-06-25
### Added
- **`EnemyEntity`** — the stationary dummy is now a living enemy with a state machine: `PATROL → CHASE → WINDUP → STRIKE`, plus `STUNNED` and `DEAD`
- **Gravity + tile collision** for the enemy (same axis-separated resolver as the player) — it stands on platforms and obeys the world
- **Patrol**: walks back and forth, automatically turning around at walls and ledges so it never walks off a platform
- **Chase**: spots the player within detection range (and roughly the same height), pops a **`!` alert**, and runs them down faster than it patrols
- **Telegraphed attack**: a 0.40s wind-up (growing red flash + hit outline) before the strike lands — so an attack can always be read and **parried**
- Parrying the strike **stuns** the enemy 1.5s (vulnerable window), exactly like before
- Detection uses hysteresis (chase starts at 340px, gives up at 470px) so it doesn't flicker in and out at the edge of range
### Changed
- Enemy damage to the player now mirrors the player's own attack flow (active strike hitbox + one-hit-per-swing), replacing the old timer-based dummy swing

---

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
