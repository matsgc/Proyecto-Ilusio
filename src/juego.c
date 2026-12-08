#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <raylib.h>
#include <rlgl.h>
#include <time.h>
#include "matslib.h"

int main(int argc, char const *argv[])
{
    InitWindow(1280, 720, "juego");

    int monitor = GetCurrentMonitor();
    SetWindowSize(GetMonitorWidth(monitor)/2, GetMonitorHeight(monitor)/2);
    SetTargetFPS(120);

    //Inicializar la camara 3D
    Camera3D camara;
    initCamara(&camara);

    init(&camara);//unicamente paso camara por si se llega a utilizar, deberia hacerla global?

    while (!WindowShouldClose())
    {
        actualizarAnimacionRaylib();
        teclaPresionada(&camara);
        actualizarJuegoVasos(&camara);

        display(&camara);
    }

    CloseWindow();
    UnloadTexture(texturaRostro);
    limpiarGrafo(&grafo_global);
    limpiarTriangulo(&triangulos);
    return 0;
}