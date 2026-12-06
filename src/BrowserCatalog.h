#pragma once

#include <QString>
#include <QStringList>
#include <QVector>

// Discovers installed browsers from XDG desktop entries and the system default
// from mimeapps.list. Entries are only accepted when their executable or
// Flatpak app id matches a known browser, so a forged desktop file cannot make
// Paraelio Music run an arbitrary command.
class BrowserCatalog
{
public:
    struct Entry {
        QString id;
        QString name;
        QString desktopId;
        QString program;
        QStringList arguments;
        QString flatpakId;
        bool available = false;
    };

    BrowserCatalog() = default;

    static BrowserCatalog fromEnvironment();
    static BrowserCatalog fromDirectories(const QStringList &dataDirs,
                                          const QStringList &configDirs);

    QVector<Entry> entries() const { return m_entries; }
    Entry entry(const QString &id) const;
    bool contains(const QString &id) const;
    QString defaultDesktopId() const { return m_defaultDesktopId; }
    QString defaultId() const { return m_defaultId; }

    static QStringList staticIds();
    static QString staticName(const QString &id);
    static QStringList launchArguments(const Entry &entry, const QString &url);
    static bool launch(const Entry &entry, const QString &url);

private:
    void scan();
    void addPathEntries();
    void resolveDefault();

    QVector<Entry> m_entries;
    QStringList m_dataDirs;
    QStringList m_configDirs;
    QString m_defaultDesktopId;
    QString m_defaultId;
};
