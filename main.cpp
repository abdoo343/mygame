#include <iostream>
#include <string>
#include <cstdlib> 
#include <ctime>

#include "Utils/colors.h" 
#include "Entities/Player.h"
#include "Entities/Enemy.h"
#include "Entities/Mount.h"
#include "Utils/MenuHandler.h"
#include "Core/staticObject.h"
#include "Systems/GameSetup.h"
#include "Systems/CombatManager.h"
#include "Systems/GameManager.h"

#include "raylib.h"

using namespace std;

int main() {

    // 1. إعدادات النافذة (العرض، الطول، واسم اللعبة)
    const int screenWidth = 800;
    const int screenHeight = 600;

    
    
    // متغيرات مؤقتة للبطل (مكانه بالشاشة)
    float playerX = (screenWidth / 2.0f) - 450; // نطرح 50 عشان البطل ما يطلع من النص بسبب حجمه
    float playerY = (screenHeight / 2.0f) - 30; // نطرح 50 عشان البطل ما يطلع من النص بسبب حجمه
    float playerSpeed = 5.0f;
    
    Player myPlayer = createPlayer(playerX, playerY);

    InitWindow(screenWidth, screenHeight, "My RPG Game - Raylib Edition");
    SetTargetFPS(60);

    myPlayer.loadGraphics("Assets/Soldier.png");

    // 2. حلقة اللعبة الحقيقية (Real-Time Game Loop)
    // هاي اللوب راح تظل تشتغل لحد ما تضغط علامة الـ (X) اللي بالنافذة
    while (!WindowShouldClose()) {
        
        // ==================================
        // أ. قسم التحديث (Update Logic)
        // ==================================
        
        // حركة اللاعب باستخدام الأسهم بدل الـ cin
        myPlayer.Update();

        // ==================================
        // ب. قسم الرسم (Draw)
        // ==================================
        BeginDrawing();

            // تنظيف الشاشة بلون خلفية (مثلاً أخضر غامق يمثل العشب)
            ClearBackground(DARKGREEN);

            // رسم البطل (كمربع أزرق مؤقتاً)
            myPlayer.Draw();

            // نكتب نص على الشاشة
           DrawText("Raylib Object-Oriented Edition!", 10, 10, 20, YELLOW);

        EndDrawing();
    }

    // 3. إغلاق النافذة وتنظيف الذاكرة
    CloseWindow();

    return 0;
}



// int main() {
//     srand(time(0));

//     Player myPlayer = createPlayer();
//     vector<Enemy> enemiesList = createEnemies();
//     Mount myHours = createMount();

//     bool isPlaying = true;
//     int choice;

//     // حلقة اللعبة (Game Loop)
//     runGameLoop(myPlayer, enemiesList, myHours);
//     return 0;
// }