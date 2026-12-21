import QtQuick
import QtQuick.Layouts

//Una línea de un pedido: qué es, cuánto se ha entregado y dónde está el resto
ColumnLayout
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
