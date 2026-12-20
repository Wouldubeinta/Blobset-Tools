#ifndef R25_LISTS_H
#define R25_LISTS_H

/*
 * Blobset Tools. Written by Wouldubeinta
 * Copyright (C) 2026 Wouldy Mods.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License
 * as published by the Free Software Foundation; either version 3
 * of the License, or (at your option) any later version.
 */

#include <QStringList>

/// Rugby 25's database lists, from Wouldy's R25 Database Editor (StringArrays.cs): each value is the stored number's
/// position in the list.
namespace R25Lists {
const QStringList& countries();   // Country of birth / representative country
const QStringList& affiliations();   // Team affiliation (clubList.affiliation)
const QStringList& stadiums();   // Stadiums: the stored id is the index + 5 (as RL26)
const QStringList& roles();   // preferredRole* (union players use the union roles of this list)
const QStringList& shortRoles();   // Short role names, same order as roles()
const QStringList& conversionStyles();   // Player conversionStyle (goal kicking routine)
const QStringList& teamTypes();          // clubType: 0 Domestic, 1 International
const QStringList& movementProfiles();   // 0 Default, 1 Heavy
const QStringList& temperaments();       // 0 Cautious, 1 Balanced, 2 Aggressive
const QStringList& photogrammetry();     // photogrammetryStatus
// The club emblems (paDecalIdOrIcon.m_iconIndex = position): the game's ClubIcons (intermediatelua/convant/
// clublist.lua), "custom" first. Logos: ui\club_logos\large_mirrored\<name>.
const QStringList& clubIcons();
} // namespace R25Lists

#endif // R25_LISTS_H
