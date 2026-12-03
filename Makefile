CC ?= gcc -g -O0
CFLAGS ?= -Wall -Wextra -std=gnu11
LDLIBS ?= -pthread

.PHONY: all clean

all: mesa crupier elimina jugador 

mesa: juego/partida.c control/control.h
	$(CC) $(CFLAGS) -o $@ juego/partida.c $(LDLIBS)

elimina: control/elimina.c control/control.h 
	$(CC) $(CFLAGS) -o $@ control/elimina.c $(LDLIBS)

crupier: juego/crupier.c control/control.h
	$(CC) $(CFLAGS) -o $@ juego/crupier.c $(LDLIBS)

jugador: juego/jugador.c control/control.h
	$(CC) $(CFLAGS) -o $@ juego/jugador.c $(LDLIBS)


clean:
	rm -f mesa crupier jugador	
	./elimina
	ipcrm -a && rm -f /dev/shm/sem.*

