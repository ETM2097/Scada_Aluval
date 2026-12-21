import QtQuick
import QtQuick.Layouts

//Tarjeta de un pedido. Las propiedades required las rellena Fleet.production.orders
Rectangle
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
