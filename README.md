# Rivals Infinity

**Joaquin Maker** · Windows · Beta 04 · [Descargas](https://github.com/joaquinpani/Rivals-Infinity/releases) · [Instalación](LEEME.md) · [Créditos](CREDITOS.md) · [Pruebas y límites](PRUEBAS.md)

Infinity transforma la presentación de los combates locales de Rivals of Aether. Desde la selección del primer luchador hasta la cuenta atrás, la música, los retratos y las transiciones comparten una identidad visual. Esta primera beta se centra en imagen y sonido.

![Transición de Infinity a la presentación de los luchadores](media/entrada.gif)

## Elige cómo instalar

Necesitas el Rivals of Aether original en Steam para Windows, PowerShell 7, Python 3.10 o posterior y al menos un luchador de Workshop descargado. Deja Steam abierto y el juego cerrado en modo ventana. Extrae el ZIP y abre **Instalar.cmd**. [Guía paso a paso](LEEME.md).

| Descarga | Cuándo elegirla |
| --- | --- |
| [Ligera](https://github.com/joaquinpani/Rivals-Infinity/releases/download/v0.1.0-beta.4/Infinity-Ligero.zip) | Descarga los recursos al instalar. Si tienes Infinity Orbit, comprueba y reutiliza sus seis pistas. |
| [Completa](https://github.com/joaquinpani/Rivals-Infinity/releases/download/v0.1.0-beta.4/Infinity-Completo.zip) | Incluye los recursos del mod. No depende del compañero ni necesita descargar otro paquete de Infinity. |
| [Código fuente](https://github.com/joaquinpani/Rivals-Infinity/archive/refs/heads/main.zip) | Para estudiar el proyecto, compilarlo y contribuir. |

Se genera una copia independiente. Los instaladores comprueban la versión antes de aplicar los cambios. Versión de referencia de Rivals para Windows **2.1.9.1**. Compatibilidad en línea, Steam Deck y otras versiones del juego sin validar. [Notificar un problema](https://github.com/joaquinpani/Rivals-Infinity/issues).

## Del selector al combate

| Selector de personajes | Elección de CPU |
| --- | --- |
| ![Galería de personajes](media/selector.png) | ![Menú de CPU](media/cpu.png) |
| 50 casillas por página y navegación con teclado o mando. | Identificación por color y señales visuales de selección. |

- **Música**. Un tema para el menú y dos arreglos de Versus con cuerdas, metales y bajos. Las entradas y los bucles están enlazados.
- **Efectos**. Señales para seleccionar, cancelar, cambiar de página y abrir READY. La mezcla de Windows puede atenuar también efectos nativos si comparten sesión con la música.
- **Presentación**. Portal de READY, carga, retratos, tres finales de sonido alternados y remate de la cuenta atrás con el símbolo Infinity.
- **Workshop**. Los retratos y las siluetas de ejemplo se generan a partir de los archivos locales disponibles. Consulta [los mods y sus autores](CREDITOS.md).

![Partida local de cuatro jugadores](media/combate.gif)

[Ver captura de batalla](media/batalla.png) · [Ver transición del portal](media/portal.gif)

Las capturas y los GIF proceden de sesiones de desarrollo y pueden diferir en algunos detalles de la beta. Los personajes mostrados no están incluidos.

## Infinity Orbit

![Compañero orbital animado](media/orbit.gif)

[Descargar Orbit](https://github.com/joaquinpani/Rivals-Infinity/releases/download/v0.1.0-beta.4/Infinity-Orbit-Workshop.zip) · Un compañero visual opcional con seis animaciones propias. Se prepara por separado para Steam Workshop. No instala programas ni altera archivos del equipo. [Archivos del compañero](workshop/Infinity) · [Cómo funciona](STEAM.md).

## Hecho con IA

Soy **Joaquin Maker**. Hice este proyecto para aprender a utilizar la inteligencia artificial y descubrir qué es posible crear con ella. Comparto los resultados y el proceso como experimento de aprendizaje. Este proyecto no representa mi trabajo manual ni es una muestra de lo que hago a mano.

El [código propio](DESARROLLO.md) tiene licencia [GNU GPLv3](LICENSE). Proyecto independiente, sin afiliación oficial con los creadores de Rivals of Aether.

## Próximamente

**Modo historia · Enero de 2027**, aproximadamente. La fecha puede cambiar según avance el desarrollo.
