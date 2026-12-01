#include "Artwork.h"

#include <QBuffer>
#include <QImageReader>
#include <QMutex>
#include <QNetworkReply>
#include <QPainter>
#include <QPainterPath>
#include <QRegularExpression>
#include <QTimer>
#include <algorithm>

namespace {
constexpr qsizetype MaxDownload = 8 * 1024 * 1024;
constexpr auto DefaultAccent = "#6c7a9c";

QImage circularCrop(const QImage &source)
{
    const int side = std::min(source.width(), source.height());
    QImage result(side, side, QImage::Format_ARGB32_Premultiplied);
    result.fill(Qt::transparent);
    QPainter painter(&result);
    painter.setRenderHint(QPainter::Antialiasing);
    QPainterPath mask;
    mask.addEllipse(QRectF(0, 0, side, side));
    painter.setClipPath(mask);
    painter.drawImage(QPoint((side - source.width()) / 2, (side - source.height()) / 2), source);
    return result;
}
}

struct Artwork::Images {
    QMutex mutex;
    QImage cover;
    QImage backdrop;
    QImage placeholder = circularCrop(QImage(":/qt/qml/QuickMusic/assets/placeholder.png"));
};

class Artwork::Provider final : public QQuickImageProvider
{
public:
    explicit Provider(std::shared_ptr<Images> images)
        : QQuickImageProvider(QQuickImageProvider::Image), m_images(std::move(images))
    {
    }

    QImage requestImage(const QString &id, QSize *size, const QSize &requestedSize) override
    {
        QImage image;
        {
            QMutexLocker lock(&m_images->mutex);
            if (id == "placeholder")
                image = m_images->placeholder;
            else if (id.startsWith("backdrop/"))
                image = m_images->backdrop;
            else
                image = m_images->cover;
        }
        if (size)
            *size = image.size();
        if (!image.isNull() && requestedSize.isValid())
            return image.scaled(requestedSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
        return image;
    }

private:
    std::shared_ptr<Images> m_images;
};

Artwork::Artwork(QObject *parent) : QObject(parent), m_images(std::make_shared<Images>())
{
}

QQuickImageProvider *Artwork::createProvider() const
{
    return new Provider(m_images);
}

QUrl Artwork::thumbnailUrl(const QString &url)
{
    const QUrl parsed(url);
    if (parsed.isValid() && parsed.scheme() == "https" && !parsed.host().isEmpty()
        && parsed.userInfo().isEmpty()) {
        return parsed;
    }
    return {};
}

void Artwork::load(const QUrl &url)
{
    if (url == m_requested)
        return;
    m_requested = url;
    if (m_reply) {
        auto *previous = m_reply.data();
        m_reply.clear();
        previous->abort();
    }
    if (m_hasImage)
        setImage({});
    if (url.isEmpty())
        return;

    // YouTube Music often reports a list of thumbnails whose largest entry is
    // still small. Its Google-hosted image URLs accept a larger size suffix.
    QUrl large = url;
    if (url.host() == "lh3.googleusercontent.com" || url.host() == "lh3.google.com") {
        static const QRegularExpression sizeSuffix("=(?:w[0-9]+-h[0-9]+|s[0-9]+)(?=-|$)");
        large.setPath(QString(url.path()).replace(sizeSuffix, "=w720-h720"));
    }
    fetch(large, large != url ? url : QUrl());
}

void Artwork::fetch(const QUrl &url, const QUrl &fallback)
{
    QNetworkRequest request(url);
    request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
    auto *reply = m_network.get(request);
    m_reply = reply;
    auto *deadline = new QTimer(reply);
    deadline->setSingleShot(true);
    connect(deadline, &QTimer::timeout, reply, &QNetworkReply::abort);
    deadline->start(15000);
    reply->setReadBufferSize(MaxDownload + 1);
    connect(reply, &QNetworkReply::readyRead, reply, [reply] {
        if (reply->bytesAvailable() > MaxDownload)
            reply->abort();
    });
    connect(reply, &QNetworkReply::finished, this, [this, reply, fallback] {
        reply->deleteLater();
        if (m_reply != reply)
            return;
        m_reply.clear();

        if (reply->error() == QNetworkReply::NoError && reply->bytesAvailable() <= MaxDownload) {
            QBuffer buffer;
            buffer.setData(reply->readAll());
            buffer.open(QIODevice::ReadOnly);
            QImageReader reader(&buffer);
            reader.setAutoTransform(true);
            const auto size = reader.size();
            if (size.isValid() && (size.width() > 900 || size.height() > 900))
                reader.setScaledSize(size.scaled(900, 900, Qt::KeepAspectRatio));
            const auto image = reader.read();
            if (!image.isNull()) {
                setImage(image);
                return;
            }
        }

        if (!fallback.isEmpty())
            fetch(fallback);
    });
}

void Artwork::setImage(const QImage &image)
{
    m_hasImage = !image.isNull();
    m_accent = QColor(DefaultAccent);
    {
        QMutexLocker lock(&m_images->mutex);
        m_images->cover = m_hasImage ? circularCrop(image) : QImage();
        m_images->backdrop = m_hasImage
            ? image.scaled(160, 160, Qt::KeepAspectRatio, Qt::SmoothTransformation) : QImage();
    }
    if (m_hasImage) {
        QColor average = image.scaled(1, 1, Qt::IgnoreAspectRatio, Qt::SmoothTransformation).pixelColor(0, 0);
        m_accent = QColor::fromHsvF(std::max(0.0f, average.hsvHueF()),
                                  std::min(0.82f, average.hsvSaturationF()),
                                  std::max(0.48f, average.valueF()));
    }
    ++m_revision;
    emit changed();
}

QUrl Artwork::source() const
{
    return m_hasImage ? QUrl("image://artwork/cover/" + QString::number(m_revision))
                      : QUrl("image://artwork/placeholder");
}

QUrl Artwork::backdrop() const
{
    return m_hasImage ? QUrl("image://artwork/backdrop/" + QString::number(m_revision)) : QUrl();
}

QColor Artwork::accent() const
{
    return m_accent;
}
