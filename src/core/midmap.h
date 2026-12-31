// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#pragma once
#include <string>

// A random map between the game's medium (16384 units a side) and large (32768): the large one with a rule of the room.
constexpr int kMidMapSide = 24576;
constexpr int kLargeMapSide = 32768;
// A bit of the room's flags: BuildGameSettings (006dbba0) reads 1 to 9 and the mod's rules start at 16.
constexpr unsigned kRuleMidMap = 0x400;
// The host's text for the others, sent only when the map is the reduced one.
constexpr char kMidMapPublished[] = "Reduced map";

// The generator's grids have a point every 32 units; the shape of a map is drawn on one of 512 x 512 and taken to the map's.
constexpr int kShapeSide = 512;
constexpr int kMidMapGrid = kMidMapSide / 32;

int MapSideFor(bool random, int side, unsigned rules);

const char kPlaceObjectsPath[] = "data/randommap/placeobjects.xml";
// The generator places the villages, outposts and the rest from the <PlaceGameObjects> whose mapsize is the map's side, and nothing
// without one. Adds the one of kMidMapSide, between those of the medium and the large maps in `xml` with what the mods put in them.
// Returns how many kinds of object it has; 0, and `xml` as it was, when it already had one or misses either of the two.
int AddMidMapBlock(std::string &xml);

// A square grid of `from` points a side taken to one of `to`, each point between the four around its place.
void StretchGrid(const float *grid, int from, float *out, int to);
