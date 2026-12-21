pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

//Cargar una cesta en el AGV que está en la zona (CU-02). En el almacén se elige la cesta;
//en el horno, la ubicación donde se guardará. Los bultos son obligatorios y se pueden
//cambiar hasta finalizar la carga (RF-13). Si se cierra, lo introducido se conserva
Popup
{
    id: popup

    required property CallPoint callPoint
    required property bool fromOven

    property int basketId: 0
    property int expected: 0        //Perfiles previstos en la cesta elegida
    property string slot
    property string digits

    readonly property int profiles: Number(digits)
    readonly property int capacity: Fleet.production.basketCapacity
    readonly property string missing: basketId === 0 ? "Falta elegir la cesta"
                                    : fromOven && slot === "" ? "Falta elegir la ubicación"
                                    : profiles === 0 ? "Faltan los bultos"
                                    : profiles > capacity ? "En una cesta caben " + capacity + " perfiles como máximo"
                                    : ""
    readonly property bool mismatch: missing === "" && profiles !== expected

    function reset()
    {
        if (!fromOven)
        {
            basketId = 0
            expected = 0
        }
        slot = ""
        digits = ""
    }

    anchors.centerIn: Overlay.overlay
    width: 1200
    modal: true
    focus: true
    closePolicy: Popup.NoAutoClose  //Un toque fuera por error no interrumpe la carga
    padding: Theme.gap
    background: Rectangle { color: Theme.panel; radius: Theme.radius; border.color: Theme.border; border.width: Theme.borderWidth }

    Connections
    {
        target: popup.callPoint
        function onChanged()
        {
            //La carga se ha aceptado y el AGV ya no la espera
            if (popup.digits !== "" && !popup.callPoint.awaitingLoad)
            {
                popup.reset()
                popup.close()
            }
        }
    }

    contentItem: RowLayout
    {
        spacing: Theme.gap * 2

        ColumnLayout
        {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: Theme.spacing

            HmiText
            {
                text: popup.fromOven ? "1. Elige dónde se guardará" : "1. Elige la cesta"
                font.bold: true
                font.pixelSize: Theme.fontNormal
            }

            //Horno: la cesta que ha salido y las ubicaciones del almacén
            Repeater
            {
                model: popup.fromOven ? Fleet.production.ovenBaskets : null
                BasketRow
                {
                    required property int profiles
                    Layout.fillWidth: true
                }
                //Solo hay una a la salida del horno: queda elegida sin tocar nada
                onItemAdded: (index, item) =>
                {
                    popup.basketId = item.basketId
                    popup.expected = item.profiles
                }
            }
            GridLayout
            {
                visible: popup.fromOven
                columns: 5
                rowSpacing: Theme.spacing
                columnSpacing: Theme.spacing
                Repeater
                {
                    model: popup.fromOven ? Fleet.production.storageSlots : null
                    HmiButton
                    {
                        required property string slotName
                        required property bool available
                        Layout.fillWidth: true
                        enabled: available
                        text: available ? slotName : slotName + "\nOcupada"
                        fill: popup.slot === slotName ? Theme.info : Theme.control
                        font.pixelSize: available ? Theme.fontLarge : Theme.fontSmall
                        onClicked: popup.slot = slotName
                    }
                }
            }

            //Almacén: las cestas guardadas, primero las del pedido más antiguo
            ListView
            {
                id: list
                visible: !popup.fromOven
                Layout.fillWidth: true
                Layout.fillHeight: true
                model: popup.fromOven ? null : Fleet.production.storedBaskets
                spacing: Theme.spacing
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: HmiScrollBar {}
                delegate: BasketRow
                {
                    required property int profiles
                    width: list.width - (list.contentHeight > list.height ? 40 : 0)
                    height: Theme.touch
                    clickable: true
                    selected: basketId === popup.basketId
                    onClicked: { popup.basketId = basketId; popup.expected = profiles }
                }
            }
            Item { visible: popup.fromOven; Layout.fillHeight: true }

            //Qué falta, o por qué conviene revisar, siempre en el mismo sitio
            Rectangle
            {
                readonly property string text: popup.mismatch ? "Se esperaban " + popup.expected + " perfiles: revisa el recuento"
                    : popup.missing
                Layout.fillWidth: true
                Layout.preferredHeight: 48
                radius: Theme.radius
                color: popup.mismatch ? Theme.warning : "transparent"
                HmiText
                {
                    anchors.centerIn: parent
                    text: parent.text
                    font.bold: true
                }
            }

            RowLayout
            {
                spacing: Theme.spacing
                HmiButton
                {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 1
                    text: "CERRAR"
                    onClicked: popup.close()
                }
                HmiButton
                {
                    Layout.fillWidth: true
                    Layout.preferredWidth: 2
                    text: popup.fromOven ? "FINALIZAR CARGA Y MANDAR A DESCARGA" : "FINALIZAR CARGA Y MANDAR A LACADO"
                    enabled: popup.missing === ""
                    fill: enabled ? Theme.success : Theme.control
                    onClicked: popup.callPoint.finishLoad(popup.basketId, popup.profiles, popup.slot)
                }
            }
        }

        ColumnLayout
        {
            Layout.fillWidth: false
            spacing: Theme.spacing

            HmiText { text: "2. Introduce los bultos"; font.bold: true; font.pixelSize: Theme.fontNormal }
            Rectangle
            {
                Layout.fillWidth: true
                Layout.preferredHeight: 72
                radius: Theme.radius
                color: Theme.card
                border.color: Theme.border
                HmiText
                {
                    anchors.left: parent.left
                    anchors.leftMargin: Theme.gap
                    anchors.verticalCenter: parent.verticalCenter
                    text: "Perfiles contados"
                    color: Theme.textSecondary
                }
                HmiText
                {
                    anchors.right: parent.right
                    anchors.rightMargin: Theme.gap
                    anchors.verticalCenter: parent.verticalCenter
                    text: popup.digits === "" ? "--" : popup.digits
                    font.bold: true
                    font.pixelSize: Theme.fontHuge
                }
            }
            Keypad
            {
                onDigit: value =>
                {
                    if (popup.digits.length < 3 && (popup.digits !== "" || value !== "0"))
                        popup.digits += value
                }
                onErase: popup.digits = popup.digits.slice(0, -1)
            }
        }
    }
}
