#pragma once
#include "Core/GameObject.h"

class DynamicObject : public GameObject {
protected:

    Vector2D velocity; // Velocity of the dynamic object in 2D space

public:
    DynamicObject(int id, string name, float x, float y, float sX, float sY);

    void Update() override;

    void setVelocity(float newspeedX, float newspeedY);
};