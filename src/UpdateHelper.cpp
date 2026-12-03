#include "UpdateInstall.h"
#include "UpdatePackage.h"

#include <QCoreApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLockFile>
#include <QProcess>
#include <QProcessEnvironment>
#include <QTemporaryDir>
#include <QTextStream>
#include <QThread>
#include <cerrno>
#include <csignal>
#include <fcntl.h>
#include <linux/fs.h>
#include <sys/syscall.h>
#include <unistd.h>

namespace {
int fail(const QString &message)
{
    QTextStream(stderr) << message << '\n';
    return 1;
}

QString probe(const QString &executable, const QString &argument, const QString &workspace)
{
    QTemporaryDir data(workspace + "/probe-XXXXXX");
    if (!data.isValid())
        return {};
    auto environment = QProcessEnvironment::systemEnvironment();
    for (const auto *name : {"XDG_CONFIG_HOME", "XDG_DATA_HOME", "XDG_CACHE_HOME", "XDG_RUNTIME_DIR"})
        environment.insert(QLatin1String(name), data.path());
    environment.insert("QT_QPA_PLATFORM", "offscreen");
    environment.insert("QT_QUICK_BACKEND", "software");

    QProcess process;
    process.setProcessEnvironment(environment);
    process.start(executable, {argument});
    if (!process.waitForFinished(20000)) {
        process.kill();
        process.waitForFinished(3000);
        return {};
    }
    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0)
        return {};
    return QString::fromUtf8(process.readAllStandardOutput()).trimmed();
}

bool healthy(const QString &root, const QString &version, const QString &workspace)
{
    QFile file(root + "/build-info.json");
    if (!file.open(QIODevice::ReadOnly) || file.size() > 4096)
        return false;
    const auto metadata = QJsonDocument::fromJson(file.readAll()).object();
    const auto backendVersion = metadata.value("muse_backend").toObject().value("version").toString();
    return metadata.value("quickmusic").toObject().value("version").toString() == version
        && !backendVersion.isEmpty()
        && probe(root + "/bin/quickmusic", "--update-probe", workspace) == "QuickMusic " + version
        && probe(root + "/bin/quickmusic-runtime/muse-backend", "--version", workspace)
           == "muse-backend, version " + backendVersion;
}

bool exchange(const QString &first, const QString &second)
{
    const auto a = QFile::encodeName(first);
    const auto b = QFile::encodeName(second);
    return syscall(SYS_renameat2, AT_FDCWD, a.constData(), AT_FDCWD, b.constData(), RENAME_EXCHANGE) == 0;
}

bool bundleIsRunning(const QString &root)
{
    const QDir proc("/proc");
    for (const auto &entry : proc.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot)) {
        bool numeric = false;
        const auto pid = entry.fileName().toInt(&numeric);
        if (!numeric || pid == getpid() || entry.ownerId() != getuid())
            continue;
        const auto executable = QFileInfo(entry.filePath() + "/exe").symLinkTarget();
        if (executable == root + "/bin/quickmusic"
            || executable == root + "/bin/quickmusic-runtime/muse-backend")
            return true;
    }
    return false;
}

bool validWorkspace(const QString &path, const QString &root)
{
    const QFileInfo workspace(path);
    return workspace.isDir() && workspace.canonicalFilePath() == path && workspace.ownerId() == getuid()
        && workspace.absolutePath() == QFileInfo(root).absolutePath()
        && workspace.fileName().startsWith(".quickmusic-update-")
        && !(workspace.permissions() & (QFileDevice::ReadGroup | QFileDevice::WriteGroup
             | QFileDevice::ExeGroup | QFileDevice::ReadOther | QFileDevice::WriteOther | QFileDevice::ExeOther));
}

bool waitForExit(qint64 parent)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < 20000) {
        if (kill(static_cast<pid_t>(parent), 0) == -1 && errno == ESRCH)
            return true;
        QThread::msleep(100);
    }
    return false;
}

int commit(const QString &workspace, const QString &version, bool restart, const QStringList &arguments)
{
    const auto root = updateInstallationRoot();
    const auto stage = workspace + "/bundle";
    QLockFile transaction(root + ".update");
    if (!transaction.tryLock()) {
        QDir(workspace).removeRecursively();
        return fail("Another installation transaction is running.");
    }
    const int runtimeLock = lockUpdateInstallation(true);
    if (runtimeLock == -1 || bundleIsRunning(root)) {
        if (runtimeLock != -1)
            close(runtimeLock);
        QDir(workspace).removeRecursively();
        if (restart)
            QProcess::startDetached(root + "/bin/quickmusic", arguments + QStringList{"--update-result", "failed"});
        return fail("Close all QuickMusic windows before updating.");
    }

    QString outcome = "failed";
    bool preserveBackup = false;
    const auto active = probe(root + "/bin/quickmusic", "--version", workspace);
    if (isManagedInstallation(root) && active.startsWith("QuickMusic ")
        && isNewerUpdateVersion(version, active.mid(11))
        && QFileInfo(stage).canonicalFilePath() == stage && exchange(stage, root)) {
        if (healthy(root, version, workspace)) {
            outcome = "success";
        } else if (exchange(stage, root)) {
            outcome = "rollback";
        } else {
            preserveBackup = true;
        }
    }
    close(runtimeLock);

    if (restart)
        QProcess::startDetached(root + "/bin/quickmusic", arguments + QStringList{"--update-result", outcome});
    if (!preserveBackup)
        QDir(workspace).removeRecursively();
    if (outcome != "success")
        return fail(preserveBackup ? "The previous bundle remains in " + stage
                                    : "The installation was not updated.");
    return 0;
}
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    const auto args = app.arguments();
    if (args.size() < 4)
        return fail("Invalid update arguments.");
    const auto command = args.at(1);
    const auto root = updateInstallationRoot();
    const auto version = args.at(3);
    if (!isStableUpdateVersion(version) || !isManagedInstallation(root))
        return fail("This installation cannot be updated.");
    if (command == "migrate" && args.size() == 4) {
        QTemporaryDir workspace(QFileInfo(root).absolutePath() + "/.quickmusic-update-XXXXXX");
        if (!workspace.isValid())
            return fail("Cannot create the installation staging directory.");
        const auto error = stageDesktopBundle(args.at(2), workspace.filePath("bundle"), version);
        if (!error.isEmpty())
            return fail(error);
        if (!healthy(workspace.filePath("bundle"), version, workspace.path()))
            return fail("The new release failed its startup check.");
        workspace.setAutoRemove(false);
        return commit(workspace.path(), version, false, {});
    }

    const auto workspace = args.at(2);
    if (!validWorkspace(workspace, root))
        return fail("Invalid update staging directory.");
    if (command == "prepare" && args.size() == 4) {
        const auto error = prepareUpdatePackage(workspace + "/download.tar.gz", workspace + "/download.sha256",
                                                version, workspace + "/bundle");
        if (!error.isEmpty())
            return fail(error);
        return healthy(workspace + "/bundle", version, workspace) ? 0
            : fail("The new release failed its startup check.");
    }
    if (command == "commit" && args.size() >= 5) {
        bool validParent = false;
        const auto parent = args.at(4).toInt(&validParent);
        if (!validParent || parent < 2 || !waitForExit(parent)) {
            QDir(workspace).removeRecursively();
            return fail("QuickMusic did not stop in time.");
        }
        return commit(workspace, version, true, args.mid(5));
    }
    return fail("Invalid update arguments.");
}
