#pragma once

#include <QObject>
#include <QString>
#include <QStringList>

class QQmlEngine;
class QTranslator;

/* Manages the interface language. Source strings are written in English;
   selecting Spanish or Catalan installs the corresponding QTranslator.
   The chosen language is persisted with QSettings. */
class Traduccion : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString idioma READ idioma NOTIFY idiomaChanged)

public:
    static Traduccion &instancia();

    // Needed so the QML engine re-evaluates qsTr() bindings on change.
    void setMotor(QQmlEngine *motor);

    QString idioma() const { return m_idioma; }

    Q_INVOKABLE QStringList codigos() const;
    Q_INVOKABLE QStringList nombres() const;

    Q_INVOKABLE void setIdioma(const QString &codigo);

    // Applies the language stored in user settings (defaults to English).
    void cargarIdiomaGuardado();

signals:
    void idiomaChanged();

private:
    explicit Traduccion(QObject *parent = nullptr);

    void aplicar();

    QQmlEngine *m_motor = nullptr;
    QTranslator *m_traductor = nullptr;
    QString m_idioma = QStringLiteral("en");
};
