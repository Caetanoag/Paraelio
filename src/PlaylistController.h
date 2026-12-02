#pragma once

#include "SocketClient.h"

#include <QJsonArray>
#include <QVariantList>
#include <QVariantMap>
#include <QtQmlIntegration/qqmlintegration.h>

class PlaylistController final : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("The player owns the playlist controller")

    Q_PROPERTY(bool canEdit READ canEdit NOTIFY changed FINAL)
    Q_PROPERTY(bool working READ working NOTIFY changed FINAL)
    Q_PROPERTY(bool needsRefresh READ needsRefresh NOTIFY changed FINAL)
    Q_PROPERTY(QString message READ message NOTIFY changed FINAL)
    Q_PROPERTY(bool trackOperation READ trackOperation NOTIFY changed FINAL)
    Q_PROPERTY(QVariantList destinations READ destinations NOTIFY changed FINAL)

public:
    using Request = std::function<void(const QString &, const QJsonObject &, SocketClient::Callback)>;

    explicit PlaylistController(Request request);
    void setAvailable(bool available);
    void reset();
    bool canEdit() const { return m_available && m_state == Idle; }
    bool working() const { return m_state == Choosing || m_state == Mutating || m_state == Refreshing; }
    bool needsRefresh() const { return m_state == RefreshNeeded; }
    QString message() const { return m_message; }
    bool trackOperation() const;
    QVariantList destinations() const { return m_destinations; }

    Q_INVOKABLE bool create(const QString &title);
    Q_INVOKABLE bool rename(const QVariantMap &playlist, const QString &title);
    Q_INVOKABLE bool remove(const QVariantMap &playlist);
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void loadDestinations();
    Q_INVOKABLE void clearDestinations();
    Q_INVOKABLE bool addTrack(const QString &playlistId, const QString &videoId);
    bool removeTrack(const QVariantMap &playlist, const QVariantMap &track);

signals:
    void changed();
    void libraryRefreshed(const QJsonArray &playlists);
    void playlistRefreshed(const QString &id, const QJsonObject &playlist);

private:
    enum State { Idle, Choosing, Mutating, Refreshing, RefreshNeeded };
    enum Operation { Create, Rename, Delete, AddTrack, RemoveTrack };
    struct Change {
        Operation operation;
        QString id = {};
        QString title = {};
        QString videoId = {};
        QString setVideoId = {};
    };
    bool submit(Change change);
    bool editable(const QVariantMap &playlist);
    void refreshLibrary();
    void refreshPlaylist();
    void reloadAfterChange();

    Request m_request;
    State m_state = Idle;
    bool m_available = false;
    bool m_confirmed = false;
    quint64 m_generation = 0;
    Change m_change{Create};
    QVariantList m_destinations;
    QString m_message;
};
