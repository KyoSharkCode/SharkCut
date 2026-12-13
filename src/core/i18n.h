#pragma once

#include <initializer_list>
#include <string>

// Translation of the core's user-facing texts, without depending on Qt.
//
// Texts are written in Spanish (the source language). A text that is built when it is
// shown goes through trText(context, text): without a translator it comes back as written;
// the app installs one that looks it up in the language of the interface. lupdate reads
// trText like QCoreApplication::translate (option -tr-function-alias translate+=trText).
// Texts in static tables (names of transitions, sounds, curves, shortcuts…) are marked
// with QT_TRANSLATE_NOOP and translated where the interface shows them.

#ifndef QT_TRANSLATE_NOOP
#define QT_TRANSLATE_NOOP(scope, x) x
#endif

namespace sharkcut {

// Looks up `text` (UTF-8) in the current language; returns it unchanged if there is no
// translation. Must be thread-safe: core texts are built on worker threads too.
using Translator = std::string (*)(const char* context, const char* text);

void setTranslator(Translator translator);

std::string trText(const char* context, const char* text);

// Puts `values` in place of %1, %2… (as QString::arg does), so translations can move them.
std::string fillArgs(std::string text, std::initializer_list<std::string> values);

} // namespace sharkcut
