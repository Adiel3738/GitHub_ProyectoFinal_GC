#include "cinematica.h"
#include "escena.h"
#include "rostro.h"
#include "raymath.h"
#include <math.h>
#include <stdio.h>
//Para el tamaño de la ventana 
// El tamaño de la ventana se mide en píxeles. MAX_PANTALLAS limita la capacidad de la pila.
enum { ANCHO = 1080, ALTO = 680, MAX_PANTALLAS = 4 };

// Estados que indican qué pantalla debe actualizarse y dibujarse.
typedef enum {
    MENU, HISTORIA, COMBATE, PAUSA, VICTORIA, DERROTA
} Pantalla;

// Pila de pantallas.
typedef struct {
    // El arreglo guarda las pantallas en orden. cantidad indica cuántas estan apiladas.
    Pantalla contenido[MAX_PANTALLAS];
    int cantidad;
} PilaPantallas;

// Guarda el estado general del juego entre un fotograma y el siguiente.
typedef struct {

    // Guarda la partida que esta jugando el usuario. Aqui se actualizan
    // la posicion de Shark, las vidas, los pulsos y el nivel actual.
    Partida partida;

    // Guarda las posiciones de los personajes para dibujar el fondo del
    // menu y la cinematica sin modificar los datos de la partida.
    Partida escena;

    // Guarda la cola de tomas, el tiempo transcurrido y la opcion
    // de dialogo que el jugador eligio durante la cinematica.
    Cinematica historia;

    // Guarda las pantallas apiladas. La de arriba es la pantalla activa.
    // Al quitar PAUSA, vuelve a quedar activa la pantalla anterior.
    PilaPantallas pantallas;

    // Cuando vale true, el ciclo principal termina y el juego se cierra.
    bool salir;

    // Se alterna con la tecla G. Cuando vale true, se dibujan las
    // conexiones entre los vertices del rostro del Vigilante.
    bool mostrar_grafo;

} Aplicacion;



// Prototipo// Procesa controles y avanza el estado de la pantalla activa.
static void actualizar_aplicacion(Aplicacion *aplicacion, float segundos);

//Prototipo// Dibuja un fotograma según la pantalla que quedó activa.
static void dibujar_aplicacion(Aplicacion *aplicacion);

// Abre el juego y repite dos acciones: actualizar datos y dibujar la pantalla.
int main(void)
{
    // El antialiasing 4X ayuda a suavizar los bordes y se pide antes de crear la ventana.
    SetConfigFlags(FLAG_MSAA_4X_HINT);

    InitWindow(ANCHO, ALTO, "El escape de Shark");//Definimos el tamaño y nombre de la ventana 
    if (!IsWindowReady())//validacion de la creacion de la ventana 
        return 1;

    // Se desactiva la tecla de salida automática para usar Escape como regreso al menú.
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);//ponemos los 60 fps 
    if (!cargar_escena())//otra validacion 
    {
        fprintf(stderr, "No se pudo cargar el juego. Ejecuta desde la carpeta que contiene assets.\n");
        liberar_escena();
        CloseWindow();//todo esto sino se carga la esena
        return 1;
    }

    //si todo sale bien se apila el menu en la p0 de nuestro arreglo
    Aplicacion aplicacion = {.pantallas = {{MENU}, 1}};

    //mantiene abierto el juego checando las teclas de salida 
    while (!WindowShouldClose() && !aplicacion.salir)
    {
        // GetFrameTime entrega el tiempo en segundos desde el fotograma anterior.
        float segundos = GetFrameTime();
        //actualiza nuestra app con ese tiempo obteido 
        actualizar_aplicacion(&aplicacion, segundos);
        //dibuja el fotograma de la app 
        dibujar_aplicacion(&aplicacion);
    }
    //liberacion de recursos y cierre de ventanas 
    limpiar_pulsos(&aplicacion.partida);
    liberar_escena();
    CloseWindow();
    return 0;
}

//colores usados
// Cada color tiene rojo, verde, azul y opacidad entre 0 y 255. Menta resalta las acciones principales.
static const Color blanco = {241, 244, 255, 255};
static const Color claro  = {189, 194, 218, 255};
static const Color tinta  = { 12,  16,  35, 255};
static const Color menta  = {135, 251, 218, 255};

//proto// La pantalla activa siempre es la última que se agregó a la pila.
static Pantalla pantalla_actual(const PilaPantallas *pila)
{   //ayuda de ia en esta 
    // Como el primer índice es cero, la cima está una posición antes de cantidad.
    return pila->contenido[pila->cantidad - 1];
}

// ve que pantalla está debajo de la pausa.
static Pantalla pantalla_anterior(const PilaPantallas *pila)
{
    if (pila->cantidad > 1)
        return pila->contenido[pila->cantidad - 2];

    return MENU;
}

// Agrega una pantalla encima de la que se esta mostrando, un push
static void apilar(PilaPantallas *pila, Pantalla pantalla)
{
    if (pila->cantidad < MAX_PANTALLAS)
    {
        pila->contenido[pila->cantidad] = pantalla;
        // Se escribe en el primer indice libre y luego se actualiza la cima de la pila.
        pila->cantidad++;
    }
}

// Quita la pantalla de arriba para regresar a la anterior, un pop
static void desapilar(PilaPantallas *pila)
{
    // El meni se conserva en la base. Bajar cantidad deja visible la pantalla de abajo.
    if (pila->cantidad > 1)
        pila->cantidad--;
}

//Regresa al menu y limpia los pulsos que queden en la partida.
static void volver_al_menu(Aplicacion *aplicacion)
{
    aplicacion->pantallas = (PilaPantallas){{MENU}, 1};
    limpiar_pulsos(&aplicacion->partida);
    cambiar_expresion(NEUTRO);
}


// Abre combate e inicia una partida desde el primer nivel, accion de nuestro boton de jugar desde 0
static void jugar_directo(Aplicacion *aplicacion)
{
    aplicacion->pantallas = (PilaPantallas){{MENU, COMBATE}, 2};
    iniciar_partida(&aplicacion->partida);
}

// Indica si estamos viendo la historia o si está en pausa.
static bool es_historia(const PilaPantallas *pila, Pantalla actual) 
{
    return actual == HISTORIA ||
           (actual == PAUSA && pantalla_anterior(pila) == HISTORIA);
}

// Lee las teclas de pausa, regreso al menú y vista del grafo.
static void leer_teclas(Aplicacion *aplicacion)
{
    PilaPantallas *pila = &aplicacion->pantallas; //primero ubicamos la pila y la pantalla actual
    Pantalla actual = pantalla_actual(pila);

    if (IsKeyPressed(KEY_G))//establesemos G alterna el grafo del rostro
        aplicacion->mostrar_grafo = !aplicacion->mostrar_grafo;
    //Si mostrar_grafo estaba en false, pasa a true y se muestran las conexiones del rostro
    //Si estaba en true, pasa a false y se ocultan.

    // simplemente comprubo que este en otra ventanda diferente a menu para que me lleve al menu ESC
    if (IsKeyPressed(KEY_ESCAPE) && actual != MENU)
    {
        volver_al_menu(aplicacion);
        return;
    }

    //si estamos en historia o combate al presionar p la pantalla de pausa se pone como cima en la pil
    //si no se desapila y se pone en la cima la pantalla anterior
    if (IsKeyPressed(KEY_P))
    {
        if (actual == HISTORIA || actual == COMBATE)
            apilar(pila, PAUSA);
        else if (actual == PAUSA)
            desapilar(pila);
    }
}

// Avanza la historia o la partida segun la pantalla que esté activa.
static void actualizar_aplicacion(Aplicacion *aplicacion, float segundos)
{
    // Se acota a 0.075 s el tiempo usado por el combate y la animación facial si un cuadro tarda demasiado.
    //ayuda de IA
    float segundos_juego = fminf(segundos, .075f);
    leer_teclas(aplicacion);//leemos las teclas


    //consultamos la pantalla actual
    PilaPantallas *pila = &aplicacion->pantallas;
    Pantalla actual = pantalla_actual(pila);

    // R vuelve al inicio de la historia. Si estaba en pausa, también quita la pausa de la pila.
    if (IsKeyPressed(KEY_R) && es_historia(pila, actual))
    {
        iniciar_cinematica(&aplicacion->historia);
        if (actual == PAUSA)
            desapilar(pila);
    }

    //si actual es Historia 

    if (actual == HISTORIA)
    {   //movemos el cronometro y al terminar inicia el juego
        if (avanzar_cinematica(&aplicacion->historia, segundos))
            jugar_directo(aplicacion);
    }
    //si no, actual es combate 
    else if (actual == COMBATE)
    {   //continua la partida 
        Resultado resultado = actualizar_partida(&aplicacion->partida, segundos_juego);

        // El resultado decide que panel se pone sobre el combate y qué gesto muestra el Vigilante.
        if (resultado == GANA || resultado == PIERDE)
        {   //poquito ternario aprendido del doc ceron :)
            apilar(pila, resultado == GANA ? VICTORIA : DERROTA);
            //cambiamos las expreciones del villano 
            cambiar_expresion(resultado == GANA ? TRISTE : FELIZ);
        }
    }

    //ayuda de IA Limita a 0.075 s el avance del combate y la animacion facial por fotograma.
    if (pantalla_actual(pila) != PAUSA)
        animar_rostro(segundos_juego);
}


// Pinta el fondo y lo rellena segun un progreso entre cero y uno
static void barra(Rectangle rectangulo, float progreso, Color fondo, Color lleno)
{
    DrawRectangleRec(rectangulo, fondo);//ayuda de AI
    // Clamp restringe el progreso a 0–1. Por ejemplo, 0.5 pinta la mitad del ancho de la barra.
    rectangulo.width *= Clamp(progreso, 0, 1);
    if (rectangulo.width > 0)
        DrawRectangleRec(rectangulo, lleno);
}

// Dibuja el boton y devuelve true justo cuando se hace clic.
static bool boton(Rectangle rectangulo, const char *texto, bool destacado)
{
    // El choque del punto del ratón con el rectángulo sirve para detectar si está encima del botón.
    bool raton_encima = CheckCollisionPointRec(GetMousePosition(), rectangulo);
    Color color = destacado ? menta : (Color){43, 52, 86, 255};// color de los botones
    DrawRectangleRounded(rectangulo, .22f, 10, raton_encima ? ColorBrightness(color, .2f) : color);
    //cuando esta el mouse encima cambia de color 

    //tamaño del boton
    int tamano = rectangulo.height > 40 ? 21 : 17;
    //x deja un margen de 15 píxeles desde el borde izquierdo.
    int x = (int)rectangulo.x + 15;
    // Se reparte el espacio sobrante arriba y abajo para centrar verticalmente el texto.
    int y = (int)(rectangulo.y + (rectangulo.height - tamano) * .5f);
    DrawText(texto, x, y, tamano, destacado ? tinta : blanco);//DrawText() dibuja la etiqueta en esa posición.
    // Usa texto oscuro (tinta) sobre el botón menta y texto claro (blanco) sobre el azul oscuro.

    //El mouse está encima y acabas de presionar el botón izquierdo
    return raton_encima && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

// Mide el texto para colocarlo en el centro horizontal de la ventana.
static void dibujar_texto_centrado(const char *texto, int y, int tamano, Color color)
{
    int x = (ANCHO - MeasureText(texto, tamano)) / 2;
    DrawText(texto, x, y, tamano, color);
}

// Pone encima de la escena la vida, el nivel, la ruta y el estado del pulso.
static void dibujar_hud(const Partida *partida)
{
    const Nivel *nivel = nivel_actual(partida->nivel);//obtiene el nivel 

    DrawRectangleRounded((Rectangle){23, 22, 355, 104}, .17f, 10, Fade(tinta, .91f));// dibuja el fondo del panel

    DrawText(TextFormat("Nivel %d / %d   %s", partida->nivel + 1, TOTAL_NIVELES, nivel->nombre),
             37, 34, 21, blanco);//arma el texto que DrawText() dibuja.

    DrawText("VIDA", 38, 69, 16, claro);////arma el texto que DrawText() dibuja.

    // Se dibuja una marca por vida inicial. Las vidas que quedan tienen el color rosa.
    for (int i = 0; i < VIDA_INICIAL; i++)
    {   //indicadores de vida 
        Color color = partida->vida > i ? (Color){255, 120, 153, 255} : (Color){62, 65, 96, 255};
        DrawRectangleRounded((Rectangle){91 + i * 28, 68, 22, 14}, .28f, 6, color);//dibuja el fondo del panel 
    }

    // La coordenada Z de Shark dividida entre la meta indica cuánto lleva del nivel y esto nos va dando el progreso.
    DrawText("RUTA", 38, 94, 16, claro);
    barra((Rectangle){91, 97, 264, 7}, partida->heroe.posicion.z / META,
          (Color){58, 64, 92, 255}, nivel->acento);

    //indicador del pulso listo Ayuda de IA
    DrawRectangleRounded((Rectangle){ANCHO - 237, 23, 212, 92}, .17f, 10, Fade(tinta, .91f));
    const char *pulso = partida->recarga > 0 ? "PULSO RECARGANDO" : "PULSO LISTO  [F]";
    DrawText(pulso, ANCHO - 222, 38, 16, menta);

    // Como la recarga cuenta hacia cero, se resta de 1 la fracción pendiente para que la barra vaya llenándose.
    //Ayuda de AI
    barra((Rectangle){ANCHO - 222, 63, 181, 6}, 1 - partida->recarga / DURACION_RECARGA,
          (Color){51, 60, 89, 255}, menta);


    if (partida->nivel == TOTAL_NIVELES - 1) //indicadores de los sellos 
        DrawText(TextFormat("SELLOS ROTOS  %d / %d", partida->sellos, SELLOS), ANCHO - 222, 82, 16, blanco);
    else //si aun no estamos en el ultimo nivel nos muestra algunos mensajes 
        DrawText(partida->aturdido > 0 ? "Vigilante aturdido" : "Vigilante en persecucion",
                 ANCHO - 222, 82, 15, claro);

    DrawRectangle(0, ALTO - 38, ANCHO, 38, Fade(tinta, .92f)); //indicadores de los controless
    dibujar_texto_centrado("WASD / Flechas   Mover   |   Espacio   Saltar   |   F   Pulso   |   Q   Mirar atras   |   P   Pausa",
             ALTO - 26, 16, claro);

    if (partida->puerta_aviso && puerta_cerrada(partida))
    {
        DrawRectangle(ANCHO / 2 - 231, 134, 462, 37, Fade(tinta, .92f));//mensaje de puerta cerrada 
        dibujar_texto_centrado("Lanza pulsos al Vigilante para abrir el umbral.", 144, 18, blanco);
    }
}

// Dibuja el fondo del menú y permite iniciar el juego, la historia o salir.
                static void dibujar_menu(Aplicacion *aplicacion)
                {
                    // Posiciones de Shark y el Vigilante solo para la imagen de fondo del menú.
                    aplicacion->escena.heroe.posicion = (Vector3){1.3f, 0, 8.3f};
                    aplicacion->escena.villano = (Vector3){-.95f, 0, 9.25f};
                    aplicacion->escena.giro_villano = 145;

                    // La cámara fija del menú se ajusta con posición XYZ, punto de mira XYZ y apertura vertical.
                    //ayuda de ia para las coordenadas
                    Camera3D camara = {
                        .position = {1.6f, 2.35f, 5.0f},
                        .target = {.65f, 1.25f, 9.25f},
                        .up = {0, 1, 0},
                        .fovy = 49,
                        .projection = CAMERA_PERSPECTIVE
                    };
                    dibujar_escena(&aplicacion->escena, camara, aplicacion->mostrar_grafo);

                    // texto mostrado en el incio de la partida 
                    DrawRectangleGradientH(0, 0, 780, ALTO, (Color){10, 13, 29, 255}, (Color){10, 13, 29, 0});
                    DrawRectangle(52, 77, 60, 4, menta);
                    DrawText("EL ESCAPE", 52, 100, 69, blanco);
                    DrawText("DE SHARK", 52, 170, 69, menta);
                    DrawText("Cruza tres tramos y despierta antes", 55, 253, 22, claro);
                    DrawText("de que te alcance el Vigilante.", 55, 281, 22, claro);

                    // botones del menu y sus respectivas funciones 
                    if (boton((Rectangle){55, 337, 306, 50}, "Jugar directo  [Enter]", true) || IsKeyPressed(KEY_ENTER))
                        jugar_directo(aplicacion);

                    if (boton((Rectangle){55, 397, 306, 48}, "Ver historia  [H]", false) || IsKeyPressed(KEY_H))
                    {   //vemos la cinematica y jugamos al terminarla 
                        iniciar_cinematica(&aplicacion->historia);
                        apilar(&aplicacion->pantallas, HISTORIA);
                    }

                    //salida
                    if (boton((Rectangle){55, 455, 306, 44}, "Salir", false))
                        aplicacion->salir = true;

                    //demostracion del grafo
                    DrawText("G   Mostrar grafo del rostro", 55, ALTO - 45, 17, claro);
                }

// Dibuja la toma de la cinemática, sus subtítulos y los botones de reproducción.
static void dibujar_historia(Aplicacion *aplicacion, bool pausa)
{
    Cinematica *historia = &aplicacion->historia; //
    PilaPantallas *pila = &aplicacion->pantallas;

    //ayuda de ia, no entendi muy bien las camaras
    Camera3D camara = tomar_escena(historia, &aplicacion->escena);
    dibujar_escena(&aplicacion->escena, camara, aplicacion->mostrar_grafo);
    DrawRectangle(0, 0, ANCHO, 48, tinta);
    DrawRectangle(0, ALTO - 140, ANCHO, 140, tinta);
    DrawText("HISTORIA", 27, 15, 18, menta);

    // La división entre 60 da los minutos y el residuo da los segundos para el reloj mm:ss.
    int segundos = (int)historia->total;
    //contador de tiempo de la cinematica 
    DrawText(TextFormat("%02d:%02d / 01:36", segundos / 60, segundos % 60),
             ANCHO - 163, 15, 18, claro);
    // La barra se llena con la proporción entre el tiempo reproducido y la duración de la historia.
    //ayuda de IA
    barra((Rectangle){0, 48, ANCHO, 3}, historia->total / DURACION_CINE, Fade(claro, .22f), menta);
    dibujar_texto_centrado(subtitulo_cine(historia), ALTO - 117, 21, blanco);

    //opciones durante la cinematica 
    if (opciones_cine(historia))
        dibujar_texto_centrado("1  Hablar del amanecer     /     2  Hablar de casa", ALTO - 87, 16, menta);

    //para pausar y reanudar 
    if (boton((Rectangle){340, ALTO - 54, 135, 36}, pausa ? "Reanudar [P]" : "Pausar [P]", pausa))
    {
        if (pausa)
            desapilar(pila);
        else
            apilar(pila, PAUSA);
    }

    //para reiniciar, tambien quita la pausa si la tiene
    if (boton((Rectangle){486, ALTO - 54, 135, 36}, "Reiniciar [R]", false))
    {
        iniciar_cinematica(historia);
        if (pausa)
            desapilar(pila);
    }
    //salida 
    if (boton((Rectangle){632, ALTO - 54, 100, 36}, "Salir", false))
        volver_al_menu(aplicacion);

    // Durante el último segundo se aumenta la opacidad de una capa oscura para cerrar la historia.
    //detalles que me agrego la IA  y me gusto (oscurece y luego sale la partida)
    if (historia->total > DURACION_CINE - 1 && !pausa)
        DrawRectangle(0, 0, ANCHO, ALTO, Fade(tinta, Clamp(historia->total - DURACION_CINE + 1, 0, 1)));
}

// Muestra las opciones de pausa, victoria o derrota.
static void dibujar_panel_partida(Aplicacion *aplicacion, Pantalla actual)
{

    bool pausa = actual == PAUSA;//si esta en pausa se ponen los mensajes que estan en ese if
    //si no comprueba si es victoria y si no por defecto se asignan los de derrota 
    //si nos alcanza 
    const char *titulo = "El Vigilante te alcanzo";
    const char *detalle = "La salida sigue ahi. Puedes volver a intentarlo.";
    //pausa 
    if (pausa)
    {
        titulo = "En pausa";
        detalle = "La partida se queda donde la dejaste.";
    }//si ganas 
    else if (actual == VICTORIA)
    {
        titulo = "Despertaste";
        detalle = "Abriste la salida y escapaste del sueno.";
    }

// aqui dibija,os lo que .
    DrawRectangle(0, 0, ANCHO, ALTO, Fade(tinta, .70f)); //ventana dende se mostrara lo de arriba
    DrawRectangleRounded((Rectangle){340, 217, 400, 240}, .10f, 12, tinta);
    dibujar_texto_centrado(titulo, 247, 31, blanco);//aqui va lo que esta arriba 
    dibujar_texto_centrado(detalle, 289, 17, claro);//

    const char *accion = pausa ? "Reanudar [P]" : "Volver a jugar [Enter]";// si esta en pausa nos muestra reanudar,
    //si esta en derrota o victoria nos deja volver a jugar 
    if (boton((Rectangle){394, 331, 292, 45}, accion, true) || (!pausa && IsKeyPressed(KEY_ENTER)))//se asignan teclas pa reanudar
        //y volver a jugar 
    {
        if (pausa)
            desapilar(&aplicacion->pantallas);//desapila si es pausa 
        else
            jugar_directo(aplicacion);//manda a jugar otra vez si es cualquiera de las otras dos 
    }

    if (boton((Rectangle){394, 385, 292, 43}, "Volver al menu [Esc]", false))// y la opcion de volver al menu
        volver_al_menu(aplicacion);
}

// Dibuja el tramo con su cámara y después coloca el HUD en 2D.
static void dibujar_partida(Aplicacion *aplicacion, Pantalla actual)
{

    //Usa la partida actual y prepara la camara
    Partida *partida = &aplicacion->partida;
    Camera3D camara = camara_partida(partida, IsKeyDown(KEY_Q));

    //Dibuja el mundo y luego la interfaz
    dibujar_escena(partida, camara, aplicacion->mostrar_grafo);
    dibujar_hud(partida);

    // La capa oscura desaparece durante el primer medio segundo del primer nivel.
    if (actual == COMBATE && partida->nivel == 0 && partida->avance < .5f)
        DrawRectangle(0, 0, ANCHO, ALTO, Fade(tinta, 1 - partida->avance * 2));

   // Pone el panel encima cuando correspond
    if (actual == PAUSA || actual == VICTORIA || actual == DERROTA)
        dibujar_panel_partida(aplicacion, actual);
}

// Dibuja un fotograma de la pantalla activa y lo presenta en la ventana.
static void dibujar_aplicacion(Aplicacion *aplicacion)
{
    //Consulta cuál es la pantalla activa
    Pantalla actual = pantalla_actual(&aplicacion->pantallas);

    // BeginDrawing y EndDrawing enmarcan todo el dibujo del fotograma.
    BeginDrawing();
    //como en open gl
    ClearBackground((Color){17, 20, 40, 255});
    
    //Elige qué función de dibujo usar
    if (actual == MENU)
        dibujar_menu(aplicacion);
    else if (es_historia(&aplicacion->pantallas, actual))
        dibujar_historia(aplicacion, actual == PAUSA);
    else
        dibujar_partida(aplicacion, actual);

    EndDrawing();
}

