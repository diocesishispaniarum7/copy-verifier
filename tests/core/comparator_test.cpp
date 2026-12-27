#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>

#include "comparador.h"

namespace {

void writeFile(const QString &path, const QByteArray &data)
{
    QFileInfo info(path);
    QDir().mkpath(info.absolutePath());
    QFile file(path);
    QVERIFY2(file.open(QIODevice::WriteOnly), qPrintable(path));
    QCOMPARE(file.write(data), data.size());
    file.close();
}

} // namespace

class ComparatorTest : public QObject
{
    Q_OBJECT

private slots:
    void identicalFoldersHaveNoIssues()
    {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const QString src = temp.path() + QStringLiteral("/src");
        const QString dst = temp.path() + QStringLiteral("/dst");

        writeFile(src + QStringLiteral("/a.txt"), "hello world");
        writeFile(src + QStringLiteral("/sub/b.bin"), "123456");
        writeFile(dst + QStringLiteral("/a.txt"), "hello world");
        writeFile(dst + QStringLiteral("/sub/b.bin"), "123456");

        const InformeComparacion report =
            compararCarpetas(src, dst, {true, false}, nullptr, nullptr);

        QVERIFY(report.error.isEmpty());
        QVERIFY(!report.cancelado);
        QVERIFY(!report.hayProblemas());
        QCOMPARE(report.totalOrigen, 2);
        QCOMPARE(report.totalDestino, 2);
        QCOMPARE(report.correctos, 2);
    }

    void detectsMissingExtraSizeEmptyAndContent()
    {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const QString src = temp.path() + QStringLiteral("/src");
        const QString dst = temp.path() + QStringLiteral("/dst");

        writeFile(src + QStringLiteral("/ok.txt"), "same");
        writeFile(dst + QStringLiteral("/ok.txt"), "same");

        writeFile(src + QStringLiteral("/missing.txt"), "only src");
        writeFile(dst + QStringLiteral("/extra.txt"), "only dst");

        writeFile(src + QStringLiteral("/size.txt"), "short");
        writeFile(dst + QStringLiteral("/size.txt"), "much longer");

        writeFile(src + QStringLiteral("/empty.txt"), "");
        writeFile(dst + QStringLiteral("/empty.txt"), "");

        writeFile(src + QStringLiteral("/hash.bin"), "aaaa");
        writeFile(dst + QStringLiteral("/hash.bin"), "bbbb");

        const InformeComparacion sizeOnly =
            compararCarpetas(src, dst, {false, false}, nullptr, nullptr);
        QVERIFY(sizeOnly.hayProblemas());
        QCOMPARE(sizeOnly.correctos, 2);
        QCOMPARE(sizeOnly.faltan, 1);
        QCOMPARE(sizeOnly.extras, 1);
        QCOMPARE(sizeOnly.tamanos, 1);
        QCOMPARE(sizeOnly.vacios, 1);
        QCOMPARE(sizeOnly.contenidos, 0);

        const InformeComparacion withHash =
            compararCarpetas(src, dst, {true, false}, nullptr, nullptr);
        QVERIFY(withHash.hayProblemas());
        QCOMPARE(withHash.correctos, 1);
        QCOMPARE(withHash.contenidos, 1);
    }

    void excludesHiddenFilesWhenRequested()
    {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const QString src = temp.path() + QStringLiteral("/src");
        const QString dst = temp.path() + QStringLiteral("/dst");

        writeFile(src + QStringLiteral("/visible.txt"), "ok");
        writeFile(dst + QStringLiteral("/visible.txt"), "ok");
        writeFile(src + QStringLiteral("/.hidden"), "secret");

        const InformeComparacion included =
            compararCarpetas(src, dst, {false, false}, nullptr, nullptr);
        QCOMPARE(included.faltan, 1);

        const InformeComparacion excluded =
            compararCarpetas(src, dst, {false, true}, nullptr, nullptr);
        QVERIFY(!excluded.hayProblemas());
        QCOMPARE(excluded.correctos, 1);
    }

    void reportsErrorForMissingOrigin()
    {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const QString dst = temp.path() + QStringLiteral("/dst");
        writeFile(dst + QStringLiteral("/a.txt"), "data");

        const InformeComparacion report = compararCarpetas(
            temp.path() + QStringLiteral("/nonexistent"), dst, {}, nullptr, nullptr);
        QVERIFY(!report.error.isEmpty());
    }
};

QTEST_MAIN(ComparatorTest)
#include "comparator_test.moc"
