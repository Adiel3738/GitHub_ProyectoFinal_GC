# El escape de Shark (Como pienso que debe quedar)

Videojuego de aventura y escape en tercera persona, desarrollado en C con Raylib. El jugador despierta dentro de un sueño y debe atravesar tres niveles mientras escapa de un villano que lo persigue. 
Para despertar, tendrá que superar los obstáculos y cruzar la puerta final.

## Historia

Shark despierta dentro de un sueño inspirado en un mundo fantástico. Un villano lo persigue sin descanso. 
En cada nivel aparecen nuevos obstáculos y aumenta la dificultad. La meta es llegar al final del último nivel y cruzar la puerta de la habitación para despertar.

## Características planeadas

- Juego para un jugador y de funcionamiento local.
- Vista en tercera persona.
- Tres niveles con obstáculos diferentes.
- Movimiento del personaje y salto.
- Persecución y colisiones con el villano.
- Cinemática de introducción con duración de 1.5 a 3 minutos.
- Cámara dinámica para acompañar la historia y el juego.
- Menú, pausa, HUD y estados de victoria y derrota.
- Modelado y animación del rostro del villano.
- Texturas para personajes y escenarios.
- Iluminación para el escenario y los personajes.
- Guardado local del progreso, si se alcanza a implementar.

## Tecnologías

- Lenguaje: C
- Biblioteca gráfica: Raylib USANDO BASE DE OPEN GL
- Control de versiones: Git y GitHub

## Estructura del proyecto

```text
ElEscapeDeShark/
├── src/
│   ├── main.c
│   ├── juego.c
│   ├── juego.h
│   ├── jugador.c
│   ├── jugador.h
│   ├── villano.c
│   ├── villano.h
│   ├── escenario.c
│   ├── escenario.h
│   ├── obstaculos.c
│   ├── obstaculos.h
│   ├── camara.c
│   ├── camara.h
│   ├── cinematica.c
│   ├── cinematica.h
│   ├── render.c
│   ├── render.h
│   ├── estructuras.c
│   ├── estructuras.h
│   ├── archivo.c
│   ├── archivo.h
│   └── tipos.h
├── Complementos/
│   ├── texturas/
│   ├── modelos/
│   ├── sonidos/
│   └── shaders/
├── datos/
│   ├── rostro_nodos.txt
│   ├── rostro_conexiones.txt
│   └── rostro_triangulos.txt
├── docs/
│   └── documento_final.pdf
