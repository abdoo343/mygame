# Changelog — Ashen Depths

## [Save / Load] — 2026-06-26
Runs now persist. Build clean.
### Added
- **Auto-save** at every checkpoint shrine: writes a flat, human-readable
  `savegame.txt` with level, XP, HP, attack, armor, luck, soul, the current
  level + active checkpoint, equipped-gear bonuses, and the full bag.
- **Continue** on the main menu (`C`, shown when a save exists): restores the
  whole run and drops you back at the saved checkpoint; `ENTER` still starts a
  fresh game. Equipment is rebuilt from its saved bonuses (effective power is
  preserved exactly).
- `Player::loadProgress(...)` to overwrite progression wholesale from a snapshot.
- Save file is git-ignored as per-user runtime state.

---

## [Focus — soul-channeled healing] — 2026-06-26
A Hollow-Knight-style heal. Build clean.
### Added
- **SOUL** resource: every landed hit (enemy or boss) charges it, shown as a
  meter in the HUD with a gold tick at the cost threshold.
- **Focus** (`F`): hold while grounded and standing still to channel a heal
  (~0.9s) that spends 33 SOUL to restore one mask (25 HP). The channel is
  interruptible — moving, jumping, attacking, dashing, parrying, or taking a hit
  cancels it, so healing is a deliberate, risky commitment.
- A tightening focus ring while channeling and a soft green burst on completion;
  `focus.wav` plays on a successful heal. SOUL is lost on death.

---

## [Settings menu] — 2026-06-26
A `SETTINGS` screen, reachable with **S** from the main menu or the pause
overlay. Build clean.
### Added
- Adjustable **SFX volume**, **music volume** (with live preview), a **Mute**
  toggle, and a **Fullscreen** toggle — navigate Up/Down, adjust Left/Right,
  Enter/ESC to close.
- Settings **persist** to `settings.cfg` (loaded on launch, saved on close); the
  file is git-ignored as per-user runtime state.

---

## [Audio — procedural SFX + ambient music] — 2026-06-26
Sound, with **no external assets**: every effect is synthesized by
`tools/gen_sfx.py` (standard-library only) into `assets/sfx/*.wav`. Build clean.
### Added
- **`AudioManager`** (`include/AudioManager.*`): loads a 16-effect SFX bank and
  two streamed ambient loops; per-play SFX volume, music volume, and a mute, all
  no-op-safe if there's no audio device (headless boxes stay silent, not broken).
- **16 SFX** wired to gameplay: jump, attack, parry, hurt, enemy hit/die, dash,
  pickup, checkpoint, door, level-up, boss hit/die, focus, and two UI blips.
- **Ambient music** that follows the world: a warm pad on the Surface, a dark
  drone in the Corrupted depths and on the menu (seamless 8s loops).
- **`tools/gen_sfx.py`** — deterministic chiptune-style synthesizer (square/sine
  tones, noise bursts, enveloped, with two detuned drone pads).

---

## [Hazards & Doors — wiring the inert tiles] — 2026-06-26
The `SPIKE` (`^`) and `DOOR` (`D`) tiles that previously only parsed and rendered
are now live. Build stays clean (0 warnings).
### Added
- **Spike contact damage**: touching a spike strip deals damage, grants i-frames,
  shakes the screen, and bounces the player back to their last safe footing
  (Hollow-Knight style) so they're never pinned in the hazard. A dash or active
  i-frame window passes through unharmed — the dodge identity carries over.
- **Door transitions**: stand on a door and press **Up / W** to enter; with the
  two handcrafted levels this swaps to the other level (and its matching theme)
  at that level's player spawn. A floating "Press UP / W to enter" prompt shows
  while you're on a door.
- `Tilemap::overlapsType/overlapsSpike/overlapsDoor` rect queries (scan only the
  covered tiles) backing both interactions.

---

## [Movement, Game-Feel & First Boss] — 2026-06-26
A pass of platformer Backlog features, each built then reviewed (two read-only
audit agents) and polished. Build stays clean (0 warnings). See
[DOCUMENTATION.md](DOCUMENTATION.md) for the full project overview.
### Added
- **Dodge Dash** (`Shift`/`L`): a flat i-frame burst that suspends gravity and
  commits the direction; limited to one air-dash per jump (no infinite glide);
  afterimage trail + HUD cooldown pip.
- **Wall cling + wall jump**: cling and slow-fall on a real wall while airborne,
  then jump up-and-away (with a control lockout + wall-coyote grace). Never
  double-jumps with the ground jump; the out-of-bounds map edge is not clingable.
- **Checkpoints** (`C` shrines): touch to set the respawn anchor and heal fully;
  death respawns there **keeping level/XP/inventory**.
- **Juice**: screen shake, hit-stop freeze frames, and post-hit invulnerability
  with a blink — all triggered only by *real* hits (a dash/i-frame evade earns
  none).
- **First boss — "The First Corruption"**: a two-phase, fully telegraphed fight
  (Lunge, Ground Slam + shockwave, and a phase-2 projectile Volley) with its own
  top-center HP bar; defeat grants 150 XP. Spawns from a `B` marker in the
  Corrupted level.
### Fixed (post-review)
- Boss Slam now reliably plants its shockwave (the leap used to outlast the
  attack window); the falling body also crushes on contact.
- Closed an air-dash glide exploit and a wall-cling map-edge infinite-climb; a
  dash now cancels a leftover wall-jump lockout; capped HUD mask icons so they
  can't overrun the boss bar.

---

## [RPG Systems Integration — Migration Phases 0–6] — 2026-06-26
The old terminal-RPG systems now drive the real-time game, wired in by
**composition** (the engine entities *hold* the RPG stat objects). Build stays
clean (0 warnings). A two-agent review pass audited the result; its findings
were applied.
### Added
- **Real player stats**: HP, attack, crit, armor, XP and leveling come from the
  `Player` class. HUD shows HP masks (1 per 25 HP), exact HP, and Level/XP.
- **Multiple enemies**: a `std::vector<EnemyEntity>`, one per map spawn, each
  holding an `Enemy` stat object seeded from a 10-type roster (Slime → Dragon
  Hatchling). Player damage = attack + weapon bonus, doubled on a crit.
- **XP & leveling**: killing an enemy grants its XP (with a "+N XP" popup); a
  full level pauses into a **LEVEL_UP** screen to pick Vitality (+25 HP) or
  Strength (+10 ATK) — replacing the old blocking `cin` prompt.
- **Inventory screen** (key **I**): lists the bag and equipped ATK/DEF/LUCK
  bonuses; 1–9 use a potion or equip gear. Equipped armor now actually mitigates
  incoming damage.
- **World loot**: enemies drop a `Pickup` (potion / sword / armor, chance
  30 + luck) that you collect by walking over it.
- **Tilemap hazards/transitions**: new `SPIKE` (`^`) and `DOOR` (`D`) tile types,
  parsed and rendered (behaviour is Backlog). Both levels gained a spike pit and
  an exit door.
### Changed
- Core RPG logic (`takeDamage`, `heal`, `gainExperience`, item use/equip) is now
  pure — no `cout`/`cin` — so it runs inside the real-time loop.
- `Item.h` no longer includes `colors.h` (its names clashed with raylib's
  RED/GREEN/BLUE), unblocking the whole Player chain for the engine.
### Fixed
- `EquipmentSystem` now has a destructor — equipped items no longer leak on
  death/retry or exit.
- `InventorySystem` signed/unsigned comparison warnings; added count/capacity
  getters.
- `Enemy::Update` ran its body only when *dead* (inverted condition).
- `Mount::rest` printed its status only when overfilling; it now reports every rest.

---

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
