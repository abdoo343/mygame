#pragma once
#include "Entities/Player.h"
#include "Entities/Enemy.h"
#include "Entities/Mount.h"
#include <vector>


Player createPlayer(float posX, float posY);

// دالة لتهيئة الأعداء وإرجاعهم كمصفوفة ذكية (Vector)
std::vector<Enemy> createEnemies();

Mount createMount();