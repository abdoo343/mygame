#include "GameObject.h"
#include "colors.h" 

GameObject::GameObject(int objectId, string objectName, float startX, float startY) {
    id = objectId;
    name = objectName;
    x = startX;
    y = startY;
}

void GameObject::printLocation() {
   
    cout << YELLOW << "Object:" << RESET << name << endl; 
    cout << YELLOW << "Location: (" << RESET << x << "," << y << ")" << endl;
    cout << YELLOW << "-----------------------------" << RESET << endl;
}

string GameObject::getName() {
    return name;
}