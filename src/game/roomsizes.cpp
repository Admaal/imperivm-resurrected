// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "game/roomsizes.h"

#include "core/midmap.h"
#include "game/gameroom.h"

namespace {
// The game's large size in its list, and the place of the medium one in the room's: just before it. -1 without one.
int LargeOf(const GameRoomOption &size, bool canBeMedium)
{
	for (size_t i = 0; canBeMedium && size.id == kMapSizeOption && i < size.keys.size() && i < size.items.size(); i++) {
		if (size.keys[i] == "large") return static_cast<int>(i);
	}
	return -1;
}
}

RoomSizes RoomSizesShown(const GameRoomOption &size, unsigned rules, bool canBeMedium, const std::string &medium)
{
	RoomSizes out = {size.items, size.itemDisabled, size.sel};
	const int large = LargeOf(size, canBeMedium);
	if (large < 0) return out;
	out.items.insert(out.items.begin() + large, medium);
	if (large < static_cast<int>(out.disabled.size())) out.disabled.insert(out.disabled.begin() + large, size.itemDisabled[static_cast<size_t>(large)]);
	if (size.sel > large || (size.sel == large && !(rules & kRuleMidMap))) out.sel++;
	return out;
}

RoomSizePick RoomSizePicked(const GameRoomOption &size, unsigned rules, bool canBeMedium, int shown)
{
	const int large = LargeOf(size, canBeMedium), count = static_cast<int>(size.items.size()) + (large >= 0 ? 1 : 0);
	if (shown < 0 || shown >= count) return {-1, rules};
	if (large < 0) return {shown, rules};
	return {shown > large ? shown - 1 : shown, shown == large ? rules | kRuleMidMap : rules & ~kRuleMidMap};
}

std::string RoomSizeChosen(const GameRoomOption &size, unsigned rules, bool canBeMedium, const std::string &medium)
{
	const RoomSizes shown = RoomSizesShown(size, rules, canBeMedium, medium);
	return shown.sel >= 0 && shown.sel < static_cast<int>(shown.items.size()) ? shown.items[static_cast<size_t>(shown.sel)] : std::string();
}
