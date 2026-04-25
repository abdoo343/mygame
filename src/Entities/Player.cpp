#include "Entities/Player.h"
#include "Utils/colors.h"
#include <iostream>
#include <cstdlib> // من أجل rand()


using namespace std;

Player::Player(int id, string name, float x, float y, float sX, float sY, int hp, int atk, int invCapacity,  int luck,int startPotions)
    : Character(id, name, x, y, sX, sY, hp, atk, 5) ,myBag(invCapacity){
    level = 1;     
    experience = 0; 
    experienceToNextLevel = 100;
    luckBonus = luck;

    // إضافة جرع حقيقية ككائنات بالذاكرة!
    for(int i = 0; i < startPotions; i++) {
        myBag.addItem(new Consumable(100, "Health Potion", "Restores 50 HP", 50));
    }

}

void Player::Update() {
    if (isAlive) {
        // نستدعي تحديث الأب حتى البطل يتحرك حسب سرعته الجديدة
        Character::Update();
    }
}


void Player::useItemFromBag(int index) {
    if (!isAlive) return;

  
    Item* item = myBag.getItem(index); 
    
    if (item == nullptr) 
    {
        cout << RED << "[System] Invalid item slot!" << RESET << endl;
        return;
    }

   
    if (item->getType() == ITEM_CONSUMABLE) 
    {
        // تحويل إجباري (Casting) حتى نوصل لدالة الهيل
        Consumable* potion = (Consumable*)item; 
        
        currentHealth += potion->getHealAmount();
        if (currentHealth > maxHealth) currentHealth = maxHealth;

        cout << GREEN << "\n[Item] " << name << " drank " << potion->getName() ;
        cout << " and restored HP! (" << currentHealth << "/" << maxHealth << ")" << RESET << endl;
        
        //  نمسحها من الحقيبة أولاً
        myBag.removeItem(index); 
        //  ندمر الكائن من الذاكرة (لأن شربناه بعد ما نحتاجه)
        delete potion; 
    } 
    else 
    {
        cout << YELLOW << "\n[System] You cannot consume this item! Equip it instead." << RESET << endl;
    }
}


void Player::pickUpItem(Item* newItem) {
    if (!isAlive) return;
    myBag.addItem(newItem);
}

void Player::equipItemFromBag(int index) {
    Item* itemToEquip = myBag.getItem(index);

    if (itemToEquip == nullptr) 
    {
        cout << RED << "[System] Invalid item slot!" << RESET << endl;
        return;
    }

    Item* oldItem = nullptr;

    // فحص نوع الغرض وتجهيزه بالخانة المناسبة
    switch (itemToEquip->getType()) 
    {
        case ITEM_WEAPON:
            // التحويل الإجباري (Casting) لأن الدالة تقبل Weapon مو Item
            oldItem = myGear.equipWeapon((Weapon*)itemToEquip);
            break;

        case ITEM_ARMOR:
            oldItem = myGear.equipArmor((Armor*)itemToEquip);
            break;

        case ITEM_TALISMAN:
            oldItem = myGear.equipTalisman((Talisman*)itemToEquip);
            break;

        default:
            cout << YELLOW << "[System] You cannot equip this item!" << RESET << endl;
            return; 
    }

    // بما أننا لبسنا الغرض، لازم نمسحه من الحقيبة
    myBag.removeItem(index);

    // إذا الإيد كان بيها غرض قديم، نرجعه للحقيبة!
    if (oldItem != nullptr) 
    {
        myBag.addItem(oldItem);
    }
}

void Player::attackTarget(Enemy &target) {
    if (!isAlive) 
    {
        cout <<YELLOW << "[Player] "<<CYAN << name << " is dead and cannot attack." <<RESET<<  endl;
        return;
    }

    if (!target.checkAlive()) 
    {
        cout <<YELLOW << "[System] " << target.getName() << " is already dead! You can't attack it anymore." <<RESET<< endl;
        return; 
    }
   
   int totalLuck = getTotalLuck();
    int currentDamage = attackPower + myGear.getBonusDamage();
    int critRoll = rand() % 100; 


    if (critRoll < (10 + totalLuck)) 
    {
        currentDamage *= 2; 
        cout <<RED<< "!!! CRITICAL HIT !!! "<<RESET ;
    }

    cout <<YELLOW << "[Player] " <<CYAN<< name << " attacks " << target.getName() ;
    cout << " for " <<RED<<  currentDamage << " damage!" <<RESET<< endl;
    
    target.takeDamage(currentDamage);
}


int Player::getTotalLuck(){
    int totalLuck = luckBonus + myGear.getBonusLuck();

    return totalLuck;
}

void Player::gainExperience(int xp) {
    if (!isAlive) return;

    experience += xp;
    cout << "[player] " << name << " gained " << xp << " XP. Total XP: " << experience << endl;

    if (experience >= experienceToNextLevel) 
    {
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

        if (upgradeChoice == 1) 
        {
            maxHealth += 25;
            currentHealth = maxHealth; 
            cout <<  "Max Health increased to " << maxHealth << "!" <<  endl;
        } 
        else 
        {
            attackPower += 10;
            currentHealth = maxHealth; 
            cout << "Attack Power increased to " << attackPower << "!" << endl;
        }

        cout << "Next level requires: " <<  experienceToNextLevel << " XP" << endl;
        cout <<  "Stats increased ->" << " Max HP: " <<  maxHealth ;
        cout << " | Attack: " <<  attackPower << "\n" << endl;
    }
}



void Player::printPlayerStats() {
    cout <<YELLOW<<  "\n=== Player Stats ===" << endl;
    cout <<CYAN<< "Name" <<YELLOW <<": "<<CYAN<< name ;
    cout <<YELLOW << " |" << CYAN << " Level"  <<YELLOW << ": " <<CYAN<< level ;
    cout <<YELLOW << " |" << GREEN << " XP" <<YELLOW << ": "  <<GREEN<< experience <<YELLOW<< "/" <<GREEN<< experienceToNextLevel << endl;

    cout << "Health" <<YELLOW << ": " <<GREEN<< currentHealth <<YELLOW<< "/" <<GREEN<< maxHealth ;
    cout <<YELLOW << " |" << RED << " Attack Power" <<YELLOW << ": " <<RED<< attackPower <<RESET<< endl;
}