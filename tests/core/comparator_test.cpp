#include "comparador.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QtTest>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

namespace {

void writeFile(const QString& path, const QByteArray& data) {
    QFileInfo info(path);
    QDir().mkpath(info.absolutePath());
    QFile file(path);
    QVERIFY2(file.open(QIODevice::WriteOnly), qPrintable(path));
    QCOMPARE(file.write(data), data.size());
    file.close();
}

void markHidden(const QString& path) {
#ifdef Q_OS_WIN
    // On Windows, a leading dot alone does not hide a file: the Hidden
    // attribute must be set for QDir::Hidden filtering to apply.
    SetFileAttributesW(QFileInfo(path).absoluteFilePath().toStdWString().c_str(),
                       FILE_ATTRIBUTE_HIDDEN);
#else
    Q_UNUSED(path);
#endif
}

class CurrentDirGuard {
public:
    CurrentDirGuard()
        : m_previous(QDir::currentPath()) {}
    ~CurrentDirGuard() { QDir::setCurrent(m_previous); }

private:
    QString m_previous;
};

} // namespace

class ComparatorTest : public QObject {
    Q_OBJECT

private slots:
    void identicalFoldersHaveNoIssues() {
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

    void detectsMissingExtraSizeEmptyAndContent() {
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

    void excludesHiddenFilesWhenRequested() {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const QString src = temp.path() + QStringLiteral("/src");
        const QString dst = temp.path() + QStringLiteral("/dst");

        writeFile(src + QStringLiteral("/visible.txt"), "ok");
        writeFile(dst + QStringLiteral("/visible.txt"), "ok");
        const QString hidden = src + QStringLiteral("/.hidden");
        writeFile(hidden, "secret");
        markHidden(hidden);

        const InformeComparacion included =
            compararCarpetas(src, dst, {false, false}, nullptr, nullptr);
        QCOMPARE(included.faltan, 1);

        const InformeComparacion excluded =
            compararCarpetas(src, dst, {false, true}, nullptr, nullptr);
        QVERIFY(!excluded.hayProblemas());
        QCOMPARE(excluded.correctos, 1);
    }

    void reportsErrorForMissingOrigin() {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const QString dst = temp.path() + QStringLiteral("/dst");
        writeFile(dst + QStringLiteral("/a.txt"), "data");

        const InformeComparacion report = compararCarpetas(
            temp.path() + QStringLiteral("/nonexistent"), dst, {}, nullptr, nullptr);
        QVERIFY(!report.error.isEmpty());
    }

    void reportsErrorForMissingTarget() {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const QString src = temp.path() + QStringLiteral("/src");
        writeFile(src + QStringLiteral("/a.txt"), "data");

        const InformeComparacion report = compararCarpetas(
            src, temp.path() + QStringLiteral("/nonexistent"), {}, nullptr, nullptr);
        QVERIFY(!report.error.isEmpty());
        QCOMPARE(report.totalOrigen, 0);
    }

    void reportsErrorWhenBothFoldersAreEmpty() {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        QDir().mkpath(temp.path() + QStringLiteral("/src"));
        QDir().mkpath(temp.path() + QStringLiteral("/dst"));

        const InformeComparacion report =
            compararCarpetas(temp.path() + QStringLiteral("/src"),
                             temp.path() + QStringLiteral("/dst"), {}, nullptr, nullptr);
        QVERIFY(!report.error.isEmpty());
        QVERIFY(!report.hayProblemas());
    }

    void stopsWhenCancelled() {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        const QString src = temp.path() + QStringLiteral("/src");
        const QString dst = temp.path() + QStringLiteral("/dst");
        for (int i = 0; i < 64; ++i) {
            const QString name = QStringLiteral("/file%1.txt").arg(i);
            writeFile(src + name, "data");
            writeFile(dst + name, "data");
        }

        int calls = 0;
        const InformeComparacion report =
            compararCarpetas(src, dst, {}, nullptr, [&calls]() { return ++calls > 4; });
        QVERIFY(report.cancelado);
        QVERIFY(report.error.isEmpty());
        QVERIFY(calls > 4);
        QCOMPARE(report.totalOrigen, 0);
    }

    void relativeFolderPathsProduceComparableKeys() {
        QTemporaryDir temp;
        QVERIFY(temp.isValid());
        writeFile(temp.path() + QStringLiteral("/src/sub/a.txt"), "data");
        writeFile(temp.path() + QStringLiteral("/dst/sub/a.txt"), "data");

        CurrentDirGuard guard;
        QVERIFY(QDir::setCurrent(temp.path()));

        const InformeComparacion report =
            compararCarpetas(QStringLiteral("src"), QStringLiteral("dst"), {}, nullptr, nullptr);
        QVERIFY(report.error.isEmpty());
        QVERIFY(!report.hayProblemas());
        QCOMPARE(report.correctos, 1);
        QCOMPARE(report.items.first().ruta, QStringLiteral("sub/a.txt"));
    }
};

QTEST_MAIN(ComparatorTest)
#include "comparator_test.moc"
