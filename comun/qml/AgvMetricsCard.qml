import QtQuick
import QtQuick.Layouts

//Tarjeta detallada de un AGV para las pantallas de métricas.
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
    required property string loadText
    required property bool chargeRequested

    //Solo el operador de la grúa puede mandar un AGV a recargar
    property bool canCharge: false

    color: Theme.card
    radius: Theme.radius

    ColumnLayout
    {
        anchors.fill: parent
        anchors.margins: Theme.spacing
        spacing: Theme.spacing

        RowLayout
        {
            spacing: Theme.gap
            HmiText
            {
                text: "#" + card.agvId
                font.bold: true
                font.pixelSize: Theme.fontHuge
            }
            StateBadge
            {
                Layout.fillWidth: true
                Layout.preferredHeight: 50
                agvState: card.agvState
                text: card.stateText
            }
            BatteryIndicator
            {
                Layout.rightMargin: 6
                text: card.batteryText
                low: card.lowBattery
            }
        }

        RowLayout
        {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: Theme.gap

            ColumnLayout
            {
                Layout.alignment: Qt.AlignTop
                spacing: 2
                HmiText
                {
                    Layout.fillWidth: true
                    text: card.loadText
                    fontSizeMode: Text.HorizontalFit
                    minimumPixelSize: 16
                    elide: Text.ElideRight
                }
                HmiText
                {
                    Layout.fillWidth: true
                    text: card.location
                    color: Theme.textSecondary
                    fontSizeMode: Text.HorizontalFit
                    minimumPixelSize: 16
                    elide: Text.ElideRight
                }
                HmiText
                {
                    text: "Tiempo restante: " + (card.eta === "" ? "--:--" : card.eta)
                    font.bold: true
                }
            }

            HmiButton
            {
                readonly property bool charging: card.agvState === Agv.State.GoingToCharge || card.agvState === Agv.State.Charging
                readonly property bool ordered: charging || card.chargeRequested
                visible: card.canCharge
                Layout.preferredWidth: 150
                Layout.alignment: Qt.AlignBottom
                text: charging ? "EN RECARGA" : ordered ? "RECARGA PEDIDA" : "RECARGAR"
                fill: ordered ? Theme.success : Theme.control //Verde: orden dada
                font.pixelSize: Theme.fontSmall
                onClicked: if (!ordered) Fleet.sendToCharge(card.agvId)
            }
        }
    }
}
