import QtQuick
import QtQuick.Layouts

//Resumen del estado de la planta para la pantalla de inicio. Solo se mira: nada se puede tocar
//hasta iniciar sesión, por eso no hay botones y los textos no piden acciones
ColumnLayout
{
    id: overview
    spacing: Theme.gap

    //Lo que muestra una zona, contado como un hecho y no como una orden
    function stationState(point)
    {
        if (point.awaitingLoad)
            return "AGV ESPERANDO LA CARGA"
        if (point.ready)
            return "AGV LISTO PARA SALIR"
        //Con la zona libre, el texto del botón es una orden: "LLAMAR...", "MANDAR..."
        if (/^(LLAMAR|MANDAR|RETIRAR)/.test(point.text))
            return point.detail === "" ? "Sin llamadas" : point.detail
        return point.text
    }
    function stationDetail(point)
    {
        return point.awaitingLoad || point.ready || /^(LLAMAR|MANDAR|RETIRAR)/.test(point.text) ? "" : point.detail
    }

    component StationRow: Rectangle
    {
        id: row
        required property string name
        required property CallPoint point
        Layout.fillWidth: true
        Layout.fillHeight: true
        color: Theme.card
        radius: Theme.radius

        //Marca a la izquierda: verde mientras hay una llamada en curso, azul si espera al operario
        Rectangle
        {
            width: 8
            height: parent.height
            radius: Theme.radius
            color: row.point.inProgress ? Theme.success : row.point.ready ? Theme.info : Theme.card
        }
        RowLayout
        {
            anchors.fill: parent
            anchors.leftMargin: Theme.gap
            anchors.rightMargin: Theme.gap
            spacing: Theme.gap
            HmiText
            {
                Layout.preferredWidth: 110
                text: row.name
                font.bold: true
            }
            Column
            {
                Layout.fillWidth: true
                HmiText
                {
                    width: parent.width
                    text: overview.stationState(row.point)
                    font.bold: true
                    elide: Text.ElideRight
                }
                HmiText
                {
                    width: parent.width
                    visible: text !== ""
                    text: overview.stationDetail(row.point)
                    color: Theme.textSecondary
                    font.pixelSize: Theme.fontSmall
                    elide: Text.ElideRight
                }
            }
        }
    }

    component Figure: RowLayout
    {
        id: figure
        required property string label
        required property int value
        Layout.fillWidth: true
        HmiText { Layout.fillWidth: true; text: figure.label; elide: Text.ElideRight }
        HmiText { text: figure.value; font.bold: true; font.pixelSize: Theme.fontLarge }
    }

    Panel
    {
        title: "ESTADO DE LOS AGV"
        Layout.fillWidth: true
        Layout.preferredHeight: 3 * Theme.touch + 5 * Theme.spacing + 28

        Repeater
        {
            model: Fleet.agvs
            AgvCard { Layout.fillWidth: true }
        }
    }

    RowLayout
    {
        Layout.fillWidth: true
        Layout.fillHeight: true
        spacing: Theme.gap

        Panel
        {
            title: "INFORMACIÓN DE ZONAS"
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredWidth: 2

            StationRow { name: "Horno"; point: Fleet.oven }
            StationRow { name: "Almacén"; point: Fleet.storage }
            StationRow { name: "Lacado"; point: Fleet.lacquer }
        }

        Panel
        {
            title: "HOY"
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredWidth: 1

            Figure { label: "Pedidos terminados"; value: Fleet.production.ordersDone }
            Figure { label: "Pedidos pendientes"; value: Fleet.production.ordersLeft }
            Figure { label: "Cestas descargadas"; value: Fleet.production.basketsUnloaded }
            Item { Layout.fillHeight: true }
        }
    }
}
