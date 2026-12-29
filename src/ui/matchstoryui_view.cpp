// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "ui/matchstoryui_view.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "game/minimap.h"
#include "ui/fullscreen.h"
#include "ui/widgets.h"

using namespace ui;

namespace gamemenuui {

namespace {
constexpr int kCardW = 270, kGap = 12, kBarH = 34, kPlayW = 110, kTimeW = 132;
constexpr BYTE kCardOpacity = 72;
constexpr uint32_t kNobodyRgb = 0xb4afa5, kNoLand = 0x1c1a17;
// The design width of the minimap its marks are drawn for is 300: this one is larger.
constexpr float kMarkUnit = 1.4f;

struct Span {
	uint32_t from = 0, to = 0;
};
Span SpanOf(const View &v) { return {v.story->story.FromMs(), std::max(v.story->story.FromMs(), v.story->lastMs)}; }

uint32_t MomentOf(const View &v)
{
	const Span s = SpanOf(v);
	const StoryPlayback &play = v.stats.story;
	if (!play.playing) return std::clamp(play.at, s.from, s.to);
	return StoryPlayedTo(play.at, static_cast<uint32_t>(std::min<ULONGLONG>(GetTickCount64() - play.since, 0xffffffffu)), s.from, s.to);
}

const StatsPlayerInfo *PlayerOf(const View &v, int index)
{
	for (const StatsPlayerInfo &info : v.statsData->players) {
		if (info.index == index) return &info;
	}
	return nullptr;
}
uint32_t RgbOf(const View &v, int index)
{
	const StatsPlayerInfo *info = PlayerOf(v, index);
	return info ? info->rgb : kNobodyRgb;
}
COLORREF ColorOf(uint32_t rgb) { return RGB(rgb >> 16 & 255, rgb >> 8 & 255, rgb & 255); }

struct Bounds {
	double x0 = 0, y0 = 0, w = 1, h = 1;
};
// The land's, or without it what holds the settlements.
Bounds BoundsOf(const StoryView &view)
{
	if (const LandSketch *land = view.land.sketch.get(); land && land->w > 0 && land->h > 0) {
		return {static_cast<double>(view.land.x0), static_cast<double>(view.land.y0), static_cast<double>(land->w) * land->scale, static_cast<double>(land->h) * land->scale};
	}
	const std::vector<StoryPlace> &places = view.story.Places();
	double left = places[0].x, right = left, top = places[0].y, bottom = top;
	for (const StoryPlace &p : places) {
		left = std::min<double>(left, p.x);
		right = std::max<double>(right, p.x);
		top = std::min<double>(top, p.y);
		bottom = std::max<double>(bottom, p.y);
	}
	const double margin = std::max({(right - left) * 0.08, (bottom - top) * 0.08, 500.0});
	return {left - margin, top - margin, right - left + 2 * margin, bottom - top + 2 * margin};
}

// The land at w x h pixels, a little dimmed for the marks to be read over it. Made again only when it is another or of another size.
const std::vector<uint32_t> &LandAt(const std::shared_ptr<const LandSketch> &land, int w, int h)
{
	static std::shared_ptr<const LandSketch> made;
	static int madeW = 0, madeH = 0;
	static std::vector<uint32_t> px;
	if (made == land && madeW == w && madeH == h && !px.empty()) return px;
	made = land;
	madeW = w;
	madeH = h;
	px.assign(static_cast<size_t>(w) * h, 0xff000000u | kNoLand);
	if (!land || land->w <= 0 || land->h <= 0 || land->texels.size() < static_cast<size_t>(land->w) * land->h) return px;
	for (int y = 0; y < h; y++) {
		const int y0 = static_cast<int>(static_cast<int64_t>(y) * land->h / h), y1 = std::max(y0 + 1, static_cast<int>(static_cast<int64_t>(y + 1) * land->h / h));
		for (int x = 0; x < w; x++) {
			const int x0 = static_cast<int>(static_cast<int64_t>(x) * land->w / w), x1 = std::max(x0 + 1, static_cast<int>(static_cast<int64_t>(x + 1) * land->w / w));
			unsigned sum[3] = {}, n = 0;
			for (int j = y0; j < y1; j++) {
				for (int i = x0; i < x1; i++) {
					const uint16_t t = land->texels[static_cast<size_t>(j) * land->w + i];
					if (!(t & 0x8000)) continue;
					for (int c = 0; c < 3; c++) sum[c] += t >> (10 - 5 * c) & 31;
					n++;
				}
			}
			if (!n) continue;
			uint32_t rgb = 0;
			for (const unsigned c : sum) rgb = rgb << 8 | c * 255 * 4 / (31 * 5 * n);
			px[static_cast<size_t>(y) * w + x] = 0xff000000u | rgb;
		}
	}
	return px;
}

void PaintMap(Painter &p, const View &v, uint32_t now, int x, int y, int w, int h)
{
	const Bounds b = BoundsOf(*v.story);
	const double fit = std::min(w / b.w, h / b.h);
	const int mw = std::max(1, static_cast<int>(b.w * fit)), mh = std::max(1, static_cast<int>(b.h * fit)), mx = x + (w - mw) / 2, my = y + (h - mh) / 2;
	const int pw = std::max(1, p.S(mw)), ph = std::max(1, p.S(mh));
	std::vector<uint32_t> px = LandAt(v.story->land.sketch, pw, ph);
	const auto atX = [&](int wx) { return static_cast<float>((wx - b.x0) / b.w * pw); };
	const auto atY = [&](int wy) { return static_cast<float>((wy - b.y0) / b.h * ph); };
	const MatchStory &story = v.story->story;
	const std::vector<StoryPlace> &places = story.Places();
	// Nobody's first, then the rest, the cities over them.
	for (int turn = 0; turn < 3; turn++) {
		for (size_t i = 0; i < places.size(); i++) {
			if (places[i].sinceMs > now) continue;
			const int owner = story.OwnerAt(i, now);
			if ((owner < 0 ? 0 : places[i].kind == kDotCity ? 2 : 1) != turn) continue;
			PutMinimapMark(px, pw, ph, std::round(atX(places[i].x)), std::round(atY(places[i].y)), places[i].kind, kMarkUnit * p.s, owner < 0 ? kNobodyRgb : RgbOf(v, owner), owner < 0);
		}
	}
	p.Image(mx, my, mw, mh, px.data(), pw, ph);
	p.Frame(mx, my, mw, mh, pal::lineStrong);
	const StoryBattle *battle = story.BiggestBattle();
	if (battle && battle->fromMs <= now) {
		const int bx = mx + static_cast<int>((battle->X() - b.x0) * fit), by = my + static_cast<int>((battle->Y() - b.y0) * fit);
		const int radius = now <= battle->toMs ? 10 : 7;
		p.Clip(mx, my, mw, mh);
		p.Diamond(bx, by, radius + 3, RGB(0, 0, 0));
		p.Diamond(bx, by, radius + 1, RGB(255, 255, 255));
		p.Diamond(bx, by, radius - 1, RGB(200, 30, 20));
		p.Unclip();
	}
}

void PaintBar(Painter &p, const View &v, uint32_t now, int x, int y, int w)
{
	const Span s = SpanOf(v);
	const bool playing = v.stats.story.playing && now < s.to;
	p.Button(x, y, kPlayW, kBarH, playing ? "Pause" : "Play back", kActStoryPlay, 0, v.mouseX, v.mouseY);
	p.Font(3);
	TextAsIs(p, x + w - kTimeW, y, kTimeW, kBarH, StatsFormatTime(now) + " / " + StatsFormatTime(s.to), pal::text, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
	const int bx = x + kPlayW + 14, bw = w - kPlayW - kTimeW - 22, by = y + kBarH / 2;
	const auto at = [&](uint32_t ms) { return s.to > s.from ? static_cast<int>(static_cast<double>(std::clamp(ms, s.from, s.to) - s.from) / (s.to - s.from) * bw) : bw; };
	p.Fill(bx, by - 3, bw, 6, pal::well);
	p.Fill(bx, by - 3, at(now), 6, pal::redText);
	for (const StoryCapture &c : v.story->story.Captures()) p.Fill(bx + at(c.ms) - 1, by - 10, 2, 5, ColorOf(c.owner < 0 ? kNobodyRgb : RgbOf(v, c.owner)));
	p.Diamond(bx + at(now), by, 8, pal::text);
	p.AddHit(bx, y, bw, kBarH, kActStoryBar);
}

void PaintCardHead(Painter &p, int x, int y, int h, const char *label)
{
	PaintGlassCard(p, x, y, kCardW, h, kCardOpacity);
	p.Font(4);
	p.Text(x + 12, y + 7, kCardW - 24, 18, label, pal::redText);
}

void PaintPlayer(Painter &p, const View &v, int index, int x, int y, int w, const std::string &value)
{
	const StatsPlayerInfo *info = PlayerOf(v, index);
	p.Fill(x, y + 6, 12, 12, ColorOf(RgbOf(v, index)));
	p.Font(3);
	TextAsIs(p, x + 18, y, w - 18 - 50, 24, info ? info->name : "-", pal::text);
	if (!value.empty()) TextAsIs(p, x + w - 50, y, 50, 24, value, pal::text, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
}

void PaintBattle(Painter &p, const View &v, int x, int y, int h)
{
	PaintCardHead(p, x, y, h, "Biggest battle");
	p.Font(3);
	const StoryBattle *b = v.story->story.BiggestBattle();
	if (!b) {
		p.TextWrapped(x + 12, y + 32, kCardW - 24, h - 40, "There was no large battle.", pal::textDim);
		return;
	}
	p.Font(2);
	TextAsIs(p, x + 12, y + 28, 90, 30, StatsFormatTime(b->fromMs), pal::text);
	p.Font(3);
	TextAsIs(p, x + 104, y + 28, kCardW - 116, 30, TrFmt("%s dead", {std::to_string(b->deaths)}), pal::text, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
	p.Font(0);
	p.Text(x + 12, y + 60, kCardW - 24, 20, "Troops lost by each side", pal::textDim);
	std::vector<int> fought;
	for (int i = 0; i < kStoryPlayers; i++) {
		if (b->fought >> i & 1) fought.push_back(i);
	}
	std::stable_sort(fought.begin(), fought.end(), [&](int a, int c) { return b->lost[a] > b->lost[c]; });
	const size_t fits = static_cast<size_t>(std::max(0, (h - 84 - 6) / 24));
	for (size_t i = 0; i < fought.size() && i < fits; i++) PaintPlayer(p, v, fought[i], x + 12, y + 84 + static_cast<int>(i) * 24, kCardW - 24, std::to_string(b->lost[fought[i]]));
	p.AddHit(x, y, kCardW, h, kActStoryBattle);
}

void PaintHero(Painter &p, const View &v, int x, int y, int h)
{
	PaintCardHead(p, x, y, h, "Best hero");
	p.Font(3);
	const StoryHero *hero = v.story->story.BestHero();
	if (!hero) {
		p.TextWrapped(x + 12, y + 32, kCardW - 24, h - 40, "No hero's army killed anyone.", pal::textDim);
		return;
	}
	p.Font(2);
	TextAsIs(p, x + 12, y + 28, kCardW - 24, 32, hero->name.empty() ? "-" : hero->name, pal::text);
	PaintPlayer(p, v, hero->owner, x + 12, y + 62, kCardW - 24, {});
	p.Font(3);
	TextAsIs(p, x + 12, y + 90, kCardW - 24, 24, TrFmt("Level %s", {std::to_string(hero->level)}), pal::text);
	p.TextWrapped(x + 12, y + 116, kCardW - 24, h - 122, TrFmt("%s enemies killed with their army", {std::to_string(hero->kills)}), pal::text);
}
}

void PaintStory(Painter &p, const View &v, int x, int y, int w, int h)
{
	if (!v.story || !v.statsData || v.story->story.Places().empty()) return;
	const uint32_t now = MomentOf(v);
	const int mapW = w - kCardW - kGap, mapH = h - kBarH - kGap, cardX = x + mapW + kGap;
	PaintMap(p, v, now, x, y, mapW, mapH);
	PaintBar(p, v, now, x, y + h - kBarH, mapW);
	const bool partial = v.story->story.FromMs() > 0;
	const int noteH = partial ? 66 : 0, heroH = 172, battleH = h - heroH - kGap - noteH;
	PaintBattle(p, v, cardX, y, battleH);
	PaintHero(p, v, cardX, y + battleH + kGap, heroH);
	if (partial) {
		p.Font(0);
		p.TextWrapped(cardX, y + h - noteH + 8, kCardW, noteH - 8, TrFmt("Told from %s: the saved game did not have what came before.", {StatsFormatTime(v.story->story.FromMs())}), pal::textDim);
	}
}

void StoryDrag(View &v, int mouseX)
{
	StoryPlayback &play = v.stats.story;
	if (!v.story || play.dragRight <= play.dragLeft) return;
	const Span s = SpanOf(v);
	play.playing = false;
	play.at = StoryAtPart(static_cast<double>(mouseX - play.dragLeft) / (play.dragRight - play.dragLeft), s.from, s.to);
}

void StoryClick(View &v, int action, const RECT &rect, int mouseX)
{
	if (!v.story) return;
	StoryPlayback &play = v.stats.story;
	const Span s = SpanOf(v);
	const uint32_t now = MomentOf(v);
	if (action == kActStoryBar) {
		play.dragLeft = rect.left;
		play.dragRight = rect.right;
		StoryDrag(v, mouseX);
	}
	else if (action == kActStoryBattle) {
		const StoryBattle *b = v.story->story.BiggestBattle();
		if (!b) return;
		play.playing = false;
		play.at = b->fromMs;
	}
	else if (action == kActStoryPlay) {
		const bool stop = play.playing && now < s.to;
		play.at = !stop && now >= s.to ? s.from : now;
		play.playing = !stop;
		play.since = GetTickCount64();
	}
}

}
