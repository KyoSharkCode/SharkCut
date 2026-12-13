#include "language.h"

#include "core/i18n.h"
#include "core/languages.h"

#include <QCoreApplication>
#include <QFont>
#include <QGuiApplication>
#include <QLibraryInfo>
#include <QLocale>
#include <QQmlEngine>
#include <QSettings>

namespace {

const QString kSettingsKey = QStringLiteral("idioma");

// Core texts are looked up in the same translation as the interface.
std::string translateCore(const char* context, const char* text) {
    return QCoreApplication::translate(context, text).toStdString();
}

QString systemLanguage() {
    std::vector<std::string> preferred;
    for (const QString& tag : QLocale::system().uiLanguages()) {
        preferred.push_back(tag.toStdString());
    }
    return QString::fromStdString(sharkcut::pickLanguage(preferred));
}

} // namespace

Language::Language(QObject* parent) : QObject(parent) {}

Language& Language::instance() {
    static Language language;
    return language;
}

Language* Language::create(QQmlEngine*, QJSEngine*) {
    Language* language = &instance();
    QJSEngine::setObjectOwnership(language, QJSEngine::CppOwnership);
    return language;
}

void Language::initialize(QQmlEngine* engine) {
    m_engine = engine;
    sharkcut::setTranslator(&translateCore);
    QString code = QSettings().value(kSettingsKey).toString();
    const sharkcut::LanguageInfo* info = sharkcut::findLanguage(code.toStdString());
    if (!info || !info->available) {
        code = systemLanguage();
    }
    apply(code);
}

QVariantList Language::languages() const {
    QVariantList list;
    for (const sharkcut::LanguageInfo& language : sharkcut::kLanguages) {
        if (language.available) {
            list.append(QVariantMap{
                {QStringLiteral("code"), QString::fromUtf8(language.code.data(),
                                                           qsizetype(language.code.size()))},
                {QStringLiteral("name"), QString::fromUtf8(language.nativeName.data(),
                                                           qsizetype(language.nativeName.size()))},
            });
        }
    }
    return list;
}

void Language::setLanguage(const QString& code) {
    const sharkcut::LanguageInfo* info = sharkcut::findLanguage(code.toStdString());
    if (!info || !info->available) {
        return;
    }
    QSettings().setValue(kSettingsKey, code);
    if (code != m_current) {
        apply(code);
    }
}

QString Language::number(double value, int decimals) const {
    return QLocale().toString(value, 'f', decimals);
}

QString Language::shortNumber(double value, int maxDecimals) const {
    const QLocale locale;
    QString text = locale.toString(value, 'f', maxDecimals);
    const QString point = locale.decimalPoint();
    if (text.contains(point)) {
        while (text.endsWith(QLatin1Char('0'))) {
            text.chop(1);
        }
        if (text.endsWith(point)) {
            text.chop(point.size());
        }
    }
    return text;
}

void Language::apply(const QString& code) {
    QCoreApplication::removeTranslator(&m_app);
    QCoreApplication::removeTranslator(&m_qt);
    // Spanish is the language the texts are written in: it only needs Qt's translation.
    bool loaded = false;
    if (code != QLatin1String("es") &&
        m_app.load(QStringLiteral(":/i18n/sharkcut_%1.qm").arg(code))) {
        QCoreApplication::installTranslator(&m_app);
        loaded = true;
    }
    qInfo("Language: %s%s", qUtf8Printable(code),
          code == QLatin1String("es") || loaded ? "" : " (translation file not found)");
    if (m_qt.load(QLocale(code), QStringLiteral("qtbase"), QStringLiteral("_"),
                  QLibraryInfo::path(QLibraryInfo::TranslationsPath))) {
        QCoreApplication::installTranslator(&m_qt);
    }
    QLocale::setDefault(QLocale(code));

    // Japanese, Korean and Chinese need a Windows font with their characters behind
    // Segoe UI; the others use the system font as it is.
    const sharkcut::LanguageInfo* info = sharkcut::findLanguage(code.toStdString());
    QFont font = QGuiApplication::font();
    QStringList families{QStringLiteral("Segoe UI")};
    if (info && !info->fallbackFont.empty()) {
        families.append(QString::fromUtf8(info->fallbackFont.data(),
                                          qsizetype(info->fallbackFont.size())));
    }
#ifdef Q_OS_WIN
    font.setFamilies(families);
    QGuiApplication::setFont(font);
#else
    Q_UNUSED(families)
#endif

    m_current = code;
    if (m_engine) {
        m_engine->retranslate();
    }
    emit changed();
}
