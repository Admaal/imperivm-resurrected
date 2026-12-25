// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "game/nightfires.h"

namespace {
const char *const kGateSideNames[kGateSides] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
const int kGateSideNumbers[kGateSides] = {1, 0, 7, 5, 4, 6, 3, 2};

struct Look {
	float reach;
	uint32_t color;
	// How tall its torches' flames are, and how far to each side of the front corner of its picture they hang, as a part of its half width.
	float flame, apart;
};
const uint32_t kTorchColor = 0xc82484ff, kHearthColor = 0xe02484ff;
const float kTorchReach = 150, kCampFlame = 30;
// The torches hang on the walls, with their flame as high as this many of them, a little before the wall.
const float kTorchHigh = 2.8f, kTorchBefore = 10;
// The game's buildings are seen from a corner: their front walls go up this much for each pixel to the side.
const float kWallRise = 0.62f;

// What is under the torches of a gate, from its own point, for each side it looks to: at the ends of its door and a little before it, as the
// gates of every people have it (their doors and passages are at the same points).
const float kGateTorches[kGateSides][2][2] = {
	{{-87, -37}, {81, 22}}, {{-72, -94}, {37, 37}}, {{5, 66}, {101, -62}}, {{-62, 58}, {115, -7}},
	{{-116, -9}, {60, 53}}, {{-106, -65}, {2, 58}}, {{-33, 31}, {62, -88}}, {{-72, 28}, {99, -38}}};

Look LookOf(Fire fire)
{
	switch (fire) {
	case Fire::kTown: return {430, 0x783090ff, 15, 0.42f};
	case Fire::kVillage: return {300, 0x703090ff, 13, 0.45f};
	case Fire::kFort: return {320, 0x783090ff, 13, 0.4f};
	case Fire::kGate: return {170, 0x483090ff, 14, 0};
	case Fire::kTower: return {150, 0x503090ff, 13, 0};
	case Fire::kCamp: return {250, kHearthColor, 0, 0};
	case Fire::kForge: return {150, kHearthColor, 0, 0};
	case Fire::kHero: return {200, 0x6850a8ff, 0, 0};
	default: return {};
	}
}

float PhaseOf(uint32_t dice, int nth) { return static_cast<float>(dice >> (8 * nth) & 255) / 255.0f; }
}

const char *GateSideName(int side) { return kGateSideNames[side]; }
int GateSideNumber(int side) { return kGateSideNumbers[side]; }

void AddNightFires(const FireSpot &s, std::vector<WorldLight> &out)
{
	const Look look = LookOf(s.fire);
	if (look.reach <= 0) return;
	const auto add = [&](const WorldLight &l) {
		if (out.size() < kMostLights) out.push_back(l);
	};
	// The game's camp fires are a heap of wood: their flame is this one.
	const float own = s.fire == Fire::kCamp ? -kCampFlame : 0;
	add({s.x, s.y, look.reach, own, look.color, s.fire == Fire::kHero ? 0 : PhaseOf(s.dice, 3)});
	if (look.flame <= 0) return;
	// `x` and `y`: the ground under it.
	const auto torch = [&](float x, float y, int nth) {
		add({x, y - kTorchHigh * look.flame, kTorchReach, look.flame, kTorchColor, PhaseOf(s.dice, nth)});
	};
	if (s.fire == Fire::kGate) {
		if (s.side < 0 || s.side >= kGateSides) return;
		for (int i = 0; i < 2; i++) torch(s.x + kGateTorches[s.side][i][0], s.y + kGateTorches[s.side][i][1], i);
		return;
	}
	const float middle = (s.left + s.right) / 2, half = (s.right - s.left) / 2;
	if (look.apart <= 0) {
		torch(middle, s.bottom, 0);
		return;
	}
	for (int i = 0; i < 2; i++) {
		const float to = look.apart * half;
		torch(middle + (i ? to : -to), s.bottom - to * kWallRise + kTorchBefore, i);
	}
}
