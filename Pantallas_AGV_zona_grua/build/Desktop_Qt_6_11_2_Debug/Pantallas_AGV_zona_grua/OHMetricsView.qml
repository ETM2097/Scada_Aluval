import QtQuick
import QtQuick.Layouts
import AgvComun

//Métricas del operador de la grúa
RowLayout
{
    spacing: Theme.gap

    Panel
    {
        title: "AGV"
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.preferredWidth: 1

        Repeater
        {
            model: Fleet.agvs
            AgvMetricsCard
            {
                Layout.fillWidth: true
                Layout.fillHeight: true
                canCharge: true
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
            title: "PEDIDOS DE HOY"
            Layout.fillWidth: true
            Layout.fillHeight: true

            ChartCard
            {
                figures: [
                    { label: "Terminados", value: Fleet.production.ordersDone },
                    { label: "Pendientes", value: Fleet.production.ordersLeft }
                ]
                chartTitle: "Pedidos terminados por hora"
                role: "ordersDone"
            }
        }

        Panel
        {
            title: "CESTAS DE HOY"
            Layout.fillWidth: true
            Layout.fillHeight: true

            ChartCard
            {
                figures: [
                    { label: "Cargadas", value: Fleet.production.basketsLoaded },
                    { label: "En el almacén", value: Fleet.production.basketsStored }
                ]
                chartTitle: "Cestas cargadas por hora"
                role: "basketsLoaded"
            }
        }
    }
}
