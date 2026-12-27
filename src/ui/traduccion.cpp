#include "traduccion.h"

#include <QCoreApplication>
#include <QQmlEngine>
#include <QSettings>
#include <QTranslator>

namespace {
const QString kDefaultLanguage = QStringLiteral("en");
const QString kLanguageSettingKey = QStringLiteral("interface/language");
} // namespace

Traduccion &Traduccion::instancia()
{
    static Traduccion instancia;
    return instancia;
}

Traduccion::Traduccion(QObject *parent)
    : QObject(parent)
{
}

void Traduccion::setMotor(QQmlEngine *motor)
{
    m_motor = motor;
}

QStringList Traduccion::codigos() const
{
    return {QStringLiteral("en"), QStringLiteral("es"), QStringLiteral("ca")};
}

QStringList Traduccion::nombres() const
{
    return {QStringLiteral("English"), QStringLiteral("Español"),
            QStringLiteral("Català")};
}

void Traduccion::cargarIdiomaGuardado()
{
    QSettings settings;
    const QString saved = settings.value(kLanguageSettingKey, kDefaultLanguage).toString();
    m_idioma = codigos().contains(saved) ? saved : kDefaultLanguage;
    aplicar();
}

void Traduccion::setIdioma(const QString &codigo)
{
    if (!codigos().contains(codigo))
        return;
    m_idioma = codigo;
    aplicar();
}

void Traduccion::aplicar()
{
    if (m_traductor) {
        QCoreApplication::removeTranslator(m_traductor);
        delete m_traductor;
        m_traductor = nullptr;
    }

    // English is the source language and needs no translator.
    if (m_idioma == QLatin1String("es") || m_idioma == QLatin1String("ca")) {
        auto *translator = new QTranslator(this);
        if (translator->load(QStringLiteral(":/i18n/copy-verifier_") + m_idioma))
            m_traductor = translator;
        else
            delete translator;
    }

    if (m_traductor)
        QCoreApplication::installTranslator(m_traductor);

    if (m_motor)
        m_motor->retranslate();

    QSettings settings;
    settings.setValue(kLanguageSettingKey, m_idioma);

    emit idiomaChanged();
}
