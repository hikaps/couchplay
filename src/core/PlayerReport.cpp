// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 hikaps

#include "PlayerReport.h"

#include "HostProcess.h"
#include "PlayerStore.h"
#include "SunshineConfig.h"

#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QJsonArray>

namespace
{
QFileInfoList subDirs(const QString &path)
{
    return QDir(path).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
}

QString modified(const QFileInfo &info)
{
    return info.lastModified().toUTC().toString(Qt::ISODate);
}

QJsonObject describeSteam(const QString &home)
{
    const QString steam = home + QStringLiteral("/.local/share/Steam");
    QJsonArray accounts;
    for (const QFileInfo &account : subDirs(steam + QStringLiteral("/userdata"))) {
        accounts.append(QJsonObject{
            {QStringLiteral("id"), account.fileName()},
            {QStringLiteral("shortcutsVdf"),
             QFileInfo::exists(account.filePath() + QStringLiteral("/config/shortcuts.vdf"))},
        });
    }
    QJsonArray prefixes;
    for (const QFileInfo &prefix : subDirs(steam + QStringLiteral("/steamapps/compatdata"))) {
        prefixes.append(QJsonObject{
            {QStringLiteral("appId"), prefix.fileName()},
            {QStringLiteral("path"), prefix.filePath()},
            {QStringLiteral("hasPfx"), QFileInfo(prefix.filePath() + QStringLiteral("/pfx")).isDir()},
            {QStringLiteral("modified"), modified(prefix)},
        });
    }
    return {
        {QStringLiteral("root"), steam},
        {QStringLiteral("exists"), QFileInfo(steam).isDir()},
        {QStringLiteral("accounts"), accounts},
        {QStringLiteral("protonPrefixes"), prefixes},
    };
}

QJsonObject describeHeroic(const QString &home)
{
    QJsonArray prefixes;
    for (const QFileInfo &prefix : subDirs(home + QStringLiteral("/Games/Heroic/Prefixes/default"))) {
        prefixes.append(QJsonObject{
            {QStringLiteral("name"), prefix.fileName()},
            {QStringLiteral("path"), prefix.filePath()},
            {QStringLiteral("modified"), modified(prefix)},
        });
    }
    return {{QStringLiteral("prefixes"), prefixes}};
}

QJsonArray describeLayers(const QString &playerDir)
{
    QJsonArray layers;
    for (const QFileInfo &layer : subDirs(playerDir + QStringLiteral("/layers"))) {
        const int entries = QDir(layer.filePath() + QStringLiteral("/upper"))
                                .entryList(QDir::AllEntries | QDir::System | QDir::Hidden | QDir::NoDotAndDotDot)
                                .size();
        layers.append(QJsonObject{
            {QStringLiteral("key"), layer.fileName()},
            {QStringLiteral("path"), layer.filePath()},
            {QStringLiteral("upperEntries"), entries},
        });
    }
    return layers;
}

QJsonObject describeSunshine(const QString &name)
{
    const QString state = SunshineConfig::stateDirectory(name);
    const bool exists = QFileInfo(state).isDir();
    return {
        {QStringLiteral("stateDir"), state},
        {QStringLiteral("exists"), exists},
        {QStringLiteral("pairedClients"), exists ? SunshineConfig::pairedClientCount(name) : 0},
    };
}
} // namespace

QJsonObject PlayerReport::build(const QStringList &names)
{
    const QString root = PlayerStore::rootDir();
    QJsonArray players;
    for (const QString &name : names) {
        const QString home = PlayerStore::homeDir(name);
        if (home.isEmpty()) {
            continue;
        }
        players.append(QJsonObject{
            {QStringLiteral("name"), name},
            {QStringLiteral("home"), home},
            {QStringLiteral("homeExists"), QFileInfo(home).isDir()},
            {QStringLiteral("steam"), describeSteam(home)},
            {QStringLiteral("heroic"), describeHeroic(home)},
            {QStringLiteral("layers"), describeLayers(root + QLatin1Char('/') + name)},
            {QStringLiteral("sunshine"), describeSunshine(name)},
        });
    }
    return {
        {QStringLiteral("schemaVersion"), 1},
        {QStringLiteral("playersRoot"), root},
        {QStringLiteral("playersRootExists"), QFileInfo(root).isDir()},
        {QStringLiteral("flatpak"), HostProcess::runningInFlatpak()},
        {QStringLiteral("players"), players},
    };
}
