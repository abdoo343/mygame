#pragma once
#include "Entities/Player.h"
#include "Entities/Enemy.h"


void handleCombat(Player &myPlayer, Enemy &targetEnemy);
void xpHandler(Player &myPlayer, Enemy &targetEnemy);
void lootHandler(Player &myPlayer, Enemy &targetEnemy);