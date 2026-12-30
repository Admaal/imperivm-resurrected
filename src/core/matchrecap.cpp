// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "core/matchrecap.h"

#include <algorithm>

namespace {
// How the minimap marks a town (game/minimap.h, kDotCity).
const uint8_t kTown = 5;
const size_t kMostBattles = 3;

struct Weighed {
	RecapMoment moment;
	// Of the same kind, the larger stays.
	uint32_t weight = 0;
};

bool Space(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }

// The first attribute `name` in the text from `at`, wherever its tag is: its value, or empty.
std::string AttributeOf(const std::string &xml, const std::string &name)
{
	for (size_t at = xml.find(name); at != std::string::npos; at = xml.find(name, at + 1)) {
		if (!at || !Space(xml[at - 1])) continue;
		size_t i = at + name.size();
		while (i < xml.size() && Space(xml[i])) i++;
		if (i >= xml.size() || xml[i] != '=') continue;
		i++;
		while (i < xml.size() && Space(xml[i])) i++;
		if (i >= xml.size() || (xml[i] != '"' && xml[i] != '\'')) continue;
		const size_t end = xml.find(xml[i], i + 1);
		return end == std::string::npos ? std::string() : xml.substr(i + 1, end - i - 1);
	}
	return {};
}
}

std::vector<RecapMoment> RecapMoments(const MatchStory &story, const std::vector<StatsElimination> &eliminations, size_t most)
{
	std::vector<Weighed> all;
	for (const StatsElimination &e : eliminations) all.push_back({{e.ms, kRecapOut, e.player, -1, 0}, e.ms});

	std::vector<int> owners;
	for (const StoryPlace &p : story.Places()) owners.push_back(p.owner);
	// A story told from the middle does not know who was the first.
	bool first = !story.FromMs();
	for (const StoryCapture &c : story.Captures()) {
		const int before = owners[c.place];
		owners[c.place] = c.owner;
		if (c.owner < 0) continue;
		const bool town = story.Places()[c.place].kind == kTown;
		if (town || first) all.push_back({{c.ms, town ? kRecapCity : kRecapFirst, c.owner, before, 0}, c.ms});
		first = false;
	}

	std::vector<const StoryBattle *> battles;
	for (const StoryBattle &b : story.Battles()) {
		if (b.deaths >= kStoryBattleDeaths) battles.push_back(&b);
	}
	std::stable_sort(battles.begin(), battles.end(), [](const StoryBattle *a, const StoryBattle *b) { return a->deaths > b->deaths; });
	for (size_t i = 0; i < battles.size() && i < kMostBattles; i++) {
		all.push_back({{battles[i]->fromMs, i ? kRecapBattle : kRecapBiggest, -1, -1, battles[i]->deaths}, battles[i]->deaths});
	}

	std::stable_sort(all.begin(), all.end(), [](const Weighed &a, const Weighed &b) {
		return a.moment.kind != b.moment.kind ? a.moment.kind < b.moment.kind : a.weight > b.weight;
	});
	if (all.size() > most) all.resize(most);
	std::vector<RecapMoment> out;
	for (const Weighed &w : all) out.push_back(w.moment);
	std::stable_sort(out.begin(), out.end(), [](const RecapMoment &a, const RecapMoment &b) { return a.ms != b.ms ? a.ms < b.ms : a.kind > b.kind; });
	return out;
}

RecapStanding RecapStandingOf(const std::vector<RecapValue> &values, int player)
{
	RecapStanding out;
	bool there = false;
	for (const RecapValue &v : values) {
		if (out.bestPlayer < 0 || v.value > out.best || (v.value == out.best && v.player == player)) {
			out.best = v.value;
			out.bestPlayer = v.player;
		}
		if (v.player != player) continue;
		there = true;
		out.value = v.value;
	}
	if (!there) return out;
	out.place = 1 + static_cast<int>(std::count_if(values.begin(), values.end(), [&](const RecapValue &v) { return v.value > out.value; }));
	if (out.value > 0 && out.best > 0) out.part = static_cast<float>(static_cast<double>(out.value) / out.best);
	return out;
}

std::string RecapIconOf(const std::string &classXml)
{
	std::string xml = classXml;
	for (size_t at = xml.find("<!--"); at != std::string::npos; at = xml.find("<!--", at)) {
		const size_t end = xml.find("-->", at);
		xml.erase(at, end == std::string::npos ? std::string::npos : end + 3 - at);
	}
	const std::string icon = AttributeOf(xml, "icon");
	return icon.find("..") != std::string::npos || icon.find(':') != std::string::npos ? std::string() : icon;
}
