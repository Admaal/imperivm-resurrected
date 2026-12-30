// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#pragma once
#include <string>
#include <vector>

#include "ui/gamemenuui_view.h"

// The "Summary" of the statistics once the player's match is over: how it ended, the hero of the match, the player against the best, the
// key moments and everyone with their best hero.
namespace gamemenuui {

// `players`: those of the match, as the rail lists them.
void PaintRecap(ui::Painter &p, const View &v, const std::vector<const StatsPlayerInfo *> &players, int x, int y, int w, int h);
// The classes of the heroes it shows, whose portraits View::portraits is to have.
std::vector<std::string> RecapHeroClasses(const MatchStory &story);

}
