#include "../control/control.h"

#define INICIAR 1
#define NOINICIAR 0

#define GANADO 1
#define EMPATADO 2
#define PERDIDO 3

#define TAM_LINEA 50

void *resultado(void *resultadoCartas)
{ // Si resultado es '3' ha perdido, '1' ha ganado, '2' ha empatado
	int resultado;
	datosResultado *testigo = (datosResultado *)resultadoCartas;
	struct msgbuf interaccionCrupierJugador;

	if (testigo->sumaJugador == testigo->sumaCrupier)
	{
		resultado = EMPATADO;
	}
	else if (testigo->sumaJugador > 21)
	{
		resultado = PERDIDO;
	}
	else if (testigo->sumaCrupier > 21)
	{
		resultado = 1;
	}
	else if (testigo->sumaJugador > testigo->sumaCrupier)
	{
		resultado = 1;
	}
	else
	{
		resultado = 3;
	}

	interaccionCrupierJugador.mtype = testigo->pidJugador;
	interaccionCrupierJugador.mensaje = resultado;

	if (msgsnd(testigo->msg_id_crupier, &interaccionCrupierJugador, sizeof(interaccionCrupierJugador.mensaje), 0) == -1)
		perror("Error al enviar el resultado");

	// Escribimos en el fichero de registroPartida.txt el resultado de la ronda para cada jugador
	int file = testigo->descriptorFicheroAbierto;
	char *direccionFichero = testigo->direccionFichero;
	if (file != -1 && direccionFichero != NULL)
	{

		sem_wait(semID);
		int escritos = sprintf(direccionFichero, "%-16d %-18d %-13s\n", testigo->numDeJugador, testigo->sumaJugador, (resultado == 1) ? "Ganado" : (resultado == 2) ? "Empatado"
																																									: "Perdido");
		direccionFichero[escritos] = ' '; // Esto es para quitar el '\0' esque luego se ve raro
		sem_post(semID);
	}
	else
	{
		perror("Error al abrir el archivo de registro de partida en uno de los hilos de un jugador.\n");
	}

	return 0;
}

int main(void)
{
	// Variables a usar
	Jugador crupier;
	int jugadoresEnPartida = 0;
	int errores = 0;

	struct mymsgbuf qbuffer;
	struct msgbuf interaccionCrupierJugador;

	char nombreSemaforo[32];

	//======Semaforo=========
	semID = sem_open("mutex", 0);

	if (semID == SEM_FAILED)
	{
		perror("Error al abrir el semaforo en crupier");
		errores = 1;
	}

	sem_t *semJugador = NULL;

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
	// Abre cola de mensajes para comunicarse con los jugadores
	int msg_id_crupier = msgget(ftok(".", 'M'), IPC_CREAT | 0660);
	if (msg_id_crupier == -1)
	{
		perror("Error al acceder a la cola de mensajes");
		errores = 1;
	}

	if (errores == 0)
	{
		int iniciar;
		char respuestaAlscan;
		int mensajeMostrar = 0;
		int terminarpartida = 0;

		// Hay que esperar que haya jugadores conectados
		printf("Se ha iniciado una mesa.\n");
		crupier.pidJugador = getpid();

		sem_wait(semID);
		seg->pidCrupier = crupier.pidJugador;
		seg->rondaActual = 0;
		sem_post(semID);

		iniciar = NOINICIAR;
		while (terminarpartida != TERMINAR)
		{
			// ESPERAMOS A QUE HAYA UN JUGADOR ALMENOS
			iniciar = NOINICIAR;
			mensajeMostrar = 0;
			while (iniciar == NOINICIAR && terminarpartida != TERMINAR)
			{

				sem_wait(semID);
				for (int i = 0; i < 4; i++) // Cargamos la baraja de cartas en memoria al principio de cada ronda
				{
					for (int j = 0; j < 13; j++)
					{
						seg->buffer[i][j] = j + 1;
					}
				}
				jugadoresEnPartida = seg->jugadores;
				sem_post(semID);

				if (jugadoresEnPartida == 0 && mensajeMostrar == 0)
				{
					printf("Aún no hay jugadores en partida...\n");
					mensajeMostrar = 1; // Ya se ha mostrado el mensaje una vez
										// se puede hacer con \r\033[K pero es un poco porro
				}
				else
				{
					printf("\r\033[K");
					printf("\n¿Hay %d jugador en la mesa desa iniciar ronda?\n", jugadoresEnPartida);
					printf("Pon 's' para empezar la ronda\nPon 'n' si quieres terminar la partida\nOtro caracter para ver si hay mas jugadores\n");
					scanf(" %c", &respuestaAlscan);
					if (respuestaAlscan == 's' || respuestaAlscan == 'S')
					{
						iniciar = INICIAR;
					}
					else if (respuestaAlscan == 'n' || respuestaAlscan == 'N')
					{
						terminarpartida = TERMINAR;
					}
					else
					{
						printf("Buscando más jugadores.\n");
						sleep(1);
					}
				}
			}

			if (iniciar == INICIAR && terminarpartida != TERMINAR)
			{
				/*Primero el crupier se reparte sus dos
				cartas y muestra una de ellas a los jugadores*/

				sem_wait(semID);
				if (seg->rondaActual == 0)
					printf("EL crupier ha empezado la partida y se reparte sus dos cartas.\n");

				crupier.estado = ACTIVO;
				crupier.numeroJugador = -1;

				seg->rondaActual++;

				// incluir srand para que me devuelva numeros distintos en cada ronda
				// crupier.mano[0] = obtenerCartas(seg);
				// crupier.mano[1] = obtenerCartas(seg);
				crupier.mano[0] = 1;
				crupier.mano[1] = 11;
				crupier.numCartas = 2;												  // El crupier tiene dos cartas
				seg->cartaCrupier = crupier.mano[0];								  // Guardamos la carta visible del crupier en memoria compartida
				crupier.sumaCartas = calcularPuntos(crupier.mano, crupier.numCartas); // Calculamos la suma de las cartas del crupier
				seg->sumCartaCrupier = crupier.sumaCartas;

				dibujarInterfaz(seg, "Crupier", &crupier);
				sem_post(semID); // Desbloqueamos el

				/*El crupier empieza a enviar sus las cartas a los jugadores
				uno a uno, a traveés de la cola de mensajes*/

				for (int j = 0; j < jugadoresEnPartida; j++)
				{
					sem_wait(semID);
					if (seg->jugadoresActivos[j].estado != LIBRE && seg->jugadoresActivos[j].pidJugador > 0)
					{
						qbuffer.mtype = (long)seg->jugadoresActivos[j].pidJugador;
						qbuffer.carta[0] = obtenerCartas(seg); // Cartas que va a enviar al jugador
						qbuffer.carta[1] = obtenerCartas(seg);
						sleep(1); // Esto es para que se vea mas realista y tarde en repartir
						if (msgsnd(msg_id_crupier, &qbuffer, sizeof(qbuffer.carta), 0) == -1)
						{
							perror("Error al enviar testigo");
						}

						interaccionCrupierJugador.mtype = (long)seg->jugadoresActivos[j].pidJugador;
						if (crupier.sumaCartas == 21)
						{
							if (seg->jugadoresActivos[j].sumaCartas == 21)
								interaccionCrupierJugador.mensaje = 2; // empate
							else
								interaccionCrupierJugador.mensaje = 3; // Ronda perdida
						}
						else
							interaccionCrupierJugador.mensaje = 4; // pasas
						sprintf(nombreSemaforo, "/semJugador%ld", (long)seg->jugadoresActivos[j].pidJugador);

						/*Creamos por cada jugador un semaforo aqui*/

						sem_unlink(nombreSemaforo); // Eliminamos el semaforo si existia de la ronda anterior

						semJugador = sem_open(nombreSemaforo, O_CREAT, 0660, 0);
						if (semJugador == SEM_FAILED)
						{
							perror("Error al abrir el semaforo del crupier");
						}
						else
						{
							sem_close(semJugador);
							semJugador = NULL;
						}

						if (msgsnd(msg_id_crupier, &interaccionCrupierJugador, sizeof(interaccionCrupierJugador.mensaje), 0) == -1)
							perror("Error al enviar testigo");
					}

					sem_post(semID);
				}

				/* El crupier espera a que cada jugador acabe su turno plantándose
				lo hace esperando el semáforo de cada jugador. Mientras tanto el jugador decide si seguir cogiendo cartas el jugador.	*/
				for (int i = 0; i < jugadoresEnPartida; i++)
				{
					sem_wait(semID);
					sprintf(nombreSemaforo, "/semJugador%ld", (long)seg->jugadoresActivos[i].pidJugador);
					pid_t pidJugadorTurno = seg->jugadoresActivos[i].pidJugador;
					int numJugadorTurno = seg->jugadoresActivos[i].numeroJugador;
					sem_post(semID);
					semJugador = sem_open(nombreSemaforo, 0);
					if (semJugador == SEM_FAILED)
					{
						perror("Error al abrir el semaforo del jugador");
					}
					else
					{

						printf("Esperando a que el jugador %d se plante\n", numJugadorTurno);

						interaccionCrupierJugador.mtype = (long)pidJugadorTurno;
						interaccionCrupierJugador.mensaje = TESTIGOINT;

						if (crupier.sumaCartas != 21)
						{
							if (msgsnd(msg_id_crupier, &interaccionCrupierJugador, sizeof(interaccionCrupierJugador.mensaje), 0) == -1)
							{
								perror("Error al enviar testigo, para que el jugador empiece a elegir.\n");
							}

							sem_wait(semJugador); // aqui vale 0 de inicio el jugador lo tiene que subir a 1

							printf("El jugador %d se ha plantado\n", numJugadorTurno);
							sem_close(semJugador);
							semJugador = NULL;
						}
					}
				}

				while (crupier.sumaCartas < 17)
				{ // El crupier termina de sacar su mano
					sem_wait(semID);
					crupier.mano[crupier.numCartas] = obtenerCartas(seg);
					crupier.numCartas++;
					crupier.sumaCartas = calcularPuntos(crupier.mano, crupier.numCartas); // Calculamos la suma de las cartas del crupier
					seg->sumCartaCrupier = crupier.sumaCartas;

					sem_post(semID); // Desbloqueamos el
				}

				sem_wait(semID);
				dibujarInterfaz(seg, "Crupier", &crupier);
				sem_post(semID); // Desbloqueamos el

				/*Antes de lanzas los hilos el crupier registra la información de la ronda.
				  Texto que se debe de ver en fichero:
				  _____________________________________________
				  Día: 05/12/2026 Hora: Ronda: #2
				  Jugadores:       Apuestas :         perdidas ganacias:
				  fulanito          22323                333
				  ElOtro
				 _______________________________________________
				 En: https://cppreference.com/c/chrono/time he encontrado lo de la hora
				  */
				char *direccionDelFicheroEnMemoria = NULL;
				time_t tiempoActual = time(NULL);
				struct tm *tiempoLocal = localtime(&tiempoActual);
				int bytesAescribirCabecera = 0;
				int tamFicheroTotal = 0;
				int tamPrevioQueHabia = 0;

				int file = open("control/logs/registroPartida.txt", O_RDWR | O_CREAT, 0660);

				struct stat st;

				if (file != -1)
				{
					// Compruebo si hay algo escrito de ronda anteriores
					if (fstat(file, &st) == -1)
					{
						perror("Error al obtener el tamaño del archivo");
					}
					else
					{
						tamPrevioQueHabia = (int)st.st_size;
					}

					char escrituraEnArchivo[512];
					// habia uno que era snprintf pero no me acuerdo bien de como se usaba.
					sem_wait(semID);
					sprintf(escrituraEnArchivo, "____________________________________________\n"
												"Día: %02d/%02d/%04d Hora: %s Ronda: #%d\n"
												"Jugadores:       Puntos :         perdidas ganacias: \n",
							tiempoLocal->tm_mday, tiempoLocal->tm_mon + 1, tiempoLocal->tm_year + 1900, asctime(gmtime(&tiempoActual)), seg->rondaActual);
					bytesAescribirCabecera = (int)strlen(escrituraEnArchivo);
					sem_post(semID);

					// Tenemos que tener en cuenta los numero de jugadores que tienen que escribir.
					tamFicheroTotal = tamPrevioQueHabia + bytesAescribirCabecera + (jugadoresEnPartida * TAM_LINEA); // 100 es un estimado de lo que ocupa cada jugador en el fichero
					ftruncate(file, tamFicheroTotal + 1);															 // el mas 1 es para añadir el final del fichero que es con el '/0'

					direccionDelFicheroEnMemoria = (char *)mmap(NULL, tamFicheroTotal + 1, PROT_READ | PROT_WRITE, MAP_SHARED, file, 0);

					if (direccionDelFicheroEnMemoria == MAP_FAILED)
					{
						perror("Error al mapear el archivo");
						direccionDelFicheroEnMemoria = NULL;
					}
					else
					{
						// esto es por lo visto porque no puede copiar en zonas vacias asi que lo relleno con espacios.
						memset(direccionDelFicheroEnMemoria + tamPrevioQueHabia, ' ', tamFicheroTotal - tamPrevioQueHabia);
						strcpy(direccionDelFicheroEnMemoria + tamPrevioQueHabia, escrituraEnArchivo);
						direccionDelFicheroEnMemoria[bytesAescribirCabecera + tamPrevioQueHabia] = ' '; // 3h para averiguar que debe acabar en nulo si no peta
					}
					// Esto me parece que hay que hacerlo cuando haya dejado de esperar a todos los procesos hilos.
				}

				/*Por cada jugador se le calcula su resultado, el jugador actualiza su apuesta en base
				a estos resultados. Por cada jugador vamos a tener un hilo con una cola de mensaje que
				  conecta con el jugador cuya pid es pidJugador.  */

				pthread_t hiloResultado[MAX_JUGADORES]; // direcciones de los hilos de resultado
				datosResultado resultadoCartas[MAX_JUGADORES];
				int numeroDeHilos = 0;

				for (int i = 0; i < jugadoresEnPartida; i++)
				{
					resultadoCartas[numeroDeHilos].sumaCrupier = crupier.sumaCartas;

					sem_wait(semID);
					resultadoCartas[numeroDeHilos].sumaJugador = seg->jugadoresActivos[i].sumaCartas;
					resultadoCartas[numeroDeHilos].pidJugador = (long)seg->jugadoresActivos[i].pidJugador;
					resultadoCartas[numeroDeHilos].numDeJugador = seg->jugadoresActivos[i].numeroJugador;
					sem_post(semID);
					resultadoCartas[numeroDeHilos].descriptorFicheroAbierto = file;
					// direccion desde que el jugador con inidice i puede escribi
					resultadoCartas[numeroDeHilos].direccionFichero = direccionDelFicheroEnMemoria + tamPrevioQueHabia + bytesAescribirCabecera + (numeroDeHilos * TAM_LINEA); // cada jugador escribe en su zona de memoria
					resultadoCartas[numeroDeHilos].msg_id_crupier = msg_id_crupier;

					// Dentro de la funcion es donde se envia por la cola de
					// hilo por jugador en partida
					if (pthread_create(&hiloResultado[numeroDeHilos], NULL, resultado, (void *)&resultadoCartas[numeroDeHilos]) != 0)
					{
						perror("Error al crear el hilo de resultado");
					}
					else
					{
						numeroDeHilos++;
					}
				}

				// Esto es para que no se adelante y espere a que lo hilos acaben
				for (int i = 0; i < numeroDeHilos; i++)
				{
					pthread_join(hiloResultado[i], NULL);
				}

				if (direccionDelFicheroEnMemoria != NULL)
				{
					munmap(direccionDelFicheroEnMemoria, tamFicheroTotal + 1);
					ftruncate(file, tamFicheroTotal); // he averiguado que si pongo esto no aparecen los NULL esos en el fichero
					direccionDelFicheroEnMemoria = NULL;
				}

				if (file != -1)
				{
					close(file);
					file = -1;
				}

				/* Aqui finaliza una ronda queda ver si siguen a la siguiente
				   ronda o se plantan. Hacemos un hilo que vaya recogiendo
				   la información de la ronda para guardarla en un fichero.
				   Por cada jugador crea un hilo. */

				// Esperamos a que cada jugador nos diga si quiere seguir jugando o no
				for (int i = 0; i < jugadoresEnPartida; i++)
				{
					sem_wait(semID);
					sprintf(nombreSemaforo, "/semJugador%ld", (long)seg->jugadoresActivos[i].pidJugador);
					sem_post(semID);
					semJugador = sem_open(nombreSemaforo, 0);
					if (semJugador == SEM_FAILED)
					{
						perror("Error al abrir el semaforo del jugador");
					}
					else
					{
						sem_wait(semID);
						printf("Esperando a que el jugador %d decida si seguir jugando\n", seg->jugadoresActivos[i].numeroJugador);
						sem_post(semID);

						sem_wait(semJugador);

						printf("El jugador %d se ha decidido\n", seg->jugadoresActivos[i].numeroJugador);
						sem_close(semJugador);
						sem_unlink(nombreSemaforo);
						semJugador = NULL;
					}
				}
			}
			else
			{
				/*En caso de que se termie la partida y haya jugadores conectados
				  se para los procesos de los jugadores. */
				for (int i = 0; i < MAX_JUGADORES; i++)
				{
					if (seg->jugadoresActivos[i].estado != LIBRE && seg->jugadoresActivos[i].pidJugador > 1)
					{
						{
							sem_wait(semID);
							pid_t pid = seg->jugadoresActivos[i].pidJugador;
							sem_post(semID);
							if (kill(pid, TERMINAR_JUGADOR) == -1)
							{
								perror("Error al enviar TERMINAR_JUGADOR");
							}
						}
					}
				}
				// Caso de cuando queramos terminar la partida
				execlp("./elimina", "", NULL);
			}
		}
	}

	shmdt(seg);
	sem_close(semID);

	return 0;
}
