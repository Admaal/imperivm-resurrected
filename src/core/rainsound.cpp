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
const float kSeamSeconds = 0.5f;
// The near drops of a second in each speaker.
const int kDropsASecond = 170;
const float kLoudness = 0.17f;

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

// One speaker's far drops: noise without its deepest nor its sharpest part, and a little of the murmur of the water that runs.
std::vector<float> Hiss(unsigned rate, size_t count, Dice &dice)
{
	const size_t seam = std::min(static_cast<size_t>(static_cast<float>(rate) * kSeamSeconds), count);
	std::vector<float> noise(count + seam);
	Low sharp(7000, rate), sharper(9000, rate), deep(650, rate), murmur(420, rate), rumble(110, rate);
	// The filters settle first.
	for (int i = -static_cast<int>(rate / 10); i < static_cast<int>(noise.size()); i++) {
		const float white = dice.Next();
		const float soft = sharper.Take(sharp.Take(white)), body = soft - deep.Take(soft);
		const float low = murmur.Take(white), run = low - rumble.Take(low);
		if (i >= 0) noise[static_cast<size_t>(i)] = body + 0.9f * run;
	}
	std::vector<float> out(noise.begin(), noise.begin() + static_cast<ptrdiff_t>(count));
	for (size_t i = 0; i < seam; i++) {
		const float t = static_cast<float>(i) / static_cast<float>(seam) * kTwoPi / 4;
		out[i] = noise[i] * std::sin(t) + noise[count + i] * std::cos(t);
	}
	return out;
}

// The near drops: short taps, each of its own pitch, that go on at the beginning when they come at the end.
void AddTaps(std::vector<float> &out, unsigned rate, float seconds, Dice &dice)
{
	const int drops = static_cast<int>(kDropsASecond * seconds);
	for (int n = 0; n < drops; n++) {
		const size_t at = std::min(static_cast<size_t>(dice.Part() * static_cast<float>(out.size())), out.size() - 1);
		const float loud = 0.05f + 0.5f * std::pow(dice.Part(), 5.0f), pitch = 1400 + 3600 * dice.Part(), fades = 260 + 500 * dice.Part();
		const size_t lasts = static_cast<size_t>(static_cast<float>(rate) * 0.014f);
		for (size_t i = 0; i < lasts; i++) {
			const float t = static_cast<float>(i) / static_cast<float>(rate);
			const float rise = std::min(t * 2500, 1.0f);
			out[(at + i) % out.size()] += loud * rise * std::exp(-t * fades) * (0.6f * std::sin(kTwoPi * pitch * t) + 0.4f * dice.Next());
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
		std::vector<float> one = Hiss(rate, count, dice);
		AddTaps(one, rate, seconds, dice);
		double sum = 0;
		for (float v : one) sum += static_cast<double>(v) * v;
		const float gain = kLoudness / std::max(static_cast<float>(std::sqrt(sum / static_cast<double>(count))), 1e-6f);
		// The loudest taps are rounded and not cut.
		for (size_t i = 0; i < count; i++) loop[i * 2 + side] = std::tanh(one[i] * gain);
	}
	return loop;
}

float RainGain(float rain, int nature)
{
	const float volume = static_cast<float>(std::clamp(nature, 0, 100)) / 100.0f;
	return std::sqrt(std::clamp(rain, 0.0f, 1.0f)) * std::pow(volume, 1.5f);
}
