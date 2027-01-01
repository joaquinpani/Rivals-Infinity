# Instalar y quitar Rivals Infinity

> [¿Windows o VirusTotal te muestra una alerta?](README.md#aviso-de-seguridad) Si el antivirus bloquea el archivo, déjalo en cuarentena y consulta el aviso antes de continuar.

## Antes de empezar

- Usa Windows y *Rivals of Aether* 2.1.9.1 de Steam. Reserva al menos 1,6 GB libres y espacio temporal para generar las imágenes.
- Instala [Python 3.10 o posterior](https://www.python.org/downloads/windows/) y [PowerShell 7](https://github.com/PowerShell/PowerShell/releases). Orbit busca copias firmadas de ambos programas.
- Abre Steam y suscríbete como mínimo a [un luchador](STEAM.md). Espera a que terminen las descargas. Abre el juego base, selecciona el idioma inglés y el modo ventana. Cierra el juego y deja Steam abierto.

## Orbit 2.0.1

1. Localiza **Orbit.exe** y **SHA256SUMS.txt** en la [versión preliminar](https://github.com/joaquinpani/Rivals-Infinity/releases/tag/orbit-v2.0.1). [Comprueba la huella y revisa los avisos](SECURITY.md).
2. **Full installation** prepara una copia nueva. **Lite installation** permite reutilizar recursos verificados. Los botones de esta edición están en inglés.
3. Usa **Auto-detect** para localizar el juego o elige su carpeta. Selecciona una carpeta de destino fuera de Steam, de tus partidas guardadas y de cualquier instalación anterior. Orbit crea la subcarpeta Rivals Infinity.
4. Decide si quieres el acceso directo con **Desktop shortcut**. Pulsa **Install Infinity** y espera a que termine.
5. Abre el acceso directo o el archivo `build/Infinity.exe` de la instalación. El lanzador actualiza los personajes de Workshop antes de iniciar la copia del juego.

Si ya tienes una instalación, **Already installed?** permite seleccionar su lanzador. **Restore shortcut** recupera el acceso directo. Si Steam actualiza el juego y deja de coincidir con la versión compatible, espera una actualización de Infinity.

## Desinstalar

Cierra Rivals y pulsa **Uninstall**. **Yes** conserva toda la carpeta con fecha y hora junto a la original. El respaldo ocupa el mismo espacio. **No** pide una segunda confirmación para mover toda la carpeta a la papelera. **Cancel** deja todo como estaba. Guarda primero tus archivos personales. Si aparecen carpetas enlazadas, conserva un respaldo y revisa su contenido.

## Paquetes manuales anteriores

Los paquetes completos anteriores incluyen `Install.cmd` o `Instalar.cmd`. Los ligeros admiten recursos locales o una descarga de respaldo. Sus requisitos y controles pueden diferir de los de 2.0.1. No redistribuyas la copia instalada del juego.
