#include "core/languages.h"

#include <cctype>

namespace sharkcut {

const LanguageInfo* findLanguage(std::string_view code) {
    for (const LanguageInfo& language : kLanguages) {
        if (language.code == code) {
            return &language;
        }
    }
    return nullptr;
}

std::string pickLanguage(const std::vector<std::string>& preferred) {
    for (const std::string& tag : preferred) {
        // The primary subtag ("es" of "es-419"), in lowercase.
        std::string primary;
        for (char c : tag) {
            if (c == '-' || c == '_') {
                break;
            }
            primary += static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
        const LanguageInfo* language = findLanguage(primary);
        if (language && language->available) {
            return std::string(language->code);
        }
    }
    return "en";
}

} // namespace sharkcut
