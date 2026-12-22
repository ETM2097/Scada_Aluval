pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import QtQuick.Shapes
import AgvComun

//Pantalla de inicio: el estado de la planta a la izquierda, solo para mirar, y a la derecha
//lo único que se puede hacer sin sesión
RowLayout
{
    id: view
    spacing: Theme.gap * 2

    signal loginRequested()

    //Lo que muestra una zona, contado como un hecho y no como una orden
    function stationState(point)
    {
        if (point.awaitingStore)
            return "CESTA PENDIENTE DE GUARDAR"
        if (point.awaitingLoad)
            return "AGV ESPERANDO LA CARGA"
        if (point.ready)
            return "AGV LISTO PARA SALIR"
        //Con la zona libre, el texto del botón es una orden: "LLAMAR...", "MANDAR..."
        if (/^(LLAMAR|MANDAR|RETIRAR)/.test(point.text))
            return point.detail === "" ? "Sin llamadas" : point.detail
        return point.text
    }
    function stationDetail(point)
    {
        return point.awaitingLoad || point.ready || /^(LLAMAR|MANDAR|RETIRAR)/.test(point.text) ? "" : point.detail
    }

    component StationRow: Rectangle
    {
        id: row
        required property string name
        required property CallPoint point
        Layout.fillWidth: true
        Layout.fillHeight: true
        color: Theme.card
        radius: Theme.radius

        //Marca a la izquierda: verde mientras hay una llamada en curso, azul si espera al operario
        Rectangle
        {
            width: 8
            height: parent.height
            radius: Theme.radius
            color: row.point.inProgress ? Theme.success : row.point.ready ? Theme.info : Theme.card
        }
        RowLayout
        {
            anchors.fill: parent
            anchors.leftMargin: Theme.gap
            anchors.rightMargin: Theme.gap
            spacing: Theme.gap
            HmiText
            {
                Layout.preferredWidth: 110
                text: row.name
                font.bold: true
            }
            Column
            {
                Layout.fillWidth: true
                HmiText
                {
                    width: parent.width
                    text: view.stationState(row.point)
                    font.bold: true
                    elide: Text.ElideRight
                }
                HmiText
                {
                    width: parent.width
                    visible: text !== ""
                    text: view.stationDetail(row.point)
                    color: Theme.textSecondary
                    font.pixelSize: Theme.fontSmall
                    elide: Text.ElideRight
                }
            }
        }
    }

    component Figure: RowLayout
    {
        id: figure
        required property string label
        required property int value
        Layout.fillWidth: true
        HmiText { Layout.fillWidth: true; text: figure.label; elide: Text.ElideRight }
        HmiText { text: figure.value; font.bold: true; font.pixelSize: Theme.fontLarge }
    }

    ColumnLayout
    {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.preferredWidth: 3
        spacing: Theme.gap

        Panel
        {
            title: "ESTADO DE LOS AGV"
            Layout.fillWidth: true
            Layout.preferredHeight: 3 * Theme.touch + 5 * Theme.spacing + 28

            Repeater
            {
                model: Fleet.agvs
                AgvCard { Layout.fillWidth: true }
            }
        }

        RowLayout
        {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: Theme.gap

            Panel
            {
                title: "INFORMACIÓN DE ZONAS"
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 2

                StationRow { name: "Horno"; point: Fleet.oven }
                StationRow { name: "Almacén"; point: Fleet.storage }
                StationRow { name: "Lacado"; point: Fleet.lacquer }
            }

            Panel
            {
                title: "HOY"
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.preferredWidth: 1

                Figure { label: "Pedidos terminados"; value: Fleet.production.ordersDone }
                Figure { label: "Pedidos pendientes"; value: Fleet.production.ordersLeft }
                Figure { label: "Cestas descargadas"; value: Fleet.production.basketsUnloaded }
                Item { Layout.fillHeight: true }
            }
        }
    }

    ColumnLayout
    {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.preferredWidth: 2
        spacing: Theme.gap

        Image
        {
            Layout.fillWidth: true
            Layout.preferredWidth: 0          //El ancho lo pone la columna, no el logo
            Layout.preferredHeight: 100
            source: "qrc:/Imagenes/Logo ALUVAL -Azul sin fondo.png"
            sourceSize.height: 200
            fillMode: Image.PreserveAspectFit
        }

        Button
        {
            id: login_button
            Layout.fillWidth: true
            Layout.fillHeight: true
            onClicked: view.loginRequested()

            background: Rectangle
            {
                color: login_button.pressed ? Theme.controlPressed : Theme.card
                radius: Theme.radius * 3
                border.color: Theme.border
                border.width: Theme.borderWidth
            }
            contentItem: ColumnLayout
            {
                spacing: Theme.gap
                Item { Layout.fillHeight: true }
                Image
                {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.preferredWidth: Theme.loginButton
                    Layout.preferredHeight: Theme.loginButton
                    source: "qrc:/Imagenes/Persona.png"
                    sourceSize: Qt.size(Theme.loginButton * 2, Theme.loginButton * 2)
                    fillMode: Image.PreserveAspectFit
                }
                HmiText
                {
                    Layout.alignment: Qt.AlignHCenter
                    text: "Login"
                    font.bold: true
                    font.pixelSize: Theme.fontHuge
                }
                HmiText
                {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 0
                    text: "Inicia sesión para manejar los AGV"
                    color: Theme.textSecondary
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.WordWrap
                }
                Item { Layout.fillHeight: true }
            }
        }
    }

    //Región que agrupa elementos relacionados
    component Panel: Rectangle
    {
        id: panel
        property string title
        default property alias content: column.data

        color: Theme.panel
        radius: Theme.radius

        ColumnLayout
        {
            id: column
            anchors.fill: parent
            anchors.margins: Theme.spacing
            spacing: Theme.spacing

            HmiText
            {
                visible: panel.title !== ""
                text: panel.title
                font.bold: true
            }
        }
    }

    //Estado de un AGV: color, icono y texto
    component StateBadge: Rectangle
    {
        id: badge
        required property int agvState
        required property string text

        color: Theme.stateColor(agvState)
        radius: Theme.radius

        RowLayout
        {
            anchors.fill: parent
            anchors.margins: Theme.spacing
            anchors.leftMargin: Theme.gap
            spacing: Theme.gap

            Icon
            {
                name: Theme.stateIcon(badge.agvState)
                color: Theme.textOn(badge.color)
            }
            HmiText
            {
                Layout.fillWidth: true
                text: badge.text
                color: Theme.textOn(badge.color)
                elide: Text.ElideRight
                font.bold: true
                font.pixelSize: Theme.fontNormal
            }
        }
    }

    //Batería. Con batería baja se pone amarilla
    component BatteryIndicator: Rectangle
    {
        id: battery
        property alias text: label.text
        property bool low: false

        implicitWidth: 92
        implicitHeight: 46
        color: low ? Theme.warning : Theme.card
        border.color: Theme.border
        border.width: Theme.borderWidth
        radius: 4

        Rectangle
        {
            width: 6
            height: 18
            color: Theme.border
            anchors.left: parent.right
            anchors.verticalCenter: parent.verticalCenter
        }
        HmiText
        {
            id: label
            anchors.centerIn: parent
            font.bold: true
            font.pixelSize: Theme.fontNormal
        }
    }

    //Tarjeta resumida de un AGV para las pantallas de trabajo.
    component AgvCard: Rectangle
    {
        id: card

        required property int agvId
        required property int agvState
        required property string stateText
        required property string batteryText
        required property bool lowBattery
        required property string location
        required property string eta

        property alias clickable: mouse.enabled
        signal clicked()

        implicitHeight: Theme.touch
        color: mouse.pressed ? Theme.controlPressed : Theme.card
        radius: Theme.radius

        RowLayout
        {
            anchors.fill: parent
            anchors.margins: Theme.spacing
            spacing: Theme.gap

            HmiText
            {
                Layout.preferredWidth: 56
                text: "#" + card.agvId
                font.bold: true
                font.pixelSize: Theme.fontHuge
            }

            //Columnas de ancho fijo a los lados
            ColumnLayout
            {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                spacing: Theme.spacing

                StateBadge
                {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    agvState: card.agvState
                    text: card.stateText
                }
                HmiText
                {
                    Layout.fillWidth: true
                    text: card.location
                    fontSizeMode: Text.HorizontalFit
                    minimumPixelSize: 16
                    elide: Text.ElideRight
                }
            }

            //Batería y tiempo que falta para terminar la acción en curso (RF-15)
            ColumnLayout
            {
                Layout.rightMargin: 6
                Layout.fillWidth: false
                Layout.preferredWidth: 92
                spacing: Theme.spacing
                BatteryIndicator
                {
                    text: card.batteryText
                    low: card.lowBattery
                }
                HmiText
                {
                    Layout.fillWidth: true
                    text: card.eta === "" ? "--:--" : card.eta
                    horizontalAlignment: Text.AlignHCenter
                    font.bold: true
                    font.pixelSize: Theme.fontLarge
                }
            }
        }

        MouseArea
        {
            id: mouse
            anchors.fill: parent
            enabled: false
            onClicked: card.clicked()
        }
    }

    //Texto con la tipografía del proyecto
    component HmiText: Text
    {
        color: Theme.text
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontSmall
    }

    component Icon: Item
    {
        id: icon
        property string name
        property color color: Theme.text
        implicitWidth: 32
        implicitHeight: 32

        //Trazados en una cuadrícula de 24 x 24
        readonly property var paths: ({
            "stop":    "M5 5H19V19H5Z",
            "move":    "M6 3L20 12L6 21Z",
            "load":    "M10 2H14V10H19L12 17L5 10H10ZM3 19H21V22H3Z",
            "unload":  "M10 17H14V9H19L12 2L5 9H10ZM3 19H21V22H3Z",
            "wait":    "M5 4H10V20H5ZM14 4H19V20H14Z",
            "charge":  "M13 1L4 14H11L10 23L20 9H13Z",
            "warning": "M12 2L23 21H1ZM11 9V15H13V9ZM11 17V19H13V17Z",
            "notice":  "M2 12L12 2L22 12L12 22ZM11 7V13H13V7ZM11 15V17H13V15Z",
            "fault":   "M7 2H17L22 7V17L17 22H7L2 17V7ZM8 6L6 8L10 12L6 16L8 18L12 14L16 18L18 16L14 12L18 8L16 6L12 10Z",
            "offline": "M3 1L1 3L21 23L23 21ZM2 9L5 12L8 10L5 7ZM22 9L19 12L13 9L10 6L14 6ZM10 18H14V22H10Z",
            "done":    "M2 13L5 10L10 15L20 4L23 7L10 21Z",
            "basket":  "M1 8H23V11H21L19 21H5L3 11H1ZM7 2H10L8 7H5ZM14 2H17L19 7H16ZM8 12V18H10V12ZM14 12V18H16V12Z",
            "exit":    "M3 2H13V6H10V5H6V19H10V18H13V22H3ZM15 7L21 12L15 17V14H9V10H15Z"
        })

        Shape
        {
            width: 24
            height: 24
            anchors.centerIn: parent
            scale: Math.min(icon.width, icon.height) / 24
            preferredRendererType: Shape.CurveRenderer

            ShapePath
            {
                strokeWidth: -1
                fillColor: icon.color
                fillRule: ShapePath.OddEvenFill
                PathSvg { path: icon.paths[icon.name] ?? "" }
            }
        }
    }
}
