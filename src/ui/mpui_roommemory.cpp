// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "ui/mpui_internal.h"
#include "core/json.h"
#include "core/log.h"
#include "core/winpath.h"
#include "game/netlink.h"
#include "game/roommemory.h"
#include "game/roomprefs.h"

namespace mpui_impl {
namespace {
struct RoomMemory {
	RoomMemoryStore store;
	RoomMemoryFlow flow;
	RoomSeatRestore seats;
	RoomMemoryEntry wanted;
	// The room came from another host with its setup.
	bool handedOff = false;
} g_memory;

std::string MemoryPath()
{
	return winpath::GameDir() + "\\imperivm-roommemory.json";
}

void SaveMemory(const RoomMemoryEntry &e)
{
	g_memory.store.Put(e);
	Json root;
	if (!Json::Parse(g_memory.store.Dump(), root) || !WriteJsonFile(MemoryPath(), root)) {
		LogW("room", "could not write %s", MemoryPath().c_str());
		return;
	}
	LogD("room", "map memory: \"%s\" saved", e.map.c_str());
}

RoomMemoryEntry CurrentMemory(const State &st, const GameRoomSnapshot &g)
{
	RoomMemoryEntry e = RoomMemoryCapture(g, st.customColors, !TeamColorsOn(st, g));
	if (e.map.empty()) return e;
	e.setup = EncodeRoomSetup(g, "map");
	for (const ModOption &o : ModOptions()) e.modOptions[o.id] = ModOptionGet(o, g.rules);
	return e;
}

void StopRestore(State &st)
{
	g_memory.seats.Stop();
	st.memoryApplying = false;
	if (st.setupApply.memory) st.setupApply = SetupApply();
}

void StartRestore(State &st, const RoomMemoryEntry &e)
{
	g_memory.wanted = e;
	st.memoryApplying = true;
	LogI("room", "map memory: putting back \"%s\"", e.map.c_str());
	RoomSetup setup;
	if (DecodeHostSetup(e.setup, setup)) {
		// The map is the one just chosen.
		setup.random = false;
		setup.scenario.clear();
		setup.rules = RoomRulesFromSaved(ModOptions(), true, setup.rules, kRuleBaseMask, e.modOptions);
		StartRoomSetup(st, setup);
		st.setupApply.memory = true;
	}
	// The game may set the seats of a scenario again with each option: they go after all of them.
	g_memory.seats.Start(e, st.memoryOpenLimit);
}

void Move(State &st, const RoomSeatMove &m, bool colors)
{
	const int value = static_cast<int>(m.value);
	switch (m.kind) {
	case RoomSeatMove::Swap: GameRoomSwapSlots(m.slot, value); break;
	case RoomSeatMove::Type: GameRoomSetSlotType(m.slot, value); break;
	case RoomSeatMove::Ai: GameRoomSetSlotItem(m.slot, value); break;
	case RoomSeatMove::Race: GameRoomSetRace(m.slot, value); break;
	case RoomSeatMove::Team: GameRoomSetTeam(m.slot, value); break;
	case RoomSeatMove::Bonus: GameRoomSetBonus(m.slot, value); break;
	case RoomSeatMove::Color:
		if (colors) GameRoomSetColor(m.slot, value);
		break;
	case RoomSeatMove::Custom:
		if (colors) st.customColors[m.slot] = m.value;
		break;
	}
}
}
}

using namespace mpui_impl;

void OpenRoomMemory(State &st)
{
	StopRestore(st);
	g_memory.flow = RoomMemoryFlow();
	st.memoryOpenLimit = 0;
	Json root;
	std::string error;
	const bool there = GetFileAttributesA(MemoryPath().c_str()) != INVALID_FILE_ATTRIBUTES;
	if ((!ReadJsonFile(MemoryPath(), root, &error) || !g_memory.store.Parse(root.Dump())) && there) {
		LogW("room", "map memory: %s cannot be read (%s); it starts again", MemoryPath().c_str(), error.c_str());
	}
}

void StepRoomMemory(State &st, const GameRoomSnapshot &g)
{
	RoomMemoryUse use;
	use.active = g.active;
	use.host = g.host;
	use.league = g.prefsKept || g.optionsLocked || !st.room.info.leagueTag.empty();
	use.savedGame = !st.hostSave.name.empty() || !st.room.info.saveName.empty() || NetMultiplayerSaveLoading();
	use.changingHost = st.changingHost;
	use.rejoining = NetRejoinLoading();
	if (!RoomMemoryApplies(use)) {
		StopRestore(st);
		g_memory.flow = RoomMemoryFlow();
		return;
	}
	const bool colors = !TeamColorsOn(st, g);
	const uint32_t now = GetTickCount();
	if (g_memory.seats.On() && !st.setupApply.on) {
		for (const RoomSeatMove &m : g_memory.seats.Step(g, now)) Move(st, m, colors);
	}
	RoomMemoryInput in;
	in.current = CurrentMemory(st, g);
	in.busy = g.busy || g.picker;
	in.manualSetup = g_memory.handedOff || (st.setupApply.on && !st.setupApply.memory);
	in.ready = g.online && LocalReady(g);
	in.restoring = st.setupApply.on || g_memory.seats.On();
	in.now = now;
	g_memory.handedOff = false;
	const RoomMemoryEntry *saved = g_memory.store.Find(in.current.map);
	const RoomMemoryAction action = g_memory.flow.Step(in, saved);
	if (action == RoomMemoryAction::Restore) StartRestore(st, *saved);
	else if (action == RoomMemoryAction::Save) SaveMemory(in.current);
	if (st.memoryApplying && !g_memory.flow.Restoring()) {
		StopRestore(st);
		st.memoryOpenLimit = 0;
		LogI("room", "map memory: \"%s\" in the room", g_memory.wanted.map.c_str());
	}
}

void CloseRoomMemory(State &st)
{
	RoomMemoryEntry last;
	if (g_memory.flow.Close(last)) SaveMemory(last);
	StopRestore(st);
	g_memory.handedOff = false;
}

void HandOffRoomMemory(State &st)
{
	StopRestore(st);
	g_memory.flow = RoomMemoryFlow();
	g_memory.handedOff = true;
}
