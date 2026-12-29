// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "check.h"

#include <cmath>

#include "core/ownernames.h"

namespace {

OwnerNameFacts Facts(bool settlement)
{
	OwnerNameFacts f;
	f.settlement = f.townHall = settlement;
	f.inSight = true;
	return f;
}

void ShowsOthersInSight()
{
	CHECK(OwnerNameWanted(kOwnerNamesAll, Facts(false)));
	CHECK(OwnerNameWanted(kOwnerNamesAll, Facts(true)));
	CHECK(!OwnerNameWanted(kOwnerNamesTownHalls, Facts(false)));
	CHECK(OwnerNameWanted(kOwnerNamesTownHalls, Facts(true)));
	CHECK(!OwnerNameWanted(kOwnerNamesNone, Facts(false)));
	CHECK(!OwnerNameWanted(kOwnerNamesNone, Facts(true)));
	for (const bool settlement : {false, true}) {
		OwnerNameFacts f = Facts(settlement);
		f.nobody = true;
		CHECK(!OwnerNameWanted(kOwnerNamesAll, f));
		f = Facts(settlement);
		f.inSight = false;
		CHECK(!OwnerNameWanted(kOwnerNamesAll, f));
	}
}

void TownHallsOnTheMapAndHeroesNear()
{
	CHECK(OwnerNameAtZoom(true, true));
	CHECK(!OwnerNameAtZoom(true, false));
	CHECK(OwnerNameAtZoom(false, false));
	CHECK(!OwnerNameAtZoom(false, true));
}

void NoNameOverVillagesNorOutposts()
{
	OwnerNameFacts village = Facts(true);
	village.townHall = false;
	CHECK(!OwnerNameWanted(kOwnerNamesAll, village));
	CHECK(!OwnerNameWanted(kOwnerNamesTownHalls, village));
}

const OwnerNamesArea kScreen = {0, 0, 1000, 800};

OwnerLabel Label(float x, float y, int owner, uint32_t id, bool settlement = false)
{
	OwnerLabel l;
	l.x = x;
	l.y = y;
	l.w = 60;
	l.h = 16;
	l.owner = owner;
	l.id = id;
	l.settlement = settlement;
	return l;
}

void OneForEachGroup()
{
	std::vector<OwnerLabel> all = {Label(100, 100, 1, 9), Label(130, 110, 1, 4), Label(600, 100, 1, 5)};
	OwnerNamesPlace(all, 90, kScreen);
	// The lowest id of the group, whatever the order they come in.
	CHECK(!all[0].shown && all[1].shown && all[2].shown);
	std::vector<OwnerLabel> turned = {all[1], all[2], all[0]};
	OwnerNamesPlace(turned, 90, kScreen);
	CHECK(turned[0].shown && turned[1].shown && !turned[2].shown);
	// Beside their owner's settlement, its name is enough.
	all = {Label(100, 100, 1, 1), Label(120, 100, 1, 50, true)};
	OwnerNamesPlace(all, 90, kScreen);
	CHECK(!all[0].shown && all[1].shown);
}

void AnotherOwnerGoesOver()
{
	std::vector<OwnerLabel> all = {Label(100, 100, 1, 1), Label(110, 104, 2, 2)};
	OwnerNamesPlace(all, 90, kScreen);
	CHECK(all[0].shown && all[1].shown);
	CHECK(std::fabs(all[0].y - 100) < 0.01f);
	CHECK(all[1].y <= all[0].y - all[0].h);
	// Far enough apart nothing moves.
	all = {Label(100, 100, 1, 1), Label(100, 200, 2, 2)};
	OwnerNamesPlace(all, 90, kScreen);
	CHECK(all[1].shown && std::fabs(all[1].y - 200) < 0.01f);
	// Never one over another, however many there are.
	all.clear();
	for (int i = 0; i < 8; i++) all.push_back(Label(100.0f + i, 100, i, static_cast<uint32_t>(i)));
	OwnerNamesPlace(all, 90, kScreen);
	int shown = 0;
	for (size_t i = 0; i < all.size(); i++) {
		shown += all[i].shown ? 1 : 0;
		for (size_t k = 0; k < i; k++) CHECK(!all[i].shown || !all[k].shown || std::fabs(all[i].y - all[k].y) >= 16);
	}
	CHECK(shown >= 3 && shown < 8);
}

void OutOfTheScreenTakesNoPart()
{
	// The settlement over the edge does not leave the hero in sight without a name.
	std::vector<OwnerLabel> all = {Label(500, -20, 1, 1, true), Label(500, 60, 1, 2)};
	OwnerNamesPlace(all, 90, kScreen);
	CHECK(!all[0].shown && all[1].shown);
	all = {Label(-40, 300, 1, 1), Label(40, 300, 1, 2)};
	OwnerNamesPlace(all, 90, kScreen);
	CHECK(!all[0].shown && all[1].shown);
	// Nor does it push another's.
	all = {Label(500, 4, 1, 1), Label(500, 14, 2, 2)};
	OwnerNamesPlace(all, 90, kScreen);
	CHECK(!all[0].shown && all[1].shown && std::fabs(all[1].y - 14) < 0.01f);
	// One that would go over the edge is not told, so the next of its owner's is.
	all = {Label(500, 14, 1, 1), Label(500, 14, 2, 2), Label(500, 70, 2, 3)};
	OwnerNamesPlace(all, 90, kScreen);
	CHECK(all[0].shown && !all[1].shown && all[2].shown);
}

}

int main()
{
	ShowsOthersInSight();
	TownHallsOnTheMapAndHeroesNear();
	NoNameOverVillagesNorOutposts();
	OneForEachGroup();
	AnotherOwnerGoesOver();
	OutOfTheScreenTakesNoPart();
	return test::Summary("ownernames");
}
