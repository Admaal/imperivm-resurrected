// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#pragma once
#include <string>
#include <vector>

// The marks "attack here" and "defend here" as orders for the computer players of the same side. The last one of each player is kept in the
// variables of the mods, which the scripts of the AI read (Mod_GetInt), are saved with the match and go to who rejoins. It has to be the same on
// every computer, whoever the line is shown to: nothing here depends on the local player, except what shows a reply.
struct AllyOrderVar {
	std::string key;
	int value = 0;
};
// "AllyOrder<player><field>", with the player from 1 as in the scripts. Fields: Count (one more with each order), Kind (1 attack, 2 defend), X and Y.
std::string AllyOrderKey(int player, const char *field);
// What to store for a mark of type `ping` (ChatPingType) at a point of the map; nothing when it is not an order. count: the player's Count so far.
std::vector<AllyOrderVar> AllyOrderVars(int player, int ping, int x, int y, int count);

// What a computer player answers, as the scripts number it (Mod_AllyReply).
enum AllyReply { kReplyGoing = 1, kReplyHome, kReplyNobody, kReplyTooMany, kReplyKinds };
// In English, to be translated, with %s for the figure if it has one; nullptr if there is no such reply.
const char *AllyReplyPhrase(int reply);
// Whether this computer shows a reply to player `to` (from 0): its local player is that one or on their side, or is only watching.
bool AllyReplyShown(int local, int to, unsigned localEnemies, bool watching);
