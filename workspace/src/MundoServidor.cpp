// Mundo.cpp: implementation of the CMundo class.
//
//////////////////////////////////////////////////////////////////////
#include <fstream>
#include "MundoServidor.h"
#include "glut.h"

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <pthread.h>
#include <signal.h>

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CMundo::CMundo()
{
	Init();
}

CMundo::~CMundo()
{
	if (fd_logger >= 0)
		close(fd_logger);
	for (int i = 0; i < conexiones.size(); i++)
		conexiones[i].Close();
	s_conexion.Close();
}

void CMundo::InitGL()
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
void CMundo::OnDraw()
{
	//Borrado de la pantalla	
   	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	//Para definir el punto de vista
	glMatrixMode(GL_MODELVIEW);	
	glLoadIdentity();
	
	gluLookAt(0.0, 0, 17,  // posicion del ojo
		0.0, 0.0, 0.0,      // hacia que punto mira  (0,0,0) 
		0.0, 1.0, 0.0);      // definimos hacia arriba (eje Y)    

	/////////////////
	///////////
	//		AQUI EMPIEZA MI DIBUJO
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

	/////////////////
	///////////
	//		AQUI TERMINA MI DIBUJO
	////////////////////////////

	//Al final, cambiar el buffer
	glutSwapBuffers();
}

void CMundo::OnTimer(int value)
{	
	// Mientras no haya ningun cliente conectado, juego en pausa
	if (conexiones.size()==0)
		return;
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
		char buffer[1024];
		sprintf(buffer, "Jugador 2 marca 1 punto, total de puntos: %d", puntos2);
		if (fd_logger >= 0)
			write(fd_logger, buffer, sizeof(buffer));
	}

	if(fondo_dcho.Rebota(esfera))
	{
		esfera.centro.x=0;
		esfera.centro.y=rand()/(float)RAND_MAX;
		esfera.velocidad.x=-2-2*rand()/(float)RAND_MAX;
		esfera.velocidad.y=-2-2*rand()/(float)RAND_MAX;
		puntos1++;
		char buffer[1024];
		sprintf(buffer, "Jugador 1 marca 1 punto, total de puntos: %d", puntos1);
		if (fd_logger >= 0)
			write(fd_logger, buffer, sizeof(buffer));
	}
	
	// Enviar las coordenadas al cliente
	char cad[200];
	sprintf(cad, "%f %f %f %f %f %f %f %f %f %f %d %d",
		esfera.centro.x, esfera.centro.y,
		jugador1.x1, jugador1.y1, jugador1.x2, jugador1.y2,
		jugador2.x1, jugador2.y1, jugador2.x2, jugador2.y2,
		puntos1, puntos2);
	//write(fd_coordenadas, cad, sizeof(cad));
	
	//s_comunicacion.Send(cad, sizeof(cad));
	
	for (int i = 0; i < conexiones.size(); i++)
		conexiones[i].Send(cad, sizeof(cad));

	if (puntos1 >= 3 || puntos2 >= 3)
	{
		exit(0);
	}
	
	
}

void CMundo::OnKeyboardDown(unsigned char key, int x, int y)
{
	switch(key)
	{
//	case 'a':jugador1.velocidad.x=-1;break;
//	case 'd':jugador1.velocidad.x=1;break;
	case 's':jugador1.velocidad.y=-4;break;
	case 'w':jugador1.velocidad.y=4;break;
	case 'l':jugador2.velocidad.y=-4;break;
	case 'o':jugador2.velocidad.y=4;break;

	}
}

// Datos que necesita cada hilo de comandos: el mundo y el indice del cliente
struct DatosHilo
{
	CMundo* mundo;
	int indice;
};

void* hilo_comandos(void* d)
{
	DatosHilo* datos = (DatosHilo*) d;
	datos->mundo->RecibeComandosJugador(datos->indice);
	delete datos;
	return NULL;
}

void* hilo_conexiones(void* d)
{
	CMundo* p = (CMundo*) d;
	p->GestionaConexiones();
	return NULL;
}

void CMundo::Init()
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
	
	puntos1 = 0;
	puntos2 = 0;

	fd_logger = open("/tmp/FIFO_LOGGER", O_WRONLY);
	if (fd_logger < 0)
		perror("No puede abrirse el FIFO del logger");
		
	
	// Socket de conexion: se enlaza a la IP y el puerto del servidor y escucha
	char ip[] = "127.0.0.1";
	if (s_conexion.InitServer(ip, 12000) < 0)
	{
		printf("Error al iniciar el servidor\n");
		exit(1);
	}

	// Si un cliente se desconecta, enviarle datos no debe matar al servidor
	signal(SIGPIPE, SIG_IGN);

	// Reservar sitio para 10 clientes, para que el vector no se mueva de memoria
	// mientras los otros hilos lo estan usando
	conexiones.reserve(10);
	nombres.reserve(10);

	// Hilo que se queda aceptando clientes
	pthread_create(&thid_conexiones, NULL, hilo_conexiones, this);
	
}

void CMundo::GestionaConexiones()
{
	while (1)
	{
		// Espera a que se conecte un cliente (bloqueante)
		Socket s = s_conexion.Accept();

		// Recibe su nombre
		char nombre[100];
		if (s.Receive(nombre, sizeof(nombre)) <= 0)
			continue;

		// Guarda su socket y su nombre
		conexiones.push_back(s);
		nombres.push_back(nombre);
		int indice = conexiones.size() - 1;
		printf("Se ha conectado el cliente %d: %s\n", indice + 1, nombre);

		// Crea un hilo para recibir sus teclas
		DatosHilo* datos = new DatosHilo;
		datos->mundo = this;
		datos->indice = indice;
		pthread_t th;
		pthread_create(&th, NULL, hilo_comandos, datos);
	}
}

void CMundo::RecibeComandosJugador(int indice)
{
	while (1)
	{
		usleep(10);
		char cad[100];
		if (conexiones[indice].Receive(cad, sizeof(cad)) <= 0)
			break;               // el cliente se ha desconectado
		unsigned char key;
		sscanf(cad, "%c", &key);

		// El cliente 1 maneja la raqueta izquierda y el cliente 2 la derecha.
		// Cada uno puede usar w/s u o/l.
		Raqueta* raqueta;
		if (indice == 0)
			raqueta = &jugador1;
		else if (indice == 1)
			raqueta = &jugador2;
		else
			continue;            // a partir del tercero, solo miran

		if (key == 'w' || key == 'o') raqueta->velocidad.y = 4;
		if (key == 's' || key == 'l') raqueta->velocidad.y = -4;
	}
}

