#pragma once
#include <iostream>
#include <string>

using namespace std;

class GameObject {
protected:
    int id;
    string name;
    float x;
    float y;

public:
    GameObject(int objectId, string objectName, float startX, float startY);
    void printLocation();
    string getName();
};