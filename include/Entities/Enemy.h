#pragma once
#include "Entities/Character.h"

class Enemy : public Character {
protected:
    int xpReward;

public:                                                                           //we deleted armor from the constructor parameters because we will not use it for enemies in this version, but we can easily add it back in the future if we want to implement armored enemies.           
    Enemy(int id, string name, float x, float y, float sX, float sY, int hp, int atk, int xp);

    // دالة التحديث للذكاء الاصطناعي مستقبلا
    void Update() override;

    int getXPReward();
};