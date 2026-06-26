#include "InventorySystem.h"
#include "colors.h"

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
    if ((int)items.size() < capacity) {
        items.push_back(newItem);
        cout << GREEN << "[Inventory] Added: " << CYAN << newItem->getName() << RESET << endl;
        return true;
    } else {
        cout << RED << "[Inventory] Bag is full! Cannot pick up " << newItem->getName() << RESET << endl;
        return false; // الحقيبة مليانة
    }
}

void InventorySystem::showInventory() {
    cout << YELLOW << "\n=== Inventory (" << items.size() << "/" << capacity << ") ===" << RESET << endl;
    if (items.empty()) {
        cout << "Your bag is empty." << endl;
        return;
    }

    for (int i = 0; i < (int)items.size(); i++) {
        cout << "[" << i + 1 << "] ";
        items[i]->printDetails(); 
    }
    cout << YELLOW << "===============================" << RESET << endl;
}

Item* InventorySystem::getItem(int index) {
    if (index >= 0 && index < (int)items.size()) {
        return items[index];
    }
    return nullptr; // إذا الرقم غلط نرجع فراغ
}

void InventorySystem::removeItem(int index) {
    if (index >= 0 && index < (int)items.size()) {
        // نمسح الغرض من الحقيبة بس ما نسويله Delete، 
        // لأن ممكن البطل نقله لخانة التجهيز (اللبس).
        items.erase(items.begin() + index);
    }
}
