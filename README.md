# C++ OOP Game Engine

A console-based RPG engine built to demonstrate core Object-Oriented Programming concepts in C++.

## Core Features
- Combat System: Damage calculation, armor, and critical hits.
- Inventory System: Managing items, adding and consuming items from a backpack.
- Character Progression: Experience points (XP) and leveling system.
- Vehicle System: Movement and fuel consumption logic.

## Project Architecture
The project uses various types of inheritance:
- Hierarchical Inheritance: From GameObject to Static and Dynamic objects.
- Multilevel Inheritance: From DynamicObject to Character and Enemy.
- Multiple Inheritance: The Player class inherits from both Character and InventorySystem.

## File Structure
- GameObject.h/cpp: Base class for all objects.
- Player.h/cpp: Main player logic and stats.
- Enemy.h/cpp: Hostile NPC logic.
- InventorySystem.h/cpp: Independent system for item management.
- Vehicle.h/cpp: Logic for drivable objects.
- main.cpp: Entry point and game loop.

## How to Run
To compile and run the project using G++, use the following command:

g++ *.cpp -o GameEngine
./GameEngine