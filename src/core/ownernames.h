// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#pragma once
#include <cstdint>
#include <vector>

// Whose the heroes and the town halls of the map are, written over them ([Map] OwnerNames).
enum OwnerNamesMode { kOwnerNamesNone = 0, kOwnerNamesTownHalls = 1, kOwnerNamesAll = 2 };
constexpr int kOwnerNamesModes = 3;

struct OwnerNameFacts {
	// The centre of a settlement; of a city, not of a village or an outpost, which have no name.
	bool settlement = false, townHall = false;
	bool nobody = false;
	// The local player sees it now.
	bool inSight = false;
};
bool OwnerNameWanted(int mode, const OwnerNameFacts &facts);
// Whether it shows with the camera as it is: a town hall's on the map seen from afar (`far`), a hero's near.
bool OwnerNameAtZoom(bool settlement, bool far);

// A name on the screen, in its pixels: the middle of its foot and its size. `id` keeps the order the same from one picture to the next.
struct OwnerLabel {
	float x = 0, y = 0, w = 0, h = 0;
	int owner = -1;
	bool settlement = false;
	uint32_t id = 0;
	bool shown = false;
};
struct OwnerNamesArea {
	float left = 0, top = 0, right = 0, bottom = 0;
};
// Which show, and how high: only those with their middle in `area`, and the rest take no part. The settlements first; of the same owner's within `reach` only one; another owner's in the way goes over it, and
// with no room there it does not show.
void OwnerNamesPlace(std::vector<OwnerLabel> &labels, float reach, const OwnerNamesArea &area);
