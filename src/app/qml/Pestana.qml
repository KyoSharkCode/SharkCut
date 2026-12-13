import QtQuick
import QtQuick.Controls.Basic
import SharkCut

// Pestaña: la de la barra superior y la de los paneles.
Rectangle {
    id: pestana

    property string texto
    property string ayuda // al pasar el ratón (con su atajo)
    property bool activa: false
    // Horizontal padding around the label (narrower inside panels)
    property int relleno: 14
    // Hover background: one step above whatever the tab sits on
    property color colorHover: Theme.panel
    signal pulsada()

    implicitWidth: etiqueta.implicitWidth + 2 * relleno
    implicitHeight: 30
    radius: Theme.radio
    color: activa ? Theme.panelElevado : zona.containsMouse ? colorHover : "transparent"
    border.color: activa ? Theme.acento : "transparent"

    Text {
        id: etiqueta
        anchors.centerIn: parent
        text: pestana.texto
        color: pestana.activa ? Theme.texto : Theme.textoSecundario
        font.pixelSize: Theme.tamTexto
        font.bold: pestana.activa
    }
    MouseArea {
        id: zona
        anchors.fill: parent
        hoverEnabled: true
        onClicked: pestana.pulsada()
    }
    Ayuda {
        id: ayudaEmergente
        visible: pestana.ayuda.length > 0 && zona.containsMouse
        text: pestana.ayuda
    }
}
