# Pruebas de Orbit 2.0.1

Se probó el instalador cuya huella empieza por `a2ab91de` en Windows 11 Home. La [huella completa](SECURITY.md) identifica la compilación. Las pruebas de funcionamiento no sustituyen el análisis antivirus.

## Instalación completa en una carpeta temporal

Se cargó el ejecutable compilado y se invocaron directamente sus métodos de extracción y verificación de intérpretes. Con los scripts del paquete se ejecutaron la búsqueda del juego, la comprobación previa y la instalación completa. Se omitieron los clics de la interfaz.

| Comprobación | Resultado |
|---|---|
| Archivos originales de Steam | 175 huellas coincidieron con el manifiesto antes y después |
| Catálogo real de Workshop | 107 luchadores, tres páginas |
| Copia temporal | 209 entradas entre archivos y carpetas |
| Comprobación del lanzador | Infinity.exe --check finalizó correctamente |
| Pruebas de Python y C# | 20 superadas, sin omisiones |
| Comparación de iconos en C++ | 1.024 puntuaciones idénticas |

Tres imágenes de un personaje tenían dañado el perfil opcional de color. La prueba inicial se detuvo. Tras omitir ese bloque en la copia temporal, se completó la instalación. No se editaron las imágenes de Workshop.

Quedaron fuera de esta prueba una partida completa, la interacción gráfica, la creación real del acceso directo, la papelera, el modo Lite y un segundo equipo. El compilador avisó sobre la función obsoleta XInputEnable.

## Repetir las pruebas automatizadas

Desde una copia del proyecto con las [herramientas de compilación](DEVELOPMENT.md), ejecuta en PowerShell lo siguiente.

```powershell
.\build.cmd test
python -I -S -B -c "import sys,unittest;sys.path.append('.');unittest.main(module=None,argv=['tests','discover','-s','tests','-v'])"
```

La batería usa datos temporales, simula la descarga de respaldo y ejecuta el generador de PowerShell con imágenes de prueba. Comprueba la integridad de PNG, el manejo de enlaces y respaldos, los cambios de suscripción y la validación de paquetes. La instalación completa descrita arriba fue una prueba adicional con Steam.
