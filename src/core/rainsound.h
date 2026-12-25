// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#pragma once
#include <cstdint>
#include <vector>

// The sound of the rain, made here (the game has none): the murmur of the far drops and the pats of the near ones, for two speakers, one
// sample of each after the other. It goes round: its end leads to its beginning.
std::vector<float> RainLoop(unsigned rate, float seconds);
// Config::rainVolume until the player sets it: something in the background.
constexpr int kRainVolume = 35;
// How loud it is for how hard it rains (0 to 1) and its volume (0 to 100).
float RainGain(float rain, int volume);
// A few seconds of it as a .wav, to be heard while its volume is set.
std::vector<uint8_t> RainSample();
