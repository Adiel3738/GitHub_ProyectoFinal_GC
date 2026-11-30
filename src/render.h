#ifndef RENDER_H
#define RENDER_H

#include <stdbool.h>

bool render_inicializar(const char *ruta_triangulos);
void render_dibujar_rostro(void);
void render_cerrar(void);

void rostro_rotar(float x, float y, float z);
void rostro_escalar(float factor);
void rostro_cambiar_tono(void);
void rostro_alternar_malla(void);
void rostro_reset(void);

#endif