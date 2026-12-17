// MundoCliente.cpp: implementation of the CMundoCliente class.
//////////////////////////////////////////////////////////////////////
#include <fstream>
#include "MundoCliente.h"
#include "glut.h"

#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <signal.h>

#include <fcntl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/mman.h>

// P5: IP y puerto del servidor (deben coincidir con los del servidor)
#define IP_SERVIDOR "127.0.0.1"
#define PUERTO      12000

// Recibe exactamente 'len' bytes (TCP puede partir los mensajes)
static int RecibeTodo(Socket& s, char* buf, int len)
{
	int total = 0;
	while (total < len) {
		int n = s.Receive(buf + total, len - total);
		if (n <= 0) return n;
		total += n;
	}
	return total;
}

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CMundoCliente::CMundoCliente()
{
	puntos1=0;
	puntos2=0;
	Init();
}

CMundoCliente::~CMundoCliente()
{
	s_comunicacion.Close();                       // P5
	munmap(pMemC, sizeof(DatosMemCompartida));
}

void CMundoCliente::InitGL()
{
	//Habilitamos las luces, la renderizacion y el color de los materiales
	glEnable(GL_LIGHT0);
	glEnable(GL_LIGHTING);
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_COLOR_MATERIAL);
	
	glMatrixMode(GL_PROJECTION);
	gluPerspective( 40.0, 800/600.0f, 0.1, 150);
}

void print(char *mensaje, int x, int y, float r, float g, float b)
{
	glDisable (GL_LIGHTING);

	glMatrixMode(GL_TEXTURE);
	glPushMatrix();
	glLoadIdentity();

	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	gluOrtho2D(0, glutGet(GLUT_WINDOW_WIDTH), 0, glutGet(GLUT_WINDOW_HEIGHT) );

	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();

	glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_BLEND);
	glColor3f(r,g,b);
	glRasterPos3f(x, glutGet(GLUT_WINDOW_HEIGHT)-18-y, 0);
	int len = strlen (mensaje );
	for (int i = 0; i < len; i++) 
		glutBitmapCharacter (GLUT_BITMAP_HELVETICA_18, mensaje[i] );
		
	glMatrixMode(GL_TEXTURE);
	glPopMatrix();

	glMatrixMode(GL_PROJECTION);
	glPopMatrix();

	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();

	glEnable( GL_DEPTH_TEST );
}

void CMundoCliente::OnDraw()
{
	//Borrado de la pantalla	
   	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	//Para definir el punto de vista
	glMatrixMode(GL_MODELVIEW);	
	glLoadIdentity();
	
	gluLookAt(0.0, 0, 17,  // posicion del ojo
		0.0, 0.0, 0.0,      // hacia que punto mira  (0,0,0) 
		0.0, 1.0, 0.0);      // definimos hacia arriba (eje Y)    

	char cad[100];
	sprintf(cad,"Jugador1: %d",puntos1);
	print(cad,10,0,1,1,1);
	sprintf(cad,"Jugador2: %d",puntos2);
	print(cad,650,0,1,1,1);
	int i;
	for(i=0;i<paredes.size();i++)
		paredes[i].Dibuja();

	fondo_izq.Dibuja();
	fondo_dcho.Dibuja();
	jugador1.Dibuja();
	jugador2.Dibuja();
	esfera.Dibuja();

	//Al final, cambiar el buffer
	glutSwapBuffers();
}

void CMundoCliente::OnTimer(int value)
{
	// P5 (5): recibir las coordenadas por el socket
	char cad[200];
	if (RecibeTodo(s_comunicacion, cad, sizeof(cad)) <= 0) {
		printf("El servidor se ha desconectado\n");
		exit(0);
	}

	sscanf(cad,"%f %f %f %f %f %f %f %f %f %f %d %d",
		&esfera.centro.x, &esfera.centro.y,
		&jugador1.x1, &jugador1.y1, &jugador1.x2, &jugador1.y2,
		&jugador2.x1, &jugador2.y1, &jugador2.x2, &jugador2.y2,
		&puntos1, &puntos2);

	// Bot (p3): pasar datos al bot y aplicar su accion
	pMemC->esfera = esfera;
	pMemC->raqueta1 = jugador1;
	if (pMemC->accion == 1)
		OnKeyboardDown('w', 0, 0);
	else if (pMemC->accion == -1)
		OnKeyboardDown('s', 0, 0);
	else
		OnKeyboardDown('x', 0, 0);   // parar raqueta
}

void CMundoCliente::OnKeyboardDown(unsigned char key, int x, int y)
{
	// P5 (6): enviar la tecla por el socket
	char c = key;
	s_comunicacion.Send(&c, 1);
}

void CMundoCliente::Init()
{
	Plano p;
//pared inferior
	p.x1=-7;p.y1=-5;
	p.x2=7;p.y2=-5;
	paredes.push_back(p);

//superior
	p.x1=-7;p.y1=5;
	p.x2=7;p.y2=5;
	paredes.push_back(p);

	fondo_izq.r=0;
	fondo_izq.x1=-7;fondo_izq.y1=-5;
	fondo_izq.x2=-7;fondo_izq.y2=5;

	fondo_dcho.r=0;
	fondo_dcho.x1=7;fondo_dcho.y1=-5;
	fondo_dcho.x2=7;fondo_dcho.y2=5;

	//a la izq
	jugador1.g=0;
	jugador1.x1=-6;jugador1.y1=-1;
	jugador1.x2=-6;jugador1.y2=1;

	//a la dcha
	jugador2.g=0;
	jugador2.x1=6;jugador2.y1=-1;
	jugador2.x2=6;jugador2.y2=1;

	// Fichero proyectado en memoria para comunicar con el bot (p3)
	int fdmem = open("/tmp/datosBot.txt", O_RDWR | O_CREAT | O_TRUNC, 0666);
	if (fdmem < 0) {
		perror("No puede crearse el fichero de memoria compartida");
		exit(1);
	}
	ftruncate(fdmem, sizeof(DatosMemCompartida));
	pMemC = (DatosMemCompartida *) mmap(NULL, sizeof(DatosMemCompartida),
	                                    PROT_READ | PROT_WRITE, MAP_SHARED, fdmem, 0);
	close(fdmem);
	if (pMemC == MAP_FAILED) {
		perror("Error en la proyeccion del fichero");
		exit(1);
	}
	pMemC->accion = 0;

	signal(SIGPIPE, SIG_IGN);

	// P5 (2): pedir el nombre por teclado
	char nombre[100];
	memset(nombre, 0, sizeof(nombre));
	printf("Introduce tu nombre: ");
	fflush(stdout);
	if (fgets(nombre, sizeof(nombre), stdin) == NULL)
		strcpy(nombre, "Anonimo");
	nombre[strcspn(nombre, "\n")] = '\0';

	// P5 (3): conectarse a la IP y puerto del servidor
	char ip[] = IP_SERVIDOR;
	if (s_comunicacion.Connect(ip, PUERTO) < 0) {
		printf("No se pudo conectar con el servidor %s:%d (esta en marcha?)\n", ip, PUERTO);
		exit(1);
	}

	// P5 (4): enviar el nombre
	s_comunicacion.Send(nombre, sizeof(nombre));
}
