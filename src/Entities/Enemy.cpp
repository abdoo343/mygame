#include "Entities/Enemy.h"
#include "Utils/colors.h"
#include <iostream>

using namespace std;

Enemy::Enemy(int id, string name, float x, float y, float sX, float sY, int hp, int atk, int xp)
    : Character(id, name, x, y, sX, sY, hp, atk, 0) { // Call Character constructor with 0 luck and 0 potions for enemies{
    xpReward = xp;
}

int Enemy::getXPReward() {
    return xpReward;
}

void Enemy::Update() {
    if (!isAlive)
    {
        Character::Update();

        //futare AI logic here
    }
   
}