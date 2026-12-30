// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "check.h"

#include "core/matchrecap.h"

static const uint8_t kCity = 5, kVillage = 3;

static void Battle(MatchStory &s, uint32_t ms, int x, int deaths)
{
	for (int i = 0; i < deaths; i++) {
		StoryKill k;
		k.ms = ms;
		k.x = x;
		k.killer = 0;
		k.victim = 1;
		k.enemies = true;
		s.Kill(k);
	}
}

static std::string Kinds(const std::vector<RecapMoment> &moments)
{
	static const char kLetters[] = "OBCbF";
	std::string out;
	for (const RecapMoment &m : moments) out += kLetters[m.kind];
	return out;
}

static void MomentsInOrder()
{
	MatchStory s;
	CHECK(RecapMoments(s, {}).empty());
	s.SeePlace(0, 0, 0, kVillage, -1);
	s.SeePlace(0, 100, 0, kCity, 2);
	s.SeePlace(0, 200, 0, kVillage, -1);
	s.SeePlace(1000, 0, 0, kVillage, 1);
	s.SeePlace(2000, 200, 0, kVillage, 0);
	Battle(s, 3000, 0, 30);
	Battle(s, 3500, 9000, 12);
	s.SeePlace(4000, 100, 0, kCity, 0);
	const std::vector<RecapMoment> m = RecapMoments(s, {{2, 5000}});
	CHECK_EQ(Kinds(m), std::string("FBbCO"));
	if (m.size() != 5) return;
	CHECK(m[0].ms == 1000 && m[0].player == 1 && m[0].other == -1);
	CHECK(m[1].ms == 3000 && m[1].deaths == 30);
	CHECK(m[2].deaths == 12);
	CHECK(m[3].player == 0 && m[3].other == 2);
	CHECK(m[4].ms == 5000 && m[4].player == 2);
}

static void MomentsCaptures()
{
	MatchStory s;
	s.SeePlace(0, 0, 0, kCity, 0);
	s.SeePlace(0, 100, 0, kVillage, 1);
	// Lost to nobody is no conquest.
	s.SeePlace(500, 100, 0, kVillage, -1);
	s.SeePlace(1000, 0, 0, kCity, 1);
	s.SeePlace(2000, 0, 0, kCity, 0);
	for (uint32_t i = 0; i < 20; i++) s.SeePlace(3000 + i, 100, 0, kVillage, i % 2);
	const std::vector<RecapMoment> m = RecapMoments(s, {});
	CHECK_EQ(Kinds(m), std::string("CC"));
	if (m.size() != 2) return;
	CHECK(m[0].player == 1 && m[0].other == 0 && m[1].player == 0 && m[1].other == 1);
}

static void NoFirstOfAStoryHalfTold()
{
	MatchStory s;
	s.Start(600000);
	s.SeePlace(600000, 0, 0, kVillage, -1);
	s.SeePlace(600000, 100, 0, kCity, 0);
	s.SeePlace(700000, 0, 0, kVillage, 1);
	s.SeePlace(800000, 100, 0, kCity, 1);
	CHECK_EQ(Kinds(RecapMoments(s, {})), std::string("C"));
}

static void MomentsThatFit()
{
	MatchStory s;
	s.SeePlace(0, 0, 0, kVillage, -1);
	s.SeePlace(0, 100, 0, kCity, 0);
	s.SeePlace(100, 0, 0, kVillage, 1);
	Battle(s, 200, 0, 50);
	Battle(s, 300, 9000, 40);
	Battle(s, 400, 18000, 20);
	for (uint32_t i = 1; i <= 3; i++) s.SeePlace(1000 * i, 100, 0, kCity, i % 2);
	CHECK_EQ(Kinds(RecapMoments(s, {{3, 9000}, {2, 9500}})), std::string("BbCCCOO"));
	const std::vector<RecapMoment> all = RecapMoments(s, {{3, 9000}, {2, 9500}});
	CHECK(all.size() == 7 && all[1].deaths == 40);
	const std::vector<RecapMoment> few = RecapMoments(s, {{3, 9000}, {2, 9500}}, 4);
	CHECK_EQ(Kinds(few), std::string("BCOO"));
	CHECK(few.size() == 4 && few[1].ms == 3000);
	CHECK(RecapMoments(s, {}, 0).empty());
}

static void Standings()
{
	const std::vector<RecapValue> v = {{0, 50}, {1, 200}, {2, 50}, {5, 0}};
	RecapStanding s = RecapStandingOf(v, 0);
	CHECK(s.value == 50 && s.best == 200 && s.bestPlayer == 1 && s.place == 2);
	CHECK_EQ(RecapStandingOf(v, 2).place, 2);
	CHECK_EQ(RecapStandingOf(v, 5).place, 4);
	CHECK_EQ(RecapStandingOf(v, 1).place, 1);
	CHECK_EQ(RecapStandingOf(v, 7).place, 0);
	CHECK_EQ(RecapStandingOf(v, 7).best, 200);
	// The best is the player's own when it is shared.
	CHECK_EQ(RecapStandingOf({{0, 9}, {3, 9}}, 3).bestPlayer, 3);
}

static void StandingsBar()
{
	CHECK(RecapStandingOf({{0, 50}, {1, 200}}, 0).part == 0.25f);
	CHECK(RecapStandingOf({{0, 200}}, 0).part == 1.0f);
	CHECK(RecapStandingOf({{0, 0}, {1, 0}}, 0).part == 0.0f);
	CHECK(RecapStandingOf({{0, -5}, {1, 10}}, 0).part == 0.0f);
	CHECK(RecapStandingOf({{0, -5}, {1, -10}}, 1).part == 0.0f);
	CHECK(RecapStandingOf({}, 0).part == 0.0f);
	CHECK_EQ(RecapStandingOf({}, 0).bestPlayer, -1);
}

static void IconOfClass()
{
	CHECK_EQ(RecapIconOf("<class id=\"BHero1a\" parent=\"BritonHero\">\r\n\t<properties display_name=\"Gwendal\"/>\r\n\t<properties icon=\"gameres/icons/BHero12.bmp\"/>\r\n</class>"),
		std::string("gameres/icons/BHero12.bmp"));
	CHECK_EQ(RecapIconOf("<properties big_icon=\"a.bmp\" icon = 'gameres\\icons\\b.bmp' />"), std::string("gameres\\icons\\b.bmp"));
	CHECK_EQ(RecapIconOf("<!-- <properties icon=\"old.bmp\"/> --><properties icon=\"new.bmp\"/>"), std::string("new.bmp"));
	for (const char *bad : {"", "<class id=\"x\"/>", "<properties icon=\"\"/>", "<properties icon=\"cut", "<properties icon=", "<properties icon", "<!-- icon=\"a.bmp\"",
			 "<properties icon=\"../../a.bmp\"/>", "<properties icon=\"C:\\a.bmp\"/>"}) CHECK_EQ(RecapIconOf(bad), std::string());
}

int main()
{
	MomentsInOrder();
	MomentsCaptures();
	NoFirstOfAStoryHalfTold();
	MomentsThatFit();
	Standings();
	StandingsBar();
	IconOfClass();
	return test::Summary("matchrecap");
}
