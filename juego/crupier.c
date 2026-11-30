#include "../control/control.h"

#define INICIAR 1
#define NOINICIAR 0

void avisodeNuevaRonda(int cartaVisible)
{
    printf("\n==================================================\n");
    printf("Nueva ronda, el crupier ha repartido las cartas.\n");
    printf("[CRUPIER] catas: %d\n,  X", cartaVisible);
    printf("==================================================\n");
}

int main(void)
{
    // Variables a usar
    Jugador crupier;
    int jugadoresEnPartida = 0;
    int errores = 0;
    struct mymsgbuf qbuffer;
    struct msgbuf interaccionCrupierJugador;

    //======Semaforo=========
    semID = sem_open("mutex", 0);
    if (semID == SEM_FAILED)
    {
        perror("Error al abrir el semaforo en crupier");
        errores = 1;
    }

    //======Memoria compartida=========
    clave = ftok(".", 'S');
    if ((shmid = shmget(clave, sizeof(PartidaMemoria), 0)) == -1)
    {
        perror("Error al acceder a la memoria compartida");
        errores = 1;
    }

    seg = (PartidaMemoria *)shmat(shmid, NULL, 0);
    if (seg == (PartidaMemoria *)-1)
    {
        perror("Error al mapear la memoria compartida");
        errores = 1;
    }

    //======Cola de mensajes=========
    // crea el testigo para repartir cartas
    int msg_id = msgget(ftok(".", 'M'), IPC_CREAT |0660);
    if (msg_id == -1)
    {
        perror("Error al acceder a la cola de mensajes");
        errores = 1;
    }






    if (errores == 0)
    {
        int iniciar = NOINICIAR;
        char respuestaAlscan;
        int mensajeMostrar = 0;
        // Hay que esperar que haya jugadores conectados
        printf("Se ha iniciado una mesa.\n");
        crupier.pidJugador = getpid();

        sem_wait(semID);
        seg->pidCrupier = crupier.pidJugador;
        sem_post(semID);

        // ESPERAMOS A QUE HAYA UN JUGADOR ALMENOS
        while (iniciar == NOINICIAR)
        {
            sem_wait(semID);
            jugadoresEnPartida = seg->jugadores;
            sem_post(semID);

            if (jugadoresEnPartida == 0)
            {
                if (mensajeMostrar == 0)
                {
                    printf("Aún no hay jugadores en partida...\n");
                    mensajeMostrar = 1; // Ya se ha mostrado el mensaje una vez

                    // se puede hacer con \r\033[K pero es un poco porro
                }
            }
            else
            {
                printf("¿Hay %d jugador en la mesa desa iniciar ronda?\n", jugadoresEnPartida);
                scanf("%c", &respuestaAlscan);
                if (respuestaAlscan == 's' || respuestaAlscan == 'S')
                {
                    iniciar = INICIAR;
                }
                else
                {
                    printf("Esperando a más jugadores.\n");
                    sleep(1.5);
                }
            }
 
        }

         if (iniciar == INICIAR)
            {
                /*Primero el crupier se reparte sus dos
                cartas y muestra una de ellas a los jugadores*/
                printf("EL crupier ha empezado la partida y se reparte sus dos cartas.\n");
                crupier.estado = ACTIVO;
                crupier.numeroJugador = -1;

                sem_wait(semID); // Bloqueamos el semaforo

                seg->rondaActual = 1;
                //incluir srand para que me devuelva numeros distintos en cada ronda 
                crupier.mano[0] = obtenerCartas(seg);
                crupier.mano[1] = obtenerCartas(seg);
                crupier.numCartas = 2;                                // El crupier tiene dos cartas
                seg->cartaCrupier = crupier.mano[0];                  // Guardamos la carta visible del crupier en memoria compartida
                crupier.sumaCartas = calcularPuntos(crupier.mano, 2); // Calculamos la suma de las cartas del crupier
                seg->sumCartaCrupier = crupier.sumaCartas;
                sem_post(semID); // Desbloqueamos el

                avisodeNuevaRonda(seg->cartaCrupier);

                sem_wait(semID);
                dibujarInterfaz(seg, "Crupier", -1, crupier.sumaCartas, "Activo", &crupier);
                sem_post(semID); // Desbloqueamos el

                /*El crupier empieza a enviar sus las cartas a los jugadores
                uno a uno, a traveés de la cola de mensajes*/
                for (int j = 0; j < MAX_JUGADORES; j++)
                {

                    sem_wait(semID);
                    if (seg->jugadoresActivos[j].estado != LIBRE && seg->jugadoresActivos[j].pidJugador > 0)
                    {
                        qbuffer.mtype = (long)seg->jugadoresActivos[j].pidJugador;
                        qbuffer.carta[0] = obtenerCartas(seg);
                        qbuffer.carta[1] = obtenerCartas(seg);
                    

                        if (msgsnd(msg_id, &qbuffer, sizeof(qbuffer.carta), 0) == -1)
                        {
                            perror("Error al enviar testigo");
                        }

                        interaccionCrupierJugador.mtype = (long)seg->jugadoresActivos[j].pidJugador;
                        if(crupier.sumaCartas == 21){
                            if(seg->jugadoresActivos[j].sumaCartas == 21)
                                interaccionCrupierJugador.mensaje= 1; //empate
                            else
                                interaccionCrupierJugador.mensaje = 2; //Ronda perdida
                        }else
                            {
                            interaccionCrupierJugador.mensaje = 3; //pasas
                            }
                        if (msgsnd(msg_id, &interaccionCrupierJugador, sizeof(interaccionCrupierJugador.mensaje), 0) ==-1){
                            perror("Error al enviar testigo");
                        }else
                            printf("lafjlaldkf");
                    }
                    sem_post(semID);


                }

                /*Una vez a repartido las cartas el crupier tiene que ir uno a uno 
                  para ver los puntos de cada uno. Recibira una señal del jugador
                  si quiere pedir carta, si ha perdido la ronda porque superó 21 
                  el jugador o se quiere plantar el jugador. */
                

                shmdt(seg);
                sem_close(semID);
            }

        return 0;
    }
}