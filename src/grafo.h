#ifndef GRAFO_H
#define GRAFO_H

#include "tipos.h"

//uso extern para fecilitar el acceso al grafo en otras partes del codigo
//le estoy dando memoria real esto lo vi en YT y es muy util y un poco menos complicado que pasar valores
//puntero a puntero (aunque lo use para cosas mas sencillas)
extern Vertice *grafo;
extern int total_nodos;

//su explicacion ta en el .c
void crear_grafo(int n, const NodoInfo *nodos);

//su explicacion esta en el .c
void conectar(int origen, int destino);

void construir_grafo(const NodoInfo *nodos, int n_nodos,
                      const Conexion *conexiones, int n_conexiones,
                      int bidireccional);

// Imprime en consola el inventario de nodos: ID, nombre, X, Y (posicionesn base)
void imprimir_nodos(void);


// la uso para buscar vertices en expreciones.c
int buscar_indice(const char *nombre);

// Libera toda la memoria del grafo (listas de adyacencia + arreglo de vertices)
void liberar_grafo(void);

#endif // GRAFO_H