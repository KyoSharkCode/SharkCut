#include "shortcuts.h"

#include <QKeyCombination>
#include <QKeySequence>
#include <QSettings>

namespace {

constexpr auto kSettingsKey = "atajos/personalizados";

QString fromView(std::string_view text) {
    return QString::fromUtf8(text.data(), static_cast<qsizetype>(text.size()));
}

QString fromStd(const std::string& text) {
    return QString::fromStdString(text);
}

} // namespace

Shortcuts::Shortcuts(QObject* parent)
    : QObject(parent),
      m_map(sharkcut::ShortcutMap::fromJson(
          QSettings().value(QLatin1String(kSettingsKey)).toString().toStdString())) {}

QVariantMap Shortcuts::keys() const {
    QVariantMap map;
    for (const sharkcut::ShortcutAction& action : sharkcut::kShortcutActions) {
        QStringList list;
        for (const std::string& key : m_map.keys(action.id)) {
            list << fromStd(key);
        }
        map.insert(fromView(action.id), list);
    }
    return map;
}

QVariantMap Shortcuts::hints() const {
    QVariantMap map;
    for (const sharkcut::ShortcutAction& action : sharkcut::kShortcutActions) {
        const std::vector<std::string> keys = m_map.keys(action.id);
        map.insert(fromView(action.id),
                   keys.empty() ? QString()
                                : QStringLiteral(" (") +
                                      fromStd(sharkcut::shortcutDisplayText(keys.front())) +
                                      QStringLiteral(")"));
    }
    return map;
}

QVariantList Shortcuts::actions() const {
    QVariantList list;
    for (const sharkcut::ShortcutAction& action : sharkcut::kShortcutActions) {
        QVariantList keys;
        for (const std::string& key : m_map.keys(action.id)) {
            keys.append(QVariantMap{
                {QStringLiteral("key"), fromStd(key)},
                {QStringLiteral("text"), fromStd(sharkcut::shortcutDisplayText(key))}});
        }
        list.append(QVariantMap{{QStringLiteral("id"), fromView(action.id)},
                                {QStringLiteral("group"), fromView(action.group)},
                                {QStringLiteral("name"), fromView(action.name)},
                                {QStringLiteral("isDefault"), m_map.isDefault(action.id)},
                                {QStringLiteral("keys"), keys}});
    }
    return list;
}

bool Shortcuts::customized() const {
    return !(m_map == sharkcut::ShortcutMap{});
}

QString Shortcuts::keyFromEvent(int key, int modifiers) const {
    switch (key) {
    case Qt::Key_Shift:
    case Qt::Key_Control:
    case Qt::Key_Alt:
    case Qt::Key_AltGr:
    case Qt::Key_Meta:
    case Qt::Key_CapsLock:
    case Qt::Key_NumLock:
    case Qt::Key_Escape:
    case Qt::Key_unknown:
    case 0:
        return {};
    default:
        break;
    }
    auto mods = Qt::KeyboardModifiers(modifiers) &
                (Qt::ControlModifier | Qt::AltModifier | Qt::ShiftModifier | Qt::MetaModifier);
    // Un símbolo que se escribe con Mayús («+», «!», «?»…): la tecla ya es el símbolo, y
    // así coincide con el atajo sin Mayús, como lo busca Qt.
    const bool symbol = key >= 0x21 && key <= 0x7e && !(key >= Qt::Key_A && key <= Qt::Key_Z) &&
                        !(key >= Qt::Key_0 && key <= Qt::Key_9);
    if (symbol && mods == Qt::ShiftModifier) {
        mods = Qt::NoModifier;
    }
    return QKeySequence(QKeyCombination(mods, static_cast<Qt::Key>(key)))
        .toString(QKeySequence::PortableText);
}

QString Shortcuts::displayText(const QString& key) const {
    return fromStd(sharkcut::shortcutDisplayText(key.toStdString()));
}

QStringList Shortcuts::usersOf(const QString& key, const QString& exceptId) const {
    QStringList names;
    for (std::string_view id : m_map.usersOf(key.toStdString(), exceptId.toStdString())) {
        if (const sharkcut::ShortcutAction* action = sharkcut::shortcutAction(id)) {
            names << fromView(action->name);
        }
    }
    return names;
}

bool Shortcuts::add(const QString& id, const QString& key, bool takeFromOthers) {
    if (!m_map.add(id.toStdString(), key.toStdString(), takeFromOthers)) {
        return false;
    }
    save();
    return true;
}

bool Shortcuts::remove(const QString& id, const QString& key) {
    if (!m_map.remove(id.toStdString(), key.toStdString())) {
        return false;
    }
    save();
    return true;
}

bool Shortcuts::reset(const QString& id) {
    if (!m_map.reset(id.toStdString())) {
        return false;
    }
    save();
    return true;
}

void Shortcuts::resetAll() {
    if (!customized()) {
        return;
    }
    m_map.resetAll();
    save();
}

void Shortcuts::save() {
    QSettings().setValue(QLatin1String(kSettingsKey), QString::fromStdString(m_map.toJson()));
    emit changed();
}
