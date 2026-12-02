// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2024 hikaps

#include <QApplication>
#include <QCommandLineParser>
#include <QJsonArray>
#include <QJsonDocument>
#include <QDebug>
#include <QDir>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QStandardPaths>
#include <QtQml>

#include <KIconTheme>
#include <KLocalizedContext>
#include <KDBusService>
#include <KLocalizedString>

#include <vector>
#include <memory>

#include "couchplay-version.h"
#include "couchplay-buildinfo.h"

#include "core/AudioManager.h"
#include "core/DeviceManager.h"
#include "core/GamescopeInstance.h"
#include "core/Logging.h"
#include "core/MonitorManager.h"
#include "core/PresetManager.h"
#include "core/SessionManager.h"
#include "core/SessionRunner.h"
#include "core/CommandLineBridge.h"
#include "core/CommandLineOptions.h"
#include "core/SignalBridge.h"
#include "core/PlayerReport.h"
#include "core/PlayerStore.h"

#include <QFile>
#include <QJsonDocument>
#include <QTextStream>
#include <cstdio>
#include <QDateTime>
#include <QStandardPaths>
#include <QWindow>

// Custom message handler to filter noisy Qt warnings
static QtMessageHandler s_originalHandler = nullptr;
static std::unique_ptr<RotatingFileLogger> s_fileLogger;

void couchplayMessageHandler(QtMsgType type, const QMessageLogContext &context, const QString &msg)
{
    // Suppress QStandardPaths permission warnings (common on Bazzite/immutable distros with 0710 permissions)
    if (type == QtWarningMsg
        && msg.contains(QStringLiteral("QStandardPaths: wrong permissions on runtime directory"))) {
        return;
    }

    // Logs get pasted into GitHub issues, so personal data is masked before it reaches any sink.
    // COUCHPLAY_LOG_RAW=1 turns that off for local debugging.
    static const bool raw = qEnvironmentVariableIntValue("COUCHPLAY_LOG_RAW") != 0;
    const QString clean = raw ? msg : LogRedactor::redact(msg);

    // Beta channel: mirror every message to the rotating file sink (no-op when null).
    if (s_fileLogger) {
        s_fileLogger->write(type, context, clean);
    }
    if (s_originalHandler) {
        s_originalHandler(type, context, clean);
    }
}

// --player-info: print what is stored for players as JSON (schema in PlayerReport.h) and exit, so other tools can use
// it. Paths are real, not masked. It needs no GUI, so it also works over SSH and next to a running CouchPlay.
static int printPlayerInfo(int &argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("hikaps"));
    QCoreApplication::setOrganizationDomain(QStringLiteral("github.com"));
    QCoreApplication::setApplicationName(QStringLiteral("CouchPlay"));

    QString parseError;
    const QStringList arguments = QStringList{QStringLiteral("couchplay")} + app.arguments().mid(1);
    const CommandLineRequest request = CommandLineOptions::parse(arguments, &parseError);
    if (!parseError.isEmpty()) {
        QTextStream(stderr) << parseError << '\n';
        return 2;
    }

    PlayerStore store;
    QStringList names = store.players();
    if (request.playerInfo != QStringLiteral("all")) {
        if (!store.exists(request.playerInfo)) {
            const QString known = names.isEmpty() ? QStringLiteral("none") : names.join(QStringLiteral(", "));
            QTextStream(stderr) << QStringLiteral("No player named \"%1\". Players: %2\n").arg(request.playerInfo, known);
            return 1;
        }
        names = {request.playerInfo};
    }
    const QByteArray json = QJsonDocument(PlayerReport::build(names)).toJson(QJsonDocument::Indented);
    if (std::fwrite(json.constData(), 1, static_cast<size_t>(json.size()), stdout) != static_cast<size_t>(json.size())
        || std::fflush(stdout) != 0) {
        QTextStream(stderr) << "Could not write the report to stdout\n";
        return 1;
    }
    return 0;
}

namespace
{
const QByteArray s_commandMarker = QByteArrayLiteral("--couchplay-command=");

// Qt consumes options such as -platform anywhere in argv, even after "--", so the words of a command after "--" reach
// QApplication (and the D-Bus forwarding of a second instance) as one opaque JSON argument; this puts them back.
QStringList expandCommandArgument(const QStringList &arguments)
{
    QStringList expanded;
    for (const QString &argument : arguments) {
        if (!argument.startsWith(QString::fromLatin1(s_commandMarker))) {
            expanded.append(argument);
            continue;
        }
        expanded.append(QStringLiteral("--"));
        const QJsonDocument document = QJsonDocument::fromJson(argument.mid(s_commandMarker.size()).toUtf8());
        for (const QJsonValue &word : document.array()) {
            expanded.append(word.toString());
        }
    }
    return expanded;
}
} // namespace

int main(int argc, char *argv[])
{
    s_originalHandler = qInstallMessageHandler(couchplayMessageHandler);

    // Decided on the raw argv, before any GUI setup, so the command never needs a display; a bad command line is
    // reported by printPlayerInfo itself.
    for (int i = 1; i < argc && qstrcmp(argv[i], "--") != 0; ++i) { // after "--" the arguments belong to the command
        if (qstrcmp(argv[i], "--player-info") == 0) {
            return printPlayerInfo(argc, argv);
        }
    }

    KIconTheme::initTheme();

    std::vector<QByteArray> packedStorage;
    std::vector<char *> packedArgv;
    int qtArgc = argc;
    char **qtArgv = argv;
    int separator = 1;
    while (separator < argc && qstrcmp(argv[separator], "--") != 0) {
        ++separator;
    }
    if (separator + 1 < argc) {
        QStringList command;
        for (int i = separator + 1; i < argc; ++i) {
            command.append(QString::fromLocal8Bit(argv[i]));
        }
        packedStorage.push_back(s_commandMarker + QJsonDocument(QJsonArray::fromStringList(command)).toJson(QJsonDocument::Compact));
        for (int i = 0; i < separator; ++i) {
            packedArgv.push_back(argv[i]);
        }
        packedArgv.push_back(packedStorage.front().data());
        packedArgv.push_back(nullptr);
        qtArgc = static_cast<int>(packedArgv.size()) - 1;
        qtArgv = packedArgv.data();
    }

    QApplication app(qtArgc, qtArgv);
    KLocalizedString::setApplicationDomain("couchplay");
    QApplication::setOrganizationName(QStringLiteral("hikaps"));
    QApplication::setOrganizationDomain(QStringLiteral("github.com"));
    QApplication::setApplicationName(QStringLiteral("CouchPlay"));
    QApplication::setApplicationVersion(QStringLiteral(COUCHPLAY_DISPLAY_VERSION));
    QApplication::setDesktopFileName(QStringLiteral("io.github.hikaps.couchplay"));
    QApplication::setWindowIcon(QIcon::fromTheme(QStringLiteral("io.github.hikaps.couchplay")));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Run split-screen gaming sessions"));
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addOption({{QStringLiteral("p"), QStringLiteral("profile")},
                      QStringLiteral("Load a saved profile"),
                      QStringLiteral("name")});
    parser.addOption({QStringLiteral("start"), QStringLiteral("Start the loaded profile session")});
    parser.addOption({QStringLiteral("exit-after-session"), QStringLiteral("Exit after the session and post hook finish")});
    parser.addOption({QStringLiteral("skip-pairing-check"),
                      QStringLiteral("Start streaming players even without a paired Moonlight client")});
    parser.addOption({QStringLiteral("game"),
                      QStringLiteral("Override the profile's game for matching players (steam:APPID or heroic:RUNNER:APPNAME)"),
                      QStringLiteral("launcher:id")});
    parser.addOption({QStringLiteral("quick"),
                      QStringLiteral("Start a quick session for 2-4 new players without a profile (requires --launcher, "
                                     "--game or a command after --)"),
                      QStringLiteral("players")});
    parser.addOption({QStringLiteral("env"),
                      QStringLiteral("With a command after --: an environment variable for it (repeatable)"),
                      QStringLiteral("KEY=VALUE")});
    parser.addOption({QStringLiteral("cwd"),
                      QStringLiteral("With a command after --: its working directory (made visible to the players)"),
                      QStringLiteral("directory")});
    parser.addOption({QStringLiteral("mount"),
                      QStringLiteral("With a command after --: a host folder the players need (repeatable), as "
                                     "PATH[:ro|:rw|:overlay]. ro (default) is read-only, rw is shared read-write, "
                                     "overlay gives each player a private writable layer. rw and overlay need an "
                                     "existing folder, anywhere on the host"),
                      QStringLiteral("path")});
    parser.addPositionalArgument(QStringLiteral("command"),
                                 QStringLiteral("With --quick: a program and its arguments to run for every player, "
                                                "e.g. --quick 2 -- umu-run /path/to/game.exe"),
                                 QStringLiteral("[-- command [args...]]"));
    parser.addOption({QStringLiteral("launcher"),
                      QStringLiteral("Launcher for players without one: a launcher name or id from Settings"),
                      QStringLiteral("name-or-id")});
    parser.addOption({QStringLiteral("player-info"),
                      QStringLiteral("Print what is stored for a player (home, Steam prefixes, Wine prefixes of Heroic, "
                                     "Lutris and Bottles, library layers, Sunshine state) as JSON and exit"),
                      QStringLiteral("name|all")});
    parser.process(expandCommandArgument(app.arguments()));

    QString parseError;
    const CommandLineRequest initialRequest = CommandLineOptions::parse(expandCommandArgument(app.arguments()), &parseError);
    if (!parseError.isEmpty()) {
        qCritical().noquote() << parseError;
        return 2;
    }
    KDBusService service(KDBusService::Unique);
    if (!service.isRegistered()) {
        qWarning() << "CouchPlay singleton unavailable:" << service.errorMessage();
    }

#ifdef COUCHPLAY_BETA
    // Beta channel: enable all couchplay.* debug categories and mirror to a rotating file.
    // QT_LOGGING_RULES still overrides this (env var > setFilterRules).
    QLoggingCategory::setFilterRules(QStringLiteral("couchplay.*=true"));
    const QString logDir = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + QStringLiteral("/logs");
    QDir().mkpath(logDir);
    s_fileLogger = std::make_unique<RotatingFileLogger>(logDir + QStringLiteral("/couchplay.log"));
    if (!s_fileLogger->open()) {
        s_fileLogger.reset(); // file logging unavailable; console (verbose) still works
    }
#else
    // Prod channel: keep category defaults (warnings only). QT_LOGGING_RULES still works.
#endif

    // Set Qt Quick style
    QApplication::setStyle(QStringLiteral("breeze"));
    if (qEnvironmentVariableIsEmpty("QT_QUICK_CONTROLS_STYLE")) {
        QQuickStyle::setStyle(QStringLiteral("org.kde.desktop"));
    }

    QQmlApplicationEngine engine;
    CommandLineBridge commandLineBridge;
    engine.rootContext()->setContextProperty(QStringLiteral("commandLineBridge"), &commandLineBridge);
    engine.setInitialProperties({
        {QStringLiteral("startupProfileName"), initialRequest.profileName},
        {QStringLiteral("startupStart"), initialRequest.start},
        {QStringLiteral("startupExitAfterSession"), initialRequest.exitAfterSession},
        {QStringLiteral("startupSkipPairingCheck"), initialRequest.skipPairingCheck},
        {QStringLiteral("startupGame"), initialRequest.game.toVariant()},
        {QStringLiteral("startupQuickPlayers"), initialRequest.quickPlayers},
        {QStringLiteral("startupLauncher"), initialRequest.launcher},
        {QStringLiteral("startupCommand"), initialRequest.commandVariant()},
    });
    engine.rootContext()->setContextObject(new KLocalizedContext(&engine));
    engine.loadFromModule("io.github.hikaps.couchplay", "Main");
    if (engine.rootObjects().isEmpty()) {
        qCritical() << "CouchPlay QML root failed to load";
        return -1;
    }

    QObject *root = engine.rootObjects().constFirst();
    SignalBridge signalBridge;
    QObject::connect(&signalBridge, &SignalBridge::terminationRequested, root, [root](int signalNumber) {
        qInfo() << "Received signal" << signalNumber << "- stopping session and quitting";
        QMetaObject::invokeMethod(root, "requestShutdown");
    });
    QObject::connect(root, SIGNAL(startupFailed(int)), &app, SLOT(exit(int)));
    QObject::connect(&service,
                     &KDBusService::activateRequested,
                     root,
                     [root, &service, &commandLineBridge](const QStringList &arguments, const QString &workingDirectory) {
                         Q_UNUSED(workingDirectory)
                         if (auto *window = qobject_cast<QWindow *>(root)) {
                             window->show();
                             window->raise();
                             window->requestActivate();
                         }
                         if (arguments.isEmpty()) {
                             return;
                         }
                         QString forwardedError;
                         const CommandLineRequest request = CommandLineOptions::parse(expandCommandArgument(arguments), &forwardedError);
                         if (!forwardedError.isEmpty()) {
                             qWarning().noquote() << forwardedError;
                             service.setExitValue(2);
                             return;
                         }
                         if (!request.requested()) {
                             return;
                         }
                         commandLineBridge.setRequestAccepted(false);
                         Q_EMIT commandLineBridge.launchRequested(request.profileName,
                                                                  request.start,
                                                                  request.exitAfterSession,
                                                                  request.skipPairingCheck,
                                                                  request.game.toVariant(),
                                                                  request.quickPlayers,
                                                                  request.launcher,
                                                                  request.commandVariant());
                         service.setExitValue(commandLineBridge.requestAccepted() ? 0 : 2);
                     },
                     Qt::DirectConnection);

    return app.exec();
}
