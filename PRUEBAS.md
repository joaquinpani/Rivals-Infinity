# Verificación de la beta 04

En Windows con Rivals 2.1.9.1 y Steam activo se extrajeron los dos ZIP y se ejecutó Instalar.cmd con destinos de prueba distintos.

| Instalación | Recursos | Resultado |
|---|---|---|
| Completa | Paquete incorporado | Lanzador verificado y catálogo generado |
| Ligera sin Orbit | Descarga de Infinity-recursos.zip desde GitHub | Mismo resultado |
| Ligera con Orbit | ZIP de Orbit extraído en una carpeta local de prueba, seis pistas verificadas y descarga de Infinity-base.zip | Mismo resultado |

Las tres copias dieron 107 luchadores en tres páginas y 205 archivos idénticos al comparar SHA-256 sin cachés de Python. El número de luchadores depende de las suscripciones de cada usuario. Se compararon con la beta 02 la portada, el icono, el logo, la pantalla de carga, el módulo del juego, data.win, Nebula.bank y audiogroup2.dat. Todos coincidieron.

Orbit se distribuye por separado y contiene seis tiras de 960 × 32 con 24 cuadros cada una. El script utiliza nombres de sprites. La prueba de recursos locales no valida las animaciones dentro de una partida ni una suscripción de Steam. Se mantienen los límites indicados al final.

## Historial de la beta 02

Probada en un equipo Windows con la edición de Steam de Rivals of Aether 2.1.9.1 y una pantalla de 1920 × 1080.

| Comprobación | Resultado |
| --- | --- |
| [Siete archivos publicados](https://github.com/joaquinpani/Rivals-Infinity/releases/tag/v0.1.0-beta.2) | Sus hashes SHA-256 coinciden con las copias locales. |
| Edición ligera | Se descargó el ZIP público y se ejecutó su instalador con una carpeta de prueba. Descargó y validó los recursos desde GitHub. |
| Edición completa | Se extrajo el ZIP local verificado contra el publicado. Creó una copia independiente usando los recursos incluidos. |
| Catálogo | Ambas detectaron 107 luchadores, distribuidos en tres páginas. Antes del arranque los archivos coincidían salvo la caché temporal de Python. |
| Identidad visual | Se comprobó la portada en el juego desde la edición ligera. El icono incrustado del lanzador y los píxeles de la pantalla de carga coinciden con la versión local de referencia. |
| Recursos de Orbit | Se probó con una carpeta de Workshop simulada. Se reutilizaron seis pistas válidas y se rechazó una copia dañada. |
| Protección de la instalación | Se rechazaron una carpeta de destino existente, una ruta dentro de Steam y un paquete de recursos con hash incorrecto. |

## Pendiente de verificar

- Partida completa con los instaladores publicados, incluida la secuencia de READY, Reset y Exit.
- Activación y animaciones del compañero en Rivals, publicación en Steam Workshop y descarga real mediante suscripción.
- Otros equipos, versiones del juego, juego en línea y Steam Deck.

La generación de páginas al abrir Infinity necesita que Steam esté iniciado con una cuenta activa. Si Steam acaba de abrirse, espera a que termine de conectar antes de ejecutar el lanzador.
