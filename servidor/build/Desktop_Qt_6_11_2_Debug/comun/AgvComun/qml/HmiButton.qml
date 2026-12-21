import QtQuick
import QtQuick.Controls.Basic

Button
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
