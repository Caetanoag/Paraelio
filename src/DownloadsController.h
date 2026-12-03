#pragma once

#include "SocketClient.h"

#include <QVariant>
#include <QtQmlIntegration/qqmlintegration.h>

class DownloadsController final : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("The application owns the downloads controller")

    Q_PROPERTY(QString state READ state NOTIFY changed FINAL)
    Q_PROPERTY(bool busy READ busy NOTIFY changed FINAL)
    Q_PROPERTY(QString error READ error NOTIFY changed FINAL)
    Q_PROPERTY(QVariantMap preview READ preview NOTIFY changed FINAL)
    Q_PROPERTY(QVariantList tracks READ tracks NOTIFY itemsChanged FINAL)
    Q_PROPERTY(QVariantList jobs READ jobs NOTIFY itemsChanged FINAL)

public:
    using Request = std::function<void(const QString &, const QJsonObject &, SocketClient::Callback)>;

    explicit DownloadsController(Request request);

    QString state() const { return m_state; }
    bool busy() const { return m_busy; }
    QString error() const { return m_error; }
    QVariantMap preview() const { return m_preview; }
    QVariantList tracks() const { return m_tracks; }
    QVariantList jobs() const { return m_jobs; }

    Q_INVOKABLE void setVisible(bool visible);
    Q_INVOKABLE void refresh();
    Q_INVOKABLE void previewUrl(const QString &url);
    Q_INVOKABLE void dismissPreview();
    Q_INVOKABLE void start();
    Q_INVOKABLE void cancel(const QString &id);
    Q_INVOKABLE void retry(const QString &id);
    Q_INVOKABLE void remove(const QString &id);
    Q_INVOKABLE void play(const QString &id);
    void setConnected(bool connected);

signals:
    void changed();
    void itemsChanged();
    void played();

private:
    void mutate(const QString &command, const QString &id);
    void requestSnapshot();

    Request m_request;
    QString m_state = "disconnected";
    QString m_error;
    QVariantMap m_preview;
    QVariantList m_tracks;
    QVariantList m_jobs;
    quint64 m_epoch = 0;
    bool m_connected = false;
    bool m_visible = false;
    bool m_busy = false;
    bool m_refreshing = false;
    bool m_refreshPending = false;
};
