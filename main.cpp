#include <iostream>
#include <string>
#include <cstdlib> 
#include <ctime>

#include "colors.h" 
#include "Player.h"
#include "Enemy.h"
#include "Mount.h"
#include "MenuHandler.h"
#include "staticObject.h"
#include "GameSetup.h"
#include "CombatManager.h"
#include "GameManager.h"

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