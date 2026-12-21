import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

//Todas las alarmas vigentes. Se abre desde la cabecera, también sin iniciar sesión
Popup
{
    id: popup

    anchors.centerIn: Overlay.overlay
    width: 900
    height: 600
    modal: true
    focus: true
    padding: Theme.gap

    background: Rectangle { color: Theme.panel; radius: Theme.radius; border.color: Theme.border; border.width: Theme.borderWidth }

    contentItem: ColumnLayout
    {
        spacing: Theme.gap

        HmiText { text: "ALARMAS"; font.bold: true }
        AlarmList
        {
            Layout.fillWidth: true
            Layout.fillHeight: true
        }
        HmiButton
        {
            Layout.fillWidth: true
            text: "CERRAR"
            onClicked: popup.close()
        }
    }
}
