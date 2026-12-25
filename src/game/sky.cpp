// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "game/sky.h"

#include <algorithm>

namespace {
struct Light {
	float rgb[3];
};
const Light kNoonLight = {{1, 1, 1}}, kDuskLight = {{1.0f, 0.80f, 0.62f}}, kNightLight = {{0.42f, 0.52f, 0.80f}}, kDawnLight = {{0.95f, 0.82f, 0.80f}};

// The weather is one for each stretch of this many ms and changes from one to the next in the first kWeatherFadeMs of it.
const uint32_t kWeatherMs = 3 * 60000, kWeatherFadeMs = 40000;
// Of each kSpell stretches one is wet, and never the first nor the last, so there are two dry ones at least between one and the next; one spell in
// kDrySpells has none. How hard it is, at least.
const uint32_t kSpell = 5, kDrySpells = 4;
const float kWetLeast = 0.65f;
// How much of each colour of the day's light the clouds of the hardest rain take. By night there is none to take.
const float kCloudsTake[3] = {0.27f, 0.21f, 0.15f};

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

// How wet a stretch is, 0 to 1. The first one is always dry.
float WetOf(uint32_t stretch, uint32_t seed)
{
	const uint32_t dice = Stir(seed ^ Stir(stretch / kSpell + 1));
	if (dice % kDrySpells == 0 || stretch % kSpell != 1 + (dice >> 4) % (kSpell - 2)) return 0;
	return Mix(kWetLeast, 1, static_cast<float>((dice >> 16) & 255) / 255.0f);
}

float WetAt(uint32_t clock, uint32_t seed)
{
	const uint32_t stretch = clock / kWeatherMs, into = clock % kWeatherMs;
	const float now = WetOf(stretch, seed);
	if (!stretch || into >= kWeatherFadeMs) return now;
	return Mix(WetOf(stretch - 1, seed), now, Smooth(static_cast<float>(into) / kWeatherFadeMs));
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

WorldSky SkyAt(uint32_t clock, int season, uint32_t seed, int dayNight, int weather)
{
	WorldSky sky;
	if (dayNight == kNightAlways) HourAt(kDayMs + kDuskMs, sky);
	else if (dayNight != kDayAlways) HourAt(clock, sky);
	const float falls = weather == kWeatherClear ? 0 : weather == kWeatherAuto ? WetAt(clock, seed) : 1;
	const bool snows = weather == kWeatherSnow || (weather == kWeatherAuto && season == kSeasonWinter);
	(snows ? sky.snow : sky.rain) = falls;
	for (int i = 0; i < 3; i++) sky.light[i] *= 1 - kCloudsTake[i] * falls * (1 - sky.night);
	return sky;
}

uint32_t SkySeed(const int bounds[4], const int *races, int count)
{
	uint32_t seed = 0;
	for (int i = 0; i < 4; i++) seed = Stir(seed * 31 + static_cast<uint32_t>(bounds[i]));
	for (int i = 0; i < count; i++) seed = Stir(seed * 31 + static_cast<uint32_t>(races[i]) + 1);
	return seed;
}
