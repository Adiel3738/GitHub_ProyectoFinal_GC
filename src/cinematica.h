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

void iniciar_cinematica(Cinematica *c);
bool avanzar_cinematica(Cinematica *c, float dt);
Camera3D tomar_escena(const Cinematica *c, Partida *escena);
const char *subtitulo_cine(const Cinematica *c);
bool opciones_cine(const Cinematica *c);

#endif
