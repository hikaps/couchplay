// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 hikaps

#pragma once

#include <QString>
#include <QStringList>

/**
 * @brief Plain-text description of what is stored for players, for debugging and bug reports
 *
 * Read-only: it never creates a directory. It lists, per player, the home, the Steam accounts and Proton prefixes,
 * the Heroic prefixes, the overlay library layers and the Sunshine state. No sizes are computed, because a layer
 * can hold whole games.
 */
namespace PlayerReport {
/** The players root, then one section per name in @p names (each a valid player name). */
QString build(const QStringList &names);
}
