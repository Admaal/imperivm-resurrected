// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "check.h"

#include <cstring>

#include "hooks/scriptobj.h"

namespace {

char g_unit[64], g_settlement[64];
char *g_handles[0x10000];
char *g_asked = nullptr;

bool Exists(char *obj)
{
	g_asked = obj;
	return obj == g_unit || obj == g_unit + 16;
}

// The script stack as the game leaves it for bool Obj::Question(Obj): the handle and the offset of the object under the top.
struct Stack {
	alignas(4) char bytes[32];
	int top;

	Stack(unsigned handle, int offset)
	{
		memset(bytes, 0x5a, sizeof(bytes));
		memcpy(bytes + 8, &handle, 4);
		memcpy(bytes + 12, &offset, 4);
		top = static_cast<int>(reinterpret_cast<intptr_t>(bytes + 16));
	}
	int Used() const { return top - static_cast<int>(reinterpret_cast<intptr_t>(bytes)); }
};

// The crash of 2026-12-24: the attacker of a squad died and its handle went to something that is not on the map.
void AHandleGivenToSomethingElseAnswersNo()
{
	Stack s(7, 0);
	CHECK(AnswerNoIfGone(&s.top, g_handles, &Exists));
	CHECK_EQ(s.Used(), 9);
	CHECK_EQ(static_cast<int>(s.bytes[8]), 0);
	CHECK_EQ(static_cast<int>(s.bytes[9]), 0);
	CHECK_EQ(static_cast<int>(s.bytes[16]), 0x5a);
}

void OnlyTheLowHalfOfTheHandleCounts()
{
	Stack s(0xabcd0007u, 0);
	CHECK(AnswerNoIfGone(&s.top, g_handles, &Exists));
	CHECK(g_asked == g_settlement);
}

void AnObjectOfTheMapIsLeftToTheGame()
{
	Stack s(5, 0);
	CHECK(!AnswerNoIfGone(&s.top, g_handles, &Exists));
	CHECK_EQ(s.Used(), 16);
	CHECK_EQ(static_cast<int>(s.bytes[8]), 5);
}

void TheOffsetOfTheReferenceIsAdded()
{
	Stack s(5, 16);
	CHECK(!AnswerNoIfGone(&s.top, g_handles, &Exists));
	CHECK(g_asked == g_unit + 16);
}

// The game tells the script about a free handle itself.
void AFreeHandleIsLeftToTheGame()
{
	g_asked = nullptr;
	Stack s(9, 0);
	CHECK(!AnswerNoIfGone(&s.top, g_handles, &Exists));
	CHECK_EQ(s.Used(), 16);
	CHECK(g_asked == nullptr);
}

// The crash of 2026-12-25: a unit chased an enemy that had died and whose handle went to something that is not on the map.
void ATargetThatIsGoneIsNoTarget()
{
	CHECK(TargetUnlessGone(g_settlement, &Exists) == nullptr);
	CHECK(g_asked == g_settlement);
}

void ATargetOfTheMapIsKept()
{
	CHECK(TargetUnlessGone(g_unit, &Exists) == g_unit);
	CHECK(TargetUnlessGone(g_unit + 16, &Exists) == g_unit + 16);
}

void WithoutATargetNothingIsAsked()
{
	g_asked = nullptr;
	CHECK(TargetUnlessGone(nullptr, &Exists) == nullptr);
	CHECK(g_asked == nullptr);
}

}

int main()
{
	g_handles[5] = g_unit;
	g_handles[7] = g_settlement;
	AHandleGivenToSomethingElseAnswersNo();
	OnlyTheLowHalfOfTheHandleCounts();
	AnObjectOfTheMapIsLeftToTheGame();
	TheOffsetOfTheReferenceIsAdded();
	AFreeHandleIsLeftToTheGame();
	ATargetThatIsGoneIsNoTarget();
	ATargetOfTheMapIsKept();
	WithoutATargetNothingIsAsked();
	return test::Summary("scriptobj");
}
