// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#define NOMINMAX
#include "check.h"

#include <algorithm>
#include <vector>

#include "ui/skypaint.h"

using namespace optionsui;

namespace {
const int kW = 320, kH = 200;
const uint32_t kGrass = 0x607040;

struct Picture {
	int w, h;
	std::vector<uint32_t> px;
	explicit Picture(uint32_t color = kGrass, int width = kW, int height = kH) : w(width), h(height), px(static_cast<size_t>(width) * height, color) {}
	uint32_t At(int x, int y) const { return px[static_cast<size_t>(y) * w + x]; }
	Picture &Paint(const WorldSky &sky, const SkyThings &things = {}, double seconds = 5, const LightningNow &lightning = {}, float scale = 1)
	{
		PaintSky(px.data(), w, h, scale, sky, lightning, things, seconds);
		return *this;
	}
	int Differ(const Picture &o) const
	{
		int n = 0;
		for (size_t i = 0; i < px.size(); i++) n += px[i] != o.px[i];
		return n;
	}
};

int Bright(uint32_t c) { return static_cast<int>((c >> 16 & 255) + (c >> 8 & 255) + (c & 255)); }

WorldSky Night() { return SkyAt(0, 0, 1, kNightAlways, kWeatherNone); }
WorldSky Falls(int weather) { return SkyAt(5000, 0, 1, kDayAlways, weather); }

void day_leaves_it_as_it_is()
{
	const Picture before;
	CHECK_EQ(Picture().Paint(WorldSky()).Differ(before), 0);
	// Nor do the lamps show by day.
	SkyThings things;
	AddNightFires({Fire::kVillage, 0, 160, 100, 100, 220, 150, 7}, things.lights);
	CHECK_EQ(Picture().Paint(WorldSky(), things).Differ(before), 0);
}

void night_darkens()
{
	const Picture night = Picture().Paint(Night());
	const WorldSky sky = Night();
	for (int shift = 0; shift < 24; shift += 8) {
		const int was = static_cast<int>(kGrass >> shift & 255), is = static_cast<int>(night.At(90, 60) >> shift & 255);
		CHECK(std::abs(is - static_cast<int>(static_cast<float>(was) * sky.light[2 - shift / 8])) <= 2);
	}
	SkyThings things;
	WorldLight lamp;
	lamp.x = 160;
	lamp.y = 100;
	lamp.reach = 60;
	lamp.color = 0xe02484ff;
	things.lights = {lamp};
	const Picture lit = Picture().Paint(Night(), things);
	CHECK(Bright(lit.At(160, 110)) > Bright(night.At(160, 110)) + 40);
	CHECK_EQ(lit.At(10, 10), night.At(10, 10));
	// It is a warm light.
	CHECK((lit.At(160, 110) >> 16 & 255) > (lit.At(160, 110) & 255));
}

void windows_only_in_their_opening()
{
	// A pale wall with a dark opening in it, and another out of the window's frame.
	Picture wall(0xb0a890);
	for (int y = 90; y < 110; y++) {
		for (int x = 150; x < 160; x++) wall.px[static_cast<size_t>(y) * kW + x] = 0x100c08;
		for (int x = 200; x < 210; x++) wall.px[static_cast<size_t>(y) * kW + x] = 0x100c08;
	}
	SkyThings things;
	LitWindow window;
	window.x = 100;
	window.y = 60;
	window.window = {58, 40, 24, 26, 0};
	window.light = 1;
	things.windows = {window};
	Picture lit = wall, dark = wall;
	lit.Paint(Night(), things);
	dark.Paint(Night());
	CHECK(Bright(lit.At(155, 100)) > 300);
	CHECK((lit.At(155, 100) >> 16 & 255) > (lit.At(155, 100) & 255) + 60);
	for (int y = 0; y < kH; y++) {
		for (int x = 0; x < kW; x++) {
			if (x < 150 || x >= 160 || y < 90 || y >= 110) CHECK(lit.At(x, y) == dark.At(x, y));
		}
	}
	things.windows[0].light = 0;
	Picture out = wall;
	CHECK_EQ(out.Paint(Night(), things).Differ(dark), 0);
}

void rain_and_snow_move()
{
	for (int weather : {kWeatherRain, kWeatherSnow, kWeatherStorm}) {
		const WorldSky sky = weather == kWeatherSnow ? SkyAt(5000, 1, 1, kDayAlways, weather) : Falls(weather);
		WorldSky still = sky;
		still.rain = still.snow = 0;
		const Picture dry = Picture().Paint(still), now = Picture().Paint(sky, {}, 5), then = Picture().Paint(sky, {}, 5.05), again = Picture().Paint(sky, {}, 5);
		// Some of the picture, and never most of it.
		CHECK(now.Differ(dry) > kW * kH / 200);
		CHECK(now.Differ(dry) < kW * kH / 3);
		CHECK(now.Differ(then) > kW * kH / 300);
		CHECK_EQ(now.Differ(again), 0);
	}
	// With half of it there is less.
	WorldSky half = Falls(kWeatherRain), still = half;
	half.rain = 0.4f;
	still.rain = 0;
	CHECK(Picture().Paint(half).Differ(Picture().Paint(still)) < Picture().Paint(Falls(kWeatherRain)).Differ(Picture().Paint(still)));
}

// How high over (160, 150) the fire of this strength is brighter than what was there.
int Tall(int strength)
{
	SkyThings things;
	std::vector<SmokeSpot> spots = {{160, 150, strength, 77}};
	AddBlazes(spots, things.blazes, things.blazeLights);
	const Picture lit = Picture(0x202020).Paint(Night(), things);
	int top = 150;
	for (int y = 0; y < 150; y++) {
		for (int x = 120; x < 200; x++) {
			if (Bright(lit.At(x, y)) > 380) top = std::min(top, y);
		}
	}
	return 150 - top;
}

void blaze_is_taller()
{
	CHECK(Tall(95) > 25);
	CHECK(Tall(95) > Tall(15));
	CHECK(Tall(95) < 130);
}

void a_flash_lights_it_all()
{
	LightningNow l;
	l.flash = 1;
	const Picture dark = Picture().Paint(Night()), lit = Picture().Paint(Night(), {}, 5, l);
	CHECK(Bright(lit.At(20, 20)) > Bright(dark.At(20, 20)) + 60);
	LightningNow b;
	b.bolt = 1;
	b.x = 0.5f;
	b.y = 0.7f;
	const Picture bolt = Picture().Paint(Night(), {}, 5, b);
	CHECK(bolt.Differ(dark) > 200);
	// Its foot, white.
	CHECK(Bright(bolt.At(160, 138)) > 600);
}

void tiny_boxes()
{
	const uint32_t kGuard = 0x12345678;
	LightningNow l;
	l.flash = l.bolt = 1;
	l.x = l.y = 0.5f;
	WorldSky sky = Falls(kWeatherStorm);
	sky.snow = 1;
	sky.night = 1;
	SkyThings things;
	LitWindow window;
	window.window = {0, 0, 40, 40, 50};
	window.light = 1;
	things.windows = {window};
	AddNightFires({Fire::kVillage, 0, 1, 1, -3000, 3000, 2, 7}, things.lights);
	std::vector<SmokeSpot> spots = {{0, 0, 95, 77}, {-900, 5000, 95, 78}};
	AddBlazes(spots, things.blazes, things.blazeLights);
	for (int w : {0, 1, 2, 7}) {
		for (int h : {0, 1, 3, 9}) {
			for (float scale : {0.05f, 1.0f, 3.0f}) {
				std::vector<uint32_t> px(static_cast<size_t>(w) * h + 64, kGuard);
				std::fill(px.begin() + 32, px.end() - 32, kGrass);
				PaintSky(px.data() + 32, w, h, scale, sky, l, things, 5);
				CHECK(std::all_of(px.begin(), px.begin() + 32, [&](uint32_t c) { return c == kGuard; }));
				CHECK(std::all_of(px.end() - 32, px.end(), [&](uint32_t c) { return c == kGuard; }));
			}
		}
	}
}
}

int main()
{
	day_leaves_it_as_it_is();
	night_darkens();
	windows_only_in_their_opening();
	rain_and_snow_move();
	blaze_is_taller();
	a_flash_lights_it_all();
	tiny_boxes();
	return test::Summary("skypaint");
}
