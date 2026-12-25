// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#pragma once
#include "game/lightning.h"
#include "game/sky.h"

// The rain, the wind, the thunder, the fires and the crickets of the match on screen (core/weathersound.h), at a volume of their own. Render thread,
// with each picture: `sky` is null when there is no match to hear or it stands still, and `fires` is how much of them is heard (BlazeHeard). What they
// are made of is prepared on a thread of its own the first time there is something to hear, and is heard from then on.
void StormSoundStep(const WorldSky *sky, const ThunderCall &thunder, float fires);
