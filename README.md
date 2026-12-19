# DOOM en el Huawei F317

Adaptación de FPDoom para el teléfono fijo inalámbrico Huawei F317 de Entel. El motor corre en el propio teléfono. La pantalla monocroma de 128 × 64 muestra paredes y objetos con contornos, menús de texto en español, salud y munición. El altavoz reproduce 14 efectos a 8 kHz. No necesita tarjeta SD.

**Empieza con la demo en RAM.** Solo se ha probado una unidad SC6530C con 4 MiB de RAM y 4 MiB de memoria NOR. Una revisión distinta puede tener otro teclado, otra pantalla o un mapa de memoria incompatible. Instalarlo de forma permanente sustituye funciones del teléfono y puede dejarlo sin arrancar.

![Resultados, siguiente nivel y menús del F317](docs/pantallas.png)

*Salida del código ARM en emulación a escala 4×. Datos de ejemplo. La fila inferior muestra el menú con USB y con batería.*

## Qué funciona

| Compilación | Uso | Evidencia |
|---|---|---|
| ram | Primera prueba sobre el firmware de fábrica | Juego y sonido sin servidor en el PC. Se pierde al apagar. |
| v2 | Arranque desde NOR | Probado con batería y sin USB. Sin guardado. |
| v3-ram | Prueba de v3 sobre los datos ya instalados | Guardar y cargar funcionaron en el F317. Al guardar se escribe en NOR. |
| v3 | Arranque desde NOR con una partida | [Versión 3.3](https://github.com/bydmutz/huawei-f317-doom/tree/v3.3) probada tras reiniciar con batería y sin USB. |

### Batería, luces y apagado en la 3.3

Los destinos de compilación `v3` y `v3-ram` corresponden a la **3.3**. La actualización conserva el formato y las dos zonas de la partida de la 3.1 y la 3.2.

**Prueba en el F317 de Entel.** Tras actualizar de la 3.2 a la 3.3, verificamos los 4 MiB de memoria. Solo cambiaron los 320 KiB reservados para el programa. Al encender el teléfono únicamente con la batería, DOOM arrancó, el medidor apareció con los demás iconos apagados y pudimos cargar la partida guardada en la 3.2.

- **Medidor de batería.** Con batería sola, la franja superior muestra únicamente el contorno de batería y hasta cuatro barras. El medidor estima el nivel por voltaje mientras se actualiza la pantalla. Tras retirar el USB, espera unos segundos para que aparezca. Con USB o lecturas inválidas se apaga la franja. Las barras son orientativas y no equivalen a porcentajes de carga. Se probó con una batería Ni-MH de 3,6 V y 600 mAh.
- **Pulsación breve.** Suspende el juego y apaga la pantalla y las luces azules del teclado numérico. Pulsa otra vez para volver. El brillo es común para los números. No se ha identificado un control por tecla.
- **Solo con batería.** Guarda primero. Mantén pulsado encendido unos dos segundos, suelta y confirma APAGAR con los tres puntos izquierdos. En la prueba en RAM, la pantalla permaneció oscura durante 30 segundos y el teléfono volvió a arrancar al pulsar encendido. En la 3.1 la luz verde volvía al cabo de unos diez segundos. No se midió la corriente en reposo.
- **Con USB.** El menú ofrece SUSPENDER CON USB para evitar que el teléfono se reinicie al apagarlo con alimentación externa.
- **Carga.** La detección de USB no indica el nivel de batería. La gestión de carga sigue sin validar. No dependas del juego para cargar la batería.

## Compilar y probar sin instalar

Necesitas Git, Node.js y GCC para ARM bare metal con binutils. Se usaron Node 24.19.0 y xPack GNU Arm Embedded GCC 15.2.1-1.1 en Windows. Pon arm-none-eabi-gcc y arm-none-eabi-objcopy en PATH o define ARM_PREFIX con la ruta absoluta y el prefijo arm-none-eabi-. No hay dependencias npm.

El repositorio incluye [DOOM1.WAD shareware 1.9](assets/doom1.wad), el primer episodio de DOOM, con su [licencia propia](NOTICE.md). El empaquetador verifica su SHA-256 antes de usarlo. Puedes compilar desde una copia limpia sin descargar datos del juego por separado. El firmware original y las partidas son privados y quedan fuera de Git.

~~~sh
node build.cjs ram
node pack.cjs ram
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
