#pragma once

#include "BrowserCatalog.h"
#include "SocketClient.h"

#include <QVariantList>
#include <QtQmlIntegration/qqmlintegration.h>

class AccountController final : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("The player owns the account controller")

    Q_PROPERTY(Status status READ status NOTIFY changed FINAL)
    Q_PROPERTY(Activity activity READ activity NOTIFY changed FINAL)
    Q_PROPERTY(bool configured READ configured NOTIFY changed FINAL)
    Q_PROPERTY(bool canChange READ canChange NOTIFY changed FINAL)
    Q_PROPERTY(QString message READ message NOTIFY changed FINAL)
    Q_PROPERTY(QVariantList browsers READ browsers NOTIFY changed FINAL)
    Q_PROPERTY(int defaultBrowserIndex READ defaultBrowserIndex NOTIFY changed FINAL)
    Q_PROPERTY(QString browserHint READ browserHint NOTIFY changed FINAL)
    Q_PROPERTY(QVariantList accounts READ accounts NOTIFY changed FINAL)

public:
    enum Status { Offline, Unknown, SignedOut, SignedIn, Expired, NetworkError, VerificationError };
    Q_ENUM(Status)
    enum Activity { Idle, Checking, Finding, Saving, SigningOut };
    Q_ENUM(Activity)

    using Request = std::function<void(const QString &, const QJsonObject &, SocketClient::Callback)>;

    explicit AccountController(Request request,
                               BrowserCatalog catalog = BrowserCatalog::fromEnvironment());
    void setConnected(bool connected);
    void refresh();
    Status status() const { return m_status; }
    Activity activity() const { return m_activity; }
    bool configured() const { return m_configured; }
    bool canChange() const { return m_connected && m_activity == Idle && m_known; }
    QString message() const { return m_message; }
    QVariantList browsers() const { return m_browsers; }
    int defaultBrowserIndex() const;
    QString browserHint() const { return m_browserHint; }
    QVariantList accounts() const { return m_accounts; }

    Q_INVOKABLE void verify();
    Q_INVOKABLE void openBrowser(const QString &browser);
    Q_INVOKABLE void findAccounts(const QString &browser);
    Q_INVOKABLE void cancelSelection();
    Q_INVOKABLE void selectAccount(int index);
    Q_INVOKABLE void signOut();

signals:
    void changed();
    void sessionChanged();

private:
    void check(bool verify, bool reconcile = false);
    void mutate(bool logout, const QJsonObject &args);
    void clearSelection();
    void setSupportedBrowsers(const QStringList &ids);
    QString browserName(const QString &id) const;
    QString accountsFailureMessage(const QString &code) const;
    QString setupFailureMessage(const QString &code) const;

    Request m_request;
    BrowserCatalog m_catalog;
    Status m_status = Offline;
    Activity m_activity = Idle;
    bool m_connected = false;
    bool m_configured = false;
    bool m_known = false;
    bool m_reconcile = false;
    quint64 m_generation = 0;
    QString m_message;
    QString m_browser;
    QString m_browserHint;
    QStringList m_supported;
    QVariantList m_browsers;
    QVariantList m_accounts;
};
