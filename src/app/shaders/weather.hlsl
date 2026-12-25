// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
// The rain and the snow over the world, premultiplied: an instance a drop, a flake or a drop that breaks on the ground, with no buffer of
// them: each finds its place from its number. They fall in pixels of the screen and go along with the land as the camera moves; what
// leaves by one side comes in by the other.
// at: the back-buffer point of the projected origin, the seconds and how much the wind leans the drops; what: which of them (kDrops...), how many back-buffer pixels one of
// the design has, how strong they are and how far the wind has taken the flakes; light: what the hour leaves of each colour; size: the back buffer's.
cbuffer Weather : register(b0) { float4 at; float4 what; float4 light; float4 size; };
struct VOut { float4 pos : SV_Position; float2 p : TEXCOORD0; nointerpolation float4 look : TEXCOORD1; };
static const float kDrops = 0, kFlakes = 1, kSplashes = 2;
float4 Dice(float2 n) {
	float4 p = frac(n.xyxy * float4(0.1031, 0.1030, 0.0973, 0.1099));
	p += dot(p, p.wzxy + 33.33);
	return frac((p.xxyz + p.yzzw) * p.zywx);
}
VOut VS(uint vid : SV_VertexID, uint n : SV_InstanceID) {
	float2 k = float2(vid & 1, vid >> 1) * 2 - 1;
	float px = what.y;
	// The room they move in, larger than the screen so none is seen to come or go.
	float2 room = size.xy + 90 * px, land = at.xy;
	float2 id = float2(n % 509, n / 509);
	float4 d = Dice(id + 3.7);
	VOut o;
	float2 p, corner;
	[branch] if (what.x == kDrops) {
		// Near ones, larger and faster, some further and most far.
		uint of = n % 8;
		float3 kind = of == 0 ? float3(38, 1250, 1.45) : of < 3 ? float3(26, 980, 1.2) : float3(17, 760, 1.05);
		float turns = d.y + (at.z * kind.y * px * (0.85 + 0.3 * d.z) + land.y) / room.y;
		float turn = floor(turns);
		p.y = (turns - turn) * room.y;
		// Each time it falls somewhere else.
		p.x = frac(Dice(id + turn * 7.0).x + (land.x - p.y * at.w) / room.x) * room.x;
		float2 along = float2(-at.w, 1) / length(float2(-at.w, 1)), across = float2(along.y, -along.x);
		float wide = kind.z * px + 1;
		corner = along * k.y * kind.x * 0.5 * px + across * k.x * wide;
		o.p = float2(k.x * wide, k.y * 0.5 + 0.5);
		o.look = float4(kDrops, kind.z * px, of == 0 ? 0.55 : of < 3 ? 0.42 : 0.3, 0);
	}
	else [branch] if (what.x == kFlakes) {
		uint of = n % 20;
		float2 kind = of == 0 ? float2(3.4, 66) : of < 4 ? float2(2.5, 48) : of < 10 ? float2(1.8, 35) : float2(1.3, 25);
		float r = kind.x * (0.6 + 0.6 * d.z) * px;
		float2 to = d.xy * room + land + float2(11 * sin(at.z * (0.4 + 0.5 * d.w) + d.x * 40) - what.w, at.z * kind.y * (0.8 + 0.4 * d.w)) * px;
		p = frac(to / room) * room;
		corner = k * (r + 1);
		o.p = corner;
		o.look = float4(kFlakes, r, of == 0 ? 0.95 : of < 4 ? 0.88 : of < 10 ? 0.75 : 0.6, 0);
	}
	else {
		float beat = at.z * 1.7 + d.x * 9, turn = floor(beat), t = (beat - turn) * 3;
		p = frac(Dice(id + turn * 13.0).xy + land / room) * room;
		float r = (1 + 5 * t) * size.z;
		corner = t < 1 ? k * float2(1, 0.7) * (r + 2) : 0;
		o.p = k * (r + 2);
		o.look = float4(kSplashes, r, 0.42 * saturate(1 - t), 0);
	}
	p += corner - 45 * px;
	o.pos = float4(p.x / size.x * 2 - 1, 1 - p.y / size.y * 2, 0, 1);
	return o;
}
float4 PS(VOut i) : SV_Target {
	float a;
	if (i.look.x == kDrops) a = i.p.y * saturate(i.look.y - abs(i.p.x));
	else if (i.look.x == kFlakes) a = saturate((i.look.y - length(i.p)) / max(i.look.y * 0.6, 0.8));
	else a = saturate(1 - abs(length(i.p) - i.look.y) * 0.9);
	a *= i.look.z * what.z;
	return float4((i.look.x == kFlakes ? float3(0.95, 0.97, 1) : float3(0.80, 0.87, 0.95)) * light.rgb * a, a);
}
