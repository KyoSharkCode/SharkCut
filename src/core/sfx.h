#pragma once

// Biblioteca de efectos de sonido (presets/sfx/) y su emparejamiento con las
// transiciones. Los archivos los genera tools/sfx/generar_sfx.py; cada uno está
// registrado, con su licencia, en presets/sfx/LICENCIAS.md.

#include "core/i18n.h"
#include "core/transition.h"

#include <array>
#include <cstdint>
#include <string_view>

namespace sharkcut {

struct SoundEffect {
    std::string_view id;   // identificador estable
    std::string_view file; // nombre del archivo en presets/sfx/
    std::string_view name; // nombre para la interfaz
    std::int64_t durationUs = 0;
    // Instante del sonido que cae en el corte de la transición (lo más fuerte del
    // whoosh, el golpe del impacto…).
    std::int64_t hitUs = 0;
    std::string_view category = {}; // grupo en la pestaña Sonidos
};

inline constexpr std::array<SoundEffect, 14> kSoundEffects{{
    {"whoosh", "whoosh.wav", QT_TRANSLATE_NOOP("Sonidos", "Whoosh"), 750'000, 400'000,
     QT_TRANSLATE_NOOP("Sonidos", "Whoosh")},
    {"whoosh-subida", "whoosh-subida.wav", QT_TRANSLATE_NOOP("Sonidos", "Whoosh que sube"), 650'000,
     550'000, QT_TRANSLATE_NOOP("Sonidos", "Whoosh")},
    {"whoosh-bajada", "whoosh-bajada.wav", QT_TRANSLATE_NOOP("Sonidos", "Whoosh que baja"), 750'000,
     300'000, QT_TRANSLATE_NOOP("Sonidos", "Whoosh")},
    {"swoosh", "swoosh.wav", QT_TRANSLATE_NOOP("Sonidos", "Swoosh rápido"), 450'000, 220'000,
     QT_TRANSLATE_NOOP("Sonidos", "Swoosh")},
    {"giro", "giro.wav", QT_TRANSLATE_NOOP("Sonidos", "Giro"), 850'000, 400'000,
     QT_TRANSLATE_NOOP("Sonidos", "Whoosh")},
    {"impacto", "impacto.wav", QT_TRANSLATE_NOOP("Sonidos", "Impacto"), 1'000'000, 0,
     QT_TRANSLATE_NOOP("Sonidos", "Impactos")},
    {"glitch", "glitch.wav", QT_TRANSLATE_NOOP("Sonidos", "Glitch"), 500'000, 180'000,
     QT_TRANSLATE_NOOP("Sonidos", "Impactos")},
    {"riser", "riser.wav", QT_TRANSLATE_NOOP("Sonidos", "Subida (riser)"), 1'200'000, 1'150'000,
     QT_TRANSLATE_NOOP("Sonidos", "Impactos")},
    {"clic-raton", "clic-raton.wav", QT_TRANSLATE_NOOP("Sonidos", "Clic de ratón"), 160'000, 0,
     QT_TRANSLATE_NOOP("Sonidos", "Clic")},
    {"clic-suave", "clic-suave.wav", QT_TRANSLATE_NOOP("Sonidos", "Clic suave"), 80'000, 0,
     QT_TRANSLATE_NOOP("Sonidos", "Clic")},
    {"pop-hueco", "pop-hueco.wav", QT_TRANSLATE_NOOP("Sonidos", "Pop hueco"), 220'000, 0,
     QT_TRANSLATE_NOOP("Sonidos", "Pop")},
    {"pop-burbuja", "pop-burbuja.wav", QT_TRANSLATE_NOOP("Sonidos", "Pop de burbuja"), 160'000, 0,
     QT_TRANSLATE_NOOP("Sonidos", "Pop")},
    {"swoosh-corto", "swoosh-corto.wav", QT_TRANSLATE_NOOP("Sonidos", "Swoosh corto"), 300'000,
     140'000, QT_TRANSLATE_NOOP("Sonidos", "Swoosh")},
    {"swoosh-grave", "swoosh-grave.wav", QT_TRANSLATE_NOOP("Sonidos", "Swoosh grave"), 400'000,
     180'000, QT_TRANSLATE_NOOP("Sonidos", "Swoosh")},
}};

// nullptr si no existe.
const SoundEffect* soundEffect(std::string_view id);

// Sonido que se pone por defecto con cada transición ("" = ninguno).
std::string_view defaultSoundFor(TransitionType type);

} // namespace sharkcut
