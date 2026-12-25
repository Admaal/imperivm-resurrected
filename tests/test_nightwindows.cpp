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

void every_house_has_its_own()
{
	std::set<std::string> seen;
	size_t windows = 0;
	for (const NightHouse &h : NightHouses()) {
		CHECK(!h.classes.empty() && !h.windows.empty());
		for (const char *c : h.classes) CHECK(seen.insert(c).second);
		for (const HouseWindow &w : h.windows) CHECK(std::abs(w.x) < 300 && std::abs(w.y) < 260 && w.w >= 4 && w.w <= 26 && w.h >= 7 && w.h <= 46 && std::abs(w.lean) <= 50);
		windows += h.windows.size();
	}
	CHECK(NightHouses().size() == 75 && windows > 250);
	// The whole city of each people: its barracks, its smithy and, but for the bare stones of the Britons, its forum and its village.
	for (const char *people : {"R", "C", "E", "G", "I", "T", "B"}) {
		for (const char *what : {"Barracks", "Blacksmith", "Village"}) CHECK(seen.count(std::string(people) + what));
		CHECK(seen.count(std::string(people) + "Townhall") == (*people == 'B' ? 0u : 1u));
	}
	CHECK(seen.count("RTavern") && seen.count("EHouse1") && seen.count("IHouse3") && seen.count("MTemple") && seen.count("RArena"));
}
}

int main()
{
	windows_go_out_towards_dawn();
	a_window_keeps_its_hours();
	the_setting_wins();
	windows_follow_the_day();
	every_house_has_its_own();
	return test::Summary("nightwindows");
}
