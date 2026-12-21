pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

//Órdenes a un AGV concreto (solo en la pantalla de la grúa)
Popup
{
    id: popup

    property int agvId

    function show(id)
    {
        agvId = id
        open()
    }

    anchors.centerIn: Overlay.overlay
    width: 560
    height: 400
    modal: true
    focus: true
    padding: Theme.gap

    background: Rectangle { color: Theme.panel; radius: Theme.radius; border.color: Theme.border; border.width: Theme.borderWidth }

    contentItem: ColumnLayout
    {
        spacing: Theme.gap

        //La misma tarjeta que en métricas, siempre al día, con el botón de recarga
        Repeater
        {
            model: Fleet.agvs
            AgvMetricsCard
            {
                visible: agvId === popup.agvId
                canCharge: true
                Layout.fillWidth: true
                Layout.fillHeight: true
            }
        }
        HmiButton
        {
            Layout.fillWidth: true
            text: "CERRAR"
            onClicked: popup.close()
        }
    }
}
