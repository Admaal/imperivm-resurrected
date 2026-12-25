// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#pragma once
#include <cstddef>
#include <vector>

// How loud the weather sounds. All of it goes with one volume (0 to 100), on the scale the game has for its own sounds: 60 dB from the least to the
// whole.
float WeatherGain(int volume);
float RainGain(float rain, int volume);
float WindGain(float wind, int volume);
// The crickets, 0 to 1 of `night`: they sing when nothing falls and hardly any wind blows, and not over the land under snow (`white`, 0 to 1).
float CricketGain(float night, float falls, float wind, float white, int volume);
// The crackle of the fires that are seen, 0 to 1 (BlazeHeard of game/nightfires.h).
float FireGain(float heard, int volume);

// Two recordings for two speakers, one sample of each after the other, made one that goes round: each fades into the other along `seam` samples, and
// both are as loud as `loudness` on average.
std::vector<float> JoinRound(std::vector<float> a, std::vector<float> b, size_t seam, float loudness);
// Takes down what stands out, as the cracks of a fire, so that nothing gets over `most`; what is soft stays as it is.
void Tame(std::vector<float> &sound, float most);
