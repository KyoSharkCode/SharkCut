import QtQuick
import QtQuick.Shapes
import SharkCut

// El logo de SharkCut: la aleta asomando entre olas sobre el cuadro abisal con borde Aleta.
// Es el mismo dibujo que el icono de la app (tools/icono/generar_icono.py), en un lienzo
// de 256 × 256 escalado a `tam`.
Item {
    id: logo

    property real tam: 26
    // El trazo no se escala con `scale`: va ya en píxeles.
    readonly property real k: tam / 256

    implicitWidth: tam
    implicitHeight: tam

    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer
        // Marco
        ShapePath {
            scale: Qt.size(logo.k, logo.k)
            strokeColor: Theme.marca.aleta
            strokeWidth: 10 * logo.k
            fillColor: Theme.marca.abisal
            PathSvg {
                path: "M64 8H192A56 56 0 0 1 248 64V192A56 56 0 0 1 192 248H64A56 56 0 0 1 8 192V64A56 56 0 0 1 64 8Z"
            }
        }
        // Aleta
        ShapePath {
            scale: Qt.size(logo.k, logo.k)
            strokeColor: "transparent"
            fillColor: Theme.marca.bioluz
            PathSvg { path: "M50 190C92 180 150 136 204 62C180 100 168 146 184 190Z" }
        }
        // Agua: tapa la base de la aleta
        ShapePath {
            scale: Qt.size(logo.k, logo.k)
            strokeColor: "transparent"
            fillColor: Theme.marca.abisal
            PathSvg { path: "M38 186q15 -11 30 0t30 0t30 0t30 0t30 0t30 0L218 228L38 228Z" }
        }
        // Olas
        ShapePath {
            scale: Qt.size(logo.k, logo.k)
            strokeColor: Theme.marca.bioluz
            strokeWidth: 13 * logo.k
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin
            PathSvg { path: "M38 186q15 -11 30 0t30 0t30 0t30 0t30 0t30 0" }
        }
    }
}
