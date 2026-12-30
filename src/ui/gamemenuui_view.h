// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#pragma once
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "game/battlelist.h"
#include "game/gamestats.h"
#include "game/storywatch.h"
#include "ui/statsview.h"
#include "ui/uikit.h"

namespace ui { struct PanelRender; }

namespace gamemenuui {

enum Action { kActNone, kActButton, kActYes, kActNo, kActStats, kActSteam, kActTable, kActMatchTab, kActStoryPlay, kActStoryBar, kActStoryBattle, kActRecapMoment };
// The tabs of a match of the player that is over, before those of its figures (ui/statsview.h).
enum MatchTab { kTabRecap, kTabMap, kTabFigures };

struct Row {
	int id = 0;
	std::string label;
	// The one of the row of buttons under the board, where a word has to do.
	std::string shortLabel;
	bool enabled = true;
	bool strong = false;
	bool startsGroup = false;
};

// Where the story of the match is: stopped at `at`, or playing from there since then (GetTickCount64).
struct StoryPlayback {
	uint32_t at = 0xffffffffu;
	bool playing = false;
	uint64_t since = 0;
	// While the mouse holds its bar, the bar's edges in pixels of the screen.
	int dragLeft = 0, dragRight = 0;
};

struct MatchTabs {
	int tab = kTabRecap;
	StoryPlayback story;
};

struct View {
	int mouseX = -1, mouseY = -1;
	std::string title = "MENU";
	int titleSpacing = 6;
	std::vector<std::string> notes;
	std::vector<Row> rows;
	std::string question;
	ui::StatsFilters stats;
	MatchTabs match;
	std::vector<int> statsPlayers;
	// The Steam account of the players that is known, by their index.
	std::map<int, uint64_t> ids;
	std::shared_ptr<const StatsSnapshot> statsData;
	// Null until the player's match is over.
	std::shared_ptr<const StoryView> story;
	// The heroes' portraits by their class (game/heroportrait.h).
	std::map<std::string, std::shared_ptr<const BattleImage>> portraits;
};

constexpr int kMenuW = 460, kConfirmW = 560, kConfirmH = 220, kStatsW = 1240, kStatsH = 800, kBoardW = 1240;
constexpr int kStatsClose = 8;

int MenuHeight(const View &v);
// The end of a game goes with its board, unless there is nothing to put on it.
bool HasBoard(const View &v);
int BoardHeight(const View &v);
void PaintEndBoard(ui::Painter &p, const View &v);
void PaintMenu(ui::Painter &p, const View &v);
void PaintConfirm(ui::Painter &p, const View &v);
void PaintStatistics(ui::Painter &p, const View &v);

}
