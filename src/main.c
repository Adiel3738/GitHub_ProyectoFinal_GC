#include "rostro.h"
#include <raymath.h>
#include <stdio.h>
#include <string.h>

//Traducido de Open Gl a Raylib con Gemini


//definimos Limites de almacenamiento
#define MAX_NODOS 256
#define MAX_CARAS 600
#define MAX_VECINOS (MAX_CARAS * 3)

//Estructura del vertice
typedef struct {
    char nombre[32];
    Vector3 base, actual, normal;
    Vector2 coordenada_textura;
    int vecinos;
    bool frente;
} Vertice;

//estructuras del grafo y la malla
typedef struct { int destino, siguiente; } Vecino;
typedef struct { int vertices[3]; Color color; Vector3 normal; } Cara;
typedef struct { unsigned char usos; signed char sentido; bool original; } Arista;

//arreglos de la malla y el grafo
static Vertice nodos[MAX_NODOS];
static Cara caras[MAX_CARAS];
static Vecino vecinos[MAX_VECINOS];
static Arista aristas[MAX_NODOS][MAX_NODOS];
static int cantidad_nodos, cantidad_caras, cantidad_vecinos;

//control de las expresiones faciales
enum { CANTIDAD_RASGOS = 4 };
static int rasgos[CANTIDAD_RASGOS];
static Vector3 inicio_expresion[CANTIDAD_RASGOS];

//estado de la animacion y malla
static Expresion expresion_actual = NEUTRO;
static float tiempo = 1.0f;
static Mesh malla;

//Emociones 
static const Vector3 gestos[4][CANTIDAD_RASGOS] = {
    [FELIZ]   = {{-.02f,.055f,0}, {.02f,.055f,0}, {0,.01f,0}, {0,.01f,0}},
    [ENOJADO] = {{.01f,-.02f,0}, {-.01f,-.02f,0}, {.015f,-.043f,.01f}, {-.015f,-.043f,.01f}},
    [TRISTE]  = {{0,-.05f,0}, {0,-.05f,0}, {0,.04f,0}, {0,.04f,0}}
};


// Registra cuantos triangulos comparten una arista y en que sentido la recorren.
static void registrar_arista(int origen, int destino)
{
    Arista *arista = origen < destino ? &aristas[origen][destino] : &aristas[destino][origen];
    arista->usos++;
    arista->sentido += origen < destino ? 1 : -1;
}


// Agregamos un triangulo con sus 3 vertices y guardamos sus aristas.
static bool agregar_cara(int primero, int segundo, int tercero, Color color)
{
    //revisamos que haya espacio y que los vertices sean diferentes.
    if (cantidad_caras == MAX_CARAS || primero == segundo || primero == tercero || segundo == tercero) return false;
    //Guardamos el triangulo
    caras[cantidad_caras++] = (Cara){{primero, segundo, tercero}, color, {0, 0, 0}};
    //Guardamos las conexiones que forman los lados del triangulo.
    registrar_arista(primero, segundo);
    registrar_arista(segundo, tercero);
    registrar_arista(tercero, primero);
    return true;
}

 //Agrega una conexion del grafo en la lista de vecinos de un vertice
static bool agregar_vecino(int origen, int destino)
{
    // Revisamos que todavia haya espacio para guardar otro vecino.
    if (cantidad_vecinos == MAX_VECINOS) return false;
    
    // Guardamos el nuevo vecino y lo enlazamos con el anterior.
    vecinos[cantidad_vecinos] = (Vecino){destino, nodos[origen].vecinos};
    
    // Dejamos el nuevo vecino al inicio y aumentamos el contador.
    nodos[origen].vecinos = cantidad_vecinos++;
    return true;
}

// Guarda la posicion inicial de un vertice y calcula donde leer su textura.
static int agregar_nodo(const char *nombre, Vector3 posicion, bool frente)
{
    //Revisamos que haya espacio
    if (cantidad_nodos == MAX_NODOS) return -1;
    int i = cantidad_nodos++;
    
    // Guardamos el nombre y la posicion original del vertice.
    snprintf(nodos[i].nombre, sizeof(nodos[i].nombre), "%s", nombre);
    nodos[i].actual = nodos[i].base = posicion;
    
    // Calculamos las coordenadas UV para colocar la textura del rostro.
    nodos[i].coordenada_textura = (Vector2){.5f + posicion.x * .9f, .5f - (posicion.y - .1f) * .9f};
    
    // El nodo empieza sin vecinos y guardamos si pertenece al frente.
    nodos[i].vecinos = -1;
    nodos[i].frente = frente;
    return i;
}



// da color a detalles como los labios, ojos y cejas.
static Color color_region(int pintar, const char *region)
{
    // Si pintar esta activo usamos blanco como color base.
    if (pintar) return WHITE;

    //Asignamos el color de cada region
    if (!strcmp(region, "Labios")) return (Color){152, 54, 89, 255};
    if (!strcmp(region, "CejaIzq") || !strcmp(region, "CejaDer")) return (Color){67, 45, 79, 255};
    if (!strcmp(region, "OjoIzq") || !strcmp(region, "OjoDer")) return (Color){69, 48, 102, 255};
    
    //Color base para las demas regiones del rostro.
    return (Color){156, 105, 98, 255};
}

// Carga los nombres y posiciones XYZ del rostro de las fases anteriores.
static bool leer_nodos(void)
{
    // Abrimos el archivo donde tenemos guardados los vertices del rostro.
    FILE *archivo = fopen("assets/rostro/rostro_nodos.txt", "r");
    if (!archivo) return false;

    //Leemos cuantos vertices contiene el archivo y validamos la cantidad.
    int cantidad = 0;
    bool valido = fscanf(archivo, "%d", &cantidad) == 1 && cantidad > 0 && cantidad < MAX_NODOS;
    
    // Recorremos el archivo mientras los datos sean validos.
    for (int i = 0; valido && i < cantidad; i++)
    {
        Vector3 posicion;
        char nombre[32];
        int indice;
        // Leemos el indice, nombre y coordenadas XYZ de cada vertice.
        valido = fscanf(archivo, "%d %31s %f %f %f", &indice, nombre, &posicion.x, &posicion.y, &posicion.z) == 5
             && indice == i && agregar_nodo(nombre, posicion, true) >= 0;
    }
    // Cerramos el archivo y devolvemos si la carga fue correcta.
    fclose(archivo);
    return valido;
}

// Carga los indices de las tres esquinas de cada triangulo frontal.
static bool leer_caras(void)
{
    // Abrimos el archivo donde tenemos guardados los triangulos del rostro.
    FILE *archivo = fopen("assets/rostro/rostro_triangulos.txt", "r");
    if (!archivo) return false;
    // Obtenemos la cantidad de triangulos y revisamos que sea valida.
    int cantidad = 0;
    bool valido = fscanf(archivo, "%d", &cantidad) == 1 && cantidad > 0 && cantidad < MAX_CARAS;

    //Recorremos y leemos los triángulos
    for (int i = 0; valido && i < cantidad; i++)
    {
        int primero, segundo, tercero, pintar;
        char region[32];
        valido = fscanf(archivo, "%d %d %d %d %31s", &primero, &segundo, &tercero, &pintar, region) == 5 &&


            // Revisamos que los 3 vertices del triangulo existan.
             primero >= 0 && segundo >= 0 && tercero >= 0 && primero < cantidad_nodos && segundo < cantidad_nodos && tercero < cantidad_nodos &&
             
             // Agregamos la cara y le damos su color dependiendo de la region.
             agregar_cara(primero, segundo, tercero, color_region(pintar, region));
    }
    //Cerramos el archivo
    fclose(archivo);
    return valido;
}


// Carga los vecinos del grafo original y comprueba que formen parte de la malla.
static bool leer_conexiones(void)
{
    // Abrimos el archivo donde guardamos las conexiones entre vertices.
    FILE *archivo = fopen("assets/rostro/rostro_conexiones.txt", "r");
    if (!archivo) return false;

    //Leemos la cantidad de conexiones
    int cantidad = 0;
    bool valido = fscanf(archivo, "%d", &cantidad) == 1 && cantidad > 0 && cantidad <= MAX_VECINOS / 2;
    for (int i = 0; valido && i < cantidad; i++)
    {
        int primero, segundo;
        // Revisamos que los vertices de la conexion existan y sean diferentes.
        if (fscanf(archivo, "%d %d", &primero, &segundo) != 2 || primero < 0 || segundo < 0 ||
            primero >= cantidad_nodos || segundo >= cantidad_nodos || primero == segundo)
        {
            valido = false;
            break;
        }

        //Dejamos primero el indice menor para buscar la arista.
        if (primero > segundo) { int temporal = primero; primero = segundo; segundo = temporal; }


        Arista *arista = &aristas[primero][segundo];
        
        //Revisamos que la arista exista y agregamos la conexion en ambos sentidos.
        valido = arista->usos > 0 && !arista->original && agregar_vecino(primero, segundo) && agregar_vecino(segundo, primero);
        arista->original = valido;
    }

    //cerramos el archivo 
    fclose(archivo);
    return valido;
}

// Guarda los dos vertices que forman una arista del contorno del rostro.
typedef struct {
    int primero;
    int segundo;
} Borde;

// En la cara frontal, los pares usados una sola vez pertenecen al contorno.
static int buscar_borde(Borde borde[])
{
    // Recorremos todas las posibles conexiones entre los vertices.
    int cantidad_borde = 0;


    for (int primero = 0; primero < cantidad_nodos; primero++)
    {
        for (int segundo = primero + 1; segundo < cantidad_nodos; segundo++)
        {
            //ignoramos las aristas que no existen
            Arista arista = aristas[primero][segundo];
            if (arista.usos == 0)
                continue;

            //validamos que la arista sea correcta
            if (!arista.original || arista.usos > 2 || (arista.usos == 2 && arista.sentido != 0))
                return -1;

            //identificamos las aristas del contorno
            if (arista.usos == 1)
            {
                if (cantidad_borde == MAX_NODOS)
                    return -1;

                // Guardamos los vertices del borde respetando el sentido de la arista.
                Borde lado = arista.sentido > 0 ? (Borde){primero, segundo} : (Borde){segundo, primero};
                borde[cantidad_borde] = lado;
                cantidad_borde++;
            }
        }
    }
    //devolvemos la cantidad de bordes
    return cantidad_borde;
}

// crea un nuevo vertice en la parte trasera de la cabeza a partir de un vértice del contorno frontal.
static int nodo_del_casco(int original, int copia[])
{
    // Revisamos si ya creamos una copia de este vertice.
    if (copia[original] < 0)
    {
        //Obtenemos la posición original
        Vector3 punto = nodos[original].base;

        //Calculamos la posicion trasera
        Vector3 atras = {punto.x * .88f, .1f + (punto.y - .1f) * .9f, -.32f};
       
        // Agregamos el vertice del casco y guardamos su indice
        copia[original] = agregar_nodo("Casco", atras, false);
    }

    //Devolvemos el indice
    return copia[original];
}

// Una malla cerrada comparte cada arista entre dos caras con sentidos opuestos.
static int validar_cierre(void)
{
    // Contador de todas las aristas de la malla.
    int total_aristas = 0;

    // Recorremos las conexiones entre los vertices.
    for (int primero = 0; primero < cantidad_nodos; primero++)
    {
        for (int segundo = primero + 1; segundo < cantidad_nodos; segundo++)
        {
            Arista arista = aristas[primero][segundo];

            // Si ningun triangulo usa esta arista, pasamos a la siguiente.
            if (arista.usos == 0)
                continue;

            // Revisamos que la arista tenga 2 caras con sentidos opuestos.
            if (arista.usos != 2 || arista.sentido != 0)
                return -1;

            // Si es una arista nueva, la agregamos al grafo en ambos sentidos.
            if (!arista.original && (!agregar_vecino(primero, segundo) ||
                                     !agregar_vecino(segundo, primero)))
                return -1;

            // Aumentamos la cantidad de aristas validas.
            total_aristas++;
        }
    }

    return total_aristas;
}

// Une el borde frontal con el casco y cierra atrs con un abanico de triangulos.
static bool cerrar_malla(void)
{
    // Buscamos todas las aristas que forman el borde del rostro.
    Borde borde[MAX_NODOS];
    int cantidad_borde = buscar_borde(borde);
    if (cantidad_borde <= 0)
        return false;

    // inicializamos el arreglo que guarda las copias de los vertices.
    int copia[MAX_NODOS];
    for (int i = 0; i < cantidad_nodos; i++)
        copia[i] = -1;

    // Creamos las copias de los vertices que forman el contorno.
    for (int i = 0; i < cantidad_borde; i++)
    {
        if (nodo_del_casco(borde[i].primero, copia) < 0 || nodo_del_casco(borde[i].segundo, copia) < 0)
            return false;
    }

    // Creamos un vertice central para terminar de cerrar el casco.
    int centro = agregar_nodo("CascoCentro", (Vector3){0, .1f, -.48f}, false);
    if (centro < 0)
        return false;

    //Definimos el color del casco
    Color casco = {125, 77, 208, 255};
    for (int i = 0; i < cantidad_borde; i++)
    {
        //Obtenemos los vertices que vamos a conectar
        int primero = borde[i].primero;
        int segundo = borde[i].segundo;
        int atras_primero = copia[primero];
        int atras_segundo = copia[segundo];
        // Creamos dos triangulos laterales y uno para cerrar la parte trasera.
        if (!agregar_cara(segundo, primero, atras_primero, casco) ||
            !agregar_cara(segundo, atras_primero, atras_segundo, casco) ||
            !agregar_cara(atras_segundo, atras_primero, centro, casco))
            return false;
    }

    // Revisamos que la cabeza haya quedado cerrada correctamente.
    int total_aristas = validar_cierre();


    if (total_aristas < 0)
        return false;

    // Mostramos la cantidad de vertices, aristas y triangulos de la cabeza.
    printf("Rostro cerrado: %d vertices, %d aristas, %d triangulos. Contorno original: %d.\n",
           cantidad_nodos, total_aristas, cantidad_caras, cantidad_borde);
    
    //Confirmamos que todo salio correctamente
    return true;
}

// Recalcula la normal de cada cara y suaviza al combinar las normales de sus vertices.
static void calcular_normales(void)
{
    // Reiniciamos las normales antes de volver a calcularlas.
    for (int i = 0; i < cantidad_nodos; i++)
        nodos[i].normal = (Vector3){0};

    for (int i = 0; i < cantidad_caras; i++)
    {   
        //Obtenemos los tres vértices del triángulo
        Cara *cara = &caras[i];
        Vector3 primero = nodos[cara->vertices[0]].actual;
        Vector3 segundo = nodos[cara->vertices[1]].actual;
        Vector3 tercero = nodos[cara->vertices[2]].actual;

        // Obtenemos dos lados del triangulo.
        Vector3 lado_uno = Vector3Subtract(segundo, primero);
        Vector3 lado_dos = Vector3Subtract(tercero, primero);

        // Calculamos un vector perpendicular a la cara.
        Vector3 perpendicular = Vector3CrossProduct(lado_uno, lado_dos);
        float doble_area = Vector3Length(perpendicular);

        //Normalizamos la cara
        cara->normal = doble_area > 1e-8f ? Vector3Scale(perpendicular, 1 / doble_area) : (Vector3){0, 0, 1};
        
        // Sumamos a cada vertice la normal de la cara tomando en cuenta su area.
        for (int j = 0; j < 3; j++)
        {
            Vertice *vertice = &nodos[cara->vertices[j]];
            vertice->normal = Vector3Add(vertice->normal, Vector3Scale(cara->normal, doble_area));
        }

    // Normalizamos los vertices para suavizar la iluminacion del rostro.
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
    //Recalculamos las normales
    calcular_normales();
    // Recorremos cada triangulo y sus 3 vertices.
    for (int i = 0; i < cantidad_caras; i++)
    {
        for (int j = 0; j < 3; j++)
        {
            int indice = i * 3 + j;
            Vertice vertice = nodos[caras[i].vertices[j]];
            
            // Copiamos las coordenadas XYZ y las normales a la malla.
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
    // Cargamos los datos del rostro y cerramos la cabeza.
    if (!leer_nodos() || !leer_caras() || !leer_conexiones() || !cerrar_malla()) return false;
    
    //Definimos el tamaño de la malla
    malla.vertexCount = cantidad_caras * 3;
    malla.triangleCount = cantidad_caras;
    unsigned cantidad_vertices = (unsigned)malla.vertexCount;
    
    // Reservamos memoria para las coordenadas, normales, texturas y colores.
    malla.vertices = MemAlloc(cantidad_vertices * 3 * sizeof(float));
    malla.normals = MemAlloc(cantidad_vertices * 3 * sizeof(float));
    malla.texcoords = MemAlloc(cantidad_vertices * 2 * sizeof(float));
    malla.colors = MemAlloc(cantidad_vertices * 4);
    
    //Comprobamos que todas las reservas de memoria se hayan realizado correctamente.
    if (!malla.vertices || !malla.normals || !malla.texcoords || !malla.colors) return false;
    
    //Guardamos las coordenadas de textura y los colores
    for (int i = 0; i < cantidad_caras; i++)
        for (int j = 0; j < 3; j++)
        {
            int indice = i*3 + j;
            Vector2 coordenada_textura = nodos[caras[i].vertices[j]].coordenada_textura;
            malla.texcoords[2*indice] = coordenada_textura.x;
            malla.texcoords[2*indice+1] = coordenada_textura.y;
            memcpy(&malla.colors[4*indice], &caras[i].color, 4);
        }

    // Actualizamos la geometria y enviamos la malla a la tarjeta grafica.
    actualizar_malla();
    UploadMesh(&malla, true);

    //Verificamos que existan los buffers de posiciones y normales.
    if (!malla.vboId || !malla.vboId[0] || !malla.vboId[2]) return false;

    //Localizamos los vértices de las expresiones
    const char *nombres[] = {"Labios_8", "Labios_26", "CejaDer_4", "CejaIzq_4"};
    
    // Buscamos los vertices que vamos a utilizar para las expresiones.
    for (int j = 0; j < CANTIDAD_RASGOS; j++)
    {
        rasgos[j] = -1;
        for (int i = 0; i < cantidad_nodos; i++)
            if (!strcmp(nombres[j], nodos[i].nombre)) { rasgos[j] = i; break; }
        if (rasgos[j] < 0) return false;
    }
    //confirmar la carga
    return true;
}

// Guarda la expresion que vemos como punto de partida para la siguiente.
void cambiar_expresion(Expresion expresion)
{   
    // Si ya tenemos esa expresion, salimos de la funcion.
    if (expresion == expresion_actual) return;
    
    //Guardamos la posicion actual de los vertices de la boca y cejas.
    for (int j = 0; j < CANTIDAD_RASGOS; j++) inicio_expresion[j] = nodos[rasgos[j]].actual;
    
    //Seleccionamos la nueva expresión
    expresion_actual = expresion;

    //reiniciamos la animacion
    tiempo = 0;
}

// Mueve los vertices del gesto poco a poco y recalcula sus normales.
void animar_rostro(float segundos)
{   
    // Si la animacion ya termino, salimos de la funcion.
    if (tiempo >= 1) return;

    // Aumentamos el progreso de la animacion, que dura 0.65 segundos.
    tiempo = Clamp(tiempo + segundos/.65f, 0, 1);

    // Suavizamos el inicio y el final del movimiento.
    float mezcla = tiempo * tiempo * (3 - 2*tiempo);

    //Movemos los cuatro vértices faciales
    for (int j = 0; j < CANTIDAD_RASGOS; j++)
    {
        Vertice *vertice = &nodos[rasgos[j]];
        vertice->actual = Vector3Lerp(inicio_expresion[j], Vector3Add(vertice->base, gestos[expresion_actual][j]), mezcla);
    }
    // Actualizamos los vertices y normales para mostrar la nueva expresion.
    actualizar_malla();
}

// Dibuja el rostro del villano utilizando su malla y material.
void dibujar_rostro(Material material)
{
    DrawMesh(malla, material, MatrixIdentity());
}

// Dibuja una linea entre cada par de vecinos del grafo.
void dibujar_grafo_rostro(void)
{
    //Recorremos todos los nodos del rostro
    for (int i = 0; i < cantidad_nodos; i++)

        //Recorremos los vecinos de cada nodo
        for (int j = nodos[i].vecinos; j >= 0; j = vecinos[j].siguiente)
        {
            //Evitamos dibujar conexiones repetidas
            int indice_vecino = vecinos[j].destino;
            if (indice_vecino <= i) continue;


            //Calculamos los extremos de la linea
            Vector3 origen = Vector3Add(nodos[i].actual, Vector3Scale(nodos[i].normal,.006f));
            Vector3 destino = Vector3Add(nodos[indice_vecino].actual, Vector3Scale(nodos[indice_vecino].normal,.006f));
            // DrawLine3D ya aplica la transformacion del personaje.
            //lo dibuja
            DrawLine3D(origen, destino, (Color){38,17,66,255});
        }
}

// Libera la malla facial de la memoria grafica.
void liberar_rostro(void)
{
    //Liberamos la malla
    UnloadMesh(malla);

    //Reiniciamos la estructura
    malla = (Mesh){0};
}
