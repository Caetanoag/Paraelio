#include "Appearance.h"

#include <QColor>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QSettings>
#include <QStandardPaths>
#include <cmath>

namespace {
constexpr qsizetype MaxPaletteSize = 64 * 1024;
constexpr auto PreferenceKey = "appearance/usePywal";

QColor readColor(const QJsonObject &object, const QString &key)
{
    static const QRegularExpression hexColor(QStringLiteral("\\A#[0-9a-fA-F]{6}\\z"));
    const auto value = object.value(key).toString();
    return hexColor.match(value).hasMatch() ? QColor::fromString(value) : QColor{};
}

double luminance(const QColor &color)
{
    const auto linear = [](double channel) {
        return channel <= 0.04045 ? channel / 12.92 : std::pow((channel + 0.055) / 1.055, 2.4);
    };
    return 0.2126 * linear(color.redF()) + 0.7152 * linear(color.greenF()) + 0.0722 * linear(color.blueF());
}

double contrast(const QColor &first, const QColor &second)
{
    const auto a = luminance(first) + 0.05;
    const auto b = luminance(second) + 0.05;
    return a > b ? a / b : b / a;
}

QColor mix(const QColor &base, const QColor &tint, double amount)
{
    return QColor::fromRgbF(base.redF() * (1 - amount) + tint.redF() * amount,
                            base.greenF() * (1 - amount) + tint.greenF() * amount,
                            base.blueF() * (1 - amount) + tint.blueF() * amount);
}

QVariantMap loadColors(const QString &path)
{
    QFile file(path);
    if (!QFileInfo(file).isFile() || !file.open(QIODevice::ReadOnly))
        return {};
    const auto data = file.read(MaxPaletteSize + 1);
    if (data.size() > MaxPaletteSize)
        return {};

    const auto root = QJsonDocument::fromJson(data).object();
    const auto special = root.value("special").toObject();
    const auto colors = root.value("colors").toObject();
    const auto background = readColor(special, "background");
    auto foreground = readColor(special, "foreground");
    auto accent = readColor(colors, "color4");
    auto danger = readColor(colors, "color1");
    if (!background.isValid() || !foreground.isValid() || !accent.isValid() || !danger.isValid())
        return {};

    auto surface = mix(background, foreground, 0.08);
    if (contrast(foreground, surface) < 4.5) {
        const auto dark = mix(background, Qt::black, 0.08);
        const auto light = mix(background, Qt::white, 0.08);
        foreground = contrast(Qt::black, dark) >= contrast(Qt::white, light) ? Qt::black : Qt::white;
        surface = mix(background, foreground, 0.08);
    }
    // Keep text and highlights legible on both dark and light palettes.
    if (contrast(accent, surface) < 3)
        accent = mix(accent, foreground, 0.55);
    if (contrast(accent, surface) < 3)
        accent = foreground;
    if (contrast(danger, surface) < 4.5)
        danger = foreground;
    const auto muted = mix(foreground, background, 0.25);

    return {{"background", background}, {"surface", surface},
            {"input", mix(background, foreground, 0.04)}, {"foreground", foreground},
            {"muted", contrast(muted, surface) >= 4.5 ? muted : foreground},
            {"border", mix(background, foreground, 0.28)}, {"accent", accent}, {"danger", danger}};
}
}

Appearance::Appearance()
    : Appearance(QDir(QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation))
                     .filePath("paraelio/settings.ini"), defaultPalettePath())
{
}

Appearance::Appearance(const QString &settingsPath, const QString &palettePath)
    : m_settingsPath(settingsPath)
{
    QSettings settings(m_settingsPath, QSettings::IniFormat);
    m_usePywal = m_startupPreference = settings.value(PreferenceKey, false).toBool();
    if (m_startupPreference)
        m_colors = loadColors(palettePath);
}

QString Appearance::defaultPalettePath()
{
    const auto walDirectory = qEnvironmentVariable("PYWAL_CACHE_DIR");
    if (!walDirectory.isEmpty())
        return QDir(walDirectory).filePath("colors.json");
    return QDir(QStandardPaths::writableLocation(QStandardPaths::GenericCacheLocation)).filePath("wal/colors.json");
}

QString Appearance::message() const
{
    if (m_saveFailed)
        return tr("Não foi possível salvar a aparência.");
    if (m_usePywal != m_startupPreference)
        return tr("Reabra o Paraelio Music para aplicar a aparência.");
    if (m_startupPreference && m_colors.isEmpty())
        return tr("Paleta do pywal indisponível. Usando a aparência padrão.");
    return {};
}

void Appearance::setUsePywal(bool enabled)
{
    if (enabled == m_usePywal)
        return;
    QSettings settings(m_settingsPath, QSettings::IniFormat);
    settings.setValue(PreferenceKey, enabled);
    settings.sync();
    m_saveFailed = settings.status() != QSettings::NoError;
    if (!m_saveFailed)
        m_usePywal = enabled;
    emit changed();
}
