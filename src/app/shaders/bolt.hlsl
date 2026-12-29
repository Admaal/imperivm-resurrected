// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
// A bolt of lightning (game/lightning.h), light alone, from over the screen to its foot on the land, with two branches.
// foot: the back-buffer point it strikes, how strong it is and its shape; size: the back buffer's and how many of its pixels one of the
// design has.
cbuffer Bolt : register(b0) { float4 foot; float4 size; };
struct VOut { float4 pos : SV_Position; float2 p : TEXCOORD0; };
static const float kWide = 230;
VOut VS(uint id : SV_VertexID) {
	float2 k = float2(id & 1, id >> 1);
	VOut o;
	// In pixels of the design from the foot, up being more.
	o.p = float2((k.x * 2 - 1) * kWide, lerp(foot.y / size.z + 10, -60, k.y));
	float2 at = foot.xy + float2(o.p.x, -o.p.y) * size.z;
	o.pos = float4(at.x / size.x * 2 - 1, 1 - at.y / size.y * 2, 0, 1);
	return o;
}
float Dice(float n) { return frac(sin(n * 12.9898 + foot.w * 7.233) * 43758.5453); }
// Where a line that turns every 'step' pixels is at the height y, and how much it leans there.
float Turns(float y, float step, float wide, float seed) {
	float n = floor(y / step);
	return (lerp(Dice(n + seed), Dice(n + 1 + seed), y / step - n) - 0.5) * wide;
}
float Path(float y, float seed) {
	float free = saturate(y / 90);
	return free * (Turns(y, 97, 150, seed) + Turns(y, 41, 46, seed + 31)) + Turns(y, 15, 13, seed + 67) * saturate(y / 20);
}
float Line(float d, float core, float glow) {
	d = abs(d);
	return saturate(core + 0.7 - d) + 0.42 * exp(-d / glow) + 0.12 * exp(-d / (glow * 4));
}
float4 PS(VOut i) : SV_Target {
	float2 p = i.p;
	float light = p.y > 0 ? Line(p.x - Path(p.y, 0), 1.3, 7) : 0;
	// The branches leave it at two heights and go down and out until they fade.
	[unroll] for (int n = 0; n < 2; n++) {
		float from = 170 + 210 * n + 120 * Dice(200 + n), down = from - p.y, lasts = 110 + 90 * Dice(210 + n);
		float side = Dice(220 + n) > 0.5 ? 1 : -1;
		if (down > 0 && down < lasts) {
			float x = Path(from, 0) + side * down * (0.5 + 0.5 * Dice(230 + n)) + Turns(down, 23, 26, 240 + 40 * n) * saturate(down / 15);
			light += (1 - down / lasts) * Line(p.x - x, 0.4, 4) * 0.7;
		}
	}
	// What it lights where it strikes.
	light += 0.75 * exp(-length(p * float2(1, 1.6)) / 26);
	light *= foot.z * saturate((kWide - abs(p.x)) / 60) * saturate((p.y + 60) / 50);
	return float4(float3(0.78, 0.86, 1) * light + saturate(light - 0.8) * 0.4, 0);
}
