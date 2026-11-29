#include <stdio.h>
#include <stdlib.h>
#include <GL/glut.h>
 
#include "tipos.h"
#include "archivo.h"
#include "grafo.h"
#include "expresiones.h"
#include "teclado.h"
#include "render.h"
 
#define RUTA_NODOS "data/rostro_nodos.txt"
#define RUTA_CONEXIONES "data/rostro_conexiones.txt"
 
int main(int argc, char **argv)
{
 
    NodoInfo *nodos = NULL;
    Conexion *conexiones = NULL;
 
    int n_nodos = cargar_nodos(RUTA_NODOS, &nodos);
    if (n_nodos < 0)
    {
        fprintf(stderr, "No se pudieron cargar los nodos del rostro.\n");
        return -1;
    }
 
    int n_conexiones = cargar_conexiones(RUTA_CONEXIONES, &conexiones);
    if (n_conexiones < 0)
    {
        fprintf(stderr, "No se pudieron cargar las conexiones del rostro.\n");
        free(nodos);
        return -1;
    }
 
    construir_grafo(nodos, n_nodos, conexiones, n_conexiones, 1);
    free(nodos);
    free(conexiones);
 
    // Requisito: mostrar el inventario completo de nodos al iniciar
    imprimir_nodos();
 
    // Ubica (por nombre) los vertices que se mueven en cada expresión
    inicializar_expresiones();
    aplicar_expresion(EXPRESION_SERIO); // estado por defecto
 
    inicializar_ventana(&argc, argv, 600, 700, "Rostro mapeado");
    glutDisplayFunc(display);
    glutKeyboardFunc(teclado);
    glutSpecialFunc(teclas_especiales); // flechas y F1/F2 (como tr1.c)
 
    glutMainLoop();
 
    liberar_grafo(); // no se alcanza en ejecucion normal, queda por completitud
    return -1;
}