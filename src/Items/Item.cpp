#include "Items/Item.h"

Item::Item(int id, string name, string desc, ItemType type) {
    this->id = id;
    this->name = name;
    this->description = desc;
    this->type = type;
}

string Item::getName() { return name; }
ItemType Item::getType() { return type; }
string Item::getDescription() { return description; }


// Weapon class implementation
Weapon::Weapon(int id, string name, string desc, int dmg)
    : Item(id, name, desc, ITEM_WEAPON) { // نمرر نوع الغرض للأب
    attackDamage = dmg;
}

int Weapon::getDamage() { return attackDamage; }

void Weapon::printDetails() {
    cout << T_YELLOW << "[Weapon] " << T_CYAN << name << T_RESET ;
    cout << " | Damage: " << T_RED << "+" << attackDamage << T_RESET ;
    cout << " | " << description << endl;
}

// Armor class implementation
Armor::Armor(int id, string name, string desc, int def)
    : Item(id, name, desc, ITEM_ARMOR) { // نمرر نوع الغرض للأب
    defense = def;
}

int Armor::getDefense() { return defense; }

void Armor::printDetails() {
    cout << T_YELLOW << "[Armor] " << T_CYAN << name << T_RESET ;
    cout << " | Defense: " << T_GREEN << "+" << defense << T_RESET ;
    cout << " | " << description << endl;
}

// Consumable class implementation
Consumable::Consumable(int id, string name, string desc, int heal)
    : Item(id, name, desc, ITEM_CONSUMABLE) {
    healAmount = heal;
}

int Consumable::getHealAmount() { return healAmount; }

void Consumable::printDetails() {
    cout << T_YELLOW << "[Consumable] " << T_CYAN << name << T_RESET ;
    cout << " | Restores: " << T_GREEN << "+" << healAmount << " HP" << T_RESET ;
    cout << " | " << description << endl;
}

// Talisman class implementation
Talisman::Talisman(int id, string name, string desc, int luck)
    : Item(id, name, desc, ITEM_TALISMAN) {
    luckBoost = luck;
}

int Talisman::getLuckBoost() { return luckBoost; }

void Talisman::printDetails() {
    cout << T_YELLOW << "[Talisman] " << T_CYAN << name << T_RESET ;
    cout << " | Luck Bonus: " << T_BLUE << "+" << luckBoost << "%" << T_RESET ;
    cout << " | " << description << endl;
}

// GeneralItem class implementation
GeneralItem::GeneralItem(int id, string name, string desc)
    : Item(id, name, desc, ITEM_GENERAL) {
    // ما بيها متغيرات إضافية لأنها مجرد أغراض عادية
}

void GeneralItem::printDetails() {
    cout << T_YELLOW << "[General] " << T_CYAN << name << T_RESET ;
    cout << " | " << description << endl;
}