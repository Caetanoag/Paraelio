#include "AccountController.h"

#include <QJsonArray>
#include <QtTest>

namespace {
struct TestAccount {
    struct Request {
        QString command;
        QJsonObject args;
        SocketClient::Callback reply;
    };
    QList<Request> requests;
    AccountController account{[this](const QString &command, const QJsonObject &args, auto callback) {
        requests.append({command, args, std::move(callback)});
    }};

    void reply(const QJsonValue &data)
    {
        requests.takeFirst().reply({SocketClient::Reply::None, data, {}});
    }

    void connect(bool configured)
    {
        account.setConnected(true);
        QCOMPARE(requests.first().command, QString("auth_status"));
        reply(QJsonObject{{"configured", configured}, {"valid", QJsonValue::Null}});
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
}

class AccountTest : public QObject
{
    Q_OBJECT

private slots:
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
};

QTEST_GUILESS_MAIN(AccountTest)
#include "AccountTest.moc"
