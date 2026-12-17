cmake_minimum_required(VERSION 3.10)
PROJECT(TENIS)

INCLUDE_DIRECTORIES(include)

SET(COMMON_SRCS
	src/Esfera.cpp
	src/Plano.cpp
	src/Raqueta.cpp
	src/Vector2D.cpp
	src/Socket.cpp)

ADD_EXECUTABLE(servidor src/servidor.cpp src/MundoServidor.cpp ${COMMON_SRCS})
ADD_EXECUTABLE(cliente  src/cliente.cpp  src/MundoCliente.cpp  ${COMMON_SRCS})
ADD_EXECUTABLE(logger   src/logger.cpp)
ADD_EXECUTABLE(bot      src/bot.cpp)

TARGET_LINK_LIBRARIES(servidor glut GL GLU pthread)
TARGET_LINK_LIBRARIES(cliente  glut GL GLU)
