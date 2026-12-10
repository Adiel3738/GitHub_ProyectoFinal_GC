#ifndef ROSTRO_H
#define ROSTRO_H
#include <raylib.h>

// Gestos del Vigilante que seleccionan las posiciones de labios y cejas.
typedef enum { NEUTRO, FELIZ, ENOJADO, TRISTE } Expresion;

// Carga la geometría original, cierra el casco y prepara la malla para Raylib.
bool cargar_rostro(void);
//cambio de emocion
void cambiar_expresion(Expresion expresion);
// Avanza la transición facial con el tiempo transcurrido desde el fotograma anterior.
void animar_rostro(float segundos);
// Dibuja la superficie del rostro y el casco con el material recibido.
void dibujar_rostro(Material material);
// Dibuja las conexiones entre vértices encima del rostro.
void dibujar_grafo_rostro(void);
// Libera la malla facial cuando se cierra la escena.
void liberar_rostro(void);

#endif
