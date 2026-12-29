// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "core/thunder.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace {
const float kTwoPi = 6.2831853f;
// The most it has of each: how far it rolls, and how long it takes to be gone at the end.
const float kSeconds = 8, kGoesSeconds = 2.5f;
const float kLoudest = 0.9f;

struct Dice {
	uint32_t state;
	// From -1 to 1.
	float Next()
	{
		state ^= state << 13;
		state ^= state >> 17;
		state ^= state << 5;
		return static_cast<float>(state) / 2147483648.0f - 1;
	}
	float Part() { return (Next() + 1) / 2; }
	float Between(float a, float b) { return a + (b - a) * Part(); }
};

// What a filter of one pole leaves under `hz`.
struct Low {
	float keep, was = 0;
	Low(float hz, unsigned rate) : keep(1 - std::exp(-kTwoPi * hz / static_cast<float>(rate))) {}
	float Take(float v) { return was += keep * (v - was); }
};

float Mix(float a, float b, float t) { return a + (b - a) * t; }

// How loud it is at each moment: some claps, one on the tail of another, over a roll that dies away.
std::vector<float> Claps(unsigned rate, size_t count, float nearness, Dice &dice)
{
	std::vector<float> out(count);
	const int claps = 5 + static_cast<int>(dice.Part() * 4);
	float at = 0;
	for (int n = 0; n < claps; n++) {
		const float loud = n ? dice.Between(0.35f, 0.85f) * std::exp(-at * 0.28f) : Mix(0.6f, 1, nearness);
		const float comes = Mix(0.2f, 0.014f, nearness) * dice.Between(0.7f, 1.5f), goes = dice.Between(0.22f, 0.8f);
		for (size_t i = static_cast<size_t>(at * static_cast<float>(rate)); i < count; i++) {
			const float t = static_cast<float>(i) / static_cast<float>(rate) - at;
			if (t > goes * 9) break;
			out[i] += loud * (1 - std::exp(-t / comes)) * std::exp(-t / goes);
		}
		at += dice.Between(0.18f, 0.75f);
	}
	Low slow(7, rate), slower(7, rate);
	for (size_t i = 0; i < count; i++) {
		const float t = static_cast<float>(i) / static_cast<float>(rate);
		// The noise of a few hertz is what makes it roll, once it has burst.
		const float noise = 26 * slower.Take(slow.Take(dice.Next())), rolls = std::clamp(1 + noise * std::min(t / 0.5f, 1.0f), 0.25f, 1.9f);
		const float tail = 0.4f * (1 - std::exp(-t / 0.35f)) * std::exp(-t / 2.1f);
		const float left = std::clamp((static_cast<float>(count - i) / static_cast<float>(rate)) / kGoesSeconds, 0.0f, 1.0f);
		out[i] = (out[i] + tail) * rolls * left * left;
	}
	return out;
}
}

std::vector<float> Thunder(unsigned rate, float nearness, uint32_t seed)
{
	const size_t count = static_cast<size_t>(static_cast<float>(rate) * kSeconds);
	if (!count) return {};
	nearness = std::clamp(nearness, 0.0f, 1.0f);
	Dice dice = {seed * 2654435761u | 1};
	for (int i = 0; i < 8; i++) dice.Next();
	const std::vector<float> loud = Claps(rate, count, nearness, dice);
	const float body = Mix(95, 210, nearness), edge = Mix(200, 900, nearness);
	Low one[3] = {{body, rate}, {body, rate}, {body, rate}}, two[3] = {{body * 1.6f, rate}, {body * 1.6f, rate}, {body * 1.6f, rate}};
	Low high[2] = {{edge, rate}, {edge, rate}}, higher[2] = {{edge, rate}, {edge, rate}}, deep[2] = {{26, rate}, {26, rate}};
	std::vector<float> out(count * 2);
	float most = 1e-6f;
	for (size_t i = 0; i < count; i++) {
		// The body is the same for both ears but for a part of its own.
		const float same = two[2].Take(one[2].Take(dice.Next()));
		for (size_t side = 0; side < 2; side++) {
			const float white = dice.Next(), own = two[side].Take(one[side].Take(white)), sharp = higher[side].Take(high[side].Take(white));
			// What is sharp goes with the bursts and not with the roll.
			float v = (1.0f * same + 0.6f * own) * loud[i] + Mix(0.05f, 0.42f, nearness) * sharp * loud[i] * loud[i];
			v -= deep[side].Take(v);
			out[i * 2 + side] = v;
			most = std::max(most, std::fabs(v));
		}
	}
	// The highest peaks are rounded, so the whole is louder.
	const float gain = 1.7f / most;
	for (float &v : out) v = kLoudest * std::tanh(v * gain);
	return out;
}
