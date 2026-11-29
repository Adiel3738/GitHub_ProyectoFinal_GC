#include <stdio.h>
#include <stdlib.h>
#include "archivo.h"

//me apoye de mis apuntes del semestre anterior porque me estaba costando la carga del archivo 
int cargar_nodos(const char *ruta, NodoInfo **nodos)
{
    FILE *f = fopen(ruta, "r");//se abre en modo lectura 

    if (f == NULL)//validacion
    {
        fprintf(stderr, "No se pudo abrir '%s'\n", ruta);
        return -1;
    }

    int n;
    //aqui use el fscanf para validar el numero de nodos de un archivo por eso nuestro archivo
    //debe tener un formato en especifico y el primer dato son nuestro numero totales de nodos 
    if (fscanf(f, "%d", &n) != 1 || n <= 0)
    {
        fprintf(stderr, "Formato inválido en '%s'\n", ruta);
        fclose(f);
        return -1;
    }

    //reservacion de memeria n=tamaño total que necesito 
    NodoInfo *arreglo = (NodoInfo *)malloc(sizeof(NodoInfo) * n);
    //validacion de la reseva de memoria 
    if (arreglo == NULL)
    {
        fprintf(stderr, "No hay memoria para %d nodos\n", n);
        fclose(f);
        return -1;
    }

    //parte mas complicada de la funcion (logicamente), leer cada nodo 
    for (int i = 0; i < n; i++)
    {
        // por cada nodo se leen 5 valores en una sola llamada
        //por eso el archivo de los nodos debe tener un formato en especfico 
        //id,nombre, coordenada x, coordenada y, coordenada z
        int leidos = fscanf(f, "%d %31s %f %f %f",
                             &arreglo[i].id, arreglo[i].nombre,
                             &arreglo[i].x, &arreglo[i].y, &arreglo[i].z);

        //validacion de la lectura
        if (leidos != 5)
        {
            fprintf(stderr, "Error leyendo el nodo %d de '%s'\n", i, ruta);
            free(arreglo);
            fclose(f);
            return -1;
        }
    }

    fclose(f);

    //aqui se manda lo que ya leimos al main 
    *nodos = arreglo;
    //retorno de numero de nodos leidos 
    return n;
}

int cargar_conexiones(const char *ruta, Conexion **conexiones)
{
    //es exactamente lo mismo que la anterior funcion
    FILE *f = fopen(ruta, "r");
    if (f == NULL)
    {
        fprintf(stderr, "No se pudo abrir '%s'\n", ruta);
        return -1;
    }

    int m; 
    //validamos el numero de conexiones 
    if (fscanf(f, "%d", &m) != 1 || m <= 0)
    {
        fprintf(stderr, "Formato inválido en '%s'\n", ruta);
        fclose(f);
        return -1;
    }


    //reservamos memoria
    Conexion *arreglo = (Conexion *)malloc(sizeof(Conexion) * m);
    if (arreglo == NULL)
    {
        fprintf(stderr, "No hay memoria para %d conexiones\n", m);
        fclose(f);
        return -1;
    }

    //cargamos las conexiones con el formato origen---->destino 
    for (int i = 0; i < m; i++)
    {
        if (fscanf(f, "%d %d", &arreglo[i].origen, &arreglo[i].destino) != 2)
        {
            fprintf(stderr, "Error leyendo la conexión %d de '%s'\n", i, ruta);
            free(arreglo);
            fclose(f);
            return -1;
        }
    }

    fclose(f);

    //mandamos lo que acabamos de cargar al main 
    *conexiones = arreglo;
    //retorno de numero de conexiones leidas
    return m;
}

