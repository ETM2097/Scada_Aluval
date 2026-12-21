import QtQuick
import QtQuick.Layouts
import AgvComun

//Trabajo de los operarios de lacado: órdenes y AGV a la izquierda, alarmas a la derecha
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
            title: "LLAMAR A UN AGV"
            Layout.fillWidth: true
            Layout.preferredHeight: Theme.touchCritical + 3 * Theme.spacing + 28

            CallButton
            {
                callPoint: Fleet.lacquer
                Layout.fillWidth: true
            }
        }

        Panel
        {
            title: "AGV"
            Layout.fillWidth: true
            Layout.fillHeight: true

            Repeater
            {
                model: Fleet.agvs
                AgvCard
                {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                }
            }
        }
    }

    Panel
    {
        title: "ALARMAS"
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.preferredWidth: 1

        AlarmList
        {
            Layout.fillWidth: true
            Layout.fillHeight: true
        }
    }
}
