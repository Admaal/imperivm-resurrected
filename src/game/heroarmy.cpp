// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "game/heroarmy.h"

#include <windows.h>

#include <cstdint>
#include <string>

#include "addr/engine.h"
#include "addr/state.h"
#include "addr/world.h"
#include "core/log.h"
#include "game/chat.h"
#include "game/gamehook.h"
#include "game/gamelayout.h"
#include "game/i1engine.h"
#include "i18n/tr.h"

namespace {
// CVXUnit: class +0x3c, its owner +0x70, experience +0x180. CVXHero: the warriors it leads +0x1e4, their limit +0x1f8 (saved as "maxarmy") and
// the points of its skills from +0x1fc, a byte each (-1 without it), Administration the first. CVXScriptClass: max_army +0x65c.
const size_t kObjClass = 0x3c, kObjOwner = 0x70, kExperience = 0x180, kArmyCount = 0x1e4, kArmyLimit = 0x1f8, kAdministration = 0x1fc, kClassMaxArmy = 0x65c;

typedef void(__fastcall *SetExperience_t)(char *hero, void *edx, int experience, int announce);
typedef int(__cdecl *LevelFromExp_t)(int experience);
typedef const char *(__fastcall *IniGetInt_t)(void *ini, void *edx, const char *section, const char *key, int *out);
SetExperience_t g_origSetExperience = nullptr;

int InherentLevel(const char *hero)
{
	return reinterpret_cast<LevelFromExp_t>(addr::kGetLevelFromExp)(At<int>(hero, kExperience));
}

// The game's own copy of it is only read the first time a skill changes, which after loading a game may not have happened yet.
int WarriorsPerPoint()
{
	void *ini = *reinterpret_cast<void **>(addr::kConstIni);
	int warriors = 0;
	if (!ini || reinterpret_cast<IniGetInt_t>(addr::kHashIniGetInt)(ini, nullptr, "GamePlay", "UnitsPerAdministrationLevel", &warriors) != nullptr) return 0;
	return warriors;
}

bool OfLocalPlayer(const char *hero)
{
	const char *game = *reinterpret_cast<char **>(addr::kGame);
	return game && At<char *>(hero, kObjOwner) == At<char *>(game, layout::kGameLocalPlayer);
}

void __fastcall HookSetExperience(char *hero, void *edx, int experience, int announce)
{
	const int levelBefore = InherentLevel(hero);
	g_origSetExperience(hero, edx, experience, announce);
	const char *scriptClass = At<char *>(hero, kObjClass);
	if (!scriptClass || CampaignGameOf(hero)) return;
	HeroArmy army;
	army.classLimit = At<int>(scriptClass, kClassMaxArmy);
	if (army.classLimit <= 0) return;
	army.administration = At<signed char>(hero, kAdministration);
	army.perPoint = army.administration > 0 ? WarriorsPerPoint() : 0;
	army.level = InherentLevel(hero);
	army.count = At<int>(hero, kArmyCount);
	int &limit = At<int>(hero, kArmyLimit);
	const int before = limit;
	limit = HeroArmyLimit(army);
	if (limit <= before) return;
	LogD("game", "a hero of level %d leads up to %d warriors (%d before)", army.level, limit, before);
	// A hero hired or placed with levels is not news.
	if (announce && levelBefore > 1 && OfLocalPlayer(hero)) ChatAddGameNotice(TrFmt("Your hero can now lead up to %s warriors.", {std::to_string(limit)}), false);
}
}

void InstallHeroArmy(bool knownExe)
{
	if (!knownExe) return;
	if (!HookFunction(addr::kHeroSetExperience, &HookSetExperience, &g_origSetExperience))
		LogE("game", "could not hook the heroes' experience: a hero's level does not raise the warriors it leads");
}
