
#include "../control/control.h"

int main(void)
{

    // Memoria compartida variables en .h
    clave = ftok(".", 'S');
    // Memoria C
    if ((shmid = shmget(clave, sizeof(CartasMemoria), IPC_CREAT | IPC_EXCL | 0660)) == -1)
    {
        printf("La mesa ya está creada. \n");
    }
    else
    {
        printf("Se ha creado la mesa.\n");
    }
    /*
    AS = 1 o11, 2,3,4,5,6,7,8,9,10, (10pt)J=11, (10pts)Q=12, (10pts)K=13
    Se almacena en un buffer de 4x13, donde 4 son los palos y 13 las cartas.

    INICIALIZAMOS LOS VALORES DE MEMORIA COMPARTIDA
    */
    if ((seg = shmat(shmid, NULL, 0)) != (CartasMemoria *)-1)
    { // Inicializa la baraja, las apuestas y el numero de jugadores
        printf("Mapeada.\n");
        // Inicializamos valores de memoria compartida
        for (int i = 0; i < 4; i++)
        {
            seg->apuestas[i] = 0;
            for (int j = 0; j < 13; j++)
            {
                seg->buffer[i][j] = j + 1;
            }
        }

        for (int i = 0; i < MAX_JUGADORES; i++)
        {
            seg->jugadoresActivos[i].pidJugador = 0;
            seg->jugadoresActivos[i].numeroJugador = i;
            seg->jugadoresActivos[i].estado = LIBRE;
            seg->jugadoresActivos[i].numCartas = 0;
            seg->jugadoresActivos[i].sumaCartas = 0;
            seg->jugadoresActivos[i].apuesta = 0;
        }
        seg->jugadores = 0;
        seg->rondaActual = 0;
        seg->pidCrupier = 0;
        seg->cartaCrupier = 0;
        seg->sumCartaCrupier = 0;
        shmdt(seg); // cerramos memoria
    }
    else
    {
        printf("Error al mapear la partida.\n");
    }

    //==========SEMAFOROS==========
    semID = sem_open("mutex", O_CREAT, 0660, 1);
    if (semID != SEM_FAILED)
    {
        printf("Semaforo creado correctamente.\n");
        sem_close(semID); // Cierra el semáforo después de crearlo
    }
    else
        printf("Error al crear el semaforo.\n");

    // Proceso de crupier
    int estado;
    pid_t pid = fork();

    switch (pid)
    {
    case -1:
        perror("fork error.\n");
        break;
    case 0:
        execlp("./crupier", "", NULL);
        perror("exec");
        while (1)
            ; // espera señales
        break;
    default:
        wait(&estado); // espera a que acabe el hijo cuando acabe el hijo acaba la partida
    }
    return 0;
}
