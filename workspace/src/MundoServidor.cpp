// MundoServidor.cpp: implementation of the CMundoServidor class.
//////////////////////////////////////////////////////////////////////
#include <fstream>
#include "MundoServidor.h"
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
#include <pthread.h>

// P5: IP y puerto del servidor
// Para probar en la misma maquina: "127.0.0.1"
// Para probar en parejas: la IP de esta maquina (ver con ifconfig)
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
// Hilo que recibe las teclas del cliente
//////////////////////////////////////////////////////////////////////

void* hilo_comandos(void* d)
{
	CMundoServidor* p=(CMundoServidor*) d;
	p->RecibeComandosJugador();
	return NULL;
}

void CMundoServidor::RecibeComandosJugador()
{
	while (1) {
		char key;
		int n = s_comunicacion.Receive(&key, 1);   // P5: tecla por el socket
		if (n <= 0) {
			printf("El cliente se ha desconectado\n");
			break;
		}
		if(key=='s')jugador1.velocidad.y=-4;
		if(key=='w')jugador1.velocidad.y=4;
		if(key=='x')jugador1.velocidad.y=0;   // parada (la usa el bot)
		if(key=='l')jugador2.velocidad.y=-4;
		if(key=='o')jugador2.velocidad.y=4;
	}
}

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CMundoServidor::CMundoServidor()
{
	fd_logger = -1;
	puntos1=0;
	puntos2=0;
	Init();
}

CMundoServidor::~CMundoServidor()
{
	if (fd_logger >= 0)
		close(fd_logger);
	s_comunicacion.Close();     // P5
	s_conexion.Close();         // P5
}

void CMundoServidor::InitGL()
{
	//Habilitamos las luces, la renderizacion y el color de los materiales
	glEnable(GL_LIGHT0);
	glEnable(GL_LIGHTING);
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_COLOR_MATERIAL);
	
	glMatrixMode(GL_PROJECTION);
	gluPerspective( 40.0, 800/600.0f, 0.1, 150);
	
	fd_logger = open("/tmp/loggerfifo", O_WRONLY);
	if (fd_logger < 0)
		perror("No se pudo abrir la tuberia (esta el logger en ejecucion?)");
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

void CMundoServidor::OnDraw()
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

void CMundoServidor::OnTimer(int value)
{	
	jugador1.Mueve(0.025f);
	jugador2.Mueve(0.025f);
	esfera.Mueve(0.025f);
	int i;
	for(i=0;i<paredes.size();i++)
	{
		paredes[i].Rebota(esfera);
		paredes[i].Rebota(jugador1);
		paredes[i].Rebota(jugador2);
	}

	jugador1.Rebota(esfera);
	jugador2.Rebota(esfera);

	if(fondo_izq.Rebota(esfera))
	{
		esfera.centro.x=0;
		esfera.centro.y=rand()/(float)RAND_MAX;
		esfera.velocidad.x=2+2*rand()/(float)RAND_MAX;
		esfera.velocidad.y=2+2*rand()/(float)RAND_MAX;
		puntos2++;
		if (fd_logger >= 0) {
			char cad[100];
			snprintf(cad, sizeof(cad),
			         "Jugador 2 marca 1 punto, lleva un total de %d puntos.\n", puntos2);
			write(fd_logger, cad, strlen(cad));
		}
	}

	if(fondo_dcho.Rebota(esfera))
	{
		esfera.centro.x=0;
		esfera.centro.y=rand()/(float)RAND_MAX;
		esfera.velocidad.x=-2-2*rand()/(float)RAND_MAX;
		esfera.velocidad.y=-2-2*rand()/(float)RAND_MAX;
		puntos1++;
		if (fd_logger >= 0) {
			char cad[100];
			snprintf(cad, sizeof(cad),
			         "Jugador 1 marca 1 punto, lleva un total de %d puntos.\n", puntos1);
			write(fd_logger, cad, strlen(cad));
		}
	}

	// P5: enviar el estado del juego al cliente por el socket (6)
	char cad[200];
	memset(cad, 0, sizeof(cad));
	sprintf(cad,"%f %f %f %f %f %f %f %f %f %f %d %d",
		esfera.centro.x, esfera.centro.y,
		jugador1.x1, jugador1.y1, jugador1.x2, jugador1.y2,
		jugador2.x1, jugador2.y1, jugador2.x2, jugador2.y2,
		puntos1, puntos2);
	s_comunicacion.Send(cad, sizeof(cad));

	// Fin de partida
	if(puntos1>=5 || puntos2>=5)
	{
		if (fd_logger >= 0) {
			char mensaje_fin[256];
			sprintf(mensaje_fin, "Fin de la partida\n");
			write(fd_logger, mensaje_fin, strlen(mensaje_fin));
		}
		exit(0);
	}
}

void CMundoServidor::OnKeyboardDown(unsigned char key, int x, int y)
{
	switch(key)
	{
	case 's':jugador1.velocidad.y=-4;break;
	case 'w':jugador1.velocidad.y=4;break;
	case 'l':jugador2.velocidad.y=-4;break;
	case 'o':jugador2.velocidad.y=4;break;
	}
}

void CMundoServidor::Init()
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
//cambios P5
	// Si el cliente se cae, que el servidor no muera al hacer Send
	signal(SIGPIPE, SIG_IGN);

	// P5 (2): enlazar el socket de conexion a la IP y puerto
	char ip[] = IP_SERVIDOR;
	if (s_conexion.InitServer(ip, PUERTO) < 0) {
		printf("Error al iniciar el servidor en %s:%d\n", ip, PUERTO);
		exit(1);
	}

	// P5 (3, 4): esperar a que se conecte un cliente
	printf("Servidor escuchando en %s:%d. Esperando cliente...\n", ip, PUERTO);
	s_comunicacion = s_conexion.Accept();

	// P5 (5): recibir el nombre del cliente e imprimirlo por pantalla
	char nombre[100];
	if (RecibeTodo(s_comunicacion, nombre, sizeof(nombre)) <= 0) {
		printf("Error al recibir el nombre del cliente\n");
		exit(1);
	}
	nombre[sizeof(nombre)-1] = '\0';
	printf("Cliente conectado: %s\n", nombre);

	// P5 (7): hilo que recibe las teclas por el socket
	pthread_create(&thid1, NULL, hilo_comandos, this);
}

