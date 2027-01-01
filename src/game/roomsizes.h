// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#pragma once
#include <string>
#include <vector>

struct GameRoomOption;

// The sizes of random maps as the room shows them: the game's list with the one between its second and its third (core/midmap.h),
// which for the game, the saved rooms and the other players is still the large one with a rule.
struct RoomSizes {
	std::vector<std::string> items;
	std::vector<char> disabled;
	int sel = -1;
};

// The game's list as it is when `medium` can't be chosen: no random map, or rules the league has locked.
RoomSizes RoomSizesShown(const GameRoomOption &size, unsigned rules, bool canBeMedium, const std::string &medium);

// What choosing the item `shown` of that list asks for: the item of the game's list and the rules of the room.
struct RoomSizePick {
	int index = -1;
	unsigned rules = 0;
};
RoomSizePick RoomSizePicked(const GameRoomOption &size, unsigned rules, bool canBeMedium, int shown);

// The size chosen in that list; empty when none is.
std::string RoomSizeChosen(const GameRoomOption &size, unsigned rules, bool canBeMedium, const std::string &medium);
