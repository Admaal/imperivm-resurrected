// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#define NOMINMAX
#include "check.h"

#include <algorithm>
#include <cmath>

#include "core/rainsound.h"

namespace {
const unsigned kRate = 48000;
const float kSeconds = 6;

const std::vector<float> &Loop()
{
	static const std::vector<float> loop = RainLoop(kRate, kSeconds);
	return loop;
}

float Loudness(size_t from, size_t to)
{
	double sum = 0;
	for (size_t i = from; i < to; i++) sum += static_cast<double>(Loop()[i]) * Loop()[i];
	return to > from ? static_cast<float>(std::sqrt(sum / static_cast<double>(to - from))) : 0;
}

void it_is_as_long_as_asked_in_two_channels() { CHECK(Loop().size() == static_cast<size_t>(kRate * kSeconds) * 2); }

void it_is_heard_and_never_clips()
{
	float most = 0;
	for (float v : Loop()) most = std::max(most, std::fabs(v));
	CHECK(most > 0.2f && most <= 1);
	CHECK(Loudness(0, Loop().size()) > 0.06f);
}

// How much there is of the tones round `hz`, in dB.
double Tones(double hz)
{
	const size_t window = 16384;
	double power = 0;
	for (size_t from = 0; from + window * 2 <= Loop().size(); from += window * 8) {
		for (int n = -2; n <= 2; n++) {
			const double w = 6.283185307 * hz * (1 + 0.04 * n) / kRate, turn = 2 * std::cos(w);
			double one = 0, two = 0;
			for (size_t i = 0; i < window; i++) {
				const double shape = 0.5 - 0.5 * std::cos(6.283185307 * static_cast<double>(i) / window);
				const double now = Loop()[from + i * 2] * shape + turn * one - two;
				two = one;
				one = now;
			}
			power += one * one + two * two - turn * one * two;
		}
	}
	return 10 * std::log10(std::max(power, 1e-12));
}

void it_sounds_as_the_rain_from_indoors()
{
	// The recording a player chose: even from 200 Hz to 1.3 kHz, hardly any rumble under it, and softer and softer over it.
	const double body = (Tones(200) + Tones(400) + Tones(800) + Tones(1270)) / 4;
	const struct { double hz, least, most; } wanted[] = {{63, -20, -4}, {200, -3, 3}, {400, -3, 3}, {800, -3, 3}, {1270, -3, 3}, {3200, -8, -3}, {8000, -16, -10}, {12800, -22, -15}};
	for (const auto &w : wanted) CHECK(Tones(w.hz) - body >= w.least && Tones(w.hz) - body <= w.most);
}

void no_drop_stands_out()
{
	float most = 0;
	for (float v : Loop()) most = std::max(most, std::fabs(v));
	CHECK(!Loop().empty() && most < 10 * Loudness(0, Loop().size()));
}

void it_is_even()
{
	// No part of it stands out, or the loop would be heard to go round.
	const size_t part = Loop().size() / 12;
	float least = 1, most = 0;
	for (size_t i = 0; part && i < 12; i++) {
		const float l = Loudness(i * part, (i + 1) * part);
		least = std::min(least, l);
		most = std::max(most, l);
	}
	CHECK(part > 0 && least > 0 && most < least * 1.4f);
}

void its_end_leads_to_its_beginning()
{
	const std::vector<float> &loop = Loop();
	if (loop.size() < 8) {
		CHECK(false);
		return;
	}
	float usual = 0;
	for (size_t i = 2; i < loop.size(); i++) usual = std::max(usual, std::fabs(loop[i] - loop[i - 2]));
	CHECK(std::fabs(loop[0] - loop[loop.size() - 2]) <= usual * 0.7f);
	CHECK(std::fabs(loop[1] - loop[loop.size() - 1]) <= usual * 0.7f);
}

void each_ear_hears_its_own_drops()
{
	double same = 0, left = 0;
	for (size_t i = 0; i + 1 < Loop().size(); i += 2) {
		same += static_cast<double>(Loop()[i]) * Loop()[i + 1];
		left += static_cast<double>(Loop()[i]) * Loop()[i];
	}
	CHECK(left > 0 && std::fabs(same) < left * 0.5);
}

void it_goes_with_the_rain_and_the_volume()
{
	CHECK(RainGain(0, 100) == 0);
	CHECK(RainGain(1, 0) == 0);
	CHECK(RainGain(1, 100) > RainGain(1, 50) && RainGain(1, 50) > RainGain(1, 10) && RainGain(1, 10) > 0);
	CHECK(RainGain(1, 50) > RainGain(0.5f, 50) && RainGain(0.5f, 50) > 0);
	CHECK(RainGain(1, 100) == 1 && RainGain(9, 900) == 1);
}

void until_it_is_raised_it_is_in_the_background()
{
	// At least 12 dB under the whole, and heard all the same.
	CHECK(RainGain(1, kRainVolume) < 0.25f);
	CHECK(RainGain(1, kRainVolume) > 0.1f);
}

void its_sample_is_a_wav()
{
	const std::vector<uint8_t> wav = RainSample();
	CHECK(wav.size() > 44 + 48000 * 4 * 2);
	if (wav.size() <= 44) return;
	const auto u32 = [&](size_t i) { return static_cast<uint32_t>(wav[i] | wav[i + 1] << 8 | wav[i + 2] << 16) | static_cast<uint32_t>(wav[i + 3]) << 24; };
	CHECK(std::equal(wav.begin(), wav.begin() + 4, "RIFF") && std::equal(wav.begin() + 8, wav.begin() + 16, "WAVEfmt "));
	CHECK(u32(4) == wav.size() - 8 && u32(40) == wav.size() - 44);
	int most = 0;
	for (size_t i = 44; i + 1 < wav.size(); i += 2) most = std::max(most, std::abs(static_cast<int16_t>(wav[i] | wav[i + 1] << 8)));
	CHECK(most > 6000);
}
}

int main()
{
	it_is_as_long_as_asked_in_two_channels();
	it_is_heard_and_never_clips();
	it_sounds_as_the_rain_from_indoors();
	no_drop_stands_out();
	it_is_even();
	its_end_leads_to_its_beginning();
	each_ear_hears_its_own_drops();
	it_goes_with_the_rain_and_the_volume();
	until_it_is_raised_it_is_in_the_background();
	its_sample_is_a_wav();
	return test::Summary("rainsound");
}
