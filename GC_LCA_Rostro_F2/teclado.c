#include <stdio.h>
#include <stdlib.h>
#include <GL/glut.h>
#include "teclado.h"
#include "expresiones.h"
#include "render.h"
 
#define TECLA_ESC 27
 
void teclado(unsigned char tecla, int x, int y)
{
    (void)x; // no se usan, pero GLUT exige la firma con (tecla, x, y)
    (void)y;
 
    switch (tecla)
    {
    // --- Expresiones ---
    case '1':
        aplicar_expresion(EXPRESION_SERIO);
        break;
    case '2':
        aplicar_expresion(EXPRESION_FELIZ);
        break;
    case '3':
        aplicar_expresion(EXPRESION_ENOJADO);
        break;
    case '4':
        aplicar_expresion(EXPRESION_TRISTE);
        break;
 
    // --- Escala (como tr1.c: s / d) ---
    case 's':
    case 'S':
        rostro_escalar(0.9f);
        return;
    case 'd':
    case 'D':
        rostro_escalar(1.1f);
        return;
 
    // --- Traslacion (como tr1.c) ---
    case 'y':
    case 'Y':
        rostro_trasladar(0.1f, 0.0f);
        return;
    case 't':
    case 'T':
        rostro_trasladar(-0.1f, 0.0f);
        return;
    case 'z':
    case 'Z':
        rostro_trasladar(0.0f, 0.1f);
        return;
    case 'a':
    case 'A':
        rostro_trasladar(0.0f, -0.1f);
        return;
 
    // --- Cambiar tono de la textura ---
    case 'f':
    case 'F':
        rostro_cambiar_tono();
        return;

    // --- Alternar modo solido / alambrico ---
    case 'w':
    case 'W':
        rostro_alternar_modo();
        return;

    // --- Prender/apagar el mallado (aristas + puntos) ---
    case 'm':
    case 'M':
        rostro_alternar_malla();
        return;
 
    // --- Reset ---
    case 'r':
    case 'R':
        rostro_reset();
        return;
 
    // --- Salir ---
    case 'q':
    case 'Q':
    case TECLA_ESC:
        exit(EXIT_SUCCESS);
    default:
        return; // tecla no reconocida: no hace falta redibujar
    }
 
    printf("Expresion actual: %s\n", nombre_expresion(expresion_actual()));
    glutPostRedisplay();
}
 
void teclas_especiales(int key, int x, int y)
{
    (void)x;
    (void)y;
 
    switch (key)
    {
    case GLUT_KEY_RIGHT: rostro_rotar(0.0f,  5.0f, 0.0f); break;
    case GLUT_KEY_LEFT:  rostro_rotar(0.0f, -5.0f, 0.0f); break;
    case GLUT_KEY_UP:    rostro_rotar( 5.0f, 0.0f, 0.0f); break;
    case GLUT_KEY_DOWN:  rostro_rotar(-5.0f, 0.0f, 0.0f); break;
    case GLUT_KEY_F1:    rostro_rotar(0.0f, 0.0f,  5.0f); break;
    case GLUT_KEY_F2:    rostro_rotar(0.0f, 0.0f, -5.0f); break;
    }
}