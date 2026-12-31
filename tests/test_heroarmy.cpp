// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "check.h"
#include "game/heroarmy.h"

namespace {
int AtLevel(int level) { return HeroArmyLimit({50, -1, 2, level, 0}); }
}

static void TheLimitGrowsEveryFourLevels()
{
	CHECK_EQ(AtLevel(1), 50);
	CHECK_EQ(AtLevel(3), 50);
	CHECK_EQ(AtLevel(4), 55);
	CHECK_EQ(AtLevel(7), 55);
	CHECK_EQ(AtLevel(8), 60);
	CHECK_EQ(AtLevel(12), 65);
	CHECK_EQ(AtLevel(16), 70);
	CHECK_EQ(AtLevel(19), 70);
	CHECK_EQ(AtLevel(20), 75);
	CHECK_EQ(AtLevel(100), 75);
}

static void AdministrationAddsToIt()
{
	CHECK_EQ(HeroArmyLimit({50, -1, 2, 8, 0}), 60);
	CHECK_EQ(HeroArmyLimit({50, 0, 2, 8, 0}), 60);
	CHECK_EQ(HeroArmyLimit({50, 10, 2, 1, 0}), 70);
	CHECK_EQ(HeroArmyLimit({50, 10, 2, 20, 0}), 95);
	CHECK_EQ(HeroArmyLimit({50, 10, 3, 20, 0}), 105);
}

static void WorkedOutTwiceIsTheSame()
{
	HeroArmy h = {50, 4, 2, 12, 0};
	const int once = HeroArmyLimit(h);
	h.count = once;
	CHECK_EQ(once, 73);
	CHECK_EQ(HeroArmyLimit(h), once);
}

// The game refuses a warrior only when the count equals the limit: one under the count would let in any number.
static void NeverUnderTheWarriorsItLeads()
{
	CHECK_EQ(HeroArmyLimit({50, -1, 2, 4, 75}), 75);
	CHECK_EQ(HeroArmyLimit({50, -1, 2, 20, 60}), 75);
}

static void KeepsTheLimitOfItsClass()
{
	CHECK_EQ(HeroArmyLimit({20, -1, 2, 4, 0}), 25);
	CHECK_EQ(HeroArmyLimit({100, -1, 2, 1, 0}), 100);
}

int main()
{
	TheLimitGrowsEveryFourLevels();
	AdministrationAddsToIt();
	WorkedOutTwiceIsTheSame();
	NeverUnderTheWarriorsItLeads();
	KeepsTheLimitOfItsClass();
	return test::Summary("heroarmy");
}
