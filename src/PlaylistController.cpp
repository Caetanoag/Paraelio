#include "PlaylistController.h"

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
    if (!available && working()) {
        ++m_generation;
        m_state = RefreshNeeded;
        m_message = tr("Confira a biblioteca após reconectar antes de repetir a alteração.");
    }
    if (available && needsRefresh())
        refreshLibrary();
    else
        emit changed();
}

void PlaylistController::reset()
{
    ++m_generation;
    m_state = Idle;
    m_message.clear();
    emit changed();
}

bool PlaylistController::create(const QString &title)
{
    return submit(Create, {}, title.trimmed());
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
    return editable(playlist) && submit(Rename, playlist.value("browseId").toString(), title.trimmed());
}

bool PlaylistController::remove(const QVariantMap &playlist)
{
    return editable(playlist) && submit(Delete, playlist.value("browseId").toString(), {});
}

bool PlaylistController::submit(Operation operation, const QString &id, const QString &title)
{
    if (!canEdit() || (operation != Delete && title.isEmpty()))
        return false;
    QString command;
    QJsonObject args;
    switch (operation) {
    case Create:
        command = "playlist_create";
        args = {{"title", title}, {"privacy", "PRIVATE"}};
        break;
    case Rename:
        command = "playlist_edit";
        args = {{"playlist_id", id}, {"title", title}};
        break;
    case Delete:
        command = "playlist_delete";
        args = {{"playlist_id", id}};
        break;
    }
    m_state = Mutating;
    m_operation = operation;
    m_confirmed = false;
    m_id = id;
    m_title = title;
    m_message = tr("Enviando alteração…");
    const auto generation = ++m_generation;
    emit changed();
    m_request(command, args, [this, generation](const SocketClient::Reply &reply) {
        if (generation != m_generation)
            return;
        const auto data = reply.data.toObject();
        if (m_operation == Create && reply)
            m_id = data.value("playlist_id").toString();
        m_confirmed = reply && (m_operation == Create ? !m_id.trimmed().isEmpty()
                                                       : data.value("result").toString() == "success");
        if (m_confirmed || uncertain(reply)) {
            refreshLibrary();
            return;
        }
        m_state = Idle;
        if (reply.error == "auth_required" || reply.error == "auth_expired")
            m_message = tr("Verifique sua sessão em Conta e tente novamente.");
        else if (m_operation == Create)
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
        refreshLibrary();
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
                if (id == m_id) {
                    found = true;
                    titleMatches = item.value("title").toString() == m_title;
                }
            }
        } else {
            m_state = RefreshNeeded;
            m_message = tr("Não foi possível atualizar a biblioteca. Atualize antes de tentar novamente.");
            emit changed();
            return;
        }

        const bool reflected = m_operation == Delete ? !found : found && (m_operation == Create || titleMatches);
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
