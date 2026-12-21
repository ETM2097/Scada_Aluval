pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

//Inicio de sesión: usuario a la izquierda, PIN a la derecha
Popup
{
    id: popup

    property int selected: 0
    property string pin
    property bool failed: false
    readonly property int pinLength: 4

    function submit()
    {
        failed = !Session.login(selected, pin)
        pin = ""
        if (!failed)
            close()
    }

    onAboutToShow: { pin = ""; failed = false }

    anchors.centerIn: Overlay.overlay
    modal: true
    focus: true
    padding: Theme.gap
    background: Rectangle { color: Theme.panel; radius: Theme.radius; border.color: Theme.border; border.width: Theme.borderWidth }

    contentItem: RowLayout
    {
        spacing: Theme.gap * 2

        ColumnLayout
        {
            Layout.preferredWidth: 380
            Layout.fillHeight: true
            spacing: Theme.spacing

            HmiText { text: "1. Selecciona tu usuario"; font.bold: true; font.pixelSize: Theme.fontNormal }

            //Ocupa el hueco libre; si hay más usuarios de los que caben, se desplaza y CANCELAR no se mueve
            ListView
            {
                id: user_list
                Layout.fillWidth: true
                Layout.fillHeight: true
                model: Session.users
                spacing: Theme.spacing
                clip: true
                boundsBehavior: Flickable.StopAtBounds
                ScrollBar.vertical: HmiScrollBar {}
                delegate: HmiButton
                {
                    id: user_button
                    required property int index
                    required property var modelData
                    readonly property bool current: index === popup.selected
                    width: user_list.width - (user_list.contentHeight > user_list.height ? 40 : 0)
                    fill: current ? Theme.info : Theme.control
                    text: modelData.name
                    onClicked: { popup.selected = index; popup.pin = ""; popup.failed = false }
                }
            }
            HmiButton
            {
                Layout.fillWidth: true
                text: "CANCELAR"
                onClicked: popup.close()
            }
        }

        ColumnLayout
        {
            spacing: Theme.spacing

            HmiText { text: "2. Introduce tu PIN"; font.bold: true; font.pixelSize: Theme.fontNormal }

            Rectangle
            {
                Layout.fillWidth: true
                Layout.preferredHeight: 60
                radius: Theme.radius
                color: popup.failed ? Theme.critical : Theme.card
                border.color: Theme.border

                HmiText
                {
                    anchors.centerIn: parent
                    visible: popup.failed
                    text: "PIN incorrecto. Vuelve a intentarlo"
                    color: Theme.textOn(Theme.critical)
                    font.bold: true
                }
                Row
                {
                    anchors.centerIn: parent
                    visible: !popup.failed
                    spacing: Theme.gap
                    Repeater
                    {
                        model: popup.pinLength
                        Rectangle
                        {
                            required property int index
                            width: 24
                            height: 24
                            radius: 12
                            border.color: Theme.text
                            border.width: 2
                            color: index < popup.pin.length ? Theme.text : "transparent"
                        }
                    }
                }
            }

            Keypad
            {
                actionText: "ENTRAR"
                actionEnabled: popup.pin.length === popup.pinLength
                onDigit: value => { popup.failed = false; if (popup.pin.length < popup.pinLength) popup.pin += value }
                onErase: { popup.failed = false; popup.pin = popup.pin.slice(0, -1) }
                onAction: popup.submit()
            }
        }
    }
}
