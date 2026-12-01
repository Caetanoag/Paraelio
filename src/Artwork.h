#pragma once

#include <QColor>
#include <QNetworkAccessManager>
#include <QPointer>
#include <QQuickImageProvider>
#include <QUrl>
#include <memory>

class Artwork final : public QObject
{
    Q_OBJECT

public:
    explicit Artwork(QObject *parent = nullptr);
    QQuickImageProvider *createProvider() const;
    void load(const QUrl &url);
    QUrl source() const;
    QUrl backdrop() const;
    QColor accent() const;
    static QUrl thumbnailUrl(const QString &url);

signals:
    void changed();

private:
    struct Images;
    class Provider;

    void fetch(const QUrl &url, const QUrl &fallback = {});
    void setImage(const QImage &image);
    QNetworkAccessManager m_network;
    QPointer<QNetworkReply> m_reply;
    std::shared_ptr<Images> m_images;
    QUrl m_requested;
    QColor m_accent{"#6c7a9c"};
    int m_revision = 0;
    bool m_hasImage = false;
};
