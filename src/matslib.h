#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <raylib.h>
#include "rlgl.h"
//#include "matslib.h"

/*//nombres de los archivos
#define nom_aristas "assets/aristas_default.csv"
#define nom_vertices "assets/vertices_default.csv"
//#define nom_aristas_feliz "aristas_feliz.csv"
#define nom_aristas_feliz "aristas_default.csv"
#define nom_vertices_feliz "assets/vertices_feliz.csv"
//#define nom_aristas_enojado "aristas_enojado.csv"
#define nom_aristas_enojado "aristas_default.csv"
#define nom_vertices_enojado "assets/vertices_enojado.csv"
//#define nom_aristas_triste "aristas_triste.csv"
#define nom_aristas_triste "aristas_default.csv"
#define nom_vertices_triste "assets/vertices_triste.csv"
#define nom_triangulos "assets/triangulos.csv"

//AGREGAR
#define TEX_WIDTH 1024
#define TEX_HEIGHT 1024

#define RADIO_OJO 0.07f

//animacion
#define FRAMES_ANIM 30

//Estructuras para los grafos
typedef struct Vertice Vertice;
typedef struct Arista Arista;
typedef struct Triangulo Triangulo;

//Funciones para vertices
void leerArchivoVertices(Vertice **grafo, char nombre_archivo[]);
void agregarVertice(Vertice **grafo, Vertice *punto);
Vertice *crearNodoVertice(Vertice *punto);
void imprimirVertices(Vertice *grafo);
Vertice *buscarPorLabel(Vertice *grafo, const char label[]);

//Funciones para aristas
void leerArchivoAristas(Vertice **grafo, char nombre_archivo[]);
void agregarArista(Vertice *grafo, char origen[], char destino[]);
Arista *crearNodoArista(Vertice *grafo, char destino[]);
void imprimirAristas(Vertice *grafo);

//Funciones para triangulos
void leerArchivoTriangulos(Triangulo **triangulos, char nombre_archivo[]);
void agregarTriangulo(Triangulo **ls, int v1, int v2, int v3, int rgb[]);
Triangulo *crearNodoTriangulo();
Vertice *buscarVertice(Vertice *grafo, int id);
int *buscarLabel(char label[]);
void pintarTrianguloTextura(float u1, float v1, float u2, float v2,
                            float u3, float v3, int r, int g, int b);
void calcularNormal(Vertice *a, Vertice *b, Vertice *c, float n[3]);

void imprimirTeclas();

//funciones de opengl
//void display(void);
void init();
void cargar_textura(void);
void guardarCoordsTextura();
//void reshape(int width, int height);
void arrows(unsigned char key, int x, int y);
void teclasEspeciales(int key, int x, int y);

//funciones para los ojos
void dibujarOjo(float cx, float cy, float cz, float hx, float hy);
int medidasOjo(int lado, float *cx, float *cy, float *cz, float *hx, float *hy);

//Animacion
void interpolar_movimiento(GLfloat *eje, float pos_base, float pos_destino, float iframe, float mframe);
void iniciarTransicion(char nombre_vertices[]);
void actualizarAnimacion(int valor);
void cambiarExpresion(char nombre_vertices[]);

void imprimirDatos();

//liberado de memoria
void limpiarGrafo(Vertice **grafo);
void limpiarArista(Arista **ls);
void limpiarTriangulo(Triangulo **triangulos);*/

// Nombres de los archivos CSV
#define nom_aristas          "aristas_default.csv"
#define nom_vertices         "vertices_default.csv"
#define nom_aristas_feliz    "aristas_default.csv"
#define nom_vertices_feliz   "vertices_feliz.csv"
#define nom_aristas_enojado  "aristas_default.csv"
#define nom_vertices_enojado "vertices_enojado.csv"
#define nom_aristas_triste   "aristas_default.csv"
#define nom_vertices_triste  "vertices_triste.csv"
#define nom_triangulos       "triangulos.csv"

#define TEX_WIDTH  1024
#define TEX_HEIGHT 1024
#define RADIO_OJO  0.07f
#define FRAMES_ANIM 30

typedef struct Arista Arista;

typedef struct Vertice {
    int id;
    char label[25];
    float x, y, z;
    float u, v;
    float bx, by, bz;
    float dx, dy, dz;
    char area[27];
    struct Vertice *sig;
    struct Arista *ls;
} Vertice;

typedef struct Arista {
    Vertice *destino;
    struct Arista *sig;
} Arista;

typedef struct Triangulo {
    int v1, v2, v3;
    int rgb[3];
    struct Triangulo *sig;
} Triangulo;

// Variables globales compartidas (definidas en matslib.c)
extern float tex_u[256];
extern float tex_v[256];
extern Vertice *grafo_global;
extern Triangulo *triangulos;
extern Texture2D texturaRostro;
extern int villano;
extern int modo_dibujo;
extern float escala, trans_x, trans_y, trans_z;
extern float rot_x, rot_y, rot_z;

// Funciones de lectura y malla (intactas)
void leerArchivoVertices(Vertice **grafo, char nombre_archivo[]);
void agregarVertice(Vertice **grafo, Vertice *punto);
Vertice *crearNodoVertice(Vertice *punto);
Vertice *buscarPorLabel(Vertice *grafo, const char label[]);

void leerArchivoAristas(Vertice **grafo, char nombre_archivo[]);
void agregarArista(Vertice *grafo, char origen[], char destino[]);
Arista *crearNodoArista(Vertice *grafo, char destino[]);

void leerArchivoTriangulos(Triangulo **triangulos, char nombre_archivo[]);
void agregarTriangulo(Triangulo **ls, int v1, int v2, int v3, int rgb[]);
Triangulo *crearNodoTriangulo();
Vertice *buscarVertice(Vertice *grafo, int id);
int *buscarLabel(char label[]);
void pintarTrianguloTextura(float u1, float v1, float u2, float v2, float u3, float v3, int r, int g, int b);
void calcularNormal(Vertice *a, Vertice *b, Vertice *c, float n[3]);
void guardarCoordsTextura(void);

// Funciones adaptadas a raylib + rlgl
void cargar_textura_raylib(void);
void dibujarRostro(void);
void dibujarOjo(float cx, float cy, float cz, float hx, float hy);
int medidasOjo(int lado, float *cx, float *cy, float *cz, float *hx, float *hy);

void interpolar_movimiento(float *eje, float pos_base, float pos_destino, float iframe, float mframe);
void iniciarTransicion(char nombre_vertices[]);
void actualizarAnimacionRaylib(void);
void cambiarExpresionRaylib(char nombre_vertices[]);

void limpiarGrafo(Vertice **grafo);
void limpiarArista(Arista **ls);
void limpiarTriangulo(Triangulo **triangulos);