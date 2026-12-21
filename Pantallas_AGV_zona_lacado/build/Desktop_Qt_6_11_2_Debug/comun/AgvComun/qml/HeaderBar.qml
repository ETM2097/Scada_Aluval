import QtQuick
import QtQuick.Layouts

//Cabecera común: hora, pantalla actual, alarmas y usuario.

Rectangle
{
    id: header
    property string title

    implicitHeight: Theme.headerHeight
    color: Theme.bar

    RowLayout
    {
        anchors.fill: parent
        anchors.margins: Theme.spacing
        anchors.leftMargin: Theme.gap
        anchors.rightMargin: Theme.gap
        spacing: Theme.gap * 2

        HmiText
        {
            text: Qt.formatTime(Fleet.now, "hh:mm")
            font.pixelSize: Theme.fontHuge
        }

        HmiText
        {
            Layout.fillWidth: true
            text: header.title
            font.bold: true
            font.pixelSize: Theme.fontLarge
            elide: Text.ElideRight
        }

        //Número de alarmas, con el color y la forma de la más grave. Al tocarlo se abre la lista
        Rectangle
        {
            id: alarm_counter
            readonly property int priority: Fleet.alarms.highestPriority
            readonly property color foreground: Theme.textOn(color)
            Layout.fillHeight: true
            Layout.preferredWidth: 250
            radius: Theme.radius
            color: alarm_tap.pressed ? Theme.controlPressed : priority < 0 ? Theme.control : Theme.priorityColor(priority)
            border.color: Theme.border
            border.width: Theme.borderWidth

            TapHandler { id: alarm_tap; onTapped: alarm_list.open() }
            AlarmListPopup { id: alarm_list }

            RowLayout
            {
                anchors.centerIn: parent
                spacing: Theme.spacing
                Icon
                {
                    visible: Fleet.alarms.count > 0
                    name: Theme.priorityIcon(alarm_counter.priority)
                    color: alarm_counter.foreground
                    implicitWidth: 40
                    implicitHeight: 40
                }
                HmiText
                {
                    text: Fleet.alarms.count === 0 ? "Sin alarmas"
                                                   : Fleet.alarms.count + (Fleet.alarms.count === 1 ? " ALARMA" : " ALARMAS")
                    color: alarm_counter.foreground
                    font.bold: Fleet.alarms.count > 0
                    font.pixelSize: Theme.fontNormal
                }
            }
        }

        Column
        {
            visible: Session.loggedIn
            Layout.alignment: Qt.AlignVCenter
            HmiText { text: Session.userName; font.bold: true }
            HmiText { text: Session.roleText; color: Theme.textSecondary }
        }
    }
}
