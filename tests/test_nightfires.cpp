// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#define NOMINMAX
#include "check.h"

#include <algorithm>
#include <cmath>

#include "game/nightfires.h"

namespace {
FireSpot Spot(Fire fire, int side = 0)
{
	FireSpot s;
	s.fire = fire;
	s.side = side;
	s.x = 1000;
	s.y = 2000;
	s.left = 820;
	s.right = 1190;
	s.bottom = 2090;
	s.dice = 0x1234567;
	return s;
}

std::vector<WorldLight> Of(const FireSpot &s)
{
	std::vector<WorldLight> out;
	AddNightFires(s, out);
	return out;
}

int Flames(const std::vector<WorldLight> &lights)
{
	return static_cast<int>(std::count_if(lights.begin(), lights.end(), [](const WorldLight &l) { return l.flame > 0; }));
}

void what_burns_gives_light()
{
	CHECK(Of(Spot(Fire::kNone)).empty());
	for (Fire f : {Fire::kTown, Fire::kVillage, Fire::kFort, Fire::kGate, Fire::kTower, Fire::kCamp, Fire::kForge, Fire::kHero}) {
		const std::vector<WorldLight> lights = Of(Spot(f));
		CHECK(!lights.empty());
		for (const WorldLight &l : lights) CHECK(l.reach > 0 && (l.color >> 24) > 0 && l.phase >= 0 && l.phase <= 1);
	}
}

void settlements_have_torches_and_hearths_their_own_fire()
{
	for (Fire f : {Fire::kTown, Fire::kVillage, Fire::kFort}) CHECK(Flames(Of(Spot(f))) == 2);
	CHECK(Flames(Of(Spot(Fire::kTower))) == 1);
	const std::vector<WorldLight> camp = Of(Spot(Fire::kCamp));
	CHECK(camp.size() == 1 && camp[0].flame < 0);
	for (Fire f : {Fire::kCamp, Fire::kForge, Fire::kHero}) CHECK(Flames(Of(Spot(f))) == 0);
}

void torches_stand_before_the_building()
{
	for (Fire f : {Fire::kTown, Fire::kVillage, Fire::kFort, Fire::kTower}) {
		const FireSpot s = Spot(f);
		for (const WorldLight &l : Of(s)) {
			if (l.flame > 0) CHECK(l.x > s.left && l.x < s.right && l.y > s.y && l.y < s.bottom);
		}
	}
}

void the_torches_of_a_city_stand_on_the_ground_out_of_its_arches()
{
	const FireSpot s = Spot(Fire::kTown);
	const float middle = (s.left + s.right) / 2, half = (s.right - s.left) / 2;
	for (const WorldLight &l : Of(s)) {
		if (l.flame <= 0) continue;
		// The front walls go down from the sides to the corner in the middle: the foot of the torch is past them.
		const float foot = l.y + 1.4f * l.flame, to = std::fabs(l.x - middle);
		CHECK(to > half * 0.6f);
		CHECK(foot > s.bottom - to * 0.62f + 15);
	}
}

void gates_have_one_at_each_side_whichever_way_they_look()
{
	for (int side = 0; side < kGateSides; side++) {
		std::vector<WorldLight> torches = Of(Spot(Fire::kGate, side));
		torches.erase(std::remove_if(torches.begin(), torches.end(), [](const WorldLight &l) { return l.flame <= 0; }), torches.end());
		CHECK(torches.size() == 2);
		if (torches.size() != 2) continue;
		CHECK(std::hypot(torches[0].x - torches[1].x, torches[0].y - torches[1].y) > 100);
		for (const WorldLight &l : torches) CHECK(std::hypot(l.x - 1000, l.y - 2000) < 160);
	}
	// One that looks nowhere known is lit all the same.
	CHECK(!Of(Spot(Fire::kGate, 99)).empty());
}

void a_hero_walks_with_the_same_light()
{
	FireSpot s = Spot(Fire::kHero);
	const std::vector<WorldLight> before = Of(s);
	s.x += 40;
	s.dice = 99;
	const std::vector<WorldLight> after = Of(s);
	CHECK(before.size() == 1 && after.size() == 1);
	if (before.size() == 1 && after.size() == 1) CHECK(after[0].x == before[0].x + 40 && after[0].phase == before[0].phase);
}

void there_are_never_too_many()
{
	std::vector<WorldLight> out;
	for (int i = 0; i < 2000; i++) AddNightFires(Spot(Fire::kTown), out);
	CHECK(out.size() == kMostLights);
}

}

int main()
{
	what_burns_gives_light();
	settlements_have_torches_and_hearths_their_own_fire();
	torches_stand_before_the_building();
	the_torches_of_a_city_stand_on_the_ground_out_of_its_arches();
	gates_have_one_at_each_side_whichever_way_they_look();
	a_hero_walks_with_the_same_light();
	there_are_never_too_many();
	return test::Summary("nightfires");
}
