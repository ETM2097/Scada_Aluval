import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts

//Detalle de una alarma: causa, ubicación, acción correctiva y botones
Popup
{
    id: popup

    property string key
    property alarm info
    property bool confirming: false //Segundo paso de "RUTA LIBRE"
    property string warning
    //Sin sesión solo se puede consultar. Las averías son cosa del técnico
    readonly property bool canAcknowledge: Session.loggedIn && (!info.technicianOnly || Session.isTechnician)

    function show(alarmKey)
    {
        key = alarmKey
        info = Fleet.alarms.get(alarmKey)
        confirming = false
        warning = ""
        open()
    }

    //Si la atienden en otro terminal mientras se está leyendo, ya no hay nada que hacer aquí
    Connections
    {
        target: Fleet.alarms
        enabled: popup.opened
        function onCountChanged()
        {
            if (Fleet.alarms.get(popup.key).key !== "")
                return
            popup.close()
            Fleet.message("La alarma ya se ha atendido en otro terminal")
        }
    }

    anchors.centerIn: Overlay.overlay
    width: 760
    modal: true
    focus: true
    padding: Theme.gap * 2

    background: Rectangle { color: Theme.card; radius: Theme.radius; border.color: Theme.priorityColor(popup.info.priority); border.width: 6 }

    component Field: HmiText
    {
        property string label
        property string value
        Layout.fillWidth: true
        visible: value !== ""
        text: "<b>" + label + ":</b> " + value
        textFormat: Text.StyledText
        wrapMode: Text.WordWrap
        font.pixelSize: Theme.fontNormal
    }

    contentItem: ColumnLayout
    {
        spacing: Theme.gap

        RowLayout
        {
            spacing: Theme.gap
            Rectangle
            {
                Layout.preferredWidth: 64
                Layout.preferredHeight: 64
                radius: Theme.radius
                color: Theme.priorityColor(popup.info.priority)
                Icon
                {
                    anchors.centerIn: parent
                    width: 44
                    height: 44
                    name: Theme.priorityIcon(popup.info.priority)
                    color: Theme.textOn(parent.color)
                }
            }
            HmiText
            {
                Layout.fillWidth: true
                text: popup.info.title
                wrapMode: Text.WordWrap
                font.bold: true
                font.pixelSize: Theme.fontLarge
            }
        }
        Field { label: "Causa"; value: popup.info.cause }
        Field { label: "Ubicación"; value: popup.info.location }
        Field { label: "Qué hacer"; value: popup.info.action }
        Field { label: "Hora"; value: Qt.formatDateTime(popup.info.time, "dd/MM/yyyy hh:mm:ss") }

        HmiText
        {
            visible: !popup.canAcknowledge
            text: !Session.loggedIn ? "Para atenderla hay que iniciar sesión" : "Solo un técnico puede reconocer una avería"
            color: Theme.textSecondary
        }

        Rectangle
        {
            Layout.fillWidth: true
            Layout.preferredHeight: 50
            visible: popup.warning !== ""
            color: Theme.warning
            radius: Theme.radius
            HmiText
            {
                anchors.centerIn: parent
                text: popup.warning
                color: Theme.textOn(parent.color)
                font.bold: true
            }
        }

        RowLayout
        {
            Layout.fillWidth: true
            Layout.topMargin: Theme.gap
            spacing: Theme.gap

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
                Layout.preferredWidth: 1
                visible: popup.info.isObstacle && popup.canAcknowledge
                fill: popup.confirming ? Theme.success : Theme.control
                text: popup.confirming ? "CONFIRMAR: REANUDAR AGV" : "RUTA LIBRE"
                onClicked:
                {
                    if (!Fleet.routeIsClear(popup.info.agvId))
                    {
                        popup.confirming = false
                        popup.warning = "El AGV sigue detectando el obstáculo"
                    }
                    else if (!popup.confirming)
                    {
                        popup.warning = ""
                        popup.confirming = true
                    }
                    else
                    {
                        Fleet.resume(popup.info.agvId)
                        Fleet.acknowledge(popup.key)
                        popup.close()
                    }
                }
            }
            HmiButton
            {
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                visible: popup.canAcknowledge
                text: "RECONOCER"
                onClicked:
                {
                    Fleet.acknowledge(popup.key)
                    popup.close()
                }
            }
        }
    }
}
