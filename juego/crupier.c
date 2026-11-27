#include "../control/control.h"

void avisodeNuevaRonda(int cartaVisible) {
    printf("\n==================================================\n");
    printf("Nueva ronda, el crupier ha repartido las cartas.\n");
    printf("[CRUPIER] catas: %d\n,  X", cartaVisible);
    printf("==================================================\n");
}



int main(void){
    //Variables a usar
    Jugador jugadorx;
    int errores = 0;
    //======Semaforo=========
    semID = sem_open("mutex", 0);
    if (semID == SEM_FAILED) {
        perror("Error al abrir el semaforo en crupier");
        errores = 1;
    }
    //======Memoria compartida=========
    clave = ftok(".", 'S');
    if ((shmid = shmget(clave, sizeof(CartasMemoria), 0)) == -1) {
        perror("Error al acceder a la memoria compartida");
        errores = 1;
    }

    seg = (CartasMemoria *)shmat(shmid, NULL, 0);
    if (seg == (CartasMemoria *)-1) {
        perror("Error al mapear la memoria compartida");
        errores = 1;
    }

    //======Cola de mensajes=========
    int msg_id = msgget(ftok(".", 'M'), 0660);
    if (msg_id == -1) {
        perror("Error al acceder a la cola de mensajes");
        errores = 1;
    }



    if(errores == 0){

        jugadorx.idJugador = getpid();
        
        /*Primero el crupier se reparte sus dos 
        cartas y muestra una de ellas a los jugadores*/
        printf("EL crupier ha empezado la partida y se reparte sus dos cartas.\n");

        sem_wait(semID); //Bloqueamos el semaforo

        seg->pidCrupier = jugadorx.idJugador;
        jugadorx.mazo[0] = obtenerCartas(seg);
        jugadorx.mazo[1] = obtenerCartas(seg);
        jugadorx.numCartas = 2; // El crupier tiene dos cartas
        seg->cartaCrupier = jugadorx.mazo[0]; // Guardamos la carta visible del crupier en memoria compartida
        seg->sumCartaCrupier = calcularPuntos(jugadorx.mazo, 2); // Calculamos la suma de las cartas del crupier
        
        sem_post(semID); //Desbloqueamos el semaforo

        /*El crupier empieza a enviar sus las cartas a los jugadores 
        uno a uno, a traveés de la cola de mensajes*/



    }
    
        
    return 0;
}