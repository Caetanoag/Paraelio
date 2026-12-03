#pragma once

#include <QDir>
#include <QProcessEnvironment>
#include <QStandardPaths>
#include <QTemporaryFile>
#include <cerrno>
#include <sys/stat.h>
#include <unistd.h>

inline constexpr int BackendExtractionError = 2;

inline bool setBackendExtractionEnvironment(QProcessEnvironment &environment)
{
    const auto cache = QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation);
    if (cache.isEmpty() || !QDir::isAbsolutePath(cache) || !QDir().mkpath(cache + "/quickmusic"))
        return false;

    const auto path = cache + "/quickmusic/backend-tmp";
    const auto nativePath = QFile::encodeName(path);
    if (::mkdir(nativePath.constData(), 0700) != 0 && errno != EEXIST)
        return false;

    struct stat info {};
    if (::lstat(nativePath.constData(), &info) != 0 || !S_ISDIR(info.st_mode)
        || info.st_uid != ::geteuid() || (info.st_mode & 0777) != 0700)
        return false;

    // A writable directory and free filesystem blocks alone do not rule out a user quota.
    QTemporaryFile writeCheck(path + "/.write-check-XXXXXX");
    if (!writeCheck.open() || writeCheck.write("0", 1) != 1 || !writeCheck.flush())
        return false;

    environment.insert("TMPDIR", path);
    return true;
}

inline bool backendExtractionFailed(const QByteArray &diagnostic)
{
    return diagnostic.contains("Could not create temporary directory!")
        || diagnostic.contains("Failed to create parent directory structure.")
        || diagnostic.contains("failed to open target file!")
        || diagnostic.contains("failed to write data chunk!")
        // The bootloader reports zlib's Z_ERRNO when writing unpacked data fails.
        || diagnostic.contains("decompression resulted in return code -1!");
}
