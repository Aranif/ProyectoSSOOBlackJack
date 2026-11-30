#include "../control/control.h"

int main(void)
{

    Jugador jugadorx;
    struct mymsgbuf qbuffer; 
        
    const char *estado = "Libre";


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
        //Aqui empieza la partida para el jugador 
        printf("Introduce la apuesta de tu jugador: \n");
        scanf("%f", &jugadorx.apuesta);

        sem_wait(semID); // Bloqueamos el semaforo
        
        jugadorx.numeroJugador = verNumeroJugador(seg);
        jugadorx.estado = ACTIVO;
        seg->jugadoresActivos[jugadorx.numeroJugador] = jugadorx; 
        

        sem_post(semID); // Desbloqueamos el semaforo

        // Esperamos a que el crupier inicie ronda y nos reparta las cartas
        printf("\r\033[KEsperando a que el crupier inicie ronda y reparta cartas .");
        if (msgrcv(msg_id,&qbuffer,sizeof(int)*2, (long)jugadorx.pidJugador,0)==-1)
            printf("Error al recibir testigo\n");

        else{
            jugadorx.sumaCartas = qbuffer.carta[0] + qbuffer.carta[1]; //suma de las dos primeras cartas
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
            dibujarInterfaz(seg, "Jugador", jugadorx.numeroJugador, jugadorx.sumaCartas, estado, &jugadorx);
        }
        

        shmdt(seg);
        sem_close(semID);
    }

    sem_close(semID); // Cerramos el semaforo

    // Interfaz jugador

    return 0;
}