// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 THIONG
// Part of Imperivm Resurrected. GPL-3.0-or-later license with an exception for Steamworks: see LICENSE and ADDITIONAL-PERMISSION.md.
// The fires of the night (WorldLight). With look.z 0, what each throws light on, added up in a small picture of the light that the land and
// what stands on it are then multiplied by (shade.hlsl, sprite.hlsl); with look.z 1, its flame, over the world. The picture has half of the light,
// so a fire can light more than the day does.
// cam: as for the sprites, in pixels of the picture drawn on; look.x: how much the fires show; look.y: the seconds, for them to flicker; look.w: how much the wind
// leans them.
cbuffer Sprites : register(b0) { float4 cam; float4 ndc; float4 look; };
struct VIn { float2 at : AT; float reach : REACH; float flame : FLAME; float4 color : COLOR; float phase : PHASE; uint vid : SV_VertexID; };
struct VOut { float4 pos : SV_Position; float2 p : TEXCOORD0; nointerpolation float3 color : COLOR0; nointerpolation float3 beat : TEXCOORD1; };
// The light lies on the ground, which is seen from this high.
static const float kFlat = 0.71;
// The flame's quad, in heights of the flame: half as wide, from under its foot to over its tip. What is under 0 is the torch.
static const float2 kFlame = float2(1.05, 2.9);
static const float kFoot = 1.4;
VOut VS(VIn i) {
	VOut o;
	float2 k = float2(i.vid & 1, i.vid >> 1);
	float t = look.y + i.phase * 40;
	// Below 0, one with no torch under it.
	float tall = abs(i.flame);
	float beat = 0.5 * sin(t * 7.3) + 0.3 * sin(t * 12.7 + 1.3) + 0.2 * sin(t * 23.1 + 4);
	float2 p;
	if (look.z > 0) {
		o.p = float2((k.x * 2 - 1) * kFlame.x, kFlame.y - kFoot - k.y * kFlame.y);
		p = i.at + float2(o.p.x, -o.p.y) * tall;
	}
	else {
		o.p = k * 2 - 1;
		p = i.at + float2(0, kFoot * max(i.flame, 0)) + o.p * float2(1, kFlat) * i.reach * (1 + 0.03 * beat);
	}
	o.color = i.color.rgb * look.x * (look.z > 0 ? 1 : 0.5 * i.color.a * (1 + 0.09 * beat));
	o.beat = float3(t, beat, i.flame > 0 ? 1 : 0);
	bool hide = look.z > 0 && tall * cam.w < 1.5;
	o.pos = hide ? float4(0, 0, 0, 1) : float4((p * cam.xw + cam.yz) * ndc.xy + ndc.zw, 0, 1);
	return o;
}
float4 PS(VOut i) : SV_Target {
	if (look.z <= 0) {
		float a = saturate(1 - dot(i.p, i.p));
		return float4(i.color * a * a, 0);
	}
	float y = i.p.y, shows = saturate(look.x * 2);
	float stick = step(abs(i.p.x), 0.07) * step(y, 0.12) * step(-kFoot, y) * i.beat.z;
	float sway = (0.13 * sin(i.beat.x * 9 + y * 5) - look.w) * saturate(y);
	float x = (i.p.x - sway) / (0.34 * sqrt(saturate(y + 0.12)) * (1.12 - y) * (1 + 0.1 * i.beat.y) + 1e-3);
	float body = y > -0.12 && y < 1.12 ? saturate(1.25 - x * x) : 0;
	float3 hot = lerp(float3(1, 0.42, 0.08), float3(1, 0.93, 0.62), saturate(1.1 - x * x - y * 0.9));
	float halo = 0.35 * saturate(1 - length((i.p - float2(0, 0.35)) * float2(1.35, 0.9)));
	float a = max(body, stick);
	float3 c = body > 0 ? hot * body : float3(0.23, 0.14, 0.08) * stick;
	return float4(c * shows + i.color * halo * halo, a * shows);
}
