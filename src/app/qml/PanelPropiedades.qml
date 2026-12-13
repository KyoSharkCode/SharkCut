import QtQuick
import QtQuick.Controls.Basic
import QtQuick.Layouts
import SharkCut

// Panel Propiedades del editor (entre la biblioteca y el visor): lo que se ha
// seleccionado en la línea de tiempo, un clip (posición, escala, opacidad, recorte,
// volumen) o una transición (tipo, duración, curva, sonido).
Rectangle {
    id: panel

    required property Editor editor
    // El imán de la línea de tiempo: con él encendido, cambiar la velocidad mueve lo de detrás.
    property bool iman: true

    color: Theme.panel
    radius: Theme.radio
    border.color: Theme.borde

    Text {
        x: 14
        y: 10
        text: qsTr("Propiedades")
        color: Theme.texto
        font.pixelSize: Theme.tamTexto
        font.bold: true
    }
    Rectangle { y: 36; width: parent.width; height: 1; color: Theme.borde }

    // --- Propiedades del clip seleccionado ---
    Flickable {
        id: propiedades
        anchors.fill: parent
        anchors.topMargin: 37
        contentHeight: columnaPropiedades.implicitHeight + 28
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        ScrollBar.vertical: BarraDesplazamiento {}

        readonly property var tr: panel.editor.selectedTransition
        readonly property bool hayTransicion: tr.id !== undefined
        readonly property var sel: panel.editor.selectedClip
        readonly property bool uno: sel.count === 1
        readonly property bool hayVideo: uno && sel.video !== 0
        readonly property bool hayAudio: uno && sel.audio !== 0
        readonly property var t: hayVideo ? sel.transform : ({})
        readonly property var croma: t.chromaKey || ({})
        readonly property var fx: t.effects || ({})
        readonly property var anim: hayVideo && sel.animation ? sel.animation : ({})
        readonly property var sub: panel.editor.selectedCaption
        readonly property bool haySubtitulo: sub.count > 0
        // Texto libre seleccionado (un clip de video sin medio): se edita con lo mismo que
        // un subtítulo.
        readonly property bool hayTexto: hayVideo && sel.text !== undefined && !haySubtitulo
        readonly property var estilo: haySubtitulo
            ? (estiloPista ? sub.trackStyle : sub.style)
            : hayTexto ? sel.text.style : ({})
        property bool estiloPista: false // el estilo se aplica a la pista entera
        function vistaEstilo(valores) {
            if (hayTexto)
                panel.editor.previewTextStyle(sel.video, valores)
            else
                panel.editor.previewCaptionStyle(valores, estiloPista)
        }
        function aplicarEstilo(valores, etiqueta) {
            if (hayTexto)
                panel.editor.setTextStyle(sel.video, valores, etiqueta)
            else
                panel.editor.setCaptionStyle(valores, estiloPista, etiqueta)
        }
        readonly property string textoActual: hayTexto ? (sel.text.content || "") : (sub.text || "")
        readonly property bool hayCroma: hayVideo && croma.added === true
        readonly property bool videoEditable: hayVideo && !sel.videoLocked

        // Al aplicar o detectar la pantalla verde, se lleva a la vista su sección.
        // Lo mismo con los demás efectos al aplicarlos desde la pestaña Efectos.
        property Item seccionPendiente: null
        Connections {
            target: panel.editor
            function onKeyColorDetected(found) {
                propiedades.seccionPendiente = cabeceraCroma
                desplazarCroma.restart()
            }
            function onEffectApplied(efecto) {
                if (efecto.startsWith("ajuste:"))
                    return // un ajuste guardado: cambia varias secciones a la vez
                propiedades.seccionPendiente = efecto === "byn" ? seccionByn
                    : efecto === "tinte" ? seccionTinte
                    : efecto === "desenfoque" ? seccionDesenfoque
                    : efecto === "esquinas" ? seccionEsquinas : seccionSombra
                desplazarCroma.restart()
            }
        }
        // Espera a que la columna coloque la sección recién añadida.
        Timer {
            id: desplazarCroma
            interval: 80
            onTriggered: {
                if (propiedades.seccionPendiente)
                    propiedades.contentY = Math.max(0, Math.min(propiedades.seccionPendiente.y,
                        propiedades.contentHeight - propiedades.height))
            }
        }

        function vista(valores) { panel.editor.previewTransform(sel.video, valores) }
        function aplicar(valores, etiqueta) { panel.editor.setClipTransform(sel.video, valores, etiqueta) }

        ColumnLayout {
            id: columnaPropiedades
            x: 14
            y: 14
            width: propiedades.width - 28
            spacing: 10

            // --- Transición-clip seleccionada (afecta a todo lo de debajo) ---
            ColumnLayout {
                id: propiedadesEfecto
                readonly property var ef: propiedades.sel.effect || ({})
                readonly property var idClip: propiedades.sel.effectClip || 0
                visible: propiedades.sel.count === 1 && idClip !== 0
                enabled: visible && !ef.locked
                Layout.fillWidth: true
                spacing: 10
                function cambiar(valores) { panel.editor.setEffectClip(idClip, valores) }

                Text {
                    text: qsTr("TRANSICIÓN")
                    color: Theme.textoDesactivado
                    font.pixelSize: Theme.tamTextoPequeno
                    font.letterSpacing: 0.6
                }
                RowLayout {
                    Layout.fillWidth: true
                    Rectangle {
                        implicitWidth: 22
                        implicitHeight: 22
                        radius: 4
                        color: Theme.clipTransicion
                        Icono { anchors.centerIn: parent; nombre: "transicion"; tam: 14; color: Theme.texto }
                    }
                    Text {
                        Layout.fillWidth: true
                        text: (propiedades.sel.name || "") + " · " + (propiedadesEfecto.ef.track || "")
                        color: Theme.texto
                        font.pixelSize: Theme.tamTexto
                        font.bold: true
                        elide: Text.ElideRight
                    }
                    Chip {
                        visible: propiedadesEfecto.ef.locked === true
                        texto: qsTr("BLOQUEADA")
                        colorTexto: Theme.aviso
                    }
                }
                Selector {
                    etiqueta: qsTr("Tipo")
                    model: panel.editor.transitionNames
                    indice: propiedadesEfecto.ef.typeIndex !== undefined ? propiedadesEfecto.ef.typeIndex : 0
                    onElegido: (i) => propiedadesEfecto.cambiar({ typeIndex: i })
                }
                // Entrada (desde negro), salida (a negro) o corte: solo en los tipos que la tienen.
                Selector {
                    visible: propiedadesEfecto.ef.hasVariants === true
                    etiqueta: qsTr("Variante")
                    model: panel.editor.transitionVariantNames
                    indice: propiedadesEfecto.ef.variant || 0
                    onElegido: (i) => propiedadesEfecto.cambiar({ variant: i })
                }
                CampoNumero {
                    etiqueta: qsTr("Duración")
                    unidad: qsTr("fot.")
                    paso: 0.25
                    desde: 2
                    hasta: 36000
                    valor: propiedadesEfecto.ef.length || 0
                    onCambiado: (v) => propiedadesEfecto.cambiar({ length: Math.round(v) })
                }
                Deslizador {
                    etiqueta: qsTr("Intensidad")
                    from: 0
                    to: 1
                    stepSize: 0.01
                    valor: propiedadesEfecto.ef.intensity !== undefined ? propiedadesEfecto.ef.intensity : 0.6
                    textoValor: Math.round(valorActual * 100) + " %"
                    onSoltado: (v) => propiedadesEfecto.cambiar({ intensity: v })
                }
                Deslizador {
                    etiqueta: qsTr("Desenfoque de movimiento")
                    from: 0
                    to: 1
                    stepSize: 0.01
                    valor: propiedadesEfecto.ef.blur !== undefined ? propiedadesEfecto.ef.blur : 0.6
                    textoValor: Math.round(valorActual * 100) + " %"
                    onSoltado: (v) => propiedadesEfecto.cambiar({ blur: v })
                }
                Selector {
                    etiqueta: qsTr("Curva de movimiento")
                    model: panel.editor.easingNames
                    indice: propiedadesEfecto.ef.easingIndex !== undefined ? propiedadesEfecto.ef.easingIndex : 0
                    onElegido: (i) => propiedadesEfecto.cambiar({ easingIndex: i })
                }
                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: qsTr("Se aplica a todo lo que hay debajo en su tramo. Muévela, córtala") + Atajos.hints.cuchilla + qsTr(" o "
                          + "recorta sus bordes en la línea de tiempo como un clip; al cambiar la "
                          + "duración vuelve a verse entera. ")
                          + (propiedades.sel.linked
                             ? qsTr("Su sonido va enlazado: se mueve y se quita con ella, y al "
                               + "recortarla cada uno conserva su duración.")
                             : qsTr("No tiene un sonido enlazado."))
                    color: Theme.textoDesactivado
                    font.pixelSize: Theme.tamTextoPequeno
                }
                BotonIcono {
                    visible: propiedades.sel.linked === true
                    Layout.fillWidth: true
                    icono: "desvincular"
                    texto: qsTr("Desvincular la transición y su sonido")
                    ayuda: qsTr("Para mover o quitar la transición y su sonido por separado")
                    onPulsado: panel.editor.unlinkSelection()
                }
            }

            // --- Transición seleccionada ---
            ColumnLayout {
                id: propiedadesTransicion
                visible: propiedades.hayTransicion
                enabled: propiedades.hayTransicion && !propiedades.tr.locked
                Layout.fillWidth: true
                spacing: 10

                readonly property real fps: Math.max(1, panel.editor.fps)
                function segundos(fotogramas) {
                    return Idioma.number(fotogramas / fps, 2) + " s"
                }

                Text {
                    text: qsTr("TRANSICIÓN SELECCIONADA")
                    color: Theme.textoDesactivado
                    font.pixelSize: Theme.tamTextoPequeno
                    font.letterSpacing: 0.6
                }
                RowLayout {
                    Layout.fillWidth: true
                    Rectangle {
                        implicitWidth: 22
                        implicitHeight: 22
                        radius: 4
                        color: Theme.clipTransicion
                        Icono { anchors.centerIn: parent; nombre: "transicion"; tam: 14; color: Theme.texto }
                    }
                    Text {
                        Layout.fillWidth: true
                        text: (propiedades.tr.name || "") + " · " + (propiedades.tr.track || "")
                        color: Theme.texto
                        font.pixelSize: Theme.tamTexto
                        font.bold: true
                        elide: Text.ElideRight
                    }
                    Chip {
                        visible: propiedades.hayTransicion && propiedades.tr.locked
                        texto: qsTr("BLOQUEADA")
                        colorTexto: Theme.aviso
                    }
                }
                Selector {
                    etiqueta: qsTr("Tipo")
                    model: panel.editor.transitionNames
                    indice: propiedades.tr.typeIndex !== undefined ? propiedades.tr.typeIndex : 0
                    onElegido: (i) => panel.editor.setTransitionType(propiedades.tr.id, i)
                }
                // Entrada: pegada al inicio de su clip; salida: al final; corte: entre dos.
                Selector {
                    visible: propiedades.tr.hasVariants === true
                    etiqueta: qsTr("Variante")
                    model: panel.editor.transitionVariantNames
                    indice: propiedades.tr.variant || 0
                    onElegido: (i) => panel.editor.setTransitionVariant(propiedades.tr.id, i)
                }
                CampoNumero {
                    etiqueta: qsTr("Duración")
                    unidad: qsTr("fot.")
                    paso: 0.25
                    desde: 2
                    hasta: (propiedades.tr.maxBefore || 0) + (propiedades.tr.maxAfter || 0)
                    valor: propiedades.tr.length || 0
                    onCambiado: (v) => {
                        // Repartida como estaba antes y después del corte.
                        const t = propiedades.tr
                        const total = Math.round(v)
                        const parteAntes = t.length > 0 ? t.before / t.length : 0.5
                        let antes = Math.min(t.maxBefore, Math.round(total * parteAntes))
                        let despues = Math.min(t.maxAfter, total - antes)
                        antes = Math.min(t.maxBefore, total - despues)
                        panel.editor.setTransitionLength(t.id, antes, despues)
                    }
                }
                Text {
                    Layout.fillWidth: true
                    text: propiedadesTransicion.segundos(propiedades.tr.length || 0) + " · "
                          + (propiedades.tr.variant === 1
                             ? qsTr("pegada al inicio del clip, hacia dentro")
                             : propiedades.tr.variant === 2
                               ? qsTr("pegada al final del clip, hacia dentro")
                               : (propiedades.tr.before || 0) + qsTr(" antes del corte y ")
                                 + (propiedades.tr.after || 0) + qsTr(" después"))
                          + qsTr(" (arrastra sus bordes en la línea de tiempo)")
                    wrapMode: Text.WordWrap
                    color: Theme.textoSecundario
                    font.pixelSize: Theme.tamTextoPequeno
                }
                Deslizador {
                    etiqueta: qsTr("Intensidad")
                    from: 0
                    to: 1
                    stepSize: 0.01
                    valor: propiedades.tr.intensity !== undefined ? propiedades.tr.intensity : 0.6
                    textoValor: Math.round(valorActual * 100) + " %"
                    onSoltado: (v) => panel.editor.setTransitionValue(propiedades.tr.id, "intensity", v)
                }
                Deslizador {
                    etiqueta: qsTr("Desenfoque de movimiento")
                    from: 0
                    to: 1
                    stepSize: 0.01
                    valor: propiedades.tr.blur !== undefined ? propiedades.tr.blur : 0.6
                    textoValor: Math.round(valorActual * 100) + " %"
                    onSoltado: (v) => panel.editor.setTransitionValue(propiedades.tr.id, "blur", v)
                }
                Selector {
                    etiqueta: qsTr("Curva de movimiento")
                    model: panel.editor.easingNames
                    indice: propiedades.tr.easingIndex !== undefined ? propiedades.tr.easingIndex : 0
                    onElegido: (i) => panel.editor.setTransitionValue(propiedades.tr.id, "easing", i)
                }

                Separador {}
                Selector {
                    etiqueta: qsTr("Efecto de sonido")
                    model: panel.editor.soundNames
                    indice: propiedades.tr.soundIndex !== undefined ? propiedades.tr.soundIndex : 0
                    onElegido: (i) => panel.editor.setTransitionSound(propiedades.tr.id, i)
                }
                RowLayout {
                    visible: propiedades.tr.hasSound === true
                    Layout.fillWidth: true
                    spacing: 8
                    Deslizador {
                        etiqueta: qsTr("Volumen del sonido")
                        from: -60
                        to: 15
                        stepSize: 0.5
                        valor: propiedades.tr.soundVolumeDb !== undefined ? propiedades.tr.soundVolumeDb : 0
                        textoValor: valorActual <= -60 ? qsTr("Silencio")
                                    : (valorActual > 0 ? "+" : "") + Idioma.number(valorActual, 1) + " dB"
                        onSoltado: (v) => panel.editor.setClipVolume(propiedades.tr.soundClip, v)
                    }
                }
                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: qsTr("El sonido es un clip de audio normal: puedes moverlo o recortarlo en la "
                          + "línea de tiempo. Se coloca con su golpe en el corte, en la primera pista "
                          + "de audio libre.")
                    color: Theme.textoDesactivado
                    font.pixelSize: Theme.tamTextoPequeno
                }
                BotonIcono {
                    Layout.fillWidth: true
                    icono: "quitar"
                    texto: qsTr("Quitar la transición")
                    ayuda: qsTr("Quita la transición y su sonido") + Atajos.hints.quitar
                    onPulsado: panel.editor.removeTransition(propiedades.tr.id)
                }
            }

            // --- Subtítulo (o texto libre) seleccionado: texto y estilo ---
            ColumnLayout {
                id: propiedadesSubtitulo
                visible: propiedades.haySubtitulo || propiedades.hayTexto
                Layout.fillWidth: true
                spacing: 6
                enabled: propiedades.hayTexto ? propiedades.videoEditable : !propiedades.sub.locked

                RowLayout {
                    Layout.fillWidth: true
                    Text {
                        Layout.fillWidth: true
                        text: propiedades.hayTexto ? qsTr("Texto · ") + (propiedades.sel.videoTrack || "")
                              : propiedades.sub.count > 1
                              ? propiedades.sub.count + qsTr(" subtítulos seleccionados")
                              : qsTr("Subtítulo · ") + (propiedades.sub.trackName || "")
                        color: Theme.texto
                        font.pixelSize: Theme.tamTexto
                        font.bold: true
                    }
                    Chip {
                        visible: propiedades.hayTexto ? propiedades.sel.videoLocked === true
                                                      : propiedades.sub.locked === true
                        texto: qsTr("BLOQUEADA")
                        colorTexto: Theme.aviso
                    }
                }
                Text {
                    visible: propiedades.sub.count === 1 && !propiedades.hayTexto
                    text: panel.editor.timecodeFor(propiedades.sub.start || 0) + " → "
                          + panel.editor.timecodeFor(propiedades.sub.end || 0)
                    color: Theme.textoSecundario
                    font.pixelSize: Theme.tamMono
                    font.family: Theme.fuenteMono
                }
                // Texto (Ctrl+Intro o al salir del campo se aplica).
                Rectangle {
                    visible: propiedades.sub.count === 1 || propiedades.hayTexto
                    Layout.fillWidth: true
                    implicitHeight: Math.max(56, campoTexto.implicitHeight + 12)
                    radius: Theme.radio
                    color: Theme.fondo
                    border.color: campoTexto.activeFocus ? Theme.acento : Theme.borde
                    TextEdit {
                        id: campoTexto
                        anchors.fill: parent
                        anchors.margins: 6
                        text: propiedades.textoActual
                        color: Theme.texto
                        font.pixelSize: Theme.tamTexto
                        wrapMode: TextEdit.Wrap
                        selectByMouse: true
                        function aplicar() {
                            if (text !== propiedades.textoActual) {
                                if (propiedades.hayTexto)
                                    panel.editor.setClipText(propiedades.sel.video, text)
                                else
                                    panel.editor.setCaptionText(propiedades.sub.id, text)
                            }
                            text = Qt.binding(() => propiedades.textoActual)
                        }
                        onEditingFinished: aplicar()
                        Keys.onPressed: (e) => {
                            if ((e.key === Qt.Key_Return || e.key === Qt.Key_Enter)
                                    && (e.modifiers & Qt.ControlModifier)) {
                                aplicar()
                                campoTexto.focus = false
                                e.accepted = true
                            } else if (e.key === Qt.Key_Escape) {
                                text = Qt.binding(() => propiedades.textoActual)
                                campoTexto.focus = false
                                e.accepted = true
                            }
                        }
                    }
                }
                Text {
                    visible: propiedades.sub.count === 1 || propiedades.hayTexto
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: propiedades.hayTexto
                          ? qsTr("Intro: nueva línea · Ctrl+Intro: aplicar. Se coloca en el visor o en "
                            + "Video (más abajo), como un clip.")
                          : qsTr("Intro: nueva línea · Ctrl+Intro: aplicar · doble clic en la pista: "
                            + "subtítulo nuevo.")
                    color: Theme.textoDesactivado
                    font.pixelSize: Theme.tamTextoPequeno
                }

                Separador {}
                Text {
                    text: qsTr("ESTILO")
                    color: Theme.textoDesactivado
                    font.pixelSize: Theme.tamTextoPequeno
                    font.letterSpacing: 0.6
                }
                // A qué se aplica: a lo seleccionado o a la pista entera.
                RowLayout {
                    visible: !propiedades.hayTexto
                    Layout.fillWidth: true
                    spacing: 6
                    BotonIcono {
                        Layout.fillWidth: true
                        texto: propiedades.sub.count > 1 ? qsTr("Seleccionados") : qsTr("Este subtítulo")
                        activo: !propiedades.estiloPista
                        implicitHeight: 26
                        onPulsado: propiedades.estiloPista = false
                    }
                    BotonIcono {
                        Layout.fillWidth: true
                        texto: qsTr("Toda la pista")
                        activo: propiedades.estiloPista
                        implicitHeight: 26
                        ayuda: qsTr("El estilo de la pista: lo usan todos sus subtítulos")
                        onPulsado: propiedades.estiloPista = true
                    }
                }
                Selector {
                    etiqueta: qsTr("Ajuste guardado")
                    model: [qsTr("Elegir…")].concat(panel.editor.captionPresets.map((p) => p.name))
                    indice: 0
                    onElegido: (i) => {
                        if (i <= 0)
                            return
                        const nombre = panel.editor.captionPresets[i - 1].name
                        if (propiedades.hayTexto)
                            panel.editor.applyTextPreset(propiedades.sel.video, nombre)
                        else
                            panel.editor.applyCaptionPreset(nombre, propiedades.estiloPista)
                    }
                }
                SelectorFuente {
                    fuente: propiedades.estilo.font || ""
                    onElegida: (f) => propiedades.aplicarEstilo({ font: f }, qsTr("Fuente"))
                }
                CampoNumero {
                    etiqueta: qsTr("Tamaño")
                    unidad: "px"
                    paso: 0.5
                    desde: 8
                    hasta: 400
                    valor: propiedades.estilo.size || 64
                    onCambiando: (v) => propiedades.vistaEstilo({ size: v })
                    onCambiado: (v) => propiedades.aplicarEstilo({ size: v }, qsTr("Tamaño"))
                }
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6
                    Repeater {
                        model: [{ clave: "bold", texto: qsTr("Negrita") }, { clave: "italic", texto: qsTr("Cursiva") },
                                { clave: "uppercase", texto: qsTr("MAYÚSCULAS") }]
                        delegate: BotonIcono {
                            required property var modelData
                            Layout.fillWidth: true
                            texto: modelData.texto
                            implicitHeight: 26
                            activo: propiedades.estilo[modelData.clave] === true
                            onPulsado: {
                                const valores = {}
                                valores[modelData.clave] = !propiedades.estilo[modelData.clave]
                                propiedades.aplicarEstilo(valores, modelData.texto)
                            }
                        }
                    }
                }
                // Alineación de las líneas.
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6
                    Repeater {
                        model: [{ valor: -1, texto: qsTr("Izquierda") }, { valor: 0, texto: qsTr("Centro") },
                                { valor: 1, texto: qsTr("Derecha") }]
                        delegate: BotonIcono {
                            required property var modelData
                            Layout.fillWidth: true
                            texto: modelData.texto
                            implicitHeight: 26
                            activo: (propiedades.estilo.align || 0) === modelData.valor
                            onPulsado: propiedades.aplicarEstilo({ align: modelData.valor }, qsTr("Alineación"))
                        }
                    }
                }
                CampoColor {
                    etiqueta: qsTr("Color")
                    color: propiedades.estilo.color || "#FFFFFF"
                    onElegido: (c) => propiedades.aplicarEstilo({ color: c }, qsTr("Color"))
                }
                CampoColor {
                    etiqueta: qsTr("Contorno")
                    color: propiedades.estilo.outlineColor || "#000000"
                    onElegido: (c) => propiedades.aplicarEstilo({ outlineColor: c }, qsTr("Contorno"))
                }
                CampoNumero {
                    etiqueta: qsTr("Grosor del contorno")
                    anchoEtiqueta: 140
                    unidad: "px"
                    paso: 0.1
                    decimales: 1
                    desde: 0
                    hasta: 40
                    valor: propiedades.estilo.outline !== undefined ? propiedades.estilo.outline : 6
                    onCambiando: (v) => propiedades.vistaEstilo({ outline: v })
                    onCambiado: (v) => propiedades.aplicarEstilo({ outline: v }, qsTr("Contorno"))
                }
                CampoColor {
                    etiqueta: qsTr("Sombra")
                    color: propiedades.estilo.shadowColor || "#000000"
                    onElegido: (c) => propiedades.aplicarEstilo({ shadowColor: c }, qsTr("Sombra"))
                }
                CampoNumero {
                    etiqueta: qsTr("Opacidad de la sombra")
                    anchoEtiqueta: 140
                    unidad: "%"
                    paso: 0.5
                    desde: 0
                    hasta: 100
                    valor: (propiedades.estilo.shadow || 0) * 100
                    onCambiando: (v) => propiedades.vistaEstilo({ shadow: v / 100 })
                    onCambiado: (v) => propiedades.aplicarEstilo({ shadow: v / 100 }, qsTr("Sombra"))
                }
                CampoColor {
                    etiqueta: qsTr("Caja de fondo")
                    color: propiedades.estilo.boxColor || "#000000"
                    onElegido: (c) => propiedades.aplicarEstilo({ boxColor: c }, qsTr("Caja de fondo"))
                }
                CampoNumero {
                    etiqueta: qsTr("Opacidad de la caja")
                    anchoEtiqueta: 140
                    unidad: "%"
                    paso: 0.5
                    desde: 0
                    hasta: 100
                    valor: (propiedades.estilo.box || 0) * 100
                    onCambiando: (v) => propiedades.vistaEstilo({ box: v / 100 })
                    onCambiado: (v) => propiedades.aplicarEstilo({ box: v / 100 }, qsTr("Caja de fondo"))
                }
                Text {
                    Layout.topMargin: 4
                    text: propiedades.hayTexto ? qsTr("LÍNEAS") : qsTr("POSICIÓN")
                    color: Theme.textoDesactivado
                    font.pixelSize: Theme.tamTextoPequeno
                    font.letterSpacing: 0.6
                }
                // Un texto se coloca como un clip (visor y Video): aquí solo su ancho.
                Repeater {
                    model: propiedades.hayTexto ? [{ clave: "maxWidth", nombre: qsTr("Ancho máximo") }]
                         : [{ clave: "x", nombre: qsTr("Horizontal") }, { clave: "y", nombre: qsTr("Vertical") },
                            { clave: "maxWidth", nombre: qsTr("Ancho máximo") }]
                    delegate: CampoNumero {
                        required property var modelData
                        etiqueta: modelData.nombre
                        unidad: "%"
                        decimales: 1
                        paso: 0.2
                        desde: modelData.clave === "maxWidth" ? 10 : 0
                        hasta: 100
                        valor: (propiedades.estilo[modelData.clave] || 0) * 100
                        onCambiando: (v) => {
                            const valores = {}
                            valores[modelData.clave] = v / 100
                            propiedades.vistaEstilo(valores)
                        }
                        onCambiado: (v) => {
                            const valores = {}
                            valores[modelData.clave] = v / 100
                            propiedades.aplicarEstilo(valores, qsTr("Posición"))
                        }
                    }
                }
                RowLayout {
                    Layout.fillWidth: true
                    Layout.topMargin: 4
                    spacing: 6
                    BotonIcono {
                        Layout.fillWidth: true
                        icono: "guardar"
                        texto: qsTr("Guardar como ajuste…")
                        ayuda: qsTr("Guarda este estilo con un nombre para aplicarlo después")
                        onPulsado: dialogoAjuste.pedir(qsTr("Nombre del ajuste"), "", qsTr("Guardar"),
                            (nombre) => propiedades.hayTexto
                                        ? panel.editor.saveTextPreset(propiedades.sel.video, nombre)
                                        : panel.editor.saveCaptionPreset(nombre))
                    }
                    BotonIcono {
                        icono: "restablecer"
                        visible: propiedades.sub.ownStyle === true && !propiedades.estiloPista
                        ayuda: qsTr("Quitar su estilo propio: vuelve al de la pista")
                        onPulsado: panel.editor.resetCaptionStyle()
                    }
                }
                // Ajustes guardados por ti: se pueden borrar.
                Flow {
                    Layout.fillWidth: true
                    spacing: 6
                    Repeater {
                        model: panel.editor.captionPresets.filter((p) => !p.builtin)
                        delegate: Chip {
                            id: chipAjuste
                            required property var modelData
                            texto: modelData.name
                            icono: "cerrar"
                            colorIcono: zonaChipAjuste.containsMouse ? Theme.error : Theme.textoSecundario
                            MouseArea {
                                id: zonaChipAjuste
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: panel.editor.removeCaptionPreset(chipAjuste.modelData.name)
                            }
                            Ayuda {
                                visible: zonaChipAjuste.containsMouse
                                text: qsTr("Borrar este ajuste guardado")
                            }
                        }
                    }
                }
                BotonIcono {
                    Layout.fillWidth: true
                    icono: "quitar"
                    texto: propiedades.hayTexto ? qsTr("Quitar el texto")
                           : propiedades.sub.count > 1 ? qsTr("Quitar los subtítulos") : qsTr("Quitar el subtítulo")
                    ayuda: qsTr("Quitar") + Atajos.hints.quitar
                    onPulsado: panel.editor.removeSelection()
                }
            }

            Text {
                visible: !propiedades.hayTransicion && !propiedades.haySubtitulo
                text: qsTr("CLIP SELECCIONADO")
                color: Theme.textoDesactivado
                font.pixelSize: Theme.tamTextoPequeno
                font.letterSpacing: 0.6
            }
            Text {
                visible: !propiedades.hayTransicion && !propiedades.haySubtitulo
                Layout.fillWidth: true
                text: panel.editor.selectionDescription.length > 0
                      ? panel.editor.selectionDescription : qsTr("Ningún clip seleccionado")
                color: panel.editor.selectionDescription.length > 0 ? Theme.texto
                                                                    : Theme.textoDesactivado
                font.pixelSize: Theme.tamTexto
                wrapMode: Text.WrapAnywhere
            }
            Text {
                Layout.fillWidth: true
                visible: !propiedades.uno && !propiedades.hayTransicion && !propiedades.haySubtitulo
                wrapMode: Text.WordWrap
                text: propiedades.sel.count > 1
                      ? (propiedades.sel.videoCount > 0
                         ? qsTr("Efectos y ajustes guardados (pestaña Efectos) se aplican a los ")
                           + propiedades.sel.videoCount + qsTr(" clips de video seleccionados a la vez: "
                           + "arrástralos sobre uno de ellos o pulsa Aplicar. Para ver y cambiar "
                           + "sus valores, selecciona un solo clip.")
                         : qsTr("Selecciona un solo clip para ver y cambiar sus propiedades."))
                      : qsTr("Selecciona un clip en la línea de tiempo (o haz clic sobre él en el visor). "
                        + "Para marcar varios, arrastra en una zona vacía de la línea de tiempo.")
                color: Theme.textoDesactivado
                font.pixelSize: Theme.tamTextoPequeno
            }
            BotonIcono {
                visible: propiedades.sel.count > 1 && propiedades.sel.linked === true
                Layout.fillWidth: true
                icono: "desvincular"
                texto: qsTr("Desvincular audio y video de todos")
                ayuda: qsTr("Cada clip seleccionado queda separado de su audio (o de su video)")
                onPulsado: panel.editor.unlinkSelection()
            }

            // --- Video: posición, escala, opacidad y recorte ---
            Separador { visible: propiedades.hayVideo }
            RowLayout {
                visible: propiedades.hayVideo
                Layout.fillWidth: true
                Icono { nombre: "video"; tam: 15; color: Theme.clipVideoClaro }
                Text {
                    Layout.fillWidth: true
                    text: qsTr("Video · ") + (propiedades.sel.videoTrack || "")
                    color: Theme.texto
                    font.pixelSize: Theme.tamTexto
                    font.bold: true
                }
                Chip {
                    visible: propiedades.hayVideo && propiedades.sel.videoLocked
                    texto: qsTr("BLOQUEADA")
                    colorTexto: Theme.aviso
                }
            }
            // Imagen fija: dura lo que se quiera (también se alarga desde sus bordes).
            ColumnLayout {
                id: duracionImagen
                readonly property real fps: Math.max(1, panel.editor.fps)
                readonly property real segundos: ((propiedades.sel.end || 0) - (propiedades.sel.start || 0)) / fps
                visible: propiedades.hayVideo && propiedades.sel.still === true
                enabled: propiedades.videoEditable
                Layout.fillWidth: true
                spacing: 6
                CampoNumero {
                    etiqueta: qsTr("Duración")
                    unidad: "s"
                    decimales: 2
                    paso: 0.05
                    desde: 1 / duracionImagen.fps
                    hasta: 36000
                    valor: duracionImagen.segundos
                    onCambiado: (v) => panel.editor.trimEnd(propiedades.sel.video,
                        propiedades.sel.start + Math.max(1, Math.round(v * duracionImagen.fps)))
                }
                BotonIcono {
                    visible: !propiedades.hayTexto
                    Layout.fillWidth: true
                    icono: "reloj"
                    texto: qsTr("Usar para las imágenes nuevas")
                    ayuda: qsTr("Las imágenes que importes durarán %1 s (ahora: %2 s)")
                           .arg(Idioma.number(duracionImagen.segundos, 2))
                           .arg(Idioma.number(panel.editor.stillSeconds, 2))
                    enabled: Math.abs(duracionImagen.segundos - panel.editor.stillSeconds) > 0.005
                    onPulsado: panel.editor.stillSeconds = duracionImagen.segundos
                }
            }
            // Velocidad del clip (y su audio enlazado): de 0,1× a 10×. Con el imán encendido,
            // lo que va detrás se mueve con su final. Ctrl + arrastrar un borde también la cambia.
            ColumnLayout {
                id: velocidad
                readonly property real valor: propiedades.sel.speed || 1
                readonly property var clip: propiedades.hayVideo ? propiedades.sel.video : propiedades.sel.audio
                visible: propiedades.uno && propiedades.sel.speedEditable === true
                enabled: propiedades.hayVideo ? propiedades.videoEditable : !propiedades.sel.audioLocked
                opacity: enabled ? 1 : Theme.opacidadDesactivado
                Layout.fillWidth: true
                spacing: 6
                function poner(v) {
                    panel.editor.setClipSpeed(velocidad.clip, v, panel.iman)
                }
                Text {
                    Layout.topMargin: 4
                    text: qsTr("VELOCIDAD")
                    color: Theme.textoDesactivado
                    font.pixelSize: Theme.tamTextoPequeno
                    font.letterSpacing: 1
                }
                CampoNumero {
                    etiqueta: qsTr("Velocidad")
                    unidad: "×"
                    decimales: 2
                    paso: 0.01
                    desde: 0.1
                    hasta: 10
                    valor: velocidad.valor
                    onCambiado: (v) => velocidad.poner(v)
                }
                // Botones rápidos.
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 4
                    Repeater {
                        model: [0.25, 0.5, 1, 1.5, 2, 4]
                        delegate: BotonIcono {
                            required property real modelData
                            Layout.fillWidth: true
                            implicitHeight: 26
                            texto: Idioma.shortNumber(modelData, 2) + "×"
                            activo: Math.abs(velocidad.valor - modelData) < 0.0005
                            ayuda: modelData === 1 ? qsTr("Velocidad normal") : qsTr("A ") + texto
                            onPulsado: velocidad.poner(modelData)
                        }
                    }
                }
                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: (panel.iman ? qsTr("Con el imán, lo que va detrás se mueve con el clip. ")
                                      : qsTr("Sin el imán no se mueve nada: al ralentizar, el clip llega "
                                        + "como mucho al siguiente. "))
                          + qsTr("Ctrl + arrastrar un borde en la línea de tiempo también la cambia. "
                          + "El sonido cambia de tono con la velocidad.")
                    color: Theme.textoSecundario
                    font.pixelSize: Theme.tamTextoPequeno
                }
            }
            ColumnLayout {
                visible: propiedades.hayVideo
                enabled: propiedades.videoEditable
                Layout.fillWidth: true
                spacing: 6

                CampoAnimable {
                    clave: "x"
                    etiqueta: qsTr("Posición X")
                    unidad: "px"
                    valor: propiedades.t.x || 0
                    activo: propiedades.videoEditable
                    onCambiando: (v) => propiedades.vista({ x: v })
                    onCambiado: (v) => propiedades.aplicar({ x: v }, qsTr("Posición"))
                }
                CampoAnimable {
                    clave: "y"
                    etiqueta: qsTr("Posición Y")
                    unidad: "px"
                    valor: propiedades.t.y || 0
                    activo: propiedades.videoEditable
                    onCambiando: (v) => propiedades.vista({ y: v })
                    onCambiado: (v) => propiedades.aplicar({ y: v }, qsTr("Posición"))
                }
                CampoAnimable {
                    clave: "scale"
                    etiqueta: qsTr("Escala")
                    unidad: "%"
                    decimales: 1
                    paso: 0.5
                    desde: 1
                    hasta: 2000
                    valor: (propiedades.t.scale || 1) * 100
                    activo: propiedades.videoEditable
                    onCambiando: (v) => propiedades.vista({ scale: v / 100 })
                    onCambiado: (v) => propiedades.aplicar({ scale: v / 100 }, qsTr("Escala"))
                }
                CampoAnimable {
                    clave: "rotation"
                    etiqueta: qsTr("Rotación")
                    unidad: "°"
                    decimales: 1
                    paso: 0.5
                    desde: -3600
                    hasta: 3600
                    valor: propiedades.t.rotation || 0
                    activo: propiedades.videoEditable
                    onCambiando: (v) => propiedades.vista({ rotation: v })
                    onCambiado: (v) => propiedades.aplicar({ rotation: v }, qsTr("Rotación"))
                }
                CampoAnimable {
                    clave: "opacity"
                    etiqueta: qsTr("Opacidad")
                    unidad: "%"
                    paso: 0.5
                    desde: 0
                    hasta: 100
                    valor: (propiedades.t.opacity !== undefined ? propiedades.t.opacity : 1) * 100
                    activo: propiedades.videoEditable
                    onCambiando: (v) => propiedades.vista({ opacity: v / 100 })
                    onCambiado: (v) => propiedades.aplicar({ opacity: v / 100 }, qsTr("Opacidad"))
                }
                Text {
                    Layout.topMargin: 4
                    text: qsTr("RECORTE")
                    color: Theme.textoDesactivado
                    font.pixelSize: Theme.tamTextoPequeno
                    font.letterSpacing: 0.6
                }
                Repeater {
                    model: [
                        { clave: "cropLeft", nombre: qsTr("Izquierda") },
                        { clave: "cropRight", nombre: qsTr("Derecha") },
                        { clave: "cropTop", nombre: qsTr("Arriba") },
                        { clave: "cropBottom", nombre: qsTr("Abajo") }
                    ]
                    delegate: CampoAnimable {
                        required property var modelData
                        clave: modelData.clave
                        etiqueta: modelData.nombre
                        unidad: "%"
                        decimales: 1
                        paso: 0.2
                        desde: 0
                        hasta: 95
                        valor: (propiedades.t[modelData.clave] || 0) * 100
                        activo: propiedades.videoEditable
                        onCambiando: (v) => {
                            const valores = {}
                            valores[modelData.clave] = v / 100
                            propiedades.vista(valores)
                        }
                        onCambiado: (v) => {
                            const valores = {}
                            valores[modelData.clave] = v / 100
                            propiedades.aplicar(valores, qsTr("Recorte"))
                        }
                    }
                }
                // Curva de los keyframes del cabezal (hasta el siguiente).
                Selector {
                    visible: propiedades.anim.keyEasing !== undefined && propiedades.anim.keyEasing >= 0
                    etiqueta: qsTr("Curva del keyframe")
                    model: panel.editor.keyframeEasingNames
                    indice: Math.max(0, propiedades.anim.keyEasing || 0)
                    onElegido: (i) => panel.editor.setKeyframeEasing(propiedades.sel.video, i)
                }
                RowLayout {
                    Layout.fillWidth: true
                    Layout.topMargin: 4
                    spacing: 6
                    BotonIcono {
                        visible: !propiedades.hayTexto // un texto no tiene un video que ajustar
                        Layout.fillWidth: true
                        icono: "ajustar"
                        texto: qsTr("Ajustar")
                        ayuda: qsTr("Ajustar al lienzo: se ve entero (con bandas si no encaja)")
                        onPulsado: panel.editor.fitClip(propiedades.sel.video, false)
                    }
                    BotonIcono {
                        visible: !propiedades.hayTexto // un texto no tiene un video que ajustar
                        Layout.fillWidth: true
                        icono: "rellenar"
                        texto: qsTr("Rellenar")
                        ayuda: qsTr("Rellenar el lienzo: sin bandas (p. ej. un video 16:9 en vertical)")
                        onPulsado: panel.editor.fitClip(propiedades.sel.video, true)
                    }
                    BotonIcono {
                        icono: "girarIzquierda"
                        ayuda: qsTr("Girar 90° a la izquierda (si estaba ajustado al lienzo, se vuelve a ajustar)")
                        onPulsado: panel.editor.rotateClip(propiedades.sel.video, false)
                    }
                    BotonIcono {
                        icono: "girarDerecha"
                        ayuda: qsTr("Girar 90° a la derecha (p. ej. un video horizontal en un lienzo vertical)")
                        onPulsado: panel.editor.rotateClip(propiedades.sel.video, true)
                    }
                    BotonIcono {
                        icono: "restablecer"
                        ayuda: qsTr("Restablecer posición, escala, opacidad y recorte")
                        onPulsado: panel.editor.resetTransform(propiedades.sel.video)
                    }
                }
                BotonIcono {
                    Layout.fillWidth: true
                    icono: "estrella"
                    texto: qsTr("Guardar como ajuste…")
                    ayuda: qsTr("Guarda el aspecto del clip (y su animación) para aplicarlo a otros "
                           + "desde la pestaña Efectos")
                    onPulsado: dialogoAjusteClip.guardar(propiedades.sel.video,
                                                         propiedades.anim.any === true)
                }
                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: qsTr("Arrastra el número para cambiarlo (Mayús: más rápido, Ctrl: más fino) "
                          + "o haz clic para escribirlo. En el visor: arrastra el clip para "
                          + "moverlo, sus esquinas para escalarlo y el círculo de arriba para "
                          + "girarlo (Mayús: de 15° en 15°). ⏱ anima la propiedad: "
                          + "cada cambio en otro momento crea un keyframe ahí (◆).")
                    color: Theme.textoDesactivado
                    font.pixelSize: Theme.tamTextoPequeno
                }

                // --- Punto de anclaje: el clip sigue algo que se mueve en otro clip ---
                RowLayout {
                    Layout.topMargin: 6
                    Layout.fillWidth: true
                    Text {
                        Layout.fillWidth: true
                        text: qsTr("PUNTO DE ANCLAJE")
                        color: Theme.textoDesactivado
                        font.pixelSize: Theme.tamTextoPequeno
                        font.letterSpacing: 0.6
                        elide: Text.ElideRight
                    }
                    BotonIcono {
                        id: ayudaAncla
                        property bool abierta: false
                        icono: "info"
                        implicitWidth: 24
                        implicitHeight: 22
                        activo: abierta
                        ayuda: abierta ? qsTr("Ocultar la explicación") : qsTr("¿Qué es y cómo se usa?")
                        onPulsado: abierta = !abierta
                    }
                }
                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: qsTr("Pega este clip a algo que se mueve en otro video (una mano, una cara, "
                          + "un objeto…) para que lo acompañe solo: un texto, un emoji o un "
                          + "desenfoque que siga a alguien.")
                          + (ayudaAncla.abierta
                             ? qsTr("\n\n1. Pon este clip en una pista por encima del video.\n"
                               + "2. Lleva el cabezal a un momento en que se vea lo que quieres "
                               + "seguir.\n"
                               + "3. Elige en «Seguir en» el video y pulsa «Marcar lo que se "
                               + "sigue».\n"
                               + "4. Dibuja en el visor un recuadro sobre ello.\n\n"
                               + "SharkCut lo sigue desde el cabezal hacia delante y pone "
                               + "keyframes de posición (◆), que puedes retocar como cualquier "
                               + "otro. Funciona mejor con algo que tenga textura y contraste.")
                             : "")
                    color: Theme.textoDesactivado
                    font.pixelSize: Theme.tamTextoPequeno
                }
                Selector {
                    id: selectorAncla
                    visible: objetivos.length > 0 && !panel.editor.anchoring
                    etiqueta: qsTr("Seguir en")
                    // Los clips que se ven en el cabezal: se recalcula al moverlo, pero no
                    // en cada fotograma de la reproducción.
                    property var objetivos: []
                    function actualizar() {
                        if (!panel.editor.playing)
                            objetivos = propiedades.hayVideo
                                ? panel.editor.anchorTargets(propiedades.sel.video) : []
                    }
                    Component.onCompleted: actualizar()
                    Connections {
                        target: panel.editor
                        function onCurrentFrameChanged() { Qt.callLater(selectorAncla.actualizar) }
                        function onPlayingChanged() { Qt.callLater(selectorAncla.actualizar) }
                        function onSelectionChanged() { Qt.callLater(selectorAncla.actualizar) }
                        function onProjectChanged() { Qt.callLater(selectorAncla.actualizar) }
                    }
                    model: objetivos.map((o) => o.track + " · " + o.name)
                    onObjetivosChanged: indice = Math.min(indice, Math.max(0, objetivos.length - 1))
                    onElegido: (i) => indice = i
                }
                Text {
                    visible: selectorAncla.objetivos.length === 0 && !panel.editor.anchoring
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: qsTr("Pon el cabezal donde se vea, junto a este clip, el video que tiene "
                          + "lo que quieres seguir (una mano, una cara, un objeto…).")
                    color: Theme.textoDesactivado
                    font.pixelSize: Theme.tamTextoPequeno
                }
                BotonIcono {
                    visible: selectorAncla.objetivos.length > 0 && !panel.editor.anchoring
                    Layout.fillWidth: true
                    icono: "ancla"
                    texto: panel.editor.anchorPicking ? qsTr("Dibuja un recuadro en el visor…")
                                                      : qsTr("Marcar lo que se sigue")
                    activo: panel.editor.anchorPicking
                    enabled: propiedades.videoEditable
                    ayuda: qsTr("Dibuja en el visor un recuadro sobre lo que se mueve; el clip lo "
                           + "seguirá desde el cabezal hacia delante (Esc: cancelar)")
                    onPulsado: {
                        if (panel.editor.anchorPicking)
                            panel.editor.cancelAnchorPick()
                        else
                            panel.editor.beginAnchorPick(propiedades.sel.video,
                                selectorAncla.objetivos[selectorAncla.indice].id)
                    }
                }
                RowLayout {
                    visible: panel.editor.anchoring
                    Layout.fillWidth: true
                    Rectangle {
                        Layout.fillWidth: true
                        implicitHeight: 6
                        radius: 3
                        color: Theme.fondo
                        Rectangle {
                            width: parent.width * Math.max(0, Math.min(1, panel.editor.anchorProgress))
                            height: parent.height
                            radius: 3
                            color: Theme.acento
                        }
                    }
                    BotonIcono {
                        texto: qsTr("Cancelar")
                        implicitHeight: 24
                        onPulsado: panel.editor.cancelAnchor()
                    }
                }
                Text {
                    visible: text.length > 0
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: panel.editor.anchorMessage
                    color: Theme.textoSecundario
                    font.pixelSize: Theme.tamTextoPequeno
                }
            }

            // --- Pantalla verde (croma): solo si se le añadió el efecto (desde Efectos) ---
            Separador { visible: propiedades.hayCroma }
            RowLayout {
                id: cabeceraCroma
                visible: propiedades.hayCroma
                Layout.fillWidth: true
                spacing: 8
                Text {
                    Layout.fillWidth: true
                    text: qsTr("Pantalla verde")
                    color: Theme.texto
                    font.pixelSize: Theme.tamTexto
                    font.bold: true
                }
                BotonIcono {
                    texto: propiedades.croma.enabled ? qsTr("Activada") : qsTr("Desactivada")
                    activo: propiedades.croma.enabled === true
                    enabled: propiedades.videoEditable
                    implicitHeight: 26
                    ayuda: qsTr("Vuelve transparente el color de fondo del clip")
                    onPulsado: propiedades.aplicar({ keyEnabled: !propiedades.croma.enabled },
                                                   qsTr("Pantalla verde"))
                }
                BotonIcono {
                    icono: "quitar"
                    enabled: propiedades.videoEditable
                    implicitHeight: 26
                    ayuda: qsTr("Quitar el efecto de pantalla verde del clip")
                    onPulsado: propiedades.aplicar({ keyRemove: true }, qsTr("Quitar pantalla verde"))
                }
            }
            ColumnLayout {
                visible: propiedades.hayCroma
                enabled: propiedades.videoEditable
                Layout.fillWidth: true
                spacing: 6

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6
                    // Muestra del color que se quita (es un color del video, no del tema); un
                    // clic abre el selector con toda la gama.
                    Rectangle {
                        id: muestraCroma
                        implicitWidth: 26
                        implicitHeight: 26
                        radius: Theme.radio
                        color: propiedades.croma.color || "transparent"
                        border.color: zonaMuestraCroma.containsMouse ? Theme.acento : Theme.borde
                        MouseArea {
                            id: zonaMuestraCroma
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: selectorCroma.open()
                        }
                        Ayuda {
                            visible: zonaMuestraCroma.containsMouse
                            text: qsTr("Elegir el color que se quita")
                        }
                        SelectorColor {
                            id: selectorCroma
                            y: muestraCroma.height + 4
                            color: propiedades.croma.color || "#00FF00"
                            onElegido: (c) => propiedades.aplicar({ keyEnabled: true, keyColor: c },
                                                                  qsTr("Pantalla verde"))
                        }
                    }
                    TextField {
                        id: campoColor
                        Layout.preferredWidth: 84
                        implicitHeight: 26
                        text: propiedades.croma.color || ""
                        color: Theme.texto
                        font.pixelSize: Theme.tamMono
                        font.family: Theme.fuenteMono
                        selectByMouse: true
                        maximumLength: 7
                        validator: RegularExpressionValidator { regularExpression: /#?[0-9a-fA-F]{0,6}/ }
                        background: Rectangle {
                            radius: Theme.radio
                            color: Theme.fondo
                            border.color: campoColor.activeFocus ? Theme.acento : Theme.borde
                        }
                        onEditingFinished: {
                            const hex = text.startsWith("#") ? text : "#" + text
                            if (/^#[0-9a-fA-F]{6}$/.test(hex))
                                propiedades.aplicar({ keyEnabled: true, keyColor: hex }, qsTr("Pantalla verde"))
                            // Al escribir se pierde el enlace: que siga al clip seleccionado.
                            text = Qt.binding(() => propiedades.croma.color || "")
                        }
                    }
                    BotonIcono {
                        texto: qsTr("Verde")
                        implicitHeight: 26
                        ayuda: qsTr("Verde puro (#00FF00), el de la mayoría de los efectos con fondo verde")
                        onPulsado: propiedades.aplicar({ keyEnabled: true, keyColor: "#00FF00" },
                                                       qsTr("Pantalla verde"))
                    }
                    BotonIcono {
                        texto: qsTr("Azul")
                        implicitHeight: 26
                        ayuda: qsTr("Pantalla azul (#0047BB)")
                        onPulsado: propiedades.aplicar({ keyEnabled: true, keyColor: "#0047BB" },
                                                       qsTr("Pantalla verde"))
                    }
                    Item { Layout.fillWidth: true }
                }
                BotonIcono {
                    Layout.fillWidth: true
                    icono: "gotero"
                    texto: panel.editor.detectingKey ? qsTr("Buscando el color…") : qsTr("Detectar el color del fondo")
                    enabled: !panel.editor.detectingKey
                    ayuda: qsTr("Busca el color de fondo en los bordes del fotograma que se ve y activa "
                           + "la pantalla verde con él")
                    onPulsado: {
                        avisoCroma.visible = false
                        panel.editor.detectKeyColor(propiedades.sel.video)
                    }
                }
                Text {
                    id: avisoCroma
                    Layout.fillWidth: true
                    visible: false
                    wrapMode: Text.WordWrap
                    text: qsTr("No se encontró un color de fondo en los bordes de este fotograma. "
                          + "Mueve el cabezal a un momento en que se vea el fondo o escribe el color.")
                    color: Theme.aviso
                    font.pixelSize: Theme.tamTextoPequeno
                    Connections {
                        target: panel.editor
                        function onKeyColorDetected(found) { avisoCroma.visible = !found }
                    }
                }
                CampoNumero {
                    etiqueta: qsTr("Similitud")
                    unidad: "%"
                    paso: 0.2
                    desde: 0
                    hasta: 100
                    valor: (propiedades.croma.similarity || 0) * 100
                    activo: propiedades.videoEditable
                    onCambiando: (v) => propiedades.vista({ keySimilarity: v / 100 })
                    onCambiado: (v) => propiedades.aplicar({ keySimilarity: v / 100 }, qsTr("Pantalla verde"))
                }
                CampoNumero {
                    etiqueta: qsTr("Suavidad")
                    unidad: "%"
                    paso: 0.2
                    desde: 0
                    hasta: 100
                    valor: (propiedades.croma.smoothness || 0) * 100
                    activo: propiedades.videoEditable
                    onCambiando: (v) => propiedades.vista({ keySmoothness: v / 100 })
                    onCambiado: (v) => propiedades.aplicar({ keySmoothness: v / 100 }, qsTr("Pantalla verde"))
                }
                CampoNumero {
                    etiqueta: qsTr("Quitar reflejo")
                    unidad: "%"
                    paso: 0.2
                    desde: 0
                    hasta: 100
                    valor: (propiedades.croma.spill || 0) * 100
                    activo: propiedades.videoEditable
                    onCambiando: (v) => propiedades.vista({ keySpill: v / 100 })
                    onCambiado: (v) => propiedades.aplicar({ keySpill: v / 100 }, qsTr("Pantalla verde"))
                }
                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: qsTr("Similitud: cuánto se parece un color al del fondo para quitarlo (súbela "
                          + "si quedan restos del fondo). Suavidad: borde gradual. Quitar reflejo: "
                          + "elimina el tono del fondo que se cuela en los bordes.")
                    color: Theme.textoDesactivado
                    font.pixelSize: Theme.tamTextoPequeno
                }
            }

            // --- Efectos de imagen (solo los que tiene el clip) ---
            CabeceraEfecto {
                id: seccionByn
                visible: propiedades.hayVideo && propiedades.fx.grayscaleOn === true
                titulo: qsTr("Blanco y negro")
                onQuitar: propiedades.aplicar({ grayscaleOn: false }, qsTr("Quitar blanco y negro"))
            }
            CampoAnimable {
                clave: "grayscale"
                visible: seccionByn.visible
                enabled: propiedades.videoEditable
                etiqueta: qsTr("Intensidad")
                unidad: "%"
                paso: 0.5
                desde: 0
                hasta: 100
                valor: (propiedades.fx.grayscale !== undefined ? propiedades.fx.grayscale : 1) * 100
                onCambiando: (v) => propiedades.vista({ grayscale: v / 100 })
                onCambiado: (v) => propiedades.aplicar({ grayscale: v / 100 }, qsTr("Blanco y negro"))
            }

            CabeceraEfecto {
                id: seccionTinte
                visible: propiedades.hayVideo && propiedades.fx.tintOn === true
                titulo: qsTr("Tinte")
                onQuitar: propiedades.aplicar({ tintOn: false }, qsTr("Quitar tinte"))
            }
            CampoColor {
                visible: seccionTinte.visible
                enabled: propiedades.videoEditable
                etiqueta: qsTr("Color")
                color: propiedades.fx.tintColor || "#FF8A3D"
                onElegido: (c) => propiedades.aplicar({ tintColor: c }, qsTr("Color del tinte"))
            }
            CampoAnimable {
                clave: "tint"
                visible: seccionTinte.visible
                enabled: propiedades.videoEditable
                etiqueta: qsTr("Intensidad")
                unidad: "%"
                paso: 0.5
                desde: 0
                hasta: 100
                valor: (propiedades.fx.tint !== undefined ? propiedades.fx.tint : 1) * 100
                onCambiando: (v) => propiedades.vista({ tint: v / 100 })
                onCambiado: (v) => propiedades.aplicar({ tint: v / 100 }, qsTr("Tinte"))
            }

            CabeceraEfecto {
                id: seccionDesenfoque
                visible: propiedades.hayVideo && propiedades.fx.blurOn === true
                titulo: qsTr("Desenfoque")
                onQuitar: propiedades.aplicar({ blurOn: false }, qsTr("Quitar desenfoque"))
            }
            CampoAnimable {
                clave: "blur"
                visible: seccionDesenfoque.visible
                enabled: propiedades.videoEditable
                etiqueta: qsTr("Cantidad")
                unidad: "px"
                decimales: 1
                paso: 0.2
                desde: 0
                hasta: 200
                valor: propiedades.fx.blur || 0
                onCambiando: (v) => propiedades.vista({ blur: v })
                onCambiado: (v) => propiedades.aplicar({ blur: v }, qsTr("Desenfoque"))
            }

            CabeceraEfecto {
                id: seccionEsquinas
                visible: propiedades.hayVideo && propiedades.fx.cornersOn === true
                titulo: qsTr("Esquinas redondeadas")
                onQuitar: propiedades.aplicar({ cornersOn: false }, qsTr("Quitar esquinas redondeadas"))
            }
            CampoAnimable {
                clave: "corners"
                visible: seccionEsquinas.visible
                enabled: propiedades.videoEditable
                etiqueta: qsTr("Radio")
                unidad: "px"
                paso: 0.5
                desde: 0
                hasta: 2000
                valor: propiedades.fx.corners || 0
                onCambiando: (v) => propiedades.vista({ corners: v })
                onCambiado: (v) => propiedades.aplicar({ corners: v }, qsTr("Esquinas redondeadas"))
            }

            CabeceraEfecto {
                id: seccionSombra
                visible: propiedades.hayVideo && propiedades.fx.shadowOn === true
                titulo: qsTr("Sombra o resplandor")
                onQuitar: propiedades.aplicar({ shadowOn: false }, qsTr("Quitar sombra"))
            }
            ColumnLayout {
                visible: seccionSombra.visible
                enabled: propiedades.videoEditable
                Layout.fillWidth: true
                spacing: 6
                CampoColor {
                    etiqueta: qsTr("Color")
                    color: propiedades.fx.shadowColor || "#000000"
                    onElegido: (c) => propiedades.aplicar({ shadowColor: c }, qsTr("Color de la sombra"))
                }
                Repeater {
                    model: [
                        { clave: "shadowOpacity", nombre: qsTr("Opacidad"), unidad: "%", factor: 100, desde: 0, hasta: 100 },
                        { clave: "shadowSoftness", nombre: qsTr("Difuminado"), unidad: "px", factor: 1, desde: 0, hasta: 200 },
                        { clave: "shadowSpread", nombre: qsTr("Tamaño"), unidad: "px", factor: 1, desde: 0, hasta: 200 },
                        { clave: "shadowX", nombre: qsTr("Distancia X"), unidad: "px", factor: 1, desde: -2000, hasta: 2000 },
                        { clave: "shadowY", nombre: qsTr("Distancia Y"), unidad: "px", factor: 1, desde: -2000, hasta: 2000 }
                    ]
                    delegate: CampoAnimable {
                        required property var modelData
                        clave: modelData.clave
                        etiqueta: modelData.nombre
                        unidad: modelData.unidad
                        paso: 0.5
                        desde: modelData.desde
                        hasta: modelData.hasta
                        valor: (propiedades.fx[modelData.clave] || 0) * modelData.factor
                        onCambiando: (v) => {
                            const valores = {}
                            valores[modelData.clave] = v / modelData.factor
                            propiedades.vista(valores)
                        }
                        onCambiado: (v) => {
                            const valores = {}
                            valores[modelData.clave] = v / modelData.factor
                            propiedades.aplicar(valores, qsTr("Sombra"))
                        }
                    }
                }
                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: qsTr("Sigue la forma del clip, también su transparencia y la pantalla verde. "
                          + "Para un resplandor: color vivo, distancia 0 y algo de tamaño.")
                    color: Theme.textoDesactivado
                    font.pixelSize: Theme.tamTextoPequeno
                }
            }

            // --- Audio: volumen ---
            Separador { visible: propiedades.hayAudio }
            RowLayout {
                visible: propiedades.hayAudio
                Layout.fillWidth: true
                Icono { nombre: "audio"; tam: 15; color: Theme.clipAudioClaro }
                Text {
                    Layout.fillWidth: true
                    text: qsTr("Audio · ") + (propiedades.sel.audioTrack || "")
                    color: Theme.texto
                    font.pixelSize: Theme.tamTexto
                    font.bold: true
                }
                Chip {
                    visible: propiedades.hayAudio && propiedades.sel.audioLocked
                    texto: qsTr("BLOQUEADA")
                    colorTexto: Theme.aviso
                }
            }
            RowLayout {
                visible: propiedades.hayAudio
                enabled: propiedades.hayAudio && !propiedades.sel.audioLocked
                opacity: enabled ? 1 : Theme.opacidadDesactivado
                Layout.fillWidth: true
                spacing: 8
                Deslizador {
                    id: volumen
                    etiqueta: qsTr("Volumen")
                    from: -60
                    to: 15
                    stepSize: 0.5
                    valor: propiedades.sel.volumeDb !== undefined ? propiedades.sel.volumeDb : 0
                    textoValor: valorActual <= -60 ? qsTr("Silencio")
                                : (valorActual > 0 ? "+" : "") + Idioma.number(valorActual, 1) + " dB"
                    onSoltado: (v) => panel.editor.setClipVolume(propiedades.sel.audio, v)
                }
                BotonIcono {
                    Layout.alignment: Qt.AlignBottom
                    texto: "0 dB"
                    ayuda: qsTr("Volumen original")
                    implicitHeight: 26
                    onPulsado: panel.editor.setClipVolume(propiedades.sel.audio, 0)
                }
            }
            // Archivo con varias pistas de audio (MKV de OBS: micro, juego, música…).
            ColumnLayout {
                readonly property var pistas: propiedades.hayAudio && propiedades.sel.audioStreams
                                              ? propiedades.sel.audioStreams : []
                visible: pistas.length > 1
                enabled: propiedades.hayAudio && !propiedades.sel.audioLocked
                opacity: enabled ? 1 : Theme.opacidadDesactivado
                Layout.fillWidth: true
                spacing: 6
                Text {
                    Layout.topMargin: 4
                    text: qsTr("PISTAS DEL ARCHIVO")
                    color: Theme.textoDesactivado
                    font.pixelSize: Theme.tamTextoPequeno
                    font.letterSpacing: 0.6
                }
                Text {
                    Layout.fillWidth: true
                    wrapMode: Text.WordWrap
                    text: qsTr("Este archivo tiene ") + parent.pistas.length + qsTr(" pistas de audio. Elige "
                          + "cuál suena en este clip, o pon cada una en su propia pista de la línea "
                          + "de tiempo para ajustarlas por separado.")
                    color: Theme.textoSecundario
                    font.pixelSize: Theme.tamTextoPequeno
                }
                Repeater {
                    model: parent.pistas
                    delegate: BotonIcono {
                        required property var modelData
                        Layout.fillWidth: true
                        implicitHeight: 28
                        texto: modelData.name + " · " + modelData.detail
                               + (modelData.main ? qsTr(" · principal") : "")
                        activo: modelData.selected === true
                        ayuda: qsTr("Que suene esta pista del archivo en el clip")
                        onPulsado: panel.editor.setClipAudioStream(propiedades.sel.audio, modelData.index)
                    }
                }
                BotonIcono {
                    Layout.fillWidth: true
                    icono: "audio"
                    texto: qsTr("Cada pista en su propia pista de audio")
                    ayuda: qsTr("Este clip se queda con la que suena; cada una de las demás va a una "
                           + "pista de audio de debajo, con el mismo tramo (también los demás clips "
                           + "de audio seleccionados)")
                    onPulsado: panel.editor.separateAudioStreams(propiedades.sel.audio)
                }
            }

            // --- Enlace entre video y audio ---
            Separador { visible: propiedades.uno && propiedades.sel.linked }
            BotonIcono {
                visible: propiedades.uno && propiedades.sel.linked
                Layout.fillWidth: true
                icono: "desvincular"
                texto: qsTr("Desvincular audio y video")
                ayuda: qsTr("Para mover, recortar o quitar el video y su audio por separado")
                onPulsado: panel.editor.unlinkSelection()
            }
        }
    }
    DialogoNombre { id: dialogoAjuste }
    DialogoAjusteClip { id: dialogoAjusteClip; editor: panel.editor }

    // Cabecera de un efecto del clip: nombre y botón para quitarlo.
    component CabeceraEfecto: ColumnLayout {
        id: cabeceraEfecto
        property string titulo
        signal quitar()
        Layout.fillWidth: true
        spacing: 6
        Separador {}
        RowLayout {
            Layout.fillWidth: true
            Text {
                Layout.fillWidth: true
                text: cabeceraEfecto.titulo
                color: Theme.texto
                font.pixelSize: Theme.tamTexto
                font.bold: true
            }
            BotonIcono {
                icono: "quitar"
                implicitHeight: 26
                enabled: propiedades.videoEditable
                ayuda: qsTr("Quitar el efecto «") + cabeceraEfecto.titulo + "»"
                onPulsado: cabeceraEfecto.quitar()
            }
        }
    }

    // Valor de una propiedad animable del clip: el número y, a su derecha, ⏱ (animarla)
    // y, si está animada, ◀ ◆ ▶ (keyframe anterior, poner o quitar el del cabezal,
    // siguiente).
    component CampoAnimable: RowLayout {
        id: campoA
        property string clave
        property alias etiqueta: numero.etiqueta
        property alias unidad: numero.unidad
        property alias valor: numero.valor
        property alias desde: numero.desde
        property alias hasta: numero.hasta
        property alias paso: numero.paso
        property alias decimales: numero.decimales
        property alias activo: numero.activo
        signal cambiando(real valor)
        signal cambiado(real valor)
        readonly property var info: propiedades.anim[clave] || ({})
        readonly property bool animada: info.animated === true

        Layout.fillWidth: true
        spacing: 2
        CampoNumero {
            id: numero
            Layout.fillWidth: true
            onCambiando: (v) => campoA.cambiando(v)
            onCambiado: (v) => campoA.cambiado(v)
        }
        BotonKey {
            icono: "reloj"
            encendido: campoA.animada
            ayuda: campoA.animada ? qsTr("Dejar de animar (se queda con el valor de ahora)")
                                  : qsTr("Animar: los cambios en distintos momentos crean keyframes")
            onPulsado: panel.editor.setPropertyAnimated(propiedades.sel.video, campoA.clave,
                                                        !campoA.animada)
        }
        BotonKey {
            visible: campoA.animada
            icono: "anterior"
            enabled: campoA.info.prev === true
            ayuda: qsTr("Keyframe anterior")
            onPulsado: panel.editor.goToKeyframe(propiedades.sel.video, campoA.clave, -1)
        }
        BotonKey {
            visible: campoA.animada
            icono: campoA.info.key ? "keyframeLleno" : "keyframe"
            encendido: campoA.info.key === true
            ayuda: campoA.info.key ? qsTr("Quitar el keyframe del cabezal") : qsTr("Poner un keyframe en el cabezal")
            onPulsado: panel.editor.toggleKeyframe(propiedades.sel.video, campoA.clave)
        }
        BotonKey {
            visible: campoA.animada
            icono: "siguiente"
            enabled: campoA.info.next === true
            ayuda: qsTr("Keyframe siguiente")
            onPulsado: panel.editor.goToKeyframe(propiedades.sel.video, campoA.clave, 1)
        }
    }

    component BotonKey: Rectangle {
        id: botonKey
        property string icono
        property string ayuda
        property bool encendido: false
        signal pulsado()
        implicitWidth: 20
        implicitHeight: 22
        radius: 4
        opacity: enabled ? 1 : Theme.opacidadDesactivado
        color: zonaKey.containsMouse ? Theme.panelElevado : "transparent"
        Icono {
            anchors.centerIn: parent
            nombre: botonKey.icono
            tam: 13
            color: botonKey.encendido ? Theme.acento : Theme.textoSecundario
        }
        MouseArea {
            id: zonaKey
            anchors.fill: parent
            hoverEnabled: true
            onClicked: botonKey.pulsado()
        }
        Ayuda {
            visible: zonaKey.containsMouse && botonKey.ayuda.length > 0
            text: botonKey.ayuda
        }
    }

    // Color con su muestra y su código (#RRGGBB) editable, y unos colores rápidos.
    component CampoColor: RowLayout {
        id: campo
        property string etiqueta
        property string color
        signal elegido(string color)
        Layout.fillWidth: true
        spacing: 5
        Text {
            Layout.preferredWidth: 72
            text: campo.etiqueta
            color: Theme.textoSecundario
            font.pixelSize: Theme.tamTextoPequeno
            elide: Text.ElideRight
        }
        // Muestra del color elegido (es un color del video, no del tema); un clic abre el
        // selector con toda la gama.
        Rectangle {
            id: muestra
            implicitWidth: 22
            implicitHeight: 22
            radius: 4
            color: campo.color
            border.color: zonaMuestra.containsMouse ? Theme.acento : Theme.borde
            MouseArea {
                id: zonaMuestra
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: selector.open()
            }
            Ayuda {
                visible: zonaMuestra.containsMouse
                text: qsTr("Elegir el color")
            }
            SelectorColor {
                id: selector
                y: muestra.height + 4
                color: campo.color
                onElegido: (c) => campo.elegido(c)
            }
        }
        TextField {
            id: codigo
            Layout.preferredWidth: 70
            implicitHeight: 24
            text: campo.color
            color: Theme.texto
            font.pixelSize: Theme.tamMono
            font.family: Theme.fuenteMono
            selectByMouse: true
            maximumLength: 7
            validator: RegularExpressionValidator { regularExpression: /#?[0-9a-fA-F]{0,6}/ }
            background: Rectangle {
                radius: Theme.radio
                color: Theme.fondo
                border.color: codigo.activeFocus ? Theme.acento : Theme.borde
            }
            onEditingFinished: {
                const hex = text.startsWith("#") ? text : "#" + text
                if (/^#[0-9a-fA-F]{6}$/.test(hex) && hex.toUpperCase() !== campo.color.toUpperCase())
                    campo.elegido(hex.toUpperCase())
                text = Qt.binding(() => campo.color)
            }
        }
        Repeater {
            // Colores rápidos (del video, no del tema).
            model: ["#FFFFFF", "#000000", "#FFD800"]
            delegate: Rectangle {
                required property string modelData
                implicitWidth: 14
                implicitHeight: 14
                radius: 7
                color: modelData
                border.color: Theme.borde
                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: campo.elegido(parent.modelData)
                }
            }
        }
        Item { Layout.fillWidth: true }
    }

    component Separador: Rectangle {
        Layout.fillWidth: true
        Layout.topMargin: 2
        implicitHeight: 1
        color: Theme.borde
    }
}
