pragma ComponentBehavior: Bound
import QtQuick
import AgvComun
import QtQuick.Controls.Basic
import QtQuick.Layouts
import QtQuick.Shapes

//Consulta de cestas y traslados de hoy (CU-08). Solo informa: no se cambia nada
RowLayout
{
    spacing: Theme.gap

    component List: ListView
    {
        id: list
        property string emptyText
        readonly property bool scrollable: contentHeight > height
        readonly property real rowWidth: width - (scrollable ? 40 : 0)

        Layout.fillWidth: true
        Layout.fillHeight: true
        spacing: Theme.spacing
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: HmiScrollBar {}
        HmiText
        {
            anchors.centerIn: parent
            visible: list.count === 0
            text: list.emptyText
            color: Theme.textSecondary
        }
    }

    Panel
    {
        title: "DÓNDE ESTÁ CADA CESTA"
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.preferredWidth: 1

        List
        {
            id: baskets
            model: Fleet.production.baskets
            emptyText: "No hay cestas"
            delegate: BasketRow { width: baskets.rowWidth }
        }
    }

    Panel
    {
        title: "TRASLADOS DE HOY"
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.preferredWidth: 1

        List
        {
            id: transfers
            model: Fleet.production.transfers
            emptyText: "Todavía no hay traslados"
            delegate: Rectangle
            {
                id: row
                required property string title
                required property string route
                required property string times
                required property bool finished

                width: transfers.rowWidth
                height: 100
                radius: Theme.radius
                color: Theme.card

                Icon
                {
                    id: icon
                    anchors.left: parent.left
                    anchors.leftMargin: Theme.gap
                    anchors.verticalCenter: parent.verticalCenter
                    width: 36
                    height: 36
                    name: row.finished ? "done" : "move"
                    color: Theme.neutral
                }
                Column
                {
                    anchors.left: icon.right
                    anchors.right: parent.right
                    anchors.margins: Theme.gap
                    anchors.verticalCenter: parent.verticalCenter
                    HmiText { width: parent.width; text: row.title; font.bold: true; elide: Text.ElideRight }
                    HmiText { width: parent.width; text: row.route; elide: Text.ElideRight }
                    HmiText { width: parent.width; text: row.times; color: Theme.textSecondary; elide: Text.ElideRight }
                }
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

    //Una cesta: dónde está, qué lleva y de qué pedido es. Las propiedades required las
    //rellenan las listas de cestas de Fleet.production
    component BasketRow: Rectangle
    {
        id: basket

        required property int basketId
        required property string title
        required property string place
        required property string content
        required property string orderText

        property bool selected: false
        property alias clickable: mouse.enabled
        readonly property color foreground: Theme.textOn(color)
        signal clicked()

        height: 100
        radius: Theme.radius
        color: mouse.pressed ? Theme.controlPressed : selected ? Theme.info : Theme.card
        border.color: Theme.border
        border.width: mouse.enabled ? Theme.borderWidth : 0

        HmiText
        {
            id: place_text
            width: 110
            anchors.left: parent.left
            anchors.leftMargin: Theme.spacing
            anchors.verticalCenter: parent.verticalCenter
            horizontalAlignment: Text.AlignHCenter
            text: basket.place
            color: basket.foreground
            font.bold: true
            font.pixelSize: Theme.fontHuge
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: Theme.fontSmall
        }
        Column
        {
            anchors.left: place_text.right
            anchors.right: parent.right
            anchors.margins: Theme.spacing
            anchors.leftMargin: Theme.gap
            anchors.verticalCenter: parent.verticalCenter
            HmiText { width: parent.width; text: basket.title; color: basket.foreground; font.bold: true; elide: Text.ElideRight }
            HmiText
            {
                width: parent.width
                text: basket.content
                color: basket.foreground
                fontSizeMode: Text.HorizontalFit
                minimumPixelSize: 16
                elide: Text.ElideRight
            }
            HmiText
            {
                width: parent.width
                text: basket.orderText
                color: basket.selected ? basket.foreground : Theme.textSecondary
                elide: Text.ElideRight
            }
        }
        MouseArea
        {
            id: mouse
            anchors.fill: parent
            enabled: false
            onClicked: basket.clicked()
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
        id: symbol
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
            scale: Math.min(symbol.width, symbol.height) / 24
            preferredRendererType: Shape.CurveRenderer

            ShapePath
            {
                strokeWidth: -1
                fillColor: symbol.color
                fillRule: ShapePath.OddEvenFill
                PathSvg { path: symbol.paths[symbol.name] ?? "" }
            }
        }
    }
}
