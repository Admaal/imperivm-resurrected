// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "game/midmapshape.h"

#include <cstdint>
#include <cstring>

#include "addr/state.h"
#include "addr/world.h"
#include "core/log.h"
#include "core/midmap.h"
#include "game/gamehook.h"
#include "game/gamelayout.h"
#include "hooks/codepatch.h"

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

// The rows of a grid by its side and not by its logarithm, which are the same for the game's sizes: with 768 points it took them for 512,
// and the land came out in stripes. Each stub also does what its call covers.
__declspec(naked) void NoiseRowStub()
{
	__asm {
		imul eax, [esi+0x6c]
		mov edi, ebp
		fmul st, st(1)
		ret
	}
}

__declspec(naked) void NoiseFinestRowStub()
{
	__asm {
		imul ebx, [esi+0x6c]
		mov ecx, [esi]
		mov [esi+0x74], eax
		ret
	}
}

template <size_t N> bool CallAt(uintptr_t site, const uint8_t (&expected)[N], void (*stub)())
{
	uint8_t call[N];
	memset(call, 0x90, N);
	CallBytes(call, site, reinterpret_cast<uintptr_t>(stub));
	return PatchCode(site, expected, call, N);
}
}

void InstallMidMapShape(bool knownExe)
{
	if (!knownExe) return;
	if (!HookFunction(addr::kShapeToGrid, &HookShapeToGrid, &g_origShapeToGrid)) {
		g_origShapeToGrid = nullptr;
		LogE("room", "could not hook the shape of the random maps: a reduced large map comes out empty");
	}
	static const uint8_t kRow[] = {0xd3, 0xe0, 0x8b, 0xfd, 0xd8, 0xc9}, kFinestRow[] = {0xd3, 0xe3, 0x8b, 0x0e, 0x89, 0x46, 0x74};
	const bool row = CallAt(addr::kNoiseRowSite, kRow, &NoiseRowStub), finest = CallAt(addr::kNoiseFinestRowSite, kFinestRow, &NoiseFinestRowStub);
	if (!row || !finest) LogE("room", "the noise of the random maps is not the expected code: the land of a reduced large map comes out in stripes");
}
