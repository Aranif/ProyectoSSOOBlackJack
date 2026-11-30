#include "../control/control.h"

int main(void)
{

    Jugador jugadorx = {0};
    struct mymsgbuf qbuffer;
    struct msgbuf interaccionCrupierJugador;

    const char *estado = "Libre";

    // variables señales

    // Parametros semaforos
    semID = sem_open("mutex", 0);

    // parametros de memoria
    clave = ftok(".", 'S');

    // parametros cola de mensaje
    int msg_id = msgget(ftok(".", 'M'), IPC_CREAT | 0660);

    if ((shmid = shmget(clave, sizeof(PartidaMemoria), 0)) == -1)
    {
        printf("Error al acceder a la memoria compartida.\n");
    }
    else if ((seg = shmat(shmid, NULL, 0)) == (PartidaMemoria *)-1)
    {
        printf("Error al mapear la memoria compartida.\n");
    }
    else if (semID == SEM_FAILED)
    {
        printf("Error al abrir el semaforo.\n");
    }
    else if (msg_id == -1)
    {
        perror("Error al acceder a la cola de mensajes");
    }
    else
    {
        // almaceno en la memoria compartida el id que corresponde a mi jugador
        // Para que el crupier pueda madar la señal
        jugadorx.pidJugador = getpid();
        jugadorx.estado = LIBRE;
        // Aqui empieza la partida para el jugador
        printf("Introduce la apuesta de tu jugador: \n");
        scanf("%f", &jugadorx.apuesta);

        sem_wait(semID); // Bloqueamos el semaforo

        jugadorx.numeroJugador = verNumeroJugador(seg);
        if (jugadorx.numeroJugador == MESALLENA)
        {
            sem_post(semID);
            fprintf(stderr, "La mesa está llena.\n");
            shmdt(seg);
            sem_close(semID);
            return EXIT_FAILURE;
        }
        jugadorx.estado = ACTIVO;
        seg->jugadoresActivos[jugadorx.numeroJugador] = jugadorx;

        sem_post(semID); // Desbloqueamos el semaforo

        // Esperamos a que el crupier inicie ronda y nos reparta las cartas
        printf("\r\033[KEsperando a que el crupier inicie ronda y reparta cartas .");
        if (msgrcv(msg_id, &qbuffer, sizeof(int) * 2, (long)jugadorx.pidJugador, 0) == -1)
            printf("Error al recibir testigo\n");

        else
        {
            jugadorx.sumaCartas = qbuffer.carta[0] + qbuffer.carta[1]; // suma de las dos primeras cartas
            jugadorx.mano[0] = qbuffer.carta[0];
            jugadorx.mano[1] = qbuffer.carta[1];
            jugadorx.numCartas = 2;
            switch (jugadorx.estado)
            {
            case 1:
                estado = "Jugando ronda";
                break;
            case 2:
                estado = "Plantado";
                break;
            default:
                estado = "Te has pasado de 21";
                break;
            }

            sem_wait(semID);
            dibujarInterfaz(seg, "Jugador", jugadorx.numeroJugador, jugadorx.sumaCartas, estado, &jugadorx);
            sem_post(semID);

            // Esperamos a que el crupier mande señal
            if (msgrcv(msg_id, &interaccionCrupierJugador, sizeof(interaccionCrupierJugador.mensaje), (long)jugadorx.pidJugador, 0) == -1)
                printf("Error al recibir mensaje de interaccion con el crupier.\n");
            else
            {
                if ((interaccionCrupierJugador.mensaje == 1) || (interaccionCrupierJugador.mensaje == 2))
                {
                    jugadorx.estado = PLANTADO;
                    sem_wait(semID);
                    seg->jugadoresActivos[jugadorx.numeroJugador] = jugadorx;
                    sem_post(semID);
                }

                else
                {
                    char accion;
                    
                    while ((jugadorx.sumaCartas < 22) && (jugadorx.estado != PLANTADO))
                    {
                        printf("Selecciona acciçon: \n"
                               "  'c' pedir carta.\n"
                               "  otra opcion, te plantas.\n");
                        scanf(" %c", &accion);
                        switch (accion)
                        {
                        case 'c':
                            for (int i = 2; i < 12; i++)
                            {
                                int flag = 0;
                                if (jugadorx.mano[i] == 0 && flag == 0)
                                {
                                    sem_wait(semID);
                                    jugadorx.mano[i] = obtenerCartas(seg);
                                    jugadorx.sumaCartas += jugadorx.mano[i];
                                    seg->jugadoresActivos[jugadorx.numeroJugador] = jugadorx;
                                    flag++;
                                    sem_post(semID);
                                }
                            }
                            break;

                        default:
                            jugadorx.estado = PLANTADO;
                            break;
                        }
                    }
                }
            }
        }

        shmdt(seg);
        sem_close(semID);
    }

    sem_close(semID); // Cerramos el semaforo

    // Interfaz jugador

    return 0;
}