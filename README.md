<p align="center">
  <img src="media/rivals-infinity.png" width="490" alt="Rivals of Aether Infinity">
</p>

**Rivals Infinity** es un mod de *Rivals of Aether* para partidas locales. Queremos mejorar los menús y facilitar la selección de personajes de Steam Workshop. También agregamos música, efectos de sonido y una animación de entrada al combate.

<p align="center">
  <a href="#instalar">Descargas</a> · <a href="#combate">Qué cambia</a> · <a href="#historia">Modo historia</a> · <a href="#uso-de-ia">Uso de IA</a> · <a href="#creditos">Créditos</a>
</p>

<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="media/novedades-oscuro.png">
    <source media="(prefers-color-scheme: light)" srcset="media/novedades-claro.png">
    <img src="media/novedades-claro.png" width="960" alt="3 temas musicales, 29 muestras de audio distintas, 50 casillas por página, hasta 4 jugadores locales, portal animado de READY y 3 finales sonoros para la entrada al combate.">
  </picture>
</p>

<a name="instalar"></a>
## Descargas

Ambas descargas incluyen las mismas mejoras. Necesitas *Rivals of Aether* en Steam para Windows.

| Descarga | Tamaño | Qué incluye |
| :--- | ---: | :--- |
| [**↓ Edición completa**](https://github.com/joaquinpani/Rivals-Infinity/releases/download/v0.1.0-beta.4/Infinity-Completo.zip) | 16,3 MB | El instalador y todos los recursos de Infinity en un solo ZIP. |
| [**↓ Edición ligera**](https://github.com/joaquinpani/Rivals-Infinity/releases/download/v0.1.0-beta.4/Infinity-Ligero.zip) | 381 KB | El instalador descarga los recursos que necesita al ejecutarse. |

<details>
<summary><strong>Ver requisitos y pasos de instalación</strong></summary>

Necesitas *Rivals of Aether* en Steam para Windows, 1,6 GB libres, [Python 3.10 o posterior](https://www.python.org/downloads/windows/) y [PowerShell 7](https://github.com/PowerShell/PowerShell/releases).

1. Descarga al menos un luchador de Workshop y espera a que Steam termine la descarga.
2. Configura el juego en modo ventana. Cierra Rivals y deja Steam abierto.
3. Extrae el ZIP y ejecuta **Instalar.cmd**. El instalador comprueba la versión del juego y crea una copia independiente.
4. Abre **build/Infinity.exe** desde la carpeta que te muestra el instalador.

Versión de referencia en Windows **2.1.9.1**. Quedan por comprobar otras versiones, Steam Deck y el juego en línea.

[Guía de instalación](LEEME.md) · [Informar de un problema](https://github.com/joaquinpani/Rivals-Infinity/issues)

</details>

<a name="combate"></a>
## Menús y selección de personajes

El selector organiza tus luchadores de Workshop en páginas de hasta 50 casillas. Puedes cambiar de página y elegir personaje con teclado o mando.

[![Selector de personajes de Workshop con 50 casillas](media/selector.png)](media/selector.png)

En el menú de CPU puedes activar rivales y cambiar el personaje de cada uno. Los colores identifican a los cuatro jugadores.

[![Menú de selección de CPU con cuatro espacios de jugador](media/cpu.png)](media/cpu.png)

Los personajes que aparecen en las capturas son [mods de la comunidad](CREDITOS.md). Se descargan por separado.

## Antes del combate

Agregamos una pantalla de confirmación **READY** y una animación que presenta a los luchadores antes de la cuenta atrás.

<p align="center">
  <img src="media/portal.gif" width="48%" alt="Pantalla READY">
  <img src="media/entrada.gif" width="48%" alt="Animación de entrada de los luchadores">
</p>

## Música y efectos

El menú principal tiene un tema nuevo y Versus tiene dos arreglos. También cambiamos los sonidos al navegar, seleccionar y cancelar. La animación de entrada alterna entre tres finales sonoros.

<p align="center">
  <a href="media/batalla.png"><img src="media/combate.gif" width="800" alt="Partida local de cuatro jugadores"></a>
</p>

<a name="historia"></a>
## Modo historia

Estamos preparando un modo historia para Infinity. La fecha estimada es **enero de 2027**. Por ahora, la opción Historia del menú local muestra este anuncio.

<p align="center">
  <img src="media/historia.png" width="850" alt="Anuncio del modo historia para enero de 2027">
</p>

---

## Uso de IA

Soy **Joaquín Pani** y publico este mod en nombre de **JM Studios**. En el juego aparezco como **Joaquín Maker**.

Empecé Rivals Infinity para aprender a usar la inteligencia artificial en el desarrollo de un mod. Quería saber cuánto podía hacer con estas herramientas en áreas distintas, desde la programación de los menús hasta la música.

Usé IA para trabajar en el código del selector, los gráficos, las animaciones y el audio. También me ayudó a buscar errores, preparar los instaladores y documentar el proyecto.

Yo decidí qué cambios quería, probé las versiones y fui ajustando el resultado. Por ejemplo, para la música de Versus pedí conservar la melodía de violín y darle más fuerza con bajos y metales. También pedí variar el sonido de la entrada para que no se repitiera igual en cada partida.

Comparto el código y los resultados como parte de ese aprendizaje. Este proyecto no representa el trabajo que hago a mano.

[Descargar el código fuente](https://github.com/joaquinpani/Rivals-Infinity/archive/refs/heads/main.zip) · [Cómo compilar](DESARROLLO.md)

<a name="creditos"></a>
## Créditos y derechos

**Juego original** · [Rivals of Aether](https://store.steampowered.com/app/383980/Rivals_of_Aether/) fue desarrollado y publicado por **Aether Studios**.

**Mod Rivals Infinity** · Joaquín Pani (Joaquín Maker), en nombre de **JM Studios**.

**Comunidad de Steam Workshop** · Gracias a quienes crearon los luchadores, retratos y animaciones que aparecen en las capturas. En los [créditos de recursos](CREDITOS.md) puedes consultar los nombres de sus autores y visitar las páginas de los mods de ejemplo.

**Audio** · La música y los efectos de Infinity utilizan, entre otras fuentes, muestras de VSCO 2 Community Edition de Versilian Studios.

Soy el autor de este mod. **No soy el creador de Rivals of Aether ni reclamo la propiedad del juego, su nombre, sus personajes, sus gráficos o su música.** Los derechos sobre el juego y las obras de terceros corresponden a sus respectivos titulares.

Rivals Infinity es un proyecto de fans independiente, sin afiliación ni respaldo oficial de Aether Studios. Para jugar necesitas tu propia copia de Rivals of Aether. La [licencia GPLv3](LICENSE) cubre el código propio del mod y no otorga derechos sobre el juego ni sobre los recursos de terceros.
