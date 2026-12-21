pragma ComponentBehavior: Bound
import QtQuick

//Barras por hora, con el valor encima de cada una. Los textos van en el color del texto
Item
{
    id: chart
    property var rows: []           //Lista de { label, <role> }
    property string role

    readonly property real maximum: Math.max(1, ...rows.map(row => row[role] ?? 0))
    readonly property int labelHeight: 28

    Row
    {
        id: bars
        anchors.fill: parent
        Repeater
        {
            model: chart.rows
            Item
            {
                id: slot
                required property var modelData
                readonly property var value: modelData[chart.role] //undefined: sin datos en esa hora
                width: chart.width / Math.max(4, chart.rows.length)
                height: chart.height

                HmiText
                {
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: bar.top
                    text: slot.value ?? "–"
                    font.bold: true
                }
                Rectangle
                {
                    id: bar
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom
                    anchors.bottomMargin: chart.labelHeight
                    width: 24
                    height: (chart.height - 2 * chart.labelHeight) * (slot.value ?? 0) / chart.maximum
                    topLeftRadius: 4
                    topRightRadius: 4
                    color: Theme.neutral
                }
                HmiText
                {
                    anchors.horizontalCenter: parent.horizontalCenter
                    anchors.bottom: parent.bottom
                    text: slot.modelData.label
                    color: Theme.textSecondary
                }
            }
        }
    }
    Rectangle
    {
        anchors.bottom: parent.bottom
        anchors.bottomMargin: chart.labelHeight
        width: parent.width
        height: 1
        color: Theme.border
    }
}
