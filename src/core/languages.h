#pragma once

#include <array>
#include <string>
#include <string_view>
#include <vector>

namespace sharkcut {

// The languages of the SharkTools family. Spanish is the source language of every text;
// the others come from a translation file (sharkcut_<code>.ts). Only the ones marked
// `available` can be chosen: the rest arrive one by one, each with its translation.
struct LanguageInfo {
    std::string_view code;       // ISO 639-1
    std::string_view nativeName; // as the language writes its own name
    // Windows font for its characters, behind Segoe UI ("" = Segoe UI covers it)
    std::string_view fallbackFont;
    bool available;
};

inline constexpr std::array<LanguageInfo, 6> kLanguages{{
    {"es", "Español", "", true},
    {"en", "English", "", true},
    {"ja", "日本語", "Yu Gothic UI", false},
    {"de", "Deutsch", "", false},
    {"ko", "한국어", "Malgun Gothic", false},
    {"zh", "中文", "Microsoft YaHei UI", false},
}};

// The language to use from the system's preferred ones (BCP 47 tags such as "es-ES",
// "en-US", "de"): the first one that is available, else English.
std::string pickLanguage(const std::vector<std::string>& preferred);

// The entry for a code, or nullptr.
const LanguageInfo* findLanguage(std::string_view code);

} // namespace sharkcut
