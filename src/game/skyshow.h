// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#pragma once
#include <cstdint>

#include "game/sky.h"

// What the previews of the options of the night and the weather show at each moment (ui/optionpreview.cpp): the sky of a match (SkyAt), with
// its clock going as fast as each option needs to be understood.

enum class SkyOption { kDayNight, kDayLength, kEffects, kWeather, kOften, kBurning, kVolume };

// The options as they are set.
struct SkyChoice {
	int dayNight = kDayCycle, dayLength = kDayNormal, weather = kWeatherAuto, often = kOftenNormal;
	bool effects = true;
};

struct SkyShow {
	// The clock of the match and what tells which windows are lit in it (WindowLight).
	uint32_t clock = 0;
	int dayNight = kDayAlways, dayLength = kDayNormal;
	WorldSky sky;
	// The land is under snow.
	bool snowy = false;
	// Where it is along the bar under it, 0 to 1; below 0, it has none.
	float along = -1;
};

SkyShow ShowSky(SkyOption option, const SkyChoice &choice, double seconds);
// How much of its night, or of its rain, there is at this part of the bar, 0 to 1.
float SkyShowBar(SkyOption option, const SkyChoice &choice, float along);
// How many minutes of the match the bar is.
int SkyShowMinutes(SkyOption option, const SkyChoice &choice);
