#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "grafo.h"

Vertice *grafo = NULL;
int total_nodos = 0;

void crear_grafo(int n, const NodoInfo *nodos)
{
    //reservamos memoria
    grafo = (Vertice *)malloc(sizeof(Vertice) * n);
    total_nodos = n;

    //recorridos de todos los nodos
    for (int i = 0; i < n; i++)
    {
        grafo[i].id = nodos[i].id;

        //strncpy es la version seguridad de strcpy y el LONG_NOMBRE-1 es un tope para evitar desbordamientos 
        strncpy(grafo[i].nombre, nodos[i].nombre, LONG_NOMBRE - 1);
        grafo[i].nombre[LONG_NOMBRE - 1] = '\0';
        grafo[i].x_base = nodos[i].x;
        grafo[i].y_base = nodos[i].y;
        grafo[i].z_base = nodos[i].z;
        grafo[i].x = nodos[i].x; // al iniciar,la es el rostro serio
        grafo[i].y = nodos[i].y;
        grafo[i].z = nodos[i].z;

        grafo[i].adyacente = NULL;
    }
}

void conectar(int origen, int destino)//esta es como la que hicimos en clase
{
    NodoVecino *nuevo = (NodoVecino *)malloc(sizeof(NodoVecino));
    nuevo->destino = destino;
    nuevo->sig = grafo[origen].adyacente;
    grafo[origen].adyacente = nuevo;
}

void construir_grafo(const NodoInfo *nodos, int n_nodos,
                      const Conexion *conexiones, int n_conexiones,
                      int bidireccional)
{
    crear_grafo(n_nodos, nodos);

    for (int i = 0; i < n_conexiones; i++)
    {
        conectar(conexiones[i].origen, conexiones[i].destino);
        if (bidireccional)
        {
            conectar(conexiones[i].destino, conexiones[i].origen);
        }
    }
}

void imprimir_nodos(void)
{
    printf("%-4s %-16s %10s %10s\n", "ID", "Nombre", "X", "Y");
    printf("--------------------------------------------\n");
    for (int i = 0; i < total_nodos; i++)
    {
        printf("%-4d %-16s %10.4f %10.4f\n",
               grafo[i].id, grafo[i].nombre, grafo[i].x_base, grafo[i].y_base);
    }
    printf("--------------------------------------------\n");
    printf("Total: %d nodos\n\n", total_nodos);
}

int buscar_indice(const char *nombre)//con esta busco nodos en expresiones.c
{
    for (int i = 0; i < total_nodos; i++)
    {
        if (strcmp(grafo[i].nombre, nombre) == 0)
        {
            return i;
        }
    }
    return -1;
}

void liberar_grafo(void)
{
    for (int i = 0; i < total_nodos; i++)
    {
        NodoVecino *actual = grafo[i].adyacente;
        while (actual != NULL)
        {
            NodoVecino *siguiente = actual->sig;
            free(actual);
            actual = siguiente;
        }
    }
    free(grafo);
    grafo = NULL;
    total_nodos = 0;
}