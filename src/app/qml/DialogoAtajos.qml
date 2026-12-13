import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import SharkCut

// Atajos de teclado (M18): todas las acciones por grupos, con sus teclas. «+» graba una
// tecla nueva (la siguiente que se pulse; Esc cancela), × quita una y ↺ vuelve a las de
// fábrica. Si la tecla ya la usa otra acción, se avisa y se puede pasar a esta. Los
// cambios valen para todos los proyectos (Atajos los guarda en QSettings).
Popup {
    id: dialogo

    // Grabando una tecla para esta acción ("" = no).
    property string grabando: ""
    // Tecla grabada que ya usa otra acción: {id, key, text, users} (null = ninguna).
    property var choque: null
    property bool confirmandoTodo: false
    property string filtro: ""

    parent: Overlay.overlay
    anchors.centerIn: parent
    width: Math.min(680, parent ? parent.width - 60 : 680)
    height: Math.min(720, parent ? parent.height - 60 : 720)
    modal: true
    focus: true
    padding: 22
    // Mientras se graba, Esc cancela la grabación (no cierra el diálogo).
    closePolicy: grabando !== "" ? Popup.NoAutoClose
                                 : Popup.CloseOnEscape | Popup.CloseOnPressOutside
    Overlay.modal: Rectangle { color: Theme.velo }
    background: Rectangle {
        color: Theme.panel
        radius: Theme.radio
        border.color: Theme.borde
    }

    onOpened: {
        grabando = ""
        choque = null
        confirmandoTodo = false
        filtro = ""
        buscar.text = ""
        // Lo que se escriba va a la búsqueda (sin disparar los atajos de una tecla).
        buscar.forceActiveFocus()
    }
    onClosed: grabando = ""

    function empezar(id) {
        choque = null
        confirmandoTodo = false
        grabando = id
        captura.forceActiveFocus()
    }

    // La tecla pulsada mientras se graba: libre, se añade; si la usa otra acción, aviso.
    function grabar(id, tecla) {
        grabando = ""
        const usan = Atajos.usersOf(tecla, id)
        if (usan.length === 0) {
            Atajos.add(id, tecla, false)
            return
        }
        choque = { id: id, key: tecla, text: Atajos.displayText(tecla), users: usan }
    }

    readonly property var acciones: {
        const f = filtro.trim().toLowerCase()
        if (f === "")
            return Atajos.actions
        return Atajos.actions.filter((a) => a.name.toLowerCase().indexOf(f) >= 0
                                     || a.group.toLowerCase().indexOf(f) >= 0
                                     || a.keys.some((k) => k.text.toLowerCase().indexOf(f) >= 0))
    }

    // Recibe la pulsación mientras se graba. Se queda también las que serían atajos
    // (Espacio, Ctrl+K…), para que no se ejecuten.
    Item {
        id: captura
        focus: true
        Keys.onShortcutOverride: (e) => e.accepted = dialogo.grabando !== ""
        Keys.onPressed: (e) => {
            if (dialogo.grabando === "")
                return
            e.accepted = true
            if (e.key === Qt.Key_Escape) {
                dialogo.grabando = ""
                return
            }
            const tecla = Atajos.keyFromEvent(e.key, e.modifiers)
            if (tecla !== "")
                dialogo.grabar(dialogo.grabando, tecla)
        }
    }

    contentItem: ColumnLayout {
        spacing: 12

        Text {
            text: qsTr("Atajos de teclado")
            color: Theme.texto
            font.pixelSize: Theme.tamTitulo
            font.bold: true
        }
        Text {
            Layout.fillWidth: true
            wrapMode: Text.WordWrap
            text: qsTr("Pulsa + junto a una acción y luego la tecla o combinación que quieras (Esc "
                  + "cancela). × quita una tecla y ↺ vuelve a las de fábrica. Valen para todos "
                  + "los proyectos; dentro de un campo de texto, las teclas sueltas escriben.")
            color: Theme.textoSecundario
            font.pixelSize: Theme.tamTextoPequeno
        }

        // Buscar por acción, grupo o tecla.
        Rectangle {
            Layout.fillWidth: true
            implicitHeight: 32
            radius: Theme.radio
            color: Theme.fondo
            border.color: buscar.activeFocus ? Theme.acento : Theme.borde
            TextField {
                id: buscar
                anchors.fill: parent
                anchors.leftMargin: 10
                anchors.rightMargin: 10
                color: Theme.texto
                placeholderText: qsTr("Buscar una acción o una tecla")
                placeholderTextColor: Theme.textoDesactivado
                font.pixelSize: Theme.tamTexto
                background: null
                padding: 0
                selectByMouse: true
                onTextChanged: dialogo.filtro = text
            }
        }

        // Aviso: la tecla ya la usa otra acción.
        Rectangle {
            visible: dialogo.choque !== null
            Layout.fillWidth: true
            implicitHeight: filaChoque.implicitHeight + 16
            radius: Theme.radio
            color: Theme.fondo
            border.color: Theme.aviso
            RowLayout {
                id: filaChoque
                anchors.fill: parent
                anchors.margins: 8
                spacing: 8
                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: dialogo.choque
                          ? "«" + dialogo.choque.text + qsTr("» ya la usa «") + dialogo.choque.users.join("», «")
                            + qsTr("». ¿Pasarla a esta acción?")
                          : ""
                    color: Theme.texto
                    font.pixelSize: Theme.tamTextoPequeno
                }
                Boton {
                    texto: qsTr("Cancelar")
                    onPulsado: dialogo.choque = null
                }
                Boton {
                    texto: qsTr("Usarla aquí")
                    acentuado: true
                    onPulsado: {
                        const c = dialogo.choque
                        dialogo.choque = null
                        Atajos.add(c.id, c.key, true)
                    }
                }
            }
        }

        ListView {
            id: lista
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            spacing: 2
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: BarraDesplazamiento {}
            model: dialogo.acciones
            section.property: "group"
            section.delegate: Text {
                required property string section
                width: lista.width
                topPadding: 10
                bottomPadding: 4
                text: section.toUpperCase()
                color: Theme.textoSecundario
                font.pixelSize: Theme.tamTextoPequeno
                font.letterSpacing: 1
            }
            delegate: Rectangle {
                id: fila
                required property var modelData
                readonly property bool grabandoAqui: dialogo.grabando === modelData.id
                width: lista.width - 12
                implicitHeight: 36
                radius: Theme.radio
                color: grabandoAqui ? Theme.panelElevado
                       : zonaFila.containsMouse ? Theme.fondo : "transparent"
                border.color: grabandoAqui ? Theme.acento : "transparent"
                MouseArea {
                    id: zonaFila
                    anchors.fill: parent
                    hoverEnabled: true
                    acceptedButtons: Qt.NoButton
                }
                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 8
                    anchors.rightMargin: 4
                    spacing: 6
                    Text {
                        Layout.fillWidth: true
                        text: fila.modelData.name
                        color: Theme.texto
                        font.pixelSize: Theme.tamTexto
                        elide: Text.ElideRight
                    }
                    // Sus teclas, cada una con su × para quitarla.
                    Repeater {
                        model: fila.modelData.keys
                        delegate: Rectangle {
                            id: chip
                            required property var modelData
                            implicitWidth: filaChip.implicitWidth + 12
                            implicitHeight: 24
                            radius: 4
                            color: Theme.fondo
                            border.color: Theme.borde
                            Row {
                                id: filaChip
                                anchors.centerIn: parent
                                spacing: 4
                                Text {
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: chip.modelData.text
                                    color: Theme.texto
                                    font.pixelSize: Theme.tamTextoPequeno
                                    font.bold: true
                                }
                                Icono {
                                    anchors.verticalCenter: parent.verticalCenter
                                    nombre: "cerrar"
                                    tam: 10
                                    color: zonaQuitar.containsMouse ? Theme.error : Theme.textoSecundario
                                    MouseArea {
                                        id: zonaQuitar
                                        anchors.fill: parent
                                        anchors.margins: -4
                                        hoverEnabled: true
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: Atajos.remove(fila.modelData.id, chip.modelData.key)
                                    }
                                    Ayuda {
                                        visible: zonaQuitar.containsMouse
                                        text: qsTr("Quitar esta tecla")
                                    }
                                }
                            }
                        }
                    }
                    Text {
                        visible: fila.grabandoAqui
                        text: qsTr("Pulsa la tecla…")
                        color: Theme.acento
                        font.pixelSize: Theme.tamTextoPequeno
                        font.bold: true
                    }
                    Text {
                        visible: !fila.grabandoAqui && fila.modelData.keys.length === 0
                        text: qsTr("Sin atajo")
                        color: Theme.textoDesactivado
                        font.pixelSize: Theme.tamTextoPequeno
                    }
                    BotonIcono {
                        icono: "mas"
                        implicitWidth: 28
                        implicitHeight: 26
                        activo: fila.grabandoAqui
                        ayuda: fila.grabandoAqui ? qsTr("Pulsa la tecla (Esc: cancelar)") : qsTr("Añadir una tecla")
                        onPulsado: fila.grabandoAqui ? dialogo.grabando = "" : dialogo.empezar(fila.modelData.id)
                    }
                    BotonIcono {
                        icono: "deshacer"
                        implicitWidth: 28
                        implicitHeight: 26
                        opacity: fila.modelData.isDefault ? 0 : 1
                        enabled: !fila.modelData.isDefault
                        ayuda: qsTr("Volver a las de fábrica")
                        onPulsado: Atajos.reset(fila.modelData.id)
                    }
                }
            }
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 8
            Boton {
                texto: dialogo.confirmandoTodo ? qsTr("¿Seguro? Pulsa otra vez") : qsTr("Restaurar todos")
                enabled: Atajos.customized
                onPulsado: {
                    if (!dialogo.confirmandoTodo) {
                        dialogo.confirmandoTodo = true
                        return
                    }
                    dialogo.confirmandoTodo = false
                    dialogo.choque = null
                    Atajos.resetAll()
                }
            }
            Item { Layout.fillWidth: true }
            Boton {
                texto: qsTr("Cerrar")
                acentuado: true
                onPulsado: dialogo.close()
            }
        }
    }
}
