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
  
    semID = sem_open("mutex", 0);
    if (semID == SEM_FAILED) {
        perror("Error al abrir el semaforo en crupier");
        errores = 1;
    }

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

    if(errores == 0){
        jugadorx.idJugador = getpid();
        seg->crupier = jugadorx.idJugador;

        //Primero el crupier se reparte sus dos cartas y muestra una de ellas a los jugadores
        printf("EL crupier ha empezado la partida y se reparte sus dos cartas.\n");

        sem_wait(semID); //Bloqueamos el semaforo
        jugadorx.mazo[0] = obtenerCartas(seg);
        jugadorx.mazo[1] = obtenerCartas(seg);
        jugadorx.numCartas = 2; // El crupier tiene dos cartas
        seg->cartaCrupier = jugadorx.mazo[0]; // Guardamos la carta visible del crupier en memoria compartida
        seg->sumCartaCrupier = calcularPuntos(jugadorx.mazo, 2); // Calculamos la suma de las cartas del crupier
        avisodeNuevaRonda(seg->cartaCrupier); // Avisamos a los jugadores de la nueva ronda y la carta visible del crupier
        sem_post(semID); //Desbloqueamos el semaforo

        //======Envio de señal a los jugadores para que empiecen a jugar========
        
        //======================================================================

        //ESPERA A QUE LOS JUGADORES TENGAN SUS DOS PRIMERAS CARTAS
        printf("[CRUPIER] Esperando a que los jugadores terminen su turno...\n");
        //con señales o no se se puede hacer 
        

        //CUENATO ACABEN TURNO DEL CRUPIER VE SI PLANTAR O SEGUIR COGIENDO
        sem_wait(semID);

        printf("\n[CRUPIER] Destapa su segunda carta: %d\n", jugadorx.mazo[1]);
        printf("[CRUPIER] Puntuacion inicial: %d\n", seg->sumCartaCrupier);
        while(jugadorx.sumaCartas < 17){
            jugadorx.mazo[jugadorx.numCartas] = obtenerCartas(seg);
            jugadorx.numCartas++;
            jugadorx.sumaCartas = calcularPuntos(jugadorx.mazo, jugadorx.numCartas);
            printf("[CRUPIER] Coge una carta: %d\n", jugadorx.mazo[jugadorx.numCartas - 1]);
            printf("[CRUPIER] Puntuacion actual: %d\n", jugadorx.sumaCartas);
        }

    }
    
        
    return 0;
}