import QtQuick
import QtQuick.Layouts

//Tarjeta resumida de un AGV para las pantallas de trabajo.
Rectangle
{
    id: card

    required property int agvId
    required property int agvState
    required property string stateText
    required property string batteryText
    required property bool lowBattery
    required property string location
    required property string eta

    property alias clickable: mouse.enabled
    signal clicked()

    implicitHeight: Theme.touch
    color: mouse.pressed ? Theme.controlPressed : Theme.card
    radius: Theme.radius
    //Reborde como el de los botones solo si se puede tocar
    border.color: Theme.border
    border.width: card.clickable ? Theme.borderWidth : 0

    RowLayout
    {
        anchors.fill: parent
        anchors.margins: Theme.spacing
        spacing: Theme.gap

        HmiText
        {
            Layout.preferredWidth: 56
            text: "#" + card.agvId
            font.bold: true
            font.pixelSize: Theme.fontHuge
        }

        //Columnas de ancho fijo a los lados
        ColumnLayout
        {
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            spacing: Theme.spacing

            StateBadge
            {
                Layout.fillWidth: true
                Layout.fillHeight: true
                agvState: card.agvState
                text: card.stateText
            }
            HmiText
            {
                Layout.fillWidth: true
                text: card.location
                fontSizeMode: Text.HorizontalFit
                minimumPixelSize: 16
                elide: Text.ElideRight
            }
        }

        //Batería y tiempo que falta para terminar la acción en curso (RF-15)
        ColumnLayout
        {
            Layout.rightMargin: 6
            Layout.fillWidth: false
            Layout.preferredWidth: 92
            spacing: Theme.spacing
            BatteryIndicator
            {
                text: card.batteryText
                low: card.lowBattery
            }
            HmiText
            {
                Layout.fillWidth: true
                text: card.eta === "" ? "--:--" : card.eta
                horizontalAlignment: Text.AlignHCenter
                font.bold: true
                font.pixelSize: Theme.fontLarge
            }
        }
    }

    MouseArea
    {
        id: mouse
        anchors.fill: parent
        enabled: false
        onClicked: card.clicked()
    }
}
