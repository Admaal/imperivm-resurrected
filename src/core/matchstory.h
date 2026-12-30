// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#pragma once
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// What happened in a match, for the map of the statistics once it is over: whose each settlement was at every moment, the battles and
// what each hero's army killed. Points are of the projected space, as the minimap's.

constexpr int kStoryPlayers = 16;
// A death this near a battle (in world units, of which the projected space has 181 of every 256 down the map) and this soon after its
// last one is of it.
constexpr int kStoryBattleReach = 1500;
constexpr uint32_t kStoryBattlePauseMs = 45000;
// Fewer deaths are a skirmish.
constexpr uint32_t kStoryBattleDeaths = 10;
constexpr size_t kStoryMostPlaces = 1024, kStoryMostCaptures = 4096, kStoryMostBattles = 64, kStoryMostHeroes = 256, kStoryMostName = 64;
// How long the whole match takes to play.
constexpr uint32_t kStoryPlayMs = 20000;

// `kind` as the minimap marks it (game/minimap.h); an owner of -1 is nobody.
struct StoryPlace {
	int x = 0, y = 0;
	uint8_t kind = 0;
	int owner = -1;
	uint32_t sinceMs = 0;
};
struct StoryCapture {
	uint32_t ms = 0;
	int place = 0, owner = -1;
};
struct StoryBattle {
	uint32_t fromMs = 0, toMs = 0, deaths = 0;
	int64_t sumX = 0, sumY = 0;
	// How many each player lost, and a bit for each that fought.
	uint32_t lost[kStoryPlayers] = {};
	uint32_t fought = 0;
	int X() const { return deaths ? static_cast<int>(sumX / deaths) : 0; }
	int Y() const { return deaths ? static_cast<int>(sumY / deaths) : 0; }
};
// `key` tells the living one it is (0: it died, and whoever comes with its key is another).
struct StoryHero {
	uint32_t key = 0;
	std::string name;
	int owner = -1, level = 0;
	uint32_t kills = 0;
	// The id of its class, for its portrait; empty when it is not known.
	std::string cls;
};

struct StoryKill {
	uint32_t ms = 0;
	int x = 0, y = 0;
	int killer = -1, victim = -1;
	bool enemies = false;
	// The hero that killed, or the one whose army the killer is in; key 0: none.
	uint32_t heroKey = 0;
	std::string heroName;
	int heroLevel = 0;
	std::string heroClass;
};

// Whether it can be the id of a class: a file is opened by it, and it may come from another computer.
bool StoryClassId(const std::string &id);

class MatchStory {
public:
	void Clear();
	// The clock when it began to be told: past 0 in a match loaded from a save without its story.
	void Start(uint32_t ms) { fromMs_ = ms; }
	uint32_t FromMs() const { return fromMs_; }
	// When the player's match was won or lost, the first time it is told; 0 while it is not known.
	void End(uint32_t ms);
	uint32_t EndMs() const { return endMs_; }

	// A settlement as it is now: a new one is taken in, and a new owner is a capture.
	void SeePlace(uint32_t ms, int x, int y, uint8_t kind, int owner);
	void Kill(const StoryKill &kill);
	void HeroDied(uint32_t key);

	const std::vector<StoryPlace> &Places() const { return places_; }
	const std::vector<StoryCapture> &Captures() const { return captures_; }
	const std::vector<StoryBattle> &Battles() const { return battles_; }
	const std::vector<StoryHero> &Heroes() const { return heroes_; }

	// Whether it was there: those of the first look, a moment after the story starts, are from its start.
	bool ThereAt(size_t place, uint32_t ms) const;
	int OwnerAt(size_t place, uint32_t ms) const;
	// Null without one large enough.
	const StoryBattle *BiggestBattle() const;
	// The one whose army killed the most, then the one of the highest level, then the first; null when none killed.
	const StoryHero *BestHero() const;
	// The same among a player's own.
	const StoryHero *BestHeroOf(int player) const;
	// Drops what comes after a time.
	void TrimAfter(uint32_t ms);

private:
	friend bool StoryDecode(const std::string &data, MatchStory &story);
	void MakeRoomForBattle(uint32_t ms);
	uint32_t fromMs_ = 0, endMs_ = 0;
	std::vector<StoryPlace> places_;
	std::vector<int> owners_;
	std::vector<StoryCapture> captures_;
	std::vector<StoryBattle> battles_;
	std::vector<StoryHero> heroes_;
};

// The story as the end of a file: what comes before it is another's. Decoding checks everything, as the file can be damaged or come from
// another computer.
std::string StoryEncode(const MatchStory &story);
bool StoryDecode(const std::string &data, MatchStory &story);

// The moment of the match after playing for `elapsed` ms of kStoryPlayMs from `start`, and the one at a part (0 to 1) of the bar.
uint32_t StoryPlayedTo(uint32_t start, uint32_t elapsed, uint32_t from, uint32_t to);
uint32_t StoryAtPart(double part, uint32_t from, uint32_t to);
