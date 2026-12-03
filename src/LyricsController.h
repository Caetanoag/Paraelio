#pragma once

#include "SocketClient.h"

#include <QElapsedTimer>
#include <QList>
#include <QTimer>
#include <QStringList>
#include <QtQmlIntegration/qqmlintegration.h>

class LyricsController final : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("The application owns the lyrics controller")

    Q_PROPERTY(QString state READ state NOTIFY changed FINAL)
    Q_PROPERTY(QString source READ source NOTIFY changed FINAL)
    Q_PROPERTY(QString text READ text NOTIFY changed FINAL)
    Q_PROPERTY(QStringList lines READ lines NOTIFY changed FINAL)
    Q_PROPERTY(int activeLine READ activeLine NOTIFY activeLineChanged FINAL)

public:
    using Request = std::function<void(const QJsonObject &, SocketClient::Callback)>;
    using Clock = std::function<qint64()>;

    explicit LyricsController(Request request, Clock clock = {});

    QString state() const { return m_state; }
    QString source() const { return m_source; }
    QString text() const { return m_text; }
    QStringList lines() const { return m_lines; }
    int activeLine() const { return m_activeLine; }

    Q_INVOKABLE void setVisible(bool visible);
    Q_INVOKABLE void retry();
    void updateStatus(const QJsonObject &status);
    void updateActiveLine();

signals:
    void changed();
    void activeLineChanged();
    void refreshRequested();

private:
    void load();
    void applyLyrics(const SocketClient::Reply &reply);
    void clear(const QString &state);

    Request m_request;
    Clock m_clock;
    QElapsedTimer m_elapsed;
    QTimer m_tick;
    QTimer m_resync;
    QJsonObject m_status;
    QJsonObject m_playback;
    QString m_state = "idle";
    QString m_source;
    QString m_text;
    QStringList m_lines;
    QList<qint64> m_starts;
    qint64 m_position = 0;
    qint64 m_anchor = 0;
    quint64 m_requestId = 0;
    int m_activeLine = -1;
    bool m_visible = false;
    bool m_advancing = false;
};
