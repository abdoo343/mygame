#pragma once
#include "Entities/Player.h"
#include "Entities/Enemy.h"
#include "Entities/Mount.h"
#include <vector>


Player createPlayer();

// دالة لتهيئة الأعداء وإرجاعهم كمصفوفة ذكية (Vector)
std::vector<Enemy> createEnemies();

Mount createMount();