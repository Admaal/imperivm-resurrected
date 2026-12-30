// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "game/roommemory.h"

#include <algorithm>
#include <cctype>

#include "core/json.h"

namespace {
constexpr int kMapTypeOption = 0x1000;
constexpr int kMaxColor = 12, kMaxTeam = 16;
constexpr int kOpen = 0, kAi = 1, kClosed = 2, kPerson = 3;

std::string Lower(std::string s)
{
	for (char &c : s) c = c == '\\' ? '/' : static_cast<char>(tolower(static_cast<unsigned char>(c)));
	return s;
}

std::string ItemAt(const std::vector<std::string> &items, int i)
{
	return i >= 0 && i < static_cast<int>(items.size()) ? items[i] : std::string();
}

int IndexOf(const std::vector<std::string> &items, const std::string &text)
{
	const auto it = text.empty() ? items.end() : std::find(items.begin(), items.end(), text);
	return it == items.end() ? -1 : static_cast<int>(it - items.begin());
}

std::vector<std::string> BonusNames(const GameRoomSnapshot &g)
{
	std::vector<std::string> names;
	for (const BonusDef &b : g.bonuses) names.push_back(b.name);
	return names;
}

bool Guest(const GameRoomSlot &s) { return s.used && s.type == kPerson && !s.local; }

int InRange(int v, int count) { return v >= 0 && v < count ? v : -1; }
}

bool RoomMemorySeat::operator==(const RoomMemorySeat &o) const
{
	return type == o.type && team == o.team && color == o.color && custom == o.custom && race == o.race && ai == o.ai && bonus == o.bonus;
}

bool RoomMemoryEntry::operator==(const RoomMemoryEntry &o) const
{
	return map == o.map && setup == o.setup && modOptions == o.modOptions && localSeat == o.localSeat && std::equal(seats, seats + kMemorySeats, o.seats);
}

std::string RoomMemoryMapKey(const GameRoomSnapshot &g)
{
	std::string map;
	if (!g.scenario.empty()) {
		map = Lower(g.scenario);
		if (map.size() > 5 && map.compare(map.size() - 5, 5, ".bfhp") == 0) map.resize(map.size() - 5);
	}
	else if (g.randomMap) {
		for (const GameRoomOption &o : g.options) {
			if (o.id != kMapTypeOption || o.sel <= 0) continue;
			const std::string key = ItemAt(o.keys, o.sel), text = ItemAt(o.items, o.sel);
			if (!key.empty() || !text.empty()) map = "random:" + (key.empty() ? text : key);
		}
	}
	if (map.empty()) return map;
	return (g.online ? "online:" : "alone:") + map;
}

RoomMemoryEntry RoomMemoryCapture(const GameRoomSnapshot &g, const uint32_t custom[kMemorySeats], bool colors)
{
	RoomMemoryEntry e;
	e.map = RoomMemoryMapKey(g);
	e.localSeat = InRange(g.localSlot, kMemorySeats);
	const std::vector<std::string> bonuses = BonusNames(g);
	for (int i = 0; i < kMemorySeats; i++) {
		const GameRoomSlot &s = g.slots[i];
		RoomMemorySeat &m = e.seats[i];
		if (!s.exists || s.scenario) continue;
		const bool ai = s.used && s.type == kAi;
		m.type = ai ? kAi : !s.used && s.type == kClosed ? kClosed : kOpen;
		if (!ai && !(s.used && s.local)) continue;
		m.team = InRange(s.team, kMaxTeam);
		m.race = ItemAt(s.raceNames, s.race);
		m.bonus = ItemAt(bonuses, s.bonus);
		if (ai) m.ai = ItemAt(s.nameItems, s.nameSel);
		if (!colors) continue;
		m.color = InRange(s.color, kMaxColor);
		m.custom = custom[i];
	}
	return e;
}

bool RoomMemoryStore::Parse(const std::string &text)
{
	entries_.clear();
	Json root;
	if (!Json::Parse(text, root)) return false;
	const Json *rooms = root.Get("rooms");
	if (!rooms || rooms->type != Json::Array) return false;
	for (const Json &j : rooms->arr) {
		RoomMemoryEntry e;
		e.map = j.GetString("map");
		if (e.map.empty() || Find(e.map) || entries_.size() >= kMax) continue;
		e.setup = j.GetString("setup");
		e.localSeat = InRange(j.GetInt("local", -1), kMemorySeats);
		if (const Json *mods = j.Get("mods")) {
			for (const auto &o : mods->obj) {
				if (o.second.type == Json::Number) e.modOptions[o.first] = mods->GetInt(o.first);
			}
		}
		const Json *seats = j.Get("seats");
		for (size_t i = 0; seats && i < seats->arr.size() && i < static_cast<size_t>(kMemorySeats); i++) {
			const Json &s = seats->arr[i];
			RoomMemorySeat &m = e.seats[i];
			m.type = InRange(s.GetInt("type", -1), kClosed + 1);
			m.team = InRange(s.GetInt("team", -1), kMaxTeam);
			m.color = InRange(s.GetInt("color", -1), kMaxColor);
			m.custom = static_cast<uint32_t>(s.GetInt64("custom")) & 0xffffff;
			m.race = s.GetString("civ");
			m.ai = s.GetString("ai");
			m.bonus = s.GetString("bonus");
		}
		entries_.push_back(e);
	}
	return true;
}

std::string RoomMemoryStore::Dump() const
{
	Json rooms = Json::MakeArray();
	for (const RoomMemoryEntry &e : entries_) {
		Json j = Json::MakeObject();
		j.Set("map", Json::MakeString(e.map));
		j.Set("setup", Json::MakeString(e.setup));
		j.Set("local", Json::MakeNumber(e.localSeat));
		Json mods = Json::MakeObject();
		for (const auto &o : e.modOptions) mods.Set(o.first, Json::MakeNumber(o.second));
		j.Set("mods", mods);
		Json seats = Json::MakeArray();
		for (const RoomMemorySeat &m : e.seats) {
			Json s = Json::MakeObject();
			s.Set("type", Json::MakeNumber(m.type));
			if (m.team >= 0) s.Set("team", Json::MakeNumber(m.team));
			if (m.color >= 0) s.Set("color", Json::MakeNumber(m.color));
			if (m.custom) s.Set("custom", Json::MakeNumber(m.custom));
			if (!m.race.empty()) s.Set("civ", Json::MakeString(m.race));
			if (!m.ai.empty()) s.Set("ai", Json::MakeString(m.ai));
			if (!m.bonus.empty()) s.Set("bonus", Json::MakeString(m.bonus));
			seats.arr.push_back(s);
		}
		j.Set("seats", seats);
		rooms.arr.push_back(j);
	}
	Json root = Json::MakeObject();
	root.Set("rooms", rooms);
	return root.Dump();
}

const RoomMemoryEntry *RoomMemoryStore::Find(const std::string &map) const
{
	for (const RoomMemoryEntry &e : entries_) {
		if (e.map == map) return &e;
	}
	return nullptr;
}

void RoomMemoryStore::Put(const RoomMemoryEntry &e)
{
	const RoomMemoryEntry kept = e;
	entries_.erase(std::remove_if(entries_.begin(), entries_.end(), [&](const RoomMemoryEntry &o) { return o.map == kept.map; }), entries_.end());
	entries_.insert(entries_.begin(), kept);
	if (entries_.size() > kMax) entries_.resize(kMax);
}

bool RoomMemoryApplies(const RoomMemoryUse &use)
{
	return use.active && use.host && !use.league && !use.savedGame && !use.changingHost && !use.rejoining;
}

RoomMemoryAction RoomMemoryFlow::Step(const RoomMemoryInput &in, const RoomMemoryEntry *saved)
{
	const RoomMemoryEntry &now = in.current;
	if (now.map.empty()) {
		state_ = State::Idle;
		return RoomMemoryAction::None;
	}
	const bool otherMap = state_ == State::Idle || now.map != last_.map;
	const bool changed = otherMap || !(now == last_);
	if (changed || in.busy) since_ = in.now;
	last_ = now;
	if (in.manualSetup) {
		state_ = State::Settling;
		adopt_ = true;
		return RoomMemoryAction::None;
	}
	if (otherMap) {
		state_ = State::Settling;
		restored_ = false;
	}
	if (state_ == State::Restoring) {
		since_ = in.now;
		if (in.restoring) return RoomMemoryAction::None;
		state_ = State::Settling;
		restored_ = true;
		return RoomMemoryAction::None;
	}
	const uint32_t still = in.now - since_;
	if (state_ == State::Settling) {
		if (still < kSettleMs) return RoomMemoryAction::None;
		state_ = State::Tracking;
		hasBase_ = false;
		if (adopt_ || !saved) {
			adopt_ = restored_ = false;
			return RoomMemoryAction::None;
		}
		if (!restored_ && !in.ready && !(*saved == now)) {
			state_ = State::Restoring;
			return RoomMemoryAction::Restore;
		}
		restored_ = false;
		hasBase_ = true;
		base_ = now;
		return RoomMemoryAction::None;
	}
	if (still < kSaveMs || (hasBase_ && base_ == now)) return RoomMemoryAction::None;
	hasBase_ = true;
	base_ = now;
	return saved && *saved == now ? RoomMemoryAction::None : RoomMemoryAction::Save;
}

bool RoomMemoryFlow::Close(RoomMemoryEntry &out)
{
	const bool pending = state_ == State::Tracking && !(hasBase_ && base_ == last_);
	if (pending) out = last_;
	*this = RoomMemoryFlow();
	return pending;
}

void RoomSeatRestore::Start(const RoomMemoryEntry &e, int openLimit)
{
	*this = RoomSeatRestore();
	on_ = true;
	entry_ = e;
	limit_ = openLimit;
}

std::vector<RoomSeatMove> RoomSeatRestore::Step(const GameRoomSnapshot &g, uint32_t now)
{
	std::vector<RoomSeatMove> moves;
	if (!on_) return moves;
	if (!begun_) {
		begun_ = true;
		start_ = now;
		tick_ = now - kStepMs;
	}
	if (now - start_ > kGiveUpMs) {
		on_ = false;
		return moves;
	}
	if (g.busy || g.picker || now - tick_ < kStepMs) return moves;
	tick_ = now;

	auto push = [&](RoomSeatMove::Kind kind, int slot, int value) { moves.push_back({kind, slot, static_cast<uint32_t>(value)}); };
	auto type = [&](int slot, int want) {
		if (g.slots[slot].type == want || tries_[slot][RoomSeatMove::Type] >= 2) return;
		tries_[slot][RoomSeatMove::Type]++;
		push(RoomSeatMove::Type, slot, want);
	};
	auto movable = [&](int slot) {
		const GameRoomSlot &s = g.slots[slot];
		return s.exists && !s.scenario && !s.joining && !s.local && !Guest(s);
	};

	const int own = entry_.localSeat;
	if (own >= 0 && own != g.localSlot && InRange(g.localSlot, kMemorySeats) >= 0 && movable(own) && swaps_ < 2) {
		type(own, kOpen);
		if (moves.empty()) {
			swaps_++;
			if (!g.slots[own].used) push(RoomSeatMove::Swap, g.localSlot, own);
		}
		if (!moves.empty()) return moves;
	}

	int people = 0;
	for (const GameRoomSlot &s : g.slots) people += s.used && s.type == kPerson ? 1 : 0;
	for (int i = 0; i < kMemorySeats; i++) {
		int want = entry_.seats[i].type;
		if (want < 0 || !movable(i) || (want == kAi && !g.slots[i].aiAllowed)) continue;
		if (want == kOpen && limit_ > 0 && ++people > limit_) want = kClosed;
		type(i, want);
	}
	if (!moves.empty()) return moves;

	const std::vector<std::string> bonuses = BonusNames(g);
	for (int i = 0; i < kMemorySeats; i++) {
		const GameRoomSlot &s = g.slots[i];
		if (!s.used || s.scenario || s.joining || !(s.local || s.type == kAi)) continue;
		if (s.local && own < 0) continue;
		const RoomMemorySeat &m = entry_.seats[s.local ? own : i];
		if (!s.local && m.type != kAi) continue;
		auto field = [&](RoomSeatMove::Kind kind, int want, int have) {
			if (want < 0 || done_[i][kind]) return;
			if (want == have) {
				done_[i][kind] = true;
				return;
			}
			if (tries_[i][kind]++ < 3) push(kind, i, want);
		};
		if (s.type == kAi) field(RoomSeatMove::Ai, IndexOf(s.nameItems, m.ai), s.nameSel);
		if (s.fixedRace < 0) field(RoomSeatMove::Race, IndexOf(s.raceNames, m.race), s.race);
		field(RoomSeatMove::Team, InRange(m.team, g.teamChoices), s.team);
		field(RoomSeatMove::Color, m.color, s.color);
		field(RoomSeatMove::Bonus, IndexOf(bonuses, m.bonus), s.bonus);
		if (m.custom && !done_[i][RoomSeatMove::Custom]) {
			done_[i][RoomSeatMove::Custom] = true;
			moves.push_back({RoomSeatMove::Custom, i, m.custom});
		}
	}
	if (moves.empty()) on_ = false;
	return moves;
}
