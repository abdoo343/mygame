#include "Core/GameObject.h"
#include "Utils/colors.h" 

GameObject::GameObject(int objectId, string objectName, float startX, float startY, float w, float h) {
    id = objectId;
    name = objectName;
    position.x = startX;
    position.y = startY;

    width = w;
    height = h;
}

void GameObject::Draw() {
    cout << YELLOW << "Object:" << RESET << name << endl; 
    cout << YELLOW << "Location: (" << RESET << position.x << "," << position.y << ")" << endl;
    cout << YELLOW << "-----------------------------" << RESET << endl;
}


string GameObject::getName() {
    return name;
}