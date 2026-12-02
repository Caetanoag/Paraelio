#pragma once

#include <QObject>
#include <QString>
#include <QVariantMap>
#include <QtQmlIntegration/qqmlintegration.h>

class Appearance final : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("The application owns the appearance settings")

    Q_PROPERTY(bool usePywal READ usePywal NOTIFY changed FINAL)
    Q_PROPERTY(QVariantMap colors READ colors CONSTANT FINAL)
    Q_PROPERTY(QString message READ message NOTIFY changed FINAL)

public:
    Appearance();
    Appearance(const QString &settingsPath, const QString &palettePath);

    bool usePywal() const { return m_usePywal; }
    QVariantMap colors() const { return m_colors; }
    QString message() const;
    Q_INVOKABLE void setUsePywal(bool enabled);

    static QString defaultPalettePath();

signals:
    void changed();

private:
    QString m_settingsPath;
    bool m_usePywal = false;
    bool m_startupPreference = false;
    bool m_saveFailed = false;
    QVariantMap m_colors;
};
