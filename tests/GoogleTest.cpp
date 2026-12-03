#include "GoogleController.h"

#include <QDir>
#include <QJsonArray>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QtTest>
#include <utility>

namespace {
SocketClient::Reply result(const QJsonObject &value)
{
    return {SocketClient::Reply::None, value, {}};
}

QJsonObject status(const QString &state, int generation = 0)
{
    return {{"state", state}, {"generation", generation}, {"attempt_id", "attempt"}};
}

QJsonObject playlists(const QString &id, const QString &title, const QString &next = {})
{
    return {{"items", QJsonArray{QJsonObject{{"id", id}, {"title", title}}}},
            {"next_page_token", next}};
}

QString consentUrl()
{
    return "https://accounts.google.com/o/oauth2/v2/auth"
           "?redirect_uri=http%3A%2F%2F127.0.0.1%3A43210%2F&state=attempt";
}
}

class GoogleTest final : public QObject
{
    Q_OBJECT

private slots:
    void connectCancelBrowseAndDisconnect()
    {
        QString state = "disconnected";
        int generation = 0;
        QList<QUrl> opened;
        QStringList operations;
        GoogleController controller([&](const QString &command, const QJsonObject &args, SocketClient::Callback done) {
            operations.append(command);
            if (command == "google_start") {
                state = "awaiting_browser";
                auto reply = status(state, generation);
                reply.insert("authorization_url", consentUrl());
                done(result(reply));
            } else if (command == "google_cancel") {
                QCOMPARE(args.value("attempt_id").toString(), "attempt");
                state = "cancelled";
                done(result(status(state, generation)));
            } else if (command == "google_disconnect") {
                state = "disconnected";
                auto reply = status(state, ++generation);
                reply.insert("revoked", false);
                done(result(reply));
            } else if (command == "google_playlists") {
                done(result(args.value("page_token") == "next"
                    ? playlists("second", "Second") : playlists("first", "First", "next")));
            } else if (command == "google_playlist_items") {
                QCOMPARE(args.value("playlist_id").toString(), "first");
                done(result(playlists("item", "Example item")));
            } else {
                done(result(status(state, generation)));
            }
        }, [&](const QUrl &url) {
            opened.append(url);
            return true;
        });

        controller.setVisible(true);
        controller.setConnected(true);
        controller.connectAccount();
        QCOMPARE(opened.size(), 1);
        QCOMPARE(opened.constFirst().host(), "accounts.google.com");
        QCOMPARE(controller.state(), "awaiting_browser");

        state = "denied";
        controller.refresh();
        QCOMPARE(controller.state(), "denied");
        controller.connectAccount();
        controller.cancel();
        QCOMPARE(controller.state(), "cancelled");
        controller.connectAccount();

        state = "connected";
        ++generation;
        controller.refresh();
        QCOMPARE(controller.entries().size(), 1);
        QVERIFY(controller.hasMore());
        controller.loadMore();
        QCOMPARE(controller.entries().size(), 2);
        QVERIFY(!controller.hasMore());
        controller.openPlaylist("first", "First");
        QCOMPARE(controller.selection(), "First");
        QCOMPARE(controller.entries().constFirst().toMap().value("title").toString(), "Example item");
        controller.back();
        QCOMPARE(controller.entries().size(), 2);

        controller.disconnectAccount();
        QCOMPARE(controller.state(), "disconnected");
        QVERIFY(controller.entries().isEmpty());
        QVERIFY(!controller.error().isEmpty());
        QVERIFY(operations.contains("google_disconnect"));
    }

    void reconnectIgnoresOldPageAndShowsUnsupportedBackend()
    {
        QList<SocketClient::Callback> pending;
        bool legacy = false;
        GoogleController controller([&](const QString &command, const QJsonObject &, SocketClient::Callback done) {
            if (command == "google_playlists") {
                pending.append(std::move(done));
            } else if (legacy) {
                done({SocketClient::Reply::Backend, {}, "unknown command: google_status"});
            } else {
                done(result(status("connected")));
            }
        }, [](const QUrl &) { return false; });
        controller.setVisible(true);
        controller.setConnected(true);
        QCOMPARE(pending.size(), 1);
        legacy = true;
        controller.setConnected(false);
        controller.setConnected(true);
        QCOMPARE(controller.state(), "unsupported");
        pending.constFirst()(result(playlists("stale", "Old session")));
        QVERIFY(controller.entries().isEmpty());
        QCOMPARE(controller.state(), "unsupported");
    }

    void rejectsNonLoopbackConsentRedirect()
    {
        QString state = "disconnected";
        bool opened = false;
        GoogleController controller([&](const QString &command, const QJsonObject &, SocketClient::Callback done) {
            if (command == "google_start") {
                state = "awaiting_browser";
                auto reply = status(state);
                reply.insert("authorization_url", "https://accounts.google.com/o/oauth2/v2/auth?redirect_uri=https://example.com/");
                done(result(reply));
            } else {
                done(result(status(state)));
            }
        }, [&](const QUrl &) {
            opened = true;
            return true;
        });
        controller.setVisible(true);
        controller.setConnected(true);
        controller.connectAccount();
        QVERIFY(!opened);
        QVERIFY(!controller.error().isEmpty());
    }

    void rendersConsentStatusAndPlaylists()
    {
        bool granted = false;
        GoogleController controller([&](const QString &command, const QJsonObject &, SocketClient::Callback done) {
            if (command == "google_playlists")
                done(result({{"items", QJsonArray{
                    QJsonObject{{"id", "first"}, {"title", "Morning listening"}},
                    QJsonObject{{"id", "second"}, {"title", "Live sessions"}},
                    QJsonObject{{"id", "third"}, {"title", "Instrumental"}}
                }}}));
            else
                done(result(status(granted ? "connected" : "awaiting_browser", granted ? 1 : 0)));
        }, [](const QUrl &) { return true; });
        controller.setConnected(true);
        QQmlApplicationEngine engine;
        engine.setInitialProperties({{"controller", QVariant::fromValue(&controller)}});
        engine.loadFromModule("GoogleTestUi", "GoogleWindow");
        QVERIFY(!engine.rootObjects().isEmpty());
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QTRY_COMPARE(controller.state(), "awaiting_browser");
        const auto waiting = window->grabWindow();
        QVERIFY(!waiting.isNull());

        granted = true;
        controller.refresh();
        QCOMPARE(controller.entries().size(), 3);
        const auto browsing = window->grabWindow();
        QVERIFY(!browsing.isNull());
        QVERIFY(waiting != browsing);
        const auto screenshots = qEnvironmentVariable("QUICKMUSIC_GOOGLE_SCREENSHOTS");
        if (!screenshots.isEmpty()) {
            const QDir output(screenshots);
            QVERIFY(waiting.save(output.filePath("google-consent.png")));
            QVERIFY(browsing.save(output.filePath("google-playlists.png")));
        }
    }
};

QTEST_MAIN(GoogleTest)
#include "GoogleTest.moc"
