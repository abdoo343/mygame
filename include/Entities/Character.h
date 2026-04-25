#pragma once
#include "Core/DynamicObject.h"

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

    void takeDamage(int damage);
    int getAttackPower();
    void heal(int amount);
    bool checkAlive();
    void respawn();
};