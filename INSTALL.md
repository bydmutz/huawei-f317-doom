# Instalación experimental en memoria interna

Esta guía documenta el diseño de una unidad de prueba. La demo en RAM es el primer paso. Conservar el uso como teléfono exige mantener el firmware original. La instalación permanente sobrescribe parte del sistema de fábrica. Una interrupción o una revisión incompatible puede inutilizar el equipo.

## Respaldo previo

Crea la carpeta private dentro de tu copia local. Utiliza las herramientas y la secuencia USB del [README](README.md). Los comandos suponen que spd_dump y fphelper están en PATH. Haz dos lecturas desde arranques USB separados. Guarda una copia fuera del repositorio.

~~~sh
spd_dump --wait 300 fdl private/nor_fdl1.bin 0x40004000 read_flash 0x80000003 0 0x400000 private/original.bin
spd_dump --wait 300 fdl private/nor_fdl1.bin 0x40004000 read_flash 0x80000003 0 0x400000 private/second.bin
fphelper private/original.bin scan
fphelper private/original.bin sdboot
~~~

Compara ambos archivos completos. Comprueba el tamaño real de la NOR por separado, por ejemplo siguiendo las [instrucciones de FPDoom](https://github.com/ilyakurdyukov/fpdoom/tree/main/sdboot). En la unidad probada los datos se repiten a los 4 MiB. La entrada original es 0x7eab4, el mapa del teclado está en 0x866cc y el de pines en 0x8671c. La opción sdboot de fphelper se usa aquí solo para inspeccionar el respaldo. No ejecutes sus instrucciones de instalación SD.

## Preparar el motor y los datos

~~~sh
node build.cjs v3
node pack.cjs v3 /ruta/a/doom1.wad
node verify.cjs v3 private/original.bin
~~~

El verificador comprueba tamaños, huellas de los binarios, el mapa del teclado y los huecos vacíos. No puede confirmar por sí solo la compatibilidad eléctrica o el modelo de pantalla. Si falla, detente. Para compilar la versión anterior cambia v3 por v2 en los tres comandos.

## Orden de escritura usado en la unidad probada

Los cambios se hacen por regiones con la herramienta del proyecto [spreadtrum_flash](https://github.com/ilyakurdyukov/spreadtrum_flash). Durante la escritura y verificación mantén el cable fijo. Nunca uses la imagen de otro equipo. La tabla completa está en [DEVELOPMENT.md](DEVELOPMENT.md).

1. Verifica que el equipo conectado corresponde al respaldo. Primero escribe únicamente assets.bin en la región de datos y program.bin en el espacio de programa. El bloque de programa incluye su cargador. La zona de partidas debe quedar intacta.
2. Lee los 4 MiB a private/staged.bin. No arranques el firmware original después de sustituir sus datos. Si hace falta reconectar, entra directamente en el modo USB de la tecla izquierda.
3. Comprueba el resultado con el comando staged. Ante cualquier discrepancia, detente sin cambiar el vector de arranque.
4. Solo después de verificar la lectura, el último cambio es la palabra de entrada en el desplazamiento 0x20, de 0x7eab4 a 0x310000. Lee de nuevo los 4 MiB a private/boot.bin y comprueba el resultado con el comando boot antes de reiniciar.

~~~sh
node verify.cjs v3 private/original.bin private/staged.bin staged
node verify.cjs v3 private/original.bin private/boot.bin boot
~~~

## Si ya tienes la v2, la 3.1 o la 3.2

Para probar el programa nuevo sobre una instalación v2, 3.1 o 3.2, ejecuta lo siguiente y usa el arranque USB de los tres puntos izquierdos. La transferencia es temporal. La función GUARDAR sí escribe en las zonas reservadas para la partida.

~~~sh
node build.cjs v3-ram
spd_dump --wait 300 fdl private/nor_fdl1.bin 0x40004000 fdl build/v3-ram/core.bin ram
~~~

Tras comprobar el juego y guardar, haz otra copia de los 4 MiB. Para actualizar desde la v2, la 3.1 o la 3.2 con los mismos datos solo cambia la región 0x310000 a 0x35FFFF. Compara todas las demás regiones con el respaldo reciente, incluidas las dos zonas de partida. Nunca borres la NOR completa para actualizar.

## Recuperación

Si la ROM de arranque aún responde al conectar con la tecla izquierda, conserva primero una lectura del estado actual y verifica tu respaldo original. Para recuperar las funciones de teléfono hacen falta tanto las regiones originales sustituidas como el vector original. Restaurar solo el vector deja el sistema incompleto. La recuperación física no se ha probado. No está garantizada.

### Comprobación de una actualización desde v2, 3.1 o 3.2

Usa la lectura hecha inmediatamente antes de la actualización como referencia. El sistema de fábrica puede haber cambiado datos de configuración entre el primer respaldo y la instalación. La comprobación de actualización exige que el programa anterior coincida con la v2, la 3.1 o la 3.2 y que todos los bytes fuera del programa, incluidas las partidas, sigan intactos. Haz la lectura posterior antes de volver a guardar.

~~~sh
node verify.cjs v3 private/antes.bin private/despues-v3.bin upgrade
~~~
