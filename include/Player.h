#pragma once
#include "Character.h"
#include "InventorySystem.h"
#include "Enemy.h"

class Player : public Character, public InventorySystem {
protected:
    int level;
    int experience;
    int experienceToNextLevel;
    int luckBonus;

public:
    Player(int id, string name, float x, float y, float sX, float sY, int hp, int atk, int invCapacity, int luck, int startPotions);
    
    void Update() override;

    void attackTarget(Enemy &target);
    void gainExperience(int xp);
    void pickUpItem(string itemName);
    bool useItem(string itemName);
    void printPlayerStats();
};