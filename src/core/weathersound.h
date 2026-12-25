// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#pragma once
#include <cstddef>
#include <vector>

// How loud the weather sounds. All of it goes with the volume of the game's nature sounds (1 to 100), on the game's own scale: 60 dB from the least
// to the whole.
float WeatherGain(int nature);
float RainGain(float rain, int nature);
float WindGain(float wind, int nature);

// Two recordings for two speakers, one sample of each after the other, made one that goes round: each fades into the other along `seam` samples, and
// both are as loud as `loudness` on average.
std::vector<float> JoinRound(std::vector<float> a, std::vector<float> b, size_t seam, float loudness);
