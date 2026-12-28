// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#pragma once
#include <cstddef>
#include <cstdint>
#include <vector>

// The fires that light the map by night (game/sky.h): the torches of the settlements, their gates and their towers, the hearths and what the
// heroes carry. They are only drawn (app/shaders/light.hlsl).

// A fire at its point of the projected space: how far its light reaches, how tall its flame is (0: it has none of its own; below 0: it has no
// torch under it), its colour (R, G,
// B, A bytes; A is how strong it is) and where in its flicker it is, 0 to 1. The point is the foot of the flame, on the tip of its torch; the light falls
// under it.
struct WorldLight {
	float x = 0, y = 0;
	float reach = 0, flame = 0;
	uint32_t color = 0;
	float phase = 0;
};
// As many as a scene has at most.
constexpr size_t kMostLights = 1024;

// What a thing of the map gives light with.
enum class Fire : uint8_t { kNone, kTown, kVillage, kFort, kGate, kTower, kCamp, kForge, kHero };
// The eight sides a gate may look to, in the order of FireSpot::side, as they end the names of the game's classes: "RGateS" for some peoples,
// "BGate4" for others.
constexpr int kGateSides = 8;
const char *GateSideName(int side);
int GateSideNumber(int side);

// A thing that gives light: where it stands and its picture, in projected pixels, and a number of its own for its flicker. A thing that
// walks has none, or its light would change with each step.
struct FireSpot {
	Fire fire = Fire::kNone;
	int side = 0;
	float x = 0, y = 0;
	float left = 0, right = 0, bottom = 0;
	uint32_t dice = 0;
};
// Adds its lights, while there is room for them.
void AddNightFires(const FireSpot &spot, std::vector<WorldLight> &out);
