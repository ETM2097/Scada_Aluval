pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts

//Totales de hoy y su gráfica por horas
Rectangle
{
    id: card
    property var figures: []        //Lista de { label, value }
    property string chartTitle
    property string role            //Dato de Fleet.production.hours que se dibuja

    Layout.fillWidth: true
    Layout.fillHeight: true
    color: Theme.card
    radius: Theme.radius

    ColumnLayout
    {
        anchors.fill: parent
        anchors.margins: Theme.spacing
        anchors.leftMargin: Theme.gap
        anchors.rightMargin: Theme.gap
        spacing: Theme.spacing

        RowLayout
        {
            Repeater
            {
                model: card.figures
                Column
                {
                    id: figure
                    required property var modelData
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    HmiText { text: figure.modelData.label; color: Theme.textSecondary }
                    HmiText { text: figure.modelData.value; font.bold: true; font.pixelSize: Theme.fontLarge }
                }
            }
        }
        HmiText { text: card.chartTitle; font.bold: true }
        BarChart
        {
            Layout.fillWidth: true
            Layout.fillHeight: true
            rows: Fleet.production.hours
            role: card.role
        }
    }
}
