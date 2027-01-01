#include "resultadosmodelo.h"

#include <QAbstractItemModel>
#include <QSignalSpy>
#include <QtTest>

class ResultadosModeloTest : public QObject {
    Q_OBJECT

private slots:
    void emptyModelHasNoRows() {
        ResultadosModelo modelo;
        QCOMPARE(modelo.total(), 0);
        QCOMPARE(modelo.rowCount(), 0);
        QVERIFY(!modelo.index(0, 0).isValid());
        QVERIFY(modelo.data(QModelIndex()).isNull());
    }

    void exposesItemRolesAndRejectsInvalidIndexes() {
        ResultadosModelo modelo;
        modelo.setItems({{TipoResultado::FaltaEnDestino, QStringLiteral("a.txt"),
                          QStringLiteral("Missing in the copy")}});

        QCOMPARE(modelo.total(), 1);
        QCOMPARE(modelo.rowCount(), 1);
        QCOMPARE(modelo.data(modelo.index(0, 0), ResultadosModelo::RutaRole).toString(),
                 QStringLiteral("a.txt"));
        QCOMPARE(modelo.data(modelo.index(0, 0), ResultadosModelo::DetalleRole).toString(),
                 QStringLiteral("Missing in the copy"));
        QCOMPARE(modelo.data(modelo.index(0, 0), ResultadosModelo::TipoRole).toInt(),
                 static_cast<int>(TipoResultado::FaltaEnDestino));
        QCOMPARE(modelo.data(modelo.index(0, 0), ResultadosModelo::TextoTipoRole).toString(),
                 QStringLiteral("Missing in target"));
        QCOMPARE(modelo.data(modelo.index(0, 0), ResultadosModelo::ColorRole).toString(),
                 ResultadosModelo::color(TipoResultado::FaltaEnDestino));
        QCOMPARE(modelo.data(modelo.index(0, 0), ResultadosModelo::IconoRole).toString(),
                 ResultadosModelo::icono(TipoResultado::FaltaEnDestino));
        QCOMPARE(modelo.data(modelo.index(0, 0), ResultadosModelo::GravedadRole).toInt(), 2);

        QVERIFY(modelo.data(modelo.index(-1, 0)).isNull());
        QVERIFY(modelo.data(modelo.index(1, 0)).isNull());
        QVERIFY(modelo.data(modelo.index(0, 0), Qt::UserRole + 99).isNull());
    }

    void soloProblemasFiltersOutCorrectItemsAndEmitsSignals() {
        ResultadosModelo modelo;
        modelo.setItems({
            {TipoResultado::Correcto, QStringLiteral("ok.txt"), QStringLiteral("Same size")},
            {TipoResultado::TamanoDistinto, QStringLiteral("bad.txt"), QStringLiteral("Different")},
            {TipoResultado::ArchivoVacio, QStringLiteral("empty.txt"), QStringLiteral("0 bytes")},
        });

        QSignalSpy filterSpy(&modelo, &ResultadosModelo::soloProblemasChanged);
        QSignalSpy totalSpy(&modelo, &ResultadosModelo::totalChanged);

        QCOMPARE(modelo.rowCount(), 3);
        modelo.setSoloProblemas(true);
        QCOMPARE(modelo.rowCount(), 2);
        QCOMPARE(modelo.data(modelo.index(0, 0), ResultadosModelo::RutaRole).toString(),
                 QStringLiteral("bad.txt"));
        QCOMPARE(modelo.data(modelo.index(1, 0), ResultadosModelo::RutaRole).toString(),
                 QStringLiteral("empty.txt"));
        QCOMPARE(filterSpy.count(), 1);
        QCOMPARE(totalSpy.count(), 0);

        // Setting the same value again must not emit a spurious signal.
        modelo.setSoloProblemas(true);
        QCOMPARE(filterSpy.count(), 1);
    }

    void clearResetsRowsAndTotal() {
        ResultadosModelo modelo;
        modelo.setItems({{TipoResultado::Correcto, QStringLiteral("ok.txt"), QString()}});
        modelo.setSoloProblemas(true);
        QSignalSpy totalSpy(&modelo, &ResultadosModelo::totalChanged);

        modelo.clear();
        QCOMPARE(modelo.total(), 0);
        QCOMPARE(modelo.rowCount(), 0);
        QCOMPARE(totalSpy.count(), 1);
    }

    void roleNamesMatchQmlBindings() {
        const QHash<int, QByteArray> roles = ResultadosModelo().roleNames();
        QCOMPARE(roles.value(ResultadosModelo::RutaRole), QByteArray("ruta"));
        QCOMPARE(roles.value(ResultadosModelo::TextoTipoRole), QByteArray("textoTipo"));
        QCOMPARE(roles.value(ResultadosModelo::ColorRole), QByteArray("colorResultado"));
        QCOMPARE(roles.value(ResultadosModelo::IconoRole), QByteArray("iconoResultado"));
        QCOMPARE(roles.value(ResultadosModelo::GravedadRole), QByteArray("gravedad"));
    }
};

QTEST_MAIN(ResultadosModeloTest)
#include "resultadosmodelo_test.moc"
