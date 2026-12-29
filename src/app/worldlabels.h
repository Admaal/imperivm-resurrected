// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

// Short texts (the respawn timers of the continuous zoom, the names of the owners) lettered for the card: in UTF-8, white or each in its own
// colour (0xRRGGBB, as many as texts) in a black rim of a pixel, each in a cell
// of a picture of premultiplied BGRA. Render thread only.
struct WorldLabels {
	std::vector<uint32_t> pixels;
	int w = 0, h = 0, cellH = 0;
	// Where each text is in the picture, and how wide.
	struct Cell {
		int x = 0, y = 0, w = 0;
	};
	std::vector<Cell> cells;
};

// `px`: the letters' height in the picture. False when Windows could not draw them.
bool WorldLabelsMake(const std::vector<std::string> &texts, const std::vector<uint32_t> &colors, int px, WorldLabels &out);
