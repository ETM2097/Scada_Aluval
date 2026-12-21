import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import AgvComun

//Pedidos de la jornada: primero los que faltan, al final los terminados
Panel
{
    title: "PEDIDOS DE HOY"

    ListView
    {
        id: list
        Layout.fillWidth: true
        Layout.fillHeight: true
        orientation: ListView.Horizontal
        model: Fleet.production.orders
        spacing: Theme.spacing
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        //Barra ancha, para poder arrastrarla con guantes
        ScrollBar.horizontal: HmiScrollBar {}
        delegate: OrderCard
        {
            width: 340
            height: list.height - 32 - Theme.spacing
        }
    }
}
