# Seguridad de Orbit

[Volver al aviso](README.md#aviso-de-seguridad) · [Pruebas de 2.0.1](TESTS.md) · [Comunicar un problema](https://github.com/joaquinpani/Rivals-Infinity/issues/new)

## Si recibes una advertencia

Deja el archivo en cuarentena. Mantén el antivirus activo y evita las exclusiones. Para informar del problema basta con el nombre de la detección, el producto, la fecha, el nombre del archivo y, si ya la tienes, la huella SHA-256. Oculta datos personales y no publiques archivos del juego ni registros completos. Si el antivirus ya retiró el ejecutable, no lo restaures para calcular la huella.

Si conservas el archivo y quieres identificarlo sin ejecutarlo, abre PowerShell en la carpeta de descarga y usa este comando.

```powershell
Get-FileHash -Algorithm SHA256 -LiteralPath .\Orbit.exe
```

La huella identifica los bytes de una descarga. No acredita que el programa sea seguro. Orbit 2.0.1 se distribuye sin firma Authenticode.

## Qué archivo se analizó

| Versión | SHA-256 | Resultado al documentarla |
|---|---|---|
| 2.0.1 preliminar | `a2ab91de3ab0bbe26202f42049203fa5f054c164ba052af8b53e6154bb186543` | [Consulta sin informe](https://www.virustotal.com/gui/file/a2ab91de3ab0bbe26202f42049203fa5f054c164ba052af8b53e6154bb186543). Sin recuento confirmado. |
| 2.0.0 con cuatro pistas | `044993fb18a779bd88ffd4e291d050fc956d32b55cbb64f4ebd3407de538f734` | [8/67](https://www.virustotal.com/gui/file/044993fb18a779bd88ffd4e291d050fc956d32b55cbb64f4ebd3407de538f734) el 1 de enero de 2027 a las 18:36:28 UTC. Un análisis anterior de la misma huella dio 8/69. |
| 2.0.0 anterior | `415ab809dbcdea1119d199f72d7ed79b5acc4073f831000992558d0cbc4012f1` | [10/69](https://www.virustotal.com/gui/file/415ab809dbcdea1119d199f72d7ed79b5acc4073f831000992558d0cbc4012f1) |
| 1.2.0 | `ecdb5c3f6623bf8bc392cc1a245e7221513a5f727c85e7a67db87c81bf520cec` | [7/69](https://www.virustotal.com/gui/file/ecdb5c3f6623bf8bc392cc1a245e7221513a5f727c85e7a67db87c81bf520cec) |

## Qué dicen los ocho motores sobre 2.0.0

Los veredictos se refieren a la copia cuya huella comienza por `044993fb`. No conocemos una causa confirmada por los fabricantes. Las etiquetas no identifican líneas de código. Tampoco indican cuántos programas maliciosos contiene un archivo.

| Motor | Etiqueta exacta | Interpretación |
|---|---|---|
| Arctic Wolf | `Unsafe` | Advertencia general. No especifica una familia. |
| Bkav Pro | `W32.Malware.1B700EFD` | Clasificación para Windows con un identificador propio. |
| CrowdStrike Falcon | `Win/malicious_confidence_70% (D)` | Puntuación interna del motor. No expresa la probabilidad de que se infecte tu equipo. |
| MaxSecure | `Trojan.Malware.300983.susgen` | Clasificación de troyano con un identificador del fabricante. |
| Microsoft | `Trojan:Win32/Wacatac.B!ml` | Microsoft asignó la categoría troyano, plataforma Win32 y familia Wacatac, variante B. [Cómo interpreta Microsoft esos nombres](https://learn.microsoft.com/en-us/unified-secops/malware-naming). |
| SecureAge | `Malicious` | Veredicto general. No detalla una conducta. |
| Tamiza | `ML:MSIL/Generic.T5` | Etiqueta genérica de aprendizaje automático que menciona el lenguaje intermedio de .NET. |
| Trapmine | `Malicious.high.ml.score` | El motor comunicó una puntuación alta de su modelo. |

Un jugador informó de `Trojan:Win32/Bearfoos.A!ml`. Sin la huella correspondiente no podemos asignar ese aviso a una compilación concreta. En una comprobación local de la copia `044993fb`, Microsoft Defender con inteligencia 1.469.74.0 no encontró amenazas. [VirusTotal explica por qué los resultados locales pueden diferir](https://docs.virustotal.com/docs/antivirus-verdict-differs).

El [informe de comportamiento de la copia de cuatro pistas](https://www.virustotal.com/gui/file/044993fb18a779bd88ffd4e291d050fc956d32b55cbb64f4ebd3407de538f734/behavior) mostraba el inicio de Orbit y archivos temporales de música. El resumen agrupado no mostraba detecciones de comportamiento. Registró tráfico UDP al puerto 53 sin identificar su origen de forma concluyente. No permitió verificar una instalación completa ni una partida.

## Qué hace la versión 2.0.1

Esta sección documenta el código publicado con **2.0.1**. Los controles nuevos no se pueden atribuir retroactivamente al archivo de 8/67.

### 1. Identificar Steam y los personajes

[paths50.py](paths50.py#L17-L34) consulta la ruta de Steam y sus bibliotecas. [steam_order.py](steam_order.py#L17-L51) usa el ID de la cuenta activa para localizar el archivo de suscripciones del juego y lee la configuración local de los luchadores. Así sabe qué nombres y retratos mostrar. El catálogo de esta versión guarda los identificadores, los nombres y el orden de los personajes. Las rutas de las imágenes se usan durante el procesamiento temporal.

### 2. Preparar la instalación

[Orbit.cs](installer/Orbit.cs#L226-L257) comprueba la lista de 15 entradas del paquete antes de extraerlo en una carpeta temporal. Rechaza entradas duplicadas, vacías, inesperadas o que superen el presupuesto total de 96 MiB. [orbit.py](orbit.py#L9-L29) comprueba el SHA-256 de los recursos antes de abrir su manifiesto.

[RuntimeTrust.cs](installer/RuntimeTrust.cs#L31-L70) comprueba la firma y el editor de Python y PowerShell para la instalación gráfica. Esos intérpretes preparan el catálogo y las imágenes. Esa comprobación no firma el propio instalador. [El instalador manual](Install.cmd) sigue una ruta diferente.

El [gestor de recursos](installer/setup.py#L126-L180) prioriza el paquete incluido. Cuando existe pero está dañado, detiene el proceso. Si falta, el flujo de recursos puede buscar material local y descargar lo que falta desde una publicación del proyecto en GitHub. Verifica el resumen de la descarga antes de usarla.

### 3. Crear la copia de juego y adaptar el mando

[setup.py](installer/setup.py#L222-L286) evita usar como destino una instalación existente o la carpeta original de Steam. Comprueba los archivos requeridos, los copia en un directorio de preparación y modifica la referencia a la biblioteca del mando en esa copia. Verifica el resultado antes de escribirlo. La biblioteca [RoAPad_50](src/Control50.cpp#L132-L201) coordina los mandos y la interfaz del mod.

[Infinity.cs](Infinity.cs#L14-L50) compara cinco componentes con el registro creado durante la instalación. Esta medida ayuda a detectar cambios accidentales. El registro es local y puede alterarse. Las instalaciones antiguas y manuales pueden carecer de él.

### 4. Interpretar la pantalla y preparar el catálogo

La interfaz de Infinity se superpone al juego. [El monitor](src/monitor50.h#L17-L69) lee una región de la pantalla para reconocer estados visuales y sincronizar la interfaz. Comprueba que la ventana esté delante y no esté minimizada. Una ventana que tape el juego puede aparecer en esa región. No identificamos una transmisión de esos píxeles en el código revisado.

[prepare50.py](prepare50.py#L30-L92) comprueba el tamaño, las dimensiones y los bloques de cada PNG. Si el perfil de color opcional está dañado, lo omite solo de la copia temporal. [El generador de imágenes](artwork50.ps1#L134-L147) prepara retratos e iconos para el juego. La prueba con 107 personajes se describe en [TESTS.md](TESTS.md).

### 5. Música, accesos directos y desinstalación

[Audio.cs](installer/Audio.cs#L10-L35) usa archivos temporales para reproducir las cuatro pistas de Orbit y trata de borrarlos al cerrar. [Nebula.cs](installer/Nebula.cs#L372-L401) gestiona el acceso directo opcional del escritorio.

[Orbit.cs](installer/Orbit.cs#L122-L206) comprueba la carpeta y su marcador antes de retirarla. Puedes conservar toda la instalación como respaldo. Si eliges la papelera, se moverán también los archivos personales que hayas agregado dentro. Se bloquea esa operación cuando se detectan enlaces de redirección en el árbol de carpetas.

## Cómo se resolverán los avisos

Los fabricantes deciden si mantienen o rectifican cada clasificación. [VirusTotal describe el procedimiento de revisión](https://docs.virustotal.com/docs/false-positive). Para Defender existe el [portal de análisis de Microsoft](https://www.microsoft.com/en-us/wdsi/filesubmission). Cualquier respuesta se debe contrastar con la huella del archivo que el fabricante analizó. Hasta tener ese dictamen, las alertas siguen bajo investigación.
