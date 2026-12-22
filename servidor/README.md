# Servidor de la planta

Lleva la planta simulada (`SimulatedPlant`) y la comparte con las pantallas por TCP, con Qt
Network. Así la grúa y lacado ven la misma planta. La carpeta `comun` tiene que estar al lado.

## Arrancar

```
servidorAGV          solo atiende a pantallas de este mismo equipo
servidorAGV --red    atiende también a otros equipos
```

Usa el puerto TCP 4850 (`Protocol::DefaultPort`). Si ya hay otro servidor en marcha, avisa y se
cierra. Las pantallas se conectan solas al servidor de su mismo equipo; con `--servidor <dirección>`, al
de otro equipo.

No hay cifrado ni usuarios: con `--red`, solo en una red de confianza.

## La ventana

No es para los operarios: son los mandos de la simulación.

| Fila | Qué hace |
|---|---|
| Velocidad | ×1, ×5 o ×20: lo rápido que pasa el tiempo en la planta |
| Automático | Puestos sin operario: el simulador pulsa sus botones |
| AGV #n | Provocar un obstáculo, una avería o un corte de comunicación, o fijar la batería |

Arriba se ve la dirección del servidor y cuántas pantallas hay conectadas.

## Mensajes

Están en `comun/src/networkprotocol.h`: un objeto JSON por línea, con un campo `tipo`.

| Del servidor | Cuándo |
|---|---|
| `estado` | Cada medio segundo: hora de la planta, los AGV y los tres puestos |
| `almacen`, `pedidos`, `traslados`, `horas`, `alarmas` | Al conectarse y cada vez que cambian |
| `rechazo`, `zonaOcupada` | Respuesta a una orden, solo a la pantalla que la mandó |

| De las pantallas | Orden |
|---|---|
| `llamar` | Botón de un puesto |
| `finalizarCarga` | Cerrar la carga de una cesta |
| `guardar` | Confirmar la ubicación del almacén donde se ha dejado la cesta del horno |
| `recargar`, `reanudar` | Mandar a recargar, ruta libre tras un obstáculo |
| `reconocer` | Reconocer una alarma, para todas las pantallas |

Una orden que no se entiende se contesta con `rechazo` ("Orden no válida"). Una línea de más de
1 MB corta la conexión.

## Pruebas

```
qt-cmake -S servidor -B build-servidor && cmake --build build-servidor && ctest --test-dir build-servidor
```

Arrancan el servidor y varias pantallas en el mismo programa y comprueban que comparten los datos,
que las alarmas se reconocen una sola vez para todas, que las caídas del servidor se detectan en
menos de 2 s y que las órdenes no válidas se rechazan.
