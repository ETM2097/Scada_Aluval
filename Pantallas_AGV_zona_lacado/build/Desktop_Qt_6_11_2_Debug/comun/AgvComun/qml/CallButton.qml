import QtQuick
import QtQuick.Controls.Basic

//Botón de llamada de un puesto. Parpadea en verde mientras la llamada está en
//curso y se pone azul cuando espera al operario: cargar la cesta o mandar el AGV
Button
{
    id: button

    required property CallPoint callPoint
    signal loadRequested()         //Hay que abrir la pantalla de carga
    property bool lit: false
    readonly property color fill: pressed ? Theme.controlPressed : lit ? Theme.success
                                : callPoint.ready ? Theme.info : Theme.control

    implicitHeight: Theme.touchCritical
    text: callPoint.text
    onClicked: callPoint.awaitingLoad ? loadRequested() : callPoint.press()

    Timer
    {
        interval: Theme.blinkPeriod
        repeat: true
        running: button.callPoint.inProgress
        onTriggered: button.lit = !button.lit
        onRunningChanged: button.lit = running
    }

    background: Rectangle
    {
        color: button.fill
        radius: Theme.radius
        border.color: Theme.border
        border.width: Theme.borderWidth
    }

    contentItem: Item
    {
        Column
        {
            width: parent.width
            anchors.verticalCenter: parent.verticalCenter
            HmiText
            {
                width: parent.width
                text: button.text
                color: Theme.textOn(button.fill)
                fontSizeMode: Text.HorizontalFit
                minimumPixelSize: Theme.fontSmall
                font.bold: true
                font.pixelSize: Theme.fontLarge
                horizontalAlignment: Text.AlignHCenter
            }
            HmiText
            {
                width: parent.width
                visible: text !== ""
                text: button.callPoint.detail
                color: Theme.textOn(button.fill)
                elide: Text.ElideRight
                font.pixelSize: Theme.fontNormal
                horizontalAlignment: Text.AlignHCenter
            }
        }
    }
}
