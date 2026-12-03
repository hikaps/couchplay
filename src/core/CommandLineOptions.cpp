// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 CouchPlay Contributors

#include "CommandLineOptions.h"

#include <QDir>
#include <QRegularExpression>

namespace
{
bool parseGame(const QString &value, GameSelection *game)
{
    const QStringList parts = value.split(QLatin1Char(':'));
    if (parts.constFirst() == QStringLiteral("steam") && parts.size() == 2) {
        static const QRegularExpression digits(QStringLiteral("^[0-9]+$"));
        if (!digits.match(parts.at(1)).hasMatch() || parts.at(1).toULongLong() == 0) {
            return false;
        }
        game->launcherId = QStringLiteral("steam");
        game->backend = QStringLiteral("native");
        game->gameId = parts.at(1);
        return true;
    }
    if (parts.constFirst() == QStringLiteral("heroic") && parts.size() >= 3) {
        static const QStringList runners = {QStringLiteral("legendary"),
                                            QStringLiteral("gog"),
                                            QStringLiteral("nile"),
                                            QStringLiteral("sideload")};
        const QString appName = QStringList(parts.mid(2)).join(QLatin1Char(':'));
        if (!runners.contains(parts.at(1)) || appName.isEmpty()) {
            return false;
        }
        game->launcherId = QStringLiteral("heroic");
        game->backend = parts.at(1);
        game->gameId = appName;
        return true;
    }
    return false;
}
} // namespace

CommandLineRequest CommandLineOptions::parse(const QStringList &arguments, QString *errorMessage)
{
    CommandLineRequest request;
    if (errorMessage) {
        errorMessage->clear();
    }

    auto fail = [errorMessage](const QString &message) {
        if (errorMessage) {
            *errorMessage = message;
        }
    };

    int index = 0;
    if (!arguments.isEmpty() && !arguments.constFirst().startsWith(QLatin1Char('-'))) {
        index = 1;
    }
    for (; index < arguments.size(); ++index) {
        const QString argument = arguments.at(index);
        if (argument == QStringLiteral("--profile") || argument == QStringLiteral("-p")) {
            if (!request.profileName.isEmpty() || index + 1 >= arguments.size()
                || arguments.at(index + 1).isEmpty()
                || arguments.at(index + 1).startsWith(QLatin1Char('-'))) {
                fail(QStringLiteral("--profile requires exactly one profile name"));
                return {};
            }
            request.profileName = arguments.at(++index);
        } else if (argument == QStringLiteral("--start")) {
            if (request.start) {
                fail(QStringLiteral("--start was specified more than once"));
                return {};
            }
            request.start = true;
        } else if (argument == QStringLiteral("--exit-after-session")) {
            if (request.exitAfterSession) {
                fail(QStringLiteral("--exit-after-session was specified more than once"));
                return {};
            }
            request.exitAfterSession = true;
        } else if (argument == QStringLiteral("--skip-pairing-check")) {
            if (request.skipPairingCheck) {
                fail(QStringLiteral("--skip-pairing-check was specified more than once"));
                return {};
            }
            request.skipPairingCheck = true;
        } else if (argument == QStringLiteral("--game")) {
            if (!request.game.isEmpty() || index + 1 >= arguments.size() || arguments.at(index + 1).isEmpty()
                || arguments.at(index + 1).startsWith(QLatin1Char('-'))) {
                fail(QStringLiteral("--game requires exactly one LAUNCHER:ID value"));
                return {};
            }
            const QString value = arguments.at(++index);
            if (!parseGame(value, &request.game)) {
                fail(QStringLiteral("Invalid --game value: %1 (expected steam:APPID or heroic:RUNNER:APPNAME)")
                         .arg(value));
                return {};
            }
        } else if (argument == QStringLiteral("--quick")) {
            bool ok = false;
            const int players = (request.quickPlayers == 0 && index + 1 < arguments.size()
                                 && !arguments.at(index + 1).startsWith(QLatin1Char('-')))
                ? arguments.at(index + 1).toInt(&ok)
                : 0;
            if (!ok || players < 2 || players > 4) {
                fail(QStringLiteral("--quick requires a player count from 2 to 4"));
                return {};
            }
            request.quickPlayers = players;
            ++index;
        } else if (argument == QStringLiteral("--launcher")) {
            if (!request.launcher.isEmpty() || index + 1 >= arguments.size() || arguments.at(index + 1).isEmpty()
                || arguments.at(index + 1).startsWith(QLatin1Char('-'))) {
                fail(QStringLiteral("--launcher requires exactly one launcher name or id"));
                return {};
            }
            request.launcher = arguments.at(++index);
        } else if (argument == QStringLiteral("--")) {
            request.command = arguments.mid(index + 1);
            if (request.command.isEmpty() || request.command.constFirst().isEmpty()) {
                fail(QStringLiteral("-- requires a command to run"));
                return {};
            }
            if (request.command.constFirst().contains(QLatin1Char('='))) {
                fail(QStringLiteral("The program after -- cannot contain '=' (env would read it as a variable)"));
                return {};
            }
            break;
        } else if (argument == QStringLiteral("--env")) {
            static const QRegularExpression assignment(QStringLiteral("^[A-Za-z_][A-Za-z0-9_]*="));
            if (index + 1 >= arguments.size() || !assignment.match(arguments.at(index + 1)).hasMatch()) {
                fail(QStringLiteral("--env requires a KEY=VALUE pair"));
                return {};
            }
            request.commandEnv.append(arguments.at(++index));
        } else if (argument == QStringLiteral("--cwd")) {
            if (!request.commandDir.isEmpty() || index + 1 >= arguments.size()
                || !arguments.at(index + 1).startsWith(QLatin1Char('/'))) {
                fail(QStringLiteral("--cwd requires exactly one absolute directory"));
                return {};
            }
            request.commandDir = arguments.at(++index);
        } else if (argument == QStringLiteral("--mount")) {
            if (index + 1 >= arguments.size() || !arguments.at(index + 1).startsWith(QLatin1Char('/'))) {
                fail(QStringLiteral("--mount requires an absolute path, optionally followed by :ro, :rw or :overlay"));
                return {};
            }
            // PATH[:ro|:rw|:overlay]; a colon that is not one of these suffixes belongs to the path
            const QString value = arguments.at(++index);
            QString path = value;
            QString mode = QStringLiteral("ro");
            const qsizetype colon = value.lastIndexOf(QLatin1Char(':'));
            if (colon > 0) {
                const QString suffix = value.mid(colon + 1);
                if (suffix == QStringLiteral("ro") || suffix == QStringLiteral("rw") || suffix == QStringLiteral("overlay")) {
                    path = value.left(colon);
                    mode = suffix;
                }
            }
            path = QDir::cleanPath(path);
            for (const QString &existing : std::as_const(request.commandMounts)) {
                if (existing.mid(existing.indexOf(QLatin1Char(':')) + 1) == path) {
                    fail(QStringLiteral("--mount %1 is given more than once").arg(path));
                    return {};
                }
            }
            request.commandMounts.append(mode + QLatin1Char(':') + path);
        } else if (argument == QStringLiteral("--player-info")) {
            if (!request.playerInfo.isEmpty() || index + 1 >= arguments.size() || arguments.at(index + 1).isEmpty()
                || arguments.at(index + 1).startsWith(QLatin1Char('-'))) {
                fail(QStringLiteral("--player-info requires a player name or \"all\""));
                return {};
            }
            request.playerInfo = arguments.at(++index);
        } else {
            fail(QStringLiteral("Unknown command-line argument: %1").arg(argument));
            return {};
        }
    }

    if (!request.playerInfo.isEmpty()
        && (!request.profileName.isEmpty() || request.quickPlayers > 0 || request.start || request.exitAfterSession
            || request.skipPairingCheck || !request.game.isEmpty() || !request.launcher.isEmpty()
            || !request.command.isEmpty() || !request.commandEnv.isEmpty() || !request.commandDir.isEmpty()
            || !request.commandMounts.isEmpty())) {
        fail(QStringLiteral("--player-info cannot be combined with other options"));
        return {};
    }

    const bool hasCommand = !request.command.isEmpty();
    if (!hasCommand && (!request.commandEnv.isEmpty() || !request.commandDir.isEmpty() || !request.commandMounts.isEmpty())) {
        fail(QStringLiteral("--env, --cwd and --mount require a command after --"));
        return {};
    }
    if (hasCommand && request.quickPlayers == 0) {
        fail(QStringLiteral("A command after -- requires --quick"));
        return {};
    }
    if (hasCommand && (!request.game.isEmpty() || !request.launcher.isEmpty())) {
        fail(QStringLiteral("A command after -- cannot be combined with --game or --launcher"));
        return {};
    }

    if (request.quickPlayers > 0) {
        if (!request.profileName.isEmpty()) {
            fail(QStringLiteral("--quick cannot be combined with --profile"));
            return {};
        }
        if (request.game.isEmpty() && request.launcher.isEmpty() && !hasCommand) {
            fail(QStringLiteral("--quick requires --launcher, --game or a command after --"));
            return {};
        }
        request.start = true; // a quick session always starts; an explicit --start is accepted too
    }

    if (request.start && !request.requested()) {
        fail(QStringLiteral("--start requires --profile or --quick"));
        return {};
    }
    if (request.exitAfterSession && (!request.start || !request.requested())) {
        fail(QStringLiteral("--exit-after-session requires --profile and --start, or --quick"));
        return {};
    }
    if (request.skipPairingCheck && (!request.start || !request.requested())) {
        fail(QStringLiteral("--skip-pairing-check requires --profile and --start, or --quick"));
        return {};
    }
    if (!request.game.isEmpty() && (!request.start || !request.requested())) {
        fail(QStringLiteral("--game requires --profile and --start, or --quick"));
        return {};
    }
    if (!request.launcher.isEmpty() && (!request.start || !request.requested())) {
        fail(QStringLiteral("--launcher requires --profile and --start, or --quick"));
        return {};
    }
    return request;
}
