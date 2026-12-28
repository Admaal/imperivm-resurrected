// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Imperivm Resurrected contributors
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "hooks/teachtarget.h"

#include <cstdint>

#include "addr/world.h"
#include "core/log.h"
#include "hooks/codepatch.h"

// Druid::FindUnitBelowILevel leaves a unit it cannot take (flag 0x4000000) by a jump past the FFFFh that says there is none: the script gets
// the low half of an address of the stack as the unit's handle. The jump goes to where the other ways out do, four bytes before.
void InstallTeachTargetFix(bool knownExe)
{
	if (!knownExe) return;
	const uint8_t past[] = {0x75, 0xe7, 0x66, 0x8b, 0x56, 0x08}, none[] = {0x75, 0xe3, 0x66, 0x8b, 0x56, 0x08};
	if (PatchCode(addr::kTeachTargetSkipJump, past, none, sizeof(past))) LogI("game", "enchantresses: with nobody to teach, they are told so");
	else LogW("game", "enchantresses: the code that finds who to teach is not the expected one");
}
