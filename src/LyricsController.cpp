#include "LyricsController.h"

#include <QJsonArray>
#include <QPointer>
#include <algorithm>
#include <cmath>
#include <utility>

namespace {
constexpr int RefreshInterval = 500;
constexpr int MaximumExtrapolation = 625;

qint64 positionMs(const QJsonObject &status)
{
    const double seconds = status.value("position").toDouble();
    if (!std::isfinite(seconds) || seconds <= 0 || seconds > 1e9)
        return 0;
    return qRound64(seconds * 1000);
}
}

LyricsController::LyricsController(Request request, Clock clock)
    : m_request(std::move(request)), m_clock(std::move(clock))
{
    m_elapsed.start();
    if (!m_clock)
        m_clock = [this] { return m_elapsed.elapsed(); };

    m_tick.setInterval(50);
    m_resync.setInterval(RefreshInterval);
    connect(&m_tick, &QTimer::timeout, this, &LyricsController::updateActiveLine);
    connect(&m_resync, &QTimer::timeout, this, &LyricsController::refreshRequested);
}

void LyricsController::setVisible(bool visible)
{
    if (m_visible == visible)
        return;
    m_visible = visible;
    if (visible) {
        emit refreshRequested();
        load();
        m_resync.start();
    } else {
        ++m_requestId;
        m_tick.stop();
        m_resync.stop();
        clear("idle");
    }
}

void LyricsController::updateStatus(const QJsonObject &status)
{
    const auto playback = status.value("lyrics_playback").toObject();
    const auto track = status.value("track");
    const bool changedIdentity = playback != m_playback
        || track.isObject() != m_status.value("track").isObject()
        || status.isEmpty() != m_status.isEmpty();
    const qint64 position = positionMs(status);
    const bool playing = status.value("is_playing").toBool() && !status.value("is_paused").toBool();
    // Equal samples while playing indicate a stalled playback clock.
    m_advancing = playing && (changedIdentity || position != m_position
        || !m_status.value("is_playing").toBool());
    m_position = position;
    m_anchor = m_clock();
    m_playback = playback;
    m_status = status;
    if (m_visible && changedIdentity)
        load();
    updateActiveLine();
}

void LyricsController::retry()
{
    if (!m_visible || m_state == "loading")
        return;
    emit refreshRequested();
    load();
}

void LyricsController::load()
{
    const auto id = ++m_requestId;
    if (m_status.isEmpty() || !m_status.value("track").isObject()) {
        clear("idle");
        return;
    }
    if (m_playback.isEmpty()) {
        clear(m_status.contains("lyrics_playback") ? "unavailable" : "unsupported");
        return;
    }
    clear("loading");
    const auto playback = m_playback;
    m_request({{"playback", playback}}, [guard = QPointer(this), id, playback](const SocketClient::Reply &reply) {
        if (!guard || id != guard->m_requestId || playback != guard->m_playback)
            return;
        guard->applyLyrics(reply);
    });
}

void LyricsController::applyLyrics(const SocketClient::Reply &reply)
{
    const auto data = reply.data.toObject();
    const auto kind = data.value("kind").toString();
    if (reply && (kind == "stale" || data.value("playback").toObject() != m_playback)) {
        clear("error");
        emit refreshRequested();
        return;
    }
    if (!reply || (kind != "timed" && kind != "plain" && kind != "instrumental"
        && kind != "unavailable")) {
        clear("error");
        return;
    }
    m_state = kind;
    m_source = data.value("source").toString();
    m_text = data.value("text").toString();
    if (kind == "timed") {
        const auto lines = data.value("lines").toArray();
        for (const auto &entry : lines) {
            const auto line = entry.toObject();
            const auto time = line.value("start_ms").toInteger(-1);
            if (time < 0 || (!m_starts.isEmpty() && time <= m_starts.constLast())
                || !line.value("text").isString())
                continue;
            m_starts.append(time);
            m_lines.append(line.value("text").toString());
        }
        if (m_starts.isEmpty()) {
            clear("error");
            return;
        }
        m_tick.start();
    }
    emit changed();
    updateActiveLine();
}

void LyricsController::clear(const QString &state)
{
    m_tick.stop();
    m_state = state;
    m_source.clear();
    m_text.clear();
    m_lines.clear();
    m_starts.clear();
    emit changed();
    updateActiveLine();
}

void LyricsController::updateActiveLine()
{
    const qint64 elapsed = m_advancing
        ? std::clamp<qint64>(m_clock() - m_anchor, 0, MaximumExtrapolation) : 0;
    const auto line = std::upper_bound(m_starts.cbegin(), m_starts.cend(), m_position + elapsed);
    const int index = int(std::distance(m_starts.cbegin(), line)) - 1;
    if (index != m_activeLine) {
        m_activeLine = index;
        emit activeLineChanged();
    }
}
