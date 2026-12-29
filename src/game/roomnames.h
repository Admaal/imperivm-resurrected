// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#pragma once
#include <string>
#include <vector>

#include "game/playernick.h"

// The names of the players of a room, from the room to its match. The room keeps setting them while it is open and the match that starts
// next takes them. An AI's name is written in the game, whose saves carry it: every computer writes the same one, and the game's sync hash
// does not read names. A person's is only shown: the game's own name for them says who they are to the room, the league and whoever rejoins.
struct RoomPerson {
	// As the game calls them.
	std::string name;
	std::string nick;
};
// `league`: a room of the league or of a tournament, whose match shows no nicknames.
void RoomNamesSet(const NickList &ais, const std::vector<RoomPerson> &people, bool league);
// On the game thread, when the room starts its match: without it, what the room set names nobody.
void RoomNamesStarted();
// On the game thread, every frame.
void RoomNamesGameTick();
// What to show for player `index` of the match, whom the game calls `now`. From any thread.
std::string RoomNameShown(int index, const std::string &now);
