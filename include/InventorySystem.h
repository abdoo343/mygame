#pragma once
#include <iostream>
#include <string>

using namespace std;

class InventorySystem {
protected:
    int maxCapacity;
    int currentItemCount;
    string items[10];

public:
    InventorySystem(int capacity);
    
    void addItem(string itemName);
    void showInventory();
    bool consumeItem(string itemName);
};