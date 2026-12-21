import QtQuick
import QtQuick.Layouts

//Región que agrupa elementos relacionados
Rectangle
{
    id: panel
    property string title
    default property alias content: column.data

    color: Theme.panel
    radius: Theme.radius

    ColumnLayout
    {
        id: column
        anchors.fill: parent
        anchors.margins: Theme.spacing
        spacing: Theme.spacing

        HmiText
        {
            visible: panel.title !== ""
            text: panel.title
            font.bold: true
        }
    }
}
