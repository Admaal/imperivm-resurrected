// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "core/weathersound.h"

#include <algorithm>
#include <cmath>

namespace {
// What makes the rain, with the volume at 50, as loud as a player left it.
const float kWhole = 1.838f;
// The wind of a storm against its rain.
const float kWind = 0.75f;
// The crickets and the fires; with this much of a rain there are no crickets left.
const float kCrickets = 0.9f, kFire = 1.0f, kNoCricketsRain = 0.3f;

bool Level(std::vector<float> &v, float loudness)
{
	double sum = 0;
	for (float s : v) sum += static_cast<double>(s) * s;
	if (sum <= 0) return false;
	const float gain = loudness / static_cast<float>(std::sqrt(sum / static_cast<double>(v.size())));
	for (float &s : v) s *= gain;
	return true;
}
}

float WeatherGain(int volume)
{
	if (volume < 1) return 0;
	return std::min(kWhole * std::pow(10.0f, static_cast<float>(std::min(volume, 100) - 100) * 0.6f / 20), 1.0f);
}

float RainGain(float rain, int volume) { return std::sqrt(std::clamp(rain, 0.0f, 1.0f)) * WeatherGain(volume); }

float WindGain(float wind, int volume) { return kWind * std::pow(std::clamp(wind, 0.0f, 1.0f), 1.3f) * WeatherGain(volume); }

float CricketGain(float night, float falls, float wind, float white, int volume)
{
	const auto less = [](float v, float gone) { return 1 - std::clamp(v / gone, 0.0f, 1.0f); };
	return kCrickets * std::clamp(night * 1.5f - 0.5f, 0.0f, 1.0f) * less(falls, kNoCricketsRain) * less(white, 0.8f) * less(wind, 1.2f) * WeatherGain(volume);
}

float FireGain(float heard, int volume) { return kFire * std::clamp(heard, 0.0f, 1.0f) * WeatherGain(volume); }

std::vector<float> JoinRound(std::vector<float> a, std::vector<float> b, size_t seam, float loudness)
{
	const size_t inA = a.size() / 2, inB = b.size() / 2;
	if (!seam || inA < 2 * seam || inB < 2 * seam || !Level(a, loudness) || !Level(b, loudness)) return {};
	std::vector<float> out((inA + inB - 2 * seam) * 2);
	// The end of the first goes under the beginning of the second, and the end of the second under the beginning of the first.
	for (size_t side = 0; side < 2; side++) {
		for (size_t i = 0; i < inA - seam; i++) out[i * 2 + side] = a[i * 2 + side];
		for (size_t i = 0; i < inB - seam; i++) out[(inA - seam + i) * 2 + side] = b[i * 2 + side];
		for (size_t i = 0; i < seam; i++) {
			const float t = (static_cast<float>(i) + 0.5f) / static_cast<float>(seam) * 1.5707963f, comes = std::sin(t), goes = std::cos(t);
			out[i * 2 + side] = a[i * 2 + side] * comes + b[(inB - seam + i) * 2 + side] * goes;
			out[(inA - seam + i) * 2 + side] = b[i * 2 + side] * comes + a[(inA - seam + i) * 2 + side] * goes;
		}
	}
	return out;
}

void Tame(std::vector<float> &sound, float most)
{
	// Up to half of it, as it is; from there on it gets to `most` and never past it.
	const float knee = most / 2;
	for (float &v : sound) {
		const float loud = std::fabs(v);
		if (loud > knee) v = std::copysign(knee + knee * std::tanh((loud - knee) / knee), v);
	}
}
