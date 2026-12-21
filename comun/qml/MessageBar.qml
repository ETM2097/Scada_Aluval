import QtQuick
import QtQuick.Controls.Basic

//Aviso breve cuando una orden no se puede cumplir. Sale por encima de cualquier ventana
Popup
{
    id: bar
    parent: Overlay.overlay
    x: (parent.width - width) / 2
    y: parent.height - height - Theme.gap
    z: 100
    height: 56
    leftPadding: 30
    rightPadding: 30
    closePolicy: Popup.NoAutoClose

    background: Rectangle
    {
        radius: Theme.radius
        color: Theme.warning
        border.color: Theme.border
        border.width: Theme.borderWidth
    }
    contentItem: HmiText
    {
        id: label
        verticalAlignment: Text.AlignVCenter
        font.bold: true
        font.pixelSize: Theme.fontNormal
        TapHandler { onTapped: bar.close() }
    }

    Timer { id: timer; interval: 4000; onTriggered: bar.close() }
    Connections
    {
        target: Fleet
        function onMessage(text)
        {
            label.text = text
            bar.open()
            timer.restart()
        }
    }
    //Al cerrar la sesión no debe quedar un aviso de otro operario
    Connections { target: Session; function onChanged() { bar.close() } }
}
