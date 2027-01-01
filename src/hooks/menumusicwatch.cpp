// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "hooks/menumusic.h"

#include <cstring>

namespace {

const char kMenuSong[] = "_menu.ogg";
// The match's own task (addr::kMatchMusicTick) starts no song before this.
const unsigned kFirstSongClock = 100;

}

void MenuMusicWatch::Played(unsigned short type, const char *file)
{
	if (type != kSoundTypeMusic) return;
	const char *name = file ? file : "";
	for (const char *p = name; *p; p++) {
		if (*p == '/' || *p == '\\') name = p + 1;
	}
	m_menu = _stricmp(name, kMenuSong) == 0;
}

bool MenuMusicWatch::TakeCut(unsigned matchClock)
{
	if (!m_menu || matchClock <= kFirstSongClock) return false;
	m_menu = false;
	return true;
}
