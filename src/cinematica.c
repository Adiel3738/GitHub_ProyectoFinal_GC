#include "cinematica.h"
#include "rostro.h"
#include "raymath.h"
#include <math.h>

//CuadroClave Guarda posicion de la camara, punto a donde mira, pusicion de shark, posicion del villano
//la rotacion del villano en grados, y el angulo de vision de la camara

typedef struct {
    Vector3 camara, mira, heroe, villano;
    float giro, apertura;
} CuadroClave;

//practicamente es la ruta de la cinematica, donde estan los personajes
//como debe moverse la camara, en que angulo y todooo lo de cuadro clave
//digamos que hace el caminito ayuda de IA para coordenadasy angulos de la camara
static const CuadroClave cuadros[] = {
    {{-3.8f,5.6f, 1.0f},{0,1.05f,11},  {0,0,5.5f}, {0,0,14}, 180,54},
    {{-3.2f,3.6f, 7.9f},{0,1.40f,12},  {0,0,7.8f}, {0,0,14}, 180,48},
    {{-2.1f,2.45f,11.0f},{0,1.65f,14}, {0,0,8.3f}, {0,0,14}, 206,43},
    {{ 0.2f,2.13f,11.6f},{0,1.97f,14}, {0,0,8.6f}, {0,0,14}, 174,36},
    {{ 2.4f,2.68f,12.1f},{0,1.80f,14}, {.3f,0,9},  {0,0,14}, 127,43},
    {{ 2.8f,3.45f,16.1f},{0,1.20f,15}, {.6f,0,13}, {0,0,15}, 59,51},
    {{ 0.0f,4.40f,22.0f},{0,1.14f,31}, {.6f,0,28}, {0,0,20}, 0,55}
};

static const Expresion expresiones[] = { NEUTRO,FELIZ,ENOJADO,TRISTE,ENOJADO,FELIZ };//las emociones del villano
//estos son los dialogos de la cinematica,
//son 4 cada 16s asi que cada uno aparecera 4s en pantalla
//el primer indice es para las tomas y el segundo para el dialogo
static const char *subtitulos[6][4] = {
    //esena 1
    {"Shark abrio los ojos en un pasillo sin fin.",
     "Shark: Reconozco esta habitacion... pero la salida desaparecio.",
     "Una luz al fondo le marco el camino.",
     "Entonces escucho pasos que no eran suyos."},
     //esena 2
    {"Algo salio de las sombras junto al taller.",
     "El Vigilante: Que bueno que despertaste, Shark.",
     "El Vigilante: Llevo horas ensayando esta sonrisa.",
     "Shark: Y yo llevo horas intentando salir."},
     //esena 3
    {"El Vigilante: Cada puerta te lleva mas adentro.",
     "El Vigilante: Tengo tres sellos. Sin ellos no vas a despertar.",
     "Shark: Entonces tendre que recuperarlos.",
     "Una descarga recorre el guante de Shark."},
     //esena 4
    {"El Vigilante: Dime una cosa. Que hay fuera de aqui?",
     "El Vigilante: Ya no me acuerdo de la luz de la manana.",
     "Shark: Todavia puedes abrirme la puerta.",
     "El Vigilante: Hasta que venzas mis sellos, el pasillo es mio."},
     //esena 5
    {"El Vigilante alza los brazos y el taller cobra vida.",
     "Shark: Puedo saltar las trampas.",
     "Shark: Y mi pulso puede detenerlo un momento.",
     "La primera puerta se abre. Empieza la persecucion."},
     //esena 6
    {"Shark se adelanta entre las luces del corredor.",
     "El Vigilante: Corre. Nos veremos en el umbral.",
     "Tres tramos. Una sola salida.",
     "Shark pone un pie en el pasillo y echa a correr."}
};


//respuesta a la pregunta del villano
typedef struct { const char *texto; int izquierda, derecha; } Dialogo;
static const Dialogo arbol_dialogo[] = {
    {"El Vigilante: Dime una cosa. Que hay fuera de aqui?",1,2},
    {"Shark: Afuera amanece. No tienes que quedarte aqui.",-1,-1},
    {"Shark: Afuera esta mi casa. Voy a volver a ella.",-1,-1}
};

// devuelve el número de la toma que está al frente de la cola, o sea, la que toca reproducir.
//son 6 toma pero se representan como 5 pq va de 0 a 5
static int toma_actual(const Cinematica *historia)
{
    return historia->cantidad > 0 ? historia->cola[historia->frente] : 5;
}

// mete las seis tomas en la cola y prepara la expresión del Vigilante para la primera toma.
void iniciar_cinematica(Cinematica *historia)
{   //Reinicia la historia
    *historia = (Cinematica){0};
    //Encola las tomas del 0 al 5
    for (int toma = 0; toma < 6; toma++)
    {
        int final = (historia->frente+historia->cantidad)%6; //El % 6 hace que la fórmula sirva para una cola circular. idea De la IA
        //Por ejemplo, si el frente estuviera en 5 y hubiera una toma guardada, (5 + 1) % 6 daría 0. El siguiente espacio libre quedaría al principio del arreglo.
        historia->cola[final] = toma;
        historia->cantidad++;
    }
    //Prepara la primera expresión
    cambiar_expresion(expresiones[0]);
}

// En la cuarta toma se muestran las dos respuestas durante diez segundos.
bool opciones_cine(const Cinematica *historia)
{
    return toma_actual(historia) == 3 && historia->segundos < 10 && historia->dialogo == 0;
}


// Actualiza el reloj y quita de la cola la toma que acaba de terminar.
bool avanzar_cinematica(Cinematica *historia, float segundos)
{
    //primero Comprueba si todavia quedan tomas
    if (!historia->cantidad) return true;
    //respuestas para la pregunta del villano 
    if (opciones_cine(historia))
    {
        //un arbol de 3 elementos jaja, pregunta y dos respuestas 
        if (IsKeyPressed(KEY_ONE)) historia->dialogo = arbol_dialogo[0].izquierda;
        else if (IsKeyPressed(KEY_TWO)) historia->dialogo = arbol_dialogo[0].derecha;
    }

    //Esta parte hace el cambio de una toma a la siguiente. La clave es que lleva dos relojes.
    //este mide el tiempo de la toma actual
    historia->segundos += segundos;
    //y este mide el tiempo de toda la cinematica 
    historia->total += segundos;

    //aqui es donde avanzan las tomas y cuando ya no hay mas tomas se detiene 
    while (historia->segundos >= 16 && historia->cantidad)
    {
        historia->segundos -= 16;//se van restando los 16 segundos que tarda una toma 
        historia->frente = (historia->frente+1)%6; //Esa línea mueve frente a la siguiente casilla de la cola.
        historia->cantidad--;//quita cantidades hasta llegar a 0

        //cambia la expresión del Vigilante al entrar a la siguiente toma
        if (historia->cantidad) cambiar_expresion(expresiones[toma_actual(historia)]);
    }
    //devuelve si ya terminó la cinemática.
    return historia->cantidad == 0;
}

// Mezcla dos cuadros clave para mover la cámara y los personajes.
//Ayuda de IA 
//dónde deben estar la cámara, Shark y el Vigilante
Camera3D tomar_escena(const Cinematica *historia, Partida *escena)
{
    int toma = toma_actual(historia);
    const CuadroClave inicio = cuadros[toma], fin = cuadros[toma+1];
    float progreso = Clamp(historia->segundos/16,0,1);
    float mezcla = progreso*progreso*(3-2*progreso);
    escena->nivel = 0;
    escena->avance = historia->total;
    escena->heroe.posicion = Vector3Lerp(inicio.heroe,fin.heroe,mezcla);
    escena->heroe.animacion = historia->total * (toma >= 4 ? 9 : 3);
    escena->villano = Vector3Lerp(inicio.villano,fin.villano,mezcla);
    escena->giro_villano = Lerp(inicio.giro,fin.giro,mezcla);
    escena->paso_villano = historia->total * 3.8f;
    return (Camera3D){
        .position = Vector3Lerp(inicio.camara,fin.camara,mezcla),
        .target = Vector3Lerp(inicio.mira,fin.mira,mezcla),
        .up = {0,1,0}, .fovy = Lerp(inicio.apertura,fin.apertura,mezcla),
        .projection = CAMERA_PERSPECTIVE
    };
}

// Escoge el texto de la toma o la respuesta elegida en el dialogo.
const char *subtitulo_cine(const Cinematica *historia)
{
    int toma = toma_actual(historia);//nos dice en que toma se encuentra
    //si estamos en la toma 4
    if (toma == 3 && historia->dialogo > 0 && historia->segundos < 10)//Revisa si debe mostrar la respuesta elegida
        return arbol_dialogo[historia->dialogo].texto;
    
    //si no se selecciona nada o tardas mas de 10s
    //Entonces 10 / 4 = 2.5, que al convertirlo a entero 
    //queda en 2. La función devuelve subtitulos[3][2]
    //el tercer subtítulo de la cuarta toma:
    //Shark: Todavia puedes abrirme la puerta.»
    int linea = (int)Clamp(historia->segundos/4,0,3);
    return subtitulos[toma][linea];
}
