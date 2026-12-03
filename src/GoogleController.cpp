#include "GoogleController.h"

#include <QJsonArray>
#include <QPointer>
#include <QUrlQuery>
#include <utility>

namespace {
bool validConsentUrl(const QUrl &url)
{
    const QUrl redirect(QUrlQuery(url).queryItemValue("redirect_uri", QUrl::FullyDecoded), QUrl::StrictMode);
    return url.isValid() && url.scheme() == "https" && url.host() == "accounts.google.com"
        && url.path() == "/o/oauth2/v2/auth" && url.userInfo().isEmpty() && url.port(443) == 443
        && !url.hasFragment()
        && redirect.isValid() && redirect.scheme() == "http" && redirect.host() == "127.0.0.1"
        && redirect.port() > 0 && redirect.path() == "/" && redirect.userInfo().isEmpty()
        && !redirect.hasQuery() && !redirect.hasFragment();
}
}

GoogleController::GoogleController(Request request, OpenUrl openUrl)
    : m_request(std::move(request)), m_openUrl(std::move(openUrl))
{
}

void GoogleController::setConnected(bool connected)
{
    if (m_connected == connected)
        return;
    ++m_epoch;
    m_connected = connected;
    m_busy = m_readingStatus = m_statusPending = false;
    m_state = connected ? "loading" : "offline";
    m_attempt.clear();
    m_error.clear();
    m_accountGeneration = -1;
    clearPlaylists();
    emit changed();
    refresh();
}

void GoogleController::setVisible(bool visible)
{
    m_visible = visible;
    refresh();
}

void GoogleController::refresh()
{
    if (!m_connected || !m_visible || m_state == "unsupported")
        return;
    if (m_readingStatus || m_busy) {
        m_statusPending = true;
        return;
    }
    m_readingStatus = true;
    m_request("google_status", {}, [guard = QPointer(this), epoch = m_epoch, revision = m_actionRevision](
                                      const SocketClient::Reply &reply) {
        if (!guard || epoch != guard->m_epoch)
            return;
        auto &self = *guard;
        self.m_readingStatus = false;
        if (revision == self.m_actionRevision) {
            if (reply) {
                self.applyStatus(reply.data.toObject());
            } else if (reply.failure == SocketClient::Reply::Backend
                       && reply.error.startsWith("unknown command")) {
                self.m_state = "unsupported";
                self.clearPlaylists();
                emit self.changed();
            } else {
                self.m_error = reply.error;
                emit self.changed();
            }
        }
        if (std::exchange(self.m_statusPending, false))
            self.refresh();
    });
}

void GoogleController::applyStatus(const QJsonObject &value)
{
    const auto state = value.value("state").toString();
    if (state.isEmpty()) {
        m_state = "error";
        m_error = tr("Resposta inválida da conexão Google.");
        clearPlaylists();
        emit changed();
        return;
    }
    const auto generation = value.value("generation").toInteger(-1);
    const bool accountChanged = generation != m_accountGeneration;
    if (accountChanged || (m_state == "connected" && state != "connected")) {
        m_error.clear();
        clearPlaylists();
    }
    m_accountGeneration = generation;
    m_state = state;
    m_attempt = value.value("attempt_id").toString();
    if (const auto message = value.value("message").toString(); !message.isEmpty())
        m_error = message;
    emit changed();
    if (m_visible && m_state == "connected" && !m_loadedPlaylists && m_error.isEmpty())
        loadPage();
}

void GoogleController::clearPlaylists()
{
    ++m_pageEpoch;
    m_playlist.clear();
    m_title.clear();
    m_playlists.clear();
    m_items.clear();
    m_nextPlaylistPage.clear();
    m_nextItemPage.clear();
    m_loading = m_loadedPlaylists = m_loadedItems = false;
    emit entriesChanged();
}

void GoogleController::connectAccount()
{
    if (m_state == "disconnected" || m_state == "denied" || m_state == "cancelled"
        || m_state == "timed_out" || m_state == "expired" || m_state == "error")
        action("google_start");
}

void GoogleController::cancel()
{
    if (!m_attempt.isEmpty())
        action("google_cancel", {{"attempt_id", m_attempt}});
}

void GoogleController::disconnectAccount()
{
    if (m_state == "connected")
        action("google_disconnect");
}

void GoogleController::action(const QString &command, const QJsonObject &args)
{
    if (!m_connected || m_busy)
        return;
    ++m_actionRevision;
    m_busy = true;
    m_error.clear();
    emit changed();

    m_request(command, args, [guard = QPointer(this), epoch = m_epoch, command](
                                 const SocketClient::Reply &reply) {
        if (!guard || epoch != guard->m_epoch)
            return;
        auto &self = *guard;
        self.m_busy = false;
        if (!reply) {
            self.m_error = reply.error;
        } else {
            const auto data = reply.data.toObject();
            self.applyStatus(data);
            if (command == "google_start" && self.m_state == "awaiting_browser") {
                const QUrl url(data.value("authorization_url").toString(), QUrl::StrictMode);
                if (!validConsentUrl(url) || !self.m_openUrl(url))
                    self.m_error = tr("Não foi possível abrir o consentimento no navegador. Cancele e tente novamente.");
            }
            if (command == "google_disconnect" && data.value("revoked").isBool()
                && !data.value("revoked").toBool()) {
                self.m_error = tr("A conexão local foi removida. O Google não confirmou a revogação.");
            }
        }
        emit self.changed();
        self.m_statusPending = false;
        self.refresh();
    });
}

void GoogleController::openPlaylist(const QString &id, const QString &title)
{
    if (m_state != "connected" || id.isEmpty())
        return;
    ++m_pageEpoch;
    m_playlist = id;
    m_title = title.isEmpty() ? tr("Playlist") : title;
    m_items.clear();
    m_nextItemPage.clear();
    m_loading = m_loadedItems = false;
    emit entriesChanged();
    loadPage();
}

void GoogleController::back()
{
    ++m_pageEpoch;
    m_playlist.clear();
    m_title.clear();
    m_items.clear();
    m_nextItemPage.clear();
    m_error.clear();
    m_loading = m_loadedItems = false;
    emit entriesChanged();
    emit changed();
}

bool GoogleController::hasMore() const
{
    return !(m_playlist.isEmpty() ? m_nextPlaylistPage : m_nextItemPage).isEmpty();
}

void GoogleController::loadMore()
{
    if (hasMore() || !m_error.isEmpty())
        loadPage();
}

void GoogleController::loadPage()
{
    if (!m_visible || m_loading || m_state != "connected")
        return;
    const bool listingItems = !m_playlist.isEmpty();
    const QString page = listingItems ? m_nextItemPage : m_nextPlaylistPage;
    if (page.isEmpty() && (listingItems ? m_loadedItems : m_loadedPlaylists))
        return;
    QJsonObject args;
    if (!page.isEmpty())
        args.insert("page_token", page);
    if (listingItems)
        args.insert("playlist_id", m_playlist);
    m_loading = true;
    m_error.clear();
    emit changed();
    m_request(listingItems ? "google_playlist_items" : "google_playlists", args,
              [guard = QPointer(this), epoch = m_pageEpoch, listingItems, page](const SocketClient::Reply &reply) {
        if (!guard || epoch != guard->m_pageEpoch)
            return;
        auto &self = *guard;
        self.m_loading = false;
        const auto data = reply.data.toObject();
        const auto values = data.value("items");
        if (reply && values.isArray()) {
            auto &list = listingItems ? self.m_items : self.m_playlists;
            if (page.isEmpty())
                list.clear();
            list.append(values.toArray().toVariantList());
            auto &next = listingItems ? self.m_nextItemPage : self.m_nextPlaylistPage;
            next = data.value("next_page_token").toString();
            if (next == page)
                next.clear();
            (listingItems ? self.m_loadedItems : self.m_loadedPlaylists) = true;
            emit self.entriesChanged();
        } else {
            self.m_error = reply.error.isEmpty() ? tr("A lista retornada pelo YouTube é inválida.") : reply.error;
        }
        emit self.changed();
    });
}
