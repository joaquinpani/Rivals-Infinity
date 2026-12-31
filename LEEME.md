# Instalar Rivals Infinity en Windows

Usa el juego original de Steam 2.1.9.1, 1,6 GB libres, [Python 3.10 o posterior](https://www.python.org/downloads/windows/) y [PowerShell 7](https://github.com/PowerShell/PowerShell/releases). Los comandos python y pwsh deben estar disponibles. Descarga al menos un luchador de Workshop. Configura el juego en modo ventana y ciérralo. Mantén Steam abierto con la cuenta que tiene las suscripciones.

## Orbit 1.2.0

1. Abre [Orbit.exe](https://github.com/joaquinpani/Rivals-Infinity/releases/download/orbit-v1.2.0/Orbit.exe). Si no detecta el original, pulsa **Localizar** y selecciona la carpeta de Steam que contiene RivalsofAether.exe. Puedes encontrarla en Steam desde Administrar → Explorar archivos locales.
2. Elige **Completa** para empezar desde cero. La instalación ligera puede reutilizar una copia anterior de Infinity o el logotipo del escenario Infinity Lite de Steam Workshop. Orbit verifica el archivo y completa las demás texturas con sus recursos incluidos. La suscripción por sí sola solo añade el escenario. Ambos modos usan el mismo instalador y ocupan lo mismo al terminar. Si no aparece automáticamente, pulsa **Buscar** y selecciona la carpeta de Infinity o la de Steam en `steamapps/workshop/content/383980/3867554080`.
3. Pulsa **Cambiar** para elegir dónde crear la carpeta Rivals Infinity. La ubicación predeterminada es %LOCALAPPDATA%\JM Studios\Orbit\Rivals Infinity. Usa un destino nuevo fuera de Steam. La copia anterior se conserva.
4. Pulsa **Instalar Infinity** y espera a que aparezca **Jugar**. El botón **Comprobar** vuelve a leer las suscripciones locales.
5. Para quitar la instalación gestionada por Orbit, cierra el juego, pulsa **Desinstalar** y revisa la ruta antes de confirmar. La carpeta completa se envía a la Papelera, incluidos los archivos que hayas añadido dentro de ella.

## Método manual anterior

Extrae el [ZIP completo de la beta 04](https://github.com/joaquinpani/Rivals-Infinity/releases/download/v0.1.0-beta.4/Infinity-Completo.zip) y ejecuta Instalar.cmd. También se conserva el [ZIP ligero anterior](https://github.com/joaquinpani/Rivals-Infinity/releases/download/v0.1.0-beta.4/Infinity-Ligero.zip). Abre build\Infinity.exe desde la instalación creada en %LOCALAPPDATA%\Joaquin Maker\Rivals Infinity Beta 04. Para quitarla, cierra el juego y elimina únicamente esa carpeta. Orbit no administra instalaciones creadas manualmente.

El juego y los luchadores no se distribuyen con el instalador. No compartas la carpeta instalada. El proyecto está orientado a partidas locales.
