# Pantallas de supervisión de AGV (zona grúa y zona lacado)

Dos aplicaciones Qt 6 (interfaz en QML y lógica en C++) para supervisar el traslado de cestas con
AGV. El servidor lleva una única planta simulada y las dos pantallas se conectan a él por TCP
(Qt Network): las dos ven los mismos AGV, cestas, pedidos y alarmas. Desde la ventana del servidor
se cambia la velocidad del tiempo y se provocan incidencias.

Para probar una pantalla sin servidor, se arranca con `--simulacion`: lleva dentro su propia
planta simulada y lo que se hace en ella no se ve en la otra.

| Carpeta | Contenido |
|---|---|
| `Pantallas_AGV_zona_grua/` | Pantalla del operador de la grúa: horno y almacén |
| `Pantallas_AGV_zona_lacado/` | Pantalla de los operarios de lacado |
| `servidor/` | Servidor de la planta, con los mandos de la simulación |
| `comun/` | Código que comparten: modelo de AGV, simulador, comunicación, alarmas, sesión y componentes QML |

**Las cuatro carpetas tienen que estar juntas**: cada proyecto incluye `../comun`.

## Requisitos

- Qt 6.10 o más nuevo, con los módulos Qt Quick y Qt Network (vienen con Qt). Probado con Qt 6.11.2
  en Linux.
- CMake 3.16 o más nuevo y un compilador de C++17 (los que instala Qt).

No hace falta ningún otro módulo ni biblioteca.

## Compilar y ejecutar en Qt Creator

1. *File > Open File or Project* y elegir `servidor/CMakeLists.txt`. Elegir el kit de Qt 6, pulsar
   *Configure Project* y ejecutar con el botón verde (Ctrl+R). Sale una ventana con los mandos de
   la planta.
2. Lo mismo con `Pantallas_AGV_zona_grua/CMakeLists.txt` y `Pantallas_AGV_zona_lacado/CMakeLists.txt`.
   Se conectan solas al servidor de este equipo; no hace falta escribir nada en *Command line
   arguments*.

Con el servidor en otro equipo: arrancarlo con `--red` y, en las pantallas, poner
`--servidor <dirección IP del servidor>` en *Projects > Run > Command line arguments*. Usa el
puerto TCP 4850. No hay cifrado ni contraseña: solo en una red de confianza.

Para una pantalla sola, sin servidor: `--simulacion` en *Command line arguments*.

Si el servidor se cierra, las pantallas muestran la alarma "Sin conexión con el servidor" y se
vuelven a conectar solas cuando vuelve.

Si Qt Creator avisa de que no encuentra unos ajustes válidos, es porque se ha copiado la carpeta
`.qtcreator` de otro ordenador: se puede borrar.

## Arrancarlo todo de una vez (Windows)

`iniciar_todo.bat` compila (si hace falta) y arranca servidor, grúa y lacado, ya conectados entre
sí. Busca Qt solo: la versión más nueva de `<unidad>:\Qt\<versión>\mingw_64` (Qt 6.10 o más
nuevo, MinGW 64 bits), o la carpeta de la variable de entorno `AGV_QT`/`QTDIR`. Si el proyecto no
tiene carpeta de compilación de Qt Creator para ese Qt, crea una en `build\script-mingw` (la
primera vez tarda varios minutos).

```
iniciar_todo.bat                              compila y arranca
iniciar_todo.bat sin-compilar                 solo arranca
iniciar_todo.bat comprobar                    solo muestra lo que encuentra
iniciar_todo.bat qt C:\Qt\6.11.2\mingw_64     usa esa carpeta de Qt
```

## Compilar desde la terminal

```
qt-cmake -S Pantallas_AGV_zona_grua -B build-grua
cmake --build build-grua
```

`qt-cmake` está en la carpeta `bin` de la instalación de Qt (por ejemplo
`~/Qt/6.11.2/gcc_64/bin/qt-cmake`). Para lacado y el servidor, lo mismo con su carpeta. Para
usar el servidor:

```
./build-servidor/servidorAGV &
./build-grua/appPantallas_AGV_zona_grua &
./build-lacado/appPantallas_AGV_zona_lacado &
```

## Usar las pantallas

Se empieza en la pantalla de inicio de sesión. Usuarios de demostración, en
`comun/src/session.cpp`:

| Usuario | Rol | PIN |
|---|---|---|
| Pedro Ortega | Operador | 1111 |
| Ramón Rodríguez | Operador | 1234 |
| Técnicos | Técnico | 2222 |
| Administrador | Administrador | 3333 |

Sin servidor, el simulador de cada pantalla hace de operario de los puestos de la otra. Con el
servidor, eso se elige en su ventana (fila "Automático"). Los datos de la planta (distancias,
tiempos, pedidos y cestas) son supuestos; ver `comun/README.md`.

## Pruebas

```
qt-cmake -S comun -B build-comun
cmake --build build-comun
ctest --test-dir build-comun
```

Las del servidor y la comunicación con las pantallas se compilan con el servidor:
`ctest --test-dir build-servidor`.

## Más información

- `comun/README.md`: cómo está organizado el código, la máquina de estados de los AGV, las alarmas y
  cómo cambiar la estética (todo en `comun/qml/Theme.qml`).
- `servidor/README.md`: el servidor, sus mandos y los mensajes que intercambia con las pantallas.
- `comun/NORMATIVA.md`: leyes de la Gestalt y normas ISO aplicadas.
