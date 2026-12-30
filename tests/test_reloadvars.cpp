// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "check.h"

#include "net/reloadvars.h"

// An order to the AI (AllyOrder1Kind) was lost when a player came back: the game was loaded again without the variables of the mods, and the AI
// took it for a new order to nowhere.
static void TheVariablesComeWithTheGame()
{
	const std::string head(24, 'h'), settings = "settings", variables = "{\"AllyOrder1Count\":3,\"AllyOrder1Kind\":2,\"AllyOrder1X\":9326}";
	const std::string came = ReloadVariables(head + settings + variables, head.size(), settings.size());
	CHECK_EQ(came, variables);
	Json kept;
	CHECK(ReloadVariablesRead(came, kept));
	CHECK_EQ(static_cast<int>(kept.GetNumber("AllyOrder1Count", 0)), 3);
	CHECK_EQ(static_cast<int>(kept.GetNumber("AllyOrder1Kind", 0)), 2);
	CHECK_EQ(static_cast<int>(kept.GetNumber("AllyOrder1X", 0)), 9326);
}

static void NoneOrUnreadable()
{
	const std::string head(24, 'h');
	CHECK_EQ(ReloadVariables(head + "settings", head.size(), 8), std::string());
	// Shorter than it says.
	CHECK_EQ(ReloadVariables(head, head.size(), 8), std::string());
	CHECK_EQ(ReloadVariables("", head.size(), 8), std::string());
	for (const char *bad : {"", "{\"a\":", "[1]", "7"}) {
		Json kept;
		CHECK(!ReloadVariablesRead(bad, kept));
	}
}

int main()
{
	TheVariablesComeWithTheGame();
	NoneOrUnreadable();
	return test::Summary("reloadvars");
}
