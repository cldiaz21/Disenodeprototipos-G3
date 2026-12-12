# Consola portátil retro horizontal · Grupo 3

**Diseño de Prototipos · IND474 · Universidad Adolfo Ibáñez**  
Valentina Cerda · Claudio Díaz · Cristóbal Salgado · Ignacio Vidal

Entrega técnica del proyecto: código fuente del emulador integrado, firmware UF2,
demo original, instrucciones y documentación. Versión de entrega: 12/12/2026.

## 1. Qué construimos

Una consola de controles físicos en formato horizontal, con pantalla al centro,
PCB fabricada y biblioteca en microSD. Utiliza **Waveshare RP2350-Plus**, no una
Raspberry Pi con Linux. El firmware corre directamente en el microcontrolador.
El núcleo actual emula **Game Boy y Game Boy Color**. **GBA no está implementado**.

El aporte del equipo es la integración con la PCB y sus pines, la interfaz,
biblioteca, diagnóstico, escalado, caché de ROM y ajustes de controles. El núcleo
es de terceros: PicoPeanutGB/Peanut-GB, con sus créditos y licencia conservados.

## 2. Usuario y propósito de diseño

Perfil propuesto: personas de 18–40 años interesadas en juegos retro, capaces de
descargar y descomprimir archivos, y preparar una microSD desde un computador.
Buscan controles físicos y administrar una biblioteca propia, incluido contenido
gratuito autorizado, como demos y homebrew. Es una hipótesis de reclutamiento;
no es una estadística ni un resultado de entrevistas.

El interés por GBA es un objetivo de evolución. La compatibilidad demostrable
actual es GB/GBC. El formato horizontal distribuye los controles entre ambos
pulgares; el alcance, lectura y agarre aún requieren validación con personas.

## 3. Estado real del prototipo

| Función | Estado y límites |
| --- | --- |
| Inicio | Carrusel horizontal: Botones y Biblioteca |
| Diagnóstico | Entradas y temperatura interna del MCU; no mide la carcasa completa |
| Biblioteca | Hasta 32 archivos `.gbc` en `/roms/gbc`; sin ZIP/RAR ni `.gba` |
| Emulación | GB/GBC mediante PicoPeanutGB; comportamiento variable por juego |
| Imagen | ILI9341 320 × 240, escalada desde 160 × 144 |
| Controles | X = A del juego, B = B; A/Y físicos desactivados |
| Direcciones | UP/RIGHT excluyentes; se pierde esa diagonal por el cruce de entradas |
| Partidas | RAM del cartucho en `.sav`, si el juego la usa; no son savestates |
| Alimentación | USB, sin batería en esta versión |
| Audio | MAX98357A conectado; audio de juegos pendiente, sin sonido físico validado |
| GBA | Fuera del alcance implementado |
| Carcasa | Diseño Fusion 360 y 14 STL adjuntos; encaje y agarre por validar |
| Usuarios | No hay pruebas externas registradas |

Los filtros y remapeos son mitigaciones: no reparan un puente o fallo de hardware.
Los ensayos históricos cercanos a 60 FPS **emulados** no equivalen a 60 FPS físicos
de pantalla ni garantizan una partida sostenida. Ver [validación](docs/VALIDACION.md).

## 4. Descargar y cargar en la consola

1. En GitHub: **Code → Download ZIP**; descomprimir.
2. Mantener **BOOTSEL** al conectar USB de datos a la RP2350.
3. Copiar [`ConsolaColorExperimental.uf2`](firmware/bin/ConsolaColorExperimental.uf2)
   a la unidad RP2350 que aparece. La placa se reinicia automáticamente.
4. Con la consola apagada, copiar el **contenido** de [`sd/`](sd/) a la raíz de una
   microSD FAT32. Debe quedar `/roms/gbc/PruebaColor.gbc`.
5. Encender por USB y abrir Biblioteca con X o START.

El UF2 se instala en la placa, **no en la SD**. Sustituye el programa anterior.
El binario incluido es el último UF2 local del desarrollo. Se recompiló para
esta entrega y se obtuvo exactamente el mismo archivo; no se ha reprogramado
la consola como parte de esta publicación. Ver [verificación](docs/VERIFICACION_ENTREGA.md). La demo original de franjas también está
integrada: en Inicio, pulsar SELECT permite probar color sin microSD.

## 5. Uso y controles

| Pantalla | Controles |
| --- | --- |
| Inicio | LEFT/RIGHT selecciona Botones o Biblioteca; X/START abre |
| Botones | Observar entradas; mantener SELECT un segundo para volver a Inicio |
| Biblioteca | UP/DOWN elige; X/START muestra controles; B/SELECT vuelve a Inicio |
| Controles previos al juego | X/START carga; B regresa; SELECT abre diagnóstico |
| Juego | X = A; B = B; START/SELECT conservan la función del juego |
| Salir de juego/demo | Mantener START + SELECT aproximadamente un segundo |

En UP/RIGHT se conserva la primera dirección mientras siga activa; empate inicial
favorece RIGHT. Las combinaciones de dirección con acción siguen habilitadas.
Los botones físicos A e Y están desactivados; L/R no sustituyen direcciones.

Las partidas GBC se guardan como `nombre.gbc.sav` aproximadamente cada 30 segundos
si hay cambios y al salir. El reloj del cartucho no conserva la hora entre
reinicios. No retirar la microSD con el equipo encendido. Más detalles en [USO](docs/USO.md).

## 6. Cómo compilar

Se utiliza **Arduino CLI / Arduino IDE + Arduino-Pico**, que incluye Pico SDK.
No es un proyecto CMake independiente. Abrir el sketch
[`ConsolaColorExperimental.ino`](firmware/ConsolaColorExperimental/ConsolaColorExperimental.ino);
la implementación está en `main.cpp` para evitar prototipos automáticos de Arduino.

Entorno local de referencia: Arduino-Pico **6.4.0**, Adafruit GFX **1.13.0**,
Adafruit ILI9341 **1.7.0** y Adafruit BusIO **1.17.4**. El core aporta SPI, SD e I2S.

```powershell
arduino-cli core update-index --additional-urls https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json
arduino-cli core install rp2040:rp2040@6.4.0 --additional-urls https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json
arduino-cli lib install "Adafruit BusIO@1.17.4" "Adafruit GFX Library@1.13.0" "Adafruit ILI9341@1.7.0"
arduino-cli compile --fqbn rp2040:rp2040:waveshare_rp2350_plus:freq=150 --build-property build.warn_data_percentage=75 --output-dir build firmware/ConsolaColorExperimental
```

Alternativa con dependencias instaladas: `./tools/compilar.ps1`. El resultado nuevo
queda en `build/`; no sustituye por sí solo el UF2 histórico incluido. Ver
[COMPILAR](docs/COMPILAR.md) y las versiones/hash en [PROVENANCE.json](docs/PROVENANCE.json).

## 7. Arquitectura y conexiones

Núcleo 0: emulación, modos, ROM y partidas. Núcleo 1: transferencia de pantalla.
Un temporizador muestrea botones cada 1 ms. La caché de ROM y el menú comparten
un bloque fijo de 192 KiB en modos distintos. Un framebuffer RGB565 se transfiere
entre núcleos con control atómico. Se comparan 180 regiones y se actualizan las
modificadas para reducir tráfico SPI. El primer cuadro se dibuja completo.

| Conexión | GPIO efectivos |
| --- | --- |
| UP / DOWN / LEFT / RIGHT | 6 / 5 / 4 / 7 |
| A / B / X / Y físicos | 2 / 1 / 0 / 3 |
| L / R; START / SELECT | 22 / 21; 27 / 26 |
| VOL+ / VOL− | 8 / 9 |
| SPI1 SCK / MOSI / MISO | 10 / 11 / 12 |
| TFT CS / DC / RESET | 13 / 14 / 15 |
| SD CS | 16 |
| Audio SD / DIN / BCLK / LRCLK | 17 / 18 / 19 / 20 |

Son números GPIO, no posiciones físicas. El mapa refleja el ajuste del montaje
reportado en espejo. Pantalla y SD comparten bus con CS independiente y mutex.
CPU: 150 MHz; panel: arranque a 8 MHz y transferencias a 24 MHz; SD: 12 MHz.
Ver [PINOUT](docs/PINOUT.md) y [ARQUITECTURA](docs/ARQUITECTURA.md).

## 8. Presupuesto y aportes

Estimación en **CLP**, con referencias consultadas el **10/12/2026**; no corresponde
a boletas ni precio de venta. UAI aporta placa, PCB y pulsadores: $0 de desembolso
para el grupo, aunque esos componentes tienen valor económico.

| Componente | Estimación a cargo del equipo |
| --- | ---: |
| Waveshare RP2350-Plus | $0 · aporte UAI |
| Pantalla ILI9341 equivalente comercial | $17.990 |
| PCB | $0 · aporte UAI |
| microSD 32 GB | $4.785 |
| MAX98357 + pack de 2 parlantes | $20.590 |
| Pulsadores | $0 · aporte UAI |
| Interruptor mini | $1.490 |
| Provisión carcasa y consumibles | $7.000 |
| **Suma** | **$51.855 ≈ $52.000** |
| **Con reserva de 20 %, redondeado** | **≈ $63.000** |

Batería excluida; trabajo propio sin remuneración imputada. No incluye envíos,
herramientas ni energía de impresión. Los $7.000 son una provisión con supuesto
de 150 g de PLA; no son peso medido ni cotización de carcasa fabricada. El precio
de pantalla corresponde a un ILI9341 de 2,4 pulgadas equivalente, no confirma
el tamaño del módulo instalado. Se presupuestó el pack completo de parlantes.
Fuentes y cálculo: [COSTOS](docs/COSTOS.md).

## 9. Presentación universitaria y validación

La exposición utiliza el producto en vivo. La pauta de referencia contempla diez
minutos de presentación/demo, tres de preguntas y dos de retroalimentación.
El [guion y protocolo de demo](docs/PRESENTACION.md) separa lo implementado de lo
propuesto. Se mantienen como pendientes las mediciones físicas y pruebas reales;
se adjuntan los modelos de carcasa; sus resultados de impresión y encaje requieren prueba física.

Antes de presentar: repetir arranque y navegación tres veces, jugar varios minutos,
comprobar 20 acciones con X y 60 segundos en reposo sin entradas falsas. Probar
con cinco personas del perfil: tomar, encender, seleccionar y jugar un minuto;
registrar tiempo, errores, ayuda y cambios aplicados. Ver [VALIDACION](docs/VALIDACION.md).

- [Presentación en Canva](https://www.canva.com/design/DAHdXP7P9TQ/n6_6XzXS6MQMKGhg9t0tkA/edit)
- [Pauta IND474](https://pitch.com/v/xnwghp)

### Modelos de carcasa

- [Diseño editable Fusion 360](hardware/carcasa/proyecto-carcasa.f3d)
- [Paquete original de 14 STL](hardware/carcasa/modelos_stl.zip)
- [Piezas STL y guía de revisión](hardware/carcasa/README.md)

Los archivos están incorporados sin cambios; no se afirma una validación nueva
de ajuste, impresión o agarre.

## 10. Organización y autoría

```text
hardware/                          KiCad, Gerbers, F3D, STL y archivos originales
firmware/ConsolaColorExperimental/   Código completo y núcleo de emulación
firmware/bin/                      UF2 del desarrollo
sd/roms/gbc/                       Demo original PruebaColor
tools/                             Compilación y generador de demo
docs/                              Manual, pinout, arquitectura, presupuesto y exposición
licenses/                          Licencias y avisos de terceros
SHA256SUMS.txt                     Integridad de los archivos de entrega
```

No se incluyen juegos comerciales, partidas personales, copias antiguas ni el
toolchain completo. El archivo aportado `STEVE_ACTUAL.zip` se conserva íntegro en
[`hardware/originales/`](hardware/originales/STEVE_ACTUAL.zip). Se extraen para consulta
KiCad, BOM, decisiones, reportes y Gerbers en [`hardware/`](hardware/README.md).
Los documentos contienen estados históricos contradictorios: no se afirma una
validación nueva ni equivalencia con el montaje ajustado. Ese ZIP no contiene CAD de carcasa; el equipo lo aportó por separado y está en
[`hardware/carcasa/`](hardware/carcasa/README.md), con el F3D y el ZIP original de 14 STL.
Las ilustraciones de la presentación no sustituyen archivos de fabricación.

El núcleo mantiene su MIT y créditos originales. El equipo no se atribuye su
autoría. Las bibliotecas conservan sus avisos; ver [THIRD_PARTY](THIRD_PARTY.md).
No se impone una licencia general nueva al código original del equipo.
