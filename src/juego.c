#include "juego.h"
#include "rostro.h"
#include "raymath.h"
#include <math.h>
#include <stdlib.h>
//obstaculos nivel1
static const Obstaculo pasillo[] = {
    {{-2.5f,.90f,10}, {5.1f,1.8f,1.05f}, BARRERA,0},
    {{ 2.5f,.90f,20}, {5.1f,1.8f,1.05f}, BARRERA,0},
    {{ 0.0f,.30f,31}, {6.0f, .6f, .85f}, BARRERA,0}
};
//obstaculos nivel 2
static const Obstaculo taller[] = {
    {{0,.14f,9}, {7.4f,.28f,1.15f}, TRAMPA,0},
    {{-2.0f,.8f,18}, {4.0f,1.6f,1}, BARRERA,0},
    {{ 1.2f,.14f,24}, {6.0f,.28f,1.25f}, TRAMPA,0},
    {{-1.1f,.14f,34}, {7.0f,.28f,1.3f}, TRAMPA,0}
};
//obstaculos nivel 3
static const Obstaculo umbral[] = {
    {{0,.55f,9}, {2.85f,1.1f,1.25f}, MOVIL,3.15f},
    {{0,.13f,18}, {7.5f,.26f,1}, TRAMPA,0},
    {{0,.55f,26}, {2.85f,1.1f,1.25f}, MOVIL,-3.15f},
    {{0,.55f,34}, {2.85f,1.1f,1.25f}, MOVIL,3.15f}
};
static const Nivel niveles[] = {//yo lo veo como la confi basica de los niveles
    //se pone el nombre, Color del entorno, velocidad del villa, numero de obstaculos
    {"Pasillo dormido",   {99,219,228,255}, 6.0f, pasillo, 3},
    {"Taller de sombras", {255,162,91,255}, 6.0f, taller, 4},
    {"El umbral",         {190,118,255,255}, 7.5f, umbral, 4}
};

// El numero del nivel indica qué grupo de obstáculos usar.
const Nivel *nivel_actual(int nivel)
{
    return &niveles[nivel];
}

// Las barreras quietas tienen recorrido cero. Las móviles oscilan en X.
//esta funcion calcula su centro para cer en que direccion moverla Ayuda de IA
Vector3 centro_obstaculo(Obstaculo obstaculo, float tiempo)
{
    Vector3 centro = obstaculo.centro;
    centro.x += obstaculo.recorrido * sinf(tiempo * 1.45f + centro.z * .22f);
    return centro;
}

// Libera la lista enlazada comenzando por su primer pulso.
void limpiar_pulsos(Partida *partida)
{
    while (partida->pulsos != NULL)
    {
        Pulso *primero = partida->pulsos;
        partida->pulsos = primero->siguiente;
        free(primero);
    }
}

// Coloca a Shark y al Vigilante al inicio del Nivel. La vida se conserva.
//esta funcion si la hizo completa la IA SOLO ESTA FUNCION, me estaba dando errores del
//tipo que no aparecia el villano o mi jugador o salia como si fuera otra partida
static void iniciar_nivel(Partida *partida)
{
    limpiar_pulsos(partida);
    partida->heroe = (Heroe){.posicion = {0, 0, 3}, .en_suelo = true};
    partida->villano = (Vector3){0, 0, -4.5f};
    partida->giro_villano = 0;
    partida->paso_villano = 0;
    partida->avance = 0;
    partida->aturdido = 0;
    partida->recarga = 0;
    partida->invencible = 0;
    partida->sellos = 0;
    partida->puerta_aviso = false;
    cambiar_expresion(ENOJADO);
}

// Borra la partida anterior y arranca en el primer tramo con vida completa.
void iniciar_partida(Partida *partida)
{
    limpiar_pulsos(partida);
    *partida = (Partida){.vida = VIDA_INICIAL};
    iniciar_nivel(partida);
}

// Construye una caja de choque del centro hacia sus dos esquinas.
static BoundingBox caja(Vector3 centro, Vector3 mitad)
{
    return (BoundingBox){Vector3Subtract(centro, mitad), Vector3Add(centro, mitad)};
}

// La posición de Shark está en sus pies. Su caja empieza desde ahí.
//para que no pase los objetos 
static BoundingBox caja_heroe(Vector3 pies)
{
    Vector3 centro = Vector3Add(pies, (Vector3){0, .65f, 0});
    return caja(centro, (Vector3){.32f, .64f, .32f});
}

// Usa la misma posición y tamaño que se emplean al dibujar el objeto.
//le pone una caja a los objetos tambien "es como hacerlos duros"
static BoundingBox caja_obstaculo(Obstaculo obstaculo, float tiempo)
{
    return caja(centro_obstaculo(obstaculo, tiempo), Vector3Scale(obstaculo.tamano, .5f));
}

// La puerta del último tramo necesita tres impactos contra el Vigilante.
//tambien ayuda de IA 
bool puerta_cerrada(const Partida *partida)
{
    return partida->nivel == TOTAL_NIVELES - 1 && partida->sellos < SELLOS;
}

// Comprueba si Shark puede ocupar la posición que intentó alcanzar.
static bool choca_solido(const Partida *partida, Vector3 pies)
{
    //Revisa la puerta
    if (puerta_cerrada(partida) && pies.z > META - .55f)
        return true;

    //Calcula la caja de Shark
    const Nivel *nivel = nivel_actual(partida->nivel);
    BoundingBox cuerpo = caja_heroe(pies);

    //recorre los obstaculos del nivel
    for (int i = 0; i < nivel->total; i++)
    {
        Obstaculo obstaculo = nivel->obstaculos[i];

        //Si el obstáculo es una trampa, continue salta a la siguiente vuelta del for.
        // Así, esta funcion sigue buscando obstaculos
        if (obstaculo.tipo == TRAMPA)
            continue;
        //comprueba si puede chocar o no 

        if (CheckCollisionBoxes(cuerpo, caja_obstaculo(obstaculo, partida->avance)))
            return true;
    }
    return false;
}


// Intenta mover a Shark eje por eje para que se deslice junto a una barrera.
static void mover_horizontal(Partida *partida, Vector3 direccion, float distancia)
{
    //Comprueba si hay movimiento y gira a Shark
    if (distancia == 0 || (direccion.x == 0 && direccion.z == 0))
        return;
    //La función termina si la distancia es cero o si ambos componentes horizontales de la dirección son cero
    //Si hay movimiento, heroe apunta al héroe de la partida y esta línea lo orienta hacia donde intenta ir:
    Heroe *heroe = &partida->heroe;
    heroe->giro = atan2f(direccion.x, direccion.z) * RAD2DEG;


    //Intenta moverlo en X, de lado a lado
    float limite_lateral = ANCHO_PASILLO / 2 - .4f;
    Vector3 intento = heroe->posicion;
    intento.x = Clamp(intento.x + direccion.x * distancia, -limite_lateral, limite_lateral);
    if (!choca_solido(partida, intento))
        heroe->posicion.x = intento.x;

    //Intenta moverlo en Z, hacia delante o atrás
    intento = heroe->posicion;
    intento.z = Clamp(intento.z + direccion.z * distancia, .4f, META + 1.5f);
    partida->puerta_aviso = puerta_cerrada(partida) && intento.z > META - 1.2f;
    if (!choca_solido(partida, intento))
        heroe->posicion.z = intento.z;
}

// Devuelve la altura donde aterriza Shark si cae encima de una plataforma.
static float revisar_aterrizaje(Partida *partida, float altura_buscada)
{
    //Accede a Shark y al nivel actual
    Heroe *heroe = &partida->heroe;
    const Nivel *nivel = nivel_actual(partida->nivel);

    //Recorre los obstaculos y salta las trampas
    for (int i = 0; i < nivel->total; i++)
    {   
        Obstaculo obstaculo = nivel->obstaculos[i];
        if (obstaculo.tipo == TRAMPA)
            continue;

        //Calcula la altura de la superficie ayuda de IA
        Vector3 centro = centro_obstaculo(obstaculo, partida->avance);
        float superficie = centro.y + obstaculo.tamano.y / 2;

        //Revisa si Shark está encima en X y Z
        bool dentro_x = fabsf(heroe->posicion.x - centro.x) < obstaculo.tamano.x * .5f + .3f;
        bool dentro_z = fabsf(heroe->posicion.z - centro.z) < obstaculo.tamano.z * .5f + .3f;

        //Comprueba si los pies alcanzan la superficie al bajar
        if (dentro_x && dentro_z && heroe->posicion.y >= superficie - .002f && altura_buscada <= superficie)
        {
            altura_buscada = superficie;
            heroe->en_suelo = true;
        }
    }
    //Devuelve la altura final
    return altura_buscada;
}


// Aplica el salto y la gravedad. Detiene a Shark en el piso o en una plataforma.
static void mover_vertical(Partida *partida, float segundos, bool salto)
{   
    //Inicia el salto
    Heroe *heroe = &partida->heroe;
    if (salto && heroe->en_suelo)
        heroe->velocidad_y = 5.5f;

    //Aplica gravedad y calcula la nueva altura
    heroe->velocidad_y -= 12.0f * segundos;
    Vector3 intento = heroe->posicion;
    intento.y += heroe->velocidad_y * segundos;
    heroe->en_suelo = intento.y <= 0;

    //revisa qué hay arriba o abajo
    if (heroe->velocidad_y <= 0)
        intento.y = revisar_aterrizaje(partida, intento.y);
    else if (choca_solido(partida, intento))
    {
        intento.y = heroe->posicion.y;
        heroe->velocidad_y = 0;
    }

    //Guarda la altura final
    heroe->posicion.y = fmaxf(0, intento.y);
    if (heroe->en_suelo)
        heroe->velocidad_y = 0;
}

// Junta movimiento, salto y animación de los pasos.
static void mover_heroe(Partida *partida, Vector3 direccion, float velocidad, bool salto, float segundos)
{   
    //Guarda la posición y mueve a Shark
    Heroe *heroe = &partida->heroe;
    Vector3 posicion_anterior = heroe->posicion;

    //Guarda la posición y mueve a Shark
    mover_horizontal(partida, direccion, velocidad * segundos);
    mover_vertical(partida, segundos, salto);

    //Anima los pasos si hubo desplazamiento
    Vector3 movimiento = Vector3Subtract(heroe->posicion, posicion_anterior);
    movimiento.y = 0;
    if (Vector3LengthSqr(movimiento) > .000001f)
        heroe->animacion += segundos * 12;

    //se queda quieto
    else
    {
        float reposo = roundf(heroe->animacion / PI) * PI;
        heroe->animacion = Lerp(heroe->animacion, reposo, fminf(1, segundos * 12));
    }
}

// Crea un pulso hacia el Vigilante y lo agrega al principio de la lista.
static void disparar(Partida *partida)
{

    //Revisa la recarga y reserva memoria
    if (partida->recarga > 0)
        return;

    Pulso *pulso = malloc(sizeof(*pulso));
    if (!pulso)
        return;

    //Calcula hacia donde disparar
    Vector3 salida = Vector3Add(partida->heroe.posicion, (Vector3){0, .9f, 0});
    Vector3 destino = Vector3Add(partida->villano, (Vector3){0, 1.12f, 0});
    Vector3 direccion = Vector3Subtract(destino, salida);

    //Configura el pulso y lo mete al inicio de la lista
    if (Vector3LengthSqr(direccion) < .001f)
        direccion = (Vector3){0, 0, -1};
    pulso->posicion = salida;
    pulso->velocidad = Vector3Scale(Vector3Normalize(direccion), 14.0f);
    pulso->tiempo = 1.8f;
    pulso->siguiente = partida->pulsos;

    partida->pulsos = pulso;
    partida->recarga = DURACION_RECARGA;
}

// Avanza cada pulso. Si impacta o caduca, conecta su vecino anterior con el siguiente.
static void actualizar_pulsos(Partida *partida, float segundos)
{
    //esta la agrego la ia pero le medio entendi 
    //Prepara la detección y el recorrido
    Vector3 centro = Vector3Add(partida->villano, (Vector3){0, 1.12f, 0});
    BoundingBox zona_villano = caja(centro, (Vector3){.61f, 1.0f, .53f});
    Pulso *anterior = NULL;
    Pulso *pulso = partida->pulsos;

    while (pulso != NULL)//Actualiza el pulso actual
    {
        Pulso *siguiente = pulso->siguiente;
        pulso->posicion = Vector3Add(pulso->posicion, Vector3Scale(pulso->velocidad, segundos));
        pulso->tiempo -= segundos;
        bool impacto = CheckCollisionBoxSphere(zona_villano, pulso->posicion, .16f);


        //Saca el pulso de la lista y lo libera
        if (impacto || pulso->tiempo <= 0)
        {
            if (anterior == NULL)
                partida->pulsos = siguiente;
            else
                anterior->siguiente = siguiente;
            free(pulso);

            if (impacto)//Aplica el efecto del impacto
            {
                partida->aturdido = 1.65f;
                if (puerta_cerrada(partida))
                    partida->sellos++;
                cambiar_expresion(TRISTE);
            }
        }
        else//Pasa al siguiente pulso
            anterior = pulso;

        pulso = siguiente;
    }
}

// Resta una vida y evita perder varias vidas de un solo golpe.
static void herir(Partida *partida)
{
    //revisa si Shark esta protegido(parpadeo despues de perder una vida)
    if (partida->invencible > 0)
        return;

    partida->vida--;//quitamos una vida 
    partida->invencible = 1.8f;// nos hacemos invencibles por 1.8s

    if (partida->vida > 0) //alejamos a el villano y lo ponemos happy
    {
        partida->villano.z = partida->heroe.posicion.z - 5.5f;
        partida->aturdido = .45f;
        cambiar_expresion(FELIZ);
    }
}

// Cuenta lo que falta para recuperar el pulso, recibir daño o volver a perseguir.
static void avanzar_relojes(Partida *partida, float segundos)
{   //Suma segundos a avance, el tiempo acumulado que también usan las barreras móviles.
    partida->avance += segundos;

    //Resta segundos a la recarga del pulso. Cuando llega a 0, Shark puede volver a disparar.
    partida->recarga = fmaxf(0, partida->recarga - segundos);

    //Resta segundos a la protección de Shark. Cuando llega a 0, puede volver a recibir daño.
    partida->invencible = fmaxf(0, partida->invencible - segundos);

    //Detecta cuándo se recupera el Villano
    //Ayuda de IA no me habia dado cuenta que me faltaba esta parte y lo agrego 
    bool estaba_aturdido = partida->aturdido > 0;
    partida->aturdido = fmaxf(0, partida->aturdido - segundos);
    if (estaba_aturdido && partida->aturdido == 0)
        cambiar_expresion(ENOJADO);
}

// Gira hacia Shark y lo sigue por el piso. Devuelve la distancia antes de avanzar.
static float mover_vigilante(Partida *partida, bool persigue, float segundos)
{   //seguimiento del villano 

    //Calcula hacia dónde esta Shark
    Vector3 hacia_heroe = Vector3Subtract(partida->heroe.posicion, partida->villano);//resta y saca el vector
    hacia_heroe.y = 0;//el villano no salta
    float distancia = Vector3Length(hacia_heroe);//obtenemos la distancia 
    if (distancia <= .01f)//detecta que lo tocamos 
        return distancia;

    // Gira al Vigilante
    partida->giro_villano = atan2f(hacia_heroe.x, hacia_heroe.z) * RAD2DEG;

    //Avanza si puede perseguirlo ayuda de IA
    if (persigue && partida->aturdido == 0)
    {
        float velocidad = nivel_actual(partida->nivel)->velocidad_villano;
        float parte_del_camino = fminf(1, velocidad * segundos / distancia);
        partida->villano = Vector3Add(partida->villano, Vector3Scale(hacia_heroe, parte_del_camino));
        partida->paso_villano += segundos * 9;
    }
    //Devuelve la distancia inicial
    return distancia;
}

// Comprueba el contacto con el Vigilante y las trampas rojas del nivel .
static void revisar_dano(Partida *partida, bool persigue, float distancia)
{
    //Revisa si el Vigilante alcanza a Shark y si si lo hiere
    if (persigue && partida->aturdido == 0 && distancia < .76f && partida->heroe.posicion.y < 1.1f)
        herir(partida);

    //Prepara la revisión de trampas
    const Nivel *nivel = nivel_actual(partida->nivel);
    BoundingBox cuerpo = caja_heroe(partida->heroe.posicion);
    for (int i = 0; i < nivel->total; i++)
    {  

        //Recorre los obstáculos
        Obstaculo obstaculo = nivel->obstaculos[i];
        if (obstaculo.tipo == TRAMPA && CheckCollisionBoxes(cuerpo, caja_obstaculo(obstaculo, partida->avance)))
            herir(partida);
    }
}

// Lee las teclas que se mantienen presionadas. Normalizar evita correr más en diagonal.
static Vector3 leer_direccion(void)
{   //Lineas del teclado
    bool izquierda = IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT);
    bool derecha = IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT);
    bool adelante = IsKeyDown(KEY_W) || IsKeyDown(KEY_UP);
    bool atras = IsKeyDown(KEY_S) || IsKeyDown(KEY_DOWN);

    // Construye y devuelve la dirección
    return Vector3Normalize((Vector3){izquierda - derecha, 0, adelante - atras});
}

// Se considera cruzada la meta cuando Shark llega al centro de la puerta.
static bool cruzo_meta(const Partida *partida)
{
    //Obtiene la posición de Shark
    Vector3 posicion = partida->heroe.posicion;

    //Comprueba las dos condiciones y devuelve el resultado
    return posicion.z >= META && fabsf(posicion.x) < 1.25f;
}

// Cada vuelta lee el teclado y resuelve movimiento, pulsos, daño y salida, en ese orden.

Resultado actualizar_partida(Partida *partida, float segundos)
{
    //Lee los controles
    Vector3 direccion = leer_direccion();
    bool salto = IsKeyPressed(KEY_SPACE);
    float velocidad = IsKeyDown(KEY_LEFT_SHIFT) ? 8.5f : 6.0f;//VELOCIDAD DE SHARK
    if (IsKeyDown(KEY_F))
        disparar(partida);

    //Divide el tiempo en pasos pequeños para evitar que el personaje pase barreras en caso de perder FPS
    //Esto lo agrego una IA como medida de seguridad perooo lo entendi 
    while (segundos > 0)
    {
        float paso = fminf(segundos, 1.0f / 120.0f);
        segundos -= paso;
        avanzar_relojes(partida, paso);
        mover_heroe(partida, direccion, velocidad, salto, paso);
        salto = false;

        //Actualiza al Vigilante, los pulsos y el daño
        bool persigue = partida->nivel < TOTAL_NIVELES - 1 || puerta_cerrada(partida);
        float distancia = mover_vigilante(partida, persigue, paso);
        actualizar_pulsos(partida, paso);
        revisar_dano(partida, persigue, distancia);

        //Decide que pasa con la partida
        if (partida->vida <= 0)
            return PIERDE;
        if (cruzo_meta(partida))
        {
            if (partida->nivel == TOTAL_NIVELES - 1)
                return GANA;

            partida->nivel++;
            iniciar_nivel(partida);
            return SIGUE;
        }
    }
    return SIGUE;
}

// Sigue a Shark desde atrás. Con Q, mira desde el frente hacia el Vigilante.
Camera3D camara_partida(const Partida *partida, bool mirar_atras)
{   
    //Posición de Shark y configuración inicial
    //ayuda de IA
    Vector3 heroe = partida->heroe.posicion;
    Camera3D camara = {.up = {0, 1, 0}, .fovy = 54, .projection = CAMERA_PERSPECTIVE};

    //Vista hacia el Vigilante
    //Ayuda de IA
    if (mirar_atras)
    {
        float mira_z = Clamp(partida->villano.z, heroe.z - 13, heroe.z - 2);
        camara.position = (Vector3){heroe.x + 1.0f, 3.2f + heroe.y * .3f, heroe.z + 4.7f};
        camara.target = (Vector3){partida->villano.x, .9f, mira_z};
        camara.fovy = 55;
    }
    //Vista normal y retorno de la que estemos usando 
    //ayuda de IA para las coordenadas 
    else
    {
        camara.position = (Vector3){heroe.x * .58f, 3.9f + heroe.y * .45f, heroe.z - 7.9f};
        camara.target = (Vector3){heroe.x * .78f, .92f + heroe.y * .55f, heroe.z + 3.3f};
    }
    return camara;
}
