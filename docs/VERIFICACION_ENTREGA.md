# Verificación de entrega · 12/12/2026

Se recompiló el sketch incluido con Arduino CLI 1.2.0, Arduino-Pico 6.4.0,
Adafruit GFX 1.13.0, BusIO 1.17.4 e ILI9341 1.7.0; configuración
`rp2040:rp2040:waveshare_rp2350_plus:freq=150`. La compilación finalizó con código 0.

El UF2 recompilado tiene 427.008 bytes y coincide **byte por byte** con el UF2
incluido del desarrollo. SHA256:
`6c2404e8caa89b3b090f87f2672c8f505c26c0401c5f9d28cf88297be112b1e8`.

El `static_assert` de `direction_priority.h` se evalúa durante esa compilación:
comprueba la exclusión UP/RIGHT y la conservación de la primera dirección.
La demo original se regeneró y coincidió con su ROM y cabecera integradas.
Se comprobaron estructura UF2, enlaces Markdown propios y checksums de entrega.
El ZIP STEVE_ACTUAL se conserva idéntico al archivo recibido y pasó la prueba
de integridad ZIP. No se ejecutaron sus scripts ni se rehicieron ERC/DRC.

No se cargó firmware nuevo a la consola ni se realizaron pruebas físicas nuevas
o con usuarios como parte de esta publicación. Los controles y el audio conservan
las limitaciones descritas en el README. Compilar no certifica esas funciones.
