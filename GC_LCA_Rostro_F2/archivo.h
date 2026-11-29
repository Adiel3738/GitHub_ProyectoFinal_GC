#ifndef ARCHIVO_H
#define ARCHIVO_H

#include "tipos.h"

int cargar_nodos(const char *ruta, NodoInfo **nodos);

int cargar_conexiones(const char *ruta, Conexion **conexiones);

#endif // ARCHIVO_H