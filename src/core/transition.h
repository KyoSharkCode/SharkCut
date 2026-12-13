#pragma once

// Transiciones entre dos clips: catálogo, parámetros y estado en cada fotograma.
// Todo es independiente de la GPU; el compositor traduce el estado a un shader.

#include "core/easing.h"
#include "core/i18n.h"

#include <array>
#include <cstdint>
#include <string_view>

namespace sharkcut {

enum class TransitionType {
    FadeToBlack,
    PanLeft,
    Rotate,
    ShakeDistort,
    ZoomIn,
    ZoomOut,
    ZoomRotateOut,
};

// Variante de una transición. Corte: de A a B (lo de siempre). Entrada: solo la segunda
// mitad (desde negro, o desde lo que haya debajo, aparece el clip). Salida: solo la primera
// (el clip se va). Por ahora solo Fade tiene entrada y salida (hasVariants).
enum class TransitionVariant {
    Cut,
    In,
    Out,
};

struct TransitionVariantInfo {
    TransitionVariant variant;
    std::string_view id;   // identificador estable (archivos de proyecto)
    std::string_view name; // nombre para la interfaz
};

inline constexpr std::array<TransitionVariantInfo, 3> kTransitionVariants{{
    {TransitionVariant::In, "in", QT_TRANSLATE_NOOP("Transiciones", "Entrada")},
    {TransitionVariant::Out, "out", QT_TRANSLATE_NOOP("Transiciones", "Salida")},
    {TransitionVariant::Cut, "cut", QT_TRANSLATE_NOOP("Transiciones", "Corte")},
}};

const TransitionVariantInfo& transitionVariantInfo(TransitionVariant variant);

struct TransitionParams {
    TransitionType type = TransitionType::ZoomIn;
    std::int64_t durationFrames = 30; // a 60 fps, medio segundo
    double intensity = 0.6;           // 0–1: cuánto zoom, giro, desplazamiento o temblor
    double blur = 0.6;                // 0–1: desenfoque de movimiento
    Easing easing = Easing::EaseInOutExpo;
    TransitionVariant variant = TransitionVariant::Cut;

    friend bool operator==(const TransitionParams&, const TransitionParams&) = default;
};

struct TransitionInfo {
    TransitionType type;
    std::string_view id;   // identificador estable (presets, archivos de proyecto)
    std::string_view name; // nombre para la interfaz
    TransitionParams defaults;
};

inline constexpr std::array<TransitionInfo, 7> kTransitions{{
    {TransitionType::FadeToBlack,
     "fade-to-black",
     QT_TRANSLATE_NOOP("Transiciones", "Fade to Black"),
     {TransitionType::FadeToBlack, 30, 0.5, 0.0, Easing::EaseInOutSine}},
    {TransitionType::PanLeft,
     "pan-left",
     QT_TRANSLATE_NOOP("Transiciones", "Pan (Left)"),
     {TransitionType::PanLeft, 24, 1.0, 0.7, Easing::EaseInOutExpo}},
    {TransitionType::Rotate,
     "rotate",
     QT_TRANSLATE_NOOP("Transiciones", "Rotate"),
     {TransitionType::Rotate, 30, 0.6, 0.6, Easing::EaseInOutExpo}},
    {TransitionType::ShakeDistort,
     "shake-distort",
     QT_TRANSLATE_NOOP("Transiciones", "Shake & Distort"),
     {TransitionType::ShakeDistort, 24, 0.6, 0.5, Easing::EaseInOutSine}},
    {TransitionType::ZoomIn,
     "zoom-in",
     QT_TRANSLATE_NOOP("Transiciones", "Zoom In"),
     {TransitionType::ZoomIn, 30, 0.6, 0.6, Easing::EaseInOutExpo}},
    {TransitionType::ZoomOut,
     "zoom-out",
     QT_TRANSLATE_NOOP("Transiciones", "Zoom Out"),
     {TransitionType::ZoomOut, 30, 0.6, 0.6, Easing::EaseInOutExpo}},
    {TransitionType::ZoomRotateOut,
     "zoom-rotate-out",
     QT_TRANSLATE_NOOP("Transiciones", "Zoom & Rotate Out"),
     {TransitionType::ZoomRotateOut, 30, 0.6, 0.6, Easing::EaseInOutExpo}},
}};

const TransitionInfo& transitionInfo(TransitionType type);

// Si el tipo tiene variantes de entrada y de salida (si no, solo la de corte).
bool hasVariants(TransitionType type);

// Estado de la transición en un fotograma concreto.
struct TransitionState {
    double progress = 0.0; // 0–1 lineal (centro del fotograma)
    double eased = 0.0;    // progreso tras aplicar la curva
    double velocity = 0.0; // velocidad de la curva en ese punto (para el desenfoque)
};

// Estado en el fotograma `frame` de la transición (0 = primero, durationFrames − 1 =
// último). Se evalúa en el centro de cada fotograma, así que nunca vale exactamente
// 0 ni 1: el primer fotograma ya se mueve un poco y el último aún no ha terminado.
// Con la variante de entrada, toda la duración recorre la segunda mitad (0,5–1) con su
// curva entera; con la de salida, la primera (0–0,5).
TransitionState evaluateTransition(const TransitionParams& params, std::int64_t frame);

} // namespace sharkcut
