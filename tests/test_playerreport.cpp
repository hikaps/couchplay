// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 hikaps

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QStandardPaths>
#include <QTemporaryDir>
#include <QTest>

#include "../src/core/PlayerReport.h"
#include "../src/core/PlayerStore.h"
#include "../src/core/SunshineConfig.h"

class TestPlayerReport : public QObject
{
    Q_OBJECT

private Q_SLOTS:
    void initTestCase();
    void init();
    void cleanup();

    void listsStoredPlayerData();
    void bareNewPlayerShowsNothingStored();
    void neverCreatesDirectories();
    void oneEntryPerRequestedPlayer();

private:
    static void touch(const QString &path);
    static QJsonObject player(const QJsonObject &report, int index = 0);

    QTemporaryDir m_home;
    QByteArray m_flatpakBefore;
    bool m_flatpakWasSet = false;
};

void TestPlayerReport::initTestCase()
{
    QStandardPaths::setTestModeEnabled(true);
}

void TestPlayerReport::init()
{
    QVERIFY(m_home.isValid());
    // Fresh HOME per test, native layout (FLATPAK_ID would switch the root to AppDataLocation).
    m_flatpakWasSet = qEnvironmentVariableIsSet("FLATPAK_ID");
    m_flatpakBefore = qgetenv("FLATPAK_ID");
    qunsetenv("FLATPAK_ID");
    qputenv("HOME", m_home.path().toUtf8());
    QDir(m_home.path()).removeRecursively();
    QDir().mkpath(m_home.path());
}

void TestPlayerReport::cleanup()
{
    if (m_flatpakWasSet) {
        qputenv("FLATPAK_ID", m_flatpakBefore);
    }
}

void TestPlayerReport::touch(const QString &path)
{
    QDir().mkpath(QFileInfo(path).path());
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
}

QJsonObject TestPlayerReport::player(const QJsonObject &report, int index)
{
    return report.value(QStringLiteral("players")).toArray().at(index).toObject();
}

void TestPlayerReport::listsStoredPlayerData()
{
    PlayerStore store;
    QVERIFY(store.createPlayer(QStringLiteral("couch2")));
    const QString home = PlayerStore::homeDir(QStringLiteral("couch2"));
    const QString steam = home + QStringLiteral("/.local/share/Steam");
    touch(steam + QStringLiteral("/userdata/123/config/shortcuts.vdf"));
    QDir().mkpath(steam + QStringLiteral("/userdata/456"));
    QDir().mkpath(steam + QStringLiteral("/steamapps/compatdata/440/pfx"));
    QDir().mkpath(steam + QStringLiteral("/steamapps/compatdata/570"));
    QDir().mkpath(home + QStringLiteral("/Games/Heroic/Prefixes/default/SomeGame/drive_c"));
    QDir().mkpath(home + QStringLiteral("/Games/Heroic/Prefixes/default/NotAPrefix"));
    QDir().mkpath(home + QStringLiteral("/Games/LutrisGame/drive_c"));
    QDir().mkpath(home + QStringLiteral("/Games/.HiddenGame/drive_c"));
    QDir().mkpath(home + QStringLiteral("/Games/PlainGameFolder"));
    QDir().mkpath(home + QStringLiteral("/.local/share/bottles/bottles/MyBottle/drive_c"));
    const QString layer = PlayerStore::layerDir(QStringLiteral("couch2"), QStringLiteral("/lib/one"));
    QDir().mkpath(layer + QStringLiteral("/upper/common"));
    touch(layer + QStringLiteral("/upper/file"));
    QDir().mkpath(SunshineConfig::stateDirectory(QStringLiteral("couch2")));

    const QJsonObject report = PlayerReport::build({QStringLiteral("couch2")});

    QCOMPARE(report.value(QStringLiteral("schemaVersion")).toInt(), 1);
    QCOMPARE(report.value(QStringLiteral("playersRoot")).toString(), PlayerStore::rootDir());
    QVERIFY(report.value(QStringLiteral("playersRootExists")).toBool());
    QVERIFY(!report.value(QStringLiteral("flatpak")).toBool());

    const QJsonObject p = player(report);
    QCOMPARE(p.value(QStringLiteral("name")).toString(), QStringLiteral("couch2"));
    QCOMPARE(p.value(QStringLiteral("home")).toString(), home);
    QVERIFY(p.value(QStringLiteral("homeExists")).toBool());

    const QJsonObject steamInfo = p.value(QStringLiteral("steam")).toObject();
    QCOMPARE(steamInfo.value(QStringLiteral("root")).toString(), steam);
    QVERIFY(steamInfo.value(QStringLiteral("exists")).toBool());
    const QJsonArray accounts = steamInfo.value(QStringLiteral("accounts")).toArray();
    QCOMPARE(accounts.size(), 2);
    QCOMPARE(accounts.at(0).toObject().value(QStringLiteral("id")).toString(), QStringLiteral("123"));
    QVERIFY(accounts.at(0).toObject().value(QStringLiteral("shortcutsVdf")).toBool());
    QCOMPARE(accounts.at(1).toObject().value(QStringLiteral("id")).toString(), QStringLiteral("456"));
    QVERIFY(!accounts.at(1).toObject().value(QStringLiteral("shortcutsVdf")).toBool());
    const QJsonArray prefixes = steamInfo.value(QStringLiteral("protonPrefixes")).toArray();
    QCOMPARE(prefixes.size(), 2);
    QCOMPARE(prefixes.at(0).toObject().value(QStringLiteral("appId")).toString(), QStringLiteral("440"));
    QVERIFY(prefixes.at(0).toObject().value(QStringLiteral("hasPfx")).toBool());
    QCOMPARE(prefixes.at(0).toObject().value(QStringLiteral("path")).toString(),
             steam + QStringLiteral("/steamapps/compatdata/440"));
    QVERIFY(!prefixes.at(1).toObject().value(QStringLiteral("hasPfx")).toBool());
    QVERIFY(QDateTime::fromString(prefixes.at(0).toObject().value(QStringLiteral("modified")).toString(), Qt::ISODate)
                .isValid());

    const QJsonObject launchers = p.value(QStringLiteral("launchers")).toObject();
    const auto prefixNames = [&](const QString &launcher) {
        QStringList names;
        for (const QJsonValue &prefix : launchers.value(launcher).toObject().value(QStringLiteral("prefixes")).toArray()) {
            names << prefix.toObject().value(QStringLiteral("name")).toString();
        }
        return names;
    };
    QCOMPARE(prefixNames(QStringLiteral("heroic")), QStringList{QStringLiteral("SomeGame")});
    QCOMPARE(prefixNames(QStringLiteral("lutris")), (QStringList{QStringLiteral(".HiddenGame"), QStringLiteral("LutrisGame")}));
    QCOMPARE(prefixNames(QStringLiteral("bottles")), QStringList{QStringLiteral("MyBottle")});
    QVERIFY(launchers.value(QStringLiteral("bottles")).toObject().value(QStringLiteral("exists")).toBool());
    QVERIFY(!launchers.value(QStringLiteral("heroic")).toObject().value(QStringLiteral("exists")).toBool());

    const QJsonArray layers = p.value(QStringLiteral("layers")).toArray();
    QCOMPARE(layers.size(), 1);
    QCOMPARE(layers.at(0).toObject().value(QStringLiteral("key")).toString(), QFileInfo(layer).fileName());
    QCOMPARE(layers.at(0).toObject().value(QStringLiteral("path")).toString(), layer);
    QCOMPARE(layers.at(0).toObject().value(QStringLiteral("upperEntries")).toInt(), 2);

    const QJsonObject sunshine = p.value(QStringLiteral("sunshine")).toObject();
    QCOMPARE(sunshine.value(QStringLiteral("stateDir")).toString(), SunshineConfig::stateDirectory(QStringLiteral("couch2")));
    QVERIFY(sunshine.value(QStringLiteral("exists")).toBool());
    QCOMPARE(sunshine.value(QStringLiteral("pairedClients")).toInt(), 0);
}

void TestPlayerReport::bareNewPlayerShowsNothingStored()
{
    PlayerStore store;
    QVERIFY(store.createPlayer(QStringLiteral("fresh")));

    const QJsonObject p = player(PlayerReport::build({QStringLiteral("fresh")}));

    const QJsonObject steam = p.value(QStringLiteral("steam")).toObject();
    QVERIFY(!steam.value(QStringLiteral("exists")).toBool());
    QVERIFY(steam.value(QStringLiteral("accounts")).toArray().isEmpty());
    QVERIFY(steam.value(QStringLiteral("protonPrefixes")).toArray().isEmpty());
    const QJsonObject launchers = p.value(QStringLiteral("launchers")).toObject();
    for (const QString &launcher : launchers.keys()) {
        QVERIFY(!launchers.value(launcher).toObject().value(QStringLiteral("exists")).toBool());
        QVERIFY(launchers.value(launcher).toObject().value(QStringLiteral("prefixes")).toArray().isEmpty());
    }
    QCOMPARE(launchers.size(), 3);
    QVERIFY(p.value(QStringLiteral("layers")).toArray().isEmpty());
    const QJsonObject sunshine = p.value(QStringLiteral("sunshine")).toObject();
    QVERIFY(!sunshine.value(QStringLiteral("exists")).toBool());
    QCOMPARE(sunshine.value(QStringLiteral("pairedClients")).toInt(), 0);
}

void TestPlayerReport::neverCreatesDirectories()
{
    PlayerStore store;
    QVERIFY(store.createPlayer(QStringLiteral("fresh")));

    PlayerReport::build({QStringLiteral("fresh")});

    QVERIFY(!QFileInfo::exists(PlayerStore::rootDir() + QStringLiteral("/fresh/layers")));
    QVERIFY(!QFileInfo::exists(SunshineConfig::stateDirectory(QStringLiteral("fresh"))));
    QVERIFY(!QFileInfo::exists(PlayerStore::homeDir(QStringLiteral("fresh")) + QStringLiteral("/.local")));
}

void TestPlayerReport::oneEntryPerRequestedPlayer()
{
    PlayerStore store;
    QVERIFY(store.createPlayer(QStringLiteral("a1")));
    QVERIFY(store.createPlayer(QStringLiteral("b2")));

    const QJsonObject both = PlayerReport::build({QStringLiteral("a1"), QStringLiteral("b2")});
    QCOMPARE(both.value(QStringLiteral("players")).toArray().size(), 2);
    QCOMPARE(player(both, 1).value(QStringLiteral("name")).toString(), QStringLiteral("b2"));

    QVERIFY(PlayerReport::build({}).value(QStringLiteral("players")).toArray().isEmpty());
}

QTEST_MAIN(TestPlayerReport)
#include "test_playerreport.moc"
