pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts

//Mandos de la planta simulada: acelerarla, elegir qué puestos maneja y provocar incidencias
ColumnLayout
{
    id: view
    required property SimulatedPlant plant
    spacing: 12

    component SmallButton: HmiButton
    {
        Layout.fillWidth: true
        Layout.preferredWidth: 1
        implicitHeight: 48
        font.pixelSize: 16
    }

    RowLayout
    {
        Layout.fillWidth: true
        spacing: 10
        Text { text: "Velocidad"; color: Theme.text; font.bold: true; font.pixelSize: 18; Layout.preferredWidth: 100 }
        Repeater
        {
            model: [1, 5, 20]
            SmallButton
            {
                required property int modelData
                text: "×" + modelData
                fill: view.plant && view.plant.speedFactor === modelData ? Theme.info : Theme.control
                onClicked: view.plant.speedFactor = modelData
            }
        }
    }

    RowLayout
    {
        Layout.fillWidth: true
        spacing: 10
        Text { text: "Automático"; color: Theme.text; font.bold: true; font.pixelSize: 18; Layout.preferredWidth: 100 }
        Repeater
        {
            //Puestos sin operario: el simulador pulsa los botones por él
            model: [{ name: "HORNO", station: Agv.Station.Oven }, { name: "ALMACÉN", station: Agv.Station.Storage },
                    { name: "LACADO", station: Agv.Station.Lacquer }]
            SmallButton
            {
                required property var modelData
                text: modelData.name
                fill: view.plant && view.plant.automaticStations.includes(modelData.station) ? Theme.info : Theme.control
                onClicked: view.plant.toggleAutomatic(modelData.station)
            }
        }
    }

    Repeater
    {
        model: Fleet.agvs
        RowLayout
        {
            id: controls
            required property int agvId
            required property int agvState
            property bool obstacle: false
            property bool offline: false
            readonly property bool faulty: agvState === Agv.State.Fault
            Layout.fillWidth: true
            spacing: 10

            Text { text: "AGV #" + controls.agvId; color: Theme.text; font.bold: true; font.pixelSize: 18; Layout.preferredWidth: 100 }
            SmallButton
            {
                text: controls.obstacle ? "QUITAR OBSTÁCULO" : "OBSTÁCULO"
                fill: controls.obstacle ? Theme.high : Theme.control
                onClicked:
                {
                    controls.obstacle = !controls.obstacle
                    view.plant.setObstacle(controls.agvId, controls.obstacle)
                }
            }
            SmallButton
            {
                text: controls.faulty ? "REPARAR" : "AVERÍA"
                fill: controls.faulty ? Theme.critical : Theme.control
                onClicked: view.plant.setFault(controls.agvId, !controls.faulty)
            }
            SmallButton
            {
                text: controls.offline ? "RECONECTAR" : "DESCONECTAR"
                fill: controls.offline ? Theme.high : Theme.control
                onClicked:
                {
                    controls.offline = !controls.offline
                    view.plant.setCommunicationLost(controls.agvId, controls.offline)
                }
            }
            SmallButton
            {
                text: "BATERÍA 15%"
                onClicked: view.plant.setBattery(controls.agvId, 15)
            }
            SmallButton
            {
                text: "BATERÍA 100%"
                onClicked: view.plant.setBattery(controls.agvId, 100)
            }
        }
    }
}
