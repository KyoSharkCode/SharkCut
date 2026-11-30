#include "core/shortcuts.h"

#include <catch2/catch_test_macros.hpp>

#include <set>

using namespace sharkcut;

TEST_CASE("Shortcut actions have unique ids and no clashing defaults", "[shortcuts]") {
    std::set<std::string_view> ids;
    std::set<std::string_view> keys;
    for (const ShortcutAction& action : kShortcutActions) {
        CAPTURE(action.id);
        CHECK(ids.insert(action.id).second);
        CHECK_FALSE(action.group.empty());
        CHECK_FALSE(action.name.empty());
        CHECK_FALSE(action.defaults[0].empty());
        for (std::string_view key : action.defaults) {
            if (!key.empty()) {
                CAPTURE(key);
                CHECK(keys.insert(key).second); // ninguna tecla de fábrica repetida
            }
        }
    }
    CHECK(shortcutAction("dividir") != nullptr);
    CHECK(shortcutAction("no-existe") == nullptr);
}

TEST_CASE("Shortcuts can be changed, clash and go back to defaults", "[shortcuts]") {
    ShortcutMap map;
    CHECK(map.keys("dividir") == std::vector<std::string>{"Ctrl+K"});
    CHECK(map.keys("quitar") == std::vector<std::string>{"Del", "Backspace"});
    CHECK(map.isDefault("dividir"));

    // Una tecla libre se añade sin más.
    REQUIRE(map.add("dividir", "Alt+C", false));
    CHECK(map.keys("dividir") == std::vector<std::string>{"Ctrl+K", "Alt+C"});
    CHECK_FALSE(map.isDefault("dividir"));
    CHECK_FALSE(map.add("dividir", "Alt+C", false)); // ya la tiene

    // Una que usa otra acción: sin permiso no se toca; con permiso pasa a esta.
    CHECK(map.usersOf("C") == std::vector<std::string_view>{"cuchilla"});
    CHECK_FALSE(map.add("dividir", "C", false));
    CHECK(map.keys("cuchilla") == std::vector<std::string>{"C"});
    REQUIRE(map.add("dividir", "C", true));
    CHECK(map.keys("cuchilla").empty());
    CHECK(map.usersOf("C") == std::vector<std::string_view>{"dividir"});
    CHECK(map.usersOf("C", "dividir").empty());

    // Quitar una tecla; quitar la última deja la acción sin atajo.
    REQUIRE(map.remove("quitar", "Backspace"));
    CHECK(map.keys("quitar") == std::vector<std::string>{"Del"});
    CHECK_FALSE(map.remove("quitar", "Backspace"));

    // Restaurar la cuchilla le devuelve la C (y se la quita a dividir).
    REQUIRE(map.reset("cuchilla"));
    CHECK(map.keys("cuchilla") == std::vector<std::string>{"C"});
    CHECK(map.keys("dividir") == std::vector<std::string>{"Ctrl+K", "Alt+C"});
    CHECK_FALSE(map.reset("cuchilla"));

    // Volver a dejar las de fábrica a mano cuenta como de fábrica.
    REQUIRE(map.remove("dividir", "Alt+C"));
    CHECK(map.isDefault("dividir"));

    map.resetAll();
    CHECK(map == ShortcutMap{});
    CHECK_FALSE(map.add("no-existe", "F5", true));
    CHECK_FALSE(map.add("dividir", "", true));
}

TEST_CASE("Shortcut changes are saved as JSON", "[shortcuts]") {
    ShortcutMap map;
    REQUIRE(map.add("reproducir", "F5", false));
    REQUIRE(map.remove("rehacer", "Ctrl+Y"));
    REQUIRE(map.remove("alejar", "-"));
    const ShortcutMap loaded = ShortcutMap::fromJson(map.toJson());
    CHECK(loaded == map);
    CHECK(loaded.keys("alejar").empty());
    CHECK(loaded.keys("reproducir") == std::vector<std::string>{"Space", "F5"});
    CHECK(ShortcutMap{}.toJson() == "{}");

    // Lo que no se entiende se ignora.
    CHECK(ShortcutMap::fromJson("esto no es json") == ShortcutMap{});
    const ShortcutMap partial =
        ShortcutMap::fromJson(R"({"no-existe": ["F1"], "pausa": "K", "copiar": ["F2", "F2", 3]})");
    CHECK(partial.isDefault("pausa"));
    CHECK(partial.keys("copiar") == std::vector<std::string>{"F2"});
}

TEST_CASE("Shortcut keys are written for the interface", "[shortcuts]") {
    CHECK(shortcutDisplayText("Ctrl+Shift+Z") == "Ctrl+Mayús+Z");
    CHECK(shortcutDisplayText("Space") == "Espacio");
    CHECK(shortcutDisplayText("Shift+Del") == "Mayús+Supr");
    CHECK(shortcutDisplayText("Left") == "←");
    CHECK(shortcutDisplayText("Alt++") == "Alt++");
    CHECK(shortcutDisplayText("+") == "+");
    CHECK(shortcutDisplayText("Ctrl+Alt+Shift+Home") == "Ctrl+Alt+Mayús+Inicio");
    CHECK(shortcutDisplayText("Meta+A") == "Win+A");
    CHECK(shortcutDisplayText("F5") == "F5");
}
