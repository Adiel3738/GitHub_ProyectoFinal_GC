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
    Vector2 coordenada_textura;
    int vecinos;
    bool frente;
} Vertice;

typedef struct { int destino, siguiente; } Vecino;
typedef struct { int vertices[3]; Color color; Vector3 normal; } Cara;
typedef struct { unsigned char usos; signed char sentido; bool original; } Arista;

static Vertice nodos[MAX_NODOS];
static Cara caras[MAX_CARAS];
static Vecino vecinos[MAX_VECINOS];
static Arista aristas[MAX_NODOS][MAX_NODOS];
static int cantidad_nodos, cantidad_caras, cantidad_vecinos;
enum { CANTIDAD_RASGOS = 4 };
static int rasgos[CANTIDAD_RASGOS];
static Vector3 inicio_expresion[CANTIDAD_RASGOS];
static Expresion expresion_actual = NEUTRO;
static float tiempo = 1.0f;
static Mesh malla;

// Desplazamientos de las comisuras y cejas sobre la malla original.
static const Vector3 gestos[4][CANTIDAD_RASGOS] = {
    [FELIZ]   = {{-.02f,.055f,0}, {.02f,.055f,0}, {0,.01f,0}, {0,.01f,0}},
    [ENOJADO] = {{.01f,-.02f,0}, {-.01f,-.02f,0}, {.015f,-.043f,.01f}, {-.015f,-.043f,.01f}},
    [TRISTE]  = {{0,-.05f,0}, {0,-.05f,0}, {0,.04f,0}, {0,.04f,0}}
};

// Cuenta cuÃ¡ntas caras usan esta arista y en quÃ© sentido.
static void registrar_arista(int origen, int destino)
{
    Arista *arista = origen < destino ? &aristas[origen][destino] : &aristas[destino][origen];
    arista->usos++;
    arista->sentido += origen < destino ? 1 : -1;
}

// Guarda un triÃ¡ngulo formado por tres vÃ©rtices y registra sus tres aristas.
static bool agregar_cara(int primero, int segundo, int tercero, Color color)
{
    if (cantidad_caras == MAX_CARAS || primero == segundo || primero == tercero || segundo == tercero) return false;
    caras[cantidad_caras++] = (Cara){{primero, segundo, tercero}, color, {0, 0, 0}};
    registrar_arista(primero, segundo);
    registrar_arista(segundo, tercero);
    registrar_arista(tercero, primero);
    return true;
}

// Agrega una conexiÃ³n del grafo en la lista de vecinos de un vÃ©rtice.
static bool agregar_vecino(int origen, int destino)
{
    if (cantidad_vecinos == MAX_VECINOS) return false;
    vecinos[cantidad_vecinos] = (Vecino){destino, nodos[origen].vecinos};
    nodos[origen].vecinos = cantidad_vecinos++;
    return true;
}

// Guarda la posiciÃ³n inicial de un vÃ©rtice y calcula dÃ³nde leer su textura.
static int agregar_nodo(const char *nombre, Vector3 posicion, bool frente)
{
    if (cantidad_nodos == MAX_NODOS) return -1;
    int i = cantidad_nodos++;
    snprintf(nodos[i].nombre, sizeof(nodos[i].nombre), "%s", nombre);
    nodos[i].actual = nodos[i].base = posicion;
    nodos[i].coordenada_textura = (Vector2){.5f + posicion.x * .9f, .5f - (posicion.y - .1f) * .9f};
    nodos[i].vecinos = -1;
    nodos[i].frente = frente;
    return i;
}

// Da color a detalles como los labios, ojos y cejas.
static Color color_region(int pintar, const char *region)
{
    if (pintar) return WHITE;
    if (!strcmp(region, "Labios")) return (Color){152, 54, 89, 255};
    if (!strcmp(region, "CejaIzq") || !strcmp(region, "CejaDer")) return (Color){67, 45, 79, 255};
    if (!strcmp(region, "OjoIzq") || !strcmp(region, "OjoDer")) return (Color){69, 48, 102, 255};
    return (Color){156, 105, 98, 255};
}

// Carga los nombres y posiciones XYZ del rostro de las fases anteriores.
static bool leer_nodos(void)
{
    FILE *archivo = fopen("assets/rostro/rostro_nodos.txt", "r");
    if (!archivo) return false;
    int cantidad = 0;
    bool valido = fscanf(archivo, "%d", &cantidad) == 1 && cantidad > 0 && cantidad < MAX_NODOS;
    for (int i = 0; valido && i < cantidad; i++)
    {
        Vector3 posicion;
        char nombre[32];
        int indice;
        valido = fscanf(archivo, "%d %31s %f %f %f", &indice, nombre, &posicion.x, &posicion.y, &posicion.z) == 5
             && indice == i && agregar_nodo(nombre, posicion, true) >= 0;
    }
    fclose(archivo);
    return valido;
}

// Carga los Ã­ndices de las tres esquinas de cada triÃ¡ngulo frontal.
static bool leer_caras(void)
{
    FILE *archivo = fopen("assets/rostro/rostro_triangulos.txt", "r");
    if (!archivo) return false;
    int cantidad = 0;
    bool valido = fscanf(archivo, "%d", &cantidad) == 1 && cantidad > 0 && cantidad < MAX_CARAS;
    for (int i = 0; valido && i < cantidad; i++)
    {
        int primero, segundo, tercero, pintar;
        char region[32];
        valido = fscanf(archivo, "%d %d %d %d %31s", &primero, &segundo, &tercero, &pintar, region) == 5 &&
             primero >= 0 && segundo >= 0 && tercero >= 0 && primero < cantidad_nodos && segundo < cantidad_nodos && tercero < cantidad_nodos &&
             agregar_cara(primero, segundo, tercero, color_region(pintar, region));
    }
    fclose(archivo);
    return valido;
}

// Carga los vecinos del grafo original y comprueba que formen parte de la malla.
static bool leer_conexiones(void)
{
    FILE *archivo = fopen("assets/rostro/rostro_conexiones.txt", "r");
    if (!archivo) return false;
    int cantidad = 0;
    bool valido = fscanf(archivo, "%d", &cantidad) == 1 && cantidad > 0 && cantidad <= MAX_VECINOS / 2;
    for (int i = 0; valido && i < cantidad; i++)
    {
        int primero, segundo;
        if (fscanf(archivo, "%d %d", &primero, &segundo) != 2 || primero < 0 || segundo < 0 ||
            primero >= cantidad_nodos || segundo >= cantidad_nodos || primero == segundo)
        {
            valido = false;
            break;
        }
        if (primero > segundo) { int temporal = primero; primero = segundo; segundo = temporal; }
        Arista *arista = &aristas[primero][segundo];
        valido = arista->usos > 0 && !arista->original && agregar_vecino(primero, segundo) && agregar_vecino(segundo, primero);
        arista->original = valido;
    }
    fclose(archivo);
    return valido;
}

typedef struct {
    int primero;
    int segundo;
} Borde;

// En la cara frontal, los pares usados una sola vez pertenecen al contorno.
static int buscar_borde(Borde borde[])
{
    int cantidad_borde = 0;
    for (int primero = 0; primero < cantidad_nodos; primero++)
    {
        for (int segundo = primero + 1; segundo < cantidad_nodos; segundo++)
        {
            Arista arista = aristas[primero][segundo];
            if (arista.usos == 0)
                continue;
            if (!arista.original || arista.usos > 2 || (arista.usos == 2 && arista.sentido != 0))
                return -1;
            if (arista.usos == 1)
            {
                if (cantidad_borde == MAX_NODOS)
                    return -1;
                // El orden de los extremos indica hacia dÃ³nde mira el triÃ¡ngulo.
                Borde lado = arista.sentido > 0 ? (Borde){primero, segundo} : (Borde){segundo, primero};
                borde[cantidad_borde] = lado;
                cantidad_borde++;
            }
        }
    }
    return cantidad_borde;
}

// Crea una copia mÃ¡s atrÃ¡s (Z negativa) de cada vÃ©rtice del borde.
static int nodo_del_casco(int original, int copia[])
{
    if (copia[original] < 0)
    {
        Vector3 punto = nodos[original].base;
        Vector3 atras = {punto.x * .88f, .1f + (punto.y - .1f) * .9f, -.32f};
        copia[original] = agregar_nodo("Casco", atras, false);
    }
    return copia[original];
}

// Una malla cerrada comparte cada arista entre dos caras con sentidos opuestos.
static int validar_cierre(void)
{
    int total_aristas = 0;
    for (int primero = 0; primero < cantidad_nodos; primero++)
    {
        for (int segundo = primero + 1; segundo < cantidad_nodos; segundo++)
        {
            Arista arista = aristas[primero][segundo];
            if (arista.usos == 0)
                continue;
            if (arista.usos != 2 || arista.sentido != 0)
                return -1;
            if (!arista.original && (!agregar_vecino(primero, segundo) || !agregar_vecino(segundo, primero)))
                return -1;
            total_aristas++;
        }
    }
    return total_aristas;
}

// Une el borde frontal con el casco y cierra atrÃ¡s con un abanico de triÃ¡ngulos.
static bool cerrar_malla(void)
{
    Borde borde[MAX_NODOS];
    int cantidad_borde = buscar_borde(borde);
    if (cantidad_borde <= 0)
        return false;

    int copia[MAX_NODOS];
    for (int i = 0; i < cantidad_nodos; i++)
        copia[i] = -1;
    for (int i = 0; i < cantidad_borde; i++)
    {
        if (nodo_del_casco(borde[i].primero, copia) < 0 || nodo_del_casco(borde[i].segundo, copia) < 0)
            return false;
    }

    int centro = agregar_nodo("CascoCentro", (Vector3){0, .1f, -.48f}, false);
    if (centro < 0)
        return false;

    Color casco = {125, 77, 208, 255};
    for (int i = 0; i < cantidad_borde; i++)
    {
        int primero = borde[i].primero;
        int segundo = borde[i].segundo;
        int atras_primero = copia[primero];
        int atras_segundo = copia[segundo];
        // Dos triÃ¡ngulos cubren el lateral y uno cubre una parte de atrÃ¡s.
        if (!agregar_cara(segundo, primero, atras_primero, casco) ||
            !agregar_cara(segundo, atras_primero, atras_segundo, casco) ||
            !agregar_cara(atras_segundo, atras_primero, centro, casco))
            return false;
    }

    int total_aristas = validar_cierre();
    if (total_aristas < 0)
        return false;

    printf("Rostro cerrado: %d vertices, %d aristas, %d triangulos. Contorno original: %d.\n",
           cantidad_nodos, total_aristas, cantidad_caras, cantidad_borde);
    return true;
}

// Recalcula la normal de cada cara y suaviza al combinar las normales de sus vÃ©rtices.
static void calcular_normales(void)
{
    for (int i = 0; i < cantidad_nodos; i++)
        nodos[i].normal = (Vector3){0};

    for (int i = 0; i < cantidad_caras; i++)
    {
        Cara *cara = &caras[i];
        Vector3 primero = nodos[cara->vertices[0]].actual;
        Vector3 segundo = nodos[cara->vertices[1]].actual;
        Vector3 tercero = nodos[cara->vertices[2]].actual;
        Vector3 lado_uno = Vector3Subtract(segundo, primero);
        Vector3 lado_dos = Vector3Subtract(tercero, primero);
        Vector3 perpendicular = Vector3CrossProduct(lado_uno, lado_dos);
        float doble_area = Vector3Length(perpendicular);

        // Dividir entre su longitud da una normal unitaria.
        cara->normal = doble_area > 1e-8f ? Vector3Scale(perpendicular, 1 / doble_area) : (Vector3){0, 0, 1};
        for (int j = 0; j < 3; j++)
        {
            Vertice *vertice = &nodos[cara->vertices[j]];
            vertice->normal = Vector3Add(vertice->normal, Vector3Scale(cara->normal, doble_area));
        }
    }
    for (int i = 0; i < cantidad_nodos; i++)
    {
        Vector3 normal = nodos[i].normal;
        nodos[i].normal = Vector3LengthSqr(normal) > 1e-14f ?
            Vector3Normalize(normal) : (Vector3){0, 0, nodos[i].frente ? 1 : -1};
    }
}

// Copia las posiciones y normales al arreglo que raylib dibuja en pantalla.
static void actualizar_malla(void)
{
    calcular_normales();
    for (int i = 0; i < cantidad_caras; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            int indice = i * 3 + j;
            Vertice vertice = nodos[caras[i].vertices[j]];
            memcpy(&malla.vertices[3 * indice], &vertice.actual, 3 * sizeof(float));
            memcpy(&malla.normals[3 * indice], &vertice.normal, 3 * sizeof(float));
        }
    }

    if (malla.vboId)
    {
        // Los canales 0 y 2 son las posiciones y las normales de la malla.
        int bytes = malla.vertexCount * 3 * (int)sizeof(float);
        UpdateMeshBuffer(malla, 0, malla.vertices, bytes, 0);
        UpdateMeshBuffer(malla, 2, malla.normals, bytes, 0);
    }
}

// Lee el modelo, lo cierra, prepara la malla de raylib y ubica las cejas y labios.
bool cargar_rostro(void)
{
    if (!leer_nodos() || !leer_caras() || !leer_conexiones() || !cerrar_malla()) return false;
    malla.vertexCount = cantidad_caras * 3;
    malla.triangleCount = cantidad_caras;
    unsigned cantidad_vertices = (unsigned)malla.vertexCount;
    malla.vertices = MemAlloc(cantidad_vertices * 3 * sizeof(float));
    malla.normals = MemAlloc(cantidad_vertices * 3 * sizeof(float));
    malla.texcoords = MemAlloc(cantidad_vertices * 2 * sizeof(float));
    malla.colors = MemAlloc(cantidad_vertices * 4);
    if (!malla.vertices || !malla.normals || !malla.texcoords || !malla.colors) return false;
    for (int i = 0; i < cantidad_caras; i++)
        for (int j = 0; j < 3; j++)
        {
            int indice = i*3 + j;
            Vector2 coordenada_textura = nodos[caras[i].vertices[j]].coordenada_textura;
            malla.texcoords[2*indice] = coordenada_textura.x;
            malla.texcoords[2*indice+1] = coordenada_textura.y;
            memcpy(&malla.colors[4*indice], &caras[i].color, 4);
        }
    actualizar_malla();
    UploadMesh(&malla, true);
    if (!malla.vboId || !malla.vboId[0] || !malla.vboId[2]) return false;

    const char *nombres[] = {"Labios_8", "Labios_26", "CejaDer_4", "CejaIzq_4"};
    for (int j = 0; j < CANTIDAD_RASGOS; j++)
    {
        rasgos[j] = -1;
        for (int i = 0; i < cantidad_nodos; i++)
            if (!strcmp(nombres[j], nodos[i].nombre)) { rasgos[j] = i; break; }
        if (rasgos[j] < 0) return false;
    }
    return true;
}

// Guarda la expresiÃ³n que vemos como punto de partida para la siguiente.
void cambiar_expresion(Expresion expresion)
{
    if (expresion == expresion_actual) return;
    for (int j = 0; j < CANTIDAD_RASGOS; j++) inicio_expresion[j] = nodos[rasgos[j]].actual;
    expresion_actual = expresion;
    tiempo = 0;
}

// Mueve los vÃ©rtices del gesto poco a poco y recalcula sus normales.
void animar_rostro(float segundos)
{
    if (tiempo >= 1) return;
    tiempo = Clamp(tiempo + segundos/.65f, 0, 1);
    float mezcla = tiempo * tiempo * (3 - 2*tiempo);
    for (int j = 0; j < CANTIDAD_RASGOS; j++)
    {
        Vertice *vertice = &nodos[rasgos[j]];
        vertice->actual = Vector3Lerp(inicio_expresion[j], Vector3Add(vertice->base, gestos[expresion_actual][j]), mezcla);
    }
    actualizar_malla();
}

// Pinta la malla con la textura y el material de la cara.
void dibujar_rostro(Material material)
{
    DrawMesh(malla, material, MatrixIdentity());
}

// Dibuja una lÃ­nea entre cada par de vecinos del grafo.
void dibujar_grafo_rostro(void)
{
    for (int i = 0; i < cantidad_nodos; i++)
        for (int j = nodos[i].vecinos; j >= 0; j = vecinos[j].siguiente)
        {
            int indice_vecino = vecinos[j].destino;
            if (indice_vecino <= i) continue;
            Vector3 origen = Vector3Add(nodos[i].actual, Vector3Scale(nodos[i].normal,.006f));
            Vector3 destino = Vector3Add(nodos[indice_vecino].actual, Vector3Scale(nodos[indice_vecino].normal,.006f));
            // DrawLine3D ya aplica la transformacion del personaje.
            DrawLine3D(origen, destino, (Color){38,17,66,255});
        }
}

// Libera la malla facial de la memoria grÃ¡fica.
void liberar_rostro(void)
{
    UnloadMesh(malla);
    malla = (Mesh){0};
}