#include "DownloadsController.h"

#include <QJsonArray>
#include <QPointer>
#include <utility>

DownloadsController::DownloadsController(Request request) : m_request(std::move(request))
{
}

void DownloadsController::setConnected(bool connected)
{
    if (m_connected == connected)
        return;
    ++m_epoch;
    m_connected = connected;
    m_busy = m_refreshing = m_refreshPending = false;
    m_state = connected ? "loading" : "disconnected";
    m_error.clear();
    m_preview.clear();
    m_tracks.clear();
    m_jobs.clear();
    emit itemsChanged();
    emit changed();
    refresh();
}

void DownloadsController::setVisible(bool visible)
{
    if (m_visible == visible)
        return;
    m_visible = visible;
    if (visible)
        refresh();
    else
        dismissPreview();
}

void DownloadsController::refresh()
{
    if (!m_connected || !m_visible || m_state == "unsupported")
        return;
    if (m_refreshing) {
        m_refreshPending = true;
        return;
    }
    requestSnapshot();
}

void DownloadsController::requestSnapshot()
{
    m_refreshing = true;
    m_request("download_list", {}, [guard = QPointer(this), epoch = m_epoch](const SocketClient::Reply &reply) {
        if (!guard || guard->m_epoch != epoch)
            return;
        auto &self = *guard;
        self.m_refreshing = false;
        const auto snapshot = reply.data.toObject();
        if (reply && snapshot.value("tracks").isArray() && snapshot.value("jobs").isArray()) {
            if (self.m_state == "error")
                self.m_error.clear();
            self.m_state = "ready";
            const auto tracks = snapshot.value("tracks").toArray().toVariantList();
            const auto jobs = snapshot.value("jobs").toArray().toVariantList();
            if (tracks != self.m_tracks || jobs != self.m_jobs) {
                self.m_tracks = tracks;
                self.m_jobs = jobs;
                emit self.itemsChanged();
            }
        } else if (reply.failure == SocketClient::Reply::Backend
                   && reply.error.startsWith("unknown command")) {
            self.m_state = "unsupported";
        } else {
            self.m_state = "error";
            self.m_error = reply.error.isEmpty() ? tr("Resposta de downloads inválida.") : reply.error;
        }
        emit self.changed();
        if (std::exchange(self.m_refreshPending, false))
            self.refresh();
    });
}

void DownloadsController::previewUrl(const QString &url)
{
    if (m_state != "ready" || m_busy || url.trimmed().isEmpty())
        return;
    m_busy = true;
    m_preview.clear();
    m_error.clear();
    emit changed();
    m_request("download_preview", {{"url", url.trimmed()}},
              [guard = QPointer(this), epoch = m_epoch](const SocketClient::Reply &reply) {
        if (!guard || epoch != guard->m_epoch)
            return;
        auto &self = *guard;
        self.m_busy = false;
        const auto value = reply.data.toObject();
        if (reply && value.value("id").isString()) {
            if (self.m_visible)
                self.m_preview = value.toVariantMap();
        } else {
            self.m_error = reply.error.isEmpty() ? tr("Não foi possível conferir a origem.") : reply.error;
        }
        emit self.changed();
    });
}

void DownloadsController::dismissPreview()
{
    if (!m_preview.isEmpty()) {
        m_preview.clear();
        emit changed();
    }
}

void DownloadsController::start()
{
    mutate("download_start", m_preview.value("id").toString());
}

void DownloadsController::cancel(const QString &id) { mutate("download_cancel", id); }
void DownloadsController::retry(const QString &id) { mutate("download_retry", id); }
void DownloadsController::remove(const QString &id) { mutate("download_remove", id); }
void DownloadsController::play(const QString &id) { mutate("download_play", id); }

void DownloadsController::mutate(const QString &command, const QString &id)
{
    if (m_state != "ready" || m_busy || id.isEmpty())
        return;
    m_busy = true;
    m_error.clear();
    emit changed();
    m_request(command, {{"id", id}},
              [guard = QPointer(this), epoch = m_epoch, command](const SocketClient::Reply &reply) {
        if (!guard || epoch != guard->m_epoch)
            return;
        auto &self = *guard;
        self.m_busy = false;
        if (!reply)
            self.m_error = reply.error;
        else if (command == "download_start")
            self.m_preview.clear();
        if (reply && command == "download_play")
            emit self.played();
        emit self.changed();
        self.refresh();
    });
}
