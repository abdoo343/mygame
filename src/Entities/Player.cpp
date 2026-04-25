#include "Entities/Player.h"
#include "Utils/colors.h"
#include <iostream>
#include <cstdlib> // من أجل rand()

#include "raylib.h"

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

void Player::loadGraphics(const char* fileName) {
    sprite = LoadTexture(fileName); // Raylib دالة من

    frameRec = { 0.0f, 0.0f, (float)sprite.width / 9.0f, (float)sprite.height / 7.0f };
}

void Player::Update() {
    float speed = 4.0f; // سرعة البطل
    bool isMoving = false;

    float frameWidth = (float)sprite.width / 9.0f; 
    float frameHeight = (float)sprite.height / 7.0f;

    if (IsKeyDown(KEY_RIGHT)) 
    { 
        position.x += speed; 
        currentRow = 1; 
        frameRec.width = frameWidth; 
        isMoving = true; 
    } 
    else 
    if (IsKeyDown(KEY_LEFT))  
    { 
        position.x -= speed; 
        currentRow = 1; 
        frameRec.width = -frameWidth; 
        isMoving = true; 
    } 
    else 
    if (IsKeyDown(KEY_DOWN))  
    { 
        position.y += speed; 
        currentRow = 0; 
        frameRec.width = frameWidth; 
        isMoving = true; 
    } 
    else 
    if (IsKeyDown(KEY_UP))    
    { 
        position.y -= speed; 
        currentRow = 0; 
        frameRec.width = frameWidth; 
        isMoving = true; 
    }

    if (isMoving) 
    {
        frameTimer += GetFrameTime(); // GetFrameTime تحسب الوقت بين كل فريم
        if (frameTimer >= 0.1f) 
        {     // كل 0.1 ثانية نبدل الصورة
            currentFrame++;
            if (currentFrame > 5) currentFrame = 0; // نفرض إن حركة المشي 6 إطارات
            frameTimer = 0.0f;
        }
    } 
    else 
    {
        currentFrame = 0; // إذا وكف البطل، نرجعه لفرام الوقوف (Idle)
    }

    if (frameRec.width < 0) 
    {
        // إذا كان لليسار (معكوس)، لازم نبدأ القص من نهاية الفريم
        frameRec.x = (currentFrame * frameWidth) + frameWidth;
    } 
    else 
    {
        frameRec.x = currentFrame * frameWidth;
    }
    frameRec.y = currentRow * frameHeight;
}

void Player::Draw() {
    float drawWidth = frameRec.width;
    if (drawWidth < 0) drawWidth = -drawWidth; 

    Rectangle destRec = { position.x, position.y, drawWidth * scale, frameRec.height * scale };
    DrawTexturePro(sprite, frameRec, destRec, {0.0f, 0.0f}, 0.0f, WHITE);
    
    
    // نحسب عرض النص، ونضيف نصف عرض البطل لـ X حتى يصير الاسم بالسنتر!
    int textWidth = MeasureText(name.c_str(), 20); 
    float textX = position.x + ((drawWidth * scale) / 2.0f) - (textWidth / 2.0f); 
    
    // نرفع الاسم ليگدام أكثر (y - 35) لأن البطل كبر
    DrawText(name.c_str(), textX, position.y + 170, 20, WHITE);
}


void Player::useItemFromBag(int index) {
    if (!isAlive) return;

  
    Item* item = myBag.getItem(index); 
    
    if (item == nullptr) 
    {
        cout << T_RED << "[System] Invalid item slot!" << T_RESET << endl;
        return;
    }

   
    if (item->getType() == ITEM_CONSUMABLE) 
    {
        // تحويل إجباري (Casting) حتى نوصل لدالة الهيل
        Consumable* potion = (Consumable*)item; 
        
        currentHealth += potion->getHealAmount();
        if (currentHealth > maxHealth) currentHealth = maxHealth;

        cout << T_GREEN << "\n[Item] " << name << " drank " << potion->getName() ;
        cout << " and restored HP! (" << currentHealth << "/" << maxHealth << ")" << T_RESET << endl;
        
        //  نمسحها من الحقيبة أولاً
        myBag.removeItem(index); 
        //  ندمر الكائن من الذاكرة (لأن شربناه بعد ما نحتاجه)
        delete potion; 
    } 
    else 
    {
        cout << T_YELLOW << "\n[System] You cannot consume this item! Equip it instead." << T_RESET << endl;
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
        cout << T_RED << "[System] Invalid item slot!" << T_RESET << endl;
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
            cout << T_YELLOW << "[System] You cannot equip this item!" << T_RESET << endl;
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
        cout <<T_YELLOW << "[Player] "<<T_CYAN << name << " is dead and cannot attack." <<T_RESET<<  endl;
        return;
    }

    if (!target.checkAlive()) 
    {
        cout <<T_YELLOW << "[System] " << target.getName() << " is already dead! You can't attack it anymore." <<T_RESET<< endl;
        return; 
    }
   
   int totalLuck = getTotalLuck();
    int currentDamage = attackPower + myGear.getBonusDamage();
    int critRoll = rand() % 100; 


    if (critRoll < (10 + totalLuck)) 
    {
        currentDamage *= 2; 
        cout <<T_RED<< "!!! CRITICAL HIT !!! "<<T_RESET ;
    }

    cout <<T_YELLOW << "[Player] " <<T_CYAN<< name << " attacks " << target.getName() ;
    cout << " for " <<T_RED<<  currentDamage << " damage!" <<T_RESET<< endl;
    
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
    cout <<T_YELLOW<<  "\n=== Player Stats ===" << endl;
    cout <<T_CYAN<< "Name" <<T_YELLOW <<": "<<T_CYAN<< name ;
    cout <<T_YELLOW << " |" << T_CYAN << " Level"  <<T_YELLOW << ": " <<T_CYAN<< level ;
    cout <<T_YELLOW << " |" << T_GREEN << " XP" <<T_YELLOW << ": "  <<T_GREEN<< experience <<T_YELLOW<< "/" <<T_GREEN<< experienceToNextLevel << endl;

    cout << "Health" <<T_YELLOW << ": " <<T_GREEN<< currentHealth <<T_YELLOW<< "/" <<T_GREEN<< maxHealth ;
    cout <<T_YELLOW << " |" << T_RED << " Attack Power" <<T_YELLOW << ": " <<T_RED<< attackPower <<T_RESET<< endl;
}