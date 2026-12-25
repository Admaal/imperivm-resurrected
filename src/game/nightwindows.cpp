// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "game/nightwindows.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>

#include "game/worldobjects.h"
#include "game/worldsprites.h"

namespace {
// The lamp takes this long to be lit and to go out.
const float kLitInMs = 1500;
}

const std::vector<NightHouse> &NightHouses()
{
	// The windows and doors that the pictures of each have (Buildings\<house>\<house>.ent.xml), marked by hand. The buildings that are not here have none.
	static const std::vector<NightHouse> houses = {
		{{"RTavern", "MTavern"}, kHoursLate, {{11, -185, 12, 9, -50}, {-13, -176, 13, 9, -50}, {-39, -154, 13, 10, -50}, {-147, -171, 6, 19, 50}, {-131, -160, 7, 19, 50}, {-79, -127, 5, 18, 50}, {-161, -131, 5, 16, 50}, {-145, -121, 6, 16, 50}, {-130, -114, 9, 18, 50}, {-112, -99, 4, 18, 50}, {-44, -60, 11, 18, 50}, {-30, -51, 11, 18, 50}, {-16, -41, 10, 17, 50}}},
		{{"RTavern2", "MTavern2"}, kHoursLate, {{-7, -183, 13, 10, 50}, {18, -174, 13, 10, 50}, {44, -152, 13, 10, 50}, {151, -170, 6, 16, -50}, {134, -159, 6, 17, -50}, {85, -126, 6, 17, -50}, {165, -132, 6, 16, -50}, {149, -121, 5, 16, -50}, {134, -113, 8, 18, -50}, {116, -99, 6, 17, -50}, {100, -88, 7, 18, -50}, {84, -78, 7, 19, -50}}},
		{{"Rhouse03"}, kHoursUsual, {{-82, -33, 10, 10, 50}}},
		{{"Rhouse05"}, kHoursUsual, {{86, -37, 12, 11, -50}, {41, -14, 20, 16, -50}, {44, 18, 14, 16, -50}}},
		{{"Inn"}, kHoursLate, {{-44, -205, 20, 17, 50}, {-45, -147, 11, 22, 50}, {-9, -121, 11, 21, 50}}},
		{{"EMarket"}, kHoursLate, {{-76, -77, 8, 11, 50}, {-56, -61, 8, 12, 50}, {-35, -45, 6, 10, 50}}},
		{{"GTavern"}, kHoursLate, {{59, -8, 18, 16, -50}, {100, 26, 16, 17, -50}, {15, 70, 18, 18, -50}, {59, 55, 24, 46, -50}}},
		{{"BTavern"}, kHoursLate, {{-29, 14, 16, 25, 0}}},
		{{"TTavern"}, kHoursLate, {{50, 21, 19, 20, -50}}},
		{{"ITavern"}, kHoursLate, {{-115, 83, 13, 14, 50}}},
		{{"IHouse1"}, kHoursUsual, {{103, -79, 6, 11, 0}}},
		{{"IHouse3"}, kHoursUsual, {{-93, -63, 6, 11, 0}, {16, 29, 9, 17, 0}, {42, 46, 9, 16, 0}}},
		{{"CHouse01"}, kHoursUsual, {{-41, 5, 13, 23, 50, true}}},
		{{"CHouse02"}, kHoursUsual, {{-13, 72, 5, 16, 50}}},
		{{"CHouse03"}, kHoursUsual, {{68, -9, 14, 19, 0, true}}},
		{{"EHouse1"}, kHoursUsual, {{105, -32, 7, 15, -50}, {47, 9, 4, 12, -50}}},
		{{"EHouse3"}, kHoursUsual, {{72, -13, 6, 12, -50}, {43, 9, 6, 12, -50}}},
		{{"RBarracks", "MBarracks"}, kHoursLate, {{-211, -132, 5, 15, 50}, {-193, -120, 5, 15, 50}, {-178, -111, 7, 15, 50}, {-201, -92, 5, 17, 50}, {-184, -81, 5, 18, 50}, {-157, -108, 5, 14, -50}, {-140, -118, 4, 11, -50}, {-205, -41, 9, 14, 50}, {-177, -22, 9, 14, 50}, {-149, -3, 8, 14, 50}, {-120, 16, 8, 14, 50}, {-91, 35, 8, 13, 50}, {-62, 37, 6, 11, -50}, {-30, 16, 8, 12, -50}, {116, -115, 9, 13, -50}, {145, -135, 6, 13, -50}}},
		{{"EBarracks"}, kHoursLate, {{-25, 16, 14, 45, -50}, {1, -147, 9, 18, 50}, {-28, -39, 7, 25, -50}, {86, -123, 6, 25, -50}}},
		{{"BBarracks"}, kHoursLate, {{-209, -55, 11, 9, 0}, {-189, -53, 11, 11, 0}}},
		{{"RBlacksmith", "MBlacksmith"}, kHoursEarly, {{-57, -23, 19, 26, -50}, {-127, -111, 9, 19, 50}, {-35, -121, 11, 22, -50}, {27, -133, 11, 21, 50}}},
		{{"CBlacksmith"}, kHoursEarly, {{27, -37, 11, 24, 50}}},
		{{"TBlacksmith"}, kHoursEarly, {{103, -7, 18, 17, -50}, {82, 11, 20, 21, -50}, {64, 26, 20, 27, -50}, {2, 24, 16, 14, 50}, {-34, 4, 13, 12, 50}}},
		{{"RTemple"}, kHoursLate, {{-43, -19, 26, 50, 50}}},
		{{"MTemple"}, kHoursLate, {{-57, -7, 26, 50, 50}}},
		{{"CTemple"}, kHoursLate, {{101, 63, 23, 38, -50}, {76, 123, 6, 10, 0}, {86, 125, 5, 8, 0}, {147, 71, 6, 9, 0}, {157, 71, 8, 10, 0}}},
		{{"ETempleOfHorusAndAnubis"}, kHoursLate, {{-61, -28, 26, 62, 50}}},
		{{"ITemple"}, kHoursLate, {{-45, 4, 13, 15, 50}, {63, 78, 26, 47, -50}, {-69, -14, 13, 16, 50}, {-20, 22, 13, 16, 50}, {20, 20, 14, 13, -50}, {68, -16, 13, 13, -50}}},
		{{"GDruidHouse"}, kHoursLate, {{40, -92, 11, 19, 0}}},
		{{"RTownhall"}, kHoursLate, {{-102, -164, 10, 22, 50}}},
		{{"MTownhall"}, kHoursLate, {{-101, -121, 10, 22, 50}}},
		{{"CTownhall"}, kHoursLate, {{-76, -72, 8, 13, 50}, {-38, -45, 7, 11, 50}, {-20, -31, 5, 11, 50}, {47, -55, 6, 10, -50}, {-188, -28, 4, 9, 0}, {14, 107, 5, 8, 0}}},
		{{"RVillage"}, kHoursUsual, {{-10, 45, 20, 24, 50}}},
		{{"BVillage"}, kHoursUsual, {{-17, -59, 10, 16, 0}, {-69, -112, 15, 20, 0}, {24, -119, 15, 18, 0}}},
		{{"CVillage"}, kHoursUsual, {{-124, -122, 12, 9, 0}, {-21, -6, 7, 18, 50}, {19, -12, 7, 17, -50}, {-76, -180, 8, 12, 0}, {-44, -174, 11, 8, 0}, {-153, -128, 7, 11, 0}}},
		{{"EVillage"}, kHoursUsual, {{38, 40, 22, 37, 50}}},
	};
	return houses;
}

float WindowLight(uint32_t clock, int dayNight, int hours, uint32_t dice, int dayLength)
{
	const bool late = hours == kHoursLate, early = hours == kHoursEarly && dayNight != kNightAlways;
	if (dayNight == kDayAlways) return 0;
	dice = (dice ^ dice >> 15) * 2246822519u;
	dice ^= dice >> 13;
	// Of a hundred of them, those that are dark all night.
	if (dice % 100 < (late ? 10u : 25u)) return 0;
	const uint32_t dark = kDuskMs + kNightMs + kDawnMs;
	// With the night always on, the middle of it.
	uint32_t at = kDuskMs + kNightMs / 3;
	if (dayNight != kNightAlways) {
		at = DayClock(clock, dayLength);
		if (at < kDayMs) return 0;
		at -= kDayMs;
	}
	// When it is lit, along the dusk, and when it goes out: from the first hours of the night on, or with the dawn, or before it is late.
	const uint32_t on = kDuskMs / 4 + (dice >> 8 & 0xff) * (kDuskMs / 2) / 0xff;
	const uint32_t first = late ? kDuskMs + kNightMs * 3 / 4 : early ? kDuskMs + kNightMs * 3 / 20 : kDuskMs + kNightMs / 5;
	const uint32_t last = early ? kDuskMs + kNightMs / 2 : dark - kDawnMs / 3;
	const uint32_t off = first + (dice >> 16 & 0xff) * (last - first) / 0xff;
	if (at <= on || at >= off) return 0;
	return std::min(1.0f, static_cast<float>(std::min(at - on, off - at)) / kLitInMs);
}

bool WindowOver(const WorldSprite &picture, const HouseWindow &window, int px, int py, WorldSprite &out)
{
	if (picture.kind != kSpriteIndexed && picture.kind != kSpriteRgb) return false;
	const float w = window.w, h = static_cast<float>(window.h) + std::ceil(static_cast<float>(std::abs(window.lean) * window.w) / 100);
	const float x = std::floor(static_cast<float>(px + window.x) - w / 2), y = std::floor(static_cast<float>(py + window.y) - h / 2);
	const float left = std::max(x, picture.x), top = std::max(y, picture.y), right = std::min(x + w, picture.x + picture.w), bottom = std::min(y + h, picture.y + picture.h);
	if (left >= right || top >= bottom) return false;
	out = picture;
	out.kind = kSpriteWindow;
	out.x = left;
	out.y = top;
	out.w = right - left;
	out.h = bottom - top;
	out.cellX = static_cast<uint16_t>(picture.cellX + static_cast<int>(left - picture.x) * (picture.texels == kWorldTexelsRgb ? 2 : 1));
	out.cellY = static_cast<uint16_t>(picture.cellY + static_cast<int>(top - picture.y));
	return true;
}
