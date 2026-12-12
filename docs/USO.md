# Instalación y uso

## Cargar el firmware

1. Apagar/desconectar la consola y conservar copia de cualquier partida existente.
2. Mantener BOOTSEL mientras se conecta un cable USB de datos; soltarlo cuando
   aparezca la unidad de arranque RP2350.
3. Copiar `firmware/bin/ConsolaColorExperimental.uf2` a esa unidad. El reinicio es automático.

El UF2 se instala en la placa, **no en la microSD**. Se reemplaza el programa
existente de la placa. Este paquete no cambia el cableado ni repara cortos.

## Preparar la tarjeta

Usar una microSD FAT32; apagar antes de insertar o retirar. Copiar `sd/` a la raíz:
`/roms/gbc/PruebaColor.gbc`. Se conserva la estructura; no copiar la carpeta `sd`
como nivel adicional. El explorador de esta versión enumera hasta 32 archivos
con extensión `.gbc`, sin recorrer subcarpetas. Aunque el núcleo soporta GB/GBC,
la biblioteca actual está centrada en `.gbc`. No admite `.gba`, ZIP ni RAR.

La demo de franjas es original y no necesita archivos de juegos comerciales.
Desde Inicio también se puede iniciar la demo integrada pulsando SELECT, sin SD.

## Controles

| Contexto | Acción |
| --- | --- |
| Inicio | LEFT/RIGHT cambia entre Botones y Biblioteca; X o START abre |
| Biblioteca | UP/DOWN selecciona; X o START continúa a controles/carga |
| Juego | X = A, B = B; direcciones, START y SELECT del juego |
| Salir del juego/demo | Mantener START + SELECT aproximadamente un segundo |
| A/Y físicos | Desactivados en esta versión |
| UP/RIGHT | Solo una a la vez; primera activa se mantiene; empate inicial favorece RIGHT |

Las combinaciones dirección + acción siguen disponibles. L/R no sustituyen
direcciones. El guardado almacena RAM de cartucho, no un savestate: para GBC usa
`nombre.gbc.sav`, aproximadamente cada 30 s si hay cambios y al salir. Depende
del juego; el reloj del cartucho no conserva la hora entre reinicios.

La pantalla de botones muestra el diagnóstico del MCU, no una medida de la
temperatura de toda la carcasa. El audio de juego no está implementado.
