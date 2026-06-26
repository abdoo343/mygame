#pragma once
#include <string>
#include <iostream>
// NOTE: colors.h is intentionally NOT included here. Its color names collide
// with raylib's RED/GREEN/BLUE, and this header sits under the Player/Item chain
// that the raylib entity layer now includes. The .cpp files that actually print
// in colour include colors.h themselves. colors.h also used to drag in
// `using namespace std;` (which is how `string` resolved here), so we bring in
// just the one name we need explicitly instead.
using std::string;

enum ItemType {
    ITEM_WEAPON,
    ITEM_ARMOR,
    ITEM_CONSUMABLE,
    ITEM_TALISMAN,
    ITEM_GENERAL
};

//classes
// Item class (base class for all items)
class Item {
protected:
    int id;
    string name;
    string description;
    ItemType type;

public:
    Item(int id, string name, string desc, ItemType type);
    virtual ~Item() {} // دالة هدم وهمية (مهمة جداً بالوراثة)

    string getName();
    ItemType getType();
    string getDescription();
    
    // دالة وهمية نقية (كل غرض إله استخدام شكل، السيف ينضرب بي، والجرعة تنشرب)
    virtual void printDetails() = 0; 
};


//subclasses
// weapon items
class Weapon : public Item {
private:
    int attackDamage;

public:
    Weapon(int id, string name, string desc, int dmg);
    
    void printDetails() override;

    int getDamage();
};

// armor items
class Armor : public Item {
private:
    int defense;

public:
    Armor(int id, string name, string desc, int def);

    void printDetails() override;

    int getDefense();
};

//consumable items
class Consumable : public Item {
private:
    int healAmount; 

public:
    Consumable(int id, string name, string desc, int heal);

    void printDetails() override;

    int getHealAmount();
};

// talisman items
class Talisman : public Item {
private:
    int luckBoost; 

public:
    Talisman(int id, string name, string desc, int luck);

    void printDetails() override;

    int getLuckBoost();
};

// general items
class GeneralItem : public Item {
public:
    GeneralItem(int id, string name, string desc);
    
    void printDetails() override;
};

