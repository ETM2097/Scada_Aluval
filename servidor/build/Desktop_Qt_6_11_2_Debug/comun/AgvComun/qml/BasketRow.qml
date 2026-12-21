import QtQuick

//Una cesta: dónde está, qué lleva y de qué pedido es. Las propiedades required las
//rellenan las listas de cestas de Fleet.production
Rectangle
{
    id: row

    required property int basketId
    required property string title
    required property string place
    required property string content
    required property string orderText

    property bool selected: false
    property alias clickable: mouse.enabled
    readonly property color foreground: Theme.textOn(color)
    signal clicked()

    height: 100
    radius: Theme.radius
    color: mouse.pressed ? Theme.controlPressed : selected ? Theme.info : Theme.card
    border.color: Theme.border
    border.width: mouse.enabled ? Theme.borderWidth : 0

    HmiText
    {
        id: place_text
        width: 110
        anchors.left: parent.left
        anchors.leftMargin: Theme.spacing
        anchors.verticalCenter: parent.verticalCenter
        horizontalAlignment: Text.AlignHCenter
        text: row.place
        color: row.foreground
        font.bold: true
        font.pixelSize: Theme.fontHuge
        fontSizeMode: Text.HorizontalFit
        minimumPixelSize: Theme.fontSmall
    }
    Column
    {
        anchors.left: place_text.right
        anchors.right: parent.right
        anchors.margins: Theme.spacing
        anchors.leftMargin: Theme.gap
        anchors.verticalCenter: parent.verticalCenter
        HmiText { width: parent.width; text: row.title; color: row.foreground; font.bold: true; elide: Text.ElideRight }
        HmiText
        {
            width: parent.width
            text: row.content
            color: row.foreground
            fontSizeMode: Text.HorizontalFit
            minimumPixelSize: 16
            elide: Text.ElideRight
        }
        HmiText
        {
            width: parent.width
            text: row.orderText
            color: row.selected ? row.foreground : Theme.textSecondary
            elide: Text.ElideRight
        }
    }
    MouseArea
    {
        id: mouse
        anchors.fill: parent
        enabled: false
        onClicked: row.clicked()
    }
}
