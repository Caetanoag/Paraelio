#include "Appearance.h"

#include <QColor>
#include <QFile>
#include <QScopeGuard>
#include <QtTest>

namespace {
QByteArray palette()
{
    return R"({"special":{"background":"#102020","foreground":"#e6f0e3"},
               "colors":{"color1":"#f08483","color4":"#58a9b9"}})";
}

void writePalette(const QString &path, const QByteArray &data)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(data), data.size());
}
}

class AppearanceTest : public QObject
{
    Q_OBJECT

private slots:
    void enablesAndDisablesThePaletteAcrossLaunches()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto settings = directory.filePath("config/settings.ini");
        const auto palettePath = directory.filePath("colors.json");
        writePalette(palettePath, palette());

        Appearance initial(settings, palettePath);
        QVERIFY(!initial.usePywal());
        QVERIFY(initial.colors().isEmpty());
        initial.setUsePywal(true);
        QVERIFY(initial.usePywal());
        QVERIFY(initial.message().contains("Reabra"));
        QVERIFY(initial.colors().isEmpty());

        Appearance enabled(settings, palettePath);
        QVERIFY(enabled.usePywal());
        QCOMPARE(enabled.colors().value("background").value<QColor>(), QColor("#102020"));
        QCOMPARE(enabled.colors().value("foreground").value<QColor>(), QColor("#e6f0e3"));
        QCOMPARE(enabled.colors().value("accent").value<QColor>(), QColor("#58a9b9"));
        QVERIFY(enabled.message().isEmpty());
        enabled.setUsePywal(false);
        QVERIFY(enabled.message().contains("Reabra"));
        QCOMPARE(enabled.colors().value("background").value<QColor>(), QColor("#102020"));

        Appearance disabled(settings, palettePath);
        QVERIFY(!disabled.usePywal());
        QVERIFY(disabled.colors().isEmpty());
        QVERIFY(disabled.message().isEmpty());
    }

    void fallsBackWhenThePaletteCannotBeUsed_data()
    {
        QTest::addColumn<QByteArray>("contents");
        QTest::newRow("missing") << QByteArray{};
        QTest::newRow("malformed") << QByteArray("{");
        QTest::newRow("invalid-color") << palette().replace("#58a9b9", "#58x9b9");
        QTest::newRow("missing-color") << palette().replace("color4", "color5");
        QTest::newRow("oversized") << (palette() + QByteArray(64 * 1024, ' '));
    }

    void fallsBackWhenThePaletteCannotBeUsed()
    {
        QFETCH(QByteArray, contents);
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto settings = directory.filePath("settings.ini");
        const auto palettePath = directory.filePath("colors.json");
        if (!contents.isNull())
            writePalette(palettePath, contents);
        Appearance initial(settings, palettePath);
        initial.setUsePywal(true);
        Appearance relaunched(settings, palettePath);
        QVERIFY(relaunched.usePywal());
        QVERIFY(relaunched.colors().isEmpty());
        QVERIFY(relaunched.message().contains("indisponível"));
    }

    void honorsThePywalCacheDirectory()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto walCache = qgetenv("PYWAL_CACHE_DIR");
        const auto xdgCache = qgetenv("XDG_CACHE_HOME");
        const auto restore = qScopeGuard([&] {
            if (walCache.isNull())
                qunsetenv("PYWAL_CACHE_DIR");
            else
                qputenv("PYWAL_CACHE_DIR", walCache);
            if (xdgCache.isNull())
                qunsetenv("XDG_CACHE_HOME");
            else
                qputenv("XDG_CACHE_HOME", xdgCache);
        });
        qputenv("XDG_CACHE_HOME", directory.path().toUtf8());
        qputenv("PYWAL_CACHE_DIR", directory.filePath("custom").toUtf8());
        QCOMPARE(Appearance::defaultPalettePath(), directory.filePath("custom/colors.json"));
        qunsetenv("PYWAL_CACHE_DIR");
        QCOMPARE(Appearance::defaultPalettePath(), directory.filePath("wal/colors.json"));
        qunsetenv("XDG_CACHE_HOME");
        QCOMPARE(Appearance::defaultPalettePath(), QDir::home().filePath(".cache/wal/colors.json"));
    }

    void keepsTextReadableOnLightAndDarkPalettes_data()
    {
        QTest::addColumn<QByteArray>("background");
        QTest::addColumn<QColor>("ink");
        QTest::newRow("dark") << QByteArray("#102020") << QColor(Qt::white);
        QTest::newRow("light") << QByteArray("#f7efe1") << QColor(Qt::black);
    }

    void keepsTextReadableOnLightAndDarkPalettes()
    {
        QFETCH(QByteArray, background);
        QFETCH(QColor, ink);
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto settings = directory.filePath("settings.ini");
        const auto palettePath = directory.filePath("colors.json");
        const auto colors = palette().replace("#102020", background)
            .replace("#e6f0e3", background).replace("#58a9b9", background);
        writePalette(palettePath, colors);
        Appearance initial(settings, palettePath);
        initial.setUsePywal(true);
        Appearance relaunched(settings, palettePath);
        QCOMPARE(relaunched.colors().value("foreground").value<QColor>(), ink);
        QVERIFY(relaunched.colors().value("accent") != relaunched.colors().value("background"));
    }

    void reportsSettingsWriteFailure()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto parentFile = directory.filePath("file");
        writePalette(parentFile, "not a directory");
        Appearance appearance(parentFile + "/settings.ini", directory.filePath("colors.json"));
        appearance.setUsePywal(true);
        QVERIFY(!appearance.usePywal());
        QVERIFY(appearance.message().contains("Não foi possível salvar"));
    }
};

QTEST_GUILESS_MAIN(AppearanceTest)
#include "AppearanceTest.moc"
