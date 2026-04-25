#include "Entities/Mount.h"
#include "Utils/colors.h"
#include <iostream>

using namespace std;

Mount::Mount(int id, string name, float x, float y, float sX, float sY, float staminaCap, float fatigue)
    : DynamicObject(id, name, x, y, sX, sY) {
    maxStamina = staminaCap;
    currentStamina = staminaCap; 
    fatigueRate = fatigue;
}

void Mount::Update() {
    if (currentStamina >= 0) 
    {
        DynamicObject::Update();

        currentStamina -= fatigueRate;
    } 
    else 
    {
        velocity.x = 0;
        velocity.y = 0;
    }
}

void Mount::rest(float amount) 
{
    currentStamina += amount;
    if (currentStamina > maxStamina) 
    {
        currentStamina = maxStamina;
        cout << YELLOW << "[Mount] " << GREEN << name << " rested/ate. current stamina: ";
        cout  << currentStamina << YELLOW << "/" << GREEN << maxStamina << RESET << endl;
    }
}