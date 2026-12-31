# Infinity para Rivals of Aether

Código de desarrollo para Windows. Este proyecto comunitario está separado del juego y de los contenidos de Steam Workshop. El archivo de fuentes por sí solo no instala Infinity.

## Compilar y probar

En Windows con Visual Studio 2022 o Build Tools, instala el componente C++ para escritorio x86/x64 y el SDK de Windows. El lanzador también usa el compilador de .NET Framework 4.x. Ejecuta desde la raíz del proyecto

```bat
build.cmd test
```

El resultado queda en `build`. La DLL es x86. `Infinity.exe --check` comprueba la presencia de los archivos principales en la copia hermana `Versus50`. Devuelve 0 si los encuentra, 2 si falta alguno y 3 si hay otro lanzador. No comprueba la versión del juego ni instala parches.

## Alcance

- `src/Control50.cpp` y `src/Control50.def` son los puntos de entrada del módulo de Windows. Los encabezados se compilan juntos y el orden de inclusión importa.
- `src/galeria50.h`, `lista.h` e `icon_match.h` gestionan las páginas y la coincidencia de iconos. `tests/icons.cpp` compara el algoritmo actual con el anterior sobre datos sintéticos reproducibles.
- `ready.h`, `pulso.h`, `digit.h` y `remate.h` coordinan READY, entrada, reinicio y cierre del contador. `sonido50.h` y `mezcla.h` reproducen y mezclan el audio.
- `Infinity.cs` inicia una copia ya preparada. Requiere Steam con sesión activa, Python 3.10 o posterior y PowerShell 7 en PATH. Para esta versión usa el juego en ventana. El lanzador de desarrollo no cambia el perfil de pantalla.
- `rutas50.py`, `orden_steam.py`, `preparar50.py` y `arte50.ps1` leen las suscripciones del usuario y generan catálogos locales. Ejecutar el lanzador actualiza la copia local. No subas esos catálogos.

El proyecto excluye los ejecutables del juego, datos modificados, bancos de audio, imágenes, partidas, perfiles, identificadores personales y contenido del Workshop. No incluye el generador completo de la copia jugable ni un instalador para usuarios finales. La compilación nueva aún requiere validación en partida. No instales la DLL en la carpeta de Steam.

## Publicación

Quedan pendientes revisar la procedencia y permisos de los recursos, y probar una instalación limpia. La GPLv3 se aplica al código propio y excluye los recursos de terceros. Consulta [la propuesta de integración](STEAM.md).

