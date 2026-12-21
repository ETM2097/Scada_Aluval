import QtQuick
import QtQuick.Controls.Basic

//Botón del menú de navegación: icono y nombre. El activo se distingue por fondo, marca y negrita
Button
{
    id: button
    property url source      //Imagen, o bien
    property string iconName //un icono de Icon.qml
    property bool active: false

    implicitWidth: Theme.navButton
    implicitHeight: Theme.touch
    padding: Theme.spacing

    background: Rectangle
    {
        color: button.pressed ? Theme.controlPressed : button.active ? Theme.card : Theme.control
        radius: Theme.radius
        border.color: Theme.border
        border.width: Theme.borderWidth      //Todo lo que se pulsa lleva borde

        //Marca arriba, del lado de la pantalla que se está viendo
        Rectangle
        {
            visible: button.active
            width: parent.width
            height: 8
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
