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

void it_is_soft()
{
	// What changes from one sample to the next is the hiss, and what stands far over the rest the taps: a player found both annoying.
	double all = 0, hiss = 0;
	float most = 0;
	for (size_t i = 2; i < Loop().size(); i++) {
		all += static_cast<double>(Loop()[i]) * Loop()[i];
		hiss += static_cast<double>(Loop()[i] - Loop()[i - 2]) * (Loop()[i] - Loop()[i - 2]);
		most = std::max(most, std::fabs(Loop()[i]));
	}
	CHECK(all > 0 && std::sqrt(hiss / all) < 0.25);
	CHECK(most < 6 * Loudness(0, Loop().size()));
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
	CHECK(RainGain(1, 100) <= 1 && RainGain(9, 900) <= 1);
}
}

int main()
{
	it_is_as_long_as_asked_in_two_channels();
	it_is_heard_and_never_clips();
	it_is_soft();
	it_is_even();
	its_end_leads_to_its_beginning();
	each_ear_hears_its_own_drops();
	it_goes_with_the_rain_and_the_volume();
	return test::Summary("rainsound");
}
