# Verificación de la beta 02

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
