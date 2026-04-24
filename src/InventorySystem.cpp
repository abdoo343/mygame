#include "InventorySystem.h"
#include "colors.h"

InventorySystem::InventorySystem(int capacity) {
    if (capacity > 10) 
    {
        maxCapacity = 10;
    } 
    else 
    {
        maxCapacity = capacity;
    }
    currentItemCount = 0;
}

void InventorySystem::addItem(string itemName) {
    if (currentItemCount < maxCapacity) 
    {
        items[currentItemCount] = itemName;
        currentItemCount++;
        cout << YELLOW << "[Inventory] Added item: " << RESET << itemName ;
        cout << " | Space left: " << (maxCapacity - currentItemCount) << endl;
    } 
    else 
    {
        cout << YELLOW << "[Inventory] Cannot add item: " << RESET << itemName 
             << ". Inventory is full!" << endl;
    }
}

void InventorySystem::showInventory() {
    cout << YELLOW << "\n=== Backpack Contents ===" << RESET << endl;

    if (currentItemCount == 0) 
    {
        cout << RED << "The backpack is empty." << RESET << endl;
    } 
    else 
    {
        for (int i = 0; i < currentItemCount; i++) 
        {
            cout << i + 1 << ". " << items[i] << endl;
        }
    }
    cout << YELLOW << "=========================\n" << RESET << endl;
}

bool InventorySystem::consumeItem(string itemName) {
    for (int i = 0; i < currentItemCount; i++) 
    {
        if (items[i] == itemName) 
        {
            for (int j = i; j < currentItemCount - 1; j++) 
            {
                items[j] = items[j + 1];
            }
            currentItemCount--;
            return true;
        }
    }
    return false;
}