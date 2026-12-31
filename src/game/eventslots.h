// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#pragma once
#include <string>

// The scripts of the OnGameStart event run on the map, in a slot past the ones the game gave it. A save only keeps as scripts the threads under
// the map's own number of slots (MaxScripts, 11): any other goes in as the address it had in memory, and the game closes when a loaded match
// runs it.
constexpr int kGameStartSlot = 20;

// Whether a save keeps the script in `slot` of an object with that many slots.
inline bool ScriptSlotIsSaved(int slots, int slot)
{
	return slot < slots;
}

// The slots the object needs for that script.
inline int ScriptSlotsFor(int slots, int slot)
{
	return ScriptSlotIsSaved(slots, slot) ? slots : slot + 1;
}

// The game finds the script of a loaded thread by name among those already read, where the events' are not: they are read when it asks.
inline bool IsGameStartScript(const std::string &name)
{
	const std::string file = "/events/OnGameStart.vs", own = "imperivm-resurrected" + file;
	if (name == own) return true;
	return name.compare(0, 5, "mods/") == 0 && name.size() > 5 + file.size() && name.compare(name.size() - file.size(), file.size(), file) == 0;
}
