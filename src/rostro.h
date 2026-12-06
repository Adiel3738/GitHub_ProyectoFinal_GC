#ifndef ROSTRO_H
#define ROSTRO_H
#include "raylib.h"

typedef enum { NEUTRO, FELIZ, ENOJADO, TRISTE } Expresion;

bool cargar_rostro(void);
void cambiar_expresion(Expresion expresion);
void animar_rostro(float segundos);
void dibujar_rostro(Material material);
void dibujar_grafo_rostro(void);
void liberar_rostro(void);

#endif
