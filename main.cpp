#include <iostream>
#include <string>
#include <cstdlib> 
#include <ctime>

#include "Utils/colors.h" 
#include "Entities/Player.h"
#include "Entities/Enemy.h"
#include "Entities/Mount.h"
#include "Utils/MenuHandler.h"
#include "Core/staticObject.h"
#include "Systems/GameSetup.h"
#include "Systems/CombatManager.h"
#include "Systems/GameManager.h"

using namespace std;

int main() {
    srand(time(0));

    Player myPlayer = createPlayer();
    vector<Enemy> enemiesList = createEnemies();
    Mount myHours = createMount();

    bool isPlaying = true;
    int choice;

    // حلقة اللعبة (Game Loop)
    runGameLoop(myPlayer, enemiesList, myHours);
    return 0;
}