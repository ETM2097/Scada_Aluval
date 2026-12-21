import QtQuick
import QtQuick.Shapes

//Icono dibujado: cada estado tiene una forma distinta además de un color (RNF-02).

Item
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
