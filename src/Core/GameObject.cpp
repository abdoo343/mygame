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
    cout << T_YELLOW << "Object:" << T_RESET << name << endl; 
    cout << T_YELLOW << "Location: (" << T_RESET << position.x << "," << position.y << ")" << endl;
    cout << T_YELLOW << "-----------------------------" << T_RESET << endl;
}


string GameObject::getName() {
    return name;
}