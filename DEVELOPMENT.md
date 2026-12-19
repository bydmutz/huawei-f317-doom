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
