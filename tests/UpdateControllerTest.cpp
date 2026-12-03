#include "UpdateController.h"
#include "UpdatePackage.h"

#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkReply>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QTimer>
#include <QtTest>
#include <cstring>
#include <utility>

namespace {
class Reply final : public QNetworkReply
{
public:
    Reply(const QNetworkRequest &request, int status, QByteArray body, QObject *parent)
        : QNetworkReply(parent), m_body(std::move(body))
    {
        setRequest(request);
        setUrl(request.url());
        setAttribute(QNetworkRequest::HttpStatusCodeAttribute, status);
        open(QIODevice::ReadOnly);
        QTimer::singleShot(0, this, [this] {
            if (isFinished())
                return;
            emit readyRead();
            setFinished(true);
            emit finished();
        });
    }

    void abort() override
    {
        if (!isFinished()) {
            setFinished(true);
            setError(OperationCanceledError, "Cancelled");
            emit finished();
        }
    }

    qint64 bytesAvailable() const override { return m_body.size() + QNetworkReply::bytesAvailable(); }

protected:
    qint64 readData(char *destination, qint64 size) override
    {
        if (m_body.isEmpty())
            return -1;
        const auto count = std::min<qint64>(size, m_body.size());
        std::memcpy(destination, m_body.constData(), count);
        m_body.remove(0, count);
        return count;
    }

private:
    QByteArray m_body;
};

class Releases final : public QNetworkAccessManager
{
public:
    QByteArray body;
    int status = 200;
    bool interruptArchive = false;
    QList<QUrl> requests;

protected:
    QNetworkReply *createRequest(Operation, const QNetworkRequest &request, QIODevice *) override
    {
        requests.append(request.url());
        if (interruptArchive && request.url().path().endsWith(".sha256"))
            return new Reply(request, 200, QByteArray(64, 'a') + "  quickmusic-1.5.0-linux-x86_64.tar.gz\n", this);
        if (interruptArchive && request.url().path().endsWith(".tar.gz"))
            return new Reply(request, 200, "short", this);
        return new Reply(request, status, body, this);
    }
};

QByteArray release(const QString &version, bool prerelease = false, bool includeAssets = true)
{
    QJsonArray assets;
    const auto prefix = "https://github.com/Caetanoag/quickmusic/releases/download/v" + version + "/";
    const auto archive = "quickmusic-" + version + "-linux-x86_64.tar.gz";
    if (includeAssets) {
        for (const auto &name : {archive, archive + ".sha256"})
            assets.append(QJsonObject{{"name", name}, {"browser_download_url", prefix + name},
                                      {"state", "uploaded"}, {"size", 150}});
    }
    return QJsonDocument(QJsonObject{{"tag_name", "v" + version}, {"prerelease", prerelease},
                                     {"draft", false}, {"assets", assets}}).toJson();
}
}

class UpdateControllerTest : public QObject
{
    Q_OBJECT

private slots:
    void numericStableVersions()
    {
        QVERIFY(isNewerUpdateVersion("1.10.0", "1.9.9"));
        QVERIFY(!isNewerUpdateVersion("1.4.0", "1.4.0"));
        QVERIFY(!isNewerUpdateVersion("1.5.0-rc1", "1.4.0"));
        QVERIFY(!isStableUpdateVersion("1.04.0"));
    }

    void checksAvailableAndCurrent()
    {
        QCoreApplication::setApplicationVersion("1.4.0");
        Releases network;
        UpdateController updates(true, &network);
        network.body = release("1.10.0");
        updates.check();
        QTRY_COMPARE(updates.state(), "available");
        QCOMPARE(updates.candidate(), "1.10.0");
        QCOMPARE(network.requests.constFirst().host(), "api.github.com");

        network.body = release("1.4.0");
        updates.check();
        QTRY_COMPARE(updates.state(), "current");
    }

    void cancellationAndInterruptedDownloadRemoveStaging()
    {
        QTemporaryDir data;
        QVERIFY(data.isValid());
        const auto previous = qgetenv("XDG_DATA_HOME");
        qputenv("XDG_DATA_HOME", data.path().toUtf8());
        Releases network;
        network.body = release("1.5.0");
        network.interruptArchive = true;
        UpdateController updates(true, &network);
        updates.check();
        QTRY_COMPARE(updates.state(), "available");
        updates.download();
        QCOMPARE(updates.state(), "downloading");
        updates.cancel();
        QCOMPARE(updates.state(), "available");
        QCOMPARE(QDir(data.path()).entryList(QDir::Hidden | QDir::NoDotAndDotDot | QDir::Dirs).size(), 0);

        updates.download();
        QTRY_COMPARE(updates.state(), "error");
        QCOMPARE(QDir(data.path()).entryList(QDir::Hidden | QDir::NoDotAndDotDot | QDir::Dirs).size(), 0);
        if (previous.isNull())
            qunsetenv("XDG_DATA_HOME");
        else
            qputenv("XDG_DATA_HOME", previous);
    }

    void showsTheAvailableRelease()
    {
        QCoreApplication::setApplicationVersion("1.4.0");
        Releases network;
        network.body = release("1.4.1");
        UpdateController updates(true, &network);
        updates.check();
        QTRY_COMPARE(updates.state(), "available");
        QQmlApplicationEngine engine;
        engine.setInitialProperties({{"controller", QVariant::fromValue(&updates)}});
        engine.loadFromModule("UpdateTestUi", "UpdateDialogWindow");
        QVERIFY(!engine.rootObjects().isEmpty());
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        const auto image = window->grabWindow();
        QVERIFY(!image.isNull());
        const auto output = qEnvironmentVariable("QUICKMUSIC_UPDATE_SCREENSHOTS");
        if (!output.isEmpty())
            QVERIFY(image.save(QDir(output).filePath("github-update.png")));
    }

    void ignoresPrereleasesAndHandlesUnavailableAssets()
    {
        QCoreApplication::setApplicationVersion("1.4.0");
        Releases network;
        UpdateController updates(true, &network);
        network.body = release("1.5.0", true);
        updates.check();
        QTRY_COMPARE(updates.state(), "error");

        network.body = release("1.5.0", false, false);
        updates.check();
        QTRY_COMPARE(updates.state(), "incompatible");

        network.status = 429;
        updates.check();
        QTRY_COMPARE(updates.state(), "rate-limited");

        network.status = 200;
        network.body = release("1.5.0");
        UpdateController manual(false, &network);
        manual.check();
        QTRY_COMPARE(manual.state(), "incompatible");
        QCOMPARE(manual.releaseUrl().host(), "github.com");
    }
};

QTEST_MAIN(UpdateControllerTest)
#include "UpdateControllerTest.moc"
