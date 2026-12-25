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

struct Burning {
	std::vector<WorldBlaze> blazes;
	std::vector<WorldLight> lights;
};
Burning Burn(std::vector<SmokeSpot> spots)
{
	Burning b;
	AddBlazes(spots, b.blazes, b.lights);
	return b;
}

void damage_feeds_the_fire()
{
	// Out, there is none; from the first blow there is a small one, as in the game.
	CHECK(Burn({{10, 20, 0, 5}, {10, 20, -3, 5}}).blazes.empty());
	CHECK(Burn({{10, 20, 1, 5}}).blazes.size() == 1 && Burn({{10, 20, 1, 5}}).blazes[0].tall < 30);
	float tall = 0, smoke = 0, reach = 0;
	for (int strength : {5, 25, kSmokeStanding, kSmokeStrongest}) {
		const Burning b = Burn({{10, 20, strength, 5}});
		CHECK(b.blazes.size() == 1 && b.lights.size() == 1);
		if (b.blazes.size() != 1 || b.lights.size() != 1) continue;
		CHECK(b.blazes[0].x == 10 && b.blazes[0].y == 20 && b.blazes[0].phase >= 0 && b.blazes[0].phase <= 1);
		CHECK(b.blazes[0].tall > tall && b.blazes[0].smoke > smoke && b.blazes[0].smoke <= 1 && b.lights[0].reach > reach);
		CHECK(b.lights[0].flame == 0);
		tall = b.blazes[0].tall;
		smoke = b.blazes[0].smoke;
		reach = b.lights[0].reach;
	}
	CHECK(tall > 30 && tall < 80);
	// One that stands is as good as in flames.
	CHECK(Burn({{0, 0, kSmokeStanding, 1}}).blazes[0].tall > tall * 0.75f);
	// What the game may say past its own most is its most.
	CHECK(Burn({{0, 0, 4000, 1}}).blazes.size() == 1 && Burn({{0, 0, 4000, 1}}).blazes[0].tall == tall);
}

void the_worst_fires_stay()
{
	std::vector<SmokeSpot> spots;
	for (int i = 0; i < 1000; i++) spots.push_back({static_cast<float>(i), 0, 20 + i * 7 % 70, static_cast<uint32_t>(i)});
	const Burning b = Burn(spots);
	CHECK(b.blazes.size() == kMostBlazes && b.lights.size() == kMostBlazes);
	// A hundred of each strength from 20 to 83, by sevens: the two strongest go in whole, and the third in part.
	const Burning third = Burn({{0, 0, 69, 1}});
	const float least = third.blazes.empty() ? 1e9f : third.blazes[0].tall;
	for (const WorldBlaze &w : b.blazes) CHECK(w.tall >= least);
}

void a_fire_is_heard_when_it_is_seen()
{
	const float view[4] = {0, 0, 1920, 1080};
	const auto heard = [&](std::vector<SmokeSpot> spots, float z = 1) { return BlazeHeard(Burn(spots).blazes, view, z); };
	CHECK(heard({}) == 0);
	CHECK(heard({{4000, 500, 90, 1}}) == 0);
	const float one = heard({{900, 500, 40, 1}}), big = heard({{900, 500, 95, 1}}), city = heard({{900, 500, 95, 1}, {700, 400, 95, 2}, {300, 700, 95, 3}, {1000, 200, 95, 4}});
	CHECK(one > 0.05f && one < big && big < city && city <= 1);
	// It comes little by little as the camera gets there, and it is faint over the whole map.
	const float edge = heard({{2000, 500, 95, 1}});
	CHECK(edge > 0 && edge < big);
	CHECK(heard({{900, 500, 95, 1}}, 0.13f) < big / 2);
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
	damage_feeds_the_fire();
	the_worst_fires_stay();
	a_fire_is_heard_when_it_is_seen();
	return test::Summary("nightfires");
}
