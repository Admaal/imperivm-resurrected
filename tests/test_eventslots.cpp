// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "check.h"
#include "game/eventslots.h"

static void OnlyTheSlotsOfTheObjectAreSaved()
{
	CHECK(ScriptSlotIsSaved(11, 0));
	CHECK(ScriptSlotIsSaved(11, 10));
	CHECK(!ScriptSlotIsSaved(11, 11));
	CHECK(!ScriptSlotIsSaved(11, kGameStartSlot));
}

static void TheMapGetsRoomForTheEvent()
{
	const int slots = ScriptSlotsFor(11, kGameStartSlot);
	CHECK_EQ(slots, 21);
	CHECK(ScriptSlotIsSaved(slots, kGameStartSlot));
	CHECK_EQ(ScriptSlotsFor(slots, kGameStartSlot), slots);
	CHECK_EQ(ScriptSlotsFor(40, kGameStartSlot), 40);
}

static void OnlyTheEventsScriptsAreReadWhenAsked()
{
	CHECK(IsGameStartScript("mods/persia/events/OnGameStart.vs"));
	CHECK(IsGameStartScript("imperivm-resurrected/events/OnGameStart.vs"));
	CHECK(!IsGameStartScript("data/GameScripts/5 Alternative.vs"));
	CHECK(!IsGameStartScript("mods/persia/events/OnObjectKill.vs"));
	CHECK(!IsGameStartScript("mods/persia/data/mod/OnGameStart.vs"));
	CHECK(!IsGameStartScript("events/OnGameStart.vs"));
	CHECK(!IsGameStartScript(""));
}

int main()
{
	OnlyTheSlotsOfTheObjectAreSaved();
	TheMapGetsRoomForTheEvent();
	OnlyTheEventsScriptsAreReadWhenAsked();
	return test::Summary("eventslots");
}
