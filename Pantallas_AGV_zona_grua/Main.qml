pragma ComponentBehavior: Bound
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import AgvComun
import QtQuick.Shapes

//Los colores, fuentes y tamaños están en comun/qml/Theme.qml
Window
{
    id: window
    //Pantalla activa. Se cambia siempre aquí, nunca con currentIndex
    property int active_tab: 0
    readonly property list<string> tab_titles: ["Trabajo", "Métricas", "Pedidos", "Cestas"]

    visible: true
    width: 1280
    height: 900
    minimumWidth: 1280
    minimumHeight: 900
    title: "Pantalla AGV grúa ALUVAL"
    color: Theme.background

    //Se arranca en la vista general, que sin sesión es solo de lectura. El inicio de sesión
    //está en la cabecera
    StackView
    {
        id: stackview
        initialItem: work_views
        anchors.fill: parent

        Component
        {
            id: work_views

            ColumnLayout
            {
                spacing: 0

                ColumnLayout
                {
                    Layout.fillWidth: true
                    Layout.fillHeight: true
                    spacing: 0

                    HeaderBar
                    {
                        Layout.fillWidth: true
                        title: window.tab_titles[window.active_tab]
                    }

                    StackLayout
                    {
                        Layout.margins: Theme.gap
                        currentIndex: window.active_tab

                        OHWorkView{}
                        OHMetricsView{}
                        OHOrdersView{}
                        BasketsView{}
                    }
                }

                //Menú inferior
                Rectangle
                {
                    Layout.fillWidth: true
                    Layout.preferredHeight: Theme.touch + 2 * Theme.spacing
                    color: Theme.bar

                    RowLayout
                    {
                        anchors.fill: parent
                        anchors.margins: Theme.spacing
                        spacing: Theme.gap

                        NavButton
                        {
                            text: "Trabajo"
                            source: "qrc:/Imagenes/Trabajo.png"
                            active: window.active_tab === 0
                            onClicked: window.active_tab = 0
                            Layout.preferredWidth: 200
                        }

                        NavButton
                        {
                            text: "Métricas"
                            source: "qrc:/Imagenes/Grafico.png"
                            active: window.active_tab === 1
                            onClicked: window.active_tab = 1
                            Layout.preferredWidth: 200
                        }

                        NavButton
                        {
                            text: "Pedidos"
                            source: "qrc:/Imagenes/Portapapeles.png"
                            active: window.active_tab === 2
                            onClicked: window.active_tab = 2
                            Layout.preferredWidth: 200
                        }

                        NavButton
                        {
                            text: "Cestas"
                            iconName: "basket"
                            active: window.active_tab === 3
                            onClicked: window.active_tab = 3
                            Layout.preferredWidth: 200
                        }

                        Item { Layout.fillWidth: true }

                        //Separado de la navegación porque hace otra cosa
                        NavButton
                        {
                            visible: Session.loggedIn
                            text: "Salir"
                            iconName: "exit"
                            onClicked: Session.logout()
                            Layout.preferredWidth: 200
                        }
                    }
                }
            }
        }
    }

    //Avisos breves, por encima de cualquier pantalla
    MessageBar {}

    //Detalle de una alarma: causa, ubicación, acción correctiva y botones
    component AlarmPopup: Popup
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

    //Alarmas vigentes, la más grave arriba. Según ISA-18.2, el indicador de las no reconocidas
    //parpadea (todas a la vez) y el texto queda fijo para poder leerlo. Al tocar una se abre
    //su detalle
    component AlarmList: Item
    {
        id: root
        property bool lit: true

        Timer
        {
            interval: Theme.blinkPeriod
            repeat: true
            running: Fleet.alarms.count > 0
            onTriggered: root.lit = !root.lit
        }

        HmiText
        {
            anchors.centerIn: parent
            visible: Fleet.alarms.count === 0
            text: "Sin alarmas"
            color: Theme.textSecondary
        }

        ListView
        {
            id: list
            anchors.fill: parent
            model: Fleet.alarms
            spacing: Theme.spacing
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: HmiScrollBar {}

            delegate: Rectangle
            {
                id: row
                required property string key
                required property string title
                required property string action
                required property int priority
                required property bool active
                required property bool acknowledged
                required property date time
                readonly property color signalColor: Theme.priorityColor(priority)

                width: list.width - (list.contentHeight > list.height ? 40 : 0)
                height: Theme.touch
                radius: Theme.radius
                color: tap.pressed ? Theme.controlPressed : Theme.card
                border.color: signalColor
                border.width: Theme.borderWidth

                Rectangle
                {
                    id: signal
                    readonly property bool on: row.acknowledged || root.lit
                    width: 64
                    height: parent.height
                    radius: Theme.radius
                    color: on ? row.signalColor : Theme.card
                    border.color: row.signalColor
                    border.width: Theme.borderWidth
                    Icon
                    {
                        anchors.centerIn: parent
                        width: 44
                        height: 44
                        name: Theme.priorityIcon(row.priority)
                        color: signal.on ? Theme.textOn(row.signalColor) : Theme.text
                    }
                }

                Column
                {
                    anchors.left: signal.right
                    anchors.right: parent.right
                    anchors.margins: Theme.spacing
                    anchors.leftMargin: Theme.gap
                    anchors.verticalCenter: parent.verticalCenter

                    HmiText
                    {
                        width: parent.width
                        text: row.title
                        elide: Text.ElideRight
                        font.bold: true
                    }
                    HmiText
                    {
                        width: parent.width
                        text: row.action
                        wrapMode: Text.WordWrap
                        maximumLineCount: 2
                        elide: Text.ElideRight
                        lineHeight: 0.9
                    }
                    HmiText
                    {
                        width: parent.width
                        text: Qt.formatTime(row.time, "hh:mm") + " · "
                              + (!row.active ? "Resuelta, sin reconocer" : row.acknowledged ? "Reconocida" : "Sin reconocer")
                        color: Theme.textSecondary
                        elide: Text.ElideRight
                        font.pixelSize: 18
                    }
                }

                TapHandler { id: tap; onTapped: popup.show(row.key) }
            }
        }

        AlarmPopup { id: popup }
    }

    //Teclado numérico grande, para usar con guantes
    component Keypad: GridLayout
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

    //Texto con la tipografía del proyecto
    component HmiText: Text
    {
        color: Theme.text
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontSmall
    }

    component HmiButton: Button
    {
        id: button
        property color fill: Theme.control

        implicitHeight: Theme.touch
        implicitWidth: Theme.touch
        padding: Theme.spacing
        opacity: enabled ? 1 : 0.5
        font.family: Theme.fontFamily
        font.bold: true
        font.pixelSize: Theme.fontNormal

        background: Rectangle
        {
            color: button.pressed ? Theme.controlPressed : button.fill
            border.color: Theme.border
            border.width: Theme.borderWidth
            radius: Theme.radius
        }
        contentItem: HmiText
        {
            text: button.text
            color: Theme.textOn(button.pressed ? Theme.controlPressed : button.fill)
            font: button.font
            wrapMode: Text.WordWrap
            horizontalAlignment: Text.AlignHCenter
            verticalAlignment: Text.AlignVCenter
        }
    }

    //Barra de desplazamiento ancha y con contraste. Solo se ve si hay algo que desplazar
    component HmiScrollBar: ScrollBar
    {
        id: bar
        readonly property int thickness: 32

        implicitWidth: thickness
        implicitHeight: thickness
        minimumSize: 0.15
        policy: size < 1 ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff

        contentItem: Rectangle
        {
            radius: Theme.radius
            color: bar.pressed ? Theme.text : Theme.neutral
        }
        background: Rectangle
        {
            radius: Theme.radius
            color: Theme.control
        }
    }

    //Icono dibujado: cada estado tiene una forma distinta además de un color (RNF-02).

    component Icon: Item
    {
        id: icon
        property string name
        property color color: Theme.text
        implicitWidth: 32
        implicitHeight: 32

        //Trazados en una cuadrícula de 24 x 24
        readonly property var paths: ({
            "stop":    "M5 5H19V19H5Z",
            "move":    "M6 3L20 12L6 21Z",
            "load":    "M10 2H14V10H19L12 17L5 10H10ZM3 19H21V22H3Z",
            "unload":  "M10 17H14V9H19L12 2L5 9H10ZM3 19H21V22H3Z",
            "wait":    "M5 4H10V20H5ZM14 4H19V20H14Z",
            "charge":  "M13 1L4 14H11L10 23L20 9H13Z",
            "warning": "M12 2L23 21H1ZM11 9V15H13V9ZM11 17V19H13V17Z",
            "notice":  "M2 12L12 2L22 12L12 22ZM11 7V13H13V7ZM11 15V17H13V15Z",
            "fault":   "M7 2H17L22 7V17L17 22H7L2 17V7ZM8 6L6 8L10 12L6 16L8 18L12 14L16 18L18 16L14 12L18 8L16 6L12 10Z",
            "offline": "M3 1L1 3L21 23L23 21ZM2 9L5 12L8 10L5 7ZM22 9L19 12L13 9L10 6L14 6ZM10 18H14V22H10Z",
            "done":    "M2 13L5 10L10 15L20 4L23 7L10 21Z",
            "basket":  "M1 8H23V11H21L19 21H5L3 11H1ZM7 2H10L8 7H5ZM14 2H17L19 7H16ZM8 12V18H10V12ZM14 12V18H16V12Z",
            "exit":    "M3 2H13V6H10V5H6V19H10V18H13V22H3ZM15 7L21 12L15 17V14H9V10H15Z"
        })

        Shape
        {
            width: 24
            height: 24
            anchors.centerIn: parent
            scale: Math.min(icon.width, icon.height) / 24
            preferredRendererType: Shape.CurveRenderer

            ShapePath
            {
                strokeWidth: -1
                fillColor: icon.color
                fillRule: ShapePath.OddEvenFill
                PathSvg { path: icon.paths[icon.name] ?? "" }
            }
        }
    }

    //Botón del menú inferior: icono y nombre. El activo se distingue por fondo, marca y negrita
    component NavButton: Button
    {
        id: button
        property url source      //Imagen, o bien
        property string iconName //un icono de Icon.qml
        property bool active: false

        implicitWidth: Theme.touch
        implicitHeight: Theme.touch
        padding: Theme.spacing

        background: Rectangle
        {
            color: button.pressed ? Theme.controlPressed : button.active ? Theme.card : Theme.control
            radius: Theme.radius
            border.color: Theme.border
            border.width: button.active ? Theme.borderWidth : 0

            Rectangle
            {
                visible: button.active
                width: parent.width
                height: 8
                radius: Theme.radius
                color: Theme.border
            }
        }

        contentItem: Item
        {
            Image
            {
                anchors.horizontalCenter: parent.horizontalCenter
                width: 66
                height: 66
                source: button.source
                sourceSize: Qt.size(132, 132)
                fillMode: Image.PreserveAspectFit
            }
            Icon
            {
                visible: name !== ""
                name: button.iconName
                anchors.horizontalCenter: parent.horizontalCenter
                y: 9
                width: 48
                height: 48
            }
            HmiText
            {
                anchors.bottom: parent.bottom
                anchors.horizontalCenter: parent.horizontalCenter
                text: button.text
                font.bold: button.active
            }
        }
    }

    //Aviso breve cuando una orden no se puede cumplir. Sale por encima de cualquier ventana
    component MessageBar: Popup
    {
        id: bar
        parent: Overlay.overlay
        x: (parent.width - width) / 2
        y: parent.height - height - Theme.gap
        z: 100
        height: 56
        leftPadding: 30
        rightPadding: 30
        closePolicy: Popup.NoAutoClose

        background: Rectangle
        {
            radius: Theme.radius
            color: Theme.warning
            border.color: Theme.border
            border.width: Theme.borderWidth
        }
        contentItem: HmiText
        {
            id: label
            verticalAlignment: Text.AlignVCenter
            font.bold: true
            font.pixelSize: Theme.fontNormal
            TapHandler { onTapped: bar.close() }
        }

        Timer { id: timer; interval: 4000; onTriggered: bar.close() }
        Connections
        {
            target: Fleet
            function onMessage(text)
            {
                label.text = text
                bar.open()
                timer.restart()
            }
        }
        //Al cerrar la sesión no debe quedar un aviso de otro operario
        Connections { target: Session; function onChanged() { bar.close() } }
    }

    //Inicio de sesión: usuario a la izquierda, PIN a la derecha
    component LoginPopup: Popup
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

    //Todas las alarmas vigentes. Se abre desde la cabecera, también sin iniciar sesión
    component AlarmListPopup: Popup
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

    //Cabecera común: hora, pantalla actual, alarmas y usuario.

    component HeaderBar: Rectangle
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

            //Sin sesión la pantalla es solo de lectura: aquí se inicia
            HmiText
            {
                visible: !Session.loggedIn
                text: "Solo lectura"
                color: Theme.textSecondary
            }
            HmiButton
            {
                visible: !Session.loggedIn
                Layout.fillHeight: true
                Layout.preferredWidth: 220
                text: "INICIAR SESIÓN"
                onClicked: login_popup.open()
                LoginPopup { id: login_popup }
            }
        }
    }
}
