import QtQuick
import QtQuick.Layouts
import AgvComun

//Trabajo del operador de la grúa: lo que tiene que mover y las órdenes a la izquierda,
//cómo están los AGV y las alarmas a la derecha
RowLayout
{
    spacing: Theme.gap

    ColumnLayout
    {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.preferredWidth: 1
        spacing: Theme.gap

        Panel
        {
            id: order_panel
            readonly property var order: Fleet.production.currentOrder
            title: "PEDIDO ACTUAL" + (order.number ? " · " + order.number : "")
            Layout.fillWidth: true
            Layout.fillHeight: true

            //El más antiguo del que quedan cestas por enviar a lacado
            Rectangle
            {
                Layout.fillWidth: true
                Layout.fillHeight: true
                color: Theme.card
                radius: Theme.radius
                HmiText
                {
                    anchors.centerIn: parent
                    visible: !order_panel.order.number
                    text: "No quedan pedidos por enviar"
                    color: Theme.textSecondary
                }
                ColumnLayout
                {
                    anchors.fill: parent
                    anchors.margins: Theme.spacing
                    anchors.leftMargin: Theme.gap
                    anchors.rightMargin: Theme.gap
                    visible: !!order_panel.order.number
                    spacing: Theme.spacing
                    HmiText
                    {
                        Layout.fillWidth: true
                        text: order_panel.order.company ?? ""
                        elide: Text.ElideRight
                    }
                    Repeater
                    {
                        model: order_panel.order.lines ?? []
                        OrderLineItem
                        {
                            required property var modelData
                            Layout.fillWidth: true
                            line: modelData
                            compact: true
                        }
                    }
                    Item { Layout.fillHeight: true }
                }
            }
        }

        Panel
        {
            title: "LLAMAR A UN AGV"
            Layout.fillWidth: true
            Layout.preferredHeight: 2 * Theme.touchCritical + 5 * Theme.spacing + 28

            CallButton
            {
                callPoint: Fleet.oven
                onLoadRequested: oven_popup.open()
                Layout.fillWidth: true
            }
            CallButton
            {
                callPoint: Fleet.storage
                onLoadRequested: storage_popup.open()
                Layout.fillWidth: true
            }
        }
    }

    ColumnLayout
    {
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.preferredWidth: 1
        spacing: Theme.gap

        Panel
        {
            title: "AGV"
            Layout.fillWidth: true
            Layout.preferredHeight: 3 * Theme.touch + 5 * Theme.spacing + 28

            //Al tocar una tarjeta se abren las órdenes de ese AGV
            Repeater
            {
                model: Fleet.agvs
                AgvCard
                {
                    Layout.fillWidth: true
                    clickable: true
                    onClicked: agv_popup.show(agvId)
                }
            }
        }

        Panel
        {
            title: "ALARMAS"
            Layout.fillWidth: true
            Layout.fillHeight: true

            AlarmList
            {
                Layout.fillWidth: true
                Layout.fillHeight: true
            }
        }
    }

    AgvControlPopup { id: agv_popup }
    LoadPopup { id: oven_popup; callPoint: Fleet.oven; fromOven: true }
    LoadPopup { id: storage_popup; callPoint: Fleet.storage; fromOven: false }
}
