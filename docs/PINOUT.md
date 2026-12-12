# Pinout efectivo del firmware

Estos son números **GPIO**, no números físicos del conector. Reflejan el ajuste
del montaje reportado en espejo y coinciden con `main.cpp`.

| Función | GPIO |
| --- | --- |
| UP / DOWN / LEFT / RIGHT | 6 / 5 / 4 / 7 |
| A / B / X / Y físicos | 2 / 1 / 0 / 3 |
| L / R | 22 / 21 |
| START / SELECT | 27 / 26 |
| VOL+ / VOL− | 8 / 9 |
| TFT SPI1 SCK / MOSI / MISO | 10 / 11 / 12 |
| TFT CS / DC / RESET | 13 / 14 / 15 |
| microSD CS | 16 |
| MAX98357A SD / DIN / BCLK / LRCLK | 17 / 18 / 19 / 20 |

Pantalla y SD comparten SPI1 y tienen CS independiente. El firmware habilita
pull-ups para entradas y considera pulsación activa en bajo. A/Y permanecen
desactivados: X se remapea a la A virtual. UP/RIGHT tienen exclusión mutua.

El MAX98357A está cableado, pero el audio de juegos no está integrado. Un envío
I2S o indicador en pantalla no confirma que se oiga el parlante. La alimentación
real, masas y salidas del amplificador deben verificarse en el montaje.
