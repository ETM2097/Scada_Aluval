pragma Singleton
import QtQuick

// HOJA DE ESTILOS de las dos pantallas.
QtObject
{
    // ---- Superficies. Grises claros y sin brillo: el color se reserva para lo que
    // necesita atención (ISA-101)
    readonly property color background: "#d3d8dc"
    readonly property color bar: "#aeb6bd"         //Cabecera y menú lateral
    readonly property color panel: "#bfc6cc"       //Agrupa tarjetas relacionadas
    readonly property color card: "#f4f5f7"
    readonly property color control: "#e1e5e9"     //Botones
    readonly property color controlPressed: "#98a2ab"
    readonly property color border: "#4a545d"
    readonly property color text: "#14191d"
    readonly property color textSecondary: "#3b444c"

    // ---- Colores con significado (RNF-02).
    readonly property color critical: "#c62828"    //Fallo crítico
    readonly property color high: "#f57c00"        //Fallo de prioridad alta
    readonly property color warning: "#ffc400"     //Advertencia
    readonly property color info: "#1565c0"        //Información: espera una acción
    readonly property color success: "#2e7d32"     //Orden aceptada
    readonly property color neutral: "#56616b"     //Funcionamiento normal

    // ---- Tipografía.
    readonly property string fontFamily: "Open Sans"
    readonly property int fontSmall: 20
    readonly property int fontNormal: 24
    readonly property int fontLarge: 32
    readonly property int fontHuge: 44

    // ---- Tamaños.
    readonly property int touch: 118               //20 mm: botones con guantes (RNF-03)
    readonly property int touchCritical: 148       //25 mm: botones que mueven un AGV
    readonly property int headerHeight: 90
    readonly property int loginButton: 260
    readonly property int navButton: 200            //Ancho de los botones del menú de abajo

    // ---- Espacios.
    readonly property int spacing: 8
    readonly property int gap: 16
    readonly property int radius: 6
    readonly property int borderWidth: 2

    readonly property int blinkPeriod: 500         //ms. 1 Hz

    // Qué color e icono corresponde a cada estado
    function stateColor(state)
    {
        switch (state)
        {
        case Agv.State.Ready:
        case Agv.State.GoingToCharge:
        case Agv.State.Charging:
            return info
        case Agv.State.Blocked:
        case Agv.State.Offline:
            return high
        case Agv.State.Fault:
            return critical
        default:
            return neutral
        }
    }

    function stateIcon(state)
    {
        switch (state)
        {
        case Agv.State.Moving:        return "move"
        case Agv.State.Loading:       return "load"
        case Agv.State.Unloading:     return "unload"
        case Agv.State.Ready:         return "wait"
        case Agv.State.GoingToCharge:
        case Agv.State.Charging:      return "charge"
        case Agv.State.Blocked:       return "warning"
        case Agv.State.Fault:         return "fault"
        case Agv.State.Offline:       return "offline"
        default:                      return "stop"
        }
    }

    //Gravedad de una alarma: 0 crítica, 1 alta, 2 advertencia, -1 ninguna
    function priorityColor(priority)
    {
        return priority === 0 ? critical : priority === 1 ? high : priority === 2 ? warning : neutral
    }

    function priorityIcon(priority)
    {
        return priority === 0 ? "fault" : priority === 1 ? "warning" : "notice"
    }

    //Blanco o negro, el que más contraste con el fondo
    function textOn(background)
    {
        function linear(c) { return c <= 0.04045 ? c / 12.92 : Math.pow((c + 0.055) / 1.055, 2.4) }
        const l = 0.2126 * linear(background.r) + 0.7152 * linear(background.g) + 0.0722 * linear(background.b)
        return l > 0.18 ? text : "#ffffff"
    }
}
