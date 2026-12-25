// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#define NOMINMAX
#include "check.h"

#include <algorithm>
#include <cmath>

#include "game/sky.h"

namespace {
const uint32_t kMinute = 60000, kNoon = 4 * kMinute, kMidnight = kDayMs + kDuskMs + kNightMs / 2;
const int kSpring = 0, kAutumn = 2;
const uint32_t kSeed = 12345;

WorldSky Clear(uint32_t clock) { return SkyAt(clock, kSpring, kSeed, kDayCycle, kWeatherClear); }
WorldSky Auto(uint32_t clock, int season = kSpring, uint32_t seed = kSeed) { return SkyAt(clock, season, seed, kDayCycle, kWeatherAuto); }

bool Same(const WorldSky &a, const WorldSky &b)
{
	return std::equal(a.light, a.light + 3, b.light) && a.night == b.night && a.rain == b.rain && a.snow == b.snow;
}

float Furthest(const WorldSky &a, const WorldSky &b)
{
	float d = std::max({std::fabs(a.night - b.night), std::fabs(a.rain - b.rain), std::fabs(a.snow - b.snow)});
	for (int i = 0; i < 3; i++) d = std::max(d, std::fabs(a.light[i] - b.light[i]));
	return d;
}

void noon_changes_nothing()
{
	CHECK(!Clear(kNoon).Shades());
	CHECK(!Clear(0).Shades());
	CHECK(!Clear(kWholeDayMs + kNoon).Shades());
	CHECK(std::fabs(SkyBrightness(Clear(kNoon)) - 1) < 0.001f);
	CHECK(Clear(kMidnight).Shades());
}

void night_keeps_its_least_light()
{
	float least = 1;
	for (int weather = 0; weather < kWeatherCount; weather++) {
		for (int day = 0; day < kDayNightCount; day++) {
			for (uint32_t at = 0; at < 4 * kWholeDayMs; at += 1000) least = std::min(least, SkyBrightness(SkyAt(at, kSpring, kSeed, day, weather)));
		}
	}
	CHECK(least >= kLeastLight);
	// Dark enough for a night, though, and blue.
	const WorldSky night = Clear(kMidnight);
	CHECK(SkyBrightness(night) < 0.6f);
	CHECK(night.light[2] > night.light[0]);
	CHECK(night.night == 1);
}

void light_never_jumps()
{
	// A tenth of a second of the match apart, over a few days; the change adds up all the same.
	float most = 0, sum = 0;
	WorldSky before = Auto(0);
	for (uint32_t at = 100; at < 3 * kWholeDayMs; at += 100) {
		const WorldSky now = Auto(at);
		most = std::max(most, Furthest(before, now));
		sum += Furthest(before, now);
		before = now;
	}
	CHECK(most < 0.01f);
	CHECK(sum > 3);
}

void same_clock_same_sky()
{
	bool same = true, other = false;
	for (uint32_t at = 0; at < 6 * kWholeDayMs; at += 5000) {
		same = same && Same(Auto(at), Auto(at));
		other = other || !Same(Auto(at), Auto(at, kSpring, kSeed + 1));
	}
	CHECK(same);
	CHECK(other);

	const int bounds[4] = {0, 0, 16384, 11585}, wider[4] = {0, 0, 32768, 23170};
	const int races[3] = {1, 4, 2}, others[3] = {4, 1, 2};
	CHECK(SkySeed(bounds, races, 3) == SkySeed(bounds, races, 3));
	CHECK(SkySeed(bounds, races, 3) != SkySeed(wider, races, 3));
	CHECK(SkySeed(bounds, races, 3) != SkySeed(bounds, others, 3));
}

void winter_snows_the_rest_rains()
{
	int wet = 0, white = 0;
	bool mixed = false;
	for (uint32_t seed = 0; seed < 40; seed++) {
		for (uint32_t at = 0; at < 60 * kMinute; at += 10000) {
			const WorldSky spring = Auto(at, kSpring, seed), autumn = Auto(at, kAutumn, seed), winter = Auto(at, kSeasonWinter, seed);
			mixed = mixed || spring.snow > 0 || autumn.snow > 0 || winter.rain > 0;
			wet += spring.rain > 0;
			white += winter.snow > 0;
		}
	}
	CHECK(!mixed);
	CHECK(wet > 0 && wet == white);
}

void rain_is_the_exception()
{
	// Less than a quarter of the time; and between one and the next there are five minutes at least without any.
	int wet = 0, all = 0;
	uint32_t shortest = UINT32_MAX;
	for (uint32_t seed = 0; seed < 60; seed++) {
		uint32_t ended = 0;
		float before = 0;
		for (uint32_t at = 0; at < 120 * kMinute; at += 2000) {
			const float rain = Auto(at, kSpring, seed).rain;
			if (before > 0 && rain == 0) ended = at;
			if (before == 0 && rain > 0 && ended) shortest = std::min(shortest, at - ended);
			wet += rain > 0;
			all++;
			before = rain;
		}
	}
	CHECK(wet > all / 10 && wet < all / 4);
	CHECK(shortest != UINT32_MAX && shortest >= 5 * kMinute);
}

void starts_clear()
{
	bool clear = true, later = false;
	for (uint32_t seed = 0; seed < 200; seed++) {
		for (uint32_t at = 0; at <= 2 * kMinute; at += 1000) clear = clear && !Auto(at, kSpring, seed).Falls();
		for (uint32_t at = 2 * kMinute; at < 10 * kMinute; at += 1000) later = later || Auto(at, kSpring, seed).Falls();
	}
	CHECK(clear);
	CHECK(later);
}

void weather_fades()
{
	// It never comes nor goes in less than half a minute, and it does come whole.
	uint32_t from = 0, quickest = UINT32_MAX;
	float hardest = 0;
	for (uint32_t seed = 0; seed < 40; seed++) {
		float before = 0;
		for (uint32_t at = 0; at < 60 * kMinute; at += 500) {
			const float rain = Auto(at, kSpring, seed).rain;
			if (before == 0 && rain > 0) from = at;
			if (before < 0.6f && rain >= 0.6f) quickest = std::min(quickest, at - from);
			hardest = std::max(hardest, rain);
			before = rain;
		}
	}
	CHECK(quickest != UINT32_MAX && quickest >= 15000);
	CHECK(hardest > 0.9f && hardest <= 1);
}

void settings_win()
{
	for (uint32_t at = 0; at < 2 * kWholeDayMs; at += 7000) {
		const WorldSky night = SkyAt(at, kSpring, kSeed, kNightAlways, kWeatherClear), day = SkyAt(at, kSpring, kSeed, kDayAlways, kWeatherClear);
		CHECK(night.night == 1 && !night.Falls());
		CHECK(day.night == 0 && !day.Shades());
		const WorldSky rain = SkyAt(at, kSeasonWinter, kSeed, kDayCycle, kWeatherRain), snow = SkyAt(at, kSpring, kSeed, kDayCycle, kWeatherSnow);
		CHECK(rain.rain == 1 && rain.snow == 0);
		CHECK(snow.snow == 1 && snow.rain == 0);
	}
}

void off_draws_nothing()
{
	bool nothing = true;
	for (uint32_t at = 0; at < 4 * kWholeDayMs; at += 1000) {
		const WorldSky sky = SkyAt(at, kSeasonWinter, kSeed, kDayAlways, kWeatherClear);
		nothing = nothing && !sky.Shades() && !sky.Falls();
	}
	CHECK(nothing);
	// The clouds take light from the day, so rain alone is drawn too.
	CHECK(SkyAt(kNoon, kSpring, kSeed, kDayAlways, kWeatherRain).Shades());
}
}

int main()
{
	noon_changes_nothing();
	night_keeps_its_least_light();
	light_never_jumps();
	same_clock_same_sky();
	winter_snows_the_rest_rains();
	rain_is_the_exception();
	starts_clear();
	weather_fades();
	settings_win();
	off_draws_nothing();
	return test::Summary("sky");
}
