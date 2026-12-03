// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 CouchPlay Contributors

#pragma once

#include "LaunchTypes.h"

#include <QString>
#include <QStringList>

struct CommandLineRequest
{
    QString profileName;
    bool start = false;
    bool exitAfterSession = false;
    bool skipPairingCheck = false;
    GameSelection game;
    int quickPlayers = 0;
    QString launcher;
    QString playerInfo; // --player-info: a player name or "all"; answered without starting the GUI
    QStringList command; // everything after "--": a program and its arguments, run for every player of a --quick session
    QStringList commandEnv; // --env KEY=VALUE, repeatable: extra environment for that program
    QString commandDir; // --cwd: working directory of that program (its folder is made visible to the players)
    QStringList commandMounts; // --mount PATH[:ro|:rw|:overlay], repeatable, stored as "MODE:PATH": host folders made available to every player

    bool requested() const
    {
        return !profileName.isEmpty() || quickPlayers > 0;
    }

    /** The command as the SessionRunner takes it (argv, env, cwd), or an empty map without one. */
    QVariantMap commandVariant() const
    {
        if (command.isEmpty()) {
            return {};
        }
        return {{QStringLiteral("argv"), command},
                {QStringLiteral("env"), commandEnv},
                {QStringLiteral("cwd"), commandDir},
                {QStringLiteral("mounts"), commandMounts}};
    }
};

class CommandLineOptions
{
public:
    static CommandLineRequest parse(const QStringList &arguments, QString *errorMessage = nullptr);
};
