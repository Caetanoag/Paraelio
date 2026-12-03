#include "LyricsController.h"

#include <QDir>
#include <QJsonArray>
#include <QQmlApplicationEngine>
#include <QQuickWindow>
#include <QtTest>
#include <utility>

namespace {
QJsonObject identity(int generation, const QString &instance = "instance")
{
    return {
        {"instance", instance}, {"generation", generation},
        {"account_generation", 0}, {"video_id", "video"}
    };
}

QJsonObject status(const QJsonObject &playback, double position = 0, bool running = false)
{
    return {
        {"lyrics_playback", playback}, {"track", QJsonObject{{"video_id", "video"}}},
        {"position", position}, {"is_playing", running}, {"is_paused", !running}
    };
}

SocketClient::Reply timed(const QJsonObject &playback)
{
    return {SocketClient::Reply::None, QJsonObject {
        {"kind", "timed"}, {"source", "Test"}, {"playback", playback},
        {"lines", QJsonArray {
            QJsonObject{{"start_ms", 500}, {"text", "First"}},
            QJsonObject{{"start_ms", 1000}, {"text", "Second"}}
        }}
    }, {}};
}
}

class LyricsTest : public QObject
{
    Q_OBJECT

private slots:
    void clockFollowsPlaybackSamples()
    {
        qint64 now = 0;
        const auto playback = identity(1);
        int requests = 0;
        LyricsController lyrics([&](const QJsonObject &args, SocketClient::Callback done) {
            ++requests;
            QCOMPARE(args.value("playback").toObject(), playback);
            done(timed(playback));
        }, [&] { return now; });

        lyrics.updateStatus(status(playback, 0, true));
        QCOMPARE(requests, 0);
        lyrics.setVisible(true);
        QCOMPARE(requests, 1);
        QCOMPARE(lyrics.activeLine(), -1);
        now = 500;
        lyrics.updateActiveLine();
        QCOMPARE(lyrics.activeLine(), 0);

        lyrics.updateStatus(status(playback, 0.6));
        now = 1200;
        lyrics.updateActiveLine();
        QCOMPARE(lyrics.activeLine(), 0);

        lyrics.updateStatus(status(playback, 1.2, true));
        QCOMPARE(lyrics.activeLine(), 1);
        lyrics.updateStatus(status(playback, 0.3, true));
        QCOMPARE(lyrics.activeLine(), -1);
        lyrics.updateStatus(status(playback, 0.3, true));
        now = 1500;
        lyrics.updateActiveLine();
        QCOMPARE(lyrics.activeLine(), -1);

        lyrics.setVisible(false);
        QCOMPARE(lyrics.state(), "idle");
        QCOMPARE(lyrics.activeLine(), -1);
    }

    void panelRendersTimedAndPlainText()
    {
        const auto first = identity(1);
        const auto second = identity(2);
        LyricsController lyrics([&](const QJsonObject &args, SocketClient::Callback done) {
            if (args.value("playback").toObject() == first) {
                done(timed(first));
            } else {
                done({SocketClient::Reply::None, QJsonObject{
                    {"kind", "plain"}, {"source", "Test"}, {"text", "First line\nSecond line"},
                    {"playback", second}
                }, {}});
            }
        });
        lyrics.updateStatus(status(first, 1.0));

        QQmlApplicationEngine engine;
        engine.setInitialProperties({{"controller", QVariant::fromValue(&lyrics)}});
        engine.loadFromModule("LyricsTestUi", "LyricsPanelWindow");
        QVERIFY(!engine.rootObjects().isEmpty());
        auto *window = qobject_cast<QQuickWindow *>(engine.rootObjects().constFirst());
        QVERIFY(window);
        QVERIFY(QTest::qWaitForWindowExposed(window));
        QCOMPARE(lyrics.state(), "timed");
        QCOMPARE(lyrics.activeLine(), 1);
        const auto timedImage = window->grabWindow();
        QVERIFY(!timedImage.isNull());

        lyrics.updateStatus(status(second));
        QCOMPARE(lyrics.state(), "plain");
        QCOMPARE(lyrics.text(), "First line\nSecond line");
        const auto plainImage = window->grabWindow();
        QVERIFY(!plainImage.isNull());
        QVERIFY(timedImage != plainImage);
        const auto screenshotDirectory = qEnvironmentVariable("QUICKMUSIC_LYRICS_SCREENSHOTS");
        if (!screenshotDirectory.isEmpty()) {
            const QDir output(screenshotDirectory);
            QVERIFY(timedImage.save(output.filePath("quickmusic-timed-lyrics.png")));
            QVERIFY(plainImage.save(output.filePath("quickmusic-plain-lyrics.png")));
        }
    }

    void playbackIdentityGuardsLateReplies()
    {
        QList<SocketClient::Callback> requests;
        LyricsController lyrics([&](const QJsonObject &, SocketClient::Callback done) {
            requests.append(std::move(done));
        });

        const auto first = identity(1);
        const auto replay = identity(2);
        const auto restarted = identity(1, "other");
        lyrics.updateStatus(status(first));
        lyrics.setVisible(true);
        lyrics.updateStatus(status(replay));
        QCOMPARE(requests.size(), 2);
        requests.at(0)(timed(first));
        QCOMPARE(lyrics.state(), "loading");
        lyrics.updateStatus({});
        QCOMPARE(lyrics.state(), "idle");
        lyrics.updateStatus(status(restarted));
        QCOMPARE(requests.size(), 3);
        requests.at(1)(timed(replay));
        QCOMPARE(lyrics.state(), "loading");
        requests.at(2)({SocketClient::Reply::None, QJsonObject{
            {"kind", "plain"}, {"source", "Test"}, {"text", "A\nB"}, {"playback", restarted}
        }, {}});
        QCOMPARE(lyrics.state(), "plain");
        QCOMPARE(lyrics.text(), "A\nB");

        auto legacy = status({});
        legacy.remove("lyrics_playback");
        lyrics.updateStatus(legacy);
        QCOMPARE(lyrics.state(), "unsupported");
        QCOMPARE(requests.size(), 3);
    }
};

QTEST_MAIN(LyricsTest)
#include "LyricsTest.moc"
