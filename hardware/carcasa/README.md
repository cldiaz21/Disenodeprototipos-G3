# Carcasa: Fusion 360 y piezas STL

Archivos aportados por el equipo el 12/12/2026. Se conservan íntegros:

- [`proyecto-carcasa.f3d`](proyecto-carcasa.f3d): diseño editable de Fusion 360.
  Descargar y abrir/importar en Fusion 360 para revisar el modelo.
- [`modelos_stl.zip`](modelos_stl.zip): paquete original de mallas.
- [`modelos_stl/`](modelos_stl/): las mismas 14 piezas, extraídas para consulta:
  base, tapa, botones, cruceta, START, SELECT y vástago.

Los STL se pueden abrir en un visor o laminador de impresión 3D. Comprobar unidades,
escala, orientación y encaje antes de imprimir: STL no declara unidades. No se
imponen material, relleno, soportes ni tolerancias sin medir el montaje real.

Se comprobaron integridad del ZIP de STL, correspondencia exacta de ambos archivos
con los originales y estructura de los 14 STL binarios. No se ha abierto el F3D
en Fusion 360 ni se ha validado ensamblaje, imprimibilidad o ajuste con la PCB
como parte de esta subida. La presencia de CAD no equivale a una prueba física.
La carcasa del proyecto se presenta en formato horizontal; el producto se muestra
en vivo durante la exposición.

`INVENTARIO.json` registra nombres, cantidades de triángulos y hashes. Los modelos
se incorporan tal como fueron entregados: no se han rediseñado ni escalado.
