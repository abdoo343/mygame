#include "EquipmentSystem.h"
#include "colors.h"   // colour strings used by showEquipment (was transitive via Item.h)

// بالبداية البطل ما لابس شي (كل الخانات فارغة)
EquipmentSystem::EquipmentSystem() {
    equippedWeapon = nullptr;
    equippedArmor = nullptr;
    equippedTalisman = nullptr;
}

// Once an item is equipped, the bag has released it (removeItem erases without
// deleting), so these slots own their items and must free them. Bag items are
// freed separately by ~InventorySystem, so there is no double-free.
EquipmentSystem::~EquipmentSystem() {
    delete equippedWeapon;
    delete equippedArmor;
    delete equippedTalisman;
}

// ==========================================
// دوال التجهيز (Equip)
// ==========================================
//weapons
Weapon* EquipmentSystem::equipWeapon(Weapon* newWeapon) {
    Weapon* oldWeapon = equippedWeapon; // نحفظ السيف القديم إذا موجود
    equippedWeapon = newWeapon;         // نلبس السيف الجديد
    cout << GREEN << "[System] Equipped Weapon: " << newWeapon->getName() << RESET << endl;
    return oldWeapon; // نرجع القديم حتى النظام يرجعه للحقيبة
}

//Armor
Armor* EquipmentSystem::equipArmor(Armor* newArmor) {
    Armor* oldArmor = equippedArmor;
    equippedArmor = newArmor;
    cout << GREEN << "[System] Equipped Armor: " << newArmor->getName() << RESET << endl;
    return oldArmor;
}

//Talisman
Talisman* EquipmentSystem::equipTalisman(Talisman* newTalisman) {
    Talisman* oldTalisman = equippedTalisman;
    equippedTalisman = newTalisman;
    cout << GREEN << "[System] Equipped Talisman: " << newTalisman->getName() << RESET << endl;
    return oldTalisman;
}


// ==========================================
// دوال النزع (Unequip)
// ==========================================
//weapons
Weapon* EquipmentSystem::unequipWeapon() {
    Weapon* temp = equippedWeapon;
    equippedWeapon = nullptr; // نفرغ الخانة
    if(temp) cout << YELLOW << "[System] Unequipped " << temp->getName() << RESET << endl;
    return temp;
}

//Armor
Armor* EquipmentSystem::unequipArmor() {
    Armor* temp = equippedArmor;
    equippedArmor = nullptr;
    if(temp) cout << YELLOW << "[System] Unequipped " << temp->getName() << RESET << endl;
    return temp;
}

//Talisman
Talisman* EquipmentSystem::unequipTalisman() {
    Talisman* temp = equippedTalisman;
    equippedTalisman = nullptr;
    if(temp) cout << YELLOW << "[System] Unequipped " << temp->getName() << RESET << endl;
    return temp;
}

// ==========================================
// دوال حساب الطاقات الإضافية (Stats)
// ==========================================
//weapons
int EquipmentSystem::getBonusDamage() {
    if (equippedWeapon != nullptr) return equippedWeapon->getDamage();
    return 0;
}

//Armor
int EquipmentSystem::getBonusDefense() {
    if (equippedArmor != nullptr) return equippedArmor->getDefense();
    return 0;
}

//Talisman
int EquipmentSystem::getBonusLuck() {
    if (equippedTalisman != nullptr) return equippedTalisman->getLuckBoost();
    return 0;
}


// ==========================================
// عرض التجهيزات الحالية
// ==========================================
void EquipmentSystem::showEquipment() {
    cout << "\n=== Equipped Gear ===" << endl;
    
    cout << "Weapon: ";
    if (equippedWeapon) cout << CYAN << equippedWeapon->getName() << " (+" << equippedWeapon->getDamage() << " DMG)" << RESET << endl;
    else cout << "None" << endl;

    cout << "Armor:  ";
    if (equippedArmor) cout << CYAN << equippedArmor->getName() << " (+" << equippedArmor->getDefense() << " DEF)" << RESET << endl;
    else cout << "None" << endl;

    cout << "Charm:  ";
    if (equippedTalisman) cout << CYAN << equippedTalisman->getName() << " (+" << equippedTalisman->getLuckBoost() << "% LCK)" << RESET << endl;
    else cout << "None" << endl;
    
    cout << "=====================" << endl;
}