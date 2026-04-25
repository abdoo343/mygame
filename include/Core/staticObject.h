#pragma once
#include "Core/GameObject.h"

class staticObject : public GameObject {
protected:
    bool isDestructible;

public:
    staticObject(int id, string name, float x, float y, bool destructible);
}; 