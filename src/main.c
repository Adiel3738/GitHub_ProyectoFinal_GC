#include "cinematica.h"
#include "escena.h"
#include "rostro.h"
#include "raymath.h"
#include <stdio.h>

enum { ANCHO = 1080, ALTO = 680 };
typedef enum { MENU, HISTORIA, COMBATE, PAUSA, VICTORIA, DERROTA } Pantalla;

// La cima representa la pantalla activa. Al sacar PAUSA se recupera su origen.
typedef struct { Pantalla contenido[4]; int cantidad; } PilaPantallas;
static Pantalla cima(PilaPantallas p) { return p.contenido[p.cantidad-1]; }
static void apilar(PilaPantallas *p, Pantalla s)
{
    if (p->cantidad < 4) p->contenido[p->cantidad++] = s;
}
static void desapilar(PilaPantallas *p) { if (p->cantidad > 1) p->cantidad--; }
static void menu(PilaPantallas *p) { *p = (PilaPantallas){{MENU},1}; }
static void jugar(PilaPantallas *p, Partida *partida)
{
    menu(p);
    apilar(p,COMBATE);
    iniciar_partida(partida);
}

static const Color blanco = {241,244,255,255}, claro = {189,194,218,255};
static const Color tinta = {12,16,35,255}, menta = {135,251,218,255};

static void barra(Rectangle r, float progreso, Color fondo, Color lleno)
{
    DrawRectangleRec(r,fondo);
    r.width *= Clamp(progreso,0,1);
    if (r.width > 0) DrawRectangleRec(r,lleno);
}

static bool boton(Rectangle r, const char *texto, bool primaria)
{
    bool encima = CheckCollisionPointRec(GetMousePosition(),r);
    Color color = primaria ? menta : (Color){43,52,86,255};
    DrawRectangleRounded(r,.22f,10,encima ? ColorBrightness(color,.2f) : color);
    int tamano = r.height > 40 ? 21 : 17;
    DrawText(texto,(int)r.x+15,(int)(r.y+(r.height-tamano)*.5f),tamano,primaria ? tinta : blanco);
    return encima && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

static void centrado(const char *texto, int y, int tamano, Color color)
{
    DrawText(texto,(ANCHO-MeasureText(texto,tamano))/2,y,tamano,color);
}

static void dibujar_hud(const Partida *p)
{
    const Nivel *n = nivel_actual(p->nivel);
    DrawRectangleRounded((Rectangle){23,22,355,104},.17f,10,Fade(tinta,.91f));
    DrawText(TextFormat("TRAMO %d / 3   %s",p->nivel+1,n->nombre),37,34,21,blanco);
    DrawText("VIDA",38,69,16,claro);
    for (int i = 0; i < VIDA_INICIAL; i++)
        DrawRectangleRounded((Rectangle){91+i*28,68,22,14},.28f,6,
                             p->vida > i ? (Color){255,120,153,255} : (Color){62,65,96,255});
    DrawText("RUTA",38,94,16,claro);
    barra((Rectangle){91,97,264,7},p->heroe.posicion.z/META,(Color){58,64,92,255},n->acento);

    DrawRectangleRounded((Rectangle){ANCHO-237,23,212,92},.17f,10,Fade(tinta,.91f));
    DrawText(p->recarga > 0 ? "PULSO RECARGANDO" : "PULSO LISTO  [F]",ANCHO-222,38,16,menta);
    barra((Rectangle){ANCHO-222,63,181,6},1-p->recarga/.64f,(Color){51,60,89,255},menta);
    if (p->nivel == TOTAL_NIVELES-1)
        DrawText(TextFormat("SELLOS ROTOS  %d / %d",p->sellos,SELLOS),ANCHO-222,82,16,blanco);
    else
        DrawText(p->aturdido > 0 ? "Vigilante aturdido" : "Vigilante en persecucion",
                 ANCHO-222,82,15,claro);

    DrawRectangle(0,ALTO-38,ANCHO,38,Fade(tinta,.92f));
    centrado("WASD / Flechas   Mover   |   Espacio   Saltar   |   F   Pulso   |   Q   Mirar atras   |   P   Pausa",ALTO-26,16,claro);
    if (p->puerta_aviso && p->sellos < SELLOS)
    {
        DrawRectangle(ANCHO/2-231,134,462,37,Fade(tinta,.92f));
        centrado("Lanza pulsos al Vigilante para abrir el umbral.",144,18,blanco);
    }
}

static bool es_cine(Pantalla actual, Pantalla anterior)
{
    return actual == HISTORIA || (actual == PAUSA && anterior == HISTORIA);
}

int main(void)
{
    SetConfigFlags(FLAG_MSAA_4X_HINT);
    InitWindow(ANCHO,ALTO,"El escape de Shark");
    if (!IsWindowReady()) return 1;
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    if (!cargar_escena())
    {
        fprintf(stderr,"No se pudo cargar el juego. Ejecuta el programa desde la carpeta que contiene assets.\n");
        liberar_escena();
        CloseWindow();
        return 1;
    }

    Partida partida = {0}, escena = {0};
    Cinematica cine = {0};
    PilaPantallas pantallas = {{MENU},1};
    bool salir = false, grafo = false;
    while (!WindowShouldClose() && !salir)
    {
        float segundos_frame = GetFrameTime();
        float dt = fminf(segundos_frame,.075f);
        Pantalla actual = cima(pantallas);
        if (IsKeyPressed(KEY_G)) grafo = !grafo;
        if (IsKeyPressed(KEY_P))
        {
            if (actual == HISTORIA || actual == COMBATE) apilar(&pantallas,PAUSA);
            else if (actual == PAUSA) desapilar(&pantallas);
            actual = cima(pantallas);
        }
        if (IsKeyPressed(KEY_ESCAPE) && actual != MENU)
        {
            menu(&pantallas);
            limpiar_pulsos(&partida);
            cambiar_expresion(NEUTRO);
            actual = MENU;
        }
        Pantalla anterior = pantallas.cantidad > 1 ? pantallas.contenido[pantallas.cantidad-2] : MENU;
        if ((actual == HISTORIA || (actual == PAUSA && anterior == HISTORIA)) && IsKeyPressed(KEY_R))
        {
            iniciar_cinematica(&cine);
            if (actual == PAUSA) desapilar(&pantallas);
        }
        if (actual == HISTORIA && avanzar_cinematica(&cine,segundos_frame)) jugar(&pantallas,&partida);
        if (actual == COMBATE)
        {
            Resultado r = actualizar_partida(&partida,dt);
            if (r == GANA || r == PIERDE)
            {
                apilar(&pantallas,r == GANA ? VICTORIA : DERROTA);
                cambiar_expresion(r == GANA ? TRISTE : FELIZ);
            }
        }
        actual = cima(pantallas);
        anterior = pantallas.cantidad > 1 ? pantallas.contenido[pantallas.cantidad-2] : MENU;
        if (actual != PAUSA) animar_rostro(dt);

        BeginDrawing();
        ClearBackground((Color){17,20,40,255});
        if (actual == MENU)
        {
            escena.heroe.posicion = (Vector3){1.3f,0,8.3f};
            escena.villano = (Vector3){-.95f,0,9.25f};
            escena.giro_villano = 145;
            Camera3D cam = {{1.6f,2.35f,5.0f},{.65f,1.25f,9.25f},{0,1,0},49,CAMERA_PERSPECTIVE};
            dibujar_escena(&escena,cam,grafo);
            DrawRectangleGradientH(0,0,780,ALTO,(Color){10,13,29,255},(Color){10,13,29,0});
            DrawRectangle(52,77,60,4,menta);
            DrawText("EL ESCAPE",52,100,69,blanco);
            DrawText("DE SHARK",52,170,69,menta);
            DrawText("Cruza tres tramos y despierta antes",55,253,22,claro);
            DrawText("de que te alcance el Vigilante.",55,281,22,claro);
            if (boton((Rectangle){55,337,306,50},"Jugar directo  [Enter]",true) || IsKeyPressed(KEY_ENTER))
                jugar(&pantallas,&partida);
            if (boton((Rectangle){55,397,306,48},"Ver historia  [H]",false) || IsKeyPressed(KEY_H))
            {
                iniciar_cinematica(&cine);
                apilar(&pantallas,HISTORIA);
            }
            if (boton((Rectangle){55,455,306,44},"Salir",false)) salir = true;
            DrawText("G   Mostrar grafo del rostro",55,ALTO-45,17,claro);
        }
        else if (es_cine(actual,anterior))
        {
            Camera3D cam = tomar_escena(&cine,&escena);
            dibujar_escena(&escena,cam,grafo);
            DrawRectangle(0,0,ANCHO,48,tinta);
            DrawRectangle(0,ALTO-140,ANCHO,140,tinta);
            DrawText("HISTORIA",27,15,18,menta);
            int segundos = (int)cine.total;
            DrawText(TextFormat("%02d:%02d / 01:36",segundos/60,segundos%60),ANCHO-163,15,18,claro);
            barra((Rectangle){0,48,ANCHO,3},cine.total/DURACION_CINE,Fade(claro,.22f),menta);
            centrado(subtitulo_cine(&cine),ALTO-117,21,blanco);
            if (opciones_cine(&cine))
                centrado("1  Hablar del amanecer     /     2  Hablar de casa",ALTO-87,16,menta);
            bool pausa = actual == PAUSA;
            if (boton((Rectangle){340,ALTO-54,135,36},pausa ? "Reanudar [P]" : "Pausar [P]",pausa))
            {
                if (pausa) desapilar(&pantallas);
                else apilar(&pantallas,PAUSA);
            }
            if (boton((Rectangle){486,ALTO-54,135,36},"Reiniciar [R]",false))
            {
                iniciar_cinematica(&cine);
                if (pausa) desapilar(&pantallas);
            }
            if (boton((Rectangle){632,ALTO-54,100,36},"Salir",false))
            {
                menu(&pantallas);
                cambiar_expresion(NEUTRO);
            }
            if (cine.total > DURACION_CINE - 1 && !pausa)
                DrawRectangle(0,0,ANCHO,ALTO,Fade(tinta,Clamp(cine.total-DURACION_CINE+1,0,1)));
        }
        else
        {
            dibujar_escena(&partida,camara_partida(&partida,IsKeyDown(KEY_Q)),grafo);
            dibujar_hud(&partida);
            if (actual == COMBATE && partida.nivel == 0 && partida.avance < .5f)
                DrawRectangle(0,0,ANCHO,ALTO,Fade(tinta,1-partida.avance*2));
            if (actual == PAUSA || actual == VICTORIA || actual == DERROTA)
            {
                DrawRectangle(0,0,ANCHO,ALTO,Fade(tinta,.70f));
                DrawRectangleRounded((Rectangle){340,217,400,240},.10f,12,tinta);
                const char *titulo = actual == PAUSA ? "En pausa" : (actual == VICTORIA ? "Despertaste" : "El Vigilante te alcanzo");
                centrado(titulo,247,31,blanco);
                const char *detalle = actual == PAUSA ? "La partida se queda donde la dejaste." :
                        (actual == VICTORIA ? "Abriste la salida y escapaste del sueno." : "La salida sigue ahi. Puedes volver a intentarlo.");
                centrado(detalle,289,17,claro);
                if (boton((Rectangle){394,331,292,45},actual == PAUSA ? "Reanudar [P]" : "Volver a jugar [Enter]",true) ||
                    (actual != PAUSA && IsKeyPressed(KEY_ENTER)))
                {
                    if (actual == PAUSA) desapilar(&pantallas);
                    else jugar(&pantallas,&partida);
                }
                if (boton((Rectangle){394,385,292,43},"Volver al menu [Esc]",false))
                {
                    menu(&pantallas);
                    limpiar_pulsos(&partida);
                    cambiar_expresion(NEUTRO);
                }
            }
        }
        EndDrawing();
    }

    limpiar_pulsos(&partida);
    liberar_escena();
    CloseWindow();
    return 0;
}
