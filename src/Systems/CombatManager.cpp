#include "Systems/CombatManager.h"
#include "Utils/MenuHandler.h" 
#include "Utils/colors.h"

#include <iostream>
#include <cstdlib>
#include <string>

using namespace std;


void xpHandler(Player &myPlayer, Enemy &targetEnemy){
    cout << YELLOW << "\n[System] You defeated the " << targetEnemy.getName() << "!" << RESET << endl;
    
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
            cout << GREEN << "[Loot] The enemy dropped a Health Potion!" << RESET << endl;
            // نصنع جرعة حقيقية ونرميها بالحقيبة
             myPlayer.myBag.addItem(new Consumable(201, "Health Potion", "Restores 50 HP", 50));
        } 
        else 
        if (itemType == 1) 
        {
            cout << CYAN << "[Loot] The enemy dropped an Iron Sword!" << RESET << endl;
            // نصنع سيف حقيقي ونرميه بالحقيبة
            myPlayer.myBag.addItem(new Weapon(202, "Iron Sword", "A sharp standard sword", 15));
        } 
        else 
        {
            cout << BLUE << "[Loot] The enemy dropped Leather Armor!" << RESET << endl;
            // نصنع درع حقيقي ونرميه بالحقيبة
            myPlayer.myBag.addItem(new Armor(203, "Leather Armor", "Basic protection", 10));
        }
    } 
    else 
    {
        cout << YELLOW << "[Loot] The enemy dropped nothing..." << RESET << endl;
    }
    
    
}


void handleCombat(Player &myPlayer, Enemy &targetEnemy){

    cout << YELLOW << "\n--- You are exploring the dark forest... ---\n" << RESET;

                
    if (!targetEnemy.checkAlive()) 
    {
        cout << YELLOW << "You found the remains of a " << targetEnemy.getName() << "... but dark magic revives it!\n" << RESET;
        targetEnemy.respawn(); 
    
        cout << RED << " You are shocked! The revived " << targetEnemy.getName() << " gets a surprise attack! \n" << RESET;
        myPlayer.takeDamage(targetEnemy.getAttackPower());
                    
        if (myPlayer.checkAlive()) 
        {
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
            cout << CYAN << "Enter item number to use (0 to cancel): " << RESET;
            int itemIndex;
            cin >> itemIndex;
        
            if (itemIndex > 0) 
            {
                           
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