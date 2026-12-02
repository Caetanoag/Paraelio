#include "PlayerController.h"

#include <QJsonDocument>
#include <QLocalServer>
#include <QLocalSocket>
#include <QTemporaryDir>
#include <QtTest>

namespace {
QJsonObject success(const QJsonValue &data)
{
    return {{"ok", true}, {"data", data}};
}

class DiscoveryServer
{
public:
    DiscoveryServer()
    {
        QObject::connect(&server, &QLocalServer::newConnection, &server, [this] {
            while (auto *socket = server.nextPendingConnection()) {
                QObject::connect(socket, &QLocalSocket::disconnected, socket, &QObject::deleteLater);
                QObject::connect(socket, &QLocalSocket::readyRead, socket,
                                 [this, socket] { receive(socket); });
                receive(socket);
            }
        });
    }

    QLocalServer server;
    QJsonObject home = success(QJsonArray{});
    QJsonObject radio = success(QJsonArray{});
    QJsonArray tracks{QJsonObject{{"video_id", "old"}}};
    QStringList playbackCommands;
    QString radioSeed;

private:
    void receive(QLocalSocket *socket)
    {
        if (!socket->canReadLine())
            return;
        const auto request = QJsonDocument::fromJson(socket->readLine()).object();
        const auto command = request.value("command").toString();
        const auto args = request.value("args").toObject();
        QJsonObject response;
        if (command == "events") {
            if (args.contains("instance"))
                return;
            response = success(QJsonObject{{"instance", "test"}, {"revision", 0}});
        } else if (command == "status") {
            response = success(QJsonObject{{"is_playing", false}, {"queue_length", tracks.size()}});
        } else if (command == "queue") {
            QJsonArray ids;
            for (qsizetype index = 0; index < tracks.size(); ++index)
                ids.append(index);
            response = success(QJsonObject{{"instance", "test"}, {"tracks", tracks}, {"entry_ids", ids}});
        } else if (command == "auth_status") {
            response = success(QJsonObject{{"configured", true}});
        } else if (command == "home") {
            response = home;
        } else if (command == "radio") {
            radioSeed = args.value("video_id").toString();
            response = radio;
        } else if (command == "queue_set" || command == "queue_extend" || command == "play") {
            playbackCommands.append(command);
            if (command == "queue_set")
                tracks = args.value("tracks").toArray();
            response = {{"ok", true}};
        } else {
            response = {{"ok", false}, {"error", "unexpected command"}};
        }
        socket->write(QJsonDocument(response).toJson(QJsonDocument::Compact) + '\n');
        socket->disconnectFromServer();
    }
};
}

class DiscoveryTest : public QObject
{
    Q_OBJECT

private slots:
    void homeShowsSupportedItemsAndDistinguishesEmptyFromError()
    {
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto path = directory.filePath("backend.sock");
        DiscoveryServer backend;
        QVERIFY2(backend.server.listen(path), qPrintable(backend.server.errorString()));
        const QJsonArray items{
            QJsonObject{{"title", "Song"}, {"videoId", "seed"}},
            QJsonObject{{"title", "Album"}, {"browseId", "MPREb_album"}},
            QJsonObject{{"title", "Artist"}, {"browseId", "UCartist"}},
            QJsonObject{{"title", "Mix"}, {"playlistId", "PLmix"}},
            QJsonObject{{"title", "Unsupported"}, {"browseId", "OTHER"}},
        };
        backend.home = success(QJsonArray{QJsonObject{{"title", "For you"}, {"contents", items}}});
        PlayerController player(path, {});
        player.start();
        QTRY_VERIFY(player.connected());
        player.openSection("home");
        QTRY_COMPARE(player.items().size(), 4);
        QCOMPARE(player.items().at(0).toMap().value("homeSection").toString(), QString("For you"));
        QCOMPARE(player.items().at(1).toMap().value("kind").toString(), QString("album"));
        QCOMPARE(player.items().at(2).toMap().value("kind").toString(), QString("artist"));
        QCOMPARE(player.items().at(3).toMap().value("browseId").toString(), QString("PLmix"));
        QVERIFY(!player.hasMore());

        backend.home = success(QJsonArray{});
        player.refreshBrowser();
        QTRY_VERIFY(!player.loading());
        QVERIFY(player.items().isEmpty());
        QVERIFY(player.browserError().isEmpty());

        backend.home = {{"ok", false}, {"error", "unavailable"}};
        player.refreshBrowser();
        QTRY_COMPARE(player.browserError(), QString("unavailable"));
        QVERIFY(player.items().isEmpty());
    }

    void radio_data()
    {
        QTest::addColumn<QJsonObject>("reply");
        QTest::addColumn<bool>("plays");
        QTest::newRow("success")
            << success(QJsonArray{QJsonObject{{"video_id", "seed"}}, QJsonObject{{"video_id", "next"}}})
            << true;
        QTest::newRow("empty") << success(QJsonArray{}) << false;
        QTest::newRow("error") << QJsonObject{{"ok", false}, {"error", "unavailable"}} << false;
        QTest::newRow("malformed") << success(QJsonArray{QJsonObject{{"title", "missing ID"}}}) << false;
    }

    void radio()
    {
        QFETCH(QJsonObject, reply);
        QFETCH(bool, plays);
        QTemporaryDir directory;
        QVERIFY(directory.isValid());
        const auto path = directory.filePath("backend.sock");
        DiscoveryServer backend;
        QVERIFY2(backend.server.listen(path), qPrintable(backend.server.errorString()));
        const auto originalTracks = backend.tracks;
        backend.radio = reply;
        PlayerController player(path, {});
        player.start();
        QTRY_VERIFY(player.connected());
        player.startRadio("seed");
        QTRY_VERIFY(!player.busy());
        QCOMPARE(backend.radioSeed, QString("seed"));
        if (plays) {
            QCOMPARE(backend.playbackCommands, (QStringList{"queue_set", "play"}));
            QCOMPARE(backend.tracks, reply.value("data").toArray());
        } else {
            QVERIFY(backend.playbackCommands.isEmpty());
            QCOMPARE(backend.tracks, originalTracks);
        }
    }
};

QTEST_MAIN(DiscoveryTest)
#include "DiscoveryTest.moc"
