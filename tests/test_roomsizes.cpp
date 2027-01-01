// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "check.h"

#include "core/midmap.h"
#include "game/gameroom.h"
#include "game/roomsizes.h"

static const unsigned kOther = kRuleCheats | kRuleLockDiplomacy;

static GameRoomOption Sizes(int sel, std::vector<char> disabled = {0, 0, 0})
{
	GameRoomOption o;
	o.id = kMapSizeOption;
	o.items = {"Pequeño", "Normal", "Grande"};
	o.keys = {"small", "medium", "large"};
	o.itemDisabled = disabled;
	o.sel = sel;
	return o;
}

static void SizeListHasMedium()
{
	const RoomSizes normal = RoomSizesShown(Sizes(1), kOther, true, "Mediano");
	CHECK(normal.items == (std::vector<std::string>{"Pequeño", "Normal", "Mediano", "Grande"}));
	CHECK_EQ(normal.sel, 1);
	CHECK_EQ(RoomSizesShown(Sizes(0), kRuleMidMap, true, "Mediano").sel, 0);
	CHECK_EQ(RoomSizesShown(Sizes(1), kRuleMidMap, true, "Mediano").sel, 1);
	CHECK_EQ(RoomSizesShown(Sizes(2), kOther | kRuleMidMap, true, "Mediano").sel, 2);
	CHECK_EQ(RoomSizesShown(Sizes(2), kOther, true, "Mediano").sel, 3);
	CHECK_EQ(RoomSizesShown(Sizes(-1), kRuleMidMap, true, "Mediano").sel, -1);
}

static void PickingASize()
{
	struct Case {
		int shown, index;
		bool reduced;
	};
	for (const Case &c : {Case{0, 0, false}, Case{1, 1, false}, Case{2, 2, true}, Case{3, 2, false}}) {
		for (unsigned before : {kOther, kOther | kRuleMidMap}) {
			for (int sel : {0, 1, 2}) {
				const RoomSizePick p = RoomSizePicked(Sizes(sel), before, true, c.shown);
				CHECK_EQ(p.index, c.index);
				CHECK_EQ(p.rules, c.reduced ? kOther | kRuleMidMap : kOther);
				// What is chosen is what the list shows afterwards.
				CHECK_EQ(RoomSizesShown(Sizes(p.index), p.rules, true, "Mediano").sel, c.shown);
			}
		}
	}
	CHECK_EQ(RoomSizePicked(Sizes(1), kOther, true, 4).index, -1);
	CHECK_EQ(RoomSizePicked(Sizes(1), kOther, true, -1).index, -1);
}

static void MediumNeedsLarge()
{
	CHECK(RoomSizesShown(Sizes(0, {0, 0, 1}), 0, true, "Mediano").disabled == (std::vector<char>{0, 0, 1, 1}));
	CHECK(RoomSizesShown(Sizes(2, {1, 0, 0}), 0, true, "Mediano").disabled == (std::vector<char>{1, 0, 0, 0}));
	// A type of map whose sizes can't be read has none marked.
	CHECK(RoomSizesShown(Sizes(1, {}), 0, true, "Mediano").disabled.empty());
}

// A league's room, a scenario, or a list whose sizes are not known: the game's, and choosing keeps the rules.
static void OnlyWhereItCanBe()
{
	const RoomSizes locked = RoomSizesShown(Sizes(2), 0, false, "Mediano");
	CHECK(locked.items == Sizes(2).items);
	CHECK_EQ(locked.sel, 2);
	CHECK_EQ(RoomSizePicked(Sizes(0), kOther, false, 2).index, 2);
	CHECK_EQ(RoomSizePicked(Sizes(0), kOther | kRuleMidMap, false, 2).rules, kOther | kRuleMidMap);
	GameRoomOption unknown = Sizes(2);
	unknown.keys = {"", "", ""};
	CHECK_EQ(RoomSizesShown(unknown, 0, true, "Mediano").items.size(), 3u);
	CHECK_EQ(RoomSizePicked(unknown, kOther, true, 2).index, 2);
}

// The closed list says what was chosen in it, not the game's size behind it.
static void ChosenIsWhatItSays()
{
	const char *const names[] = {"Pequeño", "Normal", "Mediano", "Grande"};
	for (int shown = 0; shown < 4; shown++) {
		const RoomSizePick p = RoomSizePicked(Sizes(0), kOther, true, shown);
		CHECK_EQ(RoomSizeChosen(Sizes(p.index), p.rules, true, "Mediano"), std::string(names[shown]));
	}
	CHECK_EQ(RoomSizeChosen(Sizes(2), kRuleMidMap, false, "Mediano"), std::string("Grande"));
	CHECK_EQ(RoomSizeChosen(Sizes(-1), 0, true, "Mediano"), std::string());
}

int main()
{
	ChosenIsWhatItSays();
	SizeListHasMedium();
	PickingASize();
	MediumNeedsLarge();
	OnlyWhereItCanBe();
	return test::Summary("roomsizes");
}
