import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import SharkCut

// App settings, opened from the gear in the top bar: the language, and a row for each
// settings dialog.
Popup {
    id: dialogo

    signal atajos()
    signal cache()
    signal sistema()

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: 460
    modal: true
    focus: true
    padding: 22
    closePolicy: Popup.CloseOnEscape | Popup.CloseOnPressOutside
    Overlay.modal: Rectangle { color: Theme.velo }
    background: Rectangle {
        color: Theme.panel
        radius: Theme.radio
        border.color: Theme.borde
    }

    contentItem: ColumnLayout {
        spacing: 12

        Text {
            text: qsTr("Ajustes")
            color: Theme.texto
            font.pixelSize: Theme.tamTitulo
            font.bold: true
        }

        // Language of the interface: it changes on the spot and is remembered.
        Selector {
            etiqueta: qsTr("Idioma")
            model: Idioma.languages.map((l) => l.name)
            indice: Idioma.languages.findIndex((l) => l.code === Idioma.current)
            onElegido: (i) => Idioma.setLanguage(Idioma.languages[i].code)
        }

        ColumnLayout {
            Layout.fillWidth: true
            spacing: 6
            Opcion {
                icono: "teclado"
                titulo: qsTr("Atajos de teclado")
                detalle: qsTr("Cambia las teclas de cada acción o vuelve a las de siempre.")
                onPulsada: { dialogo.close(); dialogo.atajos() }
            }
            Opcion {
                icono: "carpeta"
                titulo: qsTr("Caché de medios")
                detalle: qsTr("Dónde se guardan las ondas y los proxies, cuánto ocupan y vaciarla.")
                onPulsada: { dialogo.close(); dialogo.cache() }
            }
            Opcion {
                icono: "info"
                titulo: qsTr("Hardware y codificadores")
                detalle: qsTr("La tarjeta gráfica del visor y con qué se decodifica y exporta.")
                onPulsada: { dialogo.close(); dialogo.sistema() }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            Item { Layout.fillWidth: true }
            Boton {
                texto: qsTr("Cerrar")
                onPulsado: dialogo.close()
            }
        }
    }

    // One settings entry: icon, name, a line about it and an arrow.
    component Opcion: Rectangle {
        id: opcion
        property string icono
        property string titulo
        property string detalle
        signal pulsada()
        Layout.fillWidth: true
        implicitHeight: filaOpcion.implicitHeight + 18
        radius: Theme.radio
        color: zonaOpcion.containsMouse ? Theme.panelElevado : Theme.fondo
        border.color: zonaOpcion.containsMouse ? Theme.acento : Theme.borde
        RowLayout {
            id: filaOpcion
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            anchors.leftMargin: 12
            anchors.rightMargin: 10
            spacing: 12
            Icono {
                nombre: opcion.icono
                tam: 18
                color: zonaOpcion.containsMouse ? Theme.acento : Theme.textoSecundario
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2
                Text {
                    Layout.fillWidth: true
                    text: opcion.titulo
                    color: Theme.texto
                    font.pixelSize: Theme.tamTexto
                    font.bold: true
                    elide: Text.ElideRight
                }
                Text {
                    Layout.fillWidth: true
                    text: opcion.detalle
                    color: Theme.textoSecundario
                    font.pixelSize: Theme.tamTextoPequeno
                    wrapMode: Text.WordWrap
                }
            }
            Icono {
                nombre: "siguiente"
                tam: 14
                color: Theme.textoSecundario
            }
        }
        MouseArea {
            id: zonaOpcion
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: opcion.pulsada()
        }
    }
}
