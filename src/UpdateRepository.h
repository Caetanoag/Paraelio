#pragma once

#include <QString>
#include <QUrl>

namespace UpdateRepository {
inline QString releaseRoot()
{
    return QStringLiteral("https://github.com/Paraelio/music-player/releases/");
}

inline QUrl latestManifest()
{
    return QUrl(releaseRoot() + QStringLiteral("latest/download/update.json"));
}

inline QUrl releaseTag(const QString &tag)
{
    return QUrl(releaseRoot() + QStringLiteral("tag/") + tag);
}

inline QString archiveName(const QString &version)
{
    return QStringLiteral("paraelio-") + version + QStringLiteral("-linux-x86_64.tar.gz");
}

inline QUrl archive(const QString &tag, const QString &version)
{
    return QUrl(releaseRoot() + QStringLiteral("download/") + tag + QStringLiteral("/")
                + archiveName(version));
}

inline QUrl checksum(const QString &tag, const QString &version)
{
    return QUrl(archive(tag, version).toString() + QStringLiteral(".sha256"));
}

inline bool isAssetHost(const QString &host)
{
    return host == QStringLiteral("release-assets.githubusercontent.com")
        || host == QStringLiteral("objects.githubusercontent.com");
}

inline bool isTaggedManifest(const QUrl &url)
{
    return url.host() == QStringLiteral("github.com")
        && url.path().startsWith(QStringLiteral("/Paraelio/music-player/releases/download/v"))
        && url.path().endsWith(QStringLiteral("/update.json"))
        && !url.hasQuery();
}
}
