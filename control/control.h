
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
#include <sys/msg.h>
#include <signal.h>
#include <pthread.h>

#include <time.h>
#include <sys/mman.h>
#include <sys/stat.h>

#define NO_HAYCARTA 0
#define MAX_JUGADORES 4

#define TESTIGO "TESTIGO"

#define TESTIGOINT 5

#define MESALLENA -1 // si numJugador es -1 la mesa está llena

#define AS1 1
#define AS2 11

#define FIGURA 10

#define TERMINAR 1

#define TERMINAR_JUGADOR 21

#define TAMAÑO_FICHERO 1024



// Todo de Semaforos
sem_t *semID = NULL;

// Estructura para enviar las colas de mansajes y recibi
struct mymsgbuf
{
  long mtype;
  int carta[2];
};

//PARA enviar resultado o testigo
struct msgbuf
{
  long mtype;
  int mensaje;
};

typedef enum
{
  LIBRE = 0,
  ACTIVO,
  PLANTADO,
  PASADO
} EstadoJugador;

//=====Estructura de jugador, tambien para crupier====
typedef struct
{
  int sumaCartas;
  EstadoJugador estado;
  int mano[12]; // mazo de cartas del jugador
  float apuesta;
  int numCartas;
  pid_t pidJugador;  // id del proceso del jugador
  int numeroJugador; // numero de jugador (0-3)

} Jugador;
//============================================

//=====Estructura de la memoria compartida====
typedef struct
{
  int buffer[4][13];
  int jugadores;
  int cartaCrupier;
  int sumCartaCrupier;
  int rondaActual; // <-- Lo incrementa el crupier al iniciar cada ronda
  pid_t pidCrupier;
  Jugador jugadoresActivos[4]; // <-- Array de jugadores activos, cada uno con su pid y estado

} PartidaMemoria;

//=====Estructura del argumento para hilos====
typedef struct
{
  int sumaCrupier;
  int sumaJugador;
  long pidJugador;
  int numDeJugador; //para multiplicarlo a la dirección al escribir. 
  int msg_id_crupier;
  char *direccionFichero; //para que cada hilo pueda escribir en el fichero
  int descriptorFicheroAbierto;
} datosResultado;

key_t clave;
int shmid;
PartidaMemoria *seg = NULL;
//============================================

/*
  ========= Funciones de crupier y jugadores===============
  obtenerCartas
  calcularPuntos
*/

// Esto lo usan todos los jugadores crupier incluido
int obtenerCartas(PartidaMemoria *seg)
{
  int i = 0;
  int figuraUno = 0;
  int numeroDos = 0;
  while (i == 0)
  {
    figuraUno = rand() % 4;
    numeroDos = rand() % 13;
    if (seg->buffer[figuraUno][numeroDos] != 0)
      i = seg->buffer[figuraUno][numeroDos];
  }
  seg->buffer[figuraUno][numeroDos] = 0;
  if (i >= 11)
    i = 10; // Las figuras valen 10
  return i;
}

// Calcula la puntuación de una mano teniendo en cuenta figuras (11,12,13 -> 10) y Ases (1 u 11)
int calcularPuntos(int mano[], int numCartas)
{
  int suma = 0;
  int ases = 0;

  for (int i = 0; i < numCartas; i++)
  {
    int carta = mano[i];
    if (carta == 1)
    {
      ases++;
      suma += 11; // Inicialmente contamos el As como 11
    }
    else if (carta >= 11 && carta <= 13)
    {
      suma += 10; // J, Q, K valen 10
    }
    else
    {
      suma += carta; // Cartas del 2 al 10
    }
  }

  // Si nos pasamos de 21 y tenemos Ases contados como 11, los convertimos a 1
  while (suma > 21 && ases > 0)
  {
    suma -= 10; // Restar 10 es pasar de 11 a 1
    ases--;
  }

  return suma;
}

/*
  Calcula el numero de jugador en base a su pid y
  la memoria compartida. suma jugadores para indicar al crupier que hay jugadores en partida.

*/
int verNumeroJugador(PartidaMemoria *seg, pid_t pidJugadorx)
{
  int numeroDeJugador = MESALLENA; // sera la posicion que coincida con la del pid, suponemos que no tiene posicion hasta que se encuentre hueco
  int flag = 0;
  int encontrado = 0;
  for (int i = 0; i < MAX_JUGADORES; i++)
  {
    if (seg->jugadoresActivos[i].pidJugador == pidJugadorx)
    {
      numeroDeJugador = i;
      encontrado = 1;
    }
    if (seg->jugadoresActivos[i].estado == LIBRE && flag == 0 && encontrado == 0)
    {
      // Hay un hueco para el jugador
      numeroDeJugador = i;
      seg->jugadoresActivos[i].estado = ACTIVO;
      flag++;
    }
  }
  if (numeroDeJugador != MESALLENA && encontrado == 0)
    seg->jugadores++;
  return numeroDeJugador;
}

void dibujarInterfaz(PartidaMemoria *seg, const char *rol, Jugador *jugando)
{
  // \033[2J limpia toda la pantalla | \033[H mueve el cursor a la fila 1, columna 1
  printf("\033[2J\033[H");
  // Se le pide a la ia una interfaz guapa
  printf("====================================================\n");
  printf("   CASINO SSOO - BLACKJACK   |   RONDA ACTUAL: %d\n", seg->rondaActual);
  printf("====================================================\n");
  printf("  Jugadores en mesa: %d / 4\n", seg->jugadores);

  if (seg->cartaCrupier > 0)
  {
    printf("  Carta visible Crupier: [%d]\n", seg->cartaCrupier);
  }
  else
  {
    printf("  Carta visible Crupier: [Esperando reparto]\n");
  }

  printf("----------------------------------------------------\n");
  if (jugando->numeroJugador == -1)
  {
    printf("  VISTA: %s (PID %d)\n", rol, getpid());
    printf("  Puntuacion Crupier: %d\n", seg->sumCartaCrupier);
    printf("  Jugadors en partida: %d\n", seg->jugadores);
  }
  else
  {
    printf("  Vista jugador numero: %s #%d (PID %d)\n", rol, jugando->numeroJugador, getpid());
    printf("  Tus puntos actuales: %d  |  Tu apuesta: %f EUR | Tu numero de cartas: %d \n", jugando->sumaCartas, jugando->apuesta, jugando->numCartas);
  }
  const char * estado = "LIBRE";
  switch (jugando->estado)
  {
  case LIBRE:
    estado = "LIBRE";
    break;
  case ACTIVO:    
    estado = "ACTIVO";
    break; 
  case PLANTADO:
    estado = "PLANTADO";
    break;
  case PASADO:
    estado = "PASADO";
    break;
  }
  printf("----------------------------------------------------\n");
  printf("  ESTADO: %s\n", estado);
  printf("====================================================\n");
  fflush(stdout); // Fuerza a que se dibuje al instante en pantalla
}
