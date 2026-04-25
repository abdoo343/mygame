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
                cout << GREEN << "[System] You moved to a new location!" << RESET << endl;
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
               cout << CYAN << "Enter item number (0 to cancel): " << RESET;
               int itemIndex;
               cin >> itemIndex;

               if (itemIndex > 0) 
               {
                   int actualIndex = itemIndex - 1; 
                   cout << YELLOW << "[1] Equip Item\n[2] Consume Item\n" << RESET << "Choice: ";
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
                cout << CYAN << "Exiting game...\n" << BLUE << " Goodbye!\n" << RESET;
                isPlaying = false;
                break;

            default:
                cout << RED << "Invalid choice! Please try again.\n" << RESET;
        }

        if (!myPlayer.checkAlive()) 
        {
            cout << RED << "\n*** GAME OVER ***\n" << RESET;
            cout << BLUE << myPlayer.getName() << " has fallen in battle...\n" << RESET;
            isPlaying = false;
        }
    }
}