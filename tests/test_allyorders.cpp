// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "check.h"
#include "game/allyorders.h"
#include "game/chatlog.h"

#include <map>
#include <string>

namespace {
std::map<std::string, int> g_vars;

int Get(const std::string &key)
{
	const auto it = g_vars.find(key);
	return it == g_vars.end() ? 0 : it->second;
}

void Keep(int player, int ping, int x, int y)
{
	for (const AllyOrderVar &v : AllyOrderVars(player, ping, x, y, Get(AllyOrderKey(player, "Count")))) g_vars[v.key] = v.value;
}
}

static void OnlyAttackAndDefendAreOrders()
{
	g_vars.clear();
	for (const int ping : {-1, static_cast<int>(kPingHere), static_cast<int>(kPingRegroup), static_cast<int>(kPingTypes)}) Keep(3, ping, 10, 20);
	CHECK(g_vars.empty());
	Keep(3, kPingAttack, 10, 20);
	CHECK_EQ(Get("AllyOrder3Kind"), 1);
	Keep(3, kPingDefend, 10, 20);
	CHECK_EQ(Get("AllyOrder3Kind"), 2);
	// Players are 1 to 16, as in the scripts.
	CHECK(AllyOrderVars(0, kPingAttack, 1, 1, 0).empty());
	CHECK(AllyOrderVars(17, kPingAttack, 1, 1, 0).empty());
}

static void NewOrderReplacesTheLast()
{
	g_vars.clear();
	Keep(1, kPingAttack, 100, 200);
	Keep(2, kPingAttack, 5, 6);
	Keep(1, kPingDefend, 300, 400);
	CHECK_EQ(Get("AllyOrder1Kind"), 2);
	CHECK_EQ(Get("AllyOrder1X"), 300);
	CHECK_EQ(Get("AllyOrder1Y"), 400);
	CHECK_EQ(Get("AllyOrder1Count"), 2);
	CHECK_EQ(Get("AllyOrder2Kind"), 1);
	CHECK_EQ(Get("AllyOrder2X"), 5);
	CHECK_EQ(Get("AllyOrder2Count"), 1);
	// The same mark again is a new order too: whoever reads it decides what is the same.
	Keep(1, kPingDefend, 300, 400);
	CHECK_EQ(Get("AllyOrder1Count"), 3);
}

static void RepliesGoToTheSideOfWhoAsked()
{
	const unsigned enemies = (1u << 4) | (1u << 5);
	CHECK(AllyReplyShown(0, 0, enemies, false));
	CHECK(AllyReplyShown(1, 0, enemies, false));
	CHECK(!AllyReplyShown(1, 4, enemies, false));
	CHECK(AllyReplyShown(1, 4, enemies, true));
	CHECK(!AllyReplyShown(-1, 0, 0, false));
	CHECK(!AllyReplyShown(0, 16, 0, false));

	for (int r = kReplyGoing; r < kReplyKinds; r++) CHECK(AllyReplyPhrase(r) != nullptr);
	CHECK(AllyReplyPhrase(0) == nullptr);
	CHECK(AllyReplyPhrase(kReplyKinds) == nullptr);
}

int main()
{
	OnlyAttackAndDefendAreOrders();
	NewOrderReplacesTheLast();
	RepliesGoToTheSideOfWhoAsked();
	return test::Summary("allyorders");
}
