#include "Systems/GameManager.h"
#include "Systems/CombatManager.h"
#include "Utils/MenuHandler.h"
#include "Utils/colors.h"

#include <iostream>
#include <cstdlib>

using namespace std;

void runGameLoop(Player &myPlayer, vector<Enemy> &enemiesList, Mount &myHours) {
    bool isPlaying = true;
    int choice;

    while (isPlaying) 
    {
        showMainMenu();
        cin >> choice;

        switch (choice) 
        {
            case 1:
                myPlayer.Update(); 
                cout << T_GREEN << "[System] You moved to a new location!" << T_RESET << endl;
                break;
            
            case 2: 
            {
                int randomIndex = rand() % enemiesList.size(); 
                Enemy &targetEnemy = enemiesList[randomIndex];
                handleCombat(myPlayer, targetEnemy);
                break; 
            }

            case 3: 
            {
               myPlayer.myBag.showInventory(); 
               cout << T_CYAN << "Enter item number (0 to cancel): " << T_RESET;
               int itemIndex;
               cin >> itemIndex;

               if (itemIndex > 0) 
               {
                   int actualIndex = itemIndex - 1; 
                   cout << T_YELLOW << "[1] Equip Item\n[2] Consume Item\n" << T_RESET << "Choice: ";
                   int action;
                   cin >> action;

                   if (action == 1) 
                   {
                       myPlayer.equipItemFromBag(actualIndex); 
                   } 
                   else 
                   if (action == 2) 
                   {
                       myPlayer.useItemFromBag(actualIndex);   
                   }
               }
               break;
            }

            case 4:
                myPlayer.printPlayerStats();
                break;

            case 5:
                myHours.Update();
                break;

            case 6:
                cout << T_CYAN << "Exiting game...\n" << T_BLUE << " Goodbye!\n" << T_RESET;
                isPlaying = false;
                break;

            default:
                cout << T_RED << "Invalid choice! Please try again.\n" << T_RESET;
        }

        if (!myPlayer.checkAlive()) 
        {
            cout << T_RED << "\n*** GAME OVER ***\n" << T_RESET;
            cout << T_BLUE << myPlayer.getName() << " has fallen in battle...\n" << T_RESET;
            isPlaying = false;
        }
    }
}