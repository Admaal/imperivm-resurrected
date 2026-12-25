// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#pragma once
#include <cstdint>
#include <vector>

// The hour and the weather over the map: only how this computer draws it (app/worldgpu.h). Nothing of the match depends on them, and units
// see as far by night as by day. They come from what every computer of a match has alike (its clock, its season, its map and the players'
// races), so with the same settings everybody has the same sky, also after loading a game or coming back to one.

// Config::dayNight and Config::weather.
enum { kDayCycle = 0, kDayAlways = 1, kNightAlways = 2, kDayNightCount = 3 };
enum { kWeatherAuto = 0, kWeatherRain = 1, kWeatherSnow = 2, kWeatherStorm = 3, kWeatherCount = 4 };
// Not one to choose: what there is with the weather effects off.
constexpr int kWeatherNone = kWeatherCount;

// The game's number for the winter.
constexpr int kSeasonWinter = 3;
// The game's kinds of land with snow on them (terrains.xml), which a map of any season may have.
constexpr int kFirstSnowyLand = 21, kLastSnowyLand = 32;
// Whether it snows on a map, instead of raining: in its winter, or when much of its land is under snow. `types` are the kinds of its land.
bool SnowyMap(int season, const std::vector<uint8_t> &types);

// A day of the match, from its morning: the light of day, the dusk, the night and the dawn, in ms of its clock.
constexpr uint32_t kDayMs = 8 * 60000, kDuskMs = 2 * 60000, kNightMs = 4 * 60000, kDawnMs = 2 * 60000;
constexpr uint32_t kWholeDayMs = kDayMs + kDuskMs + kNightMs + kDawnMs;

// The least of its light the map keeps, whatever the hour and the weather.
constexpr float kLeastLight = 0.5f;

struct WorldSky {
	// What is left of each colour, red, green and blue: 1 is how the game draws it.
	float light[3] = {1, 1, 1};
	// How much the fires show, how hard it rains and how hard it snows, 0 to 1.
	float night = 0, rain = 0, snow = 0;
	// How hard the wind blows, 0 to 1, in gusts.
	float wind = 0;
	// The last stroke of lightning, a number of its own for each (game/lightning.h); 0 while there is none.
	uint32_t strike = 0;

	bool Shades() const { return light[0] < 1 || light[1] < 1 || light[2] < 1 || night > 0; }
	bool Falls() const { return rain > 0 || snow > 0; }
};

// How bright a light is to the eye, 1 being the day's.
float SkyBrightness(const WorldSky &sky);

// The sky at `clock` of a match (ms). It snows on a map that is `snowy` (SnowyMap) and it rains on the rest;
// `seed` (SkySeed) tells the weather of one match from another's. With
// `often` (Config::weatherTest) the automatic weather has something every minute or two, to try it.
WorldSky SkyAt(uint32_t clock, bool snowy, uint32_t seed, int dayNight, int weather, bool often = false);

// `bounds` are the map's projected ones; `races` the players'.
uint32_t SkySeed(const int bounds[4], const int *races, int count);
