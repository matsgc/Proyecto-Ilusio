#include "matslib.h"

//nodos
typedef struct Vertice
{
	int id;
	char label[25];
	float x, y, z;
	float u, v;
	float bx, by, bz;
	float dx, dy, dz;
	char area[27];
	struct Vertice *sig;
	struct Arista *ls;
}Vertice;
//conexiones
typedef struct Arista
{
	Vertice *destino;
	struct Arista *sig;
}Arista;

typedef struct Triangulo
{
	int v1, v2, v3;
	int rgb[3];
	struct Triangulo *sig;
}Triangulo;

typedef struct MovimientoVaso {
    int posA; // Índice de posición en mesa (0, 1 o 2)
    int posB; // Índice de posición en mesa (0, 1 o 2)
    struct MovimientoVaso *sig;
} MovimientoVaso;

typedef struct ColaMovimientos {
    MovimientoVaso *frente;
    MovimientoVaso *final;
    int cantidad;
} ColaMovimientos;

typedef struct Proyectil {
    Vector3 pos;
    Vector3 vel;
    float radio;
    int esDeJugador; // 1 = ataque tuyo al villano, 0 = ataque del villano hacia ti
    struct Proyectil *sig;
} Proyectil;

typedef struct NodoPila {
    int ronda;
    int vasoElegido;
    bool acerto;
    struct NodoPila *sig;
} NodoPila;

typedef struct PilaHistorial{
    NodoPila *tope;
    int total;
} PilaHistorial;

int texture_id;
float tex_u[256], tex_v[256];
unsigned char imagen[TEX_HEIGHT][TEX_WIDTH][3];

Sound musicaMenu;

float tiempoCinematica = 0.0f;
int contador_frame = 0;
int animando = 0;
PilaHistorial pilaHistorial = { NULL, 0 };

float rot_x = 0.0f;
float rot_y = 180.0f;
float rot_z = 0.0f;

//grafo global
Vertice *grafo_global = NULL;
Triangulo *triangulos = NULL;

float escala = 1.0f;
float trans_x = 0.0f;
float trans_y = 0.85f;
float trans_z = 3.7f;
int modo_dibujo = 1;

int Projection = 3;
int normalizar = 1;
int villano = 0; //0 = normal; 1 = villano

float mesaY = -0.5f;
float vasosZ = 2.3f;
int vasoConPelota = 1;
int vasoHover = -1;
int vasoElegido = -1;
float elevacionVaso[3] = { 0.0f, 0.0f, 0.0f };

Vector3 posVasos[3] = {
    { -1.1f, -0.5f, 2.3f },
    {  0.0f, -0.5f, 2.3f },
    {  1.1f, -0.5f, 2.3f }
};

int estadoJuego = ESTADO_MENU;
ColaMovimientos colaMezcla = { NULL, NULL, 0 };

// Mapeo: puestoVaso[0] dice en qué carril X (-1.1, 0.0, 1.1) está el vaso 0
int carrilDeVaso[3] = { 0, 1, 2 };
float xCarriles[3]  = { -1.1f, 0.0f, 1.1f };

// Variables internas de animación del intercambio actual
static int movActivo = 0;
static int vasoA = -1, vasoB = -1;
static float inicioAx = 0.0f, metaAx = 0.0f;
static float inicioBx = 0.0f, metaBx = 0.0f;
static float progresoMov = 0.0f;
static float velocidadMezcla = 4.2f; // Más alto = mezcla más rápida
static float temporizadorEstado = 0.0f;

int balanceCombate = 50;
int rondaActual = 1;
int rachaAciertos = 0;
static int estadoAnteriorPausa = ESTADO_MOSTRAR;
static int numMovsRonda = 6;

Proyectil *listaProyectiles = NULL;
float retrocesoVillanoZ = 0.0f;
float temblorCamara = 0.0f;

Texture2D texMadera;
Texture2D texLadrillos;

Model modeloMesa;
Model modeloPiso;
Model modeloPared;

void leerArchivoVertices(Vertice **grafo, char nombre_archivo[])
{
	//vamos a abrir el archivo
	FILE *archivo = NULL;
	archivo = fopen(nombre_archivo, "r");
	
	//avr si existe
	if(archivo == NULL){
		puts("no existe el archivo.");
		exit(1);
	}

	//auxiliaaaar
	Vertice *aux = (Vertice *)malloc(sizeof(Vertice));

	//para saltar la cabecera
	fscanf(archivo, "%s", aux->label);
	//como no sabemos cuantas lineas tiene el archivo, ps un while

	while(fscanf(archivo, "%d,%49[^,],%f,%f,%f,%s", 
							&(aux->id),
							aux->label,
							&(aux->x),
							&(aux->y),
							&(aux->z),
							aux->area) == 6){
		agregarVertice(grafo, aux);
	}
	
	free(aux);
	fclose(archivo);
}

void agregarVertice(Vertice **grafo, Vertice *punto)
{
	//vemos si hay punto 
	if(punto == NULL)
		return ;

	//creamos el nuevo vertice
	Vertice *nuevo = crearNodoVertice(punto);

	//lo asignamos
	nuevo->sig = *grafo;
	*grafo = nuevo;

}

Vertice *crearNodoVertice(Vertice *punto)
{
	Vertice *nuevo = (Vertice *) malloc(sizeof(Vertice));

	//inicializamos cada atributo del struct
	nuevo->id = punto->id;
	strcpy(nuevo->label, punto->label);
	nuevo->x = punto->x;
	nuevo->y = punto->y;
	nuevo->z = -punto->z;
	nuevo->bx = nuevo->x;  nuevo->by = nuevo->y;  nuevo->bz = nuevo->z;
	nuevo->dx = nuevo->x;  nuevo->dy = nuevo->y;  nuevo->dz = nuevo->z;
	nuevo->sig = NULL;
	nuevo->ls = NULL;
	strcpy(nuevo->area, punto->area);

	return nuevo;
}

//funcion para imprimir 
void imprimirVertices(Vertice *grafo)
{
	if(grafo == NULL){
		printf("\tid\t|\tlabel\t|\t%27s\t|\tx\t|\ty\t|\tz\t|\tu\t|\tv\n", "area");//para que imprima hasta arriba aun q no haya vertices.
		return;
	}

	imprimirVertices(grafo->sig);

	printf("\t%d\t|\t%s\t|\t%27s\t|\t%.4f\t|\t%.4f\t|\t%.4f\t|\t%.4f\t|\t%.4f\n", grafo->id, grafo->label, grafo->area, grafo->x, grafo->y, grafo->z, grafo->u, grafo->v);
}

Vertice *buscarPorLabel(Vertice *grafo, const char label[])
{
	while(grafo != NULL && strcmp(grafo->label, label) != 0)
		grafo = grafo->sig;
	return grafo;
}

void leerArchivoAristas(Vertice **grafo, char nombre_archivo[])
{
	FILE *archivo = NULL;
	archivo = fopen(nombre_archivo, "r");

	if(archivo == NULL)
	{
		puts("Error. El archivo no existe.");
		exit(1);
	}

	//auxiliaaaar
	char origen[12];
	char destino[12];

	//para saltar la cabecera
	fscanf(archivo, "%11s", origen);

	//como no sabemos cuantas lineas tiene el archivo, ps un while
	while(fscanf(archivo, " %11[^,],%11s", origen, destino) == 2){
		agregarArista(*grafo, origen, destino);
	}
	
	fclose(archivo);

}

void agregarArista(Vertice *grafo, char origen[], char destino[])
{
	//para no volvernos locos (no perder la cabeza)
	Vertice *h_grafo = grafo;
	//hacemos el recorrido del grafo para buscar el origen de la arista
	while(grafo != NULL)
	{
		if(!strcmp(grafo->label, origen))
		{
			Arista *aux = crearNodoArista(h_grafo, destino);
			//verificamos si existe 
			if(aux != NULL)
			{
			aux->sig = grafo->ls;
			grafo->ls = aux;
			}
			break;
		}
		//hacemos el recorrido del grafo
		grafo = grafo->sig;
	}
}

Arista *crearNodoArista(Vertice *grafo, char destino[])
{
	Arista *nuevo = (Arista *)malloc(sizeof(Arista));
	nuevo->destino = NULL;
	nuevo->sig = NULL;

	while(grafo != NULL)
	{
		if(!strcmp(grafo->label, destino))
		{
			nuevo->destino = grafo;
			break;
		}
		grafo = grafo->sig;
	}

	if(nuevo->destino == NULL){
		free(nuevo);
		return NULL;
	}

	return nuevo;
}

void imprimirAristas(Vertice *grafo)
{
	if(grafo == NULL){

		puts("id_origen\t|\tid_destino");
		return;
	}

	imprimirAristas(grafo->sig);

	Arista *ls = grafo->ls;
	while(ls != NULL)
	{
		printf("\t%d\t|\t%d\n", grafo->id, ls->destino->id);
		ls = ls->sig;
	}
}

void leerArchivoTriangulos(Triangulo **triangulos, char nombre_archivo[])////////////////////////////////////////////
{
	FILE *archivo = NULL;
	archivo = fopen(nombre_archivo, "r");

	if(archivo == NULL)
	{
		puts("Error. El archivo de triangulos no existe.");
		exit(1);
	}

	{
		//auxiliaaaar
		char aux[15];
		/*char destino[12];*/
	
		//para saltar la cabecera
		//fgets(label, sizeof(label), archivo);
		fscanf(archivo, "%13s", aux);
	}

	int v1, v2, v3;
	char label[30];
	int *color;
	//como no sabemos cuantas lineas tiene el archivo, ps un while
	while(fscanf(archivo, " %d,%d,%d,%[^\n]", &v1, &v2, &v3, label) == 4){
		color = buscarLabel(label);
		agregarTriangulo(triangulos, v1, v2, v3, color);
		free(color);
	}
	
	fclose(archivo);

}

void agregarTriangulo(Triangulo **ls, int v1, int v2, int v3, int rgb[]){
	Triangulo *nuevo = crearNodoTriangulo();
	nuevo->v1 = v1;
	nuevo->v2 = v2;
	nuevo->v3 = v3;

	for(int i = 0; i < 3; i++)
		nuevo->rgb[i] = rgb[i];

	nuevo->sig = *ls;
	*ls = nuevo;
}

Triangulo *crearNodoTriangulo()
{
	Triangulo *nuevo = (Triangulo *)malloc(sizeof(Triangulo));
	nuevo->v1 = 0;
	nuevo->v2 = 0;
	nuevo->v3 = 0;
	for(int i = 0; i < 3; i++)
		nuevo->rgb[i] = 0;
	nuevo->sig = NULL;

	return nuevo;
}

Vertice *buscarVertice(Vertice *grafo, int id)
{
	while(grafo != NULL && grafo->id != id)
		grafo = grafo->sig;
	return grafo;
}

int *buscarLabel(char label[])
{
	int *rgb = (int *) malloc(sizeof(int) * 3);

	if(!villano){
		if(strstr(label, "ceja") != NULL){
			rgb[0] = 30;  rgb[1] = 20;  rgb[2] = 15;    // cejas oscuras
		}else if(strstr(label, "boca") != NULL){
			rgb[0] = 162; rgb[1] = 117;  rgb[2] = 100;    // boca 
		}else{
			rgb[0] = 230; rgb[1] = 204; rgb[2] = 153;   // piel palida
		}
	}else{
		if(strstr(label, "ceja") != NULL){
			rgb[0] = 30;  rgb[1] = 20;  rgb[2] = 15;    // cejas oscuras
		}else if(strstr(label, "boca") != NULL){
			rgb[0] = 125; rgb[1] = 75;  rgb[2] = 65;    // boca oscuro
		}else{
			rgb[0] = 185; rgb[1] = 135; rgb[2] = 90;   // piel oscura
		}
	}
	
	return rgb;
}

void pintarTrianguloTextura(float u1, float v1, float u2, float v2,
                            float u3, float v3, int r, int g, int b)
{
	// pasamos de (u,v) en [0,1] a pixeles
	float x1 = u1 * (TEX_WIDTH - 1), y1 = v1 * (TEX_HEIGHT - 1);
	float x2 = u2 * (TEX_WIDTH - 1), y2 = v2 * (TEX_HEIGHT - 1);
	float x3 = u3 * (TEX_WIDTH - 1), y3 = v3 * (TEX_HEIGHT - 1);

	// caja que contiene al triangulo
	int minx = (int)floorf(fminf(x1, fminf(x2, x3)));
	int maxx = (int)ceilf (fmaxf(x1, fmaxf(x2, x3)));
	int miny = (int)floorf(fminf(y1, fminf(y2, y3)));
	int maxy = (int)ceilf (fmaxf(y1, fmaxf(y2, y3)));

	// no salirnos de la imagen
	if(minx < 0) minx = 0;
	if(miny < 0) miny = 0;
	if(maxx > TEX_WIDTH - 1)  maxx = TEX_WIDTH - 1;
	if(maxy > TEX_HEIGHT - 1) maxy = TEX_HEIGHT - 1;

	// denominador de las coordenadas baricentricas
	float den = (y2 - y3) * (x1 - x3) + (x3 - x2) * (y1 - y3);
	if(fabsf(den) < 0.0001f)
		return;   // triangulo degenerado (sin area)

	for(int py = miny; py <= maxy; py++)
	{
		for(int px = minx; px <= maxx; px++)
		{
			// coordenadas baricentricas del pixel respecto al triangulo
			float a = ((y2 - y3) * (px - x3) + (x3 - x2) * (py - y3)) / den;
			float c = ((y3 - y1) * (px - x3) + (x1 - x3) * (py - y3)) / den;
			float d = 1.0f - a - c;

			// si las tres son >= 0, el pixel esta dentro del triangulo
			// (tolerancia chica para que no queden rendijas entre triangulos)
			if(a > 0.0f && c > 0.0f && d > 0.0f)
			{
				imagen[py][px][0] = (unsigned char)r;
				imagen[py][px][1] = (unsigned char)g;
				imagen[py][px][2] = (unsigned char)b;
			}
		}
	}
}

void calcularNormal(Vertice *a, Vertice *b, Vertice *c, float n[3])
{
	float e1x = b->x - a->x, e1y = b->y - a->y, e1z = b->z - a->z;
	float e2x = c->x - a->x, e2y = c->y - a->y, e2z = c->z - a->z;

	// producto cruz e1 x e2
	n[0] = e1y*e2z - e1z*e2y;
	n[1] = e1z*e2x - e1x*e2z;
	n[2] = e1x*e2y - e1y*e2x;

	// la malla se ve de frente, asi que la normal exterior siempre tiene z > 0
	if(n[2] < 0.0f){ n[0] = -n[0]; n[1] = -n[1]; n[2] = -n[2]; }

	float largo = sqrtf(n[0]*n[0] + n[1]*n[1] + n[2]*n[2]);
	if(largo < 0.00001f) largo = 1.0f;   // triangulo degenerado
	n[0] /= largo; n[1] /= largo; n[2] /= largo;
}

void guardarCoordsTextura()
{

	for(Vertice *p = grafo_global; p != NULL; p = p->sig)
	{
		tex_u[p->id] = (p->x + 1.0f) / 2.0f;
		tex_v[p->id] = (p->y + 1.0f) / 2.0f;
		
		// Asignarlos de una vez al nodo actual
		p->u = tex_u[p->id];
		p->v = tex_v[p->id];
	}
}

void inicializarCola(ColaMovimientos *c) {
    c->frente = NULL;
    c->final = NULL;
    c->cantidad = 0;
}

void encolarMovimiento(ColaMovimientos *c, int posA, int posB) {
    MovimientoVaso *nuevo = (MovimientoVaso *)malloc(sizeof(MovimientoVaso));
    nuevo->posA = posA;
    nuevo->posB = posB;
    nuevo->sig = NULL;

    if (c->final == NULL) {
        c->frente = nuevo;
        c->final = nuevo;
    } else {
        c->final->sig = nuevo;
        c->final = nuevo;
    }
    c->cantidad++;
}

int desencolarMovimiento(ColaMovimientos *c, int *posA, int *posB) {
    if (c->frente == NULL) return 0;

    MovimientoVaso *temp = c->frente;
    *posA = temp->posA;
    *posB = temp->posB;

    c->frente = temp->sig;
    if (c->frente == NULL) c->final = NULL;

    free(temp);
    c->cantidad--;
    return 1;
}

void generarMezclaAleatoria(ColaMovimientos *c, int numIntercambios) {
    int ultimoA = -1, ultimoB = -1;
    for (int i = 0; i < numIntercambios; i++) {
    	int a,b;
        do{
            a = GetRandomValue(0, 2);
            b = GetRandomValue(0, 2);
        }while(b == a || (a == ultimoA && b == ultimoB) || (a == ultimoB && b == ultimoA));
        encolarMovimiento(c, a, b);
        ultimoA = a;
        ultimoB = b;
    }
}

void actualizarJuegoVasos(Camera3D *camara) {
    
    if (estadoJuego == ESTADO_PAUSA) return;

    if (estadoJuego == ESTADO_VICTORIA || estadoJuego == ESTADO_DERROTA) {
        if (IsKeyPressed(KEY_R)) reiniciarPartida();
        return;
    }

    float dt = GetFrameTime();

    // 1. ESTADO MOSTRAR
    if (estadoJuego == ESTADO_MOSTRAR) {
        vasoElegido = vasoConPelota;
        temporizadorEstado += dt;
        if (temporizadorEstado >= 1.2f) {
            vasoElegido = -1;
            if (elevacionVaso[vasoConPelota] < 0.02f) {
                temporizadorEstado = 0.0f;
                generarMezclaAleatoria(&colaMezcla, numMovsRonda);
                estadoJuego = ESTADO_MEZCLAR;
            }
        }
    }
    // 2. ESTADO MEZCLAR
    else if (estadoJuego == ESTADO_MEZCLAR) {
        if (!movActivo) {
            int carrilA, carrilB;
            if (desencolarMovimiento(&colaMezcla, &carrilA, &carrilB)) {
                for (int i = 0; i < 3; i++) {
                    if (carrilDeVaso[i] == carrilA) vasoA = i;
                    if (carrilDeVaso[i] == carrilB) vasoB = i;
                }
                inicioAx = xCarriles[carrilA];
                metaAx   = xCarriles[carrilB];
                inicioBx = xCarriles[carrilB];
                metaBx   = xCarriles[carrilA];

                carrilDeVaso[vasoA] = carrilB;
                carrilDeVaso[vasoB] = carrilA;

                progresoMov = 0.0f;
                movActivo = 1;
            } else {
                estadoJuego = ESTADO_ELEGIR;
            }
        } else {
            progresoMov += dt * velocidadMezcla;
            if (progresoMov >= 1.0f) {
                progresoMov = 1.0f;
                movActivo = 0;
            }

            float t = progresoMov * progresoMov * (3.0f - 2.0f * progresoMov);
            float arcoZ = sinf(progresoMov * PI) * 0.35f;

            posVasos[vasoA].x = inicioAx + (metaAx - inicioAx) * t;
            posVasos[vasoA].z = vasosZ + arcoZ;

            posVasos[vasoB].x = inicioBx + (metaBx - inicioBx) * t;
            posVasos[vasoB].z = vasosZ - arcoZ;
        }
    }
    // 3. ESTADO ELEGIR
    else if (estadoJuego == ESTADO_ELEGIR) {
        Ray rayoMouse = GetScreenToWorldRay(GetMousePosition(), *camara);
        vasoHover = -1;

        for (int i = 0; i < 3; i++) {
            BoundingBox cajaVaso = {
                (Vector3){ posVasos[i].x - 0.28f, posVasos[i].y,         posVasos[i].z - 0.28f },
                (Vector3){ posVasos[i].x + 0.28f, posVasos[i].y + 0.55f, posVasos[i].z + 0.28f }
            };

            if (GetRayCollisionBox(rayoMouse, cajaVaso).hit) {
                vasoHover = i;
                if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                    vasoElegido = i;
                    vasoHover = -1;
                    estadoJuego = ESTADO_REVELAR;
                    temporizadorEstado = 0.0f;

                    bool acerto = (i == vasoConPelota);
                    apilarJugada(&pilaHistorial, rondaActual, vasoElegido, acerto);

                    if (acerto) {
                        // ACIERTO: avanza barra del jugador y sube dificultad
                        balanceCombate += 17;
                        if (balanceCombate > 100) balanceCombate = 100;
                        rachaAciertos++;
                        velocidadMezcla += 0.45f;
                        numMovsRonda += 2;

                        lanzarProyectil(
                            (Vector3){ posVasos[i].x, mesaY + 0.25f, posVasos[i].z },
                            (Vector3){ 0.0f, 0.85f, 3.3f },
                            6.5f,
                            1
                        );

                        cambiarExpresionRaylib("assets/vertices_enojado.csv");
                    } else {
                        // FALLO: avanza barra del villano y relaja dificultad
                        balanceCombate -= 17;
                        if (balanceCombate < 0) balanceCombate = 0;
                        rachaAciertos = 0;
                        if (velocidadMezcla > 2.6f) velocidadMezcla -= 0.3f;
                        if (numMovsRonda > 5) numMovsRonda -= 1;

                        lanzarProyectil(
                            (Vector3){ 0.0f, 0.70f, 3.1f },
                            (Vector3){ 0.0f, -0.05f, 0.2f },
                            6.0f,
                            0
                        );

                        cambiarExpresionRaylib("assets/vertices_feliz.csv");
                    }

                    // Si el villano va perdiendo (< 35% de su lado), activa paleta oscura
                    if (balanceCombate >= 70 && !villano) {
                        villano = 1;
                        cargarTexturaRaylib();
                    } else if (balanceCombate < 40 && villano) {
                        villano = 0;
                        cargarTexturaRaylib();
                    }

                    break; // Evita evaluar otro vaso en el mismo clic
                }
            }
        }
    }
    // 4. ESTADO REVELAR
    else if (estadoJuego == ESTADO_REVELAR) {
        temporizadorEstado += dt;
        if (temporizadorEstado >= 1.8f) {
            if (balanceCombate >= 100) {
                cambiarExpresionRaylib("assets/vertices_triste.csv");
                estadoJuego = ESTADO_VICTORIA;
                return;
            }
            if (balanceCombate <= 0) {
                cambiarExpresionRaylib("assets/vertices_feliz.csv");
                estadoJuego = ESTADO_DERROTA;
                return;
            }

            // Preparar siguiente ronda
            vasoElegido = -1;
            temporizadorEstado = 0.0f;
            rondaActual++;
            vasoConPelota = GetRandomValue(0, 2);
            cambiarExpresionRaylib("assets/vertices_default.csv");
            estadoJuego = ESTADO_MOSTRAR;
        }
    }

    if (estadoJuego == ESTADO_MENU) {
	    // Rotación suave ambiental de cámara en el menú
	    float t = (float)GetTime() * 0.4f;
	    camara->position = (Vector3){ sinf(t) * 1.2f, 1.1f, -0.4f };
	    camara->target   = (Vector3){ 0.0f, 0.2f, 3.2f };
	    if (IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE)) {
	        tiempoCinematica = 0.0f;
	        estadoJuego = ESTADO_CINEMATICA;
	    }
	    return;
	}

	if (estadoJuego == ESTADO_CINEMATICA) {
	    tiempoCinematica += GetFrameTime();
	    float t = tiempoCinematica;
	    float duracionTotal = 95.0f; // 1 minuto 35 segundos (cumple el mínimo de 90s)

	    if (t < 15.0f) {
	        // TOMA 1 (0 - 15s): Plano general alto recorriendo la habitación cerrada de ladrillos
	        float p = t / 15.0f;
	        camara->position = (Vector3){ -4.5f + p * 9.0f, 3.8f - p * 0.6f, 0.2f + p * 1.2f };
	        camara->target   = (Vector3){ 0.0f, 0.2f, 3.5f };
	    } 
	    else if (t < 32.0f) {
	        // TOMA 2 (15 - 32s): Travelling lateral rasante sobre la mesa mostrando los 3 vasos y la esfera
	        float p = (t - 15.0f) / 17.0f;
	        camara->position = (Vector3){ 2.2f - p * 4.4f, 0.15f, 1.35f };
	        camara->target   = (Vector3){ 0.0f, -0.35f, 2.3f };
	        elevacionVaso[1] = sinf(p * PI) * 0.45f; // Levanta el vaso central para mostrar la esfera dorada
	    } 
	    else if (t < 50.0f) {
	        // TOMA 3 (32 - 50s): Acercamiento dramático al Ilusionista (cambia a expresión Enojado)
	        float p = (t - 32.0f) / 18.0f;
	        elevacionVaso[1] = 0.0f;
	        camara->position = (Vector3){ sinf(p * PI) * 0.8f, 0.75f, 2.6f - p * 0.7f };
	        camara->target   = (Vector3){ 0.0f, 0.45f, 4.2f };
	        if (t > 33.0f && t < 33.1f) cambiarExpresionRaylib(nom_vertices_enojado);
	    } 
	    else if (t < 68.0f) {
	        // TOMA 4 (50 - 68s): Plano contrapicado desde el borde de tus manos hacia el villano (cambia a Feliz/Burla)
	        float p = (t - 50.0f) / 18.0f;
	        camara->position = (Vector3){ -1.1f + p * 2.2f, -0.15f, 1.55f };
	        camara->target   = (Vector3){ 0.0f, 0.35f, 4.0f };
	        if (t > 51.0f && t < 51.1f) cambiarExpresionRaylib(nom_vertices_feliz);
	    } 
	    else if (t < 83.0f) {
	        // TOMA 5 (68 - 83s): Vista cenital (aérea) girando sobre los vasos y la mesa de madera
	        float p = (t - 68.0f) / 15.0f;
	        float ang = p * PI;
	        camara->position = (Vector3){ cosf(ang) * 1.8f, 2.55f, 2.3f - sinf(ang) * 1.4f };
	        camara->target   = (Vector3){ 0.0f, -0.45f, 2.3f };
	    } 
	    else {
	        // TOMA 6 (83 - 95s): Transición suave final hacia la perspectiva primera persona de juego
	        float p = (t - 83.0f) / 12.0f;
	        if (p > 1.0f) p = 1.0f;
	        if (t > 83.5f && t < 83.6f) cambiarExpresionRaylib(nom_vertices); // Regresa a expresión neutral
	        camara->position = (Vector3){ 0.0f, 1.8f - p * 0.95f, 0.8f - p * 0.55f };
	        camara->target   = (Vector3){ 0.0f, 0.0f, 2.8f };
	    }

	    // Al completar los 95s o al presionar ESPACIO, arranca el duelo
	    if (t >= duracionTotal || IsKeyPressed(KEY_SPACE)) {
	        elevacionVaso[1] = 0.0f;
	        cambiarExpresionRaylib(nom_vertices);
	        camara->position = (Vector3){ 0.0f, 0.85f, 0.25f };
	        camara->target   = (Vector3){ 0.0f, 0.0f, 2.8f };
	        reiniciarPartida();
	        estadoJuego = ESTADO_MOSTRAR;
	    }
	    return;
	}

    for (int i = 0; i < 3; i++) {
        float metaY = (vasoElegido == i) ? 0.65f : 0.0f;
        elevacionVaso[i] += (metaY - elevacionVaso[i]) * 0.14f;
    }
}

void inicializarPila(PilaHistorial *p) {
    p->tope = NULL;
    p->total = 0;
}

void apilarJugada(PilaHistorial *p, int ronda, int vasoElegido, bool acerto) {
    NodoPila *nuevo = (NodoPila *)malloc(sizeof(NodoPila));
    if (!nuevo) return;
    nuevo->ronda = ronda;
    nuevo->vasoElegido = vasoElegido + 1; // 1, 2 o 3 para mostrar al usuario
    nuevo->acerto = acerto;
    nuevo->sig = p->tope;
    p->tope = nuevo;
    p->total++;
}

void limpiarPila(PilaHistorial *p) {
    while (p->tope != NULL) {
        NodoPila *aux = p->tope;
        p->tope = aux->sig;
        free(aux);
    }
    p->total = 0;
}

//funcion de la pantalla
void initCamara(Camera3D *camara)
{
	camara->position = (Vector3){ 0.0f, trans_y, 0.0f }; // Ubicacion de la camara
    camara->target = (Vector3){ 0.0f, 0.0f, 1.0f };    // Punto al que miras
    camara->up = (Vector3){ 0.0f, 1.0f, 0.0f };        // Hacia donde es "arriba"
    camara->fovy = 45.0f;                              // Angulo de vision
    camara->projection = CAMERA_PERSPECTIVE;           // Vista 3D con profundidad
}

void init(Camera3D *camara)
{
	limpiarPila(&pilaHistorial);
	leerArchivoVertices(&grafo_global, nom_vertices);
	leerArchivoAristas(&grafo_global, nom_aristas);
	guardarCoordsTextura();
	leerArchivoTriangulos(&triangulos, nom_triangulos);
	cargarTexturaRaylib();
	modo_dibujo = 2;

	inicializarCola(&colaMezcla);

	texMadera = LoadTexture("assets/madera.png");
	texLadrillos = LoadTexture("assets/ladrillos.png");

	modeloMesa = LoadModelFromMesh(GenMeshCube(4.2f, 0.2f, 1.4f));
	modeloMesa.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = texMadera;

	modeloPiso = LoadModelFromMesh(GenMeshPlane(16.0f, 16.0f, 1, 1));
	modeloPiso.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = texMadera;

	modeloPared = LoadModelFromMesh(GenMeshCube(16.0f, 8.0f, 0.3f));
	modeloPared.materials[0].maps[MATERIAL_MAP_DIFFUSE].texture = texLadrillos;

	musicaMenu = LoadSound("assets/menu.ogg");
    if (IsSoundValid(musicaMenu)) {
		SetSoundVolume(musicaMenu, 0.7f);
		PlaySound(musicaMenu);
	}
}

void display(Camera3D *camara){
	BeginDrawing();
        ClearBackground((Color){ 18, 16, 24, 255 });

        camara->position.x = (temblorCamara > 0.0f) ? sinf(GetTime() * 60.0f) * temblorCamara * 0.15f : 0.0f;

        BeginMode3D(*camara);
            //DrawPlane((Vector3){ 0.0f, -2.0f, 7.0f }, (Vector2){ 16.0f, 16.0f }, DARKBROWN);
        	DrawModel(modeloPiso, (Vector3){ 0.0f, -2.0f, 7.0f }, 1.0f, WHITE);
            //DrawCube((Vector3){ 0.0f, -1.3f, 3.3f }, 4.5f, 1.6f, 2.2f, BROWN);
            DrawModel(modeloMesa, (Vector3){ 0.0f, -0.6f, 2.2f }, 1.0f, WHITE);

            // Pared del fondo (detrás del villano) y detrás de ti (sin rotación)
			DrawModel(modeloPared, (Vector3){  0.0f, 2.0f, 15.0f }, 1.0f, GRAY);
			DrawModel(modeloPared, (Vector3){  0.0f, 2.0f, -1.0f }, 1.0f, GRAY);

			// Paredes izquierda y derecha (el mismo modelo rotado 90° en Y)
			DrawModelEx(modeloPared, (Vector3){ -8.0f, 2.0f, 7.0f }, (Vector3){ 0.0f, 1.0f, 0.0f }, 90.0f, (Vector3){ 1.0f, 1.0f, 1.0f }, GRAY);
			DrawModelEx(modeloPared, (Vector3){  8.0f, 2.0f, 7.0f }, (Vector3){ 0.0f, 1.0f, 0.0f }, 90.0f, (Vector3){ 1.0f, 1.0f, 1.0f }, GRAY);
            
            dibujarRostro();
            dibujarIlusionistaCuerpoYSombrero();
			dibujarProtagonistaManos();

            // 1. La pelota dorada escondida debajo del vaso elegido
            Vector3 posPelota = { posVasos[vasoConPelota].x, mesaY + 0.12f, posVasos[vasoConPelota].z };
            DrawSphere(posPelota, 0.12f, GOLD);

            // 2. Los 3 vasos con su elevación y resaltado en amarillo al pasar el mouse
            for (int i = 0; i < 3; i++) {
                Vector3 posActual = { posVasos[i].x, posVasos[i].y + elevacionVaso[i], posVasos[i].z };
                Color borde = (vasoHover == i) ? YELLOW : MAROON;

                DrawCylinder(posActual, 0.20f, 0.28f, 0.55f, 24, RED);
                DrawCylinderWires(posActual, 0.20f, 0.28f, 0.55f, 24, borde);
            }

            dibujarProyectiles();
        EndMode3D();

		dibujarHUD();
        DrawFPS(10, 10);
    EndDrawing();

    if (!IsSoundPlaying(musicaMenu)) {
        PlaySound(musicaMenu);
    }
}

void teclaPresionada(Camera3D *camara)
{
	// Distancia en Z desde la cámara (0,0,0) hasta el plano del rostro (trans_z)
    float distanciaZ = fabsf(trans_z);
    if (distanciaZ < 0.1f) distanciaZ = 1.0f; // Evitar 0 si trans_z es 0

    // Mitad del fovy (22.5 grados a radianes) para no salir del campo de visión
    float limiteY = distanciaZ * tanf((camara->fovy * 0.5f) * DEG2RAD);
    float limiteX = limiteY * ((float)GetScreenWidth() / (float)GetScreenHeight());

    if (IsKeyDown(KEY_UP)    && camara->target.y <= limiteY) camara->target.y += 0.03f;
    if (IsKeyDown(KEY_DOWN)  && camara->target.y >= -limiteY) camara->target.y -= 0.03f;
    if (IsKeyDown(KEY_RIGHT)  && camara->target.x >= -limiteX) camara->target.x -= 0.03f;
    if (IsKeyDown(KEY_LEFT) && camara->target.x <=  limiteX) camara->target.x += 0.03f;

    // Alternar Pausa con tecla P
    if (IsKeyPressed(KEY_P) && estadoJuego != ESTADO_VICTORIA && estadoJuego != ESTADO_DERROTA) {
        if (estadoJuego != ESTADO_PAUSA) {
            estadoAnteriorPausa = estadoJuego;
            estadoJuego = ESTADO_PAUSA;
        } else {
            estadoJuego = estadoAnteriorPausa;
        }
    }

    if (IsKeyPressed(KEY_ONE))   { camara->position = (Vector3){ 0.0f, 0.85f, 0.25f }; camara->target = (Vector3){ 0.0f, 0.0f, 2.8f }; } // Normal
	if (IsKeyPressed(KEY_TWO))   { camara->position = (Vector3){ 0.0f, 2.40f, 1.10f }; camara->target = (Vector3){ 0.0f, -0.4f, 2.3f }; } // Vista aérea mesa
	if (IsKeyPressed(KEY_THREE)) { camara->position = (Vector3){ 0.90f, 0.70f, 1.40f }; camara->target = (Vector3){ 0.0f, 0.35f, 4.2f }; } // Plano cerrado villano
}

void esVasoSeleccionado(Camera3D *camara)
{
	Ray rayoMouse = GetScreenToWorldRay(GetMousePosition(), *camara);
    vasoHover = -1;

    for (int i = 0; i < 3; i++) {
        BoundingBox cajaVaso = {
            (Vector3){ posVasos[i].x - 0.28f, posVasos[i].y,         posVasos[i].z - 0.28f },
            (Vector3){ posVasos[i].x + 0.28f, posVasos[i].y + 0.55f, posVasos[i].z + 0.28f }
        };

        RayCollision col = GetRayCollisionBox(rayoMouse, cajaVaso);
        if (col.hit) {
            vasoHover = i;
            if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
                vasoElegido = i;
            }
        }

        float metaY = (vasoElegido == i) ? 0.65f : 0.0f;
        elevacionVaso[i] += (metaY - elevacionVaso[i]) * 0.12f;
    }
}

void reiniciarPartida(void) {
    balanceCombate = 50;
    rondaActual = 1;
    rachaAciertos = 0;
    numMovsRonda = 6;
    velocidadMezcla = 3.2f;
    vasoConPelota = GetRandomValue(0, 2);
    vasoElegido = -1;
    vasoHover = -1;
    temporizadorEstado = 0.0f;
    movActivo = 0;
    villano = 0;
    cargarTexturaRaylib();
    cambiarExpresionRaylib("assets/vertices_default.csv");
    limpiarPila(&pilaHistorial);

    // Limpiar cola si quedaron movimientos pendientes
    int a, b;
    while (desencolarMovimiento(&colaMezcla, &a, &b));

    estadoJuego = ESTADO_MOSTRAR;
}

void dibujarHUD(void) {
    int sw = GetScreenWidth();
    int sh = GetScreenHeight();

    // 1. Barra dividida de Tira y Afloja (arriba al centro)
    int anchoBarra = 420;
    int altoBarra  = 24;
    int bx = (sw - anchoBarra) / 2;
    int by = 22;

    int anchoJugador = (anchoBarra * balanceCombate) / 100;
    int anchoVillano = anchoBarra - anchoJugador;

    // Fondo y marco
    DrawRectangle(bx - 3, by - 3, anchoBarra + 6, altoBarra + 6, BLACK);
    // Lado Jugador (Azul / Dorado)
    DrawRectangle(bx, by, anchoJugador, altoBarra, (Color){ 40, 140, 230, 255 });
    // Lado Villano (Carmesí)
    DrawRectangle(bx + anchoJugador, by, anchoVillano, altoBarra, (Color){ 200, 45, 65, 255 });
    // Línea divisoria central y marcador actual
    DrawLine(bx + anchoBarra / 2, by - 5, bx + anchoBarra / 2, by + altoBarra + 5, WHITE);
    DrawRectangle(bx + anchoJugador - 2, by - 4, 4, altoBarra + 8, GOLD);
    DrawRectangleLines(bx - 3, by - 3, anchoBarra + 6, altoBarra + 6, LIGHTGRAY);

    // Etiquetas de la barra y ronda
    DrawText(TextFormat("TU: %d%%", balanceCombate), bx, by + altoBarra + 8, 18, SKYBLUE);
    const char *txtVillano = TextFormat("ILUSIONISTA: %d%%", 100 - balanceCombate);
    DrawText(txtVillano, bx + anchoBarra - MeasureText(txtVillano, 18), by + altoBarra + 8, 18, RED);
    DrawText(TextFormat("RONDA %d  |  RACHA: %d", rondaActual, rachaAciertos), 20, 40, 18, RAYWHITE);
    DrawText("[P] Pausa", sw - 120, 20, 18, LIGHTGRAY);

    // 2. Mensaje guía inferior según estado
    const char *msgEstado = "";
    Color colorMsg = RAYWHITE;

    if (estadoJuego == ESTADO_MOSTRAR) {
        msgEstado = "Observa donde esta la esfera...";
        colorMsg = GOLD;
    } else if (estadoJuego == ESTADO_MEZCLAR) {
        msgEstado = "Sigue el vaso...";
        colorMsg = LIGHTGRAY;
    } else if (estadoJuego == ESTADO_ELEGIR) {
        msgEstado = "Haz CLIC en el vaso que esconde la esfera";
        colorMsg = GREEN;
    } else if (estadoJuego == ESTADO_REVELAR) {
        if (vasoElegido == vasoConPelota) {
            msgEstado = "¡ACERTASTE! El ilusionista pierde control";
            colorMsg = SKYBLUE;
            bool acerto = (vasoElegido == vasoConPelota);
			//apilarJugada(&pilaHistorial, rondaActual, vasoElegido, acerto);
        } else {
            msgEstado = "¡FALLASTE! El ilusionista gana terreno";
            colorMsg = RED;
        }
    }else if (estadoJuego == ESTADO_CINEMATICA) {
	    int w = GetScreenWidth();
	    int h = GetScreenHeight();

	    // Franjas cinematográficas superior e inferior
	    DrawRectangle(0, 0, w, 65, BLACK);
	    DrawRectangle(0, h - 85, w, 85, BLACK);

	    // Indicador discreto de tiempo y salto
	    DrawText(TextFormat("CINEMATICA  %02d / 95s   [ESPACIO] Saltar", (int)tiempoCinematica),
	             w - 390, 22, 18, GRAY);

	    const char *subtitulo = "";
	    if (tiempoCinematica < 15.0f)
	        subtitulo = "Una sala cerrada de ladrillos... Nadie sale de aqui sin vencer al Ilusionista.";
	    else if (tiempoCinematica < 32.0f)
	        subtitulo = "Tres copas sobre la mesa y una sola esfera dorada dictaran tu destino.";
	    else if (tiempoCinematica < 50.0f)
	        subtitulo = "ILUSIONISTA: \"Crees que tus ojos son mas rapidos que mis manos?\"";
	    else if (tiempoCinematica < 68.0f)
	        subtitulo = "ILUSIONISTA: \"Cada error debilitara tu voluntad hasta dejarte atrapado.\"";
	    else if (tiempoCinematica < 83.0f)
	        subtitulo = "Observa cada movimiento con precision... la mezcla esta por comenzar.";
	    else
	        subtitulo = "Toma tu lugar frente a la mesa. El duelo por tu libertad empieza ahora.";

	    int anchoSub = MeasureText(subtitulo, 22);
	    DrawText(subtitulo, (w - anchoSub) / 2, h - 55, 22, RAYWHITE);
	    return;
	}

    if (msgEstado[0] != '\0') {
        int anchoTxt = MeasureText(msgEstado, 22);
        DrawRectangle((sw - anchoTxt) / 2 - 14, sh - 58, anchoTxt + 28, 36, (Color){ 0, 0, 0, 170 });
        DrawText(msgEstado, (sw - anchoTxt) / 2, sh - 50, 22, colorMsg);
    }

    // 3. Pantallas superpuestas de PAUSA, VICTORIA y DERROTA
    if (estadoJuego == ESTADO_PAUSA) {
        DrawRectangle(0, 0, sw, sh, (Color){ 0, 0, 0, 175 });
        const char *t = "JUEGO EN PAUSA";
        const char *sub = "Presiona [P] para continuar";
        DrawText(t, (sw - MeasureText(t, 44)) / 2, sh / 2 - 40, 44, GOLD);
        DrawText(sub, (sw - MeasureText(sub, 22)) / 2, sh / 2 + 20, 22, RAYWHITE);
    } else if (estadoJuego == ESTADO_VICTORIA) {
        DrawRectangle(0, 0, sw, sh, (Color){ 10, 25, 45, 200 });
        const char *t = "¡VICTORIA! ROMPISTE LA ILUSION";
        const char *sub = "Presiona [R] para jugar de nuevo o [ESC] para salir";
        DrawText(t, (sw - MeasureText(t, 40)) / 2, sh / 2 - 40, 40, GOLD);
        DrawText(sub, (sw - MeasureText(sub, 22)) / 2, sh / 2 + 20, 22, RAYWHITE);
    } else if (estadoJuego == ESTADO_DERROTA) {
        DrawRectangle(0, 0, sw, sh, (Color){ 45, 10, 15, 200 });
        const char *t = "DERROTA... CAISTE EN SU TRUCO";
        const char *sub = "Presiona [R] para reintentar o [ESC] para salir";
        DrawText(t, (sw - MeasureText(t, 40)) / 2, sh / 2 - 40, 40, RED);
        DrawText(sub, (sw - MeasureText(sub, 22)) / 2, sh / 2 + 20, 22, RAYWHITE);
    }

    DrawText("HISTORIAL (PILA):", 20, 72, 16, LIGHTGRAY);
	NodoPila *actual = pilaHistorial.tope;
	int idx = 0;
	while (actual != NULL) {
	    const char *res = actual->acerto ? "ACIERTO" : "FALLO";
	    Color col = actual->acerto ? GREEN : RED;
	    DrawText(TextFormat("R%d: Vaso %d -> %s", actual->ronda, actual->vasoElegido, res),
	             20, 92 + idx * 18, 15, col);
	    actual = actual->sig;
	    idx++;
	}
}

void imprimirTeclas()
{
	puts("0: Default\n1: Feliz\n2: Enojado\n3: Triste");
	puts("Vistas:\n7: Perspective\n8: Ortho\n9: Frustum");
	puts("Rotar:\nw/s: eje x\na/d: eje y\nx/c: eje z");
	puts("Trasladar:\n Flechas:\n Arriba/Abajo: eje y\n Izq/Der: eje x\nn/m: eje z");
	puts("Activar/Desactivar normalizacion: g");
	puts("r: Reset\n+/-: Escala");
	puts("Q/ESC: Salir");
}

void imprimirDatos()
{
	system("cls || clear");
	//mostramos los vertices y las aristas en la terminal
	imprimirVertices(grafo_global);
	puts("-------------------------------");
	imprimirAristas(grafo_global);
	imprimirTeclas();
}

void lanzarProyectil(Vector3 origen, Vector3 destino, float velocidad, int esDeJugador) {
    Proyectil *nuevo = (Proyectil *)malloc(sizeof(Proyectil));
    nuevo->pos = origen;
    nuevo->radio = 0.14f;
    nuevo->esDeJugador = esDeJugador;

    // Vector dirección normalizado hacia el objetivo
    float dx = destino.x - origen.x;
    float dy = destino.y - origen.y;
    float dz = destino.z - origen.z;
    float dist = sqrtf(dx*dx + dy*dy + dz*dz);
    if (dist < 0.001f) dist = 1.0f;

    nuevo->vel = (Vector3){
        (dx / dist) * velocidad,
        (dy / dist) * velocidad,
        (dz / dist) * velocidad
    };

    nuevo->sig = listaProyectiles;
    listaProyectiles = nuevo;
}

void actualizarProyectiles(void) {
    float dt = GetFrameTime();

    // Recuperar suavemente el retroceso del villano y el temblor de cámara
    retrocesoVillanoZ += (0.0f - retrocesoVillanoZ) * 0.10f;
    if (temblorCamara > 0.0f) {
        temblorCamara -= dt * 1.8f;
        if (temblorCamara < 0.0f) temblorCamara = 0.0f;
    }

    // Esfera de colisión del villano y del jugador
    Vector3 centroVillano = { 0.0f, 0.85f, 3.3f + retrocesoVillanoZ };
    float radioVillano = 0.65f;

    Vector3 centroJugador = { 0.0f, 0.0f, 0.3f };
    float radioJugador = 0.45f;

    Proyectil *actual = listaProyectiles;
    Proyectil *anterior = NULL;

    while (actual != NULL) {
        actual->pos.x += actual->vel.x * dt;
        actual->pos.y += actual->vel.y * dt;
        actual->pos.z += actual->vel.z * dt;

        int impacto = 0;

        if (actual->esDeJugador) {
            // Colisión 3D contra la cabeza del ilusionista
            if (CheckCollisionSpheres(actual->pos, actual->radio, centroVillano, radioVillano)) {
                retrocesoVillanoZ = 0.45f; // Empuja al villano hacia atrás
                impacto = 1;
            }
        } else {
            // Colisión 3D contra el protagonista
            if (CheckCollisionSpheres(actual->pos, actual->radio, centroJugador, radioJugador)) {
                temblorCamara = 0.35f; // Activa sacudida de impacto
                impacto = 1;
            }
        }

        if (impacto || actual->pos.z > 6.0f || actual->pos.z < -2.0f) {
            Proyectil *borrar = actual;
            if (anterior == NULL) {
                listaProyectiles = actual->sig;
                actual = listaProyectiles;
            } else {
                anterior->sig = actual->sig;
                actual = anterior->sig;
            }
            free(borrar);
        } else {
            anterior = actual;
            actual = actual->sig;
        }
    }
}

void dibujarProyectiles(void) {
    for (Proyectil *p = listaProyectiles; p != NULL; p = p->sig) {
        Color cNuc = p->esDeJugador ? GOLD : RED;
        Color cAura = p->esDeJugador ? (Color){ 255, 220, 80, 110 } : (Color){ 180, 20, 40, 120 };

        DrawSphere(p->pos, p->radio, cNuc);
        DrawSphere(p->pos, p->radio * 1.6f, cAura); // Aura translúcida alrededor
    }
}

Texture2D texturaRostro = { 0 };
void cargarTexturaRaylib(void) {
    // Limpiar lienzo en memoria con color base de piel
    unsigned char baseR = villano ? 185 : 230;
    unsigned char baseG = villano ? 135 : 204;
    unsigned char baseB = villano ?  90 : 153;

    for (int y = 0; y < TEX_HEIGHT; y++) {
        for (int x = 0; x < TEX_WIDTH; x++) {
            imagen[y][x][0] = baseR;
            imagen[y][x][1] = baseG;
            imagen[y][x][2] = baseB;
        }
    }

    // Rasterizar cada triangulo en la matriz imagen
    for (Triangulo *t = triangulos; t != NULL; t = t->sig) {
        Vertice *a = buscarVertice(grafo_global, t->v1);
        Vertice *b = buscarVertice(grafo_global, t->v2);
        Vertice *c = buscarVertice(grafo_global, t->v3);
        if (!a || !b || !c) continue;

        int r = t->rgb[0], g = t->rgb[1], bl = t->rgb[2];
        if (villano && r == 230 && g == 204 && bl == 153) {
            r = 185; g = 135; bl = 90;
        } else if (!villano && r == 185 && g == 135 && bl == 90) {
            r = 230; g = 204; bl = 153;
        }
        pintarTrianguloTextura(a->u, a->v, b->u, b->v, c->u, c->v, r, g, bl);
    }

    Image img = {
        .data = imagen,
        .width = TEX_WIDTH,
        .height = TEX_HEIGHT,
        .mipmaps = 1,
        .format = PIXELFORMAT_UNCOMPRESSED_R8G8B8
    };

    if (texturaRostro.id == 0) {
        texturaRostro = LoadTextureFromImage(img);
    } else {
        UpdateTexture(texturaRostro, imagen);
    }
}

void dibujarRostro() {
	rlDrawRenderBatchActive();
    rlPushMatrix();
        rlTranslatef(trans_x, trans_y, trans_z + retrocesoVillanoZ);
        rlRotatef(rot_x, 1.0f, 0.0f, 0.0f);
        rlRotatef(rot_y, 0.0f, 1.0f, 0.0f);
        rlRotatef(rot_z, 0.0f, 0.0f, 1.0f);
        rlScalef(escala, escala, escala);

        if (modo_dibujo != 2) {
            rlBegin(RL_LINES);
            rlColor4ub(153, 0, 255, 255);
            for (Vertice *aux = grafo_global; aux != NULL; aux = aux->sig) {
                for (Arista *ls = aux->ls; ls != NULL; ls = ls->sig) {
                    rlVertex3f(aux->x, aux->y, aux->z);
                    rlVertex3f(ls->destino->x, ls->destino->y, ls->destino->z);
                }
            }
            rlEnd();
        }

        rlDisableBackfaceCulling();
        rlBegin(RL_TRIANGLES);
        rlSetTexture(texturaRostro.id);

        for (Triangulo *t = triangulos; t != NULL; t = t->sig) {
            Vertice *a = buscarVertice(grafo_global, t->v1);
            Vertice *b = buscarVertice(grafo_global, t->v2);
            Vertice *c = buscarVertice(grafo_global, t->v3);
            if (!a || !b || !c) continue;

            float n[3];
            calcularNormal(a, b, c, n);
            rlNormal3f(n[0], n[1], n[2]);

            float diff = fmaxf(0.0f, n[0]*0.30f + n[1]*0.40f + n[2]*0.86f);
            unsigned char luz = (unsigned char)((0.35f + 0.65f * diff) * 255.0f);
            rlColor4ub(luz, luz, luz, 255);

            rlTexCoord2f(a->u, a->v); rlVertex3f(a->x, a->y, a->z);
            rlTexCoord2f(b->u, b->v); rlVertex3f(b->x, b->y, b->z);
            rlTexCoord2f(c->u, c->v); rlVertex3f(c->x, c->y, c->z);
        }

        rlSetTexture(0);
        rlEnd();
        rlSetTexture(0);
        rlEnableBackfaceCulling();

        float cx, cy, cz, hx, hy;
        if (medidasOjo(-1, &cx, &cy, &cz, &hx, &hy)) dibujarOjo(cx, cy, cz, hx, hy);
        if (medidasOjo( 1, &cx, &cy, &cz, &hx, &hy)) dibujarOjo(cx, cy, cz, hx, hy);
    rlPopMatrix();
}

void dibujarOjo(float cx, float cy, float cz, float hx, float hy)
{
	float prof = hx * 0.5f;          // que tan "hondo" es el globo ocular
    float zFrente = cz + prof * 0.1f; // frente de la esclera, casi al ras de la piel

    Color colorEsclera = (Color){ 242, 242, 230, 255 };
    Color colorIris    = (Color){  54,  46,  28, 255 };

    // esclera: esfera aplastada que cubre el hueco completo (con 10% de margen)
    rlPushMatrix();
        rlTranslatef(cx, cy, zFrente - prof);
        rlScalef(hx * 1.1f, hy * 1.1f, prof);
        DrawSphereEx((Vector3){0,0,0}, 1.0f, 24, 24, colorEsclera);
    rlPopMatrix();

    // iris: esfera normal (redonda) que asoma un poco
    float ri = hy * 0.85f;
    rlPushMatrix();
        rlTranslatef(cx, cy, zFrente - ri * 0.7f);
        DrawSphere((Vector3){ 0.0f, 0.0f, 0.0f }, ri, colorIris);

        // pupila
        rlTranslatef(0.0f, 0.0f, ri * 0.8f);
        DrawSphere((Vector3){ 0.0f, 0.0f, 0.0f }, ri * 0.4f, BLACK);
    rlPopMatrix();
}

int medidasOjo(int lado, float *cx, float *cy, float *cz, float *hx, float *hy)
{
	float minx = 1000.0f, maxx = -1000.0f;
	float miny = 1000.0f, maxy = -1000.0f;
	float sz = 0.0f;
	int n = 0;

	for(Vertice *p = grafo_global; p != NULL; p = p->sig)
	{
		if(strstr(p->area, "ojo") == NULL) continue;

		// separamos un ojo del otro por el signo de x
		if(lado < 0 && p->x >= 0.0f) continue;
		if(lado > 0 && p->x <= 0.0f) continue;

		if(p->x < minx) minx = p->x;
		if(p->x > maxx) maxx = p->x;
		if(p->y < miny) miny = p->y;
		if(p->y > maxy) maxy = p->y;
		sz += p->z;
		n++;
	}
	if(n == 0) return 0;

	*cx = (minx + maxx) / 2.0f;
	*cy = (miny + maxy) / 2.0f;
	*cz = sz / n;
	*hx = (maxx - minx) / 2.0f;   // medio ancho del hueco
	*hy = (maxy - miny) / 2.0f;   // medio alto del hueco
	return 1;
}

void dibujarIlusionistaCuerpoYSombrero(void)
{
    // Posición base alineada con el rostro del ilusionista (ajusta Z/Y si moviste trans_y/trans_z)
    float x = trans_x + 0.06;
    float yCabeza = 0.65f; // Altura aproximada de la cabeza
    float z = trans_z;        // Detrás de la mesa

    // 1. Sombrero de copa (ala ancha + copa alta + cinta dorada)
    DrawCylinder((Vector3){ x, yCabeza + 0.42f, z }, 0.65f, 0.65f, 0.06f, 24, (Color){ 20, 20, 28, 255 });
    DrawCylinderWires((Vector3){ x, yCabeza + 0.42f, z }, 0.65f, 0.65f, 0.06f, 24, DARKPURPLE);

    DrawCylinder((Vector3){ x, yCabeza + 0.505f, z }, 0.40f, 0.44f, 0.60f, 24, (Color){ 25, 25, 35, 255 });
    DrawCylinderWires((Vector3){ x, yCabeza + 0.505f, z }, 0.40f, 0.44f, 0.60f, 24, DARKPURPLE);
    DrawCylinder((Vector3){ x, yCabeza + 0.47f, z }, 0.45f, 0.45f, 0.07f, 24, GOLD); // Cinta del sombrero

    // 2. Torso / Capa oscura detrás de la mesa
    DrawCylinder((Vector3){ x, yCabeza - 1.35f, z + 0.05f }, 0.50f, 0.90f, 1.15f, 20, (Color){ 22, 18, 32, 255 });
    DrawCylinderWires((Vector3){ x, yCabeza - 1.30f, z + 0.05f }, 0.50f, 0.90f, 1.15f, 20, DARKPURPLE);
}

void dibujarProtagonistaManos(void)
{
    // Retroceso visual leve cuando lanzas un ataque (si temblorCamara > 0 o al revelar)
    float impulso = (estadoJuego == ESTADO_REVELAR && vasoElegido == vasoConPelota) ? 0.18f : 0.0f;

    // Mano y antebrazo IZQUIERDO apoyados en el borde delantero de la mesa
    rlPushMatrix();
        rlTranslatef(-1.05f, -0.44f, 1.95f + impulso);
        rlRotatef(24.0f, 0.0f, 1.0f, 0.0f);
        // Antebrazo (manga oscura)
        DrawCube((Vector3){ 0.0f, 0.0f, -0.35f }, 0.20f, 0.14f, 0.65f, (Color){ 35, 55, 95, 255 });
        DrawCubeWires((Vector3){ 0.0f, 0.0f, -0.35f }, 0.20f, 0.14f, 0.65f, SKYBLUE);
        // Mano (guante/piel)
        DrawSphere((Vector3){ 0.0f, 0.02f, 0.06f }, 0.11f, BEIGE);
    rlPopMatrix();

    // Mano y antebrazo DERECHO apoyados en el borde delantero de la mesa
    rlPushMatrix();
        rlTranslatef(1.05f, -0.44f, 1.95f + impulso);
        rlRotatef(-24.0f, 0.0f, 1.0f, 0.0f);
        // Antebrazo (manga oscura)
        DrawCube((Vector3){ 0.0f, 0.0f, -0.35f }, 0.20f, 0.14f, 0.65f, (Color){ 35, 55, 95, 255 });
        DrawCubeWires((Vector3){ 0.0f, 0.0f, -0.35f }, 0.20f, 0.14f, 0.65f, SKYBLUE);
        // Mano
		DrawSphere((Vector3){ 0.0f, 0.02f, 0.06f }, 0.11f, BEIGE);
    rlPopMatrix();
}

void interpolar_movimiento(float *eje, float pos_base, float pos_destino, float iframe, float mframe) {
    float t = (float)(contador_frame - iframe) / (mframe - iframe);
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    *eje = pos_base + ((pos_destino - pos_base) * sqrtf(t));
}

// prepara la transicion hacia el CSV de otra expresion
void iniciarTransicion(char nombre_vertices[])
{
	// 1) leemos el CSV destino en una lista temporal
	Vertice *destino = NULL;
	leerArchivoVertices(&destino, nombre_vertices);

	// 2) base = posicion actual, destino = la del CSV (se busca por id)
	for(Vertice *p = grafo_global; p != NULL; p = p->sig)
	{
		Vertice *d = buscarVertice(destino, p->id);

		p->bx = p->x;  p->by = p->y;  p->bz = p->z;

		if(d != NULL){
			p->dx = d->x;  p->dy = d->y;  p->dz = d->z;
		}else{                       // si no existe, se queda donde esta
			p->dx = p->x;  p->dy = p->y;  p->dz = p->z;
		}
	}
	limpiarGrafo(&destino);          // ya no hace falta la lista temporal

	contador_frame = 0;
}

void actualizarAnimacionRaylib(void) {
    if (!animando) return;
    contador_frame++;
    for (Vertice *p = grafo_global; p != NULL; p = p->sig) {
        interpolar_movimiento(&(p->x), p->bx, p->dx, 0, FRAMES_ANIM);
        interpolar_movimiento(&(p->y), p->by, p->dy, 0, FRAMES_ANIM);
        interpolar_movimiento(&(p->z), p->bz, p->dz, 0, FRAMES_ANIM);
    }
    if (contador_frame >= FRAMES_ANIM) {
        animando = 0;
    }
}

void cambiarExpresionRaylib(char nombre_vertices[]) {
    iniciarTransicion(nombre_vertices);
    animando = 1;
}

void limpiarGrafo(Vertice **grafo)
{
	if(grafo == NULL || *grafo == NULL)
		return;

	Vertice *aux = *grafo;
	*grafo = (*grafo)->sig;

	limpiarArista(&(aux->ls));

	free(aux);

	limpiarGrafo(grafo);
}

void limpiarArista(Arista **ls)
{
	if(ls == NULL || *ls == NULL)
		return;

	Arista *aux = *ls;
	*ls = (*ls)->sig;

	free(aux);

	limpiarArista(ls);
}

void limpiarTriangulo(Triangulo **triangulos)
{
	if(triangulos == NULL || *triangulos == NULL)
		return;

	Triangulo *aux = *triangulos;
	*triangulos = (*triangulos)->sig;

	free(aux);

	limpiarTriangulo(triangulos);
}

void limpiarMemoria()
{
	UnloadTexture(texturaRostro);
    UnloadTexture(texMadera);
    UnloadTexture(texLadrillos);
    
    UnloadModel(modeloMesa);
    UnloadModel(modeloPiso);
    UnloadModel(modeloPared);

    UnloadSound(musicaMenu);
	CloseAudioDevice();

	limpiarGrafo(&grafo_global);
    limpiarTriangulo(&triangulos);
    limpiarPila(&pilaHistorial);
}