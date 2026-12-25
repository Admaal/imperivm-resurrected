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
// Config::weatherOften, for the automatic one: at most one shower each half an hour or each quarter, or one each nine minutes.
enum { kOftenLittle = 0, kOftenNormal = 1, kOftenMuch = 2, kOftenCount = 3 };
// Config::dayLength: half of kWholeDayMs, that, or twice as long.
enum { kDayShort = 0, kDayNormal = 1, kDayLong = 2, kDayLengthCount = 3 };
// Not one to choose: what there is with the weather effects off.
constexpr int kWeatherNone = kWeatherCount;

// The game's number for the winter.
constexpr int kSeasonWinter = 3;
// The game's kinds of land with snow on them (terrains.xml), which a map of any season may have.
constexpr int kFirstSnowyLand = 21, kLastSnowyLand = 32;
// Where the land of a map is under snow: all of it in its winter, and in the rest of the year what is painted so.
class SnowyLand {
public:
	// `types` are the kinds of its land, a row after another, in cells of kLandCell world units.
	void Set(int season, int cols, int rows, const std::vector<uint8_t> &types);
	// The part of the land between these world coordinates that is under snow, 0 to 1.
	float In(float left, float top, float right, float bottom) const;

private:
	bool winter_ = false;
	int cols_ = 0, rows_ = 0;
	// How many cells with snow there are above and to the left of each corner of the cells.
	std::vector<uint32_t> above_;
};
constexpr int kLandCell = 64;
// How much of what falls over a land so white is snow, 0 to 1: the rest is rain.
float SnowOf(float white);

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
	// Of what falls here, or would, the part that is snow: over land under snow, all of it.
	float white = 0;
	// How hard the wind blows, 0 to 1, in gusts.
	float wind = 0;
	// The last stroke of lightning, a number of its own for each (game/lightning.h); 0 while there is none.
	uint32_t strike = 0;

	bool Shades() const { return light[0] < 1 || light[1] < 1 || light[2] < 1 || night > 0; }
	bool Falls() const { return rain > 0 || snow > 0; }
};

// How bright a light is to the eye, 1 being the day's.
float SkyBrightness(const WorldSky &sky);

// The sky at `clock` of a match (ms). Of what falls, `snowy` is snow (SnowOf the land in view) and the rest is rain: when it falls, and how hard,
// is the same for everybody. `seed` (SkySeed) tells the weather of one match from another's. The length of the
// day changes the hour alone: what falls comes when it would.
WorldSky SkyAt(uint32_t clock, float snowy, uint32_t seed, int dayNight, int weather, int often = kOftenNormal, int dayLength = kDayNormal);
// The hour at `clock`: how many ms into a day of kWholeDayMs it is.
uint32_t DayClock(uint32_t clock, int dayLength);

// `bounds` are the map's projected ones; `races` the players'.
uint32_t SkySeed(const int bounds[4], const int *races, int count);
