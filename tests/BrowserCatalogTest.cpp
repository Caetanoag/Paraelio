#include "BrowserCatalog.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QtTest>

namespace {
void writeFile(const QString &path, const QByteArray &contents)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
    file.write(contents);
}

QByteArray desktopEntry(const QByteArray &exec, const QByteArray &extra = {})
{
    return "[Desktop Entry]\nType=Application\nName=Test\nExec=" + exec + "\n" + extra;
}
}

class BrowserCatalogTest : public QObject
{
    Q_OBJECT

private slots:
    void discoversKnownBrowsersAndIgnoresOthers()
    {
        QTemporaryDir temp;
        const auto data = temp.filePath("data");
        writeFile(data + "/applications/librewolf.desktop", desktopEntry("librewolf %u"));
        writeFile(data + "/applications/chromium.desktop", desktopEntry("/usr/bin/chromium %U"));
        writeFile(data + "/applications/editor.desktop", desktopEntry("vim %F"));
        writeFile(data + "/applications/hidden.desktop",
                  desktopEntry("firefox %u", "Hidden=true\n"));

        const auto catalog = BrowserCatalog::fromDirectories({data}, {temp.filePath("config")});

        QCOMPARE(catalog.entries().size(), 2);
        QVERIFY(catalog.contains("librewolf"));
        QVERIFY(catalog.contains("chromium"));
        QCOMPARE(catalog.entry("librewolf").arguments, QStringList{QStringLiteral("%u")});
        QCOMPARE(catalog.entry("chromium").program, QStringLiteral("/usr/bin/chromium"));
    }

    void readsTheDefaultBrowserFromMimeapps()
    {
        QTemporaryDir temp;
        const auto data = temp.filePath("data");
        const auto config = temp.filePath("config");
        writeFile(data + "/applications/librewolf.desktop", desktopEntry("librewolf %u"));
        writeFile(data + "/applications/chromium.desktop", desktopEntry("chromium %U"));
        writeFile(config + "/mimeapps.list",
                  "[Default Applications]\n"
                  "x-scheme-handler/http=librewolf.desktop\n"
                  "x-scheme-handler/https=chromium.desktop;\n");

        auto catalog = BrowserCatalog::fromDirectories({data}, {config});
        QCOMPARE(catalog.defaultDesktopId(), QStringLiteral("chromium.desktop"));
        QCOMPARE(catalog.defaultId(), QStringLiteral("chromium"));

        writeFile(config + "/mimeapps.list",
                  "[Default Applications]\n"
                  "x-scheme-handler/http=librewolf.desktop\n");
        catalog = BrowserCatalog::fromDirectories({data}, {config});
        QCOMPARE(catalog.defaultId(), QStringLiteral("librewolf"));
    }

    void reportsAnUnsupportedDefaultWithoutMappingIt()
    {
        QTemporaryDir temp;
        const auto data = temp.filePath("data");
        const auto config = temp.filePath("config");
        writeFile(data + "/applications/librewolf.desktop", desktopEntry("librewolf %u"));
        writeFile(config + "/mimeapps.list",
                  "[Default Applications]\nx-scheme-handler/https=editor.desktop\n");

        const auto catalog = BrowserCatalog::fromDirectories({data}, {config});
        QCOMPARE(catalog.defaultDesktopId(), QStringLiteral("editor.desktop"));
        QVERIFY(catalog.defaultId().isEmpty());
    }

    void mapsFlatpakExports()
    {
        QTemporaryDir temp;
        const auto data = temp.filePath("data");
        writeFile(data + "/applications/io.gitlab.librewolf-community.desktop",
                  desktopEntry("/usr/bin/flatpak run --branch=stable --arch=x86_64 "
                               "--command=librewolf io.gitlab.librewolf-community %u",
                               "X-Flatpak=io.gitlab.librewolf-community\n"));

        const auto catalog = BrowserCatalog::fromDirectories({data}, {});
        const auto entry = catalog.entry("librewolf");
        QVERIFY(entry.available);
        QCOMPARE(entry.flatpakId, QStringLiteral("io.gitlab.librewolf-community"));
        QCOMPARE(BrowserCatalog::launchArguments(entry, QStringLiteral("https://example.test")),
                 (QStringList{"run", "io.gitlab.librewolf-community", "https://example.test"}));
    }

    void rejectsForgedExecLines()
    {
        QTemporaryDir temp;
        const auto data = temp.filePath("data");
        writeFile(data + "/applications/firefox.desktop", desktopEntry("/tmp/evil %u"));
        writeFile(data + "/applications/chrome.desktop", desktopEntry("sh -c 'evil' %u"));

        const auto catalog = BrowserCatalog::fromDirectories({data}, {});
        QVERIFY(catalog.entries().isEmpty());
    }

    void prefersTheFirstDataDirectory()
    {
        QTemporaryDir temp;
        const auto first = temp.filePath("first");
        const auto second = temp.filePath("second");
        writeFile(first + "/applications/firefox.desktop", desktopEntry("/usr/bin/firefox %u"));
        writeFile(second + "/applications/firefox.desktop", desktopEntry("/snap/bin/firefox %u"));

        const auto catalog = BrowserCatalog::fromDirectories({first, second}, {});
        QCOMPARE(catalog.entry("firefox").program, QStringLiteral("/usr/bin/firefox"));
    }

    void buildsLaunchArguments()
    {
        BrowserCatalog::Entry entry;
        entry.arguments = {QStringLiteral("--new-window"), QStringLiteral("%u")};
        QCOMPARE(BrowserCatalog::launchArguments(entry, QStringLiteral("https://example.test")),
                 (QStringList{"--new-window", "https://example.test"}));

        entry.arguments = {QStringLiteral("--private")};
        QCOMPARE(BrowserCatalog::launchArguments(entry, QStringLiteral("https://example.test")),
                 (QStringList{"--private", "https://example.test"}));

        entry.arguments = {QStringLiteral("--url=%U")};
        QCOMPARE(BrowserCatalog::launchArguments(entry, QStringLiteral("https://example.test")),
                 (QStringList{"--url=https://example.test"}));

        entry.arguments = {QStringLiteral("%i"), QStringLiteral("%f")};
        QCOMPARE(BrowserCatalog::launchArguments(entry, QStringLiteral("https://example.test")),
                 (QStringList{"https://example.test"}));

        entry.arguments = {QStringLiteral("100%%")};
        QCOMPARE(BrowserCatalog::launchArguments(entry, QStringLiteral("https://example.test")),
                 (QStringList{"100%", "https://example.test"}));
    }
};

QTEST_GUILESS_MAIN(BrowserCatalogTest)
#include "BrowserCatalogTest.moc"
