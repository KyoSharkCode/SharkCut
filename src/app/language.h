#pragma once

#include <QObject>
#include <QString>
#include <QTranslator>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

class QQmlEngine;
class QJSEngine;

// Language of the interface, for QML as the singleton `Idioma`.
//
// Texts are written in Spanish; the other languages load their translation
// (":/i18n/sharkcut_<code>.qm", from src/app/i18n/sharkcut_<code>.ts) plus Qt's own one,
// and the interface changes on the spot (QQmlEngine::retranslate). The choice is kept in
// QSettings "idioma"; without one, the language of Windows (English if it is not one of
// ours). The core's texts are translated through sharkcut::setTranslator.
class Language : public QObject {
    Q_OBJECT
    QML_NAMED_ELEMENT(Idioma)
    QML_SINGLETON

    // Code of the language in use ("es", "en"…).
    Q_PROPERTY(QString current READ current NOTIFY changed)
    // The languages that can be chosen: [{code, name}], each name in its own language.
    Q_PROPERTY(QVariantList languages READ languages CONSTANT)

public:
    static Language& instance();
    static Language* create(QQmlEngine*, QJSEngine*);

    // Applies the saved language (or the system's) before the interface loads.
    void initialize(QQmlEngine* engine);

    QString current() const { return m_current; }
    QVariantList languages() const;

    // Changes the language and remembers it.
    Q_INVOKABLE void setLanguage(const QString& code);
    // A number with `decimals` decimals, with the decimal mark of the language (2,5 / 2.5).
    Q_INVOKABLE QString number(double value, int decimals) const;
    // Like number(), without the zeros at the end (29.97, 30, 2.5).
    Q_INVOKABLE QString shortNumber(double value, int maxDecimals) const;

signals:
    void changed();

private:
    explicit Language(QObject* parent = nullptr);
    void apply(const QString& code);

    QQmlEngine* m_engine = nullptr;
    QString m_current;
    QTranslator m_app;
    QTranslator m_qt;
};
