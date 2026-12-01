// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 hikaps

#include "PlayerReport.h"

#include "HostProcess.h"
#include "PlayerStore.h"
#include "SunshineConfig.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>

namespace
{
void add(QString &out, int indent, const QString &text)
{
    out += QString(indent * 2, QLatin1Char(' ')) + text + QLatin1Char('\n');
}

QString yesNo(bool value)
{
    return value ? QStringLiteral("yes") : QStringLiteral("no");
}

QString notCreated(const QString &path)
{
    return QFileInfo(path).isDir() ? QString() : QStringLiteral(" (not created yet)");
}

QFileInfoList subDirs(const QString &path)
{
    return QDir(path).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
}

QString modified(const QFileInfo &info)
{
    return info.lastModified().toString(QStringLiteral("yyyy-MM-dd HH:mm"));
}

void describeSteam(QString &out, const QString &home)
{
    const QString steam = home + QStringLiteral("/.local/share/Steam");
    add(out, 1, QStringLiteral("steam: %1%2").arg(steam, notCreated(steam)));
    for (const QFileInfo &account : subDirs(steam + QStringLiteral("/userdata"))) {
        const bool shortcuts = QFileInfo::exists(account.filePath() + QStringLiteral("/config/shortcuts.vdf"));
        add(out, 2, QStringLiteral("userdata/%1  shortcuts.vdf: %2").arg(account.fileName(), yesNo(shortcuts)));
    }
    const QFileInfoList prefixes = subDirs(steam + QStringLiteral("/steamapps/compatdata"));
    add(out, 2, QStringLiteral("proton prefixes: %1").arg(prefixes.size()));
    for (const QFileInfo &prefix : prefixes) {
        const bool hasPfx = QFileInfo(prefix.filePath() + QStringLiteral("/pfx")).isDir();
        add(out, 3, QStringLiteral("%1  pfx: %2  modified %3").arg(prefix.fileName(), yesNo(hasPfx), modified(prefix)));
    }
}

void describeHeroic(QString &out, const QString &home)
{
    const QFileInfoList prefixes = subDirs(home + QStringLiteral("/Games/Heroic/Prefixes/default"));
    add(out, 1, QStringLiteral("heroic prefixes: %1").arg(prefixes.size()));
    for (const QFileInfo &prefix : prefixes) {
        add(out, 2, QStringLiteral("%1  modified %2").arg(prefix.fileName(), modified(prefix)));
    }
}

// The layer key is a hash of the library path, so it cannot be mapped back to a library; the entry count of the
// upper directory tells whether the player changed anything in it (whiteouts count as entries).
void describeLayers(QString &out, const QString &playerDir)
{
    const QFileInfoList layers = subDirs(playerDir + QStringLiteral("/layers"));
    add(out, 1, QStringLiteral("library layers: %1").arg(layers.size()));
    for (const QFileInfo &layer : layers) {
        const int entries = QDir(layer.filePath() + QStringLiteral("/upper"))
                                .entryList(QDir::AllEntries | QDir::System | QDir::Hidden | QDir::NoDotAndDotDot)
                                .size();
        add(out, 2, QStringLiteral("%1  upper entries: %2").arg(layer.fileName()).arg(entries));
    }
}

void describeSunshine(QString &out, const QString &name)
{
    const QString state = SunshineConfig::stateDirectory(name);
    add(out, 1, QStringLiteral("sunshine state: %1%2").arg(state, notCreated(state)));
    if (QFileInfo(state).isDir()) {
        add(out, 2, QStringLiteral("paired clients: %1").arg(SunshineConfig::pairedClientCount(name)));
    }
}
} // namespace

QString PlayerReport::build(const QStringList &names)
{
    QString out;
    const QString root = PlayerStore::rootDir();
    add(out, 0, QStringLiteral("players root: %1%2").arg(root, QFileInfo(root).isDir() ? QString() : QStringLiteral(" (missing)")));
    add(out, 0, QStringLiteral("flatpak: %1").arg(yesNo(HostProcess::runningInFlatpak())));
    add(out, 0, QStringLiteral("players shown: %1").arg(names.size()));
    for (const QString &name : names) {
        const QString home = PlayerStore::homeDir(name);
        if (home.isEmpty()) {
            continue;
        }
        out += QLatin1Char('\n');
        add(out, 0, name);
        add(out, 1, QStringLiteral("home: %1%2").arg(home, notCreated(home)));
        describeSteam(out, home);
        describeHeroic(out, home);
        describeLayers(out, root + QLatin1Char('/') + name);
        describeSunshine(out, name);
    }
    return out;
}
