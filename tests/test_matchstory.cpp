// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "check.h"

#include "core/matchstory.h"
#include "core/statshistory.h"

static StoryKill Death(uint32_t ms, int x, int y, int killer = 0, int victim = 1)
{
	StoryKill k;
	k.ms = ms;
	k.x = x;
	k.y = y;
	k.killer = killer;
	k.victim = victim;
	k.enemies = true;
	return k;
}

static StoryKill ByHero(uint32_t ms, uint32_t key, const char *name, int owner, int level)
{
	StoryKill k = Death(ms, 0, 0, owner, owner ? 0 : 1);
	k.heroKey = key;
	k.heroName = name;
	k.heroLevel = level;
	return k;
}

static void Deaths(MatchStory &s, int n, uint32_t ms, int x, int y)
{
	for (int i = 0; i < n; i++) s.Kill(Death(ms + i, x, y));
}

static void OwnerAtTime()
{
	MatchStory s;
	s.SeePlace(0, 100, 200, 5, 0);
	s.SeePlace(0, 300, 200, 3, -1);
	s.SeePlace(5000, 100, 200, 5, 0);
	CHECK_EQ(static_cast<int>(s.Places().size()), 2);
	CHECK(s.Captures().empty());
	s.SeePlace(60000, 100, 200, 5, 2);
	s.SeePlace(90000, 100, 200, 5, 0);
	CHECK_EQ(static_cast<int>(s.Captures().size()), 2);
	CHECK_EQ(s.OwnerAt(0, 0), 0);
	CHECK_EQ(s.OwnerAt(0, 59999), 0);
	CHECK_EQ(s.OwnerAt(0, 60000), 2);
	CHECK_EQ(s.OwnerAt(0, 90000), 0);
	CHECK_EQ(s.OwnerAt(1, 90000), -1);
	CHECK_EQ(s.OwnerAt(7, 0), -1);
}

static void PlacesFromTheStart()
{
	MatchStory s;
	s.Start(700000);
	s.SeePlace(700050, 0, 0, 5, 0);
	s.SeePlace(700050, 900, 0, 5, 1);
	s.SeePlace(800000, 1800, 0, 4, 1);
	CHECK(s.ThereAt(0, 700000));
	CHECK(s.ThereAt(1, 700000));
	CHECK(!s.ThereAt(2, 799999));
	CHECK(s.ThereAt(2, 800000));
	CHECK(!s.ThereAt(3, 900000));
	CHECK_EQ(s.OwnerAt(1, 700000), 1);
}

static void BattlesGroup()
{
	MatchStory s;
	Deaths(s, 5, 1000, 0, 0);
	Deaths(s, 5, 2000, 1400, 0);
	CHECK_EQ(static_cast<int>(s.Battles().size()), 1);
	// Down the map the projected space is shorter: 1100 of it are more than the reach.
	MatchStory down;
	Deaths(down, 1, 1000, 0, 0);
	Deaths(down, 1, 1000, 0, 1100);
	CHECK_EQ(static_cast<int>(down.Battles().size()), 2);
	MatchStory apart;
	Deaths(apart, 1, 1000, 0, 0);
	Deaths(apart, 1, 1000, 1600, 0);
	CHECK_EQ(static_cast<int>(apart.Battles().size()), 2);
	// One between the two makes them the same battle.
	apart.Kill(Death(1001, 800, 0));
	CHECK_EQ(static_cast<int>(apart.Battles().size()), 1);
	if (!apart.Battles().empty()) {
		CHECK_EQ(apart.Battles()[0].deaths, 3u);
		CHECK_EQ(apart.Battles()[0].X(), 800);
		CHECK_EQ(apart.Battles()[0].fromMs, 1000u);
		CHECK_EQ(apart.Battles()[0].toMs, 1001u);
	}
	MatchStory late;
	Deaths(late, 12, 1000, 0, 0);
	Deaths(late, 12, 1011 + kStoryBattlePauseMs, 0, 0);
	CHECK_EQ(static_cast<int>(late.Battles().size()), 1);
	Deaths(late, 12, 1023 + 2 * kStoryBattlePauseMs, 0, 0);
	CHECK_EQ(static_cast<int>(late.Battles().size()), 2);
}

static void BiggestBattle()
{
	MatchStory s;
	CHECK(!s.BiggestBattle());
	Deaths(s, 9, 1000, 0, 0);
	CHECK(!s.BiggestBattle());
	Deaths(s, 1, 1100, 0, 0);
	CHECK(s.BiggestBattle() != nullptr);
	Deaths(s, 11, 500000, 9000, 0);
	Deaths(s, 10, 900000, 0, 9000);
	const StoryBattle *b = s.BiggestBattle();
	CHECK(b && b->deaths == 11 && b->X() == 9000);
	CHECK(b && b->fought == 3u && b->lost[1] == 11 && b->lost[0] == 0);
	MatchStory own;
	for (int i = 0; i < 20; i++) {
		StoryKill k = Death(1000, 0, 0, 1, 1);
		k.enemies = false;
		own.Kill(k);
	}
	CHECK(!own.BiggestBattle());
	StoryKill nobody = Death(1000, 0, 0, 0, -1);
	own.Kill(nobody);
	CHECK(own.Battles().empty());
}

static void HeroCredit()
{
	MatchStory s;
	s.Kill(Death(1000, 0, 0));
	CHECK(!s.BestHero());
	s.Kill(ByHero(1000, 7, "Claude", 0, 3));
	s.Kill(ByHero(2000, 7, "Claude", 0, 5));
	StoryKill ally = ByHero(3000, 7, "Claude", 0, 5);
	ally.enemies = false;
	s.Kill(ally);
	const StoryHero *h = s.BestHero();
	CHECK(h && h->name == "Claude" && h->kills == 2 && h->level == 5 && h->owner == 0);
	// The game gives the number of a dead hero to another.
	s.HeroDied(7);
	s.Kill(ByHero(4000, 7, "Claude", 0, 1));
	CHECK_EQ(static_cast<int>(s.Heroes().size()), 2);
	s.Kill(ByHero(5000, 7, "Mikasa", 0, 1));
	CHECK_EQ(static_cast<int>(s.Heroes().size()), 3);
	h = s.BestHero();
	CHECK(h && h->kills == 2);
}

static void BestHeroTies()
{
	MatchStory s;
	s.Kill(ByHero(1, 1, "A", 0, 4));
	s.Kill(ByHero(2, 2, "B", 1, 6));
	s.Kill(ByHero(3, 3, "C", 2, 6));
	const StoryHero *h = s.BestHero();
	CHECK(h && h->name == "B");
	s.Kill(ByHero(4, 1, "A", 0, 4));
	h = s.BestHero();
	CHECK(h && h->name == "A");
}

static void BestHeroOf()
{
	MatchStory s;
	s.Kill(ByHero(1, 1, "A", 0, 4));
	s.Kill(ByHero(2, 2, "B", 1, 6));
	s.Kill(ByHero(3, 2, "B", 1, 6));
	s.Kill(ByHero(4, 3, "C", 0, 9));
	CHECK(s.BestHeroOf(0) && s.BestHeroOf(0)->name == "C");
	CHECK(s.BestHeroOf(1) && s.BestHeroOf(1)->name == "B");
	CHECK(!s.BestHeroOf(2));
	CHECK(!s.BestHeroOf(-1));
}

static void ClassIds()
{
	for (const char *good : {"BHero1a", "Hero", "MHERO_2c", "7"}) CHECK(StoryClassId(good));
	CHECK(StoryClassId(std::string(kStoryMostName, 'a')));
	CHECK(!StoryClassId(std::string(kStoryMostName + 1, 'a')));
	for (const char *bad : {"", "..", "..\\x", "a/b", "a\\b", "c:x", "a.b", "a b", "h\xC3\xA9roe", "%s"}) CHECK(!StoryClassId(bad));
	CHECK(!StoryClassId(std::string("a\0b", 3)));
	MatchStory s;
	StoryKill k = ByHero(1, 1, "A", 0, 4);
	k.heroClass = "..\\..\\x";
	s.Kill(k);
	CHECK(s.BestHero() && s.BestHero()->cls.empty());
	// One that was written as it should not does not come in either.
	k.heroClass = "BHero1a";
	MatchStory good, read;
	good.Kill(k);
	std::string bytes = StoryEncode(good);
	CHECK(StoryDecode(bytes, read) && read.BestHero()->cls == "BHero1a");
	const size_t at = bytes.find("BHero1a");
	CHECK(at != std::string::npos);
	if (at == std::string::npos) return;
	bytes.replace(at, 3, "../");
	CHECK(!StoryDecode(bytes, read) || read.BestHero()->cls.empty());
}

// The story as the first version of the map wrote it, without the classes of the heroes.
static void ReadsTheFirstVersion()
{
	const unsigned char old[] = {1, 0, 0, 0, 0xf4, 1, 0, 0, 1, 0, 0, 0, 100, 0, 0, 0, 200, 0, 0, 0, 5, 0, 0, 0, 2, 0, 0, 0, 0xf4, 1, 0, 0,
		0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 9, 0, 0, 0, 1, 0, 0, 0, 12, 0, 0, 0, 33, 0, 0, 0, 3, 0, 0, 0, 'A', 'n', 'a', 67, 0, 0, 0, 'I', 'M', 'S', 'T'};
	MatchStory s;
	CHECK(StoryDecode(std::string(reinterpret_cast<const char *>(old), sizeof(old)), s));
	CHECK_EQ(s.FromMs(), 500u);
	CHECK_EQ(s.OwnerAt(0, 500), 2);
	const StoryHero *h = s.BestHero();
	CHECK(h && h->name == "Ana" && h->kills == 33 && h->level == 12 && h->owner == 1 && h->cls.empty());
}

static MatchStory Sample()
{
	MatchStory s;
	s.Start(500);
	s.SeePlace(500, -100, 200, 5, 0);
	s.SeePlace(500, 300, 250, 3, -1);
	s.SeePlace(9000, 300, 250, 3, 1);
	Deaths(s, 12, 1000, 40, -50);
	StoryKill hero = ByHero(20000, 9, "\xC3\x89owyn", 1, 12);
	hero.heroClass = "BHero1a";
	s.Kill(hero);
	return s;
}

static void StoryBytes()
{
	const MatchStory s = Sample();
	const std::string bytes = StoryEncode(s);
	MatchStory r;
	CHECK(StoryDecode("anything before it" + bytes, r));
	CHECK_EQ(r.FromMs(), 500u);
	CHECK_EQ(static_cast<int>(r.Places().size()), 2);
	CHECK_EQ(r.OwnerAt(1, 8999), -1);
	CHECK_EQ(r.OwnerAt(1, 9000), 1);
	CHECK(r.BiggestBattle() && r.BiggestBattle()->Y() == s.BiggestBattle()->Y());
	CHECK(r.BestHero() && r.BestHero()->name == "\xC3\x89owyn" && r.BestHero()->level == 12 && r.BestHero()->key == 9);
	CHECK(StoryEncode(r) == bytes);
	// What goes on after loading is told from what was.
	r.SeePlace(9500, 300, 250, 3, 1);
	CHECK_EQ(static_cast<int>(r.Captures().size()), 1);

	MatchStory kept = Sample();
	CHECK(!StoryDecode("", kept));
	CHECK(!StoryDecode("an old file, without a story", kept));
	for (size_t n = 0; n < bytes.size(); n++) CHECK(!StoryDecode(bytes.substr(0, n), kept));
	CHECK_EQ(static_cast<int>(kept.Places().size()), 2);
	// No damaged byte may bring in a number out of its range.
	for (size_t i = 0; i < bytes.size(); i++) {
		for (const int flip : {1, 0x80, 0xff}) {
			std::string bad = bytes;
			bad[i] = static_cast<char>(bad[i] ^ flip);
			MatchStory d;
			if (!StoryDecode(bad, d)) continue;
			for (const StoryPlace &p : d.Places()) CHECK(p.owner >= -1 && p.owner < kStoryPlayers);
			for (const StoryCapture &c : d.Captures()) CHECK(c.place >= 0 && c.place < static_cast<int>(d.Places().size()) && c.owner >= -1 && c.owner < kStoryPlayers);
			for (const StoryHero &h : d.Heroes()) CHECK(h.owner >= 0 && h.owner < kStoryPlayers && h.name.size() <= kStoryMostName && (h.cls.empty() || StoryClassId(h.cls)));
			for (const StoryBattle &b : d.Battles()) CHECK(b.deaths > 0 && b.fromMs <= b.toMs);
			d.SeePlace(4000000000u, 300, 250, 3, 4);
			Deaths(d, 3, 4000000000u, 0, 0);
		}
	}
	CHECK(StoryDecode(StoryEncode(MatchStory()), r));
	CHECK(r.Places().empty());
}

static void StatsReadWithAStoryBehind()
{
	StatsHistory h;
	StatSample sample;
	sample.ms = 1000;
	h.Add(0, sample);
	StatsPlayerInfo info;
	info.name = "Ana";
	const std::string both = StatsEncode(h, {info}) + StoryEncode(Sample());
	StatsHistory read;
	std::vector<StatsPlayerInfo> players;
	CHECK(StatsDecode(both, read, players));
	CHECK(players.size() == 1 && players[0].name == "Ana");
	MatchStory story;
	CHECK(StoryDecode(both, story));
	CHECK(!StoryDecode(StatsEncode(h, {info}), story));
}

static void StoryTrim()
{
	MatchStory s;
	s.SeePlace(0, 0, 0, 5, 0);
	s.SeePlace(1000, 0, 0, 5, 1);
	s.SeePlace(5000, 0, 0, 5, 2);
	s.SeePlace(5000, 900, 0, 5, 2);
	Deaths(s, 10, 1000, 0, 0);
	Deaths(s, 20, 90000, 0, 0);
	s.TrimAfter(3000);
	CHECK_EQ(static_cast<int>(s.Captures().size()), 1);
	CHECK_EQ(static_cast<int>(s.Places().size()), 1);
	CHECK(s.BiggestBattle() && s.BiggestBattle()->deaths == 10);
	// Its owner is the one of then: taken again, it is told again.
	s.SeePlace(4000, 0, 0, 5, 2);
	CHECK_EQ(s.OwnerAt(0, 4000), 2);
	CHECK_EQ(static_cast<int>(s.Captures().size()), 2);
}

static void EndsOnce()
{
	MatchStory s;
	CHECK_EQ(s.EndMs(), 0u);
	s.End(1800000);
	// The player may go on playing after winning.
	s.End(2400000);
	CHECK_EQ(s.EndMs(), 1800000u);
	MatchStory r;
	CHECK(StoryDecode(StoryEncode(s), r));
	CHECK_EQ(r.EndMs(), 1800000u);
	r.TrimAfter(1800000);
	CHECK_EQ(r.EndMs(), 1800000u);
	r.TrimAfter(1700000);
	CHECK_EQ(r.EndMs(), 0u);
}

static void StoryLimits()
{
	MatchStory s;
	for (int i = 0; i < 3000; i++) s.SeePlace(0, i, 0, 5, 0);
	CHECK_EQ(static_cast<int>(s.Places().size()), static_cast<int>(kStoryMostPlaces));
	for (int i = 1; i < 9000; i++) s.SeePlace(i, 0, 0, 5, i % 2);
	CHECK_EQ(static_cast<int>(s.Captures().size()), static_cast<int>(kStoryMostCaptures));
	// The ones kept are the last: the end of the match is as it was.
	CHECK_EQ(s.OwnerAt(0, 9000), 1);
	CHECK_EQ(s.OwnerAt(0, 8998), 0);
	Deaths(s, 30, 1000, 0, 0);
	for (int i = 1; i <= 200; i++) Deaths(s, 10 + i % 3, 2000 + i, i * 5000, 0);
	CHECK_EQ(static_cast<int>(s.Battles().size()), static_cast<int>(kStoryMostBattles));
	CHECK(s.BiggestBattle() && s.BiggestBattle()->deaths == 30);
	for (int i = 0; i < 3; i++) s.Kill(ByHero(1, 5000, "First", 0, 1));
	for (uint32_t i = 1; i <= 1000; i++) s.Kill(ByHero(1, i, "Other", 0, 1));
	CHECK_EQ(static_cast<int>(s.Heroes().size()), static_cast<int>(kStoryMostHeroes));
	CHECK(s.BestHero() && s.BestHero()->name == "First");
	MatchStory r;
	CHECK(StoryDecode(StoryEncode(s), r));
}

static void ManyDeathsAreQuick()
{
	MatchStory s;
	const ULONGLONG t0 = GetTickCount64();
	for (int i = 0; i < 100000; i++) {
		StoryKill k = Death(static_cast<uint32_t>(i) * 30, i % 40 * 3000, i % 7 * 3000, i % 8, (i + 1) % 8);
		k.heroKey = i % 200 + 1;
		k.heroName = "Hero";
		s.Kill(k);
	}
	const ULONGLONG ms = GetTickCount64() - t0;
	std::printf("100000 deaths: %llu ms\n", ms);
	CHECK(ms < 2000);
}

static void PlaybackTime()
{
	CHECK_EQ(StoryPlayedTo(0, 0, 0, 1200000), 0u);
	CHECK_EQ(StoryPlayedTo(0, kStoryPlayMs / 2, 0, 1200000), 600000u);
	CHECK_EQ(StoryPlayedTo(600000, kStoryPlayMs / 2, 0, 1200000), 1200000u);
	CHECK_EQ(StoryPlayedTo(900000, kStoryPlayMs, 0, 1200000), 1200000u);
	CHECK_EQ(StoryPlayedTo(0, 0, 300000, 1200000), 300000u);
	CHECK_EQ(StoryPlayedTo(5, 1000, 700, 700), 700u);
	CHECK_EQ(StoryPlayedTo(0, 0xffffffffu, 0, 4000000000u), 4000000000u);
	CHECK_EQ(StoryAtPart(0.5, 1000, 3000), 2000u);
	CHECK_EQ(StoryAtPart(-1, 1000, 3000), 1000u);
	CHECK_EQ(StoryAtPart(2, 1000, 3000), 3000u);
}

int main()
{
	OwnerAtTime();
	PlacesFromTheStart();
	BattlesGroup();
	BiggestBattle();
	HeroCredit();
	BestHeroTies();
	BestHeroOf();
	ClassIds();
	ReadsTheFirstVersion();
	StoryBytes();
	StatsReadWithAStoryBehind();
	StoryTrim();
	EndsOnce();
	StoryLimits();
	ManyDeathsAreQuick();
	PlaybackTime();
	return test::Summary("matchstory");
}
