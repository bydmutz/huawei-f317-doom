# DOOM en el Huawei F317

Adaptación de FPDoom para el teléfono fijo inalámbrico Huawei F317 de Entel. El motor corre en el propio teléfono. La pantalla monocroma de 128 × 64 muestra paredes y objetos con contornos, menús de texto en español, salud y munición. El altavoz reproduce 14 efectos a 8 kHz. No necesita tarjeta SD.

**Empieza con la demo en RAM.** Solo se ha probado una unidad SC6530C con 4 MiB de RAM y 4 MiB de memoria NOR. Una revisión distinta puede tener otro teclado, otra pantalla o un mapa de memoria incompatible. Instalarlo de forma permanente sustituye funciones del teléfono y puede dejarlo sin arrancar.

## Qué funciona

| Compilación | Uso | Evidencia |
|---|---|---|
| ram | Primera prueba sobre el firmware de fábrica | Juego y sonido sin servidor en el PC. Se pierde al apagar. |
| v2 | Arranque desde NOR | Probado con batería y sin USB. Sin guardado. |
| v3-ram | Prueba de v3 sobre los datos ya instalados | Guardar y cargar funcionaron en el F317. Al guardar se escribe en NOR. |
| v3 | Arranque desde NOR con una partida | 3.1 en pruebas. Falta validar el arranque permanente. |

La v3 en RAM suspendió y reanudó con el botón. El apagado con USB reinició el equipo. La 3.1 añade menús entre niveles y propone suspensión si detecta USB. Falta confirmar el apagado con batería. El indicador USB no mide la batería. No se ha validado la gestión de carga. No dependas de este firmware para cargar la batería.

## Compilar y probar sin instalar

Necesitas Git, Node.js y GCC para ARM bare metal con binutils. Se usaron Node 24.19.0 y xPack GNU Arm Embedded GCC 15.2.1-1.1 en Windows. Pon arm-none-eabi-gcc y arm-none-eabi-objcopy en PATH o define ARM_PREFIX con la ruta absoluta y el prefijo arm-none-eabi-. No hay dependencias npm.

Aporta tu propio archivo DOOM1.WAD shareware 1.9 de 4 196 020 bytes. El empaquetador verifica su SHA-256 y trabaja sobre una copia en memoria. Los datos del juego y el firmware de Huawei no se distribuyen aquí.

~~~sh
node build.cjs ram
node pack.cjs ram /ruta/a/doom1.wad
~~~

El resultado es `build/ram/demo.bin`. Consigue las herramientas del proyecto [spreadtrum_flash](https://github.com/ilyakurdyukov/spreadtrum_flash/releases), incluido nor_fdl1.bin para SC6530/SC6531. En Windows se usó WinUSB para el dispositivo 1782:4D00. Comprueba que es el teléfono correcto antes de cambiar controladores. Desconecta otros dispositivos Spreadtrum.

1. Desde la raíz del repositorio, con spd_dump en PATH y nor_fdl1.bin en la carpeta local private, inicia el comando siguiente.
2. Con el F317 sin batería y sin cargador, mantén pulsada la tecla de tres puntos a la izquierda de OK mientras conectas el USB de datos. Suelta tras 5 segundos.
3. Espera a que termine la transferencia. Aparecerá brevemente una cuadrícula de prueba. El cable alimenta el teléfono. La demo no necesita libc_server.

~~~sh
spd_dump --wait 300 fdl private/nor_fdl1.bin 0x40004000 fdl build/ram/demo.bin ram
~~~

Una salida correcta de spd_dump confirma la transferencia. Comprueba el menú y una partida en la pantalla real. Si solo aparece una franja, detente y revisa la identificación del chip y la pantalla.

## Controles

| Tecla | Acción |
|---|---|
| Flechas o 2, 4, 5 y 6 | Moverse y girar |
| OK | Disparar |
| Tres puntos izquierdos | Aceptar o abrir puertas |
| Tres puntos derechos | Menú o cancelar |
| 1 y 3 | Movimiento lateral |
| 7 y 9 | Arma anterior y siguiente |
| Llamada | Alternar carrera |
| 0 | Invertir pantalla |
| * y # | Ajustar contraste en vistas con trama |
| 8 | Cambiar de vista en la demo en RAM |
| Encendido en v3 | Pulsación breve para pausar o reanudar. Mantener unos 2 segundos para solicitar apagado. |

En v3 elige **GUARDAR** y confirma con los tres puntos izquierdos. Espera el mensaje de éxito antes de cortar la alimentación. **CARGAR** recupera la copia válida más reciente. La suspensión apaga la pantalla y silencia el sonido, pero sigue consumiendo energía.

## Desarrollo

- [Instalación, respaldo y recuperación](INSTALL.md)
- [Arquitectura y pruebas](DEVELOPMENT.md)
- [Autores y licencias](NOTICE.md)

Proyecto independiente de aficionados. Huawei, Entel e id Software no patrocinan este trabajo. No publiques respaldos, IMEI, números de serie ni fotos de etiquetas en los informes de errores.

