pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic

//Alarmas vigentes, la más grave arriba. Según ISA-18.2, el indicador de las no reconocidas
//parpadea (todas a la vez) y el texto queda fijo para poder leerlo. Al tocar una se abre
//su detalle
Item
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
