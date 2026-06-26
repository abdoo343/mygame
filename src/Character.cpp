#include "Character.h"

Character::Character(int id, string name, float x, float y, float sX, float sY, int hp, int atk, int arm)
    : DynamicObject(id, name, x, y, sX, sY) {
    maxHealth     = hp;
    currentHealth = hp;
    isAlive       = true;
    attackPower   = atk;
    armor         = arm;
}

void Character::Update() {
    if (isAlive) {
        // alive: move according to current velocity
        DynamicObject::Update();
    } else {
        // dead: freeze in place
        velocity.x = 0;
        velocity.y = 0;
    }
}

// Apply damage after armor mitigation and flag death. Returns the damage that
// actually landed so the caller can drive hit feedback (numbers, flashes, SFX).
int Character::takeDamage(int damage) {
    if (!isAlive) return 0;

    int finalDamage = damage - armor;
    if (finalDamage < 0) finalDamage = 0;

    currentHealth -= finalDamage;
    if (currentHealth <= 0) {
        currentHealth = 0;
        isAlive       = false;
        velocity.x    = 0;
        velocity.y    = 0;
    }
    return finalDamage;
}

int Character::getAttackPower() const {
    return isAlive ? attackPower : 0;
}

// Restore HP up to the cap. Returns the amount actually restored.
int Character::heal(int amount) {
    if (!isAlive) return 0;

    int before = currentHealth;
    currentHealth += amount;
    if (currentHealth > maxHealth) currentHealth = maxHealth;
    return currentHealth - before;
}

void Character::respawn() {
    if (!isAlive) {
        currentHealth = maxHealth;
        isAlive       = true;
    }
}
