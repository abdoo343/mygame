#pragma once
#include <iostream>
#include <string>

using namespace std;

struct Vector2D {
    float x;
    float y;
};

class GameObject {
protected:
    int id;
    string name;
    // Position of the game object in 2D space
    Vector2D position;

    // Size of the game object (for collision detection, rendering, etc.) for  future use
    float width;
    float height;

public:
    GameObject(int objectId, string objectName, float startX, float startY, float w = 1.0f, float h = 1.0f);

    virtual void Update()=0; // Pure virtual function to be implemented by derived classes
    virtual void Draw();

    string getName();
};