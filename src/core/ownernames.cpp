// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "core/ownernames.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace {
// How many times a name goes up to leave another's place.
const int kMostLifts = 3;

bool Inside(const OwnerLabel &l, const OwnerNamesArea &area)
{
	const float middle = l.y - l.h / 2;
	return l.x >= area.left && l.x < area.right && middle >= area.top && middle < area.bottom;
}

bool Overlap(const OwnerLabel &a, const OwnerLabel &b)
{
	return std::fabs(a.x - b.x) < (a.w + b.w) / 2 && a.y > b.y - b.h && b.y > a.y - a.h;
}
}

bool OwnerNameWanted(int mode, const OwnerNameFacts &facts)
{
	if (facts.nobody || !facts.inSight) return false;
	if (facts.settlement) return mode != kOwnerNamesNone && facts.townHall;
	return mode == kOwnerNamesAll;
}

bool OwnerNameAtZoom(bool settlement, bool far) { return settlement == far; }

void OwnerNamesPlace(std::vector<OwnerLabel> &labels, float reach, const OwnerNamesArea &area)
{
	std::vector<size_t> order(labels.size());
	for (size_t i = 0; i < order.size(); i++) {
		order[i] = i;
		labels[i].shown = false;
	}
	std::sort(order.begin(), order.end(), [&](size_t a, size_t b) {
		return labels[a].settlement != labels[b].settlement ? labels[a].settlement : labels[a].id < labels[b].id;
	});
	std::vector<const OwnerLabel *> placed;
	for (const size_t i : order) {
		OwnerLabel &l = labels[i];
		if (!Inside(l, area)) continue;
		const float foot = l.y;
		const bool told = std::any_of(placed.begin(), placed.end(), [&](const OwnerLabel *p) { return p->owner == l.owner && std::fabs(p->x - l.x) < reach && std::fabs(p->y - l.y) < reach; });
		if (told) continue;
		for (int lift = 0; lift <= kMostLifts && !l.shown; lift++) {
			const auto in = std::find_if(placed.begin(), placed.end(), [&](const OwnerLabel *p) { return Overlap(*p, l); });
			if (in == placed.end()) l.shown = true;
			else l.y = (*in)->y - (*in)->h;
			if (!Inside(l, area)) break;
		}
		if (l.shown) placed.push_back(&l);
		else l.y = foot;
	}
}
