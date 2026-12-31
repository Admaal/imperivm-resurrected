// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "game/midmapshape.h"

#include "addr/state.h"
#include "addr/world.h"
#include "core/log.h"
#include "core/midmap.h"
#include "game/gamehook.h"
#include "game/gamelayout.h"

namespace {
const size_t kShapeHeights = 0x38, kGridHeights = 0, kGridSide = 0x6c;

typedef void *(__fastcall *ShapeToGrid_t)(char *shape, void *edx, char *grid);
ShapeToGrid_t g_origShapeToGrid = nullptr;

void *__fastcall HookShapeToGrid(char *shape, void *edx, char *grid)
{
	void *error = g_origShapeToGrid(shape, edx, grid);
	if (!error || error != *reinterpret_cast<void *const *>(addr::kErrorBadParams) || At<int>(grid, kGridSide) != kMidMapGrid) return error;
	const float *heights = At<const float *>(shape, kShapeHeights);
	float *out = At<float *>(grid, kGridHeights);
	if (!heights || !out) return error;
	StretchGrid(heights, kShapeSide, out, kMidMapGrid);
	LogI("room", "random map: its shape taken to %d x %d points", kMidMapGrid, kMidMapGrid);
	return nullptr;
}
}

void InstallMidMapShape(bool knownExe)
{
	if (!knownExe) return;
	if (!HookFunction(addr::kShapeToGrid, &HookShapeToGrid, &g_origShapeToGrid)) {
		g_origShapeToGrid = nullptr;
		LogE("room", "could not hook the shape of the random maps: a reduced large map comes out empty");
	}
}
