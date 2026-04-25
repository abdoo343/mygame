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
    cout << YELLOW << "[character] " << CYAN << name << " took " << RED << finalDamage ;
    cout << " damage." << CYAN << " current health: " << GREEN << currentHealth ;
    cout << YELLOW << "/" << GREEN << maxHealth << RESET << endl;

    if (currentHealth <= 0) 
    {
        currentHealth = 0;
        isAlive = false;
        velocity.x = 0;
        velocity.y = 0;
        cout << YELLOW << "[character] " << RED << name << " has died!" << RESET << endl;
    }
}

int Character::getAttackPower() {
    if (isAlive) 
    {
        return attackPower;
    } 
    else 
    {
        cout << YELLOW << "[system] " << RED << name << " is dead and cannot attack." << RESET << endl;
        return 0;
    }
}

void Character::heal(int amount) {
    if (!isAlive) 
    {
        cout << YELLOW << "[system] " << RED << name << " is dead and cannot be healed." << RESET << endl;
        return;
    }

    currentHealth += amount;
    if (currentHealth > maxHealth)
        currentHealth = maxHealth;

    cout << YELLOW << "[character] " << GREEN << name << " healed. current health: " ;
    cout << currentHealth << YELLOW << "/" << GREEN << maxHealth << RESET << endl;
}

bool Character::checkAlive() {
    return isAlive;
}

void Character::respawn() {
    if (!isAlive) 
    {
        currentHealth = maxHealth;
        isAlive = true;
        cout << YELLOW << "[System] " << CYAN << name << " has respawned with full health!" << RESET << endl;
    }
}