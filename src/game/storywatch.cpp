// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "game/storywatch.h"

#include <windows.h>

#include <map>

#include "addr/script.h"
#include "addr/state.h"
#include "addr/world.h"
#include "core/log.h"
#include "game/gamelayout.h"
#include "game/minimap.h"
#include "game/scriptevents.h"

namespace {
typedef int(__fastcall *IsKindOfName_t)(const void *cls, void *edx, const char *name);
typedef unsigned(__fastcall *Height_t)(void *map, void *edx, unsigned *position);
typedef int(__cdecl *IsDemo_t)();

const uint32_t kLookEveryMs = 1000;
// The state of a player who won.
const int kStateWon = 3;
// CVXMap: its settlements, a vector of pointers. CVXSettlement: the handle of its central building and its owner (a CVXPlayer).
const ptrdiff_t kMapSettlements = 0x4c, kMapSettlementsEnd = 0x50, kSettlementCentre = 0x8c, kSettlementOwner = 0x90;
// An object: its handle, its place, its flags, its class and its owner; a unit: its hero (a handle) and its level; a class: its id and its name.
const ptrdiff_t kObjHandle = 8, kObjPos = 0x24, kObjFlags = 0x2c, kObjClass = 0x3c, kObjOwner = 0x70, kUnitHero = 0x170, kUnitLevel = 0x184;
const ptrdiff_t kClassId = 4, kClassDisplayName = 0x8d4;
const unsigned kFlagUnit = 0x400000, kFlagHero = 0x1000000, kNoHandle = 0xffff;
const int kMostSettlements = 1024;
const uint8_t kNotShown = 0xff;

MatchStory g_story;
uint32_t g_lookedAt = 0, g_lastMs = 0;
bool g_looked = false, g_changed = true, g_overSaid = false;
// The local player was seen playing: one whose match was over when it was loaded ended who knows when.
bool g_sawPlaying = false;
std::shared_ptr<const StoryView> g_view;
// What kind of settlement each class of central building is.
std::map<const char *, uint8_t> g_kinds;

int ProjectedY(char *map, int x, int y)
{
	unsigned at[2] = {static_cast<unsigned>(x), static_cast<unsigned>(y)};
	return ((y * 0xb5) >> 8) - static_cast<int>(reinterpret_cast<Height_t>(addr::kGetHeightAt)(map, nullptr, at));
}

// Inside a __try of the caller. -1: nobody's.
int OwnerOf(const char *player)
{
	if (!player) return -1;
	const int id = Field<int>(player, layout::kPlayerId);
	return id < 0 || id >= layout::kPlayerCount || layout::IsNobody(player, id) ? -1 : id;
}

uint8_t KindOf(const char *cls)
{
	const IsKindOfName_t is = reinterpret_cast<IsKindOfName_t>(addr::kIsKindOfName);
	if (is(cls, nullptr, "BaseTownhall")) return kDotCity;
	if (is(cls, nullptr, "BaseVillage")) return kDotVillage;
	return is(cls, nullptr, "Outpost") ? kDotFort : kNotShown;
}

struct Place {
	const char *cls = nullptr;
	int x = 0, y = 0, owner = -1;
};
// The settlement at `index` of the map's: 1, 0 past the last one, -1 for one without a central building or on a fault.
int ReadPlace(char *map, int index, Place &out)
{
	__try {
		char *const *list = Field<char *const *>(map, kMapSettlements), *const *end = Field<char *const *>(map, kMapSettlementsEnd);
		if (!list || index >= end - list) return 0;
		const char *settlement = list[index];
		const unsigned handle = settlement ? Field<uint16_t>(settlement, kSettlementCentre) : kNoHandle;
		const char *centre = handle != kNoHandle ? reinterpret_cast<char *const *>(addr::kHandleTable)[handle] : nullptr;
		if (!centre) return -1;
		out.cls = Field<const char *>(centre, kObjClass);
		const int x = Field<int>(centre, kObjPos), y = Field<int>(centre, kObjPos + 4);
		if (!out.cls || x < 0 || y < 0) return -1;
		out.x = x;
		out.y = ProjectedY(map, x, y);
		out.owner = OwnerOf(Field<const char *>(settlement, kSettlementOwner));
		return 1;
	}
	__except (EXCEPTION_EXECUTE_HANDLER) {
		return -1;
	}
}

bool AskKind(const char *cls, uint8_t &kind)
{
	__try {
		kind = KindOf(cls);
		return true;
	}
	__except (EXCEPTION_EXECUTE_HANDLER) {
		return false;
	}
}

struct RawKill {
	uint32_t ms = 0;
	int x = 0, y = 0, killer = -1, victim = -1, level = 0;
	bool enemies = false;
	uint32_t heroKey = 0, deadHero = 0;
	char name[kStoryMostName + 1] = {}, cls[kStoryMostName + 2] = {};
};

// Handles start at 0: a key is never 0.
uint32_t KeyOf(const char *hero) { return Field<uint16_t>(hero, kObjHandle) + 1u; }

// Inside a __try of the caller: a std::string of the game, at most `most` of it.
void CopyText(const char *string, char *out, size_t most)
{
	const char *text = layout::StringChars(string);
	const size_t size = layout::StringSize(string);
	for (size_t i = 0; text && i < size && i < most && text[i]; i++) out[i] = text[i];
}

bool ReadKill(const char *killer, const char *victim, RawKill &out)
{
	__try {
		char *game = *reinterpret_cast<char **>(addr::kGame), *map = *reinterpret_cast<char **>(addr::kMap);
		const unsigned flags = Field<unsigned>(victim, kObjFlags);
		if (!game || !map || !(flags & kFlagUnit)) return false;
		if (flags & kFlagHero) out.deadHero = KeyOf(victim);
		out.ms = Field<uint32_t>(game, layout::kGameClock);
		const char *by = Field<const char *>(killer, kObjOwner), *of = Field<const char *>(victim, kObjOwner);
		out.killer = OwnerOf(by);
		out.victim = OwnerOf(of);
		if (out.killer < 0 || out.victim < 0 || out.killer == out.victim) return true;
		out.enemies = (Field<unsigned>(by, layout::kPlayerEnemies) >> out.victim & 1) != 0;
		out.x = Field<int>(victim, kObjPos);
		const int y = Field<int>(victim, kObjPos + 4);
		if (out.x < 0 || y < 0) {
			// Killed inside a building: the fight is where the killer is.
			out.x = Field<int>(killer, kObjPos);
			const int killerY = Field<int>(killer, kObjPos + 4);
			if (out.x < 0 || killerY < 0) {
				out.enemies = false;
				return true;
			}
			out.y = ProjectedY(map, out.x, killerY);
		}
		else out.y = ProjectedY(map, out.x, y);
		const unsigned killerFlags = Field<unsigned>(killer, kObjFlags);
		if (!(killerFlags & kFlagUnit)) return true;
		const char *hero = killer;
		if (!(killerFlags & kFlagHero)) {
			const unsigned handle = Field<uint16_t>(killer, kUnitHero);
			hero = handle != kNoHandle ? reinterpret_cast<char *const *>(addr::kHandleTable)[handle] : nullptr;
		}
		if (!hero || !(Field<unsigned>(hero, kObjFlags) & kFlagHero) || Field<const char *>(hero, kObjOwner) != by) return true;
		const char *cls = Field<const char *>(hero, kObjClass);
		if (!cls) return true;
		CopyText(cls + kClassDisplayName, out.name, kStoryMostName);
		// One more than fits: a longer id is refused, not cut into another.
		CopyText(cls + kClassId, out.cls, kStoryMostName + 1);
		out.level = Field<int>(hero, kUnitLevel);
		out.heroKey = KeyOf(hero);
		return true;
	}
	__except (EXCEPTION_EXECUTE_HANDLER) {
		return false;
	}
}

void OnKill(const void *killer, const void *victim)
{
	RawKill raw;
	if (!ReadKill(static_cast<const char *>(killer), static_cast<const char *>(victim), raw)) return;
	StoryKill kill;
	kill.ms = raw.ms;
	kill.x = raw.x;
	kill.y = raw.y;
	kill.killer = raw.killer;
	kill.victim = raw.victim;
	kill.enemies = raw.enemies;
	kill.heroKey = raw.heroKey;
	kill.heroName = raw.name;
	kill.heroClass = raw.cls;
	kill.heroLevel = raw.level;
	g_story.Kill(kill);
	if (raw.deadHero) g_story.HeroDied(raw.deadHero);
	g_changed = true;
}

// The state of the local player, or that of one who plays in a replay or when it cannot be read.
int LocalState()
{
	__try {
		const char *game = *reinterpret_cast<const char *const *>(addr::kGame);
		const char *local = game ? layout::LocalPlayer(game) : nullptr;
		if (!local || reinterpret_cast<IsDemo_t>(addr::kIsDemoPlayback)()) return layout::kStatePlaying;
		return Field<int>(local, layout::kPlayerState);
	}
	__except (EXCEPTION_EXECUTE_HANDLER) {
		return layout::kStatePlaying;
	}
}

void NoteEnd(int state)
{
	if (state == layout::kStatePlaying) g_sawPlaying = true;
	else if (g_sawPlaying && !g_story.EndMs()) {
		g_story.End(g_lastMs);
		g_changed = true;
	}
}
}

void InstallStoryWatch() { SetKillListener(&OnKill); }

void StoryWatchReset()
{
	g_story.Clear();
	g_kinds.clear();
	g_view.reset();
	g_lookedAt = g_lastMs = 0;
	g_looked = g_overSaid = g_sawPlaying = false;
	g_changed = true;
}

void StoryWatchLoaded(const std::string &data, uint32_t clock)
{
	if (StoryDecode(data, g_story)) {
		g_story.TrimAfter(clock);
		LogD("saves", "story of the match restored: %d settlements, %d captures", static_cast<int>(g_story.Places().size()), static_cast<int>(g_story.Captures().size()));
	}
	else {
		g_story.Clear();
		g_story.Start(clock);
	}
	g_changed = true;
}

void StoryWatchNow(uint32_t clock)
{
	char *map = *reinterpret_cast<char **>(addr::kMap);
	if (!map) return;
	g_lookedAt = g_lastMs = clock;
	g_looked = g_changed = true;
	NoteEnd(LocalState());
	for (int i = 0; i < kMostSettlements; i++) {
		Place place;
		const int read = ReadPlace(map, i, place);
		if (!read) break;
		if (read < 0) continue;
		auto kind = g_kinds.find(place.cls);
		if (kind == g_kinds.end()) {
			uint8_t asked = kNotShown;
			if (!AskKind(place.cls, asked)) continue;
			kind = g_kinds.emplace(place.cls, asked).first;
		}
		if (kind->second != kNotShown) g_story.SeePlace(clock, place.x, place.y, kind->second, place.owner);
	}
}

void StoryWatchTick(uint32_t clock)
{
	if (!g_looked || clock - g_lookedAt >= kLookEveryMs) StoryWatchNow(clock);
}

std::string StoryWatchBytes() { return StoryEncode(g_story); }

std::shared_ptr<const StoryView> StoryWatchView()
{
	const int state = LocalState();
	if (state == layout::kStatePlaying || g_story.Places().empty()) return nullptr;
	NoteEnd(state);
	if (!g_overSaid) {
		g_overSaid = true;
		uint32_t deaths = 0;
		for (const StoryBattle &b : g_story.Battles()) deaths += b.deaths;
		LogI("game", "story of the match: %d settlements, %d captures, %d battles with %u deaths, %d heroes, the land %s", static_cast<int>(g_story.Places().size()),
			static_cast<int>(g_story.Captures().size()), static_cast<int>(g_story.Battles().size()), deaths, static_cast<int>(g_story.Heroes().size()),
			WorldTerrainPictureNow().sketch ? "drawn" : "not drawn");
	}
	const bool won = state == kStateWon;
	if (g_changed || !g_view || g_view->won != won) {
		auto view = std::make_shared<StoryView>();
		view->story = g_story;
		view->lastMs = g_lastMs;
		view->won = won;
		view->land = WorldTerrainPictureNow();
		g_view = view;
		g_changed = false;
	}
	return g_view;
}
