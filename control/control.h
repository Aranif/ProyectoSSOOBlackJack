#include <stdio.h> 
#include <sys/wait.h>
#include <sys/types.h> 
#include <sys/ipc.h> 
#include <sys/shm.h> 
#include <string.h> 
#include <ctype.h>
#include <semaphore.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>

#define NO_HAYCARTA 0

#define AS1 1
#define AS2 11

#define FIGURA 10

//=====Estructura de la memoria compartida====
typedef struct{
    int buffer[4][13];
    int apuestas[4];    //apuestas de cada jugador´
    pid_t jugadores[4]; //id de los procesos de los jugadores que se inician
    pid_t crupier;         //id del proceso del crupier
    int cartaCrupier;
    int sumCartaCrupier; 
    int rondas;
}CartasMemoria; 
//============================================

//=====Estructura de jugador, tambien para crupier====
typedef struct{
    int sumaCartas;
    int mazo[12];   //mazo de cartas del jugador
    int apuesta;
    int numCartas;
    pid_t idJugador; //id del proceso del jugador

}Jugador;
//============================================

//Todo de Semaforos
sem_t *semID = NULL;

//Todo de Memoria C
key_t clave;
int shmid;
CartasMemoria  *seg = NULL;


/*
========= Funciones de crupier y jugadores===============
obtenerCartas 
calcularPuntos
*/
//Esto lo usan todos los jugadores crupier incluido
int obtenerCartas(CartasMemoria *seg){
    int i = 0;
    int figuraUno = 0;
    int numeroDos = 0;
    while(i == 0){
        figuraUno = rand() % 4;
        numeroDos = rand() % 13;
        i = seg->buffer[figuraUno][numeroDos]; 
    }
    seg->buffer[figuraUno][numeroDos] = 0;
    return i;
}

// Calcula la puntuación de una mano teniendo en cuenta figuras (11,12,13 -> 10) y Ases (1 u 11)
int calcularPuntos(int mano[], int numCartas) {
    int suma = 0;
    int ases = 0;

    for (int i = 0; i < numCartas; i++) {
        int carta = mano[i];
        if (carta == 1) {
            ases++;
            suma += 11; // Inicialmente contamos el As como 11
        } else if (carta >= 11 && carta <= 13) {
            suma += 10; // J, Q, K valen 10
        } else {
            suma += carta; // Cartas del 2 al 10
        }
    }

    // Si nos pasamos de 21 y tenemos Ases contados como 11, los convertimos a 1
    while (suma > 21 && ases > 0) {
        suma -= 10; // Restar 10 es pasar de 11 a 1
        ases--;
    }

    return suma;
}
