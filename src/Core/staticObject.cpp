#include "Core/staticObject.h"

staticObject::staticObject(int id, string name, float x, float y, bool destructible)
    : GameObject(id, name, x, y) {
    isDestructible = destructible;
} 