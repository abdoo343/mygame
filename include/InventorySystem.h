#pragma once
#include <iostream>
#include <vector>
#include "Item.h"

// `vector` used to resolve via colors.h's `using namespace std;` (dragged in
// through Item.h). That leak is gone, so bring in just this one name.
using std::vector;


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

    // Read-only queries for the raylib HUD / inventory screen.
    int getCount()    const { return (int)items.size(); }
    int getCapacity() const { return capacity; }
};