
# El Escape de Shark

Proyecto final de Graficación por Computadora.

## Descripción

El escape de Shark es un videojuego en 3D desarrollado en lenguaje C utilizando Raylib. El objetivo del jugador es superar diferentes obstáculos y escapar del Vigilante a lo largo de tres tramos.

El proyecto comenzó utilizando OpenGL y GLUT, posteriormente se realizó la migración a Raylib para simplificar el código y facilitar el desarrollo del videojuego.

Uno de los elementos principales del proyecto es el rostro del villano, construido mediante vértices, conexiones y triángulos, permitiendo representar diferentes expresiones faciales.

## Características

- Movimiento del jugador.
- Villano con expresiones faciales.
- Transformaciones geométricas.
- Manejo de cámaras.
- Texturas y shaders. (ayuda de IA)
- Detección de colisiones.
- Cinemática introductoria.
- Tres tramos de juego.
- Sistema de pausa, victoria y derrota.

## Tecnologías utilizadas

- Lenguaje C.
- Raylib 5.5.
- OpenGL.
- Git y GitHub.

## Estructura del proyecto

```text
ProyectoFinal_GC/
│
├── src/
│   ├── main.c
│   ├── juego.c
│   ├── juego.h
│   ├── cinematica.c
│   ├── cinematica.h
│   ├── escena.c
│   ├── escena.h
│   ├── rostro.c
│   └── rostro.h
│
├── assets/
├── doc/
├── bin/
└── README.md


## Ejecución

Para ejecutar el videojuego en Windows, abrir el archivo (Propuesta tomada de la IA):

```text
bin/jugar.bat
```
## Compilación

Para compilar nuevamente el proyecto, ejecutar desde la terminal(Idea tambien tomada de la IA):

```bash
cmd.exe /c bin/compilar.bat
```

Ses busca una compilacion rapida por lo cual decidi tomar esta alternativa


Se requiere tener configurado GCC y Raylib 5.5.

## Villano

El Vigilante es el personaje principal desarrollado para representar los conocimientos adquiridos durante el curso.

Su rostro está construido mediante una malla tridimensional compuesta por:

- 170 vértices.
- 504 aristas.
- 336 triángulos.

El modelo permite realizar animaciones y cambios de expresión mediante la modificación de sus vértices.

## Estructuras de datos utilizadas

- Listas enlazadas.
- Pilas.
- Colas circulares.
- Árboles.
- Grafos.

## Desarrollo del proyecto

El desarrollo se realizó en diferentes etapas:

1. Construcción del rostro utilizando OpenGL.
2. Implementación de expresiones faciales.
3. Migración del villano a Raylib.
4. Simplificación y reorganización de archivos.
5. Desarrollo del escenario y las mecánicas del juego.
6. Integración de la cinemática.
7. Documentación final.

## Autor

Adiel López Cruz

Ingeniería en Informática  
Universidad Veracruzana  
Graficación por Computadora  
2026
