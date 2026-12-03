# Proyecto SSOO - Blackjack Multiproceso en C

Simulación de una mesa de Blackjack en C utilizando mecanismos de comunicación y sincronización entre procesos (IPC System V: memoria compartida, colas de mensajes y semáforos POSIX).

---

## Bugs conocidos / Pendientes de revisión

1. **Desincronización al iniciar nueva ronda (`'S'` en el crupier):**
   - Al pulsar `'S'` en el crupier para comenzar una nueva ronda antes de que todos los jugadores hayan confirmado si continúan o se retiran, la partida arranca de forma prematura o registra un jugador con un PID distinto/inconsistente.
   - Al iniciar una nueva ronda con los mismos jugadores activos, el crupier pierde la referencia o se desincroniza con ellos si no se conservan y validan correctamente sus PIDs en memoria compartida.

2. **Mensaje de derrota en el jugador:**
   - Existe una condición (`if`) en el flujo del jugador que impide imprimir por pantalla el aviso cuando pierde la ronda (revisión rápida en el bloque de recepción de resultados).

---

## Mejoras propuestas (Roadmap)

- [ ] **Registro de resultados en memoria y volcado a disco:**
  Al finalizar cada ronda (una vez que todos los jugadores conocen su resultado), habilitar una estructura/búfer en memoria compartida donde cada jugador vuelque el resumen de su jugada, encargándose posteriormente el crupier de persistirlo en un fichero en disco.

- [ ] **Finalización limpia de partida mediante señales:**
  Implementar el envío de una señal desde el crupier hacia los jugadores activos cuando se decida cerrar la mesa, forzar su cierre controlado (`SIGKILL` / limpieza de recursos) y evitar procesos huérfanos.

- [ ] **Persistencia de PIDs y sincronización entre rondas:**
  Asegurar que, al encadenar rondas con los mismos jugadores, se mantengan sus PIDs originales en la tabla `jugadoresActivos` y el crupier espere a la confirmación de todos antes de repartir de nuevo.
---

## Te recomiendo las siguientes ejecuciones 
en mesa completar una ronda con un jugador. Cuando el crupier te pregunte si iniciar nueva ronda y el jugador tenga ¿continuar ? inicia ronda y luego en jugador dale a 'S' se queda el jugador esperando al crupier cuando el crupier ya empieza nueva ronda.
---
