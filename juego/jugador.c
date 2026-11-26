#include "../control/control.h"

int main(void){
    Jugador jugadorx;
    int errores = 0; 
    //Parametros semaforos
    semID = sem_open("mutex", 0);
    //parametros de memoria
    clave = ftok(".",'S');

    if((shmid = shmget(clave, sizeof(CartasMemoria), 0)) == -1){
        printf("Error al acceder a la memoria compartida.\n");
        errores = 1;
    }else if((seg = shmat(shmid, NULL, 0)) == (CartasMemoria *)-1){
            printf("Error al mapear la memoria compartida.\n");
            errores = 1;
    }else if(semID == SEM_FAILED){
        printf("Error al abrir el semaforo.\n");
        errores = 1;
    }else{
        //almaceno en la memoria compartida el id que corresponde a mi jugador
        //Para que el crupier pueda madar la señal
        jugadorx.idJugador = getpid();
        seg->jugadores[0] = jugadorx.idJugador;
        printf("Jugador conectado a la partida.\n");
        
        //El jugador elige su apuesta 

        /*
        ===Aquí espera a que el crupier le indique que empieza nueva ronda y pueda coger cartas o 
        plantarse.=== 
        */
       //TO DO
        //============================

    }

        

        
    
    sem_close(semID); //Cerramos el semaforo

    //Interfaz jugador
    

    return 0; 
}