// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "game/playernick.h"

#include <algorithm>

#include "game/roomname.h"
#include "game/roomprefs.h"

namespace {
// The mark of an AI that took over: a few letters in brackets (net/netdrop.cpp).
const size_t kMaxMark = 7;
// From the start of a room to its match, loading included.
const uint32_t kStartMs = 120000;

bool Continuation(char c) { return (static_cast<unsigned char>(c) & 0xc0) == 0x80; }

size_t NextChar(const std::string &s, size_t i)
{
	do i++;
	while (i < s.size() && Continuation(s[i]));
	return i;
}

// The C1 controls and the characters with no picture of their own: zero width, direction marks and the byte order mark.
bool Unseen(const std::string &c)
{
	if (c.size() == 2) return c[0] == '\xc2' && static_cast<unsigned char>(c[1]) < 0xa0;
	if (c.size() != 3) return false;
	const unsigned cp = (static_cast<unsigned char>(c[0]) & 0x0fu) << 12 | (static_cast<unsigned char>(c[1]) & 0x3fu) << 6 | (static_cast<unsigned char>(c[2]) & 0x3fu);
	return (cp >= 0x200b && cp <= 0x200f) || (cp >= 0x2028 && cp <= 0x202e) || (cp >= 0x2060 && cp <= 0x206f) || cp == 0xfeff;
}
}

std::string NickClean(const std::string &text)
{
	const std::string valid = RoomNameClean(text, text.size());
	std::string seen;
	for (size_t i = 0; i < valid.size();) {
		const size_t next = NextChar(valid, i);
		const std::string c = valid.substr(i, next - i);
		if (!Unseen(c)) seen += c;
		i = next;
	}
	seen = RoomNameClean(seen, seen.size());
	size_t cut = 0;
	for (size_t n = 0; n < kNickMaxChars && cut < seen.size(); n++) cut = NextChar(seen, cut);
	return RoomNameClean(seen.substr(0, cut), kNickMaxBytes);
}

std::string NickListEncode(const NickList &nicks)
{
	std::string out;
	bool any = false;
	for (int i = 0; i < kNickSlots; i++) {
		const std::string nick = NickClean(nicks[i]);
		any = any || !nick.empty();
		out += (i ? "," : "") + RoomPrefEncode(nick);
	}
	return any ? out : std::string();
}

bool NickListDecode(const std::string &text, NickList &nicks)
{
	nicks = {};
	if (text.empty()) return true;
	// Every byte of a name takes three at most.
	if (text.size() > kNickSlots * (kNickMaxBytes * 3 + 1)) return false;
	NickList read;
	size_t from = 0;
	for (int i = 0; i < kNickSlots; i++) {
		const size_t to = text.find(',', from);
		if ((to == std::string::npos) != (i == kNickSlots - 1)) return false;
		const std::string one = text.substr(from, to == std::string::npos ? to : to - from), raw = RoomPrefDecode(one);
		// A broken escape is left as it was: what is written again is not what was read.
		if (RoomPrefEncode(raw) != one) return false;
		read[i] = NickClean(raw);
		from = to + 1;
	}
	nicks = read;
	return true;
}

bool NickEditable(const NickSeat &seat)
{
	if (seat.ready || seat.league) return false;
	return seat.ai ? seat.host : seat.local;
}

std::string NickShown(const std::string &now, const std::string &original, const std::string &nick, bool league)
{
	if (league || nick.empty() || original.empty() || now.compare(0, original.size(), original) != 0) return now;
	const std::string mark = now.substr(original.size());
	if (mark.empty()) return nick;
	const size_t open = mark[0] == ' ' ? 1 : 0;
	const bool ai = mark.size() <= kMaxMark && mark.size() > open + 1 && mark[open] == '(' && mark.back() == ')';
	return ai ? nick + mark : now;
}

void NickHandOver::Started(uint32_t nowMs)
{
	started_ = true;
	at_ = nowMs;
}

bool NickHandOver::Take(uint32_t nowMs)
{
	const bool ours = started_ && nowMs - at_ < kStartMs;
	started_ = false;
	return ours;
}

std::string AiNickOrNumber(const std::string &nick, const std::string &prefix, int slot)
{
	const std::string given = NickClean(nick);
	return given.empty() ? prefix + std::to_string(slot + 1) : given;
}

bool AiNickIsNumber(const std::string &nick, const std::vector<std::string> &prefixes, int slot)
{
	return std::any_of(prefixes.begin(), prefixes.end(), [&](const std::string &prefix) { return nick == AiNickOrNumber({}, prefix, slot); });
}
