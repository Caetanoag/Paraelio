#include "AccountController.h"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickStyle>
#include <QTemporaryDir>
#include <QtTest>
#include <utility>

namespace {
BrowserCatalog makeCatalog(const QString &desktopId, const QString &exec,
                           const QString &defaultDesktop = {})
{
    QTemporaryDir temp;
    const auto data = temp.filePath("data");
    const auto config = temp.filePath("config");
    QDir().mkpath(data + "/applications");
    QFile entry(data + "/applications/" + desktopId);
    if (!entry.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return {};
    entry.write("[Desktop Entry]\nType=Application\nName=Test\nExec=" + exec.toUtf8() + "\n");
    entry.close();
    if (!defaultDesktop.isEmpty()) {
        QDir().mkpath(config);
        QFile mime(config + "/mimeapps.list");
        if (!mime.open(QIODevice::WriteOnly | QIODevice::Truncate))
            return {};
        mime.write("[Default Applications]\nx-scheme-handler/https="
                   + defaultDesktop.toUtf8() + "\n");
    }
    return BrowserCatalog::fromDirectories({data}, {config});
}

struct TestAccount {
    struct Request {
        QString command;
        QJsonObject args;
        SocketClient::Callback reply;
    };

    explicit TestAccount(BrowserCatalog catalog = BrowserCatalog::fromDirectories({}, {}))
        : catalog(std::move(catalog))
    {
    }

    BrowserCatalog catalog;
    QList<Request> requests;
    AccountController account{[this](const QString &command, const QJsonObject &args, auto callback) {
        requests.append({command, args, std::move(callback)});
    }, catalog};

    void reply(const QJsonValue &data)
    {
        requests.takeFirst().reply({SocketClient::Reply::None, data, {}});
    }

    void connect(bool configured, const QJsonArray &browsers = {})
    {
        account.setConnected(true);
        QCOMPARE(requests.first().command, QString("auth_status"));
        QJsonObject data{{"configured", configured}, {"valid", QJsonValue::Null}};
        if (!browsers.isEmpty())
            data.insert("browsers", browsers);
        reply(data);
    }

    void listAccounts()
    {
        account.findAccounts("firefox");
        QCOMPARE(requests.first().command, QString("auth_accounts"));
        reply(QJsonArray{
            QJsonObject{{"slot", 4}, {"name", "Account"}, {"handle", "@test"}, {"channel_id", "selected"}}
        });
    }
};

bool clickAction(QObject *dialog, const QString &text)
{
    for (auto *item : dialog->findChildren<QQuickItem *>()) {
        if (item->isVisible() && item->isEnabled() && item->property("text").toString() == text
            && item->metaObject()->indexOfSignal("clicked()") != -1) {
            return QMetaObject::invokeMethod(item, "clicked");
        }
    }
    return false;
}
}

class AccountTest : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        QQuickStyle::setStyle("Basic");
    }

    void signsInWithTheSelectedAccountAndSignsOut()
    {
        TestAccount backend;
        QSignalSpy changed(&backend.account, &AccountController::sessionChanged);
        backend.connect(false);
        QCOMPARE(backend.account.status(), AccountController::SignedOut);
        backend.listAccounts();
        backend.account.selectAccount(0);
        const QJsonObject expected{{"method", "browser"}, {"browser", "firefox"},
                                   {"slot", 4}, {"channel_id", "selected"}, {"replace", false}};
        QCOMPARE(backend.requests.first().command, QString("auth_setup"));
        QCOMPARE(backend.requests.first().args, expected);
        backend.reply(QJsonObject{{"configured", true}, {"valid", true}});
        QCOMPARE(backend.account.status(), AccountController::SignedIn);
        QCOMPARE(changed.size(), 1);
        QVERIFY(backend.account.accounts().isEmpty());

        backend.account.signOut();
        QCOMPARE(backend.requests.first().command, QString("auth_logout"));
        QCOMPARE(backend.requests.first().args, (QJsonObject{{"confirm", true}}));
        backend.reply(QJsonObject{{"configured", false}, {"valid", QJsonValue::Null}});
        QCOMPARE(backend.account.status(), AccountController::SignedOut);
        QCOMPARE(changed.size(), 2);
    }

    void distinguishesExpiryAndNetworkFailure()
    {
        TestAccount backend;
        backend.connect(true);
        backend.account.verify();
        QVERIFY(backend.requests.first().args.value("verify").toBool());
        backend.reply(QJsonObject{{"configured", true}, {"valid", false}, {"status", "expired"}});
        QCOMPARE(backend.account.status(), AccountController::Expired);
        QVERIFY(backend.account.canChange());

        backend.account.verify();
        backend.reply(QJsonObject{{"configured", true}, {"valid", QJsonValue::Null},
                                   {"status", "network_error"}});
        QCOMPARE(backend.account.status(), AccountController::NetworkError);
        QVERIFY(backend.account.configured());

        backend.account.verify();
        backend.reply(QJsonObject{{"configured", true}, {"valid", true}, {"status", "valid"}});
        QCOMPARE(backend.account.status(), AccountController::SignedIn);
    }

    void cancellationAndFailedSwitchPreserveThePreviousSession()
    {
        TestAccount backend;
        QSignalSpy changed(&backend.account, &AccountController::sessionChanged);
        backend.connect(true);
        backend.account.findAccounts("firefox");
        backend.account.cancelSelection();
        backend.reply(QJsonArray{QJsonObject{{"slot", 1}, {"name", "Late"}, {"channel_id", "stale"}}});
        QVERIFY(backend.account.accounts().isEmpty());
        QVERIFY(!backend.account.message().isEmpty());
        QVERIFY(backend.account.configured());

        backend.listAccounts();
        backend.account.selectAccount(0);
        QVERIFY(backend.requests.first().args.value("replace").toBool());
        backend.account.cancelSelection();
        QCOMPARE(backend.account.activity(), AccountController::Saving);
        backend.requests.takeFirst().reply({SocketClient::Reply::Backend, {}, "private upstream text"});
        QVERIFY(backend.account.configured());
        QVERIFY(!backend.account.message().contains("private upstream text"));
        QCOMPARE(backend.account.accounts().size(), 1);
        QCOMPARE(changed.size(), 0);
    }

    void lostMutationReplyForcesStatusRefreshWithoutReplay()
    {
        TestAccount backend;
        backend.connect(true);
        QSignalSpy changed(&backend.account, &AccountController::sessionChanged);
        backend.listAccounts();
        backend.account.selectAccount(0);
        backend.requests.takeFirst().reply({SocketClient::Reply::Transport, {}, {}});
        QCOMPARE(changed.size(), 1);
        QVERIFY(!backend.account.canChange());
        QCOMPARE(backend.requests.size(), 1);
        QCOMPARE(backend.requests.first().command, QString("auth_status"));
        backend.account.selectAccount(0);
        QCOMPARE(backend.requests.size(), 1);
        backend.reply(QJsonObject{{"configured", true}, {"valid", true}, {"status", "valid"}});
        QCOMPARE(backend.account.status(), AccountController::SignedIn);
        QCOMPARE(changed.size(), 2);
        QVERIFY(backend.account.accounts().isEmpty());
        QVERIFY(backend.requests.isEmpty());
    }

    void reconnectAfterPendingWriteChecksTheAuthoritativeSession()
    {
        TestAccount backend;
        backend.connect(true);
        QSignalSpy changed(&backend.account, &AccountController::sessionChanged);
        backend.account.signOut();
        backend.account.setConnected(false);
        QCOMPARE(backend.account.status(), AccountController::Offline);
        QCOMPARE(changed.size(), 1);
        backend.account.setConnected(true);
        backend.reply(QJsonObject{{"configured", false}, {"valid", QJsonValue::Null}});
        QVERIFY(!backend.account.canChange());
        QCOMPARE(backend.requests.first().command, QString("auth_status"));
        QVERIFY(backend.requests.first().args.value("verify").toBool());
        backend.reply(QJsonObject{{"configured", true}, {"valid", true}, {"status", "valid"}});
        QCOMPARE(backend.account.status(), AccountController::SignedIn);
        QCOMPARE(changed.size(), 2);
    }

    void preselectsTheSystemDefaultAndReportsAvailability()
    {
        TestAccount backend(
            makeCatalog("librewolf.desktop", "librewolf %u", "librewolf.desktop"));
        backend.connect(false, QJsonArray{"firefox", "librewolf"});

        const auto browsers = backend.account.browsers();
        QCOMPARE(browsers.size(), 2);
        QCOMPARE(browsers.at(0).toMap().value("id").toString(), QString("firefox"));
        QVERIFY(!browsers.at(0).toMap().value("available").toBool());
        QCOMPARE(browsers.at(1).toMap().value("name").toString(), QString("LibreWolf"));
        QVERIFY(browsers.at(1).toMap().value("available").toBool());
        QCOMPARE(backend.account.defaultBrowserIndex(), 1);
        QVERIFY(backend.account.browserHint().isEmpty());
    }

    void explainsAnUnsupportedSystemDefault()
    {
        TestAccount backend(makeCatalog("librewolf.desktop", "librewolf %u", "editor.desktop"));
        backend.connect(false, QJsonArray{"firefox", "librewolf"});

        QCOMPARE(backend.account.defaultBrowserIndex(), -1);
        QVERIFY(!backend.account.browserHint().isEmpty());
    }

    void fallsBackToStaticBrowsersWithoutBackendCapabilities()
    {
        TestAccount backend;
        backend.connect(false);

        QCOMPARE(backend.account.browsers().size(), 10);
        QCOMPARE(backend.account.browsers().first().toMap().value("id").toString(),
                 QString("firefox"));
        QVERIFY(!backend.account.browsers().first().toMap().value("available").toBool());
    }

    void readsAccountDiagnosticsAndLegacyArrays()
    {
        TestAccount backend;
        backend.connect(false);

        backend.account.findAccounts("firefox");
        QVERIFY(backend.requests.first().args.value("diagnostics").toBool());
        backend.reply(QJsonObject{{"accounts", QJsonArray{}}, {"outcome", "no_session"}});
        QVERIFY(backend.account.accounts().isEmpty());
        QVERIFY(!backend.account.message().isEmpty());

        backend.account.findAccounts("firefox");
        backend.reply(QJsonObject{
            {"accounts", QJsonArray{QJsonObject{
                {"slot", 0}, {"name", "Account"}, {"channel_id", "channel"}}}},
            {"outcome", "ok"},
        });
        QCOMPARE(backend.account.accounts().size(), 1);

        backend.listAccounts();
        QCOMPARE(backend.account.accounts().size(), 1);
    }

    void explainsTypedSetupFailures()
    {
        TestAccount backend;
        backend.connect(true);
        backend.listAccounts();
        backend.account.selectAccount(0);
        backend.requests.takeFirst().reply(
            {SocketClient::Reply::Backend, {}, "generic failure", "channel_mismatch"});
        QVERIFY(backend.account.message().contains("mudou"));
        QVERIFY(!backend.account.message().contains("generic failure"));
        QVERIFY(backend.account.configured());
    }

    void explainsAnUnavailableBrowserWithoutRunningIt()
    {
        TestAccount backend;
        backend.connect(true);
        backend.account.openBrowser("firefox");
        QVERIFY(backend.account.message().contains("Firefox"));
        QVERIFY(backend.requests.isEmpty());

        backend.account.openBrowser("unknown");
        QVERIFY(backend.account.message().contains("Firefox"));
        QVERIFY(backend.requests.isEmpty());
    }

    void reportsALaunchFailureWithoutExposingTheProgramPath()
    {
        TestAccount backend(makeCatalog("firefox.desktop", "/nonexistent/firefox %u"));
        backend.connect(true, QJsonArray{"firefox"});
        backend.account.openBrowser("firefox");

        QVERIFY(backend.account.message().contains("Firefox"));
        QVERIFY(!backend.account.message().contains("/nonexistent"));
    }

    void accountDialogPreselectsTheDefaultBrowser()
    {
        TestAccount backend(
            makeCatalog("librewolf.desktop", "librewolf %u", "librewolf.desktop"));
        backend.connect(false, QJsonArray{"firefox", "librewolf"});
        QQmlEngine::setObjectOwnership(&backend.account, QQmlEngine::CppOwnership);
        QQmlApplicationEngine engine;
        engine.setInitialProperties({{"account", QVariant::fromValue(&backend.account)}});
        engine.loadFromModule("AccountTestUi", "AccountDialogWindow");
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *dialog = engine.rootObjects().first()->findChild<QObject *>("accountDialog");
        QVERIFY(dialog);
        QTRY_VERIFY(dialog->property("opened").toBool());

        auto *browser = dialog->findChild<QObject *>("browserChoice");
        QVERIFY(browser);
        QTRY_COMPARE(browser->property("currentIndex").toInt(), 1);
        auto *hint = dialog->findChild<QObject *>("browserHint");
        QVERIFY(hint);
        QVERIFY(!hint->property("visible").toBool());
    }

    void accountDialogExplainsAnUnsupportedDefault()
    {
        TestAccount backend(makeCatalog("librewolf.desktop", "librewolf %u", "editor.desktop"));
        backend.connect(false, QJsonArray{"firefox", "librewolf"});
        QQmlEngine::setObjectOwnership(&backend.account, QQmlEngine::CppOwnership);
        QQmlApplicationEngine engine;
        engine.setInitialProperties({{"account", QVariant::fromValue(&backend.account)}});
        engine.loadFromModule("AccountTestUi", "AccountDialogWindow");
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *dialog = engine.rootObjects().first()->findChild<QObject *>("accountDialog");
        QVERIFY(dialog);
        QTRY_VERIFY(dialog->property("opened").toBool());

        auto *hint = dialog->findChild<QObject *>("browserHint");
        QVERIFY(hint);
        QTRY_VERIFY(hint->property("visible").toBool());
        QVERIFY(!hint->property("text").toString().isEmpty());
    }

    void accountDialogOffersSelectionReauthenticationAndConfirmedLogout()
    {
        TestAccount backend;
        backend.connect(false);
        QQmlEngine::setObjectOwnership(&backend.account, QQmlEngine::CppOwnership);
        QQmlApplicationEngine engine;
        engine.setInitialProperties({{"account", QVariant::fromValue(&backend.account)}});
        engine.loadFromModule("AccountTestUi", "AccountDialogWindow");
        QCOMPARE(engine.rootObjects().size(), 1);
        auto *dialog = engine.rootObjects().first()->findChild<QObject *>("accountDialog");
        QVERIFY(dialog);
        QTRY_VERIFY(dialog->property("opened").toBool());

        QVERIFY(clickAction(dialog, QStringLiteral("Buscar contas")));
        QCOMPARE(backend.requests.first().command, QString("auth_accounts"));
        backend.reply(QJsonArray{
            QJsonObject{{"slot", 2}, {"name", "First"}, {"channel_id", "first"}},
            QJsonObject{{"slot", 5}, {"name", "<Second>"}, {"channel_id", "second"}},
        });
        QQuickItem *picker = nullptr;
        for (auto *item : dialog->findChildren<QQuickItem *>()) {
            if (item->property("textRole").toString() == "label") {
                picker = item;
                break;
            }
        }
        QVERIFY(picker);
        QVERIFY(picker->setProperty("currentIndex", 1));
        QCOMPARE(picker->property("displayText").toString(), QString("<Second>"));
        QVERIFY(clickAction(dialog, QStringLiteral("Confirmar conta")));
        QCOMPARE(backend.requests.first().command, QString("auth_setup"));
        QCOMPARE(backend.requests.first().args.value("channel_id").toString(), QString("second"));
        backend.reply(QJsonObject{{"configured", true}, {"valid", true}});

        QVERIFY(clickAction(dialog, QStringLiteral("Verificar")));
        backend.reply(QJsonObject{{"configured", true}, {"valid", false}, {"status", "expired"}});
        QVERIFY(clickAction(dialog, QStringLiteral("Entrar novamente")));
        QVERIFY(clickAction(dialog, QStringLiteral("Cancelar")));
        QVERIFY(backend.requests.isEmpty());

        QVERIFY(clickAction(dialog, QStringLiteral("Sair da conta")));
        QVERIFY(backend.requests.isEmpty());
        QVERIFY(clickAction(dialog, QStringLiteral("Confirmar saída")));
        QCOMPARE(backend.requests.first().command, QString("auth_logout"));
        backend.reply(QJsonObject{{"configured", false}, {"valid", QJsonValue::Null}});
        QCOMPARE(backend.account.status(), AccountController::SignedOut);
    }
};

QTEST_MAIN(AccountTest)
#include "AccountTest.moc"
