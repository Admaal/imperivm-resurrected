// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#define NOMINMAX
#include "check.h"

#include <algorithm>
#include <cmath>
#include <iterator>
#include <vector>

#include "game/sky.h"

namespace {
const uint32_t kMinute = 60000, kNoon = 4 * kMinute, kMidnight = kDayMs + kDuskMs + kNightMs / 2;
// The part of the snow in what falls: all of it, over the snow, and none.
const float kSnowy = 1, kSpring = 0;
const uint32_t kSeed = 12345;

WorldSky Clear(uint32_t clock) { return SkyAt(clock, kSpring, kSeed, kDayCycle, kWeatherNone); }
WorldSky Auto(uint32_t clock, float snowy = kSpring, uint32_t seed = kSeed) { return SkyAt(clock, snowy, seed, kDayCycle, kWeatherAuto); }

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

// When each shower of `minutes` of a match starts, in ms.
std::vector<uint32_t> Showers(int often, uint32_t seed, uint32_t minutes)
{
	std::vector<uint32_t> starts;
	float before = 0;
	for (uint32_t at = 0; at < minutes * kMinute; at += 2000) {
		const float rain = SkyAt(at, kSpring, seed, kDayCycle, kWeatherAuto, often).rain;
		if (before == 0 && rain > 0) starts.push_back(at);
		before = rain;
	}
	return starts;
}

void it_falls_as_often_as_chosen()
{
	size_t showers[kOftenCount] = {};
	uint32_t closest[kOftenCount], soonest = UINT32_MAX, latest = 0;
	std::fill(std::begin(closest), std::end(closest), UINT32_MAX);
	for (int often = 0; often < kOftenCount; often++) {
		for (uint32_t seed = 0; seed < 60; seed++) {
			const std::vector<uint32_t> starts = Showers(often, seed, 180);
			showers[often] += starts.size();
			for (size_t i = 1; i < starts.size(); i++) closest[often] = std::min(closest[often], starts[i] - starts[i - 1]);
			if (often != kOftenMuch || starts.empty()) continue;
			soonest = std::min(soonest, starts[0]);
			latest = std::max(latest, starts[0]);
		}
	}
	CHECK(showers[kOftenLittle] > 0 && showers[kOftenLittle] * 3 < showers[kOftenNormal] * 2 && showers[kOftenNormal] * 3 < showers[kOftenMuch] * 2);
	CHECK(closest[kOftenLittle] >= 20 * kMinute && closest[kOftenNormal] >= 8 * kMinute && closest[kOftenMuch] >= 8 * kMinute);
	// No more than one each half an hour, each quarter, or each nine minutes.
	CHECK(showers[kOftenLittle] <= 60 * 180 / 30 && showers[kOftenNormal] <= 60 * 180 / 15 && showers[kOftenMuch] == 60 * 180 / 9);
	// With the most of it, every match has one soon.
	CHECK(soonest >= 3 * kMinute && latest < 4 * kMinute);
	// It is only for the automatic one, and what is not one of them is the usual.
	CHECK(!SkyAt(5 * kMinute, kSpring, kSeed, kDayCycle, kWeatherNone, kOftenMuch).Falls());
	CHECK(Same(SkyAt(5 * kMinute, kSpring, kSeed, kDayCycle, kWeatherAuto, 77), Auto(5 * kMinute)));
}

void a_day_lasts_as_chosen()
{
	const auto sky = [](uint32_t at, int length) { return SkyAt(at, kSpring, kSeed, kDayCycle, kWeatherNone, kOftenNormal, length); };
	bool same = true, rains = true, wet = false;
	for (uint32_t at = 0; at < 8 * kWholeDayMs; at += 1000) {
		same = same && Same(sky(at, kDayShort), Clear(at * 2)) && Same(sky(at * 2, kDayLong), Clear(at)) && Same(sky(at, kDayNormal), Clear(at));
		// What falls comes at its own time, however long the day is.
		const WorldSky usual = Auto(at), quick = SkyAt(at, kSpring, kSeed, kDayCycle, kWeatherAuto, kOftenNormal, kDayShort);
		rains = rains && usual.rain == quick.rain && usual.wind == quick.wind && usual.strike == quick.strike;
		wet = wet || usual.rain > 0;
	}
	CHECK(same);
	CHECK(rains && wet);
	// After many hours of match too.
	CHECK(DayClock(4000000000u, kDayShort) < kWholeDayMs && DayClock(4000000000u, kDayLong) < kWholeDayMs);
	CHECK(SkyAt(5 * kMinute, kSpring, kSeed, kDayCycle, kWeatherNone, kOftenNormal, kDayShort).night == 1);
}

void snow_in_view()
{
	const uint8_t snow = kFirstSnowyLand + 2, green = 3, autumn = kLastSnowyLand + 1;
	// 40 by 20 cells, the first 8 rows white: El Muro del Norte, more or less.
	std::vector<uint8_t> types;
	for (int i = 0; i < 40 * 20; i++) types.push_back(i / 40 < 8 ? snow : i % 2 ? green : autumn);
	SnowyLand land;
	land.Set(1, 40, 20, types);
	const auto in = [&](float left, float top, float right, float bottom) { return land.In(left * 64, top * 64, right * 64, bottom * 64); };
	CHECK(in(3, 0, 13, 8) == 1);
	CHECK(in(3, 9, 13, 20) == 0);
	CHECK(std::fabs(in(3, 4, 13, 12) - 0.5f) < 0.001f);
	CHECK(std::fabs(in(0, 0, 40, 20) - 0.4f) < 0.001f);
	// Past the edges only the land there is counts; wholly out of it, its nearest.
	CHECK(std::fabs(in(-30, -8, 10, 16) - 0.5f) < 0.001f);
	CHECK(in(-90, -90, -50, -50) == 1 && in(100, 100, 120, 120) == 0);
	// Less than a cell is that cell, and a view turned inside out is not a crash.
	CHECK(in(5.2f, 2.2f, 5.4f, 2.4f) == 1 && in(5.2f, 12.2f, 5.4f, 12.4f) == 0);
	CHECK(in(9, 12, 3, 9) == 0);
	// In winter it is white everywhere, painted or not; a land that cannot be read has none.
	land.Set(kSeasonWinter, 40, 20, types);
	CHECK(in(3, 9, 13, 20) == 1);
	land.Set(kSeasonWinter, 0, 0, {});
	CHECK(in(0, 0, 1, 1) == 1);
	land.Set(1, 0, 0, {});
	CHECK(in(0, 0, 1, 1) == 0);
	land.Set(1, 40, 20, {snow, snow});
	CHECK(in(0, 0, 1, 1) == 0);
	CHECK(SnowyLand().In(0, 0, 1000, 1000) == 0);
}

void it_falls_as_the_ground_is()
{
	// Over the snow, snow; over the rest, rain; over both, both, and never more than there would be of one.
	CHECK(SnowOf(0) == 0 && SnowOf(0.15f) == 0 && SnowOf(0.85f) == 1 && SnowOf(1) == 1 && std::fabs(SnowOf(0.5f) - 0.5f) < 0.001f);
	float before = 0;
	for (float share = 0; share <= 1; share += 0.01f) {
		CHECK(SnowOf(share) >= before);
		before = SnowOf(share);
	}
	int mixed = 0;
	for (uint32_t at = 0; at < 60 * kMinute; at += 1000) {
		const WorldSky rain = Auto(at, 0), both = Auto(at, 0.5f), snow = Auto(at, 1);
		CHECK(std::fabs(both.rain + both.snow - rain.rain) < 0.001f && std::fabs(rain.rain - snow.snow) < 0.001f);
		CHECK(std::fabs(both.rain - both.snow) < 0.001f);
		CHECK(rain.night == snow.night);
		mixed += both.rain > 0;
	}
	CHECK(mixed > 100);
}

void no_lightning_over_snow()
{
	int green = 0;
	bool white = false;
	for (uint32_t at = 0; at < 20 * kMinute; at += 500) {
		green += SkyAt(at, 0.2f, kSeed, kDayCycle, kWeatherAuto, kOftenMuch).strike != 0;
		white = white || SkyAt(at, 0.8f, kSeed, kDayCycle, kWeatherAuto, kOftenMuch).strike;
	}
	CHECK(green > 100);
	CHECK(!white);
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
		for (int often = 0; often < kOftenCount; often++) {
			for (uint32_t at = 0; at <= 2 * kMinute; at += 1000) clear = clear && !SkyAt(at, kSpring, seed, kDayCycle, kWeatherAuto, often).Falls();
		}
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
	for (uint32_t seed = 0; seed < 60; seed++) {
		float before = 0;
		for (uint32_t at = 0; at < 60 * kMinute; at += 500) {
			const float rain = SkyAt(at, kSpring, seed, kDayCycle, kWeatherAuto, static_cast<int>(seed % kOftenCount)).rain;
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
	it_falls_as_often_as_chosen();
	a_day_lasts_as_chosen();
	snow_in_view();
	it_falls_as_the_ground_is();
	no_lightning_over_snow();
	only_storms_strike();
	wind_comes_with_the_weather();
	starts_clear();
	weather_fades();
	settings_win();
	off_draws_nothing();
	return test::Summary("sky");
}
