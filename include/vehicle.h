#pragma once
#include "DynamicObject.h"

class vehicle : public DynamicObject {
protected:
    float maxFuel;
    float currentFuel;
    float consumeRate;

public:
    vehicle(int id, string name, float x, float y, float sX, float sY, float fuelCap, float consume);
    void drive();
    void refuel(float amount);
};