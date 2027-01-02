// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include <windows.h>

#include "hooks/menumusic.h"
#include "addr/media.h"
#include "addr/state.h"
#include "core/log.h"
#include "hooks/hookcount.h"

namespace {

const size_t kGameClock = 0x1258;
// CSoundManager: its channels and how many there are. CSoundChannel: its first sounding segment and its type.
const size_t kManagerChannels = 0x18, kManagerChannelCount = 0x1b8, kChannelPlaying = 8, kChannelType = 0xc;

typedef void *(__fastcall *PlaySound_t)(void *manager, void *edx, const char *file, int priority, unsigned type, int x, int y, int flags, int volume);
typedef int(__fastcall *MatchMusicTick_t)(void *task, void *edx, int arg);
typedef void(__fastcall *StopChannel_t)(void *manager, void *edx, int channel);

PlaySound_t g_origPlaySound = nullptr;
MatchMusicTick_t g_origTick = nullptr;
MenuMusicWatch g_watch;

void StopMusic()
{
	char *manager = *reinterpret_cast<char **>(addr::kSoundManager);
	if (!manager) return;
	const int count = *reinterpret_cast<unsigned short *>(manager + kManagerChannelCount);
	for (int i = 0; i < count; i++) {
		char *channel = *reinterpret_cast<char **>(manager + kManagerChannels + i * sizeof(void *));
		if (!channel || !*reinterpret_cast<void **>(channel + kChannelPlaying)) continue;
		if (*reinterpret_cast<unsigned short *>(channel + kChannelType) != kSoundTypeMusic) continue;
		reinterpret_cast<StopChannel_t>(addr::kStopSoundChannel)(manager, nullptr, i);
		LogI("audio", "the menu's music stops: the match plays its own");
	}
}

void *__fastcall HookPlaySound(void *manager, void *edx, const char *file, int priority, unsigned type, int x, int y, int flags, int volume)
{
	g_watch.Played(static_cast<unsigned short>(type), file);
	return g_origPlaySound(manager, edx, file, priority, type, x, y, flags, volume);
}

// Every two seconds of a match: picks a song if no music is heard.
int __fastcall HookMatchMusicTick(void *task, void *edx, int arg)
{
	const char *game = *reinterpret_cast<char **>(addr::kGame);
	if (game && g_watch.TakeCut(*reinterpret_cast<const unsigned *>(game + kGameClock))) StopMusic();
	return g_origTick(task, edx, arg);
}

}

void InstallMenuMusic(bool knownExe)
{
	if (!knownExe) return;
	if (!HookInstall(addr::kPlaySound, &HookPlaySound, &g_origPlaySound) || !HookInstall(addr::kMatchMusicTick, &HookMatchMusicTick, &g_origTick)) {
		LogE("audio", "could not hook the match's music: the menu's song plays to its end in a match");
	}
}
