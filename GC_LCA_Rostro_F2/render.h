#ifndef RENDER_H
#define RENDER_H

void inicializar_ventana(int *argc, char **argv, int ancho, int alto, const char *titulo);

void display(void);

// Proyeccion ortografica (igual que tr1.c)
void reshape(int width, int height);

// Transformaciones globales del rostro (se llaman desde teclado.c)
void rostro_rotar(float d_x, float d_y, float d_z);
void rostro_trasladar(float d_y, float d_z);
void rostro_escalar(float factor);
void rostro_reset(void);

// Cambia la textura entre el tono claro y el tono mas moreno
void rostro_cambiar_tono(void);

// Alterna entre modo solido (GL_FILL) y modo alambrico (GL_LINE)
void rostro_alternar_modo(void);

// Prende/apaga el dibujo de aristas y puntos (mallado) sobre el rostro
void rostro_alternar_malla(void);

#endif // RENDER_H