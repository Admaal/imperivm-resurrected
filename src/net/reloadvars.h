// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#pragma once
#include <cstddef>
#include <string>

#include "core/json.h"

// The variables of the mods, in the game everybody loads again when a player comes back or the games were no longer the same. The host's go at the
// end of the state it sends, after its settings: a match that starts online clears them, and the save itself does not have them.

// As they came, after the first `head` bytes of the state and its settings; empty if none came.
std::string ReloadVariables(const std::string &state, size_t head, size_t settings);
// False if there are none or they can not be read, on every computer the same as they all got the same bytes.
bool ReloadVariablesRead(const std::string &text, Json &variables);
