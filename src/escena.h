#ifndef ESCENA_H
#define ESCENA_H
#include "juego.h"

bool cargar_escena(void);
void dibujar_escena(const Partida *partida, Camera3D camara, bool mostrar_grafo);
void liberar_escena(void);

#endif
