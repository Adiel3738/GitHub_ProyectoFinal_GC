#include <stdio.h>
#include <stdlib.h>

#include <raylib.h>
#include "archivo.h"
#include "grafo.h"
#include "expresiones.h"
#include "render.h"

#define RUTA_NODOS "data/rostro_nodos.txt"
#define RUTA_CONEXIONES "data/rostro_conexiones.txt"
#define RUTA_TRIANGULOS "data/rostro_triangulos.txt"

int main(void)
{
    NodoInfo *nodos = NULL;
    Conexion *conexiones = NULL;

    int cantidad_nodos = cargar_nodos(RUTA_NODOS, &nodos);

    if (cantidad_nodos < 0)
    {
        fprintf(stderr, "No se pudieron cargar los nodos del rostro.\n");
        return 1;
    }

    int cantidad_conexiones =
        cargar_conexiones(RUTA_CONEXIONES, &conexiones);

    if (cantidad_conexiones < 0)
    {
        fprintf(stderr, "No se pudieron cargar las conexiones del rostro.\n");
        free(nodos);
        return 1;
    }

    construir_grafo(nodos, cantidad_nodos,
                    conexiones, cantidad_conexiones, 1);

    free(nodos);
    free(conexiones);

    inicializar_expresiones();
    aplicar_expresion(EXPRESION_SERIO);

    InitWindow(900, 700, "El escape de Shark - Villano");
    SetTargetFPS(60);

    if (!render_inicializar(RUTA_TRIANGULOS))
    {
        fprintf(stderr, "No se pudo cargar la malla del rostro.\n");
        CloseWindow();
        liberar_grafo();
        return 1;
    }

    Camera3D camara = {0};
    camara.position = (Vector3){0.0f, -1.35f, 8.5f};
    camara.target   = (Vector3){0.0f, -1.35f, 0.0f};
    camara.up       = (Vector3){0.0f, 1.0f, 0.0f};
    camara.fovy = 45.0f;
    camara.projection = CAMERA_PERSPECTIVE;

    while (!WindowShouldClose())
    {
        float tiempo = GetFrameTime();
        float giro = 90.0f * tiempo;

        // Cada expresion cambia una vez por pulsacion.
        if (IsKeyPressed(KEY_ONE))   aplicar_expresion(EXPRESION_SERIO);
        if (IsKeyPressed(KEY_TWO))   aplicar_expresion(EXPRESION_FELIZ);
        if (IsKeyPressed(KEY_THREE)) aplicar_expresion(EXPRESION_ENOJADO);
        if (IsKeyPressed(KEY_FOUR))  aplicar_expresion(EXPRESION_TRISTE);

        // Las flechas giran al villano mientras siguen presionadas.
        if (IsKeyDown(KEY_LEFT))  rostro_rotar(0.0f, -giro, 0.0f);
        if (IsKeyDown(KEY_RIGHT)) rostro_rotar(0.0f,  giro, 0.0f);
        if (IsKeyDown(KEY_UP))    rostro_rotar( giro, 0.0f, 0.0f);
        if (IsKeyDown(KEY_DOWN))  rostro_rotar(-giro, 0.0f, 0.0f);

        if (IsKeyPressed(KEY_EQUAL)) rostro_escalar(1.1f);
        if (IsKeyPressed(KEY_MINUS)) rostro_escalar(0.9f);
        if (IsKeyPressed(KEY_F)) rostro_cambiar_tono();
        if (IsKeyPressed(KEY_M)) rostro_alternar_malla();
        if (IsKeyPressed(KEY_R)) rostro_reset();

        actualizar_expresion(tiempo);

        BeginDrawing();
        ClearBackground((Color){24, 24, 32, 255});

        BeginMode3D(camara);
        render_dibujar_rostro();
        EndMode3D();

        DrawText("VILLANO", 20, 20, 24, RAYWHITE);
        DrawText("1-4: expresiones | Mantener flechas: girar",
                 20, 55, 18, LIGHTGRAY);
        DrawText("+/-: escala | F: tono | M: malla | R: reiniciar vista",
                 20, 82, 18, LIGHTGRAY);
        DrawText(TextFormat("Expresion: %s",
                            nombre_expresion(expresion_actual())),
                 20, 112, 18, GOLD);

        EndDrawing();
    }

    render_cerrar();
    CloseWindow();
    liberar_grafo();

    return 0;
}