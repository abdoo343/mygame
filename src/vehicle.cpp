#include "vehicle.h"
#include "colors.h"
#include <iostream>

using namespace std;

vehicle::vehicle(int id, string name, float x, float y, float sX, float sY, float fuelCap, float consume)
    : DynamicObject(id, name, x, y, sX, sY) {
    maxFuel = fuelCap;
    currentFuel = fuelCap; 
    consumeRate = consume;
}

void vehicle::drive() {
    if (currentFuel >= 0) {
        move();
        currentFuel -= consumeRate;
        cout << YELLOW << "[vechicle] " << CYAN << name << " is driving. fuel left: " 
             << GREEN << currentFuel << YELLOW << "/" << GREEN << maxFuel << RESET << endl;
    } else {
        speedX = 0;
        speedY = 0;
        cout << YELLOW << "[vechicle] " << RED << name << " is out of fuel and cannot move." << RESET << endl;
    }
}

void vehicle::refuel(float amount) {
    currentFuel += amount;
    if (currentFuel > maxFuel)
        currentFuel = maxFuel;
    cout << YELLOW << "[vechicle] " << GREEN << name << " refueled. current fuel: " 
         << currentFuel << YELLOW << "/" << GREEN << maxFuel << RESET << endl;
}