import QtQuick
import QtQuick.Layouts
import AgvComun

//Métricas de los operarios de lacado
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
            title: "CESTAS Y PERFILES DE HOY"
            Layout.fillWidth: true
            Layout.fillHeight: true

            ChartCard
            {
                figures: [
                    { label: "Cestas descargadas", value: Fleet.production.basketsUnloaded },
                    { label: "Perfiles descargados", value: Fleet.production.profilesUnloaded }
                ]
                chartTitle: "Perfiles descargados por hora"
                role: "profilesUnloaded"
            }
        }

        Panel
        {
            title: "ESPERA DESDE QUE SE LLAMA AL AGV"
            Layout.fillWidth: true
            Layout.fillHeight: true

            ChartCard
            {
                figures: [
                    { label: "Espera media", value: Fleet.production.averageWait }
                ]
                chartTitle: "Espera media por hora, en segundos"
                role: "wait"
            }
        }
    }
}
