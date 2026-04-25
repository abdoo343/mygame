#pragma once
#include <iostream>
#include <vector>
#include "Items/Item.h"



class InventorySystem {
protected:
    // الحقيبة صارت تخزن بوينترات للأب (يعني تكدر تشيل سيف، درع، أو جرعة)
    vector<Item*> items; 
    int capacity;

public:
    InventorySystem(int cap);
    ~InventorySystem(); // دالة هدم لتنظيف الذاكرة

    bool addItem(Item* newItem);
    void showInventory();
    Item* getItem(int index);
    void removeItem(int index);
};