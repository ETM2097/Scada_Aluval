import QtQuick
import QtQuick.Controls.Basic

//Botón del menú lateral: icono y nombre. El activo se distingue por fondo, marca y negrita
Button
{
    id: button
    property url source      //Imagen, o bien
    property string iconName //un icono de Icon.qml
    property bool active: false

    implicitWidth: Theme.touch
    implicitHeight: Theme.touch
    padding: Theme.spacing

    background: Rectangle
    {
        color: button.pressed ? Theme.controlPressed : button.active ? Theme.card : Theme.control
        radius: Theme.radius
        border.color: Theme.border
        border.width: button.active ? Theme.borderWidth : 0

        Rectangle
        {
            visible: button.active
            width: 8
            height: parent.height
            radius: Theme.radius
            color: Theme.border
        }
    }

    contentItem: Item
    {
        Image
        {
            anchors.horizontalCenter: parent.horizontalCenter
            width: 66
            height: 66
            source: button.source
            sourceSize: Qt.size(132, 132)
            fillMode: Image.PreserveAspectFit
        }
        Icon
        {
            visible: name !== ""
            name: button.iconName
            anchors.horizontalCenter: parent.horizontalCenter
            y: 9
            width: 48
            height: 48
        }
        HmiText
        {
            anchors.bottom: parent.bottom
            anchors.horizontalCenter: parent.horizontalCenter
            text: button.text
            font.bold: button.active
        }
    }
}
