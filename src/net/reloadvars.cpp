// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "net/reloadvars.h"

std::string ReloadVariables(const std::string &state, size_t head, size_t settings)
{
	return state.size() > head && state.size() - head > settings ? state.substr(head + settings) : std::string();
}

bool ReloadVariablesRead(const std::string &text, Json &variables)
{
	return !text.empty() && Json::Parse(text, variables) && variables.type == Json::Object;
}
