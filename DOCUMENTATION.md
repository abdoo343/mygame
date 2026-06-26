# Ashen Depths — Project Documentation

A 2D action-platformer in **C++17 + Raylib**, in the spirit of **Hollow Knight**
and **Cuphead**. Lore: a world eaten by **"Dark Magic"** — a corruption fed by
greed and negative emotion — split between a bright **Surface** and the
**Corrupted Depths**.

This document is the single overview of everything the project contains and how
it fits together. For the chronological history see [CHANGELOG.md](CHANGELOG.md);
for the working agreement and roadmap see [CLAUDE.md](CLAUDE.md).

> **V2 systems** (rebindable input, story-gated abilities, Sekiro posture/stagger,
> enemy kinds, charms, the hub/shop, the map + Seven Sins codex, portals, the
> fullscreen fix) are documented in depth — function and variable level, no
> emoji — in [DOCUMENTATION_V2.md](DOCUMENTATION_V2.md). The controls table below
> reflects V1; the current default bindings live in `InputMap::resetDefaults` and
> are rebindable in Settings → Controls.

---

## 1. Build & Run

```bash
make        # g++ -std=c++17, links raylib + GL/X11/pthread...
./mygame
```
- Requires raylib installed (`/usr/lib/libraylib.so`) and OpenGL.
- The build is **warning-clean** (`-Wall`, 0 warnings, 0 errors).
- Levels are regenerated with `python3 tools/gen_levels.py`.

## 2. Controls

| Action | Keys |
|--------|------|
| Move | `A`/`D` or `←`/`→` |
| Jump (variable height, coyote + buffer) | `Space` / `W` / `↑` |
| Attack (nail) | `Z` / `J` |
| Parry (deflect + stun) | `X` / `K` |
| **Dash** (i-frames; one air-dash per jump) | `Left-Shift` / `L` |
| **Wall cling + wall jump** | hold into a wall while airborne, then jump |
| **Focus** (channel SOUL into a heal) | hold `F` while grounded + still |
| **Enter a door** (advance to the next area) | stand on a door, press `Up` / `W` |
| Inventory screen | `I` |
| Level-up choice | `1` (Vitality) / `2` (Strength) |
| Cycle area/theme (debug) | `T` |
| Pause | `Esc` |
| Settings | `S` (from menu or pause) |
| New game / Retry | `Enter` |
| Continue (load save) | `C` (on the menu, when a save exists) |

---

## 3. Architecture — the core idea

Two layers, joined by **composition** (each engine entity *holds* a stats object;
it never copies or duplicates the numbers):

```
Real-time layer (Raylib: physics + render)     RPG/stats layer (numbers, logic)
────────────────────────────────────────       ─────────────────────────────────
PlayerEntity   ── stats ─────────────────────▶  Player  : Character (HP/ATK/XP,
EnemyEntity    ── stats (std::optional<Enemy>)▶  Enemy   : Character  inventory,
BossEntity     ── self-contained ints            (Character : DynamicObject :       equipment)
Tilemap (grid world)                              GameObject)
```

- **`PlayerEntity`** holds a non-owning `Player* stats`. `main` owns the `Player`
  via `std::unique_ptr` and re-points after a respawn.
- **`EnemyEntity`** holds a `std::optional<Enemy> stats` (value semantics; the
  `Enemy` chain is copyable and has no owning pointers).
- **`BossEntity`** is intentionally self-contained (plain-int HP) — it has no RPG
  stats object because it reuses none of the inventory/leveling machinery.

### The `colors.h` ⨯ `raylib.h` rule
The legacy terminal palette `include/colors.h` defines `RED`/`GREEN`/`BLUE`/… as
`const std::string`, which **collide with raylib's `RED`/`GREEN`/`BLUE`**. The two
must never share a translation unit. This is why `Item.h` was changed to *not*
include `colors.h` (it now lives only in the `.cpp` files that print in colour),
which unblocked the whole `Player`/`Item` chain for the engine. Use raylib
`Color{r,g,b,a}` literals in any file that touches raylib.

### Game-state machine (`GameState`)
`MAIN_MENU → PLAYING ⇄ {PAUSED, INVENTORY, LEVEL_UP, SETTINGS} → GAME_OVER`
(SETTINGS is also reachable from `MAIN_MENU`). Drawing always renders the world
(or menu) underneath; overlays sit on top.

---

## 4. Code map

| File | Responsibility |
|------|----------------|
| `main.cpp` | Window, game loop, state machine, camera, HUD, combat resolution, loot, checkpoints, juice (shake/hit-stop), Focus/heal, settings + save/load, three-area progression, enemy/boss orchestration |
| `include/AudioManager.*` | SFX bank + per-theme streamed ambient music; volume/mute; no-op-safe with no audio device |
| `include/PlayerEntity.*` | Player physics + feel: run, variable jump, coyote/buffer, **dash**, **wall cling/jump**, attack, parry, **post-hit i-frames**, sub-stepped tile collision, draw |
| `include/EnemyEntity.*` | Ground-enemy AI FSM (patrol/chase/windup/strike/stunned/dead), line-of-sight, telegraphed attack, holds `Enemy` stats |
| `include/BossEntity.*` | First boss "The First Corruption": 2 phases, lunge/slam/volley, projectiles, shockwave, HP bar data |
| `include/Tilemap.*` | Grid level: load from text, queries, culled render; tile types `EMPTY/SOLID/SPIKE/DOOR`; spawn markers for player/enemies/checkpoints/boss |
| `include/GameState.h` | `GameState` + `WorldTheme` enums |
| `include/Player.*`, `Enemy.*`, `Character.*`, `Item.*`, `InventorySystem.*`, `EquipmentSystem.*`, `Mount.*`, `DynamicObject.*`, `GameObject.*` | The RPG stats/logic layer (decoupled from console I/O) |
| `tools/gen_levels.py` | Generates `assets/levels/*.txt` with exact widths |
| `tools/gen_sfx.py` | Synthesizes all SFX + ambient music into `assets/sfx/` (stdlib only) |
| `assets/levels/*.txt` | Surface, Misty Hollow (transition), and Corrupted level grids |
| `assets/sfx/*.wav` | Procedurally-generated sound effects + per-theme music loops |

### Level file format
`#` solid · `.` empty · `P` player spawn · `E` enemy spawn · `C` checkpoint ·
`^` spike · `D` door · `B` boss spawn. Spawn markers (`P E C B`) leave their cell
empty and resolve a resting Y onto the first solid tile below.

---

## 5. What's implemented (the full journey)

### Engine foundation (F1–F4 + a polish pass)
- **F1** Raylib window, dual `WorldTheme` palettes (Surface/Transition/Corrupted),
  animated menu, HP HUD, `Camera2D`, the state machine.
- **F1.1** Jump feel: variable height, coyote time, jump buffer.
- **F2** Nail attack (timed hitbox) + parry (deflect window + stun).
- **F3** Tile-based levels from text files, scrolling camera with clamping,
  axis-separated collision.
- **F4** Enemy AI: patrol → chase → telegraphed strike, with line-of-sight.
- **Polish pass:** collision sub-stepping (anti-tunneling) + seam-inset
  (anti-snag), snappier fall gravity, robust level loading.

### Terminal-RPG → Raylib migration (Phases 0–6)
The original turn-based RPG systems now drive the real-time game:
- **Phase 0** Decoupled core logic from `cout`/`cin`; added stat getters; broke
  the `colors.h` contamination.
- **Phase 1** Composition: `PlayerEntity` holds `Player*`; real HP (mask = 25 HP),
  damage = attack + weapon bonus, crit, armor + equipped-defense mitigation.
- **Phase 2** `std::vector<EnemyEntity>`, one per spawn, each holding `Enemy`
  stats seeded from a 10-type roster (Slime → Dragon Hatchling).
- **Phase 3** XP awarded on kill (with a popup); level-ups queued.
- **Phase 4** Visual **inventory** screen (`I`): list bag + equipment bonuses,
  use/equip with number keys.
- **Phase 5** Visual **level-up** screen: pick Vitality/Strength (replaced the
  old blocking `cin`).
- **Phase 6** World **loot**: enemies drop a `Pickup` (potion/sword/armor, chance
  30 + luck) collected on contact.
- **Quick wins:** fixed `Enemy::Update` inverted condition, `Mount::rest` message,
  `InventorySystem` sign-compare; added `SPIKE`/`DOOR` tile types.

### Backlog mechanics (latest)
- **Dodge Dash** — flat directional burst, suspends gravity, **i-frames**, one
  air-dash per jump (no infinite glide), afterimage trail, HUD cooldown pip.
- **Wall cling + wall jump** — cling (capped fall) when holding into a *real*
  wall airborne; jump launches up-and-away with a control lockout and a
  wall-coyote grace; never double-jumps with the ground jump.
- **Checkpoints** — `C` shrines: touch to set the respawn anchor + full heal.
  Death respawns at the last shrine **keeping level/XP/inventory**.
- **Juice** — screen shake (jittered camera copy, max-combined, decaying),
  hit-stop (the PLAYING *update* freezes briefly on impact while rendering
  continues), and post-hit invulnerability with a blink (prevents multi-hit
  chip). Shake/freeze only fire on a *real* hit, never on a dash/i-frame evade.
- **First boss — "The First Corruption"** — 96×120, 400 HP, two phases:
  - *Phase 1:* **Lunge** (telegraph → horizontal charge, body contact) and
    **Ground Slam** (leap → crash → expanding floor shockwave, + body crush).
  - *Phase 2* (≤50% HP, after an invulnerable roar): faster, adds a 3-bolt
    **dark-magic projectile volley**.
  - Telegraphed and dodgeable; defeat grants 150 XP + a victory banner. Wide
    top-center HP bar with a phase pip.
- **Spikes & doors (live)** — spike strips deal contact damage, grant i-frames,
  and bounce the player back to their last safe footing (a dash/i-frame passes
  through). Backed by `Tilemap::overlapsSpike/overlapsDoor`.

### Systems & content (latest batch)
- **Audio** — `AudioManager` plays a 16-effect SFX bank and a per-area streamed
  ambient loop. *Everything is synthesized*, no downloaded assets: `gen_sfx.py`
  writes the WAVs with the Python standard library. No-op-safe with no device.
- **Settings** (`S`) — SFX volume, music volume (live preview), mute, and
  fullscreen; persisted to `settings.cfg`.
- **Focus / heal** (`F`) — landed hits charge a **SOUL** meter; holding F while
  grounded and still channels ~0.9s to spend 33 SOUL for one mask (25 HP). The
  channel cancels on movement, leaving the ground, attacking, dashing, parrying,
  or taking a hit — a deliberate, risky commitment. SOUL is lost on death.
- **Save / Load** — checkpoints **auto-save** the full run (stats, soul, bag,
  gear bonuses, area + checkpoint) to `savegame.txt`; the menu's **Continue**
  (`C`) restores it and drops you at the saved shrine.
- **Three-area progression** — **Surface → Misty Hollow (Transition) → Corrupted
  Depths**, each with its own palette, ambience, and a particle/fog atmosphere.
  Doors advance forward and wrap.

---

## 6. Combat resolution (where the numbers meet the world)

All in `main.cpp`'s PLAYING update:
- **Player nail → target:** one hit per swing (`attackHitLanded`), across enemies
  *and* the boss. Damage via `Player::rollAttackDamage` (attack + weapon, ×2 on a
  crit roll of `10 + luck`).
- **Enemy/Boss → player:** the attacker's active hitbox vs the player rect →
  `player.receiveHit(dmg)`. `receiveHit` resolves in order **parry → dash-evade →
  i-frame → real hit** (real hits route through `Player::takeDamage`, subtracting
  base armor + equipped defense). A real hit (HP actually dropped) is what earns
  screen shake + hit-stop; evades earn nothing.
- **On enemy/boss death:** XP grant, juice, and (enemies) a loot roll.

---

## 7. Known limitations / Backlog (not yet built)

- **Sprites + animation** — the game still draws with shapes/primitives. This is
  the one remaining item that genuinely needs external art (an artist or an asset
  pack such as Kenney.nl); it can't be synthesized in-engine the way the audio
  was. Everything else on the original roadmap is now built.
- **More content** — one boss and three demo areas so far; the framework (level
  files, enemy roster, boss state machine) is ready for more.
- Audio is procedurally synthesized (chiptune-flavoured); swapping in recorded
  SFX/music later is just a matter of replacing the files in `assets/sfx/`.

---

## 8. Engineering notes

- **Build is the source of truth** — IDE diagnostics can lag; every change is
  validated with `make` (0 warnings) and, for level parsing, a headless load test
  (no GUI/xvfb on the dev box).
- **Tile collision** (player, enemy, boss) is one shared pattern: clamp `dt`,
  sub-step so no move exceeds half a tile (no tunneling), inset perpendicular
  edges by 2px (no seam snag), and a 1px ground probe to keep `onGround` stable.
- **Memory ownership:** `Player` (unique_ptr in `main`); `InventorySystem` owns
  bag `Item*` (frees in its dtor); `EquipmentSystem` owns equipped items (has a
  dtor); world `Pickup`s own their `Item*` until collected (ownership moves to the
  bag) or the level resets/closes (freed). No leaks, no double-frees.
- Work proceeds feature-by-feature: implement → review → `make` clean → update
  `CHANGELOG.md` → commit on the `ashen-depths` branch.

🤖 Generated with [Claude Code](https://claude.com/claude-code)
