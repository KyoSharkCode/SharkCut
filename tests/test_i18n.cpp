#include "core/i18n.h"
#include "core/languages.h"

#include <catch2/catch_test_macros.hpp>

#include <cstring>

using namespace sharkcut;

TEST_CASE("Language follows the system or falls back to English", "[i18n]") {
    CHECK(pickLanguage({"es-ES"}) == "es");
    CHECK(pickLanguage({"es-419", "en-US"}) == "es");
    CHECK(pickLanguage({"en-GB"}) == "en");
    CHECK(pickLanguage({"fr-FR", "es-MX"}) == "es");
    CHECK(pickLanguage({"fr-FR"}) == "en");
    CHECK(pickLanguage({}) == "en");
    // Family languages that are not translated yet are skipped for now.
    CHECK(pickLanguage({"ja-JP", "es"}) == "es");
    CHECK(pickLanguage({"de_DE"}) == "en");
    REQUIRE(findLanguage("ko") != nullptr);
    CHECK_FALSE(findLanguage("ko")->available);
    CHECK(findLanguage("fr") == nullptr);
}

TEST_CASE("Core texts go through the installed translator", "[i18n]") {
    CHECK(trText("Prueba", "Hola") == "Hola");
    setTranslator([](const char*, const char* text) -> std::string {
        return std::strcmp(text, "Hola") == 0 ? "Hello" : text;
    });
    CHECK(trText("Prueba", "Hola") == "Hello");
    CHECK(trText("Prueba", "Adiós") == "Adiós");
    setTranslator(nullptr);
    CHECK(trText("Prueba", "Hola") == "Hola");
}

TEST_CASE("Values fill numbered marks in any order", "[i18n]") {
    CHECK(fillArgs("%1 de %2", {"3", "10"}) == "3 de 10");
    CHECK(fillArgs("%2 of %1", {"a", "b"}) == "b of a");
    CHECK(fillArgs("%1 y %1", {"x"}) == "x y x");
    CHECK(fillArgs("Sin marcas", {"x"}) == "Sin marcas");
    CHECK(fillArgs("%1%10", {"1", "2", "3", "4", "5", "6", "7", "8", "9", "diez"}) == "1diez");
}
