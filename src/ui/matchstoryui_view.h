// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#pragma once
#include "ui/gamemenuui_view.h"

// The "Map" of the statistics: the match played over its land, with its biggest battle and its best hero (core/matchstory.h).
namespace gamemenuui {

void PaintStory(ui::Painter &p, const View &v, int x, int y, int w, int h);
// A click on its button, its bar or its battle, with the mouse at `mouseX` of the screen and `rect` what it pressed.
void StoryClick(View &v, int action, const RECT &rect, int mouseX);
void StoryDrag(View &v, int mouseX);

}
