import QtQuick
import SharkCut

// Etiqueta discreta en mayúsculas con borde.
Rectangle {
    id: chip
    property string texto
    property color colorTexto: Theme.acento
    // Optional trailing icon (e.g. "cerrar" on chips that can be removed)
    property string icono
    property color colorIcono: Theme.textoSecundario
    property bool iconoAntes: false   // icon before the text instead of after it
    property real giroIcono: 0        // icon rotation in degrees

    implicitWidth: fila.implicitWidth + 14
    implicitHeight: etiqueta.implicitHeight + 6
    radius: height / 2
    color: Theme.panelElevado
    border.color: Theme.borde

    Row {
        id: fila
        anchors.centerIn: parent
        spacing: 5
        layoutDirection: chip.iconoAntes ? Qt.RightToLeft : Qt.LeftToRight
        Text {
            id: etiqueta
            anchors.verticalCenter: parent.verticalCenter
            text: chip.texto
            color: chip.colorTexto
            font.pixelSize: Theme.tamTextoPequeno
            font.bold: true
            font.letterSpacing: 1
        }
        Icono {
            visible: chip.icono.length > 0
            anchors.verticalCenter: parent.verticalCenter
            nombre: chip.icono
            tam: 10
            rotation: chip.giroIcono
            color: chip.colorIcono
        }
    }
}
