# Arquitectura y decisiones

- Núcleo 0: emulación, navegación, ROM/partidas y control de modos.
- Núcleo 1: envío de imagen a pantalla. Un temporizador muestrea las entradas
  cada 1 ms, independientemente del bucle de navegación o emulación.
- Framebuffer RGB565 con transferencia de propiedad atómica entre núcleos.
- Bloque fijo de 192 KiB compartido por la caché de bancos de ROM y el lienzo del
  menú de 320 × 240; se usa para tareas distintas en modos distintos.
- ROMs grandes leídas desde SD con caché de bancos; RAM de cartucho separada.
- Comparación de 180 regiones nativas de 16 × 8; se envían regiones modificadas.
- El primer cuadro de un juego se dibuja completo. Escalado 160 × 144 a 320 × 240.
- SPI compartido protegido con mutex: arranque de panel 8 MHz, transferencias de
  pantalla 24 MHz; acceso SD 12 MHz. CPU configurada a 150 MHz.
- Filtro de 15 ms en botones sin cruce; UP/RIGHT conservan 120/60 ms y una máquina
  de estados excluyente. El filtro no puede distinguir dos contactos unidos.
- Inicio con una tarjeta visible: Botones o Biblioteca, navegación lateral.

## Cambios del desarrollo

Se reemplazó la reserva dinámica grande por almacenamiento fijo compartido; se
separó el renderizado de la emulación y se redujo el tráfico de pantalla; se
desactivaron A/Y persistentes y se dejó X como A; se eliminó el pitido automático
de X en diagnóstico para evitar bloquear la lectura. UP/RIGHT perdieron su
diagonal como mitigación del cruce. No se presenta como una reparación física.
