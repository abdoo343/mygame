#pragma once
#include "Player.h"
#include "Enemy.h"
#include "Mount.h"
#include <vector>


Player createPlayer();

// دالة لتهيئة الأعداء وإرجاعهم كمصفوفة ذكية (Vector)
std::vector<Enemy> createEnemies();

Mount createMount();