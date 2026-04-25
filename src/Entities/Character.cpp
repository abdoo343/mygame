#include "Entities/Character.h"
#include "Utils/colors.h"
#include <iostream>

using namespace std;

Character::Character(int id, string name, float x, float y, float sX, float sY, int hp, int atk, int arm)
    : DynamicObject(id, name, x, y, sX, sY) {
    maxHealth = hp;
    currentHealth = hp; 
    isAlive = true;     
    attackPower = atk;
    armor = arm;
}

void Character::Update() {
    if(isAlive)
    {
        // if alive, update position based on velocity
        DynamicObject::Update();
    }
    else
    {
        // if dead, keep it still and don't update position
        velocity.x = 0;
        velocity.y = 0;
    }
}


void Character::takeDamage(int damage) {
    if (!isAlive) return;

    int finalDamage = damage - armor;
    if (finalDamage < 0) finalDamage = 0;

    currentHealth -= finalDamage;
    cout << T_YELLOW << "[character] " << T_CYAN << name << " took " << T_RED << finalDamage ;
    cout << " damage." << T_CYAN << " current health: " << T_GREEN << currentHealth ;
    cout << T_YELLOW << "/" << T_GREEN << maxHealth << T_RESET << endl;

    if (currentHealth <= 0) 
    {
        currentHealth = 0;
        isAlive = false;
        velocity.x = 0;
        velocity.y = 0;
        cout << T_YELLOW << "[character] " << T_RED << name << " has died!" << T_RESET << endl;
    }
}

int Character::getAttackPower() {
    if (isAlive) 
    {
        return attackPower;
    } 
    else 
    {
        cout << T_YELLOW << "[system] " << T_RED << name << " is dead and cannot attack." << T_RESET << endl;
        return 0;
    }
}

void Character::heal(int amount) {
    if (!isAlive) 
    {
        cout << T_YELLOW << "[system] " << T_RED << name << " is dead and cannot be healed." << T_RESET << endl;
        return;
    }

    currentHealth += amount;
    if (currentHealth > maxHealth)
        currentHealth = maxHealth;

    cout << T_YELLOW << "[character] " << T_GREEN << name << " healed. current health: " ;
    cout << currentHealth << T_YELLOW << "/" << T_GREEN << maxHealth << T_RESET << endl;
}

bool Character::checkAlive() {
    return isAlive;
}

void Character::respawn() {
    if (!isAlive) 
    {
        currentHealth = maxHealth;
        isAlive = true;
        cout << T_YELLOW << "[System] " << T_CYAN << name << " has respawned with full health!" << T_RESET << endl;
    }
}