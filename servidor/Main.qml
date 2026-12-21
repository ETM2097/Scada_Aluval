import QtQuick
import QtQuick.Layouts
import AgvComun

//Ventana del servidor: los mandos de la planta simulada.
Window
{
    id: window
    required property var server

    visible: true
    width: 1000
    height: controls.implicitHeight + 2 * Theme.gap
    minimumWidth: 900
    minimumHeight: height
    title: "Servidor AGV ALUVAL (planta simulada)"
    color: Theme.panel

    ColumnLayout
    {
        id: controls
        anchors.fill: parent
        anchors.margins: Theme.gap
        spacing: Theme.gap

        RowLayout
        {
            HmiText { text: "Servidor en " + window.server.address; font.bold: true }
            Item { Layout.fillWidth: true }
            HmiText { text: "Pantallas conectadas: " + window.server.clients; font.bold: true }
        }
        SimulationView
        {
            Layout.fillWidth: true
            plant: Fleet.simulation
        }
    }
}
