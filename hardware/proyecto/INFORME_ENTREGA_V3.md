# INFORME TÉCNICO DE DISEÑO DE PCB
## CONSOLA RETRO — G3, IND474

### 1. Introducción

El presente documento describe el diseño de la placa de circuito impreso (PCB) desarrollada para el proyecto de una consola retro portátil. Se presentan sus características generales, los componentes que la conforman, la organización de sus conexiones y los criterios utilizados para distribuir y enrutar los elementos electrónicos.

El diseño se realizó utilizando KiCad 10, considerando las dimensiones generales de la placa, la disposición de los módulos electrónicos y la integración de los distintos subsistemas de la consola.

### 2. Descripción general del diseño

La PCB corresponde a una placa de dos capas, con dimensiones nominales de 160 × 90 mm y esquinas redondeadas con un radio de 8 mm.

El diseño integra los circuitos y conexiones necesarios para el funcionamiento de los principales subsistemas de la consola:

- Unidad principal de procesamiento.
- Pantalla TFT táctil.
- Controles de usuario.
- Sistema de audio.
- Alimentación y distribución de energía.
- Conectores e interfaces entre módulos.

La distribución de los componentes se organizó considerando su función, las conexiones eléctricas requeridas y el aprovechamiento del espacio disponible en la placa.

### 3. Componentes principales

**3.1. Unidad principal**

El módulo principal corresponde al Waveshare RP2350-Plus, encargado del procesamiento y control de las funciones de la consola. Desde este módulo se establecen las conexiones con la pantalla, los controles y los demás periféricos.

**3.2. Pantalla**

Se considera un módulo TFT táctil de 2,4 pulgadas, con interfaz SPI y resolución de 240 × 320 píxeles. Su comunicación con la unidad principal utiliza las señales correspondientes a la interfaz SPI y las líneas de control de la pantalla.

**3.3. Sistema de audio**

El sistema de audio contempla un amplificador MAX98357A, basado en comunicación I2S, junto con dos parlantes de 1 W y 8 Ω, de 30 mm de diámetro.

**3.4. Controles**

La placa incorpora los controles destinados a la interacción del usuario con la consola. Se consideran botones para las funciones principales y los controles de volumen, además de los interruptores correspondientes a los gatillos izquierdo y derecho.

Los gatillos utilizan interruptores C&K PTS645VL39-2 LFS.

### 4. Organización de las conexiones

Las conexiones eléctricas se organizaron de acuerdo con las funciones de cada subsistema.

La comunicación entre el módulo principal y la pantalla utiliza señales SPI, incluyendo las líneas de datos y las señales de selección y control correspondientes.

El sistema de audio incorpora las señales necesarias para la comunicación I2S entre el módulo principal y el amplificador MAX98357A.

Los botones y controles se conectan mediante las entradas destinadas a detectar las acciones del usuario. Asimismo, se consideran las líneas de alimentación y tierra necesarias para el funcionamiento de los módulos.

La definición de las conexiones se encuentra documentada en los archivos del proyecto, particularmente en la documentación de conexiones y su archivo CSV asociado.

### 5. Distribución y disposición de componentes

La distribución de los componentes se realizó considerando las dimensiones de la placa y la ubicación funcional de cada elemento.

Se agruparon los controles de volumen en el sector izquierdo de la placa, buscando una disposición coherente con la organización física de una consola portátil.

La ubicación de los conectores y módulos se definió para facilitar la interconexión de los distintos subsistemas y mantener una organización clara de las señales.

La distribución también considera las dimensiones nominales de los módulos y componentes utilizados como referencia para el diseño.

### 6. Diseño y enrutamiento de pistas

El enrutamiento de la PCB se desarrolló utilizando dos capas de cobre, permitiendo distribuir las conexiones entre la cara superior e inferior de la placa.

Se utilizaron pistas de distintos anchos según el tipo de conexión, diferenciando las líneas de señal y las destinadas a alimentación. El diseño incorpora vías para establecer conexiones entre ambas capas.

Los criterios geométricos considerados incluyen:

- Anchos de pista adecuados para las conexiones.
- Separación entre pistas y elementos conductores.
- Ubicación de vías en función de las conexiones requeridas.
- Respeto de las dimensiones de los pads y taladros.
- Organización de las rutas para evitar interferencias geométricas.

### 7. Modificaciones realizadas al diseño

Durante el desarrollo de la PCB se realizaron modificaciones orientadas a mejorar su distribución y geometría.

Entre los cambios incorporados se encuentran:

- Reubicación de vías próximas a los taladros de los conectores y componentes.
- Eliminación de una vía redundante en una conexión SPI.
- Ajustes en el trazado de pistas para reemplazar esquinas de 90° por transiciones de 45°.
- Modificación de algunos recorridos para mantener una geometría más uniforme.
- Reorganización de la serigrafía y actualización de los datos de identificación de la placa.

Estas modificaciones forman parte de la evolución del diseño y de la optimización de su distribución física.

### 8. Identificación y documentación de la PCB

La placa incorpora elementos de serigrafía para identificar sus componentes, conectores y controles. También se actualizaron los datos de identificación del proyecto y del diseño.

La documentación digital se organiza mediante los archivos de KiCad correspondientes al proyecto, incluyendo el esquemático, la PCB y los archivos complementarios utilizados para definir símbolos, huellas, conexiones y componentes.

### 9. Verificación del diseño

El proyecto contempla verificaciones eléctricas y geométricas mediante las herramientas de KiCad.

En una versión anterior del diseño se registraron los siguientes resultados:

| Verificación | Resultado registrado |
|---|---:|
| ERC | 0 errores y 0 advertencias |
| DRC | 0 errores y 0 advertencias |
| Conexiones sin enrutar | 0 |
| Diferencias entre esquemático y PCB | 0 |

Estos resultados corresponden a la versión anterior a las últimas modificaciones geométricas. Por lo tanto, no se presentan como resultados de verificación de la versión modificada.

### 10. Conclusión

El desarrollo de la PCB permitió integrar en una única placa las conexiones y los elementos electrónicos necesarios para la consola retro portátil. La distribución de los componentes, la organización de las señales y el enrutamiento en dos capas constituyen los elementos principales del diseño.

Las modificaciones realizadas permitieron ajustar la ubicación de determinadas vías, mejorar la geometría de las pistas y actualizar la identificación de la placa. De esta manera, se obtuvo una versión del diseño que incorpora los cambios efectuados durante su desarrollo y mantiene documentada la organización eléctrica y física del proyecto.