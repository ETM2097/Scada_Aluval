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

    Image
    {
        anchors.top: header.bottom
        anchors.topMargin: Theme.gap * 2
        anchors.horizontalCenter: parent.horizontalCenter
        height: 120
        source: "qrc:/Imagenes/Logo ALUVAL -Azul sin fondo.png"
        sourceSize.height: 240
        fillMode: Image.PreserveAspectFit
    }

    Button
    {
        id: login_button
        anchors.centerIn: parent
        anchors.verticalCenterOffset: header.height / 2 + Theme.gap * 2
        width: Theme.loginButton
        height: Theme.loginButton
        onClicked: login_popup.open()

        background: Rectangle
        {
            color: login_button.pressed ? Theme.controlPressed : Theme.card
            radius: Theme.radius * 3
            border.color: Theme.border
            border.width: Theme.borderWidth
        }
        contentItem: Image
        {
            source: "qrc:/Imagenes/Persona.png"
            sourceSize: Qt.size(Theme.loginButton * 2, Theme.loginButton * 2)
            fillMode: Image.PreserveAspectFit
        }
    }

    HmiText
    {
        anchors.top: login_button.bottom
        anchors.topMargin: Theme.spacing
        anchors.horizontalCenter: login_button.horizontalCenter
        text: "Login"
        font.bold: true
        font.pixelSize: Theme.fontHuge
    }

    LoginPopup { id: login_popup }
}
