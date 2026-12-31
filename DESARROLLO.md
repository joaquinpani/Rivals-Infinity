# Compilar en Windows

Usa Visual Studio 2022 con C++ de escritorio para x86, Windows SDK y el compilador de .NET Framework 4.x. Ejecuta `build.cmd test` desde la raíz. El directorio build incluye la DLL x86, el lanzador, el generador de siluetas y el procesador de páginas de texturas.

## Organización

- src/Control50.cpp y Control50.def exportan la interfaz del módulo. Conserva el orden de inclusión de los encabezados.
- galeria50.h, lista.h e icon_match.h contienen la navegación y el reconocimiento de iconos. tests/icons.cpp compara 1.024 puntuaciones con el método anterior usando datos sintéticos reproducibles.
- ready.h, pulso.h, digit.h y remate.h coordinan READY, presentación, reinicio y cuenta atrás. sonido50.h y mezcla.h controlan el audio.
- Infinity.cs prepara las páginas e inicia la copia de Windows. Los scripts orden_steam.py, rutas50.py, preparar50.py y arte50.ps1 leen las suscripciones locales. No publiques las carpetas generadas.
- installer/setup.py valida hashes y crea la copia privada. Atlas.cs transforma los gráficos a partir del original local y los cambios de la beta. Title.cs genera siluetas opcionales desde las suscripciones del jugador.

## Compilar Orbit

Tras ejecutar build.cmd, descarga [Infinity-recursos.zip](https://github.com/joaquinpani/Rivals-Infinity/releases/download/v0.1.0-beta.4/Infinity-recursos.zip) y ejecuta `python build-orbit.py Infinity-recursos.zip` desde la raíz. El resultado es build/Orbit.exe. El script comprueba SHA-256 y empaqueta exclusivamente los archivos enumerados. Requiere Windows x64 y el compilador de .NET Framework 4.x.

El programa de Windows está en installer/Orbit.cs. orbit.py comprueba el juego base y el catálogo. installer/setup.py crea una copia temporal y la renombra solo después de verificarla. installer/recursos.json identifica el contenido del paquete y installer/reuse.json identifica los archivos de Infinity que se pueden reutilizar. La edición ligera nunca importa ejecutables ni scripts de otra instalación.

Para regenerar los ZIP del método manual, coloca Infinity-recursos.zip en la carpeta publicar junto al repositorio y ejecuta `python empaquetar.py`. No compartas los archivos del juego instalado.
