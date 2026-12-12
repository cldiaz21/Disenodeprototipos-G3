# Hardware recibido: STEVE_ACTUAL

Se conserva el ZIP original, sin modificaciones, en
[`originales/STEVE_ACTUAL.zip`](originales/STEVE_ACTUAL.zip). Incluye el historial,
variantes y respaldos tal como los entregó el equipo. SHA256 y lista de extracción:
[`IMPORTACION.json`](IMPORTACION.json).

## Acceso directo para revisión universitaria

- Abrir [`proyecto/CONSOLA_RETRO_BORRADOR.kicad_pro`](proyecto/CONSOLA_RETRO_BORRADOR.kicad_pro)
  con KiCad compatible (el informe indica KiCad 10).
- Esquemático: `.kicad_sch`; PCB: `.kicad_pcb` en la misma carpeta.
- Se conservan biblioteca de símbolos, huellas locales y tablas de bibliotecas.
- BOM, netlists, informe técnico y decisiones: en `proyecto/`.
- Gerbers y taladros **recibidos**: en `fabricacion/gerbers/`.
- Reportes y vistas históricas: en `proyecto/verificacion/`.

La extracción de acceso directo omite cachés, bloqueo, preferencias de sesión y
variantes anidadas para facilitar la navegación. El ZIP original las conserva.
No se ejecutaron scripts contenidos en el ZIP ni se cambió el diseño de placa.

## Alcance y diferencias que deben explicarse

Los archivos recibidos son evidencia de diseño, no una certificación de la placa
montada. El informe describe una PCB nominal de 160 × 90 mm, dos capas y pantalla
de 2,4 pulgadas; no son medidas nuevas del producto físico o de su carcasa.
El mismo informe contempla dos parlantes, mientras que el montaje reportado por
el equipo utiliza uno. El pinout efectivo está en `../../docs/PINOUT.md` desde
`proyecto/`; la documentación principal del firmware prevalece para programar
esta versión de la consola ajustada en espejo.

**Los reportes del ZIP contienen estados de distintas revisiones**: un resumen
registra ERC/DRC con cero errores, pero `fabricacion/NO_GENERADA.md` conserva una
advertencia de fabricación bloqueada y las huellas dicen NO FABRICAR. Además
hay Gerbers exportados. Se conservan todos sin resolver esa contradicción por
suposición. No se afirma que estos Gerbers correspondan a la última placa física
ni que el diseño esté validado para una nueva fabricación. Contrastar revisión,
netlist, montaje y pinout antes de reutilizarlo. El manifiesto informa coincidencia
de hashes de los reportes y cualquier referencia a hoja ausente.

El ZIP STEVE_ACTUAL no contiene CAD de carcasa. Posteriormente el equipo aportó
[`carcasa/proyecto-carcasa.f3d`](carcasa/proyecto-carcasa.f3d) y
[`carcasa/modelos_stl.zip`](carcasa/modelos_stl.zip), disponibles también como
14 STL extraídos. Ver [carcasa/README.md](carcasa/README.md). No se ha realizado
una validación nueva de encaje o impresión como parte de la publicación.
