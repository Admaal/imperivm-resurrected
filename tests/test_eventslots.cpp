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

namespace {
// The game: its search goes through ours, and reading a file searches for it first.
struct FakeGame {
	bool stored = false, readable = true;
	int reads = 0, dummy = 0;
	void *Search(const char *name)
	{
		return FindGameStartScript(name, [this](const char *) { return stored ? static_cast<void *>(&dummy) : nullptr; }, [this](const char *n) { return Read(n); });
	}
	bool Read(const char *name)
	{
		if (++reads > 5) return false;
		if (Search(name)) return true;
		stored = readable;
		return readable;
	}
};
const char kPersia[] = "mods/persia/events/OnGameStart.vs";
}

static void AMissingScriptIsReadOnce()
{
	FakeGame game;
	CHECK(game.Search(kPersia) != nullptr);
	CHECK_EQ(game.reads, 1);
	CHECK(game.Search(kPersia) != nullptr);
	CHECK_EQ(game.reads, 1);
}

static void OneThatCannotBeReadIsNotTriedForever()
{
	FakeGame game;
	game.readable = false;
	CHECK(game.Search(kPersia) == nullptr);
	CHECK_EQ(game.reads, 1);
	CHECK(game.Search(kPersia) == nullptr);
	CHECK_EQ(game.reads, 2);
}

static void TheStartOfAMatchReadsItOnce()
{
	FakeGame game;
	{
		ReadingScript reading;
		CHECK(game.Read(kPersia));
	}
	CHECK_EQ(game.reads, 1);
	CHECK(game.Search(kPersia) != nullptr);
}

int main()
{
	OnlyTheSlotsOfTheObjectAreSaved();
	TheMapGetsRoomForTheEvent();
	OnlyTheEventsScriptsAreReadWhenAsked();
	AMissingScriptIsReadOnce();
	OneThatCannotBeReadIsNotTriedForever();
	TheStartOfAMatchReadsItOnce();
	return test::Summary("eventslots");
}
