// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "core/matchstory.h"

#include <algorithm>

namespace {
// The projected space has this many of every 256 world units down the map.
const int kFlat = 181;
const char kMagic[4] = {'I', 'M', 'S', 'T'};
// Version 2 has the end of the match and the class of each hero; the first one is still read.
const uint32_t kVersion = 2;
// The size of what is written and the magic close it.
const size_t kTailEnd = 8;
// More deaths than any match has: past it the file is damaged.
const uint32_t kMostDeaths = 10000000;

bool IsPlayer(int player) { return player >= 0 && player < kStoryPlayers; }

bool InReach(const StoryBattle &b, uint32_t ms, int x, int y)
{
	if (ms > b.toMs && ms - b.toMs > kStoryBattlePauseMs) return false;
	const double dx = static_cast<double>(x) - b.X(), dy = (static_cast<double>(y) - b.Y()) * 256 / kFlat;
	return dx * dx + dy * dy <= static_cast<double>(kStoryBattleReach) * kStoryBattleReach;
}

void Join(StoryBattle &to, const StoryBattle &from)
{
	to.fromMs = std::min(to.fromMs, from.fromMs);
	to.toMs = std::max(to.toMs, from.toMs);
	to.deaths += from.deaths;
	to.sumX += from.sumX;
	to.sumY += from.sumY;
	to.fought |= from.fought;
	for (int i = 0; i < kStoryPlayers; i++) to.lost[i] += from.lost[i];
}

void PutU32(std::string &out, uint32_t v)
{
	for (int i = 0; i < 4; i++) out.push_back(static_cast<char>(v >> (i * 8) & 255));
}
void PutInt(std::string &out, int v) { PutU32(out, static_cast<uint32_t>(v)); }
void PutI64(std::string &out, int64_t v)
{
	PutU32(out, static_cast<uint32_t>(static_cast<uint64_t>(v)));
	PutU32(out, static_cast<uint32_t>(static_cast<uint64_t>(v) >> 32));
}

struct Reader {
	const std::string &data;
	size_t at = 0, end = 0;
	bool U32(uint32_t &v)
	{
		if (end - at < 4) return false;
		v = 0;
		for (int i = 0; i < 4; i++) v |= static_cast<uint32_t>(static_cast<unsigned char>(data[at + i])) << (i * 8);
		at += 4;
		return true;
	}
	bool Int(int &v)
	{
		uint32_t u = 0;
		if (!U32(u)) return false;
		v = static_cast<int>(u);
		return true;
	}
	bool I64(int64_t &v)
	{
		uint32_t low = 0, high = 0;
		if (!U32(low) || !U32(high)) return false;
		v = static_cast<int64_t>(static_cast<uint64_t>(high) << 32 | low);
		return true;
	}
	bool Owner(int &owner) { return Int(owner) && (owner == -1 || IsPlayer(owner)); }
	bool Count(uint32_t &n, size_t most) { return U32(n) && n <= most; }
	bool Text(std::string &text, size_t most)
	{
		uint32_t size = 0;
		if (!Count(size, most) || end - at < size) return false;
		text.assign(data, at, size);
		at += size;
		return true;
	}
};
}

void MatchStory::Clear() { *this = MatchStory(); }

void MatchStory::End(uint32_t ms)
{
	if (!endMs_) endMs_ = ms;
}

void MatchStory::SeePlace(uint32_t ms, int x, int y, uint8_t kind, int owner)
{
	if (!IsPlayer(owner)) owner = -1;
	size_t i = 0;
	while (i < places_.size() && (places_[i].x != x || places_[i].y != y)) i++;
	if (i == places_.size()) {
		if (places_.size() >= kStoryMostPlaces) return;
		if (!places_.empty()) ms = std::max(ms, places_.back().sinceMs);
		places_.push_back({x, y, kind, owner, ms});
		owners_.push_back(owner);
		return;
	}
	if (owners_[i] == owner) return;
	owners_[i] = owner;
	if (captures_.size() >= kStoryMostCaptures) {
		places_[captures_.front().place].owner = captures_.front().owner;
		captures_.erase(captures_.begin());
	}
	if (!captures_.empty()) ms = std::max(ms, captures_.back().ms);
	captures_.push_back({ms, static_cast<int>(i), owner});
}

// Skirmishes that are over go; of the rest, when there are too many, the smallest.
void MatchStory::MakeRoomForBattle(uint32_t ms)
{
	const auto over = [ms](const StoryBattle &b) { return ms > b.toMs && ms - b.toMs > kStoryBattlePauseMs; };
	battles_.erase(std::remove_if(battles_.begin(), battles_.end(), [&](const StoryBattle &b) { return b.deaths < kStoryBattleDeaths && over(b); }), battles_.end());
	if (battles_.size() < kStoryMostBattles) return;
	battles_.erase(std::min_element(battles_.begin(), battles_.end(), [](const StoryBattle &a, const StoryBattle &b) { return a.deaths < b.deaths; }));
}

void MatchStory::Kill(const StoryKill &kill)
{
	if (!kill.enemies || !IsPlayer(kill.killer) || !IsPlayer(kill.victim)) return;
	StoryBattle death;
	death.fromMs = death.toMs = kill.ms;
	death.deaths = 1;
	death.sumX = kill.x;
	death.sumY = kill.y;
	death.lost[kill.victim] = 1;
	death.fought = 1u << kill.killer | 1u << kill.victim;
	size_t first = battles_.size();
	for (size_t i = 0; i < battles_.size();) {
		if (!InReach(battles_[i], kill.ms, kill.x, kill.y)) i++;
		else if (first == battles_.size()) first = i++;
		else {
			Join(battles_[first], battles_[i]);
			battles_.erase(battles_.begin() + static_cast<ptrdiff_t>(i));
		}
	}
	if (first < battles_.size()) Join(battles_[first], death);
	else {
		MakeRoomForBattle(kill.ms);
		battles_.push_back(death);
	}

	if (!kill.heroKey) return;
	const std::string name = kill.heroName.substr(0, kStoryMostName);
	StoryHero *hero = nullptr;
	for (StoryHero &h : heroes_) {
		if (h.key == kill.heroKey && h.owner == kill.killer && h.name == name) hero = &h;
	}
	if (!hero) {
		if (heroes_.size() >= kStoryMostHeroes) {
			heroes_.erase(std::min_element(heroes_.begin(), heroes_.end(), [](const StoryHero &a, const StoryHero &b) { return a.kills < b.kills; }));
		}
		heroes_.push_back({kill.heroKey, name, kill.killer, 0, 0, StoryClassId(kill.heroClass) ? kill.heroClass : std::string()});
		hero = &heroes_.back();
	}
	hero->kills++;
	hero->level = std::max(hero->level, kill.heroLevel);
}

void MatchStory::HeroDied(uint32_t key)
{
	for (StoryHero &h : heroes_) {
		if (h.key == key) h.key = 0;
	}
}

bool MatchStory::ThereAt(size_t place, uint32_t ms) const
{
	return place < places_.size() && (places_[place].sinceMs <= ms || places_[place].sinceMs == places_[0].sinceMs);
}

int MatchStory::OwnerAt(size_t place, uint32_t ms) const
{
	if (place >= places_.size()) return -1;
	int owner = places_[place].owner;
	for (const StoryCapture &c : captures_) {
		if (c.ms > ms) break;
		if (c.place == static_cast<int>(place)) owner = c.owner;
	}
	return owner;
}

const StoryBattle *MatchStory::BiggestBattle() const
{
	const StoryBattle *best = nullptr;
	for (const StoryBattle &b : battles_) {
		if (b.deaths >= kStoryBattleDeaths && (!best || b.deaths > best->deaths)) best = &b;
	}
	return best;
}

bool StoryClassId(const std::string &id)
{
	const auto plain = [](char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_'; };
	return !id.empty() && id.size() <= kStoryMostName && std::all_of(id.begin(), id.end(), plain);
}

namespace {
bool Better(const StoryHero &h, const StoryHero *best)
{
	return h.kills && (!best || h.kills > best->kills || (h.kills == best->kills && h.level > best->level));
}
}

const StoryHero *MatchStory::BestHero() const
{
	const StoryHero *best = nullptr;
	for (const StoryHero &h : heroes_) {
		if (Better(h, best)) best = &h;
	}
	return best;
}

const StoryHero *MatchStory::BestHeroOf(int player) const
{
	const StoryHero *best = nullptr;
	for (const StoryHero &h : heroes_) {
		if (h.owner == player && Better(h, best)) best = &h;
	}
	return best;
}

void MatchStory::TrimAfter(uint32_t ms)
{
	fromMs_ = std::min(fromMs_, ms);
	if (endMs_ > ms) endMs_ = 0;
	while (!captures_.empty() && captures_.back().ms > ms) captures_.pop_back();
	while (!places_.empty() && places_.back().sinceMs > ms) places_.pop_back();
	const auto gone = [this](const StoryCapture &c) { return c.place >= static_cast<int>(places_.size()); };
	captures_.erase(std::remove_if(captures_.begin(), captures_.end(), gone), captures_.end());
	battles_.erase(std::remove_if(battles_.begin(), battles_.end(), [ms](const StoryBattle &b) { return b.fromMs > ms; }), battles_.end());
	owners_.clear();
	for (const StoryPlace &p : places_) owners_.push_back(p.owner);
	for (const StoryCapture &c : captures_) owners_[c.place] = c.owner;
}

std::string StoryEncode(const MatchStory &story)
{
	std::string out;
	PutU32(out, kVersion);
	PutU32(out, story.FromMs());
	PutU32(out, story.EndMs());
	PutU32(out, static_cast<uint32_t>(story.Places().size()));
	for (const StoryPlace &p : story.Places()) {
		PutInt(out, p.x);
		PutInt(out, p.y);
		PutU32(out, p.kind);
		PutInt(out, p.owner);
		PutU32(out, p.sinceMs);
	}
	PutU32(out, static_cast<uint32_t>(story.Captures().size()));
	for (const StoryCapture &c : story.Captures()) {
		PutU32(out, c.ms);
		PutInt(out, c.place);
		PutInt(out, c.owner);
	}
	PutU32(out, static_cast<uint32_t>(story.Battles().size()));
	for (const StoryBattle &b : story.Battles()) {
		PutU32(out, b.fromMs);
		PutU32(out, b.toMs);
		PutI64(out, b.sumX);
		PutI64(out, b.sumY);
		PutU32(out, b.fought);
		for (const uint32_t lost : b.lost) PutU32(out, lost);
	}
	PutU32(out, static_cast<uint32_t>(story.Heroes().size()));
	for (const StoryHero &h : story.Heroes()) {
		PutU32(out, h.key);
		PutInt(out, h.owner);
		PutInt(out, h.level);
		PutU32(out, h.kills);
		PutU32(out, static_cast<uint32_t>(h.name.size()));
		out += h.name;
		PutU32(out, static_cast<uint32_t>(h.cls.size()));
		out += h.cls;
	}
	PutU32(out, static_cast<uint32_t>(out.size()));
	out.append(kMagic, sizeof(kMagic));
	return out;
}

bool StoryDecode(const std::string &data, MatchStory &story)
{
	if (data.size() < kTailEnd || data.compare(data.size() - sizeof(kMagic), sizeof(kMagic), kMagic, sizeof(kMagic)) != 0) return false;
	Reader tail{data, data.size() - kTailEnd, data.size()};
	uint32_t size = 0, version = 0, count = 0;
	if (!tail.U32(size) || size > data.size() - kTailEnd) return false;
	Reader r{data, data.size() - kTailEnd - size, data.size() - kTailEnd};
	MatchStory read;
	if (!r.U32(version) || version < 1 || version > kVersion || !r.U32(read.fromMs_) || (version >= 2 && !r.U32(read.endMs_))) return false;
	if (!r.Count(count, kStoryMostPlaces)) return false;
	for (uint32_t i = 0; i < count; i++) {
		StoryPlace p;
		uint32_t kind = 0;
		if (!r.Int(p.x) || !r.Int(p.y) || !r.U32(kind) || kind > 255 || !r.Owner(p.owner) || !r.U32(p.sinceMs)) return false;
		if (i && p.sinceMs < read.places_.back().sinceMs) return false;
		p.kind = static_cast<uint8_t>(kind);
		read.places_.push_back(p);
		read.owners_.push_back(p.owner);
	}
	if (!r.Count(count, kStoryMostCaptures)) return false;
	for (uint32_t i = 0; i < count; i++) {
		StoryCapture c;
		if (!r.U32(c.ms) || !r.Int(c.place) || !r.Owner(c.owner)) return false;
		if (c.place < 0 || c.place >= static_cast<int>(read.places_.size()) || (i && c.ms < read.captures_.back().ms)) return false;
		read.captures_.push_back(c);
		read.owners_[c.place] = c.owner;
	}
	if (!r.Count(count, kStoryMostBattles)) return false;
	for (uint32_t i = 0; i < count; i++) {
		StoryBattle b;
		if (!r.U32(b.fromMs) || !r.U32(b.toMs) || b.fromMs > b.toMs || !r.I64(b.sumX) || !r.I64(b.sumY) || !r.U32(b.fought) || b.fought >> kStoryPlayers) return false;
		for (uint32_t &lost : b.lost) {
			if (!r.Count(lost, kMostDeaths)) return false;
			b.deaths += lost;
		}
		// Its middle is a point of the map: each death adds a coordinate, which fits in 32 bits.
		const int64_t most = static_cast<int64_t>(b.deaths) * INT32_MAX;
		if (!b.deaths || b.deaths > kMostDeaths || b.sumX > most || b.sumX < -most || b.sumY > most || b.sumY < -most) return false;
		read.battles_.push_back(b);
	}
	if (!r.Count(count, kStoryMostHeroes)) return false;
	for (uint32_t i = 0; i < count; i++) {
		StoryHero h;
		if (!r.U32(h.key) || !r.Int(h.owner) || !IsPlayer(h.owner) || !r.Int(h.level) || !r.U32(h.kills) || !r.Text(h.name, kStoryMostName)) return false;
		if (version >= 2 && (!r.Text(h.cls, kStoryMostName) || (!h.cls.empty() && !StoryClassId(h.cls)))) return false;
		read.heroes_.push_back(h);
	}
	if (r.at != r.end) return false;
	story = read;
	return true;
}

uint32_t StoryPlayedTo(uint32_t start, uint32_t elapsed, uint32_t from, uint32_t to)
{
	if (to <= from) return to;
	const uint64_t at = std::max(start, from) + static_cast<uint64_t>(to - from) * elapsed / kStoryPlayMs;
	return static_cast<uint32_t>(std::min<uint64_t>(at, to));
}

uint32_t StoryAtPart(double part, uint32_t from, uint32_t to)
{
	if (to <= from) return to;
	return from + static_cast<uint32_t>(std::clamp(part, 0.0, 1.0) * (to - from) + 0.5);
}
