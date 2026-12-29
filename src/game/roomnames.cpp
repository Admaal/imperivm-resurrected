// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "game/roomnames.h"

#include <windows.h>

#include <array>
#include <mutex>

#include "addr/engine.h"
#include "addr/state.h"
#include "addr/world.h"
#include "core/config.h"
#include "core/log.h"
#include "core/names.h"
#include "game/gamelayout.h"
#include "game/roomprefs.h"
#include "hooks/gamestate.h"

namespace {
const DWORD kFreshMs = 120000;
typedef int(__cdecl *IsDemo_t)();
typedef void *(__fastcall *Assign_t)(void *string, void *edx, const char *text, unsigned size);

struct Room {
	NickList ais;
	std::vector<RoomPerson> people;
	bool league = false, fresh = false;
	DWORD at = 0;
};

struct Match {
	const char *game = nullptr;
	bool league = false;
	std::array<std::string, layout::kPlayerCount> original, nick;
};

std::mutex g_lock;
Room g_room;
Match g_match;

struct RawNames {
	bool ready = false, demo = false, editor = false, loading = false;
	int local = -1;
	char name[layout::kPlayerCount][64] = {};
	bool human[layout::kPlayerCount] = {}, ai[layout::kPlayerCount] = {};
	int slots[layout::kSettingsEntryCount] = {};
	int slotCount = 0;
};

bool Read(const char *game, RawNames &out)
{
	__try {
		if (!*reinterpret_cast<void **>(addr::kMap)) return true;
		out.demo = reinterpret_cast<IsDemo_t>(addr::kIsDemoPlayback)() != 0;
		out.editor = *reinterpret_cast<int *>(addr::kEditorMode) != 0;
		out.loading = *reinterpret_cast<int *>(addr::kLoadingSavedGame) != 0;
		const char *settings = *reinterpret_cast<const char *const *>(addr::kGameSettings);
		if (settings) out.slotCount = layout::RoomSlotPlayers(settings, out.slots);
		const char *local = layout::LocalPlayer(game);
		for (int i = 0; i < layout::kPlayerCount; i++) {
			const char *player = layout::PlayerAt(game, i);
			if (player == local) out.local = i;
			const bool plays = Field<int>(player, layout::kPlayerActive) != 0 || Field<int>(player, layout::kPlayerState) != 0;
			const bool ai = settings && i < layout::kSettingsEntryCount && Field<int>(layout::SettingsEntry(settings, i), layout::kEntryType) == layout::kEntryTypeAi;
			out.ai[i] = plays && ai;
			out.human[i] = plays && !ai && Field<int>(player, layout::kPlayerControl) == 0;
			const char *name = layout::PlayerName(player);
			for (size_t c = 0; name && c + 1 < sizeof(out.name[i]) && name[c]; c++) out.name[i][c] = name[c];
		}
		out.ready = true;
		return true;
	}
	__except (EXCEPTION_EXECUTE_HANDLER) {
		return false;
	}
}

bool Write(const char *game, int player, const char *name, unsigned size)
{
	__try {
		char *at = const_cast<char *>(layout::PlayerAt(game, player)) + layout::kPlayerName;
		reinterpret_cast<Assign_t>(addr::kStringAssign)(at, nullptr, name, size);
		return true;
	}
	__except (EXCEPTION_EXECUTE_HANDLER) {
		return false;
	}
}

std::string NickOf(const std::vector<RoomPerson> &people, const std::string &name)
{
	for (const RoomPerson &p : people) {
		if (SamePlayerName(p.name, name)) return p.nick;
	}
	for (const RoomPerson &p : people) {
		if (PlayerNameMatches(p.name, name)) return p.nick;
	}
	return {};
}

// An AI called as a person of the match would pass for them wherever a player is looked for by name.
bool TakenByPerson(const RawNames &raw, const std::string &name)
{
	for (int i = 0; i < layout::kPlayerCount; i++) {
		if (raw.human[i] && SamePlayerName(raw.name[i], name)) return true;
	}
	return false;
}

void NameAis(const char *game, const RawNames &raw, const NickList &ais)
{
	for (int slot = 0; slot < kNickSlots && slot < raw.slotCount; slot++) {
		const int player = raw.slots[slot];
		if (ais[slot].empty() || !raw.ai[player]) continue;
		if (TakenByPerson(raw, ais[slot])) LogW("game", "room names: the AI %d is not named as a person of the match", player);
		else if (Write(game, player, ais[slot].c_str(), static_cast<unsigned>(ais[slot].size()))) LogI("game", "room names: player %d (room slot %d) is an AI with its own name", player, slot);
		else LogW("game", "room names: the AI %d could not be named", player);
	}
}
}

void RoomNamesSet(const NickList &ais, const std::vector<RoomPerson> &people, bool league)
{
	std::lock_guard<std::mutex> lock(g_lock);
	g_room.ais = ais;
	g_room.people = people;
	g_room.league = league;
	g_room.fresh = true;
	g_room.at = GetTickCount();
}

void RoomNamesGameTick()
{
	const char *game = *reinterpret_cast<const char *const *>(addr::kGame);
	{
		std::lock_guard<std::mutex> lock(g_lock);
		if (game == g_match.game) return;
		if (!game) {
			g_match = Match();
			return;
		}
	}
	RawNames raw;
	if (!Read(game, raw)) {
		std::lock_guard<std::mutex> lock(g_lock);
		g_match = Match();
		g_match.game = game;
		return;
	}
	if (!raw.ready) return;
	NickList ais;
	{
		std::lock_guard<std::mutex> lock(g_lock);
		const bool fresh = g_room.fresh && GetTickCount() - g_room.at < kFreshMs;
		// A match reloaded as it goes on (a rejoin) keeps its people; one that comes from no room has none but this player.
		if (!fresh && !GameIsMultiplayer()) g_room = Room();
		if (fresh && !g_room.league && !raw.demo && !raw.editor && !raw.loading) ais = g_room.ais;
		g_room.fresh = false;
		g_match = Match();
		g_match.game = game;
		g_match.league = g_room.league || raw.demo || raw.editor;
		const std::string own = NickClean(RoomPrefDecode(GetConfig().ownNick));
		for (int i = 0; i < layout::kPlayerCount; i++) {
			if (!raw.human[i]) continue;
			g_match.original[i] = raw.name[i];
			g_match.nick[i] = i == raw.local ? own : NickOf(g_room.people, raw.name[i]);
		}
	}
	NameAis(game, raw, ais);
}

std::string RoomNameShown(int index, const std::string &now)
{
	std::lock_guard<std::mutex> lock(g_lock);
	if (index < 0 || index >= layout::kPlayerCount) return now;
	return NickShown(now, g_match.original[index], g_match.nick[index], g_match.league);
}
