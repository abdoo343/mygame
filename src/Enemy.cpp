#include "Enemy.h"
#include "colors.h"
#include <iostream>

using namespace std;

Enemy::Enemy(int id, string name, float x, float y, float sX, float sY, int hp, int atk, int reward)
    : Character(id, name, x, y, sX, sY, hp, atk, 0) {
    xpReward = reward;
}

int Enemy::getXPReward() {
    return xpReward;
}

void Enemy::chasePlayer(float playerX, float playerY) {
    if (!isAlive) return;
    cout << YELLOW << " Enemy " << RESET << name << " is chasing the target at X: " 
         << playerX << ", Y: " << playerY << "!" << endl;
}