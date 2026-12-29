// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "core/crickets.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace {
const float kTwoPi = 6.2831853f;
// A chirp is a few pulses this long and this far from one another, in seconds.
const float kPulseLasts = 0.021f, kPulseEvery = 0.037f;
// How loud all of them are together, on average.
const float kLoudness = 0.03f;

struct Cricket {
	// Its tone, how many chirps it sings a second and of how many pulses, how loud it is and where it is, from -1 (left) to 1.
	float hz, chirps;
	int pulses;
	float loud, side;
	// It rests this many times along the loop, starting at this part of it.
	int rests;
	float from;
};
// Two near and the rest farther and farther. Their paces have nothing in common, so they come together and part.
const Cricket kCrickets[] = {
	{4310, 1.62f, 4, 0.66f, -0.55f, 1, 0.1f}, {4080, 1.93f, 3, 0.58f, 0.6f, 2, 0.35f}, {4460, 2.21f, 3, 0.42f, 0.1f, 1, 0.7f},
	{3960, 1.37f, 4, 0.36f, -0.9f, 2, 0.8f}, {4240, 2.57f, 3, 0.3f, 0.95f, 1, 0.5f}, {4390, 1.78f, 4, 0.25f, -0.25f, 3, 0.2f},
};

float Swell(float t)
{
	const float s = std::sin(std::clamp(t, 0.0f, 1.0f) * kTwoPi / 2);
	return s * s;
}

void Sing(const Cricket &c, unsigned rate, std::vector<float> &out)
{
	const size_t count = out.size() / 2, pulse = static_cast<size_t>(kPulseLasts * static_cast<float>(rate)), every = static_cast<size_t>(kPulseEvery * static_cast<float>(rate));
	const float seconds = static_cast<float>(count) / static_cast<float>(rate);
	const int chirps = std::max(1, static_cast<int>(std::lround(c.chirps * seconds)));
	const float right = std::sqrt((1 + c.side) / 2), left = std::sqrt((1 - c.side) / 2);
	uint32_t dice = static_cast<uint32_t>(c.hz) * 2654435761u;
	for (int n = 0; n < chirps; n++) {
		dice ^= dice << 13;
		dice ^= dice >> 17;
		dice ^= dice << 5;
		const float part = static_cast<float>(n) / static_cast<float>(chirps);
		// It tires and rests, and starts again softly.
		const float awake = std::clamp(std::sin((part * static_cast<float>(c.rests) + c.from) * kTwoPi) * 2.2f + 1.5f, 0.0f, 1.0f);
		if (awake <= 0) continue;
		const float late = static_cast<float>(dice & 0xff) / 255 * 0.12f, hz = c.hz * (1 + (static_cast<float>(dice >> 8 & 0xff) / 255 - 0.5f) * 0.006f);
		const size_t at = static_cast<size_t>((static_cast<float>(n) + late) * static_cast<float>(count) / static_cast<float>(chirps));
		for (int p = 0; p < c.pulses; p++) {
			// The first ones are softer, and each goes down a little.
			const float loud = c.loud * awake * (0.55f + 0.45f * static_cast<float>(p + 1) / static_cast<float>(c.pulses));
			for (size_t i = 0; i < pulse; i++) {
				const float t = static_cast<float>(i) / static_cast<float>(rate), v = loud * Swell(t / kPulseLasts) * std::sin(kTwoPi * hz * t * (1 - 0.6f * t));
				const size_t k = (at + static_cast<size_t>(p) * every + i) % count;
				out[k * 2] += v * left;
				out[k * 2 + 1] += v * right;
			}
		}
	}
}
}

std::vector<float> CricketLoop(unsigned rate, float seconds)
{
	std::vector<float> loop(static_cast<size_t>(static_cast<float>(rate) * std::max(seconds, 0.0f)) * 2);
	if (loop.empty()) return loop;
	for (const Cricket &c : kCrickets) Sing(c, rate, loop);
	double sum = 0;
	for (float v : loop) sum += static_cast<double>(v) * v;
	const float gain = kLoudness / std::max(static_cast<float>(std::sqrt(sum / static_cast<double>(loop.size()))), 1e-6f);
	for (float &v : loop) v *= gain;
	return loop;
}
