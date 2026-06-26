# Ashen Depths - V2 Systems Documentation

This document explains, in detail, every system added during the V2 pass that
turns Ashen Depths from a linear action-platformer into a preparation prototype
in the spirit of Hollow Knight and Sekiro, themed on the seven deadly sins. It
describes the architecture, the files, the data structures, the named functions
and variables, and the programming techniques behind each feature. There are no
emoji in this document by design.

For the original engine (the F1 to F4 milestones, the terminal-to-Raylib
migration, the first boss) see `DOCUMENTATION.md`. For the chronological history
see `CHANGELOG.md`. For the working agreement and the V2 roadmap see `CLAUDE.md`.

--------------------------------------------------------------------------------

## 0. Build and run

```
make          # g++ -std=c++17 -Wall, links raylib + GL/X11/pthread/dl/rt/m
./mygame
```

The `Makefile` compiles `main.cpp` plus every file matched by
`$(wildcard src/*.cpp)`, so any new translation unit added under `src/` is
picked up automatically. The build is warning-clean under `-Wall`. Levels are
plain text under `assets/levels/`; sound effects are generated procedurally by
`python3 tools/gen_sfx.py` into `assets/sfx/`.

The two persisted files (both git-ignored) are:

- `settings.cfg`  - audio volumes, mute, fullscreen, and the rebindable controls.
- `savegame.txt`  - the run state (stats, soul, coins, world position, charms,
  abilities, visited areas, bag).

--------------------------------------------------------------------------------

## 1. Core architecture recap

Three rules carry over from V1 and constrain everything below.

1. **Composition, not inheritance, between the engine and the RPG layer.**
   `PlayerEntity` and `EnemyEntity` are the real-time physics and rendering
   layer (Raylib). The older `Player` and `Enemy` classes are the numbers layer
   (health, attack, inventory). An entity holds a pointer or an
   `std::optional` to its stats object; it never copies the numbers.
   `PlayerEntity::stats` is a non-owning `Player*`; `EnemyEntity::stats` is a
   `std::optional<Enemy>`.

2. **`include/colors.h` must never share a translation unit with `raylib.h`.**
   `colors.h` defines `RED`, `GREEN`, `BLUE` as `const std::string`, which
   clashes with Raylib's color macros. Every header introduced in V2
   (`InputMap.h`, `Abilities.h`, `Charms.h`, `Sins.h`) is therefore either
   Raylib-only or pure data with no Raylib types in its interface, so it can be
   included anywhere safely.

3. **One game state machine drives the screens.** `enum class GameState`
   (`include/GameState.h`) is the single source of truth for what the frame is
   doing. V2 added `SETTINGS`, `CONTROLS`, `CHARMS`, `SHOP`, `DIALOGUE`, and
   `MAP` to it (and stopped using `LEVEL_UP`, since V2 removes leveling).

### 1.1 Virtual-resolution rendering (the fullscreen fix)

The game is authored at a fixed design resolution, `SCREEN_W = 1280` by
`SCREEN_H = 720`. All HUD and menu layout uses those fixed coordinates. To make
fullscreen correct on every platform - in particular Wayland/Linux, where the
real exclusive-fullscreen path frequently fails - the whole frame is rendered
into a `RenderTexture2D` at the design resolution and then blitted, scaled and
letterboxed, to the actual window.

In `main()`:

```cpp
RenderTexture2D screenTarget = LoadRenderTexture(SCREEN_W, SCREEN_H);
SetTextureFilter(screenTarget.texture, TEXTURE_FILTER_BILINEAR);
```

Each frame the draw phase is wrapped:

```cpp
BeginTextureMode(screenTarget);
ClearBackground(BLACK);
... draw the entire game at 1280x720 ...
EndTextureMode();

BeginDrawing();
ClearBackground(BLACK);
float winW = GetScreenWidth(), winH = GetScreenHeight();
float scale = fminf(winW / SCREEN_W, winH / SCREEN_H);  // limiting axis -> no distortion
float dstW = SCREEN_W * scale, dstH = SCREEN_H * scale;
Rectangle src = {0, 0, SCREEN_W, -SCREEN_H};  // negative height: render textures are y-flipped
Rectangle dst = {(winW - dstW) * 0.5f, (winH - dstH) * 0.5f, dstW, dstH};
DrawTexturePro(screenTarget.texture, src, dst, {0,0}, 0, WHITE);
EndDrawing();
```

`scale` picks the smaller of the two axis ratios, so the 16:9 image is never
stretched; the leftover space becomes letterbox or pillarbox bars. The source
rectangle's height is negative because Raylib stores render textures with the
OpenGL origin at the bottom-left.

Fullscreen itself is toggled by a single idempotent helper:

```cpp
static void setFullscreen(bool on) {
    bool isBorderless = IsWindowState(FLAG_BORDERLESS_WINDOWED_MODE);
    if (on != isBorderless) ToggleBorderlessWindowed();
}
```

`ToggleBorderlessWindowed()` resizes the window to the monitor and drops the
border, which every compositor honors, instead of requesting the GLFW exclusive
video mode that Wayland tends to reject. Because the helper only toggles when
the desired state differs from the current `FLAG_BORDERLESS_WINDOWED_MODE`, it
is safe to call both at startup (applying the saved preference) and on every
user toggle.

--------------------------------------------------------------------------------

## 2. Input abstraction: rebindable keymap and mouse (V2 #4)

Files: `include/InputMap.h`, `src/InputMap.cpp`.

The game no longer reads raw `KEY_*` codes for gameplay. It asks for an
**Action** and the input layer resolves it through the current bindings, so
every control is rebindable and a mouse button can stand in for a key.

### 2.1 The Action enum and the binding encoding

```cpp
enum class Action {
    Left, Right, Up, Down,
    Jump, Attack, Parry, Dash, Focus,
    Inventory,
    COUNT
};
```

`Action::COUNT` is the idiom for "number of actions" - it is always the last
enumerator, so loops run `for (int i = 0; i < (int)Action::COUNT; i++)` and the
arrays below are sized `[(int)Action::COUNT]`.

Each action has a **primary** and a **secondary** binding, so the classic
"WASD or arrows" and "key or mouse" feel survives while still being editable.
A binding is a single `int`:

- A Raylib `KEY_*` code (these are small positive integers), or
- A mouse button encoded as `MOUSE_BASE + button`, where
  `MOUSE_BASE = 1000` lifts the 0..6 mouse-button range clear of any key code,
  or
- `NONE = 0`, meaning unbound (ignored).

```cpp
struct InputMap {
    static constexpr int MOUSE_BASE = 1000;
    static constexpr int NONE       = 0;
    int primary  [(int)Action::COUNT];
    int secondary[(int)Action::COUNT];
    ...
};
```

### 2.2 Resolving a binding

The single-code helpers branch on the encoding:

```cpp
bool InputMap::codeDown(int code) {
    if (code == NONE) return false;
    if (isMouse(code)) return IsMouseButtonDown(code - MOUSE_BASE);
    return IsKeyDown(code);
}
```

`isMouse(code)` is `code >= MOUSE_BASE`. There are matching `codePressed` and
`codeReleased` helpers using `IsMouseButtonPressed`/`IsKeyPressed` and the
released variants. The per-action query then tries both bindings:

```cpp
bool InputMap::down(Action a) const {
    return codeDown(primary[(int)a]) || codeDown(secondary[(int)a]);
}
```

`pressed` (edge: went down this frame) and `released` are analogous. Gameplay
uses `down` for held inputs (movement, hold-jump, the pogo Down modifier) and
`pressed` for one-shot inputs (jump, attack, parry, dash, interact).

### 2.3 Default bindings

`resetDefaults()` sets the defaults, chosen to be playable mouse-first out of
the box:

| Action     | Primary       | Secondary           |
|------------|---------------|---------------------|
| Left       | `A`           | Left arrow          |
| Right      | `D`           | Right arrow         |
| Up         | `W`           | Up arrow            |
| Down       | `S`           | Down arrow          |
| Jump       | `Space`       | none                |
| Attack     | `J`           | Left mouse button   |
| Parry      | `K`           | Right mouse button  |
| Dash       | `Left Shift`  | `L`                 |
| Focus      | `F`           | none                |
| Inventory  | `I`           | `Tab`               |

Jump is `Space` by default (V2 deliberately moves off W/Up jumping toward the
Hollow Knight dedicated-jump feel); Up is reserved for entering things and menu
navigation. All of it is rebindable.

### 2.4 Rebind capture and labels

`pollAnyInput()` returns the first key or mouse button pressed this frame,
encoded the same way bindings are, or `NONE`:

```cpp
int InputMap::pollAnyInput() {
    int k = GetKeyPressed();                 // drains Raylib's keypress queue
    if (k != 0 && k != KEY_ESCAPE) return k;
    for (int b = MOUSE_BUTTON_LEFT; b <= MOUSE_BUTTON_BACK; b++)
        if (IsMouseButtonPressed(b)) return MOUSE_BASE + b;
    return NONE;
}
```

`KEY_ESCAPE` is intentionally never returned, so the caller can always treat
Escape as "cancel the rebind". `actionName(Action)` returns the row label
("Jump", "Attack", ...). `codeName(int)` returns a human-readable label for a
binding: single letters and digits map straight to their glyph (Raylib key
codes are ASCII for those ranges), named keys have a switch
(`Space`, `Enter`, `L Shift`, the arrows, and so on), mouse buttons get
`Mouse L`/`Mouse R`/`Mouse M`/`Mouse 4`/`Mouse 5`, `NONE` shows an em dash, and
anything else falls back to `Key <code>` via `snprintf`.

### 2.5 Wiring and the CONTROLS screen

`PlayerEntity::handleInput` took an extra parameter:
`void handleInput(float dt, const InputMap& in)`. Inside it, the dash, the
movement target, the jump buffer, the hold-jump variable height, the attack,
the pogo Down modifier and the parry all go through `in.pressed(...)` and
`in.down(...)`. `main.cpp` calls `player.handleInput(dt, controls)` and routes
its own reads - portal/door interact, the Focus channel, opening the bag -
through the same `controls` object.

The `CONTROLS` game state is the rebind screen, reached from
Settings -> Controls. `drawControlsScreen(controls, controlsSel, controlsCol,
awaitingBind)` lists each action with its primary and secondary binding in two
columns. The cursor is a `(row, column)` pair: `controlsSel` is the row,
`controlsCol` is 0 for primary or 1 for secondary. Pressing Enter on a cell sets
`awaitingBind = true`; the next frame, `pollAnyInput()` captures the next key or
mouse button into that cell (Escape cancels). A final "Reset to defaults" row
calls `resetDefaults()`. Closing the screen calls `saveSettings()`.

### 2.6 Persistence

`settings.cfg` is line-oriented. The loader reads a leading token and branches:
the keyword `bind` is followed by three integers
`bind <action-index> <primary> <secondary>`; every other keyword is a
`<name> <float>` pair (`sfx`, `music`, `mute`, `fullscreen`). The saver writes
the float settings and then one `bind` line per action.

--------------------------------------------------------------------------------

## 3. Story-gated abilities (V2 #5)

File: `include/Abilities.h` (pure data). Owner: `main`. Reader: `PlayerEntity`.

V2 is a Metroidvania: the player starts able to move, jump, attack, parry and
Focus, but the traversal and combat abilities below begin **locked** and are
granted later.

```cpp
struct Abilities {
    bool dash     = false;
    bool wallJump = false;
    bool pogo     = false;
    bool unlock(int which) {           // 0=dash, 1=wallJump, 2=pogo
        bool* slot = (which == 0) ? &dash : (which == 1) ? &wallJump : &pogo;
        if (*slot) return false;       // already unlocked -> no event
        *slot = true;
        return true;                   // newly unlocked -> caller may fire a cue
    }
};
```

Jump is deliberately not a flag, since locking it would brick the start.
`PlayerEntity` holds a non-owning `const Abilities* abilities` and a guard:

```cpp
bool PlayerEntity::can(int which) const {
    if (!abilities) return true;       // null (tests/tools) -> everything available
    switch (which) {
        case 0:  return abilities->dash;
        case 1:  return abilities->wallJump;
        case 2:  return abilities->pogo;
        default: return true;
    }
}
```

In `handleInput`, the dash start is gated by `can(0)`, the wall-cling decision by
`can(1)`, and the pogo (the `downAttacking` flag set on an airborne attack) by
`can(2)`. A locked ability simply cannot fire; if `abilities` is null the gate is
open, so the headless tests and tools never get locked out.

Unlocks happen on first entry to an area, a stand-in for the story beats that
will grant them in the finished game. In `main`:

```cpp
auto unlockForArea = [&](int idx) {
    if (idx == 2) {  // Misty Hollow
        if (abilities.unlock(0)) { abilityFlashName = "Dash"; abilityFlashTimer = 2.4f; audio.play(Sfx::LEVELUP); }
    } else if (idx == 3) {  // Corrupted Depths
        if (abilities.unlock(1)) { abilityFlashName = "Wall Jump"; abilityFlashTimer = 2.4f; audio.play(Sfx::LEVELUP); }
        if (abilities.unlock(2)) { abilityFlashName = "Pogo";      abilityFlashTimer = 2.4f; audio.play(Sfx::LEVELUP); }
    }
};
```

`unlockForArea(areaIndex(m))` runs from `spawnInto`, so every area entry triggers
it. Because `unlock` returns true only the first time, the "NEW ABILITY" banner
(drawn while `abilityFlashTimer > 0`) and the chime fire exactly once. The three
flags persist in `savegame.txt` (`abilities <dash> <wall> <pogo>`); on load they
are restored before `spawnInto`, then `abilityFlashTimer` is forced to zero so a
load never re-flashes.

--------------------------------------------------------------------------------

## 4. Sekiro-style parry: posture and stagger (V2 #6)

Files: `include/EnemyEntity.h`, `src/EnemyEntity.cpp`, and the combat resolution
in `main.cpp`.

A deflect no longer just stuns the enemy. It chips a **posture** meter; filling
that meter **breaks posture** into a long, open **stagger** during which the next
hit is an amplified **deathblow**.

### 4.1 Posture state on EnemyEntity

```cpp
float posture          = 0.0f;
float postureMax       = 100.0f;
float postureRegen     = 26.0f;   // drain per second once recovery begins
float postureGraceTime = 1.3f;    // grace after the last gain before draining
float postureGraceTimer= 0.0f;
float staggerTime      = 2.4f;    // length of the open window on a break
bool  staggered        = false;
```

`addPosture(float)` adds posture, refreshes the grace timer, and returns true
exactly when the push fills the meter (a break), but never while already
staggered:

```cpp
bool EnemyEntity::addPosture(float amount) {
    if (!alive() || staggered) return false;
    posture += amount;
    postureGraceTimer = postureGraceTime;
    if (posture >= postureMax) { posture = postureMax; return true; }
    return false;
}
```

`breakPosture()` enters the stagger: it sets `staggered = true`, pins
`posture = postureMax`, and reuses the existing `getStunned(staggerTime)` to
freeze the enemy. In `update()`, the posture meter drains once the grace timer
expires and the enemy is not staggered; when the stun ends, `staggered` clears
and `posture` resets to zero (posture is spent after a break).

### 4.2 The deflect and deathblow loop in main

When an enemy strike overlaps the player and the player is parrying
(`player.receiveHit` returns true), the deflect path runs:

```cpp
if (parried) {
    if (e.shielded) e.breakShield();                // deflect also drops a guard
    bool broke = e.addPosture(POSTURE_PER_DEFLECT);  // 40 by default (~3 to break)
    e.velocity.x = (e.position.x < player.position.x ? -1 : 1) * 140.0f;  // knockback
    parryFlashTimer = 0.7f;
    if (broke) { e.breakPosture(); addShake(11,0.32f); hitStopTimer = max(...,0.12f); audio.play(Sfx::ENEMY_DIE); }
    else       { addShake(7,0.20f); hitStopTimer = max(...,0.07f); audio.play(Sfx::PARRY); }
}
```

On the player's nail hit, a staggered enemy takes amplified damage and the open
window is spent:

```cpp
bool deathblow = e.staggered;
if (deathblow) { dmg *= DEATHBLOW_MULT; e.staggered = false; }  // 3x
else           { e.addPosture(POSTURE_PER_HIT); }               // aggression chips 8
e.receiveDamage(dmg);
```

The tuning constants live together near the soul constants in `main`:
`POSTURE_PER_DEFLECT = 40`, `POSTURE_PER_HIT = 8`, `DEATHBLOW_MULT = 3`.

### 4.3 Posture HUD

`EnemyEntity::draw()` shows a thin gold posture bar just above the HP bar, drawn
only once `posture > 0.5` so resting enemies are not cluttered; it brightens when
full. A staggered enemy is tinted hot-gold and labeled `STAGGERED`.

--------------------------------------------------------------------------------

## 5. Enemy variety: kinds, shields, combos (V2 #7)

Files: `include/EnemyEntity.h`, `src/EnemyEntity.cpp`, and the spawn seeding plus
combat in `main.cpp`.

```cpp
enum class EnemyKind { GROUND, FLYER, HOPPER, ARMORED };
```

The kind is assigned data-driven from the spawn seed table (Section 5.5).

### 5.1 FLYER

A flyer ignores gravity and tile collision. `update()` short-circuits to a
self-contained brain:

```cpp
if (kind == EnemyKind::FLYER) { updateFlyer(dt, map, playerCenter); return; }
```

`updateFlyer` runs its own STUNNED/WINDUP/STRIKE/PATROL/CHASE handling. In
PATROL/CHASE it steers toward a point a little above the player
(`playerCenter.y - hoverOffset`) by normalizing the vector to that target and
scaling by `chaseSpeed`, then integrating `position` directly (no gravity) and
clamping inside the map bounds. When close enough it telegraphs (WINDUP) and
dives along its facing during STRIKE. Flyers spawn aloft and have a slightly
larger `detectRange`.

### 5.2 HOPPER

A hopper uses the normal ground FSM but, while chasing on the ground, leaps
toward the player on a cooldown:

```cpp
if (kind == EnemyKind::HOPPER && state == CHASE && onGround && hopTimer <= 0) {
    velocity.y = -900;
    velocity.x = (dx > 0 ? 1 : -1) * chaseSpeed * 1.35f;
    hopTimer   = hopCooldown;          // 1.15s
    onGround   = false;
    ...collideWithMap...; return;       // commit to the leap arc this frame
}
```

The leap arcs under normal gravity, closing distance the way a Hollow Knight husk
does.

### 5.3 ARMORED shield

An armored enemy carries a frontal shield. `blocksFrontalHit(attackerCenterX)`
returns true when the hit comes from the side the enemy faces:

```cpp
bool blocksFrontalHit(float attackerCenterX) const {
    if (!shielded) return false;
    bool fromRight = attackerCenterX > position.x + width * 0.5f;
    return fromRight == facingRight;   // attack lands on the facing (shielded) side
}
```

In `main`, a normal nail on a shielded front clangs off and deals no damage; a
Boko pogo punches through and calls `breakShield()`; a successful deflect also
calls `breakShield()`. `breakShield()` drops `shielded`, flashes, and jolts
posture by 30. So the player breaks armor by deflecting an attack or pogoing the
shield, then opens up the normal damage and posture loop.

### 5.4 Combos

After a strike ends, an enemy can chain a faster follow-up swing instead of
recovering:

```cpp
if (state == STRIKE && strikeTimer <= 0) {
    if (comboLeft > 0) { comboLeft--; state = WINDUP; windupTimer = windupTime * 0.6f; }
    else               { cooldownTimer = atkCooldown; state = CHASE; }
}
```

`comboLeft` is seeded when a fresh attack begins: ARMORED always gets one
follow-up; GROUND and HOPPER get one about 40 percent of the time
(`GetRandomValue(0,100) < 40`). Combos pair naturally with the new posture loop -
multi-hit timing to deflect.

### 5.5 The seed table and spawn wiring

`EnemySeed` (in `main.cpp`) now carries a kind:

```cpp
struct EnemySeed { int id; const char* name; int hp; int atk; int xp; EnemyKind kind; };
```

The ten-entry `ENEMY_TYPES` table assigns each archetype (slimes are GROUND,
scouts/assassins are HOPPER, mages/demons/hatchlings are FLYER, thugs/trolls are
ARMORED). In the spawn loop, each `EnemyEntity` is seeded by `i %
ENEMY_TYPE_COUNT`; `e.kind = s.kind`, `e.shielded = (s.kind == ARMORED)`, flyers
are lifted up and given a larger detect range. `draw()` tints the body per kind,
draws flapping wings on flyers and a steel plate on a raised shield.

--------------------------------------------------------------------------------

## 6. Charms: notches and the equip screen (V2 #8)

File: `include/Charms.h` (pure data). Owner and applier: `main`.

V2 removes leveling; build-defining power comes from charms, each costing a
number of **notches** out of a fixed budget.

### 6.1 Data tables

```cpp
struct CharmDef {
    const char* name; const char* desc;
    int notch; int price;                 // notch cost to equip, coin cost to buy
    int nailDamage; int soulPerHit; int focusHealBonus;
    float moveSpeedMult; float attackCdMult; float focusTimeMult;
};
```

`CHARMS[]` holds six placeholder charms (Sharpened Nail, Soul Catcher, Quick
Slash, Sprintmaster, Deep Focus, Steady Soul). Each effect field is a plain delta
the game applies at point of use - there is no leveling math. The two price-0
charms are owned from the start; the rest are bought at the hub shop.

`CharmEffects` is the aggregate of an equipped set (ints summed, floats
multiplied). `CharmLoadout` tracks two boolean arrays, `equipped[CHARM_COUNT]`
and `owned[CHARM_COUNT]`, plus `NOTCH_MAX = 5`:

- `notchesUsed()` sums the notch cost of equipped charms.
- `canEquip(i)` allows turning a charm off always, but turning one on only if it
  is owned and `notchesUsed() + CHARMS[i].notch <= NOTCH_MAX`.
- `toggle(i)` flips a charm, respecting `canEquip`.
- `effects()` folds the equipped charms into a `CharmEffects`.

The default constructor sets `owned[i] = (CHARMS[i].price == 0)`.

### 6.2 Applying effects

`main` keeps base constants and live "effective" values:

```cpp
const int   BASE_SOUL_PER_HIT = 11;
const int   BASE_FOCUS_HEAL   = 25;
const float BASE_FOCUS_TIME   = 0.9f;
const float BASE_MOVE_SPEED   = 285.0f;
const float BASE_ATTACK_CD    = 0.32f;
int soulPerHit; int focusHeal; float focusTime; int charmNailDmg;

auto applyCharms = [&]() {
    CharmEffects fx = charms.effects();
    charmNailDmg          = fx.nailDamage;
    soulPerHit            = BASE_SOUL_PER_HIT + fx.soulPerHit;
    focusHeal             = BASE_FOCUS_HEAL   + fx.focusHealBonus;
    focusTime             = BASE_FOCUS_TIME   * fx.focusTimeMult;
    player.moveSpeed      = BASE_MOVE_SPEED   * fx.moveSpeedMult;
    player.attackCooldown = BASE_ATTACK_CD    * fx.attackCdMult;
};
```

`applyCharms()` runs once at startup, again after a load, and on every charm
toggle. `soulPerHit`, `focusHeal` and `focusTime` replaced the former
compile-time constants throughout the soul-gain, Focus-heal and Focus-ring code;
`charmNailDmg` is added to the rolled nail damage against both enemies and the
boss.

### 6.3 The equip screen

`GameState::CHARMS`, opened with `C` in play. `drawCharmsScreen(charms,
charmsSel)` shows a notch-budget pip meter (filled for used, hollow for free), a
row per charm with an equipped gem and notch-cost pips, and the selected charm's
description. Unowned charms are dimmed and labeled "locked - buy at shop".
Pressing Enter toggles the highlighted charm if `canEquip` allows, then calls
`applyCharms()` and `saveGame()`.

--------------------------------------------------------------------------------

## 7. The safe hub: NPCs and the shop (V2 #9)

Files: `assets/levels/hub.txt`, plus the NPC struct, shop and dialogue states in
`main.cpp`.

### 7.1 Area progression widened to four

The hub became area 0. The arrays grew to four entries and a named count:

```cpp
Tilemap*   areas[4]      = { &hubMap, &surfaceMap, &transitionMap, &corruptedMap };
WorldTheme areaThemes[4] = { SURFACE, SURFACE, TRANSITION, CORRUPTED };
const int  AREA_COUNT    = 4;
```

`areaIndex()` loops to `AREA_COUNT`; the portal and the debug theme-cycle advance
`(areaIndex(map) + 1) % AREA_COUNT`, so from the Corrupted Depths the portal
wraps back to the hub (returning to town). The run starts in the hub. Ability
unlocks shifted accordingly: Dash at index 2 (Misty Hollow), Wall-Jump and Pogo
at index 3 (Corrupted Depths). The hub has no `E` markers, so the existing spawn
loop produces zero enemies there.

### 7.2 NPCs

```cpp
struct NPC {
    Vector2 pos; const char* name; const char* line; bool isShop;
    Rectangle rect()     const { return { pos.x, pos.y, 30, 48 }; }
    Rectangle talkZone() const { return { pos.x - 40, pos.y - 10, 110, 70 }; }
};
```

`hubNPCs` holds two: a "Wanderer" with a lore line, and the "Charm Vendor" with
`isShop = true`. During the PLAYING update, only while in the hub
(`areaIndex(map) == 0`), the code sets `atNPC` to the index of any NPC whose
`talkZone` overlaps the player; pressing Up/Interact there opens the shop (for
the vendor) or sets `dialogueName`/`dialogueLine` and switches to
`GameState::DIALOGUE`. NPCs draw as robed figures with the name floating above
and an "Up: Talk" or "Up: Shop" prompt when in range.

### 7.3 The shop

`GameState::SHOP`. `drawShopScreen(charms, shopSel, coins)` shows the wallet at
the top and a row per charm with either "owned" or a price in Ash. Pressing Enter
buys the highlighted charm if it is unowned and affordable: it subtracts the
price from `coins`, sets `charms.owned[shopSel] = true`, and calls `saveGame()`.
The economic loop is: slay enemies for Ash (Section 9), buy charms at the vendor,
equip them within the notch budget.

### 7.4 Dialogue

`GameState::DIALOGUE` draws a framed line at the bottom of the screen with the
NPC name and text; Enter, Escape, or Up closes it.

--------------------------------------------------------------------------------

## 8. The map screen and the Seven Sins codex (V2 #10 and #12)

### 8.1 Map screen

`GameState::MAP`, opened with `M`. Two pages selected by `mapPage` (Tab toggles).

Page 0, `drawMapScreen(areaNames, areaCount, current, visited, map,
playerCenter)`, draws a horizontal node graph of the four areas connected by
lines: the current node pulses (a sine of `GetTime()`), visited nodes are bright,
and undiscovered nodes are dim and labeled "???". Below it is a minimap of the
current area, built by scaling the tile grid into a fixed box: it iterates
`map.isSolid(tx, ty)` and draws a small rectangle for each solid cell, then plots
the player as a dot at
`(playerCenter.x / map.pixelWidth(), playerCenter.y / map.pixelHeight())` scaled
into the box.

`areaVisited[AREA_COUNT]` is set true in `spawnInto` and persists in
`savegame.txt` (`visited <...>`).

### 8.2 Seven Sins content table

File: `include/Sins.h` (pure data). The lore is that the Dark Magic is fed by the
seven deadly sins; the full game plans seven regions, each bound to a sin with
its own boss, signature enemy, and a Bright or Dark world leaning.

```cpp
struct SinRegion {
    const char* sin; const char* region; const char* boss;
    const char* signatureEnemy; const char* world; const char* desc;
    unsigned char r, g, b;        // accent color as bytes (no raylib dependency)
};
static const SinRegion SINS[];    // SIN_COUNT == 7
```

The seven entries (Pride, Greed, Wrath, Envy, Lust, Gluttony, Sloth) are
placeholder content the designer can swap out. The accent is stored as r/g/b
bytes and turned into a `Color` only at the draw site, keeping the header
Raylib-free.

### 8.3 Codex page

Page 1 of the map (`drawCodexScreen(codexSel)`) is a browsable view of `SINS`:
one row per sin with its accent swatch, region and Bright/Dark leaning, plus a
detail panel for the selected sin showing the boss, signature foe, world and
lore. Up/Down move `codexSel`; Tab returns to the world map page.

Nothing in the engine is hard-wired to seven yet - the three combat areas are
the vertical slice - but `Sins.h` is the seam the rest of the content will hang
off.

--------------------------------------------------------------------------------

## 9. Currency, soul and Focus (V2 #1 and #2)

### 9.1 Currency ("Ash")

`int coins` is the wallet. On an enemy kill the reward scales with toughness:
`int reward = 3 + e.getMaxHP() / 10;` so stronger foes drop more; a boss kill
grants a flat 100. A brief gold "+N" popup is driven by `coinFlashTimer` and
`coinFlashAmt`. Coins persist in `savegame.txt` and are spent in the shop.

### 9.2 Soul and Focus (the only heal)

V2 removed potions; healing is only through Focus. Landing a hit grants
`soulPerHit` SOUL up to `SOUL_MAX = 99`. Holding Focus while grounded and still
channels: `focusTimer` accumulates `dt`, and at `focusTime` it spends
`FOCUS_COST = 33` SOUL and heals `focusHeal`. The channel cancels on movement,
leaving the ground, attacking, dashing, parrying, or taking a hit. A tightening
ring visualizes the channel; a soft burst plays on completion. SOUL is lost on
death.

### 9.3 The Boko pogo (V2 #3)

An airborne attack while holding Down is a downward swing (`downAttacking`, gated
by `can(2)`). `getAttackHitbox()` returns a box below the feet when
`downAttacking`. Connecting with an enemy, the boss, or a spike calls
`pogoBounce()`, which sets `velocity.y = pogoForce` (-820), clears `onGround`,
and resets `airDashUsed` so pogos can be chained. The spike pogo takes priority
over spike contact damage, so you can clear spike pits from above.

--------------------------------------------------------------------------------

## 10. Portals (V2 #11)

`Tilemap` records the top-left pixel of each `D` tile in a `doors` vector during
`loadFromFile`. Area travel is now a portal you walk into rather than a key
press: while the player overlaps a door tile (`atDoor`), `portalTimer`
accumulates `dt`; at `PORTAL_DWELL = 0.55` seconds it fires the transition
(advance area, set theme, `spawnInto`). Stepping out resets `portalTimer`.

Each door in `map->doors` is drawn as a swirling glowing gate: layered glow
rings whose alpha rises with the dwell charge, a bright core, and a ring. The HUD
shows an "Entering portal..." label with a charge bar
(`portalTimer / PORTAL_DWELL`) instead of the old "Press Up" prompt. Because the
`P` spawn is never on a portal, arriving in a new area never instantly
re-triggers one.

--------------------------------------------------------------------------------

## 11. Save and settings file formats

### 11.1 savegame.txt

One keyword per line. Written by `saveGame()`, read by `loadGame()`; unknown or
missing keys are tolerated, so older saves still load (absent fields keep their
defaults).

| Key | Meaning |
|-----|---------|
| `level xp xpnext` | legacy stat fields (leveling is unused in V2 but preserved) |
| `hp maxhp atk armor luck` | core stats, restored via `Player::loadProgress` |
| `soul` | current SOUL |
| `coins` | wallet (Ash) |
| `map` | area index 0..3 |
| `checkpoint` | active checkpoint index, or -1 |
| `geardmg geardef gearluck` | equipment bonuses (legacy loot gear) |
| `abilities <dash> <wall> <pogo>` | unlocked ability flags |
| `charms <e0..e5>` | equipped charm flags |
| `owned <o0..o5>` | owned charm flags |
| `visited <v0..v3>` | discovered areas for the map |
| `bag <count>` then `item <type> <stat> <name>` lines | inventory |

Auto-saved at checkpoints and on charm equip/purchase; loaded by "Continue" on
the main menu.

### 11.2 settings.cfg

`sfx <f>`, `music <f>`, `mute <0|1>`, `fullscreen <0|1>`, then one
`bind <action> <primary> <secondary>` line per action (Section 2.6).

--------------------------------------------------------------------------------

## 12. Game state map

`MAIN_MENU` (Continue if a save exists), `PLAYING`, `PAUSED`, `INVENTORY`,
`SETTINGS`, `CONTROLS`, `CHARMS`, `SHOP`, `DIALOGUE`, `MAP`, `GAME_OVER`.
`LEVEL_UP` remains in the enum but is unused (V2 has no leveling).

Live keys in PLAYING: movement and combat through `InputMap`; `C` charms, `M`
map, `I` bag, `T` debug area-cycle, `Esc` pause. Portals trigger by walking in.

--------------------------------------------------------------------------------

## 13. New and changed files at a glance

New headers (all Raylib-only or pure data, so colors.h-safe):
`include/InputMap.h`, `include/Abilities.h`, `include/Charms.h`,
`include/Sins.h`. New source: `src/InputMap.cpp`. New level:
`assets/levels/hub.txt`.

Heavily extended: `main.cpp` (the integration hub: render target, the new game
states and screens, charms/abilities/hub/map/portal wiring, save and settings
formats), `include/EnemyEntity.h` and `src/EnemyEntity.cpp` (posture, kinds,
shield, combos), `include/PlayerEntity.h` and `src/PlayerEntity.cpp` (InputMap
parameter, ability gates), `include/Tilemap.h` and `src/Tilemap.cpp` (doors
vector), `include/GameState.h` (new states).
