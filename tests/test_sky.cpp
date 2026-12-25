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
const bool kSnowy = true, kSpring = false;
const uint32_t kSeed = 12345;

WorldSky Clear(uint32_t clock) { return SkyAt(clock, kSpring, kSeed, kDayCycle, kWeatherNone); }
WorldSky Auto(uint32_t clock, bool snowy = kSpring, uint32_t seed = kSeed) { return SkyAt(clock, snowy, seed, kDayCycle, kWeatherAuto); }

bool Same(const WorldSky &a, const WorldSky &b)
{
	return std::equal(a.light, a.light + 3, b.light) && a.night == b.night && a.rain == b.rain && a.snow == b.snow && a.wind == b.wind && a.strike == b.strike;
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
	for (int weather = 0; weather <= kWeatherNone; weather++) {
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
	float most = 0, sum = 0, gust = 0;
	WorldSky before = Auto(0);
	for (uint32_t at = 100; at < 3 * kWholeDayMs; at += 100) {
		const WorldSky now = Auto(at);
		most = std::max(most, Furthest(before, now));
		sum += Furthest(before, now);
		gust = std::max(gust, std::fabs(before.wind - now.wind));
		before = now;
	}
	CHECK(most < 0.01f);
	CHECK(gust > 0 && gust < 0.02f);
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
			const WorldSky spring = Auto(at, kSpring, seed), winter = Auto(at, kSnowy, seed);
			mixed = mixed || spring.snow > 0 || winter.rain > 0;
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

void trying_shows_it_soon_where_it_belongs()
{
	for (uint32_t from : {0u, 7 * kMinute, 40 * kMinute}) {
		int rains = 0, snows = 0, strikes = 0, dry = 0;
		uint32_t last = 0;
		bool wrong = false;
		for (uint32_t at = from; at < from + 5 * kMinute; at += 500) {
			const WorldSky green = SkyAt(at, kSpring, kSeed, kDayCycle, kWeatherAuto, true), white = SkyAt(at, kSnowy, kSeed, kDayCycle, kWeatherAuto, true);
			rains += green.rain > 0.9f;
			snows += white.snow > 0.9f;
			dry += !green.Falls() && !white.Falls();
			wrong = wrong || green.snow > 0 || white.rain > 0 || white.strike;
			strikes += green.strike && green.strike != last;
			if (green.strike) last = green.strike;
		}
		CHECK(!wrong);
		CHECK(rains > 200 && snows > 200 && dry > 80);
		CHECK(strikes >= 6);
	}
	// It is only for the automatic one.
	CHECK(!SkyAt(80000, kSpring, kSeed, kDayCycle, kWeatherNone, true).Falls());
}

void it_snows_where_there_is_snow()
{
	const auto land = [](int snowy, int green, int autumn) {
		std::vector<uint8_t> types(static_cast<size_t>(snowy), static_cast<uint8_t>(kFirstSnowyLand + 2));
		types.insert(types.end(), static_cast<size_t>(green), 3);
		types.insert(types.end(), static_cast<size_t>(autumn), static_cast<uint8_t>(kLastSnowyLand + 1));
		return types;
	};
	// In winter always; in the rest of the year with much snow painted on the land, as El Muro del Norte (53 %), and not with a corner of it.
	CHECK(SnowyMap(kSeasonWinter, land(0, 100, 0)) && SnowyMap(kSeasonWinter, {}));
	CHECK(SnowyMap(1, land(53, 47, 0)));
	CHECK(!SnowyMap(1, land(28, 47, 25)) && !SnowyMap(2, land(0, 0, 100)) && !SnowyMap(1, land(0, 100, 0)));
	CHECK(!SnowyMap(1, {}));
}

void only_storms_strike()
{
	int showers = 0, storms = 0;
	bool dry = false;
	for (uint32_t seed = 0; seed < 60; seed++) {
		float before = 0;
		bool struck = false;
		for (uint32_t at = 0; at < 120 * kMinute; at += 1000) {
			const WorldSky sky = Auto(at, kSpring, seed);
			struck = struck || (sky.strike && sky.rain > 0);
			if (before > 0 && sky.rain == 0) {
				showers++;
				storms += struck;
				struck = false;
			}
			// The last stroke of a storm may be told for a while after it.
			dry = dry || (sky.strike && sky.rain == 0 && Auto(at > 30000 ? at - 30000 : 0, kSpring, seed).rain == 0);
			before = sky.rain;
		}
		for (uint32_t at = 0; at < 60 * kMinute; at += 3000) dry = dry || Auto(at, kSnowy, seed).strike;
	}
	CHECK(!dry);
	CHECK(showers > 50 && storms > showers / 6 && storms < showers / 2);
	bool still = true;
	int strikes = 0;
	uint32_t last = 0;
	for (uint32_t at = 0; at < 10 * kMinute; at += 250) {
		still = still && !SkyAt(at, kSpring, kSeed, kDayCycle, kWeatherRain).strike && !SkyAt(at, kSpring, kSeed, kDayCycle, kWeatherSnow).strike;
		const WorldSky storm = SkyAt(at, kSpring, kSeed, kDayCycle, kWeatherStorm);
		CHECK(storm.rain == 1 && storm.snow == 0);
		strikes += storm.strike && storm.strike != last;
		if (storm.strike) last = storm.strike;
	}
	CHECK(still);
	CHECK(strikes > 20 && strikes < 100);
}

void wind_comes_with_the_weather()
{
	double storm = 0, rain = 0, snow = 0;
	float least = 1, most = 0;
	int n = 0;
	for (uint32_t at = 0; at < 20 * kMinute; at += 500, n++) {
		const float s = SkyAt(at, kSpring, kSeed, kDayCycle, kWeatherStorm).wind;
		storm += s;
		least = std::min(least, s);
		most = std::max(most, s);
		rain += SkyAt(at, kSpring, kSeed, kDayCycle, kWeatherRain).wind;
		snow += SkyAt(at, kSpring, kSeed, kDayCycle, kWeatherSnow).wind;
		CHECK(SkyAt(at, kSpring, kSeed, kDayCycle, kWeatherNone).wind == 0);
	}
	CHECK(storm / n > 0.5 && snow / n > 0.3 && rain / n > 0.05 && rain < snow);
	// In gusts.
	CHECK(least > 0.2f && most <= 1 && most - least > 0.25f);
	// Now and then with a dry sky too, but most of the time there is none.
	int dry = 0, blows = 0;
	for (uint32_t at = 0; at < 600 * kMinute; at += 5000) {
		const WorldSky sky = Auto(at);
		if (sky.Falls()) continue;
		dry++;
		blows += sky.wind > 0;
	}
	CHECK(blows > dry / 20 && blows < dry / 2);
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
		const WorldSky night = SkyAt(at, kSpring, kSeed, kNightAlways, kWeatherNone), day = SkyAt(at, kSpring, kSeed, kDayAlways, kWeatherNone);
		CHECK(night.night == 1 && !night.Falls());
		CHECK(day.night == 0 && !day.Shades());
		const WorldSky rain = SkyAt(at, kSnowy, kSeed, kDayCycle, kWeatherRain), snow = SkyAt(at, kSpring, kSeed, kDayCycle, kWeatherSnow);
		CHECK(rain.rain == 1 && rain.snow == 0);
		CHECK(snow.snow == 1 && snow.rain == 0);
	}
}

void off_draws_nothing()
{
	bool nothing = true;
	for (uint32_t at = 0; at < 4 * kWholeDayMs; at += 1000) {
		const WorldSky sky = SkyAt(at, kSnowy, kSeed, kDayAlways, kWeatherNone);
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
	trying_shows_it_soon_where_it_belongs();
	it_snows_where_there_is_snow();
	only_storms_strike();
	wind_comes_with_the_weather();
	starts_clear();
	weather_fades();
	settings_win();
	off_draws_nothing();
	return test::Summary("sky");
}
