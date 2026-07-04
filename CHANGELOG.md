# Changelog — Ashen Depths

## [Polish pass — deflect knockback, loot revival, live hints] — 2026-07-05
Build clean (0 warnings).
### Fixed
- **Deflect knockback actually moves the enemy now.** The shove was written
  straight into `velocity.x`, which the enemy state machine overwrote on its
  very next tick (`settle()` zeroes it), so it never integrated. EnemyEntity
  now stores the shove (`applyKnockback`) and plays it back for a short window
  that overrides state motion — the deflect finally reads physically.
- **Loot drops were dead code.** The whole Pickup pipeline (collect, draw,
  free) survived V2, but nothing ever *spawned* a pickup after the XP removal —
  so the bag, equipment bonuses and the Inventory screen were unreachable
  content. Kills now have an 18% chance to drop gear (weapon/armor/talisman
  only — no potions, healing stays soul-only), with stats scaling by the foe's
  max HP so later areas drop better gear.
- **`InputMap::codeName` static-buffer aliasing.** Letter/digit/fallback labels
  shared ONE static buffer, so any two results used in the same printf-style
  call aliased to the last one. Now a ring of 8 buffers (and the fallback's
  `sizeof` corrected to the element, not the pointer).
- **Stale controls hints.** The menu still said "Z/J Attack | X/K Parry |
  T Theme" (none of which match the real defaults). Both the menu and in-game
  hint lines are now BUILT FROM THE LIVE BINDINGS via `controlsHint()`, so they
  stay correct after any rebind.
### Changed
- **Debug area-cycle moved T → F1.** It also fires each area's ability unlock
  (via `spawnInto`), so a stray gameplay press of T — one slip from WASD —
  could leak Dash/Wall-Jump/Pogo. A function key can't be hit by accident.
- **"Defeated!" corpse marker fades out** over ~1.6s instead of floating in
  place forever.
- **`drawSky` is one gradient quad** (`DrawRectangleGradientV`) instead of 720
  per-frame `DrawLine` strips — identical output, far cheaper.
### Removed
- `GameState::LEVEL_UP` — dead enum value left over from the pre-V2 leveling
  system (no code referenced it).

---

## [Audit — ESC fix + enemy-variety distribution] — 2026-06-27
Build clean.
### Fixed
- **ESC no longer quits the game.** raylib's default exit key was closing the
  window on ESC; `SetExitKey(KEY_NULL)` hands ESC back to our own logic (pause /
  close menus; Quit from the main menu still exits).
### Changed
- **Enemy kinds now actually appear** across the run. Each level only has a few
  spawns, so the old `i % roster` always produced the first three types and the
  FLYER/ARMORED kinds were never seen. Spawns are now seeded with a **per-area
  offset**: Surface draws the gentle types 0-2 (no shields, before Dash unlocks),
  Misty Hollow draws 3-5 (introducing ARMORED + FLYER, exactly where Dash is
  granted), Corrupted draws 6-8. A deflect (from the start) or a back-dash breaks
  an armored guard, so this is never a damage wall.
### Audit notes (no code change needed)
- No terrain soft-locks: every level's floor is a continuous solid row to the
  portal, and the spike clusters are clearable with the base jump, so the
  story-gated Dash/Wall-Jump/Pogo are never *required* to traverse an area.

---

## [V2 #13 — Detailed V2 documentation] — 2026-06-26
Build clean (docs only).
### Added
- **`DOCUMENTATION_V2.md`**: an in-depth, emoji-free walkthrough of every V2
  system — the virtual-resolution render target + borderless fullscreen, the
  `InputMap` rebind layer, `Abilities` gating, the posture/stagger/deathblow
  loop, the enemy kinds (flyer/hopper/armored) + combos, the `Charms` system,
  the hub/NPCs/shop, the map + Seven Sins codex, and portals — down to function
  names, variable names, the encodings, and the save/settings file formats.
- A pointer to it from `DOCUMENTATION.md`.

---

## [V2 #12 — Seven-sins content table + Codex] — 2026-06-26
Build clean.
### Added
- **`include/Sins.h`**: a data-driven **Seven Deadly Sins** table — for each sin
  a region, boss, signature enemy, Bright/Dark world leaning, one-line lore and
  an accent colour (stored as r/g/b bytes, no raylib dependency). Placeholder
  content the designer can freely retune; the seam the full game's 7 regions /
  7 bosses / 7 enemy types will hang off.
- **Seven Sins codex** — a second page of the map screen (press **Tab** in MAP):
  a browsable row-per-sin list with accent swatches + a detail panel (boss,
  signature foe, world, lore) for the selected sin.

---

## [V2 #11 — Portal area transitions] — 2026-06-26
Build clean.
### Changed
- Area transitions are now **portals you walk into**, not a keypress on a door.
  Standing in a 'D' tile **charges a dwell timer** (`PORTAL_DWELL` ~0.55s) and
  then pulls you to the next area — no Up press. Tilemap now records door tile
  positions (`doors`) so each is drawn as a **swirling glowing gate** that
  **brightens and grows a filling core/ring** as you're pulled through; the HUD
  shows an "Entering portal..." charge bar instead of the old "Press Up" prompt.

---

## [V2 #10 — World map screen] — 2026-06-26
Build clean.
### Added
- **Map screen** (`GameState::MAP`, opened with **M**): a horizontal **area
  node-graph** (Hub → Surface → Misty Hollow → Corrupted) with the current node
  pulsing and **undiscovered areas shown as "???"**, plus a **minimap** of the
  current area drawn by scaling its solid tiles into a box with the **player
  marked**. Visited areas are tracked (`areaVisited`) on entry and **persist in
  the save**.

---

## [V2 #9 — Safe hub: NPCs + charm vendor shop] — 2026-06-26
Build clean.
### Added
- **Hub area** (`assets/levels/hub.txt`): a safe town with **no enemies**, now
  area **0** in the progression (Hub → Surface → Misty Hollow → Corrupted, doors
  wrap back to the hub). The run starts here.
- **NPCs**: walk up and press **Up/Interact** to talk. A **Wanderer** drops lore;
  the **Charm Vendor** opens the shop. In-range "Up: Talk/Shop" prompt + a
  bottom dialogue box (`GameState::DIALOGUE`).
- **Shop** (`GameState::SHOP`): buy charms with **Ash** (coins). Charms now have
  a **price** and an **owned** flag — the two starter charms are free, the rest
  must be **bought before they can be equipped** (the equip screen shows locked
  charms as "buy at shop"). Purchases + ownership persist in `savegame.txt`.
### Changed
- Area system widened to **4** (`AREA_COUNT`); ability unlocks shifted (Dash at
  Hollow = area 2, Wall-Jump/Pogo at Corrupted = area 3).

---

## [V2 #8 — Charms + notches + equip screen] — 2026-06-26
Build clean.
### Added
- **Charms** (`include/Charms.h`): a data-driven roster (6 placeholder charms),
  each costing **notches** against a fixed budget (**5**). `CharmLoadout` tracks
  the equipped set + budget; `CharmEffects` aggregates the deltas.
- **Equip screen** (`GameState::CHARMS`, opened with **C** in play): notch-budget
  pip meter, the roster with cost pips and an equipped gem, the selected charm's
  description; Enter equips/unequips (blocked when it would overflow notches).
- **Effects fold into live stats** via `applyCharms()`: Sharpened Nail (+nail
  damage), Soul Catcher / Steady Soul (+SOUL per hit), Quick Slash (faster
  swings), Sprintmaster (+move speed), Deep Focus (bigger/faster heal). The
  loadout **persists in `savegame.txt`** (`charms ...`) and re-applies on load.
### Changed
- `SOUL_PER_HIT` / `FOCUS_HEAL` / `FOCUS_TIME` and the player's move speed /
  attack cooldown are now **base values adjusted by charms** at runtime (V2
  progression is charms + story abilities, not leveling).

---

## [V2 #7 — Enemy variety: kinds, shields, combos] — 2026-06-26
Build clean.
### Added
- **`EnemyKind`** archetypes, assigned data-driven from the seed table:
  - **FLYER** — a gravity-free brain (`updateFlyer`) that hovers above the
    player and dives to strike; spawns aloft, sees a little farther, flaps wings.
  - **HOPPER** — grounded but **leaps toward the player** on a cooldown to close
    distance (Hollow-Knight husk).
  - **ARMORED** — a walker with a **frontal shield**: nail hits from the front
    **clang off (no damage)**; a **deflect or a Boko pogo breaks the shield**,
    then it's open. Steel tint + a drawn shield plate; always combos.
- **Combos**: after a strike, enemies can chain a **faster follow-up swing**
  (`comboLeft`) — ARMORED always, GROUND/HOPPER ~40% — which feeds the new
  deflect/posture loop with multi-hit timing.
- Per-archetype body colours so the roster reads at a glance.

---

## [V2 #6 — Sekiro-style parry: enemy posture + stagger] — 2026-06-26
Build clean.
### Added
- **Enemy posture meter** (`EnemyEntity::posture`): a deflect no longer just
  stuns — it **chips ~40% of the posture meter** (≈3 deflects to break) and
  shoves the enemy back. Landing nail hits chips a little too. Posture **drains**
  after a grace period without pressure, so you must stay on the offensive.
- **Stagger / deathblow**: filling the meter **breaks posture** → a long (~2.4s)
  wide-open STAGGER (hot-gold tint + "STAGGERED" tag), and the next hit is an
  amplified **deathblow** (×3 damage) that spends the window. Heavier shake,
  hit-stop and a "crack" cue on the break.
- A thin **gold posture bar** above each enemy's HP bar (shown only once posture
  has built), pulsing when full.
### Changed
- `addPosture()` / `breakPosture()` on `EnemyEntity`; the old flat 1.5s
  parry-stun is replaced by the posture path. Posture/stagger reset on recovery
  and on re-seed.

---

## [V2 #5 — Story-gated abilities] — 2026-06-26
Build clean.
### Added
- **`Abilities`** (`include/Abilities.h`): Metroidvania gating. **Dash,
  Wall-Jump and the Pogo start LOCKED**; move/jump/attack/parry/Focus are always
  available. `PlayerEntity` holds a non-owning pointer to main's `Abilities` and
  `PlayerEntity::can()` gates the dash, the wall cling/jump and the down-attack
  in `handleInput` — a locked ability simply cannot fire.
- **Unlock-on-area-entry** (a stand-in for story beats): entering **Misty
  Hollow** grants the **Dash**; entering the **Corrupted Depths** grants
  **Wall-Jump + Pogo**. `unlockForArea()` runs from `spawnInto`, is idempotent,
  and fires a framed **"NEW ABILITY: <name>"** banner + chime exactly once.
- Unlock flags persist in `savegame.txt` (`abilities <dash> <wall> <pogo>`),
  restored before spawn so a load never re-flashes. Old saves (no line) load as
  all-locked, which the natural area unlocks then restore.

---

## [V2 #4 — Input abstraction: rebindable keymap + mouse] — 2026-06-26
Build clean.
### Added
- **`InputMap`** (`include/InputMap.h` + `src/InputMap.cpp`): an Action→binding
  layer. The game asks for *actions* (Jump, Attack, Parry, Dash, Focus, Left,
  Right, Up, Down, Inventory) instead of raw keys, so every control is editable.
  Each action has a **primary and a secondary** binding; a binding is one int
  that holds either a `KEY_*` code or a mouse button (`MOUSE_BASE + button`).
- **Mouse support out of the box**: default Attack = **J / left-click**, Parry =
  **K / right-click**. Any action can be bound to a mouse button.
- **Controls / rebind screen** (`GameState::CONTROLS`, reached from Settings ›
  Controls): two-column (primary/secondary) editor; Enter on a cell arms capture
  and the next key/mouse press is bound (ESC cancels); a **Reset to defaults**
  row. Bindings persist to `settings.cfg` (`bind <action> <primary> <secondary>`).
### Changed
- `PlayerEntity::handleInput(dt)` → `handleInput(dt, const InputMap&)`; all raw
  `IsKey*` reads in the player and the main loop (movement, jump, attack, parry,
  dash, pogo-down modifier, door-enter, focus, bag) now route through `InputMap`.
- Default **Jump is now Space** (was Space/W/Up). W/Up are the **Up** action
  (door-enter / menus); arrows still mirror WASD for movement. All rebindable.

---

## [Fix — Fullscreen on Wayland/Linux + virtual-resolution scaling] — 2026-06-26
Build clean.
### Fixed
- **Fullscreen now works on Wayland/Linux (Arch).** Replaced the real GLFW
  exclusive `ToggleFullscreen()` — which routinely fails to grab the monitor on
  Wayland compositors (black screen / no resize) — with **borderless windowed
  mode** (`ToggleBorderlessWindowed`, via a new idempotent `setFullscreen(bool)`
  helper that only toggles when the state actually differs).
### Changed
- The whole game now renders into a fixed **1280x720 virtual-resolution render
  target**, then blits it **scaled and letterboxed** to the real window. So when
  the window grows to the monitor (fullscreen/borderless), the world and the
  fixed-coordinate HUD scale up to fill the screen instead of being stuck in a
  corner. Bilinear filtering on the upscale; aspect ratio preserved (16:9).

---

## [V2 #3 — Boko: the pogo bounce] — 2026-06-26
Build clean.
### Added
- **Down-attack pogo** ("Boko"): attacking while airborne and holding **Down**
  swings the nail downward; connecting with an enemy, the boss, or **spikes**
  bounces the player upward like a jump and **refreshes the air-dash** — so you
  can chain off foes and clear spike pits from above (Hollow-Knight style).
- A spike pogo takes priority over the spike's contact damage (you bop it from
  above instead of getting hurt). Downward slash visual + a ping on a spike pogo.

---

## [V2 #2 — Currency] — 2026-06-26
Build clean.
### Added
- **Coins ("Ash")** drop from slain enemies, **scaled by toughness**
  (`3 + maxHP/10`); a boss purse grants 100. A coin glyph + running total sit in
  the HUD with a brief gold "+N" popup on each drop.
- Coins **persist with the save** (kept across deaths) — ready for shops.

---

## [V2 #1 — Core re-tune: no leveling, soul-only heal, calmer movement] — 2026-06-26
First step of the Hollow Knight / Sekiro pivot (see CLAUDE.md "الرؤية V2").
Build clean.
### Changed
- **Weaker jump** (`jumpForce` -1200 → -1050) and a **calmer top speed**
  (`moveSpeed` 320 → 285); horizontal movement now **eases toward its target**
  (ground/air `accel`) instead of snapping, so it reads far less twitchy.
- `PlayerEntity::handleInput` now takes `dt` to drive that momentum easing.
### Removed
- **Leveling / XP** entirely (no more `LEVEL_UP` screen, XP-on-kill, or HUD
  Lv/XP) so the player can't out-scale the game; progression will come from
  charms + story-gated abilities.
- **Healing potions** — starting potions and the potion loot drop are gone;
  **SOUL/Focus is now the only heal.**

---

## [Misty Hollow — the Transition zone goes live] — 2026-06-26
The previously-unused `TRANSITION` theme is now a real, playable middle area.
Build clean.
### Added
- **Misty Hollow** (`assets/levels/transition.txt`): a foggy mid level (3
  enemies, spikes, two shrines, a door; no boss) generated by `gen_levels.py`.
- **Three-area progression**: doors now advance **Surface → Misty Hollow →
  Corrupted Depths** and wrap, each with its own palette and ambience. The `T`
  debug key cycles all three.
- A dedicated **ambient drone** for the Hollow (`music_transition.wav`) and a
  pale drifting **fog** effect to set it apart from the crimson Corrupted haze.
### Changed
- Save/Load now records the area by index across all three levels.

---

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
