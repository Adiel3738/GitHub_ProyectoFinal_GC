#ifndef EXPRESIONES_H
#define EXPRESIONES_H

#include "tipos.h"

void inicializar_expresiones(void);

void aplicar_expresion(Expresion e);

Expresion expresion_actual(void);

const char *nombre_expresion(Expresion e);

#endif // EXPRESIONES_H