#include "Utils/MenuHandler.h"
#include "Utils/colors.h"
#include <iostream>

using namespace std;

void showMainMenu() {
    cout << T_YELLOW << "\n================ MENU ================\n" << T_RESET;
    cout << "[1] Move Player       \n";
    cout << "[2] Attack Enemy      \n";
    cout << "[3] Use Item          \n";
    cout << "[4] Show Player Stats \n";
    cout << "[5] Drive Vehicle     \n";
    cout << T_RED  << "[6] Exit Game   \n" << T_RESET;
    cout << T_YELLOW << "--------------------------------------\n" << T_RESET;
    cout << T_CYAN << "Enter your choice: " << T_RESET;
}

void showCombatMenu() {
    cout << "\n" << T_CYAN << "=== COMBAT MENU ===" << T_RESET << endl;
    cout << "[1] Attack"   << endl;
    cout << "[2] Use Item" << endl;
    cout << "Your move: ";
}

void showStarterGifts() {
    cout << T_YELLOW << "\n--- Choose your Starter Gift ---" << T_RESET << endl;
    cout << "[1] Life Ring         (+20 Max HP)          \n";
    cout << "[2] Sharpening Stone  (+5 Attack Power)     \n";
    cout << "[3] Luck Stone        (+15% Drop Rate)      \n"; 
    cout << "[4] Healer's Bag      (Start with 4 Potions)\n";
    cout << T_CYAN << "Your Choice: " << T_RESET;
}