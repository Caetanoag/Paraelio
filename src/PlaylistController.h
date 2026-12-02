#pragma once

#include "SocketClient.h"

#include <QJsonArray>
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

public:
    using Request = std::function<void(const QString &, const QJsonObject &, SocketClient::Callback)>;

    explicit PlaylistController(Request request);
    void setAvailable(bool available);
    void reset();
    bool canEdit() const { return m_available && m_state == Idle; }
    bool working() const { return m_state == Mutating || m_state == Refreshing; }
    bool needsRefresh() const { return m_state == RefreshNeeded; }
    QString message() const { return m_message; }

    Q_INVOKABLE bool create(const QString &title);
    Q_INVOKABLE bool rename(const QVariantMap &playlist, const QString &title);
    Q_INVOKABLE bool remove(const QVariantMap &playlist);
    Q_INVOKABLE void refresh();

signals:
    void changed();
    void libraryRefreshed(const QJsonArray &playlists);

private:
    enum State { Idle, Mutating, Refreshing, RefreshNeeded };
    enum Operation { Create, Rename, Delete };
    bool submit(Operation operation, const QString &id, const QString &title);
    bool editable(const QVariantMap &playlist);
    void refreshLibrary();

    Request m_request;
    State m_state = Idle;
    bool m_available = false;
    bool m_confirmed = false;
    quint64 m_generation = 0;
    Operation m_operation = Create;
    QString m_id;
    QString m_title;
    QString m_message;
};
