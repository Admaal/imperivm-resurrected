// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#define NOMINMAX
#include "check.h"

#include <algorithm>
#include <cmath>

#include "core/crickets.h"

namespace {
const unsigned kRate = 48000;
const float kSeconds = 12;

const std::vector<float> &Loop()
{
	static const std::vector<float> loop = CricketLoop(kRate, kSeconds);
	return loop;
}

// How loud each stretch of `ms` is, one after another, both speakers together.
std::vector<float> Stretches(int ms)
{
	const size_t n = kRate / 1000 * static_cast<size_t>(ms) * 2;
	std::vector<float> out;
	for (size_t from = 0; from + n <= Loop().size(); from += n) {
		double sum = 0;
		for (size_t i = 0; i < n; i++) sum += static_cast<double>(Loop()[from + i]) * Loop()[from + i];
		out.push_back(static_cast<float>(std::sqrt(sum / static_cast<double>(n))));
	}
	return out;
}

float Average(const std::vector<float> &v)
{
	double sum = 0;
	for (float s : v) sum += static_cast<double>(s) * s;
	return v.empty() ? 0 : static_cast<float>(std::sqrt(sum / static_cast<double>(v.size())));
}

void it_is_as_long_as_asked() { CHECK(Loop().size() == static_cast<size_t>(kRate * kSeconds) * 2 && CricketLoop(kRate, 0).empty()); }

void they_are_soft()
{
	float most = 0;
	for (float v : Loop()) most = std::max(most, std::fabs(v));
	const float loud = Average(Loop());
	CHECK(loud > 0.015f && loud < 0.06f);
	// They are silent most of the time, so a chirp alone is some seven times the average; the two nearest together, not much more.
	CHECK(most < 0.32f && most < 11 * loud);
}

void nothing_knocks()
{
	// A chirp swells and dies: in no two milliseconds does it go from nothing to its whole.
	const std::vector<float> each = Stretches(1);
	const float most = each.empty() ? 0 : *std::max_element(each.begin(), each.end());
	float jump = 0;
	for (size_t i = 1; i < each.size(); i++) jump = std::max(jump, each[i] - each[i - 1]);
	CHECK(most > 0 && jump < most * 0.45f);
	const std::vector<float> &loop = Loop();
	if (loop.size() < 4) return;
	float usual = 0;
	for (size_t i = 2; i < loop.size(); i++) usual = std::max(usual, std::fabs(loop[i] - loop[i - 2]));
	CHECK(std::fabs(loop[0] - loop[loop.size() - 2]) <= usual * 0.7f && std::fabs(loop[1] - loop[loop.size() - 1]) <= usual * 0.7f);
}

void there_is_silence_between_chirps()
{
	std::vector<float> parts = Stretches(20);
	std::sort(parts.begin(), parts.end());
	CHECK(parts.size() > 100);
	if (parts.size() <= 100) return;
	CHECK(parts[parts.size() / 5] < parts[parts.size() * 9 / 10] / 4);
	// And no part of the loop is without them, nor stands out.
	const std::vector<float> long_ = Stretches(2000);
	CHECK(*std::min_element(long_.begin(), long_.end()) > 0.5f * *std::max_element(long_.begin(), long_.end()));
}

double Tones(double hz)
{
	double power = 0;
	const size_t window = 8192;
	for (size_t from = 0; from + window * 2 <= Loop().size(); from += window * 6) {
		for (int n = -6; n <= 6; n++) {
			const double w = 6.283185307 * hz * (1 + 0.015 * n) / kRate, turn = 2 * std::cos(w);
			double one = 0, two = 0;
			for (size_t i = 0; i < window; i++) {
				const double now = Loop()[from + i * 2] * (0.5 - 0.5 * std::cos(6.283185307 * static_cast<double>(i) / window)) + turn * one - two;
				two = one;
				one = now;
			}
			power += one * one + two * two - turn * one * two;
		}
	}
	return 10 * std::log10(std::max(power, 1e-12));
}

void they_sing_as_crickets()
{
	// About 4 kHz, with nothing shrill over it nor any hum under it.
	const double song = std::max(Tones(3900), Tones(4400));
	CHECK(song > Tones(9000) + 25 && song > Tones(12000) + 30 && song > Tones(1000) + 30);
}
}

int main()
{
	it_is_as_long_as_asked();
	they_are_soft();
	nothing_knocks();
	there_is_silence_between_chirps();
	they_sing_as_crickets();
	return test::Summary("crickets");
}
