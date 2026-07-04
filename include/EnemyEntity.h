#pragma once
#include "raylib.h"
#include "Enemy.h"     // RPG stats layer (HP/ATK/XP). colors.h-free, raylib-safe.
#include <optional>

struct Tilemap;  // forward declaration — full include lives in EnemyEntity.cpp

// Simple ground-enemy brain. A finite state machine drives behaviour:
//   PATROL  — walk back and forth on a platform, turn at walls/ledges
//   CHASE   — player spotted: run toward them
//   WINDUP  — telegraph an attack (frozen, red flash) so the player can react
//   STRIKE  — active hitbox window
//   STUNNED — parried: frozen and vulnerable
//   DEAD    — defeated
//
// Named *Entity to match PlayerEntity (the real-time physics layer). The old
// RPG `Enemy` class is the stats layer and connects in here in a later phase.
enum class EnemyState {
    PATROL,
    CHASE,
    WINDUP,
    STRIKE,
    STUNNED,
    DEAD
};

// Behavioural archetype. GROUND is the original walker; the others layer on
// distinct movement/defence so the roster reads varied (Hollow-Knight-style):
//   FLYER   — hovers above the player, ignores gravity, dives to strike
//   HOPPER  — grounded but leaps toward the player to close distance
//   ARMORED — a walker with a frontal shield that blocks nail hits from the
//             front until a deflect / pogo breaks it; always combos
enum class EnemyKind {
    GROUND,
    FLYER,
    HOPPER,
    ARMORED
};

struct EnemyEntity {
    // --- Position & Physics ---
    Vector2 position = {0.0f, 0.0f};
    Vector2 velocity = {0.0f, 0.0f};
    float   width    = 44.0f;
    float   height   = 48.0f;

    float patrolSpeed = 80.0f;
    float chaseSpeed  = 175.0f;
    float gravity     = 2400.0f;

    bool onGround    = false;
    bool facingRight = false;

    // --- Health / stats (composition: the RPG Enemy drives HP/ATK/XP) ---
    std::optional<Enemy> stats;   // empty == no enemy in this slot

    // --- Senses ---
    float detectRange = 340.0f;   // distance at which it starts chasing
    float loseRange   = 470.0f;   // chase gives up past here (hysteresis)
    float attackRange = 58.0f;    // close enough to swing

    // --- Attack timing ---
    float windupTime    = 0.40f;  // telegraph length
    float strikeTime    = 0.16f;  // active hitbox length
    float atkCooldown   = 1.10f;  // recovery before the next swing
    float windupTimer   = 0.0f;
    float strikeTimer   = 0.0f;
    float cooldownTimer = 0.0f;
    bool  strikeLanded  = false;  // one hit per swing (set by main on contact)

    // --- Feedback ---
    float stunTimer     = 0.0f;
    float hitFlashTimer = 0.0f;
    float alertTimer    = 0.0f;   // "!" pop the moment it spots the player
    float deadTimer     = 0.0f;   // time since death (fades the corpse marker)

    // --- Knockback (deflect shove) ---
    // The state machine rewrites velocity.x every update, so a shove written
    // there from outside would vanish before it ever integrates. Instead the
    // shove is stored here and update() plays it back for its brief window,
    // overriding state motion so the push-back actually reads on screen.
    float knockbackVX    = 0.0f;
    float knockbackTimer = 0.0f;
    void  applyKnockback(float vx) { knockbackVX = vx; knockbackTimer = 0.12f; }

    // --- Posture (Sekiro-style deflect meter) ---
    // Deflecting the enemy's strikes builds posture fast; landing nail hits builds
    // it a little. When it fills, the enemy is STAGGERED: a long, open window where
    // the next hit is an amplified "deathblow". Posture drains after a grace period
    // without pressure, so you must keep the offensive up to break it.
    float posture          = 0.0f;
    float postureMax       = 100.0f;
    float postureRegen     = 26.0f;   // drain per second once recovery begins
    float postureGraceTime = 1.3f;    // grace after the last gain before draining
    float postureGraceTimer= 0.0f;
    float staggerTime      = 2.4f;    // how long a posture-break keeps it open
    bool  staggered        = false;   // true during the deathblow window

    // --- Archetype / variety ---
    EnemyKind kind        = EnemyKind::GROUND;
    float     hoverOffset = 70.0f;    // FLYER: preferred height above the player
    float     hopTimer    = 0.0f;     // HOPPER: leap pacing
    float     hopCooldown = 1.15f;
    bool      shielded    = false;    // ARMORED: frontal shield up (blocks nail hits)
    int       comboLeft   = 0;        // remaining queued follow-up strikes

    EnemyState state = EnemyState::PATROL;

    bool      alive()      const { return stats.has_value() && stats->checkAlive(); }
    bool      isStriking() const { return state == EnemyState::STRIKE; }

    // A raised shield blocks a nail hit coming from the side the enemy faces
    // (the front). Hits from behind, deflect-breaks and pogos get through.
    bool blocksFrontalHit(float attackerCenterX) const {
        if (!shielded) return false;
        bool fromRight = attackerCenterX > position.x + width * 0.5f;
        return fromRight == facingRight;   // attack comes from the facing side
    }

    // Stat reads routed through the RPG layer (0 / 1 fallbacks if unseeded).
    int  getHP()           const { return stats ? stats->getCurrentHealth() : 0; }
    int  getMaxHP()        const { return stats ? stats->getMaxHealth()     : 1; }
    int  getAttackDamage() const { return stats ? stats->getAttackPower()   : 0; }
    int  getXP()           const { return stats ? stats->getXPReward()      : 0; }

    Rectangle rect() const;
    Rectangle getAttackHitbox() const;

    void receiveDamage(int dmg);
    void getStunned(float dur);
    bool addPosture(float amount);   // returns true if this push broke posture
    void breakPosture();             // enter the staggered deathblow window
    void breakShield();              // ARMORED: drop the frontal guard
    void updateFlyer(float dt, const Tilemap& map, Vector2 playerCenter);  // FLYER brain
    void update(float dt, const Tilemap& map, Vector2 playerCenter);
    void collideWithMap(float dt, const Tilemap& map);
    void draw() const;
};
