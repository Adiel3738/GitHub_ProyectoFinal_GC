#include "cinematica.h"
#include "escena.h"
#include "rostro.h"
#include "raymath.h"
#include <math.h>
#include <stdio.h>
//Para el tamaño de la ventana 
enum { ANCHO = 1080, ALTO = 680, MAX_PANTALLAS = 4 };

typedef enum {
    MENU, HISTORIA, COMBATE, PAUSA, VICTORIA, DERROTA
} Pantalla;

typedef struct {
    Pantalla contenido[MAX_PANTALLAS];
    int cantidad;
} PilaPantallas;

// Datos que se conservan entre un fotograma y el siguiente.
typedef struct {
    Partida partida;
    Partida escena;  // Posiciones para el fondo del menu y la historia.
    Cinematica historia;
    PilaPantallas pantallas;
    bool salir;
    bool mostrar_grafo;
} Aplicacion;

static void actualizar_aplicacion(Aplicacion *aplicacion, float segundos);
static void dibujar_aplicacion(Aplicacion *aplicacion);

// Abre el juego y repite dos acciones: actualizar datos y dibujar la pantalla.
int main(void)
{
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(ANCHO, ALTO, "El escape de Shark");
    if (!IsWindowReady())
        return 1;

    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    if (!cargar_escena())
    {
        fprintf(stderr, "No se pudo cargar el juego. Ejecuta desde la carpeta que contiene assets.\n");
        liberar_escena();
        CloseWindow();
        return 1;
    }
//guarda el menu en p0 
    Aplicacion aplicacion = {.pantallas = {{MENU}, 1}};
    //mantiene abierto el juego 
    while (!WindowShouldClose() && !aplicacion.salir)
    {
        float segundos = GetFrameTime();
        actualizar_aplicacion(&aplicacion, segundos);
        dibujar_aplicacion(&aplicacion);
    }

    limpiar_pulsos(&aplicacion.partida);
    liberar_escena();
    CloseWindow();
    return 0;
}
//colores usados
static const Color blanco = {241, 244, 255, 255};
static const Color claro  = {189, 194, 218, 255};
static const Color tinta  = { 12,  16,  35, 255};
static const Color menta  = {135, 251, 218, 255};

// La pantalla activa siempre es la última que se agregó a la pila.
static Pantalla pantalla_actual(const PilaPantallas *pila)
{
    return pila->contenido[pila->cantidad - 1];
}

// Mira que pantalla está debajo de la pausa.
static Pantalla pantalla_anterior(const PilaPantallas *pila)
{
    if (pila->cantidad > 1)
        return pila->contenido[pila->cantidad - 2];

    return MENU;
}

// Agrega una pantalla encima de la que se está mostrando.
static void apilar(PilaPantallas *pila, Pantalla pantalla)
{
    if (pila->cantidad < MAX_PANTALLAS)
    {
        pila->contenido[pila->cantidad] = pantalla;
        pila->cantidad++;
    }
}

// Quita la pantalla de arriba para regresar a la anterior.
static void desapilar(PilaPantallas *pila)
{
    if (pila->cantidad > 1)
        pila->cantidad--;
}

// Regresa al menu y limpia los pulsos que queden en la partida.
static void volver_al_menu(Aplicacion *aplicacion)
{
    aplicacion->pantallas = (PilaPantallas){{MENU}, 1};
    limpiar_pulsos(&aplicacion->partida);
    cambiar_expresion(NEUTRO);
}

// Abre combate e inicia una partida desde el primer tramo.
static void jugar_directo(Aplicacion *aplicacion)
{
    aplicacion->pantallas = (PilaPantallas){{MENU, COMBATE}, 2};
    iniciar_partida(&aplicacion->partida);
}

// Indica si estamos viendo la historia o si está en pausa.
static bool es_historia(const PilaPantallas *pila, Pantalla actual)
{
    return actual == HISTORIA ||
           (actual == PAUSA && pantalla_anterior(pila) == HISTORIA);
}

// Lee las teclas de pausa, regreso al menú y vista del grafo.
static void leer_teclas(Aplicacion *aplicacion)
{
    PilaPantallas *pila = &aplicacion->pantallas;
    Pantalla actual = pantalla_actual(pila);

    if (IsKeyPressed(KEY_G))
        aplicacion->mostrar_grafo = !aplicacion->mostrar_grafo;

    // Esc tiene prioridad si se presiona junto con otra tecla.
    if (IsKeyPressed(KEY_ESCAPE) && actual != MENU)
    {
        volver_al_menu(aplicacion);
        return;
    }

    if (IsKeyPressed(KEY_P))
    {
        if (actual == HISTORIA || actual == COMBATE)
            apilar(pila, PAUSA);
        else if (actual == PAUSA)
            desapilar(pila);
    }
}

// Avanza la historia o la partida segun la pantalla que esté activa.
static void actualizar_aplicacion(Aplicacion *aplicacion, float segundos)
{
    float segundos_juego = fminf(segundos, .075f);
    leer_teclas(aplicacion);

    PilaPantallas *pila = &aplicacion->pantallas;
    Pantalla actual = pantalla_actual(pila);

    if (IsKeyPressed(KEY_R) && es_historia(pila, actual))
    {
        iniciar_cinematica(&aplicacion->historia);
        if (actual == PAUSA)
            desapilar(pila);
    }

    if (actual == HISTORIA)
    {
        if (avanzar_cinematica(&aplicacion->historia, segundos))
            jugar_directo(aplicacion);
    }
    else if (actual == COMBATE)
    {
        Resultado resultado = actualizar_partida(&aplicacion->partida, segundos_juego);
        if (resultado == GANA || resultado == PIERDE)
        {
            apilar(pila, resultado == GANA ? VICTORIA : DERROTA);
            cambiar_expresion(resultado == GANA ? TRISTE : FELIZ);
        }
    }

    if (pantalla_actual(pila) != PAUSA)
        animar_rostro(segundos_juego);
}

// Pinta el fondo y lo rellena según un progreso entre cero y uno.
static void barra(Rectangle rectangulo, float progreso, Color fondo, Color lleno)
{
    DrawRectangleRec(rectangulo, fondo);
    rectangulo.width *= Clamp(progreso, 0, 1);
    if (rectangulo.width > 0)
        DrawRectangleRec(rectangulo, lleno);
}

// Dibuja el boton y devuelve true justo cuando se hace clic.
static bool boton(Rectangle rectangulo, const char *texto, bool destacado)
{
    bool raton_encima = CheckCollisionPointRec(GetMousePosition(), rectangulo);
    Color color = destacado ? menta : (Color){43, 52, 86, 255};// color de los botones 
    DrawRectangleRounded(rectangulo, .22f, 10, raton_encima ? ColorBrightness(color, .2f) : color);

    int tamano = rectangulo.height > 40 ? 21 : 17;
    int x = (int)rectangulo.x + 15;
    int y = (int)(rectangulo.y + (rectangulo.height - tamano) * .5f);
    DrawText(texto, x, y, tamano, destacado ? tinta : blanco);

    return raton_encima && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

// Mide el texto para colocarlo en el centro horizontal de la ventana.
static void dibujar_texto_centrado(const char *texto, int y, int tamano, Color color)
{
    int x = (ANCHO - MeasureText(texto, tamano)) / 2;
    DrawText(texto, x, y, tamano, color);
}

// Pone encima de la escena la vida, el tramo, la ruta y el estado del pulso.
static void dibujar_hud(const Partida *partida)
{
    const Nivel *nivel = nivel_actual(partida->nivel);

    DrawRectangleRounded((Rectangle){23, 22, 355, 104}, .17f, 10, Fade(tinta, .91f));
    DrawText(TextFormat("TRAMO %d / %d   %s", partida->nivel + 1, TOTAL_NIVELES, nivel->nombre),
             37, 34, 21, blanco);
    DrawText("VIDA", 38, 69, 16, claro);

    for (int i = 0; i < VIDA_INICIAL; i++)
    {
        Color color = partida->vida > i ? (Color){255, 120, 153, 255} : (Color){62, 65, 96, 255};
        DrawRectangleRounded((Rectangle){91 + i * 28, 68, 22, 14}, .28f, 6, color);
    }

    DrawText("RUTA", 38, 94, 16, claro);
    barra((Rectangle){91, 97, 264, 7}, partida->heroe.posicion.z / META,
          (Color){58, 64, 92, 255}, nivel->acento);

    DrawRectangleRounded((Rectangle){ANCHO - 237, 23, 212, 92}, .17f, 10, Fade(tinta, .91f));
    const char *pulso = partida->recarga > 0 ? "PULSO RECARGANDO" : "PULSO LISTO  [F]";
    DrawText(pulso, ANCHO - 222, 38, 16, menta);
    barra((Rectangle){ANCHO - 222, 63, 181, 6}, 1 - partida->recarga / DURACION_RECARGA,
          (Color){51, 60, 89, 255}, menta);

    if (partida->nivel == TOTAL_NIVELES - 1)
        DrawText(TextFormat("SELLOS ROTOS  %d / %d", partida->sellos, SELLOS), ANCHO - 222, 82, 16, blanco);
    else
        DrawText(partida->aturdido > 0 ? "Vigilante aturdido" : "Vigilante en persecucion",
                 ANCHO - 222, 82, 15, claro);

    DrawRectangle(0, ALTO - 38, ANCHO, 38, Fade(tinta, .92f));
    dibujar_texto_centrado("WASD / Flechas   Mover   |   Espacio   Saltar   |   F   Pulso   |   Q   Mirar atras   |   P   Pausa",
             ALTO - 26, 16, claro);

    if (partida->puerta_aviso && puerta_cerrada(partida))
    {
        DrawRectangle(ANCHO / 2 - 231, 134, 462, 37, Fade(tinta, .92f));
        dibujar_texto_centrado("Lanza pulsos al Vigilante para abrir el umbral.", 144, 18, blanco);
    }
}

// Dibuja el fondo del menú y permite iniciar el juego, la historia o salir.
                static void dibujar_menu(Aplicacion *aplicacion)
                {
                    aplicacion->escena.heroe.posicion = (Vector3){1.3f, 0, 8.3f};
                    aplicacion->escena.villano = (Vector3){-.95f, 0, 9.25f};
                    aplicacion->escena.giro_villano = 145;

                    Camera3D camara = {
                        .position = {1.6f, 2.35f, 5.0f},
                        .target = {.65f, 1.25f, 9.25f},
                        .up = {0, 1, 0},
                        .fovy = 49,
                        .projection = CAMERA_PERSPECTIVE
                    };
                    dibujar_escena(&aplicacion->escena, camara, aplicacion->mostrar_grafo);

                    DrawRectangleGradientH(0, 0, 780, ALTO, (Color){10, 13, 29, 255}, (Color){10, 13, 29, 0});
                    DrawRectangle(52, 77, 60, 4, menta);
                    DrawText("EL ESCAPE", 52, 100, 69, blanco);
                    DrawText("DE SHARK", 52, 170, 69, menta);
                    DrawText("Cruza tres tramos y despierta antes", 55, 253, 22, claro);
                    DrawText("de que te alcance el Vigilante.", 55, 281, 22, claro);

                    if (boton((Rectangle){55, 337, 306, 50}, "Jugar directo  [Enter]", true) || IsKeyPressed(KEY_ENTER))
                        jugar_directo(aplicacion);

                    if (boton((Rectangle){55, 397, 306, 48}, "Ver historia  [H]", false) || IsKeyPressed(KEY_H))
                    {
                        iniciar_cinematica(&aplicacion->historia);
                        apilar(&aplicacion->pantallas, HISTORIA);
                    }

                    if (boton((Rectangle){55, 455, 306, 44}, "Salir", false))
                        aplicacion->salir = true;

                    DrawText("G   Mostrar grafo del rostro", 55, ALTO - 45, 17, claro);
                }

// Dibuja la toma de la cinemática, sus subtítulos y los botones de reproducción.
static void dibujar_historia(Aplicacion *aplicacion, bool pausa)
{
    Cinematica *historia = &aplicacion->historia;
    PilaPantallas *pila = &aplicacion->pantallas;

    Camera3D camara = tomar_escena(historia, &aplicacion->escena);
    dibujar_escena(&aplicacion->escena, camara, aplicacion->mostrar_grafo);
    DrawRectangle(0, 0, ANCHO, 48, tinta);
    DrawRectangle(0, ALTO - 140, ANCHO, 140, tinta);
    DrawText("HISTORIA", 27, 15, 18, menta);

    int segundos = (int)historia->total;
    DrawText(TextFormat("%02d:%02d / 01:36", segundos / 60, segundos % 60),
             ANCHO - 163, 15, 18, claro);
    barra((Rectangle){0, 48, ANCHO, 3}, historia->total / DURACION_CINE, Fade(claro, .22f), menta);
    dibujar_texto_centrado(subtitulo_cine(historia), ALTO - 117, 21, blanco);

    if (opciones_cine(historia))
        dibujar_texto_centrado("1  Hablar del amanecer     /     2  Hablar de casa", ALTO - 87, 16, menta);

    if (boton((Rectangle){340, ALTO - 54, 135, 36}, pausa ? "Reanudar [P]" : "Pausar [P]", pausa))
    {
        if (pausa)
            desapilar(pila);
        else
            apilar(pila, PAUSA);
    }

    if (boton((Rectangle){486, ALTO - 54, 135, 36}, "Reiniciar [R]", false))
    {
        iniciar_cinematica(historia);
        if (pausa)
            desapilar(pila);
    }

    if (boton((Rectangle){632, ALTO - 54, 100, 36}, "Salir", false))
        volver_al_menu(aplicacion);

    if (historia->total > DURACION_CINE - 1 && !pausa)
        DrawRectangle(0, 0, ANCHO, ALTO, Fade(tinta, Clamp(historia->total - DURACION_CINE + 1, 0, 1)));
}

// Muestra las opciones de pausa, victoria o derrota.
static void dibujar_panel_partida(Aplicacion *aplicacion, Pantalla actual)
{
    bool pausa = actual == PAUSA;
    const char *titulo = "El Vigilante te alcanzo";
    const char *detalle = "La salida sigue ahi. Puedes volver a intentarlo.";

    if (pausa)
    {
        titulo = "En pausa";
        detalle = "La partida se queda donde la dejaste.";
    }
    else if (actual == VICTORIA)
    {
        titulo = "Despertaste";
        detalle = "Abriste la salida y escapaste del sueno.";
    }

    DrawRectangle(0, 0, ANCHO, ALTO, Fade(tinta, .70f));
    DrawRectangleRounded((Rectangle){340, 217, 400, 240}, .10f, 12, tinta);
    dibujar_texto_centrado(titulo, 247, 31, blanco);
    dibujar_texto_centrado(detalle, 289, 17, claro);

    const char *accion = pausa ? "Reanudar [P]" : "Volver a jugar [Enter]";
    if (boton((Rectangle){394, 331, 292, 45}, accion, true) || (!pausa && IsKeyPressed(KEY_ENTER)))
    {
        if (pausa)
            desapilar(&aplicacion->pantallas);
        else
            jugar_directo(aplicacion);
    }

    if (boton((Rectangle){394, 385, 292, 43}, "Volver al menu [Esc]", false))
        volver_al_menu(aplicacion);
}

// Dibuja el tramo con su cámara y después coloca el HUD en 2D.
static void dibujar_partida(Aplicacion *aplicacion, Pantalla actual)
{
    Partida *partida = &aplicacion->partida;
    Camera3D camara = camara_partida(partida, IsKeyDown(KEY_Q));
    dibujar_escena(partida, camara, aplicacion->mostrar_grafo);
    dibujar_hud(partida);

    if (actual == COMBATE && partida->nivel == 0 && partida->avance < .5f)
        DrawRectangle(0, 0, ANCHO, ALTO, Fade(tinta, 1 - partida->avance * 2));

    if (actual == PAUSA || actual == VICTORIA || actual == DERROTA)
        dibujar_panel_partida(aplicacion, actual);
}

// Dibuja un fotograma de la pantalla activa y lo presenta en la ventana.
static void dibujar_aplicacion(Aplicacion *aplicacion)
{
    Pantalla actual = pantalla_actual(&aplicacion->pantallas);

    BeginDrawing();
    ClearBackground((Color){17, 20, 40, 255});

    if (actual == MENU)
        dibujar_menu(aplicacion);
    else if (es_historia(&aplicacion->pantallas, actual))
        dibujar_historia(aplicacion, actual == PAUSA);
    else
        dibujar_partida(aplicacion, actual);

    EndDrawing();
}
