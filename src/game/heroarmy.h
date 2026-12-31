// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#pragma once
#include <algorithm>

// How many warriors a hero leads: its class's max_army, what each point of Administration adds and what its own level does. Worked out
// whole each time, never on top of the last value, so that a loaded game or a second pass gives the same.
struct HeroArmy {
	int classLimit = 0;
	// Its points in Administration (-1 without the skill) and what each one adds.
	int administration = -1, perPoint = 0;
	// The level of its experience alone, without its items'.
	int level = 1;
	// The warriors it leads now.
	int count = 0;
};

inline int HeroArmyLimit(const HeroArmy &h)
{
	const int levelsPerStep = 4, warriorsPerStep = 5, mostSteps = 5;
	const int steps = std::clamp(h.level / levelsPerStep, 0, mostSteps);
	const int limit = h.classLimit + (std::max)(0, h.administration) * h.perPoint + steps * warriorsPerStep;
	// The game refuses a warrior only when the count equals the limit (005ddfab): one under the count would let in any number.
	return (std::max)(limit, h.count);
}

void InstallHeroArmy(bool knownExe);
