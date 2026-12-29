// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#pragma once
#include <cstdint>
#include <vector>

// A thunder, made here as the game has none: a roll of low claps that goes away little by little, for two speakers, one sample of each after
// the other. The nearer (0 to 1) the sooner it bursts and the brighter it is; the furthest is a rumble. Each seed is another.
std::vector<float> Thunder(unsigned rate, float nearness, uint32_t seed);
