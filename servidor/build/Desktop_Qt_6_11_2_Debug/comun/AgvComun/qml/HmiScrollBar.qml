import QtQuick
import QtQuick.Controls.Basic

//Barra de desplazamiento ancha y con contraste. Solo se ve si hay algo que desplazar
ScrollBar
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
