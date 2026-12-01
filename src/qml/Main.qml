// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2024 hikaps

import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as Controls
import org.kde.kirigami as Kirigami
import io.github.hikaps.couchplay 1.0

import "pages"

Kirigami.ApplicationWindow {
    id: root

    title: i18nc("@title:window", "CouchPlay")
    minimumWidth: Kirigami.Units.gridUnit * 40
    minimumHeight: Kirigami.Units.gridUnit * 30

    property string startupProfileName: ""
    property bool startupStart: false
    property bool startupExitAfterSession: false
    property bool startupSkipPairingCheck: false
    property var startupGame: ({})
    property int startupQuickPlayers: 0
    property string startupLauncher: ""
    property var startupCommand: ({})
    property bool initialRequestPending: false
    property bool exitOnStartupFailure: false
    property bool exitAfterActiveSession: false
    property bool shuttingDown: false
    signal startupFailed(int exitCode)

    function prepareQuickSession(playerCount) {
        const players = []
        for (let i = 1; i <= playerCount; i++) {
            const name = "player" + i
            if (!playerStore.exists(name) && !playerStore.createPlayer(name)) {
                applicationWindow().showPassiveNotification(i18nc("@info", "Could not create player %1", name), "long")
                return false
            }
            players.push(name)
        }
        sessionManager.newQuickSession(players)
        deviceManager.unassignAll()
        deviceManager.instanceCount = playerCount
        deviceManager.autoAssignControllers()
        return true
    }

    function handleLaunchRequest(profileName, start, exitAfterSession, skipPairingCheck, game, quickPlayers, launcher, command) {
        if (sessionRunner.active) {
            return false
        }
        if (quickPlayers > 0) {
            if (!prepareQuickSession(quickPlayers)) {
                if (initialRequestPending) startupFailed(1)
                return false
            }
        } else {
            if (!profileName || profileName === "") {
                return false
            }
            if (!sessionManager.loadProfile(profileName)) {
                if (initialRequestPending) startupFailed(1)
                return false
            }
            if (!start) {
                pushSessionSetupPage()
                return true
            }
        }
        exitOnStartupFailure = initialRequestPending
        exitAfterActiveSession = exitAfterSession
        sessionRunner.skipPairingCheck = skipPairingCheck
        sessionRunner.gameOverride = game || ({})
        sessionRunner.launcherOverride = launcher || ""
        sessionRunner.commandOverride = command || ({})
        // Launched from the command line or a Steam shortcut, so there is nobody to ask: the warning is only logged.
        const started = sessionRunner.startIgnoringStaleTools()
        sessionRunner.gameOverride = ({})
        sessionRunner.launcherOverride = ""
        sessionRunner.commandOverride = ({})
        if (!started) {
            exitOnStartupFailure = false
            exitAfterActiveSession = false
            if (initialRequestPending) startupFailed(1)
            return false
        }
        return true
    }

    // Stop any running session before quitting so gamescope/Steam instances are not left behind.
    // A second request (or the timeout) quits immediately.
    function requestShutdown() {
        if (shuttingDown || !sessionRunner.active) {
            Qt.quit()
            return
        }
        shuttingDown = true
        shutdownTimeout.start()
        sessionRunner.stop()
    }

    onClosing: (close) => {
        if (sessionRunner.active && !shuttingDown) {
            close.accepted = false
            requestShutdown()
        }
    }

    Timer {
        id: shutdownTimeout
        interval: 30000
        onTriggered: Qt.quit()
    }

    Component.onCompleted: {
        if (startupProfileName !== "" || startupQuickPlayers > 0) {
            initialRequestPending = true
            Qt.callLater(function() {
                handleLaunchRequest(startupProfileName, startupStart, startupExitAfterSession, startupSkipPairingCheck, startupGame, startupQuickPlayers, startupLauncher, startupCommand)
                initialRequestPending = false
            })
        }
    }

    SettingsManager {
        id: settingsManager
    }
    Connections {
        target: commandLineBridge
        function onLaunchRequested(profileName, start, exitAfterSession, skipPairingCheck, game, quickPlayers, launcher, command) {
            commandLineBridge.setRequestAccepted(root.handleLaunchRequest(profileName, start, exitAfterSession, skipPairingCheck, game, quickPlayers, launcher, command))
        }
    }


    DeviceManager {
        id: deviceManager
        settingsManager: settingsManager
        
        onDeviceAssigned: function(eventNumber, instanceIndex, previousInstanceIndex) {
            if (sessionManager) {
                if (instanceIndex >= 0) {
                    let stableIds = deviceManager.getStableIdsForInstance(instanceIndex)
                    let names = deviceManager.getDeviceNamesForInstance(instanceIndex)
                    sessionManager.setInstanceDeviceStableIds(instanceIndex, stableIds, names)
                }
                
                if (previousInstanceIndex >= 0 && previousInstanceIndex !== instanceIndex) {
                    let stableIds = deviceManager.getStableIdsForInstance(previousInstanceIndex)
                    let names = deviceManager.getDeviceNamesForInstance(previousInstanceIndex)
                    sessionManager.setInstanceDeviceStableIds(previousInstanceIndex, stableIds, names)
                }
            }
        }
        
        onDeviceAutoRestored: function(name, instanceIndex) {
            applicationWindow().showPassiveNotification(
                i18nc("@info", "%1 reconnected to Player %2", name, instanceIndex + 1))
        }
    }

    SessionManager {
        id: sessionManager
        presetManager: presetManager
        // New players follow the primary display's refresh rate instead of a fixed 60 Hz.
        defaultRefreshRate: {
            const monitors = monitorManager.monitors
            for (let i = 0; i < monitors.length; i++) {
                if (monitors[i].primary) return monitors[i].refreshRate
            }
            return monitors.length > 0 ? monitors[0].refreshRate : 60
        }

        onProfileLoaded: function(deviceInfoByInstance) {
            if (deviceManager) {
                deviceManager.unassignAll()
                
                for (let instanceStr in deviceInfoByInstance) {
                    let instanceIndex = parseInt(instanceStr)
                    let info = deviceInfoByInstance[instanceStr]
                    let stableIds = info.stableIds || []
                    let names = info.names || []
                    if (stableIds.length > 0) {
                        deviceManager.restoreAssignmentsFromStableIds(instanceIndex, stableIds, names)
                    }
                }
            }
        }
        onErrorOccurred: function(message) {
            applicationWindow().showPassiveNotification(message, "long")
        }
    }

    SessionRunner {
        id: sessionRunner
        sessionManager: sessionManager
        deviceManager: deviceManager
        playerStore: playerStore
        presetManager: presetManager
        steamConfigManager: steamConfigManager
        heroicConfigManager: heroicConfigManager
        settingsManager: settingsManager
        monitorManager: monitorManager

        onErrorOccurred: (message) => {
            applicationWindow().showPassiveNotification(message, "long")
        }
        onLibrarySharingDeferred: (player) => {
            applicationWindow().showPassiveNotification(
                i18nc("@info", "Game library sharing for %1 starts next session: sign in to Steam now, then restart the session.", player), "long")
        }
        onStaleToolsDetected: (tools) => {
            staleToolsDialog.tools = tools
            staleToolsDialog.open()
        }
        onSessionStarted: {
            applicationWindow().showPassiveNotification(
                i18nc("@info", "Session started with %1 instances", runningInstanceCount))
        }
        onSessionStopped: {
            applicationWindow().showPassiveNotification(
                i18nc("@info", "Session stopped"))
            if (root.exitAfterActiveSession) {
                root.exitAfterActiveSession = false
                Qt.callLater(function() { Qt.quit() })
            }
            if (root.shuttingDown) {
                Qt.callLater(function() { Qt.quit() })
            }
        }
        onSessionStartFailed: function(message) {
            if (root.exitOnStartupFailure) {
                root.exitOnStartupFailure = false
                root.startupFailed(1)
            }
            if (root.shuttingDown) {
                Qt.callLater(function() { Qt.quit() })
            }
        }
    }

    Kirigami.PromptDialog {
        id: staleToolsDialog
        objectName: "dialogStaleTools"
        property var tools: []
        preferredWidth: Kirigami.Units.gridUnit * 30
        title: i18nc("@title:dialog", "Steam tool update pending")
        subtitle: i18nc("@info %1 is a list of Steam tool names", "Steam on this computer has an update pending for: %1. Players may fail to launch games with a missing wineserver error until it finishes. Open Steam here, let the update complete, then start the session again.", tools.join(", "))
        standardButtons: Kirigami.Dialog.Cancel
        customFooterActions: [
            Kirigami.Action {
                objectName: "actionStartAnyway"
                text: i18nc("@action:button", "Start Anyway")
                icon.name: "media-playback-start"
                onTriggered: {
                    staleToolsDialog.close()
                    sessionRunner.startIgnoringStaleTools()
                }
            }
        ]
    }

    PairingSession {
        id: pairingSession
        sessionManager: sessionManager
        sessionRunner: sessionRunner
        settingsManager: settingsManager
    }

    PlayerStore {
        id: playerStore
    }

    HostStatus {
        id: hostStatus
    }

    MonitorManager {
        id: monitorManager
    }

    PresetManager {
        id: presetManager
        
        Component.onCompleted: {
            setHeroicConfigManager(heroicConfigManager)
            setSteamConfigManager(steamConfigManager)
        }
    }

    HeroicConfigManager {
        Component.onCompleted: {
            detectHeroicPaths()
            loadGames()
        }
        id: heroicConfigManager
    }

    SteamConfigManager {
        id: steamConfigManager
        
        Component.onCompleted: {
            refreshSourceAccounts()
        }
    }

    SteamShortcutManager {
        id: steamShortcutManager
        sessionManager: sessionManager
    }

    AudioManager {
        id: audioManager
    }

    UpdateChecker {
        id: updateChecker

        Component.onCompleted: {
            if (settingsManager.checkForUpdatesAutomatically) {
                updateChecker.checkForUpdatesOnStartup()
            }
        }

        // Only the automatic startup check notifies, so there is at most one notice per launch;
        // manual checks show their result in Settings.
        onCheckFinished: (automatic, updateAvailable, latestVersion) => {
            if (automatic && updateAvailable) {
                applicationWindow().showPassiveNotification(
                    i18nc("@info", "CouchPlay %1 is available. Open Settings to update.", latestVersion), "long")
            }
        }
    }

    globalDrawer: Kirigami.GlobalDrawer {
        id: drawer
        title: i18nc("@title", "CouchPlay")
        titleIcon: "io.github.hikaps.couchplay"
        isMenu: false
        modal: !root.wideScreen

        actions: [
            Kirigami.Action {
                objectName: "actionHome"
                Accessible.role: Accessible.Button
                Accessible.name: i18nc("@action:button", "Home")
                Accessible.onPressAction: triggered()
                icon.name: "go-home"
                text: i18nc("@action:button", "Home")
                onTriggered: pushHomePage()
            },
            Kirigami.Action {
                objectName: "actionNewSession"
                Accessible.role: Accessible.Button
                Accessible.name: i18nc("@action:button", "New Session")
                Accessible.onPressAction: triggered()
                icon.name: "list-add"
                text: i18nc("@action:button", "New Session")
                onTriggered: pushSessionSetupPage()
            },
            Kirigami.Action {
                objectName: "actionProfiles"
                Accessible.role: Accessible.Button
                Accessible.name: i18nc("@action:button", "Profiles")
                Accessible.onPressAction: triggered()
                icon.name: "bookmark"
                text: i18nc("@action:button", "Profiles")
                onTriggered: pushProfilesPage()
            },
            Kirigami.Action {
                objectName: "actionPlayers"
                Accessible.role: Accessible.Button
                Accessible.name: i18nc("@action:button", "Players")
                Accessible.onPressAction: triggered()
                icon.name: "system-users"
                text: i18nc("@action:button", "Players")
                onTriggered: pushPlayersPage()
            },
            Kirigami.Action {
                objectName: "actionSettings"
                Accessible.role: Accessible.Button
                Accessible.name: i18nc("@action:button", "Settings")
                Accessible.onPressAction: triggered()
                icon.name: "configure"
                text: i18nc("@action:button", "Settings")
                onTriggered: pushSettingsPage()
            }
        ]
    }

    pageStack.initialPage: HomePage {
        sessionManager: sessionManager
        sessionRunner: sessionRunner
        deviceManager: deviceManager
        hostStatus: hostStatus
    }

    Component {
        id: homePage
        HomePage {}
    }

    Component {
        id: sessionSetupPage
        SessionSetupPage {}
    }

    Component {
        id: deviceAssignmentPage
        DeviceAssignmentPage {}
    }

    Component {
        id: profilesPage
        ProfilesPage {}
    }

    Component {
        id: playersPage
        PlayersPage {}
    }

    Component {
        id: settingsPage
        SettingsPage {}
    }

    function pushHomePage() {
        pageStack.clear()
        pageStack.push(homePage, {
            sessionManager: sessionManager,
            sessionRunner: sessionRunner,
            deviceManager: deviceManager,
            hostStatus: hostStatus
        })
    }

    function pushSessionSetupPage() {
        pageStack.clear()
        const page = pageStack.push(sessionSetupPage, {
            sessionManager: sessionManager,
            sessionRunner: sessionRunner,
            deviceManager: deviceManager,
            monitorManager: monitorManager,
            playerStore: playerStore,
            steamConfigManager: steamConfigManager,
            heroicConfigManager: heroicConfigManager,
            presetManager: presetManager,
            audioManager: audioManager
        })
        page.openPlayersRequested.connect(pushPlayersPage)
    }

    function pushDeviceAssignmentPage() {
        pageStack.clear()
        pageStack.push(deviceAssignmentPage, {
            deviceManager: deviceManager,
            sessionManager: sessionManager,
            instanceCount: sessionManager.instanceCount
        })
    }

    function pushProfilesPage() {
        pageStack.clear()
        pageStack.push(profilesPage, {
            sessionManager: sessionManager,
            sessionRunner: sessionRunner,
            steamShortcutManager: steamShortcutManager
        })
    }

    function pushPlayersPage() {
        pageStack.clear()
        pageStack.push(playersPage, {
            playerStore: playerStore,
            pairingSession: pairingSession,
            sessionRunner: sessionRunner
        })
    }

    function pushSettingsPage() {
        pageStack.clear()
        pageStack.push(settingsPage, {
            sessionRunner: sessionRunner,
            presetManager: presetManager,
            steamConfigManager: steamConfigManager,
            settingsManager: settingsManager,
            heroicConfigManager: heroicConfigManager,
            audioManager: audioManager,
            updateChecker: updateChecker
        })
    }
}
