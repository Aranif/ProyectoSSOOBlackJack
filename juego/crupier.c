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

    //======Semaforo=========
    semID = sem_open("mutex", 0);
    if (semID == SEM_FAILED)
    {
        perror("Error al abrir el semaforo en crupier");
        errores = 1;
    }
    //======Memoria compartida=========
    clave = ftok(".", 'S');
    if ((shmid = shmget(clave, sizeof(CartasMemoria), 0)) == -1)
    {
        perror("Error al acceder a la memoria compartida");
        errores = 1;
    }

    seg = (CartasMemoria *)shmat(shmid, NULL, 0);
    if (seg == (CartasMemoria *)-1)
    {
        perror("Error al mapear la memoria compartida");
        errores = 1;
    }

    //======Cola de mensajes=========
    // crea el testigo para repartir cartas
    int msg_id = msgget(ftok(".", 'M'), IPC_CREAT | 0660);
    if (msg_id == -1)
    {
        perror("Error al acceder a la cola de mensajes");
        errores = 1;
    }

    if (errores == 0)
    {
        int iniciar = NOINICIAR;
        char respuestaAlscan;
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
                //esto es de fp1 e es el retorno de carro que tanto decia fj
                printf("Aún no hay jugadores en partida...");
                printf("\r\033[k");
                sleep(1); // para que le de tiempo a los jugadores a usar la region critica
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
            crupier.mazo[0] = obtenerCartas(seg);
            crupier.mazo[1] = obtenerCartas(seg);
            crupier.numCartas = 2;                                  // El crupier tiene dos cartas
            seg->cartaCrupier = crupier.mazo[0];                    // Guardamos la carta visible del crupier en memoria compartida
            crupier.sumaCartas = calcularPuntos(crupier.mazo, 2); // Calculamos la suma de las cartas del crupier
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
                    sem_post(semID);

                    if (msgsnd(msg_id, &qbuffer, sizeof(qbuffer.carta), 0) == -1)
                    {
                        perror("Error al enviar testigo");
                    }
                }
                else
                {
                    sem_post(semID);
                }
            }

            shmdt(seg);
            sem_close(semID);
        }

        return 0;
    
    }
}