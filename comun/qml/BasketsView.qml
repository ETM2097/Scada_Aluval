pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

//Consulta de cestas y traslados de hoy (CU-08). Solo informa: no se cambia nada
RowLayout
{
    spacing: Theme.gap

    component List: ListView
    {
        id: list
        property string emptyText
        readonly property bool scrollable: contentHeight > height
        readonly property real rowWidth: width - (scrollable ? 40 : 0)

        Layout.fillWidth: true
        Layout.fillHeight: true
        spacing: Theme.spacing
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: HmiScrollBar {}
        HmiText
        {
            anchors.centerIn: parent
            visible: list.count === 0
            text: list.emptyText
            color: Theme.textSecondary
        }
    }

    Panel
    {
        title: "DÓNDE ESTÁ CADA CESTA"
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.preferredWidth: 1

        List
        {
            id: baskets
            model: Fleet.production.baskets
            emptyText: "No hay cestas"
            delegate: BasketRow { width: baskets.rowWidth }
        }
    }

    Panel
    {
        title: "TRASLADOS DE HOY"
        Layout.fillWidth: true
        Layout.fillHeight: true
        Layout.preferredWidth: 1

        List
        {
            id: transfers
            model: Fleet.production.transfers
            emptyText: "Todavía no hay traslados"
            delegate: Rectangle
            {
                id: row
                required property string title
                required property string route
                required property string times
                required property bool finished

                width: transfers.rowWidth
                height: 100
                radius: Theme.radius
                color: Theme.card

                Icon
                {
                    id: icon
                    anchors.left: parent.left
                    anchors.leftMargin: Theme.gap
                    anchors.verticalCenter: parent.verticalCenter
                    width: 36
                    height: 36
                    name: row.finished ? "done" : "move"
                    color: Theme.neutral
                }
                Column
                {
                    anchors.left: icon.right
                    anchors.right: parent.right
                    anchors.margins: Theme.gap
                    anchors.verticalCenter: parent.verticalCenter
                    HmiText { width: parent.width; text: row.title; font.bold: true; elide: Text.ElideRight }
                    HmiText { width: parent.width; text: row.route; elide: Text.ElideRight }
                    HmiText { width: parent.width; text: row.times; color: Theme.textSecondary; elide: Text.ElideRight }
                }
            }
        }
    }
}
