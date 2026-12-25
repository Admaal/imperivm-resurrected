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
	// At 50, as loud as a player left it: 15 of a volume that went as its power of 1.5.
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

void crickets_sing_in_a_still_night()
{
	const float whole = CricketGain(1, 0, 0, 0, 50);
	CHECK(whole > 0 && whole <= 1 && CricketGain(0.5f, 0, 0, 0, 50) < whole);
	// By day none; nor with rain or snow, nor over the snow, nor when it blows hard.
	CHECK(CricketGain(0, 0, 0, 0, 50) == 0);
	CHECK(CricketGain(1, 0.4f, 0, 0, 50) == 0 && CricketGain(1, 0.1f, 0, 0, 50) < whole);
	CHECK(CricketGain(1, 0, 0, 1, 50) == 0 && CricketGain(1, 0, 0, 0.2f, 50) < whole);
	CHECK(CricketGain(1, 0, 1, 0, 50) < whole / 2);
	CHECK(CricketGain(1, 0, 0, 0, 0) == 0);
}

void a_fire_crackles_as_it_is_seen()
{
	CHECK(FireGain(0, 50) == 0 && FireGain(1, 0) == 0);
	CHECK(FireGain(0.3f, 50) > 0 && FireGain(0.3f, 50) < FireGain(1, 50) && FireGain(1, 50) <= 1);
	// Under the rain of a storm, and heard.
	CHECK(FireGain(1, 50) > RainGain(1, 50) / 2 && FireGain(1, 50) < RainGain(1, 50) * 1.5f);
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

void a_crack_is_tamed()
{
	std::vector<float> fire = Tone(48000, 200, 0.05f);
	const std::vector<float> before = fire;
	for (size_t i = 1000; i < fire.size(); i += 9000) fire[i] = i % 2 ? 3.4f : -2.0f;
	Tame(fire, 0.5f);
	float most = 0, changed = 0;
	for (size_t i = 0; i < fire.size(); i++) {
		most = std::max(most, std::fabs(fire[i]));
		if (std::fabs(fire[i]) < 0.1f) changed = std::max(changed, std::fabs(fire[i] - before[i]));
	}
	CHECK(most <= 0.5f && most > 0.4f);
	CHECK(changed < 0.001f);
}
}

int main()
{
	rain_is_as_loud_as_the_player_left_it();
	it_goes_on_the_scale_of_the_game();
	each_goes_with_its_strength();
	crickets_sing_in_a_still_night();
	a_fire_crackles_as_it_is_seen();
	two_recordings_go_round_without_a_gap();
	a_crack_is_tamed();
	return test::Summary("weathersound");
}
