#include "../control/control.h"
void partida_terminada(int sig)
{
	(void)sig;
	printf("\nEl crupier ha terminado la partida. Saliendo del juego...\n");
	exit(EXIT_SUCCESS);
}

int main(void)
{

	Jugador jugadorx = {0};

	struct mymsgbuf qbuffer;
	struct msgbuf interaccionCrupierJugador;
	// variables señales

	// Parametros semaforos
	semID = sem_open("mutex", 0);

	char nombreSemaforo[32];

	sem_t *semJugador = NULL;

	// parametros de memoria
	clave = ftok(".", 'S');

	// parametros cola de mensaje
	int msg_id_crupier = msgget(ftok(".", 'M'), IPC_CREAT | 0660);

	// Captu
	struct sigaction act;
	act.sa_handler = partida_terminada; /*función a ejecutar*/
	act.sa_flags = 0;					/* ninguna acción especifica */
	sigemptyset(&act.sa_mask);

	sigaction(TERMINAR_JUGADOR, &act, NULL);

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
	else if (msg_id_crupier == -1)
	{
		perror("Error al acceder a la cola de mensajes");
	}
	else
	{
		char continuar = 'S';
		printf("Bienvenido al juego de Blackjack\n");
		while (continuar == 'S' || continuar == 's')
		{
			// almaceno en la memoria compartida el id que corresponde a mi jugador
			// Para que el crupier pueda madar la señal
			jugadorx.pidJugador = getpid();
			jugadorx.estado = LIBRE;
			// Aqui empieza la partida para el jugador

			sem_wait(semID); // Bloqueamos el semaforo

			jugadorx.numeroJugador = verNumeroJugador(seg, jugadorx.pidJugador);
			if (jugadorx.numeroJugador == MESALLENA)
			{
				sem_post(semID);
				fprintf(stderr, "La mesa está llena.\n");
				shmdt(seg);
				sem_close(semID);
				return EXIT_FAILURE; // esto no es programacion estructurada
			}

			jugadorx.estado = ACTIVO;
			seg->jugadoresActivos[jugadorx.numeroJugador] = jugadorx;

			sem_post(semID); // Desbloqueamos el semaforo

			printf("Introduce tu apuesta: ");
			scanf(" %f", &jugadorx.apuesta);

			sem_wait(semID);
			seg->jugadoresActivos[jugadorx.numeroJugador] = jugadorx;

			sem_post(semID); // Desbloqueamos el semaforo

			// Esperamos a que el crupier inicie ronda y nos reparta las cartas

			printf("Esperando a que el crupier inicie ronda y reparta cartas .\n");

			if (msgrcv(msg_id_crupier, &qbuffer, sizeof(int) * 2, (long)jugadorx.pidJugador, 0) == -1)
				printf("Error al recibir testigo\n");

			else
			{
				 
				jugadorx.mano[0] = qbuffer.carta[0];					   // Recibe las cartas del crupier
				jugadorx.mano[1] = qbuffer.carta[1];
				jugadorx.numCartas = 2;
				jugadorx.sumaCartas = calcularPuntos(jugadorx.mano, jugadorx.numCartas);

				sem_wait(semID);
				dibujarInterfaz(seg, "Jugador", &jugadorx);
				sem_post(semID);
				if (jugadorx.sumaCartas == 21)
				{
					printf("Has sacado blackjack\n");
				}

				// Esperamos a que el crupier mande señal para saber si tiene blackjack al inicio
				if (msgrcv(msg_id_crupier, &interaccionCrupierJugador, sizeof(interaccionCrupierJugador.mensaje), (long)jugadorx.pidJugador, 0) == -1)
					printf("Error al recibir mensaje de interaccion con el crupier.\n");
				else
				{
					sprintf(nombreSemaforo, "/semJugador%ld", (long)jugadorx.pidJugador);
					semJugador = sem_open(nombreSemaforo, 0);
					if ((interaccionCrupierJugador.mensaje == 2) || (interaccionCrupierJugador.mensaje == 3))
					{
						jugadorx.estado = PLANTADO;
						sem_wait(semID);
						// Ha perdido o empatado, se planta y espera a que el crupier le diga el resultado final
						seg->jugadoresActivos[jugadorx.numeroJugador] = jugadorx;
						dibujarInterfaz(seg, "Jugador", &jugadorx);

						sem_post(semID);
					}

					else
					{
						
						//Esperamos nuestro turno para elegir
						printf("Espera tu turno...\n");
						if (msgrcv(msg_id_crupier, &interaccionCrupierJugador, sizeof(interaccionCrupierJugador.mensaje), (long)jugadorx.pidJugador, 0) != -1)
						{
							char accion;
							while (jugadorx.estado != PLANTADO)
							{

								if (jugadorx.sumaCartas < 21)
								{ // Si el jugador tiene menos de 21 decide si coger otra carta o plantarse
									printf("\nEl crupier te está esperando...");
									printf("\nSelecciona accion: \n"
										   "  'c' pedir carta.\n"
										   "  otra opcion, te plantas.\n"
										   "  acción: ");
									scanf(" %c", &accion);
									switch (accion)
									{
									case 'c':
										int flag = 0;
										for (int i = 2; i < 12; i++)
										{
											if (jugadorx.mano[i] == 0 && flag == 0)
											{
												sem_wait(semID);
												jugadorx.mano[i] = obtenerCartas(seg);
												jugadorx.sumaCartas += jugadorx.mano[i];
												jugadorx.numCartas++;
												seg->jugadoresActivos[jugadorx.numeroJugador] = jugadorx;
												dibujarInterfaz(seg, "Jugador", &jugadorx);
												sem_post(semID);
												flag++;
											}
										}
										break;

									default:
										jugadorx.estado = PLANTADO;

										sem_wait(semID);
										seg->jugadoresActivos[jugadorx.numeroJugador] = jugadorx;
										dibujarInterfaz(seg, "Jugador", &jugadorx);
										sem_post(semID);

										printf("Te has plantado\n");
										break;
									}
								}
								else
								{ // Si tiene blackjack o mas de 21 se planta directamente
									printf("Te has pasado de 21 o tienes blackjack, te plantas automaticamente\n");
									jugadorx.estado = PLANTADO;
									sem_wait(semID);
									seg->jugadoresActivos[jugadorx.numeroJugador] = jugadorx;
									dibujarInterfaz(seg, "Jugador", &jugadorx);
									sem_post(semID);
								}
							}
						}else
							perror("Error al recibir testigo para elegir accion.\n");
					}

					// Si ha salido del while esque se ha plantado,
					// sue el semaforo para que crupier sepa que se ha plantado
					if (semJugador == SEM_FAILED)
					{
						perror("Error al abrir el semaforo del jugador");
					}
					else
					{
						sem_post(semJugador); // para que el crupier sepa que me he plantado
					}

					/*Esperamos a que el crupier nos envíe el resultado
					   de la ronda actual para acabarla */
					printf("Esperando a que el crupier nos envíe el resultado de la ronda actual para acabarla\n");
					if (msgrcv(msg_id_crupier, &interaccionCrupierJugador, sizeof(interaccionCrupierJugador.mensaje), (long)jugadorx.pidJugador, 0) == -1)
						printf("Error al recibir mensaje de resultado del crupier.\n");
					else
					{
						sem_wait(semID);
						printf("El crupier ha sacadado %d puntos y tu has sacado %d puntos\n", seg->sumCartaCrupier, jugadorx.sumaCartas);
						sem_post(semID);
						switch (interaccionCrupierJugador.mensaje)
						{
						case 3:
							printf("Has perdido %f euros.\n", jugadorx.apuesta);
							break;
						case 1:
							printf("Has ganado %f euros.\n", jugadorx.apuesta);
							break;
						case 2:
							printf("Has empatado. Te quedas igual.\n");
							break;
						}

						if ((interaccionCrupierJugador.mensaje == 2) || (interaccionCrupierJugador.mensaje == 0))
						{
							jugadorx.estado = PLANTADO;
							sem_wait(semID);
							seg->jugadoresActivos[jugadorx.numeroJugador] = jugadorx;
							dibujarInterfaz(seg, "Jugador", &jugadorx);
							sem_post(semID);
						}
					}
				}
			}

			printf(" Pulse 'S' si quiere continuar o otra cosa si quiere salirse\n");
			scanf(" %c", &continuar);
			if (continuar != 'S' && continuar != 's')
			{
				// con memset creo ue se puede hacer
				for (int j = 0; j < 12; j++)
				{
					jugadorx.mano[j] = 0;
				}
				jugadorx.estado = LIBRE;
				jugadorx.sumaCartas = 0;
				jugadorx.numCartas = 0;
				jugadorx.apuesta = 0;
				jugadorx.pidJugador = 0; // deja el asiento a otro jugador
				sem_wait(semID);
				seg->jugadoresActivos[jugadorx.numeroJugador] = jugadorx;
				seg->jugadores--;
				sem_post(semID);
			}

			if (semJugador == SEM_FAILED)
			{
				perror("Error al abrir el semaforo del jugador");
			}
			else
			{
				sem_post(semJugador);
				sem_close(semJugador);
				if (sem_unlink(nombreSemaforo) != 0)
					printf("Error al eliminar el semaforo.\n");
			}
		}
		shmdt(seg);
		sem_close(semID); // Cerramos el semaforo
	}

	// Interfaz jugador

	return 0;
}
