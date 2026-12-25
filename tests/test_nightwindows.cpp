// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "check.h"

#include <cmath>
#include <cstdlib>
#include <set>
#include <string>

#include "game/nightwindows.h"
#include "game/sky.h"
#include "game/worldobjects.h"
#include "game/worldsprites.h"

namespace {
const int kMany = 2000;

// How many of a thousand windows are lit.
int Lit(uint32_t clock, int hours = kHoursUsual, int dayNight = kDayCycle)
{
	int lit = 0;
	for (uint32_t i = 0; i < kMany; i++) lit += WindowLight(clock, dayNight, hours, i * 2654435761u) > 0.5f;
	return lit * 1000 / kMany;
}

void windows_go_out_towards_dawn()
{
	for (uint32_t at = 0; at <= kDayMs; at += 5000) CHECK(Lit(at) == 0 && Lit(at + kWholeDayMs) == 0);
	const uint32_t night = kDayMs + kDuskMs, dawn = night + kNightMs;
	const int evening = Lit(night), midnight = Lit(night + kNightMs / 2), late = Lit(dawn - 1000), morning = Lit(dawn + kDawnMs * 9 / 10);
	// Not all of them ever.
	CHECK(evening > 500 && evening < 900);
	CHECK(midnight < evening && late < midnight - 100 && late > 20);
	CHECK(morning == 0);
	// The taverns are the last.
	CHECK(Lit(dawn - 1000, kHoursLate) > 2 * late);
	CHECK(Lit(dawn + kDawnMs * 9 / 10, kHoursLate) == 0);
	// And the smithies the first: lit as the rest in the evening, and dark at midnight.
	CHECK(Lit(night, kHoursEarly) > 500);
	CHECK(Lit(night + kNightMs / 2, kHoursEarly) < midnight / 3);
}

void a_window_keeps_its_hours()
{
	// Each is lit once and goes out once, and never flickers in between.
	for (uint32_t i = 0; i < 300; i++) {
		int changes = 0;
		float before = 0;
		for (uint32_t at = 0; at < kWholeDayMs; at += 200) {
			const float now = WindowLight(at, kDayCycle, static_cast<int>(i % kHoursCount), i * 40503u);
			CHECK(now >= 0 && now <= 1 && now == WindowLight(at, kDayCycle, static_cast<int>(i % kHoursCount), i * 40503u));
			CHECK(std::fabs(now - before) <= 0.5f);
			changes += (now > 0) != (before > 0);
			before = now;
		}
		CHECK(changes == 0 || changes == 2);
	}
}

void the_setting_wins()
{
	CHECK(Lit(kDayMs + kDuskMs, kHoursUsual, kDayAlways) == 0);
	const int always = Lit(0, kHoursUsual, kNightAlways);
	CHECK(always > 400 && always < 900 && Lit(kDayMs, kHoursUsual, kNightAlways) == always);
	// With the night always on nobody goes to bed so soon as to leave a trade in the dark.
	CHECK(Lit(0, kHoursEarly, kNightAlways) > 300);
}

void windows_follow_the_day()
{
	bool same = true;
	int lit = 0;
	for (uint32_t i = 0; i < 200; i++) {
		for (uint32_t at = kDayMs; at < kWholeDayMs; at += 2000) {
			const uint32_t dice = i * 2654435761u;
			const float usual = WindowLight(at, kDayCycle, kHoursUsual, dice);
			same = same && WindowLight(at / 2, kDayCycle, kHoursUsual, dice, kDayShort) == usual && WindowLight(at * 2, kDayCycle, kHoursUsual, dice, kDayLong) == usual;
			lit += usual > 0;
		}
	}
	CHECK(same && lit > 1000);
}

void only_what_has_an_opening_is_lit()
{
	std::set<std::string> seen;
	for (const NightHouse &h : NightHouses()) {
		CHECK(!h.classes.empty() && !h.windows.empty());
		for (const char *c : h.classes) CHECK(seen.insert(c).second);
		for (const HouseWindow &w : h.windows) CHECK(std::abs(w.x) < 300 && std::abs(w.y) < 260 && w.w >= 4 && w.w <= 34 && w.h >= 7 && w.h <= 70 && std::abs(w.lean) <= 50);
	}
	// Some with windows of their own.
	for (const char *c : {"RTavern", "MTavern2", "Inn", "GTavern", "EMarket", "CHouse01", "EHouse1", "RBarracks", "RBlacksmith", "ITemple", "MTemple", "CVillage"}) CHECK(seen.count(c));
	// No forum: they have their torches.
	for (const char *people : {"R", "M", "C", "E", "G", "I", "T", "B"}) CHECK(!seen.count(std::string(people) + "Townhall"));
	// And those whose pictures have none: huts of thatch or boards, bare stones, tents and the arches of an arena.
	for (const char *c : {"GHouse1", "GHouse4", "BHouse01", "BHouse03", "THouse1", "THouse3", "Rhouse06", "CTavern", "GBarracks", "IBarracks", "TBarracks", "BBlacksmith", "IBlacksmith", "TTempleOfNeptus",
			"GVillage", "TVillage", "RArena", "MArena", "CArena", "GArena1", "IArena"}) CHECK(!seen.count(c));
}

// A picture of a building: 100 by 80, at (1000, 500), with its texels at (640, 200) of its page.
WorldSprite Wall(uint8_t texels)
{
	WorldSprite s;
	s.x = 1000;
	s.y = 500;
	s.w = 100;
	s.h = 80;
	s.cellX = 640;
	s.cellY = 200;
	s.page = 7;
	s.palette = 9;
	s.clear = 3;
	s.texels = texels;
	s.kind = texels == kWorldTexelsRgb ? kSpriteRgb : kSpriteIndexed;
	return s;
}

void a_light_is_a_part_of_the_picture()
{
	const HouseWindow w = {-10, -30, 8, 12, 50};
	// Its building is at (1050, 560): the window's middle, at (1040, 530).
	WorldSprite lit;
	CHECK(WindowOver(Wall(kWorldTexelsIndexed), w, 1050, 560, lit));
	CHECK(lit.kind == kSpriteWindow && lit.page == 7 && lit.palette == 9 && lit.clear == 3 && lit.texels == kWorldTexelsIndexed);
	CHECK(lit.w == 8 && lit.h == 16 && lit.x == 1036 && lit.y == 522);
	CHECK(lit.cellX == 640 + 36 && lit.cellY == 200 + 22);
	// Of two bytes a texel, twice as far.
	CHECK(WindowOver(Wall(kWorldTexelsRgb), w, 1050, 560, lit) && lit.cellX == 640 + 72 && lit.cellY == 222);
	// Never past the picture, whose neighbours in the page are others' pictures.
	CHECK(WindowOver(Wall(kWorldTexelsIndexed), w, 1012, 560, lit) && lit.x == 1000 && lit.w == 6 && lit.cellX == 640);
	CHECK(!WindowOver(Wall(kWorldTexelsIndexed), w, 900, 560, lit) && !WindowOver(Wall(kWorldTexelsIndexed), w, 1050, 900, lit));
	// Nor over a shadow, or what is not a picture.
	WorldSprite shadow = Wall(kWorldTexelsMask);
	shadow.kind = kSpriteShadow;
	CHECK(!WindowOver(shadow, w, 1050, 560, lit));
}
}

int main()
{
	windows_go_out_towards_dawn();
	a_window_keeps_its_hours();
	the_setting_wins();
	windows_follow_the_day();
	only_what_has_an_opening_is_lit();
	a_light_is_a_part_of_the_picture();
	return test::Summary("nightwindows");
}
