#include "expresiones.h"
#include "grafo.h"

#define TOTAL_PUNTOS 4
#define DURACION_CAMBIO 0.35f

typedef struct {
    float x, y, z;
} Posicion;

enum {
    COMISURA_DER,
    COMISURA_IZQ,
    CEJA_DER,
    CEJA_IZQ
};

static int indices[TOTAL_PUNTOS] = {-1, -1, -1, -1};
static Posicion inicio[TOTAL_PUNTOS];

static Expresion estado = EXPRESION_SERIO;
static float progreso = 1.0f;

// Cada expresion indica cuanto se mueve cada punto desde su posicion base.
static const Posicion cambios[][TOTAL_PUNTOS] = {
    [EXPRESION_SERIO] = {{0}},

    [EXPRESION_FELIZ] = {
        [COMISURA_DER] = {-0.02f, 0.05f, 0.0f},
        [COMISURA_IZQ] = { 0.02f, 0.05f, 0.0f}
    },

    [EXPRESION_ENOJADO] = {
        [COMISURA_DER] = { 0.010f, -0.015f, 0.0f},
        [COMISURA_IZQ] = {-0.010f, -0.015f, 0.0f},
        [CEJA_DER]     = { 0.015f, -0.035f, 0.01f},
        [CEJA_IZQ]     = {-0.015f, -0.035f, 0.01f}
    },

    [EXPRESION_TRISTE] = {
        [COMISURA_DER] = {0.0f, -0.04f, 0.0f},
        [COMISURA_IZQ] = {0.0f, -0.04f, 0.0f},
        [CEJA_DER]     = {0.0f,  0.03f, 0.0f},
        [CEJA_IZQ]     = {0.0f,  0.03f, 0.0f}
    }
};

void inicializar_expresiones(void)
{
    indices[COMISURA_DER] = buscar_indice("Labios_8");
    indices[COMISURA_IZQ] = buscar_indice("Labios_26");
    indices[CEJA_DER] = buscar_indice("CejaDer_4");
    indices[CEJA_IZQ] = buscar_indice("CejaIzq_4");

    estado = EXPRESION_SERIO;
    progreso = 1.0f;
}

void aplicar_expresion(Expresion nueva)
{
    if (nueva < EXPRESION_SERIO || nueva > EXPRESION_TRISTE ||
        nueva == estado)
        return;

    // Guardamos donde esta cada punto al presionar la tecla.
    for (int i = 0; i < TOTAL_PUNTOS; i++)
    {
        int indice = indices[i];
        if (indice < 0) continue;

        Vertice *v = &grafo[indice];
        inicio[i] = (Posicion){v->x, v->y, v->z};
    }

    estado = nueva;
    progreso = 0.0f;
}

void actualizar_expresion(float segundos)
{
    if (progreso >= 1.0f)
        return;

    progreso += segundos / DURACION_CAMBIO;
    if (progreso > 1.0f) progreso = 1.0f;

    // Suavizamos el movimiento al comenzar y al terminar.
    float t = progreso * progreso * (3.0f - 2.0f * progreso);

    for (int i = 0; i < TOTAL_PUNTOS; i++)
    {
        int indice = indices[i];
        if (indice < 0) continue;

        Vertice *v = &grafo[indice];
        Posicion cambio = cambios[estado][i];

        float final_x = v->x_base + cambio.x;
        float final_y = v->y_base + cambio.y;
        float final_z = v->z_base + cambio.z;

        v->x = inicio[i].x + (final_x - inicio[i].x) * t;
        v->y = inicio[i].y + (final_y - inicio[i].y) * t;
        v->z = inicio[i].z + (final_z - inicio[i].z) * t;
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
        case EXPRESION_SERIO:   return "Serio";
        case EXPRESION_FELIZ:   return "Feliz";
        case EXPRESION_ENOJADO: return "Enojado";
        case EXPRESION_TRISTE:  return "Triste";
        default:               return "Desconocida";
    }
}