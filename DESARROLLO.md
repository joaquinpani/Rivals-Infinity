# Compilar en Windows

Usa Visual Studio 2022 con C++ de escritorio para x86, Windows SDK y el compilador de .NET Framework 4.x. Ejecuta `build.cmd test` desde la raíz. El directorio build incluye la DLL x86, el lanzador, el generador de siluetas y el procesador de páginas de texturas.

## Organización

- src/Control50.cpp y Control50.def exportan la interfaz del módulo. Conserva el orden de inclusión de los encabezados.
- galeria50.h, lista.h e icon_match.h contienen la navegación y el reconocimiento de iconos. tests/icons.cpp compara 1.024 puntuaciones con el método anterior usando datos sintéticos reproducibles.
- ready.h, pulso.h, digit.h y remate.h coordinan READY, presentación, reinicio y cuenta atrás. sonido50.h y mezcla.h controlan el audio.
- Infinity.cs prepara las páginas e inicia la copia de Windows. Los scripts orden_steam.py, rutas50.py, preparar50.py y arte50.ps1 leen las suscripciones locales. No publiques las carpetas generadas.
- installer/setup.py valida hashes y crea la copia privada. Atlas.cs transforma los gráficos a partir del original local y los cambios de la beta. Title.cs genera siluetas opcionales desde las suscripciones del jugador.
- workshop/Orbit.cs permite generar las seis animaciones y la portada del compañero. Compila con csc y System.Drawing.dll y ejecuta desde la raíz.

## Empaquetar

Coloca Infinity-recursos.zip de la versión de GitHub en una carpeta publicar junto a la raíz del repositorio, un nivel por encima de empaquetar.py. Ejecuta `python empaquetar.py`. El proceso comprueba el hash del recurso y genera los ZIP ligero y completo. No incluyas el juego, partidas, datos de usuarios, sprites de terceros ni credenciales en ningún paquete.

El instalador solo admite los archivos originales correspondientes al manifiesto de esa versión. Una actualización de Steam puede requerir una nueva beta. La prueba es local y no certifica compatibilidad con todos los equipos.
