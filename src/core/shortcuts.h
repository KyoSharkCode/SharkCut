#pragma once

// Atajos de teclado: la tabla de acciones con sus teclas de fábrica, los cambios de cada
// persona y los choques entre acciones. Las teclas van como texto en el formato portátil
// de Qt ("Ctrl+Shift+Z", "Shift+Left", "Space", "Del"); la interfaz las normaliza antes
// de guardarlas, así dos formas de escribir la misma combinación son el mismo texto.

#include <array>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace sharkcut {

struct ShortcutAction {
    std::string_view id;    // estable: se guarda en los ajustes
    std::string_view group; // para agruparlas en la lista
    std::string_view name;  // para la interfaz
    std::array<std::string_view, 2> defaults; // de fábrica ("" = sin segunda)
};

// Todas las acciones con atajo, en el orden en que se muestran (por grupos).
extern const std::vector<ShortcutAction> kShortcutActions;

// La acción con ese id, o nullptr.
const ShortcutAction* shortcutAction(std::string_view id);

// Atajos de fábrica de una acción.
std::vector<std::string> defaultShortcuts(const ShortcutAction& action);

// Los atajos en uso: los de fábrica salvo los que la persona cambió.
class ShortcutMap {
public:
    // Teclas de la acción (las cambiadas o las de fábrica). Vacío si no existe o se le
    // quitaron todas.
    std::vector<std::string> keys(std::string_view id) const;
    // Si la acción tiene sus teclas de fábrica.
    bool isDefault(std::string_view id) const;
    // Las demás acciones que usan esa tecla (sin contar `except`).
    std::vector<std::string_view> usersOf(std::string_view key, std::string_view except = {}) const;

    // Añade la tecla a la acción. Si otras la usan, con `takeFromOthers` se la quita a
    // ellas; si no, no hace nada y devuelve false. También false si la acción no existe,
    // la tecla está vacía o ya la tenía.
    bool add(std::string_view id, const std::string& key, bool takeFromOthers);
    // Quita una tecla de la acción (puede quedarse sin ninguna).
    bool remove(std::string_view id, std::string_view key);
    // Vuelve a las de fábrica una acción, o todas. Si una tecla de fábrica la usa ahora
    // otra acción, se le quita a esa (la de fábrica manda al restaurar).
    bool reset(std::string_view id);
    void resetAll();

    // Solo los cambios, como JSON ({"id": ["tecla", …]}). fromJson ignora acciones que
    // ya no existen y un texto que no se entienda (se queda con los de fábrica).
    std::string toJson() const;
    static ShortcutMap fromJson(std::string_view json);

    friend bool operator==(const ShortcutMap&, const ShortcutMap&) = default;

private:
    void setKeys(std::string_view id, std::vector<std::string> keys);

    std::map<std::string, std::vector<std::string>, std::less<>> m_custom;
};

// Una tecla en el formato portátil, escrita para la interfaz en español: "Ctrl+Mayús+Z",
// "Supr", "Espacio", "←".
std::string shortcutDisplayText(std::string_view key);

} // namespace sharkcut
