// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#include "check.h"

#include "hooks/menumusic.h"

static const unsigned kMatchRunning = 2000;

static void CutsTheMenuSongOnce()
{
	MenuMusicWatch w;
	CHECK(!w.TakeCut(kMatchRunning));
	w.Played(kSoundTypeMusic, "music/_menu.ogg");
	CHECK(w.TakeCut(kMatchRunning));
	CHECK(!w.TakeCut(kMatchRunning));
	w.Played(kSoundTypeMusic, "music/_menu.ogg");
	CHECK(w.TakeCut(kMatchRunning));
}

static void WaitsForTheMatchToPlayItsOwn()
{
	// The match starts no song in its first 100 ms: cutting there would leave two seconds of silence.
	MenuMusicWatch w;
	w.Played(kSoundTypeMusic, "music/_menu.ogg");
	CHECK(!w.TakeCut(0));
	CHECK(!w.TakeCut(100));
	CHECK(w.TakeCut(101));
}

static void LeavesOtherMusic()
{
	MenuMusicWatch w;
	w.Played(kSoundTypeMusic, "music/_menu.ogg");
	w.Played(kSoundTypeMusic, "music/GBR_TRACK_1.ogg");
	CHECK(!w.TakeCut(kMatchRunning));
	w.Played(kSoundTypeMusic, "music/my_menu.ogg");
	CHECK(!w.TakeCut(kMatchRunning));
	w.Played(kSoundTypeMusic, nullptr);
	CHECK(!w.TakeCut(kMatchRunning));
}

static void OtherSoundsDoNotCount()
{
	MenuMusicWatch w;
	w.Played(kSoundTypeMusic, "music/_menu.ogg");
	w.Played(6, "Sounds/UI/click.wav");
	CHECK(w.TakeCut(kMatchRunning));
	w.Played(6, "music/_menu.ogg");
	CHECK(!w.TakeCut(kMatchRunning));
}

static void AnySpelling()
{
	MenuMusicWatch w;
	for (const char *file : {"_menu.ogg", "Music\\_Menu.OGG", "music/_menu.ogg"}) {
		w.Played(kSoundTypeMusic, file);
		CHECK(w.TakeCut(kMatchRunning));
	}
}

int main()
{
	CutsTheMenuSongOnce();
	WaitsForTheMatchToPlayItsOwn();
	LeavesOtherMusic();
	OtherSoundsDoNotCount();
	AnySpelling();
	return test::Summary("menumusic");
}
