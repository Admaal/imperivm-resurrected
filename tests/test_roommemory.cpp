// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "check.h"

#include "game/roommemory.h"

namespace {
const uint32_t kNoCustom[kMemorySeats] = {};

GameRoomSnapshot Room(const std::string &scenario)
{
	GameRoomSnapshot g;
	g.active = g.host = true;
	g.scenario = scenario;
	g.teamChoices = 5;
	g.localSlot = 0;
	g.bonuses = {{"None", ""}, {"Gold", ""}, {"Food", ""}};
	for (int i = 0; i < 8; i++) {
		GameRoomSlot &s = g.slots[i];
		s.raceNames = {"Random", "Gaul", "Iberia", "Rome"};
		s.nameItems = {"Easy", "Hard"};
		s.team = 0;
		s.color = i;
	}
	g.slots[0].used = g.slots[0].local = true;
	g.slots[0].type = 3;
	return g;
}

void SetAi(GameRoomSnapshot &g, int slot, int ai, int race, int team, int color)
{
	GameRoomSlot &s = g.slots[slot];
	s.used = true;
	s.type = 1;
	s.nameSel = ai;
	s.race = race;
	s.team = team;
	s.color = color;
}

// The room taking the moves, as the game does.
void Take(GameRoomSnapshot &g, const std::vector<RoomSeatMove> &moves, uint32_t custom[8])
{
	for (const RoomSeatMove &m : moves) {
		GameRoomSlot &s = g.slots[m.slot];
		const int v = static_cast<int>(m.value);
		switch (m.kind) {
		case RoomSeatMove::Swap:
			std::swap(g.slots[m.slot], g.slots[v]);
			g.localSlot = v;
			break;
		case RoomSeatMove::Type:
			s.type = v;
			s.used = v == 1;
			s.nameSel = s.race = s.team = s.bonus = 0;
			break;
		case RoomSeatMove::Ai: s.nameSel = v; break;
		case RoomSeatMove::Race: s.race = v; break;
		case RoomSeatMove::Team: s.team = v; break;
		case RoomSeatMove::Bonus: s.bonus = v; break;
		case RoomSeatMove::Custom: custom[m.slot] = m.value; break;
		case RoomSeatMove::Color: {
			int c = v;
			for (bool taken = true; taken;) {
				taken = false;
				for (int i = 0; i < 8; i++) taken = taken || (i != m.slot && g.slots[i].used && g.slots[i].color == c);
				if (taken) c = (c + 1) % 12;
			}
			s.color = c;
			break;
		}
		}
	}
}

int Restore(GameRoomSnapshot &g, const RoomMemoryEntry &e, uint32_t custom[8], int limit = 0)
{
	RoomSeatRestore r;
	r.Start(e, limit);
	CHECK(r.On());
	int moves = 0;
	for (uint32_t now = 1000; r.On() && now < 60000; now += 100) {
		const std::vector<RoomSeatMove> m = r.Step(g, now);
		moves += static_cast<int>(m.size());
		Take(g, m, custom);
	}
	CHECK(!r.On());
	return moves;
}

RoomMemoryEntry Entry(const std::string &map, int team)
{
	RoomMemoryEntry e;
	e.map = map;
	e.localSeat = 0;
	e.seats[0].type = 0;
	e.seats[0].team = team;
	return e;
}

RoomMemoryInput In(const RoomMemoryEntry &e, uint32_t now)
{
	RoomMemoryInput in;
	in.current = e;
	in.now = now;
	return in;
}

// Steps every 100 ms from `from` up to `to`; the actions seen, in order.
std::vector<RoomMemoryAction> Run(RoomMemoryFlow &f, RoomMemoryInput in, uint32_t from, uint32_t to, const RoomMemoryEntry *saved)
{
	std::vector<RoomMemoryAction> out;
	for (uint32_t t = from; t <= to; t += 100) {
		in.now = t;
		const RoomMemoryAction a = f.Step(in, saved);
		if (a != RoomMemoryAction::None) out.push_back(a);
	}
	return out;
}
bool Only(const std::vector<RoomMemoryAction> &v, RoomMemoryAction a) { return v.size() == 1 && v[0] == a; }
}

static void EachMapKeepsItsOwn()
{
	GameRoomSnapshot a = Room("Scenarios\\Sars.bfhp"), b = Room("Scenarios/Muro");
	SetAi(a, 1, 1, 2, 2, 7);
	SetAi(a, 3, 0, 3, 1, 5);
	a.slots[2].type = 2;
	a.slots[0].team = 1;
	a.slots[0].race = 1;
	a.slots[1].bonus = 2;
	uint32_t custom[8] = {0, 0x123456};
	RoomMemoryStore store;
	RoomMemoryEntry ea = RoomMemoryCapture(a, custom, true);
	ea.setup = "{\"name\":\"x \xc3\xb1\"}";
	ea.modOptions["season"] = 2;
	store.Put(ea);
	store.Put(RoomMemoryCapture(b, kNoCustom, true));
	RoomMemoryStore read;
	CHECK(read.Parse(store.Dump()));
	CHECK_EQ(static_cast<int>(read.Size()), 2);
	const RoomMemoryEntry *back = read.Find(RoomMemoryMapKey(Room("scenarios/sars")));
	CHECK(back != nullptr);
	if (!back) return;
	CHECK(*back == ea);
	CHECK(!(*back == *read.Find(RoomMemoryMapKey(b))));
	GameRoomSnapshot now = Room("Scenarios/Sars");
	uint32_t shown[8] = {};
	Restore(now, *back, shown);
	RoomMemoryEntry again = RoomMemoryCapture(now, shown, true);
	again.setup = ea.setup;
	again.modOptions = ea.modOptions;
	CHECK(again == ea);
	CHECK_EQ(now.slots[1].type, 1);
	CHECK_EQ(now.slots[1].team, 2);
	CHECK_EQ(now.slots[1].race, 2);
	CHECK_EQ(now.slots[1].nameSel, 1);
	CHECK_EQ(now.slots[1].color, 7);
	CHECK_EQ(now.slots[1].bonus, 2);
	CHECK_EQ(shown[1], 0x123456u);
	CHECK_EQ(now.slots[2].type, 2);
	CHECK_EQ(now.slots[0].race, 1);
	// Already as it was: nothing to do.
	CHECK_EQ(Restore(now, *back, shown), 1);
}

static void KeysTellMapsApart()
{
	GameRoomSnapshot r = Room("");
	CHECK_EQ(RoomMemoryMapKey(r), std::string());
	r.randomMap = true;
	GameRoomOption type;
	type.id = 0x1000;
	type.items = {"Predefined", "Random map: Continent", "Random map: Islands"};
	type.sel = 1;
	r.options = {type};
	const std::string continent = RoomMemoryMapKey(r);
	r.options[0].sel = 2;
	const std::string islands = RoomMemoryMapKey(r);
	CHECK(!continent.empty() && !islands.empty() && continent != islands);
	r.options[0].keys = {"", "continent", "islands"};
	const std::string keyed = RoomMemoryMapKey(r);
	r.options[0].items[2] = "Mapa aleatorio: Islas";
	CHECK_EQ(RoomMemoryMapKey(r), keyed);
	GameRoomSnapshot alone = Room("Scenarios/Sars"), online = alone;
	online.online = true;
	CHECK(RoomMemoryMapKey(alone) != RoomMemoryMapKey(online));
}

static void StoreForgetsTheOldest()
{
	RoomMemoryStore s;
	for (size_t i = 0; i <= RoomMemoryStore::kMax; i++) s.Put(Entry("m" + std::to_string(i), 1));
	CHECK_EQ(static_cast<int>(s.Size()), static_cast<int>(RoomMemoryStore::kMax));
	CHECK(s.Find("m0") == nullptr);
	CHECK(s.Find("m1") != nullptr);
	s.Put(Entry("m1", 3));
	CHECK_EQ(static_cast<int>(s.Size()), static_cast<int>(RoomMemoryStore::kMax));
	CHECK(s.Find("m1") && s.Find("m1")->seats[0].team == 3);
}

static void MapChangeDoesNotOverwrite()
{
	RoomMemoryFlow f;
	const RoomMemoryEntry savedA = Entry("a", 1), savedB = Entry("b", 2), resetB = Entry("b", 0);
	CHECK(Run(f, In(savedA, 0), 100, 3000, &savedA).empty());
	// The game's own seats of the new map: put back what was left, never saved over it.
	CHECK(Only(Run(f, In(resetB, 0), 3100, 3800, &savedB), RoomMemoryAction::Restore));
	CHECK(f.Restoring());
	RoomMemoryInput half = In(resetB, 0);
	half.restoring = true;
	CHECK(Run(f, half, 3900, 8000, &savedB).empty());
	CHECK(Run(f, In(savedB, 0), 8100, 11000, &savedB).empty());
	CHECK(!f.Restoring());
	// And now what the player changes is saved, once.
	CHECK(Only(Run(f, In(Entry("b", 4), 0), 11100, 14000, &savedB), RoomMemoryAction::Save));
}

static void NothingWhileTheRoomMoves()
{
	RoomMemoryFlow f;
	const RoomMemoryEntry saved = Entry("a", 1);
	RoomMemoryInput in = In(Entry("a", 0), 0);
	in.busy = true;
	CHECK(Run(f, in, 100, 5000, &saved).empty());
	in.busy = false;
	CHECK(Run(f, in, 5100, 5500, &saved).empty());
	CHECK(Only(Run(f, in, 5600, 6500, &saved), RoomMemoryAction::Restore));
	RoomMemoryFlow none;
	CHECK(Run(none, In(RoomMemoryEntry(), 0), 100, 5000, nullptr).empty());
}

static void NewMapIsSavedAsItIs()
{
	RoomMemoryFlow f;
	CHECK(Only(Run(f, In(Entry("new", 2), 0), 100, 4000, nullptr), RoomMemoryAction::Save));
}

static void WhatIsMissingDoesNotSpoilTheMemory()
{
	RoomMemoryFlow f;
	const RoomMemoryEntry saved = Entry("a", 1), got = Entry("a", 0);
	CHECK(Only(Run(f, In(got, 0), 100, 1000, &saved), RoomMemoryAction::Restore));
	CHECK(Run(f, In(got, 0), 1100, 6000, &saved).empty());
}

static void LastChangeIsSavedOnClose()
{
	RoomMemoryFlow f;
	const RoomMemoryEntry saved = Entry("a", 1);
	RoomMemoryEntry out;
	Run(f, In(saved, 0), 100, 3000, &saved);
	CHECK(!f.Close(out));
	Run(f, In(saved, 0), 3100, 6000, &saved);
	f.Step(In(Entry("a", 3), 6100), &saved);
	CHECK(f.Close(out));
	CHECK_EQ(out.seats[0].team, 3);
	CHECK(!f.Close(out));
	// Closed before the memory was back: what the game had put is not kept.
	Run(f, In(Entry("a", 0), 0), 7000, 7300, &saved);
	CHECK(!f.Close(out));
}

static void ManualSetupWins()
{
	RoomMemoryFlow f;
	const RoomMemoryEntry saved = Entry("a", 1), chosen = Entry("a", 4);
	RoomMemoryInput in = In(chosen, 0);
	in.manualSetup = true;
	CHECK(Run(f, in, 100, 3000, &saved).empty());
	CHECK(Only(Run(f, In(chosen, 0), 3100, 6000, &saved), RoomMemoryAction::Save));
	// Also over a memory being put back.
	RoomMemoryFlow g;
	CHECK(Only(Run(g, In(Entry("a", 0), 0), 100, 1000, &saved), RoomMemoryAction::Restore));
	CHECK(Run(g, in, 1100, 3000, &saved).empty());
	CHECK(!g.Restoring());
	CHECK(Only(Run(g, In(chosen, 0), 3100, 6000, &saved), RoomMemoryAction::Save));
}

static void ReadyRoomIsLeftAlone()
{
	RoomMemoryFlow f;
	const RoomMemoryEntry saved = Entry("a", 1);
	RoomMemoryInput in = In(Entry("a", 0), 0);
	in.ready = true;
	CHECK(Run(f, in, 100, 4000, &saved).empty());
	CHECK(!f.Restoring());
}

static void GuestSeatIsLeftAlone()
{
	GameRoomSnapshot a = Room("m");
	SetAi(a, 1, 1, 2, 2, 7);
	SetAi(a, 2, 1, 2, 2, 8);
	const RoomMemoryEntry e = RoomMemoryCapture(a, kNoCustom, true);
	GameRoomSnapshot now = Room("m");
	GameRoomSlot &guest = now.slots[1];
	guest.used = true;
	guest.type = 3;
	guest.team = 3;
	now.slots[2].joining = true;
	RoomSeatRestore r;
	r.Start(e, 0);
	uint32_t custom[8] = {};
	for (uint32_t t = 1000; r.On() && t < 60000; t += 100) {
		const std::vector<RoomSeatMove> m = r.Step(now, t);
		for (const RoomSeatMove &x : m) CHECK(x.slot != 1 && x.slot != 2);
		Take(now, m, custom);
	}
	CHECK_EQ(now.slots[1].type, 3);
	CHECK_EQ(now.slots[1].team, 3);
	// A guest's seat is remembered as an open one, whatever they chose.
	const RoomMemoryEntry g = RoomMemoryCapture(now, kNoCustom, true);
	CHECK_EQ(g.seats[1].type, 0);
	CHECK_EQ(g.seats[1].team, -1);
}

static void OwnSeatComesBack()
{
	GameRoomSnapshot a = Room("m");
	std::swap(a.slots[0], a.slots[4]);
	a.localSlot = 4;
	a.slots[4].team = 2;
	SetAi(a, 0, 1, 1, 1, 9);
	const RoomMemoryEntry e = RoomMemoryCapture(a, kNoCustom, true);
	GameRoomSnapshot now = Room("m");
	SetAi(now, 4, 0, 0, 0, 3);
	uint32_t custom[8] = {};
	Restore(now, e, custom);
	CHECK_EQ(now.localSlot, 4);
	CHECK(now.slots[4].local);
	CHECK_EQ(now.slots[4].team, 2);
	CHECK_EQ(now.slots[0].type, 1);
	CHECK_EQ(now.slots[0].team, 1);
	// Taken by a guest: the player keeps the seat they have, with their own choices.
	GameRoomSnapshot full = Room("m");
	full.slots[4].used = true;
	full.slots[4].type = 3;
	Restore(full, e, custom);
	CHECK_EQ(full.localSlot, 0);
	CHECK_EQ(full.slots[0].team, 2);
}

static void MapLimitsWin()
{
	GameRoomSnapshot a = Room("m");
	for (int i = 1; i < 5; i++) SetAi(a, i, 1, 2, 2, 5 + i);
	const RoomMemoryEntry e = RoomMemoryCapture(a, kNoCustom, true);
	GameRoomSnapshot now = Room("m");
	now.slots[1].fixedRace = 3;
	now.slots[1].race = 3;
	now.slots[2].aiAllowed = false;
	now.slots[3].exists = false;
	now.slots[4].exists = false;
	now.slots[4].scenario = true;
	RoomSeatRestore r;
	r.Start(e, 0);
	uint32_t custom[8] = {};
	for (uint32_t t = 1000; r.On() && t < 60000; t += 100) {
		const std::vector<RoomSeatMove> m = r.Step(now, t);
		for (const RoomSeatMove &x : m) CHECK(x.slot < 2 && !(x.slot == 1 && x.kind == RoomSeatMove::Race));
		Take(now, m, custom);
	}
	CHECK_EQ(now.slots[1].type, 1);
	CHECK_EQ(now.slots[1].team, 2);
}

static void OpenSeatsKeepTheRoomLimit()
{
	const RoomMemoryEntry e = RoomMemoryCapture(Room("m"), kNoCustom, true);
	GameRoomSnapshot now = Room("m");
	for (int i = 2; i < 8; i++) now.slots[i].type = 2;
	uint32_t custom[8] = {};
	Restore(now, e, custom, 2);
	CHECK_EQ(now.slots[1].type, 0);
	for (int i = 2; i < 8; i++) CHECK_EQ(now.slots[i].type, 2);
}

static void MissingChoiceIsSkipped()
{
	GameRoomSnapshot a = Room("m");
	SetAi(a, 1, 1, 2, 2, 7);
	RoomMemoryEntry e = RoomMemoryCapture(a, kNoCustom, true);
	e.seats[1].race = "Carthage of a mod";
	e.seats[1].ai = "Gone";
	e.seats[1].bonus = "Gone";
	GameRoomSnapshot now = Room("m");
	uint32_t custom[8] = {};
	Restore(now, e, custom);
	CHECK_EQ(now.slots[1].type, 1);
	CHECK_EQ(now.slots[1].team, 2);
	CHECK_EQ(now.slots[1].race, 0);
	CHECK_EQ(now.slots[1].nameSel, 0);
}

static void SwappedColoursSettle()
{
	GameRoomSnapshot a = Room("m");
	SetAi(a, 1, 0, 0, 0, 3);
	SetAi(a, 2, 0, 0, 0, 4);
	const RoomMemoryEntry e = RoomMemoryCapture(a, kNoCustom, true);
	std::swap(a.slots[1].color, a.slots[2].color);
	uint32_t custom[8] = {};
	Restore(a, e, custom);
	CHECK_EQ(a.slots[1].color, 3);
	CHECK_EQ(a.slots[2].color, 4);
	// The team colours give them: neither kept nor touched.
	CHECK_EQ(RoomMemoryCapture(a, kNoCustom, false).seats[1].color, -1);
}

static void StubbornRoomIsLeft()
{
	GameRoomSnapshot a = Room("m");
	SetAi(a, 1, 1, 2, 2, 7);
	const RoomMemoryEntry e = RoomMemoryCapture(a, kNoCustom, true);
	const GameRoomSnapshot deaf = Room("m");
	RoomSeatRestore r;
	r.Start(e, 0);
	int moves = 0;
	uint32_t t = 1000;
	for (; r.On() && t < 60000; t += 100) moves += static_cast<int>(r.Step(deaf, t).size());
	CHECK(!r.On());
	CHECK(moves > 0 && moves < 10);
	GameRoomSnapshot busy = Room("m");
	busy.busy = true;
	r.Start(e, 0);
	for (t = 1000; r.On() && t < 60000; t += 100) CHECK(r.Step(busy, t).empty());
	CHECK(!r.On());
}

static void DamagedFileIsIgnored()
{
	RoomMemoryStore s;
	for (const char *text : {"", "{", "[]", "{\"rooms\":5}", "null"}) {
		s.Put(Entry("a", 1));
		CHECK(!s.Parse(text));
		CHECK_EQ(static_cast<int>(s.Size()), 0);
	}
	// One bad room does not take the others with it, and its numbers are not trusted.
	CHECK(s.Parse("{\"rooms\":[7,{\"map\":\"\"},{\"map\":\"ok\",\"local\":99,\"seats\":[4,{\"type\":77,\"team\":-5,\"color\":400}]}]}"));
	CHECK_EQ(static_cast<int>(s.Size()), 1);
	const RoomMemoryEntry *e = s.Find("ok");
	CHECK(e != nullptr);
	if (!e) return;
	CHECK_EQ(e->localSeat, -1);
	CHECK_EQ(e->seats[1].type, -1);
	CHECK_EQ(e->seats[1].team, -1);
	CHECK_EQ(e->seats[1].color, -1);
}

static void OnlyTheHostOfANormalRoom()
{
	RoomMemoryUse ok;
	ok.active = ok.host = true;
	CHECK(RoomMemoryApplies(ok));
	for (bool RoomMemoryUse::*field : {&RoomMemoryUse::active, &RoomMemoryUse::host}) {
		RoomMemoryUse u = ok;
		u.*field = false;
		CHECK(!RoomMemoryApplies(u));
	}
	for (bool RoomMemoryUse::*field : {&RoomMemoryUse::league, &RoomMemoryUse::savedGame, &RoomMemoryUse::changingHost, &RoomMemoryUse::rejoining}) {
		RoomMemoryUse u = ok;
		u.*field = true;
		CHECK(!RoomMemoryApplies(u));
	}
}

int main()
{
	EachMapKeepsItsOwn();
	KeysTellMapsApart();
	StoreForgetsTheOldest();
	MapChangeDoesNotOverwrite();
	NothingWhileTheRoomMoves();
	NewMapIsSavedAsItIs();
	WhatIsMissingDoesNotSpoilTheMemory();
	LastChangeIsSavedOnClose();
	ManualSetupWins();
	ReadyRoomIsLeftAlone();
	GuestSeatIsLeftAlone();
	OwnSeatComesBack();
	MapLimitsWin();
	OpenSeatsKeepTheRoomLimit();
	MissingChoiceIsSkipped();
	SwappedColoursSettle();
	StubbornRoomIsLeft();
	DamagedFileIsIgnored();
	OnlyTheHostOfANormalRoom();
	return test::Summary("roommemory");
}
