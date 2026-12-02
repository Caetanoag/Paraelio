#include "PlaylistController.h"

#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QtTest>

namespace {
struct TestBackend {
    struct Pending {
        QString command;
        QJsonObject args;
        SocketClient::Callback callback;
    };
    QList<Pending> requests;
    PlaylistController playlists{[this](const QString &command, const QJsonObject &args, auto callback) {
        requests.append({command, args, std::move(callback)});
    }};

    TestBackend() { playlists.setAvailable(true); }

    void reply(const QJsonValue &data) { fail(SocketClient::Reply::None, {}, data); }
    void fail(SocketClient::Reply::Failure failure, const QString &error = {}, const QJsonValue &data = {})
    {
        QVERIFY(!requests.isEmpty());
        requests.takeFirst().callback({failure, data, error});
    }
};

const QVariantMap Owned{{"browseId", QStringLiteral("PLtest")}, {"owned", true}};
const QVariantMap ReadOnly{{"browseId", QStringLiteral("PLsaved")}, {"owned", false}};

QJsonArray library(const QString &title)
{
    return {QJsonObject{{"playlistId", "PLtest"}, {"title", title}, {"owned", true}}};
}

bool click(QObject *dialog, const QString &label)
{
    for (auto *item : dialog->findChildren<QQuickItem *>()) {
        if (item->isVisible() && item->isEnabled() && item->property("text").toString() == label
            && item->metaObject()->indexOfSignal("clicked()") != -1) {
            return QMetaObject::invokeMethod(item, "clicked");
        }
    }
    return false;
}
}

class PlaylistTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase() { QQuickStyle::setStyle("Basic"); }

    void createsPrivatePlaylistAndRefreshes()
    {
        TestBackend backend;
        QSignalSpy updates(&backend.playlists, &PlaylistController::libraryRefreshed);
        QVERIFY(!backend.playlists.create(" "));
        QVERIFY(backend.requests.isEmpty());
        QVERIFY(backend.playlists.create("  Saved  "));
        QCOMPARE(backend.requests.first().command, QString("playlist_create"));
        QCOMPARE(backend.requests.first().args, (QJsonObject{{"privacy", "PRIVATE"}, {"title", "Saved"}}));
        backend.reply(QJsonObject{{"playlist_id", "PLtest"}});
        QCOMPARE(backend.requests.first().command, QString("library_playlists"));
        QVERIFY(backend.requests.first().args.value("limit").isNull());
        QVERIFY(!backend.playlists.canEdit());
        backend.reply(library("Saved"));
        QCOMPARE(updates.size(), 1);
        QCOMPARE(updates.first().first().value<QJsonArray>(), library("Saved"));
        QVERIFY(backend.playlists.canEdit());
    }

    void waitsForTheLibraryToReflectRenameAndDeletion()
    {
        TestBackend backend;
        QVERIFY(backend.playlists.rename(Owned, "After"));
        QCOMPARE(backend.requests.first().command, QString("playlist_edit"));
        QCOMPARE(backend.requests.first().args,
                 (QJsonObject{{"playlist_id", "PLtest"}, {"title", "After"}}));
        backend.reply(QJsonObject{{"result", "success"}});
        backend.reply(library("Before"));
        QVERIFY(backend.playlists.needsRefresh());
        QVERIFY(!backend.playlists.remove(Owned));
        backend.playlists.refresh();
        QCOMPARE(backend.requests.first().command, QString("library_playlists"));
        backend.reply(library("After"));
        QVERIFY(backend.playlists.canEdit());

        QVERIFY(backend.playlists.remove(Owned));
        QCOMPARE(backend.requests.first().command, QString("playlist_delete"));
        QCOMPARE(backend.requests.first().args, (QJsonObject{{"playlist_id", "PLtest"}}));
        backend.reply(QJsonObject{{"result", "success"}});
        backend.reply(library("After"));
        QVERIFY(backend.playlists.needsRefresh());
        backend.playlists.refresh();
        backend.reply(QJsonArray{});
        QVERIFY(backend.playlists.canEdit());
    }

    void distinguishesReadOnlyAndRejectedOperations()
    {
        TestBackend backend;
        QVERIFY(!backend.playlists.rename(ReadOnly, "Name"));
        QVERIFY(!backend.playlists.remove(ReadOnly));
        QVERIFY(backend.requests.isEmpty());
        QVERIFY(backend.playlists.message().contains("sua conta"));

        QVERIFY(backend.playlists.rename(Owned, "Name"));
        backend.fail(SocketClient::Reply::Backend, "server_error");
        QVERIFY(backend.requests.isEmpty());
        QVERIFY(backend.playlists.canEdit());
        QVERIFY(backend.playlists.message().contains("recusou"));
    }

    void lostResponseRequiresAValidRefreshBeforeRetry_data()
    {
        QTest::addColumn<int>("failure");
        QTest::addColumn<QString>("error");
        QTest::newRow("closed-socket") << int(SocketClient::Reply::Transport) << QString();
        QTest::newRow("backend-timeout") << int(SocketClient::Reply::Backend) << QString("timeout");
        QTest::newRow("upstream-network") << int(SocketClient::Reply::Backend) << QString("network");
    }

    void lostResponseRequiresAValidRefreshBeforeRetry()
    {
        QFETCH(int, failure);
        QFETCH(QString, error);
        TestBackend backend;
        QVERIFY(backend.playlists.remove(Owned));
        backend.fail(static_cast<SocketClient::Reply::Failure>(failure), error);
        QCOMPARE(backend.requests.first().command, QString("library_playlists"));
        QVERIFY(!backend.playlists.remove(Owned));
        backend.reply(QJsonArray{QJsonObject{{"unexpected", true}}});
        QVERIFY(backend.playlists.needsRefresh());
        QVERIFY(!backend.playlists.remove(Owned));
        backend.playlists.refresh();
        QCOMPARE(backend.requests.first().command, QString("library_playlists"));
        backend.reply(library("Keep"));
        QVERIFY(backend.requests.isEmpty());
        QVERIFY(backend.playlists.canEdit());
    }

    void refreshesAfterReconnectAndIgnoresOldAccountReplies()
    {
        TestBackend backend;
        QSignalSpy updates(&backend.playlists, &PlaylistController::libraryRefreshed);
        QVERIFY(backend.playlists.remove(Owned));
        backend.playlists.setAvailable(false);
        QVERIFY(backend.playlists.needsRefresh());
        backend.playlists.setAvailable(true);
        QCOMPARE(backend.requests.size(), 2);
        QCOMPARE(backend.requests.last().command, QString("library_playlists"));
        backend.reply(QJsonObject{{"result", "success"}});
        backend.playlists.reset();
        backend.reply(library("Old account"));
        QCOMPARE(updates.size(), 0);
        QVERIFY(backend.playlists.canEdit());
    }

    void deleteDialogRequiresConfirmation()
    {
        TestBackend backend;
        QQmlEngine::setObjectOwnership(&backend.playlists, QQmlEngine::CppOwnership);
        QQmlApplicationEngine engine;
        engine.setInitialProperties({{"playlists", QVariant::fromValue(&backend.playlists)}});
        engine.loadFromModule("PlaylistTestUi", "PlaylistDialogWindow");
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *window = engine.rootObjects().first();
        auto *dialog = window->findChild<QObject *>("playlistDialog");
        QVERIFY(dialog);
        QTRY_VERIFY(dialog->property("opened").toBool());
        QVERIFY(click(dialog, QStringLiteral("Excluir…")));
        QVERIFY(click(dialog, QStringLiteral("Cancelar")));
        QVERIFY(backend.requests.isEmpty());

        QVERIFY(QMetaObject::invokeMethod(window, "managePlaylist"));
        QTRY_VERIFY(dialog->property("opened").toBool());
        QVERIFY(!click(dialog, QStringLiteral("Confirmar exclusão")));
        QVERIFY(click(dialog, QStringLiteral("Excluir…")));
        QVERIFY(click(dialog, QStringLiteral("Confirmar exclusão")));
        QCOMPARE(backend.requests.size(), 1);
        QCOMPARE(backend.requests.first().command, QString("playlist_delete"));
        QCOMPARE(backend.requests.first().args, (QJsonObject{{"playlist_id", "PLtest"}}));
    }

    void onlyOffersOwnedDestinationsAndConfirmsAddedTrack()
    {
        TestBackend backend;
        QSignalSpy refreshed(&backend.playlists, &PlaylistController::playlistRefreshed);
        backend.playlists.loadDestinations();
        QCOMPARE(backend.requests.first().command, QString("library_playlists"));
        QVERIFY(backend.requests.first().args.value("limit").isNull());
        const QJsonArray playlists{QJsonObject{{"playlistId", "PLsaved"}, {"owned", false}},
            QJsonObject{{"playlistId", "PLtest"}, {"title", "My playlist"}, {"owned", true}}};
        backend.reply(playlists);
        QCOMPARE(backend.playlists.destinations().size(), 1);
        QVERIFY(!backend.playlists.addTrack("PLsaved", "song"));
        QVERIFY(backend.playlists.addTrack("PLtest", "song"));
        QCOMPARE(backend.requests.first().command, QString("playlist_add"));
        QCOMPARE(backend.requests.first().args, (QJsonObject{
            {"playlist_id", "PLtest"}, {"video_ids", QJsonArray{"song"}}}));
        backend.playlists.clearDestinations();
        backend.reply(QJsonObject{{"result", "success"}});
        QCOMPARE(backend.requests.first().command, QString("playlist"));
        QCOMPARE(backend.requests.first().args, (QJsonObject{
            {"id", "PLtest"}, {"limit", QJsonValue::Null}}));
        backend.reply(QJsonObject{{"tracks", QJsonArray{}}});
        QVERIFY(backend.playlists.needsRefresh());
        backend.playlists.refresh();
        backend.reply(QJsonObject{{"tracks", QJsonArray{
            QJsonObject{{"videoId", "song"}, {"setVideoId", "added"}}}}});
        QVERIFY(backend.playlists.canEdit());
        QCOMPARE(refreshed.size(), 2);
    }

    void removesExactlyOneDuplicateOccurrence()
    {
        TestBackend backend;
        QSignalSpy refreshed(&backend.playlists, &PlaylistController::playlistRefreshed);
        const QVariantMap selected{{"videoId", QStringLiteral("song")},
                                   {"setVideoId", QStringLiteral("second")}};
        QVERIFY(!backend.playlists.removeTrack(ReadOnly, selected));
        QVERIFY(!backend.playlists.removeTrack(Owned, {{"videoId", QStringLiteral("song")}}));
        QVERIFY(backend.requests.isEmpty());
        QVERIFY(backend.playlists.removeTrack(Owned, selected));
        QCOMPARE(backend.requests.first().command, QString("playlist_remove"));
        QCOMPARE(backend.requests.first().args, (QJsonObject{{"playlist_id", "PLtest"},
            {"videos", QJsonArray{QJsonObject{{"videoId", "song"}, {"setVideoId", "second"}}}}}));
        backend.reply(QJsonObject{{"result", "success"}});
        const QJsonObject first{{"videoId", "song"}, {"setVideoId", "first"}};
        backend.reply(QJsonObject{{"tracks", QJsonArray{
            first, QJsonObject{{"videoId", "song"}, {"setVideoId", "second"}}}}});
        QVERIFY(backend.playlists.needsRefresh());
        backend.playlists.refresh();
        backend.reply(QJsonObject{{"tracks", QJsonArray{first}}});
        QVERIFY(backend.playlists.canEdit());
        QCOMPARE(refreshed.size(), 2);
        QCOMPARE(refreshed.last().at(1).toJsonObject().value("tracks").toArray(), QJsonArray{first});
    }

    void reloadsTheSamePlaylistAfterALostTrackReply()
    {
        TestBackend backend;
        const QVariantMap track{{"videoId", QStringLiteral("song")},
                                {"setVideoId", QStringLiteral("occurrence")}};
        QVERIFY(backend.playlists.removeTrack(Owned, track));
        backend.fail(SocketClient::Reply::Transport);
        QCOMPARE(backend.requests.first().command, QString("playlist"));
        QCOMPARE(backend.requests.first().args.value("id").toString(), QString("PLtest"));
        QVERIFY(!backend.playlists.removeTrack(Owned, track));
        backend.reply(QJsonObject{{"unrelated", QJsonArray{}}});
        QVERIFY(!backend.playlists.removeTrack(Owned, track));
        backend.playlists.refresh();
        backend.reply(QJsonObject{{"tracks", QJsonArray{}}});
        QVERIFY(backend.playlists.canEdit());
        QVERIFY(backend.requests.isEmpty());
    }
};

QTEST_MAIN(PlaylistTest)
#include "PlaylistTest.moc"
