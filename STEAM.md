# Integración propuesta con Steam

## Objetivo

Abrir Infinity desde la biblioteca. La suscripción nativa completa requeriría que Rivals admita un tipo de modificación global o que sus desarrolladores ofrezcan otra vía de integración.

| Ruta | Qué obtiene el jugador |
| --- | --- |
| Workshop de Rivals | Un personaje, compañero o escenario real que funciona dentro de su contexto. Puede acompañarse de una colección de contenidos elegidos por el jugador. |
| Lanzador independiente añadido como acceso directo | Tras una preparación local, un botón en la biblioteca. Las actualizaciones del lanzador requieren su propio mecanismo. |
| Integración oficial | Consultar al equipo de Rivals sobre soporte para una modificación global, distribución y permisos. Depende de su respuesta. |

## Primera instalación propuesta

1. Validar una instalación legítima y compatible de Rivals en Steam, el espacio libre y la versión. Si no coincide, detener la preparación sin escribir.
2. Crear una copia privada fuera de las bibliotecas de Steam. Preparar solo en esa copia los cambios autorizados, generando localmente los recursos dependientes del juego y las suscripciones.
3. Validar los archivos generados y mantener la versión anterior hasta completar el cambio. No sustituir archivos con el juego abierto.
4. Ofrecer el ejecutable del lanzador para añadirlo desde Juegos → Añadir un producto que no es de Steam a mi biblioteca. Mantener el acceso original a Rivals.
5. Probar arranque, teclado, mando, regreso desde Exit, Reset, juego sin suscripciones y actualización del juego. La desinstalación debe eliminar solo la copia administrada por el lanzador y dejar perfiles y suscripciones intactos.

El instalador anterior es una propuesta. El lanzador de este proyecto todavía presupone una copia de Infinity preparada. Evitar que un escenario intente instalar software o alterar archivos del equipo.

## Fuentes oficiales

- [Manual de Workshop](https://rivalsofaether.com/workshop/) y [estructura de archivos](https://rivalsofaether.com/introduction/)
- [Tipos y configuración](https://rivalsofaether.com/config-ini/) y [eventos de scripts](https://rivalsofaether.com/scripts/)
- [Escenarios avanzados](https://rivalsofaether.com/stages/) y [publicación](https://rivalsofaether.com/uploading-your-item/)
- [Instalación de elementos de Workshop](https://partner.steamgames.com/doc/api/isteamugc) y [accesos directos de Steam](https://help.steampowered.com/en/faqs/view/4B8B-9697-2338-40EC)
