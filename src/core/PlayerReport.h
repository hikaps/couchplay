// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 hikaps

#pragma once

#include <QJsonObject>
#include <QStringList>

/**
 * @brief Machine-readable description of what is stored for players (`couchplay --player-info`)
 *
 * Read-only: it never creates a directory. No sizes are computed, because a layer can hold whole games.
 * Paths are real, so other tools can use them. Shape (schemaVersion 1; new keys may be added, none are renamed):
 *
 *   { "schemaVersion": 1, "playersRoot": str, "playersRootExists": bool, "flatpak": bool,
 *     "players": [ { "name": str, "home": str, "homeExists": bool,
 *       "steam": { "root": str, "exists": bool,
 *                  "accounts": [ { "id": str, "shortcutsVdf": bool } ],
 *                  "protonPrefixes": [ { "appId": str, "path": str, "hasPfx": bool, "modified": ISO-8601 UTC } ] },
 *       "launchers": { "heroic" | "lutris" | "bottles": { "dataDir": str, "exists": bool,
 *                      "prefixes": [ { "name": str, "path": str, "modified": ISO-8601 UTC } ] } },
 *       "layers": [ { "key": str, "path": str, "upperEntries": int } ],
 *       "sunshine": { "stateDir": str, "exists": bool, "pairedClients": int } } ] }
 *
 * A layer key is a hash of the library path it overlays. upperEntries counts what the player changed in it
 * (whiteouts count). sunshine.pairedClients is 0 while the state directory does not exist.
 */
namespace PlayerReport {
/** The players root and one entry per name in @p names (each a valid player name). */
QJsonObject build(const QStringList &names);
}
