#include "escena.h"
#include "rostro.h"
#include "raymath.h"
#include "rlgl.h"
#include <math.h>
//ESTA ES UNA DE LAS FUNCIONES DONDE MAS ME AYUDO LA IA, La primera es la traduccion del rostro de open gl a raylib
//Tipos de material y acabados
enum { ENTORNO, AVATAR, PIEL, METAL, TOTAL_MATERIALES };
static const Vector4 acabados[] = {
    {.29f,.82f,.13f,16}, {.40f,.72f,.30f,32},
    {.37f,.78f,.27f,23}, {.28f,.75f,.52f,42}
};

//Recursos que se cargaran para dibujar
static Shader luz;
static Material materiales[TOTAL_MATERIALES];
static Texture2D texturas[TOTAL_MATERIALES];
static Mesh cubo, esfera, piso;
static int ubicacion_ojo, ubicacion_foco, ubicacion_objetivo, ubicacion_acabado;

// Prepara la iluminación, las texturas y las mallas que se usan durante el juego.
bool cargar_escena(void)
{
    //Carga el shader de iluminación estos me los dio gemini (los archivos)
    luz = LoadShader("assets/shaders/luz.vs","assets/shaders/luz.fs");
    if (!IsShaderValid(luz) || luz.id == rlGetShaderIdDefault()) return false;
    ubicacion_ojo = GetShaderLocation(luz,"ojo");
    ubicacion_foco = GetShaderLocation(luz,"foco");
    ubicacion_objetivo = GetShaderLocation(luz,"objetivo");
    ubicacion_acabado = GetShaderLocation(luz,"acabado");

    //Carga las texturas y prepara los materiales (tambien me los dio gemini)
    const char *rutas[] = {
        "assets/texturas/escenario.png", "assets/texturas/avatar.png",
        "assets/texturas/rostro.png", "assets/texturas/metal.png"
    };
    for (int i = 0; i < TOTAL_MATERIALES; i++)
    {
        texturas[i] = LoadTexture(rutas[i]);
        if (!IsTextureValid(texturas[i])) return false;
        GenTextureMipmaps(&texturas[i]);
        SetTextureFilter(texturas[i],TEXTURE_FILTER_TRILINEAR);
        SetTextureWrap(texturas[i], i == PIEL ? TEXTURE_WRAP_CLAMP : TEXTURE_WRAP_REPEAT);
        materiales[i] = LoadMaterialDefault();
        materiales[i].shader = luz;
        materiales[i].maps[MATERIAL_MAP_DIFFUSE].texture = texturas[i];
    }

    //Genera las formas base
    cubo = GenMeshCube(1,1,1);
    esfera = GenMeshSphere(1,12,12);
    piso = GenMeshPlane(10,59,1,1);

    //Hace que la textura del piso se repita
    for (int i = 0; i < piso.vertexCount; i++)
    {
        piso.texcoords[2*i] *= 5;
        piso.texcoords[2*i+1] *= 29.5f;
    }
    UpdateMeshBuffer(piso,1,piso.texcoords,piso.vertexCount*2*(int)sizeof(float),0);

    //Carga el rostro y devuelve el resultado
    return cargar_rostro();
}

// Selecciona el acabado y el color de la siguiente pieza.
static Material material(int tipo, Color color)
{
    //no conocia estas funciones me ayudo la IA

    //Envía el acabado al shader
    SetShaderValue(luz,ubicacion_acabado,&acabados[tipo],SHADER_UNIFORM_VEC4);

    //Aplica el tinte
    materiales[tipo].maps[MATERIAL_MAP_DIFFUSE].color = color;

    //Entrega el material
    return materiales[tipo];
}

// Escala una malla a su tamaño y la coloca donde se va a dibujar.
static void pieza(Mesh malla, Vector3 centro, Vector3 escala, int tipo, Color color)
{
    //Prepara el tamaño y la posición
    Matrix matriz = MatrixMultiply(MatrixScale(escala.x,escala.y,escala.z),
                                  MatrixTranslate(centro.x,centro.y,centro.z));
    //Dibuja la pieza
    DrawMesh(malla,material(tipo,color),matriz);
}


// Dibuja una pieza rectangular a partir del cubo base.
static void caja(Vector3 centro, Vector3 escala, int tipo, Color color)
{
    //Usa el cubo como malla
    pieza(cubo,centro,escala,tipo,color);
}

// Arbol del avatar. Cada nodo se dibuja con las transformaciones de su padre.
typedef struct { int padre; Vector3 pivote, centro, tamano; Color color; float giro; } Parte;
static const Parte partes_heroe[] = {
    {-1,{0,.77f,0}, {0,.17f,0}, {.50f,.46f,.33f}, {76,202,222,255},0},//torso
    {0, {0,.49f,0}, {0,.06f,0}, {.40f,.36f,.38f}, {87,223,235,255},0},//cabeza
    {1, {0,0,0},   {0,.07f,.19f}, {.26f,.11f,.032f}, {233,252,255,255},0},//visor
    {0, {0,.19f,0}, {0,0,-.24f}, {.18f,.37f,.21f}, {36,125,160,255},0},//mochilita
    {0, {-.30f,.30f,0}, {0,-.17f,0}, {.13f,.37f,.14f}, {55,177,205,255},-25},//mano
    {0, { .30f,.30f,0}, {0,-.17f,0}, {.13f,.37f,.14f}, {55,177,205,255},25},//manita
    {0, {-.145f,.02f,0}, {0,-.33f,0}, {.18f,.63f,.18f}, {37,92,133,255},27},//pata
    {0, { .145f,.02f,0}, {0,-.33f,0}, {.18f,.63f,.18f}, {37,92,133,255},-27},//patita
    {6, {0,-.63f,0}, {0,-.03f,.045f}, {.21f,.13f,.30f}, {127,238,237,255},0},//pie1
    {7, {0,-.63f,0}, {0,-.03f,.045f}, {.21f,.13f,.30f}, {127,238,237,255},0}//pie2
};

// Dibuja una parte y sus hijos antes de recuperar la matriz del padre.
static void dibujar_rama(int indice, float oscilacion)
{
    //Obtiene la parte del cuerpo
    Parte parte = partes_heroe[indice];
    //Guarda la matriz actual como en open
    rlPushMatrix();
    //Traslada la parte a su pivote
    rlTranslatef(parte.pivote.x,parte.pivote.y,parte.pivote.z);
    //Aplica la rotación
    rlRotatef(oscilacion*parte.giro,1,0,0);
    //Dibuja la parte
    caja(parte.centro,parte.tamano,AVATAR,parte.color);

    //Busca y dibuja los hijos
    for (int i = indice+1; i < (int)(sizeof(partes_heroe)/sizeof(partes_heroe[0])); i++)
        if (partes_heroe[i].padre == indice) dibujar_rama(i,oscilacion);
    rlPopMatrix();//recuperamos la matriz
}

// Coloca a Shark en el pasillo y dibuja su árbol de partes desde el cuerpo.
static void dibujar_heroe(Heroe heroe)
{
    rlPushMatrix();
    rlTranslatef(heroe.posicion.x,heroe.posicion.y,heroe.posicion.z);
    rlRotatef(heroe.giro,0,1,0);
    dibujar_rama(0,sinf(heroe.animacion));
    rlPopMatrix();
}

// Dibuja el cuerpo articulado, el casco y el rostro original del Vigilante.
static void dibujar_villano(const Partida *partida, bool mostrar_grafo)
{
    //Configuración de colores
    Color violeta = {107,49,159,255};
    Color brillo = partida->aturdido > 0 ? (Color){237,142,254,255} : (Color){148,100,236,255};
    Color acero = {159,158,186,255};
    const float fondo_torso = -.08f;

    //Transformaciones generales
    rlPushMatrix();
    rlTranslatef(partida->villano.x,partida->villano.y,partida->villano.z);
    rlRotatef(partida->giro_villano,0,1,0);
    rlScalef(1.15f,1.15f,1.15f);

    //Dibuja el torso
    caja((Vector3){0,.80f,fondo_torso},(Vector3){.27f,.53f,.22f},METAL,violeta);
    caja((Vector3){0,1.07f,fondo_torso},(Vector3){.095f,.17f,.1f},METAL,acero);
    caja((Vector3){0,.88f,.04f},(Vector3){.12f,.10f,.03f},METAL,brillo);

    //Controla los dos lados del cuerpo
    for (int lado = -1; lado <= 1; lado += 2)
    {
        float balanceo = sinf(partida->paso_villano) * lado;
        // Brazo, antebrazo y mano de este lado comparten el giro del hombro.
        rlPushMatrix();
        rlTranslatef(lado*.15f,.98f,fondo_torso);
        rlRotatef(13*lado,0,0,1);
        rlRotatef(30*balanceo,1,0,0);
        caja((Vector3){0,-.15f,0},(Vector3){.09f,.34f,.09f},METAL,brillo);
        rlTranslatef(0,-.30f,0);
        rlRotatef(-19,1,0,0);
        caja((Vector3){0,-.12f,0},(Vector3){.078f,.26f,.078f},METAL,violeta);
        pieza(esfera,(Vector3){0,-.255f,0},(Vector3){.058f,.058f,.058f},METAL,acero);
        rlPopMatrix();


        // La pierna y el pie comparten el giro de la cadera.
        rlPushMatrix();
        rlTranslatef(lado*.085f,.57f,fondo_torso);
        rlRotatef(-27*balanceo,1,0,0);
        caja((Vector3){0,-.245f,0},(Vector3){.105f,.50f,.10f},METAL,violeta);
        caja((Vector3){0,-.49f,.048f},(Vector3){.15f,.12f,.24f},METAL,brillo);
        rlPopMatrix();
    }
    // A partir de aquí las piezas se ubican con respecto a la cabeza.
    rlTranslatef(0,1.50f,0);
    // Las placas laterales son hijos del casco y giran con la cabeza.
    for (int lado = -1; lado <= 1; lado += 2)
        pieza(esfera,(Vector3){lado*.37f,.13f,-.126f},(Vector3){.085f,.15f,.13f},METAL,violeta);
    dibujar_rostro(material(PIEL,WHITE));
    
    //Dibuja el grafo y recupera la matriz
    if (mostrar_grafo)
    {
        dibujar_grafo_rostro();
        rlDrawRenderBatchActive();
    }
    rlPopMatrix();
}

// Dibuja el piso, las barandas, los obstáculos y la puerta del tramo.
static void dibujar_entorno(const Partida *partida)
{
    //Obtiene el nivel actua
    const Nivel *nivel = nivel_actual(partida->nivel);
    Color acento = nivel->acento;

    //Dibuja el piso
    pieza(piso,(Vector3){0,0,20},(Vector3){1,1,1},ENTORNO,(Color){97,107,131,255});


    //Dibuja las barandas laterales
    for (int lado = -1; lado <= 1; lado += 2)
    {
        float x = lado*(ANCHO_PASILLO/2+.19f);
        caja((Vector3){x,.46f,20},(Vector3){.38f,.92f,59},ENTORNO,(Color){61,66,96,255});
        caja((Vector3){x,.94f,20},(Vector3){.20f,.08f,59},METAL,acento);

        //Dibuja los postes
        for (int z = -4; z <= 44; z += 8)
        {
            caja((Vector3){x,1.32f,(float)z},(Vector3){.43f,2.64f,.48f},ENTORNO,(Color){88,87,119,255});
            caja((Vector3){x,2.62f,(float)z},(Vector3){.51f,.18f,.57f},METAL,acento);
        }
    }

    //Dibuja las marcas del piso
    for (int z = 0; z < 40; z += 4)
        caja((Vector3){0,.009f,(float)z},(Vector3){.055f,.015f,2.2f},METAL,(Color){105,113,145,255});

    //Dibuja los obstaculos
    for (int i = 0; i < nivel->total; i++)
    {
        Obstaculo obstaculo = nivel->obstaculos[i];
        Vector3 centro = centro_obstaculo(obstaculo,partida->avance);
        Color color = obstaculo.tipo == TRAMPA ? (Color){251,97,95,255} : acento;
        caja(centro,obstaculo.tamano,ENTORNO,color);
        caja((Vector3){centro.x,centro.y+obstaculo.tamano.y*.5f+.012f,centro.z},
             (Vector3){obstaculo.tamano.x*.87f,.018f,obstaculo.tamano.z*.22f},METAL,color);
    }

    //Configura el color de la puerta
    bool bloqueada = puerta_cerrada(partida);
    Color portal = bloqueada ? (Color){255,111,131,255} : (Color){128,247,207,255};

   //Construye el marco de la puerta 
    for (int lado = -1; lado <= 1; lado += 2)
        caja((Vector3){lado*1.43f,1.45f,META},(Vector3){.30f,2.90f,.42f},METAL,portal);
    caja((Vector3){0,2.92f,META},(Vector3){3.12f,.30f,.42f},METAL,portal);
    caja((Vector3){0,.04f,META},(Vector3){2.6f,.08f,.85f},METAL,portal);
    
    //Dibuja los barrotes
    if (bloqueada)
        for (int i = -2; i <= 2; i++)
            caja((Vector3){i*.43f,1.43f,META},(Vector3){.10f,2.73f,.16f},METAL,portal);
}

// Dibuja todos los objetos 3D desde la cámara recibida.
void dibujar_escena(const Partida *partida, Camera3D camara, bool mostrar_grafo)
{
    //Establece hacia dónde apunta la luz
    Vector3 objetivo = Vector3Add(partida->villano,(Vector3){0,1.54f,0});

    //Calcula la posición del foco
    float angulo = partida->giro_villano * DEG2RAD;
    Vector3 foco = Vector3Add(objetivo,(Vector3){-1.2f+sinf(angulo)*2.75f,2.35f,cosf(angulo)*2.75f});

    //Envía los datos al shader
    SetShaderValue(luz,ubicacion_ojo,&camara.position,SHADER_UNIFORM_VEC3);
    SetShaderValue(luz,ubicacion_foco,&foco,SHADER_UNIFORM_VEC3);
    SetShaderValue(luz,ubicacion_objetivo,&objetivo,SHADER_UNIFORM_VEC3);

    //Inicia el dibujo en 3D
    BeginMode3D(camara);
    //Dibuja el escenario
    dibujar_entorno(partida);

    //Dibuja a Shark y controla su parpadeo
    if (partida->invencible <= 0 || (int)(partida->invencible*14)%2 == 0)
        dibujar_heroe(partida->heroe);

    //Dibuja al Villano
    dibujar_villano(partida,mostrar_grafo);

    //Dibuja los pulsos activos
    for (const Pulso *pulso = partida->pulsos; pulso; pulso = pulso->siguiente)
        DrawSphereEx(pulso->posicion,.155f,8,8,(Color){117,255,233,255});
    EndMode3D(); // La interfaz puede dibujarse ahora en coordenadas 2D.
}

// Devuelve las texturas y mallas de Raylib al cerrar la ventana.
void liberar_escena(void)
{
    liberar_rostro();

    //Libera las mallas
    if (cubo.vboId) UnloadMesh(cubo);
    if (esfera.vboId) UnloadMesh(esfera);
    if (piso.vboId) UnloadMesh(piso);

    //Libera materiales y texturas
    for (int i = 0; i < TOTAL_MATERIALES; i++)
    {
        if (materiales[i].maps) MemFree(materiales[i].maps);
        if (IsTextureValid(texturas[i])) UnloadTexture(texturas[i]);
    }
    
    //Libera el shader
    if (IsShaderValid(luz) && luz.id != rlGetShaderIdDefault()) UnloadShader(luz);
}
