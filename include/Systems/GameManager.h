#pragma once
#include "Entities/Player.h"
#include "Entities/Enemy.h"
#include "Entities/Mount.h"
#include <vector>

void runGameLoop(Player &myPlayer, std::vector<Enemy> &enemiesList, Mount &myHours);