// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#pragma once
#include <cstdint>

typedef bool (*ObjExists_t)(char *obj);

// Obj::<question>() from a script, whose stack ends in the object asked about: the handle and the offset of the reference. A squad or a
// variable keeps the handle of what died, and the game gives that handle to something else, which may not be an object of the map at all;
// its fields are then read where they are not. Answers "no" for the game in that case, as it leaves a bool on the stack, and returns true.
// Otherwise nothing changes and the game answers; also with a free handle, which it reports to the script itself.
inline bool AnswerNoIfGone(int *sp, char *const *handles, ObjExists_t exists)
{
	char *top = reinterpret_cast<char *>(static_cast<intptr_t>(*sp));
	char *base = handles[*reinterpret_cast<unsigned *>(top - 8) & 0xffff];
	char *obj = base ? base + *reinterpret_cast<int *>(top - 4) : nullptr;
	if (!obj || exists(obj)) return false;
	top[-8] = 0;
	*sp -= 7;
	return true;
}

// Where a unit walks to when a script sends it to an object: nowhere if the target is gone and its handle was given to something else.
inline char *TargetUnlessGone(char *target, ObjExists_t exists)
{
	return target && exists(target) ? target : nullptr;
}
