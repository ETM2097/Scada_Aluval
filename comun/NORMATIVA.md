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

Los botones de trabajo miden 118 px de alto y los de llamar a un AGV 148 px: en un panel de 1920×1080
de 15,6" (unos 141 px por pulgada) son 21 mm y 27 mm, por encima de los 20 y 25 mm que se piden. En un
panel más grande con la misma resolución miden más. Las excepciones son los mandos de la ventana del
servidor, que no son para el operario.

