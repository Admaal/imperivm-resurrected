// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#pragma once
#include <cstdint>
#include <vector>

#include "game/lightning.h"
#include "game/nightfires.h"
#include "game/nightwindows.h"
#include "game/sky.h"

namespace optionsui {

// A window of a house that stands at (x, y), and how much light there is in it, 0 to 1.
struct LitWindow {
	float x = 0, y = 0;
	HouseWindow window;
	float light = 0;
};

// What of a small scene gives light. All of it in the scene's own pixels, which are the game's.
struct SkyThings {
	std::vector<LitWindow> windows;
	std::vector<WorldLight> lights, blazeLights;
	std::vector<WorldBlaze> blazes;
};

// The hour and the weather over the picture of a scene (0xRRGGBB, w x h), where each pixel of the game takes `scale`: as the match has them
// (app/shaders/light.hlsl, weather.hlsl, bolt.hlsl and blaze.hlsl), worked out here as the options are painted without the card.
void PaintSky(uint32_t *px, int w, int h, float scale, const WorldSky &sky, const LightningNow &lightning, const SkyThings &things, double seconds);

}
