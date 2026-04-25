#include "Core/DynamicObject.h"
#include "Utils/colors.h"
#include <iostream>

using namespace std;

DynamicObject::DynamicObject(int id, string name, float x, float y, float sX, float sY)
    : GameObject(id, name, x, y) {
    velocity.x = sX;
    velocity.y = sY;
}

void DynamicObject::Update() {
    position.x += velocity.x;
    position.y += velocity.y;

    //نطبع الموقع الجديد (مستقبلاً بالـ Raylib بس نمسح هذا السطر وتصير اللعبة رسومية)
     cout << YELLOW << "[system] " << CYAN << name << " moved to new location: ("  << YELLOW << position.x << RESET << "," << YELLOW << position.y << CYAN << ")" << RESET << endl;
}

void DynamicObject::setVelocity(float newspeedX, float newspeedY) {
    velocity.x = newspeedX;
    velocity.y = newspeedY;
}