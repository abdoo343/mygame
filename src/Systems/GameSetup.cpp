#include "Systems/GameSetup.h"
#include "Utils/colors.h"
#include "Utils/MenuHandler.h"
#include <iostream>
#include <string>

using namespace std;

Player createPlayer(float posX, float posY) {
    cout << T_YELLOW << "\n=========================================\n" << T_RESET;
    cout << T_CYAN << "       Welcome to YOUR Game Engine!      \n" << T_RESET;
    cout << T_YELLOW << "=========================================\n" << T_RESET;
    string playerName;
    cout << T_CYAN << "Enter your Hero's name : " << T_RESET;
    cin >> playerName;

    float PositionX = posX;
    float PositionY = posY;
    int initialHP = 100;
    int initialAtk = 25;
    int initialLuck = 0;
    int initialPotions = 2;
    int giftChoice;

    showStarterGifts();
    cin >> giftChoice;

    switch(giftChoice) 
    {
        case 1: initialHP += 20;              break;
        case 2: initialAtk += 5;              break;
        case 3: initialLuck = 15;             break;
        case 4: initialPotions = 4;           break;
        default: cout << "No gift chosen.\n"; break;
    }

    return Player (1, playerName, PositionX, PositionY, 5, 5, initialHP, initialAtk, 5, initialLuck, initialPotions);
}

vector<Enemy> createEnemies() {
     vector<Enemy> enemies;
    
    enemies.push_back(Enemy(101, "Slime", 10, 10, 0, 0, 30, 5, 10));
    enemies.push_back(Enemy(102, "Goblin Scout", 20, 20, 0, 0, 50, 10, 15));
    enemies.push_back(Enemy(103, "Wild Wolf", 30, 30, 0, 0, 40, 15, 20));
    enemies.push_back(Enemy(104, "Bandit Thug", 40, 40, 0, 0, 80, 15, 25));
    enemies.push_back(Enemy(105, "Orc Warrior", 50, 50, 0, 0, 120, 20, 35));
    enemies.push_back(Enemy(106, "Dark Mage", 60, 60, 0, 0, 60, 30, 40));
    enemies.push_back(Enemy(107, "Assassin", 70, 70, 0, 0, 70, 40, 50));
    enemies.push_back(Enemy(108, "Armored Troll", 80, 80, 0, 0, 150, 25, 60));
    enemies.push_back(Enemy(109, "Fire Demon", 90, 90, 0, 0, 130, 35, 75));
    enemies.push_back(Enemy(110, "Dragon Hatchling", 100, 100, 0, 0, 200, 50, 100));
    
    return enemies;
}

Mount createMount() {
    return Mount(3, "Shadow", 0, 0, 20, 20, 100, 10);
}

   
   