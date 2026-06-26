#include "Item.h"
#include "colors.h"   // colour strings used by printDetails (was transitive via Item.h)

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
    cout << YELLOW << "[Weapon] " << CYAN << name << RESET ;
    cout << " | Damage: " << RED << "+" << attackDamage << RESET ;
    cout << " | " << description << endl;
}

// Armor class implementation
Armor::Armor(int id, string name, string desc, int def)
    : Item(id, name, desc, ITEM_ARMOR) { // نمرر نوع الغرض للأب
    defense = def;
}

int Armor::getDefense() { return defense; }

void Armor::printDetails() {
    cout << YELLOW << "[Armor] " << CYAN << name << RESET ;
    cout << " | Defense: " << GREEN << "+" << defense << RESET ;
    cout << " | " << description << endl;
}

// Consumable class implementation
Consumable::Consumable(int id, string name, string desc, int heal)
    : Item(id, name, desc, ITEM_CONSUMABLE) {
    healAmount = heal;
}

int Consumable::getHealAmount() { return healAmount; }

void Consumable::printDetails() {
    cout << YELLOW << "[Consumable] " << CYAN << name << RESET ;
    cout << " | Restores: " << GREEN << "+" << healAmount << " HP" << RESET ;
    cout << " | " << description << endl;
}

// Talisman class implementation
Talisman::Talisman(int id, string name, string desc, int luck)
    : Item(id, name, desc, ITEM_TALISMAN) {
    luckBoost = luck;
}

int Talisman::getLuckBoost() { return luckBoost; }

void Talisman::printDetails() {
    cout << YELLOW << "[Talisman] " << CYAN << name << RESET ;
    cout << " | Luck Bonus: " << BLUE << "+" << luckBoost << "%" << RESET ;
    cout << " | " << description << endl;
}

// GeneralItem class implementation
GeneralItem::GeneralItem(int id, string name, string desc)
    : Item(id, name, desc, ITEM_GENERAL) {
    // ما بيها متغيرات إضافية لأنها مجرد أغراض عادية
}

void GeneralItem::printDetails() {
    cout << YELLOW << "[General] " << CYAN << name << RESET ;
    cout << " | " << description << endl;
}