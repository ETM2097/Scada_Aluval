import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import AgvComun
import QtQuick.Shapes

//Pedidos de la jornada: primero los que faltan, al final los terminados
Panel
{
    title: "PEDIDOS DE HOY"

    ListView
    {
        id: list
        Layout.fillWidth: true
        Layout.fillHeight: true
        orientation: ListView.Horizontal
        model: Fleet.production.orders
        spacing: Theme.spacing
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        //Barra ancha, para poder arrastrarla con guantes
        ScrollBar.horizontal: HmiScrollBar {}
        delegate: OrderCard
        {
            width: 340
            height: list.height - 32 - Theme.spacing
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

    //Una línea de un pedido: qué es, cuánto se ha entregado y dónde está el resto
    component OrderLineItem: ColumnLayout
    {
        id: item
        required property var line      //profiles, delivered, product, status

        property bool compact: false   //Cantidad y ubicación en la misma línea

        spacing: 2

        HmiText
        {
            Layout.fillWidth: true
            text: item.line.product
            font.bold: true
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: 16
            elide: Text.ElideRight
        }
        Rectangle
        {
            Layout.fillWidth: true
            Layout.preferredHeight: 12
            radius: Theme.radius
            color: Theme.control
            border.color: Theme.border
            Rectangle
            {
                width: parent.width * Math.min(1, item.line.delivered / item.line.profiles)
                height: parent.height
                radius: Theme.radius
                color: Theme.neutral
            }
        }
        GridLayout
        {
            columns: item.compact ? 2 : 1
            columnSpacing: Theme.gap
            rowSpacing: 2
            HmiText { text: item.line.delivered + " de " + item.line.profiles + " entregados" }
            HmiText
            {
                Layout.fillWidth: true
                visible: item.line.delivered < item.line.profiles
                text: item.line.status
                color: Theme.textSecondary
                elide: Text.ElideRight
                horizontalAlignment: item.compact ? Text.AlignRight : Text.AlignLeft
            }
        }
    }

    //Tarjeta de un pedido. Las propiedades required las rellena Fleet.production.orders
    component OrderCard: Rectangle
    {
        id: card

        required property string number
        required property string company
        required property string date
        required property bool done
        required property string stateText
        required property var lines

        color: Theme.card
        radius: Theme.radius

        ColumnLayout
        {
            anchors.fill: parent
            anchors.margins: Theme.gap
            spacing: Theme.gap

            HmiText
            {
                text: "PEDIDO " + card.number
                font.bold: true
                font.pixelSize: Theme.fontLarge
            }
            Row
            {
                spacing: Theme.spacing
                Icon
                {
                    anchors.verticalCenter: parent.verticalCenter
                    width: 28
                    height: 28
                    name: card.done ? "done" : card.stateText === "En curso" ? "move" : "wait"
                    color: card.done ? Theme.success : Theme.neutral
                }
                HmiText { text: card.stateText; font.bold: true; font.pixelSize: Theme.fontNormal }
            }
            ColumnLayout
            {
                spacing: 2
                HmiText { text: "Empresa"; color: Theme.textSecondary }
                HmiText
                {
                    Layout.fillWidth: true
                    Layout.preferredHeight: 2 * 28 //Siempre dos líneas: las tarjetas quedan alineadas
                    text: card.company
                    font.bold: true
                    wrapMode: Text.WordWrap
                    maximumLineCount: 2
                    elide: Text.ElideRight
                }
                HmiText { text: "Fecha del pedido"; color: Theme.textSecondary }
                HmiText { text: card.date; font.bold: true }
            }
            Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.border }

            Repeater
            {
                model: card.lines
                OrderLineItem
                {
                    required property var modelData
                    Layout.fillWidth: true
                    line: modelData
                }
            }
            Item { Layout.fillHeight: true }
        }
    }

    //Texto con la tipografía del proyecto
    component HmiText: Text
    {
        color: Theme.text
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontSmall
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
