// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2024 hikaps

#pragma once

#include <QList>
#include <QObject>
#include <qqmlintegration.h>
#include <QString>
#include <QVariantList>
#include <QVariantMap>

#include <KConfig>
#include <KConfigGroup>

#include "PresetManager.h"
#include "LaunchTypes.h"

class SessionManager;

/**
 * @brief Configuration for a single gamescope instance
 */
struct InstanceConfig {
    Q_GADGET
    Q_PROPERTY(QString player MEMBER player)
    Q_PROPERTY(QString display MEMBER display)
    Q_PROPERTY(int internalWidth MEMBER internalWidth)
    Q_PROPERTY(int internalHeight MEMBER internalHeight)
    Q_PROPERTY(int outputWidth MEMBER outputWidth)
    Q_PROPERTY(int outputHeight MEMBER outputHeight)
    Q_PROPERTY(int refreshRate MEMBER refreshRate)
    Q_PROPERTY(int fpsLimit MEMBER fpsLimit)
    Q_PROPERTY(QString scalingMode MEMBER scalingMode)
    Q_PROPERTY(QString filterMode MEMBER filterMode)
    Q_PROPERTY(QList<int> devices MEMBER devices)
    Q_PROPERTY(QStringList deviceStableIds MEMBER deviceStableIds)
    Q_PROPERTY(QStringList deviceStableIdNames MEMBER deviceStableIdNames)
    Q_PROPERTY(QVariantMap gameSelection READ gameSelectionAsVariant WRITE setGameSelectionFromVariant)
    Q_PROPERTY(QString presetId MEMBER presetId)
    Q_PROPERTY(bool streamToMoonlight MEMBER streamToMoonlight)
    Q_PROPERTY(QString virtualResolution MEMBER virtualResolution)
    Q_PROPERTY(QString renderResolution MEMBER renderResolution)
    Q_PROPERTY(int streamBitrate MEMBER streamBitrate)
    Q_PROPERTY(QString streamCodec MEMBER streamCodec)
    Q_PROPERTY(int sunshinePort MEMBER sunshinePort)
    Q_PROPERTY(QString audioDevice MEMBER audioDevice)

public:
    QString player;
    QString display = QStringLiteral("main"); // "main", "monitor:<connector>" or "virtual"
    int internalWidth = 1920;
    int internalHeight = 1080;
    int outputWidth = 960;
    int outputHeight = 1080;
    int refreshRate = 60;
    int fpsLimit = 0; // Frames per second cap for the game; 0 = no limit (needs MangoHud on the host)
    QString scalingMode = QStringLiteral("fit");
    QString filterMode = QStringLiteral("linear");
    QList<int> devices; // Runtime: current event numbers
    QStringList deviceStableIds; // Persistent: stable IDs for profile save/load
    QStringList deviceStableIdNames; // Persistent: friendly names (parallel to stableIds)
    GameSelection gameSelection;
    QString presetId = QStringLiteral("steam"); // ID of the launch preset to use
    QVariantMap gameSelectionAsVariant() const { return gameSelection.toVariant(); }
    void setGameSelectionFromVariant(const QVariantMap &selection) { gameSelection = GameSelection::fromVariant(selection); }
    bool streamToMoonlight = false;                   // Stream this player's display through Sunshine/Moonlight
    QString virtualResolution = QStringLiteral("1920x1080"); // "WxH" size of the virtual display
    QString renderResolution;                         // "WxH" game render size for physical output; empty = match window
    int streamBitrate = 20000;                        // Kbps (20000 = 20 Mbps)
    QString streamCodec = QStringLiteral("auto");     // "auto", "h264", "hevc", "av1"
    int sunshinePort = 47989;                         // Base port for Sunshine instance
    QString audioDevice;                              // PulseAudio/PipeWire sink name for physical output; empty = default

    static inline const QString DisplayMain = QStringLiteral("main");
    static inline const QString DisplayVirtual = QStringLiteral("virtual");
    static inline const QString DisplayMonitorPrefix = QStringLiteral("monitor:");

    /// Connector name for a "monitor:<connector>" display value; empty otherwise.
    static QString monitorConnector(const QString &display)
    {
        return display.startsWith(DisplayMonitorPrefix) ? display.mid(DisplayMonitorPrefix.size()) : QString();
    }
};

Q_DECLARE_METATYPE(InstanceConfig)

/**
 * @brief A complete session profile
 */
struct SessionProfile {
    Q_GADGET
    Q_PROPERTY(QString name MEMBER name)
    Q_PROPERTY(QString layout MEMBER layout)
    Q_PROPERTY(QString mainScreen MEMBER mainScreen)
    Q_PROPERTY(QString gridSubLayout MEMBER gridSubLayout)
    Q_PROPERTY(QString filePath MEMBER filePath)
    Q_PROPERTY(QString preSessionExecutable MEMBER preSessionExecutable)
    Q_PROPERTY(QString postSessionExecutable MEMBER postSessionExecutable)

public:
    QString name;
    QString layout = QStringLiteral("horizontal"); // horizontal, vertical, grid
    QString mainScreen; // Connector name of the screen holding "main" players; empty = primary screen
    QString gridSubLayout; // "horizontal" (3×1) or "grid-2x2" (2×2 with gap) — only used when layout is "grid"
    QString preSessionExecutable;
    QString postSessionExecutable;
    QString filePath;
    QList<InstanceConfig> instances;
};

Q_DECLARE_METATYPE(SessionProfile)

/**
 * @brief Manages session profiles - save, load, and current session state
 */
class SessionManager : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    Q_PROPERTY(QString currentProfileName READ currentProfileName NOTIFY currentProfileChanged)
    Q_PROPERTY(QString currentLayout READ currentLayout WRITE setCurrentLayout NOTIFY currentLayoutChanged)
    Q_PROPERTY(QString currentGridSubLayout READ currentGridSubLayout WRITE setCurrentGridSubLayout NOTIFY
                   currentGridSubLayoutChanged)
    Q_PROPERTY(QString currentMainScreen READ currentMainScreen WRITE setCurrentMainScreen NOTIFY currentMainScreenChanged)
    Q_PROPERTY(int instanceCount READ instanceCount WRITE setInstanceCount NOTIFY instanceCountChanged)
    Q_PROPERTY(QVariantList savedProfiles READ savedProfilesAsVariant NOTIFY savedProfilesChanged)
    Q_PROPERTY(QVariantList instances READ instancesAsVariant NOTIFY instancesChanged)
    Q_PROPERTY(QString preSessionExecutable READ preSessionExecutable WRITE setPreSessionExecutable NOTIFY preSessionExecutableChanged)
    Q_PROPERTY(QString postSessionExecutable READ postSessionExecutable WRITE setPostSessionExecutable NOTIFY postSessionExecutableChanged)
    Q_PROPERTY(PresetManager *presetManager READ presetManager WRITE setPresetManager NOTIFY presetManagerChanged)
    Q_PROPERTY(int defaultRefreshRate READ defaultRefreshRate WRITE setDefaultRefreshRate NOTIFY defaultRefreshRateChanged)

public:
    explicit SessionManager(QObject *parent = nullptr);
    ~SessionManager() override;

    PresetManager *presetManager() const
    {
        return m_presetManager;
    }
    void setPresetManager(PresetManager *manager);
    int defaultRefreshRate() const
    {
        return m_defaultRefreshRate;
    }
    void setDefaultRefreshRate(int hz);

    // Profile management
    Q_INVOKABLE bool saveProfile(const QString &name);
    Q_INVOKABLE bool loadProfile(const QString &name);
    Q_INVOKABLE bool deleteProfile(const QString &name);
    Q_INVOKABLE QString duplicateProfile(const QString &sourceName);
    Q_INVOKABLE void refreshProfiles();

    // Current session
    Q_INVOKABLE void newSession();
    Q_INVOKABLE void newQuickSession(const QStringList &players);
    Q_INVOKABLE QVariantMap getInstanceConfig(int index) const;
    Q_INVOKABLE int effectiveSunshinePort(int index) const;
    /// Indexes of players whose display is streamed to Moonlight (their controllers come from the client).
    Q_INVOKABLE QVariantList streamingInstanceIndexes() const;
    Q_INVOKABLE void setInstanceConfig(int index, const QVariantMap &config);
    Q_INVOKABLE void setInstanceUser(int index, const QString &username);
    Q_INVOKABLE void setInstanceResolution(int index, int internalW, int internalH, int outputW, int outputH);
    Q_INVOKABLE void setInstanceDevices(int index, const QList<int> &devices);
    /**
     * @brief Set device stable IDs and names for an instance
     *
     * These stable IDs persist across hotplug events and reboots, allowing
     * device assignments to be restored when a profile is loaded.
     * The names list is parallel to stableIds and provides friendly names.
     *
     * @param index Instance index
     * @param stableIds List of device stable IDs
     * @param names List of device friendly names (parallel to stableIds)
     */
    Q_INVOKABLE void setInstanceDeviceStableIds(int index, const QStringList &stableIds, const QStringList &names);
    Q_INVOKABLE void setInstanceGame(int index, const QVariantMap &selection);
    Q_INVOKABLE void setInstancePreset(int index, const QString &presetId);
    QString preSessionExecutable() const { return m_currentProfile.preSessionExecutable; }
    void setPreSessionExecutable(const QString &path);
    QString postSessionExecutable() const { return m_currentProfile.postSessionExecutable; }
    void setPostSessionExecutable(const QString &path);

    static bool isValidProfileName(const QString &name);

    /**
     * @brief Per-player staging folder path for hand-seeded data (configs etc.)
     *
     * Creates the folder (and one subfolder per writable shared directory)
     * if needed and returns the path. Files dropped here are merged into the
     * player's view of the corresponding shared directory at session start.
     * Returns an empty string for invalid indices or instances without a
     * user/preset.
     */
    Q_INVOKABLE QString playerDataFolderPath(int index);

    /**
     * @brief Whether this player has a private shared directory for staged data
     * Checks the current application directories without creating the staging folder.
     */
    Q_INVOKABLE bool hasPlayerDataStagingDirectories(int index) const;

    /**
     * @brief Open the per-player staging folder in the file manager
     *
     * Uses the desktop URL opener (including the desktop portal under Flatpak).
     *
     * @return true if an opener was launched
     */
    Q_INVOKABLE bool openPlayerDataFolder(int index);

    Q_INVOKABLE void recalculateOutputResolutions(int screenWidth, int screenHeight);
    Q_INVOKABLE QStringList getAssignedUsers(int excludeIndex) const;

    // Property getters/setters
    QString currentProfileName() const
    {
        return m_currentProfile.name;
    }
    QString currentLayout() const
    {
        return m_currentProfile.layout;
    }
    void setCurrentLayout(const QString &layout);
    QString currentMainScreen() const
    {
        return m_currentProfile.mainScreen;
    }
    void setCurrentMainScreen(const QString &connector);
    QString currentGridSubLayout() const
    {
        return m_currentProfile.gridSubLayout;
    }
    void setCurrentGridSubLayout(const QString &subLayout);
    int instanceCount() const
    {
        return m_currentProfile.instances.size();
    }
    void setInstanceCount(int count);

    QList<SessionProfile> savedProfiles() const
    {
        return m_savedProfiles;
    }
    QVariantList savedProfilesAsVariant() const;
    QVariantList instancesAsVariant() const;

    const SessionProfile &currentProfile() const
    {
        return m_currentProfile;
    }

Q_SIGNALS:
    void currentProfileChanged();
    void currentLayoutChanged();
    void currentMainScreenChanged();
    void currentGridSubLayoutChanged();
    void instanceCountChanged();
    void savedProfilesChanged();
    void preSessionExecutableChanged();
    void postSessionExecutableChanged();
    void instancesChanged();
    void presetManagerChanged();
    void defaultRefreshRateChanged();
    void errorOccurred(const QString &message);
    /**
     * @brief Emitted after a profile is successfully loaded
     *
     * This signal allows the UI to trigger device assignment restoration
     * using the stable device IDs saved in the profile.
     *
     * @param deviceInfoByInstance Map of instance index to {stableIds: [...], names: [...]}
     */
    void profileLoaded(const QVariantMap &deviceInfoByInstance);

private:
    QString profilesDir() const;
    bool migrateProfileDirectorySnapshots(const QString &path);
    QString profilePath(const QString &name) const;
    SessionProfile m_currentProfile;
    QList<SessionProfile> m_savedProfiles;
    PresetManager *m_presetManager = nullptr;
    // Refresh rate of players added to a new session; the QML side keeps it in step with the main display.
    int m_defaultRefreshRate = 60;
};

/**
 * Per-player staging root for hand-seeded data (one subfolder per writable
 * shared directory, named by PlayerFiles::dataDirectoryStagingSlug()):
 *   <CouchPlay app data location>/player-data/<presetId>/<player>/
 */
QString playerDataStagingRoot(const QString &presetId, const QString &username);
