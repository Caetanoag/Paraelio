#pragma once

#include "SocketClient.h"

#include <QUrl>
#include <QVariant>
#include <QtQmlIntegration/qqmlintegration.h>

class GoogleController final : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("The application owns the Google connection controller")

    Q_PROPERTY(QString state READ state NOTIFY changed FINAL)
    Q_PROPERTY(QString error READ error NOTIFY changed FINAL)
    Q_PROPERTY(bool busy READ busy NOTIFY changed FINAL)
    Q_PROPERTY(bool loading READ loading NOTIFY changed FINAL)
    Q_PROPERTY(bool hasMore READ hasMore NOTIFY changed FINAL)
    Q_PROPERTY(QString selection READ selection NOTIFY changed FINAL)
    Q_PROPERTY(QVariantList entries READ entries NOTIFY entriesChanged FINAL)

public:
    using Request = std::function<void(const QString &, const QJsonObject &, SocketClient::Callback)>;
    using OpenUrl = std::function<bool(const QUrl &)>;

    GoogleController(Request request, OpenUrl openUrl);

    QString state() const { return m_state; }
    QString error() const { return m_error; }
    bool busy() const { return m_busy; }
    bool loading() const { return m_loading; }
    bool hasMore() const;
    QString selection() const { return m_title; }
    QVariantList entries() const { return m_playlist.isEmpty() ? m_playlists : m_items; }

    void setConnected(bool connected);
    Q_INVOKABLE void setVisible(bool visible);
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void connectAccount();
    Q_INVOKABLE void cancel();
    Q_INVOKABLE void disconnectAccount();
    Q_INVOKABLE void openPlaylist(const QString &id, const QString &title);
    Q_INVOKABLE void back();
    Q_INVOKABLE void loadMore();

signals:
    void changed();
    void entriesChanged();

private:
    void applyStatus(const QJsonObject &value);
    void clearPlaylists();
    void action(const QString &command, const QJsonObject &args = {});
    void loadPage();

    Request m_request;
    OpenUrl m_openUrl;
    QString m_state = "offline";
    QString m_error;
    QString m_attempt;
    QString m_playlist;
    QString m_title;
    QVariantList m_playlists;
    QVariantList m_items;
    QString m_nextPlaylistPage;
    QString m_nextItemPage;
    qint64 m_accountGeneration = -1;
    quint64 m_epoch = 0;
    quint64 m_pageEpoch = 0;
    quint64 m_actionRevision = 0;
    bool m_visible = false;
    bool m_connected = false;
    bool m_busy = false;
    bool m_loading = false;
    bool m_readingStatus = false;
    bool m_statusPending = false;
    bool m_loadedPlaylists = false;
    bool m_loadedItems = false;
};
