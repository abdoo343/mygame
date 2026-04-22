#pragma once
#include "GameObject.h"

class DynamicObject : public GameObject {
protected:
    float speedX;
    float speedY;

public:
    DynamicObject(int id, string name, float x, float y, float sX, float sY);
    void move();
    void setVelocity(float newspeedX, float newspeedY);
};