pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import AgvComun
import QtQuick.Controls.Basic
import QtQuick.Shapes

//Métricas del operador de la grúa
RowLayout
{
    spacing: Theme.gap

    Panel
    {
        title: "AGV"
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.preferredWidth: 1

        Repeater
        {
            model: Fleet.agvs
            AgvMetricsCard
            {
                Layout.fillWidth: true
                Layout.fillHeight: true
                canCharge: Session.loggedIn
            }
        }
    }

    ColumnLayout
    {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.preferredWidth: 1
        spacing: Theme.gap

        Panel
        {
            title: "PEDIDOS DE HOY"
            Layout.fillWidth: true
            Layout.fillHeight: true

            ChartCard
            {
                figures: [
                    { label: "Terminados", value: Fleet.production.ordersDone },
                    { label: "Pendientes", value: Fleet.production.ordersLeft }
                ]
                chartTitle: "Pedidos terminados por hora"
                role: "ordersDone"
            }
        }

        Panel
        {
            title: "CESTAS DE HOY"
            Layout.fillWidth: true
            Layout.fillHeight: true

            ChartCard
            {
                figures: [
                    { label: "Cargadas", value: Fleet.production.basketsLoaded },
                    { label: "En el almacén", value: Fleet.production.basketsStored }
                ]
                chartTitle: "Cestas cargadas por hora"
                role: "basketsLoaded"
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

    //Tarjeta detallada de un AGV para las pantallas de métricas.
    component AgvMetricsCard: Rectangle
    {
        id: card

        required property int agvId
        required property int agvState
        required property string stateText
        required property string batteryText
        required property bool lowBattery
        required property string location
        required property string eta
        required property string loadText
        required property bool chargeRequested

        //Solo el operador de la grúa puede mandar un AGV a recargar
        property bool canCharge: false

        color: Theme.card
        radius: Theme.radius

        ColumnLayout
        {
            anchors.fill: parent
            anchors.margins: Theme.spacing
            spacing: Theme.spacing

            RowLayout
            {
                spacing: Theme.gap
                HmiText
                {
                    text: "#" + card.agvId
                    font.bold: true
                    font.pixelSize: Theme.fontHuge
                }
                StateBadge
                {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 50
                    agvState: card.agvState
                    text: card.stateText
                }
                BatteryIndicator
                {
                    Layout.rightMargin: 6
                    text: card.batteryText
                    low: card.lowBattery
                }
            }

            RowLayout
            {
                Layout.fillWidth: true
                Layout.fillHeight: true
                spacing: Theme.gap

                ColumnLayout
                {
                    Layout.alignment: Qt.AlignTop
                    spacing: 2
                    HmiText
                    {
                        Layout.fillWidth: true
                        text: card.loadText
                        fontSizeMode: Text.HorizontalFit
                        minimumPixelSize: 16
                        elide: Text.ElideRight
                    }
                    HmiText
                    {
                        Layout.fillWidth: true
                        text: card.location
                        color: Theme.textSecondary
                        fontSizeMode: Text.HorizontalFit
                        minimumPixelSize: 16
                        elide: Text.ElideRight
                    }
                    HmiText
                    {
                        text: "Tiempo restante: " + (card.eta === "" ? "--:--" : card.eta)
                        font.bold: true
                    }
                }

                HmiButton
                {
                    readonly property bool charging: card.agvState === Agv.State.GoingToCharge || card.agvState === Agv.State.Charging
                    readonly property bool ordered: charging || card.chargeRequested
                    visible: card.canCharge
                    Layout.preferredWidth: 150
                    Layout.alignment: Qt.AlignBottom
                    text: charging ? "EN RECARGA" : ordered ? "RECARGA PEDIDA" : "RECARGAR"
                    fill: ordered ? Theme.success : Theme.control //Verde: orden dada
                    font.pixelSize: Theme.fontSmall
                    onClicked: if (!ordered) Fleet.sendToCharge(card.agvId)
                }
            }
        }
    }

    //Barras por hora, con el valor encima de cada una. Los textos van en el color del texto
    component BarChart: Item
    {
        id: chart
        property var rows: []           //Lista de { label, <role> }
        property string role

        readonly property real maximum: Math.max(1, ...rows.map(row => row[role] ?? 0))
        readonly property int labelHeight: 28

        Row
        {
            id: bars
            anchors.fill: parent
            Repeater
            {
                model: chart.rows
                Item
                {
                    id: slot
                    required property var modelData
                    readonly property var value: modelData[chart.role] //undefined: sin datos en esa hora
                    width: chart.width / Math.max(4, chart.rows.length)
                    height: chart.height

                    HmiText
                    {
                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.bottom: bar.top
                        text: slot.value ?? "–"
                        font.bold: true
                    }
                    Rectangle
                    {
                        id: bar
                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.bottom: parent.bottom
                        anchors.bottomMargin: chart.labelHeight
                        width: 24
                        height: (chart.height - 2 * chart.labelHeight) * (slot.value ?? 0) / chart.maximum
                        topLeftRadius: 4
                        topRightRadius: 4
                        color: Theme.neutral
                    }
                    HmiText
                    {
                        anchors.horizontalCenter: parent.horizontalCenter
                        anchors.bottom: parent.bottom
                        text: slot.modelData.label
                        color: Theme.textSecondary
                    }
                }
            }
        }
        Rectangle
        {
            anchors.bottom: parent.bottom
            anchors.bottomMargin: chart.labelHeight
            width: parent.width
            height: 1
            color: Theme.border
        }
    }

    //Totales de hoy y su gráfica por horas
    component ChartCard: Rectangle
    {
        id: card
        property var figures: []        //Lista de { label, value }
        property string chartTitle
        property string role            //Dato de Fleet.production.hours que se dibuja

        Layout.fillWidth: true
        Layout.fillHeight: true
        color: Theme.card
        radius: Theme.radius

        ColumnLayout
        {
            anchors.fill: parent
            anchors.margins: Theme.spacing
            anchors.leftMargin: Theme.gap
            anchors.rightMargin: Theme.gap
            spacing: Theme.spacing

            RowLayout
            {
                Repeater
                {
                    model: card.figures
                    Column
                    {
                        id: figure
                        required property var modelData
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        HmiText { text: figure.modelData.label; color: Theme.textSecondary }
                        HmiText { text: figure.modelData.value; font.bold: true; font.pixelSize: Theme.fontLarge }
                    }
                }
            }
            HmiText { text: card.chartTitle; font.bold: true }
            BarChart
            {
                Layout.fillWidth: true
                Layout.fillHeight: true
                rows: Fleet.production.hours
                role: card.role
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
