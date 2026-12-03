#include "UpdateInstall.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QStringList>
#include <fcntl.h>
#include <sys/file.h>
#include <sys/stat.h>
#include <unistd.h>

QString updateInstallationRoot()
{
    const auto dataPath = qEnvironmentVariable("XDG_DATA_HOME");
    const auto home = QDir::isAbsolutePath(dataPath) ? dataPath : QDir::homePath() + "/.local/share";
    return QDir(home).absoluteFilePath("quickmusic-installation");
}

bool isManagedInstallation(const QString &root)
{
    if (getuid() == 0 || QFileInfo(root).canonicalFilePath() != QDir::cleanPath(root)
        || !QFileInfo(root).isWritable())
        return false;
    const QStringList directories{"", "/bin", "/bin/quickmusic-runtime"};
    const QStringList files{"/install.sh", "/bin/quickmusic", "/bin/quickmusic-runtime/muse-backend",
                           "/bin/quickmusic-runtime/LICENSE", "/LICENSE", "/ARTWORK.md",
                           "/quickmusic.desktop", "/quickmusic.png"};
    for (const auto &relative : directories) {
        const QFileInfo info(root + relative);
        if (!info.isDir() || info.isSymLink() || info.ownerId() != getuid())
            return false;
    }
    for (const auto &relative : files) {
        const QFileInfo info(root + relative);
        if (!info.isFile() || info.isSymLink() || info.ownerId() != getuid())
            return false;
    }
    QDirIterator contents(root, QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot,
                          QDirIterator::Subdirectories);
    while (contents.hasNext()) {
        const auto path = contents.next().mid(root.size());
        if (!directories.contains(path) && !files.contains(path)) {
            const auto info = contents.fileInfo();
            if (!info.isFile() || info.isSymLink() || info.ownerId() != getuid()
                || (path != "/build-info.json" && path != "/bin/quickmusic-updater"))
                return false;
        }
    }
    const QDir data(QFileInfo(root).absolutePath());
    return QFileInfo(data.filePath("applications/quickmusic.desktop")).symLinkTarget()
                == root + "/quickmusic.desktop"
        && QFileInfo(data.filePath("icons/hicolor/scalable/apps/quickmusic.png")).symLinkTarget()
                == root + "/quickmusic.png";
}

int lockUpdateInstallation(bool exclusive)
{
    const auto path = QFile::encodeName(updateInstallationRoot() + ".lock");
    const int descriptor = open(path.constData(), O_CREAT | O_CLOEXEC | O_NOFOLLOW | O_RDWR, 0600);
    if (descriptor == -1)
        return -1;
    struct stat info{};
    if (fstat(descriptor, &info) == 0 && S_ISREG(info.st_mode) && info.st_uid == getuid()
        && flock(descriptor, (exclusive ? LOCK_EX : LOCK_SH) | LOCK_NB) == 0)
        return descriptor;
    close(descriptor);
    return -1;
}
