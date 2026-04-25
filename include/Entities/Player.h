#pragma once
#include "Entities/Character.h"
#include "Items/InventorySystem.h"
#include "Items/EquipmentSystem.h"
#include "Entities/Enemy.h"

class Player : public Character {
protected:
    int level;
    int experience;
    int experienceToNextLevel;
    int luckBonus;

public:
    
    // دمج نظام الحقيبة ونظام التجهيز داخل اللاعب لأنه اللاعب هو الوحيد اللي يحتاجهم في هذا المشروع، وهذا يسهل علينا إدارة الذاكرة والتفاعل بين الأنظمة المختلفة.
    InventorySystem myBag;
    EquipmentSystem myGear;

    Player(int id, string name, float x, float y, float sX, float sY, int hp, int atk, int invCapacity,  int luck, int startPotions);
    
    void Update() override;
    
    //inventory and equipment management functions
    void pickUpItem(Item* newItem);
    void equipItemFromBag(int index);
    void useItemFromBag(int index);

    void attackTarget(Enemy &target);
    void gainExperience(int xp);
    void printPlayerStats();
    int getTotalLuck();
};