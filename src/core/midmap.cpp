// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "core/midmap.h"

#include <algorithm>
#include <cstdlib>
#include <map>
#include <vector>

namespace {
// Where a text of the XML starts and ends.
struct Span {
	size_t from = 0, to = 0;
};

// An object of a block: its tag and, for one that has things inside, all of it; the condition (<ifdef id>) it is under.
struct Object {
	std::string id, condition;
	Span tag, all;
};

struct Block {
	Span all;
	size_t inside = 0;
	std::vector<Object> objects;
};

const char *const kCounts[] = {"min", "max", "minperplayer", "maxperplayer"};

bool Space(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }

// The comments blanked, so that what is found in them is not taken for the file's; every place stays the same.
std::string WithoutComments(std::string xml)
{
	size_t at = 0;
	while ((at = xml.find("<!--", at)) != std::string::npos) {
		const size_t end = xml.find("-->", at + 4), stop = end == std::string::npos ? xml.size() : end + 3;
		std::fill(xml.begin() + static_cast<std::ptrdiff_t>(at), xml.begin() + static_cast<std::ptrdiff_t>(stop), ' ');
		at = stop;
	}
	return xml;
}

// The value of an attribute of the tag, without its quotes; from == to == 0 without it.
Span ValueOf(const std::string &xml, const Span &tag, const std::string &name)
{
	size_t at = tag.from + 1;
	while (at < tag.to && !Space(xml[at])) at++;
	while (at < tag.to) {
		while (at < tag.to && Space(xml[at])) at++;
		const size_t start = at;
		while (at < tag.to && xml[at] != '=' && !Space(xml[at])) at++;
		const bool found = xml.compare(start, at - start, name) == 0;
		while (at < tag.to && Space(xml[at])) at++;
		if (at >= tag.to || xml[at] != '=') continue;
		at++;
		while (at < tag.to && Space(xml[at])) at++;
		if (at >= tag.to || (xml[at] != '"' && xml[at] != '\'')) return {};
		const size_t end = xml.find(xml[at], at + 1);
		if (end == std::string::npos || end >= tag.to) return {};
		if (found) return {at + 1, end};
		at = end + 1;
	}
	return {};
}

std::string TextOf(const std::string &xml, const Span &s) { return xml.substr(s.from, s.to - s.from); }

// The next tag with that name from `at`; to == 0 when there is none before `end`.
Span TagFrom(const std::string &xml, const std::string &name, size_t at, size_t end)
{
	while ((at = xml.find("<" + name, at)) != std::string::npos && at < end) {
		const size_t after = at + 1 + name.size(), close = xml.find('>', after);
		if (close == std::string::npos || close >= end) return {};
		if (Space(xml[after]) || xml[after] == '>' || xml[after] == '/') return {at, close + 1};
		at = after;
	}
	return {};
}

// `xml` has no comments.
bool BlockOf(const std::string &xml, const std::string &side, Block &out)
{
	size_t at = 0;
	for (Span tag; (tag = TagFrom(xml, "PlaceGameObjects", at, xml.size())).to; at = tag.to) {
		const Span size = ValueOf(xml, tag, "mapsize");
		if (!size.to || TextOf(xml, size) != side) continue;
		const std::string close = "</PlaceGameObjects>";
		const size_t end = xml.find(close, tag.to);
		if (end == std::string::npos) return false;
		out.all = {tag.from, end + close.size()};
		out.inside = end;
		std::map<std::string, int> seen;
		size_t from = tag.to;
		for (Span object; (object = TagFrom(xml, "GameObj", from, end)).to; from = object.to) {
			Object o;
			o.tag = o.all = object;
			if (xml[object.to - 2] != '/') {
				const std::string closing = "</GameObj>";
				const size_t last = xml.find(closing, object.to);
				if (last == std::string::npos || last >= end) return false;
				o.all.to = last + closing.size();
			}
			Span id = ValueOf(xml, object, "class");
			if (!id.to) id = ValueOf(xml, object, "SetName");
			o.id = TextOf(xml, id);
			o.id += "#" + std::to_string(seen[o.id]++);
			const size_t open = xml.rfind("<ifdef", object.from), shut = xml.rfind("</ifdef>", object.from);
			if (open != std::string::npos && open >= tag.to && (shut == std::string::npos || shut < open)) {
				const Span condition = TagFrom(xml, "ifdef", open, object.from);
				if (condition.to) o.condition = TextOf(xml, condition);
			}
			out.objects.push_back(o);
		}
		return true;
	}
	return false;
}

// `text` starts at `base` of `xml`: the counts of `o` in it, changed by `change` (the attribute's name, its number).
template <typename Change>
void ReplaceCounts(const std::string &xml, const Object &o, size_t base, std::string &text, Change change)
{
	std::vector<std::pair<Span, std::string>> values;
	for (const char *name : kCounts) {
		const Span v = ValueOf(xml, o.tag, name);
		if (v.to) values.push_back({v, std::to_string(change(name, atoi(TextOf(xml, v).c_str())))});
	}
	std::sort(values.begin(), values.end(), [](const auto &a, const auto &b) { return a.first.from > b.first.from; });
	for (const auto &v : values) text.replace(v.first.from - base, v.first.to - v.first.from, v.second);
}
}

int MapSideFor(bool random, int side, unsigned rules)
{
	return random && side == kLargeMapSide && (rules & kRuleMidMap) ? kMidMapSide : side;
}

void StretchGrid(const float *grid, int from, float *out, int to)
{
	struct Place {
		int before = 0, after = 0;
		float part = 0;
	};
	std::vector<Place> places(static_cast<size_t>(to));
	for (int i = 0; i < to; i++) {
		// The middle of the point, in halves of 1 / to of the other grid: whole numbers, the same on every computer.
		const int at = (std::max)(0, (2 * i + 1) * from - to), whole = at / (2 * to);
		Place &p = places[static_cast<size_t>(i)];
		p.before = (std::min)(whole, from - 1);
		p.after = (std::min)(whole + 1, from - 1);
		p.part = static_cast<float>(at % (2 * to)) / static_cast<float>(2 * to);
	}
	const auto mix = [](float a, float b, float part) { return a + (b - a) * part; };
	for (const Place &y : places) {
		const float *up = grid + static_cast<size_t>(y.before) * from, *down = grid + static_cast<size_t>(y.after) * from;
		for (const Place &x : places) *out++ = mix(mix(up[x.before], up[x.after], x.part), mix(down[x.before], down[x.after], x.part), y.part);
	}
}

int AddMidMapBlock(std::string &xml)
{
	const std::string plain = WithoutComments(xml);
	Block medium, large, own;
	if (BlockOf(plain, std::to_string(kMidMapSide), own) || !BlockOf(plain, "16384", medium) || !BlockOf(plain, std::to_string(kLargeMapSide), large)) return 0;
	std::map<std::string, const Object *> inLarge, inMedium;
	for (const Object &o : large.objects) inLarge[o.id] = &o;
	for (const Object &o : medium.objects) inMedium[o.id] = &o;

	std::string block = TextOf(xml, medium.all);
	std::string extra;
	for (const Object &o : large.objects) {
		if (inMedium.count(o.id)) continue;
		std::string text = TextOf(xml, o.all);
		ReplaceCounts(plain, o, o.all.from, text, [](const std::string &name, int n) { return name.compare(0, 3, "max") == 0 ? (n + 1) / 2 : n / 2; });
		extra += "  " + (o.condition.empty() ? text : o.condition + text + "</ifdef>") + "\n";
	}
	block.insert(medium.inside - medium.all.from, extra);
	// From the last to the first: the places of the others don't move.
	for (auto it = medium.objects.rbegin(); it != medium.objects.rend(); ++it) {
		const auto twin = inLarge.find(it->id);
		ReplaceCounts(plain, *it, medium.all.from, block, [&](const std::string &name, int n) {
			const Span other = twin != inLarge.end() ? ValueOf(plain, twin->second->tag, name) : Span();
			return other.to ? (n + atoi(TextOf(plain, other).c_str()) + 1) / 2 : (n * 3 + 1) / 2;
		});
	}
	const Span size = ValueOf(plain, {medium.all.from, plain.find('>', medium.all.from) + 1}, "mapsize");
	block.replace(size.from - medium.all.from, size.to - size.from, std::to_string(kMidMapSide));
	const int objects = static_cast<int>(medium.objects.size() + std::count_if(large.objects.begin(), large.objects.end(), [&](const Object &o) { return !inMedium.count(o.id); }));
	const size_t root = plain.rfind("</placeobjects>");
	xml.insert(root == std::string::npos ? (std::max)(medium.all.to, large.all.to) : root, block + "\n");
	return objects;
}
