// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

#include "game/sky.h"

// The windows and doors of the game's houses and taverns that are lit by night. Drawing only, as the sky (game/sky.h).

// One of them: its centre from where its house is, in projected pixels, its size, and how many hundredths of a pixel it goes down each pixel to the right.
struct HouseWindow {
	int16_t x = 0, y = 0;
	uint8_t w = 0, h = 0;
	int8_t lean = 0;
};
struct NightHouse {
	// The classes drawn as this house.
	std::vector<const char *> classes;
	// It stays up till dawn, as the taverns.
	bool late = false;
	std::vector<HouseWindow> windows;
};
const std::vector<NightHouse> &NightHouses();

// How much light there is at the window of `dice` at this `clock` of the match, 0 to 1, for Config::dayNight. Some are never lit, and most go out before the dawn.
float WindowLight(uint32_t clock, int dayNight, bool late, uint32_t dice, int dayLength = kDayNormal);
