//este es el .h
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <raylib.h>
#include <rlgl.h>
//#include "matslib.h"

// Nombres de los archivos CSV
#define nom_aristas          "assets/aristas_default.csv"
#define nom_vertices         "assets/vertices_default.csv"
#define nom_aristas_feliz    "assets/aristas_default.csv"
#define nom_vertices_feliz   "assets/vertices_feliz.csv"
#define nom_aristas_enojado  "assets/aristas_default.csv"
#define nom_vertices_enojado "assets/vertices_enojado.csv"
#define nom_aristas_triste   "assets/aristas_default.csv"
#define nom_vertices_triste  "assets/vertices_triste.csv"
#define nom_triangulos       "assets/triangulos.csv"

#define TEX_WIDTH  1024
#define TEX_HEIGHT 1024
#define RADIO_OJO  0.07f
#define FRAMES_ANIM 30

typedef struct Arista Arista;
typedef struct Vertice Vertice;
typedef struct Arista Arista;
typedef struct Triangulo Triangulo;
typedef struct MovimientoVaso MovimientoVaso;
typedef struct ColaMovimientos ColaMovimientos;

// Estados del turno
#define ESTADO_MOSTRAR  0 // Levanta el vaso al inicio para enseñar dónde está la bola
#define ESTADO_MEZCLAR  1 // Ejecutando los intercambios de la Cola (FIFO)
#define ESTADO_ELEGIR   2 // Esperando el clic del jugador
#define ESTADO_REVELAR  3 // Mostrando el resultado tras el clic

// Variables globales compartidas (definidas en matslib.c)
extern Vertice *grafo_global;
extern Triangulo *triangulos;
extern Texture2D texturaRostro;

// Funciones de lectura y malla (intactas)
void leerArchivoVertices(Vertice **grafo, char nombre_archivo[]);
void agregarVertice(Vertice **grafo, Vertice *punto);
Vertice *crearNodoVertice(Vertice *punto);
Vertice *buscarPorLabel(Vertice *grafo, const char label[]);

void leerArchivoAristas(Vertice **grafo, char nombre_archivo[]);
void agregarArista(Vertice *grafo, char origen[], char destino[]);
Arista *crearNodoArista(Vertice *grafo, char destino[]);
void imprimirAristas(Vertice *grafo);

void leerArchivoTriangulos(Triangulo **triangulos, char nombre_archivo[]);
void agregarTriangulo(Triangulo **ls, int v1, int v2, int v3, int rgb[]);
Triangulo *crearNodoTriangulo();
Vertice *buscarVertice(Vertice *grafo, int id);
int *buscarLabel(char label[]);
void pintarTrianguloTextura(float u1, float v1, float u2, float v2, float u3, float v3, int r, int g, int b);
void calcularNormal(Vertice *a, Vertice *b, Vertice *c, float n[3]);
void guardarCoordsTextura(void);

// Funciones de la Cola (FIFO)
void inicializarCola(ColaMovimientos *c);
void encolarMovimiento(ColaMovimientos *c, int posA, int posB);
int desencolarMovimiento(ColaMovimientos *c, int *posA, int *posB);
void generarMezclaAleatoria(ColaMovimientos *c, int numIntercambios);
void actualizarJuegoVasos(Camera3D *camara);

void initCamara(Camera3D *camara);
void init(Camera3D *camara);
void display(Camera3D *camara);
void teclaPresionada(Camera3D *camara);
void esVasoSeleccionado(Camera3D *camara);
void imprimirTeclas();
void imprimirDatos();

// Funciones adaptadas a raylib + rlgl
void cargarTexturaRaylib(void);
void dibujarRostro();
void dibujarOjo(float cx, float cy, float cz, float hx, float hy);
int medidasOjo(int lado, float *cx, float *cy, float *cz, float *hx, float *hy);

void interpolar_movimiento(float *eje, float pos_base, float pos_destino, float iframe, float mframe);
void iniciarTransicion(char nombre_vertices[]);
void actualizarAnimacionRaylib(void);
void cambiarExpresionRaylib(char nombre_vertices[]);

void limpiarGrafo(Vertice **grafo);
void limpiarArista(Arista **ls);
void limpiarTriangulo(Triangulo **triangulos);