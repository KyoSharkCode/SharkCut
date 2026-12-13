import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import SharkCut

// Panel izquierdo del editor, con pestañas: Medios (biblioteca), Transiciones, Efectos,
// Texto, Subtítulos y Sonidos.
// Las propiedades de lo seleccionado tienen su propio panel (PanelPropiedades).
Rectangle {
    id: panel

    required property Editor editor
    required property Item fantasma          // lo que se ve al arrastrar un medio
    property int pestana: 0
    signal importar()
    signal crearSubtitulos()
    signal importarSrt()
    signal exportarSrt(int pista)
    signal dividirSubtitulos(int pista)
    signal nuevaSecuencia()
    signal ajustesSecuencia()
    signal cerrarProyecto(var uid)
    // Carpeta abierta en Medios: lo que se importa va ahí.
    readonly property var carpeta: biblioteca.carpeta

    color: Theme.panel
    radius: Theme.radio
    border.color: zonaArchivos.containsDrag ? Theme.acento : Theme.borde

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        // Pestañas del panel
        // Family tab style (Pestana). When the row is wider than the panel (narrow panel
        // or longer translations) it scrolls sideways, with an arrow on the side that has
        // more tabs.
        RowLayout {
            id: cabeceraPestanas
            // The arrows show only when the tabs do not fit, and then both stay put (the
            // one with nothing more on its side, faded) so the row does not jump.
            readonly property bool desborda: filaPestanas.width > width
            Layout.fillWidth: true
            Layout.leftMargin: 6
            Layout.rightMargin: 6
            Layout.topMargin: 6
            Layout.bottomMargin: 6
            spacing: 2
            FlechaPestanas {
                visible: cabeceraPestanas.desborda
                enabled: barraPestanas.contentX > 1
                icono: "anterior"
                onPulsada: barraPestanas.desplazar(-1)
            }
            Flickable {
                id: barraPestanas
                Layout.fillWidth: true
                implicitHeight: filaPestanas.height
                contentWidth: filaPestanas.width
                interactive: contentWidth > width
                boundsBehavior: Flickable.StopAtBounds
                flickableDirection: Flickable.HorizontalFlick
                clip: true
                Behavior on contentX {
                    NumberAnimation { duration: Theme.duracionAnimacion; easing.type: Easing.InOutQuad }
                }
                function desplazar(sentido) {
                    contentX = Math.max(0, Math.min(contentWidth - width, contentX + sentido * width * 0.6))
                }
                function mostrar(x, ancho) {
                    if (x < contentX)
                        contentX = x
                    else if (x + ancho > contentX + width)
                        contentX = x + ancho - width
                }
                // The wheel scrolls the row sideways.
                WheelHandler {
                    enabled: barraPestanas.interactive
                    onWheel: (e) => barraPestanas.desplazar(e.angleDelta.y > 0 || e.angleDelta.x > 0 ? -1 : 1)
                }
                Row {
                    id: filaPestanas
                    spacing: 2
                    // `pestana` es el número de cada una (Texto llegó después: va en su sitio con el 5).
                    Repeater {
                        model: [{ nombre: qsTr("Medios"), pestana: 0 }, { nombre: qsTr("Transiciones"), pestana: 1 },
                                { nombre: qsTr("Efectos"), pestana: 2 }, { nombre: qsTr("Texto"), pestana: 5 },
                                { nombre: qsTr("Subtítulos"), pestana: 3 }, { nombre: qsTr("Sonidos"), pestana: 4 }]
                        delegate: Pestana {
                            required property var modelData
                            texto: modelData.nombre
                            relleno: 9
                            colorHover: Theme.panelElevado
                            activa: panel.pestana === modelData.pestana
                            onPulsada: panel.pestana = modelData.pestana
                            // Keep the active tab in view.
                            onActivaChanged: if (activa) barraPestanas.mostrar(x, width)
                        }
                    }
                }
            }
            FlechaPestanas {
                visible: cabeceraPestanas.desborda
                enabled: barraPestanas.contentX + barraPestanas.width < barraPestanas.contentWidth - 1
                icono: "siguiente"
                onPulsada: barraPestanas.desplazar(1)
            }
        }
        Rectangle { Layout.fillWidth: true; implicitHeight: 1; color: Theme.borde }

        // --- Medios ---
        PanelBiblioteca {
            id: biblioteca
            visible: panel.pestana === 0
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: 10
            editor: panel.editor
            fantasma: panel.fantasma
            onImportar: panel.importar()
            onNuevaSecuencia: panel.nuevaSecuencia()
            onAjustesSecuencia: panel.ajustesSecuencia()
            onCerrarProyecto: (uid) => panel.cerrarProyecto(uid)
        }

        // --- Transiciones ---
        // Dos formas de colocarlas (se recuerda): como un clip en la línea de tiempo, que
        // afecta a todo lo de debajo, o pegadas a los clips (al inicio, al final o en el
        // corte entre dos). Las que tienen variantes (Fade) salen agrupadas.
        Flickable {
            id: vistaTransiciones
            visible: panel.pestana === 1
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: 12
            clip: true
            contentWidth: width
            contentHeight: columnaTransiciones.implicitHeight
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: BarraDesplazamiento {}

            readonly property bool enClips: panel.editor.transitionPlacement === "clips"
            // Las que tienen variantes, por grupos ([{nombre, entradas: [...]}]), y las demás
            // sueltas, en su orden.
            readonly property var grupos: {
                const lista = []
                for (const e of panel.editor.transitionCatalog) {
                    const ultimo = lista.length > 0 ? lista[lista.length - 1] : null
                    if (ultimo && ultimo.nombre === e.group)
                        ultimo.entradas.push(e)
                    else
                        lista.push({ nombre: e.group, entradas: [e] })
                }
                return lista.filter((g) => g.entradas.length > 1)
            }
            readonly property var sueltas: panel.editor.transitionCatalog.filter(
                (e) => panel.editor.transitionCatalog.filter((o) => o.group === e.group).length === 1)

            ColumnLayout {
                id: columnaTransiciones
                width: vistaTransiciones.width - 12 // la barra de desplazamiento
                spacing: 10

                // Cómo se colocan.
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6
                    Repeater {
                        model: [{ valor: "clip", nombre: qsTr("Como clip") },
                                { valor: "clips", nombre: qsTr("En los clips") }]
                        delegate: Rectangle {
                            required property var modelData
                            readonly property bool activo:
                                panel.editor.transitionPlacement === modelData.valor
                            Layout.fillWidth: true
                            implicitHeight: 30
                            radius: Theme.radio
                            color: activo ? Theme.panelElevado : Theme.fondo
                            border.color: activo ? Theme.acento : Theme.borde
                            Text {
                                anchors.centerIn: parent
                                text: parent.modelData.nombre
                                color: parent.activo ? Theme.texto : Theme.textoSecundario
                                font.pixelSize: Theme.tamTexto
                                font.bold: parent.activo
                            }
                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: panel.editor.transitionPlacement = parent.modelData.valor
                            }
                        }
                    }
                }
                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: vistaTransiciones.enClips
                          ? qsTr("Arrastra la transición al inicio, al final o al corte entre dos "
                            + "clips de video: va pegada a ellos y los sigue al moverlos. La "
                            + "flecha la pega en el borde más cercano al cabezal. Una de corte "
                            + "en un borde sin vecino se vuelve de entrada o de salida.")
                          : qsTr("Pulsa la flecha para ponerla centrada en el cabezal, o arrastra la "
                            + "transición a la línea de tiempo: se centra en el corte más cercano "
                            + "(la entrada empieza en él y la salida acaba en él). Va como un clip "
                            + "y afecta a todo lo que hay debajo; se mueve, se corta y se recorta "
                            + "como cualquier clip.")
                    color: Theme.textoSecundario
                    font.pixelSize: Theme.tamTextoPequeno
                }

                Repeater {
                    model: vistaTransiciones.grupos
                    delegate: ColumnLayout {
                        id: grupo
                        required property var modelData
                        Layout.fillWidth: true
                        spacing: 6
                        Text {
                            text: grupo.modelData.nombre.toUpperCase()
                            color: Theme.textoSecundario
                            font.pixelSize: Theme.tamTextoPequeno
                            font.letterSpacing: 1
                        }
                        GridLayout {
                            Layout.fillWidth: true
                            columns: 3
                            columnSpacing: 6
                            rowSpacing: 6
                            Repeater {
                                model: grupo.modelData.entradas
                                delegate: TarjetaTransicion {
                                    required property var modelData
                                    entrada: modelData
                                    compacta: true
                                }
                            }
                        }
                    }
                }
                GridLayout {
                    Layout.fillWidth: true
                    columns: 2
                    columnSpacing: 8
                    rowSpacing: 8
                    Repeater {
                        model: vistaTransiciones.sueltas
                        delegate: TarjetaTransicion {
                            required property var modelData
                            entrada: modelData
                        }
                    }
                }
                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: qsTr("Para probar los ajustes con calma sigue estando la pestaña Transición.")
                    color: Theme.textoDesactivado
                    font.pixelSize: Theme.tamTextoPequeno
                }
            }
        }

        // --- Sonidos: biblioteca de efectos de sonido, por grupos ---
        Flickable {
            id: vistaSonidos
            visible: panel.pestana === 4
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            contentHeight: columnaSonidos.implicitHeight + 24
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: BarraDesplazamiento {}
            ColumnLayout {
                id: columnaSonidos
                x: 12
                y: 12
                width: vistaSonidos.width - 24
                spacing: 6
                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: qsTr("Pulsa reproducir para escucharlo. Arrastra un sonido a una pista de audio "
                          + "(empieza donde lo sueltas) o pulsa + para ponerlo con su golpe en "
                          + "el cabezal.")
                    color: Theme.textoSecundario
                    font.pixelSize: Theme.tamTextoPequeno
                }
                Repeater {
                    model: panel.editor.soundLibrary
                    delegate: ColumnLayout {
                        id: filaSonido
                        required property var modelData
                        required property int index
                        readonly property bool primeroDelGrupo: index === 0
                            || panel.editor.soundLibrary[index - 1].category !== modelData.category
                        Layout.fillWidth: true
                        spacing: 6
                        Text {
                            visible: filaSonido.primeroDelGrupo
                            Layout.topMargin: filaSonido.index === 0 ? 4 : 10
                            text: filaSonido.modelData.category.toUpperCase()
                            color: Theme.textoDesactivado
                            font.pixelSize: Theme.tamTextoPequeno
                            font.letterSpacing: 1
                        }
                        Rectangle {
                            Layout.fillWidth: true
                            implicitHeight: 36
                            radius: Theme.radio
                            color: arrastreSonido.containsMouse ? Theme.panelElevado : "transparent"
                            border.color: arrastreSonido.containsMouse ? Theme.acento : Theme.borde
                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 10
                                anchors.rightMargin: 6
                                spacing: 8
                                // Escuchar: un clic lo hace sonar y otro lo para.
                                BotonIcono {
                                    readonly property bool sonando:
                                        panel.editor.previewSound === filaSonido.modelData.id
                                    icono: sonando ? "detener" : "reproducir"
                                    activo: sonando
                                    implicitWidth: 26
                                    implicitHeight: 26
                                    ayuda: sonando ? qsTr("Parar") : qsTr("Escuchar")
                                    onPulsado: panel.editor.toggleSoundPreview(filaSonido.modelData.id)
                                }
                                Text {
                                    Layout.fillWidth: true
                                    text: filaSonido.modelData.name
                                    color: Theme.texto
                                    font.pixelSize: Theme.tamTexto
                                    elide: Text.ElideRight
                                }
                                Text {
                                    text: Idioma.number(filaSonido.modelData.seconds, 2) + " s"
                                    color: Theme.textoDesactivado
                                    font.pixelSize: Theme.tamTextoPequeno
                                }
                                BotonIcono {
                                    icono: "mas"
                                    implicitWidth: 26
                                    implicitHeight: 26
                                    enabled: panel.editor.hasSequence
                                    ayuda: qsTr("En el cabezal (con su golpe ahí)")
                                    onPulsado: panel.editor.addSoundAtPlayhead(filaSonido.modelData.id)
                                }
                            }
                            MouseArea {
                                id: arrastreSonido
                                anchors.fill: parent
                                anchors.leftMargin: 40 // el botón de escuchar
                                anchors.rightMargin: 36
                                hoverEnabled: true
                                drag.target: panel.fantasma
                                drag.threshold: 6
                                cursorShape: Qt.OpenHandCursor
                                onPressed: (m) => {
                                    const f = panel.fantasma
                                    const p = mapToItem(f.parent, m.x, m.y)
                                    f.x = p.x - 10
                                    f.y = p.y - 14
                                    f.mediaId = undefined
                                    f.transicion = -1
                                    f.efecto = ""
                                    f.sonido = filaSonido.modelData.id
                                    f.nombre = filaSonido.modelData.name
                                    f.Drag.keys = ["sharkcut/sonido"]
                                }
                                onPositionChanged: {
                                    if (drag.active && !panel.fantasma.Drag.active)
                                        panel.fantasma.Drag.active = true
                                }
                                onReleased: {
                                    if (panel.fantasma.Drag.active) {
                                        panel.fantasma.Drag.drop()
                                        panel.fantasma.Drag.active = false
                                    }
                                }
                            }
                        }
                    }
                }
                Text {
                    Layout.fillWidth: true
                    Layout.topMargin: 8
                    wrapMode: Text.WordWrap
                    text: qsTr("Sonidos propios de SharkCut (sintetizados, CC0). Entran a −6 dB; el "
                          + "volumen se cambia en Propiedades.")
                    color: Theme.textoDesactivado
                    font.pixelSize: Theme.tamTextoPequeno
                }
            }
        }

        // --- Subtítulos ---
        ColumnLayout {
            visible: panel.pestana === 3
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: 12
            spacing: 8

            BotonIcono {
                Layout.fillWidth: true
                implicitHeight: 36
                acentuado: true
                texto: qsTr("Crear subtítulos a partir de la transcripción…")
                enabled: panel.editor.hasSequence && !panel.editor.transcribing
                ayuda: qsTr("Escucha el audio de la secuencia y crea una pista de subtítulos")
                onPulsado: panel.crearSubtitulos()
            }
            // Transcripción en curso
            ColumnLayout {
                visible: panel.editor.transcribing
                Layout.fillWidth: true
                spacing: 4
                Text {
                    Layout.fillWidth: true
                    text: panel.editor.transcribeMessage
                    color: Theme.texto
                    font.pixelSize: Theme.tamTextoPequeno
                    wrapMode: Text.WordWrap
                }
                RowLayout {
                    Layout.fillWidth: true
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 6
                        radius: 3
                        color: Theme.fondo
                        Rectangle {
                            width: parent.width * Math.max(0, Math.min(1, panel.editor.transcribeProgress))
                            height: parent.height
                            radius: 3
                            color: Theme.acento
                        }
                    }
                    BotonIcono {
                        texto: qsTr("Cancelar")
                        implicitHeight: 24
                        onPulsado: panel.editor.cancelTranscription()
                    }
                }
            }
            BotonIcono {
                Layout.fillWidth: true
                icono: "mas"
                texto: qsTr("Añadir un subtítulo en el cabezal")
                enabled: panel.editor.hasSequence
                ayuda: qsTr("También: doble clic en una pista de subtítulos")
                onPulsado: panel.editor.addCaptionAtPlayhead(-1)
            }
            RowLayout {
                Layout.fillWidth: true
                spacing: 6
                BotonIcono {
                    Layout.fillWidth: true
                    texto: qsTr("Nueva pista")
                    enabled: panel.editor.hasSequence
                    onPulsado: panel.editor.addCaptionTrack()
                }
                BotonIcono {
                    Layout.fillWidth: true
                    icono: "importar"
                    texto: qsTr("Importar .srt…")
                    enabled: panel.editor.hasSequence
                    onPulsado: panel.importarSrt()
                }
            }

            Text {
                Layout.topMargin: 6
                visible: panel.editor.captionTracks.length > 0
                text: qsTr("PISTAS DE SUBTÍTULOS")
                color: Theme.textoDesactivado
                font.pixelSize: Theme.tamTextoPequeno
                font.letterSpacing: 0.6
            }
            Repeater {
                model: panel.editor.captionTracks
                delegate: Rectangle {
                    id: filaSub
                    required property var modelData
                    Layout.fillWidth: true
                    implicitHeight: 40
                    radius: Theme.radio
                    color: "transparent"
                    border.color: Theme.borde
                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        anchors.rightMargin: 6
                        spacing: 6
                        Text {
                            Layout.fillWidth: true
                            text: filaSub.modelData.name + " · " + filaSub.modelData.count
                                  + (filaSub.modelData.count === 1 ? qsTr(" subtítulo") : qsTr(" subtítulos"))
                            color: Theme.texto
                            font.pixelSize: Theme.tamTexto
                            elide: Text.ElideRight
                        }
                        BotonIcono {
                            texto: qsTr("Dividir…")
                            implicitHeight: 26
                            enabled: filaSub.modelData.count > 0 && !filaSub.modelData.locked
                            ayuda: qsTr("Volver a dividir con otros caracteres por línea, líneas…")
                            onPulsado: panel.dividirSubtitulos(filaSub.modelData.index)
                        }
                        BotonIcono {
                            icono: "exportar"
                            implicitHeight: 26
                            enabled: filaSub.modelData.count > 0
                            ayuda: qsTr("Exportar como .srt")
                            onPulsado: panel.exportarSrt(filaSub.modelData.index)
                        }
                    }
                }
            }
            Text {
                Layout.fillWidth: true
                wrapMode: Text.WordWrap
                text: qsTr("Selecciona un subtítulo en la línea de tiempo para cambiar su texto y su "
                      + "estilo en Propiedades (a él solo o a toda la pista), o aplicar un ajuste "
                      + "guardado.")
                color: Theme.textoDesactivado
                font.pixelSize: Theme.tamTextoPequeno
            }
            Item { Layout.fillHeight: true }
        }

        // --- Efectos (con los ajustes guardados debajo; se desplaza si no cabe) ---
        Flickable {
            id: vistaEfectos
            visible: panel.pestana === 2
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            contentHeight: columnaEfectos.implicitHeight + 24
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: BarraDesplazamiento {}
            ColumnLayout {
                id: columnaEfectos
                x: 12
                y: 12
                width: vistaEfectos.width - 24
                spacing: 8
                // Cada efecto se arrastra a un clip de video o se aplica al seleccionado.
                Repeater {
                    model: [
                        { clave: "croma", nombre: qsTr("Croma (pantalla verde)") },
                        { clave: "byn", nombre: qsTr("Blanco y negro") },
                        { clave: "tinte", nombre: qsTr("Tinte de color") },
                        { clave: "desenfoque", nombre: qsTr("Desenfoque") },
                        { clave: "esquinas", nombre: qsTr("Esquinas redondeadas") },
                        { clave: "sombra", nombre: qsTr("Sombra") },
                        { clave: "resplandor", nombre: qsTr("Resplandor") }
                    ]
                    delegate: FilaEfecto {
                        required property var modelData
                        clave: modelData.clave
                        nombre: modelData.nombre
                    }
                }
                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: qsTr("Arrastra un efecto sobre un clip de video de la línea de tiempo (o "
                          + "selecciona el clip y pulsa Aplicar). Con varios clips seleccionados "
                          + "(arrastra en una zona vacía de la línea de tiempo para marcarlos), "
                          + "va a todos. Después se ajusta o se quita en "
                          + "Propiedades. Croma busca solo el color del fondo; la sombra y el "
                          + "resplandor siguen la forma del clip (también su transparencia).")
                    color: Theme.textoDesactivado
                    font.pixelSize: Theme.tamTextoPequeno
                }

                // Ajustes guardados (presets): se arrastran igual que los efectos.
                Text {
                    Layout.topMargin: 6
                    text: qsTr("AJUSTES GUARDADOS")
                    color: Theme.textoSecundario
                    font.pixelSize: Theme.tamTextoPequeno
                    font.letterSpacing: 1
                }
                Text {
                    visible: panel.editor.clipPresets.length === 0
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: qsTr("Todavía no hay ninguno. Selecciona un clip de video y pulsa «Guardar como "
                          + "ajuste…» en Propiedades: su colocación, efectos y animación quedan aquí "
                          + "para arrastrarlos a otros clips.")
                    color: Theme.textoDesactivado
                    font.pixelSize: Theme.tamTextoPequeno
                }
                Repeater {
                    model: panel.editor.clipPresets
                    delegate: FilaEfecto {
                        id: filaAjuste
                        required property var modelData
                        clave: "ajuste:" + modelData.name
                        nombre: modelData.name
                        detalle: modelData.summary
                        // Borrar pide confirmación: el primer clic arma el botón.
                        property bool confirmando: false
                        BotonIcono {
                            icono: "lapiz"
                            implicitWidth: 26
                            implicitHeight: 26
                            ayuda: qsTr("Cambiar el nombre")
                            onPulsado: dialogoNombreAjuste.pedir(qsTr("Cambiar el nombre del ajuste"),
                                filaAjuste.modelData.name, qsTr("Cambiar"),
                                (nuevo) => panel.editor.renameClipPreset(filaAjuste.modelData.name, nuevo))
                        }
                        BotonIcono {
                            icono: filaAjuste.confirmando ? "" : "quitar"
                            texto: filaAjuste.confirmando ? qsTr("¿Borrar?") : ""
                            acentuado: filaAjuste.confirmando
                            implicitWidth: filaAjuste.confirmando ? 74 : 26
                            implicitHeight: 26
                            ayuda: qsTr("Borrar el ajuste")
                            onPulsado: {
                                if (filaAjuste.confirmando)
                                    panel.editor.removeClipPreset(filaAjuste.modelData.name)
                                else {
                                    filaAjuste.confirmando = true
                                    desarmar.restart()
                                }
                            }
                            Timer {
                                id: desarmar
                                interval: 3000
                                onTriggered: filaAjuste.confirmando = false
                            }
                        }
                    }
                }
            }
        }

        // --- Texto: textos libres, con el estilo de siempre o el de un ajuste guardado ---
        Flickable {
            id: vistaTexto
            visible: panel.pestana === 5
            Layout.fillWidth: true
            Layout.fillHeight: true
            clip: true
            contentHeight: columnaTexto.implicitHeight + 24
            boundsBehavior: Flickable.StopAtBounds
            ScrollBar.vertical: BarraDesplazamiento {}
            ColumnLayout {
                id: columnaTexto
                x: 12
                y: 12
                width: vistaTexto.width - 24
                spacing: 8
                BotonIcono {
                    Layout.fillWidth: true
                    implicitHeight: 36
                    acentuado: true
                    icono: "mas"
                    texto: qsTr("Añadir texto en el cabezal")
                    enabled: panel.editor.hasSequence
                    ayuda: qsTr("Encima de lo que se ve; luego se escribe en Propiedades")
                    onPulsado: panel.editor.addTextAtPlayhead("")
                }
                FilaTexto {
                    ajuste: ""
                    nombre: qsTr("Texto")
                    detalle: qsTr("Blanco con contorno, centrado")
                }
                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: qsTr("Arrastra un texto a una pista de video de la línea de tiempo (o pulsa "
                          + "Añadir para ponerlo en el cabezal). Se escribe y se le da estilo en "
                          + "Propiedades; se mueve, escala y gira en el visor como un clip, con "
                          + "keyframes, efectos y ajustes guardados.")
                    color: Theme.textoDesactivado
                    font.pixelSize: Theme.tamTextoPequeno
                }
                Text {
                    Layout.topMargin: 6
                    text: qsTr("ESTILOS GUARDADOS")
                    color: Theme.textoSecundario
                    font.pixelSize: Theme.tamTextoPequeno
                    font.letterSpacing: 1
                }
                // Los mismos ajustes de estilo que los subtítulos.
                Repeater {
                    model: panel.editor.captionPresets
                    delegate: FilaTexto {
                        required property var modelData
                        ajuste: modelData.name
                        nombre: modelData.name
                        detalle: modelData.builtin ? qsTr("De fábrica") : qsTr("Guardado por ti")
                    }
                }
            }
        }

    }

    // Archivos arrastrados desde el explorador: a la biblioteca.
    DropArea {
        id: zonaArchivos
        anchors.fill: parent
        keys: ["text/uri-list"]
        onDropped: (soltado) => {
            if (soltado.hasUrls) {
                panel.editor.importFiles(soltado.urls, -1, -1, panel.carpeta)
                soltado.acceptProposedAction()
            }
        }
    }

    DialogoNombre { id: dialogoNombreAjuste }

    // Un texto de la pestaña Texto (con el estilo de un ajuste guardado, o el de siempre si
    // `ajuste` está vacío): se arrastra a una pista de video o se añade en el cabezal.
    component FilaTexto: Rectangle {
        id: filaTexto
        property string ajuste
        property string nombre
        property string detalle
        Layout.fillWidth: true
        implicitHeight: 48
        radius: Theme.radio
        color: arrastreTexto.containsMouse ? Theme.panelElevado : "transparent"
        border.color: arrastreTexto.containsMouse ? Theme.acento : Theme.borde
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 12
            anchors.rightMargin: 8
            spacing: 6
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 1
                Text {
                    Layout.fillWidth: true
                    text: filaTexto.nombre
                    elide: Text.ElideRight
                    color: Theme.texto
                    font.pixelSize: Theme.tamTexto
                }
                Text {
                    visible: filaTexto.detalle.length > 0
                    Layout.fillWidth: true
                    text: filaTexto.detalle
                    elide: Text.ElideRight
                    color: Theme.textoDesactivado
                    font.pixelSize: Theme.tamTextoPequeno
                }
            }
            BotonIcono {
                id: botonAnadirTexto
                texto: qsTr("Añadir")
                implicitHeight: 26
                enabled: panel.editor.hasSequence
                ayuda: qsTr("En el cabezal")
                onPulsado: panel.editor.addTextAtPlayhead(filaTexto.ajuste)
            }
        }
        MouseArea {
            id: arrastreTexto
            anchors.fill: parent
            anchors.rightMargin: botonAnadirTexto.width + 12
            hoverEnabled: true
            drag.target: panel.fantasma
            drag.threshold: 6
            cursorShape: Qt.OpenHandCursor
            onPressed: (m) => {
                const f = panel.fantasma
                const p = mapToItem(f.parent, m.x, m.y)
                f.x = p.x - 10
                f.y = p.y - 14
                f.mediaId = undefined
                f.transicion = -1
                f.efecto = ""
                f.ajusteTexto = filaTexto.ajuste
                f.nombre = filaTexto.ajuste.length > 0 ? qsTr("Texto · ") + filaTexto.ajuste : qsTr("Texto")
                f.Drag.keys = ["sharkcut/texto"]
            }
            onPositionChanged: {
                if (drag.active && !panel.fantasma.Drag.active)
                    panel.fantasma.Drag.active = true
            }
            onReleased: {
                if (panel.fantasma.Drag.active) {
                    panel.fantasma.Drag.drop()
                    panel.fantasma.Drag.active = false
                }
            }
        }
    }

    // Un efecto (o un ajuste guardado) de la pestaña Efectos: se arrastra sobre un clip de
    // video o se aplica al seleccionado. Los hijos van como botones a la derecha.
    component FilaEfecto: Rectangle {
        id: fila
        property string clave   // lo que recibe applyEffect
        property string nombre
        property string detalle // segunda línea (opcional)
        default property alias botones: extra.data
        Layout.fillWidth: true
        implicitHeight: detalle.length > 0 ? 48 : 40
        radius: Theme.radio
        color: arrastre.containsMouse ? Theme.panelElevado : "transparent"
        border.color: arrastre.containsMouse ? Theme.acento : Theme.borde
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 12
            anchors.rightMargin: 8
            spacing: 6
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 1
                Text {
                    Layout.fillWidth: true
                    text: fila.nombre
                    elide: Text.ElideRight
                    color: Theme.texto
                    font.pixelSize: Theme.tamTexto
                }
                Text {
                    visible: fila.detalle.length > 0
                    Layout.fillWidth: true
                    text: fila.detalle
                    elide: Text.ElideRight
                    color: Theme.textoDesactivado
                    font.pixelSize: Theme.tamTextoPequeno
                }
            }
            RowLayout {
                id: botonesFila
                spacing: 4
                RowLayout {
                    id: extra
                    spacing: 4
                }
                BotonIcono {
                    // El clip de video seleccionado; con varios, va a todos los de video.
                    readonly property var sel: panel.editor.selectedClip
                    readonly property var objetivo: sel.count === 1 ? sel.video : (sel.firstVideo || 0)
                    texto: qsTr("Aplicar")
                    implicitHeight: 26
                    enabled: objetivo !== undefined && objetivo !== 0
                    ayuda: sel.count > 1 ? qsTr("A los ") + sel.videoCount + qsTr(" clips de video seleccionados")
                                         : qsTr("Al clip de video seleccionado")
                    onPulsado: panel.editor.applyEffect(objetivo, fila.clave)
                }
            }
        }
        MouseArea {
            id: arrastre
            // Deja libres los botones.
            anchors.fill: parent
            anchors.rightMargin: botonesFila.width + 12
            hoverEnabled: true
            drag.target: panel.fantasma
            drag.threshold: 6
            cursorShape: Qt.OpenHandCursor
            onPressed: (m) => {
                const f = panel.fantasma
                const p = mapToItem(f.parent, m.x, m.y)
                f.x = p.x - 10
                f.y = p.y - 14
                f.mediaId = undefined
                f.transicion = -1
                f.efecto = fila.clave
                f.nombre = fila.nombre
                f.Drag.keys = ["sharkcut/efecto"]
            }
            onPositionChanged: {
                if (drag.active && !panel.fantasma.Drag.active)
                    panel.fantasma.Drag.active = true
            }
            onReleased: {
                if (panel.fantasma.Drag.active) {
                    panel.fantasma.Drag.drop()
                    panel.fantasma.Drag.active = false
                }
            }
        }
    }

    // Una transición del catálogo (con su variante): la flecha la pone en el cabezal (como
    // clip o pegada a los clips, según la pestaña) y se arrastra a la línea de tiempo.
    component TarjetaTransicion: Rectangle {
        id: tarjeta
        property var entrada
        property bool compacta: false // en un grupo de variantes (más estrecha)
        readonly property string detalle: entrada.variant === 1 ? qsTr("Desde negro")
                                          : entrada.variant === 2 ? qsTr("A negro")
                                          : compacta ? qsTr("Entre dos clips")
                                          : entrada.sound.length > 0 ? entrada.sound
                                          : qsTr("Sin sonido")
        // The detail line names its sound (with the sound icon in front)
        readonly property bool conSonido: entrada.variant !== 1 && entrada.variant !== 2 && !compacta
                                          && entrada.sound.length > 0
        Layout.fillWidth: true
        implicitHeight: compacta ? 46 : 50
        radius: Theme.radio
        color: arrastre.containsMouse ? Theme.borde : Theme.panelElevado
        border.color: arrastre.containsMouse ? Theme.clipTransicion : Theme.borde
        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: tarjeta.compacta ? 6 : 10
            anchors.rightMargin: 6
            spacing: tarjeta.compacta ? 6 : 10
            // Botón: ponerla en el cabezal.
            Rectangle {
                id: boton
                implicitWidth: tarjeta.compacta ? 26 : 32
                implicitHeight: implicitWidth
                radius: Theme.radio
                color: zonaPoner.containsMouse ? Qt.lighter(Theme.clipTransicion, 1.25)
                                               : Theme.clipTransicion
                border.color: zonaPoner.containsMouse ? Theme.texto : "transparent"
                opacity: panel.editor.hasSequence ? 1 : 0.5
                Icono {
                    anchors.centerIn: parent
                    nombre: "transicion"
                    tam: tarjeta.compacta ? 15 : 18
                    color: Theme.texto
                }
                MouseArea {
                    id: zonaPoner
                    anchors.fill: parent
                    hoverEnabled: true
                    enabled: panel.editor.hasSequence
                    cursorShape: Qt.PointingHandCursor
                    onClicked: panel.editor.transitionPlacement === "clips"
                               ? panel.editor.attachTransitionAtPlayhead(tarjeta.entrada.typeIndex,
                                                                         tarjeta.entrada.variant)
                               : panel.editor.addEffectClipAtPlayhead(tarjeta.entrada.typeIndex,
                                                                      tarjeta.entrada.variant)
                }
                Ayuda {
                    visible: zonaPoner.containsMouse
                    text: panel.editor.transitionPlacement === "clips"
                          ? qsTr("En el borde de clip más cercano al cabezal")
                          : tarjeta.entrada.variant === 1 ? qsTr("Empieza en el cabezal")
                          : tarjeta.entrada.variant === 2 ? qsTr("Acaba en el cabezal")
                          : qsTr("En el cabezal (su centro, con su sonido)")
                }
            }
            ColumnLayout {
                Layout.fillWidth: true
                spacing: 1
                Text {
                    Layout.fillWidth: true
                    text: tarjeta.entrada.name
                    color: Theme.texto
                    font.pixelSize: Theme.tamTexto
                    elide: Text.ElideRight
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 4
                    Icono {
                        visible: tarjeta.conSonido
                        nombre: "sonido"
                        tam: 11
                        color: Theme.textoSecundario
                    }
                    Text {
                        Layout.fillWidth: true
                        text: tarjeta.detalle
                        color: Theme.textoSecundario
                        font.pixelSize: Theme.tamTextoPequeno
                        elide: Text.ElideRight
                    }
                }
            }
        }
        ArrastreTransicion {
            id: arrastre
            anchors.fill: parent
            anchors.leftMargin: boton.width + (tarjeta.compacta ? 8 : 14) // el botón
            indice: tarjeta.entrada.typeIndex
            variante: tarjeta.entrada.variant
            nombre: tarjeta.entrada.group !== tarjeta.entrada.name
                    ? tarjeta.entrada.group + " · " + tarjeta.entrada.name : tarjeta.entrada.name
            fantasma: panel.fantasma
        }
    }

    // Arrow beside the tab row when some tabs are out of view.
    component FlechaPestanas: Rectangle {
        id: flecha
        property string icono
        signal pulsada()
        implicitWidth: 20
        implicitHeight: 30
        radius: Theme.radio
        opacity: enabled ? 1 : Theme.opacidadDesactivado
        color: zonaFlecha.containsMouse ? Theme.panelElevado : "transparent"
        Icono {
            anchors.centerIn: parent
            nombre: flecha.icono
            tam: 14
            color: zonaFlecha.containsMouse ? Theme.texto : Theme.textoSecundario
        }
        MouseArea {
            id: zonaFlecha
            anchors.fill: parent
            hoverEnabled: true
            enabled: flecha.enabled
            onClicked: flecha.pulsada()
        }
    }
}
