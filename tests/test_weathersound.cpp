// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#define NOMINMAX
#include "check.h"

#include <algorithm>
#include <cmath>

#include "core/weathersound.h"

namespace {
bool Near(float a, float b, float within) { return std::fabs(a - b) <= within; }

void rain_is_as_loud_as_the_player_left_it()
{
	// With the nature sounds at 50, as with the volume of its own at 15 that a player chose for it.
	CHECK(Near(RainGain(1, 50), std::pow(0.15f, 1.5f), 0.003f));
}

void it_goes_on_the_scale_of_the_game()
{
	CHECK(Near(20 * std::log10(WeatherGain(60) / WeatherGain(50)), 6, 0.1f));
	CHECK(Near(20 * std::log10(WeatherGain(30) / WeatherGain(10)), 12, 0.1f));
	CHECK(WeatherGain(0) == 0 && WeatherGain(-1) == 0 && WeatherGain(100) <= 1 && WeatherGain(900) <= 1);
	CHECK(WeatherGain(100) > WeatherGain(80));
}

void each_goes_with_its_strength()
{
	CHECK(RainGain(0, 50) == 0 && WindGain(0, 50) == 0);
	CHECK(RainGain(1, 50) > RainGain(0.5f, 50) && WindGain(1, 50) > WindGain(0.5f, 50));
	CHECK(RainGain(1, 0) == 0 && WindGain(1, 0) == 0);
	// The wind of a storm does not cover its rain.
	CHECK(WindGain(1, 50) <= RainGain(1, 50) && WindGain(1, 50) > RainGain(1, 50) / 4);
}

std::vector<float> Tone(size_t samples, float hz, float loud)
{
	std::vector<float> v(samples * 2);
	for (size_t i = 0; i < samples; i++) v[i * 2] = v[i * 2 + 1] = loud * std::sin(6.2831853f * hz * static_cast<float>(i) / 48000);
	return v;
}

void two_recordings_go_round_without_a_gap()
{
	const size_t seam = 4800, a = 48000, b = 30000;
	const std::vector<float> loop = JoinRound(Tone(a, 200, 0.02f), Tone(b, 311, 0.5f), seam, 0.1f);
	CHECK(loop.size() == (a + b - 2 * seam) * 2);
	if (loop.size() < 9600) return;
	// It never goes silent nor jumps, neither at the seams nor where it goes round.
	const size_t count = loop.size() / 2, window = 960;
	float least = 1, most = 0, jump = 0;
	for (size_t from = 0; from < count; from += window / 2) {
		double sum = 0;
		for (size_t i = 0; i < window; i++) {
			const float v = loop[(from + i) % count * 2], next = loop[(from + i + 1) % count * 2];
			sum += static_cast<double>(v) * v;
			jump = std::max(jump, std::fabs(next - v));
		}
		const float loud = static_cast<float>(std::sqrt(sum / window));
		least = std::min(least, loud);
		most = std::max(most, loud);
	}
	CHECK(least > 0.04f && most < 0.2f);
	CHECK(jump < 0.02f);
	// Without room for the seams there is nothing to join.
	CHECK(JoinRound(Tone(100, 200, 1), Tone(100, 200, 1), 80, 0.1f).empty());
	CHECK(JoinRound({}, Tone(100, 200, 1), 10, 0.1f).empty());
}
}

int main()
{
	rain_is_as_loud_as_the_player_left_it();
	it_goes_on_the_scale_of_the_game();
	each_goes_with_its_strength();
	two_recordings_go_round_without_a_gap();
	return test::Summary("weathersound");
}
