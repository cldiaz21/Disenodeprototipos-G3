# Exposición de diez minutos con producto en vivo

Las diapositivas 21–22 son anexos para preguntas. No se necesitan fotos del producto
para este recorrido. No prometer funciones que no se pueden demostrar.

| Diapositiva | Tiempo | Mensaje oral |
| --- | --- | --- |
| 1 Portada | 0:00–0:15 | Somos el grupo 3. Consola horizontal GB/GBC, PCB propia y microSD. |
| 2 Recorrido | 0:15–0:25 | Usuario, concepto, integración, estado y demostración. |
| 3 Usuario | 0:25–1:00 | Perfil propuesto de 18–40 años con autonomía digital; GBA es objetivo, no compatibilidad actual. |
| 4 Referentes | 1:00–1:20 | PicoSystem/Pico-GB orientan la integración; adaptación actual de PicoPeanutGB. |
| 5 Proceso | 1:20–1:40 | Necesidad de controles físicos y biblioteca; hardware y firmware la implementan. |
| 6 Concepto | 1:40–2:05 | Elegimos horizontal: pantalla central, controles laterales y dos manos; agarre por validar. |
| 7 Cifras | 2:05–2:25 | 320×240, dos núcleos a 150 MHz, microSD y ensayos de FPS emulados. |
| 8 Decisiones | 2:25–2:55 | Separación de núcleos, escalado y propuesta de bandeja/tapa; alimentación USB. |
| 9 Arquitectura | 2:55–3:20 | GPIO, SPI compartido con CS, I2S conectado pero audio pendiente. |
| 10 Costos | 3:20–3:45 | $52.000 estimados del equipo, aporte UAI; $63.000 con reserva. |
| 11 PCB | 3:45–4:30 | Mostrar la placa en vivo; orientación en espejo y remapeo; límites eléctricos. |
| 12 Carcasa | 4:30–5:15 | Formato horizontal, CAD Fusion 360 y 14 STL adjuntos; explicar acceso USB/SD y mantenimiento, sin inventar pruebas de encaje. |
| 13 Firmware | 5:15–5:45 | Menú, microSD, caché compartida, X→A, A/Y desactivados, UP/RIGHT excluyentes. |
| 14 Código | 5:45–6:10 | Leer/filtrar, emular, publicar cuadro, transferir regiones y guardar RAM. |
| 15 Funcionalidad | 6:10–6:40 | Resultados históricos frente a pruebas pendientes; no confundir FPS con fluidez validada. |
| 16 Usuarios | 6:40–7:25 | Protocolo futuro de cinco personas; todavía no hay resultados externos. |
| 17 Plan | 7:25–7:40 | Cronograma inicial; integración extendida por botones, memoria y pantalla. |
| 18 Reflexión | 7:40–8:05 | Integrar un emulador exige comprobar controles, memoria y pantalla durante uso sostenido. |
| 19 Demo | 8:05–9:45 | Recorrido de la tabla siguiente. |
| 20 Cierre | 9:45–10:00 | Base funcional GB/GBC y límites identificados; preguntas. |

## Demostración (1 min 40 s)

| Tiempo | Acción y explicación |
| --- | --- |
| 8:05–8:20 | Mostrar Inicio y navegación lateral; X/START abre. |
| 8:20–8:40 | Abrir Botones y mostrar reposo y acciones. Mantener SELECT un segundo para volver a Inicio. |
| 8:40–9:00 | Biblioteca, elegir el juego ensayado, confirmar controles y cargar. |
| 9:00–9:30 | Movimiento y acciones con X/B. Describir solo lo observado. |
| 9:30–9:45 | START+SELECT un segundo vuelve a biblioteca; cerrar explicando límites. |

Ensayar el mismo recorrido antes de exponer. Si una entrada falla, indicarlo sin
dedicar el resto del tiempo a reinicios. No anunciar audio audible, GBA ni diagonal
UP/RIGHT. Una demo original de color integrada permite comprobar imagen sin SD.
