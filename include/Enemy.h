#pragma once
#include "Character.h"

class Enemy : public Character {
protected:
    int xpReward;

public:
    Enemy(int id, string name, float x, float y, float sX, float sY, int hp, int atk, int reward);
    int getXPReward();
    void chasePlayer(float playerX, float playerY);
};