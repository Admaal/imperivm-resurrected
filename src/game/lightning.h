// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#pragma once
#include <cstdint>

// The lightning of a storm as this computer shows it: the strokes come with the match's clock (WorldSky::strike), alike for everybody, but each
// lights the map and thunders at its own pace here, however fast the match goes. Where one falls on the screen is each computer's.

struct LightningNow {
	// How much light it adds to the map, 0 to 1.
	float flash = 0;
	// The bolt, while it is seen: how strong, where its foot is on the map view (a part of its width and of its height) and its shape.
	float bolt = 0, x = 0, y = 0;
	uint32_t shape = 0;
};

// How loud, 0 to 1, and how near, 0 to 1. None while loud is 0.
struct ThunderCall {
	float loud = 0, nearness = 0;
	uint32_t dice = 0;
};

// One flash at least this long after another: a match at full speed has a storm in a moment, and the screen must not flicker.
constexpr double kFlashesApartMs = 4000;

class Lightning {
public:
	// With each picture: the last stroke of the match and the time here, in ms.
	LightningNow Step(uint32_t strike, double now);
	// The thunder that is due now, once.
	ThunderCall Thunder(double now);

private:
	uint32_t last_ = 0, dice_ = 0;
	double at_ = -1e12;
	bool thunders_ = false;
};
