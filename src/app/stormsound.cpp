// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <string>
#include <vector>

#include "app/stormsound.h"

#include "core/config.h"
#include "core/crickets.h"
#include "core/log.h"
#include "core/rainsound.h"
#include "core/thunder.h"
#include "core/weathersound.h"
#include "core/winpath.h"
#include "hooks/dmshim.h"
#include "mods/pak.h"
#include "ui/gamesprites.h"

namespace {
const float kRainSeconds = 12, kWindSeamSeconds = 3, kFireSeamSeconds = 2, kCricketSeconds = 24;
// As loud as the rain is made (core/rainsound.cpp), so the volumes compare.
const float kLoudness = 0.1f;
// The loudest crack of a fire.
const float kCrack = 0.5f;
// Two winds of the game that blow long enough.
const char *const kWinds[2] = {"SOUNDS\\AMBIENT\\WIND5.WAV", "SOUNDS\\AMBIENT\\WIND6.WAV"};
// And its two longest fires.
const char *const kFires[2] = {"SOUNDS\\EFFECTS\\FIRE1.WAV", "SOUNDS\\EFFECTS\\FIRE2.WAV"};
// The thunders made: near, less near and far, two of each.
const int kThunders = 6;
static_assert(kThunders <= kShotSounds, "each has its place");
float NearnessOf(int thunder) { return 1 - static_cast<float>(thunder / 2) * 0.46f; }

std::vector<float> GameSound(const std::vector<PakEntry> &entries, GameFile &pak, const char *name)
{
	std::vector<uint8_t> wav;
	std::vector<float> out;
	const PakEntry *entry = FindGameFile(entries, name);
	if (!entry || !pak.Read(entry->offset, entry->size, wav) || !SoundDecode(wav, out)) out.clear();
	return out;
}

DWORD WINAPI Prepare(LPVOID)
{
	const unsigned rate = SoundRate();
	if (!rate) return 0;
	LoopSoundMake(kLoopRain, RainLoop(rate, kRainSeconds));
	LoopSoundMake(kLoopCrickets, CricketLoop(rate, kCricketSeconds));
	const std::string path = winpath::GameDir() + "\\Packs\\Sounds.pak";
	std::vector<PakEntry> entries;
	if (ReadPakIndex(path, entries)) {
		GameFile pak(path);
		const auto join = [&](int loop, const char *const names[2], float seam, const char *what) {
			std::vector<float> round = JoinRound(GameSound(entries, pak, names[0]), GameSound(entries, pak, names[1]),
				static_cast<size_t>(seam * static_cast<float>(rate)), kLoudness);
			Tame(round, kCrack);
			if (round.empty()) LogW("audio", "the game's sounds of the %s cannot be read: it is not heard", what);
			else LoopSoundMake(loop, round);
		};
		join(kLoopWind, kWinds, kWindSeamSeconds, "wind");
		join(kLoopFire, kFires, kFireSeamSeconds, "fire");
	}
	for (int i = 0; i < kThunders; i++) ShotSoundMake(i, Thunder(rate, NearnessOf(i), static_cast<uint32_t>(i) * 7 + 3));
	LogD("audio", "the sounds of the weather are ready");
	return 0;
}
}

void StormSoundStep(const WorldSky *sky, const ThunderCall &thunder, float fires)
{
	static bool prepared = false, silent = true;
	const int volume = GetConfig().weatherVolume;
	const bool heard = sky && volume > 0;
	if (heard && !prepared && (sky->rain > 0 || sky->wind > 0 || sky->night > 0 || fires > 0)) {
		prepared = true;
		const HANDLE thread = CreateThread(nullptr, 0, &Prepare, nullptr, 0, nullptr);
		if (thread) CloseHandle(thread);
		else LogE("audio", "the sounds of the weather could not be prepared");
	}
	LoopSoundSet(kLoopRain, heard ? RainGain(sky->rain, volume) : 0);
	LoopSoundSet(kLoopWind, heard ? WindGain(sky->wind, volume) : 0);
	LoopSoundSet(kLoopFire, heard ? FireGain(fires, volume) : 0);
	LoopSoundSet(kLoopCrickets, heard ? CricketGain(sky->night, sky->rain + sky->snow, sky->wind, sky->white, volume) : 0);
	if (!heard) {
		if (!silent) ShotSoundsFade();
		silent = true;
		return;
	}
	silent = false;
	if (thunder.loud <= 0) return;
	const int kind = thunder.nearness > 0.77f ? 0 : thunder.nearness > 0.31f ? 1 : 2;
	const float pitch = 0.92f + 0.16f * static_cast<float>(thunder.dice >> 9 & 255) / 255.0f;
	ShotSoundPlay(kind * 2 + static_cast<int>(thunder.dice >> 3 & 1), thunder.loud * WeatherGain(volume), pitch);
}
