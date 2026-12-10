// MundoCliente.h: interface for the CMundoCliente class.
//////////////////////////////////////////////////////////////////////

#if !defined(_MUNDO_CLIENTE_H_)
#define _MUNDO_CLIENTE_H_

#include <vector>
#include "Plano.h"
#include "Esfera.h"
#include "Raqueta.h"
#include "DatosMemCompartida.h"

class CMundoCliente  
{
public:
	void Init();
	CMundoCliente();
	virtual ~CMundoCliente();	
	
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

	DatosMemCompartida* pMemC;   // memoria compartida con el bot (p3)

	int fd_coord;                // P4: FIFO servidor -> cliente
	int fd_teclas;               // P4: FIFO cliente -> servidor
};

#endif // !defined(_MUNDO_CLIENTE_H_)
