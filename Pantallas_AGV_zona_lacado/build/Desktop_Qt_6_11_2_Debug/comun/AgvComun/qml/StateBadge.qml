import QtQuick
import QtQuick.Layouts

//Estado de un AGV: color, icono y texto
Rectangle
{
    id: badge
    required property int agvState
    required property string text

    color: Theme.stateColor(agvState)
    radius: Theme.radius

    RowLayout
    {
        anchors.fill: parent
        anchors.margins: Theme.spacing
        anchors.leftMargin: Theme.gap
        spacing: Theme.gap

        Icon
        {
            name: Theme.stateIcon(badge.agvState)
            color: Theme.textOn(badge.color)
        }
        HmiText
        {
            Layout.fillWidth: true
            text: badge.text
            color: Theme.textOn(badge.color)
            elide: Text.ElideRight
            font.bold: true
            font.pixelSize: Theme.fontNormal
        }
    }
}
