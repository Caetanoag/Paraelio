#include "AccountController.h"

#include <QJsonArray>
#include <QProcess>
#include <QSet>
#include <QStandardPaths>
#include <utility>

namespace {
struct Browser {
    const char *id;
    const char *name;
    QStringList programs;
};

const Browser SupportedBrowsers[] = {
    {"firefox", "Firefox", {"firefox"}},
    {"librewolf", "LibreWolf", {"librewolf"}},
    {"chrome", "Google Chrome", {"google-chrome", "google-chrome-stable"}},
    {"chromium", "Chromium", {"chromium", "chromium-browser"}},
    {"brave", "Brave", {"brave", "brave-browser"}},
    {"vivaldi", "Vivaldi", {"vivaldi", "vivaldi-stable"}},
    {"edge", "Microsoft Edge", {"microsoft-edge", "microsoft-edge-stable"}},
    {"opera", "Opera", {"opera"}},
    {"zen", "Zen", {"zen", "zen-browser"}},
    {"helium", "Helium", {"helium", "helium-browser"}},
};

const Browser *supportedBrowser(const QString &id)
{
    for (const auto &browser : SupportedBrowsers)
        if (id == QLatin1String(browser.id))
            return &browser;
    return nullptr;
}

bool transportFailed(SocketClient::Reply::Failure failure)
{
    return failure == SocketClient::Reply::Transport || failure == SocketClient::Reply::Unavailable;
}
}

AccountController::AccountController(Request request)
    : m_request(std::move(request))
{
}

QVariantList AccountController::browsers() const
{
    QVariantList result;
    for (const auto &browser : SupportedBrowsers)
        result.append(QVariantMap{{"id", QString::fromLatin1(browser.id)},
                                  {"name", QString::fromLatin1(browser.name)}});
    return result;
}

void AccountController::setConnected(bool connected)
{
    if (m_connected == connected)
        return;
    m_connected = connected;
    ++m_generation;
    if (!connected) {
        const bool writePending = m_activity == Saving || m_activity == SigningOut;
        m_reconcile = m_reconcile || writePending;
        m_status = Offline;
        m_activity = Idle;
        m_configured = m_known = false;
        clearSelection();
        if (writePending)
            emit sessionChanged();
        emit changed();
        return;
    }
    m_status = Unknown;
    check(m_reconcile, m_reconcile);
}

void AccountController::verify()
{
    if (m_connected && m_activity == Idle)
        check(true, m_reconcile);
}

void AccountController::refresh()
{
    if (m_connected && m_activity == Idle)
        check(m_reconcile, m_reconcile);
}

void AccountController::check(bool verify, bool reconcile)
{
    m_activity = Checking;
    const auto generation = ++m_generation;
    emit changed();
    m_request("auth_status", {{"verify", verify}},
              [this, generation, verify, reconcile](const SocketClient::Reply &reply) {
        if (generation != m_generation)
            return;
        m_activity = Idle;
        const auto result = reply.data.toObject();
        const auto configured = result.value("configured");
        const auto valid = result.value("valid");
        const auto status = result.value("status").toString();
        bool configurationChanged = false;
        if (!reply || !configured.isBool()) {
            m_status = transportFailed(reply.failure) ? NetworkError : VerificationError;
        } else {
            const bool wasKnown = m_known;
            configurationChanged = m_known && m_configured != configured.toBool();
            m_known = true;
            m_configured = configured.toBool();
            if (!m_configured)
                m_status = SignedOut;
            else if (!verify) {
                if (!wasKnown || configurationChanged)
                    m_status = Unknown;
            }
            else if (status == "network_error")
                m_status = NetworkError;
            else if (valid.isBool())
                m_status = valid.toBool() ? SignedIn : Expired;
            else
                m_status = VerificationError;
            if (reconcile)
                m_reconcile = false;
        }
        if (configurationChanged || (reconcile && !m_reconcile))
            emit sessionChanged();
        emit changed();
    });
}

void AccountController::openBrowser(const QString &id)
{
    const auto *browser = supportedBrowser(id);
    if (!browser || !canChange())
        return;
    for (const auto &program : browser->programs) {
        const auto executable = QStandardPaths::findExecutable(program);
        if (!executable.isEmpty() && QProcess::startDetached(executable, {"https://music.youtube.com/"})) {
            m_message.clear();
            emit changed();
            return;
        }
    }
    m_message = tr("Abra o navegador selecionado e acesse music.youtube.com.");
    emit changed();
}

void AccountController::findAccounts(const QString &browser)
{
    if (!canChange() || !supportedBrowser(browser))
        return;
    clearSelection();
    m_message.clear();
    m_activity = Finding;
    const auto generation = ++m_generation;
    emit changed();
    m_request("auth_accounts", {{"method", "browser"}, {"browser", browser}},
              [this, browser, generation](const SocketClient::Reply &reply) {
        if (generation != m_generation)
            return;
        m_activity = Idle;
        if (!reply || !reply.data.isArray()) {
            m_message = transportFailed(reply.failure)
                ? tr("A busca perdeu a conexão. Tente novamente.")
                : tr("Não foi possível ler as contas. Confira o login no navegador selecionado.");
        } else {
            QSet<qint64> seenSlots;
            for (const auto &entry : reply.data.toArray()) {
                const auto account = entry.toObject();
                const auto slot = account.value("slot").toInteger(-1);
                const auto name = account.value("name").toString().trimmed();
                const auto channel = account.value("channel_id");
                if (slot < 0 || slot >= 30 || name.isEmpty() || seenSlots.contains(slot)
                    || !(channel.isNull() || channel.isString())) {
                    m_accounts.clear();
                    m_message = tr("O backend retornou uma lista de contas incompatível.");
                    break;
                }
                seenSlots.insert(slot);
                const auto handle = account.value("handle").toString();
                m_accounts.append(QVariantMap{{"slot", slot}, {"channel", channel.toString()},
                    {"label", handle.isEmpty() ? name : name + " · " + handle}});
            }
            if (!m_accounts.isEmpty())
                m_browser = browser;
            else if (m_message.isEmpty())
                m_message = tr("Nenhuma conta encontrada. Entre no YouTube Music no navegador e busque novamente.");
        }
        emit changed();
    });
}

void AccountController::cancelSelection()
{
    if (m_activity != Finding && (m_activity != Idle || m_browser.isEmpty()))
        return;
    ++m_generation;
    m_activity = Idle;
    clearSelection();
    m_message = tr("Seleção de conta cancelada.");
    emit changed();
}

void AccountController::selectAccount(int index)
{
    if (!canChange() || index < 0 || index >= m_accounts.size())
        return;
    const auto account = m_accounts.at(index).toMap();
    const auto channel = account.value("channel").toString();
    QJsonObject args{{"method", "browser"}, {"browser", m_browser},
                     {"slot", account.value("slot").toInt()}, {"replace", m_configured}};
    if (!channel.isEmpty())
        args.insert("channel_id", channel);
    mutate(false, args);
}

void AccountController::signOut()
{
    if (canChange() && m_configured)
        mutate(true, {{"confirm", true}});
}

void AccountController::mutate(bool logout, const QJsonObject &args)
{
    m_activity = logout ? SigningOut : Saving;
    const auto generation = ++m_generation;
    m_message.clear();
    emit changed();
    m_request(logout ? "auth_logout" : "auth_setup", args,
              [this, logout, generation](const SocketClient::Reply &reply) {
        if (generation != m_generation)
            return;
        m_activity = Idle;
        const auto data = reply.data.toObject();
        const auto configured = data.value("configured");
        const auto valid = data.value("valid");
        if (reply && configured.isBool() && configured.toBool() != logout
            && (logout ? valid.isNull() : valid.isBool() && valid.toBool())) {
            m_configured = !logout;
            m_known = true;
            m_status = logout ? SignedOut : SignedIn;
            clearSelection();
            m_message = logout ? tr("Conta desconectada.") : tr("Conta conectada.");
            emit sessionChanged();
        } else if (reply.failure == SocketClient::Reply::Backend) {
            m_message = logout ? tr("Não foi possível desconectar a conta. Tente novamente.")
                : tr("Não foi possível salvar a conta. Confira o login no navegador ou selecione outra conta.");
        } else {
            m_message = tr("A resposta se perdeu. Confira sua biblioteca antes de tentar novamente.");
            m_status = Unknown;
            m_configured = m_known = false;
            m_reconcile = true;
            clearSelection();
            emit sessionChanged();
            check(true, true);
            return;
        }
        emit changed();
    });
}

void AccountController::clearSelection()
{
    m_browser.clear();
    m_accounts.clear();
}
