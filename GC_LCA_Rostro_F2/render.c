#include <stdio.h>
#include <math.h>
#include <GL/glut.h>
#include "render.h"
#include "grafo.h"

// Transformaciones globales (mismos nombres y logica que tr1.c)
#define ESCALA_INICIAL 2.5f

static GLfloat rot_x = 0.0f;
static GLfloat rot_y = 0.0f;
static GLfloat rot_z = 0.0f;

static GLfloat tras_y = 0.0f;
static GLfloat tras_z = 0.0f;

static GLfloat scale = ESCALA_INICIAL;

// Centro aproximado del rostro (para que rote sobre si mismo)
#define CENTRO_X 0.0f
#define CENTRO_Y 0.1f

// Con camara en perspectiva el modelo debe alejarse del near plane
// o se recorta; esta distancia fija empuja todo hacia adentro de la escena
#define DISTANCIA_CAMARA -5.0f

// Textura (tablero generado por codigo, como tr1.c)
#define TEX_WIDTH 64
#define TEX_HEIGHT 64

// Dos tonos de textura: 0 = claro (el de tr1.c), 1 = mas moreno
static GLuint tex_rostro_id[2];
static int tono_actual = 0;

// ---------------------------------------------------------------------
// Donde dibujar: los triangulos se leen de data/rostro_triangulos.txt
// Formato: la primera linea es el total; despues una linea por triangulo:
//     nodoA nodoB nodoC pintar region
// pintar = 1 se dibuja con textura, pintar = 0 se deja sin pintar.
// (la region es solo una etiqueta para ubicarse en el archivo)
// ---------------------------------------------------------------------
#define RUTA_TRIANGULOS "data/rostro_triangulos.txt"
#define MAX_TRIANGULOS 2000

static int triangulos[MAX_TRIANGULOS][4]; // a, b, c, pintar
static int total_triangulos = 0;

static void cargar_triangulos(void)
{
    FILE *f = fopen(RUTA_TRIANGULOS, "r");
    if (f == NULL)
    {
        fprintf(stderr, "No se pudo abrir '%s'\n", RUTA_TRIANGULOS);
        return;
    }

    int n;
    if (fscanf(f, "%d", &n) != 1 || n <= 0 || n > MAX_TRIANGULOS)
    {
        fprintf(stderr, "Formato invalido en '%s'\n", RUTA_TRIANGULOS);
        fclose(f);
        return;
    }

    char region[32];
    for (int i = 0; i < n; i++)
    {
        int leidos = fscanf(f, "%d %d %d %d %31s",
                            &triangulos[i][0], &triangulos[i][1],
                            &triangulos[i][2], &triangulos[i][3], region);

        // validar la lectura y que los nodos existan
        if (leidos != 5 ||
            triangulos[i][0] < 0 || triangulos[i][0] >= total_nodos ||
            triangulos[i][1] < 0 || triangulos[i][1] >= total_nodos ||
            triangulos[i][2] < 0 || triangulos[i][2] >= total_nodos)
        {
            fprintf(stderr, "Error leyendo el triangulo %d de '%s'\n", i, RUTA_TRIANGULOS);
            break;
        }
        total_triangulos++;
    }

    fclose(f);
    printf("Triangulos cargados: %d\n", total_triangulos);
}

// Coordenadas de textura (u, v): salen de x, y y se ajustan para que el
// rostro quede dentro de 0 a 1. Se usa la posicion BASE, asi la textura
// se mueve junto con los nodos cuando cambia la expresion.
static float coord_u(float x)
{
    return x * 0.9f + 0.5f;
}

static float coord_v(float y)
{
    return (y - CENTRO_Y) * 0.9f + 0.5f;
}

// Crea una textura de tablero con dos colores (r, g, b) y guarda su id en *id
static void crear_textura(GLuint *id,
                          int r1, int g1, int b1,
                          int r2, int g2, int b2)
{
    GLubyte imagen[TEX_HEIGHT][TEX_WIDTH][3];

    for (int i = 0; i < TEX_HEIGHT; i++)
    {
        for (int j = 0; j < TEX_WIDTH; j++)
        {
            int res = (((i & 0x8) == 0) ^ ((j & 0x8) == 0)) * 255;

            if (res)
            {
                imagen[i][j][0] = (GLubyte)r1;
                imagen[i][j][1] = (GLubyte)g1;
                imagen[i][j][2] = (GLubyte)b1;
            }
            else
            {
                imagen[i][j][0] = (GLubyte)r2;
                imagen[i][j][1] = (GLubyte)g2;
                imagen[i][j][2] = (GLubyte)b2;
            }
        }
    }

    glGenTextures(1, id);
    glBindTexture(GL_TEXTURE_2D, *id);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, TEX_WIDTH, TEX_HEIGHT, 0,
                 GL_RGB, GL_UNSIGNED_BYTE, imagen);
}

// Iluminacion y material del rostro (misma configuracion que tr1.c).
// Se hace una sola vez al iniciar: no cambia durante el programa.
static void configurar_luz(void)
{
    glEnable(GL_LIGHTING);
    glEnable(GL_LIGHT0);
    glEnable(GL_NORMALIZE); // la escala altera el largo de las normales

    // Que el reverso del rostro tambien se ilumine al rotarlo
    glLightModeli(GL_LIGHT_MODEL_TWO_SIDE, GL_TRUE);

    GLfloat light_pos[]      = { 2.0f, 3.0f, 4.0f, 1.0f };
    GLfloat light_ambient[]  = { 0.25f, 0.25f, 0.25f, 1.0f };
    GLfloat light_diffuse[]  = { 1.0f, 1.0f, 1.0f, 1.0f };
    GLfloat light_specular[] = { 1.0f, 1.0f, 1.0f, 1.0f };

    glLightfv(GL_LIGHT0, GL_POSITION, light_pos);
    glLightfv(GL_LIGHT0, GL_AMBIENT, light_ambient);
    glLightfv(GL_LIGHT0, GL_DIFFUSE, light_diffuse);
    glLightfv(GL_LIGHT0, GL_SPECULAR, light_specular);

    GLfloat mat_face_ambient[]  = { 0.3f, 0.2f, 0.15f, 1.0f };
    GLfloat mat_face_diffuse[]  = { 0.9f, 0.7f, 0.6f, 1.0f };
    GLfloat mat_face_specular[] = { 0.2f, 0.2f, 0.2f, 1.0f };

    glMaterialfv(GL_FRONT_AND_BACK, GL_AMBIENT, mat_face_ambient);
    glMaterialfv(GL_FRONT_AND_BACK, GL_DIFFUSE, mat_face_diffuse);
    glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, mat_face_specular);
    glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 16.0f);
}

// El grafo ya debe estar construido (main.c lo hace antes de abrir la ventana)
void inicializar_ventana(int *argc, char **argv, int ancho, int alto, const char *titulo)
{
    glutInit(argc, argv);
    glutInitDisplayMode(GLUT_RGB | GLUT_DOUBLE | GLUT_DEPTH);
    glutInitWindowSize(ancho, alto);
    glutInitWindowPosition(200, 200);
    glutCreateWindow(titulo);
    glClearColor(1.0f, 1.0f, 1.0f, 0.0f);
    glEnable(GL_DEPTH_TEST);

    glutReshapeFunc(reshape);

    // Necesitan la ventana (contexto OpenGL) ya creada
    configurar_luz();
    cargar_triangulos();
    crear_textura(&tex_rostro_id[0], 240, 160, 120, 240, 180, 130); // tono claro (tr1.c)
    crear_textura(&tex_rostro_id[1], 196, 128, 88, 200, 142, 98);   // tono mas moreno

    // Requisito Fase 2: el color de la textura debe modularse con la luz
    glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
}

void reshape(int width, int height)
{
    if (height == 0) height = 1;
    glViewport(0, 0, (GLsizei)width, (GLsizei)height);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();

    float aspect = (float)width / (float)height;

    // Camara en perspectiva 
    // fovy=45, near=0.1, far=50: el rostro cabe sobradamente en ese rango
    // una vez que se aleja con DISTANCIA_CAMARA en display().
    gluPerspective(45.0, aspect, 0.1, 50.0);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

void rostro_rotar(float d_x, float d_y, float d_z)
{
    rot_x += d_x;
    rot_y += d_y;
    rot_z += d_z;
    glutPostRedisplay();
}

void rostro_trasladar(float d_y, float d_z)
{
    tras_y += d_y;
    tras_z += d_z;
    glutPostRedisplay();
}

void rostro_escalar(float factor)
{
    scale *= factor;
    if (scale < 0.2f) scale = 0.2f;
    if (scale > 10.0f) scale = 10.0f;
    glutPostRedisplay();
}

void rostro_reset(void)
{
    rot_x = rot_y = rot_z = 0.0f;
    tras_y = tras_z = 0.0f;
    scale = ESCALA_INICIAL;
    glutPostRedisplay();
}

// Cambia entre el tono claro y el tono mas moreno
void rostro_cambiar_tono(void)
{
    tono_actual = !tono_actual;
    glutPostRedisplay();
}

// Alterna entre modo solido texturizado (GL_FILL) y modo alambrico (GL_LINE)
// (sugerencia del PDF, Nota Bene)
static int modo_alambre = 0;

void rostro_alternar_modo(void)
{
    modo_alambre = !modo_alambre;
    glPolygonMode(GL_FRONT_AND_BACK, modo_alambre ? GL_LINE : GL_FILL);
    glutPostRedisplay();
}

// Prende/apaga el dibujo de las aristas del grafo y los puntos rojos (nodos)
// encima del rostro texturizado
static int mostrar_malla = 1;

void rostro_alternar_malla(void)
{
    mostrar_malla = !mostrar_malla;
    glutPostRedisplay();
}

// Calcula la normal de un triangulo con el producto cruz de dos de sus
// aristas (b-a) x (c-a), y la normaliza. Con relieve en Z esta normal ya
// no es siempre (0,0,1), por eso se recalcula triangulo por triangulo.
//aqui si me ayude de IA
static void normal_triangulo(const Vertice *a, const Vertice *b, const Vertice *c,
                              float *nx, float *ny, float *nz)
{
    float ux = b->x - a->x, uy = b->y - a->y, uz = b->z - a->z;
    float vx = c->x - a->x, vy = c->y - a->y, vz = c->z - a->z;

    float cx = uy * vz - uz * vy;
    float cy = uz * vx - ux * vz;
    float cz = ux * vy - uy * vx;

    float len = sqrtf(cx * cx + cy * cy + cz * cz);
    if (len > 0.00001f)
    {
        cx /= len;
        cy /= len;
        cz /= len;
    }

    *nx = cx;
    *ny = cy;
    *nz = cz;
}

// Cuerpecito simple tipo "stickman" debajo de la barbilla, en las mismas
static void dibujar_cuerpo(void)
{
    const float Y_BARBILLA     = -0.42f;
    const float Y_HOMBROS      = Y_BARBILLA - 0.06f;
    const float Y_CADERA       = Y_HOMBROS  - 0.20f;
    const float Y_PIES         = Y_CADERA   - 0.20f;
    const float ANCHO_HOMBROS  = 0.09f;
    const float ANCHO_PIES     = 0.07f;

    glDisable(GL_LIGHTING);
    glDisable(GL_TEXTURE_2D);
    glColor3f(0.1f, 0.1f, 0.1f);

    glLineWidth(3.0f);
    glBegin(GL_LINES);
        // cuello
        glVertex3f(0.0f, Y_BARBILLA, 0.0f);
        glVertex3f(0.0f, Y_HOMBROS, 0.0f);

        // torso
        glVertex3f(0.0f, Y_HOMBROS, 0.0f);
        glVertex3f(0.0f, Y_CADERA, 0.0f);

        // brazos
        glVertex3f(0.0f, Y_HOMBROS, 0.0f);
        glVertex3f(-ANCHO_HOMBROS, Y_CADERA, 0.0f);
        glVertex3f(0.0f, Y_HOMBROS, 0.0f);
        glVertex3f(ANCHO_HOMBROS, Y_CADERA, 0.0f);

        // piernas
        glVertex3f(0.0f, Y_CADERA, 0.0f);
        glVertex3f(-ANCHO_PIES, Y_PIES, 0.0f);
        glVertex3f(0.0f, Y_CADERA, 0.0f);
        glVertex3f(ANCHO_PIES, Y_PIES, 0.0f);
    glEnd();

    // manitas y patitas
    glPointSize(6.0f);
    glBegin(GL_POINTS);
        glVertex3f(-ANCHO_HOMBROS, Y_CADERA, 0.0f);
        glVertex3f(ANCHO_HOMBROS, Y_CADERA, 0.0f);
        glVertex3f(-ANCHO_PIES, Y_PIES, 0.0f);
        glVertex3f(ANCHO_PIES, Y_PIES, 0.0f);
    glEnd();

    glEnable(GL_LIGHTING);
}

void display(void)
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    glPushMatrix(); // Inicio transformaciones

        glTranslatef(0.0f, tras_y, DISTANCIA_CAMARA + tras_z);

        glRotatef(rot_x, 1.0f, 0.0f, 0.0f);
        glRotatef(rot_y, 0.0f, 1.0f, 0.0f);
        glRotatef(rot_z, 0.0f, 0.0f, 1.0f);

        glScalef(scale, scale, scale);

        // Centrar el rostro en el origen para que rote sobre si mismo
        glTranslatef(-CENTRO_X, -CENTRO_Y, 0.0f);

        // Rostro con textura: un triangulo por cada linea marcada con 1 en el archivo
        glEnable(GL_TEXTURE_2D);
        glBindTexture(GL_TEXTURE_2D, tex_rostro_id[tono_actual]);

        glBegin(GL_TRIANGLES);
            for (int i = 0; i < total_triangulos; i++)
            {
                if (triangulos[i][3] == 0) continue; // zona sin pintar

                int ia = triangulos[i][0];
                int ib = triangulos[i][1];
                int ic = triangulos[i][2];

                // normal propia de este triangulo (cambia con el relieve en Z)
                float nx, ny, nz;
                normal_triangulo(&grafo[ia], &grafo[ib], &grafo[ic], &nx, &ny, &nz);
                glNormal3f(nx, ny, nz);

                for (int j = 0; j < 3; j++)
                {
                    int v = triangulos[i][j];
                    glTexCoord2f(coord_u(grafo[v].x_base), coord_v(grafo[v].y_base));
                    glVertex3f(grafo[v].x, grafo[v].y, grafo[v].z);
                }
            }
        glEnd();

        glDisable(GL_TEXTURE_2D);
        glDisable(GL_LIGHTING);

        if (mostrar_malla)
        {
            // Aristas (un poquito al frente de la textura para evitar z-fighting)
            glLineWidth(1.0f);
            glColor3f(0.0f, 0.0f, 0.0f);
            glBegin(GL_LINES);
            for (int i = 0; i < total_nodos; i++)
            {
                NodoVecino *actual = grafo[i].adyacente;
                while (actual != NULL)
                {
                    int destino = actual->destino;
                    glVertex3f(grafo[i].x, grafo[i].y, grafo[i].z + 0.001f);
                    glVertex3f(grafo[destino].x, grafo[destino].y, grafo[destino].z + 0.001f);
                    actual = actual->sig;
                }
            }
            glEnd();

            // Vertices (nodos) en rojo
            glPointSize(4.0f);
            glColor3f(1.0f, 0.0f, 0.0f);
            glBegin(GL_POINTS);
            for (int i = 0; i < total_nodos; i++)
            {
                glVertex3f(grafo[i].x, grafo[i].y, grafo[i].z + 0.002f);
            }
            glEnd();
        }

        glEnable(GL_LIGHTING);

        // Cuerpecito tipo stickman 
        dibujar_cuerpo();

    glPopMatrix(); // Fin transformaciones

    glutSwapBuffers();
}