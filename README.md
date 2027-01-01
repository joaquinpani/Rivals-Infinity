# Rivals Infinity

> [!IMPORTANT]
> **[¿VirusTotal o Windows te ha detectado Orbit como virus? Lee el aviso de seguridad](#aviso-de-seguridad)**<br>
> Hay varias compilaciones de Orbit. Antes de instalar, comprueba a cuál corresponde la alerta. Si Windows bloquea el archivo, déjalo en cuarentena.

![Portada de Rivals Infinity](media/Rivals%20Infinity%20-%20Workshop%20Cover.png)

Reúne a tus personajes de Steam Workshop en un selector de **50 casillas por página**. Rivals Infinity es un mod independiente para partidas locales de *Rivals of Aether* en Windows. Incluye menús renovados, música, efectos de sonido y presentaciones de los luchadores antes de cada combate.

[Orbit 2.0.1](#orbit-201) · [Instalación](INSTALL.md) · [Galería](#galería) · [Seguridad](#aviso-de-seguridad) · [Créditos](#créditos)

[![Ver el tráiler de lanzamiento en YouTube](https://img.youtube.com/vi/2nyj5qQEW_U/maxresdefault.jpg)](https://www.youtube.com/watch?v=2nyj5qQEW_U)

## Orbit 2.0.1

[Versión preliminar y archivos de descarga](https://github.com/joaquinpani/Rivals-Infinity/releases/tag/orbit-v2.0.1) · [Cómo compilar desde el código fuente](DEVELOPMENT.md) · [Resultados de las pruebas](TESTS.md)

Orbit prepara una copia independiente del juego. Elige **Full installation** para instalar por primera vez. **Lite installation** permite reutilizar recursos verificados de una instalación anterior o de [Infinity Lite](https://steamcommunity.com/sharedfiles/filedetails/?id=3867554080). La suscripción a ese escenario por sí sola no instala el selector, las presentaciones ni la música.

Necesitas *Rivals of Aether* 2.1.9.1 de Steam, Windows, al menos 1,6 GB libres más espacio temporal, Python 3.10 o posterior, PowerShell 7 y al menos un luchador de Workshop. La interfaz de Orbit está en inglés. La [guía en español](INSTALL.md) explica sus botones y cómo conservar una copia de respaldo al desinstalar.

### Para jugar en casa

- Recorre el catálogo con teclado o mando. Infinity actualiza la lista al iniciar el juego.
- Configura hasta cuatro participantes locales, con colores individuales y rivales controlados por la CPU.
- Confirma la selección en la pantalla READY y mira la presentación de los luchadores antes del combate.
- Escucha el tema del menú, los arreglos de Versus y los efectos de navegación.

## Aviso de seguridad

**El resultado de 8/67 corresponde a Orbit 2.0.0 con cuatro pistas de audio.** Ocho motores marcaron el mismo archivo. El número no representa ocho virus distintos. La compilación 2.0.1 tiene otra huella y requiere su propio informe.

| Archivo | Resultado registrado | Inicio de la huella SHA-256 |
|---|---|---|
| Orbit 2.0.1 preliminar | [Sin informe disponible al consultar la huella](https://www.virustotal.com/gui/file/a2ab91de3ab0bbe26202f42049203fa5f054c164ba052af8b53e6154bb186543) | `a2ab91de` |
| Orbit 2.0.0 con cuatro pistas | [8 de 67](https://www.virustotal.com/gui/file/044993fb18a779bd88ffd4e291d050fc956d32b55cbb64f4ebd3407de538f734) | `044993fb` |
| Orbit 2.0.0 anterior | [10 de 69](https://www.virustotal.com/gui/file/415ab809dbcdea1119d199f72d7ed79b5acc4073f831000992558d0cbc4012f1) | `415ab809` |
| Orbit 1.2.0 | [7 de 69](https://www.virustotal.com/gui/file/ecdb5c3f6623bf8bc392cc1a245e7221513a5f727c85e7a67db87c81bf520cec) | `ecdb5c3f` |

El motor de Microsoft en VirusTotal clasificó la copia de cuatro pistas como `Trojan:Win32/Wacatac.B!ml`. Un análisis local de Defender sobre ese archivo no encontró amenazas. También recibimos una alerta de un jugador con otro nombre de detección y sin la huella del archivo. Seguimos investigando. Ninguno de esos resultados identifica la instrucción que originó el aviso.

**Si recibes una alerta**, mantén la protección activa y no agregues exclusiones. [Consulta los ocho resultados y las huellas completas](SECURITY.md) o [envía un informe](https://github.com/joaquinpani/Rivals-Infinity/issues/new) sin incluir nombres de usuario ni rutas privadas.

### Qué puedes revisar en el código

Los enlaces muestran la versión 2.0.1. Describen operaciones que puedes comprobar directamente. No sabemos si alguna de ellas influyó en el resultado de 2.0.0.

| Pregunta | Función y comprobación |
|---|---|
| ¿Qué consulta en Windows? | [Localiza Steam](paths50.py#L17-L34) y [lee el identificador del usuario activo](steam_order.py#L17-L27) para encontrar sus suscripciones locales. |
| ¿Por qué abre Python y PowerShell? | [Comprueba los intérpretes](installer/RuntimeTrust.cs#L31-L70) y [genera el catálogo](prepare50.py#L142-L177) con los retratos de Workshop. Los archivos de trabajo se crean en una carpeta temporal. |
| ¿Qué cambia del juego? | [Prepara una copia aparte](installer/setup.py#L246-L286) y adapta en ella la referencia a la biblioteca del mando. Comprueba la huella del ejecutable preparado antes de escribirlo. |
| ¿Por qué lee píxeles? | [La capa superpuesta](src/monitor50.h#L17-L69) necesita reconocer las pantallas del juego para sincronizar el selector y las transiciones. En la región visible pueden aparecer ventanas superpuestas. |
| ¿Dónde guarda la música? | [El reproductor de Orbit](installer/Audio.cs#L10-L35) abre cuatro pistas incluidas en el instalador y trata de eliminar las copias temporales al cerrar. |
| ¿Qué ocurre al desinstalar? | [Orbit comprueba la carpeta](installer/Orbit.cs#L145-L206) y permite conservarla como respaldo o mandarla completa a la papelera tras confirmar. |

[Informe técnico, límites de las pruebas y vías de revisión](SECURITY.md) · [Volver al inicio](#rivals-infinity)

## Galería

### Menú principal

<img src="media/Rivnfinity%20-%20Menu.png" alt="Menú principal de Infinity" width="650">

### Selector de personajes de Workshop

<img src="media/Captura%20de%20pantalla%202026-12-29%20203943.png" alt="Selector de luchadores organizado por páginas" width="650">

### Presentación del combate

<img src="media/Rivals%20Infinity%20-%20Battle%20Intros.png" alt="Presentación de los luchadores antes del combate" width="650">

### Entrada de Infinity

<img src="media/Rivals%20Infinity%20-%20Intro%20Logo.png" alt="Símbolo de Infinity en la introducción" width="650">

Los personajes de las imágenes pertenecen a sus respectivos autores. Cada jugador los descarga por separado desde [Steam Workshop](STEAM.md).

## Créditos

Joaquín Pani (Joaquín Maker), de JM Studios, dirige Rivals Infinity. Aether Studios creó *Rivals of Aether*. Este proyecto de fans es independiente y requiere tu propia copia del juego.

Se usaron herramientas de inteligencia artificial para partes del código, los gráficos, las animaciones y la documentación. El creador seleccionó los cambios y probó las versiones.

[Autores y recursos](CREDITS.md) · [Licencia GPLv3](LICENSE) · [Historial de versiones](https://github.com/joaquinpani/Rivals-Infinity/releases)
