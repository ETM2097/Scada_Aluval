# Gestalt y normas aplicadas a la interfaz

Esto recoge cómo se ha aplicado cada norma al diseño y qué falta. **No es una certificación de
conformidad**: eso exige revisar el texto de cada norma y validarlo con usuarios y en planta.

Corrección para la memoria (apartado 12.5): ISA-101 e ISA-112 son normas de **ISA**, no de ISO.

## Leyes de la Gestalt

| Ley | Aplicación |
|---|---|
| Región común | Cada grupo (AGV, alarmas, llamadas, pedido) está en su panel con título |
| Proximidad | 8 px dentro de un grupo y 16 px entre grupos. "Salir" está separado de la navegación |
| Semejanza | La misma tarjeta para todos los AGV y en las dos aplicaciones; los botones iguales se comportan igual |
| Continuidad | Número, estado, batería y tiempo alineados en columnas entre tarjetas |
| Figura y fondo | Tarjetas claras sobre paneles grises; los pop-ups oscurecen el resto |
| Pregnancia | Formas simples, un icono por estado y sin adornos |
| Cierre | Batería e iconos reconocibles con trazos mínimos |
| Destino común | Todas las alarmas sin reconocer parpadean a la vez |
| Atención | El botón "INICIAR SESIÓN" parpadea a 1 Hz mientras no hay sesión, con el texto fijo y en azul informativo (el rojo y el amarillo son de alarmas); deja de parpadear al abrir el inicio de sesión y al entrar |

## Normas

| Norma | Qué se ha aplicado | Pendiente |
|---|---|---|
| **ISA-101** (HMI) | Fondo gris; color solo para lo que requiere atención; el funcionamiento normal es gris; navegación y cabecera constantes | |
| **ISA-18.2 / EEMUA 191** (alarmas) | Tres prioridades con color y forma; orden por gravedad; causa y acción en todas; parpadeo solo hasta reconocer, con el texto fijo; una alarma resuelta sin reconocer no desaparece; reconocerla en un terminal vale para todos; las averías solo las reconoce un técnico o un administrador (RF-10); si cae el servidor sale una sola alarma, no una por AGV | Aviso sonoro (RNF-07) e histórico (RF-09) |
| **ISO 9241-110** (diálogo) | Los botones dicen lo que harán; toda orden rechazada explica por qué; confirmación para reanudar; tiempo restante visible; al cargar una cesta se dice qué falta y no se pierde lo introducido al cerrar | |
| **ISO 9241-303** (legibilidad) | Contraste de texto de 4,5:1 o más; letra principal de 20 px o más (la hora de las alarmas y los textos que no caben bajan a 16-18 px) | Lectura a 5 m (RNF-01): solo se distinguen color y forma, no el texto |
| **ISO 13850** (parada de emergencia) | La interfaz no ofrece ninguna parada de emergencia que sustituya a la seta | Mostrar la emergencia y reanudar según rol (RF-20) |
| **ISO 3691-4** (AGV) | Tras un obstáculo el AGV no arranca solo: hace falta que el sensor no lo vea y que el operario confirme dos veces | La detención en sí es responsabilidad del AGV |
| **ISO 10218** (robots) | | Todo lo del pick and place (RF-05, RF-07, RF-12, RF-19) |

## Guantes (RNF-03)

En la tableta de 10,1" a 1280×800, los botones de trabajo miden 20 mm (118 px) y los de llamar a un
AGV 25 mm (148 px) de alto. En un monitor de 1920×1080 miden otra cosa, pero allí se usa ratón. Las
excepciones son los mandos de la ventana del servidor, que no son para el operario.

## Diferencias con la memoria

| La memoria dice | La interfaz hace | Motivo |
|---|---|---|
| Alarmas parpadeando en rojo y negro (apartado 11) | Parpadea el indicador, con el color de su gravedad | Con el texto parpadeando cuesta leer, y el rojo para todo contradice RNF-02 |
| "Transportando" en verde y "Yendo a recargar" en amarillo (Figuras 12 y 13) | Gris y azul | ISA-101, y en RNF-02 el amarillo significa advertencia |
| Pantalla activa en amarillo (12.2) | Tarjeta blanca con marca lateral | El amarillo es solo para advertencias |
| Login no necesario para el operador (apartado 4) | Sin sesión la pantalla es de solo lectura (nivel de vista general, ISA-101) y para operar hay que iniciar sesión desde la cabecera | Cambio pedido después |
| Sin pantalla de cestas (9.2), aunque RF-02 y CU-08 la piden | Pantalla "Cestas" en la grúa, con los traslados de hoy | Cumplir RF-02, RF-03 y CU-08. Falta añadirla a la Figura 2 |
| El segundo toque del botón manda el AGV (apartado 8) | Abre la carga, y el AGV sale al finalizarla | RF-13: no se puede finalizar sin bultos |
| Menú en la pantalla principal (Figuras 2 y 3) | Solo login; se navega con el menú lateral | Cambio pedido después |
| Panel de 1920×1080 (RNF-08) y tableta Zebra de 10,1" (12.1) | Diseñado para 1280×800 y comprobado también a 1920×1080 | Conviene aclarar en la memoria cuál es el panel |

## Cambios de la Tabla 4 de la memoria

| Problema | Estado |
|---|---|
| Tiempo restante, causa y acción de las alarmas, confirmación al llamar, zona de cada AGV | Hecho |
| Gráficas sin ejes, valores ni periodo | Hecho: valor en cada barra, horas en el eje y el periodo en el título |
| Barra de desplazamiento fina | Hecho: 32 px y con contraste |
| Fechas con formato distinto | Hecho: siempre dd/mm/aaaa |
| Histórico de alarmas y eventos | Pendiente |
| Definir la utilización del AGV | Pendiente: no se muestra |
| Botones de destino en lacado | Pendiente |
