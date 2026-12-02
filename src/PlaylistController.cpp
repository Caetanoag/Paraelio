#include "PlaylistController.h"

#include <algorithm>
#include <utility>

namespace {
bool uncertain(const SocketClient::Reply &reply)
{
    return reply.failure != SocketClient::Reply::Backend || reply.error == "timeout"
        || reply.error == "request timed out" || reply.error == "network";
}
}

PlaylistController::PlaylistController(Request request)
    : m_request(std::move(request))
{
}

void PlaylistController::setAvailable(bool available)
{
    if (m_available == available)
        return;
    m_available = available;
    if (!available && m_state == Choosing) {
        ++m_generation;
        m_state = Idle;
        m_message.clear();
    } else if (!available && working()) {
        ++m_generation;
        m_state = RefreshNeeded;
        m_message = trackOperation()
            ? tr("Confira a playlist após reconectar antes de repetir a alteração.")
            : tr("Confira a biblioteca após reconectar antes de repetir a alteração.");
    }
    if (!available)
        m_destinations.clear();
    if (available && needsRefresh())
        reloadAfterChange();
    else
        emit changed();
}

void PlaylistController::reset()
{
    ++m_generation;
    m_state = Idle;
    m_change = {Create};
    m_destinations.clear();
    m_message.clear();
    emit changed();
}

bool PlaylistController::create(const QString &title)
{
    return submit({Create, {}, title.trimmed()});
}

bool PlaylistController::editable(const QVariantMap &playlist)
{
    if (!canEdit())
        return false;
    if (!playlist.value("owned").toBool()) {
        m_message = tr("Somente playlists da sua conta podem ser editadas.");
        emit changed();
        return false;
    }
    return !playlist.value("browseId").toString().trimmed().isEmpty();
}

bool PlaylistController::rename(const QVariantMap &playlist, const QString &title)
{
    return editable(playlist) && submit({Rename, playlist.value("browseId").toString(), title.trimmed()});
}

bool PlaylistController::remove(const QVariantMap &playlist)
{
    return editable(playlist) && submit({Delete, playlist.value("browseId").toString()});
}

bool PlaylistController::trackOperation() const
{
    return m_change.operation == AddTrack || m_change.operation == RemoveTrack;
}

void PlaylistController::loadDestinations()
{
    if (!canEdit())
        return;
    m_state = Choosing;
    m_destinations.clear();
    m_message.clear();
    const auto generation = ++m_generation;
    emit changed();
    m_request("library_playlists", {{"limit", QJsonValue::Null}},
              [this, generation](const SocketClient::Reply &reply) {
        if (generation != m_generation)
            return;
        m_state = Idle;
        if (!reply || !reply.data.isArray()) {
            m_message = tr("Não foi possível carregar suas playlists. Tente novamente.");
        } else {
            for (const auto &entry : reply.data.toArray()) {
                const auto playlist = entry.toObject();
                const auto id = playlist.value("playlistId").toString();
                if (!id.trimmed().isEmpty() && playlist.value("owned").toBool()) {
                    const auto title = playlist.value("title").toString().trimmed();
                    m_destinations.append(QVariantMap{{"id", id},
                        {"title", title.isEmpty() ? tr("Sem título") : title}});
                }
            }
            if (m_destinations.isEmpty())
                m_message = tr("Crie uma playlist em Biblioteca → Playlists primeiro.");
        }
        emit changed();
    });
}

void PlaylistController::clearDestinations()
{
    if (m_state == Choosing) {
        ++m_generation;
        m_state = Idle;
    } else if (m_destinations.isEmpty()) {
        return;
    }
    m_destinations.clear();
    emit changed();
}

bool PlaylistController::addTrack(const QString &playlistId, const QString &videoId)
{
    if (videoId.trimmed().isEmpty()
        || std::none_of(m_destinations.cbegin(), m_destinations.cend(), [&playlistId](const QVariant &entry) {
            return entry.toMap().value("id").toString() == playlistId;
        })) {
        return false;
    }
    return submit({AddTrack, playlistId, {}, videoId});
}

bool PlaylistController::removeTrack(const QVariantMap &playlist, const QVariantMap &track)
{
    const auto videoId = track.value("videoId").toString();
    const auto occurrence = track.value("setVideoId").toString();
    return editable(playlist) && !videoId.trimmed().isEmpty() && !occurrence.trimmed().isEmpty()
        && submit({RemoveTrack, playlist.value("browseId").toString(), {}, videoId, occurrence});
}

bool PlaylistController::submit(Change change)
{
    if (!canEdit() || ((change.operation == Create || change.operation == Rename) && change.title.isEmpty()))
        return false;
    QString command;
    QJsonObject args;
    switch (change.operation) {
    case Create:
        command = "playlist_create";
        args = {{"title", change.title}, {"privacy", "PRIVATE"}};
        break;
    case Rename:
        command = "playlist_edit";
        args = {{"playlist_id", change.id}, {"title", change.title}};
        break;
    case Delete:
        command = "playlist_delete";
        args = {{"playlist_id", change.id}};
        break;
    case AddTrack:
        command = "playlist_add";
        args = {{"playlist_id", change.id}, {"video_ids", QJsonArray{change.videoId}}};
        break;
    case RemoveTrack:
        command = "playlist_remove";
        args = {{"playlist_id", change.id}, {"videos", QJsonArray{QJsonObject{
            {"videoId", change.videoId}, {"setVideoId", change.setVideoId}}}}};
        break;
    }
    m_state = Mutating;
    m_change = std::move(change);
    m_confirmed = false;
    m_message = tr("Enviando alteração…");
    const auto generation = ++m_generation;
    emit changed();
    m_request(command, args, [this, generation](const SocketClient::Reply &reply) {
        if (generation != m_generation)
            return;
        const auto data = reply.data.toObject();
        if (m_change.operation == Create && reply)
            m_change.id = data.value("playlist_id").toString();
        m_confirmed = reply && (m_change.operation == Create ? !m_change.id.trimmed().isEmpty()
                                                       : data.value("result").toString() == "success");
        if (m_confirmed || uncertain(reply)) {
            reloadAfterChange();
            return;
        }
        m_state = Idle;
        if (reply.error == "auth_required" || reply.error == "auth_expired")
            m_message = tr("Verifique sua sessão em Conta e tente novamente.");
        else if (reply.error == "duplicate" && m_change.operation == AddTrack)
            m_message = tr("Esta faixa já está na playlist.");
        else if (m_change.operation == Create)
            m_message = tr("O YouTube Music não aceitou criar a playlist.");
        else
            m_message = tr("O YouTube Music recusou a alteração. Confira se você pode editar esta playlist.");
        emit changed();
    });
    return true;
}

void PlaylistController::refresh()
{
    if (m_available && needsRefresh())
        reloadAfterChange();
}

void PlaylistController::reloadAfterChange()
{
    if (trackOperation())
        refreshPlaylist();
    else
        refreshLibrary();
}

void PlaylistController::refreshPlaylist()
{
    m_state = Refreshing;
    m_message = tr("Atualizando a playlist…");
    const auto generation = ++m_generation;
    emit changed();
    m_request("playlist", {{"id", m_change.id}, {"limit", QJsonValue::Null}},
              [this, generation](const SocketClient::Reply &reply) {
        if (generation != m_generation)
            return;
        const auto playlist = reply.data.toObject();
        const auto tracks = playlist.value("tracks");
        if (!reply || !tracks.isArray()) {
            m_state = RefreshNeeded;
            m_message = tr("Não foi possível atualizar a playlist. Atualize antes de tentar novamente.");
            emit changed();
            return;
        }
        const bool adding = m_change.operation == AddTrack;
        bool found = false;
        bool missingOccurrence = false;
        for (const auto &entry : tracks.toArray()) {
            const auto track = entry.toObject();
            const auto id = track.value("videoId").toString(track.value("video_id").toString());
            if (track.isEmpty()) {
                m_state = RefreshNeeded;
                m_message = tr("A playlist retornou faixas inválidas. Atualize antes de tentar novamente.");
                emit changed();
                return;
            }
            const auto occurrence = track.value("setVideoId").toString();
            if (adding ? id == m_change.videoId : occurrence == m_change.setVideoId)
                found = true;
            if (!adding && id == m_change.videoId && occurrence.isEmpty())
                missingOccurrence = true;
        }
        if (m_confirmed && (found != adding || missingOccurrence)) {
            m_state = RefreshNeeded;
            m_message = tr("A playlist ainda não mostra a alteração. Atualize novamente.");
        } else {
            m_state = Idle;
            m_message = m_confirmed ? tr("Playlist atualizada.")
                : tr("O servidor não confirmou a alteração. Confira a playlist antes de repetir.");
        }
        emit playlistRefreshed(m_change.id, playlist);
        emit changed();
    });
}

void PlaylistController::refreshLibrary()
{
    m_state = Refreshing;
    m_message = tr("Atualizando playlists da biblioteca…");
    const auto generation = ++m_generation;
    emit changed();
    // A playlist missing from a paginated result is not proof of deletion.
    m_request("library_playlists", {{"limit", QJsonValue::Null}},
              [this, generation](const SocketClient::Reply &reply) {
        if (generation != m_generation)
            return;
        const auto playlists = reply.data.toArray();
        bool found = false;
        bool titleMatches = false;
        if (reply && reply.data.isArray()) {
            for (const auto &entry : playlists) {
                const auto item = entry.toObject();
                const auto id = item.value("playlistId").toString();
                if (id.trimmed().isEmpty()) {
                    m_state = RefreshNeeded;
                    m_message = tr("A biblioteca retornou playlists inválidas. Atualize antes de tentar novamente.");
                    emit changed();
                    return;
                }
                if (id == m_change.id) {
                    found = true;
                    titleMatches = item.value("title").toString() == m_change.title;
                }
            }
        } else {
            m_state = RefreshNeeded;
            m_message = tr("Não foi possível atualizar a biblioteca. Atualize antes de tentar novamente.");
            emit changed();
            return;
        }

        const bool reflected = m_change.operation == Delete ? !found
            : found && (m_change.operation == Create || titleMatches);
        if (m_confirmed && !reflected) {
            m_state = RefreshNeeded;
            m_message = tr("A biblioteca ainda não mostra a alteração. Atualize novamente.");
        } else {
            m_state = Idle;
            m_message = m_confirmed
                ? tr("Biblioteca atualizada.")
                : tr("O servidor não confirmou a alteração. Confira a biblioteca antes de repetir.");
        }
        emit libraryRefreshed(playlists);
        emit changed();
    });
}
