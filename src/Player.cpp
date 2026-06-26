#include "Player.h"
#include <iostream>   // printPlayerStats only (presentation helper)
#include <cstdlib>    // rand()

using namespace std;

Player::Player(int id, string name, float x, float y, float sX, float sY, int hp, int atk, int invCapacity, int luck, int startPotions)
    : Character(id, name, x, y, sX, sY, hp, atk, 5), myBag(invCapacity) {
    level                 = 1;
    experience            = 0;
    experienceToNextLevel = 100;
    luckBonus             = luck;
    pendingLevelUps       = 0;

    // جرع حقيقية ككائنات بالذاكرة
    for (int i = 0; i < startPotions; i++) {
        myBag.addItem(new Consumable(100, "Health Potion", "Restores 50 HP", 50));
    }
}

void Player::Update() {
    if (isAlive) {
        Character::Update();
    }
}

// Overwrite the whole progression block from a saved snapshot. Inventory and
// equipment are restored separately by the caller (they own heap items).
void Player::loadProgress(int lvl, int xp, int xpNext, int curHP, int maxHP,
                          int atk, int arm, int luck) {
    level                 = lvl;
    experience            = xp;
    experienceToNextLevel = xpNext;
    luckBonus             = luck;
    pendingLevelUps       = 0;
    maxHealth             = maxHP;
    currentHealth         = curHP;
    attackPower           = atk;
    armor                 = arm;
    isAlive               = (currentHealth > 0);
}

// Drink a consumable from the bag. Returns true if something was consumed.
bool Player::useItemFromBag(int index) {
    if (!isAlive) return false;

    Item* item = myBag.getItem(index);
    if (item == nullptr) return false;

    if (item->getType() == ITEM_CONSUMABLE) {
        Consumable* potion = (Consumable*)item;
        currentHealth += potion->getHealAmount();
        if (currentHealth > maxHealth) currentHealth = maxHealth;
        myBag.removeItem(index);   // remove from bag first
        delete potion;             // then free it (we drank it)
        return true;
    }
    return false;                  // not consumable — equip it instead
}

void Player::pickUpItem(Item* newItem) {
    if (!isAlive) return;
    myBag.addItem(newItem);
}

// Equip an item from the bag into its matching slot, swapping any old item back
// into the bag. Returns true on success, false if the slot/type was invalid.
bool Player::equipItemFromBag(int index) {
    Item* itemToEquip = myBag.getItem(index);
    if (itemToEquip == nullptr) return false;

    Item* oldItem = nullptr;
    switch (itemToEquip->getType()) {
        case ITEM_WEAPON:   oldItem = myGear.equipWeapon((Weapon*)itemToEquip);     break;
        case ITEM_ARMOR:    oldItem = myGear.equipArmor((Armor*)itemToEquip);       break;
        case ITEM_TALISMAN: oldItem = myGear.equipTalisman((Talisman*)itemToEquip); break;
        default: return false;   // not an equippable type
    }

    myBag.removeItem(index);
    if (oldItem != nullptr) myBag.addItem(oldItem);   // return the swapped-out gear
    return true;
}

// Pure damage computation: base attack + weapon bonus, doubled on a crit roll.
// outCrit reports whether the hit crit so the caller can show the feedback.
int Player::rollAttackDamage(bool& outCrit) {
    int currentDamage = attackPower + myGear.getBonusDamage();
    int critRoll      = rand() % 100;
    outCrit = critRoll < (10 + getTotalLuck());
    if (outCrit) currentDamage *= 2;
    return currentDamage;
}

void Player::attackTarget(Enemy& target) {
    if (!isAlive || !target.checkAlive()) return;
    bool crit = false;
    int  dmg  = rollAttackDamage(crit);
    target.takeDamage(dmg);
}

int Player::getTotalLuck() {
    return luckBonus + myGear.getBonusLuck();
}

// Bank XP and queue a level-up for each threshold crossed (loop handles a big
// XP grant spanning several levels). The attribute boost is chosen later via
// applyLevelUpChoice — no blocking cin in the gameplay path anymore.
void Player::gainExperience(int xp) {
    if (!isAlive) return;

    experience += xp;
    while (experience >= experienceToNextLevel) {
        level++;
        experience            -= experienceToNextLevel;
        experienceToNextLevel  = (int)(experienceToNextLevel * 1.5);
        pendingLevelUps++;
    }
}

void Player::applyLevelUpChoice(LevelUpChoice choice) {
    if (pendingLevelUps <= 0) return;

    if (choice == LevelUpChoice::VITALITY) maxHealth   += 25;
    else                                   attackPower += 10;
    currentHealth = maxHealth;   // a level-up fully restores you
    pendingLevelUps--;
}

void Player::printPlayerStats() {
    cout << "\n=== Player Stats ===" << endl;
    cout << "Name: " << name
         << " | Level: " << level
         << " | XP: " << experience << "/" << experienceToNextLevel << endl;
    cout << "Health: " << currentHealth << "/" << maxHealth
         << " | Attack Power: " << attackPower << endl;
}
