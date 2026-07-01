# Reservorio Inteligente - Resumen del Proyecto

## Descripcion general

El proyecto es un sistema de telemetria para un reservorio con forma de torre hiperbolica. Usa un Arduino Mega con un sensor ultrasonico HC-SR04 para medir la distancia desde el sensor hasta la superficie del agua. Con esa distancia se calcula la altura del agua, el volumen, el porcentaje de llenado, el area transversal y el estado general del sistema.

La interfaz grafica esta desarrollada en C++ con Qt. Recibe datos del Arduino por puerto serial en formato JSON y los muestra en tiempo real mediante tarjetas, graficas, una visualizacion animada de la torre y una consola serial.

El flujo general es:

```text
Arduino Mega + HC-SR04
        |
        v
Medicion de distancia
        |
        v
Calculo de altura, volumen y porcentaje
        |
        v
Envio JSON por puerto serial
        |
        v
GUI C++/Qt
        |
        v
Visualizacion, graficas, consola y exportacion CSV
```

## Firmware del Arduino

El firmware principal esta en:

```text
/home/cristopher/Desktop/calculus-solid-volume/reservorio_firmware/reservorio_firmware.ino
```

El Arduino usa el sensor HC-SR04 con esta configuracion de pines:

```cpp
const byte TRIG_PIN = 9;
const byte ECHO_PIN = 10;
```

El pin `TRIG_PIN` genera el pulso de disparo del sensor, y el pin `ECHO_PIN` recibe el pulso de respuesta. A partir del tiempo del pulso, el Arduino calcula la distancia en centimetros.

## Calibracion del sensor

La altura util interna del reservorio es:

```cpp
const float TOWER_HEIGHT_CM = 15.0;
```

La calibracion actual del sensor es:

```cpp
const float SENSOR_TO_TOP_CM = 1.34;
```

Este valor representa el desfase entre el sensor y el borde superior util de la torre. La calibracion viene de la lectura con la torre vacia:

```text
raw_distance_cm = 16.34 cm
altura util = 15.00 cm
sensor_to_top = 16.34 - 15.00 = 1.34 cm
```

La formula usada para convertir distancia cruda en altura de agua es:

```text
corrected_air_gap_cm = raw_distance_cm - SENSOR_TO_TOP_CM
height_cm = TOWER_HEIGHT_CM - corrected_air_gap_cm
```

En forma directa:

```text
height_cm = 15.0 - (raw_distance_cm - 1.34)
```

## Lectura del HC-SR04

El Arduino no usa una sola lectura directa. Para reducir ruido:

- Toma 9 muestras.
- Descarta lecturas invalidas.
- Ordena las lecturas validas.
- Usa la mediana como distancia final.

Esto ayuda a evitar saltos por errores momentaneos del sensor.

Si no se recibe eco del sensor, el Arduino envia:

```json
{"sensor_ok":false,"error":"no_echo"}
```

## Modelo matematico

El reservorio se modela como una torre hiperbolica. La altura del agua se representa con `h`, en centimetros.

### Radio

```text
r(h) = 3 * sqrt(1 + ((h - 7.5)^2) / 36)
```

Esta funcion describe como cambia el radio de la torre segun la altura.

### Area transversal

```text
A(h) = PI * r(h)^2
```

Tambien se expresa como:

```text
A(h) = PI * [9 + (h - 7.5)^2 / 4]
```

### Volumen

El volumen se calcula mediante integracion:

```text
V(h) = PI * [9h + ((h - 7.5)^3 + 421.875) / 12]
```

Como `1 cm3 = 1 mL`, el resultado se interpreta directamente en mililitros.

### Porcentaje de llenado

```text
percent = 100 * volume_ml / capacity_ml
```

Donde `capacity_ml` es el volumen maximo cuando `h = 15 cm`.

## Datos enviados por el Arduino

El Arduino envia una linea JSON cada 250 ms aproximadamente. Un ejemplo de mensaje es:

```json
{
  "sensor_ok": true,
  "raw_distance_cm": 16.34,
  "sensor_to_top_cm": 1.34,
  "corrected_air_gap_cm": 15.00,
  "height_cm": 0.00,
  "radius_cm": 4.80,
  "area_cm2": 72.26,
  "volume_ml": 0.00,
  "capacity_ml": 706.86,
  "percent": 0.00
}
```

La GUI lee estos datos, los convierte en una estructura interna llamada `TelemetrySample` y actualiza la pantalla.

## Interfaz grafica

El ejecutable de la GUI se corre con:

```bash
./build/ReservorioInteligente
```

La GUI esta organizada en varias zonas:

- Barra superior de control.
- Visualizacion animada del reservorio.
- Tarjetas de metricas.
- Panel del motor matematico.
- Graficas historicas.
- Consola serial y eventos.

## Barra superior

La barra superior contiene los controles principales del sistema.

### Selector de puerto

Permite elegir el puerto serial del Arduino. Normalmente en Linux aparece como:

```text
/dev/ttyUSB0
```

La GUI tambien intenta incluir `/dev/ttyUSB0` como opcion por defecto.

### Desfase

Controla el desfase del sensor en centimetros. El valor por defecto actual es:

```text
1.34 cm
```

Este valor se usa cuando la GUI necesita calcular la altura a partir de una distancia. Si el Arduino ya envia `height_cm`, la GUI usa esa altura directamente.

### Conectar

Abre el puerto serial seleccionado a:

```text
115200 baudios
```

Cuando se conecta correctamente, el estado cambia a `Conectado`.

### Desconectar

Cierra el puerto serial y cambia el estado a `Desconectado`.

### Modo Simulacion

Activa un generador interno de datos falsos. Sirve para probar o presentar la GUI sin tener el Arduino conectado.

En simulacion, la altura cambia siguiendo una funcion ondulatoria. Luego la GUI calcula distancia, volumen, porcentaje, caudal y estado.

### Congelar

Detiene la actualizacion visual de la pantalla. El registro CSV sigue guardando datos aunque la vista este congelada.

### Exportar CSV

Permite guardar las muestras capturadas en un archivo `.csv` para analizarlas despues.

## Visualizacion de la torre

El panel izquierdo muestra una torre hiperbolica en tiempo real.

Representa:

- La forma del reservorio.
- El nivel actual del agua.
- El sensor HC-SR04 en la parte superior.
- Una linea punteada desde el sensor hasta el agua.
- Una escala vertical de 0, 5, 10 y 15 cm.

Tambien muestra un resumen con:

```text
d = distancia medida por el sensor
h = altura del agua
V(h) = volumen actual
llenado = porcentaje de llenado
```

El movimiento del agua se suaviza visualmente para evitar saltos bruscos entre muestras.

## Tarjetas de metricas

El panel central contiene tarjetas con los valores principales.

### Altura actual

Muestra la altura del agua en centimetros.

```text
height_cm
```

### Distancia sensor

Muestra la distancia cruda medida por el HC-SR04.

```text
raw_distance_cm
```

En la GUI se guarda como:

```text
distanceCm
```

### Volumen actual

Muestra el volumen calculado mediante la formula de integracion.

```text
volume_ml
```

### Capacidad total

Muestra el volumen maximo del reservorio cuando la altura es 15 cm.

```text
capacity_ml
```

### Porcentaje de llenado

Muestra el porcentaje de agua respecto a la capacidad total.

```text
percent
```

### Caudal estimado

Calcula el cambio de volumen respecto al tiempo.

```text
Q = Delta V / Delta t
```

La unidad es:

```text
mL/s
```

### Tiempo a desbordamiento

Estima cuanto tiempo falta para llegar al volumen maximo si el caudal actual es positivo.

```text
t_overflow = (Vmax - V) / Q
```

Si el caudal no es positivo o no se puede calcular, se muestra infinito.

### Area transversal A(h)

Muestra el area transversal del reservorio a la altura actual.

```text
A(h)
```

La unidad es:

```text
cm2
```

### Estado del sistema

Muestra una clasificacion general del nivel y condicion del sistema.

Los estados posibles son:

```text
SENSOR_ERROR
EMPTY
LOW_LEVEL
NORMAL
HIGH_LEVEL
CRITICAL
OVERFLOW_RISK
```

En pantalla se traducen como:

```text
Error de sensor
Vacio
Nivel bajo
Normal
Nivel alto
Critico
Riesgo de desbordamiento
```

## Colores de estado

Las tarjetas cambian de color segun el estado:

- Verde: funcionamiento normal.
- Amarillo: vacio o nivel bajo.
- Naranja: nivel alto.
- Rojo: nivel critico.
- Rojo fuerte: riesgo de desbordamiento.
- Rosado: error de sensor.

## Panel del motor matematico

El panel derecho muestra las formulas principales del proyecto:

```text
r(h)=3sqrt(1+(h-7.5)^2/36)
V(h)=pi[9h+((h-7.5)^3+421.875)/12]
A(h)=pi[9+(h-7.5)^2/4]
Q≈Delta V/Delta t
t_overflow=(Vmax-V)/Q
```

Tambien muestra la sustitucion en tiempo real. Por ejemplo:

```text
h = 8.42 cm
V(8.42)=pi[9(8.42)+((8.42-7.5)^3+421.875)/12]
V ≈ 410.2 mL
Q ≈ 5.31 mL/s
t_overflow ≈ 55.8 s
Estado: Normal
```

Este panel sirve para conectar la lectura fisica con el desarrollo matematico del proyecto.

## Graficas inferiores

La parte inferior contiene cuatro graficas pequenas tipo sparkline:

- Altura vs tiempo.
- Volumen vs tiempo.
- Caudal vs tiempo.
- Porcentaje vs tiempo.

Cada grafica muestra:

- Valor minimo.
- Valor maximo.
- Valor actual.
- Tendencia reciente.

Estas graficas no son para analisis estadistico profundo, sino para visualizar rapidamente como evolucionan las mediciones.

## Consola serial y eventos

La consola inferior muestra datos y mensajes del sistema.

Los mensajes `SER` son lineas recibidas desde el Arduino:

```text
SER {"sensor_ok":true,"raw_distance_cm":12.40,...}
```

Los mensajes `SIS` son eventos internos de la GUI:

```text
SIS Sin Arduino conectado: use Modo Simulacion para presentar la GUI.
SIS JSON invalido ignorado.
SIS CSV exportado.
```

Si la GUI no muestra datos, esta consola es el primer lugar que se debe revisar.

## Lectura y parseo serial

La clase encargada de leer el serial es:

```text
src/SerialTelemetryClient.cpp
```

Esta clase:

- Lista los puertos disponibles.
- Abre el puerto serial.
- Lee lineas terminadas en salto de linea.
- Intenta interpretar cada linea como JSON.
- Descarta JSON invalido.
- Completa valores faltantes cuando es posible.
- Emite muestras validas hacia la ventana principal.

La GUI acepta distancia con estos nombres:

```text
distance_cm
raw_distance_cm
distance
```

Esto permite compatibilidad con diferentes versiones del firmware.

## Motor matematico en la GUI

La clase:

```text
src/ReservoirMath.cpp
```

contiene las funciones matematicas usadas por la GUI:

- Limitar altura entre 0 y 15 cm.
- Calcular radio.
- Calcular area.
- Calcular volumen.
- Calcular capacidad maxima.
- Calcular porcentaje.
- Calcular altura desde distancia.
- Estimar caudal.
- Estimar tiempo de desbordamiento.
- Clasificar estado.

Aunque el Arduino ya envia varios valores calculados, la GUI tambien puede completar valores faltantes.

## Modo simulacion

La clase:

```text
src/SimulationGenerator.cpp
```

genera datos simulados cuando no hay Arduino conectado.

Cada 120 ms crea una muestra artificial con:

- Altura variable.
- Distancia simulada.
- Volumen.
- Porcentaje.
- Area.
- Caudal.
- Tiempo a desbordamiento.
- Estado.

Esto permite probar toda la interfaz sin hardware.

## Exportacion CSV

La clase:

```text
src/CsvLogger.cpp
```

guarda las muestras validas y permite exportarlas.

El archivo CSV contiene estas columnas:

```text
timestamp_iso
t_ms
sensor_ok
distance_cm
height_cm
volume_ml
capacity_ml
percent
area_cm2
flow_ml_s
time_to_overflow_s
state
```

Este archivo puede abrirse en Excel, LibreOffice, Python, MATLAB u otra herramienta de analisis.

## Archivos principales del proyecto

```text
src/main.cpp
```

Punto de entrada de la aplicacion Qt.

```text
src/MainWindow.cpp
src/MainWindow.h
```

Construyen la ventana principal, controles, tarjetas, paneles, graficas y conexiones entre componentes.

```text
src/SerialTelemetryClient.cpp
src/SerialTelemetryClient.h
```

Manejan la comunicacion serial con el Arduino.

```text
src/ReservoirMath.cpp
src/ReservoirMath.h
```

Contienen el modelo matematico del reservorio.

```text
src/ReservoirViewWidget.cpp
src/ReservoirViewWidget.h
```

Dibujan la torre hiperbolica, el nivel del agua, la escala y el sensor.

```text
src/MetricCard.cpp
src/MetricCard.h
```

Definen las tarjetas de metricas.

```text
src/SparklineWidget.cpp
src/SparklineWidget.h
```

Dibujan las graficas historicas pequenas.

```text
src/SimulationGenerator.cpp
src/SimulationGenerator.h
```

Generan datos simulados.

```text
src/CsvLogger.cpp
src/CsvLogger.h
```

Guardan y exportan las muestras a CSV.

```text
src/Theme.h
```

Define colores, estilos y apariencia general.

## Resumen final

El proyecto integra hardware, programacion serial, interfaz grafica y calculo integral. El Arduino mide la distancia del agua con el HC-SR04, calcula variables fisicas del reservorio y envia datos por JSON. La GUI interpreta esos datos y los presenta como una aplicacion completa de monitoreo en tiempo real.

La parte matematica central es el calculo del volumen de una torre hiperbolica a partir de la altura del agua. La parte visual permite observar el comportamiento del sistema mediante una torre animada, tarjetas de valores, formulas sustituidas, graficas historicas, consola serial y exportacion CSV.
