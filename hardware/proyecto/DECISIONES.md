# Decisiones del borrador v3 — 2026-10-26

Autorización: `TAREA_CODEX_KICAD_CORREGIDA.txt` y autorización de renombrado del alumno. Fuentes nuevas prevalecen sobre las revisiones anteriores. Respaldo íntegro `respaldo-v2` = `b473cdbe1df1b3c4ed4fd5377a8389b1b198a254`, integridad Git comprobada; limpieza separada en `7df6bf4`. Ningún script histórico de generación/ruteo fue ejecutado.

| ID | Decisión | Fuente/confianza | Si es incorrecta |
|---|---|---|---|
| D1 | Interruptor fuera de PCB, en cable de batería; 3V3_EN NC | Default de 02_CONEXIONES | Revisar cableado externo |
| D2 | Un parlante 8 Ω/1 W | Default de 02_CONEXIONES | Revisar carga y límite software, sin pistas de parlante |
| D3 | C1 220 µF/≥6,3 V, CP_Radial_D6.3mm_P2.50mm | Default; huella provisional, diámetro/altura reales pendientes | Cambiar huella y espacio antes de fabricar |
| D4 | Select (63,72), Start (96,72), Vol+ (32,76), Vol− (18,76), centros en mm | Propuesta de diseño autorizada | Revisar ergonomía y carcasa |
| D5 | J5 CS/MOSI/MISO/SCK pines 1–4 | Default; orden físico del módulo pendiente | Cablear por nombre; revisar PCB si se exige correspondencia directa |

Contorno de estudio 160 × 90 mm, R8: pantalla nominal y rombos con reserva Ø10 dejan una franja inferior para servicio. Pantalla centro (80;33,36), envolvente (41,41;12)..(118,59;54,72). Posición del área activa NO confirmada: no se dibuja una ventana activa falsa. J3 x122, J5 x38 en extremos opuestos. Las conexiones por Dupont evitan asumir offsets exactos de los pines de pantalla.

MOD1 posterior centrado x80, orientación USB nominal hacia arriba: J1.1 (88,89;2) giro180; J2.1 (71,11;50,26) giro0. Las filas tienen 17,78 mm nominales y numeración opuesta según 01_DIMENSIONES. Envolvente comercial 51×21, relación cuerpo/pines centrada provisionalmente; confianza baja en offsets exactos, USB y BAT pendientes. Si falla, mover par y rerutear antes de fabricar. No se añaden agujeros del módulo.

U1 posterior mediante socket oficial 1×7 de paso2,54; contorno aproximado 19,4×17,8 solo referencia de anuncio/equivalente. Offset real de fila al borde, agujeros, borne y alturas PENDIENTES; la envolvente de estudio no afirma esos datos. C1 junto a VIN. BAT1 y SPK1 solo reservas de carcasa, no componentes eléctricos en PCB; el apilado Z no está validado.

Símbolos genéricos oficiales representan interfaces pasivas J1/J2/U1/J3/J5, no simulan los circuitos internos de módulos. MOD1 figura en BOM y serigrafía/reserva de dibujo, conectado mediante J1/J2. ERC verifica la portadora, no garantiza capacidad de regulador ni comportamiento de módulos. GAIN, táctil y pines de módulo NC corresponden exclusivamente a la fuente; no se añaden NC para ocultar errores.

J5 usa el header oficial 1×4 en lugar de recortar una huella local: no se inventa geometría; debe revisarse su anillo anular frente al objetivo manual 0,40 mm. Las otras huellas se copian de bibliotecas oficiales/locales; ajuste físico pendiente.

No se aplican recomendaciones opcionales R1/R2 (puente MISO ni pull-up táctil) sin autorización. Revisar liberación de MISO y selección de tensión de pantalla en prototipo. Límites de audio por software y consumo medido pendientes.

BOM/netlist operativas en `proyecto/`; copias raíz sincronizadas en esta entrega. DECISIONES raíz y especificación de documentación remiten a las fuentes vigentes. Documentos históricos conservados son antecedentes v2, recuperables también por tag. Ver resultados reales nuevos antes de aceptar cualquier recuento.

## Ajustes de implementación y límites físicos

- J3 quedó en x=120 mm y J5 en x=40 mm para separar patios y pads de los botones; J3 pin1 y=15, J5 pin1 y=30. U1 pin1=(112;62), C1 pad1=(114;69), ambos Bottom. Estas son coordenadas de diseño, no cotas del ejemplar real.
- J5 y U1 usan huellas locales Header_1x4_Pad1p90 y Socket_1x7_Pad1p90: cuerpo/patio oficiales, pads reutilizados del diseño local 1,90/1,00 mm (anillo 0,45 mm). Fuentes y reproducción en scripts/huellas_v3.py. Sustituye la elección oficial inicial de anillo 0,35 mm.
- MOD1 sí figura explícitamente como símbolo de interfaz oficial de 40 contactos, fuera de PCB, conectado a las mismas redes que J1/J2; no representa ni modifica su circuito interno. El montaje eléctrico sobre la portadora corresponde exclusivamente a J1/J2.
- La reserva de batería bajo Select se solapa en proyección con terminales THT: requiere separación vertical y aislamiento en carcasa, sin altura inventada. Si no existe esa holgura, mover batería o Select y volver a verificar. Las reservas de dibujo no validan montabilidad.
- En Top se reserva el interior de MOD1 sin pistas por ser el lado de soldadura de los sockets Bottom. Las salidas de sockets hacia fuera se trazan primero para mantener accesibilidad al rutear.
- Respaldo adicional independiente archivo_v2/respaldo-v2.bundle: git bundle verify confirma historial completo y referencia respaldo-v2. Respaldo externo del alumno intacto.

## Revisión de colocación para cerrar PCB

- Sustituye D4 inicial: Start SW12 centro (83;72) mm. Select permanece (63;72). Se libera la zona de C1 y sus terminales; las tapas conservan separación.
- C1 pad1=(97;67), U1 VIN pad7=(96,76;62), separación nominal 5,01 mm. Se reemplaza la colocación anterior que dejaba el capacitor demasiado lejos de VIN.
- Reserva U1 aproximada x=95..114,4/y=44,2..62 en User.Drawings; es una posición de estudio, no offset medido entre fila y cuerpo. El router reserva Top x=95,5..114/y=44..60,4 y saca pistas hacia abajo desde la fila. Si el módulo real ocupa otro lado o tamaño, revisar montaje y ruteo.
- Salidas previas de U1 y sockets preservan acceso antes del ruteo global. El router compara dos órdenes y reporta su longitud con la cota euclídea de conexiones; no se afirma optimalidad global ni número mínimo absoluto de vías.

## Cierre de verificación v3

- C1 definitivo en (97;67,2), separando su patio del socket U1 sin perder separación de cobre. Distancia entre pads C1.VIN y U1.VIN: 5,21 mm. GND local rodea AUDIO_SD y conecta al capacitor, sin cruces.
- Los extremos virtuales de salidas que llegaban por Bottom requieren vías físicas: el acabado las añade solo si no existe ya una vía/pad; no se confunden puntos coincidentes de distinta capa con una conexión.
- Filtros de conectores en biblioteca local Consola_V3, derivada de Connector_Generic oficial: solo metadatos de huellas adaptados; geometría/pines cotejados exactamente por el generador. Se abandonó el intento de usar ki_fp_filters por instancia porque KiCad lo trata como campo y no como filtro.
- Resultado final real en verificacion/verificar_final_v3.txt: ERC 0 errores/0 avisos; DRC 0 errores/0 avisos; sin conectar 0; paridad 0. Sin exclusiones. 1520 segmentos, 82 vías 0,60/0,30, longitud 3514,980 mm; 3V3 a0,50; anillo THT mínimo0,40.
- Se revisaron los renders Top/Bottom. Solo muestran los elementos con modelo disponible (no validan Waveshare/LCD/audio reales). Reserva de batería se solapa con Select y Start: altura/aislamiento pendientes, sin inventarlos.
- No se afirma ruteo de longitud o vías globalmente mínimo. La solución completa y la alternativa se comparan en ruteo_v3.json; el acabado y mediciones finales se distinguen del router.
- Revisión física, GUI, impresión1:1 y ensayo funcional siguen pendientes del alumno. No se genera fabricación.


## Gatillos L/R posteriores (2026-10-26)

SW9/L y SW10/R utilizan C&K PTS645VL39-2 LFS con huella oficial KiCad intacta, B.Cu a 180 grados, origen (22,25;6,75)/(142,25;6,75) mm y accionamiento hacia -Y. Se conservan /BTN_L, /BTN_R y GND y los otros 22 componentes. Solo se adapta el ruteo local L/R y el tramo SCK ocupado por el anclaje de SW10. ERC/DRC 0 errores y 0 avisos, sin enrutar 0 y paridad 0; resultados y diferencias nominales de taladros/fijaciones en [informe L/R](verificacion/gatillos_LR_20261026/INFORME.md). Este resultado sustituye las cifras anteriores para la placa actual. Carcasa e insercion real pendientes. Sin fabricacion.
