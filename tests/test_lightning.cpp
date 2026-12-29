// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#define NOMINMAX
#include "check.h"

#include <algorithm>
#include <vector>

#include "game/lightning.h"

namespace {
void a_stroke_flashes_once_and_goes()
{
	Lightning l;
	CHECK(l.Step(0, 0).flash == 0);
	float most = 0, late = 0;
	for (double t = 100; t < 3000; t += 8) {
		const float flash = l.Step(7, t).flash;
		CHECK(flash >= 0 && flash <= 1);
		(t < 900 ? most : late) = std::max(t < 900 ? most : late, flash);
	}
	CHECK(most > 0.3f);
	CHECK(late < 0.02f);
	// The same one is not told again, and none is none.
	for (double t = 9000; t < 12000; t += 8) CHECK(l.Step(7, t).flash < 0.001f);
	for (double t = 12000; t < 14000; t += 8) CHECK(l.Step(0, t).flash < 0.001f);
}

void flashes_are_far_apart()
{
	// A new stroke with each picture, as in a match at full speed: the light goes up from the dark once in each four seconds.
	Lightning l;
	int rises = 0;
	double last = -1e9, shortest = 1e9;
	bool dark = true;
	for (double t = 0; t < 60000; t += 8) {
		const float flash = l.Step(1000 + static_cast<uint32_t>(t), t).flash;
		if (dark && flash > 0.1f) {
			rises++;
			shortest = std::min(shortest, t - last);
			last = t;
			dark = false;
		}
		if (flash < 0.01f) dark = true;
	}
	CHECK(rises >= 10 && rises <= 16);
	CHECK(shortest >= kFlashesApartMs - 100);
}

void thunder_comes_after()
{
	std::vector<std::pair<float, std::pair<double, float>>> calls;
	int bolts = 0;
	for (uint32_t n = 1; n <= 200; n++) {
		Lightning l;
		l.Step(n * 2654435761u | 1, 0);
		bool seen = false;
		int told = 0;
		for (double t = 10; t < 9000; t += 10) {
			const LightningNow now = l.Step(n * 2654435761u | 1, t);
			if (now.bolt > 0) {
				seen = true;
				CHECK(now.x > 0 && now.x < 1 && now.y > 0 && now.y < 1);
			}
			const ThunderCall call = l.Thunder(t);
			if (call.loud <= 0) continue;
			told++;
			CHECK(call.loud <= 1 && call.nearness >= 0 && call.nearness <= 1);
			calls.push_back({call.nearness, {t, call.loud}});
		}
		CHECK(told == 1);
		bolts += seen;
	}
	CHECK(bolts > 60 && bolts < 140);
	if (calls.size() < 2) return;
	std::sort(calls.begin(), calls.end());
	const auto &farthest = calls.front(), &nearest = calls.back();
	CHECK(farthest.second.first > nearest.second.first + 1500);
	CHECK(farthest.second.second < nearest.second.second && farthest.second.second > 0.1f);
	CHECK(nearest.second.first < 700);
}
}

int main()
{
	a_stroke_flashes_once_and_goes();
	flashes_are_far_apart();
	thunder_comes_after();
	return test::Summary("lightning");
}
