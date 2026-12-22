# Código común de las pantallas AGV

Lo usan las dos aplicaciones (`Pantallas_AGV_zona_grua` y `Pantallas_AGV_zona_lacado`) y el
`servidor`, que lo incluyen desde su `CMakeLists.txt` con `add_subdirectory(../comun)`. **Las
cuatro carpetas tienen que estar juntas.**

## Cambiar la estética

Se edita solo `qml/Theme.qml`: colores, fuente, tamaños de letra, tamaño de los botones,
espacios y qué color e icono corresponde a cada estado y a cada gravedad de alarma.

Los componentes QML de cada pantalla (tarjetas de AGV, paneles, gráficas, ventanas de carga,
cabecera, menú, alarmas, inicio de sesión, `Hmi*`, iconos...) están dentro del propio archivo de la
pantalla (`Main.qml`, `OHWorkView.qml`, `PCMetricsView.qml`...) como `component Nombre: Tipo { }`,
así que están repetidos en los archivos que los usan: un cambio en uno hay que hacerlo en cada
archivo. En `comun/qml` solo queda lo que usa el servidor: `Theme`, `HmiText`, `HmiButton` y
`SimulationView`. `Theme` también lo importan las pantallas.

## Cómo está organizado

```
Pantallas QML ── Fleet ──┬── AgvModel     lista de AGV
              (fachada)  ├── AlarmModel   alarmas vigentes (las comunes y las de este terminal)
                         ├── CallPoint    un botón de llamada por puesto
                         ├── Production   pedidos, cestas, traslados y totales de hoy
                         └── AgvBackend   frontera con la planta
                               ├── SimulatedPlant   planta simulada de esta pantalla (--simulacion)
                               └── NetworkBackend   planta del servidor (por defecto)
Pantallas QML ── Session    usuario y rol
```

## Máquina de estados de un AGV (`agvstatemachine`)

| Estado | Evento | Pasa a |
|---|---|---|
| Parado | mandado a una zona / a recargar | En ruta / Yendo a recargar |
| En ruta | llega a zona de carga / de descarga / a la cola / de espera | Cargando / Descargando / En espera / Parado |
| Cargando | el operario finaliza la carga | En espera, y sale hacia su destino si está libre |
| En espera (con cesta) | mandado a otra zona | En ruta |
| Descargando | perfiles retirados (lacado) / cesta descargada | En espera / Parado |
| Yendo a recargar | llega | Recargando |
| Recargando | batería llena / lo llaman | Parado / En ruta |
| En ruta o Yendo a recargar | obstáculo | Obstáculo |
| Obstáculo | ruta libre confirmada | el estado anterior |
| Cualquiera menos Avería | avería | Avería |
| Avería | reparada | el estado anterior |

Las interrupciones se apilan: si un AGV detenido por un obstáculo se avería, al repararlo
vuelve a "Obstáculo", no se pone en marcha. "Sin conexión" no es un estado del AGV: lo decide
la pantalla cuando la planta le dice que lo ha perdido o pasan 1,5 s sin datos suyos.

## Qué hace cada botón de llamada

| Botón | Sin AGV en la zona | Con un AGV en la zona |
|---|---|---|
| Horno (grúa) | llama al AGV libre más cercano | abre la carga y lo manda a la descarga del horno; allí pide la ubicación donde se guarda |
| Almacén (grúa) | llama al AGV libre más cercano | abre la carga y lo manda a la cola de lacado |
| Lacado | llama al primero de la cola | lo manda a la descarga de cestas vacías |

Si no hay nada que cargar, o el almacén está lleno, la llamada se rechaza y se explica por qué.

## Cargar una cesta (CU-02, RF-13 y RF-14)

1. En el almacén se elige la cesta; en el horno es la que ha salido.
2. Se introducen los bultos, entendidos como **perfiles contados en la cesta**. Sin ellos no se
   puede finalizar. Si no coinciden con los previstos se avisa, pero se puede seguir.
3. Al finalizar, el AGV sale solo y los bultos ya no se pueden cambiar.
4. Cuando el AGV del horno llega al almacén, el botón del horno pasa a "GUARDAR CESTA EN EL
   ALMACÉN": el operario deja la cesta con la grúa y confirma en qué ubicación. Solo se pueden
   pulsar las libres. Hasta entonces la cesta sigue en el AGV y no tiene ubicación.

Un pedido avanza cuando sus cestas se descargan en lacado. Si en una cesta había menos perfiles
de los previstos, el horno simulado saca otra con los que faltan.

"Hoy" es el día de la planta: a medianoche se vacían los traslados, los totales y los pedidos
terminados. No se guarda nada al cerrar la aplicación.

## Simulador

Normalmente la planta es una sola y está en el servidor, al que se conectan las dos pantallas.
Con `--simulacion`, cada pantalla lleva **su propia** planta simulada: lo que se hace en una no se
ve en la otra, y el simulador hace de operario de la otra (en la grúa maneja lacado; en lacado, el
horno y el almacén). En las pantallas nada indica que los datos son simulados.

`backendfactory.cpp` elige una u otra según cómo se arranca la pantalla.

| Archivo | Qué hace |
|---|---|
| `networkprotocol` | Mensajes entre servidor y pantallas: JSON, uno por línea. Lo usan los dos |
| `networkbackend` | Cliente TCP de las pantallas. Avisa si pasan 1,2 s sin datos y se reconecta solo |

- Sin servidor, la planta va a velocidad real. Con el servidor, su ventana permite ×1, ×5 y ×20.
- Las baterías se gastan y se recargan solas.
- Obstáculos, averías y cortes de comunicación no ocurren solos: se provocan desde la ventana del
  servidor (`SimulationView.qml`). Sin servidor no se pueden provocar.
- Los pedidos, las empresas y las cestas son inventados (`src/simulatedstock.cpp`), salvo los
  pedidos #0001 y #0002, que son los de la memoria. El almacén tiene 10 ubicaciones (A1 a B5) y en
  una cesta caben 60 perfiles: también es supuesto.
- Distancias, velocidad, tiempos y consumo son **supuestos**. Están al principio de
  `src/simulatedplant.cpp`.
- No simula choques ni cruces entre AGV en el pasillo.

## Usuarios de demostración

| Usuario | Rol | PIN |
|---|---|---|
| Pedro Ortega | Operador | 1111 |
| Ramón Rodríguez | Operador | 1234 |
| Técnicos | Técnico | 2222 |
| Administrador | Administrador | 3333 |

Están en `src/session.cpp`. Hay que sustituirlos antes de usarlo en planta.

## Alarmas

Las alarmas de los AGV las lleva la planta (`alarmregister`). Desaparecen cuando están resueltas
**y** reconocidas. El aviso de zona ocupada lo añade la propia pantalla (`fleet`).

La lista se abre tocando el indicador de la cabecera, también sin iniciar sesión.

| | Sin sesión | Operador | Técnico y administrador |
|---|---|---|---|
| Ver las alarmas y su detalle | sí | sí | sí |
| Reconocer y confirmar "ruta libre" | no | sí | sí |
| Reconocer una avería | no | no | sí |

Estos permisos los aplica cada pantalla. Con el servidor, reconocer una alarma en una pantalla la
reconoce en todas.

## Pruebas

```
qt-cmake -S comun -B build-comun && cmake --build build-comun && ctest --test-dir build-comun
```
