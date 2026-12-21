import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import AgvComun

//Los colores, fuentes y tamaños están en comun/qml/Theme.qml
Window
{
    id: window
    //Pantalla activa.
    property int active_tab: 0
    readonly property list<string> tab_titles: ["Trabajo", "Métricas"]

    visible: true
    //16:9, como el panel de la célula y el ordenador de la oficina (RNF-08). Por debajo de
    //1600x900 no caben los botones de 20 mm con el menú abajo
    width: 1920
    height: 1080
    minimumWidth: 1600
    minimumHeight: 900
    title: "Pantalla AGV lacado ALUVAL"
    color: Theme.background

    //Sin sesión solo se ve la pantalla de inicio. Al entrar se pasa a las de trabajo
    StackView
    {
        id: stackview
        initialItem: PCMainView{}
        anchors.fill: parent

        Connections
        {
            target: Session
            function onChanged()
            {
                if (Session.loggedIn)
                {
                    window.active_tab = 0
                    stackview.push(work_views)
                }
                else
                    stackview.pop(null)
            }
        }

        Component
        {
            id: work_views

            ColumnLayout
            {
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

                    PCWorkView{}
                    PCMetricsView{}
                }

                //Menú de navegación, abajo
                Rectangle
                {
                    Layout.fillWidth: true
                    Layout.preferredHeight: Theme.touch + 2 * Theme.spacing
                    color: Theme.bar

                    RowLayout
                    {
                        anchors.fill: parent
                        anchors.margins: Theme.spacing
                        anchors.leftMargin: Theme.gap
                        anchors.rightMargin: Theme.gap
                        spacing: Theme.gap

                        NavButton
                        {
                            text: "Trabajo"
                            source: "qrc:/Imagenes/Trabajo.png"
                            active: window.active_tab === 0
                            onClicked: window.active_tab = 0
                        }

                        NavButton
                        {
                            text: "Métricas"
                            source: "qrc:/Imagenes/Grafico.png"
                            active: window.active_tab === 1
                            onClicked: window.active_tab = 1
                        }

                        Item { Layout.fillWidth: true }

                        NavButton
                        {
                            text: "Salir"
                            iconName: "exit"
                            onClicked: Session.logout()
                        }
                    }
                }
            }
        }
    }

    //Avisos breves
    MessageBar {}
}
