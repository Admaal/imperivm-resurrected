// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "check.h"

#include <string>

#include "game/playernick.h"

namespace {

void CleansNick()
{
	CHECK_EQ(NickClean("Juan Carlos"), std::string("Juan Carlos"));
	CHECK_EQ(NickClean("  Íñigo\n"), std::string("Íñigo"));
	CHECK_EQ(NickClean("Ju\x01" "an\xff"), std::string("Juan"));
	CHECK_EQ(NickClean(" \t "), std::string());
	// Invisible and direction characters: a name with them could pass for another's or turn the text around.
	CHECK_EQ(NickClean("Ju\xe2\x80\x8b" "an\xe2\x80\xae"), std::string("Juan"));
	CHECK_EQ(NickClean("\xef\xbb\xbfJuan\xc2\x85"), std::string("Juan"));
	CHECK_EQ(NickClean("\xe2\x80\x8b "), std::string());
	std::string longOne, cut;
	for (int i = 0; i < 40; i++) longOne += "ñ";
	for (size_t i = 0; i < kNickMaxChars; i++) cut += "ñ";
	CHECK_EQ(NickClean(longOne), cut);
	std::string wide;
	for (int i = 0; i < 24; i++) wide += "\xf0\x9f\x98\x80";
	CHECK_EQ(NickClean(wide).size(), kNickMaxBytes);
	CHECK_EQ(NickClean(std::string(23, 'a') + "  b"), std::string(23, 'a'));
}

void RoundTripsAiNames()
{
	NickList in, out;
	in[1] = "Juan Carlos";
	in[2] = "a,b;c|d%2C=";
	in[7] = "Íñigo";
	CHECK(NickListDecode(NickListEncode(in), out));
	CHECK(in == out);
	CHECK(NickListEncode(in).find('\n') == std::string::npos);
	CHECK_EQ(NickListEncode(NickList()), std::string());
	out[3] = "old";
	CHECK(NickListDecode("", out));
	CHECK(out == NickList());
	// What is sent is clean already.
	in = {};
	in[0] = " Ju\nan ";
	CHECK(NickListDecode(NickListEncode(in), out));
	CHECK_EQ(out[0], std::string("Ju an"));
}

void RejectsBadAiNames()
{
	for (const char *bad : {"a,b,c,d,e,f,g,h,i", "a%", "a%2", "a%zz,b,,,,,,", "one"}) {
		NickList out;
		out[0] = "old";
		CHECK(!NickListDecode(bad, out));
		CHECK(out == NickList());
	}
	NickList out;
	CHECK(!NickListDecode(std::string(100000, 'a') + ",,,,,,,", out));
	CHECK(out == NickList());
	// Another build or a tampered one may send what this one would not: it is cleaned again.
	CHECK(NickListDecode("%0AJuan%E2%80%AE,,,,,,,", out));
	CHECK_EQ(out[0], std::string("Juan"));
}

void OnlyAllowedSeats()
{
	const auto can = [](bool host, bool local, bool ai) {
		NickSeat s;
		s.host = host;
		s.local = local;
		s.ai = ai;
		return NickEditable(s);
	};
	CHECK(can(true, true, false));
	CHECK(can(true, false, true));
	CHECK(!can(true, false, false));
	CHECK(can(false, true, false));
	CHECK(!can(false, false, true));
	CHECK(!can(false, false, false));
	NickSeat ready;
	ready.host = ready.local = ready.ready = true;
	CHECK(!NickEditable(ready));
}

void EmptyKeepsDefault()
{
	CHECK_EQ(NickShown("Admaal", "Admaal", ""), std::string("Admaal"));
	CHECK_EQ(NickShown("Admaal", "Admaal", "Juan"), std::string("Juan"));
	CHECK_EQ(NickShown("Other", "Admaal", "Juan"), std::string("Other"));
	CHECK_EQ(NickShown("Admaal", "", "Juan"), std::string("Admaal"));
}

void KeepsAiSuffix()
{
	CHECK_EQ(NickShown("Admaal (IA)", "Admaal", "Juan"), std::string("Juan (IA)"));
	CHECK_EQ(NickShown("Admaal(AI)", "Admaal", "Juan"), std::string("Juan(AI)"));
	CHECK_EQ(NickShown("Bob (x)", "Bob (x)", "Juan"), std::string("Juan"));
	CHECK_EQ(NickShown("Admaal2", "Admaal", "Juan"), std::string("Admaal2"));
}

void LeagueIgnoresNicks()
{
	NickSeat s;
	s.host = s.local = s.league = true;
	CHECK(!NickEditable(s));
	CHECK_EQ(NickShown("Admaal", "Admaal", "Juan", true), std::string("Admaal"));
}

void UnnamedAiHasItsNumber()
{
	CHECK_EQ(AiNickOrNumber("Juan Carlos", "IA ", 5), std::string("Juan Carlos"));
	CHECK_EQ(AiNickOrNumber("", "IA ", 5), std::string("IA 6"));
	CHECK_EQ(AiNickOrNumber(" \n", "AI ", 0), std::string("AI 1"));
	const std::vector<std::string> prefixes = {"AI ", "IA "};
	CHECK(AiNickIsNumber("AI 6", prefixes, 5));
	CHECK(AiNickIsNumber("IA 6", prefixes, 5));
	CHECK(!AiNickIsNumber("IA 6", prefixes, 4));
	CHECK(!AiNickIsNumber("Juan Carlos", prefixes, 5));
	CHECK(!AiNickIsNumber("", prefixes, 5));
}

void OnlyAStartedRoomNames()
{
	NickHandOver left;
	CHECK(!left.Take(1000));
	NickHandOver room;
	// The clock of the computer may turn over between both.
	room.Started(0xffffff00u);
	CHECK(room.Take(0x100u));
	CHECK(!room.Take(0x200u));
	room.Started(1000);
	CHECK(!room.Take(1000 + 120000));
	CHECK(!room.Take(2000));
}

}

int main()
{
	CleansNick();
	RoundTripsAiNames();
	RejectsBadAiNames();
	OnlyAllowedSeats();
	EmptyKeepsDefault();
	KeepsAiSuffix();
	LeagueIgnoresNicks();
	UnnamedAiHasItsNumber();
	OnlyAStartedRoomNames();
	return test::Summary("playernick");
}
