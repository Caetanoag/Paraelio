#include "PreferencesController.h"

#include <QLocale>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QtTest>
#include <utility>

namespace {
QJsonObject settings(bool autoplay, bool syncHistory, bool mpris, bool cacheEnabled)
{
    return {{"playback", QJsonObject{{"autoplay", autoplay}, {"sync_history_to_youtube_music", syncHistory}}},
            {"mpris", QJsonObject{{"enabled", mpris}}},
            {"cache", QJsonObject{{"enabled", cacheEnabled}}}};
}

struct Backend {
    QString command;
    QJsonObject args;
    SocketClient::Callback callback;
    int requests = 0;
    int restarts = 0;
    PreferencesController preferences{
        [this](const QString &name, const QJsonObject &payload, SocketClient::Callback complete) {
            QVERIFY(!callback);
            ++requests;
            command = name;
            args = payload;
            callback = std::move(complete);
        },
        [this] {
            ++restarts;
            preferences.setConnection(false);
            return true;
        }};

    void respond(const SocketClient::Reply &reply)
    {
        QVERIFY(callback);
        std::exchange(callback, {})(reply);
    }

    void returnSettings(bool autoplay, bool syncHistory, bool mpris, bool cacheEnabled = true,
                        int cachedFiles = 0, int cachedBytes = 0)
    {
        QCOMPARE(command, QString("config_get"));
        respond({SocketClient::Reply::None,
                 QJsonObject{{"settings", settings(autoplay, syncHistory, mpris, cacheEnabled)}}, {}});
        returnCacheUsage(cachedFiles, cachedBytes);
    }

    void returnCacheUsage(int files, int bytes)
    {
        QCOMPARE(command, QString("cache_status"));
        QVERIFY(args.isEmpty());
        respond({SocketClient::Reply::None, QJsonObject{{"file_count", files}, {"total_bytes", bytes}}, {}});
    }

    void returnSaved()
    {
        QCOMPARE(command, QString("config_update"));
        respond({SocketClient::Reply::None, QJsonObject{{"restart_required", true}}, {}});
    }
};

QQuickItem *findControl(QObject *dialog, const QString &text)
{
    for (auto *item : dialog->findChildren<QQuickItem *>()) {
        if (item->property("text").toString() == text && item->metaObject()->indexOfSignal("clicked()") != -1)
            return item;
    }
    return nullptr;
}
}

class PreferencesTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QQuickStyle::setStyle("Basic");
    }

    void loadsValuesAndRejectsInvalidReply()
    {
        Backend backend;
        auto &prefs = backend.preferences;
        prefs.setConnection(true, false, "external");
        prefs.load();
        QVERIFY(prefs.busy());
        backend.respond({SocketClient::Reply::None, QJsonObject{{"settings", QJsonObject{}}}, {}});
        QVERIFY(!prefs.loaded());
        QVERIFY(!prefs.message().isEmpty());
        backend.returnCacheUsage(0, 0);
        prefs.save(true, true, true, true);
        QCOMPARE(backend.requests, 2);

        prefs.load();
        backend.returnSettings(true, false, true);
        QVERIFY(prefs.loaded());
        QVERIFY(prefs.autoplay());
        QVERIFY(!prefs.syncHistory());
        QVERIFY(prefs.mpris());
    }

    void savesOnlyChangedValuesAndPreservesExternalService()
    {
        Backend backend;
        auto &prefs = backend.preferences;
        prefs.setConnection(true, false, "external");
        prefs.load();
        backend.returnSettings(true, true, true);
        prefs.save(true, true, true, true);
        QCOMPARE(backend.requests, 2);

        prefs.save(true, false, false, true);
        const QJsonObject expected{{"settings", QJsonObject{
            {"playback", QJsonObject{{"sync_history_to_youtube_music", false}}},
            {"mpris", QJsonObject{{"enabled", false}}}}}};
        QCOMPARE(backend.args, expected);
        backend.returnSaved();
        QVERIFY(!prefs.syncHistory());
        QVERIFY(!prefs.mpris());
        QVERIFY(prefs.restartRequired());
        QVERIFY(prefs.message().contains("serviço externo"));
        prefs.restartBackend();
        QCOMPARE(backend.restarts, 0);
    }

    void savesOnlyTheCacheOptionUsingTheExistingRestartContract()
    {
        Backend backend;
        auto &prefs = backend.preferences;
        prefs.setConnection(true, false, "external");
        prefs.load();
        backend.returnSettings(true, false, true);
        QVERIFY(prefs.cacheEnabled());

        prefs.save(true, false, true, false);
        const QJsonObject expected{{"settings", QJsonObject{{"cache", QJsonObject{{"enabled", false}}}}}};
        QCOMPARE(backend.args, expected);
        backend.returnSaved();
        QVERIFY(!prefs.cacheEnabled());
        QVERIFY(prefs.restartRequired());
        QVERIFY(prefs.message().contains("serviço externo"));
    }

    void reportsSaveRejectionAndReadsBackLostReply()
    {
        Backend backend;
        auto &prefs = backend.preferences;
        prefs.setConnection(true, true, "owned");
        prefs.load();
        backend.returnSettings(true, true, true);
        prefs.save(false, true, true, true);
        backend.respond({SocketClient::Reply::Backend, {}, "private backend diagnostic"});
        QVERIFY(prefs.autoplay());
        QVERIFY(prefs.loaded());
        QVERIFY(!prefs.restartRequired());
        QVERIFY(!prefs.message().contains("private backend diagnostic"));
        QVERIFY(!prefs.message().isEmpty());

        prefs.save(false, true, true, true);
        backend.respond({SocketClient::Reply::Transport, {}, {}});
        QVERIFY(prefs.busy());
        prefs.save(false, true, true, true);
        QCOMPARE(backend.requests, 5);
        backend.returnSettings(false, true, true);
        QVERIFY(!prefs.autoplay());
        QVERIFY(prefs.restartRequired());
    }

    void checksNewOwnedInstanceAndSavedValues_data()
    {
        QTest::addColumn<bool>("managed");
        QTest::addColumn<QString>("instance");
        QTest::addColumn<bool>("autoplay");
        QTest::addColumn<bool>("applied");
        QTest::addColumn<bool>("cacheEnabled");
        QTest::newRow("matching") << true << QString("replacement") << false << true << false;
        QTest::newRow("different-settings") << true << QString("replacement") << true << false << false;
        QTest::newRow("different-cache-setting") << true << QString("replacement") << false << false << true;
        QTest::newRow("same-instance") << true << QString("owned") << false << false << false;
        QTest::newRow("external-takeover") << false << QString("external") << false << false << false;
    }

    void checksNewOwnedInstanceAndSavedValues()
    {
        QFETCH(bool, managed);
        QFETCH(QString, instance);
        QFETCH(bool, autoplay);
        QFETCH(bool, applied);
        QFETCH(bool, cacheEnabled);
        Backend backend;
        auto &prefs = backend.preferences;
        prefs.setConnection(true, true, "owned");
        prefs.load();
        backend.returnSettings(true, true, true);
        prefs.save(false, true, true, false);
        backend.returnSaved();
        prefs.restartBackend();
        QCOMPARE(backend.restarts, 1);
        QVERIFY(prefs.busy());
        QVERIFY(!prefs.connected());
        prefs.setConnection(true, managed, instance);
        QVERIFY(prefs.busy());
        backend.returnSettings(autoplay, true, true, cacheEnabled);
        QVERIFY(prefs.connected());
        QVERIFY(prefs.loaded());
        QVERIFY(!prefs.busy());
        QCOMPARE(prefs.restartRequired(), !applied);
    }

    void dialogKeepsEditsOnRejectionAndOffersManagedRestartAfterSave()
    {
        Backend backend;
        auto &prefs = backend.preferences;
        prefs.setConnection(true, true, "owned");
        QQmlEngine::setObjectOwnership(&prefs, QQmlEngine::CppOwnership);
        QQmlApplicationEngine engine;
        engine.setInitialProperties({{"preferences", QVariant::fromValue(&prefs)}});
        engine.loadFromModule("PreferencesTestUi", "PreferencesDialogWindow");
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *dialog = engine.rootObjects().first()->findChild<QObject *>("preferencesDialog");
        QVERIFY(dialog);
        QTRY_VERIFY(dialog->property("opened").toBool());

        backend.returnSettings(true, true, true);
        auto *autoplay = findControl(dialog, QStringLiteral("Recomendações ao fim da fila"));
        auto *save = findControl(dialog, QStringLiteral("Salvar"));
        auto *restart = findControl(dialog, QStringLiteral("Reiniciar e aplicar"));
        QVERIFY(autoplay && save && restart);
        QVERIFY(autoplay->property("checked").toBool());
        QVERIFY(!save->isEnabled());
        QVERIFY(!restart->isVisible());

        QVERIFY(autoplay->setProperty("checked", false));
        QVERIFY(save->isEnabled());
        QVERIFY(QMetaObject::invokeMethod(save, "clicked"));
        backend.respond({SocketClient::Reply::Backend, {}, "write denied"});
        QVERIFY(!autoplay->property("checked").toBool());
        QVERIFY(save->isEnabled());
        QVERIFY(!restart->isVisible());

        QVERIFY(QMetaObject::invokeMethod(save, "clicked"));
        backend.returnSaved();
        QVERIFY(!save->isEnabled());
        QVERIFY(restart->isVisible() && restart->isEnabled());
        const auto content = dialog->property("contentItem").value<QQuickItem *>();
        QVERIFY(content);
        QTRY_VERIFY(restart->mapToItem(content, QPointF(restart->width(), 0)).x() <= content->width());
        QVERIFY(QMetaObject::invokeMethod(restart, "clicked"));
        QCOMPARE(backend.restarts, 1);
    }
};

QTEST_MAIN(PreferencesTest)
#include "PreferencesTest.moc"
