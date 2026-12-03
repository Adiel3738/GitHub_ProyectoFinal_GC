#include "cinematica.h"
#include "rostro.h"
#include "raymath.h"
#include <math.h>

typedef struct {
    Vector3 camara, mira, heroe, villano;
    float giro, fovy;
} Keyframe;

static const Keyframe cuadros[] = {
    {{-3.8f,5.6f, 1.0f},{0,1.05f,11},  {0,0,5.5f}, {0,0,14}, 180,54},
    {{-3.2f,3.6f, 7.9f},{0,1.40f,12},  {0,0,7.8f}, {0,0,14}, 180,48},
    {{-2.1f,2.45f,11.0f},{0,1.65f,14}, {0,0,8.3f}, {0,0,14}, 206,43},
    {{ 0.2f,2.13f,11.6f},{0,1.97f,14}, {0,0,8.6f}, {0,0,14}, 174,36},
    {{ 2.4f,2.68f,12.1f},{0,1.80f,14}, {.3f,0,9},  {0,0,14}, 127,43},
    {{ 2.8f,3.45f,16.1f},{0,1.20f,15}, {.6f,0,13}, {0,0,15}, 59,51},
    {{ 0.0f,4.40f,22.0f},{0,1.14f,31}, {.6f,0,28}, {0,0,20}, 0,55}
};
static const Expresion expresiones[] = { NEUTRO,FELIZ,ENOJADO,TRISTE,ENOJADO,FELIZ };
static const char *subtitulos[6][4] = {
    {"Shark abrio los ojos en un pasillo sin fin.",
     "Shark: Reconozco esta habitacion... pero la salida desaparecio.",
     "Una luz al fondo le marco el camino.",
     "Entonces escucho pasos que no eran suyos."},
    {"Algo salio de las sombras junto al taller.",
     "El Vigilante: Que bueno que despertaste, Shark.",
     "El Vigilante: Llevo horas ensayando esta sonrisa.",
     "Shark: Y yo llevo horas intentando salir."},
    {"El Vigilante: Cada puerta te lleva mas adentro.",
     "El Vigilante: Tengo tres sellos. Sin ellos no vas a despertar.",
     "Shark: Entonces tendre que recuperarlos.",
     "Una descarga recorre el guante de Shark."},
    {"El Vigilante: Dime una cosa. Que hay fuera de aqui?",
     "El Vigilante: Ya no me acuerdo de la luz de la manana.",
     "Shark: Todavia puedes abrirme la puerta.",
     "El Vigilante: Hasta que venzas mis sellos, el pasillo es mio."},
    {"El Vigilante alza los brazos y el taller cobra vida.",
     "Shark: Puedo saltar las trampas.",
     "Shark: Y mi pulso puede detenerlo un momento.",
     "La primera puerta se abre. Empieza la persecucion."},
    {"Shark se adelanta entre las luces del corredor.",
     "El Vigilante: Corre. Nos veremos en el umbral.",
     "Tres tramos. Una sola salida.",
     "Shark pone un pie en el pasillo y echa a correr."}
};

typedef struct { const char *texto; int izquierda, derecha; } Dialogo;
static const Dialogo arbol_dialogo[] = {
    {"El Vigilante: Dime una cosa. Que hay fuera de aqui?",1,2},
    {"Shark: Afuera amanece. No tienes que quedarte aqui.",-1,-1},
    {"Shark: Afuera esta mi casa. Voy a volver a ella.",-1,-1}
};

static int toma_actual(const Cinematica *c)
{
    return c->cantidad > 0 ? c->cola[c->frente] : 5;
}

void iniciar_cinematica(Cinematica *c)
{
    *c = (Cinematica){0};
    for (int toma = 0; toma < 6; toma++)
    {
        int final = (c->frente+c->cantidad)%6;
        c->cola[final] = toma;
        c->cantidad++;
    }
    cambiar_expresion(expresiones[0]);
}

bool opciones_cine(const Cinematica *c)
{
    return toma_actual(c) == 3 && c->segundos < 10 && c->dialogo == 0;
}

bool avanzar_cinematica(Cinematica *c, float dt)
{
    if (!c->cantidad) return true;
    if (opciones_cine(c))
    {
        if (IsKeyPressed(KEY_ONE)) c->dialogo = arbol_dialogo[0].izquierda;
        else if (IsKeyPressed(KEY_TWO)) c->dialogo = arbol_dialogo[0].derecha;
    }
    c->segundos += dt;
    c->total += dt;
    while (c->segundos >= 16 && c->cantidad)
    {
        c->segundos -= 16;
        c->frente = (c->frente+1)%6;
        c->cantidad--;
        if (c->cantidad) cambiar_expresion(expresiones[toma_actual(c)]);
    }
    return c->cantidad == 0;
}

Camera3D tomar_escena(const Cinematica *c, Partida *p)
{
    int toma = toma_actual(c);
    const Keyframe a = cuadros[toma], b = cuadros[toma+1];
    float u = Clamp(c->segundos/16,0,1);
    float t = u*u*(3-2*u);
    p->nivel = 0;
    p->avance = c->total;
    p->heroe.posicion = Vector3Lerp(a.heroe,b.heroe,t);
    p->heroe.animacion = c->total * (toma >= 4 ? 9 : 3);
    p->villano = Vector3Lerp(a.villano,b.villano,t);
    p->giro_villano = Lerp(a.giro,b.giro,t);
    p->paso_villano = c->total * 3.8f;
    return (Camera3D){
        .position = Vector3Lerp(a.camara,b.camara,t),
        .target = Vector3Lerp(a.mira,b.mira,t),
        .up = {0,1,0}, .fovy = Lerp(a.fovy,b.fovy,t),
        .projection = CAMERA_PERSPECTIVE
    };
}

const char *subtitulo_cine(const Cinematica *c)
{
    int toma = toma_actual(c);
    if (toma == 3 && c->dialogo > 0 && c->segundos < 10)
        return arbol_dialogo[c->dialogo].texto;
    int linea = (int)Clamp(c->segundos/4,0,3);
    return subtitulos[toma][linea];
}
