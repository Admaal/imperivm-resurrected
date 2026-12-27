// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#define NOMINMAX
#include "check.h"

#include <algorithm>
#include <cmath>

#include "game/lightning.h"
#include "game/skyshow.h"

namespace {
const double kStep = 1.0 / 30;

struct Seen {
	float night0 = 1, night1 = 0, rain = 0, snow = 0, wind = 0, jump = 0;
	bool strikes = false, dry = false, snowOnGrass = false, rainOnSnow = false, snowy = false, grass = false;
};

// All that a preview shows in this many seconds, picture by picture.
Seen Watch(SkyOption option, const SkyChoice &choice, double seconds)
{
	Seen s;
	SkyShow last = ShowSky(option, choice, 0);
	for (double t = 0; t < seconds; t += kStep) {
		const SkyShow now = ShowSky(option, choice, t);
		const WorldSky &sky = now.sky;
		s.night0 = std::min(s.night0, sky.night);
		s.night1 = std::max(s.night1, sky.night);
		s.rain = std::max(s.rain, sky.rain);
		s.snow = std::max(s.snow, sky.snow);
		s.wind = std::max(s.wind, sky.wind);
		s.jump = std::max(s.jump, std::fabs(SkyBrightness(sky) - SkyBrightness(last.sky)));
		s.strikes = s.strikes || sky.strike;
		s.dry = s.dry || !sky.Falls();
		s.snowOnGrass = s.snowOnGrass || (sky.snow > 0 && !now.snowy);
		s.rainOnSnow = s.rainOnSnow || (sky.rain > 0 && now.snowy);
		(now.snowy ? s.snowy : s.grass) = true;
		last = now;
	}
	return s;
}

SkyChoice Day(int dayNight, int length = kDayNormal)
{
	SkyChoice c;
	c.dayNight = dayNight;
	c.dayLength = length;
	return c;
}
SkyChoice Falls(int weather, bool effects = true)
{
	SkyChoice c;
	c.weather = weather;
	c.effects = effects;
	return c;
}
SkyChoice Often(int often)
{
	SkyChoice c;
	c.often = often;
	return c;
}

void day_and_night()
{
	const Seen day = Watch(SkyOption::kDayNight, Day(kDayAlways), 40), night = Watch(SkyOption::kDayNight, Day(kNightAlways), 40), cycle = Watch(SkyOption::kDayNight, Day(kDayCycle), 40);
	CHECK(day.night1 == 0);
	CHECK(night.night0 == 1);
	CHECK(cycle.night0 == 0);
	CHECK(cycle.night1 == 1);
	// The day after comes with no jump, and it all goes by little by little.
	CHECK(cycle.jump < 0.05f);
	for (const Seen &s : {day, night, cycle}) CHECK(s.rain == 0 && s.snow == 0 && !s.strikes);
	// Its windows are those of that hour.
	CHECK_EQ(ShowSky(SkyOption::kDayNight, Day(kNightAlways), 1).dayNight, static_cast<int>(kNightAlways));
	CHECK(ShowSky(SkyOption::kDayNight, Day(kDayCycle), 1).along < 0);
}

// The seconds until the second night, from the first.
double SecondsOfADay(int length)
{
	double first = -1;
	bool dark = true;
	for (double t = 0; t < 200; t += kStep) {
		const bool now = ShowSky(SkyOption::kDayLength, Day(kDayCycle, length), t).sky.night >= 1;
		if (now && !dark) {
			if (first >= 0) return t - first;
			first = t;
		}
		dark = now;
	}
	return 0;
}

void length_of_the_day()
{
	// A second is a minute of the match.
	CHECK(std::fabs(SecondsOfADay(kDayShort) - 8) < 0.1);
	CHECK(std::fabs(SecondsOfADay(kDayNormal) - 16) < 0.1);
	CHECK(std::fabs(SecondsOfADay(kDayLong) - 32) < 0.1);
	const int minutes[] = {8, 16, 32};
	for (int length = 0; length < kDayLengthCount; length++) {
		const SkyChoice c = Day(kDayCycle, length);
		CHECK_EQ(SkyShowMinutes(SkyOption::kDayLength, c), minutes[length]);
		for (double t = 0; t < 40; t += 0.31) {
			const SkyShow s = ShowSky(SkyOption::kDayLength, c, t);
			CHECK(s.along >= 0 && s.along < 1);
			CHECK(std::fabs(SkyShowBar(SkyOption::kDayLength, c, s.along) - s.sky.night) < 0.01f);
		}
	}
}

void weathers()
{
	const Seen rain = Watch(SkyOption::kWeather, Falls(kWeatherRain), 40), snow = Watch(SkyOption::kWeather, Falls(kWeatherSnow), 40);
	const Seen storm = Watch(SkyOption::kWeather, Falls(kWeatherStorm), 40), any = Watch(SkyOption::kWeather, Falls(kWeatherAuto), 40);
	CHECK(rain.rain == 1 && rain.snow == 0 && !rain.dry && !rain.strikes);
	CHECK(snow.snow == 1 && snow.rain == 0 && !snow.dry && !snow.strikes);
	CHECK(storm.rain == 1 && storm.strikes && storm.wind > rain.wind);
	CHECK(any.dry && any.rain > 0.6f && any.snow > 0.6f);
	CHECK(!any.snowOnGrass && !any.rainOnSnow);
	CHECK(any.snowy && any.grass);
	for (const Seen &s : {rain, snow, storm, any}) CHECK(s.night1 == 0);
}

void effects_off()
{
	const Seen on = Watch(SkyOption::kEffects, Falls(kWeatherAuto), 40), off = Watch(SkyOption::kEffects, Falls(kWeatherAuto, false), 40);
	CHECK(on.rain == 1 && on.strikes && on.wind > 0.5f);
	CHECK(off.rain == 0 && off.snow == 0 && off.wind == 0 && !off.strikes);
}

int Showers(int often)
{
	int count = 0;
	bool wet = false;
	for (int i = 0; i < 2000; i++) {
		const bool now = SkyShowBar(SkyOption::kOften, Often(often), static_cast<float>(i) / 2000) > 0.3f;
		count += now && !wet;
		wet = now;
	}
	return count;
}

void how_often()
{
	const int little = Showers(kOftenLittle), normal = Showers(kOftenNormal), much = Showers(kOftenMuch);
	CHECK_EQ(little, 2);
	CHECK_EQ(normal, 4);
	CHECK(much >= 6);
	for (int often = 0; often < kOftenCount; often++) {
		CHECK_EQ(SkyShowMinutes(SkyOption::kOften, Often(often)), 60);
		for (double t = 0; t < 45; t += 0.13) {
			const SkyShow s = ShowSky(SkyOption::kOften, Often(often), t);
			CHECK(s.along >= 0 && s.along < 1);
			CHECK(std::fabs(SkyShowBar(SkyOption::kOften, Often(often), s.along) - s.sky.rain) < 0.02f);
		}
	}
}

// Whatever is chosen, the light never flickers.
void flashes_apart()
{
	for (int option = 0; option <= static_cast<int>(SkyOption::kVolume); option++) {
		for (int weather = 0; weather < kWeatherCount; weather++) {
			Lightning lightning;
			double last = -1e9;
			int flashes = 0;
			for (double t = 0; t < 120; t += kStep) {
				const float flash = lightning.Step(ShowSky(static_cast<SkyOption>(option), Falls(weather), t).sky.strike, t * 1000).flash;
				// A stroke is two pulses in less than a second.
				if (flash < 0.2f || t - last < 1) continue;
				CHECK(t - last > 3.9);
				last = t;
				flashes++;
			}
			if (static_cast<SkyOption>(option) == SkyOption::kEffects) CHECK(flashes >= 10);
		}
	}
}

void the_rest()
{
	const SkyShow fire = ShowSky(SkyOption::kBurning, SkyChoice(), 3);
	CHECK(!fire.sky.Falls());
	// Dark enough for its light to be seen, and not so much that the smoke is not.
	CHECK(fire.sky.night > 0.2f && fire.sky.night < 1);
	const Seen heard = Watch(SkyOption::kVolume, SkyChoice(), 20);
	CHECK(heard.night0 == 1 && heard.rain == 1 && !heard.strikes);
}
}

int main()
{
	day_and_night();
	length_of_the_day();
	weathers();
	effects_off();
	how_often();
	flashes_apart();
	the_rest();
	return test::Summary("skyshow");
}
