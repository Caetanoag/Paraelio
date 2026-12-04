#pragma once

#include <QJsonObject>
#include <QObject>
#include <functional>

class SocketClient final : public QObject
{
public:
    struct Reply {
        enum Failure { None, Backend, Transport, Unavailable, Protocol };
        Failure failure = None;
        QJsonValue data;
        QString error;
        QString code;
        qint64 peerPid = 0;

        explicit operator bool() const { return failure == None; }
    };

    using Callback = std::function<void(Reply)>;

    explicit SocketClient(const QString &socketPath, QObject *parent = nullptr);
    void request(const QString &command, const QJsonObject &args, Callback callback,
                 int timeoutMs = 120000);
    static QString defaultPath();

private:
    QString m_socketPath;
};
