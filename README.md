La Estructura del Proyecto se debe ver algo asi segun Lo que llevo analizado
ElEscapeDeShark/
├── src/
│   ├── main.c             # Ventana y ciclo principal
│   ├── juego.c / juego.h  # Menú, niveles, pausa, victoria y derrota
│   ├── jugador.c / .h     # Shark: correr, saltar y colisiones
│   ├── villano.c / .h     # Persecución, rostro y expresiones
│   ├── escenario.c / .h   # Habitación y los tres niveles
│   ├── obstaculos.c / .h  # Puertas, trampas y plataformas
│   ├── camara.c / .h      # Cámara en tercera persona y tomas
│   ├── cinematica.c / .h  # Introducción, diálogos y subtítulos
│   ├── render.c / .h      # Dibujo 3D y HUD
│   ├── estructuras.c / .h # Listas, pilas, colas y grafos
│   └── archivo.c / .h     # Guardado opcional del progreso
├── complememtos/
│   ├── texturas/
│   ├── modelos/
│   ├── sonidos/
│   └── shaders/
├── datos/
│   ├── rostro_nodos.txt
│   ├── rostro_conexiones.txt
│   └── rostro_triangulos.txt
