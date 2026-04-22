#include "DynamicObject.h"
#include "colors.h"
#include <iostream>

using namespace std;

DynamicObject::DynamicObject(int id, string name, float x, float y, float sX, float sY)
    : GameObject(id, name, x, y) {
    speedX = sX;
    speedY = sY;
}

void DynamicObject::move() {
    x += speedX;
    y += speedY;
    cout << YELLOW << "[system] " << CYAN << name << " moved to new location: ("  << YELLOW << x << RESET << "," << YELLOW << y << CYAN << ")" << RESET << endl;
}

void DynamicObject::setVelocity(float newspeedX, float newspeedY) {
    speedX = newspeedX;
    speedY = newspeedY;
}