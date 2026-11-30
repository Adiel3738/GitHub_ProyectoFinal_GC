#include <stdio.h>

#include "raylib.h"
#include "raymath.h"
#include "rlgl.h"
#include "render.h"
#include "grafo.h"

#define MAX_TRIANGULOS 2000
#define CENTRO_Y 0.1f
#define ESCALA_INICIAL 2.5f

typedef struct {
    int a;
    int b;
    int c;
    int pintar;
} Triangulo;

static Triangulo triangulos[MAX_TRIANGULOS];
static int total_triangulos = 0;

static Texture2D textura_rostro;
static int tono_actual = 0;
static bool mostrar_malla = false;

static float rot_x = 0.0f;
static float rot_y = 0.0f;
static float rot_z = 0.0f;
static float escala = ESCALA_INICIAL;

static Vector3 direccion_luz1;
static Vector3 direccion_luz2;

bool render_inicializar(const char *ruta_triangulos)
{
    FILE *archivo = fopen(ruta_triangulos, "r");

    if (archivo == NULL)
    {
        fprintf(stderr, "No se pudo abrir '%s'.\n", ruta_triangulos);
        return false;
    }

    int cantidad;

    if (fscanf(archivo, "%d", &cantidad) != 1 ||
        cantidad <= 0 || cantidad > MAX_TRIANGULOS)
    {
        fprintf(stderr, "Cantidad de triangulos invalida en '%s'.\n",
                ruta_triangulos);
        fclose(archivo);
        return false;
    }

    // Cada fila trae tres nodos, la marca de textura y la region.
    for (int i = 0; i < cantidad; i++)
    {
        Triangulo *triangulo = &triangulos[i];
        char region[32];

        int leidos = fscanf(archivo, "%d %d %d %d %31s",
                            &triangulo->a, &triangulo->b, &triangulo->c,
                            &triangulo->pintar, region);

        if (leidos != 5 ||
            triangulo->a < 0 || triangulo->a >= total_nodos ||
            triangulo->b < 0 || triangulo->b >= total_nodos ||
            triangulo->c < 0 || triangulo->c >= total_nodos)
        {
            fprintf(stderr, "Triangulo invalido en la fila %d de '%s'.\n",
                    i + 2, ruta_triangulos);
            fclose(archivo);
            return false;
        }
    }

    fclose(archivo);

    // Creamos el tablero y lo cargamos como textura.
    Image imagen = GenImageChecked(
        64, 64, 8, 8,
        (Color){245, 190, 160, 255},
        (Color){225, 155, 125, 255}
    );

    textura_rostro = LoadTextureFromImage(imagen);
    UnloadImage(imagen);

    if (!IsTextureValid(textura_rostro))
    {
        fprintf(stderr, "No se pudo crear la textura del rostro.\n");
        return false;
    }

    SetTextureWrap(textura_rostro, TEXTURE_WRAP_CLAMP);

    direccion_luz1 = Vector3Normalize((Vector3){-0.4f, 0.7f, 1.0f});
    direccion_luz2 = Vector3Normalize((Vector3){0.5f, 0.3f, 1.0f});

    total_triangulos = cantidad;
    return true;
}

static Vector3 posicion_nodo(int indice)
{
    return (Vector3){grafo[indice].x, grafo[indice].y, grafo[indice].z};
}

static void dibujar_vertice(int indice, Vector3 posicion)
{
    // La textura se fija usando las coordenadas originales del nodo.
    // La posicion que dibujamos si cambia con la expresion.
    float u = grafo[indice].x_base * 0.9f + 0.5f;
    float v = 0.5f - (grafo[indice].y_base - CENTRO_Y) * 0.9f;

    rlTexCoord2f(u, v);
    rlVertex3f(posicion.x, posicion.y, posicion.z);
}

static void dibujar_triangulos(bool con_textura, Color base)
{
    rlBegin(RL_TRIANGLES);
    rlSetTexture(con_textura ? textura_rostro.id : rlGetTextureIdDefault());

    for (int i = 0; i < total_triangulos; i++)
    {
        Triangulo triangulo = triangulos[i];

        if ((triangulo.pintar != 0) != con_textura)
            continue;

        Vector3 a = posicion_nodo(triangulo.a);
        Vector3 b = posicion_nodo(triangulo.b);
        Vector3 c = posicion_nodo(triangulo.c);

        // Sacamos la normal con las posiciones actuales de la cara.
        Vector3 lado_ab = Vector3Subtract(b, a);
        Vector3 lado_ac = Vector3Subtract(c, a);
        Vector3 normal = Vector3Normalize(Vector3CrossProduct(lado_ab, lado_ac));

        float luz1 = Vector3DotProduct(normal, direccion_luz1);
        float luz2 = Vector3DotProduct(normal, direccion_luz2);
        float intensidad = 0.30f
                         + 0.45f * Clamp(luz1, 0.0f, 1.0f)
                         + 0.25f * Clamp(luz2, 0.0f, 1.0f);

        rlColor4ub((unsigned char)(base.r * intensidad),
                   (unsigned char)(base.g * intensidad),
                   (unsigned char)(base.b * intensidad),
                   base.a);

        rlNormal3f(normal.x, normal.y, normal.z);

        dibujar_vertice(triangulo.a, a);
        dibujar_vertice(triangulo.b, b);
        dibujar_vertice(triangulo.c, c);
    }

    rlEnd();
}

static void dibujar_aristas(void)
{
    rlBegin(RL_LINES);
    rlSetTexture(rlGetTextureIdDefault());
    rlColor4ub(25, 20, 25, 255);

    for (int i = 0; i < total_triangulos; i++)
    {
        Vector3 a = posicion_nodo(triangulos[i].a);
        Vector3 b = posicion_nodo(triangulos[i].b);
        Vector3 c = posicion_nodo(triangulos[i].c);

        rlVertex3f(a.x, a.y, a.z);
        rlVertex3f(b.x, b.y, b.z);

        rlVertex3f(b.x, b.y, b.z);
        rlVertex3f(c.x, c.y, c.z);

        rlVertex3f(c.x, c.y, c.z);
        rlVertex3f(a.x, a.y, a.z);
    }

    rlEnd();
}

static void dibujar_cuerpo(void)
{
    const Color traje = {80, 40, 125, 255};
    const Color extremidades = {156, 107, 230, 255};
    const Color metal = {175, 183, 204, 255};
    const float z = -0.07f;

    // Cuello y torso debajo de la cabeza.
    DrawCylinderEx((Vector3){0.0f, -0.59f, z},
                   (Vector3){0.0f, -0.38f, z},
                   0.055f, 0.055f, 10, metal);

    DrawCylinderEx((Vector3){0.0f, -1.04f, z},
                   (Vector3){0.0f, -0.57f, z},
                   0.09f, 0.14f, 12, traje);

    // Con lado = -1 dibujamos la izquierda y con lado = 1 la derecha.
    for (int lado = -1; lado <= 1; lado += 2)
    {
        Vector3 hombro = {lado * 0.11f, -0.63f, z};
        Vector3 codo   = {lado * 0.28f, -0.79f, z};
        Vector3 mano   = {lado * 0.34f, -1.00f, z};

        Vector3 cadera  = {lado * 0.06f, -1.02f, z};
        Vector3 rodilla = {lado * 0.12f, -1.28f, z};
        Vector3 tobillo = {lado * 0.16f, -1.54f, z};

        DrawCylinderEx(hombro, codo, 0.04f, 0.035f, 10, extremidades);
        DrawCylinderEx(codo, mano, 0.035f, 0.03f, 10, extremidades);
        DrawSphereEx(mano, 0.052f, 8, 8, metal);

        DrawCylinderEx(cadera, rodilla, 0.045f, 0.04f, 10, traje);
        DrawCylinderEx(rodilla, tobillo, 0.04f, 0.032f, 10, extremidades);

        DrawCube((Vector3){tobillo.x, tobillo.y, z + 0.045f},
                 0.12f, 0.09f, 0.20f, traje);
    }
}

void render_dibujar_rostro(void)
{
    Color color_piel = (tono_actual == 0)
        ? (Color){240, 170, 135, 255}
        : (Color){196, 128, 88, 255};

    rlPushMatrix();

    // El cuerpo y el rostro giran y cambian de tamaño juntos.
    rlTranslatef(0.0f, CENTRO_Y, 0.0f);
    rlRotatef(rot_x, 1.0f, 0.0f, 0.0f);
    rlRotatef(rot_y, 0.0f, 1.0f, 0.0f);
    rlRotatef(rot_z, 0.0f, 0.0f, 1.0f);
    rlScalef(escala, escala, escala);
    rlTranslatef(0.0f, -CENTRO_Y, 0.0f);
  dibujar_cuerpo();

    rlDrawRenderBatchActive();
    rlDisableBackfaceCulling();

    dibujar_triangulos(true, color_piel);
    dibujar_triangulos(false, (Color){100, 75, 70, 255});

    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();

    if (mostrar_malla)
        dibujar_aristas();

    rlPopMatrix();
}

void rostro_rotar(float x, float y, float z)
{
    rot_x += x;
    rot_y += y;
    rot_z += z;
}

void rostro_escalar(float factor)
{
    escala = Clamp(escala * factor, 0.5f, 6.0f);
}

void rostro_cambiar_tono(void)
{
    tono_actual = 1 - tono_actual;
}

void rostro_alternar_malla(void)
{
    mostrar_malla = !mostrar_malla;
}

void rostro_reset(void)
{
    rot_x = 0.0f;
    rot_y = 0.0f;
    rot_z = 0.0f;
    escala = ESCALA_INICIAL;
    tono_actual = 0;
    mostrar_malla = false;
}

void render_cerrar(void)
{
    if (IsTextureValid(textura_rostro))
        UnloadTexture(textura_rostro);

    textura_rostro = (Texture2D){0};
    total_triangulos = 0;
}