// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
#pragma once

void InstallScriptEvents(bool knownExe);
// Called on every defeat, with the player's index, once the game counts them out.
void SetDefeatListener(void (*listener)(int player));
// Called on every kill, before the scripts and the game deal with it. It may only read.
void SetKillListener(void (*listener)(const void *killer, const void *victim));

int ModAttackDamage();
void ModSetAttackDamage(int damage);
