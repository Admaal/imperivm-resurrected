// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#pragma once
#include <cstdint>
#include <memory>
#include <string>

#include "core/matchstory.h"
#include "game/worldterrain.h"

// Tells the story of the match (core/matchstory.h) as it is played: whose its settlements are, looked at every second of the game, and who
// kills whom. It reads the game and changes nothing in it, so it is safe in a multiplayer game. All of it on the game thread.
struct StoryView {
	MatchStory story;
	uint32_t lastMs = 0;
	// The local player won it.
	bool won = false;
	WorldTerrainPicture land;
};

void InstallStoryWatch();
void StoryWatchReset();
// The match comes from a save: `data` is what was kept beside it, with the story at its end or without any.
void StoryWatchLoaded(const std::string &data, uint32_t clock);
void StoryWatchTick(uint32_t clock);
// The same, whatever the time since the last look.
void StoryWatchNow(uint32_t clock);
std::string StoryWatchBytes();
// The story once the local player's match is over, null before: it shows settlements the player may not have found.
std::shared_ptr<const StoryView> StoryWatchView();
