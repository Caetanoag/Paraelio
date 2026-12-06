#include "AccountController.h"

#include <QJsonArray>
#include <QSet>
#include <utility>

namespace {
bool transportFailed(SocketClient::Reply::Failure failure)
{
    return failure == SocketClient::Reply::Transport || failure == SocketClient::Reply::Unavailable;
}
}

AccountController::AccountController(Request request, BrowserCatalog catalog)
    : m_request(std::move(request)), m_catalog(std::move(catalog))
{
    setSupportedBrowsers(BrowserCatalog::staticIds());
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

            QStringList supported;
            for (const auto &value : result.value("browsers").toArray())
                if (value.isString())
                    supported.append(value.toString());
            setSupportedBrowsers(supported);
        }
        if (configurationChanged || (reconcile && !m_reconcile))
            emit sessionChanged();
        emit changed();
    });
}

void AccountController::openBrowser(const QString &id)
{
    if (!canChange() || !m_supported.contains(id))
        return;
    const auto entry = m_catalog.entry(id);
    if (entry.id.isEmpty()) {
        m_message = tr("O navegador %1 não foi encontrado neste sistema.").arg(browserName(id));
        emit changed();
        return;
    }
    if (BrowserCatalog::launch(entry, QStringLiteral("https://music.youtube.com/")))
        m_message.clear();
    else
        m_message = tr("Não foi possível abrir o %1. Abra-o manualmente e acesse music.youtube.com.")
                        .arg(browserName(id));
    emit changed();
}

void AccountController::findAccounts(const QString &browser)
{
    if (!canChange() || !m_supported.contains(browser))
        return;
    clearSelection();
    m_message.clear();
    m_activity = Finding;
    const auto generation = ++m_generation;
    emit changed();
    m_request("auth_accounts",
              {{"method", "browser"}, {"browser", browser}, {"diagnostics", true}},
              [this, browser, generation](const SocketClient::Reply &reply) {
        if (generation != m_generation)
            return;
        m_activity = Idle;
        QJsonArray list;
        QString outcome;
        bool valid = false;
        if (reply) {
            if (reply.data.isArray()) {
                list = reply.data.toArray();
                valid = true;
            } else if (reply.data.isObject() && reply.data.toObject().value("accounts").isArray()) {
                list = reply.data.toObject().value("accounts").toArray();
                outcome = reply.data.toObject().value("outcome").toString();
                valid = true;
            }
        }
        if (!valid) {
            if (reply.failure == SocketClient::Reply::Backend)
                m_message = accountsFailureMessage(reply.code);
            else if (transportFailed(reply.failure))
                m_message = tr("A busca perdeu a conexão. Tente novamente.");
            else
                m_message = tr("O backend retornou uma lista de contas incompatível.");
        } else {
            QSet<qint64> seenSlots;
            for (const auto &entry : list) {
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
            if (!m_accounts.isEmpty()) {
                m_browser = browser;
            } else if (m_message.isEmpty()) {
                if (outcome == "no_session")
                    m_message = tr("Nenhuma sessão do YouTube Music foi encontrada no navegador. Entre em music.youtube.com e tente novamente.");
                else if (outcome == "extraction_failed")
                    m_message = tr("Não foi possível ler os dados do navegador. Feche-o e tente novamente.");
                else if (outcome == "configuration_error")
                    m_message = tr("A configuração de cookies não está disponível. Selecione um navegador e tente novamente.");
                else
                    m_message = tr("Nenhuma conta encontrada. Entre no YouTube Music no navegador e busque novamente.");
            }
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
                               : setupFailureMessage(reply.code);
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

void AccountController::setSupportedBrowsers(const QStringList &ids)
{
    QStringList supported;
    for (const auto &id : ids) {
        if (!BrowserCatalog::staticName(id).isEmpty() && !supported.contains(id))
            supported.append(id);
    }
    if (supported.isEmpty())
        supported = BrowserCatalog::staticIds();

    if (supported != m_supported || m_browsers.isEmpty()) {
        m_supported = supported;
        QVariantList browsers;
        for (const auto &id : std::as_const(supported)) {
            const auto entry = m_catalog.entry(id);
            browsers.append(QVariantMap{
                {"id", id},
                {"name", entry.id.isEmpty() ? BrowserCatalog::staticName(id) : entry.name},
                {"available", !entry.id.isEmpty()},
            });
        }
        m_browsers = browsers;
    }

    const auto defaultId = m_catalog.defaultId();
    m_browserHint = !m_catalog.defaultDesktopId().isEmpty()
            && (defaultId.isEmpty() || !m_supported.contains(defaultId))
        ? tr("O navegador padrão do sistema não é suportado pelo Paraelio Music. Escolha um navegador compatível.")
        : QString();
}

int AccountController::defaultBrowserIndex() const
{
    const auto id = m_catalog.defaultId();
    if (id.isEmpty())
        return -1;
    for (qsizetype i = 0; i < m_browsers.size(); ++i) {
        const auto browser = m_browsers.at(i).toMap();
        if (browser.value("id").toString() == id && browser.value("available").toBool())
            return static_cast<int>(i);
    }
    return -1;
}

QString AccountController::browserName(const QString &id) const
{
    const auto entry = m_catalog.entry(id);
    return entry.id.isEmpty() ? BrowserCatalog::staticName(id) : entry.name;
}

QString AccountController::accountsFailureMessage(const QString &code) const
{
    if (code == QLatin1String("unsupported_browser"))
        return tr("Este navegador não é suportado pelo backend. Atualize o Paraelio Music ou escolha outro navegador.");
    if (code == QLatin1String("extraction_failed"))
        return tr("Não foi possível ler os dados do navegador. Feche-o e tente novamente.");
    if (code == QLatin1String("configuration_error"))
        return tr("A configuração de cookies não está disponível. Selecione um navegador e tente novamente.");
    return tr("Não foi possível ler as contas. Confira o login no navegador selecionado.");
}

QString AccountController::setupFailureMessage(const QString &code) const
{
    if (code == QLatin1String("unsupported_browser"))
        return tr("Este navegador não é suportado pelo backend. Atualize o Paraelio Music ou escolha outro navegador.");
    if (code == QLatin1String("extraction_failed"))
        return tr("Não foi possível ler os dados do navegador. Feche-o e tente novamente.");
    if (code == QLatin1String("configuration_error"))
        return tr("A configuração de cookies não está disponível. Selecione um navegador e tente novamente.");
    if (code == QLatin1String("no_session"))
        return tr("Nenhuma sessão do YouTube Music foi encontrada no navegador. Entre em music.youtube.com e busque as contas novamente.");
    if (code == QLatin1String("no_accounts"))
        return tr("Nenhuma conta foi encontrada no navegador. Entre no YouTube Music e tente novamente.");
    if (code == QLatin1String("channel_mismatch"))
        return tr("A conta selecionada mudou no navegador. Busque as contas novamente.");
    if (code == QLatin1String("verification_failed"))
        return tr("O YouTube Music não confirmou a sessão. Entre novamente no navegador e tente outra vez.");
    if (code == QLatin1String("save_failed"))
        return tr("Não foi possível salvar a sessão. Verifique o espaço em disco e tente novamente.");
    return tr("Não foi possível salvar a conta. Confira o login no navegador ou selecione outra conta.");
}
