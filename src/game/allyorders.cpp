// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "game/allyorders.h"
#include "game/chatlog.h"

namespace {
const int kPlayers = 16;
}

std::string AllyOrderKey(int player, const char *field) { return "AllyOrder" + std::to_string(player) + field; }

std::vector<AllyOrderVar> AllyOrderVars(int player, int ping, int x, int y, int count)
{
	const int kind = ping == kPingAttack ? 1 : ping == kPingDefend ? 2 : 0;
	if (!kind || player < 1 || player > kPlayers) return {};
	return {{AllyOrderKey(player, "Kind"), kind}, {AllyOrderKey(player, "X"), x}, {AllyOrderKey(player, "Y"), y}, {AllyOrderKey(player, "Count"), count + 1}};
}

const char *AllyReplyPhrase(int reply)
{
	switch (reply) {
	case kReplyGoing: return "On my way with %s men";
	case kReplyHome: return "I can't: I am under attack";
	case kReplyNobody: return "I can't: I have no free armies";
	case kReplyTooMany: return "I can't: they are too many";
	default: return nullptr;
	}
}

bool AllyReplyShown(int local, int to, unsigned localEnemies, bool watching)
{
	if (local < 0 || local >= kPlayers || to < 0 || to >= kPlayers) return false;
	return watching || local == to || !(localEnemies & (1u << to));
}
