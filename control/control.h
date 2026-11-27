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
#define MAX_JUGADORES 4

#define AS1 1
#define AS2 11

#define FIGURA 10

//Todo de Semaforos
sem_t *semID = NULL;

typedef enum {
    LIBRE = 0,    
    ACTIVO,       
    PLANTADO,     
    PASADO        
} EstadoJugador;

//=====Estructura de jugador, tambien para crupier====
typedef struct{
    int sumaCartas;
    EstadoJugador estado;
    int mazo[12];   //mazo de cartas del jugador
    int apuesta;
    int numCartas;
    pid_t idJugador; //id del proceso del jugador
    int numeroJugador; //numero de jugador (0-3)

}Jugador;
//============================================


//=====Estructura de la memoria compartida====
typedef struct {
    int buffer[4][13];
    int jugadores;
    int apuestas[4];
    int cartaCrupier;
    int sumCartaCrupier;
    int rondaActual;       // <-- Lo incrementa el crupier al iniciar cada ronda
    pid_t pidCrupier;
    Jugador jugadoresActivos[4]; // <-- Array de jugadores activos, cada uno con su pid y estado

} CartasMemoria;

key_t clave;
int shmid;
CartasMemoria  *seg = NULL;
//============================================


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

//Calcula el numero de jugador en base a su pid y la memoria compartida
int verNumeroJugador(pid_t idJugador, CartasMemoria *seg) {
    int numeroDeJugador = 0; //sera la posicion que coincida con la del pid

    return numeroDeJugador;
}

void dibujarInterfaz(CartasMemoria *seg, const char *rol, int idJugador, int puntosPropios, const char *estado) {
    // \033[2J limpia toda la pantalla | \033[H mueve el cursor a la fila 1, columna 1
    printf("\033[2J\033[H"); 
    //Se le pide a la ia una interfaz guapa 
    printf("====================================================\n");
    printf("   CASINO SSOO - BLACKJACK   |   RONDA ACTUAL: %d\n", seg->rondaActual);
    printf("====================================================\n");
    printf("  Jugadores en mesa: %d / 4\n", seg->jugadores);
    
    if (seg->cartaCrupier > 0) {
        printf("  Carta visible Crupier: [%d]\n", seg->cartaCrupier);
    } else {
        printf("  Carta visible Crupier: [Esperando reparto]\n");
    }
    
    printf("----------------------------------------------------\n");
    if (idJugador == -1) {
        printf("  VISTA: %s (PID %d)\n", rol, getpid());
        printf("  Puntuacion Crupier: %d\n", seg->sumCartaCrupier);
    } else {
        printf("  VISTA: %s #%d (PID %d)\n", rol, idJugador, getpid());
        printf("  Tus puntos actuales: %d  |  Tu apuesta: %d EUR\n", puntosPropios, seg->apuestas[idJugador]);
    }
    printf("----------------------------------------------------\n");
    printf("  ESTADO: %s\n", estado);
    printf("====================================================\n");
    fflush(stdout); // Fuerza a que se dibuje al instante en pantalla
}
