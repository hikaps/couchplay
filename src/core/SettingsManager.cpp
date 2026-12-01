// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2025 CouchPlay Contributors

#include "SettingsManager.h"

#include <QDebug>

#include "HostProcess.h"

#include <QDir>

#include <KConfigGroup>
#include <KSharedConfig>

SettingsManager::SettingsManager(QObject *parent)
    : QObject(parent)
{
    loadSettings();
}

void SettingsManager::loadSettings()
{
    KSharedConfig::Ptr config = KSharedConfig::openConfig(QStringLiteral("couchplayrc"));

    // General settings
    KConfigGroup general = config->group(QStringLiteral("General"));
    m_hidePanels = general.readEntry(QStringLiteral("HidePanels"), true);
    m_restoreSession = general.readEntry(QStringLiteral("RestoreSession"), false);
    m_checkForUpdatesAutomatically = general.readEntry(QStringLiteral("CheckForUpdatesAutomatically"), true);
    m_ignoredDevices = general.readEntry(QStringLiteral("IgnoredDevices"), QStringList());

    // Gamescope settings
    KConfigGroup gamescope = config->group(QStringLiteral("Gamescope"));
    m_scalingMode = gamescope.readEntry(QStringLiteral("ScalingMode"), QStringLiteral("fit"));
    m_filterMode = gamescope.readEntry(QStringLiteral("FilterMode"), QStringLiteral("linear"));
    m_borderlessWindows = gamescope.readEntry(QStringLiteral("BorderlessWindows"), true);
    m_performanceOverlay = gamescope.readEntry(QStringLiteral("PerformanceOverlay"), false);

    // Streaming settings
    m_sunshinePath = config->group(QStringLiteral("Streaming")).readEntry(QStringLiteral("SunshinePath"), QString());
    m_streamEncoder = config->group(QStringLiteral("Streaming")).readEntry(QStringLiteral("Encoder"), QStringLiteral("auto"));

    qDebug() << "SettingsManager: Loaded settings from couchplayrc";
}

void SettingsManager::saveAllSettings()
{
    KSharedConfig::Ptr config = KSharedConfig::openConfig(QStringLiteral("couchplayrc"));

    // General settings
    KConfigGroup general = config->group(QStringLiteral("General"));
    general.writeEntry(QStringLiteral("HidePanels"), m_hidePanels);
    general.writeEntry(QStringLiteral("RestoreSession"), m_restoreSession);
    general.writeEntry(QStringLiteral("CheckForUpdatesAutomatically"), m_checkForUpdatesAutomatically);
    general.writeEntry(QStringLiteral("IgnoredDevices"), m_ignoredDevices);

    // Gamescope settings
    KConfigGroup gamescope = config->group(QStringLiteral("Gamescope"));
    gamescope.writeEntry(QStringLiteral("ScalingMode"), m_scalingMode);
    gamescope.writeEntry(QStringLiteral("FilterMode"), m_filterMode);
    gamescope.writeEntry(QStringLiteral("BorderlessWindows"), m_borderlessWindows);
    gamescope.writeEntry(QStringLiteral("PerformanceOverlay"), m_performanceOverlay);

    // Streaming settings
    config->group(QStringLiteral("Streaming")).writeEntry(QStringLiteral("SunshinePath"), m_sunshinePath);
    config->group(QStringLiteral("Streaming")).writeEntry(QStringLiteral("Encoder"), m_streamEncoder);

    config->sync();
}

void SettingsManager::setHidePanels(bool value)
{
    if (m_hidePanels != value) {
        m_hidePanels = value;
        KSharedConfig::Ptr config = KSharedConfig::openConfig(QStringLiteral("couchplayrc"));
        config->group(QStringLiteral("General")).writeEntry(QStringLiteral("HidePanels"), value);
        config->sync();
        Q_EMIT hidePanelsChanged();
    }
}

void SettingsManager::setRestoreSession(bool value)
{
    if (m_restoreSession != value) {
        m_restoreSession = value;
        KSharedConfig::Ptr config = KSharedConfig::openConfig(QStringLiteral("couchplayrc"));
        config->group(QStringLiteral("General")).writeEntry(QStringLiteral("RestoreSession"), value);
        config->sync();
        Q_EMIT restoreSessionChanged();
    }
}

void SettingsManager::setCheckForUpdatesAutomatically(bool value)
{
    if (m_checkForUpdatesAutomatically != value) {
        m_checkForUpdatesAutomatically = value;
        KSharedConfig::Ptr config = KSharedConfig::openConfig(QStringLiteral("couchplayrc"));
        config->group(QStringLiteral("General")).writeEntry(QStringLiteral("CheckForUpdatesAutomatically"), value);
        config->sync();
        Q_EMIT checkForUpdatesAutomaticallyChanged();
    }
}

void SettingsManager::setScalingMode(const QString &value)
{
    if (m_scalingMode != value) {
        m_scalingMode = value;
        KSharedConfig::Ptr config = KSharedConfig::openConfig(QStringLiteral("couchplayrc"));
        config->group(QStringLiteral("Gamescope")).writeEntry(QStringLiteral("ScalingMode"), value);
        config->sync();
        Q_EMIT scalingModeChanged();
    }
}

void SettingsManager::setFilterMode(const QString &value)
{
    if (m_filterMode != value) {
        m_filterMode = value;
        KSharedConfig::Ptr config = KSharedConfig::openConfig(QStringLiteral("couchplayrc"));
        config->group(QStringLiteral("Gamescope")).writeEntry(QStringLiteral("FilterMode"), value);
        config->sync();
        Q_EMIT filterModeChanged();
    }
}

void SettingsManager::setBorderlessWindows(bool value)
{
    if (m_borderlessWindows != value) {
        m_borderlessWindows = value;
        KSharedConfig::Ptr config = KSharedConfig::openConfig(QStringLiteral("couchplayrc"));
        config->group(QStringLiteral("Gamescope")).writeEntry(QStringLiteral("BorderlessWindows"), value);
        config->sync();
        Q_EMIT borderlessWindowsChanged();
    }
}

void SettingsManager::setPerformanceOverlay(bool value)
{
    if (m_performanceOverlay != value) {
        m_performanceOverlay = value;
        KSharedConfig::Ptr config = KSharedConfig::openConfig(QStringLiteral("couchplayrc"));
        config->group(QStringLiteral("Gamescope")).writeEntry(QStringLiteral("PerformanceOverlay"), value);
        config->sync();
        Q_EMIT performanceOverlayChanged();
    }
}

void SettingsManager::setIgnoredDevices(const QStringList &value)
{
    if (m_ignoredDevices != value) {
        m_ignoredDevices = value;
        KSharedConfig::Ptr config = KSharedConfig::openConfig(QStringLiteral("couchplayrc"));
        config->group(QStringLiteral("General")).writeEntry(QStringLiteral("IgnoredDevices"), value);
        config->sync();
        Q_EMIT ignoredDevicesChanged();
    }
}

void SettingsManager::setSunshinePath(const QString &value)
{
    if (m_sunshinePath != value) {
        m_sunshinePath = value;
        KSharedConfig::Ptr config = KSharedConfig::openConfig(QStringLiteral("couchplayrc"));
        config->group(QStringLiteral("Streaming")).writeEntry(QStringLiteral("SunshinePath"), value);
        config->sync();
        Q_EMIT sunshinePathChanged();
    }
}

void SettingsManager::setStreamEncoder(const QString &value)
{
    if (m_streamEncoder != value) {
        m_streamEncoder = value;
        KSharedConfig::Ptr config = KSharedConfig::openConfig(QStringLiteral("couchplayrc"));
        config->group(QStringLiteral("Streaming")).writeEntry(QStringLiteral("Encoder"), value);
        config->sync();
        Q_EMIT streamEncoderChanged();
    }
}

QString SettingsManager::resolvedSunshinePath() const
{
    if (!m_sunshinePath.isEmpty()) {
        return m_sunshinePath;
    }

    // Under Flatpak QDir::homePath() may be the sandbox home; HOME is the host user's home.
    const QString home = qEnvironmentVariable("HOME", QDir::homePath());
    const QStringList candidates{QStringLiteral("/usr/bin/sunshine"),
                                 QStringLiteral("/usr/local/bin/sunshine"),
                                 QStringLiteral("/home/linuxbrew/.linuxbrew/bin/sunshine"),
                                 home + QStringLiteral("/.local/bin/sunshine")};
    for (const QString &candidate : candidates) {
        if (HostProcess::hostExecutableExists(candidate)) {
            return candidate;
        }
    }
    return QString();
}

void SettingsManager::addIgnoredDevice(const QString &stableId)
{
    if (!m_ignoredDevices.contains(stableId)) {
        m_ignoredDevices.append(stableId);
        KSharedConfig::Ptr config = KSharedConfig::openConfig(QStringLiteral("couchplayrc"));
        config->group(QStringLiteral("General")).writeEntry(QStringLiteral("IgnoredDevices"), m_ignoredDevices);
        config->sync();
        Q_EMIT ignoredDevicesChanged();
    }
}

void SettingsManager::removeIgnoredDevice(const QString &stableId)
{
    if (m_ignoredDevices.contains(stableId)) {
        m_ignoredDevices.removeAll(stableId);
        KSharedConfig::Ptr config = KSharedConfig::openConfig(QStringLiteral("couchplayrc"));
        config->group(QStringLiteral("General")).writeEntry(QStringLiteral("IgnoredDevices"), m_ignoredDevices);
        config->sync();
        Q_EMIT ignoredDevicesChanged();
    }
}

void SettingsManager::resetToDefaults()
{
    m_hidePanels = true;
    m_restoreSession = false;
    m_checkForUpdatesAutomatically = true;
    m_scalingMode = QStringLiteral("fit");
    m_filterMode = QStringLiteral("linear");
    m_borderlessWindows = true;
    m_performanceOverlay = false;
    m_sunshinePath.clear();
    m_streamEncoder = QStringLiteral("auto");
    m_ignoredDevices.clear();

    saveAllSettings();

    Q_EMIT hidePanelsChanged();
    Q_EMIT restoreSessionChanged();
    Q_EMIT checkForUpdatesAutomaticallyChanged();
    Q_EMIT scalingModeChanged();
    Q_EMIT filterModeChanged();
    Q_EMIT borderlessWindowsChanged();
    Q_EMIT performanceOverlayChanged();
    Q_EMIT ignoredDevicesChanged();
    Q_EMIT sunshinePathChanged();
    Q_EMIT streamEncoderChanged();

    qDebug() << "SettingsManager: Reset all settings to defaults";
}
