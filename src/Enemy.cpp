#include "Enemy.h"
#include "colors.h"
#include <iostream>

using namespace std;

Enemy::Enemy(int id, string name, float x, float y, float sX, float sY, int hp, int atk, int xp)
    : Character(id, name, x, y, sX, sY, hp, atk, 0) { // Call Character constructor with 0 luck and 0 potions for enemies{
    xpReward = xp;
}

int Enemy::getXPReward() const {
    return xpReward;
}

void Enemy::Update() {
    if (isAlive)   // QUICK WIN: condition was inverted (ran AI only when dead)
    {
        Character::Update();

        // future AI logic here
    }
}