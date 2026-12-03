#include "DownloadsController.h"

#include <QDir>
#include <QJsonArray>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QtTest>
#include <utility>

namespace {
SocketClient::Reply result(const QJsonValue &value = {})
{
    return {SocketClient::Reply::None, value, {}};
}

QJsonObject recording(const QString &state)
{
    return {
        {"id", "fixture"}, {"title", "Evening recording"}, {"artist", "Example Creator"},
        {"license", "CC0 1.0"}, {"state", state}, {"received", 524288}, {"total", 1048576},
        {"source_url", "https://commons.wikimedia.org/wiki/File:Test.ogg"}
    };
}

QJsonObject snapshot(const QJsonArray &jobs = {}, const QJsonArray &tracks = {})
{
    return {{"jobs", jobs}, {"tracks", tracks}};
}
}

class DownloadsTest : public QObject
{
    Q_OBJECT

private slots:
    void confirmationAndTransfers()
    {
        QStringList commands;
        QJsonObject current = snapshot();
        DownloadsController downloads([&](const QString &command, const QJsonObject &args, SocketClient::Callback done) {
            commands.append(command);
            if (command == "download_list") {
                done(result(current));
            } else if (command == "download_preview" && args.value("url") == "bad") {
                done({SocketClient::Reply::Backend, {}, "Unsupported source"});
            } else if (command == "download_preview") {
                done(result(recording("queued")));
            } else if (command == "download_start") {
                current = snapshot({recording("downloading")});
                done({SocketClient::Reply::Transport, {}, "Timed out"});
            } else if (command == "download_cancel") {
                current = snapshot({recording("cancelled")});
                done(result());
            } else if (command == "download_retry") {
                current = snapshot({}, {recording("complete")});
                done(result());
            } else if (command == "download_remove") {
                current = snapshot();
                done(result());
            } else {
                done(result());
            }
        });
        downloads.setConnected(true);
        QVERIFY(commands.isEmpty());
        downloads.setVisible(true);
        QCOMPARE(downloads.state(), "ready");

        downloads.previewUrl("bad");
        QCOMPARE(downloads.error(), "Unsupported source");
        QVERIFY(downloads.preview().isEmpty());

        downloads.previewUrl("valid");
        QVERIFY(!commands.contains("download_start"));
        QCOMPARE(downloads.preview().value("id"), "fixture");

        downloads.start();
        QCOMPARE(downloads.error(), "Timed out");
        QCOMPARE(downloads.jobs().at(0).toMap().value("state"), "downloading");
        downloads.cancel("fixture");
        QCOMPARE(downloads.jobs().at(0).toMap().value("state"), "cancelled");
        downloads.retry("fixture");
        QVERIFY(downloads.jobs().isEmpty());
        QCOMPARE(downloads.tracks().size(), 1);

        QSignalSpy played(&downloads, &DownloadsController::played);
        downloads.play("fixture");
        QCOMPARE(played.size(), 1);
        downloads.remove("fixture");
        QVERIFY(downloads.tracks().isEmpty());
    }

    void reconnectDiscardsStaleReplies()
    {
        QList<SocketClient::Callback> replies;
        DownloadsController downloads([&](const QString &, const QJsonObject &, SocketClient::Callback done) {
            replies.append(std::move(done));
        });
        downloads.setVisible(true);
        downloads.setConnected(true);
        downloads.setConnected(false);
        downloads.setConnected(true);
        QCOMPARE(replies.size(), 2);
        replies.at(0)(result(snapshot({}, {recording("complete")})));
        QVERIFY(downloads.tracks().isEmpty());
        replies.at(1)({SocketClient::Reply::Backend, {}, "unknown command: download_list"});
        QCOMPARE(downloads.state(), "unsupported");
        downloads.refresh();
        QCOMPARE(replies.size(), 2);
    }

    void dialogRendersTransferAndLibrary()
    {
        bool completed = false;
        DownloadsController downloads([&](const QString &, const QJsonObject &, SocketClient::Callback done) {
            done(result(completed ? snapshot({}, {recording("complete")})
                                  : snapshot({recording("downloading")})));
        });
        downloads.setConnected(true);
        QQmlApplicationEngine engine;
        engine.setInitialProperties({{"controller", QVariant::fromValue(&downloads)}});
        engine.loadFromModule("DownloadsTestUi", "DownloadsWindow");
        QVERIFY(!engine.rootObjects().isEmpty());
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QTRY_COMPARE(downloads.jobs().size(), 1);
        const auto progress = window->grabWindow();
        QVERIFY(!progress.isNull());

        completed = true;
        downloads.refresh();
        QCOMPARE(downloads.tracks().size(), 1);
        const auto library = window->grabWindow();
        QVERIFY(!library.isNull());
        QVERIFY(progress != library);
        const auto screenshots = qEnvironmentVariable("QUICKMUSIC_DOWNLOADS_SCREENSHOTS");
        if (!screenshots.isEmpty()) {
            const QDir output(screenshots);
            QVERIFY(progress.save(output.filePath("download-progress.png")));
            QVERIFY(library.save(output.filePath("offline-library.png")));
        }
    }
};

QTEST_MAIN(DownloadsTest)
#include "DownloadsTest.moc"
