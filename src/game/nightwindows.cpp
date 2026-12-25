// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "game/nightwindows.h"

#include <algorithm>

#include "game/sky.h"

namespace {
// The lamp takes this long to be lit and to go out.
const float kLitInMs = 1500;
}

const std::vector<NightHouse> &NightHouses()
{
	// Marked by hand over the pictures of each (Buildings\<house>\<house>.ent.xml).
	static const std::vector<NightHouse> houses = {
		{{"RTavern", "MTavern"}, true, {{11, -185, 11, 12, -50}, {-14, -171, 11, 12, -50}, {-39, -154, 12, 13, -50}, {-147, -170, 4, 14, 50}, {-130, -159, 4, 13, 50}, {-79, -126, 4, 15, 50}, {-161, -131, 4, 13, 50}, {-145, -121, 4, 14, 50}, {-131, -114, 8, 18, 50}, {-112, -100, 4, 15, 50}, {-43, -59, 9, 18, 50}, {-29, -50, 9, 18, 50}, {-16, -41, 9, 18, 50}}},
		{{"RTavern2", "MTavern2"}, true, {{-8, -181, 11, 12, 50}, {18, -170, 11, 12, 50}, {44, -153, 12, 14, 50}, {150, -168, 5, 14, -50}, {134, -157, 4, 14, -50}, {84, -125, 5, 14, -50}, {164, -131, 4, 13, -50}, {148, -119, 4, 14, -50}, {134, -114, 7, 17, -50}, {116, -97, 5, 13, -50}, {99, -87, 6, 15, -50}, {83, -76, 5, 15, -50}}},
		{{"Rhouse03"}, false, {{-88, -36, 14, 20, 50}, {-50, -6, 14, 13, 50}, {34, 22, 10, 9, -50}}},
		{{"Rhouse05"}, false, {{84, -38, 14, 15, -50}, {41, -16, 15, 11, -50}, {-88, -45, 13, 17, 50}, {45, 17, 11, 15, -50}}},
		{{"Rhouse06"}, false, {{-20, 54, 15, 20, 50}, {62, 26, 11, 14, -50}}},
		{{"Inn"}, true, {{-42, -204, 14, 14, 50}, {-45, -147, 9, 17, 50}, {-10, -121, 9, 19, 50}, {-36, -2, 10, 20, 50}, {49, 115, 8, 18, -50}}},
		{{"CTavern"}, true, {{102, 46, 26, 22, -50}, {-2, -77, 11, 11, 50}, {11, 12, 13, 15, -50}}},
		{{"EMarket"}, true, {{-76, -77, 7, 11, 50}, {-56, -62, 7, 12, 50}, {-35, -45, 6, 9, 50}, {8, -39, 7, 11, -50}, {38, -51, 14, 24, -50}, {58, -74, 6, 11, -50}, {-3, 108, 17, 24, -50}}},
		{{"GHouse1"}, false, {{34, 8, 7, 19, 0}}},
		{{"GHouse2"}, false, {{-8, 16, 7, 7, 0}}},
		{{"GHouse3"}, false, {{5, 2, 7, 17, 0}}},
		{{"GHouse4"}, false, {{-45, 16, 11, 14, 0}}},
		{{"GHouse5"}, false, {{33, 14, 7, 14, 0}}},
		{{"GHouse6"}, false, {{-5, 34, 7, 8, 0}, {47, 24, 5, 11, 0}}},
		{{"GTavern"}, true, {{60, -9, 16, 14, -50}, {100, 24, 15, 15, -50}, {15, 69, 16, 16, -50}, {59, 59, 14, 39, -50}, {-116, 13, 14, 15, 50}}},
		{{"BTavern"}, true, {{-29, 14, 11, 20, 0}, {52, -32, 7, 18, 50}}},
		{{"BHouse01"}, false, {{9, -13, 13, 13, 0}}},
		{{"BHouse02"}, false, {{43, 3, 12, 16, 0}}},
		{{"BHouse03"}, false, {{51, -16, 11, 15, 0}}},
		{{"TTavern"}, true, {{49, 22, 15, 23, -50}, {75, 16, 21, 33, -50}, {115, 17, 5, 11, -50}}},
		{{"THouse1"}, false, {{39, 60, 6, 13, 0}}},
		{{"THouse2"}, false, {{75, 48, 13, 19, -50}}},
		{{"THouse3"}, false, {{60, 56, 11, 14, 0}}},
		{{"ITavern"}, true, {{-116, 82, 15, 20, 50}, {103, -36, 23, 17, 50}, {10, 86, 23, 20, -50}}},
		{{"IHouse1"}, false, {{-18, 58, 12, 14, 50}, {104, -78, 5, 9, 0}}},
		{{"IHouse2"}, false, {{28, -23, 20, 13, -50}, {-68, 59, 16, 20, 50}}},
		{{"IHouse3"}, false, {{-92, -63, 5, 9, 0}, {-11, -49, 20, 13, 50}, {16, 29, 8, 15, 0}, {42, 47, 8, 15, 0}, {-40, 37, 9, 18, 50}}},
		{{"CHouse01"}, false, {{-41, 7, 10, 21, 50}}},
		{{"CHouse02"}, false, {{18, -20, 8, 12, 50}, {-15, 71, 5, 16, 50}}},
		{{"CHouse03"}, false, {{68, -8, 11, 17, 0}, {-1, 28, 11, 19, -50}, {97, 2, 12, 18, 0}}},
		{{"EHouse1"}, false, {{105, -32, 5, 11, -50}, {48, 10, 4, 10, -50}, {-21, 95, 14, 10, -50}}},
		{{"EHouse2"}, false, {{6, 92, 11, 23, -50}, {88, 52, 6, 8, -50}}},
		{{"EHouse3"}, false, {{73, -14, 5, 11, -50}, {44, 9, 5, 11, -50}, {27, 94, 7, 14, -50}}},
	};
	return houses;
}

float WindowLight(uint32_t clock, int dayNight, bool late, uint32_t dice)
{
	if (dayNight == kDayAlways) return 0;
	dice = (dice ^ dice >> 15) * 2246822519u;
	dice ^= dice >> 13;
	// Of a hundred of them, those that are dark all night.
	if (dice % 100 < (late ? 10u : 25u)) return 0;
	const uint32_t dark = kDuskMs + kNightMs + kDawnMs;
	// With the night always on, the middle of it.
	uint32_t at = kDuskMs + kNightMs / 3;
	if (dayNight != kNightAlways) {
		at = clock % kWholeDayMs;
		if (at < kDayMs) return 0;
		at -= kDayMs;
	}
	// When it is lit, along the dusk, and when it goes out: from the first hours of the night on, or with the dawn.
	const uint32_t on = kDuskMs / 4 + (dice >> 8 & 0xff) * (kDuskMs / 2) / 0xff;
	const uint32_t first = late ? kDuskMs + kNightMs * 3 / 4 : kDuskMs + kNightMs / 5, last = dark - kDawnMs / 3;
	const uint32_t off = first + (dice >> 16 & 0xff) * (last - first) / 0xff;
	if (at <= on || at >= off) return 0;
	return std::min(1.0f, static_cast<float>(std::min(at - on, off - at)) / kLitInMs);
}
