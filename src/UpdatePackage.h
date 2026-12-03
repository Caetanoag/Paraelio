#pragma once

#include <QString>

constexpr qint64 MaxUpdateArchiveSize = 512 * 1024 * 1024;

bool isStableUpdateVersion(const QString &version);
bool isNewerUpdateVersion(const QString &candidate, const QString &current);
QString prepareUpdatePackage(const QString &archivePath, const QString &checksumPath,
                             const QString &version, const QString &stage);
QString stageDesktopBundle(const QString &source, const QString &destination, const QString &version);
