# Compilar Rivals Infinity en Windows

Instala Visual Studio 2022 con las herramientas de escritorio de C++ para x86, el SDK de Windows y .NET Framework 4.x. Necesitas Python 3.10 o posterior y PowerShell 7. Abre PowerShell en la raíz de una copia limpia del proyecto.

## Compilación

1. Descarga [Infinity-recursos.zip de la beta 04](https://github.com/joaquinpani/Rivals-Infinity/releases/download/v0.1.0-beta.4/Infinity-recursos.zip) y guárdalo en la raíz. Su SHA-256 es `e87b5418881b6e367d9e4250f6cbafd093ba9b075ab71ec753e856f0826b0e90`.
2. Ejecuta los pasos siguientes en orden. Detente si alguno falla.

```powershell
.\build.cmd test
python -I -S -B build-orbit.py .\Infinity-recursos.zip
Get-FileHash -Algorithm SHA256 .\build\Orbit.exe
```

El primer paso crea la biblioteca del mando, el lanzador, las utilidades gráficas y las pruebas de iconos. El segundo comprueba el paquete, agrupa los archivos indicados en [build-orbit.py](build-orbit.py) y compila Orbit. Las marcas de tiempo y los identificadores del compilador pueden cambiar la huella entre compilaciones.

## Organización del código

- [Control50.cpp](src/Control50.cpp) y [Control50.def](src/Control50.def) implementan y exportan la interfaz del mando. Conserva el orden de las cabeceras.
- [gallery50.h](src/gallery50.h), [roster.h](src/roster.h) e [icon_match.h](src/icon_match.h) administran la selección y el reconocimiento de iconos.
- [ready.h](src/ready.h), [pulse.h](src/pulse.h), [digit.h](src/digit.h) y [finish.h](src/finish.h) coordinan las presentaciones y la cuenta atrás. [sound50.h](src/sound50.h) y [mix.h](src/mix.h) controlan el sonido.
- [Orbit.cs](installer/Orbit.cs) gestiona el instalador. [Audio.cs](installer/Audio.cs) reproduce las pistas del menú, la transición y el final. [Nebula.cs](installer/Nebula.cs) dibuja la interfaz y crea el acceso directo opcional.
- [setup.py](installer/setup.py) prepara una copia local. [Atlas.cs](installer/Atlas.cs) procesa las texturas y [Title.cs](installer/Title.cs) genera las siluetas opcionales.
- [Infinity.cs](Infinity.cs) prepara el catálogo al iniciar. [prepare50.py](prepare50.py) y [artwork50.ps1](artwork50.ps1) generan los archivos locales.

Para regenerar la animación del portal usa NumPy, Pillow y `python installer/render_portal.py`. Para crear los paquetes manuales, coloca Infinity-recursos.zip en una carpeta publicar junto al directorio del proyecto y ejecuta `python package.py`. No incluyas los archivos de una instalación de Steam.

[Pruebas](TESTS.md) · [Seguridad](SECURITY.md) · [Créditos](CREDITS.md)
