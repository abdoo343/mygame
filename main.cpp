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

using namespace std;

int main() {
    srand(time(0));

    Player myPlayer = createPlayer();
    vector<Enemy> enemiesList = createEnemies();
    Mount myHours = createMount();

    int choice;
    bool isPlaying = true;

    // حلقة اللعبة (Game Loop)
    while (isPlaying) {
        showMainMenu();
        cin >> choice;

        switch (choice) {
            case 1:
                // ننطي سرعة للبطل ونحركه
                myPlayer.Update(); // بدل myPlayer.move()
                cout << GREEN << "[System] You moved to a new location!" << RESET << endl;
                break;
            
            //=======================================================================
             case 2: {
            
               
                int randomIndex = rand() % enemiesList.size(); // يختار رقم عشوائي حسب عدد الأعداء
                Enemy &targetEnemy = enemiesList[randomIndex];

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
                    showCombatMenu();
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
                            cout << GREEN << myPlayer.getName() << " deflected the attack back to " << targetEnemy.getName() << "!" << RESET << endl;
                            targetEnemy.takeDamage(targetEnemy.getAttackPower()+20); 

                            if (!targetEnemy.checkAlive()) 
                            {
                                cout << GREEN << "You defeated the " << targetEnemy.getName() << " with a parry counterattack!" << RESET << endl;
                                myPlayer.gainExperience(targetEnemy.getXPReward());
                                inCombat = false; 
                            }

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
                myHours.Update();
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
            cout << BLUE << myPlayer.getName() << " has fallen in battle...\n" << RESET;
            isPlaying = false;
        }
    }
    return 0;
}