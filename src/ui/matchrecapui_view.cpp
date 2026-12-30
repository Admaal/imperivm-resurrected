// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "ui/matchrecapui_view.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <map>
#include <memory>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "core/matchrecap.h"
#include "ui/fullscreen.h"
#include "ui/gameart.h"
#include "ui/leagueui.h"
#include "ui/widgets.h"

using namespace ui;

namespace gamemenuui {

namespace {
constexpr int kGap = 10, kBannerH = 58, kHeroW = 262, kMomentsW = 350, kPad = 14, kHeadH = 34;
constexpr BYTE kCardOpacity = 72;
constexpr COLORREF kGold = RGB(226, 184, 92), kWonBar = RGB(150, 108, 28), kLostBar = RGB(122, 18, 20), kOwnBar = RGB(214, 60, 58);
constexpr uint32_t kPortraitBack = 0x8a6426, kNobodyRgb = 0xb4afa5;
constexpr int kOnePlayerRow = 5;

const StatsPlayerInfo *PlayerOf(const View &v, int index)
{
	for (const StatsPlayerInfo &info : v.statsData->players) {
		if (info.index == index) return &info;
	}
	return nullptr;
}
std::string NameOf(const View &v, int index)
{
	const StatsPlayerInfo *info = PlayerOf(v, index);
	return info ? info->name : "-";
}
COLORREF ColorOf(const View &v, int index)
{
	const StatsPlayerInfo *info = PlayerOf(v, index);
	const uint32_t rgb = info ? info->rgb : kNobodyRgb;
	return RGB(rgb >> 16 & 255, rgb >> 8 & 255, rgb & 255);
}

COLORREF Mix(COLORREF a, COLORREF b, int part, int of)
{
	const auto one = [&](int from, int to) { return from + (to - from) * part / of; };
	return RGB(one(GetRValue(a), GetRValue(b)), one(GetGValue(a), GetGValue(b)), one(GetBValue(a), GetBValue(b)));
}

void Swatch(Painter &p, int x, int y, COLORREF c)
{
	p.Fill(x, y, 12, 12, pal::bg);
	p.Fill(x + 1, y + 1, 10, 10, c);
}

// The hero's portrait in its gold frame, `h` tall; an officer of the game when it has none.
void PaintPortrait(Painter &p, const View &v, const StoryHero *hero, int x, int y, int h)
{
	const auto at = hero ? v.portraits.find(hero->cls) : v.portraits.end();
	if (at == v.portraits.end() || !at->second) {
		DrawGameArt(p, x, y, h, "officer", GameArtLook::Faded);
		return;
	}
	const int ph = std::max(8, p.S(h)), pw = std::max(7, p.S(GameArtWidth(h)));
	static std::map<std::tuple<std::shared_ptr<const BattleImage>, int, int>, std::vector<uint32_t>> kept;
	if (kept.size() > 64) kept.clear();
	std::vector<uint32_t> &px = kept[std::make_tuple(at->second, pw, ph)];
	if (px.empty()) px = GameArtPixels(*at->second, kPortraitBack, GameArtLook::Tile, pw, ph);
	BlendPixels(p.dc, p.S(x), p.S(y), px.data(), pw, ph);
}

void Card(Painter &p, int x, int y, int w, int h, const char *label)
{
	PaintGlassCard(p, x, y, w, h, kCardOpacity);
	p.Font(4);
	p.Text(x + kPad, y + 8, w - 2 * kPad, 20, label, pal::redText);
}

int LastOf(const View &v, int player, StatMetric metric)
{
	const std::vector<StatSample> &samples = v.statsData->history.Samples(player);
	return samples.empty() ? 0 : samples.back().values[metric];
}

void PaintBanner(Painter &p, const View &v, const std::vector<const StatsPlayerInfo *> &players, int x, int y, int w)
{
	const bool won = v.story->won;
	const COLORREF from = won ? kWonBar : kLostBar;
	constexpr int kSteps = 248;
	for (int i = 0; i < kSteps; i++) p.Fill(x + w * i / kSteps, y, w * (i + 1) / kSteps - w * i / kSteps, kBannerH, Mix(from, pal::panel, i, kSteps));
	p.Fill(x, y, 6, kBannerH, won ? kGold : kOwnBar);
	p.Font(5);
	const std::string title = Tr(won ? "Victory" : "Defeat");
	const int titleW = p.TextWidth(title) + 12;
	TextAsIs(p, x + 24, y, titleW, kBannerH, title, pal::text);
	p.Font(3);
	uint32_t at = v.story->story.EndMs();
	for (const StatsElimination &e : StatsEliminations(v.statsData->history, v.statsData->players)) {
		const StatsPlayerInfo *info = PlayerOf(v, e.player);
		if (!at && !won && info && info->local) at = e.ms;
	}
	int left = x + 24 + titleW + 18;
	// Not known in a match that was loaded already over.
	if (at) {
		const std::string when = TrFmt(won ? "Won at %s" : "Out at %s", {StatsFormatTime(at)});
		TextAsIs(p, left, y, p.TextWidth(when) + 4, kBannerH, when, pal::text);
		left += p.TextWidth(when) + 30;
	}
	std::vector<const StatsPlayerInfo *> in;
	for (const StatsPlayerInfo *info : players) {
		if (StatsStillInGame(v.statsData->history, info->index)) in.push_back(info);
	}
	if (in.empty()) return;
	const std::string label = Tr("Still in:");
	TextAsIs(p, left, y, p.TextWidth(label) + 4, kBannerH, label, pal::textDim);
	left += p.TextWidth(label) + 12;
	const int right = x + w - 14;
	for (size_t i = 0; i < in.size(); i++) {
		const int nameW = std::min(p.TextWidth(in[i]->name) + 4, 150), rest = static_cast<int>(in.size() - i);
		// Those with no room are told by how many they are.
		if (left + 18 + nameW > right - (rest > 1 ? 36 : 0)) {
			TextAsIs(p, left, y, 40, kBannerH, "+" + std::to_string(rest), pal::textDim);
			break;
		}
		Swatch(p, left, y + kBannerH / 2 - 6, ColorOf(v, in[i]->index));
		TextAsIs(p, left + 18, y, nameW, kBannerH, in[i]->name, pal::text);
		left += 18 + nameW + 14;
	}
}

void PaintHero(Painter &p, const View &v, int x, int y, int h)
{
	Card(p, x, y, kHeroW, h, "Hero of the match");
	const StoryHero *hero = v.story->story.BestHero();
	const int artH = 156, artX = x + (kHeroW - GameArtWidth(artH)) / 2;
	PaintPortrait(p, v, hero, artX, y + kHeadH, artH);
	constexpr UINT kMiddle = DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS;
	int at = y + kHeadH + artH + 6;
	if (!hero) {
		p.Font(3);
		p.TextWrapped(x + kPad, at + 6, kHeroW - 2 * kPad, h - (at - y) - 10, "No hero's army killed anyone.", pal::textDim, DT_CENTER);
		return;
	}
	p.Font(2);
	TextAsIs(p, x + 8, at, kHeroW - 16, 30, hero->name.empty() ? "-" : hero->name, kGold, kMiddle);
	at += 30;
	p.Font(3);
	const std::string owner = NameOf(v, hero->owner);
	const int ownerW = std::min(p.TextWidth(owner) + 4, kHeroW - 2 * kPad - 18), ownerX = x + (kHeroW - ownerW - 18) / 2;
	Swatch(p, ownerX, at + 4, ColorOf(v, hero->owner));
	TextAsIs(p, ownerX + 18, at, ownerW, 20, owner, pal::text);
	at += 24;
	const struct {
		std::string value;
		const char *label;
	} facts[] = {{std::to_string(hero->level), "level"}, {std::to_string(hero->kills), "kills with their army"}};
	for (int i = 0; i < 2; i++) {
		const int fx = i ? x + 82 : x + 8, fw = i ? kHeroW - 90 : 74;
		p.Font(2);
		TextAsIs(p, fx, at, fw, 26, facts[i].value, pal::text, kMiddle);
		p.Font(3);
		p.Text(fx, at + 24, fw, 18, facts[i].label, pal::textDim, kMiddle);
	}
}

void PaintAgainst(Painter &p, const View &v, const std::vector<const StatsPlayerInfo *> &players, int x, int y, int w, int h)
{
	Card(p, x, y, w, h, "You against the best");
	int local = -1;
	for (const StatsPlayerInfo *info : players) {
		if (info->local) local = info->index;
	}
	static const struct {
		const char *label;
		StatMetric metric;
	} kLines[] = {{"Score", kStatScore}, {"Killed", kStatKilled}, {"Largest army", kStatUnitsMax}, {"Total gold", kStatGoldTotal}, {"Highest level", kStatLevelMax}};
	const int rows = static_cast<int>(std::size(kLines)), rowH = (h - kHeadH - 4) / rows;
	for (int i = 0; i < rows; i++) {
		std::vector<RecapValue> values;
		for (const StatsPlayerInfo *info : players) values.push_back({info->index, LastOf(v, info->index, kLines[i].metric)});
		const RecapStanding s = RecapStandingOf(values, local);
		const int ry = y + kHeadH + i * rowH, tx = x + kPad, tw = w - 2 * kPad;
		if (i) p.Fill(tx, ry, tw, 1, pal::hairline);
		p.Font(3);
		p.Text(tx, ry + 4, 130, 22, kLines[i].label, pal::textDim);
		if (s.place) {
			p.Font(1);
			TextAsIs(p, tx + 132, ry + 4, 70, 22, StatsFormatShort(s.value), pal::text, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
			p.Font(3);
			TextAsIs(p, tx + tw - 90, ry + 4, 90, 22, TrFmt("%s of %s", {std::to_string(s.place), std::to_string(players.size())}), s.place == 1 ? kGold : pal::text,
				DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
		}
		const int barY = ry + 32, barW = tw - 150;
		p.Fill(tx, barY, barW, 8, pal::well);
		const int filled = static_cast<int>(s.part * barW);
		p.Fill(tx, barY, s.part > 0 ? std::max(2, filled) : 0, 8, s.place == 1 ? kGold : kOwnBar);
		if (s.bestPlayer < 0 || s.best <= 0) continue;
		p.Font(3);
		Swatch(p, tx + barW + 10, barY - 2, ColorOf(v, s.bestPlayer));
		TextAsIs(p, tx + barW + 26, barY - 7, 76, 22, NameOf(v, s.bestPlayer), pal::textDim);
		TextAsIs(p, tx + tw - 48, barY - 7, 48, 22, StatsFormatShort(s.best), pal::textDim, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
	}
}

std::string TextOf(const View &v, const RecapMoment &m)
{
	switch (m.kind) {
	case kRecapOut: return TrFmt("%s was eliminated", {NameOf(v, m.player)});
	case kRecapBiggest: return TrFmt("Biggest battle: %s dead", {std::to_string(m.deaths)});
	case kRecapBattle: return TrFmt("Large battle: %s dead", {std::to_string(m.deaths)});
	case kRecapFirst: return TrFmt("%s makes the first conquest", {NameOf(v, m.player)});
	default: break;
	}
	return m.other >= 0 ? TrFmt("%s takes a fortress from %s", {NameOf(v, m.player), NameOf(v, m.other)}) : TrFmt("%s takes a fortress", {NameOf(v, m.player)});
}

const char *ArtOf(RecapKind kind)
{
	switch (kind) {
	case kRecapOut: return "skull";
	case kRecapBiggest:
	case kRecapBattle: return "battle";
	case kRecapCity: return "townhall";
	default: return "standard";
	}
}

void PaintMoments(Painter &p, const View &v, int x, int y, int h)
{
	Card(p, x, y, kMomentsW, h, "Key moments");
	// The players' own eliminations only: a wild tribe is not told of.
	std::vector<StatsElimination> out;
	for (const StatsElimination &e : StatsEliminations(v.statsData->history, v.statsData->players)) {
		const bool listed = v.statsPlayers.empty() || std::find(v.statsPlayers.begin(), v.statsPlayers.end(), e.player) != v.statsPlayers.end();
		if (listed) out.push_back(e);
	}
	const std::vector<RecapMoment> moments = RecapMoments(v.story->story, out);
	if (moments.empty()) {
		p.Font(3);
		p.TextWrapped(x + kPad, y + kHeadH + 4, kMomentsW - 2 * kPad, 60, "Nothing worth telling happened.", pal::textDim);
		return;
	}
	const int rowH = (h - kHeadH - 4) / static_cast<int>(kRecapMoments);
	int ry = y + kHeadH;
	for (const RecapMoment &m : moments) {
		const bool hot = p.Hover(x + 1, ry, kMomentsW - 2, rowH, v.mouseX, v.mouseY);
		if (hot) PaintTint(p, x + 1, ry, kMomentsW - 2, rowH, pal::selected, 80);
		p.Font(3);
		TextAsIs(p, x + kPad, ry, 54, rowH, StatsFormatTime(m.ms), pal::textDim);
		DrawGameArtAt(p, x + kPad + 70, ry + rowH / 2, rowH - 8, ArtOf(m.kind), GameArtLook::Coin);
		if (m.player >= 0) Swatch(p, x + kPad + 92, ry + rowH / 2 - 6, ColorOf(v, m.player));
		const int tx = x + kPad + (m.player >= 0 ? 110 : 92);
		TextAsIs(p, tx, ry, x + kMomentsW - 24 - tx, rowH, TextOf(v, m), m.kind == kRecapBiggest ? kGold : pal::text);
		p.ArrowRight(x + kMomentsW - 18, ry + rowH / 2 - 4, 5, 8, hot ? pal::text : pal::textDim);
		p.AddHit(x + 1, ry, kMomentsW - 2, rowH, kActRecapMoment, static_cast<int>(m.ms));
		ry += rowH;
	}
}

void PaintPlayers(Painter &p, const View &v, std::vector<const StatsPlayerInfo *> players, int x, int y, int w, int h)
{
	if (players.empty()) return;
	const auto score = [&](const StatsPlayerInfo *info) { return LastOf(v, info->index, kStatScore); };
	std::stable_sort(players.begin(), players.end(), [&](const StatsPlayerInfo *a, const StatsPlayerInfo *b) { return score(a) > score(b); });
	const int n = static_cast<int>(players.size()), rows = n > kOnePlayerRow ? 2 : 1, cols = (n + rows - 1) / rows;
	const int cw = std::min((w - (cols - 1) * kGap) / cols, 320), ch = (h - (rows - 1) * 6) / rows;
	for (int i = 0; i < n; i++) {
		const StatsPlayerInfo &info = *players[i];
		const int cx = x + (i % cols) * (cw + kGap), cy = y + (i / cols) * (ch + 6);
		PaintGlassCard(p, cx, cy, cw, ch, kCardOpacity);
		if (info.local) {
			PaintTint(p, cx + 1, cy + 1, cw - 2, ch - 2, kGold, 34);
			p.Frame(cx, cy, cw, ch, kGold);
		}
		p.Fill(cx, cy, cw, 3, ColorOf(v, info.index));
		const StoryHero *hero = v.story->story.BestHeroOf(info.index);
		const int artH = ch - 13, artX = cx + 6, tx = artX + GameArtWidth(artH) + 9, tw = cx + cw - 8 - tx;
		PaintPortrait(p, v, hero, artX, cy + 8, artH);
		const bool in = StatsStillInGame(v.statsData->history, info.index);
		const std::string place = std::to_string(i + 1);
		p.Font(3);
		TextAsIs(p, tx + tw - 16, cy + 5, 16, 18, place, i ? pal::textDim : kGold, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
		TextAsIs(p, tx, cy + 5, tw - 18, 18, info.name, in ? pal::text : pal::textDim);
		const std::string points = TrFmt("%s points", {StatsFormatShort(score(&info))}), kills = hero ? TrFmt("%s kills", {std::to_string(hero->kills)}) : std::string();
		if (rows > 1) {
			TextAsIs(p, tx, cy + 23, tw, 18, hero ? hero->name + " \xC2\xB7 " + kills : points, hero ? kGold : pal::textDim);
			continue;
		}
		TextAsIs(p, tx, cy + 25, tw, 18, points, pal::textDim);
		if (!hero) continue;
		TextAsIs(p, tx, cy + 47, tw, 20, hero->name, kGold);
		TextAsIs(p, tx, cy + 67, tw, 18, kills, pal::textDim);
	}
}
}

std::vector<std::string> RecapHeroClasses(const MatchStory &story)
{
	std::vector<std::string> out;
	for (int i = 0; i < kStoryPlayers; i++) {
		const StoryHero *hero = story.BestHeroOf(i);
		if (hero && !hero->cls.empty()) out.push_back(hero->cls);
	}
	return out;
}

void PaintRecap(Painter &p, const View &v, const std::vector<const StatsPlayerInfo *> &players, int x, int y, int w, int h)
{
	constexpr int kPlayersH = 96;
	PaintBanner(p, v, players, x, y, w);
	const int midY = y + kBannerH + kGap, midH = h - kBannerH - kPlayersH - 2 * kGap;
	const int againstX = x + kHeroW + kGap, momentsX = x + w - kMomentsW;
	PaintHero(p, v, x, midY, midH);
	PaintAgainst(p, v, players, againstX, midY, momentsX - kGap - againstX, midH);
	PaintMoments(p, v, momentsX, midY, midH);
	PaintPlayers(p, v, players, x, y + h - kPlayersH, w, kPlayersH);
}

}
