import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

//Pantalla de inicio
Item
{
    id: view
    property string title

    HeaderBar
    {
        id: header
        width: parent.width
        title: view.title
    }

    //Estado de la planta a la izquierda, solo para mirar; a la derecha, lo único que se puede hacer
    RowLayout
    {
        anchors.top: header.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.margins: Theme.gap
        spacing: Theme.gap * 2

        PlantOverview
        {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredWidth: 3
        }

        ColumnLayout
        {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.preferredWidth: 2
            spacing: Theme.gap

            Image
            {
                Layout.fillWidth: true
                Layout.preferredWidth: 0          //El ancho lo pone la columna, no el logo
                Layout.preferredHeight: 100
                source: "qrc:/Imagenes/Logo ALUVAL -Azul sin fondo.png"
                sourceSize.height: 200
                fillMode: Image.PreserveAspectFit
            }

            Button
            {
                id: login_button
                Layout.fillWidth: true
                Layout.fillHeight: true
                onClicked: login_popup.open()

                background: Rectangle
                {
                    color: login_button.pressed ? Theme.controlPressed : Theme.card
                    radius: Theme.radius * 3
                    border.color: Theme.border
                    border.width: Theme.borderWidth
                }
                contentItem: ColumnLayout
                {
                    spacing: Theme.gap
                    Item { Layout.fillHeight: true }
                    Image
                    {
                        Layout.alignment: Qt.AlignHCenter
                        Layout.preferredWidth: Theme.loginButton
                        Layout.preferredHeight: Theme.loginButton
                        source: "qrc:/Imagenes/Persona.png"
                        sourceSize: Qt.size(Theme.loginButton * 2, Theme.loginButton * 2)
                        fillMode: Image.PreserveAspectFit
                    }
                    HmiText
                    {
                        Layout.alignment: Qt.AlignHCenter
                        text: "Login"
                        font.bold: true
                        font.pixelSize: Theme.fontHuge
                    }
                    HmiText
                    {
                        Layout.fillWidth: true
                        Layout.preferredWidth: 0
                        text: "Inicia sesión para manejar los AGV"
                        color: Theme.textSecondary
                        horizontalAlignment: Text.AlignHCenter
                        wrapMode: Text.WordWrap
                    }
                    Item { Layout.fillHeight: true }
                }
            }
        }
    }

    LoginPopup { id: login_popup }
}
