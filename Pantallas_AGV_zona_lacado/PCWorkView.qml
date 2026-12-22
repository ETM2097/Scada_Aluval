pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import AgvComun
import QtQuick.Controls.Basic
import QtQuick.Shapes

//Trabajo de los operarios de lacado: órdenes y AGV a la izquierda, alarmas a la derecha
RowLayout
{
    spacing: Theme.gap

    ColumnLayout
    {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.preferredWidth: 1
        spacing: Theme.gap

        Panel
        {
            title: "LLAMAR A UN AGV"
            Layout.fillWidth: true
            Layout.preferredHeight: Theme.touchCritical + 3 * Theme.spacing + 28

            CallButton
            {
                callPoint: Fleet.lacquer
                Layout.fillWidth: true
            }
        }

        Panel
        {
            title: "AGV"
            Layout.fillWidth: true
            Layout.fillHeight: true

            Repeater
            {
                model: Fleet.agvs
                AgvCard
                {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                }
            }
        }
    }

    Panel
    {
        title: "ALARMAS"
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.preferredWidth: 1

        AlarmList
        {
            Layout.fillWidth: true
            Layout.fillHeight: true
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
        //Reborde como el de los botones solo si se puede tocar
        border.color: Theme.border
        border.width: card.clickable ? Theme.borderWidth : 0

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

    //Detalle de una alarma: causa, ubicación, acción correctiva y botones
    component AlarmPopup: Popup
    {
        id: popup

        property string key
        property alarm info
        property bool confirming: false //Segundo paso de "RUTA LIBRE"
        property string warning
        //Sin sesión solo se puede consultar. Las averías son cosa del técnico
        readonly property bool canAcknowledge: Session.loggedIn && (!info.technicianOnly || Session.isTechnician)

        function show(alarmKey)
        {
            key = alarmKey
            info = Fleet.alarms.get(alarmKey)
            confirming = false
            warning = ""
            open()
        }

        //Si la atienden en otro terminal mientras se está leyendo, ya no hay nada que hacer aquí
        Connections
        {
            target: Fleet.alarms
            enabled: popup.opened
            function onCountChanged()
            {
                if (Fleet.alarms.get(popup.key).key !== "")
                    return
                popup.close()
                Fleet.message("La alarma ya se ha atendido en otro terminal")
            }
        }

        anchors.centerIn: Overlay.overlay
        width: 760
        modal: true
        focus: true
        padding: Theme.gap * 2

        background: Rectangle { color: Theme.card; radius: Theme.radius; border.color: Theme.priorityColor(popup.info.priority); border.width: 6 }

        contentItem: ColumnLayout
        {
            spacing: Theme.gap

            RowLayout
            {
                spacing: Theme.gap
                Rectangle
                {
                    Layout.preferredWidth: 64
                    Layout.preferredHeight: 64
                    radius: Theme.radius
                    color: Theme.priorityColor(popup.info.priority)
                    Icon
                    {
                        anchors.centerIn: parent
                        width: 44
                        height: 44
                        name: Theme.priorityIcon(popup.info.priority)
                        color: Theme.textOn(parent.color)
                    }
                }
                HmiText
                {
                    Layout.fillWidth: true
                    text: popup.info.title
                    wrapMode: Text.WordWrap
                    font.bold: true
                    font.pixelSize: Theme.fontLarge
                }
            }
            Field { label: "Causa"; value: popup.info.cause }
            Field { label: "Ubicación"; value: popup.info.location }
            Field { label: "Qué hacer"; value: popup.info.action }
            Field { label: "Hora"; value: Qt.formatDateTime(popup.info.time, "dd/MM/yyyy hh:mm:ss") }

            HmiText
            {
                visible: !popup.canAcknowledge
                text: !Session.loggedIn ? "Para atenderla hay que iniciar sesión" : "Solo un técnico puede reconocer una avería"
                color: Theme.textSecondary
            }

            Rectangle
            {
                Layout.fillWidth: true
                Layout.preferredHeight: 50
                visible: popup.warning !== ""
                color: Theme.warning
                radius: Theme.radius
                HmiText
                {
                    anchors.centerIn: parent
                    text: popup.warning
                    color: Theme.textOn(parent.color)
                    font.bold: true
                }
            }

            RowLayout
            {
                Layout.fillWidth: true
                Layout.topMargin: Theme.gap
                spacing: Theme.gap

                HmiButton
                {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    text: "CERRAR"
                    onClicked: popup.close()
                }
                HmiButton
                {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    visible: popup.info.isObstacle && popup.canAcknowledge
                    fill: popup.confirming ? Theme.success : Theme.control
                    text: popup.confirming ? "CONFIRMAR: REANUDAR AGV" : "RUTA LIBRE"
                    onClicked:
                    {
                        if (!Fleet.routeIsClear(popup.info.agvId))
                        {
                            popup.confirming = false
                            popup.warning = "El AGV sigue detectando el obstáculo"
                        }
                        else if (!popup.confirming)
                        {
                            popup.warning = ""
                            popup.confirming = true
                        }
                        else
                        {
                            Fleet.resume(popup.info.agvId)
                            Fleet.acknowledge(popup.key)
                            popup.close()
                        }
                    }
                }
                HmiButton
                {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    visible: popup.canAcknowledge
                    text: "RECONOCER"
                    onClicked:
                    {
                        Fleet.acknowledge(popup.key)
                        popup.close()
                    }
                }
            }
        }
    }

    component Field: HmiText
    {
        property string label
        property string value
        Layout.fillWidth: true
        visible: value !== ""
        text: "<b>" + label + ":</b> " + value
        textFormat: Text.StyledText
        wrapMode: Text.WordWrap
        font.pixelSize: Theme.fontNormal
    }

    //Alarmas vigentes, la más grave arriba. Según ISA-18.2, el indicador de las no reconocidas
    //parpadea (todas a la vez) y el texto queda fijo para poder leerlo. Al tocar una se abre
    //su detalle
    component AlarmList: Item
    {
        id: root
        property bool lit: true

        Timer
        {
            interval: Theme.blinkPeriod
            repeat: true
            running: Fleet.alarms.count > 0
            onTriggered: root.lit = !root.lit
        }

        HmiText
        {
            anchors.centerIn: parent
            visible: Fleet.alarms.count === 0
            text: "Sin alarmas"
            color: Theme.textSecondary
        }

        ListView
        {
            id: list
            anchors.fill: parent
            model: Fleet.alarms
            spacing: Theme.spacing
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: HmiScrollBar {}

            delegate: Rectangle
            {
                id: row
                required property string key
                required property string title
                required property string action
                required property int priority
                required property bool active
                required property bool acknowledged
                required property date time
                readonly property color signalColor: Theme.priorityColor(priority)

                width: list.width - (list.contentHeight > list.height ? 40 : 0)
                height: Theme.touch
                radius: Theme.radius
                color: tap.pressed ? Theme.controlPressed : Theme.card
                border.color: signalColor
                border.width: Theme.borderWidth

                Rectangle
                {
                    id: signal
                    readonly property bool on: row.acknowledged || root.lit
                    width: 64
                    height: parent.height
                    radius: Theme.radius
                    color: on ? row.signalColor : Theme.card
                    border.color: row.signalColor
                    border.width: Theme.borderWidth
                    Icon
                    {
                        anchors.centerIn: parent
                        width: 44
                        height: 44
                        name: Theme.priorityIcon(row.priority)
                        color: signal.on ? Theme.textOn(row.signalColor) : Theme.text
                    }
                }

                Column
                {
                    anchors.left: signal.right
                    anchors.right: parent.right
                    anchors.margins: Theme.spacing
                    anchors.leftMargin: Theme.gap
                    anchors.verticalCenter: parent.verticalCenter

                    HmiText
                    {
                        width: parent.width
                        text: row.title
                        elide: Text.ElideRight
                        font.bold: true
                    }
                    HmiText
                    {
                        width: parent.width
                        text: row.action
                        wrapMode: Text.WordWrap
                        maximumLineCount: 2
                        elide: Text.ElideRight
                        lineHeight: 0.9
                    }
                    HmiText
                    {
                        width: parent.width
                        text: Qt.formatTime(row.time, "hh:mm") + " · "
                              + (!row.active ? "Resuelta, sin reconocer" : row.acknowledged ? "Reconocida" : "Sin reconocer")
                        color: Theme.textSecondary
                        elide: Text.ElideRight
                        font.pixelSize: 18
                    }
                }

                TapHandler { id: tap; onTapped: popup.show(row.key) }
            }
        }

        AlarmPopup { id: popup }
    }

    //Botón de llamada de un puesto. Parpadea en verde mientras la llamada está en
    //curso y se pone azul cuando espera al operario: cargar la cesta o mandar el AGV
    component CallButton: Button
    {
        id: button

        required property CallPoint callPoint
        signal loadRequested()         //Hay que abrir la pantalla de carga
        signal storeRequested()        //Hay que abrir la de guardar la cesta en el almacén
        property bool lit: false
        readonly property color fill: pressed ? Theme.controlPressed : lit ? Theme.success
                                    : callPoint.ready ? Theme.info : Theme.control

        implicitHeight: Theme.touchCritical
        enabled: Session.loggedIn     //Sin sesión es solo de lectura
        opacity: enabled ? 1 : 0.5
        text: callPoint.text
        onClicked: callPoint.awaitingLoad ? loadRequested()
                 : callPoint.awaitingStore ? storeRequested() : callPoint.press()

        Timer
        {
            interval: Theme.blinkPeriod
            repeat: true
            running: button.callPoint.inProgress
            onTriggered: button.lit = !button.lit
            onRunningChanged: button.lit = running
        }

        background: Rectangle
        {
            color: button.fill
            radius: Theme.radius
            border.color: Theme.border
            border.width: Theme.borderWidth
        }

        contentItem: Item
        {
            Column
            {
                width: parent.width
                anchors.verticalCenter: parent.verticalCenter
                HmiText
                {
                    width: parent.width
                    text: button.text
                    color: Theme.textOn(button.fill)
                    fontSizeMode: Text.HorizontalFit
                    minimumPixelSize: Theme.fontSmall
                    font.bold: true
                    font.pixelSize: Theme.fontLarge
                    horizontalAlignment: Text.AlignHCenter
                }
                HmiText
                {
                    width: parent.width
                    visible: text !== ""
                    text: button.callPoint.detail
                    color: Theme.textOn(button.fill)
                    elide: Text.ElideRight
                    font.pixelSize: Theme.fontNormal
                    horizontalAlignment: Text.AlignHCenter
                }
            }
        }
    }

    //Texto con la tipografía del proyecto
    component HmiText: Text
    {
        color: Theme.text
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontSmall
    }

    component HmiButton: Button
    {
        id: button
        property color fill: Theme.control

        implicitHeight: Theme.touch
        implicitWidth: Theme.touch
        padding: Theme.spacing
        opacity: enabled ? 1 : 0.5
        font.family: Theme.fontFamily
        font.bold: true
        font.pixelSize: Theme.fontNormal

        background: Rectangle
        {
            color: button.pressed ? Theme.controlPressed : button.fill
            border.color: Theme.border
            border.width: Theme.borderWidth
            radius: Theme.radius
        }
        contentItem: HmiText
        {
            text: button.text
            color: Theme.textOn(button.pressed ? Theme.controlPressed : button.fill)
            font: button.font
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
    }

    //Barra de desplazamiento ancha y con contraste. Solo se ve si hay algo que desplazar
    component HmiScrollBar: ScrollBar
    {
        id: bar
        readonly property int thickness: 32

        implicitWidth: thickness
        implicitHeight: thickness
        minimumSize: 0.15
        policy: size < 1 ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff

        contentItem: Rectangle
        {
            radius: Theme.radius
            color: bar.pressed ? Theme.text : Theme.neutral
        }
        background: Rectangle
        {
            radius: Theme.radius
            color: Theme.control
        }
    }

    //Icono dibujado: cada estado tiene una forma distinta además de un color (RNF-02).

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
