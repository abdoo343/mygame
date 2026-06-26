#pragma once
#include "DynamicObject.h"

// Base stats/logic layer (terminal-era). Phase 0: this class no longer does any
// console I/O — every method just mutates state and/or returns a value, so the
// real-time raylib layer can call it from inside the game loop and render the
// result itself.
class Character : public DynamicObject {
protected:
    int maxHealth;
    int currentHealth;
    bool isAlive;
    int attackPower;
    int armor;

public:
    Character(int id, string name, float x, float y, float sX, float sY, int hp, int atk, int arm);

    void Update() override;

    // --- Core logic (pure: mutate state + return; no console I/O) ---
    int  takeDamage(int damage);   // returns the damage actually applied (after armor)
    int  heal(int amount);         // returns the HP actually restored
    void respawn();

    // --- Read-only stat queries (so the entity layer reads numbers
    //     without touching internals) ---
    int  getAttackPower()   const;            // 0 if dead
    int  getCurrentHealth() const { return currentHealth; }
    int  getMaxHealth()     const { return maxHealth; }
    int  getArmor()         const { return armor; }
    bool checkAlive()       const { return isAlive; }
};
