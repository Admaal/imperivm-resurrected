// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "game/skyshow.h"

#include <algorithm>
#include <cmath>

namespace {
const double kMinuteMs = 60000;
// How long a whole day takes where the hour itself is what is chosen, and the hour of the match of the weather's frequency.
const double kCycleSeconds = 12, kHourSeconds = 20;
const int kHourMinutes = 60;
// Where it falls all the time, the match goes this many times faster: a stroke of lightning each few seconds.
const double kStormPace = 2;
// The automatic weather: a shower over the grass and one over the snow, a half each, from this long before it begins until this long after it is over.
const double kAutoSeconds = 16, kBeforeMs = 60000, kShowerMs = 3 * kMinuteMs + 40000, kAfterMs = 20000;
// A match whose hour has two, four or seven showers, by their frequency, and whose first one is hard.
const uint32_t kSeed = 56;
// The gusts of wind would be a flicker at the pace of an hour in some seconds: this much of it for how hard it falls.
const float kSteadyWind = 0.3f;
// The hour a building burns at: its light is seen, and the smoke too.
const uint32_t kBurningAt = kDayMs + kDuskMs * 58 / 100;

uint32_t DayMs(int dayLength) { return dayLength == kDayShort ? kWholeDayMs / 2 : dayLength == kDayLong ? kWholeDayMs * 2 : kWholeDayMs; }

// The automatic weather at a pace at which neither the gusts nor the lightning can be shown.
WorldSky Passing(uint32_t clock, float snowy, int often)
{
	WorldSky sky = SkyAt(clock, snowy, kSeed, kDayAlways, kWeatherAuto, often);
	sky.wind = kSteadyWind * (sky.rain + sky.snow);
	sky.strike = 0;
	return sky;
}

// When the first shower of the normal weather begins.
uint32_t FirstShower()
{
	static const uint32_t at = [] {
		uint32_t clock = 0;
		while (clock < kHourMinutes * 60000u && !Passing(clock, 0, kOftenNormal).Falls()) clock += 1000;
		return clock;
	}();
	return at;
}
}

SkyShow ShowSky(SkyOption option, const SkyChoice &c, double seconds)
{
	SkyShow s;
	const uint32_t real = static_cast<uint32_t>(std::fmod(seconds, 40000.0) * 1000 * kStormPace);
	const auto falls = [&](int weather) {
		s.clock = real;
		s.sky = SkyAt(real, weather == kWeatherSnow ? 1.0f : 0.0f, kSeed, kDayAlways, weather);
		s.snowy = weather == kWeatherSnow;
	};
	switch (option) {
	case SkyOption::kDayNight:
		s.clock = static_cast<uint32_t>(std::fmod(seconds / kCycleSeconds, 1.0) * kWholeDayMs);
		s.dayNight = c.dayNight;
		s.sky = SkyAt(s.clock, 0, kSeed, c.dayNight, kWeatherNone);
		break;
	case SkyOption::kDayLength: {
		const uint32_t whole = DayMs(c.dayLength);
		s.clock = static_cast<uint32_t>(std::fmod(seconds * kMinuteMs, static_cast<double>(whole)));
		s.dayNight = kDayCycle;
		s.dayLength = c.dayLength;
		s.sky = SkyAt(s.clock, 0, kSeed, kDayCycle, kWeatherNone, kOftenNormal, c.dayLength);
		s.along = static_cast<float>(static_cast<double>(s.clock) / whole);
		break;
	}
	case SkyOption::kEffects: falls(c.effects ? kWeatherStorm : kWeatherNone); break;
	case SkyOption::kWeather: {
		if (c.weather != kWeatherAuto) {
			falls(c.weather);
			break;
		}
		const double at = std::fmod(seconds / kAutoSeconds, 1.0) * 2;
		s.snowy = at >= 1;
		s.clock = FirstShower() + static_cast<uint32_t>(std::fmod(at, 1.0) * (kBeforeMs + kShowerMs + kAfterMs)) - static_cast<uint32_t>(kBeforeMs);
		s.sky = Passing(s.clock, s.snowy ? 1.0f : 0.0f, kOftenNormal);
		break;
	}
	case SkyOption::kOften: {
		const double at = std::fmod(seconds / kHourSeconds, 1.0);
		s.along = std::min(static_cast<float>(at), 0.9999f);
		s.clock = static_cast<uint32_t>(at * kHourMinutes * kMinuteMs);
		s.sky = Passing(s.clock, 0, c.often);
		break;
	}
	case SkyOption::kBurning:
		s.clock = kBurningAt;
		s.dayNight = kDayCycle;
		s.sky = SkyAt(kBurningAt, 0, kSeed, kDayCycle, kWeatherNone);
		break;
	case SkyOption::kVolume:
		s.clock = real;
		s.dayNight = kNightAlways;
		s.sky = SkyAt(real, 0, kSeed, kNightAlways, kWeatherRain);
		break;
	}
	return s;
}

float SkyShowBar(SkyOption option, const SkyChoice &c, float along)
{
	along = std::clamp(along, 0.0f, 1.0f);
	if (option == SkyOption::kDayLength) return SkyAt(static_cast<uint32_t>(along * static_cast<float>(DayMs(c.dayLength) - 1)), 0, kSeed, kDayCycle, kWeatherNone, kOftenNormal, c.dayLength).night;
	if (option == SkyOption::kOften) return Passing(static_cast<uint32_t>(along * static_cast<float>(kHourMinutes * kMinuteMs - 1)), 0, c.often).rain;
	return 0;
}

int SkyShowMinutes(SkyOption option, const SkyChoice &c)
{
	if (option == SkyOption::kDayLength) return static_cast<int>(DayMs(c.dayLength) / 60000);
	return option == SkyOption::kOften ? kHourMinutes : 0;
}
