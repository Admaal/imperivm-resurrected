// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#pragma once
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "game/gameroom.h"

// What the host left in the room of each map, put back when the map is chosen again.
constexpr int kMemorySeats = 8;

// Lists are kept by the text of their choice: its place depends on the mods in use.
struct RoomMemorySeat {
	// 0 open (or taken by a person), 1 AI, 2 closed; -1 the map has no such seat.
	int type = -1;
	int team = -1;
	int color = -1;
	uint32_t custom = 0;
	std::string race, ai, bonus;
	bool operator==(const RoomMemorySeat &o) const;
};

struct RoomMemoryEntry {
	std::string map;
	// The options of the game, as the setups write them; the mods' own by their id, whose bits move.
	std::string setup;
	std::map<std::string, int> modOptions;
	int localSeat = -1;
	RoomMemorySeat seats[kMemorySeats];
	bool operator==(const RoomMemoryEntry &o) const;
};

// Empty while no map is chosen. A map played alone and with others has two memories: alone the AIs take the seats of the friends.
std::string RoomMemoryMapKey(const GameRoomSnapshot &g);
// The map and the seats. Without `colors` (the team colours are giving them) they are left out.
RoomMemoryEntry RoomMemoryCapture(const GameRoomSnapshot &g, const uint32_t custom[kMemorySeats], bool colors);

// The last maps used, the newest first.
class RoomMemoryStore {
public:
	static constexpr size_t kMax = 300;
	// False, and nothing kept, for a damaged text.
	bool Parse(const std::string &text);
	std::string Dump() const;
	const RoomMemoryEntry *Find(const std::string &map) const;
	void Put(const RoomMemoryEntry &e);
	size_t Size() const { return entries_.size(); }

private:
	std::vector<RoomMemoryEntry> entries_;
};

struct RoomMemoryUse {
	bool active = false, host = false;
	bool league = false, savedGame = false, changingHost = false, rejoining = false;
};
bool RoomMemoryApplies(const RoomMemoryUse &use);

enum class RoomMemoryAction { None, Restore, Save };

struct RoomMemoryInput {
	RoomMemoryEntry current;
	// The room is moving: the scenario selector is open or a seat is changing.
	bool busy = false;
	// The player loaded a setup by hand, which is being put.
	bool manualSetup = false;
	// Ready in a network room: the rows are locked.
	bool ready = false;
	// What Restore started is not finished.
	bool restoring = false;
	uint32_t now = 0;
};

// When to put a map's memory back and when to save what the player changes. The game sets its own seats when the map changes: nothing
// is saved until the room is still again.
class RoomMemoryFlow {
public:
	static constexpr uint32_t kSettleMs = 700, kSaveMs = 500;
	RoomMemoryAction Step(const RoomMemoryInput &in, const RoomMemoryEntry *saved);
	// The room closes: true when a change of the player was still to be saved, in `out`.
	bool Close(RoomMemoryEntry &out);
	bool Restoring() const { return state_ == State::Restoring; }

private:
	enum class State { Idle, Settling, Restoring, Tracking };
	State state_ = State::Idle;
	RoomMemoryEntry last_, base_;
	bool hasBase_ = false, adopt_ = false, restored_ = false;
	uint32_t since_ = 0;
};

struct RoomSeatMove {
	enum Kind { Swap, Type, Ai, Race, Team, Color, Bonus, Custom } kind = Type;
	int slot = 0;
	uint32_t value = 0;
};

// The remembered seats put back a few changes at a time, since the room is read again after each.
class RoomSeatRestore {
public:
	static constexpr uint32_t kStepMs = 400, kGiveUpMs = 10000;
	// `openLimit`: the seats for people the room was created with, 0 for no limit.
	void Start(const RoomMemoryEntry &e, int openLimit);
	void Stop() { on_ = false; }
	bool On() const { return on_; }
	std::vector<RoomSeatMove> Step(const GameRoomSnapshot &g, uint32_t now);

private:
	bool on_ = false, begun_ = false;
	RoomMemoryEntry entry_;
	int limit_ = 0, swaps_ = 0;
	uint32_t start_ = 0, tick_ = 0;
	int tries_[kMemorySeats][8] = {};
	bool done_[kMemorySeats][8] = {};
};
