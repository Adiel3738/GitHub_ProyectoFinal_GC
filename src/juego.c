#include "juego.h"
#include "rostro.h"
#include "raymath.h"
#include <math.h>
#include <stdlib.h>

static const Obstaculo pasillo[] = {
    {{-2.5f,.90f,10}, {5.1f,1.8f,1.05f}, BARRERA,0},
    {{ 2.5f,.90f,20}, {5.1f,1.8f,1.05f}, BARRERA,0},
    {{ 0.0f,.30f,31}, {6.0f, .6f, .85f}, BARRERA,0}
};
static const Obstaculo taller[] = {
    {{0,.14f,9}, {7.4f,.28f,1.15f}, TRAMPA,0},
    {{-2.0f,.8f,18}, {4.0f,1.6f,1}, BARRERA,0},
    {{ 1.2f,.14f,24}, {6.0f,.28f,1.25f}, TRAMPA,0},
    {{-1.1f,.14f,34}, {7.0f,.28f,1.3f}, TRAMPA,0}
};
static const Obstaculo umbral[] = {
    {{0,.55f,9}, {2.85f,1.1f,1.25f}, MOVIL,3.15f},
    {{0,.13f,18}, {7.5f,.26f,1}, TRAMPA,0},
    {{0,.55f,26}, {2.85f,1.1f,1.25f}, MOVIL,-3.15f},
    {{0,.55f,34}, {2.85f,1.1f,1.25f}, MOVIL,3.15f}
};
static const Nivel niveles[] = {
    {"Pasillo dormido", {99,219,228,255}, 3.5f, pasillo, 3},
    {"Taller de sombras", {255,162,91,255}, 4.0f, taller, 4},
    {"El umbral", {190,118,255,255}, 4.5f, umbral, 4}
};

const Nivel *nivel_actual(int nivel) { return &niveles[nivel]; }

Vector3 centro_obstaculo(Obstaculo o, float tiempo)
{
    o.centro.x += o.recorrido * sinf(tiempo * 1.45f + o.centro.z*.22f);
    return o.centro;
}

void limpiar_pulsos(Partida *p)
{
    while (p->pulsos)
    {
        Pulso *bala = p->pulsos;
        p->pulsos = bala->siguiente;
        free(bala);
    }
}

static void iniciar_nivel(Partida *p)
{
    limpiar_pulsos(p);
    p->heroe = (Heroe){.posicion = {0,0,3}, .direccion = {0,0,1}, .en_suelo = true};
    p->villano = (Vector3){0,0,-4.5f};
    p->giro_villano = 0;
    p->paso_villano = 0;
    p->avance = p->aturdido = p->recarga = p->invencible = 0;
    p->sellos = 0;
    p->puerta_aviso = false;
    cambiar_expresion(ENOJADO);
}

void iniciar_partida(Partida *p)
{
    limpiar_pulsos(p);
    *p = (Partida){.vida = VIDA_INICIAL};
    iniciar_nivel(p);
}

static BoundingBox caja(Vector3 c, Vector3 mitad)
{
    return (BoundingBox){Vector3Subtract(c,mitad), Vector3Add(c,mitad)};
}

static BoundingBox caja_heroe(Vector3 pies)
{
    return caja(Vector3Add(pies,(Vector3){0,.65f,0}), (Vector3){.32f,.64f,.32f});
}

static bool choca_solido(const Partida *p, Vector3 pies)
{
    const Nivel *nivel = nivel_actual(p->nivel);
    if (p->nivel == TOTAL_NIVELES-1 && p->sellos < SELLOS && pies.z > META-.55f) return true;
    for (int i = 0; i < nivel->total; i++)
    {
        Obstaculo o = nivel->obstaculos[i];
        if (o.tipo == TRAMPA) continue;
        BoundingBox b = caja(centro_obstaculo(o,p->avance), Vector3Scale(o.tamano,.5f));
        if (CheckCollisionBoxes(caja_heroe(pies), b)) return true;
    }
    return false;
}

static void mover_heroe(Partida *p, float dt, Vector3 direccion, bool salto)
{
    Heroe *h = &p->heroe;
    Vector3 anterior = h->posicion;
    if (Vector3LengthSqr(direccion) > 0)
    {
        h->direccion = direccion;
        h->giro = atan2f(direccion.x, direccion.z) * RAD2DEG;
        float velocidad = IsKeyDown(KEY_LEFT_SHIFT) ? 7.5f : 6.4f;
        Vector3 d = Vector3Scale(direccion, velocidad * dt);
        Vector3 intento = h->posicion;
        intento.x = Clamp(intento.x + d.x, -ANCHO_PASILLO/2+.4f, ANCHO_PASILLO/2-.4f);
        if (!choca_solido(p,intento)) h->posicion.x = intento.x;
        intento = h->posicion;
        intento.z = Clamp(intento.z + d.z, .4f, META+1.5f);
        p->puerta_aviso = p->nivel == TOTAL_NIVELES-1 && p->sellos < SELLOS && intento.z > META-1.2f;
        if (!choca_solido(p,intento)) h->posicion.z = intento.z;
    }
    if (salto && h->en_suelo) h->velocidad_y = 5.5f;
    h->velocidad_y -= 12.0f * dt;
    float y_buscada = h->posicion.y + h->velocidad_y * dt;
    h->en_suelo = y_buscada <= 0;
    const Nivel *n = nivel_actual(p->nivel);
    // Si el avatar baja sobre una plataforma, aterriza arriba de ella.
    if (h->velocidad_y <= 0)
        for (int i = 0; i < n->total; i++)
        {
            Obstaculo o = n->obstaculos[i];
            Vector3 c = centro_obstaculo(o,p->avance);
            float altura = c.y+o.tamano.y/2;
            if (o.tipo != TRAMPA && h->posicion.y >= altura-.002f && y_buscada <= altura &&
                fabsf(h->posicion.x-c.x) < o.tamano.x*.5f+.3f &&
                fabsf(h->posicion.z-c.z) < o.tamano.z*.5f+.3f)
            {
                y_buscada = altura;
                h->en_suelo = true;
            }
        }
    // Evita atravesar una plataforma por abajo al saltar.
    Vector3 vertical = {h->posicion.x,y_buscada,h->posicion.z};
    if (h->velocidad_y > 0 && choca_solido(p,vertical))
    {
        y_buscada = h->posicion.y;
        h->velocidad_y = 0;
    }
    h->posicion.y = fmaxf(0,y_buscada);
    if (h->en_suelo) h->velocidad_y = 0;
    if (Vector3LengthSqr((Vector3){h->posicion.x-anterior.x,0,h->posicion.z-anterior.z}) > .000001f)
        h->animacion += dt * 12;
    else h->animacion = Lerp(h->animacion, roundf(h->animacion/PI)*PI, fminf(1,dt*12));
}

static void disparar(Partida *p)
{
    if (p->recarga > 0) return;
    Vector3 salida = Vector3Add(p->heroe.posicion,(Vector3){0,.9f,0});
    Vector3 destino = Vector3Add(p->villano,(Vector3){0,1.12f,0});
    Vector3 direccion = Vector3Subtract(destino,salida);
    if (Vector3LengthSqr(direccion) < .001f) direccion = (Vector3){0,0,-1};
    Pulso *pulso = malloc(sizeof(*pulso));
    if (!pulso) return;
    *pulso = (Pulso){salida,Vector3Scale(Vector3Normalize(direccion),14.0f),1.8f,p->pulsos};
    p->pulsos = pulso;
    p->recarga = .64f;
}

static void actualizar_pulsos(Partida *p, float dt)
{
    Pulso **enlace = &p->pulsos;
    while (*enlace)
    {
        Pulso *b = *enlace;
        b->posicion = Vector3Add(b->posicion,Vector3Scale(b->velocidad,dt));
        b->tiempo -= dt;
        Vector3 centro = Vector3Add(p->villano,(Vector3){0,1.12f,0});
        BoundingBox zona = caja(centro,(Vector3){.61f,1.0f,.53f});
        bool impacto = CheckCollisionBoxSphere(zona,b->posicion,.16f);
        if (impacto || b->tiempo <= 0)
        {
            *enlace = b->siguiente;
            free(b);
            if (impacto)
            {
                p->aturdido = 1.65f;
                if (p->nivel == TOTAL_NIVELES-1 && p->sellos < SELLOS) p->sellos++;
                cambiar_expresion(TRISTE);
            }
        }
        else enlace = &b->siguiente;
    }
}

static void herir(Partida *p)
{
    if (p->invencible > 0) return;
    p->vida--;
    p->invencible = 1.8f;
    if (p->vida > 0)
    {
        p->villano.z = p->heroe.posicion.z-5.5f;
        p->aturdido = .45f;
        cambiar_expresion(FELIZ);
    }
}

Resultado actualizar_partida(Partida *p, float dt)
{
    // Mirando hacia +Z, el lado derecho de la pantalla corresponde a -X.
    float x = (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) - (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT));
    float z = (IsKeyDown(KEY_W) || IsKeyDown(KEY_UP)) - (IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN));
    Vector3 direccion = Vector3Normalize((Vector3){x,0,z});
    bool salto = IsKeyPressed(KEY_SPACE);
    if (IsKeyDown(KEY_F)) disparar(p);

    while (dt > 0)
    {
        float paso = fminf(dt,1.0f/120.0f);
        dt -= paso;
        p->avance += paso;
        p->recarga = fmaxf(0,p->recarga-paso);
        p->invencible = fmaxf(0,p->invencible-paso);
        float anterior_aturdido = p->aturdido;
        p->aturdido = fmaxf(0,p->aturdido-paso);
        if (anterior_aturdido > 0 && p->aturdido == 0) cambiar_expresion(ENOJADO);
        mover_heroe(p,paso,direccion,salto);
        salto = false;

        Vector3 distancia = Vector3Subtract(p->heroe.posicion,p->villano);
        distancia.y = 0;
        float longitud = Vector3Length(distancia);
        bool libre = p->nivel < TOTAL_NIVELES-1 || p->sellos < SELLOS;
        if (longitud > .01f)
        {
            p->giro_villano = atan2f(distancia.x,distancia.z) * RAD2DEG;
            if (libre && p->aturdido == 0)
            {
                p->villano = Vector3Add(p->villano, Vector3Scale(distancia,
                                             fminf(1,nivel_actual(p->nivel)->velocidad_villano*paso/longitud)));
                p->paso_villano += paso*9;
            }
        }
        actualizar_pulsos(p,paso);

        if (libre && p->aturdido == 0 && longitud < .76f && p->heroe.posicion.y < 1.1f) herir(p);
        const Nivel *n = nivel_actual(p->nivel);
        for (int i = 0; i < n->total; i++)
        {
            Obstaculo o = n->obstaculos[i];
            if (o.tipo == TRAMPA && CheckCollisionBoxes(caja_heroe(p->heroe.posicion),
                caja(centro_obstaculo(o,p->avance),Vector3Scale(o.tamano,.5f)))) herir(p);
        }
        if (p->vida <= 0) return PIERDE;
        if (p->heroe.posicion.z >= META && fabsf(p->heroe.posicion.x) < 1.25f)
        {
            if (p->nivel == TOTAL_NIVELES-1) return GANA;
            p->nivel++;
            iniciar_nivel(p);
            return SIGUE;
        }
    }
    return SIGUE;
}

Camera3D camara_partida(const Partida *p, bool mirar_atras)
{
    Vector3 h = p->heroe.posicion;
    if (mirar_atras)
        return (Camera3D){
            .position = {h.x+1.0f,3.2f+h.y*.3f,h.z+4.7f},
            .target = {p->villano.x,.9f,fmaxf(h.z-13,fminf(h.z-2,p->villano.z))},
            .up = {0,1,0}, .fovy = 55, .projection = CAMERA_PERSPECTIVE
        };
    return (Camera3D){
        .position = {h.x*.58f,3.9f+h.y*.45f,h.z-7.9f},
        .target = {h.x*.78f,.92f+h.y*.55f,h.z+3.3f},
        .up = {0,1,0}, .fovy = 54, .projection = CAMERA_PERSPECTIVE
    };
}
