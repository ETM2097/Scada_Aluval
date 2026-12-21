pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts

//Teclado numérico grande, para usar con guantes
GridLayout
{
    id: keypad
    property string actionText
    property bool actionEnabled: true

    signal digit(string value)
    signal erase()
    signal action()

    columns: 3
    rowSpacing: Theme.spacing
    columnSpacing: Theme.spacing

    Repeater
    {
        model: ["1", "2", "3", "4", "5", "6", "7", "8", "9", "BORRAR", "0", keypad.actionText]
        HmiButton
        {
            required property int index
            required property string modelData
            readonly property bool isAction: index === 11
            Layout.preferredWidth: 180
            visible: modelData !== ""
            text: modelData
            enabled: !isAction || keypad.actionEnabled
            fill: isAction ? Theme.success : Theme.control
            font.pixelSize: modelData.length > 1 ? Theme.fontSmall : Theme.fontLarge
            onClicked: isAction ? keypad.action() : index === 9 ? keypad.erase() : keypad.digit(modelData)
        }
    }
}
