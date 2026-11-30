// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2025 CouchPlay Contributors

#pragma once

#include <QObject>
#include <qqmlintegration.h>
#include <QString>
#include <QStringList>

/**
 * SettingsManager - Manages application settings persistence
 *
 * Stores settings in ~/.config/couchplayrc using KSharedConfig.
 * All settings are automatically persisted when changed.
 */
class SettingsManager : public QObject
{
    Q_OBJECT
    QML_ELEMENT

    // General settings
    Q_PROPERTY(bool hidePanels READ hidePanels WRITE setHidePanels NOTIFY hidePanelsChanged)
    Q_PROPERTY(bool restoreSession READ restoreSession WRITE setRestoreSession NOTIFY restoreSessionChanged)
    Q_PROPERTY(bool checkForUpdatesAutomatically READ checkForUpdatesAutomatically WRITE setCheckForUpdatesAutomatically NOTIFY checkForUpdatesAutomaticallyChanged)

    // Gamescope settings
    Q_PROPERTY(QString scalingMode READ scalingMode WRITE setScalingMode NOTIFY scalingModeChanged)
    Q_PROPERTY(QString filterMode READ filterMode WRITE setFilterMode NOTIFY filterModeChanged)
    Q_PROPERTY(bool borderlessWindows READ borderlessWindows WRITE setBorderlessWindows NOTIFY borderlessWindowsChanged)
    Q_PROPERTY(bool performanceOverlay READ performanceOverlay WRITE setPerformanceOverlay NOTIFY performanceOverlayChanged)

    // Device settings
    Q_PROPERTY(QStringList ignoredDevices READ ignoredDevices WRITE setIgnoredDevices NOTIFY ignoredDevicesChanged)

    // Streaming settings
    Q_PROPERTY(QString sunshinePath READ sunshinePath WRITE setSunshinePath NOTIFY sunshinePathChanged)
    Q_PROPERTY(QString streamEncoder READ streamEncoder WRITE setStreamEncoder NOTIFY streamEncoderChanged)

public:
    explicit SettingsManager(QObject *parent = nullptr);
    ~SettingsManager() override = default;

    // General settings
    bool hidePanels() const
    {
        return m_hidePanels;
    }
    void setHidePanels(bool value);

    bool restoreSession() const
    {
        return m_restoreSession;
    }
    void setRestoreSession(bool value);

    bool checkForUpdatesAutomatically() const
    {
        return m_checkForUpdatesAutomatically;
    }
    void setCheckForUpdatesAutomatically(bool value);

    // Gamescope settings
    QString scalingMode() const
    {
        return m_scalingMode;
    }
    void setScalingMode(const QString &value);

    QString filterMode() const
    {
        return m_filterMode;
    }
    void setFilterMode(const QString &value);

    bool borderlessWindows() const
    {
        return m_borderlessWindows;
    }
    void setBorderlessWindows(bool value);

    /// Shows Gamescope's MangoHud overlay (--mangoapp) in every player window
    bool performanceOverlay() const
    {
        return m_performanceOverlay;
    }
    void setPerformanceOverlay(bool value);

    // Device settings
    QStringList ignoredDevices() const
    {
        return m_ignoredDevices;
    }
    void setIgnoredDevices(const QStringList &value);

    // Streaming settings
    QString sunshinePath() const
    {
        return m_sunshinePath;
    }
    void setSunshinePath(const QString &value);

    /// Sunshine video encoder: auto | vaapi | nvenc | vulkan | software
    QString streamEncoder() const
    {
        return m_streamEncoder;
    }
    void setStreamEncoder(const QString &value);

    /**
     * Sunshine executable to launch on the host: the configured path, or the first
     * host-executable well-known location. Empty when none is found.
     */
    Q_INVOKABLE QString resolvedSunshinePath() const;
    Q_INVOKABLE void addIgnoredDevice(const QString &stableId);
    Q_INVOKABLE void removeIgnoredDevice(const QString &stableId);

    /**
     * Reset all settings to defaults
     */
    Q_INVOKABLE void resetToDefaults();

Q_SIGNALS:
    void hidePanelsChanged();
    void restoreSessionChanged();
    void checkForUpdatesAutomaticallyChanged();
    void scalingModeChanged();
    void filterModeChanged();
    void borderlessWindowsChanged();
    void performanceOverlayChanged();
    void ignoredDevicesChanged();
    void sunshinePathChanged();
    void streamEncoderChanged();

private:
    void loadSettings();
    void saveAllSettings();

    // General settings
    bool m_hidePanels = true;
    bool m_restoreSession = false;
    bool m_checkForUpdatesAutomatically = true;

    // Gamescope settings
    QString m_scalingMode = QStringLiteral("fit");
    QString m_filterMode = QStringLiteral("linear");
    bool m_borderlessWindows = true;
    bool m_performanceOverlay = false;

    // Device settings
    QStringList m_ignoredDevices;

    // Streaming settings
    QString m_sunshinePath;
    QString m_streamEncoder = QStringLiteral("auto");
};
