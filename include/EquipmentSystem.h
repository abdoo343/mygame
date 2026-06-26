#pragma once
#include "Item.h"
#include <iostream>

class EquipmentSystem {
private:
    // خانات التجهيز (تبدأ كفراغ)
    Weapon* equippedWeapon;
    Armor* equippedArmor;
    Talisman* equippedTalisman;

public:
    EquipmentSystem();
    ~EquipmentSystem();   // frees whatever is currently equipped (owned once worn)

    // دوال التجهيز: ترجع الغرض القديم (حتى نرجعه للحقيبة) إذا جانت الخانة مليانة
    Weapon* equipWeapon(Weapon* newWeapon);
    Armor* equipArmor(Armor* newArmor);
    Talisman* equipTalisman(Talisman* newTalisman);

    // دوال النزع: تشيل الغرض من الخانة وترجعه كبوينتر
    Weapon* unequipWeapon();
    Armor* unequipArmor();
    Talisman* unequipTalisman();

    // دوال حساب الزيادة بالطاقة
    int getBonusDamage();
    int getBonusDefense();
    int getBonusLuck();

    // عرض اللبس الحالي
    void showEquipment();
};