// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 hikaps

#include <QDir>
#include <QFile>
#include <QFileInfo>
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

private:
    static void touch(const QString &path);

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
    QDir().mkpath(home + QStringLiteral("/Games/Heroic/Prefixes/default/SomeGame"));
    const QString layer = PlayerStore::layerDir(QStringLiteral("couch2"), QStringLiteral("/lib/one"));
    QDir().mkpath(layer + QStringLiteral("/upper/common"));
    touch(layer + QStringLiteral("/upper/file"));
    QDir().mkpath(SunshineConfig::stateDirectory(QStringLiteral("couch2")));

    const QString report = PlayerReport::build({QStringLiteral("couch2")});

    QVERIFY2(report.contains(QStringLiteral("players root: %1\n").arg(PlayerStore::rootDir())), qPrintable(report));
    QVERIFY2(report.contains(QStringLiteral("userdata/123  shortcuts.vdf: yes")), qPrintable(report));
    QVERIFY2(report.contains(QStringLiteral("userdata/456  shortcuts.vdf: no")), qPrintable(report));
    QVERIFY2(report.contains(QStringLiteral("proton prefixes: 2")), qPrintable(report));
    QVERIFY2(report.contains(QStringLiteral("440  pfx: yes")), qPrintable(report));
    QVERIFY2(report.contains(QStringLiteral("570  pfx: no")), qPrintable(report));
    QVERIFY2(report.contains(QStringLiteral("heroic prefixes: 1")), qPrintable(report));
    QVERIFY2(report.contains(QStringLiteral("SomeGame")), qPrintable(report));
    QVERIFY2(report.contains(QStringLiteral("library layers: 1")), qPrintable(report));
    QVERIFY2(report.contains(QStringLiteral("%1  upper entries: 2").arg(QFileInfo(layer).fileName())), qPrintable(report));
    QVERIFY2(report.contains(QStringLiteral("paired clients: 0")), qPrintable(report));
}

void TestPlayerReport::bareNewPlayerShowsNothingStored()
{
    PlayerStore store;
    QVERIFY(store.createPlayer(QStringLiteral("fresh")));

    const QString report = PlayerReport::build({QStringLiteral("fresh")});

    QVERIFY2(report.contains(QStringLiteral("steam: ")), qPrintable(report));
    QVERIFY2(report.contains(QStringLiteral("(not created yet)")), qPrintable(report));
    QVERIFY2(report.contains(QStringLiteral("proton prefixes: 0")), qPrintable(report));
    QVERIFY2(report.contains(QStringLiteral("heroic prefixes: 0")), qPrintable(report));
    QVERIFY2(report.contains(QStringLiteral("library layers: 0")), qPrintable(report));
    QVERIFY2(!report.contains(QStringLiteral("paired clients")), qPrintable(report));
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

QTEST_MAIN(TestPlayerReport)
#include "test_playerreport.moc"
