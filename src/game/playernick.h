// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#pragma once
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

// The names a room gives its players: the host names the AIs and every person names only themselves. An empty one is the usual name.
constexpr int kNickSlots = 8;
constexpr size_t kNickMaxChars = 24;
// The match's screens read a player's name into 64 bytes, with the mark of an AI that took over after it.
constexpr size_t kNickMaxBytes = 56;
using NickList = std::array<std::string, kNickSlots>;

// Without control, invisible or direction characters, nor spaces at the ends, cut at a whole character.
std::string NickClean(const std::string &text);

// The names of a room's slots in one line, and back. A damaged line gives no names at all.
std::string NickListEncode(const NickList &nicks);
bool NickListDecode(const std::string &text, NickList &nicks);

// What an AI is called: the name it was given, or else `prefix` and the number of its slot as the room counts them ("AI 6").
std::string AiNickOrNumber(const std::string &nick, const std::string &prefix, int slot);
// Whether a name is only that number, with the prefix of any language: the host's may not be this player's.
bool AiNickIsNumber(const std::string &nick, const std::vector<std::string> &prefixes, int slot);

struct NickSeat {
	bool host = false, local = false, ai = false;
	// The local player is ready, which locks the rows; and the room is of the league or of a tournament, where nobody has a nickname.
	bool ready = false, league = false;
};
bool NickEditable(const NickSeat &seat);

// What to show for a player the game calls `now` and called `original` when the match began: the nickname, with the mark the game adds
// when the AI takes over. A name that is another's stays as it is.
std::string NickShown(const std::string &now, const std::string &original, const std::string &nick, bool league = false);

// Whether the match that starts comes from the room: only a room that started hands its names over, once and soon. One that was left does
// not name the players of whatever is played next.
class NickHandOver {
public:
	void Started(uint32_t nowMs);
	bool Take(uint32_t nowMs);

private:
	bool started_ = false;
	uint32_t at_ = 0;
};
