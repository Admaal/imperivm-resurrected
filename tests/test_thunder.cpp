// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#define NOMINMAX
#include "check.h"

#include <algorithm>
#include <cmath>

#include "core/thunder.h"

namespace {
const unsigned kRate = 48000;

float Loudness(const std::vector<float> &v, float from, float to)
{
	const size_t a = std::min(static_cast<size_t>(from * kRate) * 2, v.size()), b = std::min(static_cast<size_t>(to * kRate) * 2, v.size());
	double sum = 0;
	for (size_t i = a; i < b; i++) sum += static_cast<double>(v[i]) * v[i];
	return b > a ? static_cast<float>(std::sqrt(sum / static_cast<double>(b - a))) : 0;
}

// How much of it changes from one sample to the next: the higher the sharper it sounds.
float Sharpness(const std::vector<float> &v)
{
	double all = 0, moves = 0;
	for (size_t i = 2; i < v.size(); i++) {
		all += static_cast<double>(v[i]) * v[i];
		moves += static_cast<double>(v[i] - v[i - 2]) * (v[i] - v[i - 2]);
	}
	return all > 0 ? static_cast<float>(std::sqrt(moves / all)) : 1;
}

void it_never_clips_and_goes_from_silence_to_silence()
{
	for (float near_ : {0.0f, 0.5f, 1.0f}) {
		for (uint32_t seed = 1; seed < 5; seed++) {
			const std::vector<float> v = Thunder(kRate, near_, seed);
			const float seconds = static_cast<float>(v.size()) / 2 / kRate;
			CHECK(seconds > 4 && seconds < 12);
			float most = 0;
			for (float s : v) most = std::max(most, std::fabs(s));
			CHECK(most > 0.5f && most < 1);
			if (v.size() < 4) continue;
			CHECK(std::fabs(v[0]) < 0.01f && std::fabs(v[1]) < 0.01f);
			CHECK(Loudness(v, seconds - 0.05f, seconds) < 0.003f);
			// It bursts and then rolls away.
			CHECK(Loudness(v, 0, 2.5f) > 2 * Loudness(v, seconds - 2, seconds));
		}
	}
}

void it_is_low_and_the_nearer_the_brighter()
{
	const float far_ = Sharpness(Thunder(kRate, 0, 3)), near_ = Sharpness(Thunder(kRate, 1, 3));
	CHECK(far_ < 0.05f && near_ < 0.12f);
	CHECK(near_ > far_ * 1.5f);
}

void the_nearer_the_sooner_it_bursts()
{
	const std::vector<float> far_ = Thunder(kRate, 0, 5), near_ = Thunder(kRate, 1, 5);
	CHECK(Loudness(near_, 0, 0.12f) > 1.5f * Loudness(far_, 0, 0.12f));
}

void each_is_another()
{
	const std::vector<float> a = Thunder(kRate, 0.5f, 1), b = Thunder(kRate, 0.5f, 2);
	CHECK(!a.empty() && a == Thunder(kRate, 0.5f, 1) && a != b);
}
}

int main()
{
	it_never_clips_and_goes_from_silence_to_silence();
	it_is_low_and_the_nearer_the_brighter();
	the_nearer_the_sooner_it_bursts();
	each_is_another();
	return test::Summary("thunder");
}
