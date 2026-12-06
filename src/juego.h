#ifndef JUEGO_H
#define JUEGO_H
#include "raylib.h"

#define ANCHO_PASILLO 10.0f
#define META 42.0f
#define TOTAL_NIVELES 3
#define VIDA_INICIAL 5
#define SELLOS 3
#define DURACION_RECARGA .64f

typedef enum { BARRERA, TRAMPA, MOVIL } TipoObstaculo;
typedef struct { Vector3 centro, tamano; TipoObstaculo tipo; float recorrido; } Obstaculo;
typedef struct {
    const char *nombre;
    Color acento;
    float velocidad_villano;
    const Obstaculo *obstaculos;
    int total;
} Nivel;
typedef struct {
    Vector3 posicion;
    float velocidad_y, giro, animacion;
    bool en_suelo;
} Heroe;
typedef struct Pulso {
    Vector3 posicion, velocidad;
    float tiempo;
    struct Pulso *siguiente;
} Pulso;
typedef struct {
    Heroe heroe;
    Vector3 villano;
    float giro_villano, paso_villano, avance, aturdido, invencible, recarga;
    int nivel, vida, sellos;
    Pulso *pulsos;
    bool puerta_aviso;
} Partida;
typedef enum { SIGUE, GANA, PIERDE } Resultado;

const Nivel *nivel_actual(int nivel);
Vector3 centro_obstaculo(Obstaculo obstaculo, float tiempo);
void iniciar_partida(Partida *partida);
Resultado actualizar_partida(Partida *partida, float segundos);
bool puerta_cerrada(const Partida *partida);
void limpiar_pulsos(Partida *partida);
Camera3D camara_partida(const Partida *partida, bool mirar_atras);

#endif
