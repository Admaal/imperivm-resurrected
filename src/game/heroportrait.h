// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#pragma once
#include <memory>
#include <string>

#include "game/battlelist.h"

// Game thread: the portrait the game shows of the heroes of a class, as the mods have it; null without one. Read once.
std::shared_ptr<const BattleImage> HeroPortrait(const std::string &cls);
