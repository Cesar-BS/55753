// MundoServidor.h: interface for the CMundoServidor class.
//////////////////////////////////////////////////////////////////////

#if !defined(_MUNDO_SERVIDOR_H_)
#define _MUNDO_SERVIDOR_H_

#include <vector>
#include <pthread.h>
#include "Plano.h"
#include "Esfera.h"
#include "Raqueta.h"
#include "Socket.h"

class CMundoServidor  
{
public:
	void Init();
	CMundoServidor();
	virtual ~CMundoServidor();	
	
	void InitGL();	
	void OnKeyboardDown(unsigned char key, int x, int y);
	void OnTimer(int value);
	void OnDraw();	

	Esfera esfera;
	std::vector<Plano> paredes;
	Plano fondo_izq;
	Plano fondo_dcho;
	Raqueta jugador1;
	Raqueta jugador2;

	int puntos1;
	int puntos2;

	int fd_logger;               // FIFO hacia el logger (p2)

	Socket s_conexion;             // P5: socket de conexion
	Socket s_comunicacion;         // P5: socket de comunicacion con el cliente
	pthread_t thid1;             // P4: hilo que recibe las teclas
	void RecibeComandosJugador();// P4
};

#endif // !defined(_MUNDO_SERVIDOR_H_)
