import QtQuick
import QtQuick.Controls.Basic
import SharkCut

// Themed tooltip: panelElevado background, 1 px border, radius 4, small text and the
// family's 500 ms delay. Use it instead of the attached ToolTip, which takes the
// platform style.
ToolTip {
    id: ayuda
    delay: Theme.retardoAyuda
    padding: 6
    contentItem: Text {
        text: ayuda.text
        color: Theme.texto
        font.pixelSize: Theme.tamTextoPequeno
        wrapMode: Text.Wrap
    }
    background: Rectangle {
        color: Theme.panelElevado
        border.color: Theme.borde
        radius: Theme.radioMenu
    }
}
