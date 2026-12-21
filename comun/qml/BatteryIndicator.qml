import QtQuick

//Batería. Con batería baja se pone amarilla
Rectangle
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
