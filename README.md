# Práctica 1: Juego del tenis

Proyecto de la asignatura **Sistemas Informáticos Industriales** (curso 2026-2027).

## Descripción

Juego de tenis para dos jugadores con en el mismo teclado, escrito en C++ con OpenGL y GLUT. En esta práctica se ha configurado el entorno de desarrollo en Linux (Git, CMake y Make) y se ha dado movimiento a las raquetas y a la esfera.

## Controles

- Raqueta izquierda: `w` (arriba) y `s` (abajo)
- Raqueta derecha: `o` (arriba) y `l` (abajo)

## Compilación y ejecución

    cd workspace
    mkdir build
    cd build
    cmake ..
    make
    ./tenis
    
## Práctica 2: comunicación con FIFO
- Nuevo programa `logger` que crea una tubería con nombre (`/tmp/FIFO_LOGGER`)
  y muestra por pantalla los mensajes que le envía el tenis.
- El tenis envía al logger, cada vez que se marca un punto, el jugador
  que lo ha marcado y el total de puntos que lleva.
- El juego termina cuando uno de los jugadores llega a 3 puntos, y el logger
  termina a la vez al detectar que se ha cerrado la tubería.

### Ejecución
1. En una terminal: `./logger` (siempre primero, porque crea la tubería).
2. En otra terminal: `./tenis`.

## Práctica 3: comunicación con fichero proyectado en memoria
- Nuevo programa `bot` que controla automáticamente la raqueta del jugador 1.
- El tenis crea el fichero `/tmp/datosBot` y lo proyecta en memoria con `mmap`;
  el bot proyecta el mismo fichero, de modo que ambos comparten una estructura
  `DatosMemCompartida` con la esfera, la raqueta 1 y la acción a realizar.
- En cada ciclo, el tenis actualiza la esfera y la raqueta; el bot compara
  sus alturas y decide la acción (1 subir, -1 bajar, 0 nada), que el tenis aplica.
- El jugador 2 se sigue controlando con `o` y `l`.

### Ejecución
1. `./logger` (primero, crea la FIFO).
2. `./tenis` (crea el fichero compartido).
3. `./bot` (en una tercera terminal). Se cierra con Ctrl+C al terminar el juego.

## Práctica 4: cliente/servidor con FIFOs e hilos
- El tenis se divide en dos programas: `servidor`, que calcula el juego y se
  comunica con el logger, y `cliente`, desde el que se juega y que se comunica con el bot.
- El servidor envía al cliente, en cada ciclo, las coordenadas de la pelota,
  las raquetas y los puntos por la FIFO `/tmp/FIFO_COORDENADAS`.
- El cliente envía al servidor las teclas pulsadas por la FIFO `/tmp/FIFO_TECLAS`.
- El servidor recibe las teclas en un hilo aparte (`pthread`), para que la
  espera del `read` no bloquee el juego.
- Al llegar a 3 puntos terminan los cuatro programas.

### Ejecución (en este orden, cada uno en una terminal)
1. `./logger`
2. `./servidor`
3. `./cliente` (se juega desde esta ventana: `o` y `l`)
4. `./bot` (controla la raqueta izquierda)

## Práctica 5: comunicación por sockets
- Las tuberías entre cliente y servidor se sustituyen por un socket TCP
  (clase `Socket`), por el que viajan las coordenadas y las teclas.
- El cliente pide un nombre por teclado, se conecta al servidor
  (127.0.0.1, puerto 12000) y le envía su nombre.
- Versión concurrente: el servidor acepta varios clientes en un hilo propio
  (`GestionaConexiones`) y crea un hilo por cliente para recibir sus teclas.
  El cliente 1 maneja la raqueta izquierda y el cliente 2 la derecha.
- El juego está en pausa hasta que se conecta el primer cliente.
- El logger y el bot siguen funcionando como en las prácticas anteriores
  (el bot, con un solo cliente en la misma máquina).

### Ejecución
1. `./logger`
2. `./servidor`
3. `./cliente` (se pide el nombre); para jugar dos, otro `./cliente`
4. `./bot` (opcional, con un solo cliente)


## Autora

Paula Verdejo Rodríguez
