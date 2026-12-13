import QtQuick
import QtQuick.Controls.Basic
import SharkCut

// Barra de desplazamiento con el tema: siempre visible mientras haya algo que desplazar.
ScrollBar {
    id: barra
    readonly property bool hayQueDesplazar: size < 1
    policy: hayQueDesplazar ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
    padding: 2
    minimumSize: 0.05
    contentItem: Rectangle {
        implicitWidth: 8
        implicitHeight: 8
        radius: 4
        color: barra.pressed ? Theme.acento : Theme.textoSecundario
        // Family scrollbars stay discreet: 0.3 at rest, 0.5 while scrolling, 0.8 on hover.
        opacity: barra.pressed || barra.hovered ? 0.8 : barra.active ? 0.5 : 0.3
        Behavior on opacity { NumberAnimation { duration: Theme.duracionAnimacion } }
    }
    background: Rectangle {
        radius: Theme.radioMenu
        color: Theme.fondo
        opacity: barra.hayQueDesplazar ? 1 : 0
    }
}
