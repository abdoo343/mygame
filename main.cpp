#include <iostream>
#include <string>
#include <cstdlib> 
#include <ctime>

#include "colors.h" 
#include "Player.h"
#include "Enemy.h"
#include "Mount.h"
#include "staticObject.h"

using namespace std;

int main() {
    srand(time(0));

    cout << YELLOW << "\n=========================================\n" << RESET;
    cout << CYAN << "       Welcome to YOUR Game Engine!      \n" << RESET;
    cout << YELLOW << "=========================================\n" << RESET;

    string playerName;
    cout << CYAN << "Enter your Hero's name : " << RESET;
    cin >> playerName;

    int initialHP = 100;
    int initialAtk = 25;
    int initialLuck = 0;
    int initialPotions = 2;
    int giftChoice;

    cout << YELLOW << "\n--- Choose your Starter Gift ---" << RESET << endl;
    cout << "[1] Life Ring         (+20 Max HP)          \n";
    cout << "[2] Sharpening Stone  (+5 Attack Power)     \n";
    cout << "[3] Luck Stone        (+15% Drop Rate)      \n"; 
    cout << "[4] Healer's Bag      (Start with 4 Potions)\n";
    cout << CYAN << "Your Choice: " << RESET;
    cin >> giftChoice;

    switch(giftChoice) 
    {
        case 1: initialHP += 20;              break;
        case 2: initialAtk += 5;              break;
        case 3: initialLuck = 15;             break;
        case 4: initialPotions = 4;           break;
        default: cout << "No gift chosen.\n"; break;
    }
   
    Player myPlayer(1, playerName, 0, 0, 0, 0, initialHP, initialAtk, 5, initialLuck, initialPotions);
    
    // مصفوفة تحتوي على 10 أعداء، مرقمين تلقائياً من 0 إلى 9
    Enemy enemiesArray[10] = {
        Enemy(101, "Slime", 10, 10, 0, 0, 30, 5, 10), 
        Enemy(102, "Goblin Scout", 20, 20, 0, 0, 50, 10, 15),
        Enemy(103, "Wild Wolf", 30, 30, 0, 0, 40, 15, 20),
        Enemy(104, "Bandit Thug", 40, 40, 0, 0, 80, 15, 25),
        Enemy(105, "Orc Warrior", 50, 50, 0, 0, 120, 20, 35),
        Enemy(106, "Dark Mage", 60, 60, 0, 0, 60, 30, 40),
        Enemy(107, "Assassin", 70, 70, 0, 0, 70, 40, 50),
        Enemy(108, "Armored Troll", 80, 80, 0, 0, 150, 25, 60),
        Enemy(109, "Fire Demon", 90, 90, 0, 0, 130, 35, 75),
        Enemy(110, "Dragon Hatchling", 100, 100, 0, 0, 200, 50, 100)
    };

    //BOSS ENEMY
    Enemy Dragon(110, "Dragon Hatchling", 100, 100, 0, 0, 200, 50, 100);

    // سعة الخزان 100، وتصرف 10 لترات بكل دوسة بنزين
    Mount myHorse(3, "Shadow", 0, 0, 20, 20, 100, 10);

    int choice;
    bool isPlaying = true;

    // حلقة اللعبة (Game Loop)
    while (isPlaying) {
        cout << YELLOW << "\n================ MENU ================\n";
        cout << "[1] Move Player       \n";
        cout << "[2] Attack Enemy      \n";
        cout << "[3] Use Item          \n";
        cout << "[4] Show Player Stats \n";
        cout << "[5] Drive Vehicle     \n";
        cout << RED  << "[6] Exit Game   \n";
        cout << YELLOW << "--------------------------------------\n" << RESET;
        cout << CYAN << "Enter your choice: " << RESET;
        cin >> choice;

        switch (choice) {
            case 1:
                // ننطي سرعة للبطل ونحركه
                myPlayer.Update(); // بدل myPlayer.move()
                cout << GREEN << "[System] You moved to a new location!" << RESET << endl;
                break;
            
            //=======================================================================
             case 2: {
            
               
                int randomIndex = rand() % 10; 

                Enemy &targetEnemy = enemiesArray[randomIndex];

                cout << YELLOW << "\n--- You are exploring the dark forest... ---\n" << RESET;

                
                if (!targetEnemy.checkAlive()) 
                {
                    cout << YELLOW << "You found the remains of a " << targetEnemy.getName() << "... but dark magic revives it!\n" << RESET;
                    targetEnemy.respawn(); 
    
                    cout << RED << " You are shocked! The revived " << targetEnemy.getName() << " gets a surprise attack! \n" << RESET;
                    myPlayer.takeDamage(targetEnemy.getAttackPower());
                    
                    if (myPlayer.checkAlive()) {
                        cout << GREEN << "You survived the surprise attack!" << RESET << endl;
                    }
                } 
                else 
                {
                   
                    cout << RED << "A " << targetEnemy.getName() << " appeared!\n" << RESET;
                }

               
                bool inCombat = true;
                while (inCombat && myPlayer.checkAlive() && targetEnemy.checkAlive())
                {
                    cout << "\n" << CYAN << "=== COMBAT MENU ===" << RESET << endl;
                    cout << "[1] Attack"   << endl;
                    cout << "[2] Use Item" << endl;
                    cout << "Your move: ";

                    int combatChoice;
                    cin >> combatChoice;

                    if (combatChoice == 1) 
                    {
                        myPlayer.attackTarget(targetEnemy);
                    }
                    else if (combatChoice == 2) 
                    {
                        myPlayer.myBag.showInventory(); 
                        cout << CYAN << "Enter item number to use (0 to cancel): " << RESET;
                        int itemIndex;
                        cin >> itemIndex;
        
                        if (itemIndex > 0) {
                           
                           myPlayer.useItemFromBag(itemIndex - 1); 
                        }
                    }
                    else 
                    {
                        cout << RED << "Invalid choice! You hesitated and lost your turn." << RESET << endl;
                    }

                   
                    if (inCombat && targetEnemy.checkAlive() && myPlayer.checkAlive()) 
                    {
                        cout << RED << "\n[Enemy Turn] " << CYAN << targetEnemy.getName() << " strikes back!" << RESET << endl;
                
                        int parryRoll = rand() % 100;

                        if (parryRoll < 10 ) 
                        { 
                            cout << YELLOW << "!!! PARRY !!! " << RESET;
                            cout << GREEN << playerName << " deflected the attack back to " << targetEnemy.getName() << "!" << RESET << endl;
                            targetEnemy.takeDamage(targetEnemy.getAttackPower()+20); 
                        } 
                        else 
                        {
                            myPlayer.takeDamage(targetEnemy.getAttackPower());
                        }
                    }
                }
                
                break; 
            }

            
            //=======================================================================

            case 3: {
               myPlayer.myBag.showInventory(); 
               cout << CYAN << "Enter item number (0 to cancel): " << RESET;
               int itemIndex;
               cin >> itemIndex;

               if (itemIndex > 0) {
                   int actualIndex = itemIndex - 1; 

                   cout << YELLOW << "[1] Equip Item\n[2] Consume Item\n" << RESET << "Choice: ";
                   int action;
                   cin >> action;

                   if (action == 1) 
                   {
                   myPlayer.equipItemFromBag(actualIndex); // يلبس السيف أو الدرع
                   } 
                   else 
                   if (action == 2) 
                   {
                       myPlayer.useItemFromBag(actualIndex);   // يشرب الجرعة
                   }
        }
        break;
            }

            case 4:
                // طباعة كل تفاصيل البطل
                myPlayer.printPlayerStats();
                break;

            case 5:
               // استدعاء دالة القيادة مالت المركبة
                myHorse.Update();
                break;

            case 6:
                // نكسر اللوب وتخلص اللعبة
                cout << CYAN << "Exiting game...\n" << BLUE << " Goodbye!\n" << RESET;
                isPlaying = false;
                break;

            default:
                cout << RED << "Invalid choice! Please try again.\n" << RESET;
        }

        // نشوف حالة البطل بعد كل عملية، إذا مات تنتهي اللعبة
        if (!myPlayer.checkAlive()) {
            cout << RED << "\n*** GAME OVER ***\n" << RESET;
            cout << BLUE << playerName << " has fallen in battle...\n" << RESET;
            isPlaying = false;
        }
    }
    return 0;
}