#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <GL/glut.h>
#include <raylib.h>
#include "matslib.h"

int main(int argc, char const *argv[])
{
    InitWindow(1280, 720, "juego");

    int monitor = GetCurrentMonitor();
    SetWindowSize(GetMonitorWidth(monitor)/2, GetMonitorHeight(monitor)/2);
    SetTargetFPS(120);

    //Inicializar la camara 3D (pasarlo a funcion)
    Camera3D camara = { 0 };
    camara.position = (Vector3){ 0.0f, 5.0f, 12.0f }; // Ubicacion de la camara
    camara.target = (Vector3){ 0.0f, 0.0f, 0.0f };    // Punto al que miras
    camara.up = (Vector3){ 0.0f, 1.0f, 0.0f };        // Hacia donde es "arriba"
    camara.fovy = 45.0f;                              // Angulo de vision
    camara.projection = CAMERA_PERSPECTIVE;           // Vista 3D con profundidad

    while (!WindowShouldClose())
    {
        BeginDrawing();
            ClearBackground(SKYBLUE);

            BeginMode3D(camara);
                DrawSphere((Vector3){ -1.0f, 0.0f, 3.0f }, 2.0f, RED);
            EndMode3D();

            DrawFPS(10, 10);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}