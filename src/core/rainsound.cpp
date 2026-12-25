// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "core/rainsound.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>

namespace {
const float kTwoPi = 6.2831853f;
// How long the end of the loop takes to become its beginning.
const float kSeamSeconds = 1;
// The rain as it is heard from indoors: softer and softer over the first of these, in Hz, and with hardly anything under the second.
const float kSoftFrom = 1200, kDeepest = 125;
// The near drops of a second in each speaker, and how loud the loudest are against the far ones: most are far softer.
const float kDropsASecond = 260, kDropsLoud = 11.5f;
const float kLoudness = 0.1f;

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
};

// What a filter of one pole leaves under `hz`.
struct Low {
	float keep, was = 0;
	Low(float hz, unsigned rate) : keep(1 - std::exp(-kTwoPi * hz / static_cast<float>(rate))) {}
	float Take(float v) { return was += keep * (v - was); }
};

// One speaker's far drops, as loud as 1 on average.
std::vector<float> Murmur(unsigned rate, size_t count, Dice &dice)
{
	const size_t seam = std::min(static_cast<size_t>(static_cast<float>(rate) * kSeamSeconds), count);
	std::vector<float> noise(count + seam);
	Low soft(kSoftFrom, rate), deep(kDeepest, rate), deeper(kDeepest, rate);
	// The filters settle first.
	for (int i = -static_cast<int>(rate); i < static_cast<int>(noise.size()); i++) {
		float v = soft.Take(dice.Next());
		v -= deep.Take(v);
		v -= deeper.Take(v);
		if (i >= 0) noise[static_cast<size_t>(i)] = v;
	}
	std::vector<float> out(noise.begin(), noise.begin() + static_cast<ptrdiff_t>(count));
	for (size_t i = 0; i < seam; i++) {
		const float t = static_cast<float>(i) / static_cast<float>(seam) * kTwoPi / 4;
		out[i] = noise[i] * std::sin(t) + noise[count + i] * std::cos(t);
	}
	double sum = 0;
	for (float v : out) sum += static_cast<double>(v) * v;
	const float gain = 1 / std::max(static_cast<float>(std::sqrt(sum / static_cast<double>(count))), 1e-6f);
	for (float &v : out) v *= gain;
	return out;
}

// The near drops: short pats that go on at the beginning when they come at the end.
void AddPats(std::vector<float> &out, unsigned rate, float seconds, Dice &dice)
{
	std::vector<float> pats(out.size());
	const int drops = static_cast<int>(kDropsASecond * seconds);
	for (int n = 0; n < drops; n++) {
		const size_t at = std::min(static_cast<size_t>(dice.Part() * static_cast<float>(out.size())), out.size() - 1);
		const float loud = kDropsLoud * std::pow(dice.Part(), 4.0f), fades = 300 * (0.6f + 0.8f * dice.Part());
		for (size_t i = 0; i < rate / 50; i++) {
			const float t = static_cast<float>(i) / static_cast<float>(rate);
			pats[(at + i) % pats.size()] += loud * std::min(t * 1500, 1.0f) * std::exp(-t * fades) * dice.Next();
		}
	}
	// Twice round, so the filters are at the beginning as the end left them.
	Low soft(kSoftFrom * 1.6f, rate), deep(kDeepest, rate);
	for (int round = 0; round < 2; round++) {
		for (size_t i = 0; i < pats.size(); i++) {
			float v = soft.Take(pats[i]);
			v -= deep.Take(v);
			if (round) out[i] += v;
		}
	}
}
}

std::vector<float> RainLoop(unsigned rate, float seconds)
{
	const size_t count = static_cast<size_t>(static_cast<float>(rate) * seconds);
	if (!count) return {};
	std::vector<float> loop(count * 2);
	for (size_t side = 0; side < 2; side++) {
		Dice dice = {0x9e3779b9u + static_cast<uint32_t>(side) * 0x51ed27u};
		std::vector<float> one = Murmur(rate, count, dice);
		AddPats(one, rate, seconds, dice);
		for (size_t i = 0; i < count; i++) loop[i * 2 + side] = std::tanh(one[i] * kLoudness);
	}
	return loop;
}

float RainGain(float rain, int nature)
{
	const float volume = static_cast<float>(std::clamp(nature, 0, 100)) / 100.0f;
	return std::sqrt(std::clamp(rain, 0.0f, 1.0f)) * std::pow(volume, 1.5f);
}
