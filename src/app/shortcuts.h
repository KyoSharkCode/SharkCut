#pragma once

#include "core/shortcuts.h"

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

// Atajos de teclado personalizables (M18), para QML como el singleton `Atajos`. La tabla
// de acciones y sus teclas de fábrica están en core/shortcuts.h; aquí se guardan los
// cambios de la persona (QSettings "atajos/personalizados", para todos los proyectos) y se
// convierten las pulsaciones en teclas.
class Shortcuts : public QObject {
    Q_OBJECT
    QML_NAMED_ELEMENT(Atajos)
    QML_SINGLETON

    // id → teclas en el formato de Qt, para `Shortcut.sequences` ({"dividir": ["Ctrl+K"]}).
    Q_PROPERTY(QVariantMap keys READ keys NOTIFY changed)
    // id → " (Ctrl+K)" para añadirlo a las ayudas ("" si la acción no tiene atajo).
    Q_PROPERTY(QVariantMap hints READ hints NOTIFY changed)
    // Para la lista: [{id, group, name, isDefault, keys: [{key, text}]}], por grupos.
    Q_PROPERTY(QVariantList actions READ actions NOTIFY changed)
    // Si alguna acción tiene atajos distintos de los de fábrica.
    Q_PROPERTY(bool customized READ customized NOTIFY changed)

public:
    explicit Shortcuts(QObject* parent = nullptr);

    QVariantMap keys() const;
    QVariantMap hints() const;
    QVariantList actions() const;
    bool customized() const;

    // La tecla de una pulsación (key y modifiers de un KeyEvent de QML), en el formato de
    // Qt; "" si es solo un modificador o Esc (que cancela).
    Q_INVOKABLE QString keyFromEvent(int key, int modifiers) const;
    // La tecla escrita para la interfaz ("Ctrl+Mayús+Z").
    Q_INVOKABLE QString displayText(const QString& key) const;
    // Nombres de las demás acciones que ya usan esa tecla.
    Q_INVOKABLE QStringList usersOf(const QString& key, const QString& exceptId) const;
    // Añade la tecla a la acción; con `takeFromOthers`, se la quita a las que la usaban.
    Q_INVOKABLE bool add(const QString& id, const QString& key, bool takeFromOthers);
    Q_INVOKABLE bool remove(const QString& id, const QString& key);
    Q_INVOKABLE bool reset(const QString& id);
    Q_INVOKABLE void resetAll();

signals:
    void changed();

private:
    void save();

    sharkcut::ShortcutMap m_map;
};
