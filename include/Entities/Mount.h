#pragma once
#include "Core/DynamicObject.h"

class Mount : public DynamicObject {
protected:
    float maxStamina;
    float currentStamina;
    float fatigueRate; 

public:
    Mount(int id, string name, float x, float y, float sX, float sY, float staminaCap, float fatigue);

    void Update() override;

    void rest(float amount);
};