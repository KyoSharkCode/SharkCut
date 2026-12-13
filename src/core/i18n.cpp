#include "core/i18n.h"

#include <atomic>

namespace sharkcut {

namespace {
std::atomic<Translator> g_translator{nullptr};
} // namespace

void setTranslator(Translator translator) {
    g_translator.store(translator, std::memory_order_release);
}

std::string trText(const char* context, const char* text) {
    if (Translator translator = g_translator.load(std::memory_order_acquire)) {
        return translator(context, text);
    }
    return text;
}

std::string fillArgs(std::string text, std::initializer_list<std::string> values) {
    // Replace from the highest number down so %1 does not eat the start of %10.
    int index = static_cast<int>(values.size());
    for (auto it = std::rbegin(values); it != std::rend(values); ++it, --index) {
        const std::string mark = "%" + std::to_string(index);
        for (std::size_t at = text.find(mark); at != std::string::npos;
             at = text.find(mark, at + it->size())) {
            text.replace(at, mark.size(), *it);
        }
    }
    return text;
}

} // namespace sharkcut
