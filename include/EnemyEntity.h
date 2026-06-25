#pragma once
#include "raylib.h"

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

    // --- Health ---
    int maxHP = 5, hp = 5;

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

    EnemyState state = EnemyState::PATROL;

    bool      alive()      const { return hp > 0; }
    bool      isStriking() const { return state == EnemyState::STRIKE; }
    Rectangle rect() const;
    Rectangle getAttackHitbox() const;

    void receiveDamage(int dmg);
    void getStunned(float dur);
    void update(float dt, const Tilemap& map, Vector2 playerCenter);
    void collideWithMap(float dt, const Tilemap& map);
    void draw() const;
};
