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


int texture_id;
float tex_u[256], tex_v[256];
unsigned char imagen[TEX_HEIGHT][TEX_WIDTH][3];

int contador_frame = 0;
int animando = 0;

float rot_x = 0.0f;
float rot_y = 0.0f;
float rot_z = 0.0f;

//grafo global
Vertice *grafo_global = NULL;
Triangulo *triangulos = NULL;

float escala = 1.0f;
float trans_x = 0.0f;
float trans_y = 0.0f;
float trans_z = 0.0f;
int modo_dibujo = 1;

int Projection = 3;
int normalizar = 1;
int villano = 0; //0 = normal; 1 = villano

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

//funcion de la pantalla
/*void display(void)
{
	Vertice *aux = grafo_global;

	float pos_luz[] = {2.0f, 3.0f, 6.0f, 1.0f};
  	glLightfv(GL_LIGHT0, GL_POSITION, pos_luz);

	//para reiniciar el color de fondo
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	if (modo_dibujo == 1) {
		glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	} else if ( modo_dibujo == 2){
		glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	} else {
		glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
	}

	glPushMatrix();
    	glTranslatef(trans_x, trans_y, trans_z);
		glRotatef(rot_x, 1.0f, 0.0f, 0.0f);
		glRotatef(rot_y, 0.0f, 1.0f, 0.0f);
		glRotatef(rot_z, 0.0f, 0.0f, 1.0f);
		glScalef(escala, escala, escala);

		//definimos el grosor y el color del punto
		if (modo_dibujo  !=2){
			glPointSize(8.0f);
			glColor3f(1.0f, 0.0f, 0.0f);

			//imprimimos el punto
			glBegin(GL_POINTS);

				while(aux != NULL)
				{
					glVertex3f(aux->x, aux->y, aux->z);
					aux = aux->sig;
				}

			glEnd();			
		}

		if(modo_dibujo != 2){
			//reestablecemos la cabeza
			aux = grafo_global;
			glColor3f(0.6f, 0.0f, 1.0f);
			glBegin(GL_LINES);

				while(aux != NULL)
				{
					Arista *ls = aux->ls;
					while(ls != NULL)
					{
						glVertex3f(aux->x, aux->y, aux->z);
						glVertex3f((ls->destino)->x, (ls->destino)->y, (ls->destino)->z);
						ls = ls->sig;
					}
					aux = aux->sig;
				}

			glEnd();
		}
		glEnable(GL_TEXTURE_2D);
		glBindTexture(GL_TEXTURE_2D, texture_id);
		glColor3f(1.0f, 1.0f, 1.0f);

		glEnable(GL_LIGHTING);
		glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
		glEnable(GL_POLYGON_OFFSET_FILL);
		glPolygonOffset(1.0f, 1.0f);
		glBegin(GL_TRIANGLES);


		for (Triangulo *t = triangulos; t != NULL; t = t->sig)
		{
			Vertice *a = buscarVertice(grafo_global, t->v1);
			Vertice *b = buscarVertice(grafo_global, t->v2);
			Vertice *c = buscarVertice(grafo_global, t->v3);
			if(a == NULL || b == NULL || c == NULL) continue;

			float n[3];
			calcularNormal(a, b, c, n);
			glNormal3f(n[0], n[1], n[2]);

			glTexCoord2f(a->u, a->v); glVertex3f(a->x, a->y, a->z);
			glTexCoord2f(b->u, b->v); glVertex3f(b->x, b->y, b->z);
			glTexCoord2f(c->u, c->v); glVertex3f(c->x, c->y, c->z);
		}
		glEnd();
		glDisable(GL_TEXTURE_2D);
		glDisable(GL_POLYGON_OFFSET_FILL);
		float cx, cy, cz, hx, hy;
		if(medidasOjo(-1, &cx, &cy, &cz, &hx, &hy)) dibujarOjo(cx, cy, cz, hx, hy);
		if(medidasOjo( 1, &cx, &cy, &cz, &hx, &hy)) dibujarOjo(cx, cy, cz, hx, hy);
		glDisable(GL_LIGHTING);
	glPopMatrix();

	glutSwapBuffers();
}

void init()
{
	GLfloat luz_amb[] = {0.30f, 0.30f, 0.30f, 1.0f};
	GLfloat luz_dif[] = {0.80f, 0.80f, 0.80f, 1.0f};
	GLfloat luz_esp[] = {1.0f, 1.0f, 1.0f, 1.0f};
	GLfloat mat_esp[] = {0.3f, 0.3f, 0.3f, 1.0f};

	glEnable(GL_LIGHT0);
	glLightfv(GL_LIGHT0, GL_AMBIENT,  luz_amb);
	glLightfv(GL_LIGHT0, GL_DIFFUSE,  luz_dif);
	glLightfv(GL_LIGHT0, GL_SPECULAR, luz_esp);
	glEnable(GL_COLOR_MATERIAL);            // para que glColor3f(1,1,1) sea el material
	glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
	glMaterialfv(GL_FRONT_AND_BACK, GL_SPECULAR, mat_esp);
	glMaterialf(GL_FRONT_AND_BACK, GL_SHININESS, 30.0f);
	glShadeModel(GL_SMOOTH);
}*/

/*void cargar_textura(void)
{
	// 1) fondo: piel palida de villano
	for(int i = 0; i < TEX_HEIGHT; i++)
	{
		for(int j = 0; j < TEX_WIDTH; j++)
		{
			imagen[i][j][0] = 230;
			imagen[i][j][1] = 204;
			imagen[i][j][2] = 153;
		}
	}

	// 2) cada triangulo se pinta con el color de su area (ceja, boca, piel)
	for(Triangulo *t = triangulos; t != NULL; t = t->sig)
	{
		pintarTrianguloTextura(tex_u[t->v1], tex_v[t->v1],
		                       tex_u[t->v2], tex_v[t->v2],
		                       tex_u[t->v3], tex_v[t->v3],
		                       t->rgb[0], t->rgb[1], t->rgb[2]);
	}

	glGenTextures(1, &texture_id);
	glBindTexture(GL_TEXTURE_2D, texture_id);

	//Parámetros de textura y filtrado
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

	//Cargar los bytes
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, TEX_WIDTH, TEX_HEIGHT, 0,
		GL_RGB, GL_UNSIGNED_BYTE, imagen);
}*/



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

/*void reshape(int width, int height)
{
	glViewport(0, 0, (GLsizei)width, (GLsizei)height);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    float aspect = (float)width / (float)height;

    if (Projection == 1) 
    {
		gluPerspective(45.0f, aspect, 1.0f, 20.0f);
    } 
    else if (Projection == 2) 
    {
		glOrtho(-3.0 * aspect, 3.0 * aspect, -3.0, 3.0, 1.0, 20.0f);
    } 
    else if (Projection == 3) 
    {
		glFrustum(-1.0 * aspect, 1.0 * aspect, -1.0, 1.0, 2.0, 20.0f);
    }

	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();
	gluLookAt(  0.0f, 0.0f, 5.0f,   //donde esta la camara
	            0.0f, 0.0f, 0.0f,   //hacia donde mira
	            0.0f, 1.0f, 0.0f);	//cual es su eje y
}*/

Vertice *buscarVertice(Vertice *grafo, int id)
{
	while(grafo != NULL && grafo->id != id)
		grafo = grafo->sig;
	return grafo;
}

/*void arrows(unsigned char key, int x, int y)
{
	switch(key)
	{
		case '0'://default
			cambiarExpresion(nom_vertices);
			break;
		case '1'://feliz
			cambiarExpresion(nom_vertices_feliz);
			break;
		case '2'://enojado
			cambiarExpresion(nom_vertices_enojado);
			break;
		case '3'://triste
			cambiarExpresion(nom_vertices_triste);
			break;
		case '4':
			villano = !villano;
			limpiarTriangulo(&triangulos);
			leerArchivoTriangulos(&triangulos, nom_triangulos);
			cargar_textura();
			break;
		case '7'://Perspective
			Projection = 1;
			reshape(glutGet(GLUT_WINDOW_WIDTH), glutGet(GLUT_WINDOW_HEIGHT));
			break;
		case '8'://Ortho
			Projection = 2;
			reshape(glutGet(GLUT_WINDOW_WIDTH), glutGet(GLUT_WINDOW_HEIGHT));
			break;
		case '9'://frustrum
			Projection = 3;
			reshape(glutGet(GLUT_WINDOW_WIDTH), glutGet(GLUT_WINDOW_HEIGHT));
			break;
		case 'E':
		case 'e'://mostrar o no los vertices o triangulos
			if(modo_dibujo == 2)
				modo_dibujo++;
			else if(modo_dibujo == 1)
				modo_dibujo++;
			else modo_dibujo = 1;
			break;
		case 'q':
		case 'Q'://exit
		case 27:
			limpiarGrafo(&grafo_global);
			exit(0);
			break;
		case 'w':
		case 'W':
			rot_x -= 5;
			break;
		case 'a':
		case 'A':
			rot_y -= 5;
			break;
		case 's':
		case 'S':
			rot_x += 5;
			break;
		case 'd':
		case 'D':
			rot_y += 5;
			break;
		case 'x':
		case 'X':
			rot_z -= 5;
			break;
		case 'c':
		case 'C':
			rot_z += 5;
			break;
		case 'n':
		case 'N':
			trans_z += 0.2f;
			break;
		case 'm':
		case 'M':
			trans_z -= 0.2f;
			break;
		case '+':
			escala += 0.1f;
			break;
		case '-':
			if (escala > 0.1f) escala -= 0.1f;
			break;
		case 'g': 
		case 'G':
			normalizar = !normalizar;
			if(normalizar) glEnable(GL_NORMALIZE); else glDisable(GL_NORMALIZE);
			printf("Normalizacion: %s\n", normalizar ? "activada" : "desactivada");
			break;
		case 'r':
		case 'R'://reset
			escala = 1.0f;
			trans_x = 0.0f;
			trans_y = 0.0f;
			trans_z = 0.0f;
			rot_x = 0.0f;
			rot_y = 0.0f;
			rot_z = 0.0f;
			break;
	}
	glutPostRedisplay();
}
void teclasEspeciales(int key, int x, int y)
{
	switch (key) {
		case GLUT_KEY_UP:    
			trans_y += 0.2f; 
			break;
		case GLUT_KEY_DOWN:  
			trans_y -= 0.2f; 
			break;
		case GLUT_KEY_LEFT:  
			trans_x -= 0.2f; 
			break;
		case GLUT_KEY_RIGHT: 
			trans_x += 0.2f; 
			break;
	}
	glutPostRedisplay();
}*/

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

void dibujarOjo(float cx, float cy, float cz,  float hx, float hy)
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

void imprimirDatos()
{
	system("cls || clear");
	//mostramos los vertices y las aristas en la terminal
	imprimirVertices(grafo_global);
	puts("-------------------------------");
	imprimirAristas(grafo_global);
	imprimirTeclas();
}

/*void interpolar_movimiento(float *eje, float pos_base, float pos_destino, float iframe, float mframe)
{
	float t = (float)(contador_frame - iframe) / (mframe - iframe);

	if(t < 0.0f) t = 0.0f;   // antes de empezar
	if(t > 1.0f) t = 1.0f;   // despues de terminar: se queda en el destino

	*eje = pos_base + ((pos_destino - pos_base) * sqrtf(t));
}*/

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

// se llama cada ~16 ms con glutTimerFunc
/*void actualizarAnimacion(int valor)
{
	contador_frame++;

	for(Vertice *p = grafo_global; p != NULL; p = p->sig)
	{
		interpolar_movimiento(&(p->x), p->bx, p->dx, 0, FRAMES_ANIM);
		interpolar_movimiento(&(p->y), p->by, p->dy, 0, FRAMES_ANIM);
		interpolar_movimiento(&(p->z), p->bz, p->dz, 0, FRAMES_ANIM);
	}

	glutPostRedisplay();

	if(contador_frame < FRAMES_ANIM)
		glutTimerFunc(16, actualizarAnimacion, 0);
	else{
		animando = 0;
		imprimirDatos();
	}
}

// lo que llaman las teclas 0 a 3
void cambiarExpresion(char nombre_vertices[])
{
	iniciarTransicion(nombre_vertices);

	if(!animando){                   // evita dos timers corriendo a la vez
		animando = 1;
		glutTimerFunc(16, actualizarAnimacion, 0);
	}
}*/

Texture2D texturaRostro = { 0 };
void cargar_textura_raylib(void) {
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

void dibujarRostro(void) {
    rlPushMatrix();
        rlTranslatef(trans_x, trans_y, trans_z);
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
        rlSetTexture(texturaRostro.id);
        rlBegin(RL_TRIANGLES);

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

        rlEnd();
        rlSetTexture(0);
        rlEnableBackfaceCulling();

        float cx, cy, cz, hx, hy;
        if (medidasOjo(-1, &cx, &cy, &cz, &hx, &hy)) dibujarOjo(cx, cy, cz, hx, hy);
        if (medidasOjo( 1, &cx, &cy, &cz, &hx, &hy)) dibujarOjo(cx, cy, cz, hx, hy);
    rlPopMatrix();
}

void interpolar_movimiento(float *eje, float pos_base, float pos_destino, float iframe, float mframe) {
    float t = (float)(contador_frame - iframe) / (mframe - iframe);
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;
    *eje = pos_base + ((pos_destino - pos_base) * sqrtf(t));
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