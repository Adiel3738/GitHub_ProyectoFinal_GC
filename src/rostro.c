#include "rostro.h"
#include "raymath.h"
#include <stdio.h>
#include <string.h>

#define MAX_NODOS 256
#define MAX_CARAS 600
#define MAX_VECINOS (MAX_CARAS * 3)

typedef struct {
    char nombre[32];
    Vector3 base, actual, normal;
    Vector2 uv;
    int vecinos;
    bool frente;
} Vertice;

typedef struct { int destino, siguiente; } Vecino;
typedef struct { int v[3]; Color color; Vector3 normal; } Cara;
typedef struct { unsigned char usos; signed char sentido; bool original; } Arista;

static Vertice nodos[MAX_NODOS];
static Cara caras[MAX_CARAS];
static Vecino vecinos[MAX_VECINOS];
static Arista aristas[MAX_NODOS][MAX_NODOS];
static int n_nodos, n_caras, n_vecinos;
static int rasgos[4];
static Vector3 inicio[4];
static Expresion expresion_actual = NEUTRO;
static float tiempo = 1.0f;
static Mesh malla;

// Desplazamientos de las comisuras y cejas sobre la malla original.
static const Vector3 gestos[4][4] = {
    [FELIZ]   = {{-.02f,.055f,0}, {.02f,.055f,0}, {0,.01f,0}, {0,.01f,0}},
    [ENOJADO] = {{.01f,-.02f,0}, {-.01f,-.02f,0}, {.015f,-.043f,.01f}, {-.015f,-.043f,.01f}},
    [TRISTE]  = {{0,-.05f,0}, {0,-.05f,0}, {0,.04f,0}, {0,.04f,0}}
};

static void registrar_arista(int a, int b)
{
    Arista *arista = a < b ? &aristas[a][b] : &aristas[b][a];
    arista->usos++;
    arista->sentido += a < b ? 1 : -1;
}

static bool agregar_cara(int a, int b, int c, Color color)
{
    if (n_caras == MAX_CARAS || a == b || a == c || b == c) return false;
    caras[n_caras++] = (Cara){{a, b, c}, color, {0, 0, 0}};
    registrar_arista(a, b);
    registrar_arista(b, c);
    registrar_arista(c, a);
    return true;
}

static bool agregar_vecino(int a, int b)
{
    if (n_vecinos == MAX_VECINOS) return false;
    vecinos[n_vecinos] = (Vecino){b, nodos[a].vecinos};
    nodos[a].vecinos = n_vecinos++;
    return true;
}

static int agregar_nodo(const char *nombre, Vector3 posicion, bool frente)
{
    if (n_nodos == MAX_NODOS) return -1;
    int i = n_nodos++;
    snprintf(nodos[i].nombre, sizeof(nodos[i].nombre), "%s", nombre);
    nodos[i].actual = nodos[i].base = posicion;
    nodos[i].uv = (Vector2){.5f + posicion.x * .9f, .5f - (posicion.y - .1f) * .9f};
    nodos[i].vecinos = -1;
    nodos[i].frente = frente;
    return i;
}

static Color color_region(int pintar, const char *region)
{
    if (pintar) return WHITE;
    if (!strcmp(region, "Labios")) return (Color){152, 54, 89, 255};
    if (!strcmp(region, "CejaIzq") || !strcmp(region, "CejaDer")) return (Color){67, 45, 79, 255};
    if (!strcmp(region, "OjoIzq") || !strcmp(region, "OjoDer")) return (Color){69, 48, 102, 255};
    return (Color){156, 105, 98, 255};
}

static bool leer_nodos(void)
{
    FILE *f = fopen("assets/rostro/rostro_nodos.txt", "r");
    if (!f) return false;
    int cantidad = 0;
    bool ok = fscanf(f, "%d", &cantidad) == 1 && cantidad > 0 && cantidad < MAX_NODOS;
    for (int i = 0; ok && i < cantidad; i++)
    {
        Vector3 p;
        char nombre[32];
        int id;
        ok = fscanf(f, "%d %31s %f %f %f", &id, nombre, &p.x, &p.y, &p.z) == 5
             && id == i && agregar_nodo(nombre, p, true) >= 0;
    }
    fclose(f);
    return ok;
}

static bool leer_caras(void)
{
    FILE *f = fopen("assets/rostro/rostro_triangulos.txt", "r");
    if (!f) return false;
    int cantidad = 0;
    bool ok = fscanf(f, "%d", &cantidad) == 1 && cantidad > 0 && cantidad < MAX_CARAS;
    for (int i = 0; ok && i < cantidad; i++)
    {
        int a, b, c, pintar;
        char region[32];
        ok = fscanf(f, "%d %d %d %d %31s", &a, &b, &c, &pintar, region) == 5 &&
             a >= 0 && b >= 0 && c >= 0 && a < n_nodos && b < n_nodos && c < n_nodos &&
             agregar_cara(a, b, c, color_region(pintar, region));
    }
    fclose(f);
    return ok;
}

static bool leer_conexiones(void)
{
    FILE *f = fopen("assets/rostro/rostro_conexiones.txt", "r");
    if (!f) return false;
    int cantidad = 0;
    bool ok = fscanf(f, "%d", &cantidad) == 1 && cantidad > 0 && cantidad <= MAX_VECINOS / 2;
    for (int i = 0; ok && i < cantidad; i++)
    {
        int a, b;
        if (fscanf(f, "%d %d", &a, &b) != 2 || a < 0 || b < 0 ||
            a >= n_nodos || b >= n_nodos || a == b)
        {
            ok = false;
            break;
        }
        if (a > b) { int temporal = a; a = b; b = temporal; }
        Arista *e = &aristas[a][b];
        ok = e->usos > 0 && !e->original && agregar_vecino(a, b) && agregar_vecino(b, a);
        e->original = ok;
    }
    fclose(f);
    return ok;
}

static bool cerrar_malla(void)
{
    int cantidad_frontal = n_nodos;
    int borde[MAX_NODOS][2];
    int copia[MAX_NODOS];
    int cantidad_borde = 0;

    for (int i = 0; i < cantidad_frontal; i++) copia[i] = -1;
    for (int a = 0; a < cantidad_frontal; a++)
        for (int b = a + 1; b < cantidad_frontal; b++)
        {
            Arista e = aristas[a][b];
            if (!e.usos) continue;
            if (!e.original || e.usos > 2 || (e.usos == 2 && e.sentido != 0)) return false;
            if (e.usos == 1)
            {
                if (cantidad_borde == MAX_NODOS) return false;
                int uno = e.sentido > 0 ? a : b;
                int dos = e.sentido > 0 ? b : a;
                borde[cantidad_borde][0] = uno;
                borde[cantidad_borde++][1] = dos;
                int extremos[] = {uno, dos};
                for (int i = 0; i < 2; i++)
                {
                    int j = extremos[i];
                    if (copia[j] >= 0) continue;
                    Vector3 p = nodos[j].base;
                    copia[j] = agregar_nodo("Casco", (Vector3){p.x*.88f, .1f+(p.y-.1f)*.9f, -.32f}, false);
                    if (copia[j] < 0) return false;
                }
            }
        }

    int centro = agregar_nodo("CascoCentro", (Vector3){0,.1f,-.48f}, false);
    if (cantidad_borde == 0 || centro < 0) return false;

    // Cada arista frontal queda compartida con un lateral. El anillo
    // posterior se cierra con un abanico de triangulos hacia el centro.
    Color casco = (Color){125, 77, 208, 255};
    for (int i = 0; i < cantidad_borde; i++)
    {
        int a = borde[i][0], b = borde[i][1];
        int atras_a = copia[a], atras_b = copia[b];
        if (!agregar_cara(b, a, atras_a, casco) ||
            !agregar_cara(b, atras_a, atras_b, casco) ||
            !agregar_cara(atras_b, atras_a, centro, casco)) return false;
    }

    int total_aristas = 0;
    for (int a = 0; a < n_nodos; a++)
        for (int b = a + 1; b < n_nodos; b++)
        {
            Arista e = aristas[a][b];
            if (!e.usos) continue;
            if (e.usos != 2 || e.sentido != 0) return false;
            if (!e.original && (!agregar_vecino(a, b) || !agregar_vecino(b, a))) return false;
            total_aristas++;
        }
    printf("Rostro cerrado: %d vertices, %d aristas, %d triangulos. Contorno original: %d.\n",
           n_nodos, total_aristas, n_caras, cantidad_borde);
    return true;
}

static void actualizar_malla(void)
{
    for (int i = 0; i < n_nodos; i++) nodos[i].normal = (Vector3){0};
    for (int i = 0; i < n_caras; i++)
    {
        Cara *c = &caras[i];
        Vector3 a = nodos[c->v[0]].actual;
        Vector3 b = nodos[c->v[1]].actual;
        Vector3 d = nodos[c->v[2]].actual;
        Vector3 cruz = Vector3CrossProduct(Vector3Subtract(b,a), Vector3Subtract(d,a));
        float doble_area = Vector3Length(cruz);
        c->normal = doble_area > 1e-8f ? Vector3Scale(cruz, 1/doble_area) : (Vector3){0,0,1};
        for (int j = 0; j < 3; j++)
        {
            Vertice *v = &nodos[c->v[j]];
            v->normal = Vector3Add(v->normal, Vector3Scale(c->normal, doble_area));
        }
    }
    for (int i = 0; i < n_nodos; i++)
    {
        Vector3 n = nodos[i].normal;
        nodos[i].normal = Vector3LengthSqr(n) > 1e-14f ?
            Vector3Normalize(n) : (Vector3){0,0,nodos[i].frente ? 1 : -1};
    }

    for (int i = 0; i < n_caras; i++)
        for (int j = 0; j < 3; j++)
        {
            int k = i*3 + j;
            Vertice v = nodos[caras[i].v[j]];
            memcpy(&malla.vertices[3*k], &v.actual, 3*sizeof(float));
            memcpy(&malla.normals[3*k], &v.normal, 3*sizeof(float));
        }

    if (malla.vboId)
    {
        int bytes = malla.vertexCount * 3 * (int)sizeof(float);
        UpdateMeshBuffer(malla, 0, malla.vertices, bytes, 0);
        UpdateMeshBuffer(malla, 2, malla.normals, bytes, 0);
    }
}

bool cargar_rostro(void)
{
    if (!leer_nodos() || !leer_caras() || !leer_conexiones() || !cerrar_malla()) return false;
    malla.vertexCount = n_caras * 3;
    malla.triangleCount = n_caras;
    unsigned nv = (unsigned)malla.vertexCount;
    malla.vertices = MemAlloc(nv * 3 * sizeof(float));
    malla.normals = MemAlloc(nv * 3 * sizeof(float));
    malla.texcoords = MemAlloc(nv * 2 * sizeof(float));
    malla.colors = MemAlloc(nv * 4);
    if (!malla.vertices || !malla.normals || !malla.texcoords || !malla.colors) return false;
    for (int i = 0; i < n_caras; i++)
        for (int j = 0; j < 3; j++)
        {
            int k = i*3 + j;
            Vector2 uv = nodos[caras[i].v[j]].uv;
            malla.texcoords[2*k] = uv.x;
            malla.texcoords[2*k+1] = uv.y;
            memcpy(&malla.colors[4*k], &caras[i].color, 4);
        }
    actualizar_malla();
    UploadMesh(&malla, true);
    if (!malla.vboId || !malla.vboId[0] || !malla.vboId[2]) return false;

    const char *nombres[] = {"Labios_8", "Labios_26", "CejaDer_4", "CejaIzq_4"};
    for (int j = 0; j < 4; j++)
    {
        rasgos[j] = -1;
        for (int i = 0; i < n_nodos; i++)
            if (!strcmp(nombres[j], nodos[i].nombre)) { rasgos[j] = i; break; }
        if (rasgos[j] < 0) return false;
    }
    return true;
}

void cambiar_expresion(Expresion expresion)
{
    if (expresion == expresion_actual) return;
    for (int j = 0; j < 4; j++) inicio[j] = nodos[rasgos[j]].actual;
    expresion_actual = expresion;
    tiempo = 0;
}

void animar_rostro(float dt)
{
    if (tiempo >= 1) return;
    tiempo = Clamp(tiempo + dt/.65f, 0, 1);
    float t = tiempo * tiempo * (3 - 2*tiempo);
    for (int j = 0; j < 4; j++)
    {
        Vertice *v = &nodos[rasgos[j]];
        v->actual = Vector3Lerp(inicio[j], Vector3Add(v->base, gestos[expresion_actual][j]), t);
    }
    actualizar_malla();
}

void dibujar_rostro(Material material)
{
    DrawMesh(malla, material, MatrixIdentity());
}

void dibujar_grafo_rostro(void)
{
    for (int i = 0; i < n_nodos; i++)
        for (int j = nodos[i].vecinos; j >= 0; j = vecinos[j].siguiente)
        {
            int k = vecinos[j].destino;
            if (k <= i) continue;
            Vector3 a = Vector3Add(nodos[i].actual, Vector3Scale(nodos[i].normal,.006f));
            Vector3 b = Vector3Add(nodos[k].actual, Vector3Scale(nodos[k].normal,.006f));
            // DrawLine3D ya aplica la transformacion del personaje.
            DrawLine3D(a, b, (Color){38,17,66,255});
        }
}

void liberar_rostro(void)
{
    UnloadMesh(malla);
    malla = (Mesh){0};
}
