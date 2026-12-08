#include "cinematica.h"
#include "rostro.h"
#include "raymath.h"
#include <math.h>

typedef struct {
    Vector3 camara, mira, heroe, villano;
    float giro, apertura;
} CuadroClave;

static const CuadroClave cuadros[] = {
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

// Lee la primera toma que queda pendiente en la cola.
static int toma_actual(const Cinematica *historia)
{
    return historia->cantidad > 0 ? historia->cola[historia->frente] : 5;
}

// Reinicia la historia y encola las seis tomas en orden.
void iniciar_cinematica(Cinematica *historia)
{
    *historia = (Cinematica){0};
    for (int toma = 0; toma < 6; toma++)
    {
        int final = (historia->frente+historia->cantidad)%6;
        historia->cola[final] = toma;
        historia->cantidad++;
    }
    cambiar_expresion(expresiones[0]);
}

// En la cuarta toma se muestran las dos respuestas durante diez segundos.
bool opciones_cine(const Cinematica *historia)
{
    return toma_actual(historia) == 3 && historia->segundos < 10 && historia->dialogo == 0;
}

// Actualiza el reloj y quita de la cola la toma que acaba de terminar.
bool avanzar_cinematica(Cinematica *historia, float segundos)
{
    if (!historia->cantidad) return true;
    if (opciones_cine(historia))
    {
        if (IsKeyPressed(KEY_ONE)) historia->dialogo = arbol_dialogo[0].izquierda;
        else if (IsKeyPressed(KEY_TWO)) historia->dialogo = arbol_dialogo[0].derecha;
    }
    historia->segundos += segundos;
    historia->total += segundos;
    while (historia->segundos >= 16 && historia->cantidad)
    {
        historia->segundos -= 16;
        historia->frente = (historia->frente+1)%6;
        historia->cantidad--;
        if (historia->cantidad) cambiar_expresion(expresiones[toma_actual(historia)]);
    }
    return historia->cantidad == 0;
}

// Mezcla dos cuadros clave para mover la cámara y los personajes.
Camera3D tomar_escena(const Cinematica *historia, Partida *escena)
{
    int toma = toma_actual(historia);
    const CuadroClave inicio = cuadros[toma], fin = cuadros[toma+1];
    float progreso = Clamp(historia->segundos/16,0,1);
    float mezcla = progreso*progreso*(3-2*progreso);
    escena->nivel = 0;
    escena->avance = historia->total;
    escena->heroe.posicion = Vector3Lerp(inicio.heroe,fin.heroe,mezcla);
    escena->heroe.animacion = historia->total * (toma >= 4 ? 9 : 3);
    escena->villano = Vector3Lerp(inicio.villano,fin.villano,mezcla);
    escena->giro_villano = Lerp(inicio.giro,fin.giro,mezcla);
    escena->paso_villano = historia->total * 3.8f;
    return (Camera3D){
        .position = Vector3Lerp(inicio.camara,fin.camara,mezcla),
        .target = Vector3Lerp(inicio.mira,fin.mira,mezcla),
        .up = {0,1,0}, .fovy = Lerp(inicio.apertura,fin.apertura,mezcla),
        .projection = CAMERA_PERSPECTIVE
    };
}

// Escoge el texto de la toma o la respuesta elegida en el dialogo.
const char *subtitulo_cine(const Cinematica *historia)
{
    int toma = toma_actual(historia);
    if (toma == 3 && historia->dialogo > 0 && historia->segundos < 10)
        return arbol_dialogo[historia->dialogo].texto;
    int linea = (int)Clamp(historia->segundos/4,0,3);
    return subtitulos[toma][linea];
}
