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
