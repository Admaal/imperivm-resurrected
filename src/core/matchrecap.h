// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "core/matchstory.h"
#include "core/statshistory.h"

// What the summary of a match that is over tells of it: its moments, how the player did against the best and the portrait of a hero.

enum RecapKind { kRecapOut, kRecapBiggest, kRecapCity, kRecapBattle, kRecapFirst };
// `player`: who was eliminated, or who took it; -1 for a battle. `other`: who had it, or -1.
struct RecapMoment {
	uint32_t ms = 0;
	RecapKind kind = kRecapOut;
	int player = -1, other = -1;
	uint32_t deaths = 0;
};
constexpr size_t kRecapMoments = 7;
// In order of time. When there are more than `most`, those of the first kinds of RecapKind stay, and of the same kind the largest battles
// and the last of the rest.
std::vector<RecapMoment> RecapMoments(const MatchStory &story, const std::vector<StatsElimination> &eliminations, size_t most = kRecapMoments);

struct RecapValue {
	int player = -1, value = 0;
};
// A player's value among everyone's: the best one and whose it is, the place (1 is the best; as many as share a value share it; 0 when the
// player is not there) and how much of the best the value is, from 0 to 1.
struct RecapStanding {
	int value = 0, best = 0, bestPlayer = -1, place = 0;
	float part = 0;
};
RecapStanding RecapStandingOf(const std::vector<RecapValue> &values, int player);

// The picture a class's file (data/classes/<id>.sc.xml) gives it, as the game names its files; empty without one.
std::string RecapIconOf(const std::string &classXml);
