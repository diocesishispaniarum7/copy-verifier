#include <QCoreApplication>
#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlError>
#include <QQuickStyle>
#include <QTextStream>

#include "appinfo.h"
#include "comparador.h"
#include "resultadosmodelo.h"
#include "sistemas.h"
#include "traduccion.h"
#include "verificador.h"

namespace {

int ejecutarCli(const QStringList &args)
{
    const int indice = args.indexOf(QStringLiteral("--verificar"));
    if (indice < 0 || indice + 2 >= args.size()) {
        QTextStream(stderr)
            << "Usage: copy-verifier --verificar ORIGIN DESTINATION [--hash] [--excluir-ocultos]\n";
        return 2;
    }

    const QString origen = args.at(indice + 1);
    const QString destino = args.at(indice + 2);
    const bool conHash = args.contains(QStringLiteral("--hash"));
    const bool sinOcultos = args.contains(QStringLiteral("--excluir-ocultos"));

    const InformeComparacion informe = compararCarpetas(
        origen, destino, {conHash, sinOcultos}, nullptr, nullptr);

    QTextStream salida(stdout);
    if (!informe.error.isEmpty()) {
        salida << "ERROR: " << informe.error << '\n';
        return 2;
    }

    salida << "Origin:  " << origen << '\n'
           << "Target:  " << destino << '\n'
           << "Files: " << informe.totalOrigen << " (origin) / "
           << informe.totalDestino << " (target)\n"
           << "OK: " << informe.correctos
           << " | Missing: " << informe.faltan
           << " | Only in target: " << informe.extras
           << " | Size: " << informe.tamanos
           << " | Empty: " << informe.vacios
           << " | Content: " << informe.contenidos
           << " | Errors: " << informe.errores << '\n';

    for (const ResultadoItem &item : informe.items) {
        if (item.tipo == TipoResultado::Correcto)
            continue;
        salida << '[' << ResultadosModelo::texto(item.tipo) << "] "
               << item.ruta << " — " << item.detalle << '\n';
    }

    return informe.hayProblemas() ? 1 : 0;
}

} // namespace

int main(int argc, char *argv[])
{
    // Detect CLI mode before constructing the application object because
    // QCoreApplication::arguments() requires an existing instance.
    bool modoCli = false;
    for (int i = 1; i < argc; ++i) {
        if (QString::fromLocal8Bit(argv[i]) == QStringLiteral("--verificar"))
            modoCli = true;
    }

    if (modoCli) {
        QCoreApplication app(argc, argv);
        app.setApplicationName(QStringLiteral("copy-verifier"));
        return ejecutarCli(app.arguments());
    }

    QGuiApplication app(argc, argv);
    app.setOrganizationName(QStringLiteral("io.github.diocesishispaniarum7"));
    app.setOrganizationDomain(QStringLiteral("io.github.diocesishispaniarum7"));
    app.setApplicationName(QStringLiteral("copy-verifier"));
#ifdef APP_DISPLAY_NAME
    QGuiApplication::setApplicationDisplayName(QStringLiteral(APP_DISPLAY_NAME));
#else
    QGuiApplication::setApplicationDisplayName(QStringLiteral("Copy Verifier"));
#endif
#ifdef APP_VERSION
    app.setApplicationVersion(QStringLiteral(APP_VERSION));
#else
    app.setApplicationVersion(QStringLiteral("2.0.0"));
#endif
#if defined(Q_OS_UNIX) && !defined(Q_OS_MACOS)
#ifdef APP_DESKTOP_ID
    QGuiApplication::setDesktopFileName(QStringLiteral(APP_DESKTOP_ID));
#else
    QGuiApplication::setDesktopFileName(
        QStringLiteral("io.github.diocesishispaniarum7.CopyVerifier"));
#endif
#endif

    QIcon appIcon;
#ifdef APP_ICON_NAME
    appIcon = QIcon::fromTheme(QStringLiteral(APP_ICON_NAME));
#endif
    if (appIcon.isNull())
        appIcon = QIcon(QStringLiteral(":/icons/app.svg"));
    QGuiApplication::setWindowIcon(appIcon);

    // Uniform cross-platform style paired with the fixed light palette in QML.
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    qmlRegisterType<Verificador>("CopyVerifier", 1, 0, "Verificador");
    qmlRegisterType<ResultadosModelo>("CopyVerifier", 1, 0, "ModeloResultados");
    qmlRegisterSingletonInstance("CopyVerifier", 1, 0, "Sistemas",
                                 &Sistemas::instancia());
    qmlRegisterSingletonInstance("CopyVerifier", 1, 0, "AppInfo",
                                 &AppInfo::instancia());
    qmlRegisterSingletonInstance("CopyVerifier", 1, 0, "Traduccion",
                                 &Traduccion::instancia());

    QQmlApplicationEngine engine;
    // Apply the saved language before loading QML so initial text matches it.
    Traduccion::instancia().setMotor(&engine);
    Traduccion::instancia().cargarIdiomaGuardado();
    QObject::connect(&engine, &QQmlEngine::warnings, &app,
                     [](const QList<QQmlError> &errores) {
                         for (const QQmlError &error : errores)
                             QTextStream(stderr) << error.toString() << '\n';
                     });
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed,
                     &app, [](const QUrl &url) {
                         QTextStream(stderr) << "Could not create the main window: "
                                             << url.toString() << '\n';
                         QCoreApplication::exit(-1);
                     }, Qt::QueuedConnection);

    engine.loadFromModule(QStringLiteral("CopyVerifier"), QStringLiteral("Main"));

    return app.exec();
}
