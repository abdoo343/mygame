#include "Systems/CombatManager.h"
#include "Utils/MenuHandler.h" 
#include "Utils/colors.h"

#include <iostream>
#include <cstdlib>
#include <string>

using namespace std;


void xpHandler(Player &myPlayer, Enemy &targetEnemy){
    cout << T_YELLOW << "\n[System] You defeated the " << targetEnemy.getName() << "!" << T_RESET << endl;
    
    myPlayer.gainExperience(targetEnemy.getXPReward());


    lootHandler(myPlayer, targetEnemy);
}

void lootHandler(Player &myPlayer, Enemy &targetEnemy){
    int dropRoll = rand() % 100; 
    int totalLuck = myPlayer.getTotalLuck();
    int dropChance = 30 + totalLuck; 

    if (dropRoll < dropChance) 
    {
        int itemType = rand() % 3; 
        
        if (itemType == 0) 
        {
            cout << T_GREEN << "[Loot] The enemy dropped a Health Potion!" << T_RESET << endl;
            // نصنع جرعة حقيقية ونرميها بالحقيبة
             myPlayer.myBag.addItem(new Consumable(201, "Health Potion", "Restores 50 HP", 50));
        } 
        else 
        if (itemType == 1) 
        {
            cout << T_CYAN << "[Loot] The enemy dropped an Iron Sword!" << T_RESET << endl;
            // نصنع سيف حقيقي ونرميه بالحقيبة
            myPlayer.myBag.addItem(new Weapon(202, "Iron Sword", "A sharp standard sword", 15));
        } 
        else 
        {
            cout << T_BLUE << "[Loot] The enemy dropped Leather Armor!" << T_RESET << endl;
            // نصنع درع حقيقي ونرميه بالحقيبة
            myPlayer.myBag.addItem(new Armor(203, "Leather Armor", "Basic protection", 10));
        }
    } 
    else 
    {
        cout << T_YELLOW << "[Loot] The enemy dropped nothing..." << T_RESET << endl;
    }
    
    
}


void handleCombat(Player &myPlayer, Enemy &targetEnemy){

    cout << T_YELLOW << "\n--- You are exploring the dark forest... ---\n" << T_RESET;

                
    if (!targetEnemy.checkAlive()) 
    {
        cout << T_YELLOW << "You found the remains of a " << targetEnemy.getName() << "... but dark magic revives it!\n" << T_RESET;
        targetEnemy.respawn(); 
    
        cout << T_RED << " You are shocked! The revived " << targetEnemy.getName() << " gets a surprise attack! \n" << T_RESET;
        myPlayer.takeDamage(targetEnemy.getAttackPower());
                    
        if (myPlayer.checkAlive()) 
        {
            cout << T_GREEN << "You survived the surprise attack!" << T_RESET << endl;
        }
    } 
    else 
    {
                   
        cout << T_RED << "A " << targetEnemy.getName() << " appeared!\n" << T_RESET;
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

            if (!targetEnemy.checkAlive()) 
            {
                xpHandler(myPlayer, targetEnemy); 
                break;
            }
        }
        else 
        if (combatChoice == 2) 
        {
            myPlayer.myBag.showInventory(); 
            cout << T_CYAN << "Enter item number to use (0 to cancel): " << T_RESET;
            int itemIndex;
            cin >> itemIndex;
        
            if (itemIndex > 0) 
            {
                           
                myPlayer.useItemFromBag(itemIndex - 1); 
            }
        }
        else 
        {
            cout << T_RED << "Invalid choice! You hesitated and lost your turn." << T_RESET << endl;
        }

                   
        if (inCombat && targetEnemy.checkAlive() && myPlayer.checkAlive()) 
        {
            cout << T_RED << "\n[Enemy Turn] " << T_CYAN << targetEnemy.getName() << " strikes back!" << T_RESET << endl;
                
            int parryRoll = rand() % 100;

            if (parryRoll < 10 ) 
            { 
                cout << T_YELLOW << "!!! PARRY !!! " << T_RESET;
                cout << T_GREEN << myPlayer.getName() << " deflected the attack back to " << targetEnemy.getName() << "!" << T_RESET << endl;
                targetEnemy.takeDamage(targetEnemy.getAttackPower()+20); 

                if (!targetEnemy.checkAlive()) 
                {
                    xpHandler(myPlayer, targetEnemy); 
                    break;
                }

            } 
            else 
            {
                myPlayer.takeDamage(targetEnemy.getAttackPower());
            }
        }
    }
}