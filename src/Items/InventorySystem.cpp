#include "Items/InventorySystem.h"
#include "Utils/colors.h"

InventorySystem::InventorySystem(int cap) {
    capacity = cap;
}

InventorySystem::~InventorySystem() {
    for (Item* item : items) {
        delete item; 
    }
    items.clear();
}

bool InventorySystem::addItem(Item* newItem) {
    if (items.size() < capacity) 
    {
        items.push_back(newItem);
        cout << T_GREEN << "[Inventory] Added: " << T_CYAN << newItem->getName() << T_RESET << endl;
        return true;
    } 
    else 
    {
        cout << T_RED << "[Inventory] Bag is full! Cannot pick up " << newItem->getName() << T_RESET << endl;
        return false; // الحقيبة مليانة
    }
}

void InventorySystem::showInventory() {
    cout << T_YELLOW << "\n=== Inventory (" << items.size() << "/" << capacity << ") ===" << T_RESET << endl;
    if (items.empty()) 
    {
        cout << "Your bag is empty." << endl;
        return;
    }

    for (int i = 0; i < items.size(); i++) 
    {
        cout << "[" << i + 1 << "] ";
        items[i]->printDetails(); 
    }
    cout << T_YELLOW << "===============================" << T_RESET << endl;
}

Item* InventorySystem::getItem(int index) {
    if (index >= 0 && index < items.size()) 
    {
        return items[index];
    }
    return nullptr; // إذا الرقم غلط نرجع فراغ
}

void InventorySystem::removeItem(int index) {
    if (index >= 0 && index < items.size()) 
    {
        // نمسح الغرض من الحقيبة بس ما نسويله Delete، 
        // لأن ممكن البطل نقله لخانة التجهيز (اللبس).
        items.erase(items.begin() + index);
    }
}
