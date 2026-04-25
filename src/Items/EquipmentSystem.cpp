#include "Items/EquipmentSystem.h"

// بالبداية البطل ما لابس شي (كل الخانات فارغة)
EquipmentSystem::EquipmentSystem() {
    equippedWeapon = nullptr;
    equippedArmor = nullptr;
    equippedTalisman = nullptr;
}

// ==========================================
// دوال التجهيز (Equip)
// ==========================================
//weapons
Weapon* EquipmentSystem::equipWeapon(Weapon* newWeapon) {
    Weapon* oldWeapon = equippedWeapon; // نحفظ السيف القديم إذا موجود
    equippedWeapon = newWeapon;         // نلبس السيف الجديد
    cout << T_GREEN << "[System] Equipped Weapon: " << newWeapon->getName() << T_RESET << endl;
    return oldWeapon; // نرجع القديم حتى النظام يرجعه للحقيبة
}

//Armor
Armor* EquipmentSystem::equipArmor(Armor* newArmor) {
    Armor* oldArmor = equippedArmor;
    equippedArmor = newArmor;
    cout << T_GREEN << "[System] Equipped Armor: " << newArmor->getName() << T_RESET << endl;
    return oldArmor;
}

//Talisman
Talisman* EquipmentSystem::equipTalisman(Talisman* newTalisman) {
    Talisman* oldTalisman = equippedTalisman;
    equippedTalisman = newTalisman;
    cout << T_GREEN << "[System] Equipped Talisman: " << newTalisman->getName() << T_RESET << endl;
    return oldTalisman;
}


// ==========================================
// دوال النزع (Unequip)
// ==========================================
//weapons
Weapon* EquipmentSystem::unequipWeapon() {
    Weapon* temp = equippedWeapon;
    equippedWeapon = nullptr; // نفرغ الخانة
    if(temp) cout << T_YELLOW << "[System] Unequipped " << temp->getName() << T_RESET << endl;
    return temp;
}

//Armor
Armor* EquipmentSystem::unequipArmor() {
    Armor* temp = equippedArmor;
    equippedArmor = nullptr;
    if(temp) cout << T_YELLOW << "[System] Unequipped " << temp->getName() << T_RESET << endl;
    return temp;
}

//Talisman
Talisman* EquipmentSystem::unequipTalisman() {
    Talisman* temp = equippedTalisman;
    equippedTalisman = nullptr;
    if(temp) cout << T_YELLOW << "[System] Unequipped " << temp->getName() << T_RESET << endl;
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
    if (equippedWeapon) cout << T_CYAN << equippedWeapon->getName() << " (+" << equippedWeapon->getDamage() << " DMG)" << T_RESET << endl;
    else cout << "None" << endl;

    cout << "Armor:  ";
    if (equippedArmor) cout << T_CYAN << equippedArmor->getName() << " (+" << equippedArmor->getDefense() << " DEF)" << T_RESET << endl;
    else cout << "None" << endl;

    cout << "Charm:  ";
    if (equippedTalisman) cout << T_CYAN << equippedTalisman->getName() << " (+" << equippedTalisman->getLuckBoost() << "% LCK)" << T_RESET << endl;
    else cout << "None" << endl;
    
    cout << "=====================" << endl;
}