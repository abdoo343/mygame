#pragma once
#include "Entities/Character.h"
#include "Items/InventorySystem.h"
#include "Items/EquipmentSystem.h"
#include "Entities/Enemy.h"
#include "raylib.h"

class Player : public Character {
protected:
    int level;
    int experience;
    int experienceToNextLevel;
    int luckBonus;

    Texture2D sprite;
    Rectangle frameRec;

    float scale = 5.0f;       
    int currentFrame = 0;     
    int currentRow = 0;       
    float frameTimer = 0.0f;

public:
    
    // دمج نظام الحقيبة ونظام التجهيز داخل اللاعب لأنه اللاعب هو الوحيد اللي يحتاجهم في هذا المشروع، وهذا يسهل علينا إدارة الذاكرة والتفاعل بين الأنظمة المختلفة.
    InventorySystem myBag;
    EquipmentSystem myGear;

    Player(int id, string name, float x, float y, float sX, float sY, int hp, int atk, int invCapacity,  int luck, int startPotions);
    
    void Update() override;
    void Draw() override;
    void loadGraphics(const char* fileName);
    
    //inventory and equipment management functions
    void pickUpItem(Item* newItem);
    void equipItemFromBag(int index);
    void useItemFromBag(int index);

    void attackTarget(Enemy &target);
    void gainExperience(int xp);
    void printPlayerStats();
    int getTotalLuck();
};