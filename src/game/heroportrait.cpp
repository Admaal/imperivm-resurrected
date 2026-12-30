// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "game/heroportrait.h"

#include <map>
#include <vector>

#include "core/log.h"
#include "core/matchrecap.h"
#include "game/helpdialog.h"
#include "hooks/gamefiles.h"

namespace {
const unsigned kReadMode = 1;
const int kMostSide = 1024;

std::shared_ptr<const BattleImage> Load(const std::string &cls)
{
	std::vector<char> bytes;
	if (!ReadGameFile(("data/classes/" + cls + ".sc.xml").c_str(), kReadMode, bytes) || bytes.empty()) {
		LogW("ui", "portrait: the class %s cannot be read", cls.c_str());
		return nullptr;
	}
	const std::string icon = RecapIconOf(std::string(bytes.begin(), bytes.end()));
	auto image = std::make_shared<BattleImage>();
	if (icon.empty() || !HelpGameImage(icon, *image) || image->w <= 0 || image->h <= 0 || image->w > kMostSide || image->h > kMostSide) {
		LogW("ui", "portrait: the class %s has no picture (%s)", cls.c_str(), icon.c_str());
		return nullptr;
	}
	return image;
}
}

std::shared_ptr<const BattleImage> HeroPortrait(const std::string &cls)
{
	if (!StoryClassId(cls)) return nullptr;
	static std::map<std::string, std::shared_ptr<const BattleImage>> kept;
	const auto at = kept.find(cls);
	return at != kept.end() ? at->second : kept.emplace(cls, Load(cls)).first->second;
}
