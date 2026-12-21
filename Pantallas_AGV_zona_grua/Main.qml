import QtQuick
import QtQuick.Layouts
import QtQuick.Controls.Basic
import AgvComun

//Los colores, fuentes y tamaños están en comun/qml/Theme.qml
Window
{
    id: window
    //Pantalla activa. Se cambia siempre aquí, nunca con currentIndex
    property int active_tab: 0
    readonly property list<string> tab_titles: ["Trabajo", "Métricas", "Pedidos", "Cestas"]

    visible: true
    width: 1280
    height: 800
    minimumWidth: 1280
    minimumHeight: 800
    title: "Pantalla AGV grúa ALUVAL"
    color: Theme.background

    //Sin sesión solo se ve la pantalla de inicio. Al entrar se pasa a las de trabajo
    StackView
    {
        id: stackview
        initialItem: OHMainView{}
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

            RowLayout
            {
                spacing: 0

                //Menú lateral
                Rectangle
                {
                    Layout.fillHeight: true
                    Layout.preferredWidth: Theme.touch + 2 * Theme.gap
                    color: Theme.bar

                    ColumnLayout
                    {
                        anchors.fill: parent
                        anchors.margins: Theme.gap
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

                        NavButton
                        {
                            text: "Pedidos"
                            source: "qrc:/Imagenes/Portapapeles.png"
                            active: window.active_tab === 2
                            onClicked: window.active_tab = 2
                        }

                        NavButton
                        {
                            text: "Cestas"
                            iconName: "basket"
                            active: window.active_tab === 3
                            onClicked: window.active_tab = 3
                        }

                        Item { Layout.fillHeight: true }

                        //Separado de la navegación porque hace otra cosa
                        NavButton
                        {
                            text: "Salir"
                            iconName: "exit"
                            onClicked: Session.logout()
                        }
                    }
                }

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

                        OHWorkView{}
                        OHMetricsView{}
                        OHOrdersView{}
                        BasketsView{}
                    }
                }
            }
        }
    }

    //Avisos breves, por encima de cualquier pantalla
    MessageBar {}
}
