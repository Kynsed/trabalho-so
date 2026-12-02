#include "raylib.h"


int main() {
    InitWindow(1280, 720, "Corrida de Cavalos com Ray Tracing");
    SetTargetFPS(60);

    while(!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(RAYWHITE);
        DrawText("Corrida de Cavalos com Ray Tracing", 190, 200, 20, BLACK);
        EndDrawing();
    }

    CloseWindow();

    return 0;
}