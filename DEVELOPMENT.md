# Diseño del puerto

El motor se ejecuta en un Spreadtrum SC6530C (0x6530c000). La prueba temporal y el arranque permanente tienen direcciones distintas. La MMU deja accesibles los bloques de datos en ambos casos y evita almacenar en caché la zona de partidas. El cargador inicializa la PSRAM, copia el motor y transfiere el control. El juego usa un sistema de archivos mínimo de solo lectura con un único WAD.

La vista monocroma se calcula a la resolución de la pantalla. Los controladores del LCD emplean GPIO 54, 55, 56 y 58. Los menús usan caracteres de 5 × 7. La pantalla entre mapas recibe los contadores del motor y la ubicación siguiente desde wi_stuff.c. El audio se reproduce a 8 kHz en mono.

## Distribución de la NOR

Los límites finales son exclusivos. Todos los valores son desplazamientos hexadecimales.

| Inicio | Fin | Contenido |
|---|---|---|
| 000000 | 120000 | Datos de inicio y configuración de placa. La palabra 000020 apunta a 310000 tras la instalación. |
| 120000 | 2F0000 | WAD en bloques DEFLATE independientes de 16 KiB |
| 2F0000 | 310000 | Se conserva |
| 310000 | 311000 | Cargador |
| 311000 | 360000 | Motor y relleno |
| 360000 | 390000 | Partida A |
| 390000 | 3C0000 | Partida B |
| 3C0000 | 400000 | Se conserva, puede incluir datos privados |

Al guardar se elige la zona que no contiene la copia válida más reciente. Se comprueban primero los datos y al final se escribe la cabecera con la longitud, secuencia y CRC. Un corte puede invalidar la escritura nueva. La copia anterior sigue disponible si está intacta.

## Compilación

El árbol src contiene la versión nueva. Para otros destinos build.cjs aplica el parche de variants en una copia bajo build. Los ejecutables solo dependen de las fuentes de este árbol y la cadena de herramientas. Las advertencias de enlace RWX corresponden a la imagen de RAM con código y datos juntos.

Para comprobar la lógica del guardado sin conectar el equipo, instala Unicorn 2.1.4 en un entorno virtual de Python. Ejecuta desde la raíz con el compilador ARM en PATH.

~~~sh
python -m pip install unicorn==2.1.4
node tests/run.cjs
~~~

La prueba ejecuta el módulo ARM y simula el controlador NOR. Verifica tres escrituras, interrupciones, datos dañados y el límite de tamaño. No simula la batería, los tiempos reales de escritura ni una partida completa del motor.
Tras compilar v3, ejecuta también `node tests/screens.cjs`. Se prueban 23 cuadros en ARM, incluidos los nueve destinos de nivel y dos estados simulados de alimentación USB.
El mismo comando verifica la secuencia de apagado del SR1130C con cuatro estados iniciales simulados. Compara 16 escrituras y 12 esperas por caso. No mide el consumo ni simula el circuito de alimentación.

### Medidor de batería de la 3.3

La prueba de pantallas también ejecuta `tests/battery.py` sobre el binario ARM. Simula el canal 5 del ADC y la detección de USB. Comprueba que solo se enciendan las columnas 127, 130, 131, 129 y 128 de la página 8, en ese orden. La primera dibuja el contorno. Las otras cuatro activan las barras.

El medidor consulta el sensor aproximadamente una vez por segundo durante el refresco. Usa una escala provisional de 4,39 mV por cuenta y umbrales de 3300, 3500, 3650 y 3840 mV. Tras la primera muestra aplica un filtro con peso de 1/4 para la lectura nueva y un margen de 35 mV para reducir el parpadeo. En la unidad de prueba, las lecturas 861 y 858 dieron tres barras. Falta calibrar la escala con un instrumento externo y caracterizar la descarga completa de la batería Ni-MH. La prueba simulada no valida el circuito analógico ni la carga.

### Empaquetado del episodio shareware

El archivo de entrada predeterminado es `assets/doom1.wad` (4 196 020 bytes). El SHA-256 esperado es `1d7d43be501e67d927e415e0b8f3e29c3bf33075e859721816f652a526cac771`. Se puede pasar una ruta alternativa como segundo argumento a `pack.cjs`. Se aplica la misma comprobación de integridad.

Las versiones permanentes v2 y v3 comprimen todos los datos en bloques independientes de 16 KiB. La demo ram conserva 14 efectos y pone a cero las demás entradas de audio en una copia en memoria para ajustarse al espacio disponible. El archivo de entrada permanece intacto. La variante v3-ram usa los datos ya instalados en el teléfono.
