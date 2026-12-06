#ifndef CINEMATICA_H
#define CINEMATICA_H
#include "juego.h"

#define DURACION_CINE 96.0f

typedef struct {
    int cola[6];
    int frente, cantidad;
    int dialogo;
    float segundos, total;
} Cinematica;

void iniciar_cinematica(Cinematica *historia);
bool avanzar_cinematica(Cinematica *historia, float segundos);
Camera3D tomar_escena(const Cinematica *historia, Partida *escena);
const char *subtitulo_cine(const Cinematica *historia);
bool opciones_cine(const Cinematica *historia);

#endif
