#ifndef TIPOS_H
#define TIPOS_H

#define LONG_NOMBRE 32

// Nodo "crudo" tal cual se lee de data/rostro_nodos.txt
typedef struct
{
    int id;
    char nombre[LONG_NOMBRE];
    float x;
    float y;
    float z;
} NodoInfo;

// Una conexion (arista) entre dos índices de nodo
typedef struct
{
    int origen;
    int destino;
} Conexion;

// Nodo de la lista de adyacencia: "¿quiénes son mis vecinos?"
typedef struct NodoVecino
{
    int destino;
    struct NodoVecino *sig;
} NodoVecino;

typedef struct
{
    int id;
    char nombre[LONG_NOMBRE];
    float x_base, y_base, z_base;
    float x, y, z;
    NodoVecino *adyacente;
} Vertice;

// Las 4 posturas que debe soportar el rostro
typedef enum
{
    EXPRESION_SERIO = 0,
    EXPRESION_FELIZ,
    EXPRESION_ENOJADO,
    EXPRESION_TRISTE
} Expresion;

#endif // TIPOS_H
