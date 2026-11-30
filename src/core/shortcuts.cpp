#include "core/shortcuts.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <utility>

namespace sharkcut {

// Los de siempre de los editores de video. El orden de los grupos es el de la lista.
const std::vector<ShortcutAction> kShortcutActions{
    // Reproducción
    {"reproducir", "Reproducción", "Reproducir / pausa", {"Space", ""}},
    {"atras", "Reproducción", "Hacia atrás (otra vez: más rápido)", {"J", ""}},
    {"pausa", "Reproducción", "Pausa", {"K", ""}},
    {"adelante", "Reproducción", "Hacia delante (otra vez: más rápido)", {"L", ""}},
    // Navegación
    {"fotogramaAnterior", "Navegación", "Fotograma anterior", {"Left", ""}},
    {"fotogramaSiguiente", "Navegación", "Fotograma siguiente", {"Right", ""}},
    {"diezAtras", "Navegación", "10 fotogramas atrás", {"Shift+Left", ""}},
    {"diezAdelante", "Navegación", "10 fotogramas adelante", {"Shift+Right", ""}},
    {"corteAnterior", "Navegación", "Corte anterior", {"Up", ""}},
    {"corteSiguiente", "Navegación", "Corte siguiente", {"Down", ""}},
    {"inicio", "Navegación", "Inicio de la secuencia", {"Home", ""}},
    {"final", "Navegación", "Final de la secuencia", {"End", ""}},
    {"marcadorSiguiente", "Navegación", "Marcador siguiente", {"Shift+M", ""}},
    {"marcadorAnterior", "Navegación", "Marcador anterior", {"Ctrl+Shift+M", ""}},
    // Edición
    {"dividir", "Edición", "Dividir en el cabezal", {"Ctrl+K", ""}},
    {"quitar", "Edición", "Quitar la selección (deja el hueco)", {"Del", "Backspace"}},
    {"quitarConRizo", "Edición", "Eliminar con rizo", {"Shift+Del", "Shift+Backspace"}},
    {"recortarAnterior", "Edición", "Recortar con rizo hasta el cabezal (desde el borde anterior)",
     {"Q", ""}},
    {"recortarSiguiente", "Edición", "Recortar con rizo desde el cabezal (hasta el borde siguiente)",
     {"W", ""}},
    {"copiar", "Edición", "Copiar", {"Ctrl+C", ""}},
    {"cortar", "Edición", "Cortar", {"Ctrl+X", ""}},
    {"pegar", "Edición", "Pegar en el cabezal", {"Ctrl+V", ""}},
    {"deshacer", "Edición", "Deshacer", {"Ctrl+Z", ""}},
    {"rehacer", "Edición", "Rehacer", {"Ctrl+Shift+Z", "Ctrl+Y"}},
    {"marcador", "Edición", "Poner un marcador en el cabezal", {"M", ""}},
    // Herramientas
    {"seleccion", "Herramientas", "Selección", {"V", ""}},
    {"cuchilla", "Herramientas", "Cuchilla", {"C", ""}},
    {"iman", "Herramientas", "Imán (activar o desactivar)", {"S", ""}},
    // Vista
    {"acercar", "Vista", "Acercar la línea de tiempo", {"+", "="}},
    {"alejar", "Vista", "Alejar la línea de tiempo", {"-", ""}},
    {"verTodo", "Vista", "Ver toda la secuencia", {"\\", ""}},
    {"pistasAltas", "Vista", "Todas las pistas más altas", {"Alt++", "Alt+="}},
    {"pistasBajas", "Vista", "Todas las pistas más bajas", {"Alt+-", ""}},
    {"irProyectos", "Vista", "Ir a Proyectos", {"1", ""}},
    {"irEditor", "Vista", "Ir al Editor", {"2", ""}},
    {"irExportar", "Vista", "Ir a Exportar", {"3", ""}},
    // Archivo
    {"nuevo", "Archivo", "Nuevo proyecto", {"Ctrl+N", ""}},
    {"abrir", "Archivo", "Abrir proyecto", {"Ctrl+O", ""}},
    {"guardar", "Archivo", "Guardar", {"Ctrl+S", ""}},
    {"guardarComo", "Archivo", "Guardar como", {"Ctrl+Shift+S", ""}},
    {"importar", "Archivo", "Importar medios", {"Ctrl+I", ""}},
    {"paginaExportar", "Archivo", "Abrir Exportar", {"Ctrl+M", ""}},
    {"exportarRapido", "Archivo", "Exportación rápida", {"Ctrl+E", ""}},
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
    static constexpr std::pair<std::string_view, std::string_view> kModifiers[] = {
        {"Ctrl+", "Ctrl+"}, {"Alt+", "Alt+"}, {"Shift+", "Mayús+"}, {"Meta+", "Win+"}};
    static constexpr std::pair<std::string_view, std::string_view> kKeys[] = {
        {"Space", "Espacio"}, {"Del", "Supr"},        {"Backspace", "Retroceso"},
        {"Left", "←"},        {"Right", "→"},         {"Up", "↑"},
        {"Down", "↓"},        {"Home", "Inicio"},     {"End", "Fin"},
        {"PgUp", "RePág"},    {"PgDown", "AvPág"},    {"Ins", "Insert"},
        {"Return", "Intro"},  {"Enter", "Intro"},     {"Tab", "Tab"},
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
                text += shown;
                key.remove_prefix(portable.size());
                found = true;
            }
        }
    }
    for (const auto& [portable, shown] : kKeys) {
        if (key == portable) {
            return text + std::string(shown);
        }
    }
    return text + std::string(key);
}

} // namespace sharkcut
