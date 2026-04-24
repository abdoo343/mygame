#include "Player.h"
#include "colors.h"
#include <iostream>
#include <cstdlib> // من أجل rand()


using namespace std;

Player::Player(int id, string name, float x, float y, float sX, float sY, int hp, int atk, int invCapacity, int luck, int startPotions)
    : Character(id, name, x, y, sX, sY, hp, atk, 5), InventorySystem(invCapacity) {
    level = 1;     
    experience = 0; 
    experienceToNextLevel = 100;
    luckBonus = luck;

    for(int i = 0; i < startPotions; i++) {
        addItem("Health Potion");
    }
}


void Player::Update() {
    if (isAlive) {
        // نستدعي تحديث الأب حتى البطل يتحرك حسب سرعته الجديدة
        Character::Update();
    }
}


void Player::attackTarget(Enemy &target) {
    if (!isAlive) {
        cout <<  "[Player] " << name << " is dead and cannot attack." <<  endl;
        return;
    }

    if (!target.checkAlive()) {
        cout << "[System] " << "The enemy is already dead! You can't attack it anymore." << endl;
        return; 
    }

    int critRoll = rand() % 100; 
    int currentDamage = attackPower;

    if (critRoll < (10 + luckBonus)) {
        currentDamage *= 2; 
        cout <<RED<< "!!! CRITICAL HIT !!! "<<RESET ;
    }

    cout <<  "[Player] " << name << " attacks " << target.getName() 
         << " for " <<  currentDamage << " damage!" << endl;
    
    target.takeDamage(currentDamage);

    if (!target.checkAlive()) {
        cout << "[System] " << "You defeated the enemy!" << endl;
        gainExperience(target.getXPReward());

        int dropRoll = rand() % 100; 
        int dropChance = 20 + target.getAttackPower() + luckBonus; 

        if (dropRoll < dropChance) {
            int itemType = rand() % 3; 
            if (itemType == 0) {
                cout << "[Loot] The enemy dropped a Health Potion!" << endl;
                addItem("Health Potion");
            } 
            else if (itemType == 1) {
                cout << "[Loot] The enemy dropped a Strength Potion!" << endl;
                addItem("Strength Potion");
            } 
            else {
                cout << "[Loot] The enemy dropped a Smoke Bomb!"    << endl;
                addItem("Smoke Bomb");
            }
        } else {
            cout << "[Loot] The enemy dropped nothing but dust..." << endl;
        }
    }
}

void Player::gainExperience(int xp) {
    if (!isAlive) return;

    experience += xp;
    cout << "[player] " << name << " gained " << xp << " XP. Total XP: " << experience << endl;

    if (experience >= experienceToNextLevel) {
        level++;
        experience -= experienceToNextLevel;
        experienceToNextLevel = experienceToNextLevel * 1.5;

        // للتبسيط دمجنا اللفل أب هنا
        cout << "\n*** LEVEL UP! ***" << endl;
        cout << name << " is now Level " <<  level <<  "!" <<  endl;

        int upgradeChoice;
        cout << "Choose your Attribute Bonus:" << endl;
        cout << "[1] Vitality (+25 Max HP)" << endl;
        cout << "[2] Strength (+10 Attack Power)" << endl;
        cout << "Your choice: ";
        cin >> upgradeChoice;

        if (upgradeChoice == 1) {
            maxHealth += 25;
            currentHealth = maxHealth; 
            cout <<  "Max Health increased to " << maxHealth << "!" <<  endl;
        } else {
            attackPower += 10;
            currentHealth = maxHealth; 
            cout << "Attack Power increased to " << attackPower << "!" << endl;
        }

        cout << "Next level requires: " <<  experienceToNextLevel << " XP" << endl;
        cout <<  "Stats increased ->" << " Max HP: " <<  maxHealth 
             << " | Attack: " <<  attackPower << "\n" << endl;
    }
}

void Player::pickUpItem(string itemName) {
    if (!isAlive) {
        cout <<"[system] " << "dead players cannot pick up items." << endl;
        return;
    }
    addItem(itemName);
}

bool Player::useItem(string itemName) {
    if (!isAlive) return false;

    if (consumeItem(itemName)) {
        if (itemName == "Health Potion") {
            currentHealth += 50; 
            if (currentHealth > maxHealth) currentHealth = maxHealth; 
            cout << "\n[Item] " << name <<  " drank a Health Potion! Restored 50 HP." << endl;
            cout <<"Current Health: " <<  currentHealth << "/" << maxHealth <<  endl;
        } 
        else if (itemName == "Strength Potion") {
            attackPower += 10; 
            cout << "\n[Item] " << name <<  " drank a Strength Potion! +10 Attack Power." << endl;
        } 
        else if (itemName == "Smoke Bomb") {
            cout << "\n[Item] POOF! A Smoke Bomb was used. You are hidden from enemies!" <<  endl;
        }
        return true;
    } else {
        cout << "\n[Inventory] You don't have a " << itemName << " left!" << endl;
        return false;
    }
}

void Player::printPlayerStats() {
    cout <<  "\n=== Player Stats ===" << endl;
    cout << "Name" << ": "<< name 
         << " |" <<  " Level"  << ": " << level 
         <<  " |" <<  " XP" << ": "  << experience << "/" << experienceToNextLevel << endl;

    cout << "Health" << ": " << currentHealth << "/" << maxHealth 
         << " |" << " Attack Power" << ": " << attackPower << endl;
    showInventory(); 
}