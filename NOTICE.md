# Procedencia del código

Este repositorio adapta el motor y sus controladores a una unidad Huawei F317. Se conserva el texto [GPL v2](LICENSE) del repositorio de id Software. Las partes de terceros mantienen sus avisos. Las modificaciones del proyecto al motor se ofrecen bajo GPL v2.

| Componente | Procedencia y cambios |
|---|---|
| src/doom_src | [id Software, linuxdoom-1.10](https://github.com/id-Software/DOOM/tree/a77dfb96cb91780ca334d0d4cfd86957558007e0/linuxdoom-1.10), con el parche de FPDoom y cambios para vista monocroma, menús, entrada, audio y partidas. |
| src/fpdoom y src/sdboot | [FPDoom de Ilya Kurdyukov](https://github.com/ilyakurdyukov/fpdoom/tree/0311a6d5166a94066463ce65bad0d214daa394ed). [Unlicense](licenses/FPDoom.txt). Se adaptaron la pantalla por GPIO, la entrada, el arranque y la lectura del WAD. |
| src/fpdoom/sfc.h y nor_ops.inc | [spreadtrum_flash](https://github.com/ilyakurdyukov/spreadtrum_flash/tree/3d0582579f3521f35a4937b2e871312e4dd6c308/custom_fdl) con límites de espera para la memoria NOR. [Unlicense](licenses/spreadtrum_flash.txt). |
| src/fpdoom/puff.c y puff.h | [puff de Mark Adler, zlib 1.3.1](https://github.com/madler/zlib/tree/v1.3.1/contrib/puff), con adaptación de los saltos para GCC sin sistema operativo. [Licencia](src/fpdoom/puff.h). |
| Audio y referencias de energía | [B310E-OS](https://github.com/Flee-Time/SM-B310E), [licencia MIT](licenses/B310E-OS.txt) y referencias de Rockbox con sus avisos GPL. Se adaptó la reproducción al F317 y se consultó la implementación del ADC del B310E para el medidor de batería. |

El archivo WAD, las herramientas externas y los datos de los equipos no forman parte de esta distribución.
