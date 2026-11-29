#include <stddef.h>
#include "expresiones.h"
#include "grafo.h"


static int idx_comisura_der = -1;
static int idx_comisura_izq = -1;
static int idx_ceja_izq_int = -1;
static int idx_ceja_der_int = -1;

static Expresion estado = EXPRESION_SERIO;

void inicializar_expresiones(void)
{
    idx_comisura_der = buscar_indice("Labios_8");
    idx_comisura_izq = buscar_indice("Labios_26");
    idx_ceja_izq_int = buscar_indice("CejaIzq_4");
    idx_ceja_der_int = buscar_indice("CejaDer_4");
}

// Mueve un vertice a partir de su posicion BASE + un desplazamiento (dx, dy).
// Si idx es -1 (no se encontro el nombre), no hace nada.
static void mover(int idx, float dx, float dy, float dz)
{
    if (idx < 0)
    {
        return;
    }
    grafo[idx].x = grafo[idx].x_base + dx;
    grafo[idx].y = grafo[idx].y_base + dy;
    grafo[idx].z = grafo[idx].z_base + dz;
}

void aplicar_expresion(Expresion e)
{
    estado = e;

    for (int i = 0; i < total_nodos; i++)
    {
        grafo[i].x = grafo[i].x_base;
        grafo[i].y = grafo[i].y_base;
        grafo[i].z = grafo[i].z_base;
    }

    switch (e)
    {
    case EXPRESION_SERIO:
        // Ya queda en la posicion base con el paso 1, no hay nada mas que hacer.
        break;

    case EXPRESION_FELIZ:
        // Comisuras hacia arriba y ligeramente hacia afuera (arco de sonrisa)
        mover(idx_comisura_der, -0.02f, 0.05f, 0.0f);
        mover(idx_comisura_izq, 0.02f, 0.05f, 0.0f);
        break;

    case EXPRESION_ENOJADO:
        // Cejas internas hacia abajo, hacia el centro y ligeramente hacia
        // adelante (dz positivo) para que el ceno fruncido se note en 3D
        mover(idx_ceja_der_int, 0.015f, -0.035f, 0.01f);
        mover(idx_ceja_izq_int, -0.015f, -0.035f, 0.01f);
        mover(idx_comisura_der, 0.01f, -0.015f, 0.0f);
        mover(idx_comisura_izq, -0.01f, -0.015f, 0.0f);
        break;

    case EXPRESION_TRISTE:
        // Comisuras hacia abajo, parte interna de las cejas hacia arriba
        mover(idx_comisura_der, 0.0f, -0.04f, 0.0f);
        mover(idx_comisura_izq, 0.0f, -0.04f, 0.0f);
        mover(idx_ceja_der_int, 0.0f, 0.03f, 0.0f);
        mover(idx_ceja_izq_int, 0.0f, 0.03f, 0.0f);
        break;
    }
}

Expresion expresion_actual(void)
{
    return estado;
}

const char *nombre_expresion(Expresion e)
{
    switch (e)
    {
    case EXPRESION_SERIO:
        return "Serio";
    case EXPRESION_FELIZ:
        return "Feliz";
    case EXPRESION_ENOJADO:
        return "Enojado";
    case EXPRESION_TRISTE:
        return "Triste";
    default:
        return "Desconocida";
    }
}