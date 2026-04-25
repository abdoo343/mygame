#pragma once
#include <string>
#include <iostream>
#include "Utils/colors.h"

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

