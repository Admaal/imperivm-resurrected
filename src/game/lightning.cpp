// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "game/lightning.h"

#include <algorithm>
#include <cmath>

namespace {
// A stroke is two pulses of light: the second comes this many ms after the first, weaker, and both go little by little.
const double kSecondMs = 150, kRiseMs = 35;
const float kFirst = 1, kFirstGoesMs = 110, kSecond = 0.65f, kSecondGoesMs = 165;
// The bolt is seen this long.
const double kBoltMs = 420;
// The thunder of the nearest, and how much later that of the furthest.
const double kThunderMs = 160, kFurthestMs = 3600;

float Part(uint32_t dice, int nth) { return static_cast<float>(dice >> (8 * nth) & 255) / 255.0f; }

float Pulse(double t, float goes)
{
	if (t <= 0) return 0;
	return t < kRiseMs ? static_cast<float>(t / kRiseMs) : std::exp(-static_cast<float>(t - kRiseMs) / goes);
}

bool Seen(uint32_t dice) { return (dice >> 5 & 1) != 0; }
// 0 on the screen, 1 the furthest that is heard.
float FarOf(uint32_t dice) { return Seen(dice) ? 0.12f * Part(dice, 2) : 0.3f + 0.7f * Part(dice, 2); }
}

LightningNow Lightning::Step(uint32_t strike, double now)
{
	if (strike && strike != last_) {
		last_ = strike;
		if (now - at_ >= kFlashesApartMs) {
			at_ = now;
			dice_ = strike * 2654435761u;
			dice_ ^= dice_ >> 15;
			thunders_ = true;
		}
	}
	LightningNow out;
	const double t = now - at_;
	if (t < 0 || t > 2500) return out;
	const float far = FarOf(dice_);
	out.flash = std::min(1.0f, kFirst * Pulse(t, kFirstGoesMs) + kSecond * Pulse(t - kSecondMs, kSecondGoesMs)) * (1 - 0.6f * far);
	if (Seen(dice_) && t < kBoltMs) {
		out.bolt = std::min(1.0f, Pulse(t, kFirstGoesMs * 1.6f) + kSecond * Pulse(t - kSecondMs, kSecondGoesMs * 0.6f));
		out.x = 0.12f + 0.76f * Part(dice_, 0);
		out.y = 0.35f + 0.5f * Part(dice_, 1);
		out.shape = dice_ >> 16;
	}
	return out;
}

ThunderCall Lightning::Thunder(double now)
{
	if (!thunders_) return {};
	const float far = FarOf(dice_);
	if (now - at_ < kThunderMs + kFurthestMs * far) return {};
	thunders_ = false;
	ThunderCall call;
	call.nearness = 1 - far;
	call.loud = 1 - 0.62f * far;
	call.dice = dice_;
	return call;
}
