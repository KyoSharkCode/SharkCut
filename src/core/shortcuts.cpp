#include "core/shortcuts.h"

#include "core/i18n.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <utility>

namespace sharkcut {

namespace {

// Groups of the list (marked for lupdate; the interface translates them).
constexpr std::string_view kPlayback = QT_TRANSLATE_NOOP("Atajos", "Reproducción");
constexpr std::string_view kNavigation = QT_TRANSLATE_NOOP("Atajos", "Navegación");
constexpr std::string_view kEditing = QT_TRANSLATE_NOOP("Atajos", "Edición");
constexpr std::string_view kTools = QT_TRANSLATE_NOOP("Atajos", "Herramientas");
constexpr std::string_view kView = QT_TRANSLATE_NOOP("Atajos", "Vista");
constexpr std::string_view kFile = QT_TRANSLATE_NOOP("Atajos", "Archivo");

} // namespace

// Los de siempre de los editores de video. El orden de los grupos es el de la lista.
const std::vector<ShortcutAction> kShortcutActions{
    // Reproducción
    {"reproducir", kPlayback, QT_TRANSLATE_NOOP("Atajos", "Reproducir / pausa"), {"Space", ""}},
    {"atras",
     kPlayback,
     QT_TRANSLATE_NOOP("Atajos", "Hacia atrás (otra vez: más rápido)"),
     {"J", ""}},
    {"pausa", kPlayback, QT_TRANSLATE_NOOP("Atajos", "Pausa"), {"K", ""}},
    {"adelante",
     kPlayback,
     QT_TRANSLATE_NOOP("Atajos", "Hacia delante (otra vez: más rápido)"),
     {"L", ""}},
    // Navegación
    {"fotogramaAnterior",
     kNavigation,
     QT_TRANSLATE_NOOP("Atajos", "Fotograma anterior"),
     {"Left", ""}},
    {"fotogramaSiguiente",
     kNavigation,
     QT_TRANSLATE_NOOP("Atajos", "Fotograma siguiente"),
     {"Right", ""}},
    {"diezAtras",
     kNavigation,
     QT_TRANSLATE_NOOP("Atajos", "10 fotogramas atrás"),
     {"Shift+Left", ""}},
    {"diezAdelante",
     kNavigation,
     QT_TRANSLATE_NOOP("Atajos", "10 fotogramas adelante"),
     {"Shift+Right", ""}},
    {"corteAnterior", kNavigation, QT_TRANSLATE_NOOP("Atajos", "Corte anterior"), {"Up", ""}},
    {"corteSiguiente", kNavigation, QT_TRANSLATE_NOOP("Atajos", "Corte siguiente"), {"Down", ""}},
    {"inicio", kNavigation, QT_TRANSLATE_NOOP("Atajos", "Inicio de la secuencia"), {"Home", ""}},
    {"final", kNavigation, QT_TRANSLATE_NOOP("Atajos", "Final de la secuencia"), {"End", ""}},
    {"marcadorSiguiente",
     kNavigation,
     QT_TRANSLATE_NOOP("Atajos", "Marcador siguiente"),
     {"Shift+M", ""}},
    {"marcadorAnterior",
     kNavigation,
     QT_TRANSLATE_NOOP("Atajos", "Marcador anterior"),
     {"Ctrl+Shift+M", ""}},
    // Edición
    {"dividir", kEditing, QT_TRANSLATE_NOOP("Atajos", "Dividir en el cabezal"), {"Ctrl+K", ""}},
    {"quitar",
     kEditing,
     QT_TRANSLATE_NOOP("Atajos", "Quitar la selección (deja el hueco)"),
     {"Del", "Backspace"}},
    {"quitarConRizo",
     kEditing,
     QT_TRANSLATE_NOOP("Atajos", "Eliminar con rizo"),
     {"Shift+Del", "Shift+Backspace"}},
    {"recortarAnterior",
     kEditing,
     QT_TRANSLATE_NOOP("Atajos", "Recortar con rizo hasta el cabezal (desde el borde anterior)"),
     {"Q", ""}},
    {"recortarSiguiente",
     kEditing,
     QT_TRANSLATE_NOOP("Atajos", "Recortar con rizo desde el cabezal (hasta el borde siguiente)"),
     {"W", ""}},
    {"copiar", kEditing, QT_TRANSLATE_NOOP("Atajos", "Copiar"), {"Ctrl+C", ""}},
    {"cortar", kEditing, QT_TRANSLATE_NOOP("Atajos", "Cortar"), {"Ctrl+X", ""}},
    {"pegar", kEditing, QT_TRANSLATE_NOOP("Atajos", "Pegar en el cabezal"), {"Ctrl+V", ""}},
    {"deshacer", kEditing, QT_TRANSLATE_NOOP("Atajos", "Deshacer"), {"Ctrl+Z", ""}},
    {"rehacer", kEditing, QT_TRANSLATE_NOOP("Atajos", "Rehacer"), {"Ctrl+Shift+Z", "Ctrl+Y"}},
    {"marcador",
     kEditing,
     QT_TRANSLATE_NOOP("Atajos", "Poner un marcador en el cabezal"),
     {"M", ""}},
    // Herramientas
    {"seleccion", kTools, QT_TRANSLATE_NOOP("Atajos", "Selección"), {"V", ""}},
    {"cuchilla", kTools, QT_TRANSLATE_NOOP("Atajos", "Cuchilla"), {"C", ""}},
    {"iman", kTools, QT_TRANSLATE_NOOP("Atajos", "Imán (activar o desactivar)"), {"S", ""}},
    // Vista
    {"acercar", kView, QT_TRANSLATE_NOOP("Atajos", "Acercar la línea de tiempo"), {"+", "="}},
    {"alejar", kView, QT_TRANSLATE_NOOP("Atajos", "Alejar la línea de tiempo"), {"-", ""}},
    {"verTodo", kView, QT_TRANSLATE_NOOP("Atajos", "Ver toda la secuencia"), {"\\", ""}},
    {"pistasAltas",
     kView,
     QT_TRANSLATE_NOOP("Atajos", "Todas las pistas más altas"),
     {"Alt++", "Alt+="}},
    {"pistasBajas",
     kView,
     QT_TRANSLATE_NOOP("Atajos", "Todas las pistas más bajas"),
     {"Alt+-", ""}},
    {"irProyectos", kView, QT_TRANSLATE_NOOP("Atajos", "Ir a Proyectos"), {"1", ""}},
    {"irEditor", kView, QT_TRANSLATE_NOOP("Atajos", "Ir al Editor"), {"2", ""}},
    {"irExportar", kView, QT_TRANSLATE_NOOP("Atajos", "Ir a Exportar"), {"3", ""}},
    // Archivo
    {"nuevo", kFile, QT_TRANSLATE_NOOP("Atajos", "Nuevo proyecto"), {"Ctrl+N", ""}},
    {"abrir", kFile, QT_TRANSLATE_NOOP("Atajos", "Abrir proyecto"), {"Ctrl+O", ""}},
    {"guardar", kFile, QT_TRANSLATE_NOOP("Atajos", "Guardar"), {"Ctrl+S", ""}},
    {"guardarComo", kFile, QT_TRANSLATE_NOOP("Atajos", "Guardar como"), {"Ctrl+Shift+S", ""}},
    {"importar", kFile, QT_TRANSLATE_NOOP("Atajos", "Importar medios"), {"Ctrl+I", ""}},
    {"paginaExportar", kFile, QT_TRANSLATE_NOOP("Atajos", "Abrir Exportar"), {"Ctrl+M", ""}},
    {"exportarRapido", kFile, QT_TRANSLATE_NOOP("Atajos", "Exportación rápida"), {"Ctrl+E", ""}},
};

const ShortcutAction* shortcutAction(std::string_view id) {
    for (const ShortcutAction& action : kShortcutActions) {
        if (action.id == id) {
            return &action;
        }
    }
    return nullptr;
}

std::vector<std::string> defaultShortcuts(const ShortcutAction& action) {
    std::vector<std::string> keys;
    for (std::string_view key : action.defaults) {
        if (!key.empty()) {
            keys.emplace_back(key);
        }
    }
    return keys;
}

std::vector<std::string> ShortcutMap::keys(std::string_view id) const {
    if (const auto it = m_custom.find(id); it != m_custom.end()) {
        return it->second;
    }
    const ShortcutAction* action = shortcutAction(id);
    return action ? defaultShortcuts(*action) : std::vector<std::string>{};
}

bool ShortcutMap::isDefault(std::string_view id) const {
    return m_custom.find(id) == m_custom.end();
}

std::vector<std::string_view> ShortcutMap::usersOf(std::string_view key,
                                                   std::string_view except) const {
    std::vector<std::string_view> users;
    if (key.empty()) {
        return users;
    }
    for (const ShortcutAction& action : kShortcutActions) {
        if (action.id == except) {
            continue;
        }
        const std::vector<std::string> list = keys(action.id);
        if (std::find(list.begin(), list.end(), key) != list.end()) {
            users.push_back(action.id);
        }
    }
    return users;
}

void ShortcutMap::setKeys(std::string_view id, std::vector<std::string> keys) {
    const ShortcutAction* action = shortcutAction(id);
    if (!action) {
        return;
    }
    if (keys == defaultShortcuts(*action)) {
        if (const auto it = m_custom.find(id); it != m_custom.end()) {
            m_custom.erase(it);
        }
        return;
    }
    m_custom[std::string(id)] = std::move(keys);
}

bool ShortcutMap::add(std::string_view id, const std::string& key, bool takeFromOthers) {
    if (key.empty() || !shortcutAction(id)) {
        return false;
    }
    std::vector<std::string> own = keys(id);
    if (std::find(own.begin(), own.end(), key) != own.end()) {
        return false;
    }
    const std::vector<std::string_view> others = usersOf(key, id);
    if (!others.empty() && !takeFromOthers) {
        return false;
    }
    for (std::string_view other : others) {
        remove(other, key);
    }
    own.push_back(key);
    setKeys(id, std::move(own));
    return true;
}

bool ShortcutMap::remove(std::string_view id, std::string_view key) {
    std::vector<std::string> own = keys(id);
    const auto it = std::find(own.begin(), own.end(), key);
    if (it == own.end()) {
        return false;
    }
    own.erase(it);
    setKeys(id, std::move(own));
    return true;
}

bool ShortcutMap::reset(std::string_view id) {
    const ShortcutAction* action = shortcutAction(id);
    if (!action || isDefault(id)) {
        return false;
    }
    for (const std::string& key : defaultShortcuts(*action)) {
        for (std::string_view other : usersOf(key, id)) {
            remove(other, key);
        }
    }
    m_custom.erase(m_custom.find(id));
    return true;
}

void ShortcutMap::resetAll() {
    m_custom.clear();
}

std::string ShortcutMap::toJson() const {
    nlohmann::json root = nlohmann::json::object();
    for (const auto& [id, keys] : m_custom) {
        root[id] = keys;
    }
    return root.dump();
}

ShortcutMap ShortcutMap::fromJson(std::string_view json) {
    ShortcutMap map;
    const nlohmann::json root = nlohmann::json::parse(json, nullptr, false);
    if (!root.is_object()) {
        return map;
    }
    for (const auto& [id, value] : root.items()) {
        if (!shortcutAction(id) || !value.is_array()) {
            continue;
        }
        std::vector<std::string> keys;
        for (const nlohmann::json& key : value) {
            if (key.is_string() && !key.get<std::string>().empty() &&
                std::find(keys.begin(), keys.end(), key.get<std::string>()) == keys.end()) {
                keys.push_back(key.get<std::string>());
            }
        }
        map.setKeys(id, std::move(keys));
    }
    return map;
}

std::string shortcutDisplayText(std::string_view key) {
    // Names shown in the interface: marked for lupdate here and translated below, when the
    // text is built (so it follows the language of the interface).
    static constexpr std::pair<std::string_view, const char*> kModifiers[] = {
        {"Ctrl+", "Ctrl+"},
        {"Alt+", "Alt+"},
        {"Shift+", QT_TRANSLATE_NOOP("Atajos", "Mayús+")},
        {"Meta+", "Win+"}};
    static constexpr std::pair<std::string_view, const char*> kKeys[] = {
        {"Space", QT_TRANSLATE_NOOP("Atajos", "Espacio")},
        {"Del", QT_TRANSLATE_NOOP("Atajos", "Supr")},
        {"Backspace", QT_TRANSLATE_NOOP("Atajos", "Retroceso")},
        {"Left", "←"},
        {"Right", "→"},
        {"Up", "↑"},
        {"Down", "↓"},
        {"Home", QT_TRANSLATE_NOOP("Atajos", "Inicio")},
        {"End", QT_TRANSLATE_NOOP("Atajos", "Fin")},
        {"PgUp", QT_TRANSLATE_NOOP("Atajos", "RePág")},
        {"PgDown", QT_TRANSLATE_NOOP("Atajos", "AvPág")},
        {"Ins", "Insert"},
        {"Return", QT_TRANSLATE_NOOP("Atajos", "Intro")},
        {"Enter", QT_TRANSLATE_NOOP("Atajos", "Intro")},
        {"Tab", "Tab"},
        {"Esc", "Esc"},
    };
    std::string text;
    // Los modificadores van delante, cada uno con su "+"; lo que queda es la tecla (que
    // puede ser el propio "+", como en "Alt++").
    bool found = true;
    while (found) {
        found = false;
        for (const auto& [portable, shown] : kModifiers) {
            if (key.size() > portable.size() && key.substr(0, portable.size()) == portable) {
                text += trText("Atajos", shown);
                key.remove_prefix(portable.size());
                found = true;
            }
        }
    }
    for (const auto& [portable, shown] : kKeys) {
        if (key == portable) {
            return text + trText("Atajos", shown);
        }
    }
    return text + std::string(key);
}

} // namespace sharkcut
