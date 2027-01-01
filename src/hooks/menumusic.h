// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#pragma once

// A match plays its songs only once no music is heard, so the menu's song went on into the match until its end.
inline constexpr unsigned short kSoundTypeMusic = 1;

// Remembers whether the last music played was the menu's. Game thread.
class MenuMusicWatch {
public:
	void Played(unsigned short type, const char *file);
	// True once, when the match can start a song of its own and the menu's is the last one played.
	bool TakeCut(unsigned matchClock);

private:
	bool m_menu = false;
};

void InstallMenuMusic(bool knownExe);
