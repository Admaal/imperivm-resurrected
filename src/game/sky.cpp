// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "game/sky.h"

#include <algorithm>
#include <cmath>

namespace {
struct Light {
	float rgb[3];
};
const Light kNoonLight = {{1, 1, 1}}, kDuskLight = {{1.0f, 0.80f, 0.62f}}, kNightLight = {{0.42f, 0.52f, 0.80f}}, kDawnLight = {{0.95f, 0.82f, 0.80f}};

// The weather is one for each stretch of this many ms and changes from one to the next in the first kWeatherFadeMs of it.
const uint32_t kWeatherMs = 3 * 60000, kWeatherFadeMs = 40000;
// Of each kSpell stretches one is wet, and never the first nor the last, so there are two dry ones at least between one and the next; one spell in
// kDrySpells has none. One rain in kStormOneIn is a storm. How hard what falls is, at least.
const uint32_t kSpell = 5, kDrySpells = 4, kStormOneIn = 3;
const float kWetLeast = 0.65f;
// To try them: this long dry and this long of a storm, or of snow, over and over, each coming in kTryFadeMs.
const uint32_t kTryDryMs = 60000, kTryWetMs = 90000, kTryFadeMs = 20000;
// How hard it blows with each, and in the dry stretch in kWindyOneIn that has some. A gust is one of these ms, and leaves this much at least.
const float kStormWind = 1, kSnowWind = 0.6f, kRainWind = 0.25f, kDryWind = 0.45f, kGustLeast = 0.45f;
const uint32_t kWindyOneIn = 7, kGustMs = 8000;
// A storm has a stroke in most of these stretches of ms, at any moment of the first part of it.
const uint32_t kStrikeMs = 11000, kStrikeWithinMs = 7000, kNoStrikeOneIn = 5;
// The part of the land in view under snow from which some of what falls is snow, and from which all is. There are no strokes with this much of it.
const float kSnowFrom = 0.2f, kSnowWhole = 0.8f, kNoStrikesFrom = 0.5f;
// How much of each colour of the day's light the clouds of the hardest rain take. By night there is none to take.
const float kCloudsTake[3] = {0.27f, 0.21f, 0.15f};
const float kStormClouds = 1.45f;

float Smooth(float t)
{
	t = std::clamp(t, 0.0f, 1.0f);
	return t * t * (3 - 2 * t);
}

float Mix(float a, float b, float t) { return a + (b - a) * t; }

uint32_t Stir(uint32_t v)
{
	v = (v ^ (v >> 16)) * 0x45d9f3bu;
	v = (v ^ (v >> 16)) * 0x45d9f3bu;
	return v ^ (v >> 16);
}

struct Spell {
	float rain = 0, snow = 0, wind = 0;
	// How thick the clouds are: more than 1 in a storm.
	float clouds = 0;
	bool storm = false;
};

// What a rain, or a storm, is over a land where this much of what falls is snow.
Spell OnLand(Spell wet, float snowy)
{
	const float hard = wet.rain;
	wet.snow = hard * snowy;
	wet.rain = hard - wet.snow;
	wet.wind = Mix(wet.wind, kSnowWind, snowy);
	wet.clouds = Mix(wet.clouds, hard, snowy);
	wet.storm = wet.storm && snowy < kNoStrikesFrom;
	return wet;
}

// What the automatic weather has in a stretch. The first one is always dry and still.
Spell SpellOf(uint32_t stretch, float snowy, uint32_t seed)
{
	Spell s;
	if (!stretch) return s;
	const uint32_t dice = Stir(seed ^ Stir(stretch / kSpell + 1)), own = Stir(seed + Stir(stretch));
	if (dice % kDrySpells == 0 || stretch % kSpell != 1 + (dice >> 4) % (kSpell - 2)) {
		if (own % kWindyOneIn == 0) s.wind = kDryWind;
		return s;
	}
	const float hard = Mix(kWetLeast, 1, static_cast<float>((dice >> 16) & 255) / 255.0f);
	s.rain = hard;
	s.storm = (dice >> 10) % kStormOneIn == 0;
	s.wind = s.storm ? kStormWind : kRainWind;
	s.clouds = s.storm ? hard * kStormClouds : hard;
	return OnLand(s, snowy);
}

Spell Between(const Spell &before, const Spell &now, float t)
{
	Spell s;
	s.rain = Mix(before.rain, now.rain, t);
	s.snow = Mix(before.snow, now.snow, t);
	s.wind = Mix(before.wind, now.wind, t);
	s.clouds = Mix(before.clouds, now.clouds, t);
	// It thunders once it is well under way.
	s.storm = now.storm && t >= 1;
	return s;
}

const Spell kStorm = {1, 0, kStormWind, kStormClouds, true}, kSnowfall = {0, 1, kSnowWind, 1, false}, kRain = {1, 0, kRainWind, 1, false};

Spell TryingAt(uint32_t clock, float snowy)
{
	const uint32_t round = kTryDryMs + kTryWetMs, at = clock % round;
	const Spell wet = OnLand(kStorm, snowy);
	if (at < kTryDryMs) return clock < round ? Spell() : Between(wet, Spell(), Smooth(static_cast<float>(at) / kTryFadeMs));
	return Between(Spell(), wet, Smooth(static_cast<float>(at - kTryDryMs) / kTryFadeMs));
}

Spell WeatherAt(uint32_t clock, float snowy, uint32_t seed, int weather, bool often)
{
	switch (weather) {
	case kWeatherNone: return Spell();
	case kWeatherRain: return kRain;
	case kWeatherSnow: return kSnowfall;
	case kWeatherStorm: return kStorm;
	default: break;
	}
	if (often) return TryingAt(clock, snowy);
	const uint32_t stretch = clock / kWeatherMs;
	const Spell now = SpellOf(stretch, snowy, seed);
	if (!stretch) return now;
	return Between(SpellOf(stretch - 1, snowy, seed), now, Smooth(static_cast<float>(clock % kWeatherMs) / kWeatherFadeMs));
}

float Part(uint32_t dice) { return static_cast<float>(dice & 0xffff) / 65535.0f; }

// How much of the wind there is in this moment of its gusts.
float GustAt(uint32_t clock, uint32_t seed)
{
	const uint32_t gust = clock / kGustMs;
	const float t = Smooth(static_cast<float>(clock % kGustMs) / kGustMs);
	return Mix(kGustLeast, 1, Mix(Part(Stir(seed ^ Stir(gust + 77))), Part(Stir(seed ^ Stir(gust + 78))), t));
}

// The last stroke up to `clock`, looked for in this stretch of the storm and the one before.
uint32_t StrikeAt(uint32_t clock, float snowy, uint32_t seed, int weather, bool often)
{
	for (uint32_t back = 0; back < 2 && clock / kStrikeMs >= back; back++) {
		const uint32_t turn = clock / kStrikeMs - back, dice = Stir(seed ^ Stir(turn * 3 + 11));
		const uint32_t at = turn * kStrikeMs + (dice >> 8) % kStrikeWithinMs;
		if (at > clock || dice % kNoStrikeOneIn == 0) continue;
		if (WeatherAt(at, snowy, seed, weather, often).storm) return Stir(dice + turn) | 1;
	}
	return 0;
}

// From one light to another through a third half way, as `t` goes from 0 to 1.
void Through(const Light &from, const Light &half, const Light &to, float t, float out[3])
{
	const bool first = t < 0.5f;
	const float s = Smooth(first ? t * 2 : t * 2 - 1);
	for (int i = 0; i < 3; i++) out[i] = first ? Mix(from.rgb[i], half.rgb[i], s) : Mix(half.rgb[i], to.rgb[i], s);
}

void HourAt(uint32_t clock, WorldSky &sky)
{
	uint32_t at = clock % kWholeDayMs;
	if (at < kDayMs) return;
	at -= kDayMs;
	if (at < kDuskMs) {
		const float t = static_cast<float>(at) / kDuskMs;
		Through(kNoonLight, kDuskLight, kNightLight, t, sky.light);
		sky.night = Smooth(t * 2 - 0.6f);
		return;
	}
	at -= kDuskMs;
	if (at < kNightMs) {
		std::copy(kNightLight.rgb, kNightLight.rgb + 3, sky.light);
		sky.night = 1;
		return;
	}
	const float t = static_cast<float>(at - kNightMs) / kDawnMs;
	Through(kNightLight, kDawnLight, kNoonLight, t, sky.light);
	sky.night = Smooth(1.6f - t * 2);
}
}

float SkyBrightness(const WorldSky &sky) { return 0.299f * sky.light[0] + 0.587f * sky.light[1] + 0.114f * sky.light[2]; }

WorldSky SkyAt(uint32_t clock, float snowy, uint32_t seed, int dayNight, int weather, bool often)
{
	WorldSky sky;
	if (dayNight == kNightAlways) HourAt(kDayMs + kDuskMs, sky);
	else if (dayNight != kDayAlways) HourAt(clock, sky);
	const Spell now = WeatherAt(clock, snowy, seed, weather, often);
	sky.white = snowy;
	sky.rain = now.rain;
	sky.snow = now.snow;
	sky.wind = now.wind > 0 ? now.wind * GustAt(clock, seed) : 0;
	sky.strike = StrikeAt(clock, snowy, seed, weather, often);
	for (int i = 0; i < 3; i++) sky.light[i] *= 1 - kCloudsTake[i] * now.clouds * (1 - sky.night);
	return sky;
}

void SnowyLand::Set(int season, int cols, int rows, const std::vector<uint8_t> &types)
{
	*this = SnowyLand();
	winter_ = season == kSeasonWinter;
	if (cols <= 0 || rows <= 0 || types.size() < static_cast<size_t>(cols) * rows) return;
	cols_ = cols;
	rows_ = rows;
	const size_t wide = static_cast<size_t>(cols) + 1;
	above_.assign(wide * (static_cast<size_t>(rows) + 1), 0);
	for (size_t i = 0, r = 1; r <= static_cast<size_t>(rows); r++) {
		uint32_t row = 0;
		for (size_t k = 1; k < wide; k++, i++) {
			row += types[i] >= kFirstSnowyLand && types[i] <= kLastSnowyLand;
			above_[r * wide + k] = above_[(r - 1) * wide + k] + row;
		}
	}
}

float SnowyLand::In(float left, float top, float right, float bottom) const
{
	if (winter_) return 1;
	if (above_.empty()) return 0;
	const auto first = [](float at, int cells) { return static_cast<size_t>(std::clamp(std::floor(at / kLandCell), 0.0f, static_cast<float>(cells - 1))); };
	const size_t c0 = first(left, cols_), r0 = first(top, rows_);
	const auto last = [](float at, int cells, size_t from) { return std::max(from + 1, static_cast<size_t>(std::clamp(std::ceil(at / kLandCell), 0.0f, static_cast<float>(cells)))); };
	const size_t c1 = last(right, cols_, c0), r1 = last(bottom, rows_, r0), wide = static_cast<size_t>(cols_) + 1;
	const uint32_t white = above_[r1 * wide + c1] - above_[r0 * wide + c1] - above_[r1 * wide + c0] + above_[r0 * wide + c0];
	return static_cast<float>(white) / static_cast<float>((c1 - c0) * (r1 - r0));
}

float SnowOf(float white) { return Smooth((white - kSnowFrom) / (kSnowWhole - kSnowFrom)); }

uint32_t SkySeed(const int bounds[4], const int *races, int count)
{
	uint32_t seed = 0;
	for (int i = 0; i < 4; i++) seed = Stir(seed * 31 + static_cast<uint32_t>(bounds[i]));
	for (int i = 0; i < count; i++) seed = Stir(seed * 31 + static_cast<uint32_t>(races[i]) + 1);
	return seed;
}
