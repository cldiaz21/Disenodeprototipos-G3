# Compilar el firmware

Se usa **Arduino-Pico de Earle Philhower**, que incluye Pico SDK. No es un
proyecto CMake independiente. Abrir `firmware/ConsolaColorExperimental/ConsolaColorExperimental.ino`
en Arduino IDE o usar Arduino CLI. El código está en `main.cpp` para evitar
los prototipos automáticos del preprocesador de sketches.

## Versiones del entorno local de referencia

| Dependencia | Versión |
| --- | --- |
| Arduino-Pico (`rp2040:rp2040`) | 6.4.0 |
| Adafruit GFX Library | 1.13.0 |
| Adafruit ILI9341 | 1.7.0 |
| Adafruit BusIO | 1.17.4 |

La biblioteca ILI9341 declara otras dependencias de touch; Arduino CLI puede
instalarlas aunque no se usan en el programa. SPI, SD e I2S se toman del core.

Índice de placas:
`https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json`

## Arduino CLI

```powershell
arduino-cli core update-index --additional-urls https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json
arduino-cli core install rp2040:rp2040@6.4.0 --additional-urls https://github.com/earlephilhower/arduino-pico/releases/download/global/package_rp2040_index.json
arduino-cli lib install "Adafruit BusIO@1.17.4" "Adafruit GFX Library@1.13.0" "Adafruit ILI9341@1.7.0"
arduino-cli compile --fqbn rp2040:rp2040:waveshare_rp2350_plus:freq=150 --build-property build.warn_data_percentage=75 --output-dir build firmware/ConsolaColorExperimental
```

También se incluye `tools/compilar.ps1`, que compila con dependencias ya instaladas.
No instala ni carga firmware por sí mismo. El resultado nuevo queda en `build/`;
no sobrescribe automáticamente el UF2 histórico de `firmware/bin/`.

Para regenerar únicamente la demo original: `python tools/crear_prueba_color.py`.
El generador escribe `color_demo.h` y `sd/roms/gbc/PruebaColor.gbc`.
